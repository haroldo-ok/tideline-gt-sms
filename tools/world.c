// Tideline GT course renderer. usage: world <stage> <outprefix> [first count]
// writes <p>.idx (frames*168*256 palette idx), <p>.tab (sidecar), prints layout
#include "raster.h"
#define HORIZ 112       // horizon line; lower on screen = the car sits lower too
#define STEP 2.2f
#ifndef PER
#define PER 6
#endif
#ifndef STRIDE
#define STRIDE 1        // keep every Nth camera step (2 in the 1 MB build)
#endif
#ifdef LITE
#define SNAP 8           // backdrop moves in whole tiles, so its tiles are reused
#define GAPX 2           // half as many roadside objects
#define FARB(j) ((j)==0)
#else
#define SNAP 2
#define GAPX 1
#define FARB(j) 1
#endif
#ifndef LENPCT
#define LENPCT 100
#endif
//           // dash / band period in steps
#define VIEW 130
#define EXT (VIEW+20)
#define BR 104          // branch length
#define CAMB 9.0f       // car sits this far ahead of the camera
#define CAMH 3.8f
enum{K,WH,SK0,SK1,FARL,FARD,G0,G1,RD,CURB,LF,LD,TR,WA,A0,A1};
enum{O_NONE,O_PALM,O_PINE,O_HOUSE,O_HUT,O_TURB,O_CACT,O_ROCK,O_LAMP,O_TOWER,O_CHEV,O_LIGHTH,O_BOAT,O_CRYST,O_SPIRE,O_PYLON,O_TORCH};
typedef struct{int len;float k,g;int prof,objL,objR;}Sec; // k = curve per step*1000, g = grade %
typedef struct{const char*name;int back,start,finish;float hw;Sec s[24];}Stage;
// curvature units: radians/step*1000 (10 => R 220m)
static Stage ST[8]={
{"BREAKWATER BAY",0,1,0,5,{{70,0,0,0,O_PALM,O_LAMP},{50,5,0,0,O_PALM,O_LAMP},{60,5,3,0,O_PALM,O_BOAT},{40,0,-3,0,O_HUT,O_LAMP},{70,-8,0,0,O_PALM,O_LAMP},{50,0,0,1,O_HUT,O_PALM},{70,9,0,1,O_PALM,O_PALM},{50,0,4,0,O_ROCK,O_LIGHTH},{70,-6,-4,0,O_PALM,O_BOAT},{50,0,5,1,O_PALM,O_HUT},{60,-10,-5,0,O_ROCK,O_PALM},{50,10,0,0,O_PALM,O_BOAT},{50,-4,3,1,O_HUT,O_LIGHTH},{60,0,0,0,O_HUT,O_LAMP},{0}}},
{"CEDAR HOLLOW",1,0,0,5,{{40,0,0,2,O_PINE,O_PINE},{70,-7,4,2,O_PINE,O_ROCK},{50,0,-4,2,O_PINE,O_PINE},{60,10,0,3,O_ROCK,O_PINE},{60,-10,0,3,O_PINE,O_PINE},{50,0,5,2,O_PINE,O_TOWER},{70,7,-5,2,O_PINE,O_PINE},{50,0,0,2,O_ROCK,O_PINE},{60,-6,0,3,O_PINE,O_PINE},{50,11,3,3,O_PINE,O_ROCK},{50,-11,-3,3,O_PINE,O_PINE},{50,0,6,2,O_TOWER,O_PINE},{50,5,-6,2,O_PINE,O_PINE},{40,0,0,2,O_PINE,O_PINE},{0}}},
{"MIRROR FLATS",2,0,0,5,{{60,0,0,4,O_TURB,O_NONE},{80,4,0,4,O_TURB,O_ROCK},{60,0,3,4,O_ROCK,O_TURB},{60,-9,-3,4,O_CACT,O_CACT},{60,0,0,4,O_TURB,O_TURB},{70,6,0,4,O_CACT,O_ROCK},{60,-4,4,4,O_ROCK,O_TURB},{60,0,-4,4,O_CACT,O_CACT},{50,-8,0,4,O_ROCK,O_TURB},{50,0,5,4,O_TURB,O_CACT},{50,10,-5,4,O_CACT,O_ROCK},{50,-5,0,4,O_TURB,O_TURB},{60,8,0,4,O_TURB,O_CACT},{0}}},
{"WHITEWASH STEPS",3,0,0,5,{{50,0,0,5,O_HOUSE,O_LAMP},{60,8,4,5,O_HOUSE,O_LAMP},{50,-8,0,5,O_HOUSE,O_HOUSE},{50,0,-4,6,O_HOUSE,O_HOUSE},{70,10,0,6,O_PALM,O_HOUSE},{50,0,4,5,O_HOUSE,O_LIGHTH},{70,-10,-4,5,O_HOUSE,O_LAMP},{50,0,0,6,O_HOUSE,O_HOUSE},{50,0,6,6,O_HOUSE,O_PALM},{50,11,-6,5,O_HOUSE,O_LAMP},{50,-11,0,5,O_HOUSE,O_LIGHTH},{40,0,3,6,O_PALM,O_HOUSE},{60,6,0,6,O_HOUSE,O_PALM},{0}}},
{"EMBER MESA",4,0,0,5,{{50,0,0,7,O_CACT,O_ROCK},{60,-9,0,7,O_ROCK,O_CACT},{50,0,5,8,O_CACT,O_CACT},{70,9,-5,8,O_SPIRE,O_CACT},{50,0,0,7,O_CACT,O_SPIRE},{60,11,0,8,O_ROCK,O_ROCK},{60,-11,4,8,O_CACT,O_SPIRE},{50,0,-4,7,O_SPIRE,O_CACT},{50,0,6,7,O_SPIRE,O_ROCK},{50,10,-6,8,O_CACT,O_CACT},{50,-7,0,7,O_ROCK,O_SPIRE},{40,0,4,8,O_CACT,O_ROCK},{60,5,0,7,O_CACT,O_ROCK},{0}}},
{"AURORA PASS",5,0,1,5,{{50,0,0,9,O_PINE,O_PINE},{60,9,4,9,O_PINE,O_CRYST},{60,-9,0,9,O_CRYST,O_PINE},{50,0,-5,10,O_PINE,O_PINE},{60,12,0,10,O_PINE,O_CRYST},{60,-12,0,10,O_CRYST,O_PINE},{50,0,5,9,O_PINE,O_PINE},{60,7,-5,9,O_CRYST,O_CRYST},{60,-5,0,9,O_PINE,O_PINE},{50,0,0,9,O_CRYST,O_CRYST},{50,11,5,10,O_PINE,O_CRYST},{50,-6,-5,10,O_CRYST,O_PINE},{60,0,6,9,O_PINE,O_PINE},{60,-11,-6,9,O_PINE,O_CRYST},{90,0,0,9,O_PINE,O_PINE},{0}}},
{"LANTERN CAUSEWAY",6,0,1,5,{{50,0,0,11,O_LAMP,O_LAMP},{60,-8,0,11,O_LAMP,O_LAMP},{60,0,4,11,O_PYLON,O_PYLON},{60,8,-4,11,O_LAMP,O_LAMP},{50,0,0,12,O_TOWER,O_TOWER},{70,11,0,12,O_TOWER,O_LAMP},{70,-11,0,12,O_LAMP,O_TOWER},{50,0,4,11,O_PYLON,O_PYLON},{60,-6,-4,11,O_LAMP,O_LAMP},{50,0,0,12,O_TOWER,O_TOWER},{50,9,5,11,O_PYLON,O_LAMP},{60,-10,-5,12,O_TOWER,O_LAMP},{50,0,6,11,O_LAMP,O_PYLON},{60,10,-6,12,O_LAMP,O_TOWER},{90,0,0,11,O_LAMP,O_LAMP},{0}}},
{"COPPER ORCHARDS",7,0,1,5,{{50,0,0,13,O_PINE,O_PINE},{50,8,4,13,O_PINE,O_HUT},{50,-9,0,13,O_PINE,O_PINE},{40,0,-4,13,O_TURB,O_PINE},{50,12,0,13,O_PINE,O_TOWER},{50,-12,5,13,O_PINE,O_PINE},{40,0,-5,13,O_HUT,O_PINE},{50,7,0,13,O_PINE,O_ROCK},{40,-5,0,13,O_PINE,O_PINE},{80,0,0,13,O_PINE,O_PINE},{0}}},
};
// side profile: points beyond the shoulder, (distance from shoulder, height), materials per strip (a/b alternate by band)
typedef struct{float d,h;int a,b;}Pt;
typedef struct{Pt l[5],r[5];}Prof;
static Prof PF[14]={
/*0 beach: hill left, sea right*/{{{3,0,G0,G1},{12,.6,LF,LF},{26,9,LF,LF},{60,15,LD,LD},{120,15,LD,LD}},{{4,-.6,G0,G1},{11,-2.2,G0,G0},{13,-2.4,WH,WH},{150,-2.4,WA,WA},{160,-2.4,WA,WA}}},
/*1 beach town flats*/{{{8,0,G0,G1},{30,.5,LF,LF},{60,1,LF,LF},{90,1,LF,LF},{120,1,LF,LF}},{{8,0,G0,G1},{22,0,G0,G0},{40,-2,G0,G0},{100,-2.4,WA,WA},{160,-2.4,WA,WA}}},
/*2 forest*/{{{5,0,G0,G1},{20,2,G0,G0},{45,9,LD,LD},{90,18,LD,LD},{130,18,LD,LD}},{{5,0,G0,G1},{20,1,G0,G0},{45,6,LD,LD},{90,12,LD,LD},{130,12,LD,LD}}},
/*3 river gorge right, rock wall left*/{{{2,0,G0,G1},{5,7,TR,A1},{12,10,A1,A1},{60,16,LD,LD},{120,16,LD,LD}},{{4,-.3,G0,G1},{9,-5,TR,TR},{40,-5,WA,WA},{70,4,LD,LD},{130,14,LD,LD}}},
/*4 salt*/{{{6,0,G0,G1},{25,0,G0,G1},{60,0,G0,G0},{90,0,G0,G0},{150,0,G0,G0}},{{6,0,G0,G1},{25,0,G0,G1},{60,0,G0,G0},{90,0,G0,G0},{150,0,G0,G0}}},
/*5 terrace: wall left / sea right*/{{{3,0,G0,G1},{3.2,3,WH,A1},{14,3,G0,G0},{14.5,9,WH,WH},{60,10,LF,LF}},{{2,0,G0,G1},{2.2,.9,WH,WH},{3,.9,WH,WH},{3.3,-8,TR,TR},{160,-8,WA,WA}}},
/*6 town*/{{{5,0,G0,G1},{20,0,G0,G0},{40,2,LF,LF},{70,8,LF,LF},{120,8,LF,LF}},{{5,0,G0,G1},{20,0,G0,G0},{40,2,LF,LF},{70,8,LF,LF},{120,8,LF,LF}}},
/*7 desert*/{{{6,0,G0,G1},{25,1,G0,G0},{40,3,G0,G0},{60,4,G0,G0},{140,4,G0,G0}},{{6,0,G0,G1},{25,1,G0,G0},{40,3,G0,G0},{60,4,G0,G0},{140,4,G0,G0}}},
/*8 canyon*/{{{5,0,G0,G1},{8,5,A0,A1},{12,6,G1,G1},{16,15,A1,A1},{90,15,G1,G1}},{{5,0,G0,G1},{8,5,A0,A1},{12,6,G1,G1},{16,15,A1,A1},{90,15,G1,G1}}},
/*9 snow*/{{{4,0,G0,G1},{12,2,G0,G0},{35,9,G0,G1},{80,20,G1,G1},{130,20,G1,G1}},{{4,0,G0,G1},{12,1,G0,G0},{40,3,G0,G0},{80,8,G1,G1},{130,8,G1,G1}}},
/*10 ice cut*/{{{3,0,G0,G1},{5,6,WA,A1},{9,8,G0,G0},{60,16,G1,G1},{120,16,G1,G1}},{{4,0,G0,G1},{9,-4,A1,A1},{45,-4,WA,WA},{80,8,G1,G1},{130,14,G1,G1}}},
/*11 causeway over water*/{{{.6,0,G0,G1},{.7,1,A0,A0},{1.1,1,A0,A0},{1.2,-6,G1,G1},{170,-6,WA,WA}},{{.6,0,G0,G1},{.7,1,A0,A0},{1.1,1,A0,A0},{1.2,-6,G1,G1},{170,-6,WA,WA}}},
/*12 city*/{{{5,0,G0,G1},{12,0,G0,G0},{40,0,G0,G0},{70,0,G0,G0},{150,0,G0,G0}},{{5,0,G0,G1},{12,0,G0,G0},{40,0,G0,G0},{70,0,G0,G0},{150,0,G0,G0}}},
/*13 orchard*/{{{5,0,G0,G1},{16,.6,G1,G0},{34,3,G0,G0},{70,7,LD,LD},{130,8,LD,LD}},{{5,0,G0,G1},{16,.3,G1,G0},{34,1.5,G0,G0},{70,4,G1,G1},{130,9,LD,LD}}},
};
typedef struct{V p;float h,hw,k,g;int sec;float lim;Pt l[5],r[5];}Node;
#define MAXN 1400
static Node T[MAXN],B[2][400]; static int M,TN,fork; static Stage*S; static int TH;
static V at(const Node*n,float u,float y){return v3(n->p.x+cosf(n->h)*u,n->p.y+y,n->p.z-sinf(n->h)*u);}
static float ss(float t){if(t<0)t=0;if(t>1)t=1;return t*t*(3-2*t);}
static void build(int th){TH=th;S=&ST[th];
  int n=0;while(S->s[n].len){S->s[n].len=S->s[n].len*LENPCT/200*2;n++;} M=0;for(int i=0;i<n;i++)M+=S->s[i].len; fork=!S->finish;
  // round everything to the scenery period
  V p={0,0,0};float h=0;int si=0,left=S->s[0].len;float k=0,g=0;Prof cur=PF[S->s[0].prof];
  TN=M+(fork?0:EXT);
  for(int i=0;i<=TN;i++){
    Sec*s=&S->s[si];float tk=s->k/1000,tg=s->g/100; if(i>=M-30&&fork)tk=0,tg=0;if(i>M)tk=tg=0;
    float dk=.0006f; k+=tk>k+dk?dk:tk<k-dk?-dk:tk-k; float dg=.0025f; g+=tg>g+dg?dg:tg<g-dg?-dg:tg-g;
    Prof*q=&PF[s->prof];
    for(int j=0;j<5;j++){Pt*c=&cur.l[j],*t=&q->l[j];for(int z=0;z<2;z++){c->d+=(t->d-c->d)*.12f;c->h+=(t->h-c->h)*.12f;c->a=t->a;c->b=t->b;c=&cur.r[j];t=&q->r[j];}}
    Node*o=&T[i];o->p=p;o->h=h;o->k=k;o->g=g;o->sec=si;o->hw=S->hw+(fork?2.5f*ss((i-(M-40))/36.f):0);o->lim=1e9;
    memcpy(o->l,cur.l,sizeof cur.l);memcpy(o->r,cur.r,sizeof cur.r);
    p.x+=sinf(h)*STEP;p.z+=cosf(h)*STEP;p.y+=g*STEP;h+=k;
    if(--left<=0&&S->s[si+1].len){si++;left=S->s[si].len;}
  }
  if(fork)for(int b=0;b<2;b++){Node o=T[M];float kk=0;V c=o.p;float sgn=b?1:-1;
    for(int i=0;i<BR+EXT;i++){o.lim=(o.p.x-c.x)*cosf(T[M].h)-(o.p.z-c.z)*sinf(T[M].h);o.hw=S->hw+2.5f*(1-ss(i/50.f));o.k=kk;o.g=0;{Pt*q=b?o.l:o.r;for(int j=0;j<5;j++){q[j].d=3+j*j*5;q[j].h=0;q[j].a=G0;q[j].b=j?G0:G1;}}B[b][i]=o;
      float tk=i<45?.0055f:i<80?-.0055f:0;tk*=sgn;kk+=tk>kk+.0006f?.0006f:tk<kk-.0006f?-.0006f:tk-kk;
      if(i>=88)kk=0;
      o.p.x+=sinf(o.h)*STEP;o.p.z+=cosf(o.h)*STEP;o.h+=kk;}}
}
// ---------------------------------------------------------------- meshes
static V O;static float OC,OS;static float OB=1;
static V L(float x,float y,float z){return v3(O.x+x*OC+z*OS,O.y+y,O.z-x*OS+z*OC);}
static void q4(V a,V b,V c,V d,int m){quad(a,b,c,d,m,m,OB);}
static void box(float x0,float x1,float y0,float y1,float z0,float z1,int front,int side,int top){
  q4(L(x0,y0,z0),L(x1,y0,z0),L(x1,y1,z0),L(x0,y1,z0),front);
  q4(L(x0,y0,z0),L(x0,y0,z1),L(x0,y1,z1),L(x0,y1,z0),side);
  q4(L(x1,y0,z0),L(x1,y0,z1),L(x1,y1,z1),L(x1,y1,z0),side);
  q4(L(x0,y1,z0),L(x1,y1,z0),L(x1,y1,z1),L(x0,y1,z1),top);}
