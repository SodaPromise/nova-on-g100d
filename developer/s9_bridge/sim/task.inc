/* G100D Preview. One producer, one consumer. No camera task patch.
 * The emulator supplies gd_worker. A normal SD image has no write transport. */
extern u32 p_ticks(void);
extern int p_ui_call(u32,u32,u32,u32,u32);
typedef int (*font_fn)(const u8*,const u16*,u8*,int,int);
typedef int (*gd_send_fn)(u32,u32,u32,u32,u32,u32,u32,u32);
typedef void (*gd_disp_fn)(const u32*);
extern font_fn volatile gd_font_service;
request volatile gd_worker;
gd_send_fn volatile gd_ui_send;
gd_disp_fn volatile gd_ui_orig;
static int gd_bound,abandoned;
#define GD_MSG_M0 0x4E565339u
#define GD_MSG_ID 0x000E70FFu
#define GD_MSG_CLOSE 0x000E70FEu
#define GD_MSG_FONT 0x000E70FDu
#define GD_MSG_M4 0x53395549u
int gd_readonly(void){return gd_bound&&!gd_worker;}
static struct {u32 state,t0,seq; int item,pos,raw,source,result;} ticket;
enum {FREE,POSTED,RUNNING,DONE};
static u32 state(void){return __atomic_load_n(&ticket.state,__ATOMIC_ACQUIRE);}
static void setstate(u32 s){__atomic_store_n(&ticket.state,s,__ATOMIC_RELEASE);}
static int take(u32 seq,u32 to){
 u32 from=(seq<<2)|POSTED;
 return __atomic_compare_exchange_n(&ticket.state,&from,to,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
static int expired(void){return p_ticks()-ticket.t0>=1500;}
static int allowed(int i,int pos,int n){
 if(!valid(i)||!gd_bound||!gd_worker||p_recording()||status(i)!=NM_ST_ENABLED)return 0;
 /* The stock event filter skips application dispatch in state 6. */
 if(*(volatile u32*)0x6a41d94==6)return 0;
 if(n<0)return n==-1 && pos==-1 && is_traced_page(i);
 return pos>=0 && (shadow_ok[i>>3]&(1u<<(i&7))) && encode(i,pos)==n &&
        nm_value_available(i,pos)==NM_ST_ENABLED;
}
static int gd_job(int i,int pos,int n,int source){
 if(!valid(i)||source!=src_index(i)||!allowed(i,pos,n))return NM_E_UNAVAIL;
 const struct route*r=route_at(i);
 return gd_worker(r->page,r->id,n,0x6a30000+r->table)==1?1:NM_E_UI;
}
/* Whitelist this exact operation. No general-purpose execution of a supplied address. */
int gd_enqueue(u32 fn,u32 i,u32 pos,u32 n,u32 source){
 if(fn!=(u32)gd_job||!gd_worker||!gd_bound)return -1;
 if(abandoned && state()==DONE)setstate(FREE);
 if(state()!=FREE)return -2;
 abandoned=0;
 if(!valid(i)||source!=src_index(i)||!allowed(i,(int)pos,(int)n))return -1;
 ticket.item=i;ticket.pos=pos;ticket.raw=n;ticket.source=source;ticket.t0=p_ticks();
 ticket.seq=ticket.seq==0x3fffffff?1:ticket.seq+1;
 setstate((ticket.seq<<2)|POSTED);
 if(gd_ui_send && gd_ui_send(0xc2u,GD_MSG_M0,0u,GD_MSG_M4,GD_MSG_ID,ticket.seq,0u,50u)!=0){
  take(ticket.seq,FREE);
  return -1;
 }
 return ticket.seq;
}
/* Notifications carry the original sequence. Match generation and state atomically. */
int gd_ui_step(u32 seq){
 if(!seq||seq>0x3fffffff||!take(seq,RUNNING))return 0;
 int rc=expired()?NM_E_UI:gd_job(ticket.item,ticket.pos,ticket.raw,ticket.source);
 ticket.result=rc;
 setstate(DONE);
 return rc;
}
static int signature(u32 a,u16 first,u16 second);
int gd_request_liveview(void){
 if(!gd_ui_send || !gd_bound)return 0;
 return gd_ui_send(0xc2u,GD_MSG_M0,0u,GD_MSG_M4,GD_MSG_CLOSE,0u,0u,50u)==0;
}
static struct {
 volatile u32 state; /* 0=idle, 1=pending, 2=done */
 u8 style[12];
 u16 text[2];
 u8 *out;
 int w, h, rc;
} font_req;
__attribute__((weak)) void gd_font_yield(void) {}
int gd_font_call(const u8 *style, const u16 *text, u8 *out, int w, int h){
 if(!gd_font_service)return -1;
 if(!gd_ui_send || gd_fixture)return gd_font_service(style,text,out,w,h);
 for(int i=0;i<50 && __atomic_load_n(&font_req.state,__ATOMIC_ACQUIRE)==1u;i++)gd_font_yield();
 if(__atomic_load_n(&font_req.state,__ATOMIC_ACQUIRE)==1u)return -1;
 for(int i=0;i<12;i++)font_req.style[i]=style[i];
 font_req.text[0]=text[0];font_req.text[1]=text[1];
 font_req.out=out;font_req.w=w;font_req.h=h;font_req.rc=-1;
 __atomic_store_n(&font_req.state,1u,__ATOMIC_RELEASE);
 if(gd_ui_send(0xc2u,GD_MSG_M0,0u,GD_MSG_M4,GD_MSG_FONT,0u,0u,50u)!=0){
  __atomic_store_n(&font_req.state,0u,__ATOMIC_RELEASE);
  return -1;
 }
 for(int s=0;s<1500;s++){
  if(__atomic_load_n(&font_req.state,__ATOMIC_ACQUIRE)==2u){
   int rc=font_req.rc;
   __atomic_store_n(&font_req.state,0u,__ATOMIC_RELEASE);
   return rc;
  }
  __asm__ volatile("yield");
 }
 for(int i=0;i<150;i++){
  if(__atomic_load_n(&font_req.state,__ATOMIC_ACQUIRE)==2u){
   int rc=font_req.rc;
   __atomic_store_n(&font_req.state,0u,__ATOMIC_RELEASE);
   return rc;
  }
  gd_font_yield();
 }
 return -1;
}
void gd_ui_msg_hook(const u32 *msg){
 if(msg && gd_worker && msg[0]==GD_MSG_M0 && msg[1]==0u && msg[4]==GD_MSG_M4){
  if(msg[2]==GD_MSG_ID){gd_ui_step(msg[3]);return;}
  if(msg[2]==GD_MSG_FONT){
   if(__atomic_load_n(&font_req.state,__ATOMIC_ACQUIRE)==1u){
    font_req.rc=gd_font_service?gd_font_service(font_req.style,font_req.text,font_req.out,font_req.w,font_req.h):-1;
    __atomic_store_n(&font_req.state,2u,__ATOMIC_RELEASE);
   }
   return;
  }
  if(msg[2]==GD_MSG_CLOSE){
   u32 cur=*(volatile u32*)0x06a41d8cu;
   if(cur==2u||cur==171u){
    /* GX80 FW_REC_SCREEN equivalent: clear menu flag, run deferred apply/cleanup, switch to APP=1 */
    if(signature(0x04d75fceu,0x493bu,0x6188u))((void(*)(u32))0x04d75fcfu)(0u);
    if(signature(0x04c1b23cu,0x4892u,0xb510u))((void(*)(void))0x04c1b23du)();
    if(signature(0x04d70d94u,0xf008u,0xbdc3u))((void(*)(u32,u32))0x04d70d95u)(1u,0u);
   }
   return;
  }
 }
#ifdef __arm__
 if(gd_ui_orig)gd_ui_orig(msg);
 else ((gd_disp_fn)0x04C37A8Bu)(msg);
#else
 if(gd_ui_orig)gd_ui_orig(msg);
#endif
}
typedef void (*gd_key_fn)(u32,u32);
static const struct { u16 id,scr,tbl; u8 pg,fl; } gd_spec[6]={
 {0x0002u,0x10c1u,0x0f88u,0u,0u},
 {0x0008u,0x10c2u,0x1278u,9u,0u},
 {0x00aeu,0x10abu,0x1aa0u,9u,0u},
 {0x00bfu,0x0011u,0x4178u,2u,1u},
 {0x0224u,0x303fu,0x3b20u,3u,2u},
 {0x022du,0x3013u,0x75f8u,3u,1u},
};
typedef void (*gd_lfn_t)(void);
static void gd_l1_scn(void){
 ((void(*)(u32))0x04d1c2a3u)(15u);
 u32 mode=*(volatile u8*)0x06d0d786u;
 if(*(volatile u8*)0x06d0d82au==2u)((void(*)(u32,u32))0x04ee73c3u)(1u,mode);
 else ((void(*)(u32,u32))0x04eca20fu)(1u,mode);
}
static gd_lfn_t gd_l1_fn(int pg){
 switch(pg){
  case 0: case 9: case 12: case 19: case 23: return (gd_lfn_t)0x04e6db5du;
  case 1: return (gd_lfn_t)0x04e6d523u;
  case 2: return (gd_lfn_t)0x04e6d0cbu;
  case 3: return (gd_lfn_t)0x04e6b1bdu;
  case 15: return gd_l1_scn;
  case 16: return (gd_lfn_t)0x04e6e52bu;
  case 21: return (gd_lfn_t)0x04e6e4a7u;
 }
 return 0;
}
static gd_lfn_t gd_l2_fn(int pg){
 switch(pg){
  case 0: case 12: case 19: case 23: return (gd_lfn_t)0x04e6c51du;
  case 9: return (gd_lfn_t)0x04eb80d7u;
  case 1: return (gd_lfn_t)0x04e6bc65u;
  case 2: return (gd_lfn_t)0x04e6b7b5u;
  case 3: return (gd_lfn_t)0x04e6afafu;
  case 16: return (gd_lfn_t)0x04e6d013u;
 }
 return 0;
}
int gd_ui_exec(int pg,int id,int raw_val,int table){
 volatile u32 *g=(void*)0x06d0cf60u,*app=(void*)0x06a41d8cu,*la=(void*)0x06a42578u;
 volatile u16 *scr=(void*)0x06a41d5cu;
 u32 og[4]={g[0],g[1],g[2],g[3]},oa=*app,ol=*la;
 u16 os=*scr;
 gd_key_fn key_fn=(gd_key_fn)0x04d708f1u,sel_fn=(gd_key_fn)0x04d70911u;
 if(raw_val<0){
  gd_lfn_t fn=gd_l1_fn(pg);
  if(!fn)return 0;
  /* On cold boot (stock MENU APP=2 never opened), 0x06A42D38 is NULL and 0x04D1C146 -> 0x04D16AD8 crashes on return. */
  if(!*(volatile u32*)0x06a42d38u){
   *(volatile u32*)0x06a42d38u=0x06a305c0u;
   *(volatile u32*)0x06d0cf78u=0x06a305c0u;
   *(volatile u16*)0x06a42d32u=0xffffu;
  }
  u32 op=*(volatile u32*)0x06a478c4u;
  g[0]=((u32)(u8)pg)|((u32)(u16)id<<16);g[1]=0u;g[2]=2u<<16;g[3]=(u32)table;
  fn();
  if(*app!=oa || (*(volatile u32*)0x06a478c4u!=op && *(volatile u32*)0x06a478c4u>2u)){
   if(oa==1u)*(volatile u16*)0x06a42d34u=0x3002u;
   return 1;
  }
  /* Level-3 stock sub-list (g[10]==3): open stock APP=2 (or APP=171 for Custom) directly on this sub-list. */
  if(*(volatile u8*)0x06d0cf6au==3u){
   u16 sub_val=*(volatile u16*)0x06d0cf64u;
   if(pg==1){
    u32 grp=((u32(*)(u32))0x04d1c7cdu)((u32)(u16)id);
    if(grp<0x18u||grp>0x1cu)grp=0x18u;
    ((void(*)(u32,u32,u32))0x04eb88a9u)(0x06a30720u,grp,(u32)(u16)id);
    *(volatile u8*)0x06d0cf6au=2u;
    *(volatile u16*)0x06d0cf62u=(u16)id;
    *(volatile u32*)0x06d0cf6cu=(u32)table;
    ((void(*)(u32))0x04ec4929u)(sub_val);
    ((void(*)(void))0x04e4d389u)();
    if(*app==171u && *(volatile u8*)0x06d0cf6au==3u)return 1;
   }else{
    ((void(*)(u32))0x04e6ac59u)(0u);
    g[0]=((u32)(u8)pg)|((u32)(u16)id<<16);g[1]=0u;g[2]=2u<<16;g[3]=(u32)table;
    ((void(*)(u32))0x04d1b1abu)((u32)(u8)pg);
    ((void(*)(u32,u32,u32))0x04d16d63u)(0x06a3bd48u,0x1010u,(u32)table);
    ((void(*)(u32,u32,u32))0x04d16d63u)(0x06a3bd48u,0x1011u,(u32)table);
    ((void(*)(void))0x04d1b0b3u)();
    ((void(*)(u32))0x04d1bf0bu)(sub_val);
    ((void(*)(void))0x04e4d389u)();
    if(*app==2u && *(volatile u8*)0x06d0cf6au==3u)return 1;
   }
  }
  g[0]=og[0];g[1]=og[1];g[2]=og[2];g[3]=og[3];
  return 0;
 }
 int sp=-1;
 for(int i=0;i<6;i++)if(gd_spec[i].pg==(u8)pg&&gd_spec[i].id==(u16)id){sp=i;break;}
 if(sp>=0){
  u8 fl=gd_spec[sp].fl;
  g[0]=((u32)(u8)pg)|((u32)(u16)raw_val<<16);g[1]=0u;g[2]=2u<<16;g[3]=0x06a30000u+gd_spec[sp].tbl;
  *app=(fl&2u)?84u:29u;*scr=gd_spec[sp].scr;
  if(fl&1u){*la=1u;key_fn(0x48u,0u);}
  else{u16 pkt[12]={0};pkt[9]=0x1010u;pkt[10]=(u16)raw_val;sel_fn(7u,(u32)pkt);}
  g[0]=og[0];g[1]=og[1];g[2]=og[2];g[3]=og[3];*app=oa;*scr=os;*la=ol;
  return 1;
 }
 gd_lfn_t fn=gd_l2_fn(pg);
 if(!fn)return 0;
 g[0]=((u32)(u8)pg)|((u32)(u16)id<<16);g[1]=(u32)(u16)raw_val;g[2]=3u<<16;g[3]=(u32)table;
 fn();
 if(*app==oa){g[0]=og[0];g[1]=og[1];g[2]=og[2];g[3]=og[3];}
 return 1;
}
static int submit(int i,int pos,int n){
 int rc=p_ui_call((u32)gd_job,i,pos,n,src_index(i));
 return rc>0?1:rc==-2?NM_E_BUSY:NM_E_UI;
}
static void retire(void){
 if(!take(ticket.seq,FREE)){if(state()==DONE)setstate(FREE);else abandoned=1;}
}
static int completion(int i){
 u32 s=state();
 if(s==FREE||i!=ticket.item)return NM_E_UI;
 if(s!=DONE){
  if(!expired())return 0;
  if(!take(ticket.seq,FREE))abandoned=1;
  return NM_E_UI;
 }
 int rc=expired()?NM_E_UI:ticket.result;
 if(rc==1 && raw_read(i)!=ticket.raw)return 0;
 setstate(FREE);
 return rc;
}
static int signature(u32 a,u16 first,u16 second){
 const volatile u16 *v=(void*)a;
 return v[0]==first&&v[1]==second;
}
int gd_runtime_init(void){
 gd_bound=0;gd_worker=0;gd_ui_send=0;gd_ui_orig=0;gd_reader=gd_check=gd_child=0;gd_font_service=0;
 if(!signature(0x05417e36,0xe92d,0x4fff)||
    !signature(0x054c50dc,0xb570,0x4602)||
    !signature(0x04d16768,0xb570,0x0004)||
    !signature(0x04d16736,0xb570,0x0004)||
    !signature(0x04d1b50a,0xb570,0xf7f2)||
    !signature(0x04e1dcc0,0xe92d,0x4fff)||
    !signature(0x04c37c28,0xf7ff,0xff2f)||
    !signature(0x04c37a8a,0xb5f0,0x2500)||
    !signature(0x04d708f0,0x2200,0xea40)||
    !signature(0x04d70910,0x460a,0x4601)||
    !*(volatile u32*)0x084752d4||!*(volatile u32*)0x0519fcb0)return 0;
 gd_font_service=(font_fn)0x05417e37;
 gd_reader=(service)0x054c50dd;gd_check=(service)0x04d16769;gd_child=(service)0x04d16737;
 gd_bound=1;
 return 1;
}

