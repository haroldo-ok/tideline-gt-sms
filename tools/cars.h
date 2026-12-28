#pragma once
// original vehicle models, rendered to indexed sprites.  out: raw frames, 48x40 each
#include "raster.h"
// sprite palette: 0 transparent 1 black 2 white 3 dkgrey 4 ltgrey 5 bodyA light 6 bodyA dark 7 glass 8 red lamp 9 bodyB light 10 bodyB dark 11 bodyC light 12 bodyC dark 13 yellow 14 shadow 15 cream
static float R_[9];static float SZ=1;static float yOff=0,roll=0;
static V X(float x,float y,float z){float c=cosf(roll),s=sinf(roll);float x2=x*c-y*s,y2=x*s+y*c;return v3(x2,y2+yOff,z);}
static float cy_,sy_;static V CT={0,0,0};static V Y(float x,float y,float z){V a=X(x,y,z);return v3(CT.x+a.x*cy_+a.z*sy_,CT.y+a.y,CT.z-a.x*sy_+a.z*cy_);}
static float B0=1;
static void f4(V a,V b,V c,V d,int l,int k){V n=norm(cross(sub(b,a),sub(c,a)));V t=sub(a,camp);if(dot(n,t)>0)n=v3(-n.x,-n.y,-n.z);
  float s=n.y*.8f-n.x*.45f-n.z*.25f;V q[4]={a,b,c,d};poly(q,4,s>.12f?l:k,s>.12f?l:k,B0);}
// tapered block: bottom rect (x half w0, z0..z1 at y0) to top rect (w1, z2..z3 at y1)
static void blk(float w0,float z0,float z1,float y0,float w1,float z2,float z3,float y1,int l,int k){
  V a=Y(-w0,y0,z0),b=Y(w0,y0,z0),c=Y(w0,y0,z1),d=Y(-w0,y0,z1),e=Y(-w1,y1,z2),f=Y(w1,y1,z2),g=Y(w1,y1,z3),h=Y(-w1,y1,z3);
  f4(a,b,f,e,l,k);f4(b,c,g,f,l,k);f4(c,d,h,g,l,k);f4(d,a,e,h,l,k);f4(e,f,g,h,l,k);}
static void pan(float x0,float x1,float y0,float y1,float z,int c){V q[4]={Y(x0,y0,z),Y(x1,y0,z),Y(x1,y1,z),Y(x0,y1,z)};poly(q,4,c,c,B0*1.05f);}
static void wheel(float x,float z,float r,float w){V p[10],q[10];for(int i=0;i<10;i++){float a=.6283f*i;p[i]=Y(x-w,r+r*sinf(a),z+r*cosf(a));q[i]=Y(x+w,r+r*sinf(a),z+r*cosf(a));}
  poly(p,10,3,3,B0);poly(q,10,3,3,B0);for(int i=0;i<10;i++){V t[4]={p[i],q[i],q[(i+1)%10],p[(i+1)%10]};poly(t,4,1,1,B0);}}
static void shadow(float w,float z0,float z1){V q[4]={Y(-w,.02f,z0),Y(w,.02f,z0),Y(w,.02f,z1),Y(-w,.02f,z1)};poly(q,4,14,14,.98f);}
// the player's car: a stubby rounded rally coupe with a cream roof and a full-width light bar
static void hero(int brake){roll*=1;shadow(1.02f,-1.9f,1.9f);
  for(int i=-1;i<=1;i+=2){wheel(i*.82f,-1.25f,.34f,.17f);wheel(i*.82f,1.25f,.34f,.15f);}
  blk(.98f,-1.85f,1.95f,.28f,1.0f,-1.95f,1.9f,.62f,5,6); // sills
  blk(1.0f,-1.95f,1.9f,.62f,.84f,-1.75f,1.6f,.92f,5,6);  // shoulders
  blk(.80f,-1.6f,.85f,.92f,.60f,-.75f,.15f,1.36f,7,7);     // glasshouse
  blk(.62f,-.8f,.2f,1.35f,.56f,-.7f,.1f,1.42f,15,4);       // cream roof
  B0=1.02f;blk(.86f,-1.95f,-1.7f,1.06f,.82f,-1.98f,-1.72f,1.13f,15,4);pan(-.62f,-.52f,.9f,1.08f,-1.8f,1);pan(.52f,.62f,.9f,1.08f,-1.8f,1);B0=1; // ducktail
  pan(-.88f,.88f,.60f,.74f,-1.97f,1);pan(-.86f,-.34f,.62f,.72f,-2.0f,brake?13:8);pan(.34f,.86f,.62f,.72f,-2.0f,brake?13:8);
  pan(-.26f,.26f,.40f,.54f,-1.99f,15);pan(-.9f,.9f,.24f,.34f,-1.96f,3);pan(-.55f,-.35f,.24f,.33f,-2.02f,4);pan(.35f,.55f,.24f,.33f,-2.02f,4);
  pan(-.12f,.12f,.92f,.94f,-1.75f,15);}
