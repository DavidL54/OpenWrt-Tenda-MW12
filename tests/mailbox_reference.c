
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef struct { _Atomic int counter; } atomic_t;
#define ATOMIC_INIT(x) {x}
#define atomic_read(p) atomic_load(&(p)->counter)
#define atomic_set(p,v) atomic_store(&(p)->counter,(v))
#define atomic_inc(p) ((void)atomic_fetch_add(&(p)->counter,1))
#define atomic_dec(p) ((void)atomic_fetch_sub(&(p)->counter,1))
#define atomic_add(v,p) ((void)atomic_fetch_add(&(p)->counter,(v)))
#define BIT(n) (1U<<(n))
#define PAGE_SIZE 4096
#define REG_HMTFR 0x1cc
#define REG_HMBOX_0 0x1d0
#define REG_HMBOX_EXT0_8723B 0x1f0
#define H2C_MAX_MBOX 4
#define RTL8XXXU_DEBUG_H2C 0x800
#define le32_to_cpu(v) (v)
#define dev_info(dev,...) ((void)(dev))
#define MODULE_PARM_DESC(...)
#define module_param_cb(name,ops,arg,perm) static const void *keep_##name __attribute__((used))=(ops)
struct kernel_param {int unused;};
struct kernel_param_ops {int (*get)(char *,const struct kernel_param *);};
static int scnprintf(char *buf,int size,const char *fmt,...)
{
    va_list args;
    va_start(args,fmt);
    int r=vsnprintf(buf,(size_t)size,fmt,args);
    va_end(args);
    return r<size?r:size-1;
}
struct device {int unused;};
struct usb_device {struct device dev;};
struct rtl8xxxu_priv {struct usb_device *udev; int h2c_mutex; int next_mbox;};
struct h2c_cmd {union {struct {u32 data;} raw; struct {u32 data,ext;} raw_wide;};};
static void mutex_lock(int *p) {(void)p;}
static void mutex_unlock(int *p) {(void)p;}
static int rtl8xxxu_debug;
static int ready_at,reads,writes;
static u16 write_addresses[4];
static u32 write_values[4];
static u8 rtl8xxxu_read8(struct rtl8xxxu_priv *priv,u16 addr)
{
    assert(addr==REG_HMTFR);
    reads++;
    return ready_at && reads>=ready_at?0:BIT(priv->next_mbox);
}
static int rtl8xxxu_write32(struct rtl8xxxu_priv *priv,u16 addr,u32 value)
{
    (void)priv;
    assert(writes<4);
    write_addresses[writes]=addr;
    write_values[writes]=value;
    writes++;
    return 4;
}
/* Diagnostic counters + mailbox state guard candidate, 2026-11-23. Global module-lifetime counters.
 * No device pointer is retained by a getter. Getters perform no device I/O,
 * allocation, lock acquisition, reset, or counter clear. They are approximate
 * multi-counter snapshots; individual values are atomic, not transactional.
 * Unsigned event counters wrap modulo2^32. Gauges/last errnos print signed.
 */