static void cone(float r,float y0,float y1,int n,int a,int b){for(int i=0;i<n;i++){float t=6.2832f*i/n+.4f,u=6.2832f*(i+1)/n+.4f;
  V q[3]={L(r*cosf(t),y0,r*sinf(t)),L(r*cosf(u),y0,r*sinf(u)),L(0,y1,0)};float m=cosf((t+u)/2);poly(q,3,m<0.1f?a:b,m<0.1f?a:b,OB);}}
static void rock(float r,float h,int a,int b){for(int i=0;i<6;i++){float t=1.0472f*i,u=t+1.0472f;float r2=r*.55f;int m=cosf(t+.5f)<0?a:b;
  q4(L(r*cosf(t),-.5f,r*sinf(t)),L(r*cosf(u),-.5f,r*sinf(u)),L(r2*cosf(u),h,r2*sinf(u)),L(r2*cosf(t),h,r2*sinf(t)),m);}
  V q[6];for(int i=0;i<6;i++)q[i]=L(r*.55f*cosf(1.0472f*i),h,r*.55f*sinf(1.0472f*i));poly(q,6,a,a,OB);}
static void obj(int t,const Node*n,int side,int idx){ // side -1 / +1
  float e=n->hw+.6f; float s=side; O=at(n,0,0);
  OC=cosf(n->h);OS=sinf(n->h); 
  #define PLACE(d,y) {V q=at(n,s*(e+(d)),y);O=q;}
  switch(t){
  case O_PALM:{PLACE(3.5f,-.3f) float b=s*-.9f;q4(L(-.22f,0,0),L(.22f,0,0),L(.15f+b,6.4f,0),L(-.15f+b,6.4f,0),TR);
    for(int i=0;i<7;i++){float a=6.2832f*i/7+.3f,c=cosf(a),d=sinf(a);V z=L(b,6.5f,0),m=L(b+1.5f*c,6.9f+.3f*fabsf(c),1.5f*d);
      V tip=L(b+3.f*c,5.4f,3.f*d);V o1=L(b+1.4f*c,6.2f,1.4f*d);int mt=i&1?LF:LD;quad(z,m,tip,o1,mt,mt,OB*1.01f);}break;}
  case O_PINE:{float d=3.2f+((idx*7)%5)*1.3f;PLACE(d,0) if(TH==7){for(int t2=0;t2<2;t2++){box(-.2f,.2f,-1,2.2f,-.1f,.1f,TR,TR,TR);O.y+=2;rock(2.1f,2.2f,t2?LF:A0,LD);O.y+=2;rock(1.6f,1.5f,t2?LF:A0,LF);O.y-=4;PLACE(d+6.5f,.3f)}break;} box(-.25f,.25f,-1,1.5f,-.1f,.1f,TR,TR,TR);int sn=TH==5;
    cone(2.3f,1.2f,5.5f,6,LF,LD);cone(1.8f,3.4f,7.3f,6,sn?WH:LF,sn?G1:LD);
    d+=6;PLACE(d,.8f)cone(2.6f,1,8,5,LF,LD);break;}
  case O_HOUSE:{float w=4+(idx%3);PLACE(w+1.5f+(side>0&&n->r[1].h<2&&n->r[3].h<-3?0:0),0) float h=4+((idx*5)%3)*1.7f;
    box(-w*.7f,w*.7f,-1,h,-3,4,WH,A1,FARL); if(idx&1){box(-w*.4f,w*.3f,h,h+2.2f,-1,3,WH,A1,A0);cone(1.6f,h+2.2f,h+3.6f,8,A0,A0);}
    OB=1.02f;box(-.9f,.9f,0,2.3f,-3.05f,-3,A0,A0,A0);for(int i=-1;i<=1;i+=2)q4(L(i*w*.45f-.45f,2.6f,-3.05f),L(i*w*.45f+.45f,2.6f,-3.05f),L(i*w*.45f+.45f,3.7f,-3.05f),L(i*w*.45f-.45f,3.7f,-3.05f),WA);
    { float x=-s*w*.7f*1.005f; for(int i=0;i<2;i++)q4(L(x,1.4f,-1.8f+i*3),L(x,1.4f,-.6f+i*3),L(x,2.8f,-.6f+i*3),L(x,2.8f,-1.8f+i*3),WA);} OB=1;break;}
  case O_HUT:{PLACE(5,-.1f) int c=(idx&1)?A0:CURB;box(-1.8f,1.8f,0,2.6f,-1.6f,1.6f,WH,c,c);OB=1.01f;q4(L(-.6f,0,-1.65f),L(.6f,0,-1.65f),L(.6f,1.9f,-1.65f),L(-.6f,1.9f,-1.65f),c);OB=1;
    q4(L(-2.2f,2.5f,-2),L(2.2f,2.5f,-2),L(1.8f,3.9f,0),L(-1.8f,3.9f,0),c);q4(L(-2.2f,2.5f,2),L(-2.2f,2.5f,-2),L(-1.8f,3.9f,0),L(-1.8f,3.9f,0),A1);q4(L(2.2f,2.5f,2),L(2.2f,2.5f,-2),L(1.8f,3.9f,0),L(1.8f,3.9f,0),A1);break;}
  case O_TURB:{PLACE(13,0) q4(L(-.5f,0,0),L(.5f,0,0),L(.25f,17,0),L(-.25f,17,0),WH);q4(L(.1f,0,-.05f),L(.5f,0,-.05f),L(.25f,17,-.05f),L(.05f,17,-.05f),A1);
    float ph=.6f*idx;for(int i=0;i<3;i++){float a=ph+2.0944f*i,c=cosf(a),d=sinf(a);q4(L(-.3f*d,17+.3f*c,-.3f),L(.5f*d+2*c,17-.5f*c+2*d,-.3f),L(8.5f*c,17+8.5f*d,-.3f),L(-.4f*d+2*c,17+.4f*c+2*d,-.3f),WH);}break;}
  case O_CACT:{PLACE(3+(idx%3)*2,-.2f) box(-.4f,.4f,0,4.2f,-.3f,.3f,LF,LD,LF);box(-1.5f,-.4f,1.5f,2.1f,-.2f,.2f,LF,LD,LF);box(-1.5f,-1,2,3.4f,-.2f,.2f,LF,LD,LF);box(.4f,1.4f,2.2f,2.8f,-.2f,.2f,LD,LD,LF);box(.9f,1.4f,2.7f,4,-.2f,.2f,LD,LD,LF);break;}
  case O_ROCK:PLACE(4+(idx%3)*1.5f,0) rock(1.8f+(idx%2),1.6f+(idx%3)*.8f,TH==0||TH==1?A1:A0,TH==2?A1:TR);break;
  case O_SPIRE:PLACE(12,0) rock(5,9,A0,A1);PLACE(12.5f,0) rock(3.2f,15,A0,A1);break;
  case O_LAMP:{PLACE(TH==6?.9f:1.4f,0) int c=TH==6?A1:FARD;box(-.1f,.1f,-1,5.6f,-.1f,.1f,c,c,c);float a=-s*1.6f;q4(L(0,5.4f,0),L(a,5.6f,0),L(a,5.9f,0),L(0,5.8f,0),c);OB=1.01f;box(a-.5f,a+.5f,5.2f,5.6f,-.2f,.2f,TH==6?CURB:WH,WH,WH);OB=1;break;}
  case O_TOWER:if(TH==6){PLACE(9,0) float h=10+((idx*7)%5)*4;int c=(idx&1)?FARD:LD;box(-5,5,0,h,-4,6,c,FARL,c);OB=1.01f;
      for(int r=0;r<(int)(h/3);r++){int cc=((r*5+idx)%3)?CURB:A0;q4(L(-4,1.2f+r*3,-4.05f),L(4,1.2f+r*3,-4.05f),L(4,2.4f+r*3,-4.05f),L(-4,2.4f+r*3,-4.05f),cc);
        float x=-s*5.03f;q4(L(x,1.2f+r*3,-3),L(x,1.2f+r*3,5),L(x,2.4f+r*3,5),L(x,2.4f+r*3,-3),((r+idx)%2)?WH:CURB);}OB=1;
    }else{PLACE(7,0) box(-1.5f,1.5f,6,8.5f,-1.5f,1.5f,TR,A1,A0);for(int i=-1;i<=1;i+=2)box(i*1.2f-.2f,i*1.2f+.2f,-1,6,-.2f,.2f,TR,TR,TR);cone(2.5f,8.5f,10.5f,4,CURB,A0);}break;
  case O_LIGHTH:PLACE(9,n->r[1].h) for(int r=0;r<5;r++){float a=1.9f-r*.2f;box(-a,a,r*2.4f-1,r*2.4f+1.4f,-a,a,r&1?CURB:WH,r&1?CURB:A1,WH);}box(-1.3f,1.3f,11,12.6f,-1.3f,1.3f,SK1,SK1,SK1);cone(1.8f,12.6f,14,6,CURB,CURB);break;
  case O_BOAT:{PLACE(34,-2.3f) q4(L(-3,0,0),L(2.4f,0,0),L(3.4f,1.1f,0),L(-3,1.1f,0),A0);V q[3]={L(-.2f,1.4f,0),L(2.6f,1.4f,0),L(-.2f,8,0)};poly(q,3,WH,WH,1);V r[3]={L(-.5f,1.4f,0),L(-2.4f,1.4f,0),L(-.5f,6.5f,0)};poly(r,3,CURB,CURB,1);break;}
  case O_CRYST:PLACE(4+(idx%3)*1.5f,0) cone(1.3f,-.5f,4.5f,5,WA,A1);PLACE(5.5f+(idx%3)*1.5f,0) cone(1,-.5f,3,5,A0,WA);break;
  case O_PYLON:{PLACE(.9f,0) box(-.5f,.5f,-6,15,-.6f,.6f,A0,A1,A0);if(side>0){O=at(n,0,0);box(-e-1.2f,e+1.2f,12,13,-.4f,.4f,A0,A1,A0);}
     PLACE(.9f,0) for(int i=-1;i<=1;i+=2){q4(L(0,14.8f,0),L(0,14.4f,0),L(0,1,i*STEP*11),L(0,1.3f,i*STEP*11),WH);}break;}
  }}