static void hatch(){int l=9,k=10;shadow(.98f,-1.7f,1.7f);for(int i=-1;i<=1;i+=2){wheel(i*.76f,-1.1f,.32f,.15f);wheel(i*.76f,1.1f,.32f,.15f);}
  blk(.88f,-1.65f,1.7f,.26f,.9f,-1.7f,1.7f,.9f,l,k);blk(.86f,-1.68f,.8f,.9f,.68f,-1.4f,.2f,1.5f,7,7);blk(.7f,-1.42f,.3f,1.5f,.66f,-1.35f,.2f,1.58f,l,k);
  pan(-.86f,-.66f,.62f,.9f,-1.72f,8);pan(.66f,.86f,.62f,.9f,-1.72f,8);pan(-.24f,.24f,.5f,.64f,-1.72f,2);pan(-.88f,.88f,.26f,.4f,-1.72f,3);}
static void van(){int l=11,k=12;shadow(1.08f,-2.2f,2.2f);for(int i=-1;i<=1;i+=2){wheel(i*.86f,-1.4f,.36f,.17f);wheel(i*.86f,1.4f,.36f,.17f);}
  blk(1,-2.2f,2.2f,.3f,1,-2.2f,2.2f,1.0f,l,k);blk(1,-2.2f,2.2f,1.0f,.9f,-2.1f,1.5f,1.5f,15,4);pan(-.72f,-.05f,1.06f,1.36f,-2.2f,7);pan(.05f,.72f,1.06f,1.36f,-2.2f,7);
  pan(-.95f,-.78f,.62f,.95f,-2.23f,8);pan(.78f,.95f,.62f,.95f,-2.23f,8);pan(-.25f,.25f,.5f,.66f,-2.23f,2);pan(-1,1,.3f,.44f,-2.23f,3);}
// Marlow's car: a low violet wedge with a twin-post wing and four round lamps
static void rival(){int l=11,k=12;shadow(1.05f,-1.95f,1.95f);for(int i=-1;i<=1;i+=2){wheel(i*.86f,-1.25f,.35f,.19f);wheel(i*.86f,1.25f,.33f,.15f);}
  blk(1.0f,-1.95f,1.95f,.24f,1.04f,-1.95f,1.7f,.66f,l,k);blk(1.02f,-1.95f,1.2f,.66f,.86f,-1.85f,.9f,.84f,l,k);
  blk(.74f,-1.5f,.8f,.84f,.52f,-.75f,.1f,1.2f,7,7);blk(.53f,-.78f,.12f,1.2f,.5f,-.7f,.06f,1.24f,1,1);
  pan(-.9f,.9f,.44f,.62f,-1.97f,1);for(int i=0;i<4;i++){float x=(i<2?-.76f+i*.3f:.46f+(i-2)*.3f);pan(x-.11f,x+.11f,.45f,.61f,-2.0f,8);}
  pan(-.24f,.24f,.3f,.42f,-1.99f,2);B0=1.03f;pan(-.7f,-.58f,.84f,1.2f,-1.9f,3);pan(.58f,.7f,.84f,1.2f,-1.9f,3);
  blk(1.0f,-2.0f,-1.66f,1.18f,1.0f,-2.0f,-1.66f,1.27f,13,10);B0=1;}

// Skua: a long, wide grand tourer with a fastback tail and tall narrow lamps
static void skua(int brake){shadow(1.08f,-2.05f,2.1f);for(int i=-1;i<=1;i+=2){wheel(i*.88f,-1.35f,.36f,.2f);wheel(i*.88f,1.4f,.35f,.16f);}
  blk(1.03f,-2.0f,2.1f,.26f,1.07f,-2.08f,2.0f,.64f,5,6);blk(1.05f,-2.08f,1.9f,.64f,.86f,-1.95f,1.5f,.9f,5,6);
  blk(.78f,-1.75f,.6f,.9f,.54f,-.7f,0,1.28f,7,7);blk(.55f,-.75f,.05f,1.27f,.5f,-.65f,-.03f,1.33f,5,6);
  B0=1.02f;blk(.07f,-1.72f,1.5f,.9f,.05f,-.7f,.05f,1.31f,5,6);B0=1;
  pan(-.95f,.95f,.42f,.6f,-2.1f,3);for(int i=-1;i<=1;i+=2){pan(i<0?-.98f:.72f,i<0?-.72f:.98f,.5f,.86f,-2.12f,brake?13:8);pan(i<0?-.62f:.3f,i<0?-.3f:.62f,.24f,.36f,-2.13f,4);}
  pan(-.28f,.28f,.62f,.76f,-2.12f,15);pan(-1.0f,1.0f,.22f,.32f,-2.09f,1);}
