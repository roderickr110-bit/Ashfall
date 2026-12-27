#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define N 8
#define FLOOR 200.0f
#define RGB(r,g,b) C2D_Color32(r,g,b,255)
typedef struct { float x,y,vy; int hp,max,stun,boss; } Foe;

static Foe f[N];
static float px,py,vy,style,devil;
static int hp,face,wave,score,atk,combo,window,shot,inv,form,last;
static C2D_TextBuf buf;

static void spawn(void){
  wave++;
  memset(f,0,sizeof f);
  int boss = wave%5==0, n = boss?1:(wave<6?wave+1:N-1);
  for(int i=0;i<n;i++){
    f[i].x = (i%2) ? 420+i*35 : -20-i*35;
    f[i].y = FLOOR; f[i].boss = boss;
    f[i].hp = f[i].max = boss ? 60+wave*4 : 8+wave;
  }
}
static void reset(void){
  px=200; py=FLOOR; vy=style=devil=0; hp=100; face=1;
  wave=score=atk=combo=window=shot=inv=form=last=0;
  spawn();
}
static void hit(Foe *e,int dmg,int move,float lift){
  e->hp -= form?dmg*2:dmg;
  e->stun = 18;
  if(!e->boss){
    e->x += face*4;
    if(lift>0) e->vy=-lift;
    else if(e->y<FLOOR) e->vy=-2.2f;
  }
  style += (move!=last)?16:5; if(style>100) style=100;
  last=move;
  if(!form){ devil+=3; if(devil>100) devil=100; }
  score += 10*(1+(int)(style/25));
}
static void slash(int move,int dmg,float lift){
  for(int i=0;i<N;i++){
    Foe *e=&f[i]; if(e->hp<=0) continue;
    float dx=(e->x-px)*face;
    if(dx>-12 && dx<(e->boss?70:52) && fabsf(e->y-py)<45) hit(e,dmg,move,lift);
  }
}
static void update(u32 down,u32 held){
  if(held&KEY_LEFT){ px-=form?3.5f:2.6f; face=-1; }
  if(held&KEY_RIGHT){ px+=form?3.5f:2.6f; face=1; }
  if(px<10) px=10; if(px>390) px=390;
  if((down&KEY_B) && py>=FLOOR) vy=-7;
  if((down&KEY_Y) && atk<5){
    if(held&KEY_UP){ slash(4,4,7); vy=-6.5f; combo=0; }
    else{
      combo = window ? (combo%3)+1 : 1;
      slash(py<FLOOR?5:combo, combo==3?6:3, combo==3&&py>=FLOOR?3:0);
      if(py<FLOOR) vy=-1.5f;
    }
    atk=12; window=30;
  }
  if((held&KEY_X) && !shot){
    int best=-1; float bd=999;
    for(int i=0;i<N;i++){
      float d=(f[i].x-px)*face;
      if(f[i].hp>0 && d>0 && d<bd && fabsf(f[i].y-py)<40){ bd=d; best=i; }
    }
    if(best>=0) hit(&f[best],1,6,0);
    shot=10; if(py<FLOOR && vy>0) vy=0;
  }
  if((down&KEY_R) && devil>=100) form=1;
  if(form){ devil-=0.25f; if(hp<100 && (int)devil%8==0) hp++; if(devil<=0){form=0;devil=0;} }

  vy+=0.35f; py+=vy; if(py>FLOOR){py=FLOOR;vy=0;}
  if(atk) atk--; if(window) window--; if(shot) shot--; if(inv) inv--;
  if(style>0) style-=0.12f;

  int alive=0;
  for(int i=0;i<N;i++){
    Foe *e=&f[i]; if(e->hp<=0) continue;
    alive++;
    e->vy+=0.28f; e->y+=e->vy; if(e->y>FLOOR){e->y=FLOOR;e->vy=0;}
    if(e->stun){ e->stun--; continue; }
    float d=px-e->x, sp=e->boss?0.7f:0.6f+wave*0.04f;
    if(fabsf(d)>14) e->x += d>0?sp:-sp;
    if(!inv && fabsf(d)<(e->boss?28:18) && fabsf(e->y-py)<28){
      hp -= e->boss?18:8; inv=50; style=0;
    }
  }
  if(!alive){ hp+=20; if(hp>100) hp=100; spawn(); }
}
static void box(float x,float y,float w,float h,u32 c){ C2D_DrawRectSolid(x,y,0,w,h,c); }
static void text(float x,float y,float s,u32 c,const char *str){
  C2D_Text t; C2D_TextParse(&t,buf,str); C2D_TextOptimize(&t);
  C2D_DrawText(&t,C2D_WithColor,x,y,0,s,s,c);
}
static void draw_top(void){
  C2D_DrawCircleSolid(320,50,0,28,RGB(190,40,50));
  for(int i=0;i<8;i++) box(i*55,110+(i*37)%50,30,100,RGB(35,25,45));
  box(0,FLOOR,400,40,RGB(55,45,55));
  for(int i=0;i<N;i++){
    Foe *e=&f[i]; if(e->hp<=0) continue;
    float w=e->boss?40:20,h=e->boss?56:28,x=e->x-w/2,y=e->y-h;
    u32 c=e->stun?RGB(255,255,255):e->boss?RGB(150,50,160):RGB(110,140,70);
    box(x,y,w,h,c);
    C2D_DrawTriangle(x,y,c,x+6,y,c,x,y-9,c,0);
    C2D_DrawTriangle(x+w,y,c,x+w-6,y,c,x+w,y-9,c,0);
    box(x+4,y+7,4,4,RGB(255,60,40)); box(x+w-8,y+7,4,4,RGB(255,60,40));
    box(x,y-14,w*e->hp/(float)e->max,3,RGB(230,60,60));
  }
  if(!(inv&4)){
    u32 coat=form?RGB(255,120,20):RGB(40,90,190);
    box(px-8,py-24,16,24,coat);
    C2D_DrawTriangle(px-face*8,py-22,coat,px-face*8,py,coat,px-face*20,py-2,coat,0);
    C2D_DrawCircleSolid(px,py-29,0,7,RGB(240,200,170));
    box(px-7,py-38,14,6,RGB(230,230,240));
  }
  if(atk) C2D_DrawTriangle(px+face*8,py-20,RGB(255,255,255),px+face*52,py-36,RGB(120,220,255),px+face*46,py-4,RGB(120,220,255),0);
  else box(px+(face>0?-11:8),py-40,3,28,RGB(200,200,210));
  if(shot>6) box(face>0?px+10:0,py-16,face>0?390-px:px-10,2,RGB(255,230,120));
}
static void draw_bottom(void){
  char s[64];
  const char *ranks[]={"D","C","B","A","S"};
  int r=(int)(style/22); if(r>4) r=4;
  snprintf(s,sizeof s,"Wave %d    Score %d",wave,score); text(20,14,0.6f,RGB(255,255,255),s);
  text(20,45,0.5f,RGB(255,255,255),"HEALTH"); box(100,48,200*(hp>0?hp:0)/100.0f,12,RGB(220,60,60));
  text(20,68,0.5f,RGB(255,255,255),"FURY"); box(100,71,2*devil,12,RGB(255,150,30));
  text(140,95,2.0f,RGB(120,220,255),ranks[r]);
  text(20,170,0.45f,RGB(200,200,200),"Y sword   Up+Y launch   X guns   B jump");
  text(20,190,0.45f,RGB(200,200,200),"R fury (full bar)   SELECT quit");
  if(hp<=0) text(60,215,0.6f,RGB(255,80,80),"You fell. START to retry");
}
int main(void){
  gfxInitDefault(); C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
  C2D_Init(C2D_DEFAULT_MAX_OBJECTS); C2D_Prepare();
  C3D_RenderTarget *top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
  C3D_RenderTarget *bot=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
  buf=C2D_TextBufNew(1024);
  reset();
  while(aptMainLoop()){
    hidScanInput();
    u32 down=hidKeysDown(), held=hidKeysHeld();
    if(down&KEY_SELECT) break;
    if(hp>0) update(down,held); else if(down&KEY_START) reset();
    C2D_TextBufClear(buf);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top,RGB(20,12,28)); C2D_SceneBegin(top); draw_top();
    C2D_TargetClear(bot,RGB(16,16,22)); C2D_SceneBegin(bot); draw_bottom();
    C3D_FrameEnd(0);
  }
  C2D_TextBufDelete(buf); C2D_Fini(); C3D_Fini(); gfxExit();
  return 0;
}