static void gantry(const Node*n,int kind){O=at(n,0,0);OC=cosf(n->h);OS=sinf(n->h);float e=n->hw+1;
  for(int i=-1;i<=1;i+=2)box(i*e-.35f,i*e+.35f,-1,6.6f,-.35f,.35f,A0,A1,A0);
  float w=2*(e+.4f)/10;for(int r=0;r<2;r++)for(int i=0;i<10;i++){float x=-e-.4f+w*i;int m=((i+r)&1)?(kind?K:CURB):WH;q4(L(x,5+r*.9f,0),L(x+w,5+r*.9f,0),L(x+w,5.9f+r*.9f,0),L(x,5.9f+r*.9f,0),m);}}
static void chev(const Node*n,int side,int dir){float e=n->hw+2.0f;O=at(n,side*e,0);OC=cosf(n->h);OS=sinf(n->h);
  box(-1.1f,1.1f,.6f,2.2f,-.05f,.05f,CURB,CURB,CURB);OB=1.02f;for(int i=0;i<2;i++){float x=(-.6f+i*.9f)*dir;float t=.45f*dir;
   q4(L(x,.7f,-.08f),L(x+t,.7f,-.08f),L(x+2*t,1.4f,-.08f),L(x+t,1.4f,-.08f),WH);q4(L(x+t,1.4f,-.08f),L(x+2*t,1.4f,-.08f),L(x+t,2.1f,-.08f),L(x,2.1f,-.08f),WH);}OB=1;}
