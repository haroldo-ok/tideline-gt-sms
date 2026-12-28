/* TIDELINE GT - an original coastal racer for the Sega Master System */
#include "SMSlib.h"
#include <string.h>
#include "../gen/data.h"
typedef unsigned char u8;typedef unsigned int u16;typedef signed char s8;typedef int s16;typedef long s32;
__sfr __at 0x7F PSG;
__sfr __at 0xF0 FMR;__sfr __at 0xF1 FMD;__sfr __at 0xF2 FMC;__sfr __at 0x3E MEMC;
#ifdef LITE
#define NCO 7
#define PALN 5 /* 50 Hz: one extra simulation tick in every 5 */
#else
#define NCO 8
#define PALN 3 /* the 4 MB picture costs more time, so it needs more help */
#endif
#ifdef LITE            /* 1 MB build: the road picture moves in 4.4 m steps instead of 2.2 m */
#define STEPQ 512
#define ST(n) ((n)>>1)
#define T0 36
#define TX 23
#define TX3 20
#define HI0 5000
#define HID 500
#define SAVEV '4'
#else
#define STEPQ 256
#define ST(n) (n)
#define T0 48
#define TX 33
#define TX3 34
#define HI0 6500
#define HID 650
#define SAVEV '3'
#endif

/* ---- video stream (video.s) */
u8 ram_code[112];u8 up_buf[1040];u8 combo_tab[2048];u8 cur_bank;u16 cur_ptr;
u16 mul8(u8 a,u8 b);void video_init(void);void video_upload(void);void video_commit(void);

/* ---- sound: four bar streams + engine + effects, all from one line interrupt.
   Every music write is shadowed, so a voice borrowed by the engine or an effect comes back in tune. */
volatile u8 vb;u8 mus_on,mus_want;static u8 mus_bank;
typedef struct{const u8*p;const u8*const*ord;const u8*const*loop;u8 wait;u8 lo,hi,vol;}Voice;
static Voice vc[4];static u8 held; /* bit n: voice n is borrowed */
volatile u8 eng_on;volatile u16 eng_per;u8 sfx,sfx_t,sfx_new;u8 bleep,bleep_t;
enum{SFX_NONE,SFX_SKID,SFX_HIT,SFX_ROUGH};
static void frame_isr(void){vb++;}
static void voice(Voice*v,u8 bit){const u8*p;u8 b,mute;
  p=v->p;mute=held&bit;
  for(;;){b=*p++;
    if(b&0x80){
      if(b&0x10){v->vol=b;if(!mute)PSG=b;}
      else{v->lo=b;if(!mute)PSG=b;if(bit!=8){b=*p++;v->hi=b;if(!mute)PSG=b;}}
    }else if(b){v->wait=b-1;break;}
    else{p=*v->ord++;if(!p){v->ord=v->loop;p=*v->ord++;}else if((u16)p==0xFFFF){mus_on=0;PSG=0x9F;PSG=0xBF;PSG=0xDF;PSG=0xFF;return;}}
  }
  v->p=p;}
/* FM streams share the layout: reg|80 then data, with the chip's wait times met by the loop itself */
u8 fm,pal;static u8 pal5;
static void fmw(u8 r,u8 d){FMR=r;__asm__("nop\nnop\nnop");FMD=d;__asm__("push hl\npop hl\npush hl\npop hl\npush hl\npop hl\npush hl\npop hl");}
static void fm_quiet(void){u8 i;if(!fm)return;for(i=0;i<9;i++)fmw(0x20+i,0);fmw(0x0E,0x20);}
static void fm_voice(Voice*v){const u8*p=v->p;u8 b;
  for(;;){b=*p++;
    if(b&0x80){FMR=b&0x7F;b=*p++;FMD=b;__asm__("push hl\npop hl\npush hl\npop hl\nnop\nnop\nnop");}
    else if(b){v->wait=b-1;break;}
    else{p=*v->ord++;if(!p){v->ord=v->loop;p=*v->ord++;}else if((u16)p==0xFFFF){mus_on=0;fm_quiet();return;}}
  }
  v->p=p;}
static void fm_find(void){u8 i,ok=1;__asm__("di");MEMC=0xAF; /* the FM port hides behind the pad ports */
  for(i=0;i<8;i++){FMC=i&3;__asm__("nop\nnop");if((FMC&7)!=(i&3))ok=0;}
  FMC=ok?3:0;MEMC=0xAB;__asm__("ei");fm=ok; /* 3 = FM and PSG together */
  if(fm){static const u8 ini[14]={0x16,0x20,0x17,0x50,0x18,0xC0,0x26,5,0x27,5,0x28,1,0x0E,0x20};for(i=0;i<14;i+=2)fmw(ini[i],ini[i+1]);}}
static void pal_find(void){u16 n;u8 v,m=0;SMS_waitForVBlank();for(n=0;n<3000;n++){v=SMS_getVCount();if(v>m&&v<0xF8)m=v;if(n>2000&&v<0x80)break;}
  /* 60 Hz counts to DA then drops to D5; 50 Hz runs on to F2 before dropping to BA */
  {u8 l,jump=0;for(n=0,l=SMS_getVCount();n<4000;n++){v=SMS_getVCount();if(v<l&&l>=0xD8&&v>=0xB8){jump=l;break;}l=v;}pal=jump>=0xE0;}}
static void give_back(u8 n){Voice*v=&vc[n];if(!mus_on||fm){PSG=0x9F|(n<<5);return;}PSG=v->lo;if(n!=3)PSG=v->hi;PSG=v->vol;}
#define TICK(n,bit) if(vc[n].wait)vc[n].wait--;else voice(&vc[n],bit);
#define FTICK(n) if(vc[n].wait)vc[n].wait--;else fm_voice(&vc[n]);
static void line_isr(void){u8 h=0,g;
  if(eng_on)h=4;if(sfx_t)h|=8;if(bleep_t)h|=1;
  g=held&~h;held=h;
  if(mus_on){u8 rep=1;SMS_saveROMBank();SMS_mapROMBank(mus_bank);
    if(pal&&++pal5==5){pal5=0;rep=2;} /* 50 Hz: six music ticks every five frames */
    do{if(fm){FTICK(0)if(mus_on){FTICK(1)FTICK(2)FTICK(3)}}
      else{TICK(0,1)if(mus_on){TICK(1,2)TICK(2,4)TICK(3,8)}}}while(--rep&&mus_on);
    SMS_restoreROMBank();}
  if(g){if(g&1)give_back(0);if(g&4)give_back(2);if(g&8)give_back(3);}
  if(eng_on){PSG=0xC0|(eng_per&15);PSG=(eng_per>>4)&63;PSG=0xD9;}
  if(sfx_t){if(sfx_new){sfx_new=0;PSG=sfx==SFX_HIT?0xE6:sfx==SFX_SKID?0xE4:0xE5;}sfx_t--;
    PSG=0xF0|(sfx==SFX_HIT?(u8)(sfx_t>24?2:14-(sfx_t>>1)):9);}
  if(bleep_t){bleep_t--;PSG=0x80;PSG=bleep;PSG=0x92;}
}
static void quiet(void){PSG=0x9F;PSG=0xBF;PSG=0xDF;PSG=0xFF;}
static void play(u8 n){const u8*const*h;u8 i;__asm__("di");fm_quiet();mus_bank=fm?fm_bank[n]:song_bank[n];{SMS_saveROMBank();SMS_mapROMBank(mus_bank);h=(const u8*const*)(fm?fm_ptr[n]:song_ptr[n]);
  for(i=0;i<4;i++){Voice*v=&vc[i];v->ord=(const u8*const*)*h++;v->loop=(const u8*const*)*h++;v->p=*v->ord++;v->wait=0;v->lo=i==3?0xE4:0x80|(i<<5);v->hi=8;v->vol=0x9F|(i<<5);}
  SMS_restoreROMBank();}mus_on=1;mus_want=1;quiet();__asm__("ei");}
