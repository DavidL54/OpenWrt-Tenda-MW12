// SPDX-License-Identifier: GPL-2.0-only
/*
 * Tenda MW12: deliberately small 1-1-1 SPI NOR MTD driver.
 * PIO register operations derived from spi-realtek-rtl.c by
 * Bert Vermeulen <bert@biot.com>, GPL-2.0-only, with bounded polling,
 * unaligned-safe byte ordering, explicit opcode policy and private ownership.
 * No generic spi_nor_scan, status write, unlock, QE or chip erase.
 */
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/iopoll.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/partitions.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/unaligned.h>
#include "mw12_nor_policy.h"

#define MW12_SPI_BASE 0x18001200
#define MW12_SPI_SIZE 0x100
#define SFCR  0x00
#define SFCSR 0x08
#define SFDR  0x0c
#define SFCR_ORDER (BIT(28) | BIT(27))
#define CSR_CS (BIT(31) | BIT(30))
#define CSR_LEN GENMASK(29, 28)
#define CSR_IO GENMASK(26, 25)
#define CSR_READY BIT(27)
#define CTRL_TIMEOUT_US 100000
#define PROGRAM_TIMEOUT_MS 1000
#define ERASE_TIMEOUT_MS 10000
#define READ_CHUNK 4096
#define SR_WIP BIT(0)
#define SR_WEL BIT(1)

enum mw12_opcode {
	OP_PP = 0x02, OP_READ = 0x03, OP_WRDI = 0x04, OP_RDSR = 0x05,
	OP_WREN = 0x06, OP_RDSR3 = 0x15, OP_RDSR2 = 0x35,
	OP_RDID = 0x9f, OP_ERASE64K = 0xd8,
};

static bool readonly = true;
module_param(readonly, bool, 0400);
MODULE_PARM_DESC(readonly, "All partitions read-only; false enables only firmware/config (default true)");

struct mw12_nor {
	void __iomem *base;
	struct resource *resource;
	struct mutex lock;
	struct mtd_info mtd;
	u32 saved_sfcr;
	u32 saved_csr;
	u32 jedec;
	bool faulted;
};
static struct mw12_nor *nor;
static const char * const no_parsers[] = { NULL };
static struct mtd_partition parts[] = {
	{ .name = "mw12-boot", .offset = 0, .size = 0x50000,
	  .mask_flags = MTD_WRITEABLE },
	{ .name = "mw12-firmware", .offset = 0x50000, .size = 0xe40000,
	  .mask_flags = MTD_WRITEABLE },
	{ .name = "mw12-config0", .offset = 0xe90000, .size = 0x10000,
	  .mask_flags = MTD_WRITEABLE },
	{ .name = "mw12-config1", .offset = 0xea0000, .size = 0x10000,
	  .mask_flags = MTD_WRITEABLE },
	{ .name = "mw12-factory", .offset = 0xeb0000, .size = 0x150000,
	  .mask_flags = MTD_WRITEABLE },
};

static int mw12_ctrl_ready(struct mw12_nor *n)
{
	u32 value;

	/* Same ready bit as the builtin controller already tested on this board. */
	return read_poll_timeout_atomic(__raw_readl, value, value & CSR_READY,
			0, CTRL_TIMEOUT_US, false, n->base + SFCSR);
}

static void mw12_set_format(struct mw12_nor *n, unsigned int size)
{
	u32 value = __raw_readl(n->base + SFCSR);

	value &= ~(CSR_LEN | CSR_IO);
	if (size == 4)
		value |= 3U << 28;
	__raw_writel(value, n->base + SFCSR);
}

static int mw12_put(struct mw12_nor *n, const u8 *p, unsigned int size)
{
	int ret = mw12_ctrl_ready(n);

	if (ret)
		return ret;
	mw12_set_format(n, size);
	__raw_writel(size == 4 ? get_unaligned_be32(p) : (u32)*p << 24,
		     n->base + SFDR);
	return mw12_ctrl_ready(n);
}

static int mw12_get(struct mw12_nor *n, u8 *p, unsigned int size)
{
	u32 value;
	int ret = mw12_ctrl_ready(n);

	if (ret)
		return ret;
	mw12_set_format(n, size);
	value = __raw_readl(n->base + SFDR);
	if (size == 4)
		put_unaligned_be32(value, p);
	else
		*p = value >> 24;
	return mw12_ctrl_ready(n);
}

static void mw12_deselect(struct mw12_nor *n)
{
	u32 value = __raw_readl(n->base + SFCSR);

	value &= ~(CSR_LEN | CSR_IO);
	__raw_writel(value | CSR_CS, n->base + SFCSR);
	/* BH/Winbond require a high CS interval between distinct instructions. */
	udelay(1);
}

