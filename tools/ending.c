// two short ending scenes and the route map, all original polygon models
#include "cars.h"
enum{K,WH,SKY,SK2,LG,BL,BD,GL_,RED,WAT,GA,GB,DG,LAN,F1,F2};
static const int mp[16]={0,0,1,12,4,5,6,7,8,5,6,5,6,13,0,1};
#define NF 90
static float ez(float t){t=t<0?0:t>1?1:t;return t*t*(3-2*t);}
static void Q(float x0,float y0,float z0,float x1,float y1,float z1,float x2,float y2,float z2,float x3,float y3,float z3,int a,int b,float bi){V q[4]={v3(x0,y0,z0),v3(x1,y1,z1),v3(x2,y2,z2),v3(x3,y3,z3)};poly(q,4,a,b,bi);}
static void bx(float x,float y,float z,float w,float h,float d,int f,int s,int t){Q(x-w,y,z-d,x+w,y,z-d,x+w,y+h,z-d,x-w,y+h,z-d,f,f,1);Q(x-w,y,z-d,x-w,y,z+d,x-w,y+h,z+d,x-w,y+h,z-d,s,s,1);Q(x+w,y,z-d,x+w,y,z+d,x+w,y+h,z+d,x+w,y+h,z-d,s,s,1);Q(x-w,y+h,z-d,x+w,y+h,z-d,x+w,y+h,z+d,x-w,y+h,z+d,t,t,1);}
static void cn(float x,float y,float z,float r,float h,int a,int b){for(int i=0;i<6;i++){float t=1.0472f*i+.3f,u=t+1.0472f;V q[3]={v3(x+r*cosf(t),y,z+r*sinf(t)),v3(x+r*cosf(u),y,z+r*sinf(u)),v3(x,y+h,z)};poly(q,3,cosf(t+.5f)<.1f?a:b,cosf(t+.5f)<.1f?a:b,1);}}
static void car(float x,float y,float z,float yaw,int brake){CT=v3(x,y,z);cy_=cosf(yaw);sy_=sinf(yaw);roll=0;RM=mp;hero(brake);RM=0;CT=v3(0,0,0);}
static void sceneA(int t){ // the pass: a lookout under the aurora
  float s=ez(t/55.f);rclear(SKY);F=190;CX=128;CY=112;setcam(v3(-3.5f+2.5f*s,3.2f+1.6f*s,-13-5*s),.05f-.07f*s,-.03f);
  float w=t*.14f;for(int i=-12;i<12;i++){float x0=i*60,x1=x0+60;
    #define AY(x,k) (250+60*sinf((x)*.006f+w*.5f+k)+25*sinf((x)*.017f-w+k))
    Q(x0,AY(x0,0),900,x1,AY(x1,0),900,x1,AY(x1,0)+130,900,x0,AY(x0,0)+130,900,WAT,(i&1)?SKY:WAT,1);
    Q(x0,AY(x0,0)+130,900,x1,AY(x1,0)+130,900,x1,AY(x1,0)+210,900,x0,AY(x0,0)+210,900,SKY,SK2,1);}
  static float mx[]={-520,-380,-230,-90,80,230,360,520},mh[]={120,170,110,150,100,180,130,160};
  for(int i=0;i<8;i++){V a=v3(mx[i]-150,-20,800),b=v3(mx[i],mh[i],800),c=v3(mx[i]+150,-20,800),m=v3(mx[i]+25,-20,800);V p[3]={a,b,m},q[3]={m,b,c};poly(p,3,F1,F1,1.01f);poly(q,3,F2,F2,1.01f);
    V r[3]={v3(mx[i]-45,mh[i]*.7f,799),b,v3(mx[i]+8,mh[i]*.62f,799)};poly(r,3,WH,WH,1.02f);}
  Q(-900,-6,45,900,-6,45,900,-6,790,-900,-6,790,GB,GB,1);Q(-60,-5.9f,60,90,-5.9f,60,200,-5.9f,420,-160,-5.9f,420,F1,F1,1.001f);
  Q(-90,0,-30,90,0,-30,90,0,40,-90,0,40,GA,GA,1);Q(-90,0,40,90,0,40,90,-6,46,-90,-6,46,GB,GB,1);
  Q(-3.6f,.01f,-30,3.6f,.01f,-30,3.6f,.01f,24,-3.6f,.01f,24,DG,DG,1.002f);Q(-8,.01f,22,8,.01f,22,8,.01f,33,-8,.01f,33,DG,DG,1.002f);
  for(int i=-4;i<=4;i++)bx(i*2.0f,0,34,.16f,1.0f,.16f,RED,DG,WH);Q(-8.2f,.6f,33.8f,8.2f,.6f,33.8f,8.2f,.85f,33.8f,-8.2f,.85f,33.8f,WH,WH,1.01f);
  static float px_[]={-9,-13,-19,10,14.5f,21,-28,29,-11,16},pz_[]={20,9,26,18,6,27,16,14,-2,34};
  for(int i=0;i<10;i++){bx(px_[i],0,pz_[i],.25f,1.3f,.2f,DG,DG,DG);cn(px_[i],1,pz_[i],2.2f,3.4f,GL_,F2);cn(px_[i],3,pz_[i],1.7f,3.2f,GA,GB);}
  float z=-4+30*ez(t/50.f);car(0,0,z,0,t>30);}
