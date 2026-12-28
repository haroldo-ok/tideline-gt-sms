// renders every vehicle sprite and the title picture
#include "cars.h"
static void out(int x,int y,int w,int h,FILE*f){for(int j=0;j<h;j++)fwrite(fb+(y+j)*W+x,1,w,f);}
int main(int c,char**v){rinit(256,192);FILE*f=fopen("gen/cars.raw","wb");
  // three player cars: 9 yaw poses x brake 0/1 at 9.6 m; cam height as the road camera
  for(int m=0;m<3;m++)for(int b=0;b<2;b++)for(int i=-4;i<=4;i++){rclear(0);float dep=12.4f;setcam(v3(0,3.8f,-dep),0,0);F=170;CX=128;CY=88;float a=i*.115f;cy_=cosf(a);sy_=sinf(a);roll=-i*.012f;yOff=0;if(m==2)plover(b);else if(m)skua(b);else hero(b);
    out(108,121,40,32,f);}
  long hero_end=ftell(f);
  // small hero for the route map
  rclear(0);setcam(v3(0,3.8f,-24),0,0);cy_=1;sy_=0;roll=0;hero(0);out(120,102,16,16,f);
  // traffic at 5 distances: hatch, van, truck, bus, motorbike, rival (ground line fixed at the bottom of a 48x48 window)
  float dp[5]={40,27,20,14.8,12.3},rear[6]={1.7f,2.2f,2.9f,3.2f,1.0f,1.95f};void(*fn[6])()={hatch,van,truck,bus,bike,rival};
  for(int k=0;k<6;k++)for(int i=0;i<5;i++){rclear(0);setcam(v3(0,3.8f,-dp[i]-(k==2||k==3?1.0f:0)),0,0);cy_=1;sy_=0;roll=0;fn[k]();
    int gy=88+(int)(3.8f*170/(dp[i]+(k==2||k==3?1.0f:0)-rear[k])+1);out(128-24,gy-48,48,48,f);}
  fclose(f);
  // ---- title picture: polygon beach, big car, extruded block logo
  #include "../gen/font.inc"
  rinit(256,192);rclear(2);F=230;CX=128;CY=112;setcam(v3(0,2.2f,-6.2f),0,0);
  V sun[14];for(int i=0;i<14;i++)sun[i]=v3(20+50*cosf(.5236f*i),70+50*sinf(.5236f*i),900);poly(sun,12,13,13,1);
  for(int i=0;i<5;i++){static float hx[]={-560,-420,-250,300,470},hh[]={70,110,60,50,90};V a=v3(hx[i]-120,0,1000),b=v3(hx[i],hh[i],1000),c=v3(hx[i]+130,0,1000),m=v3(hx[i]+20,0,1000);V p[3]={a,b,m},q[3]={m,b,c};poly(p,3,6,6,1);poly(q,3,7,7,1);}
  #define QD(x0,z0,x1,z1,x2,z2,x3,z3,c,bi) {V q[4]={v3(x0,0,z0),v3(x1,0,z1),v3(x2,0,z2),v3(x3,0,z3)};poly(q,4,c,c,bi);}
  QD(-900,-3.5f,900,-3.5f,900,900,-900,900,9,.9f) QD(-90,-3.5f,14,-3.5f,2,420,-90,420,10,.95f) QD(9,-3.5f,10.5f,-3.5f,3,420,2,420,1,.96f)
  QD(-40,-3.5f,-4.8f,-3.5f,-6,420,-300,420,11,.97f)
  QD(-4.2f,-3.5f,5,-3.5f,-.3f,420,-3.0f,420,12,1) QD(-4.7f,-3.5f,-4.2f,-3.5f,-3.0f,420,-3.5f,420,1,1.01f) QD(5,-3.5f,5.5f,-3.5f,.2f,420,-.3f,420,1,1.01f)
  for(int k=0;k<4;k++){float z=8+k*14.f,x=(k==0?-7.4f:-8.5f),h=k==0?4.6f:6;V t[4]={v3(x-.2f,0,z),v3(x+.2f,0,z),v3(x+.9f,h,z),v3(x+.65f,h,z)};poly(t,4,14,14,1.02f);
    for(int i=0;i<7;i++){float a=.8976f*i+.3f,c=cosf(a),d=sinf(a);V q[4]={v3(x+.8f,h,z),v3(x+.8f+1.1f*c,h+.5f,z+d),v3(x+.8f+2.3f*c,h-.5f,z+2*d),v3(x+.8f+1.f*c,h-.05f,z+d)};poly(q,4,i&1?11:7,i&1?11:7,1.03f);}}
  // car, remapped into the title palette
  unsigned char*bg=malloc(W*H);memcpy(bg,fb,W*H);rclear(255);setcam(v3(-.9f,2.5f,-8.6f),0,0);float a=.62f;cy_=cosf(a);sy_=sinf(a);roll=0;yOff=0;hero(0);
  static const int mp[16]={0,0,1,12,4,5,6,7,8,5,6,5,6,13,0,15};for(int i=0;i<W*H;i++)if(fb[i]!=255)bg[i]=mp[fb[i]];
  // logo
  rclear(255);F=300;CX=128;CY=96;setcam(v3(0,0,-60),0,0);const char*tx[2]={"TIDELINE","GT"};
  for(int l=0;l<2;l++){int n=strlen(tx[l]);float px=l?.86f:.86f,py=l?.86f:.78f;for(int g=0;g<n;g++)for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(GL[tx[l][g]-'A'][y]>>(4-x)&1){
     float X0=(g*5.7f+x)*px+(l?8.3f:-20.2f)+(6-y)*.22f,Y0=(l?7.4f:14.2f)-y*py+(0),Z=0;(void)Z;int fr=l?14:1,sd=l?8:6;
     // extruded box: front, right side, underside
     V q[4]={v3(X0,Y0,0),v3(X0+px+.03f,Y0,0),v3(X0+px+.03f,Y0-py-.03f,0),v3(X0,Y0-py-.03f,0)};poly(q,4,fr,fr,1.05f);
     for(int e=1;e<=6;e++){float o=.12f*e;V r[4]={v3(X0+o,Y0-o,o),v3(X0+px+o,Y0-o,o),v3(X0+px+o,Y0-py-o,o),v3(X0+o,Y0-py-o,o)};poly(r,4,sd,sd,1);}}}
  for(int i=0;i<W*H;i++)if(fb[i]!=255)bg[i]=fb[i];
  f=fopen("gen/title.raw","wb");fwrite(bg,1,W*H,f);fclose(f);return 0;}
