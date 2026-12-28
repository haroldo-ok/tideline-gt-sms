// tile-stream encoder. Tracks every VRAM slot and name-table cell; uploads only go to slots not on screen.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <unordered_map>
#include <string>
#include <algorithm>
#include <cmath>
#include <array>
using namespace std; typedef unsigned char u8; typedef unsigned short u16;
const int SL0=0; int NSL=256; int CAPT=44, CAPC=190; int TH0=60,TH1=40; const int CW=32,CHH=21,NC=CW*CHH;
struct Pat{u8 p[64];bool operator==(const Pat&o)const{return !memcmp(p,o.p,64);}};
struct HH{size_t operator()(const Pat&a)const{const unsigned long long*q=(const unsigned long long*)a.p;unsigned long long h=1469598103934665603ull;for(int i=0;i<8;i++){h^=q[i];h*=0x9E3779B97F4A7C15ull;h^=h>>29;}return h;}};
static Pat flip(const Pat&a,int f){Pat r;for(int y=0;y<8;y++)for(int x=0;x<8;x++)r.p[y*8+x]=a.p[((f&2)?7-y:y)*8+((f&1)?7-x:x)];return r;}
unordered_map<Pat,int,HH> dict; vector<Pat> tiles; // canonical
static int canon(const Pat&a,int&f){for(int i=0;i<4;i++){Pat c=i?flip(a,i):a;auto it=dict.find(c);if(it!=dict.end()){f=i;return it->second;}}f=0;int id=tiles.size();dict[a]=id;tiles.push_back(a);return id;}
int D[16][16];int ovf=0;
static bool uni(const Pat&a){for(int i=1;i<64;i++)if(a.p[i]!=a.p[0])return false;return true;}
static int dist(const Pat&a,const Pat&b,int lim){int s=0;for(int y=0;y<8;y++){for(int x=0;x<8;x++)s+=D[a.p[y*8+x]][b.p[y*8+x]];if(s>lim)return s;}return s;}
struct Slot{int id=-1;Pat v[4];};
struct State{vector<Slot> s;vector<int> cell;vector<int> ref;vector<int> age;};
typedef unsigned long long u64; int HAM=2,HAMR=2;
vector<u64> two; vector<array<u64,2>> tri; vector<int> combos[10]; int MINOR3=4;
int RAWT=60;long cuse[10][0x2000];bool fixedC=false;
static bool okc(int s,int key){return !fixedC||find(combos[s].begin(),combos[s].end(),key)!=combos[s].end();}
static int combo(int s,int key){cuse[s][key]++;for(size_t i=0;i<combos[s].size();i++)if(combos[s][i]==key)return i;combos[s].push_back(key);return combos[s].size()-1;}
 vector<array<u64,4>> raw; long pooled2=0,pooledR=0; 