static void sceneB(int t){ // the causeway: paper lamps lift off the bay
  float s=ez(t/60.f);rclear(SKY);F=190;CX=128;CY=108;setcam(v3(3.2f-1.4f*s,3.0f+1.2f*s,-14-3*s),-.1f+.07f*s,-.02f);
  Q(-1200,40,890,1200,40,890,1200,110,890,-1200,110,890,SKY,SK2,1);Q(-1200,-20,890,1200,-20,890,1200,40,890,-1200,40,890,SK2,SK2,1);
  for(int i=0;i<18;i++){unsigned h=(i*2654435761u)>>7;float x=-560+i*66,w=22+h%14,hh=50+h%130;Q(x-w,-10,800,x+w,-10,800,x+w,hh,800,x-w,hh,800,F2,F2,1);
    for(int r=0;r<(int)(hh/24);r++)if((h>>r)&1)Q(x-w*.6f,10+r*22,799,x+w*.5f,10+r*22,799,x+w*.5f,17+r*22,799,x-w*.6f,17+r*22,799,LAN,LAN,1.01f);}
  Q(-1200,-3,-40,1200,-3,-40,1200,-3,790,-1200,-3,790,WAT,WAT,1);for(int i=0;i<7;i++)Q(-70+i*23,-2.95f,60+i*37%90,-50+i*23,-2.95f,60+i*37%90,-52+i*23,-2.95f,63+i*37%90,-68+i*23,-2.95f,63+i*37%90,F1,F1,1.001f);
  Q(-4.6f,0,-30,4.6f,0,-30,4.6f,0,34,-4.6f,0,34,GA,GA,1);for(int i=0;i<16;i++)Q(-4.6f,.01f,-28+i*4,4.6f,.01f,-28+i*4,4.6f,.01f,-26+i*4,-4.6f,.01f,-26+i*4,GB,GB,1.001f);
  Q(-4.6f,0,34,4.6f,0,34,4.6f,-3,34,-4.6f,-3,34,GB,GB,1);
  for(int i=0;i<6;i++)for(int q=-1;q<=1;q+=2){float z=-8+i*8;bx(q*4.8f,-3,z,.18f,6.6f,.18f,DG,K,DG);bx(q*4.8f-q*.7f,2.6f,z,.42f,.8f,.42f,LAN,RED,GA);}
  for(int i=0;i<15;i++){unsigned h=((i+3)*2654435761u)>>9;float x=-34+(h%680)*.1f,z=38+(h>>10)%50,y=-3+fmodf(t*.16f+(h>>16)%22,24.f)*(t<8?t/8.f:1),k=.75f;x+=sinf(t*.07f+i)*.8f;if(fabsf(x)<5)x+=9;bx(x,y,z,k,k*1.7f,k,LAN,GA,WH);}
  float z=-5+31*ez(t/50.f);car(-.6f,0,z,0,t>30);}
