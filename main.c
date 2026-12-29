#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RGB(r,g,b) C2D_Color32(r,g,b,255)
#define NEARZ 0.5f
typedef struct { float x,y,z; } V;

static V p, vel;
static float face, yaw, camx, camz, dashx, dashz;
static int jumps, dash, cool;
static float FOC=260.0f, scope, pitch;
static int gun, fire;
static struct { V p, v; int life; } shot[10];
static float camy=2.8f, ground;
typedef struct { float x0,x1,y0,y1,z0,z1; int r,g,b; } Box;
static Box map[220]; static int nmap;
static void block(float x,float z,float w,float d,float y0,float y1,int r,int g,int b){
  if(nmap<220){ Box q={x-w/2,x+w/2,y0,y1,z-d/2,z+d/2,r,g,b}; map[nmap++]=q; }
}
static void build(void){
  nmap=0;
  /* broken outer wall with battlements */
  for(int i=0;i<15;i++){
    float t=-28+i*4, h=3.0f+((i*7)%4)*0.6f;
    block(t,30,4,1.5f,0,h,92,82,104); block(t,-30,4,1.5f,0,h,92,82,104);
    block(30,t,1.5f,4,0,h,82,74,96); block(-30,t,1.5f,4,0,h,82,74,96);
    if(i&1){ block(t,30,1.6f,1.5f,h,h+0.8f,110,98,122); block(t,-30,1.6f,1.5f,h,h+0.8f,110,98,122); }
  }
  /* corner towers */
  for(int i=0;i<4;i++){
    float x=(i&1)?27:-27, z=(i&2)?27:-27;
    block(x,z,4,4,0,7,105,92,118); block(x,z,4.8f,4.8f,7,7.6f,135,120,140); block(x,z,2,2,7.6f,9.5f,70,50,80);
  }
  /* two arches to run through */
  for(int k=-1;k<=1;k+=2){
    block(-2.8f,k*13,1.4f,1.4f,0,4,150,135,145); block(2.8f,k*13,1.4f,1.4f,0,4,150,135,145);
    block(0,k*13,7.4f,1.6f,4,4.8f,170,152,160);
  }
  /* stepping platforms up to a high ledge (east) */
  block(10,-6,3.5f,3.5f,0,1.2f,120,105,115); block(14,-2,3.5f,3.5f,0,2.4f,130,112,122);
  block(16,3,4,4,0,3.6f,140,120,130); block(17,10,6,7,0,4.4f,150,128,138);
  block(17,10,1,1,4.4f,5.6f,60,190,255);
  /* shrine with glowing crystal (west) */
  block(-16,0,9,9,0,0.4f,110,100,125); block(-16,0,6,6,0.4f,0.9f,128,116,140);
  block(-16,0,1.6f,1.6f,0.9f,2.2f,90,80,100); block(-16,0,0.8f,0.8f,2.4f,3.6f,90,220,255);
  for(int i=0;i<4;i++){
    float x=-16+((i&1)?3.8f:-3.8f), z=(i&2)?3.8f:-3.8f;
    block(x,z,0.7f,0.7f,0,3.2f,160,145,155); block(x,z,0.5f,0.5f,3.2f,3.7f,255,150,40);
  }
  /* ruined pillars, rubble and crates */
  for(int i=0;i<6;i++){
    float z=-20+i*8;
    block(-7,z,1.2f,1.2f,0,1.5f+((i*5)%4),145,132,140);
    if(i!=3) block(7,z+3,1.2f,1.2f,0,1.2f+((i*3)%5)*0.8f,145,132,140);
  }
  static const float c[8][2]={{8,18},{9.3f,18.4f},{-12,-18},{-10.6f,-17},{20,-18},{-20,17},{-18.6f,18},{3,22}};
  for(int i=0;i<8;i++) block(c[i][0],c[i][1],1.2f,1.2f,0,1.1f,125,88,55);
  block(8.6f,18.2f,1.1f,1.1f,1.1f,2.1f,145,102,62);
}
/* push the player out of walls and find the floor under them */
static void collide(void){
  ground=0;
  for(int i=0;i<nmap;i++){
    Box *q=&map[i];
    float l=p.x-(q->x0-0.35f), r=(q->x1+0.35f)-p.x, n=p.z-(q->z0-0.35f), f=(q->z1+0.35f)-p.z;
    if(l<=0||r<=0||n<=0||f<=0) continue;
    if(p.y>=q->y1-0.4f){ if(q->y1>ground) ground=q->y1; }
    else if(p.y+1.8f>q->y0){
      float m=fminf(fminf(l,r),fminf(n,f));
      if(m==l) p.x-=l; else if(m==r) p.x+=r; else if(m==n) p.z-=n; else p.z+=f;
    }
  }
}