static void hush(void){__asm__("di");mus_on=0;mus_want=0;quiet();fm_quiet();__asm__("ei");}
static void fx(u8 k,u8 t){if(sfx_t&&sfx==SFX_HIT&&k!=SFX_HIT)return;if(sfx!=k||!sfx_t)sfx_new=1;sfx=k;sfx_t=t;}
static void beep(u8 p,u8 t){bleep=p;bleep_t=t;}

/* ---- text: font lives in tiles 256..295 */
#define FT 256
static u16 glyph(char c){if(c>='A'&&c<='Z')return FT+c-'A';if(c>='0'&&c<='9')return FT+26+c-'0';if(c=='!')return FT+37;if(c=='/')return FT+38;if(c=='-')return FT+39;if(c=='.')return 447;return FT+36;}
static void text(u8 x,u8 y,const char*s){SMS_setNextTileatXY(x,y);while(*s)SMS_setTile(glyph(*s++));}
static u8 slen(const char*s){u8 n=0;while(s[n])n++;return n;}
static void ctext(u8 y,const char*s){text(16-(slen(s)>>1),y,s);}
static void fill(u8 x,u8 y,u8 n){SMS_setNextTileatXY(x,y);while(n--)SMS_setTile(FT+36);}
static char nb[7];
static const u16 p10[5]={10000,1000,100,10,1};
static void num(u16 v,u8 w){char*d=nb;const u16*p=p10+(5-w);do{u16 t=*p++;u8 c='0';while(v>=t){v-=t;c++;}*d++=c;}while(--w);*d=0;}

/* ---- game state (globals so the test harness can read them) */
u8 state,leg,stage,clip;u16 pos;u16 posf;u16 speed;s16 carx;s8 steer;u8 pose,poseshown,pool,drift,offroad,finished;
u8 timer,timer_f;u16 score;u8 score_f;u8 boost,shake,ticks,overs,close_calls,hits,late,demo;u16 total_t;u8 route[4];u8 keys,okeys;u8 slowmax;u16 loops;s16 lane;u8 demo_route,forks,track,idx,cur;
u8 msg_t;static const char*msg_s;static u8 msg_dirty;
#define TN 3
/* player cars: Tern (balanced), Skua (fast, heavy), Plover (quick and grippy, lower top speed) */
u8 car;static const u8 c_top[3]={236,244,229};
static const u8 c_l[3]={RGB(0,3,2),RGB(2,0,2),RGB(2,3,0)},c_d[3]={RGB(0,2,2),RGB(1,0,1),RGB(1,2,0)};
#ifdef LITE
#define HB hero_bank[0]
#define HP ((const u8*)hero_ptr[0])
#else
#define HB hero_bank[car]
#define HP ((const u8*)hero_ptr[car])
#endif
static void paint(void){SMS_loadSpritePalette(sprpal);SMS_setSpritePaletteColor(5,c_l[car]);SMS_setSpritePaletteColor(6,c_d[car]);}
/* chains: close calls and drifts within four seconds of each other multiply */
u8 combo,combo_t,best_combo,drift_n;static char cm[]="CLOSE CALL X2";
/* menu choices, and the ones in force for this race (demos always run a normal tour) */
enum{M_TOUR,M_DUEL,M_TIME};
u8 mode,level=1,course;u8 gm,gl;u8 cars,secs,rwin;s16 fgap;
static const s8 lv_t0[3]={8,0,-2},lv_tx[3]={6,0,-1};static const u8 lv_v[3]={120,96,84};
/* rival: gap ahead of the camera in 1/128 m (the player's car sits at 1600) */
s32 rgap;u16 rspd;s16 rlane;u8 rlt;static const u8 rv_base[3]={210,224,229};
typedef struct{s16 d;s16 x;u8 v;u8 kind;u8 vis;s8 lx;s16 px;u8 py,phw;}Tr;Tr tr[TN];
u8 rec[32];
/* road half-width in pixels at the 14 sampled distances: 850 / metres */
static const u8 hwt[14]={121,100,85,76,68,53,40,31,24,18,14,11,8,6};static u8 seed=77;
static u8 rnd(void){seed=(seed>>1)^((seed&1)?0xB8:0);return seed;}
static const Clip*C;
static void addscore(u16 n){u16 o=score;score+=n;if(score<o)score=65535;}
static void say(const char*s,u8 t){msg_s=s;msg_t=t;msg_dirty=1;}
static void readrec(void){u16 p=pos;u16 off=(u16)(C->tptr-0x8000)+((p&511)<<5);u8 b=C->tbank+(u8)(p>>9);
  /* records are 32 bytes: 512 per bank; the clip may start mid-bank */
  if(off>=0x4000){off-=0x4000;b++;}SMS_mapROMBank(b);memcpy(rec,(const u8*)(0x8000+off),32);}
static u8 loaded;
static void setclip(u8 n){loaded=0;clip=n;C=&clips[stage][n];cur_bank=C->bank;cur_ptr=C->ptr;pos=0;}

/* two kinds of traffic per course: hatch 0, van 1, truck 2, bus 3, motorbike 4; Marlow is 5 */
#ifdef LITE
static const u8 t_a[NCO]={0,0,0,1,0,0,1},t_b[NCO]={1,4,4,4,4,1,4};
#define t_d t_a
#else
static const u8 t_a[NCO]={0,2,1,3,2,0,3,0},t_b[NCO]={1,4,4,4,4,1,4,4};
static const u8 t_d[NCO]={0,4,1,4,4,0,4,0}; /* partners small enough to share video memory with Marlow */
#endif
const Type*ty[2];static u8 tbase[2];u8 ti[2];
static void load_types(u8 s){u8 i,n=40;ti[0]=gm==M_DUEL?t_d[s]:t_a[s];ti[1]=gm==M_DUEL?5:t_b[s];
  for(i=0;i<2;i++){const Type*t=&types[ti[i]];ty[i]=t;tbase[i]=n;SMS_mapROMBank(t->bank);SMS_loadTiles((const u8*)t->ptr,256+n,(u16)t->n<<5);n+=t->n;}}
static void setpal(const u8*p){SMS_loadBGPalette(p);}
static u8 black[16];
static void enter_stage(u8 s,u8 hud){const u8*q;u16 i;stage=s;setclip(0);
  SMS_waitForVBlank();setpal(black);if(s<8)load_types(s);
  SMS_mapROMBank(combo_bank[s]);q=(const u8*)combo_ptr[s];for(i=0;i<2048;i++)combo_tab[i]=q[i];
  if(s<8)readrec();video_upload();SMS_waitForVBlank();video_commit();(void)hud;
  SMS_waitForVBlank();setpal(bgpal+((u16)s<<4));}

static void load_common(void){SMS_mapROMBank(FONT_BANK);SMS_loadTiles(FONT,FT,40*32);SMS_loadTiles(FONT+1280,447,32);
  SMS_mapROMBank(SMOKE_BANK);SMS_loadTiles(SMOKE,436,4*32);SMS_mapROMBank(MINI_BANK);SMS_loadTiles(MINI,440,4*32);paint();}
static void hero_load(u8 p,u8 pl){SMS_mapROMBank(HB);SMS_loadTiles(HP+(u16)p*640,pl?416:396,640);}

