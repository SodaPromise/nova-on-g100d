/* Host-only adapter. Local IDs, no device settings access. */
#include "natmenu.h"
#include "i18n.h"
#include "s9menu.h"
#include <stdio.h>
#include <string.h>
struct meta { int source,initial;const char *cn,*en,*hint; };
#include "model.inc"
#include "pages.inc"
#define NM_ITEM_COUNT ((int)(sizeof gd/sizeof *gd))
static int native_item=-1,app=1,pending=-1,broken,mode=1;
extern int p_recording(void);

int nm_item_count(void){return NM_ITEM_COUNT;}
int nm_s9_tab_count(void){return 6;}
static int valid(int i){return i>=0&&i<NM_ITEM_COUNT&&gd[i].cn;}
u16 nm_key(int i){return valid(i)?4096+i:0;}
int nm_find(u16 k){return valid(k-4096)?k-4096:-1;}
int nm_language(void){return i18n_lang()?1:6;}
static int lvf;
#ifndef __arm__
static int lamp_state=NM_ST_ENABLED;
#include "modes.inc"
#endif
void toggle_lvf(void){lvf^=1;}
int nm_title(int i,char*b,int n){if(lvf&&(i==142||i==143))return snprintf(b,n,"%s",i==142?"取景器":"LVF亮度");return valid(i)?snprintf(b,n,"%s",i18n_lang()?gd[i].en:gd[i].cn):-1;}
int nm_help(int i,char*b,int n){return valid(i)?snprintf(b,n,"%s",i18n_lang()?gd[i].en:gd[i].hint):-1;}
#include "bridge_core.inc"
int nm_available(int i,int wp){
 if(!valid(i))return -1;
 if(!gd_fixture){
  int st=status(i);
#ifdef __arm__
  if(gd_bound && st==NM_ST_ENABLED){
   if(nm_items[i].cls==NM_C_PLAIN){
    if(!(shadow_ok[i>>3]&(1u<<(i&7)))||nm_get(i)<0)return NM_ST_GREY;
   }else if(!gd_worker||!is_traced_page(i))return NM_ST_GREY;
  }
#endif
  return st==NM_ST_ENABLED&&p_recording()?NM_ST_GREY:st;
 }
#ifndef __arm__
 if(i==137&&lamp_state!=NM_ST_ENABLED)return lamp_state;
#endif
 if(i<11 && mode!=(i<3?0:i<5?1:i<8?2:i<9?3:4))return NM_ST_HIDDEN;
#ifndef __arm__
 if(disabled(i))return NM_ST_GREY;
#endif
 if(i==12 && nm_get(13)==4)return NM_ST_GREY;
 if(i==41 && nm_get(13)>=2)return NM_ST_GREY;

 return p_recording()&&i!=148?NM_ST_GREY:NM_ST_ENABLED;
}
const nm_value *nm_value_at(int i,int k){return valid(i)&&k>=0&&k<nm_items[i].val_count?&nm_values[nm_items[i].val_first+k]:0;}
const nm_value *nm_value_info(int i,u16 v){if(i==12&&v<3){
 static const char *const sizes[][3]={{"L 20M","M 10M","S 5M"},{"L 17M","M 9M","S 4.5M"},{"L 14.5M","M 8M","S 2M"},{"L 14.5M","M 7.5M","S 3.5M"}};
 int aspect=nm_get(11);if(aspect<0||aspect>3)return nm_value_at(i,v);static nm_value dims[3];dims[v]=*nm_value_at(i,v);dims[v].text=sizes[aspect][v];return &dims[v];}
 return nm_value_at(i,v);}