static atomic_t obs_rx_start_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_stop_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_urb_alloc_total = ATOMIC_INIT(0);
static atomic_t obs_rx_urb_alloc_fail = ATOMIC_INIT(0);
static atomic_t obs_rx_pool_live = ATOMIC_INIT(0);
static atomic_t obs_rx_free_total = ATOMIC_INIT(0);
static atomic_t obs_rx_free_complete_error = ATOMIC_INIT(0);
static atomic_t obs_rx_free_shutdown_queue = ATOMIC_INIT(0);
static atomic_t obs_rx_free_pending_drain = ATOMIC_INIT(0);
static atomic_t obs_rx_free_worker_fatal = ATOMIC_INIT(0);
static atomic_t obs_rx_pending = ATOMIC_INIT(0);
static atomic_t obs_rx_worker_local = ATOMIC_INIT(0);
static atomic_t obs_rx_inflight = ATOMIC_INIT(0);
static atomic_t obs_rx_queue_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_schedule_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_worker_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_worker_retry_enomem = ATOMIC_INIT(0);
static atomic_t obs_rx_worker_retry_eagain = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_skb_alloc_fail = ATOMIC_INIT(0);
static atomic_t obs_rx_usb_submit_calls = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_ok = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_errors = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_enomem = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_eagain = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_other = ATOMIC_INIT(0);
static atomic_t obs_rx_submit_last_errno = ATOMIC_INIT(0);
static atomic_t obs_rx_complete_total = ATOMIC_INIT(0);
static atomic_t obs_rx_complete_ok = ATOMIC_INIT(0);
static atomic_t obs_rx_complete_errors = ATOMIC_INIT(0);
static atomic_t obs_rx_complete_errors_running = ATOMIC_INIT(0);
static atomic_t obs_rx_complete_errors_shutdown = ATOMIC_INIT(0);
static atomic_t obs_rx_complete_last_errno = ATOMIC_INIT(0);
static atomic_t obs_rx_err_enoent = ATOMIC_INIT(0);
static atomic_t obs_rx_err_econnreset = ATOMIC_INIT(0);
static atomic_t obs_rx_err_eshutdown = ATOMIC_INIT(0);
static atomic_t obs_rx_err_enodev = ATOMIC_INIT(0);
static atomic_t obs_rx_err_eproto = ATOMIC_INIT(0);
static atomic_t obs_rx_err_eilseq = ATOMIC_INIT(0);
static atomic_t obs_rx_err_etime = ATOMIC_INIT(0);
static atomic_t obs_rx_err_etimedout = ATOMIC_INIT(0);
static atomic_t obs_rx_err_eoverflow = ATOMIC_INIT(0);
static atomic_t obs_rx_err_epipe = ATOMIC_INIT(0);
static atomic_t obs_rx_err_other = ATOMIC_INIT(0);
static atomic_t obs_h2c_calls = ATOMIC_INIT(0);
static atomic_t obs_h2c_active = ATOMIC_INIT(0);
static atomic_t obs_h2c_polls = ATOMIC_INIT(0);
static atomic_t obs_h2c_busy_polls = ATOMIC_INIT(0);
static atomic_t obs_h2c_all_polls_busy = ATOMIC_INIT(0);
static atomic_t obs_h2c_returned_ebusy = ATOMIC_INIT(0);
static atomic_t obs_h2c_proceeds_while_busy = ATOMIC_INIT(0);
static atomic_t obs_control_read_errors = ATOMIC_INIT(0);
static atomic_t obs_control_read_short = ATOMIC_INIT(0);
static atomic_t obs_control_write_errors = ATOMIC_INIT(0);
static atomic_t obs_control_write_short = ATOMIC_INIT(0);
static atomic_t obs_control_last_read_status = ATOMIC_INIT(0);
static atomic_t obs_control_last_read_addr = ATOMIC_INIT(0);
static atomic_t obs_control_last_write_status = ATOMIC_INIT(0);
static atomic_t obs_control_last_write_addr = ATOMIC_INIT(0);
static atomic_t obs_mbox_read_errors = ATOMIC_INIT(0);
static atomic_t obs_mbox_read_short = ATOMIC_INIT(0);
static atomic_t obs_mbox_write_errors = ATOMIC_INIT(0);
static atomic_t obs_mbox_write_short = ATOMIC_INIT(0);

static bool mw12_obs_mbox_write_addr(u16 addr)
{
    return (addr >= REG_HMBOX_0 && addr < REG_HMBOX_0 + 16) ||
           (addr >= REG_HMBOX_EXT0_8723B && addr < REG_HMBOX_EXT0_8723B + 16);
}