static void hero_part(u8 p,u8 pl,u8 h){SMS_mapROMBank(HB);SMS_loadTiles(HP+(u16)p*640+(u16)h*160,(pl?416:396)+h*5,160);}
static void newcar(Tr*t,s16 d){t->d=d;{u8 q=rnd()&63;s8 l=q<21?-1:q<42?0:1;t->lx=l<0?-42:l?42:0;t->x=l<0?-1330:l?1330:0;}t->v=lv_v[gl]+(rnd()&63);t->kind=gm==M_DUEL?0:rnd()&1;t->vis=0;}

/* put the cars back on the road; the rival keeps its gap from leg to leg */
static void spawn(s16 d0,s16 dd){u8 i;for(i=0;i<TN;i++){if(i<cars&&!(i==0&&gm==M_DUEL))newcar(&tr[i],d0+i*dd);else{tr[i].d=0;tr[i].vis=0;}}}
/* Marlow: holds a pace set by the level, eases off in bends and when far ahead, digs in when behind */
static void rival_drive(u8 v8){Tr*t=&tr[0];u8 j,v=rspd>>8,tv=rv_base[gl];s8 k=(s8)rec[28];s16 dx;
  tv-=(u8)(k<0?-k:k)>>3;if(rgap>9600)tv-=22;else if(rgap<-12000)tv+=gl?25:20;else if(rgap<-3000)tv+=gl?18:12;if(tv>252)tv=252;
  if(v<tv)rspd+=v<90?545:v<160?390:v<215?215:120;else rspd-=150;
  if(!--rlt){j=rnd();rlt=50+(j&63);rlane=j<86?-1330:j<172?0:1330;
    if(gl==2&&rgap>2400&&rgap<7000&&(rnd()&1))rlane=carx<-660?-1330:carx>660?1330:0;} /* hard: closes the door */
  for(j=1;j<cars;j++){dx=tr[j].x-rlane;if(tr[j].d&&dx<700&&dx>-700&&tr[j].d>rgap&&tr[j].d<rgap+3600)rlane=rlane==0?1330:rlane>0?-1330:0;}
  dx=carx-t->x;if(rgap>-1500&&rgap<2100&&dx<950&&dx>-950){rlane=carx>0?-1330:1330;if(rgap<1600&&v>v8)rspd=(u16)v8<<8;} /* gives you room alongside */
  dx=rlane-t->x;t->x+=dx>44?44:dx<-44?-44:dx;t->lx=t->x>>5;t->v=rspd>>8;t->kind=1;}

/* ---- projection of a point d (1/128 m) ahead of the camera, lateral x (2048 = 5 m) */
static s16 px;static u8 py,phw;
static void side(s8 x,u8 h){u16 t; /* x in units where 64 = road edge */
  if(x<0){t=mul8(-x,h);t<<=2;px-=t>>8;}else{t=mul8(x,h);t<<=2;px+=t>>8;}}
static u8 project(s16 d,s8 x){u8 m,i,f,y0,y1;s16 b;u8 h;
  if(d<8192)m=depth_lo[(u8)(d>>5)];else m=depth_hi[(u8)(d>>7)];
  i=m>>4;f=m<<4;y0=rec[14+i];y1=rec[15+i];if(!y0||!y1)return 0;
  px=128+((s16)(s8)rec[i]<<1);py=y0;h=hwt[i];
  if(f){b=((s16)(s8)rec[i+1]-(s16)(s8)rec[i])<<1;if(b<0){b=-b;px-=(u8)(mul8(b>255?255:(u8)b,f)>>8);}else px+=(u8)(mul8(b>255?255:(u8)b,f)>>8);
    if(y0>y1)py-=(u8)(mul8(y0-y1,f)>>8);h-=(u8)(mul8(h-hwt[i+1],f)>>8);}
  phw=h;
  side(x,h);return 1;}
static u8 sprn;
static void put_traffic(Tr*t){u8 s,w,h,c,r,tile;s16 x;u8 y;
  if(t->d<1150)return;
  if(t->d<4500||!t->vis||((ticks^(t->x>0?1:0))&1)){if(!project(t->d,t->lx)){t->vis=0;return;}t->vis=1;t->px=px;t->py=py;t->phw=phw;}
  else{px=t->px;py=t->py;phw=t->phw;}
  s=phw<26?0:phw<37?1:phw<50?2:phw<64?3:4;{const Type*q=ty[t->kind];w=q->w[s];h=q->h[s];tile=tbase[t->kind]+q->off[s];}
  x=px-(w<<2);y=py-(h<<4)+2;if(y>176)return;
  if(x>=0&&x<249-(w<<3)){u8 bx=(u8)x;do{c=w;do{SMS_addSprite(bx,y,tile);bx+=8;tile+=2;}while(--c);bx=(u8)x;y+=16;}while(--h);return;}
  for(r=0;r<h;r++){for(c=0;c<w;c++){if(x>=0&&x<249)SMS_addSprite((u8)x,y,tile);x+=8;tile+=2;}x-=w<<3;y+=16;}}

static void build_sprites(void){u8 i,y,r,c,t;s16 x,b;static u8 order[TN];if(!ticks||order[0]==order[1]){order[0]=0;order[1]=1;order[2]=2;}
  SMS_initSprites();
  px=128+(s16)(s8)rec[4]*2;side((s8)(carx/32),hwt[4]);x=px;
  y=rec[18]-29;if(shake)y+=(ticks&1)?1:-1;else if(offroad&&(ticks&2))y--;
  t=pool?160:140;b=x-20;
  for(r=0;r<2;r++){for(c=0;c<5;c++){if(b>=0&&b<249)SMS_addSprite((u8)b,y,t);b+=8;t+=2;}b-=40;y+=16;}
  if((drift||(offroad&&speed>8192))&&(ticks&1)){y-=12;b=x-18+(ticks&2);if(b>=0&&b<249)SMS_addSprite((u8)b,y,180+(ticks&2));b=x+10;if(b>=0&&b<249)SMS_addSprite((u8)b,y,182-(ticks&2));}
  /* nearest first, so it wins the 8-per-line limit */
  /* one bubble step per tick keeps three cars sorted well enough */
  i=ticks&1;if(tr[order[i+1]].d<tr[order[i]].d){r=order[i];order[i]=order[i+1];order[i+1]=r;}
  for(i=0;i<TN;i++)put_traffic(&tr[order[i]]);
  SMS_finalizeSprites();}

/* best time per course in 1/60 s; 0xFFFF = none yet */
u16 ta[8];static char tb[7];
static void clock(u16 t){u8 i;if(t==0xFFFF){memcpy(tb," --.--",7);return;}num(t/60,3);for(i=0;i<3;i++)tb[i]=nb[i];if(tb[0]=='0')tb[0]=' ';tb[3]='.';num((t%60)*5/3,2);tb[4]=nb[0];tb[5]=nb[1];tb[6]=0;}
static u8 hudp;
static void hud(void){ /* one field per tick keeps the VBlank budget flat */
  switch(hudp){case 0:num(gm==M_TIME?secs:timer,2);text(6,0,nb);break;case 1:if(gm!=M_TIME){num(score,5);text(15,0,nb);}break;
   case 2:{static char x[3]="X2";x[1]='0'+combo;text(5,1,combo>1?x:"  ");}if(gm==M_DUEL){s16 g=finished?fgap:(s16)((rgap-1600)>>7);u16 m;text(1,1,g>0?"2ND":"1ST");if(g<0)g=-g;m=g>999?999:g;num(m,3);text(26,1,nb);text(29,1,"M");}break;
   case 3:if(msg_dirty){msg_dirty=0;fill(2,2,28);if(msg_t){ctext(2,msg_s);}}break;}
  if(++hudp>3)hudp=0;}