static void portal(const Node*n,int side){O=at(n,0,0);OC=cosf(T[M].h);OS=sinf(T[M].h);float e=n->hw+1.2f,h=6.5f;int a=TH==5?G1:TH==6?FARD:TR,b=TH==2||TH==4?A1:TH==0?LD:A1;
  // wall, arch hole, interior
  float in=n->lim*side; // distance to centre line, positive
  float xl=side<0?-60:-in,xr=side<0?in:60;
  q4(L(xl,-2,0),L(-e,-2,0),L(-e,24,0),L(xl,16,0),a);q4(L(e,-2,0),L(xr,-2,0),L(xr,16,0),L(e,24,0),a);
  q4(L(-e,h+2,0),L(e,h+2,0),L(e,24,0),L(-e,24,0),a);
  V l[4]={L(-e,h-2,0),L(-e,h+2,0),L(-e*.5f,h+2,0),L(-e*.5f,h+.6f,0)},r[4]={L(e,h-2,0),L(e,h+2,0),L(e*.5f,h+2,0),L(e*.5f,h+.6f,0)};poly(l,4,b,b,1);poly(r,4,b,b,1);
  q4(L(-e*.5f,h+.6f,0),L(e*.5f,h+.6f,0),L(e*.5f,h+2,0),L(-e*.5f,h+2,0),b);
  OB=1.01f;for(int i=-1;i<=1;i+=2)q4(L(i*e,0,-.1f),L(i*(e+.9f),0,-.1f),L(i*(e+.9f),h+2,-.1f),L(i*e,h-1,-.1f),WH);OB=1;
  q4(L(-e-2,0,.4f),L(e+2,0,.4f),L(e+2,h+3,.4f),L(-e-2,h+3,.4f),K);}