static void mw12_obs_read_status(u16 addr, int actual, int expected)
{
    if (actual == expected)
        return;
    atomic_inc(actual < 0 ? &obs_control_read_errors : &obs_control_read_short);
    atomic_set(&obs_control_last_read_status, actual);
    atomic_set(&obs_control_last_read_addr, addr);
    if (addr == REG_HMTFR)
        atomic_inc(actual < 0 ? &obs_mbox_read_errors : &obs_mbox_read_short);
}

static void mw12_obs_write_status(u16 addr, int actual, int expected)
{
    if (actual == expected)
        return;
    atomic_inc(actual < 0 ? &obs_control_write_errors : &obs_control_write_short);
    atomic_set(&obs_control_last_write_status, actual);
    atomic_set(&obs_control_last_write_addr, addr);
    if (mw12_obs_mbox_write_addr(addr))
        atomic_inc(actual < 0 ? &obs_mbox_write_errors : &obs_mbox_write_short);
}

static void mw12_obs_complete_errno(int status)
{
    atomic_t *counter;
    switch (status) {
    case -ENOENT: counter = &obs_rx_err_enoent; break;
    case -ECONNRESET: counter = &obs_rx_err_econnreset; break;
    case -ESHUTDOWN: counter = &obs_rx_err_eshutdown; break;
    case -ENODEV: counter = &obs_rx_err_enodev; break;
    case -EPROTO: counter = &obs_rx_err_eproto; break;
    case -EILSEQ: counter = &obs_rx_err_eilseq; break;
    case -ETIME: counter = &obs_rx_err_etime; break;
    case -ETIMEDOUT: counter = &obs_rx_err_etimedout; break;
    case -EOVERFLOW: counter = &obs_rx_err_eoverflow; break;
    case -EPIPE: counter = &obs_rx_err_epipe; break;
    default: counter = &obs_rx_err_other; break;
    }
    atomic_inc(counter);
    atomic_set(&obs_rx_complete_last_errno, status);
}