static u8 kmh_n[4];
static void hud_static(void){text(1,0,"TIME");text(28,0,"KPH");num(gm==M_TIME?0:timer,2);text(6,0,nb);
  if(gm==M_TIME){text(9,0,"BEST");clock(ta[stage]);text(14,0,tb);}else{text(9,0,"SCORE");num(score,5);text(15,0,nb);}num(0,3);text(24,0,nb);fill(21,0,4);fill(0,1,32);fill(0,2,32);}

static void chain(void){if(combo<9)combo++;combo_t=120;if(combo>best_combo)best_combo=combo;}
/* ---- simulation: one tick = 1/30 s */
static void sim(void){u8 i,v8,maxv,dir;s16 dx,push,lim;s8 want=0,k;u16 v2;
  ticks++;v8=speed>>8;
  dir=0;if(keys&PORT_A_KEY_LEFT){want=-16;dir=1;}else if(keys&PORT_A_KEY_RIGHT){want=16;dir=2;}
  if(demo){s16 goal=lane,g2;u8 j,bad;k=(s8)rec[28];
    if(!clip&&stage<5&&pos+ST(90)>C->n)goal=(demo_route>>leg)&1?1330:-1330;
    else for(j=0;j<3;j++){bad=0;for(i=0;i<TN;i++){g2=tr[i].x-goal;if(g2<0)g2=-g2;if(g2<800&&tr[i].d>1300&&tr[i].d<7500&&tr[i].v<v8+20)bad=1;}if(!bad)break;goal=goal==0?1330:goal>0?-1330:0;}
    lane=goal;dx=goal-carx;dx+=(s16)k<<4;want=dx>200?16:dx<-200?-16:0;keys=PORT_A_KEY_1;}
  if(steer<want){steer+=4;if(steer>want)steer=want;}else if(steer>want){steer-=4;if(steer<want)steer=want;}
  /* drive */
  maxv=boost?254:c_top[car];if(boost)boost--;
  if(finished){if(speed>1500)speed-=420;else speed=0;}
  else if(keys&PORT_A_KEY_2){speed=speed>900?speed-900:0;
     if(v8>140&&want&&!drift&&!offroad){drift=want>0?2:1;say("DRIFT",20);}}
  else if((keys&PORT_A_KEY_1)&&timer){if(v8<maxv){u16 a=v8<90?560:v8<160?400:v8<215?210:boost?260:110;if(car==1)a-=a>>2;else if(car==2)a+=a>>2;speed+=a;}else if(v8>maxv)speed-=80;}
  else speed=speed>240?speed-240:0;
  if(drift){if(v8<110||offroad||(drift==2&&want<=0)||(drift==1&&want>=0))drift=0;else{fx(SFX_SKID,3);if(speed>20)speed-=36;addscore(combo?combo<<1:2);if(drift_n<200&&++drift_n==12)chain();if(combo)combo_t=120;}}else drift_n=0;
  if(combo_t&&!--combo_t)combo=0;
  v8=speed>>8;
  /* steering against the push of the bend */
  k=(s8)rec[28];v2=mul8(v8,v8)>>8;push=mul8(k<0?-k:k,(u8)v2)>>8;if(k<0)push=-push;push+=push>>1;if(car==1)push+=push>>3;else if(car==2)push-=push>>2;if(drift)push>>=1;
  dx=mul8(steer<0?-steer:steer,v8>130?130:v8);if(steer<0)dx=-dx;dx>>=5;dx+=dx>>2;if(drift)dx+=dx>>2;
  carx+=dx-push;
  lim=mul8(rec[30],25);if(carx>lim||carx<-lim){offroad=1;if(speed>26000)speed-=900;if(speed>6000)fx(SFX_ROUGH,3);}else offroad=0;
  lim+=420;if(lim>4000)lim=4000;if(carx>lim)carx=lim;if(carx<-lim)carx=-lim;
  /* pose follows steering, drift adds angle */
  i=9;{s8 p=steer>>3;if(drift)p=drift==2?4:-4;if(p<-4)p=-4;p+=4;if(pose<(u8)p)pose++;else if(pose>(u8)p)pose--;}
  if(shake)shake--;
  /* traffic */
  if(gm==M_DUEL)rival_drive(v8);
  for(i=0;i<cars;i++){Tr*t=&tr[i];s16 dv=(s16)v8-(s16)t->v,o=t->d;
    if(i==0&&gm==M_DUEL){rgap-=dv+(dv>>3);if(rgap<640||rgap>19000){t->d=0;t->vis=0;continue;}t->d=rgap;goto near;}
    t->d-=dv+(dv>>3);
    if(t->d<640||t->d>19000){if(finished||(!clip&&pos+ST(150)>C->n&&stage<5))t->d=19000;else newcar(t,15000+((s16)rnd()<<3));continue;}
    near:dx=carx-t->x;if(dx<0)dx=-dx;
    if(o>1600&&t->d<=2050&&t->d>1250&&dx<(ti[t->kind]==4?520:700)){ /* contact */
      if(o>1950){speed=(u16)(t->v-30)<<8;t->d=2150;if(i==0&&gm==M_DUEL)rgap=2150;hits++;combo=0;combo_t=0;shake=10;boost=0;drift=0;fx(SFX_HIT,24);say("WATCH IT!",30);}
      else carx+=carx>t->x?160:-160;}
    else if(o>1600&&t->d<=1600&&dx<1250){close_calls++;boost=45;chain();addscore(combo*100);beep(6,5);cm[12]='0'+combo;say(combo>1?cm:"CLOSE CALL! BOOST",30);}
    else if(o>1600&&t->d<=1600){overs++;addscore(20);}
  }
  posf+=v8;if(speed)addscore(v8>>7);
}
static u16 mainloop_v0;
static u8 last_vb;
static u8 dv5;
static void tick_clock(u8 dv){if(pal){dv5+=dv;if(dv5>=5){dv5-=5;dv++;}}
  if(finished||!speed&&!timer)return;if(gm==M_TIME){total_t+=dv;timer_f+=dv;if(timer_f>=60){timer_f-=60;if(secs<99)secs++;}return;}
  while(dv--){total_t++;if(++timer_f>=60){timer_f=0;if(timer){timer--;if(timer&&timer<6)beep(10,4);if(!timer)say("OUT OF TIME",120);}}}}
static u8 speed_seq;
/* returns 0 = keep going, 1 = tunnel (next leg), 2 = finished */
/* loaded: the next step's tiles are already waiting in hidden slots */
static u8 advance(void){if(posf<STEPQ){
    if(!loaded&&pos+1<C->n){video_upload();loaded=1;} /* idle tick: fetch the next picture early */
    return 0;}
  posf-=STEPQ;
  if(pos+1>=C->n){posf=0;if(clip)return 1;if(stage>=5)return 2;
    route[leg]=carx>0;forks=leg+1;setclip(carx>0?2:1);readrec();video_upload();return 3;}
  pos++;readrec();if(!loaded)video_upload();loaded=0;return 3;}

