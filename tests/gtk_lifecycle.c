#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;
#define ETH_ALEN 6
#define BIT(x) (1UL<<(x))
#define NL80211_IFTYPE_AP 3
#define IEEE80211_KEY_FLAG_PAIRWISE BIT(0)
#define IEEE80211_KEY_FLAG_SW_MGMT_TX BIT(1)
#define IEEE80211_KEY_FLAG_GENERATE_MMIC BIT(2)
#define IEEE80211_KEY_FLAG_GENERATE_IV BIT(3)
#define WLAN_CIPHER_SUITE_WEP40 1
#define WLAN_CIPHER_SUITE_WEP104 2
#define WLAN_CIPHER_SUITE_CCMP 4
#define WLAN_CIPHER_SUITE_TKIP 3
#define REG_SECURITY_CFG 1
#define REG_CR 2
#define REG_CAM_WRITE 3
#define REG_CAM_CMD 4
#define CR_SECURITY_ENABLE 1
#define SEC_CFG_TX_SEC_ENABLE 1
#define SEC_CFG_TXBC_USE_DEFKEY 2
#define SEC_CFG_RX_SEC_ENABLE 4
#define SEC_CFG_RXBC_USE_DEFKEY 8
#define SEC_CFG_TX_USE_DEFKEY 16
#define SEC_CFG_RX_USE_DEFKEY 32
#define CAM_CMD_POLLING BIT(31)
#define CAM_CMD_WRITE BIT(16)
#define CAM_CMD_KEY_SHIFT 3
#define dev_dbg(...) ((void)0)
#define dev_warn(...) ((void)0)
struct device{int unused;};struct usb_device{struct device dev;};
struct rtl8xxxu_vif{u8 hw_key_idx;};
struct ieee80211_key_conf{unsigned keyidx,cipher,flags,hw_key_idx;};
struct ieee80211_sta{u8 addr[6];};
struct ieee80211_vif{struct rtl8xxxu_vif*drv_priv;int type;struct{u8 bssid[6];}bss_conf;};
struct fops{unsigned max_sec_cam_num;};
struct rtl8xxxu_priv{struct usb_device*udev;bool mw12_cal_valid;unsigned long cam_map[2];struct fops*fops;};
struct ieee80211_hw{struct rtl8xxxu_priv*priv;};
enum set_key_cmd{SET_KEY,DISABLE_KEY};
static bool mw12_swcrypto=false;
static unsigned find_first_zero_bit(unsigned long*m,unsigned n){for(unsigned i=0;i<n;i++)if(!(m[i/(8*sizeof(long))]&BIT(i%(8*sizeof(long)))))return i;return n;}
static void set_bit(unsigned i,unsigned long*m){m[i/(8*sizeof(long))]|=BIT(i%(8*sizeof(long)));}
static void clear_bit(unsigned i,unsigned long*m){m[i/(8*sizeof(long))]&=~BIT(i%(8*sizeof(long)));}
static bool present(unsigned i,unsigned long*m){return !!(m[i/(8*sizeof(long))]&BIT(i%(8*sizeof(long))));}
static void ether_addr_copy(u8*a,const u8*b){memcpy(a,b,6);}
static void rtl8xxxu_write8(struct rtl8xxxu_priv*p,int r,u8 v){(void)p;(void)r;(void)v;}
static void rtl8xxxu_write16(struct rtl8xxxu_priv*p,int r,u16 v){(void)p;(void)r;(void)v;}
static void rtl8xxxu_write32(struct rtl8xxxu_priv*p,int r,u32 v){(void)p;(void)r;(void)v;}
static u16 rtl8xxxu_read16(struct rtl8xxxu_priv*p,int r){(void)p;(void)r;return 0;}
static void rtl8xxxu_cam_write(struct rtl8xxxu_priv*p,struct ieee80211_key_conf*k,const u8*m){(void)p;(void)k;(void)m;}
#ifndef FUNCTIONS
#error Specify extracted source function file
#endif
#include FUNCTIONS
struct context{struct usb_device usb;struct fops f;struct rtl8xxxu_priv p;struct ieee80211_hw hw;struct rtl8xxxu_vif rv;struct ieee80211_vif v;struct ieee80211_sta sta;};
static void init(struct context*c){memset(c,0,sizeof(*c));c->f.max_sec_cam_num=32;c->p.udev=&c->usb;c->p.fops=&c->f;c->p.mw12_cal_valid=true;c->hw.priv=&c->p;c->rv.hw_key_idx=255;c->v.drv_priv=&c->rv;c->v.type=NL80211_IFTYPE_AP;}
static struct ieee80211_key_conf gtk(unsigned idx){return(struct ieee80211_key_conf){.cipher=WLAN_CIPHER_SUITE_CCMP,.keyidx=idx};}
static struct ieee80211_key_conf ptk(void){return(struct ieee80211_key_conf){.cipher=WLAN_CIPHER_SUITE_CCMP,.flags=IEEE80211_KEY_FLAG_PAIRWISE};}
static int fails=0,cases=0;
static void check(const char*name,bool ok){cases++;if(!ok)fails++;printf("{\"case\":\"%s\",\"pass\":%s}\n",name,ok?"true":"false");}
int main(void){
 struct context c;init(&c);struct ieee80211_key_conf g=gtk(1),p=ptk();
 rtl8xxxu_set_key(&c.hw,SET_KEY,&c.v,NULL,&g);rtl8xxxu_set_key(&c.hw,SET_KEY,&c.v,&c.sta,&p);
 check("install_GTK_then_PTK_keeps_group_selector",c.rv.hw_key_idx==g.hw_key_idx);
 rtl8xxxu_set_key(&c.hw,DISABLE_KEY,&c.v,&c.sta,&p);
 check("client_departure_preserves_GTK_selector",c.rv.hw_key_idx==g.hw_key_idx);
 check("client_departure_keeps_GTK_CAM_and_frees_PTK",present(g.hw_key_idx,c.p.cam_map)&&!present(p.hw_key_idx,c.p.cam_map));
 init(&c);struct ieee80211_key_conf old=gtk(1),next=gtk(2);
 rtl8xxxu_set_key(&c.hw,SET_KEY,&c.v,NULL,&old);rtl8xxxu_set_key(&c.hw,SET_KEY,&c.v,NULL,&next);
 rtl8xxxu_set_key(&c.hw,DISABLE_KEY,&c.v,NULL,&old);
 check("retiring_previous_GTK_preserves_new_GTK_selector",c.rv.hw_key_idx==next.hw_key_idx);
 check("retiring_previous_GTK_keeps_new_GTK_CAM",present(next.hw_key_idx,c.p.cam_map)&&!present(old.hw_key_idx,c.p.cam_map));
 rtl8xxxu_set_key(&c.hw,DISABLE_KEY,&c.v,NULL,&next);
 check("removing_selected_GTK_clears_selector",c.rv.hw_key_idx==255&&!present(next.hw_key_idx,c.p.cam_map));
 init(&c);g=gtk(1);p=ptk();struct rtl8xxxu_vif rv2={.hw_key_idx=255};struct ieee80211_vif v2={.type=NL80211_IFTYPE_AP,.drv_priv=&rv2};struct ieee80211_key_conf g2=gtk(1);
 rtl8xxxu_set_key(&c.hw,SET_KEY,&c.v,NULL,&g);rtl8xxxu_set_key(&c.hw,SET_KEY,&v2,NULL,&g2);rtl8xxxu_set_key(&c.hw,SET_KEY,&c.v,&c.sta,&p);rtl8xxxu_set_key(&c.hw,DISABLE_KEY,&c.v,&c.sta,&p);
 check("two_VIFs_keep_their_group_selectors_after_client_departure",c.rv.hw_key_idx==g.hw_key_idx&&rv2.hw_key_idx==g2.hw_key_idx);
 printf("{\"cases\":%d,\"failed\":%d}\n",cases,fails);return fails?42:0;
}