int nm_value_available(int i,u16 v){
#ifndef __arm__
 if((i==14||i==45)&&v==1&&(scene==PHOTO4K||scene==POSTFOCUS))return NM_ST_GREY;
 if(i==43&&v<3&&(scene==MINI||scene==HDMI))return NM_ST_GREY;
#endif
 if(i==7&&v==4&&nm_get(6)<2)return NM_ST_GREY;
 return value_ok(i,v)?NM_ST_ENABLED:NM_ST_GREY;
}
int nm_action(int i){return nm_open_native(i);}
/* The emulated UI service completes a handover before refreshing the S9 row cache. */
static int refresh_item=-1;
int nm_refresh(void){
 int i=refresh_item;
 if(i<0)return 1;
 refresh_item=-1;
 if(!gd_send||!is_traced_page(i))return 1;
 const struct route *r=route_at(i);
 int reply=gd_send(r->page,r->id,-3,0x6a30000+r->table);
#ifndef __arm__
 if(gd_fixture && (reply&0x10000)){
  int st=(reply>>8)&255;
  if((st==1||st==2||st==4)&&(reply&255)<=1){
   lamp_state=st;raw[137]=reply&255;return 1;
  }
 }
#endif
 return reply==1?1:NM_E_UI;
}
int nm_close_native(void){
#ifdef __arm__
 if(gd_bound){
  retire();pending=-1;
  if(!gd_fixture){
   u32 cur=*(volatile u32*)0x06a41d8cu;
   if(cur==2u||cur==171u)(void)gd_request_liveview();
  }
 }
#endif
 if(native_item>=0)refresh_item=native_item;
 app=1;native_item=-1;return 1;
}
#ifdef __arm__
int gd_custom_return(void){
 if(!valid(native_item)||*(volatile u16*)0x6a41d5c!=0x4056)return 0;
 const struct route*r=route_at(native_item);
 const volatile u8 *g=(void*)0x6d0cf60;
 return r->page==1 && g[0]==1 && g[10]==2 && *(volatile u16*)(g+2)==r->id &&
        *(volatile u32*)(g+12)==0x6a30000+r->table;
}
int gd_sublist_active(void){
 if(gd_fixture)return 0;
 u32 a=*(volatile u32*)0x06a41d8cu;
 return (a==2u||a==171u) && *(volatile u8*)0x06d0cf6au==3u;
}
#endif
int nm_native_app(void){
#ifdef __arm__
 if(!gd_fixture&&gd_check)return *(volatile u32*)0x6a41d8cu;
#endif
 return app;
}
int nm_last_reason(void){return 0;}
int nm_value_opens_screen(int i,u16 v){return 0;}
void nm_note(int op,int i,int v,int reason,u32 ret,int extra){}
#include "mymenu.inc"
void gd_next_mode(void){mode=(mode+1)%9;}
void gd_fail(void){broken=1;}
int gd_native(void){return native_item;}
int gd_raw(int i){return valid(i)?raw_read(i):-1;}
int gd_target(int i){return valid(i)?route_at(i)->id:-1;}
/* The simulated hand-over keeps the Fn editor from the first prototype. */
#include "fn.inc"
void gd_native_draw(void){
 if(native_item==91){fn_draw();return;}
 g_clear(RGB(0,0,0));char b[160];nm_title(native_item,b,sizeof b);
 g_text_c(&F_MD,360,80,"原厂界面入口模拟   /   Preview",RGB(145,145,145));
 g_text_c(&F_MD,360,150,b,RGB(255,255,255));
 g_text_c(&F_MD,360,215,native_item==148?"V1.5":gd[native_item].hint,RGB(244,212,38));
 if(is_traced_page(native_item))g_text_c(&F_MD,360,270,"原厂页面状态验证  /  离线",RGB(178,178,178));
 snprintf(b,sizeof b,"F8  查看说明书第%d页     SET  返回",gd_page(native_item));
 g_text_c(&F_MD,360,330,b,RGB(200,200,200));
}
void gd_native_key(int code){
 s9_native_poll(p_ticks());
 if(native_item==91 && fn_key(code))return;
 if(code==7||code==5){
  if(is_traced_page(native_item)&&gd_send){
   const struct route*r=route_at(native_item);
   if(gd_send(r->page,r->id,-2,0x6a30000+r->table)!=1)return;
  }
  app=2;if(s9_native_poll(p_ticks()))menu_open();
 }
}
void gd_native_touch(int x,int y,int st){
 if(st!=2)return;
 if(native_item==91&&y>=60){fn_tap(y);return;}
 gd_native_key(7);
}