// ---------------------------------------------------------------- ribbons
static void strip(const Node*a,const Node*b,float u0,float u1,float y0,float y1,float v0,float v1,float z0,float z1,int m,float bias){
  // clip to branch centre line
  if(a->lim<1e8){float la=a->lim,lb=b->lim;(void)lb;
    if(a->lim==0&&b->lim==0)return; float s=b->lim>0?1:-1; float A=-la,Bc=-lb; // centre line at u=-lim
    #define CL(u,c) if(s<0){if(u>c)u=c;}else{if(u<c)u=c;}
    CL(u0,A)CL(u1,A)CL(v0,Bc)CL(v1,Bc) if(fabsf(u1-u0)<.01f&&fabsf(v1-v0)<.01f&&fabsf(y1-y0)<.01f)return;}
  quad(at(a,u0,y0),at(a,u1,y1),at(b,v1,z1),at(b,v0,z0),m,m,bias);}
static void ribbon(Node*N,int i,int gi){Node*a=&N[i],*b=&N[i+1];int band=((gi%PER)+PER)%PER<PER/2;
  float w=a->hw,x=b->hw;
  strip(a,b,-w,w,0,0,-x,x,0,0,RD,1);
  for(int s=-1;s<=1;s+=2){strip(a,b,s*w,s*(w+.6f),0,0,s*x,s*(x+.6f),0,0,band?CURB:WH,1.003f);
    if(((gi%PER)+PER)%PER<2)strip(a,b,s*w/3-.13f,s*w/3+.13f,.0f,.0f,s*x/3-.13f,s*x/3+.13f,0,0,WH,1.004f);
    Pt*p=s<0?a->l:a->r,*q=s<0?b->l:b->r;float d0=0,h0=0,e0=0,g0=0;
    for(int j=0;j<5;j++){strip(a,b,s*(w+.6f+d0),s*(w+.6f+p[j].d),h0,p[j].h,s*(x+.6f+e0),s*(x+.6f+q[j].d),g0,q[j].h,band||!FARB(j)?p[j].a:p[j].b,.999f);
      d0=p[j].d;h0=p[j].h;e0=q[j].d;g0=q[j].h;}}
}
static void scenery(Node*n,int gi,const Sec*s,float inner){ // inner: 0 none, else suppress that side
  int l=s->objL,r=s->objR;
  static const int gap[]={999,12,6,12,18,48,12,12,24,18,12,60,36,12,36,24,12};
  static const int off[]={0,0,3,6,9,20,3,9,6,9,0,30,15,3,18,12,0};
  if(l&&inner!=-1&&((gi-off[l]+2400)%(gap[l]*GAPX))==0)obj(l,n,-1,(gi/gap[l]/GAPX)%4);
  int o=off[r]+(l==r&&gap[r]>6&&r!=O_PYLON&&r!=O_LAMP?gap[r]/2:0);
  if(r&&inner!=1&&((gi-o+2400)%(gap[r]*GAPX))==0)obj(r,n,1,(gi/gap[r]/GAPX+1)%4);
  if(fabsf(n->k)>.0065f&&gi%(PER*GAPX)==0&&n->lim>1e8)chev(n,n->k>0?-1:1,n->k>0?1:-1);
}
static unsigned hsh(unsigned x){x^=x>>15;x*=0x2c1b3c6d;x^=x>>12;x*=0x297a2d39;return x^(x>>15);}
// far backdrop: polygons on a cylinder; yaw snapped
static void bpoly(float a0,float y0,float a1,float y1,float a2,float y2,float yaw,float dy,int m){
  // direct screen-space triangles behind everything
  float p[3][3]={{a0+yaw,CY-y0+dy,1e-6f},{a1+yaw,CY-y1+dy,1e-6f},{a2+yaw,CY-y2+dy,1e-6f}};tri2(p[0],p[1],p[2],m,m,1);}
