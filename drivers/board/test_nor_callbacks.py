#!/usr/bin/env python3
"""Exercise unchanged mutation callbacks against a host NOR model, no hardware."""
from pathlib import Path
import hashlib,json,re,subprocess
root=Path(__file__).resolve().parent
src=(root/'mw12_nor.c').read_text()
names=['mw12_read_status','mw12_enable_write','mw12_disable_write','mw12_mtd_write','mw12_verify_erased','mw12_mtd_erase']
def function(name):
 start=re.search(r'^static int '+name+r'\(',src,re.M).start()
 brace=src.index('{',start);end=brace+1;depth=1
 while depth:
  depth+=(src[end]=='{')-(src[end]=='}');end+=1
 return src[start:end]
body='\n\n'.join(function(n) for n in names)
enum=re.search(r'enum mw12_opcode \{.*?\n\};',src,re.S).group()
prefix=r'''
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "../mw12_nor_policy.h"
typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;
typedef unsigned char u_char;
typedef long long loff_t;
#define BIT(n) (1U << (n))
#define SR_WIP BIT(0)
#define SR_WEL BIT(1)
#define U32_MAX UINT32_MAX
#define MTD_FAIL_ADDR_UNKNOWN UINT64_MAX
#define PROGRAM_TIMEOUT_MS 1000
#define ERASE_TIMEOUT_MS 10000
#define min_t(t,a,b) ((t)(a)<(t)(b)?(t)(a):(t)(b))
struct mtd_info { void *priv; u64 size; };
struct erase_info { u64 addr,len,fail_addr; };
struct mw12_nor { int lock; bool faulted; u32 jedec; };
static bool readonly;
static u8 flash[MW12_NOR_SIZE],sr1,sr2,sr3;
static unsigned int operations[256], page_lengths[8], pages;
static bool fail_wren, fail_program_verify, fail_erase_verify;
static int wait_error;
static int mutex_lock_interruptible(int *lock) { (void)lock; return 0; }
static void mutex_unlock(int *lock) { (void)lock; }
static void cond_resched(void) {}
static void *memchr_inv(const void *p,int c,size_t n) {
 const u8 *b=p;while(n--) {if(*b!=(u8)c)return (void*)b;++b;}return NULL;
}
static int mw12_wait_wip(struct mw12_nor *n,unsigned int timeout) {
 (void)n;(void)timeout;return wait_error;
}
'''
model=r'''
static int mw12_xfer(struct mw12_nor *n,enum mw12_opcode op,u32 addr,
 const u8 *tx,u8 *rx,size_t len) {
 (void)n;++operations[op];
 switch(op) {
 case OP_RDSR: *rx=sr1;return 0;
 case OP_RDSR2: *rx=sr2;return 0;
 case OP_RDSR3: *rx=sr3;return 0;
 case OP_WREN: sr1|=SR_WEL;return fail_wren?-ETIMEDOUT:0;
 case OP_WRDI: sr1&=~SR_WEL;return 0;
 case OP_READ: memcpy(rx,flash+addr,len);return 0;
 case OP_PP:
  assert(sr1&SR_WEL);assert(len<=256);assert((addr&255)+len<=256);
  assert(mw12_nor_range_writable(addr,len));
  assert(pages<8);page_lengths[pages++]=len;
  for(size_t i=0;i<len;++i) flash[addr+i]&=tx[i];
  if(fail_program_verify)flash[addr]^=1;
  sr1&=~SR_WEL;return 0;
 case OP_ERASE64K:
  assert(sr1&SR_WEL);assert(!(addr&65535));
  assert(mw12_nor_range_writable(addr,65536));
  memset(flash+addr,255,65536);
  if(fail_erase_verify)flash[addr+32768]=0;
  sr1&=~SR_WEL;return 0;
 default: assert(0);return -EINVAL;
 }
}
'''
tests=r'''
static void reset(struct mw12_nor *n) {
 memset(n,0,sizeof(*n));n->jedec=0x684018;
 memset(operations,0,sizeof(operations));memset(flash,255,sizeof(flash));
 sr1=sr2=sr3=0;pages=0;readonly=false;
 fail_wren=fail_program_verify=fail_erase_verify=false;wait_error=0;
}
static void no_commands(void) {for(unsigned i=0;i<256;++i)assert(!operations[i]);}
int main(void) {
 struct mw12_nor n;struct mtd_info m={.priv=&n,.size=MW12_NOR_SIZE};
 struct erase_info e={.addr=0x50000,.len=65536};
 size_t done;u8 data[300];int ret;
 memset(data,0xa5,sizeof(data));
 reset(&n);readonly=true;
 assert(mw12_mtd_write(&m,0x50000,sizeof(data),&done,data)==-EROFS);
 assert(!done);assert(mw12_mtd_erase(&m,&e)==-EROFS);no_commands();
 reset(&n);
 assert(mw12_mtd_write(&m,0x4ffff,2,&done,data)==-EROFS);no_commands();
 assert(mw12_mtd_write(&m,0xe8ffff,2,&done,data)==-EROFS);no_commands();
 assert(mw12_mtd_write(&m,0xeaffff,2,&done,data)==-EROFS);no_commands();
 assert(mw12_mtd_write(&m,-1,1,&done,data)==-EINVAL);no_commands();
 e.addr=0;assert(mw12_mtd_erase(&m,&e)==-EROFS);no_commands();
 e.addr=0x50001;assert(mw12_mtd_erase(&m,&e)==-EINVAL);no_commands();
 for(unsigned bit=2;bit<=6;++bit) {
  reset(&n);sr1=BIT(bit);e.addr=0x50000;
  assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-EACCES);
  assert(mw12_mtd_erase(&m,&e)==-EACCES);assert(!operations[OP_WREN]);
 }
 for(unsigned bit=2;bit<=7;++bit)if(bit==2||bit>=6) {
  reset(&n);sr2=BIT(bit);
  assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-EACCES);
  assert(!operations[OP_WREN]);
 }
 reset(&n);n.jedec=0xef4018;sr3=4;
 assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-EACCES);
 assert(!operations[OP_WREN]);
 reset(&n);
 ret=mw12_mtd_write(&m,0x500f0,sizeof(data),&done,data);
 assert(!ret&&done==sizeof(data));assert(!memcmp(flash+0x500f0,data,sizeof(data)));
 assert(pages==3&&page_lengths[0]==16&&page_lengths[1]==256&&page_lengths[2]==28);
 assert(operations[OP_WREN]==3&&operations[OP_PP]==3&&operations[OP_WRDI]==3);
 reset(&n);fail_wren=true;
 assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-ETIMEDOUT);
 assert(n.faulted&&!done&&operations[OP_WRDI]==1&&!operations[OP_PP]);
 reset(&n);fail_program_verify=true;
 assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-EIO);
 assert(n.faulted&&!done&&operations[OP_WRDI]==1);
 assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-EIO);
 assert(operations[OP_WREN]==1);
 reset(&n);memset(flash+0x50000,0,65536);e.addr=0x50000;
 assert(!mw12_mtd_erase(&m,&e));
 assert(operations[OP_WREN]==1&&operations[OP_ERASE64K]==1);
 assert(operations[OP_READ]==256&&operations[OP_WRDI]==1);
 reset(&n);e.addr=0x50000;fail_erase_verify=true;
 assert(mw12_mtd_erase(&m,&e)==-EIO);
 assert(n.faulted&&e.fail_addr==0x50000);
 reset(&n);wait_error=-ETIMEDOUT;
 assert(mw12_mtd_write(&m,0x50000,1,&done,data)==-ETIMEDOUT);
 assert(!operations[OP_WREN]);
 puts("NOR real mutation callbacks passed: RO/ranges/BP/CMP/SUS/WPS, page splits, verify failures and partial-WREN cleanup");
 return 0;
}
'''
out=root/'build-tests';out.mkdir(exist_ok=True)
(out/'callbacks-under-test.inc').write_text(body+'\n')
(out/'callbacks-model.c').write_text(prefix+enum+'\n'+model+'\n'+body+'\n'+tests)
cmd=['cc','-std=c11','-O2','-Wall','-Wextra','-Werror',str(out/'callbacks-model.c'),'-o',str(out/'callbacks-model')]
subprocess.run(cmd,check=True)
r=subprocess.run([str(out/'callbacks-model')],check=True,text=True,capture_output=True)
print(r.stdout,end='')
(out/'callbacks-results.json').write_text(json.dumps({'status':'passed','source_sha256':hashlib.sha256(src.encode()).hexdigest(),'callback_sha256':hashlib.sha256(body.encode()).hexdigest(),'functions':names,'result':r.stdout,'scope':'Unchanged callback bodies, mocked PIO/MTD environment; no MMIO or hardware behavior established.'},indent=2)+'\n')