static u8 palt;
static u8 play_step(void){u8 r,dv;static u8 pend;loops++;
  okeys=keys;keys=SMS_getKeysStatus();
  if(SMS_queryPauseRequested()){SMS_resetPauseRequest();__asm__("di");mus_on=0;eng_on=0;quiet();fm_quiet();__asm__("ei");SMS_waitForVBlank();ctext(2,"PAUSED - 2 QUITS");
    while(!SMS_queryPauseRequested()){SMS_waitForVBlank();okeys=keys;keys=SMS_getKeysStatus();if(keys&~okeys&PORT_A_KEY_2)return 9;}SMS_resetPauseRequest();SMS_waitForVBlank();fill(2,2,28);mus_on=mus_want;last_vb=vb;}
  sim();if(pal&&++palt==PALN){palt=0;sim();} /* 50 Hz: keep the pace of a 60 Hz console */
  r=advance();
  if(!finished&&stage>=5&&pos>=clips[stage][0].n-ST(64)){finished=1;fgap=(rgap-1600)>>7; /* metres */rwin=fgap<=0;
    if(gm!=M_TIME)addscore((u16)timer*50);say(gm!=M_DUEL?"FINISH!":rwin?"YOU BEAT MARLOW!":"MARLOW WINS",200);if(gm==M_DUEL&&rwin)addscore(1500);fx(SFX_SKID,20);}
  if(msg_t&&!--msg_t)msg_dirty=1;
  {u8 want=pose+((keys&PORT_A_KEY_2)||finished?9:0);static u8 half,loading;if(half){hero_part(loading,pool^1,half);if(++half==4){half=0;pool^=1;poseshown=loading;}}else if(want!=poseshown){loading=want;hero_part(want,pool^1,0);half=1;}}
  build_sprites();
  {u8 v=speed>>8,g;u16 t;kmh_n[0]=0;if((ticks&3)==1){t=(u16)v+(v>>3);num(t,3);}
   g=v<50?v:v<95?v-32:v<145?v-68:v<195?v-108:v-148;eng_per=900-(u16)g*7;if(finished)eng_per=900-v;
   {static u8 gear,rev;u8 q=v<50?0:v<95?1:v<145?2:v<195?3:4;if(q!=gear){gear=q;rev=24;}else if(rev)rev--;
    eng_on=fm||(track==4&&!demo)||rev||v<95||offroad||(keys&PORT_A_KEY_2);}}
  pend=r==3;
  dv=vb-last_vb;if(dv>1)late=dv;else late=0;
  while((u8)(vb-last_vb)<1){} /* at least one frame of work done */
  SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();
  if(pend)video_commit();
  if(pal&&r!=1&&r!=2&&posf>=STEPQ&&pos+1<C->n){posf-=STEPQ;pos++;readrec();if(!loaded)video_upload();loaded=0;SMS_waitForVBlank();video_commit();}
  dv=vb-last_vb;last_vb=vb;if(dv>slowmax)slowmax=dv;tick_clock(dv);
  return r;}
static void hud_after(void){ /* runs early in the visible frame; the rows it touches are redrawn next frame */
  if((ticks&3)==1)text(24,0,nb);else if(!(ticks&1))hud();}

static void sprites_off(void){SMS_initSprites();SMS_finalizeSprites();SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();}

static void load_cursor(void){SMS_mapROMBank(TRAF0_BANK);SMS_loadTiles(TRAF0+256,440,192);}
static u8 scene; /* menus are being drawn over an ending scene */
static void title_screen(void){u16 i;const u8*m;u8 t=0;
  eng_on=0;scene=0;SMS_displayOff();SMS_mapROMBank(TITLE_A_BANK);SMS_loadTiles(TITLE_A,0,TITLE_NA*32);SMS_mapROMBank(TITLE_B_BANK);SMS_loadTiles(TITLE_B,296,TITLE_NB*32);
  SMS_mapROMBank(FONT_BANK);SMS_loadTiles(FONT,FT,1280);SMS_loadTiles(FONT+1280,447,32);
  SMS_mapROMBank(TITLE_MAP_BANK);m=TITLE_MAP;SMS_setNextTileatXY(0,0);for(i=0;i<768;i++){SMS_setTile(m[0]|(m[1]<<8));m+=2;}
  sprites_off();load_cursor();paint();SMS_loadBGPalette(titlepal);SMS_displayOn();}

/* ---- menus drawn over the title picture's sky; a small rendered car is the cursor */
static u8 tint; /* the ending's palette is showing */
static u8 press(void){okeys=keys;keys=SMS_getKeysStatus();return keys&~okeys;}
static void panel(void){static u8 y;for(y=0;y<13;y++){SMS_waitForVBlank();fill(0,y,32);}if(scene)return;SMS_waitForVBlank();fill(14,13,5);SMS_waitForVBlank();SMS_setBGPaletteColor(14,finished&&(state==5||tint)?(stage==5?RGB(2,3,3):RGB(0,1,1)):RGB(0,2,0));}
static void cursor(u8 x,u8 row){u8 c,y=(row<<3)-6;if(ticks&16)y++;SMS_initSprites();if(row)for(c=0;c<3;c++)SMS_addSprite(x+(c<<3),y,184+(c<<1));SMS_finalizeSprites();}
static void show(void){SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();ticks++;}
/* 0 = timed out, else the button that was newly pressed */
static u8 title_loop(void){u8 k,t=0;u16 idle=0;SMS_waitForVBlank();keys=0xFF;
  for(;;){SMS_waitForVBlank();if(!(t&31)){if(t&32)ctext(1,"                ");else ctext(1,"PRESS BUTTON 1");}t++;rnd();
    k=press();if(k&(PORT_A_KEY_1|PORT_A_KEY_2))return k;
    if(++idle>900)return 0;}}
static const u8 trk[4]={1,2,4,5};
static const char*const trk_name[5]={"SALT SPRAY","LANTERNS OUT","SUNDAY HARBOR","REDLINE MIRAGE","ENGINE ONLY"};
static void play_track(void){if(demo)play(1);else if(track<4)play(trk[track]);else hush();}
static u8 music_select(void){u8 i,k;state=6;panel();ctext(1,"CHOOSE YOUR MUSIC");
  for(i=0;i<5;i++){SMS_waitForVBlank();text(11,3+(i<<1),trk_name[i]);}
  play_track();keys=0xFF;
  for(;;){cursor(48,3+(track<<1));show();rnd();k=press();
    if(k&PORT_A_KEY_UP){track=track?track-1:4;play_track();}
    if(k&PORT_A_KEY_DOWN){track=track<4?track+1:0;play_track();}
    if(k&PORT_A_KEY_2){sprites_off();return 0;}
    if(k&PORT_A_KEY_1){beep(6,8);sprites_off();return 1;}}}

/* ---- Best Tideliners: eight records in RAM, mirrored to battery-backed cartridge RAM */
#define NHI 8
typedef struct{char n[3];u16 score;u16 secs;u8 route;}Hi; /* route: bits 0-2 right turns, bits 4-5 forks passed, 6-7 level (0 normal, 1 easy, 2 hard) */
Hi hi[NHI];u8 hi_new,hi_saved;
static const char dn[]="TIDSUNWAVBAYREEFOXKAILUZ";
#ifdef LITE
static const u8 ds[NHI]={88,90,92,95,70,68,47,45};
#else
static const u8 ds[NHI]={141,143,146,150,112,108,76,73};
#endif
static const u8 dr[NHI]={0x35,0x32,0x37,0x30,0x23,0x20,0x11,0x10};
static u16 sum(void){const u8*p=(const u8*)hi;u16 c=0x1D67;u8 i;for(i=0;i<sizeof hi;i++)c=(c<<1)+(c>>15)+*p++;return c;}
static void hi_store(void){u16 c=sum();u8*d=SMS_SRAM; /* interrupts off: the music player also uses slot 2 */
  __asm__("di");SMS_enableSRAM();d[0]='T';d[1]='G';d[2]='T';d[3]=SAVEV;d[4]=c;d[5]=c>>8;memcpy(d+8,hi,sizeof hi);SMS_disableSRAM();__asm__("ei");}