/* The only route to the PIO engine. No caller can send arbitrary opcodes. */
static int mw12_xfer(struct mw12_nor *n, enum mw12_opcode op, u32 addr,
		    const u8 *tx, u8 *rx, size_t len)
{
	u8 command[4] = { op, addr >> 16, addr >> 8, addr };
	unsigned int command_len = 1, step;
	u32 value;
	int ret;

	switch (op) {
	case OP_READ:
		if (!rx || tx || !len || addr >= MW12_NOR_SIZE ||
		    len > MW12_NOR_SIZE - addr)
			return -EINVAL;
		command_len = 4;
		break;
	case OP_PP:
		if (readonly)
			return -EROFS;
		if (!tx || rx || !len || len > MW12_NOR_PAGE_SIZE ||
		    len > MW12_NOR_PAGE_SIZE - (addr & 255) ||
		    !mw12_nor_range_writable(addr, len))
			return -EINVAL;
		command_len = 4;
		break;
	case OP_ERASE64K:
		if (readonly)
			return -EROFS;
		if (len || rx || tx || (addr & (MW12_NOR_ERASE_SIZE - 1)) ||
		    !mw12_nor_range_writable(addr, MW12_NOR_ERASE_SIZE))
			return -EINVAL;
		command_len = 4;
		break;
	case OP_WREN:
	case OP_WRDI:
		if (readonly)
			return -EROFS;
		if (len || rx || tx)
			return -EINVAL;
		break;
	case OP_RDSR:
	case OP_RDSR2:
	case OP_RDSR3:
		if (len != 1 || !rx || tx)
			return -EINVAL;
		break;
	case OP_RDID:
		if (len != 3 || !rx || tx)
			return -EINVAL;
		break;
	default:
		return -EOPNOTSUPP;
	}
	ret = mw12_ctrl_ready(n);
	if (ret)
		return ret;
	mw12_deselect(n);
	value = __raw_readl(n->base + SFCSR);
	value &= ~(CSR_LEN | CSR_IO | BIT(31));
	value |= BIT(30); /* Only CS0 selected; never address CS1. */
	__raw_writel(value, n->base + SFCSR);
	/* Commands and 24-bit address are one or four bytes, never padded. */
	ret = mw12_put(n, command, command_len);
	while (!ret && len) {
		step = len >= 4 ? 4 : 1;
		if (tx) {
			ret = mw12_put(n, tx, step);
			tx += step;
		} else {
			ret = mw12_get(n, rx, step);
			rx += step;
		}
		len -= step;
	}
	mw12_deselect(n);
	return ret;
}

static int mw12_read_status(struct mw12_nor *n, u8 *status)
{
	return mw12_xfer(n, OP_RDSR, 0, NULL, status, 1);
}

static int mw12_wait_wip(struct mw12_nor *n, unsigned int timeout_ms)
{
	unsigned long deadline = jiffies + msecs_to_jiffies(timeout_ms);
	u8 status;
	int ret;

	for (;;) {
		ret = mw12_read_status(n, &status);
		if (ret || !(status & SR_WIP))
			return ret;
		if (time_after_eq(jiffies, deadline))
			return -ETIMEDOUT;
		usleep_range(100, 250);
	}
}

/* Must run under lock before EVERY WREN; no status register is ever changed. */
static int mw12_enable_write(struct mw12_nor *n)
{
	u8 status, sr2, sr3 = 0;
	bool winbond = n->jedec == 0xef4018;
	int ret;

	if (readonly)
		return -EROFS;
	if (n->faulted)
		return -EIO;
	ret = mw12_wait_wip(n, ERASE_TIMEOUT_MS);
	if (ret)
		return ret;
	ret = mw12_read_status(n, &status);
	if (!ret)
		ret = mw12_xfer(n, OP_RDSR2, 0, NULL, &sr2, 1);
	if (!ret && winbond)
		ret = mw12_xfer(n, OP_RDSR3, 0, NULL, &sr3, 1);
	if (ret)
		return ret;
	if (!mw12_nor_status_writable(status, sr2, sr3, winbond))
		return -EACCES;
	ret = mw12_xfer(n, OP_WREN, 0, NULL, NULL, 0);
	if (!ret)
		ret = mw12_read_status(n, &status);
	if (!ret && (status & (SR_WIP | SR_WEL)) != SR_WEL)
		ret = -EACCES;
	if (ret) {
		/* A failed/partial WREN may still have latched. Never retry writes. */
		mw12_xfer(n, OP_WRDI, 0, NULL, NULL, 0);
		n->faulted = true;
	}
	return ret;
}