// pool entry: kind 0 = two colour, 1 = raw. px receives exactly what the console will show (canonical orientation)
struct Rom{int kind,id,col;Pat px;};
unordered_map<Pat,Rom,HH> romMemo[10]; int curPal=0;
static Rom romTile(const Pat&in){auto it=romMemo[curPal].find(in);if(it!=romMemo[curPal].end())return it->second;
  Pat p=in;int cnt[16]={0};
  if(fixedC){ // remap to the closest allowed colour set when the exact one is not in this stage's table
    for(int i=0;i<64;i++)cnt[p.p[i]]++;int nc=0;for(int i=0;i<16;i++)nc+=cnt[i]>0;
    int bk=-1;long be=1l<<40;for(int key:combos[curPal]){int cs[3]={key>>4&15,key&15,(key&0x1000)?key>>8&15:(key&15)};long e=0;for(int i=0;i<16;i++)if(cnt[i])e+=cnt[i]*min(D[i][cs[0]],min(D[i][cs[1]],D[i][cs[2]]));if(!(key&0x1000))e-=0;if(e<be||(e==be&&!(key&0x1000))){be=e;bk=key;}}
    if(be<=RAWT||nc<=3){int cs[3]={bk>>4&15,bk&15,(bk&0x1000)?bk>>8&15:(bk&15)};for(int i=0;i<64;i++){int c=p.p[i],k=0;for(int q=1;q<3;q++)if(D[c][cs[q]]<D[c][cs[k]])k=q;p.p[i]=cs[k];}}
    memset(cnt,0,sizeof cnt);}
  for(int i=0;i<64;i++)cnt[p.p[i]]++;int o[16];for(int i=0;i<16;i++)o[i]=i;stable_sort(o,o+16,[&](int a,int b){return cnt[a]>cnt[b];});
  int minor=64-cnt[o[0]]-cnt[o[1]];extern int MINOR;Rom r;bool a2=true,a3=true;if(fixedC){int c0=o[0],c1=cnt[o[1]]?o[1]:o[0];a2=okc(curPal,c0<<4|c1)||okc(curPal,c1<<4|c0);int q[3]={o[0],o[1],o[2]};a3=false;sort(q,q+3);do{a3|=okc(curPal,0x1000|q[0]<<8|q[1]<<4|q[2]);}while(next_permutation(q,q+3));}
  if(minor<=MINOR&&a2){int c0=o[0],c1=cnt[o[1]]?o[1]:o[0];if(c0>c1)swap(c0,c1);u64 b=0;for(int i=0;i<64;i++){int c=p.p[i];int k=c==c1&&c0!=c1?1:c==c0?0:(D[c][c1]<D[c][c0]);b|=(u64)k<<(63-i);}
    bool k0=okc(curPal,c0<<4|c1),k1=okc(curPal,c1<<4|c0);if(!k0&&!k1)k0=true;int best=99,bi=-1,inv=0;for(size_t i=0;i<two.size();i++){int h=__builtin_popcountll(two[i]^b);if(h<best&&k0){best=h;bi=i;inv=0;if(!h)break;}h=64-h;if(h<best&&k1){best=h;bi=i;inv=1;if(!h)break;}}
    bool un=uni(p);if(best>(un?0:HAM)||(!un&&bi>=0&&(two[bi]==0||two[bi]==~0ull))){bi=two.size();inv=!k0;two.push_back(k0?b:~b);}else pooled2++;
    if(inv)swap(c0,c1);r.kind=0;r.id=bi;r.col=c0<<4|c1;for(int i=0;i<64;i++)r.px.p[i]=(two[bi]>>(63-i)&1)?c1:c0;
  }else if(minor-cnt[o[2]]<=MINOR3&&a3){int cc[3]={o[0],o[1],o[2]};sort(cc,cc+3);array<u64,2> a{};
    for(int i=0;i<64;i++){int c=p.p[i],k=0;for(int q=1;q<3;q++)if(D[c][cc[q]]<D[c][cc[k]]||c==cc[q])k=q;if(k&1)a[0]|=1ull<<(63-i);if(k&2)a[1]|=1ull<<(63-i);}
    static const int perm[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};int best=99,bi=-1,bp=0,fp=-1;
    for(int m=0;m<6;m++){if(!okc(curPal,0x1000|cc[perm[m][0]]<<8|cc[perm[m][1]]<<4|cc[perm[m][2]]))continue;if(fp<0)fp=m;array<u64,2> b{};u64 is[3]={~(a[0]|a[1]),a[0],a[1]};u64 q1=is[perm[m][1]],q2=is[perm[m][2]]; // pool index k holds colour cc[perm[m][k]]
      for(size_t i=0;i<tri.size();i++){int h=__builtin_popcountll((tri[i][0]^q1)|(tri[i][1]^q2));if(h<best){best=h;bi=i;bp=m;if(!h)break;}}if(!best)break;}
    if(best>(uni(p)?0:HAMR)){if(fp<0)fp=0;bi=tri.size();bp=fp;u64 is[3]={~(a[0]|a[1]),a[0],a[1]};tri.push_back({is[perm[fp][1]],is[perm[fp][2]]});}
    int c0=cc[perm[bp][0]],c1=cc[perm[bp][1]],c2=cc[perm[bp][2]];r.kind=1;r.id=bi;r.col=0x1000|c0<<8|c1<<4|c2;
    for(int i=0;i<64;i++)r.px.p[i]=(tri[bi][0]>>(63-i)&1)?c1:(tri[bi][1]>>(63-i)&1)?c2:c0;
  }else{array<u64,4> a{};for(int i=0;i<64;i++)for(int k=0;k<4;k++)a[k]|=(u64)((p.p[i]>>k)&1)<<(63-i);
    int best=99,bi=-1;for(size_t i=0;i<raw.size();i++){auto&q=raw[i];int h=__builtin_popcountll((q[0]^a[0])|(q[1]^a[1])|(q[2]^a[2])|(q[3]^a[3]));if(h<best){best=h;bi=i;if(!h)break;}}
    if(best>(uni(p)?0:HAMR)){bi=raw.size();raw.push_back(a);}else pooledR++;
    r.kind=2;r.id=bi;r.col=0;for(int i=0;i<64;i++){int v=0;for(int k=0;k<4;k++)v|=((raw[bi][k]>>(63-i))&1)<<k;r.px.p[i]=v;}}
  romMemo[curPal][in]=r;return r;}