static V view(V w){
  float dx=w.x-camx, dz=w.z-camz, s=sinf(yaw), c=cosf(yaw);
  V r={dx*c-dz*s, w.y-camy, dx*s+dz*c+7.0f*(1-scope)};
  return r;
}
static float sx(V v){ return 200+v.x/v.z*FOC; }
static float sy(V v){ return 90+30*scope+pitch*FOC-v.y/v.z*FOC; }

static float lw=1;
static void line(V a,V b,u32 col){
  a=view(a); b=view(b);
  if(a.z<NEARZ && b.z<NEARZ) return;
  if(a.z<NEARZ || b.z<NEARZ){
    float t=(NEARZ-a.z)/(b.z-a.z);
    V m={a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, NEARZ};
    if(a.z<NEARZ) a=m; else b=m;
  }
  C2D_DrawLine(sx(a),sy(a),col,sx(b),sy(b),col,lw,0);
}
typedef struct { float x[3],y[3],z; u32 col; } Tri;
static Tri tri[5000]; static int ntri, atk, modeled;
static float anim, idle, run, squash;
static int hitno, comboWin, wasAir;
static float twist, spin, poseR, flip;
static float ease(float x){ x=fminf(fmaxf(x,0),1); return x*x*(3-2*x); }
static V mk(float x,float y,float z){ V v={x,y,z}; return v; }
static V world(V l){
  float w=twist*fminf(fmaxf((l.y-0.9f)/0.5f,0),1)+spin;
  float cw=cosf(w), sw=sinf(w), lx=l.x*cw+l.z*sw, lz=l.z*cw-l.x*sw;
  l.x=lx; l.z=lz;
  float s=sinf(face), c=cosf(face);
  return view(mk(p.x+l.x*c+l.z*s, p.y+l.y, p.z-l.x*s+l.z*c));
}
static V cross(V a,V b){ return mk(a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x); }
static V mid; static int solid;
static void add(V a,V b,V c,u32 col,float bias){
  modeled++;
  V v[3]={world(a),world(b),world(c)};
  if(ntri>=5000 || v[0].z<NEARZ || v[1].z<NEARZ || v[2].z<NEARZ) return;
  if(solid){
    V m=world(mid);
    V e=mk(v[1].x-v[0].x,v[1].y-v[0].y,v[1].z-v[0].z), f=mk(v[2].x-v[0].x,v[2].y-v[0].y,v[2].z-v[0].z);
    V n=cross(e,f);
    float out=n.x*(v[0].x-m.x)+n.y*(v[0].y-m.y)+n.z*(v[0].z-m.z);
    float see=n.x*v[0].x+n.y*v[0].y+n.z*v[0].z;
    if(out*see>0) return;
  }
  Tri *t=&tri[ntri++];
  for(int i=0;i<3;i++){ t->x[i]=sx(v[i]); t->y[i]=sy(v[i]); }
  t->z=(v[0].z+v[1].z+v[2].z)/3+bias; t->col=col;
}
static V norm(V a){ float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z); if(l<0.001f) return mk(1,0,0); return mk(a.x/l,a.y/l,a.z/l); }
static u32 tint(int r,int g,int b,float m){
  return RGB((int)fminf(r*m,255),(int)fminf(g*m,255),(int)fminf(b*m,255));
}
/* tapered six-sided piece between two joints */
static void limb(V a,V b,float wa,float wb,int r,int g,int bl){
  V d=mk(b.x-a.x,b.y-a.y,b.z-a.z), u=norm(cross(d,mk(0,0,1))), v=norm(cross(d,u));
  V q[2][10];
  for(int e=0;e<2;e++) for(int i=0;i<10;i++){
    V o=e?b:a; float w=(e?wb:wa)*0.55f, c=cosf(i*0.62832f)*w, n=sinf(i*0.62832f)*w;
    q[e][i]=mk(o.x+u.x*c+v.x*n, o.y+u.y*c+v.y*n, o.z+u.z*c+v.z*n);
  }
  mid=mk((a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2); solid=1;
  static const float sh[10]={1.18f,1.1f,0.97f,0.82f,0.68f,0.62f,0.7f,0.84f,0.98f,1.1f};
  for(int i=0;i<10;i++){
    int j=(i+1)%10; u32 col=tint(r,g,bl,sh[i]);
    add(q[0][i],q[0][j],q[1][j],col,0); add(q[0][i],q[1][j],q[1][i],col,0);
  }
  for(int i=1;i<9;i++){
    add(q[0][0],q[0][i],q[0][i+1],tint(r,g,bl,0.6f),0);
    add(q[1][0],q[1][i],q[1][i+1],tint(r,g,bl,1.2f),0);
  }
  solid=0;
}
/* round joint or armor pad */
static void orb(V o,float w,int r,int g,int b){
  V e[2][8];
  for(int j=0;j<2;j++) for(int i=0;i<8;i++){
    float an=i*0.7854f, y=(j?0.45f:-0.45f)*w;
    e[j][i]=mk(o.x+cosf(an)*w*0.9f, o.y+y, o.z+sinf(an)*w*0.9f);
  }
  mid=o; solid=1;
  for(int i=0;i<8;i++){
    int k=(i+1)%8; float m=1.0f+0.2f*cosf(i*0.7854f+2.0f);
    add(e[0][i],e[0][k],e[1][k],tint(r,g,b,m),-0.02f); add(e[0][i],e[1][k],e[1][i],tint(r,g,b,m),-0.02f);
    add(e[1][i],e[1][k],mk(o.x,o.y+w,o.z),tint(r,g,b,m*1.2f),-0.02f);
    add(e[0][i],e[0][k],mk(o.x,o.y-w,o.z),tint(r,g,b,m*0.7f),-0.02f);
  }
  solid=0;
}
static int nearer(const void *a,const void *b){
  float d=((const Tri*)b)->z-((const Tri*)a)->z;
  return (d>0)-(d<0);
}
static void hunter(void){
  ntri=0; modeled=0;
  float target=fminf(sqrtf(vel.x*vel.x+vel.z*vel.z)/0.14f,1);
  run+=(target-run)*0.12f; float speed=run;
  int air=p.y>ground+0.05f;
  if(wasAir && !air) squash=0.18f;
  wasAir=air; squash*=0.82f;
  float swing=air?0:sinf(anim)*0.5f*speed;
  float bob=(air?0:fabsf(cosf(anim))*0.09f*speed+sinf(idle)*0.02f)-squash;
  float lean=dash?0.42f:0.16f*speed;
  float hipY=0.95f+bob, chestY=1.55f+bob;
  /* attack curve: wind up, strike, settle */
  float t=atk?1-atk/18.0f:0;
  float wind=ease(t/0.25f), hitt=ease((t-0.25f)/0.35f), back=ease((t-0.7f)/0.3f);
  float cut=atk?-0.25f*wind+1.25f*hitt:0;
  float wantTw=atk?(hitno==1?-1:1)*(0.7f*wind-1.4f*hitt)*(1-back):sinf(anim)*0.22f*speed;
  if(gun && !atk) wantTw=0;
  twist+=(wantTw-twist)*(atk?0.6f:0.2f);
  if(atk) lean+=0.18f*hitt*(1-back);
  poseR+=((atk?0:speed)-poseR)*0.15f;
  if(air && jumps==2 && flip<6.283f) flip+=0.35f;
  if(!air) flip=0;
  spin=flip<6.283f?flip:0;
  float sway=sinf(idle*0.7f)*0.03f*(1-speed);
  V chest=mk(swing*0.06f+sway,chestY,lean);
  for(int k=-1;k<=1;k+=2){
    float z=swing*k*1.25f, lift=air?(vel.y>0?0.4f:0.18f)+(k>0?0.14f:0):fmaxf(0,cosf(anim)*k)*0.45f*speed;
    if(atk){ z+=k*0.28f*hitt*(1-back); }
    V hip=mk(k*0.14f,hipY,0), knee=mk(k*0.23f,0.52f+lift*0.6f-squash*0.5f,z*0.5f+0.1f+squash), foot=mk(k*0.3f,0.09f+lift,z-(air?0.15f:0));
    V mid=mk((hip.x+knee.x)/2,(hip.y+knee.y)/2,(hip.z+knee.z)/2+0.03f);
    limb(hip,mid,0.17f,0.22f,165,165,160); limb(mid,knee,0.22f,0.11f,150,150,146);
    orb(knee,0.085f,55,60,70); orb(mk(knee.x+k*0.07f,knee.y,knee.z),0.035f,60,170,255);
    V calf=mk((knee.x+foot.x)/2,(knee.y+foot.y)/2,(knee.z+foot.z)/2);
    limb(knee,calf,0.12f,0.2f,70,72,80); limb(calf,foot,0.2f,0.09f,155,155,150);
    orb(foot,0.065f,55,60,70);
    limb(mk(hip.x+k*0.08f,hip.y-0.06f,hip.z+0.03f),mk(mid.x+k*0.07f,mid.y-0.05f,mid.z+0.03f),0.1f,0.07f,190,190,184);
    limb(mk(knee.x,knee.y-0.07f,knee.z+0.07f),mk(foot.x,foot.y+0.1f,foot.z+0.08f),0.09f,0.05f,185,185,178);
    orb(mk(hip.x+k*0.05f,hip.y,hip.z),0.075f,55,60,70);
    for(int j=-1;j<=1;j++) limb(mk(foot.x+j*0.05f,foot.y-0.04f,foot.z+0.2f),mk(foot.x+j*0.07f,foot.y-0.055f,foot.z+0.31f),0.05f,0.02f,120,122,126);
    limb(foot,mk(foot.x,foot.y-0.04f,foot.z+0.22f),0.15f,0.08f,50,52,58);
  }
  limb(mk(0,hipY-0.05f,0),chest,0.26f,0.46f,55,55,62);
  limb(mk(0,hipY,0),mk(0,hipY+0.09f,0),0.36f,0.36f,85,75,55);
  for(int k=-1;k<=1;k+=2){
    limb(mk(k*0.03f,chestY-0.22f,lean*0.7f+0.14f),mk(k*0.17f,chestY-0.02f,lean+0.17f),0.1f,0.16f,150,150,146);
    limb(mk(k*0.2f,hipY+0.04f,0.17f),mk(k*0.21f,hipY-0.14f,0.19f),0.11f,0.1f,100,86,60);
    orb(mk(k*0.33f+chest.x,chestY,lean),0.14f,120,108,90);
  }
  limb(mk(-0.2f,chestY+0.02f,lean+0.2f),mk(0.16f,hipY+0.12f,0.2f),0.06f,0.06f,80,68,48);
  orb(mk(0,chestY-0.12f,lean+0.23f),0.035f,60,170,255);
  for(int j=0;j<4;j++){
    float u=0.14f+j*0.13f, y=hipY+(chestY-hipY)*u, z=lean*u+0.15f+0.04f*u;
    limb(mk(-0.11f,y,z),mk(0.11f,y,z),0.075f,0.075f,(j&1)?70:105,(j&1)?72:105,(j&1)?80:104);
  }
  for(int j=0;j<7;j++){
    float an=-1.9f+j*0.63f;
    limb(mk(sinf(an)*0.19f,hipY+0.07f,cosf(an)*0.19f),mk(sinf(an)*0.21f,hipY-0.06f,cosf(an)*0.21f),0.085f,0.075f,82,74,56);
  }
  limb(mk(-0.16f,chestY+0.06f,lean+0.14f),mk(0.16f,chestY+0.06f,lean+0.14f),0.09f,0.09f,110,96,80);
  limb(mk(0.22f,hipY+0.2f,lean-0.34f),mk(-0.24f,chestY+0.22f,lean-0.32f),0.07f,0.07f,40,42,52);
  limb(mk(-0.24f,chestY+0.22f,lean-0.32f),mk(-0.37f,chestY+0.4f,lean-0.31f),0.055f,0.05f,30,32,40);
  orb(mk(-0.38f,chestY+0.42f,lean-0.31f),0.035f,60,170,255);
  for(int k=-1;k<=1;k+=2){
    limb(mk(k*0.27f+chest.x,chestY+0.09f,lean),mk(k*0.47f+chest.x,chestY-0.05f,lean),0.14f,0.07f,170,170,164);
    orb(mk(k*0.37f+chest.x,chestY,lean+0.11f),0.035f,60,170,255);
  }
  /* hood, mask and eyes */
  V neck=mk(0,chestY+0.04f,lean+0.02f), top=mk(0,chestY+0.45f,lean-0.02f);
  limb(neck,top,0.38f,0.24f,95,82,68);
  limb(mk(0,chestY+0.1f,lean+0.15f),mk(0,chestY+0.32f,lean+0.16f),0.1f,0.2f,45,48,55);
  for(int k=-1;k<=1;k+=2)
    add(mk(k*0.02f,chestY+0.22f,lean+0.27f),mk(k*0.1f,chestY+0.29f,lean+0.25f),mk(k*0.09f,chestY+0.23f,lean+0.25f),RGB(60,170,255),-0.15f);
  /* sword arm, right hand */
  V rs=mk(0.3f+chest.x,chestY-0.02f,lean), ls=mk(-0.3f+chest.x,chestY-0.02f,lean);
  /* blade trails behind while running */
  V hand=mk(0.55f,1.0f+bob+0.1f*poseR,0.15f-0.4f*poseR-swing*0.3f);
  V tip=mk(1.0f-0.3f*poseR,0.35f+bob+0.4f*poseR,0.75f-2.1f*poseR-swing*0.3f);
  if(atk){
    V h[3], tp[3];
    for(int i=0;i<3;i++){
      float ei=cut-i*0.16f*hitt*(1-back), a=(hitno==1?-1.9f+ei*3.8f:1.9f-ei*3.8f), y=1.3f;
      h[i]=mk(sinf(a)*0.55f,y,cosf(a)*0.55f); tp[i]=mk(sinf(a)*1.7f,y-0.1f,cosf(a)*1.7f);
      if(hitno==2){ float u=2.4f-ei*3.4f;
        h[i]=mk(0.25f,1.4f+sinf(u)*0.55f,cosf(u)*0.55f); tp[i]=mk(0.25f,1.4f+sinf(u)*1.6f,cosf(u)*1.6f); }
    }
    hand=h[0]; tip=tp[0];
    for(int i=0;i<2;i++){
      u32 c=i?RGB(60,100,200):RGB(140,210,255);
      add(tp[i],tp[i+1],h[i],c,0.05f);
    }
  }
  V elbow=mk((rs.x+hand.x)/2+0.1f,(rs.y+hand.y)/2,(rs.z+hand.z)/2-0.08f);
  limb(rs,elbow,0.15f,0.11f,160,160,155); limb(elbow,hand,0.12f,0.1f,70,72,80);
  orb(elbow,0.065f,55,60,70); orb(hand,0.07f,55,60,70);
  limb(hand,tip,0.08f,0.015f,110,190,255);
  /* pistol arm, raised like the picture */
  float pump=swing*poseR;
  V el=mk(-0.58f+0.14f*poseR,chestY-0.2f-0.12f*poseR,lean+0.05f+pump*0.4f);
  V gh=mk(-0.7f+0.24f*poseR,chestY+0.12f-0.5f*poseR+sinf(idle)*0.02f,lean+0.18f+pump*0.9f);
  if(gun){
    float kick=fire>24?0.1f:0;
    el=mk(-0.58f,chestY-0.03f,lean+0.2f);
    gh=mk(-0.75f,chestY+kick,lean+0.62f-kick);
  }
  limb(ls,el,0.15f,0.11f,160,160,155); limb(el,gh,0.12f,0.1f,70,72,80);
  V muz=gun?mk(gh.x,gh.y+0.05f,gh.z+0.42f):mk(gh.x-0.1f,gh.y+0.18f,gh.z+0.38f);
  limb(gh,muz,0.13f,0.09f,30,32,40);
  if(fire>24) orb(muz,0.12f,150,220,255);
  orb(el,0.065f,55,60,70); orb(gh,0.07f,55,60,70);
  orb(mk(muz.x,muz.y+0.01f,muz.z+0.02f),0.035f,60,170,255);
  /* fingers, cuffs and forearm lights */
  for(int j=-1;j<=1;j++){
    limb(mk(hand.x+j*0.035f,hand.y+0.02f,hand.z+0.03f),mk(hand.x+j*0.035f,hand.y-0.04f,hand.z+0.08f),0.035f,0.022f,140,142,146);
    limb(mk(gh.x+j*0.035f,gh.y,gh.z+0.04f),mk(gh.x+j*0.035f,gh.y-0.06f,gh.z+0.07f),0.035f,0.022f,140,142,146);
  }
  orb(mk((elbow.x+hand.x)/2,(elbow.y+hand.y)/2+0.04f,(elbow.z+hand.z)/2),0.045f,190,190,184);
  orb(mk((el.x+gh.x)/2,(el.y+gh.y)/2+0.04f,(el.z+gh.z)/2),0.045f,190,190,184);
  limb(mk(gh.x,gh.y,gh.z+0.04f),mk(gh.x,gh.y-0.17f,gh.z),0.07f,0.06f,45,48,58);
  /* ragged cape */
  float flow=speed*0.5f+(dash?0.5f:0)+(air?0.3f:0);
  static const float low[11]={0.75f,0.45f,0.68f,0.32f,0.55f,0.28f,0.6f,0.34f,0.58f,0.42f,0.7f};
  V g[11][6];
  for(int i=0;i<11;i++) for(int j=0;j<6;j++){
    float t2=j/5.0f, x=(-0.36f+i*0.072f)*(1+t2*0.9f);
    float wave=sinf(idle*3+anim-j*0.8f+i*0.55f)*0.1f*t2*(0.4f+speed);
    float top2=chestY+0.1f, fold=(i&1)?0.04f*t2:0;
    g[i][j]=mk(x, top2+(low[i]+flow*0.5f-top2)*t2, lean-0.22f-t2*(0.12f+flow)-fold+wave);
  }
  for(int i=0;i<10;i++) for(int j=0;j<5;j++){
    u32 col=tint(92,80,66,((i&1)?0.8f:1.02f)-j*0.025f);
    add(g[i][j],g[i+1][j],g[i][j+1],col,0); add(g[i+1][j],g[i+1][j+1],g[i][j+1],col,0);
  }
  for(int i=0;i<10;i++){
    V m=mk((g[i][5].x+g[i+1][5].x)/2,fminf(g[i][5].y,g[i+1][5].y)-0.16f,g[i][5].z);
    add(g[i][5],g[i+1][5],m,tint(92,80,66,0.65f),0);
  }
  qsort(tri,ntri,sizeof(Tri),nearer);
  for(int i=0;i<ntri;i++){ Tri *q=&tri[i];
    C2D_DrawTriangle(q->x[0],q->y[0],q->col,q->x[1],q->y[1],q->col,q->x[2],q->y[2],q->col,0); }
}
static void update(u32 down,u32 held){
  circlePosition pad, cs;
  hidCircleRead(&pad); hidCstickRead(&cs);
  float sens=0.0003f;
  if(abs(cs.dx)>20) yaw+=cs.dx*sens;
  pitch=fminf(fmaxf(pitch,-0.4f),0.4f);
  if(held&KEY_DLEFT) yaw-=0.04f;
  if(held&KEY_DRIGHT) yaw+=0.04f;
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
  if((down&KEY_Y) && atk<6){ hitno=comboWin?(hitno+1)%3:0; atk=18; comboWin=36; } else if(atk) atk--;
  if(comboWin) comboWin--;
  anim+=sqrtf(vel.x*vel.x+vel.z*vel.z)*1.8f; idle+=0.05f;
  collide();
  if(p.y<=ground && vel.y<=0){ p.y=ground; vel.y=0; jumps=0; }
  camy+=(p.y+3.0f-camy)*0.1f;
  p.x=fminf(fmaxf(p.x,-29),29);
  p.z=fminf(fmaxf(p.z,-29),29);
  int aim=0;
  scope+=((aim?1.0f:0.0f)-scope)*0.3f;
  if(!aim) pitch*=0.8f;
  FOC=260+340*scope;
  camx+=(p.x-camx)*(0.15f+0.85f*scope);
  camz+=(p.z-camz)*(0.15f+0.85f*scope);
  if(aim) face=yaw;
  if(gun) gun--; if(fire) fire--;
  if((held&KEY_X) && !fire){
    fire=28; gun=40;
    float a=aim?yaw:face, dx=sinf(a), dz=cosf(a);
    for(int i=0;i<10;i++) if(!shot[i].life){
      /* (dz,-dx) is the character's right; the pistol is in the left hand */
      V o={p.x+dx*1.04f-dz*0.75f, p.y+1.6f, p.z+dz*1.04f+dx*0.75f};
      V to={p.x+dx*14, p.y+(aim?1.65f+pitch*14:1.4f), p.z+dz*14};
      float ex=to.x-o.x, ey=to.y-o.y, ez=to.z-o.z, k=0.6f/sqrtf(ex*ex+ey*ey+ez*ez);
      V v={ex*k, ey*k, ez*k};
      shot[i].p=o; shot[i].v=v; shot[i].life=30; break;
    }
  }
  for(int i=0;i<10;i++) if(shot[i].life){
    shot[i].p.x+=shot[i].v.x; shot[i].p.y+=shot[i].v.y; shot[i].p.z+=shot[i].v.z;
    shot[i].life--; if(shot[i].p.y<0) shot[i].life=0;
    for(int j=0;j<nmap;j++){ Box *q=&map[j]; V a=shot[i].p;
      if(a.x>q->x0 && a.x<q->x1 && a.y>q->y0 && a.y<q->y1 && a.z>q->z0 && a.z<q->z1) shot[i].life=0; }
  }
}
/* world-space quad, clipped at the near plane, with distance fog */
static void quad(V a,V b,V c,V d,int r,int g,int bl,int alpha){
  V in[4]={view(a),view(b),view(c),view(d)}, out[6]; int n=0;
  for(int i=0;i<4;i++){
    V u=in[i], v=in[(i+1)%4];
    if(u.z>=NEARZ) out[n++]=u;
    if((u.z>=NEARZ)!=(v.z>=NEARZ)){
      float t=(NEARZ-u.z)/(v.z-u.z);
      out[n++]=mk(u.x+(v.x-u.x)*t, u.y+(v.y-u.y)*t, NEARZ);
    }
  }
  if(n<3) return;
  float z=(in[0].z+in[1].z+in[2].z+in[3].z)/4, f=fminf(fmaxf((z-10)/45,0),0.8f);
  u32 col=C2D_Color32((int)(r+(60-r)*f),(int)(g+(35-g)*f),(int)(bl+(70-bl)*f),alpha);
  for(int i=1;i+1<n;i++)
    C2D_DrawTriangle(sx(out[0]),sy(out[0]),col,sx(out[i]),sy(out[i]),col,sx(out[i+1]),sy(out[i+1]),col,0);
}
static void drawBox(Box *q,float ex,float ez){
  V v[8];
  for(int i=0;i<8;i++) v[i]=mk((i&1)?q->x1:q->x0,(i&2)?q->y1:q->y0,(i&4)?q->z1:q->z0);
  int r=q->r,g=q->g,b=q->b, al=255;
  /* fade anything standing between the camera and the hunter */
  V h=view(mk(p.x,p.y+1,p.z));
  float L=1e9,R=-1e9,T=1e9,B=-1e9,near=1e9;
  for(int i=0;i<8;i++){
    V c=view(v[i]); if(c.z<near) near=c.z;
    if(c.z<NEARZ) c.z=NEARZ;
    L=fminf(L,sx(c)); R=fmaxf(R,sx(c)); T=fminf(T,sy(c)); B=fmaxf(B,sy(c));
  }
  if(near<h.z-0.5f && p.y<q->y1-0.1f && R>sx(h)-25 && L<sx(h)+25 && B>sy(h)-30 && T<sy(h)+30) al=90;
  if(ex<q->x0) quad(v[0],v[2],v[6],v[4],r*7/10,g*7/10,b*7/10,al);
  if(ex>q->x1) quad(v[1],v[3],v[7],v[5],r*7/10,g*7/10,b*7/10,al);
  if(ez<q->z0) quad(v[0],v[1],v[3],v[2],r*9/10,g*9/10,b*9/10,al);
  if(ez>q->z1) quad(v[4],v[5],v[7],v[6],r*9/10,g*9/10,b*9/10,al);
  if(camy>q->y1) quad(v[2],v[3],v[7],v[6],fminf(r*5/4,255),fminf(g*5/4,255),fminf(b*5/4,255),al);
}
typedef struct { float d; int i; } Item;
static int farfirst(const void *a,const void *b){
  float d=((const Item*)b)->d-((const Item*)a)->d;
  return (d>0)-(d<0);
}
static void draw(void){
  float hz=90+pitch*FOC;
  C2D_DrawRectSolid(0,0,0,400,hz,RGB(40,18,50));
  C2D_DrawRectSolid(0,hz-22,0,400,22,RGB(75,32,68));
  C2D_DrawRectSolid(0,hz,0,400,240-hz,RGB(48,36,58));
  /* moon stays in one compass direction */
  float m=atan2f(sinf(0.4f-yaw),cosf(0.4f-yaw));
  if(fabsf(m)<1.0f) C2D_DrawCircleSolid(200+tanf(m)*FOC,34,0,22,RGB(225,90,90));
  for(int i=-8;i<8;i++) for(int j=-8;j<8;j++){
    float x=i*4, z=j*4;
    V c=view(mk(x+2,0,z+2));
    if(c.z<-3 || c.z>42 || fabsf(c.x)>c.z+5) continue;
    int road=(i==-1||i==0||j==-1||j==0), k=((i+j)&1)*8;
    quad(mk(x,0,z),mk(x+4,0,z),mk(x+4,0,z+4),mk(x,0,z+4),(road?98:64)+k,(road?82:52)+k,(road?92:76)+k,255);
  }
  /* shadow sits on whatever is below */
  quad(mk(p.x-0.4f,ground+0.02f,p.z),mk(p.x,ground+0.02f,p.z-0.4f),mk(p.x+0.4f,ground+0.02f,p.z),mk(p.x,ground+0.02f,p.z+0.4f),20,12,24,255);
  /* camera position in the world */
  float ex=camx-sinf(yaw)*7, ez=camz-cosf(yaw)*7;
  static Item it[220]; int n=0, front[220], nf=0;
  for(int i=0;i<nmap;i++){
    Box *q=&map[i];
    V c=view(mk((q->x0+q->x1)/2,(q->y0+q->y1)/2,(q->z0+q->z1)/2));
    if(c.z<-4 || c.z>55 || fabsf(c.x)>c.z+7) continue;
    it[n].d=c.x*c.x+c.z*c.z; it[n].i=i; n++;
  }
  qsort(it,n,sizeof(Item),farfirst);
  /* boxes behind the hunter first, then the hunter, then the rest */
  for(int k=0;k<n;k++){
    Box *q=&map[it[k].i];
    int over;
    if(p.y>=q->y1-0.1f) over=0;
    else if(p.x<q->x0) over=ex<q->x0;
    else if(p.x>q->x1) over=ex>q->x1;
    else if(p.z<q->z0) over=ez<q->z0;
    else if(p.z>q->z1) over=ez>q->z1;
    else over=1;
    if(over) front[nf++]=it[k].i; else drawBox(q,ex,ez);
  }
  if(scope<0.5f) hunter();
  for(int k=0;k<nf;k++) drawBox(&map[front[k]],ex,ez);
  for(int i=0;i<10;i++) if(shot[i].life){
    float len=fminf(29-shot[i].life,3);
    V a=shot[i].p, b={a.x-shot[i].v.x*len, a.y-shot[i].v.y*len, a.z-shot[i].v.z*len};
    lw=5; line(a,b,RGB(40,140,255)); lw=2; line(a,b,RGB(230,250,255)); lw=1;
  }
}
int main(void){
  gfxInitDefault(); C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
  C2D_Init(8192); C2D_Prepare();
  osSetSpeedupEnable(true);
  irrstInit();
  build();
  p.z=-4;
  camz=p.z;
  consoleInit(GFX_BOTTOM,NULL);
  printf("\n ASHFALL - the ruined courtyard\n\n Circle Pad  move\n B           jump (twice)\n A           dash\n C-stick     turn camera\n X           shoot\n ZL          camera behind you\n Y           slash\n START       quit\n");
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
