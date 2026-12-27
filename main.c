#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RGB(r,g,b) C2D_Color32(r,g,b,255)
#define FOC 260.0f
#define NEARZ 0.5f
typedef struct { float x,y,z; } V;

static V p, vel;
static float face, yaw, camx, camz, dashx, dashz;
static int jumps, dash, cool;

static V view(V w){
  float dx=w.x-camx, dz=w.z-camz, s=sinf(yaw), c=cosf(yaw);
  V r={dx*c-dz*s, w.y-2.8f, dx*s+dz*c+7.0f};
  return r;
}
static float sx(V v){ return 200+v.x/v.z*FOC; }
static float sy(V v){ return 90-v.y/v.z*FOC; }

static void line(V a,V b,u32 col){
  a=view(a); b=view(b);
  if(a.z<NEARZ && b.z<NEARZ) return;
  if(a.z<NEARZ || b.z<NEARZ){
    float t=(NEARZ-a.z)/(b.z-a.z);
    V m={a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, NEARZ};
    if(a.z<NEARZ) a=m; else b=m;
  }
  C2D_DrawLine(sx(a),sy(a),col,sx(b),sy(b),col,1,0);
}
/* box placed relative to the player and turned to face a direction */
static void box(float ox,float oy,float oz,float w,float h,float d,int r,int g,int b){
  static const int F[6][4]={{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
  static const float shade[6]={0.7f,1.0f,0.5f,1.1f,0.8f,0.9f};
  V v[8]; float depth[6]; int order[6];
  float s=sinf(face), c=cosf(face);
  for(int i=0;i<8;i++){
    float x=ox+((i&1)?w:-w)/2, y=oy+((i&2)?h:0), z=oz+((i&4)?d:-d)/2;
    V q={p.x+x*c+z*s, p.y+y, p.z-x*s+z*c};
    v[i]=view(q);
    if(v[i].z<NEARZ) return;
  }
  for(int i=0;i<6;i++){
    depth[i]=v[F[i][0]].z+v[F[i][1]].z+v[F[i][2]].z+v[F[i][3]].z;
    int j=i;
    while(j>0 && depth[order[j-1]]<depth[i]){ order[j]=order[j-1]; j--; }
    order[j]=i;
  }
  for(int k=0;k<6;k++){
    int i=order[k]; float m=shade[i];
    u32 col=RGB((int)fminf(r*m,255),(int)fminf(g*m,255),(int)fminf(b*m,255));
    V a=v[F[i][0]], bb=v[F[i][1]], cc=v[F[i][2]], dd=v[F[i][3]];
    C2D_DrawTriangle(sx(a),sy(a),col,sx(bb),sy(bb),col,sx(cc),sy(cc),col,0);
    C2D_DrawTriangle(sx(a),sy(a),col,sx(cc),sy(cc),col,sx(dd),sy(dd),col,0);
  }
}
static void update(u32 down,u32 held){
  circlePosition pad, cs;
  hidCircleRead(&pad); hidCstickRead(&cs);
  if(abs(cs.dx)>20) yaw+=cs.dx*0.0003f;
  if(held&KEY_L) yaw-=0.04f;
  if(held&KEY_R) yaw+=0.04f;
  if(down&KEY_ZL) yaw=face;

  float ix=pad.dx/150.0f, iy=pad.dy/150.0f;
  if(fabsf(ix)<0.12f) ix=0;
  if(fabsf(iy)<0.12f) iy=0;
  float len=sqrtf(ix*ix+iy*iy);
  if(len>1){ ix/=len; iy/=len; }
  float s=sinf(yaw), c=cosf(yaw);
  float wx=ix*c+iy*s, wz=iy*c-ix*s;

  vel.x+=(wx*0.14f-vel.x)*0.25f;
  vel.z+=(wz*0.14f-vel.z)*0.25f;
  if(len>0){
    float t=atan2f(wx,wz), diff=atan2f(sinf(t-face),cosf(t-face));
    face+=diff*0.3f;
  }
  if((down&KEY_A) && !cool){ dash=12; cool=30; dashx=sinf(face); dashz=cosf(face); }
  if((down&KEY_B) && jumps<2){ vel.y=0.2f; jumps++; }

  if(dash){ p.x+=dashx*0.35f; p.z+=dashz*0.35f; dash--; vel.y=0; }
  else { p.x+=vel.x; p.z+=vel.z; vel.y-=0.011f; p.y+=vel.y; }
  if(cool) cool--;
  if(p.y<=0){ p.y=0; vel.y=0; jumps=0; }
  p.x=fminf(fmaxf(p.x,-14),14);
  p.z=fminf(fmaxf(p.z,-14),14);
  camx+=(p.x-camx)*0.15f;
  camz+=(p.z-camz)*0.15f;
}
static void draw(void){
  C2D_DrawRectSolid(0,0,0,400,90,RGB(35,18,40));
  for(int i=-15;i<=15;i+=3){
    V a={i,0,-15}, b={i,0,15}, c={-15,0,i}, d={15,0,i};
    line(a,b,RGB(90,70,100)); line(c,d,RGB(90,70,100));
  }
  for(int x=-15;x<=15;x+=10) for(int z=-15;z<=15;z+=30){
    V a={x,0,z}, b={x,5,z};
    line(a,b,RGB(200,120,80));
  }
  /* shadow */
  V l={p.x-0.5f,0,p.z}, r={p.x+0.5f,0,p.z}, f={p.x,0,p.z-0.5f}, k={p.x,0,p.z+0.5f};
  line(l,r,RGB(0,0,0)); line(f,k,RGB(0,0,0));

  /* farther parts first: sword is on the back */
  int back=cosf(face-yaw)>0;
  if(!back) box(0,0.5f,-0.3f,0.12f,1.3f,0.08f,200,200,215);
  box(-0.18f,0,0,0.22f,0.6f,0.25f,45,40,55);
  box(0.18f,0,0,0.22f,0.6f,0.25f,45,40,55);
  box(0,0.6f,0,0.7f,0.75f,0.4f,40,90,190);
  box(0,1.38f,0,0.42f,0.42f,0.42f,230,190,160);
  box(0,1.72f,-0.03f,0.48f,0.16f,0.5f,225,225,235);
  if(back) box(0,0.5f,-0.3f,0.12f,1.3f,0.08f,200,200,215);
}
int main(void){
  gfxInitDefault(); C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
  C2D_Init(C2D_DEFAULT_MAX_OBJECTS); C2D_Prepare();
  irrstInit();
  consoleInit(GFX_BOTTOM,NULL);
  printf("\n ASHFALL movement test\n\n Circle Pad  move\n B           jump (twice)\n A           dash\n C-stick/L/R turn camera\n ZL          camera behind you\n START       quit\n");
  C3D_RenderTarget *top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
  while(aptMainLoop()){
    hidScanInput();
    u32 down=hidKeysDown();
    if(down&KEY_START) break;
    update(down,hidKeysHeld());
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top,RGB(22,16,28)); C2D_SceneBegin(top); draw();
    C3D_FrameEnd(0);
  }
  irrstExit(); C2D_Fini(); C3D_Fini(); gfxExit();
  return 0;
}