static void hi_load(void){const u8*d=SMS_SRAM;u16 c;u8 i,ok;
  __asm__("di");SMS_enableSRAM();ok=d[0]=='T'&&d[1]=='G'&&d[2]=='T'&&d[3]==SAVEV;c=d[4]|((u16)d[5]<<8);memcpy(hi,d+8,sizeof hi);SMS_disableSRAM();__asm__("ei");
  hi_saved=ok&&c==sum();if(hi_saved)return;
  for(i=0;i<NHI;i++){memcpy(hi[i].n,dn+i*3,3);hi[i].score=HI0-(u16)i*HID;hi[i].secs=ds[i];hi[i].route=dr[i];}hi_store();}
/* time attack records live beside the table with their own checksum, so older saves keep their scores */
static u8 ta_sum(void){const u8*p=(const u8*)ta;u8 c=0x5A,i;for(i=0;i<14;i++)c=(c<<1)+(c>>7)+*p++;return c;}
static void ta_store(void){u8 c=ta_sum();u8*d=SMS_SRAM+256;__asm__("di");SMS_enableSRAM();d[0]='T';d[1]='A';d[2]=SAVEV;d[3]=c;memcpy(d+4,ta,14);SMS_disableSRAM();__asm__("ei");}
static void ta_load(void){const u8*d=SMS_SRAM+256;u8 ok,c;__asm__("di");SMS_enableSRAM();ok=d[0]=='T'&&d[1]=='A'&&d[2]==SAVEV;c=d[3];memcpy(ta,d+4,14);SMS_disableSRAM();__asm__("ei");
  if(!ok||c!=ta_sum())memset(ta,0xFF,14);}
#ifndef LITE
/* the bonus course's record has a slot of its own, so earlier time attack saves still load */
static void tb_store(void){u8*d=SMS_SRAM+288;__asm__("di");SMS_enableSRAM();d[0]='B';d[1]=ta[7];d[2]=ta[7]>>8;d[3]=d[1]^d[2]^0x5A;SMS_disableSRAM();__asm__("ei");}
static void tb_load(void){const u8*d=SMS_SRAM+288;u8 a,b,c,e;__asm__("di");SMS_enableSRAM();a=d[0];b=d[1];c=d[2];e=d[3];SMS_disableSRAM();__asm__("ei");ta[7]=(a=='B'&&e==(u8)(b^c^0x5A))?b|((u16)c<<8):0xFFFF;}
#endif
static u8 hi_rank(void){u8 i;for(i=0;i<NHI;i++)if(score>hi[i].score)break;return i;}
static void hi_table(u8 mark){u8 i,j,y;static char s[4];Hi*h=hi;panel();ctext(1,"BEST TIDELINERS");
  SMS_waitForVBlank();text(8,3,"NAME SCORE SECS ROUTE");s[3]=0;
  for(i=0;i<NHI;i++,h++){y=4+i;SMS_waitForVBlank();num(i+1,1);text(6,y,nb);memcpy(s,h->n,3);text(8,y,s);num(h->score,5);text(13,y,nb);num(h->secs,3);text(19,y,nb);
    for(j=0;j<3;j++)s[j]=j<((h->route>>4)&3)?((h->route>>j)&1?'R':'L'):'-';text(24,y,s);j=h->route>>6;text(28,y,j==2?"H":j?"E":"N");}
  (void)mark;}
/* returns 1 when button 1 was pressed, 0 on time-out */
static u8 hi_screen(u8 mark,u16 wait){u8 k;state=8;hi_table(mark);keys=0xFF;
  for(;;){cursor(16,mark<NHI?4+mark:0);show();k=press();if(k&(PORT_A_KEY_1|PORT_A_KEY_2)){sprites_off();return 1;}if(wait&&!--wait){sprites_off();return 0;}}}
static void hi_entry(void){u8 i,k,rep=0,r=hi_rank();char c;Hi*h;static char s[2];if(r>=NHI){hi_new=NHI;return;}hi_new=r;state=7;
  for(i=NHI-1;i>r;i--)memcpy(&hi[i],&hi[i-1],sizeof(Hi));
  h=&hi[r];h->score=score;h->secs=total_t/60;h->route=forks<<4|(gl==2?0x80:gl?0:0x40);for(i=0;i<forks;i++)if(route[i])h->route|=1<<i;h->n[0]=h->n[1]=h->n[2]='A';
  panel();ctext(1,"BEST TIDELINERS");SMS_waitForVBlank();ctext(3,"NEW RECORD! RANK  ");num(r+1,1);text(24,3,nb);
  SMS_waitForVBlank();ctext(5,"ENTER YOUR INITIALS");SMS_waitForVBlank();ctext(11,"UP/DOWN LETTER");SMS_waitForVBlank();ctext(12,"1 NEXT  2 BACK");
  s[1]=0;cur=0;keys=0xFF;ticks=0;
  for(;;){cursor(76+(cur<<5),9);show();
    for(i=0;i<3;i++){s[0]=i>cur?'-':(i==cur&&(ticks&24)==24)?' ':h->n[i];text(11+(i<<2),7,s);}
    k=press();if(keys&(PORT_A_KEY_UP|PORT_A_KEY_DOWN)){if(++rep>18){rep=14;k|=keys&(PORT_A_KEY_UP|PORT_A_KEY_DOWN);}}else rep=0;
    c=h->n[cur];
    if(k&PORT_A_KEY_UP){c=c=='Z'?' ':c==' '?'A':c+1;ticks=0;beep(12,2);}
    if(k&PORT_A_KEY_DOWN){c=c=='A'?' ':c==' '?'Z':c-1;ticks=0;beep(12,2);}
    h->n[cur]=c;
    if(k&(PORT_A_KEY_2|PORT_A_KEY_LEFT)){if(cur)cur--;ticks=0;}
    if(k&(PORT_A_KEY_1|PORT_A_KEY_RIGHT)){beep(6,6);ticks=0;if(cur<2)cur++;else if(k&PORT_A_KEY_1)break;}
  }
  sprites_off();hi_store();}