static int mw12_disable_write(struct mw12_nor *n)
{
	u8 status;
	int ret = mw12_xfer(n, OP_WRDI, 0, NULL, NULL, 0);

	if (!ret)
		ret = mw12_read_status(n, &status);
	if (!ret && (status & (SR_WIP | SR_WEL)))
		ret = -EIO;
	if (ret)
		n->faulted = true;
	return ret;
}

static int mw12_mtd_read(struct mtd_info *mtd, loff_t from, size_t len,
			size_t *retlen, u_char *buf)
{
	struct mw12_nor *n = mtd->priv;
	size_t count;
	int ret;

	*retlen = 0;
	if (from < 0 || (u64)from > mtd->size || len > mtd->size - (u64)from)
		return -EINVAL;
	ret = mutex_lock_interruptible(&n->lock);
	if (ret)
		return ret;
	ret = mw12_wait_wip(n, ERASE_TIMEOUT_MS);
	while (!ret && len) {
		count = min_t(size_t, len, READ_CHUNK);
		ret = mw12_xfer(n, OP_READ, from, NULL, buf, count);
		if (ret)
			break;
		from += count;
		buf += count;
		len -= count;
		*retlen += count;
		cond_resched();
	}
	mutex_unlock(&n->lock);
	return ret;
}

static int mw12_mtd_write(struct mtd_info *mtd, loff_t to, size_t len,
			 size_t *retlen, const u_char *buf)
{
	struct mw12_nor *n = mtd->priv;
	u8 verify[MW12_NOR_PAGE_SIZE];
	size_t count;
	int ret, clean;

	*retlen = 0;
	if (readonly)
		return -EROFS;
	if (to < 0 || (u64)to >= mtd->size || len > mtd->size - (u64)to)
		return -EINVAL;
	if (!mw12_nor_range_writable(to, len))
		return -EROFS;
	ret = mutex_lock_interruptible(&n->lock);
	if (ret)
		return ret;
	while (len) {
		count = mw12_nor_page_chunk(to, min_t(size_t, len, U32_MAX));
		ret = mw12_enable_write(n);
		if (ret)
			break;
		ret = mw12_xfer(n, OP_PP, to, buf, NULL, count);
		if (!ret)
			ret = mw12_wait_wip(n, PROGRAM_TIMEOUT_MS);
		clean = mw12_disable_write(n);
		if (!ret)
			ret = clean;
		if (!ret)
			ret = mw12_xfer(n, OP_READ, to, NULL, verify, count);
		if (!ret && memcmp(verify, buf, count))
			ret = -EIO;
		if (ret) {
			n->faulted = true;
			break;
		}
		to += count;
		buf += count;
		len -= count;
		*retlen += count;
		cond_resched();
	}
	mutex_unlock(&n->lock);
	return ret;
}

static int mw12_verify_erased(struct mw12_nor *n, u32 address)
{
	u8 data[MW12_NOR_PAGE_SIZE];
	u32 end = address + MW12_NOR_ERASE_SIZE;
	int ret;

	for (; address < end; address += sizeof(data)) {
		ret = mw12_xfer(n, OP_READ, address, NULL, data, sizeof(data));
		if (ret)
			return ret;
		if (memchr_inv(data, 0xff, sizeof(data)))
			return -EIO;
		cond_resched();
	}
	return 0;
}

static int mw12_mtd_erase(struct mtd_info *mtd, struct erase_info *instr)
{
	struct mw12_nor *n = mtd->priv;
	u64 address = instr->addr, left = instr->len;
	int ret, clean;

	instr->fail_addr = MTD_FAIL_ADDR_UNKNOWN;
	if (readonly)
		return -EROFS;
	if (address >= mtd->size || left > mtd->size - address ||
	    ((address | left) & (MW12_NOR_ERASE_SIZE - 1)))
		return -EINVAL;
	if (!mw12_nor_range_writable(address, left))
		return -EROFS;
	ret = mutex_lock_interruptible(&n->lock);
	if (ret)
		return ret;
	while (left) {
		ret = mw12_enable_write(n);
		if (ret)
			break;
		ret = mw12_xfer(n, OP_ERASE64K, address, NULL, NULL, 0);
		if (!ret)
			ret = mw12_wait_wip(n, ERASE_TIMEOUT_MS);
		clean = mw12_disable_write(n);
		if (!ret)
			ret = clean;
		if (!ret)
			ret = mw12_verify_erased(n, address);
		if (ret) {
			n->faulted = true;
			break;
		}
		address += MW12_NOR_ERASE_SIZE;
		left -= MW12_NOR_ERASE_SIZE;
		cond_resched();
	}
	if (ret)
		instr->fail_addr = address;
	mutex_unlock(&n->lock);
	return ret;
}