static int mw12_rx_observer_get(char *buffer, const struct kernel_param *kp)
{
    int used = 0;
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_start_calls=%u ", (unsigned int)atomic_read(&obs_rx_start_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_stop_calls=%u ", (unsigned int)atomic_read(&obs_rx_stop_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_urb_alloc_total=%u ", (unsigned int)atomic_read(&obs_rx_urb_alloc_total));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_urb_alloc_fail=%u ", (unsigned int)atomic_read(&obs_rx_urb_alloc_fail));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_pool_live=%d ", atomic_read(&obs_rx_pool_live));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_free_total=%u ", (unsigned int)atomic_read(&obs_rx_free_total));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_free_complete_error=%u ", (unsigned int)atomic_read(&obs_rx_free_complete_error));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_free_shutdown_queue=%u ", (unsigned int)atomic_read(&obs_rx_free_shutdown_queue));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_free_pending_drain=%u ", (unsigned int)atomic_read(&obs_rx_free_pending_drain));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_free_worker_fatal=%u ", (unsigned int)atomic_read(&obs_rx_free_worker_fatal));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_pending=%d ", atomic_read(&obs_rx_pending));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_worker_local=%d ", atomic_read(&obs_rx_worker_local));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_inflight=%d ", atomic_read(&obs_rx_inflight));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_queue_calls=%u ", (unsigned int)atomic_read(&obs_rx_queue_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_schedule_calls=%u ", (unsigned int)atomic_read(&obs_rx_schedule_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_worker_calls=%u ", (unsigned int)atomic_read(&obs_rx_worker_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_worker_retry_enomem=%u ", (unsigned int)atomic_read(&obs_rx_worker_retry_enomem));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_worker_retry_eagain=%u ", (unsigned int)atomic_read(&obs_rx_worker_retry_eagain));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_calls=%u ", (unsigned int)atomic_read(&obs_rx_submit_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_skb_alloc_fail=%u ", (unsigned int)atomic_read(&obs_rx_skb_alloc_fail));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_usb_submit_calls=%u ", (unsigned int)atomic_read(&obs_rx_usb_submit_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_ok=%u ", (unsigned int)atomic_read(&obs_rx_submit_ok));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_errors=%u ", (unsigned int)atomic_read(&obs_rx_submit_errors));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_enomem=%u ", (unsigned int)atomic_read(&obs_rx_submit_enomem));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_eagain=%u ", (unsigned int)atomic_read(&obs_rx_submit_eagain));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_other=%u ", (unsigned int)atomic_read(&obs_rx_submit_other));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_submit_last_errno=%d ", atomic_read(&obs_rx_submit_last_errno));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_complete_total=%u ", (unsigned int)atomic_read(&obs_rx_complete_total));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_complete_ok=%u ", (unsigned int)atomic_read(&obs_rx_complete_ok));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_complete_errors=%u ", (unsigned int)atomic_read(&obs_rx_complete_errors));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_complete_errors_running=%u ", (unsigned int)atomic_read(&obs_rx_complete_errors_running));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_complete_errors_shutdown=%u ", (unsigned int)atomic_read(&obs_rx_complete_errors_shutdown));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_complete_last_errno=%d ", atomic_read(&obs_rx_complete_last_errno));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_enoent=%u ", (unsigned int)atomic_read(&obs_rx_err_enoent));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_econnreset=%u ", (unsigned int)atomic_read(&obs_rx_err_econnreset));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_eshutdown=%u ", (unsigned int)atomic_read(&obs_rx_err_eshutdown));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_enodev=%u ", (unsigned int)atomic_read(&obs_rx_err_enodev));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_eproto=%u ", (unsigned int)atomic_read(&obs_rx_err_eproto));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_eilseq=%u ", (unsigned int)atomic_read(&obs_rx_err_eilseq));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_etime=%u ", (unsigned int)atomic_read(&obs_rx_err_etime));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_etimedout=%u ", (unsigned int)atomic_read(&obs_rx_err_etimedout));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_eoverflow=%u ", (unsigned int)atomic_read(&obs_rx_err_eoverflow));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_epipe=%u ", (unsigned int)atomic_read(&obs_rx_err_epipe));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "rx_err_other=%u ", (unsigned int)atomic_read(&obs_rx_err_other));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "\n");
    return used;
}
static const struct kernel_param_ops mw12_rx_observer_ops = { .get = mw12_rx_observer_get };
module_param_cb(mw12_rx_observer, &mw12_rx_observer_ops, NULL, 0444);
MODULE_PARM_DESC(mw12_rx_observer, "Read-only observation-only module-lifetime rx software counters; no device I/O");

static int mw12_h2c_observer_get(char *buffer, const struct kernel_param *kp)
{
    int used = 0;
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_calls=%u ", (unsigned int)atomic_read(&obs_h2c_calls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_active=%d ", atomic_read(&obs_h2c_active));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_polls=%u ", (unsigned int)atomic_read(&obs_h2c_polls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_busy_polls=%u ", (unsigned int)atomic_read(&obs_h2c_busy_polls));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_all_polls_busy=%u ", (unsigned int)atomic_read(&obs_h2c_all_polls_busy));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_returned_ebusy=%u ", (unsigned int)atomic_read(&obs_h2c_returned_ebusy));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "h2c_proceeds_while_busy=%u ", (unsigned int)atomic_read(&obs_h2c_proceeds_while_busy));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "\n");
    return used;
}
static const struct kernel_param_ops mw12_h2c_observer_ops = { .get = mw12_h2c_observer_get };
module_param_cb(mw12_h2c_observer, &mw12_h2c_observer_ops, NULL, 0444);
MODULE_PARM_DESC(mw12_h2c_observer, "Read-only observation-only module-lifetime h2c software counters; no device I/O");

