static const char *const options[2][9]={
 {"曝光补偿","Q.MENU","LVF/监视器切换","关","Wi-Fi","预览","水准仪","直方图","内置麦克风"},
 {"Wi-Fi","LVF/监视器切换","发送图像（智能手机）"}
};
static int play,button,edit,choice,assigned[2][9]={{0,1,2,3,4,5,6,7,8},{0,1,2}};
static int total(void){return play?3:9;}
static int fn_key(int code){
 if(code==7){if(!edit)return 0;edit=0;}
 if(code==5){if(edit)assigned[play][button]=choice;else choice=assigned[play][button];edit^=1;}
 if((code==3||code==4)&&!edit){play^=1;button=0;}
 if(code==1||code==2){int *v=edit?&choice:&button;*v=(*v+(code==1?-1:1)+total())%total();}
 return 1;
}
static void fn_tap(int y){int j=(y-60)/44;if(j>=total())return;if(edit)choice=j;else button=j;fn_key(5);}
static void fn_draw(void){
 g_clear(RGB(0,0,0));g_text(&F_MD,32,12,play?"<   Fn  /  用回放模式设置     模拟":"<   Fn  /  用拍摄模式设置     模拟",RGB(244,212,38));
 for(int j=0;j<total();j++){
    int hot=(edit?choice:button)==j,y=60+44*j;
    if(hot)g_fill(24,y,672,42,RGB(244,212,38));
    int i=edit?button:j;
    char label[]="Fn1";label[2]='1'+i+(play&&i);
    u32 c=hot?RGB(0,0,0):RGB(220,220,220);
    g_text(&F_MD,48,y+9,label,c);
    g_text(&F_MD,175,y+9,options[play][edit?j:assigned[play][j]],c);
 }
}