/* ---- between legs: where you have been and where you are going.  The clock is stopped. */
#ifdef LITE
static const u8 lx[7]={9,1,19,0,19,1,16};
#endif
static void route_map(void){u8 i,j,x0,y0,x1,y1,f,node[4];u16 n;
  node[0]=0;for(i=0;i<leg;i++)node[i+1]=(i<<1)+1+route[i];
  state=13;eng_on=0;sprites_off();setpal(black);
#ifdef LITE
  for(i=3;i<24;i++){SMS_waitForVBlank();fill(0,i,32);}for(i=0;i<3;i++){SMS_waitForVBlank();fill(0,i,32);}
  for(i=0;i<7;i++){SMS_waitForVBlank();text(lx[i],6+(((i+1)>>1)<<2),stage_name[i]);}
#define NX(k) ((lx[k]<<3)+36)
#define NY(k) ((((k)+1)>>1<<5)+38)
#else
  (void)n;SMS_mapROMBank(MAPT_BANK);SMS_loadTiles(MAPT,0,MAP_N*32);SMS_mapROMBank(MAPM_BANK);
  for(i=0;i<21;i++){const u8*m=MAPM+((u16)i<<6);SMS_setNextTileatXY(0,3+i);for(j=0;j<32;j++){SMS_setTile(m[0]|(m[1]<<8));m+=2;}}
  for(i=0;i<3;i++)fill(0,i,32);
#define NX(k) mapxy[(k)<<1]
#define NY(k) (mapxy[((k)<<1)+1]-4)
#endif
  {static char s[]="LEG 2 OF 4";s[4]='1'+leg;SMS_waitForVBlank();ctext(1,s);SMS_waitForVBlank();ctext(22,stage_name[node[leg]]);}
#ifdef LITE
  SMS_waitForVBlank();setpal(titlepal);
#else
  SMS_waitForVBlank();setpal(mappal);
#endif
  keys=0xFF;ticks=0;
  for(f=0;f<150;f++){static const u8 q4[3]={64,128,192};SMS_initSprites();
    x0=NX(node[leg-1]);y0=NY(node[leg-1]);x1=NX(node[leg]);y1=NY(node[leg]);i=f<20?0:f>=84?255:(f-20)<<2;
    {s16 dx=(s16)x1-x0,dy=(s16)y1-y0;u8 ax=mul8(dx<0?-dx:dx,i)>>8,ay=mul8(dy<0?-dy:dy,i)>>8;x0=dx<0?x0-ax:x0+ax;y0=dy<0?y0-ay:y0+ay;}
    SMS_addSprite(x0-8,y0-10,184);SMS_addSprite(x0,y0-10,186);
    for(i=0;i<leg;i++){u8 ax=NX(node[i]),ay=NY(node[i]),bx=NX(node[i+1]),by=NY(node[i+1]);
      for(j=0;j<3;j++){s16 dx=(s16)bx-ax,dy=(s16)by-ay;u8 mx=mul8(dx<0?-dx:dx,q4[j])>>8,my=mul8(dy<0?-dy:dy,q4[j])>>8;
        if(i==leg-1&&f<20+(q4[j]>>2))break;SMS_addSprite((dx<0?ax-mx:ax+mx)-4,(dy<0?ay-my:ay+my)-8,182);}}
    SMS_finalizeSprites();show();if(press()&PORT_A_KEY_1)break;}
  sprites_off();state=2;}
#ifndef LITE
/* ---- the two rendered ending scenes, 15 pictures a second */
static void ending(u8 w){u8 t;scene=1;state=12;eng_on=0;sprites_off();
  SMS_waitForVBlank();setpal(black);for(t=0;t<3;t++)fill(0,t,32);enter_stage(8+w,0);
  SMS_setBGPaletteColor(5,c_l[car]);SMS_setBGPaletteColor(6,c_d[car]);ctext(1,w?"THE LAMPS RISE FOR YOU":"ABOVE THE CLOUDS AT LAST");keys=0xFF;
  t=vb;for(pos=1;pos<C->n;pos++){video_upload();while((u8)(vb-t)<3){}SMS_waitForVBlank();video_commit();t=vb;if(press()&PORT_A_KEY_1)break;}
  for(t=0;t<90;t++){SMS_waitForVBlank();if(press()&PORT_A_KEY_1)break;}
  load_cursor();paint();}
#endif
static void race(void){u8 r,i;
  gm=demo?M_TOUR:mode;gl=demo||gm==M_TIME?1:level;cars=gm==M_TIME?0:gl||gm==M_DUEL?3:2;if(gm==M_DUEL&&!gl)cars=2;
  stage=gm==M_TIME?course:0;secs=0;rwin=0;rgap=2900;rspd=0;rlane=1330;rlt=90;tr[0].x=1330;
  SMS_displayOff();load_common();combo=0;combo_t=0;best_combo=0;hero_load(4,0);for(i=0;i<24;i++)fill(0,i,32);
  leg=0;posf=0;speed=0;carx=0;steer=0;pose=4;poseshown=4;pool=0;drift=0;offroad=0;finished=0;timer=gm==M_TIME?99:T0+lv_t0[gl];timer_f=0;score=0;boost=0;shake=0;overs=0;close_calls=0;hits=0;total_t=0;msg_t=0;msg_dirty=0;slowmax=0;ticks=0;loops=0;lane=0;forks=0;
  spawn(7000,4500);if(gm==M_DUEL){tr[0].d=2900;tr[0].kind=1;tr[0].lx=41;}
  hud_static();enter_stage(stage,1);paint();build_sprites();SMS_waitForVBlank();UNSAFE_SMS_copySpritestoSAT();SMS_displayOn();
  play_track();eng_per=900;eng_on=1;
  if(!demo){static const char*const cd[3]={"3","2","1"};ctext(1,stage_name[stage]);
    for(i=0;i<3;i++){SMS_waitForVBlank();ctext(2,cd[i]);beep(14,8);for(r=0;r<40;r++)SMS_waitForVBlank();}SMS_waitForVBlank();beep(7,20);say("GO!",30);}
  else ctext(1,"DEMO - PRESS 1");
  last_vb=vb;state=2;
  for(;;){r=play_step();hud_after();
    if(demo&&(SMS_getKeysStatus()&PORT_A_KEY_1)){state=0;return;}
    if(r==9){eng_on=0;hush();state=0;return;} /* quit from the pause screen */
    if(r==1&&gm==M_TIME){finished=1;state=3;break;}
    if(r==1){ /* tunnel: black, next leg */
      leg++;{u8 b=(leg<<1)-1+(clip==2);u8 e=eng_on;route_map();stage=b;SMS_waitForVBlank();setpal(black);hud_static();enter_stage(b,1);eng_on=e;}
      timer+=(leg==3?TX3:TX)+lv_tx[gl];if(timer>99)timer=99;spawn(9000,4000);
      SMS_waitForVBlank();fill(0,1,32);ctext(1,stage_name[stage]);say("CHECKPOINT! TIME EXTENDED",60);beep(5,16);last_vb=vb;
      }
    if(r==2||(finished&&!speed)){state=3;break;}
    if(!timer&&!speed){state=4;break;}
  }}
static const char*const lv_name[3]={"EASY","NORMAL","HARD"};
static void wait_button(void){u8 t;SMS_waitForVBlank();ctext(12,"PRESS BUTTON 1");
  for(t=0;t<60;t++)SMS_waitForVBlank();
  while(SMS_getKeysStatus()&PORT_A_KEY_1)SMS_waitForVBlank();
  while(!(SMS_getKeysStatus()&PORT_A_KEY_1))SMS_waitForVBlank();
  while(SMS_getKeysStatus()&PORT_A_KEY_1)SMS_waitForVBlank();}
static void time_results(void){u8 nw=total_t<ta[stage];SMS_waitForVBlank();eng_on=0;sprites_off();title_screen();state=10;panel();play(3);
  ctext(1,"TIME ATTACK");SMS_waitForVBlank();ctext(3,stage_name[stage]);
  SMS_waitForVBlank();text(9,5,"TIME");clock(total_t);text(17,5,tb);
  if(nw){ta[stage]=total_t;ta_store();
#ifndef LITE
    tb_store();
#endif
    SMS_waitForVBlank();ctext(9,"NEW BEST TIME!");}
  SMS_waitForVBlank();text(9,7,"BEST");clock(ta[stage]);text(17,7,tb);wait_button();}
