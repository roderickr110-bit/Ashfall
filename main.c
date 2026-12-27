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
typedef struct { float x[3],y[3],z; u32 col; } Tri;
static Tri tri[400]; static int ntri, atk;
static float anim, idle;
static V mk(float x,float y,float z){ V v={x,y,z}; return v; }
static V world(V l){
  float s=sinf(face), c=cosf(face);
  return view(mk(p.x+l.x*c+l.z*s, p.y+l.y, p.z-l.x*s+l.z*c));
}
static void add(V a,V b,V c,u32 col,float bias){
  V v[3]={world(a),world(b),world(c)};
  if(ntri>=400 || v[0].z<NEARZ || v[1].z<NEARZ || v[2].z<NEARZ) return;
  Tri *t=&tri[ntri++];
  for(int i=0;i<3;i++){ t->x[i]=sx(v[i]); t->y[i]=sy(v[i]); }
  t->z=(v[0].z+v[1].z+v[2].z)/3+bias; t->col=col;
}
static V norm(V a){ float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z); if(l<0.001f) return mk(1,0,0); return mk(a.x/l,a.y/l,a.z/l); }
static V cross(V a,V b){ return mk(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x); }
/* a tapered four-sided block between two joints */
static void limb(V a,V b,float wa,float wb,int r,int g,int bl){
  V d=mk(b.x-a.x,b.y-a.y,b.z-a.z), u=norm(cross(d,mk(0,0,1))), v=norm(cross(d,u));
  V q[8];
  for(int i=0;i<8;i++){
    V o=(i&4)?b:a; float w=((i&4)?wb:wa)/2, i1=(i&1)?w:-w, i2=(i&2)?w:-w;
    q[i]=mk(o.x+u.x*i1+v.x*i2, o.y+u.y*i1+v.y*i2, o.z+u.z*i1+v.z*i2);
  }
  static const int F[6][4]={{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
  static const float sh[6]={0.7f,1.15f,0.6f,1.0f,0.85f,0.95f};
  for(int i=0;i<6;i++){
    u32 col=RGB((int)fminf(r*sh[i],255),(int)fminf(g*sh[i],255),(int)fminf(bl*sh[i],255));
    add(q[F[i][0]],q[F[i][1]],q[F[i][2]],col,0);
    add(q[F[i][0]],q[F[i][2]],q[F[i][3]],col,0);
  }
}
static int nearer(const void *a,const void *b){
  float d=((const Tri*)b)->z-((const Tri*)a)->z;
  return (d>0)-(d<0);
}
static void hunter(void){
  ntri=0;
  float speed=fminf(sqrtf(vel.x*vel.x+vel.z*vel.z)/0.14f,1);
  int air=p.y>0.01f;
  float swing=air?0:sinf(anim)*0.45f*speed;
  float bob=air?0:fabsf(cosf(anim))*0.07f*speed+sinf(idle)*0.015f;
  float lean=dash?0.35f:0.12f*speed;
  float hipY=0.95f+bob, chestY=1.55f+bob;
  V chest=mk(0,chestY,lean);
  /* legs */
  for(int k=-1;k<=1;k+=2){
    float z=swing*k, lift=air?0.3f:fmaxf(0,cosf(anim)*k)*0.2f*speed;
    V hip=mk(k*0.14f,hipY,0), knee=mk(k*0.24f,0.52f+lift,z*0.5f+0.08f), foot=mk(k*0.3f,0.08f+lift,z);
    limb(hip,knee,0.2f,0.13f,165,165,160);
    limb(knee,foot,0.18f,0.1f,140,140,138);
    limb(foot,mk(foot.x,foot.y-0.04f,foot.z+0.2f),0.14f,0.09f,50,52,58);
  }
  limb(mk(0,hipY-0.05f,0),chest,0.26f,0.46f,55,55,62);
  limb(mk(0,hipY,0),mk(0,hipY+0.09f,0),0.36f,0.36f,85,75,55);
  /* hood, mask and eyes */
  V neck=mk(0,chestY+0.04f,lean+0.02f), top=mk(0,chestY+0.45f,lean-0.02f);
  limb(neck,top,0.38f,0.24f,95,82,68);
  limb(mk(0,chestY+0.1f,lean+0.15f),mk(0,chestY+0.32f,lean+0.16f),0.1f,0.2f,45,48,55);
  for(int k=-1;k<=1;k+=2)
    add(mk(k*0.02f,chestY+0.22f,lean+0.27f),mk(k*0.1f,chestY+0.29f,lean+0.25f),mk(k*0.09f,chestY+0.23f,lean+0.25f),RGB(60,170,255),-0.15f);
  /* sword arm, right hand */
  float t=atk?1-atk/18.0f:0;
  V rs=mk(0.3f,chestY-0.02f,lean), ls=mk(-0.3f,chestY-0.02f,lean);
  V hand=mk(0.55f,1.0f+bob,0.15f-swing*0.5f), tip=mk(1.0f,0.35f+bob,0.75f-swing*0.5f);
  if(atk){
    float a=1.9f-t*3.8f;
    hand=mk(sinf(a)*0.55f,1.3f,cosf(a)*0.55f);
    tip=mk(sinf(a-0.3f)*1.7f,1.2f,cosf(a-0.3f)*1.7f);
    add(hand,tip,mk(sinf(a+0.7f)*1.6f,1.25f,cosf(a+0.7f)*1.6f),RGB(120,200,255),0);
  }
  V elbow=mk((rs.x+hand.x)/2+0.1f,(rs.y+hand.y)/2,(rs.z+hand.z)/2-0.08f);
  limb(rs,elbow,0.15f,0.11f,160,160,155); limb(elbow,hand,0.12f,0.1f,70,72,80);
  limb(hand,tip,0.07f,0.02f,110,190,255);
  /* pistol arm, raised like the picture */
  V el=mk(-0.58f,chestY-0.2f,lean+0.05f), gh=mk(-0.7f,chestY+0.12f,lean+0.18f+swing*0.2f);
  limb(ls,el,0.15f,0.11f,160,160,155); limb(el,gh,0.12f,0.1f,70,72,80);
  limb(gh,mk(gh.x-0.1f,gh.y+0.18f,gh.z+0.38f),0.13f,0.09f,30,32,40);
  /* ragged cape */
  float flow=speed*0.5f+(dash?0.5f:0)+(air?0.3f:0);
  float low[6]={0.75f,0.4f,0.65f,0.3f,0.6f,0.45f};
  for(int i=0;i<5;i++){
    float x0=-0.36f+i*0.144f, x1=x0+0.144f;
    float wave=sinf(idle*3+anim+i)*0.07f*(0.4f+speed);
    V a=mk(x0,chestY+0.08f,lean-0.22f), b=mk(x1,chestY+0.08f,lean-0.22f);
    V c=mk(x0*1.7f,low[i]+flow*0.4f,-0.3f-flow+wave), d=mk(x1*1.7f,low[i+1]+flow*0.4f,-0.3f-flow-wave);
    u32 col=(i&1)?RGB(92,80,66):RGB(76,66,55);
    add(a,b,c,col,0); add(b,d,c,col,0);
    add(c,d,mk((c.x+d.x)/2,fminf(c.y,d.y)-0.25f,c.z),col,0);
  }
  qsort(tri,ntri,sizeof(Tri),nearer);
  for(int i=0;i<ntri;i++){ Tri *q=&tri[i];
    C2D_DrawTriangle(q->x[0],q->y[0],q->col,q->x[1],q->y[1],q->col,q->x[2],q->y[2],q->col,0); }
}
static void update(u32 down,u32 held){
  circlePosition pad;
  hidCircleRead(&pad);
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
  if((down&KEY_Y) && !atk) atk=18; else if(atk) atk--;
  anim+=sqrtf(vel.x*vel.x+vel.z*vel.z)*1.8f; idle+=0.05f;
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

  hunter();
}
int main(void){
  gfxInitDefault(); C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
  C2D_Init(C2D_DEFAULT_MAX_OBJECTS); C2D_Prepare();
  consoleInit(GFX_BOTTOM,NULL);
  printf("\n ASHFALL movement test\n\n Circle Pad  move\n B           jump (twice)\n A           dash\n L/R         turn camera\n ZL          camera behind you\n Y           slash\n START       quit\n");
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
  C2D_Fini(); C3D_Fini(); gfxExit();
  return 0;
}
