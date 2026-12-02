#!/usr/bin/env python3
"""Compile the actual restart source against host stubs; never touch MMIO/kernel."""
import datetime
import hashlib
import json
from pathlib import Path
import subprocess

HERE=Path(__file__).resolve().parent
source=(HERE/'mw12_restart.c').read_text()
body='\n'.join(x for x in source.splitlines() if not x.startswith('#include'))
pre=r'''
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define __iomem
#define __init
#define __exit
#define module_param_named(...)
#define MODULE_PARM_DESC(...)
#define module_init(...)
#define module_exit(...)
#define MODULE_LICENSE(...)
#define MODULE_DESCRIPTION(...)
#define pr_info(...) ((void)0)
#define pr_emerg(...) ((void)0)
#define NOTIFY_DONE 0
struct notifier_block {int (*notifier_call)(struct notifier_block *,unsigned long,void *);int priority;};
struct resource {int unused;};
enum op {RESERVE,MAP,REGISTER,UNREGISTER,UNMAP,RELEASE,WRITE,BARRIER,DELAY};
static struct {enum op op;uint32_t value;} events[32];
static int n,board_ok,soc_ok,reserve_fail,map_fail,register_fail,registered;
static uint32_t fake_register;
static struct resource fake_resource;
static void event(enum op op,uint32_t value) {assert(n<32);events[n].op=op;events[n++].value=value;}
static int of_machine_is_compatible(const char *s)
{
 if(!strcmp(s,"tenda,mw12-ram"))return board_ok;
 assert(!strcmp(s,"realtek,rtl9607c-soc"));return soc_ok;
}
static struct resource *request_mem_region(unsigned long p,unsigned long s,const char *name)
{
 assert(p==0x18003268 && s==4 && !strcmp(name,"mw12-restart"));
 event(RESERVE,0);return reserve_fail?NULL:&fake_resource;
}
static void release_mem_region(unsigned long p,unsigned long s)
{assert(p==0x18003268 && s==4);event(RELEASE,0);}
static void *ioremap(unsigned long p,unsigned long s)
{assert(p==0x18003268 && s==4);event(MAP,0);return map_fail?NULL:&fake_register;}
static void iounmap(void *p) {assert(p==&fake_register);event(UNMAP,0);}
static int register_restart_handler(struct notifier_block *b)
{assert(b->notifier_call && b->priority==128);event(REGISTER,0);if(register_fail)return -EINVAL;registered=1;return 0;}
static int unregister_restart_handler(struct notifier_block *b)
{assert(b->notifier_call && registered);registered=0;event(UNREGISTER,0);return 0;}
static void __raw_writel(uint32_t value,void *p)
{assert(p==&fake_register && registered);event(WRITE,value);}
static void wmb(void) {event(BARRIER,0);}
static void mdelay(unsigned long value) {event(DELAY,value);}
'''
tests=r'''
static void fixture(void)
{
 assert(!registered);
 n=0;board_ok=soc_ok=1;reserve_fail=map_fail=register_fail=0;
 mw12_reset_reg=NULL;mw12_reset_registered=false;
}
int main(void)
{
 fixture();board_ok=0;assert(mw12_restart_init()==-ENODEV && !n);
 fixture();soc_ok=0;assert(mw12_restart_init()==-ENODEV && !n);
 fixture();reserve_fail=1;assert(mw12_restart_init()==-EBUSY && n==1);
 fixture();map_fail=1;assert(mw12_restart_init()==-ENOMEM && n==3);
 assert(events[2].op==RELEASE && !mw12_reset_reg && !registered);
 fixture();register_fail=1;assert(mw12_restart_init()==-EINVAL && n==5);
 assert(events[3].op==UNMAP && events[4].op==RELEASE && !mw12_reset_reg && !registered);
 fixture();assert(!mw12_restart_init() && n==3 && registered && mw12_reset_registered);
 assert(events[0].op==RESERVE && events[1].op==MAP && events[2].op==REGISTER);
 mw12_restart_exit();assert(!registered && !mw12_reset_registered && !mw12_reset_reg);
 assert(n==6 && events[3].op==UNREGISTER && events[4].op==UNMAP && events[5].op==RELEASE);
 fixture();assert(!mw12_restart_init());n=0;
 assert(mw12_restart_nb.notifier_call(&mw12_restart_nb,0,NULL)==NOTIFY_DONE);
 assert(n==5 && events[0].op==WRITE && events[0].value==0);
 assert(events[1].op==BARRIER && events[2].op==WRITE && events[2].value==0x80000000);
 assert(events[3].op==BARRIER && events[4].op==DELAY && events[4].value==100);
 mw12_restart_exit();
 puts("PASS restart source with host stubs: board guards, reservation/map/registration failures, no MMIO on init/exit, ordered atomic reset writes, cleanup; no real reset executed");
 return 0;
}
'''
harness=HERE/'restart-test.c'
harness.write_text(pre+body+tests)
operations=[]
for label,args in [('compile',['cc','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-parameter',str(harness),'-o',str(HERE/'restart-test')]),('run',[str(HERE/'restart-test')])]:
    result=subprocess.run(args,capture_output=True,timeout=30)
    (HERE/('restart-test-'+label+'.stdout')).write_bytes(result.stdout)
    (HERE/('restart-test-'+label+'.stderr')).write_bytes(result.stderr)
    operations.append({'label':label,'returncode':result.returncode})
    assert result.returncode==0,(label,result.stderr.decode())
receipt={'status':'PASS_HOST_STUBS_ONLY_NO_MMIO_NO_KERNEL_TARGET_EXECUTION','utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'source_sha256':hashlib.sha256(source.encode()).hexdigest(),'harness_sha256':hashlib.sha256(harness.read_bytes()).hexdigest(),'operations':operations,'hardware_validation':False}
(HERE/'restart-test-result.json').write_text(json.dumps(receipt,indent=2)+'\n')
print((HERE/'restart-test-run.stdout').read_text())
