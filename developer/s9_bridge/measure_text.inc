/* Size fixture only. No device address, lock handling or hardware calls. */
extern u8 gbuf[1600];
typedef int (*draw_glyph_fn)(const u8*,const u16*,u8*,int,int);
draw_glyph_fn volatile gd_font_service;
int arm_txt(int x,int y,const char *s,u32 c,int size,int ratio,int draw){
 int left,top,right,bottom,pen=x;
 g_getclip(&left,&top,&right,&bottom);
 if(size>38)size=38;
 if(draw&&(y>=bottom||y+size+4<=top))return 0;
 int px=(size*ratio+128)>>8;
  if(px>38)px=38;
  if(px<6)px=6;
  u8 style[12]={px,size};
 while(*s){
  unsigned cp=next_cp(&s);u16 text[2]={cp,0};
  int w=cp==32?px/3:0;
  if(cp!=32 && gd_font_service){
   #ifdef PC_CACHE
   typedef struct {u16 cp;u8 px,size,data[1600];} entry;
   static entry cache[4096];
   entry *e=&cache[(cp*137u+px*47u+size)%4096];
   if(e->cp!=cp||e->px!=px||e->size!=size){
    for(int i=0;i<1600;i++)e->data[i]=0;
    if(gd_font_service(style,text,e->data,40,40))return 0;
    e->cp=cp;e->px=px;e->size=size;
   }
   for(int i=0;i<1600;i++)gbuf[i]=e->data[i];
   if(1){
#else
   for(int i=0;i<1600;i++)gbuf[i]=0;
   if(!gd_font_service(style,text,gbuf,40,40)){
#endif
    for(int i=0;i<1600;i++)if(gbuf[i] && w<i%40+1)w=i%40+1;
    if(cp>=0x3000 && cp<0xa000)w=px;
    else if(cp>=0xff01 && cp<=0xff60)w=px;
    else w+=2;
   }
  }
  if(!w)w=px;
  int advance=w;
  if(draw&&cp!=32&&gd_font_service)for(int j=0;j<40;j++){
   if(y+j<top||y+j>=bottom)continue;
   u32 *line=g_row(y+j);
   for(int i=0;i<advance;i++){
    int k=i;
    if(k>=40||pen+i<left||pen+i>=right)continue;
    u8 a=gbuf[j*40+k];if(a)line[pen+i]=g_mix(line[pen+i],c,a*17);
   }
  }
  pen+=advance;
 }
 return pen-x;
}