static void backdrop(float head,float hy){
  for(int y=24;y<192;y++){float t=(y-26)/(HORIZ-62.f);for(int x=0;x<256;x++){int c;
     static const int bay[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
     int lv=t<0?0:(int)(t*8);c=y>=HORIZ-32?SK1:lv*2>bay[y&3][x&3]?SK1:SK0; fb[y*W+x]=c;}}
  for(int y=0;y<24;y++)memset(fb+y*W,SK0,W);
  int hor=(int)(CY+hy);int gm=(TH==0||TH==3||TH==6)?WA:TH==1?LD:TH==5?G1:G0;
  if(TH==0||TH==3||TH==6){}
  float P=512;float yaw=-fmodf(roundf(head*F/SNAP)*SNAP,P);
  for(int rep=-2;rep<=2;rep++){float o=yaw+rep*P+128;
   if(TH==0||TH==3||TH==5||TH==4||TH==7){ // sun / moon as polygon fan
     float r=TH==5?9:15,cy=TH==3?16:TH==5?48:34;for(int i=0;i<12;i++){float a=.5236f*i,b=a+.5236f;if(CY-cy+hy>24+r)bpoly(60,cy,60+r*cosf(a),cy+r*sinf(a),60+r*cosf(b),cy+r*sinf(b),o,hy,TH==5?WH:TH==3?CURB:WH);}}
   int n=TH==6?16:8;
   for(int i=0;i<n;i++){unsigned h=hsh(i*31+TH*977+5);float x=i*P/n,w=P/n;float ht;
     switch(TH){
     case 0: case 3: ht=6+h%10; if(h&0x100){bpoly(x,0,x+w*.45f,ht,x+w*.45f,0,o,hy,FARL);bpoly(x+w*.45f,0,x+w*.45f,ht,x+w,0,o,hy,FARD);}break;
     case 4: ht=14+h%16;{float a=x+4,b=x+w-6,c=a+7,d=b-7;bpoly(a,0,c,ht,d,ht,o,hy,FARL);bpoly(a,0,d,ht,b,0,o,hy,FARL);bpoly(d-9,0,d-4,ht,d,ht,o,hy,FARD);bpoly(d-9,0,d,ht,b,0,o,hy,FARD);break;}
     case 6: ht=8+h%26;{float b=x+w*.8f;bpoly(x,0,x,ht,b,ht,o,hy,FARD);bpoly(x,0,b,ht,b,0,o,hy,FARD);if(h&0x200){bpoly(x+4,ht-4,x+4,ht-6,b-4,ht-6,o,hy,CURB);bpoly(x+4,ht-4,b-4,ht-6,b-4,ht-4,o,hy,CURB);}break;}
     default: ht=16+h%20;{float m=x+w*(.35f+(h>>8)%30/100.f);bpoly(x-w*.35f,0,m,ht,m-4,0,o,hy,FARL);bpoly(m-4,0,m,ht,x+w*1.35f,0,o,hy,FARD);
       if(TH==5||TH==1){float s=.3f;bpoly(m-s*(m-x+w*.35f),ht*(1-s),m,ht,m-2,ht*(1-s*1.25f),o,hy,WH);}}
     }}}
  for(int y=hor<0?0:hor;y<H;y++)memset(fb+y*W,gm,W);
  for(int i=0;i<W*H;i++)zb[i]=0;
}
static Node*brN(int b,int i){return &B[b][i];}
// frame at global step t; b=-1 on trunk, else branch b with t>=M
static Node*nodeOn(int b,int t){if(t<0)t=0;if(t<=M&&!(b>=0&&t==M))return &T[t];if(!fork)return &T[t>TN?TN:t];return &B[b<0?0:b][t-M];}
static float camP;
static void frame(int b,int t,FILE*tab){
  // camera rides CAMB behind step t's car node; interpolate exactly on nodes (camera node = t)
  Node c; if(t<=M&&b<0)c=T[t];else c=*nodeOn(b,t);
  // look a little into the curve; pitch follows the slope of the next few metres
  float g=0,hd=0;for(int i=0;i<8;i++){Node*q=nodeOn(b,t+i);if(b<0&&t+i>M)q=&T[M];g+=q->g;hd+=q->h;}g/=8;hd/=8;
  V p=c.p;p.y+=CAMH;setcam(p,hd,atanf(g)*.75f);camP=atanf(g)*.75f;
  float hy=roundf(F*tanf(camP)/SNAP)*SNAP;
  backdrop(hd,hy);
  int t0=t-1<0?0:t-1; int far=t+VIEW;
  for(int i=far;i>=t0;i--){
    if(i<(fork?M:TN)){ribbon(T,i,i);scenery(&T[i],i,&S->s[T[i].sec],0);
      if(S->start&&i==14)gantry(&T[i],0);
      if(!fork&&i==M-60)gantry(&T[i],1);}
    else if(fork)for(int q=0;q<2;q++){int j=i-M;if(j>=BR+EXT-1)continue; if(j<=BR-8){ribbon(B[q],j,i);
        if(j>12)scenery(&B[q][j],i,&S->s[T[M].sec],q?-1:1);} if(j==BR-8)portal(&B[q][j],q?1:-1);}
  }
  // central divider sign
  if(fork&&M+34>=t0&&M+34<far){Node n=T[M];n.p.x+=sinf(n.h)*STEP*34;n.p.z+=cosf(n.h)*STEP*34;n.hw=0;O=n.p;OC=cosf(n.h);OS=sinf(n.h);
    float d=2.6f;for(int i=0;i<2;i++){float o=i?1.3f:-1.3f;int s=i?1:-1;box(o-1.2f,o+1.2f,1,3.2f,0,.2f,A0,A0,A0);OB=1.02f;V q[3]={L(o-s*.7f,1.3f,-.05f),L(o-s*.7f,2.9f,-.05f),L(o+s*.8f,2.1f,-.05f)};poly(q,3,WH,WH,OB);OB=1;}(void)d;}
  // sidecar, 32 bytes: 14 centre x ((px-128)/2), 14 y (0 = hidden), curve, grade, half width
  if(tab){unsigned char rec[64];memset(rec,0,64);float miny=300;
    static const float dep[14]={7,8.5,10,11.2,12.5,16,21,27.5,35,46,60,80,110,150};
    for(int i=0;i<14;i++){float f=dep[i]/STEP;int k=f;f-=k;Node*a=nodeOn(b,t+k),*q=nodeOn(b,t+k+1);if(b<0&&t+k>=M){a=&T[M];q=&T[M];}
      V w=v3(a->p.x+(q->p.x-a->p.x)*f,a->p.y+(q->p.y-a->p.y)*f,a->p.z+(q->p.z-a->p.z)*f);V v=toview(w);float x=CX+F*v.x/v.z,y=CY-F*v.y/v.z;int hidden=y>miny+1.5f;if(y<miny)miny=y;
      if(b<0&&t+k>=M&&i>4)hidden=1; if(b>=0&&t+k>=M+BR-9)hidden=1;
      float sx=roundf((x-128)/2);rec[i]=(signed char)(sx<-127?-127:sx>127?127:sx);rec[14+i]=hidden?0:(y>191?191:y);}
    Node*car=nodeOn(b,t+4);if(b<0&&t+4>M)car=&T[M];
    rec[28]=(signed char)roundf(car->k*4000);rec[29]=(signed char)roundf(car->g*1000);rec[30]=(unsigned char)roundf(car->hw*16);
    fwrite(rec,1,32,tab);}
}
int main(int c,char**v){int th=atoi(v[1]);rinit(256,192);CY=HORIZ;build(th);
  if(c>4){int b=atoi(v[3]),t=atoi(v[4]);frame(b,t,0);fwrite(fb,1,W*H,stdout);return 0;}
  if(c==3&&!strcmp(v[2],"info")){printf("%s %d %d\n",S->name,M,fork);return 0;}
  char n[256];sprintf(n,"%s.idx",v[2]);FILE*f=fopen(n,"wb");sprintf(n,"%s.tab",v[2]);FILE*t=fopen(n,"wb");
  int end=fork?M:M-20;
  for(int i=0;i<end;i+=STRIDE){frame(-1,i,t);fwrite(fb+24*W,1,W*168,f);}
  if(fork)for(int b=0;b<2;b++)for(int i=0;i<BR-9;i+=STRIDE){frame(b,M+i,t);fwrite(fb+24*W,1,W*168,f);}
  printf("%d %d %d\n",(end+STRIDE-1)/STRIDE,fork?(BR-9+STRIDE-1)/STRIDE:0,fork);return 0;}