static void mw12_release(struct mw12_nor *n)
{
	if (n->base) {
		/* Preserve all SFCR fields except the two ordering bits we own. */
		u32 value = __raw_readl(n->base + SFCR);

		mw12_deselect(n);
		__raw_writel((value & ~SFCR_ORDER) |
			     (n->saved_sfcr & SFCR_ORDER), n->base + SFCR);
		iounmap(n->base);
	}
	if (n->resource)
		release_mem_region(MW12_SPI_BASE, MW12_SPI_SIZE);
	kfree(n);
}

static int __init mw12_nor_init(void)
{
	u8 id[3], status;
	int ret;

	if (!of_machine_is_compatible("tenda,mw12-ram"))
		return -ENODEV;
	nor = kzalloc(sizeof(*nor), GFP_KERNEL);
	if (!nor)
		return -ENOMEM;
	mutex_init(&nor->lock);
	nor->resource = request_mem_region(MW12_SPI_BASE, MW12_SPI_SIZE,
					   "mw12-nor-private");
	if (!nor->resource) {
		ret = -EBUSY;
		goto fail;
	}
	nor->base = ioremap(MW12_SPI_BASE, MW12_SPI_SIZE);
	if (!nor->base) {
		ret = -ENOMEM;
		goto fail;
	}
	nor->saved_sfcr = __raw_readl(nor->base + SFCR);
	nor->saved_csr = __raw_readl(nor->base + SFCSR);
	ret = mw12_ctrl_ready(nor);
	if (ret)
		goto fail;
	__raw_writel(nor->saved_sfcr | SFCR_ORDER, nor->base + SFCR);
	mw12_deselect(nor);
	ret = mw12_xfer(nor, OP_RDID, 0, NULL, id, sizeof(id));
	if (ret)
		goto fail;
	nor->jedec = (u32)id[0] << 16 | (u32)id[1] << 8 | id[2];
	if (nor->jedec != 0xef4018 && nor->jedec != 0x684018) {
		pr_err("MW12 NOR: unsupported JEDEC %06x\n", nor->jedec);
		ret = -ENODEV;
		goto fail;
	}
	ret = mw12_read_status(nor, &status);
	if (ret)
		goto fail;
	if (status & SR_WIP) {
		ret = -EBUSY;
		goto fail;
	}
	if (!readonly) {
		parts[1].mask_flags = 0;
		parts[2].mask_flags = 0;
		parts[3].mask_flags = 0;
	}
	nor->mtd.name = "mw12-nor";
	nor->mtd.type = MTD_NORFLASH;
	nor->mtd.flags = MTD_CAP_NORFLASH;
	if (readonly)
		nor->mtd.flags &= ~MTD_WRITEABLE;
	nor->mtd.size = MW12_NOR_SIZE;
	nor->mtd.erasesize = MW12_NOR_ERASE_SIZE;
	nor->mtd.writesize = 1;
	nor->mtd.writebufsize = MW12_NOR_PAGE_SIZE;
	nor->mtd.owner = THIS_MODULE;
	nor->mtd.priv = nor;
	nor->mtd._read = mw12_mtd_read;
	nor->mtd._write = mw12_mtd_write;
	nor->mtd._erase = mw12_mtd_erase;
	ret = mtd_device_parse_register(&nor->mtd, no_parsers, NULL,
					parts, ARRAY_SIZE(parts));
	if (ret)
		goto fail;
	pr_info("MW12 NOR: %s JEDEC=%06x size=16MiB erase=64KiB readonly=%d SR1=%02x; boot/factory always RO\n",
		nor->jedec == 0xef4018 ? "W25Q128" : "BH25Q128",
		nor->jedec, readonly, status);
	return 0;
fail:
	mw12_release(nor);
	nor = NULL;
	return ret;
}

static void __exit mw12_nor_exit(void)
{
	mtd_device_unregister(&nor->mtd);
	mw12_release(nor);
}
module_init(mw12_nor_init);
module_exit(mw12_nor_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MW12 port; PIO based on Bert Vermeulen's GPL controller");
MODULE_DESCRIPTION("MW12 bounded private SPI NOR: W25Q128/BH25Q128, safe partitions");
MODULE_VERSION("mw12-nor-002");