int MINOR=2; // dict id -> rom index by first upload
struct Up{int first;Rom r;};struct Step{vector<Up> up;vector<int> cell;vector<int> chg;};
double totErr=0;long totPx=0;int maxUp=0,maxC=0;long sumUp=0,sumC=0,nst=0;long deferred=0,nk[3]={0};double worst=0;
int hist[300];
static void encode(const vector<vector<Pat>>&fr,State&st,vector<Step>&out,bool first,vector<vector<u8>>*dec){
  int n=fr.size();vector<vector<pair<int,int>>> tg(n);unordered_map<int,vector<int>> uses;
  for(int t=0;t<n;t++){tg[t].resize(NC);for(int c=0;c<NC;c++){int f;int id=canon(fr[t][c],f);tg[t][c]={id,f};auto&u=uses[id];if(u.empty()||u.back()!=t)u.push_back(t);}}
  auto next=[&](int id,int t){auto it=uses.find(id);if(it==uses.end())return 1<<28;auto j=lower_bound(it->second.begin(),it->second.end(),t);return j==it->second.end()?1<<28:*j;};
  unordered_map<int,int> where;for(int i=0;i<NSL;i++)if(st.s[i].id>=0)where[st.s[i].id]=i;
  for(int t=0;t<n;t++){Step sp;bool big=first&&t==0;int capT=big?NSL-6:CAPT,capC=big?NC:CAPC;
    vector<int> old=st.ref; // refs of displayed frame
    vector<pair<int,int>> q;
    for(int c=0;c<NC;c++){int e;if(st.cell[c]<0)e=1<<20;else e=dist(st.s[st.cell[c]>>2].v[st.cell[c]&3],fr[t][c],1<<20);
      if(e==0){st.age[c]=0;continue;} int th=TH0>>min(st.age[c]/3,3);bool un=uni(fr[t][c]);if(un)th=0;if(e>th)q.push_back({e*(4+st.age[c])+(un?1<<22:0),c});else st.age[c]++;}
    sort(q.rbegin(),q.rend());int nc=0;
    auto assign=[&](int c,int v){if(st.cell[c]>=0)st.ref[st.cell[c]>>2]--;st.cell[c]=v;st.ref[v>>2]++;sp.chg.push_back(c);nc++;st.age[c]=0;};
    for(auto&pr:q){int c=pr.second;if(nc>=capC){st.age[c]++;deferred++;continue;}
      int id=tg[t][c].first,f=tg[t][c].second;auto w=where.find(id);
      if(w!=where.end()){int v=w->second*4+f;if(v!=st.cell[c])assign(c,v);continue;}
      int ce=st.cell[c]<0?1<<20:dist(st.s[st.cell[c]>>2].v[st.cell[c]&3],fr[t][c],1<<20);
      // near match already in VRAM
      int be=1<<29,bv=-1;for(int i=0;i<NSL;i++)if(st.s[i].id>=0)for(int k=0;k<4;k++){int e=dist(st.s[i].v[k],fr[t][c],be);if(e<be){be=e;bv=i*4+k;}}
      int mult=next(id,t+1)-t; int th=mult>3?TH1:TH1/2;
      if(uni(fr[t][c]))th=0;if(bv>=0&&be<=th&&be<ce){assign(c,bv);continue;}
      int slot=-1;if((int)sp.up.size()<capT){int far=-1;for(int i=0;i<NSL;i++)if(!old[i]&&!st.ref[i]){int u=st.s[i].id<0?1<<29:next(st.s[i].id,t+1);bool fresh=false;for(auto&x:sp.up)if(x.first==i)fresh=true;if(fresh)continue;if(u>far){far=u;slot=i;}}}
      if(slot>=0){if(st.s[slot].id>=0)where.erase(st.s[slot].id);st.s[slot].id=id;Rom rt=romTile(tiles[id]);for(int k=0;k<4;k++)st.s[slot].v[k]=flip(rt.px,k);where[id]=slot;
        nk[rt.kind]++;sp.up.push_back({slot,rt});assign(c,slot*4+f);}
      else {deferred++;st.age[c]++;if(bv>=0&&be<ce*3/4){int a=st.age[c];assign(c,bv);st.age[c]=a;}}
    }
    sp.cell=st.cell;long er=0;for(int c=0;c<NC;c++){const Pat&v=st.s[st.cell[c]>>2].v[st.cell[c]&3];for(int i=0;i<64;i++)er+=v.p[i]!=fr[t][c].p[i];}
    totErr+=er;totPx+=NC*64;worst=max(worst,er/(double)(NC*64));
    if(dec){vector<u8> im(NC*64);for(int c=0;c<NC;c++)for(int i=0;i<64;i++)im[(c/32*8+i/8)*256+(c%32)*8+i%8]=st.s[st.cell[c]>>2].v[st.cell[c]&3].p[i];dec->push_back(im);}
    if(!big){nst++;sumUp+=sp.up.size();sumC+=nc;maxUp=max(maxUp,(int)sp.up.size());maxC=max(maxC,nc);hist[sp.up.size()]++;}
    out.push_back(sp);}
}
long runs=0;vector<u8> bankdata;int DB0; // stream blob
static void padbank(){while(bankdata.size()%16384)bankdata.push_back(0xff);}
struct Ptr{int bank,addr;};
int T2,TR;int T3;static int packaddr(int id,int size){int per=16384/size,b=id/per,a=id%per*size;int lowb=__builtin_ctz(size);if((b>>4)>3||(size==8&&b>7))ovf=1;return a|(b&15)|((b>>4)<<14);}
static Ptr emit(vector<Step>&v,int stage){Ptr p0{};bool f=true;
  for(auto&s:v){vector<u8> r;auto up=s.up;stable_sort(up.begin(),up.end(),[](const Up&a,const Up&b){return a.r.kind!=b.r.kind?a.r.kind<b.r.kind:a.r.col<b.r.col;});
    for(int k=0;k<3;k++){int n=0;for(auto&u:up)n+=u.r.kind==k;r.push_back(n);for(auto&u:up)if(u.r.kind==k){r.push_back(u.first);if(k<2)r.push_back(combo(stage,u.r.col));int a=packaddr(u.r.id,8<<k);r.push_back(a&255);r.push_back(a>>8);}}
    sort(s.chg.begin(),s.chg.end());s.chg.erase(unique(s.chg.begin(),s.chg.end()),s.chg.end());
    size_t i=0;int cost=0,cur=0;auto fl=[&](int c){return s.cell[c]&3;};
    // short run: flips<<6 | (count-1)<<4 | skip(0..14).  skip 15 escapes to the long form: skip, flips<<6|count
    while(i<s.chg.size()){size_t j=i;while(j+1<s.chg.size()&&s.chg[j+1]-s.chg[j]<=2&&s.chg[j+1]-s.chg[i]<32&&fl(s.chg[j+1])==fl(s.chg[i])&&(s.chg[j+1]-s.chg[j]==1||fl(s.chg[j]+1)==fl(s.chg[i])))j++;
      int a=s.chg[i],b=s.chg[j],n=b-a+1,sk=a-cur;bool sh=sk<15&&n<=8;int c1=sh?n*37+200*((n+3)/4):n*37+230;
      if(cost+c1>10200){r.push_back(15);r.push_back(1);r.push_back(0);cost=-1000000;}cost+=c1;runs++;
      if(sh){for(int c=a;c<=b;){int m=min(4,b-c+1);r.push_back(fl(a)<<6|(m-1)<<4|sk);sk=0;while(m--)r.push_back(s.cell[c++]>>2);}}
      else{while(sk>255){r.push_back(15);r.push_back(255);r.push_back(0);sk-=255;}r.push_back(15);r.push_back(sk);r.push_back(n|fl(a)<<6);for(int c=a;c<=b;c++)r.push_back(s.cell[c]>>2);}
      cur=b+1;i=j+1;}
    r.push_back(15);r.push_back(0);r.push_back(0);
    int room=16384-bankdata.size()%16384;if((int)r.size()+1>room){padbank();}
    if(f){p0={(int)(DB0+bankdata.size()/16384),(int)(0x8000+bankdata.size()%16384)};f=false;}
    bankdata.insert(bankdata.end(),r.begin(),r.end());}
  // a trailing pad marker is harmless: the cursor is reloaded at every clip start
  return p0;}
