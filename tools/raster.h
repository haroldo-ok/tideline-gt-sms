// tiny software polygon renderer: float z-buffer, flat palette-index materials
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct{float x,y,z;}V;
static int W=256,H=192; static float CX=128,CY=88,F=170;
static unsigned char *fb; static float *zb;
static V camp; static float ch,sh,cp,sp; // heading / pitch
static V v3(float x,float y,float z){V r={x,y,z};return r;}
static V sub(V a,V b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static V add(V a,V b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static V cross(V a,V b){return v3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V norm(V a){float l=sqrtf(dot(a,a));if(l<1e-9f)l=1;return v3(a.x/l,a.y/l,a.z/l);}
static void rinit(int w,int h){W=w;H=h;fb=malloc(w*h);zb=malloc(w*h*4);}
static void rclear(int c){memset(fb,c,W*H);for(int i=0;i<W*H;i++)zb[i]=0;}
static void setcam(V p,float head,float pitch){camp=p;ch=cosf(head);sh=sinf(head);cp=cosf(pitch);sp=sinf(pitch);}
// world: +y up, heading 0 looks +z, x right
static V toview(V a){a=sub(a,camp);float x=a.x*ch-a.z*sh,z=a.x*sh+a.z*ch;float y=a.y*cp-z*sp;z=z*cp+a.y*sp;return v3(x,y,z);}
static void tri2(const float*a,const float*b,const float*c,int m0,int m1,float bias){
  float area=(b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1]); if(fabsf(area)<1e-6f)return;
  float mny=fminf(a[1],fminf(b[1],c[1])),mxy=fmaxf(a[1],fmaxf(b[1],c[1]));
  float mnx=fminf(a[0],fminf(b[0],c[0])),mxx=fmaxf(a[0],fmaxf(b[0],c[0]));
  if(mxx<0||mxy<0||mnx>W||mny>H)return;
  int y0=mny<0?0:(int)ceilf(mny-.5f),y1=mxy>H?H-1:(int)floorf(mxy-.5f);
  int x0=mnx<0?0:(int)ceilf(mnx-.5f),x1=mxx>W?W-1:(int)floorf(mxx-.5f);
  float ia=1/area;
  for(int y=y0;y<=y1;y++){float py=y+.5f;
    // span solve by edges
    float lo=x0,hi=x1; const float*p[3]={a,b,c};
    float xs[2];int n=0;float L=1e9,R=-1e9;
    for(int e=0;e<3;e++){const float*q=p[e],*r=p[(e+1)%3];
      if((q[1]<=py)!=(r[1]<=py)){float t=(py-q[1])/(r[1]-q[1]);float x=q[0]+t*(r[0]-q[0]);if(x<L)L=x;if(x>R)R=x;}}
    (void)xs;(void)n;
    int xa=(int)ceilf(fmaxf(L-.5f-2e-3f,lo)),xb=(int)floorf(fminf(R-.5f+2e-3f,hi));
    if(xa>xb)continue;
    #define BC(px,u,v,w) float v=((px-a[0])*(c[1]-a[1])-(c[0]-a[0])*(py-a[1]))*ia,w=((b[0]-a[0])*(py-a[1])-(px-a[0])*(b[1]-a[1]))*ia,u=1-v-w;
    BC((xa+.5f),u,v,w) float iz=u*a[2]+v*b[2]+w*c[2];
    BC((xa+1.5f),u2,v2,w2) float dz=u2*a[2]+v2*b[2]+w2*c[2]-iz;
    for(int x=xa;x<=xb;x++,iz+=dz){int i=y*W+x;float k=iz*bias;if(k>zb[i]){zb[i]=k;fb[i]=((x^y)&1)?m1:m0;}}
  }}
#define NEARZ 0.6f
// m0/m1 checker dither pair
static const int*RM=0; // optional material remap
static void poly(const V*w,int n,int m0,int m1,float bias){if(RM){m0=RM[m0];m1=RM[m1];}
  V t[12],o[16];int k=0; for(int i=0;i<n;i++)t[i]=toview(w[i]);
  for(int i=0;i<n;i++){V a=t[i],b=t[(i+1)%n];int ia=a.z>NEARZ,ib=b.z>NEARZ;
    if(ia)o[k++]=a; if(ia!=ib){float s=(NEARZ-a.z)/(b.z-a.z);o[k++]=v3(a.x+s*(b.x-a.x),a.y+s*(b.y-a.y),NEARZ);}}
  if(k<3)return; float s[16][3];
  for(int i=0;i<k;i++){s[i][0]=CX+F*o[i].x/o[i].z;s[i][1]=CY-F*o[i].y/o[i].z;s[i][2]=1/o[i].z;}
  for(int i=1;i+1<k;i++)tri2(s[0],s[i],s[i+1],m0,m1,bias);}
static void quad(V a,V b,V c,V d,int m0,int m1,float bias){V q[4]={a,b,c,d};poly(q,4,m0,m1,bias);}
