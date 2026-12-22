/* PC only. The ARM reader uses the menu row and value tables updated by the camera. */
enum {NORMAL,PHOTO4K,POSTFOCUS,MULTI,BURST,SELFIE,FILTER,VLOG,MINI,HDMI,INTERVAL,BRACKET,CONTEXTS};
static int scene;
int gd_context(void){return scene;}
int gd_mode(void){return mode;}
void gd_next_context(void){scene=(scene+1)%CONTEXTS;}
const char *gd_display_override(int i){
 if(i==12&&(scene==PHOTO4K||scene==POSTFOCUS))return "4K (8M)";
 if(i==43&&mode==2)return "MP4 FHD";
 return 0;
}
static int forced_value(int i){
 if(scene==PHOTO4K||scene==POSTFOCUS){
  if(i==13)return 0;
  if(i==38)return 2;
 }
 if(i==18&&(scene==PHOTO4K||scene==POSTFOCUS||scene==VLOG||scene==FILTER||p_recording()))return 0;
 if((i==38||i==81)&&nm_get(37)==0)return i==38?2:1;
 return -1;
}
static int disabled(int i){
 int rawq=nm_get(13)>=2,drive=scene==PHOTO4K||scene==POSTFOCUS;
 int quiet=nm_get(37)==0,esh=quiet||nm_get(38)==2;
 if(forced_value(i)>=0)return 1;
 switch(i){
 case 1:case 2:return rawq||drive||scene==SELFIE||scene==BURST||scene==INTERVAL||scene==BRACKET||nm_get(285)!=2;
 case 10:case 40:return drive;
 case 14:case 45:return scene==POSTFOCUS;
 case 32:return scene==MULTI||scene==INTERVAL||scene==MINI;
 case 43:return mode==2;
 case 11:return scene==MULTI;
 case 12:return drive||scene==MULTI||nm_get(13)==4;
 case 13:return drive||scene==MULTI;
 case 20:case 21:case 52:case 53:return scene==FILTER||scene==VLOG;
 case 23:return esh;
 case 26:return drive||esh;
 case 27:return drive||nm_get(30)==0||nm_get(285)!=2;
 case 285:return drive||scene==MULTI||nm_get(13)==4;
 case 30:case 59:return rawq||scene==POSTFOCUS||scene==MULTI||scene==MINI;
 case 36:return mode!=8||esh||scene==FILTER||scene==SELFIE||scene==MULTI||scene==INTERVAL;
 case 39:return drive;
 case 41:return drive||rawq||scene==SELFIE||scene==FILTER||scene==BURST||scene==INTERVAL||scene==BRACKET;
 case 42:return scene==FILTER||scene==SELFIE||scene==INTERVAL||scene==HDMI;
 default:return 0;
 }
}