// Plover: a tall, short hatch with a roof rack and round lamps set high
static void plover(int brake){shadow(.94f,-1.55f,1.55f);for(int i=-1;i<=1;i+=2){wheel(i*.76f,-1.05f,.33f,.16f);wheel(i*.76f,1.05f,.33f,.14f);}
  blk(.9f,-1.5f,1.5f,.28f,.92f,-1.55f,1.5f,.86f,5,6);blk(.86f,-1.5f,.8f,.86f,.72f,-1.25f,.35f,1.38f,7,7);blk(.74f,-1.3f,.4f,1.37f,.68f,-1.2f,.3f,1.46f,15,4);
  B0=1.02f;blk(.62f,-1.1f,.1f,1.47f,.6f,-1.05f,.05f,1.56f,3,1);B0=1;
  for(int i=-1;i<=1;i+=2){pan(i*.74f-.13f,i*.74f+.13f,.6f,.86f,-1.57f,brake?13:8);pan(i*.5f-.07f,i*.5f+.07f,.64f,.78f,-1.57f,15);}
  pan(-.24f,.24f,.42f,.56f,-1.57f,2);pan(-.9f,.9f,.26f,.38f,-1.56f,3);pan(-.42f,.42f,.7f,.76f,-1.56f,1);}
static void truck(){shadow(1.14f,-2.9f,2.6f);for(int i=-1;i<=1;i+=2){wheel(i*.9f,-1.9f,.42f,.2f);wheel(i*.9f,1.7f,.42f,.18f);}
  blk(1.02f,-2.7f,1.0f,.62f,1.02f,-2.7f,1.0f,2.5f,2,4);blk(.96f,1.1f,2.5f,.5f,.86f,1.2f,2.3f,1.9f,9,10);
  pan(-.98f,.98f,1.3f,1.62f,-2.72f,9);pan(-.03f,.03f,.7f,2.42f,-2.74f,3);pan(-1.0f,1.0f,.44f,.62f,-2.72f,3);for(int i=-1;i<=1;i+=2)pan(i*.82f-.14f,i*.82f+.14f,.46f,.6f,-2.75f,8);pan(-.24f,.24f,.36f,.48f,-2.75f,2);}
static void bus(){shadow(1.16f,-3.4f,3.4f);for(int i=-1;i<=1;i+=2){wheel(i*.92f,-2.1f,.42f,.2f);wheel(i*.92f,2.1f,.42f,.18f);}
  blk(1.08f,-3.0f,3.3f,.34f,1.08f,-3.0f,3.3f,1.25f,11,12);blk(1.08f,-3.0f,3.3f,1.25f,1.0f,-2.95f,3.2f,2.5f,15,4);
  pan(-.86f,.86f,1.4f,2.1f,-3.02f,7);pan(-.6f,.6f,2.2f,2.4f,-3.0f,1);pan(-.5f,.5f,2.25f,2.35f,-3.03f,13);for(int i=-1;i<=1;i+=2)pan(i*.9f-.12f,i*.9f+.12f,.7f,1.1f,-3.03f,8);
  pan(-.55f,.55f,.6f,1.05f,-3.03f,12);pan(-.24f,.24f,.42f,.55f,-3.04f,2);}
static void bike(){shadow(.42f,-1.0f,1.0f);wheel(0,-.7f,.34f,.11f);wheel(0,.75f,.32f,.09f);
  blk(.17f,-.95f,.6f,.5f,.2f,-.9f,.5f,.86f,9,10);pan(-.12f,.12f,.68f,.8f,-.97f,8);pan(-.1f,.1f,.48f,.6f,-.98f,2);
  blk(.3f,-.35f,.1f,.8f,.34f,-.2f,.2f,1.38f,8,8);for(int i=-1;i<=1;i+=2){V o=CT;CT.x+=i*.32f;blk(.09f,-.3f,.15f,.42f,.12f,-.3f,.2f,.9f,11,12);blk(.08f,-.1f,.6f,.95f,.09f,-.15f,.2f,1.3f,2,4);CT=o;}
  blk(.17f,-.2f,.2f,1.38f,.15f,-.16f,.16f,1.72f,2,4);pan(-.12f,.12f,1.48f,1.56f,-.22f,8);}
