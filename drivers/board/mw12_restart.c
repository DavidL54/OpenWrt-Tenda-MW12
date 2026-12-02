// SPDX-License-Identifier: GPL-2.0-only
/* Offline candidate: native restart handler for the exact MW12 RAM-board DT.
 * Loading only registers the handler; register writes occur at kernel restart.
 * Sequence matches the MW12 U-Boot reset_all and the validated upgrade helper.
 */
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/reboot.h>

#define MW12_RESET_PHYS 0x18003268
#define MW12_RESET_SIZE 4

static void __iomem *mw12_reset_reg;
static bool mw12_reset_registered;
module_param_named(registered, mw12_reset_registered, bool, 0444);
MODULE_PARM_DESC(registered, "Native restart handler registered; read-only, no reset trigger");

static int mw12_restart(struct notifier_block *nb, unsigned long mode, void *cmd)
{
	/* Atomic restart context, after device_shutdown/syscore_shutdown.
	 * Native-endian raw MMIO intentionally matches the verified U-Boot
	 * and helper writes; byte order must not depend on generic bus helpers.
	 */
	pr_emerg("MW12: native hardware restart requested\n");
	__raw_writel(0, mw12_reset_reg);
	wmb();
	__raw_writel(0x80000000, mw12_reset_reg);
	wmb();
	mdelay(100);
	pr_emerg("MW12: hardware restart did not occur\n");
	return NOTIFY_DONE;
}

static struct notifier_block mw12_restart_nb = {
	.notifier_call = mw12_restart,
	.priority = 128,
};

static int __init mw12_restart_init(void)
{
	int ret;

	if (!of_machine_is_compatible("tenda,mw12-ram") ||
	    !of_machine_is_compatible("realtek,rtl9607c-soc"))
		return -ENODEV;
	if (!request_mem_region(MW12_RESET_PHYS, MW12_RESET_SIZE, "mw12-restart"))
		return -EBUSY;
	mw12_reset_reg = ioremap(MW12_RESET_PHYS, MW12_RESET_SIZE);
	if (!mw12_reset_reg) {
		ret = -ENOMEM;
		goto release;
	}
	ret = register_restart_handler(&mw12_restart_nb);
	if (ret)
		goto unmap;
	mw12_reset_registered = true;
	pr_info("MW12: native restart handler registered; no reset performed\n");
	return 0;

unmap:
	iounmap(mw12_reset_reg);
	mw12_reset_reg = NULL;
release:
	release_mem_region(MW12_RESET_PHYS, MW12_RESET_SIZE);
	return ret;
}

static void __exit mw12_restart_exit(void)
{
	unregister_restart_handler(&mw12_restart_nb);
	mw12_reset_registered = false;
	iounmap(mw12_reset_reg);
	mw12_reset_reg = NULL;
	release_mem_region(MW12_RESET_PHYS, MW12_RESET_SIZE);
}

module_init(mw12_restart_init);
module_exit(mw12_restart_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MW12 RTL9607C native kernel restart handler (candidate)");