static int mw12_control_observer_get(char *buffer, const struct kernel_param *kp)
{
    int used = 0;
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_read_errors=%u ", (unsigned int)atomic_read(&obs_control_read_errors));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_read_short=%u ", (unsigned int)atomic_read(&obs_control_read_short));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_write_errors=%u ", (unsigned int)atomic_read(&obs_control_write_errors));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_write_short=%u ", (unsigned int)atomic_read(&obs_control_write_short));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_last_read_status=%d ", atomic_read(&obs_control_last_read_status));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_last_read_addr=%u ", (unsigned int)atomic_read(&obs_control_last_read_addr));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_last_write_status=%d ", atomic_read(&obs_control_last_write_status));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "control_last_write_addr=%u ", (unsigned int)atomic_read(&obs_control_last_write_addr));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "mbox_read_errors=%u ", (unsigned int)atomic_read(&obs_mbox_read_errors));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "mbox_read_short=%u ", (unsigned int)atomic_read(&obs_mbox_read_short));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "mbox_write_errors=%u ", (unsigned int)atomic_read(&obs_mbox_write_errors));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "mbox_write_short=%u ", (unsigned int)atomic_read(&obs_mbox_write_short));
    used += scnprintf(buffer + used, PAGE_SIZE - used, "\n");
    return used;
}
static const struct kernel_param_ops mw12_control_observer_ops = { .get = mw12_control_observer_get };
module_param_cb(mw12_control_observer, &mw12_control_observer_ops, NULL, 0444);
MODULE_PARM_DESC(mw12_control_observer, "Read-only observation-only module-lifetime control software counters; no device I/O");