// ---- route map: seven raised plates in the sea.  prints the plate centres on screen
static void mapp(FILE*f,FILE*h){enum{k,wh,sea,sea2,sand,green,dgr,pink,wht,blue,red,ice,vio,road,drk,org};
  rclear(sea);F=200;CX=128;CY=112;setcam(v3(0,26,-22.5f),0,-.86f);
  for(int i=0;i<9;i++)Q(-30+i*7,-1,-9+(i*5)%22,-27+i*7,-1,-9+(i*5)%22,-27.3f+i*7,-1,-8.6f+(i*5)%22,-29.7f+i*7,-1,-8.6f+(i*5)%22,sea2,sea2,1);
  static float nx[]={-12.2f,-4.2f,-4.2f,4.2f,4.2f,12.2f,12.2f},nz[]={0,4.6f,-4.6f,4.6f,-4.6f,4.6f,-4.6f};static int top[]={sand,green,pink,wht,red,ice,vio},sid[]={org,dgr,vio,blue,drk,blue,drk};
  static int ln[][2]={{0,1},{0,2},{1,3},{1,4},{2,3},{2,4},{3,5},{3,6},{4,5},{4,6}};
  for(int i=0;i<10;i++){int a=ln[i][0],b=ln[i][1];float dx=nx[b]-nx[a],dz=nz[b]-nz[a],l=sqrtf(dx*dx+dz*dz),ox=-dz/l*.32f,oz=dx/l*.32f;Q(nx[a]+ox,.35f,nz[a]+oz,nx[b]+ox,.35f,nz[b]+oz,nx[b]-ox,.35f,nz[b]-oz,nx[a]-ox,.35f,nz[a]-oz,road,road,1);}
  for(int i=0;i<7;i++){V t[7],b[7];for(int j=0;j<7;j++){float a=.8976f*j+i*.4f,r=2.75f+.45f*sinf(j*2.3f+i);t[j]=v3(nx[i]+r*cosf(a),.9f,nz[i]+r*sinf(a));b[j]=v3(nx[i]+r*1.12f*cosf(a),-1,nz[i]+r*1.12f*sinf(a));}
    poly(t,7,top[i],top[i],1);for(int j=0;j<7;j++){V q[4]={t[j],t[(j+1)%7],b[(j+1)%7],b[j]};poly(q,4,sid[i],sid[i],1);}
    float x=nx[i],z=nz[i]+1.3f;switch(i){
    case 0:for(int q=0;q<2;q++){bx(x-1.2f+q*2,.9f,z,.09f,1.6f,.09f,drk,drk,drk);cn(x-1.2f+q*2,2.2f,z,1,.6f,green,dgr);}break;
    case 1:for(int q=0;q<3;q++)cn(x-1.4f+q*1.4f,.9f,z-(q&1)*.5f,.75f,2.2f,dgr,drk);break;
    case 2:bx(x,.9f,z,.1f,2.6f,.1f,wh,wh,wh);for(int q=0;q<3;q++){float a=2.0944f*q+.5f;Q(x,3.4f,z-.2f,x+.25f,3.5f,z-.2f,x+1.3f*cosf(a),3.4f+1.3f*sinf(a),z-.2f,x-.1f,3.3f,z-.2f,wh,wh,1.02f);}break;
    case 3:bx(x-.8f,.9f,z,.6f,1.2f,.5f,wh,blue,wh);bx(x+.7f,.9f,z,.55f,1.8f,.5f,wh,blue,blue);break;
    case 4:bx(x-.6f,.9f,z,.9f,1.5f,.6f,org,drk,org);bx(x+1.1f,.9f,z,.4f,2.3f,.4f,org,drk,org);break;
    case 5:cn(x-.9f,.9f,z,1.0f,2.4f,wh,blue);cn(x+.8f,.9f,z,.8f,1.8f,wh,blue);break;
    case 6:for(int q=0;q<3;q++){float hh=1.3f+((q*7)%3)*.8f;bx(x-1.2f+q*1.2f,.9f,z,.42f,hh,.35f,drk,k,vio);bx(x-1.2f+q*1.2f,1.3f,z-.36f,.25f,.3f,.02f,org,org,org);}break;}
    V c=toview(v3(nx[i],.9f,nz[i]-1.1f));fprintf(h,"%d,%d,",(int)(CX+F*c.x/c.z),(int)(CY-F*c.y/c.z));}
  fwrite(fb+24*W,1,W*168,f);}
int main(int c,char**v){rinit(256,192);if(c>2){int t=atoi(v[2]);if(v[1][0]=='A')sceneA(t);else sceneB(t);fwrite(fb,1,W*192,stdout);return 0;}
  for(int k=0;k<2;k++){char n[32];sprintf(n,"gen/s%d.idx",8+k);FILE*f=fopen(n,"wb");for(int t=0;t<NF;t++){if(k)sceneB(t);else sceneA(t);fwrite(fb+24*W,1,W*168,f);}fclose(f);sprintf(n,"gen/s%d.txt",8+k);f=fopen(n,"w");fprintf(f,"%d 0 0\n",NF);fclose(f);}
  FILE*f=fopen("gen/map.raw","wb"),*h=fopen("gen/map.inc","w");mapp(f,h);fclose(f);fclose(h);return 0;}
