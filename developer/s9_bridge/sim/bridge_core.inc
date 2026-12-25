/* Offline only. The ELF has no bound services until the emulator supplies them. */
struct route {u16 id,row,table;u8 page,map;};
#include "bridge.inc"
typedef int (*service)(int,int);
service volatile gd_reader,gd_check,gd_child;
typedef int (*request)(int,int,int,int);
request volatile gd_send;
#ifdef __arm__
volatile int gd_fixture;
#else
volatile int gd_fixture=1;
#endif
#ifndef __arm__
static u16 raw[NM_ITEM_COUNT];
#endif
static int src_index(int i){return lvf && (i==142||i==143)?i+42:gd[i].source;}
static const struct route *route_at(int i){if(i>=184)i=i==285?186:i==314?187:188;
 else if(lvf&&(i==142||i==143))i+=42;
 return &routes[i];}
static int encode(int i,int v){
 const struct route *r=route_at(i);
 if(v<0||v>=nm_items[i].val_count)return -1;
 if(i==12){int a=nm_get(11);return a>=0&&a<4?size_codes[a][v]:-1;}
 return r->map?codes[r->map+v]:gd_fixture?v:-1;
}
int nm_init(void){
 pending=native_item=-1;app=1;
#ifndef __arm__
 for(int i=0;i<NM_ITEM_COUNT;i++)if(valid(i)&&nm_items[i].val_count)
  raw[gd[i].source]=encode(i,gd[i].initial);
 raw[185]=raw[143];
#endif
 return 0;
}
static int raw_read(int i){
 const struct route*r=route_at(i);
#ifdef __arm__
 if(gd_fixture)return encode(i,gd[i].initial);
#else
 if(gd_fixture){
  int forced=forced_value(i);
  return forced<0?raw[src_index(i)]:encode(i,forced);
 }
#endif
 if(!gd_reader||!r->map)return -1;
#ifdef __arm__
 if(i==182)return *(volatile u8*)0x06d0d781u;
 if(i==43 && *(volatile u8*)0x08662a26u!=5)return -1;
#endif
 int n=gd_reader(i==10?8:r->page==3,r->id)&65535;
 return n==65535?-1:n;
}
int nm_get(int i){
 if(!valid(i)||!nm_items[i].val_count)return -1;
 int n=raw_read(i);
 if(n<0)return -1;
 for(int j=0;j<nm_items[i].val_count;j++)if(encode(i,j)==n)return j;
 return -1;
}
static int status(int i){
 if(gd_fixture)return NM_ST_ENABLED;
 const struct route*r=route_at(i);
 if(!gd_check||!r->row)return NM_ST_GREY;
#ifdef __arm__
 const volatile u16 *row=(void*)(0x6a30000u+r->row);
 if(row[0]!=r->id)return NM_ST_GREY;
 const volatile u32 top=*(volatile u32*)0x6a42d38u;
 if(top==0x6a305c0u||top==0x6a30620u){
  if(gd_check(top,r->page)!=1)return NM_ST_HIDDEN;
 }
 int st=row[1]&255;
 if(st==0||st==1)return st;
#endif
 return gd_check(0x6a30000+r->table,r->id)==1?NM_ST_ENABLED:NM_ST_GREY;
}
static int value_ok(int i,u16 v){
 if(!valid(i)||v>=nm_items[i].val_count)return 0;
 int n=encode(i,v);
 if(n<0)return 0;
 if(gd_fixture)return 1;
 const struct route*r=route_at(i);
 if(!gd_child||!gd_check||!r->map||nm_get(i)<0)return 0;
 int tbl=i==182?0x06a375f8:i==163?0x06a33b20:i==12?0x06a30f88:i==145?0x06a34178:i==66?0x06a31aa0:i==43?0x06a31278:gd_child(0x6a30000+r->table,r->id);
 return tbl && gd_check(tbl,n)==1;
}
static int is_traced_page(int i){return (unsigned)i<192 && (native_ok[i>>3]&(1u<<(i&7))) && !(i==142&&lvf);}
#ifdef __arm__
#include "task.inc"
#endif
static int queue_event(int i,int v,int pos){
 const struct route*r=route_at(i);
 if(pending>=0||native_item>=0||p_recording())return NM_E_BUSY;
 if(nm_available(i,0)!=NM_ST_ENABLED)return NM_E_UNAVAIL;
#ifdef __arm__
 if(gd_fixture)return NM_E_UI; /* drawing fixture is read-only */
#endif
 if(broken){broken=0;return NM_E_UI;}
#ifndef __arm__
 if(gd_fixture && (is_traced_page(i) || (v>=0 && (shadow_ok[i>>3]&(1u<<(i&7))))) && gd_send && gd_send(r->page,r->id,v,0x6a30000+r->table)!=1)return NM_E_UI;
#endif
 if(!gd_fixture){
#ifdef __arm__
  if(gd_bound)return submit(i,pos,v);
#endif
  if(!gd_send||!r->row)return NM_E_UI;
  /* Only the tested offline dispatch paths. No camera binding. */
  if(v<0?!is_traced_page(i):!(shadow_ok[i>>3]&(1u<<(i&7))))return NM_E_CLASS;
  if(gd_send(r->page,r->id,v,0x6a30000+r->table)!=1)return NM_E_UI;
 }
 return 1;
}
static int expected,source_at_submit;
int nm_set(int i,u16 v){
 if(!valid(i)||nm_items[i].cls!=NM_C_PLAIN||nm_value_available(i,v)!=NM_ST_ENABLED)return NM_E_UNAVAIL;
 int n=encode(i,v),ok=queue_event(i,n,v);
 if(ok<0)return ok;
 source_at_submit=src_index(i);expected=n;pending=i;
#ifndef __arm__
 if(gd_fixture){
  int oldsize=i==11?nm_get(12):-1;
  raw[source_at_submit]=n;
  if(oldsize>=0)raw[12]=encode(12,oldsize);
 }
#endif
 return 1;
}
int nm_poll(int*i){
 if(pending<0)return 0;
#ifdef __arm__
 if(gd_bound){
  int rc=completion(pending);
  if(!rc)return 0;
  if(rc<0){*i=pending;pending=-1;return rc;}
 }
#endif
 *i=pending;pending=-1;
 return src_index(*i)==source_at_submit && raw_read(*i)==expected?1:NM_E_UI;
}
int nm_open_native(int i){
 if(!valid(i)||nm_items[i].cls==NM_C_PLAIN)return NM_E_CLASS;
 int ok=queue_event(i,-1,-1);if(ok<0)return ok;
#ifndef __arm__
 if(gd_fixture)app=is_traced_page(i)?simulated_app[i]:29;
#endif
 native_item=i;return 1;
}