int
rtl8xxxu_gen2_h2c_cmd(struct rtl8xxxu_priv *priv, struct h2c_cmd *h2c, int len)
{
	struct device *dev = &priv->udev->dev;
	int mbox_nr, retry, retval = 0;
	int mbox_reg, mbox_ext_reg;
	u8 val8;
	unsigned int obs_polls = 0, obs_busy_polls = 0;
	bool obs_ready = false;

	atomic_inc(&obs_h2c_calls);
	mutex_lock(&priv->h2c_mutex);
	atomic_inc(&obs_h2c_active);

	mbox_nr = priv->next_mbox;
	mbox_reg = REG_HMBOX_0 + (mbox_nr * 4);
	mbox_ext_reg = REG_HMBOX_EXT0_8723B + (mbox_nr * 4);

	/*
	 * MBOX ready?
	 */
	retry = 100;
	do {
		val8 = rtl8xxxu_read8(priv, REG_HMTFR);
		obs_polls++;
		if (!(val8 & BIT(mbox_nr))) {
			obs_ready = true;
			break;
		}
		obs_busy_polls++;
	} while (retry--);

	atomic_add(obs_polls, &obs_h2c_polls);
	atomic_add(obs_busy_polls, &obs_h2c_busy_polls);
	if (!obs_ready)
		atomic_inc(&obs_h2c_all_polls_busy);

	/* Preserve the101-read limit; test mailbox state, not the decremented counter. */
	if (val8 & BIT(mbox_nr)) {
		atomic_inc(&obs_h2c_returned_ebusy);
		dev_info(dev, "%s: Mailbox busy\n", __func__);
		retval = -EBUSY;
		goto error;
	}

	/*
	 * Need to swap as it's being swapped again by rtl8xxxu_write16/32()
	 */
	if (!obs_ready)
		atomic_inc(&obs_h2c_proceeds_while_busy);
	if (len > sizeof(u32)) {
		rtl8xxxu_write32(priv, mbox_ext_reg,
				 le32_to_cpu(h2c->raw_wide.ext));
		if (rtl8xxxu_debug & RTL8XXXU_DEBUG_H2C)
			dev_info(dev, "H2C_EXT %08x\n",
				 le32_to_cpu(h2c->raw_wide.ext));
	}
	rtl8xxxu_write32(priv, mbox_reg, le32_to_cpu(h2c->raw.data));
	if (rtl8xxxu_debug & RTL8XXXU_DEBUG_H2C)
		dev_info(dev, "H2C %08x\n", le32_to_cpu(h2c->raw.data));

	priv->next_mbox = (mbox_nr + 1) % H2C_MAX_MBOX;

error:
	atomic_dec(&obs_h2c_active);
	mutex_unlock(&priv->h2c_mutex);
	return retval;
}
int main(void)
{
    struct usb_device usb={0};
    struct rtl8xxxu_priv priv={.udev=&usb};
    struct h2c_cmd cmd={.raw_wide={.data=0x12345678,.ext=0x87654321}};
    int cases[]={1,2,99,100,101,0};
    int tested=0;
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++)
      for(int len=4;len<=8;len+=4)
        for(int slot=0;slot<4;slot++) {
            ready_at=cases[i]; reads=writes=0; priv.next_mbox=slot;
            atomic_set(&obs_h2c_calls,0); atomic_set(&obs_h2c_active,0);
            atomic_set(&obs_h2c_polls,0); atomic_set(&obs_h2c_busy_polls,0);
            atomic_set(&obs_h2c_all_polls_busy,0);
            atomic_set(&obs_h2c_returned_ebusy,0);
            atomic_set(&obs_h2c_proceeds_while_busy,0);
            int ret=rtl8xxxu_gen2_h2c_cmd(&priv,&cmd,len);
            assert(reads==(ready_at?ready_at:101));
            assert(atomic_read(&obs_h2c_calls)==1 && !atomic_read(&obs_h2c_active));
            assert(atomic_read(&obs_h2c_polls)==reads);
            assert(!atomic_read(&obs_h2c_proceeds_while_busy));
            if(!ready_at) {
                assert(ret==-EBUSY && !writes && priv.next_mbox==slot);
                assert(atomic_read(&obs_h2c_all_polls_busy)==1);
                assert(atomic_read(&obs_h2c_returned_ebusy)==1);
            } else {
                assert(!ret && writes==(len>4?2:1));
                assert(priv.next_mbox==(slot+1)%4);
                assert(!atomic_read(&obs_h2c_all_polls_busy));
                assert(!atomic_read(&obs_h2c_returned_ebusy));
                int n=0;
                if(len>4) {
                    assert(write_addresses[n]==REG_HMBOX_EXT0_8723B+4*slot);
                    assert(write_values[n++]==0x87654321);
                }
                assert(write_addresses[n]==REG_HMBOX_0+4*slot);
                assert(write_values[n]==0x12345678);
            }
            char a[PAGE_SIZE],b[PAGE_SIZE];
            int before_reads=reads,before_writes=writes;
            int n1=mw12_h2c_observer_get(a,0),n2=mw12_h2c_observer_get(b,0);
            assert(n1>0 && n1<PAGE_SIZE && n1==n2 && !strcmp(a,b));
            assert(reads==before_reads && writes==before_writes);
            tested++;
        }
    assert(tested==48);
    mw12_obs_read_status(REG_HMTFR,-ETIMEDOUT,1);
    mw12_obs_read_status(REG_HMTFR,0,1);
    mw12_obs_write_status(REG_HMBOX_0,-EPIPE,4);
    mw12_obs_write_status(REG_HMBOX_EXT0_8723B,2,4);
    mw12_obs_complete_errno(-EIO);
    assert(atomic_read(&obs_mbox_read_errors)==1 && atomic_read(&obs_mbox_read_short)==1);
    assert(atomic_read(&obs_mbox_write_errors)==1 && atomic_read(&obs_mbox_write_short)==1);
    assert(atomic_read(&obs_rx_err_other)==1);
    puts("PASS48 mailbox cases: never write when busy; ready at101 succeeds; all slots/4-and8-byte payloads preserved; getters have no I/O");
    return 0;
}