int main(int c,char**v){for(int i=1;i<c;i++){int x;if(sscanf(v[i],"nsl=%d",&x)==1)NSL=x;if(sscanf(v[i],"capt=%d",&x)==1)CAPT=x;if(sscanf(v[i],"capc=%d",&x)==1)CAPC=x;if(sscanf(v[i],"th0=%d",&x)==1)TH0=x;if(sscanf(v[i],"ham=%d",&x)==1)HAM=x;if(sscanf(v[i],"hamr=%d",&x)==1)HAMR=x;if(sscanf(v[i],"minor=%d",&x)==1)MINOR=x;if(sscanf(v[i],"minor3=%d",&x)==1)MINOR3=x;if(sscanf(v[i],"rawt=%d",&x)==1)RAWT=x;if(sscanf(v[i],"th1=%d",&x)==1)TH1=x;}
  if(getenv("FIXC")){fixedC=true;FILE*f=fopen("gen/combos1.txt","r");int a,b;while(fscanf(f,"%d %d",&a,&b)==2)if(combos[a].size()<256)combos[a].push_back(b);fclose(f);}const char*only=getenv("STAGES");string stages=only?only:"0123456789";bool dump=getenv("DUMP");
  FILE*pf=fopen("gen/pal.bin","rb");u8 pal[10][48];fread(pal,1,sizeof pal,pf);fclose(pf);
  vector<vector<Step>> clips;vector<int> cstage;vector<array<int,2>> dummy;
  for(char ch:stages){int s=ch-'0';char fn[64];sprintf(fn,"gen/s%d.txt",s);FILE*f=fopen(fn,"r");int m,b,k;fscanf(f,"%d %d %d",&m,&b,&k);fclose(f);
    for(int i=0;i<16;i++)for(int j=0;j<16;j++){int dr=pal[s][i*3]-pal[s][j*3],dg=pal[s][i*3+1]-pal[s][j*3+1],db=pal[s][i*3+2]-pal[s][j*3+2];D[i][j]=2*dr*dr+4*dg*dg+db*db+(i!=j);if(D[i][j]>14)D[i][j]=14;if(i!=j&&D[i][j]<6)D[i][j]=6;}
    int tot=m+(k?2*b:0);sprintf(fn,"gen/s%d.idx",s);f=fopen(fn,"rb");vector<vector<Pat>> fr(tot);vector<u8> im(NC*64);
    for(int t=0;t<tot;t++){fread(im.data(),1,NC*64,f);fr[t].resize(NC);for(int i=0;i<NC;i++)for(int y=0;y<8;y++)memcpy(fr[t][i].p+y*8,&im[(i/32*8+y)*256+(i%32)*8],8);}fclose(f);
    State st;st.s.resize(NSL);st.cell.assign(NC,-1);st.ref.assign(NSL,0);st.age.assign(NC,0);
    vector<vector<u8>> dec;auto part=[&](int a,int n){return vector<vector<Pat>>(fr.begin()+a,fr.begin()+a+n);};
    size_t r0=two.size(),r1=tri.size();curPal=s;int sT=CAPT,sC=CAPC;if(s>=8)CAPT=56,CAPC=260; /* ending scenes play at 15 fps */long u0=sumUp,n0=nst;double e0=totErr;long p0=totPx;
    clips.emplace_back();cstage.push_back(s);encode(part(0,m),st,clips.back(),true,dump?&dec:0);
    if(k)for(int q=0;q<2;q++){State s2=st;clips.emplace_back();cstage.push_back(s);encode(part(m+q*b,b),s2,clips.back(),false,dump?&dec:0);}
    CAPT=sT;CAPC=sC;
    if(dump){sprintf(fn,"gen/d%d.idx",s);f=fopen(fn,"wb");for(auto&d:dec)fwrite(d.data(),1,d.size(),f);fclose(f);}
    printf("stage %d: %d steps, new 2c %zu, 3c %zu, avg up %.1f, px err %.2f%%\n",s,tot,two.size()-r0,tri.size()-r1,(sumUp-u0)/(double)(nst-n0),100*(totErr-e0)/(totPx-p0));fflush(stdout);}
  // layout: bank2 = tiles.. then streams
  int T2=2;T3=T2+(two.size()+2047)/2048;TR=T3+(tri.size()+1023)/1024;DB0=TR+(raw.size()+511)/512;int tb=DB0-2;vector<Ptr> ps;for(auto&cl:clips)ps.push_back(emit(cl,cstage[&cl-&clips[0]]));padbank();
  printf("2c %zu 3c %zu raw %zu (uploads %ld/%ld/%ld) (%d banks), stream %zu banks; up avg %.1f max %d, cells avg %.1f max %d, deferred %ld, err %.2f%% worst %.1f%%\n",two.size(),tri.size(),raw.size(),nk[0],nk[1],nk[2],tb,bankdata.size()/16384,sumUp/(double)nst,maxUp,sumC/(double)nst,maxC,deferred,100*totErr/totPx,100*worst);
  int a=0;for(int i=0;i<300;i+=4){int s=hist[i]+hist[i+1]+hist[i+2]+hist[i+3];if(s)printf("%d:%d ",i,s);}puts("");
  FILE*o=fopen("gen/video.bin","wb");for(u64 b:two)for(int y=0;y<8;y++)fputc((b>>(56-8*y))&255,o);while(ftell(o)%16384)fputc(0,o);
  for(auto&a:tri)for(int y=0;y<8;y++)for(int p=0;p<2;p++)fputc((a[p]>>(56-8*y))&255,o);while(ftell(o)%16384)fputc(0,o);
  for(auto&a:raw)for(int y=0;y<8;y++)for(int p=0;p<4;p++)fputc((a[p]>>(56-8*y))&255,o);
  while(ftell(o)%16384)fputc(0,o);fwrite(bankdata.data(),1,bankdata.size(),o);fclose(o);
  o=fopen("gen/combos.txt","w");printf("runs/step %.1f combos",runs/(double)nst);for(int i=0;i<10;i++){printf(" %zu",combos[i].size());{vector<int> l=combos[i];if(!fixedC)stable_sort(l.begin(),l.end(),[&](int a,int b){return cuse[i][a]>cuse[i][b];});for(int k:l)fprintf(o,"%d %d\n",i,k);}}if(ovf)printf(" POOL OVERFLOW");puts("");fclose(o);
  o=fopen("gen/clips.txt","w");fprintf(o,"%d %d %d\n",T2,T3,TR);for(size_t i=0;i<ps.size();i++)fprintf(o,"%d %d %zu\n",ps[i].bank,ps[i].addr,clips[i].size());fclose(o);
}