static void results(void){SMS_waitForVBlank();eng_on=0;sprites_off();
  if(gl==2)addscore(score>>2);else if(!gl)score-=score>>2; /* hard pays a quarter more, easy a quarter less */
#ifndef LITE
  if(finished){u8 w=stage-5;play(3);ending(w);state=5;panel();ctext(1,w?"LANTERN CAUSEWAY CONQUERED":"AURORA PASS CONQUERED");}
  else{title_screen();state=5;panel();}
  if(finished){}
#else
  title_screen();state=5;tint=1;panel();
  /* 1 MB version: the title picture in the colours of dawn or dusk */
  if(finished){play(3);ctext(1,stage==5?"AURORA PASS CONQUERED":"LANTERN CAUSEWAY CONQUERED");
    if(stage==5){SMS_waitForVBlank();SMS_setBGPaletteColor(13,RGB(3,3,3));SMS_setBGPaletteColor(11,RGB(2,3,3));SMS_setBGPaletteColor(10,RGB(2,2,3));}
    else{SMS_waitForVBlank();SMS_setBGPaletteColor(13,RGB(3,0,2));SMS_setBGPaletteColor(2,RGB(1,0,1));SMS_setBGPaletteColor(9,RGB(1,0,2));SMS_setBGPaletteColor(11,RGB(0,1,1));}}
#endif
  else{play(0);ctext(1,"OUT OF TIME - TRY AGAIN");}
  SMS_waitForVBlank();text(6,3,"SCORE");num(score,5);text(21,3,nb);
  SMS_waitForVBlank();text(6,4,"DRIVE TIME");num(total_t/60,3);text(23,4,nb);
  SMS_waitForVBlank();text(6,5,"OVERTAKES");num(overs+close_calls,3);text(23,5,nb);
  SMS_waitForVBlank();text(6,6,"CLOSE CALLS");num(close_calls,3);text(23,6,nb);
  SMS_waitForVBlank();text(6,7,"BUMPS");num(hits,3);text(23,7,nb);
  SMS_waitForVBlank();text(6,8,"BEST CHAIN");num(best_combo,1);text(25,8,nb);
  SMS_waitForVBlank();text(6,9,"LEVEL");text(20+(gl==1?0:2),9,lv_name[gl]);
  if(gm==M_DUEL&&finished){SMS_waitForVBlank();if(rwin)ctext(10,"YOU BEAT MARLOW!");else ctext(10,"MARLOW GOT THERE FIRST");}
  wait_button();}

/* ---- race menu */
static const char*const md_name[3]={"GRAND TOUR","RIVAL DUEL","TIME ATTACK"};
static void mode_info(void){SMS_waitForVBlank();fill(0,8,32);SMS_waitForVBlank();fill(0,10,32);SMS_waitForVBlank();
  if(mode==M_TIME){ctext(8,stage_name[course]);SMS_waitForVBlank();text(10,10,"BEST");clock(ta[course]);text(15,10,tb);}
  else{ctext(8,lv_name[level]);SMS_waitForVBlank();ctext(10,mode?"BEAT MARLOW TO THE FINISH":"FOUR COURSES - THREE FORKS");}
  SMS_waitForVBlank();text(5,8,"-");text(26,8,"-");}
static u8 mode_select(void){u8 i,k,d;state=9;panel();ctext(0,"CHOOSE YOUR RACE");
  for(i=0;i<3;i++){SMS_waitForVBlank();text(11,2+(i<<1),md_name[i]);}
  SMS_waitForVBlank();ctext(12,"LEFT/RIGHT TO CHANGE");mode_info();keys=0xFF;
  for(;;){cursor(48,2+(mode<<1));show();rnd();k=press();d=0;
    if(k&PORT_A_KEY_UP){mode=mode?mode-1:2;d=1;}
    if(k&PORT_A_KEY_DOWN){mode=mode<2?mode+1:0;d=1;}
    if(k&PORT_A_KEY_LEFT){if(mode==M_TIME)course=course?course-1:NCO-1;else level=level?level-1:2;d=1;}
    if(k&PORT_A_KEY_RIGHT){if(mode==M_TIME)course=course<NCO-1?course+1:0;else level=level<2?level+1:0;d=1;}
    if(d){beep(12,2);mode_info();}
    if(k&PORT_A_KEY_2){sprites_off();return 0;}
    if(k&PORT_A_KEY_1){beep(6,8);sprites_off();return 1;}}}
static const char*const c_name[3]={"TERN","SKUA","PLOVER"};
static const char*const c_info[3]={"BALANCED","FAST BUT HEAVY","QUICK AND NIMBLE"};
static const char c_stat[3][3]={{'4','3','3'},{'5','2','2'},{'3','5','5'}};
static void car_info(void){static char st[]="0/5";u8 i;static const char*const n[3]={"TOP SPEED","PICKUP","GRIP"};
  SMS_waitForVBlank();fill(0,2,32);ctext(2,c_name[car]);SMS_waitForVBlank();fill(0,8,32);ctext(8,c_info[car]);
  for(i=0;i<3;i++){SMS_waitForVBlank();text(9,10+i,n[i]);st[0]=c_stat[car][i];text(20,10+i,st);}}
static u8 car_select(void){u8 k,p=4,up=1,d=1,r,c,t;state=11;panel();ctext(0,"CHOOSE YOUR CAR");SMS_waitForVBlank();text(8,5,"-");text(23,5,"-");keys=0xFF;
  for(;;){if(d){d=0;car_info();SMS_waitForVBlank();paint();ticks=0;}
    if(!(ticks%9)){if(up){if(++p==8)up=0;}else if(!--p)up=1;SMS_waitForVBlank();SMS_mapROMBank(HB);SMS_loadTiles(HP+(u16)p*640,420,640);}
    SMS_initSprites();t=164;for(r=0;r<2;r++)for(c=0;c<5;c++){SMS_addSprite(108+(c<<3),27+(r<<4),t);t+=2;}SMS_finalizeSprites();show();rnd();k=press();
    if(k&(PORT_A_KEY_LEFT|PORT_A_KEY_UP)){car=car?car-1:2;d=1;}
    if(k&(PORT_A_KEY_RIGHT|PORT_A_KEY_DOWN)){car=car<2?car+1:0;d=1;}
    if(d)beep(12,2);
    if(k&PORT_A_KEY_2){sprites_off();return 0;}
    if(k&PORT_A_KEY_1){beep(6,8);sprites_off();return 1;}}}
static u8 menus(void){demo=0;for(;;){if(!mode_select())return 0;while(car_select()){if(music_select())return 1;play(0);}}}

void main(void){
  SMS_zeroSpritePalette();SMS_zeroBGPalette(); /* black border from power-on, before any artwork loads */
  SMS_useFirstHalfTilesforSprites(0);SMS_setSpriteMode(SPRITEMODE_TALL);SMS_setBackdropColor(0);
  video_init();quiet();
  SMS_setFrameInterruptHandler(frame_isr);SMS_setLineInterruptHandler(line_isr);SMS_setLineCounter(150);SMS_enableLineInterrupt();
  pal_find();fm_find();
  hi_load();ta_load();
#ifndef LITE
  tb_load();
#endif
  for(;;){u8 k;static u8 again;state=0;title_screen();play(0);
    if(again){again=0;k=menus();if(!k){title_screen();if(!mus_on)play(0);}}else k=0; /* after a time attack, straight back to the menu */
    if(!k)for(;;){state=1;k=title_loop();
      if(k&PORT_A_KEY_1){if(menus())break;}
      else if(k){hi_screen(NHI,0);} /* button 2 looks at the table */
      else if(!hi_screen(NHI,420)){demo=1;demo_route=rnd();break;}
      title_screen();if(!mus_on)play(0);}
    race();
    if(state&&!demo){if(gm==M_TIME){time_results();again=1;}else{results();hi_entry();hi_screen(hi_new,0);}}tint=0;}
}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1,0,"Claude","Tideline GT","Original prerendered 3D coastal racer");
