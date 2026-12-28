import sys,json,re,os,numpy as np
LITE=bool(os.environ.get('LITE'));NST=7 if LITE else 8;NCL=NST if LITE else 10
sys.path.insert(0,'tools');from pal import P;from spal import S;from music import SONGS,FMSONGS,layout
BK=16384;blob=bytearray();B0=2+len(open('gen/video.bin','rb').read())//BK
hdr=[];
def sms(c):return c[0]|c[1]<<2|c[2]<<4
def t4(px):
    px=np.asarray(px).reshape(8,8);o=bytearray()
    for r in px:
        for p in range(4):o.append(sum(((int(r[x])>>p)&1)<<(7-x) for x in range(8)))
    return bytes(o)
def put(name,data,align=1):
    global blob
    while len(blob)%align:blob.append(0)
    if len(blob)//BK!=(len(blob)+len(data)-1)//BK and len(data)<=BK:
        blob+=bytes(-len(blob)%BK)
    hdr.append(f'#define {name}_BANK {B0+len(blob)//BK}\n#define {name} ((const unsigned char*)0x{0x8000+len(blob)%BK:04x})')
    p=(B0+len(blob)//BK,0x8000+len(blob)%BK);blob+=data;return p
def pairs(im):   # 8x16 sprite order, column by column inside each 16-line row
    h,w=im.shape;o=b''
    for y in range(0,h,16):
        for x in range(0,w,8):o+=t4(im[y:y+8,x:x+8])+t4(im[y+8:y+16,x:x+8])
    return o
raw=np.fromfile('gen/cars.raw',np.uint8);hero=raw[:54*1280].reshape(3,18,32,40);tr=raw[54*1280+256:].reshape(6,5,48,48)
HP=[]
for m in range(1 if LITE else 3):HP.append(put(f'HERO{m}',b''.join(pairs(h) for h in hero[m])))
put('MINI',pairs(raw[54*1280:54*1280+256].reshape(16,16)))
# traffic: every type has its own cell layout (w,h) for the five sizes; bikes reuse their smallest picture
LOW=[(16,16),(16,16),(24,16),(32,32),(40,32)];TALL=[(16,16),(16,32),(24,32),(32,48),(40,48)];BIKE=[(8,16),None,(16,16),(16,32),(16,32)]
TY=[LOW,LOW,TALL,TALL,BIKE,LOW];TI=[]
for k,ly in enumerate(TY):
    if LITE and k in(2,3):TI.append((0,0,0,[1]*5,[1]*5,[0]*5));continue
    t=b'';off=[];ws=[];hs=[]
    for i,z in enumerate(ly):
        if z is None:off.append(off[-1]);ws.append(ws[-1]);hs.append(hs[-1]);continue
        w,h=z;off.append(len(t)//32);ws.append(w//8);hs.append(h//16);t+=pairs(tr[k,i][48-h:,24-w//2:24+w//2])
    p=put(f'TRAF{k}',t);TI.append((p[0],p[1],len(t)//32,ws,hs,off))
# smoke: two faceted puffs (octagon polygons)
sm=b''
for r,cx,cy in((3.4,3.5,10),(2.2,4,6)):
    im=np.zeros((16,8),np.uint8)
    for y in range(16):
        for x in range(8):
            a,b=abs(x+.5-cx-.5),abs(y+.5-cy)
            if max(a,b,(a+b)*.707)<=r:im[y,x]=2 if (x-cx)+(y-cy)<0 else 4
    sm+=pairs(im)
put('SMOKE',sm)
G=json.load(open('gen/font.json'));CH="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 !/-";f=b''
for c in CH:
    im=np.full((8,8),2,np.uint8)
    for sh,v in((1,0),(0,1)):
        for y in range(7):
            for x in range(5):
                if G[c][y]>>(4-x)&1:
                    for dx in(0,1):
                        yy,xx=y+sh,x+sh+dx
                        if yy<8 and xx<8:im[yy,xx]=v
    f+=t4(im)
im=np.full((8,8),2,np.uint8);im[5:7,2:4]=1;im[7,3:5]=0;im[6,4]=0;f+=t4(im)   # full stop, kept in tile 447
put('FONT',f)
# title: flip-deduped tiles in slots 0..255 and 296..447
img=np.fromfile('gen/title.raw',np.uint8).reshape(24,8,32,8).transpose(0,2,1,3).reshape(768,8,8)
d={};tl=[];mp=[]
for x in img:
    for f_ in range(4):
        y=x[:,::-1] if f_&1 else x;y=y[::-1] if f_&2 else y
        if y.tobytes() in d:mp.append(d[y.tobytes()]|f_<<9);break
    else:
        n=len(tl);s=n if n<256 else n+40;d[x.tobytes()]=s;tl.append(t4(x));mp.append(s)
assert len(tl)<=408,len(tl)
put('TITLE_A',b''.join(tl[:256]));put('TITLE_B',b''.join(tl[256:]));put('TITLE_MAP',b''.join(bytes((m&255,m>>8)) for m in mp))
hdr.append(f'#define TITLE_NA {min(256,len(tl))}\n#define TITLE_NB {max(0,len(tl)-256)}')
# colour-pair/triple -> patch bytes: [ld a,r ; nop|cpl] per bitplane
cb=[bytearray() for _ in range(10)]
for l in open('gen/combos.txt'):
    s,k=map(int,l.split());o=bytearray()
    for p in range(4):
        if k&0x1000:
            c=[(k>>8&15)>>p&1,(k>>4&15)>>p&1,(k&15)>>p&1]
            reg={(0,0):0x7B,(1,0):0x78,(0,1):0x79,(1,1):0x7A}[(c[0]^c[1],c[0]^c[2])]
        else:
            c=[(k>>4&15)>>p&1,(k&15)>>p&1];reg=0x78 if c[0]^c[1] else 0x7B
        o+=bytes((reg,0x2F if c[0] else 0))
    cb[s]+=o
cp=[]
for i in range(NCL):assert len(cb[i])<=2048;cp.append(put(f'COMBO{i}',bytes(cb[i]).ljust(2048,b'\0')))
mus=[]
for i,s in enumerate(SONGS):   # streams hold absolute pointers, so place first, then lay out
    n=len(layout(s,0x8000));assert n<=BK
    if len(blob)%BK+n>BK:blob+=bytes(-len(blob)%BK)
    a=0x8000+len(blob)%BK;mus.append(put(f'SONG{i}',layout(s,a)));assert mus[-1][1]==a
fms=[]
for i,s in enumerate(FMSONGS):
    n=len(layout(s,0x8000));assert n<=BK
    if len(blob)%BK+n>BK:blob+=bytes(-len(blob)%BK)
    a=0x8000+len(blob)%BK;fms.append(put(f'FM{i}',layout(s,a)))
if not LITE: # route map: 3D picture in slots 0..255
    img=np.fromfile('gen/map.raw',np.uint8).reshape(21,8,32,8).transpose(0,2,1,3).reshape(672,8,8);d={};tl=[];mp=[]
    for x in img:
        for f_ in range(4):
            y=x[:,::-1] if f_&1 else x;y=y[::-1] if f_&2 else y
            if y.tobytes() in d:mp.append(d[y.tobytes()]|f_<<9);break
        else:d[x.tobytes()]=len(tl);mp.append(len(tl));tl.append(t4(x))
    assert len(tl)<=256,len(tl);print('map tiles',len(tl))
    put('MAPT',b''.join(tl));put('MAPM',b''.join(bytes((m&255,m>>8)) for m in mp));hdr.append(f'#define MAP_N {len(tl)}')
    mn=list(map(int,open('gen/map.inc').read().strip(',').split(',')))
# clips and sidecar tables
L=[tuple(map(int,l.split())) for l in open('gen/clips.txt')];T2,T3,TR=L[0];clips=L[1:]
ci=0;st=[];blob+=bytes(-len(blob)%BK)
for s in range(NCL):
    m,b,k=map(int,open(f'gen/s{s}.txt').read().split());tab=open(f'gen/s{s}.tab','rb').read() if s<8 else b'';e=[]
    for q in range(3):
        if q and not k:e.append((0,0,0,0,0));continue
        n=m if q==0 else b;off=0 if q==0 else m+(q-1)*b;c=clips[ci];ci+=1;assert c[2]==n
        tp=(B0+len(blob)//BK,0x8000+len(blob)%BK);blob+=tab[off*32:(off+n)*32];e.append((c[0],c[1],tp[0],tp[1],n))
    st.append(e)
blob+=bytes(-len(blob)%BK)
open('gen/data.bin','wb').write(open('gen/video.bin','rb').read()+blob)
# depth lookup: quarter metres below 64 m, whole metres above
dep=[7,8.5,10,11.2,12.5,16,21,27.5,35,46,60,80,110,150]
def dl(m):
    m=max(7,min(149.9,m));i=max(j for j in range(13) if dep[j]<=m);return i<<4|int((1/dep[i]-1/m)/(1/dep[i]-1/dep[i+1])*16)
A=lambda n,v,t='unsigned char':f'const {t} {n}[]={{'+','.join(map(str,v))+'};\n'
TP=[(0,0,0),(3,3,3),(0,1,2),(2,3,3),(2,2,2),(0,3,2),(0,2,2),(0,1,1),(3,0,0),(0,2,3),(3,3,2),(0,2,0),(1,1,1),(3,3,0),(3,1,0),(3,3,2)]
names=[l.strip('{').split('"')[1] for l in open('tools/world.c') if re.match(r'\{"[A-Z ]+"',l)][:NST]
c='#include "data.h"\n'+A('bgpal',[sms(x) for p in P for x in p])+A('sprpal',[sms(x) for x in S])+A('titlepal',[sms(x) for x in TP])
c+=A('depth_lo',[dl(i/4) for i in range(256)])+A('depth_hi',[dl(i) for i in range(152)])
c+='const Clip clips[%d][3]={'%NCL+','.join('{'+','.join('{%d,%d,%d,%d,%d}'%x for x in e)+'}' for e in st)+'};\n'
c+='const char* const stage_name[]={'+','.join('"%s"'%n for n in names)+'};\n'
c+='const unsigned char combo_bank[]={%s};const unsigned int combo_ptr[]={%s};\n'%(','.join(str(x[0]) for x in cp),','.join(str(x[1]) for x in cp))
c+='const unsigned char song_bank[]={%s};const unsigned int song_ptr[]={%s};\n'%(','.join(str(x[0]) for x in mus),','.join(str(x[1]) for x in mus))
c+='const unsigned char fm_bank[]={%s};const unsigned int fm_ptr[]={%s};\n'%(','.join(str(x[0]) for x in fms),','.join(str(x[1]) for x in fms))
c+='const unsigned char hero_bank[]={%s};const unsigned int hero_ptr[]={%s};\n'%(','.join(str(x[0]) for x in HP),','.join(str(x[1]) for x in HP))
c+='const Type types[6]={'+','.join('{%d,%d,%d,{%s},{%s},{%s}}'%(b,p,n,*[','.join(map(str,q)) for q in(w,h,o)]) for b,p,n,w,h,o in TI)+'};\n'
if not LITE:
    MP=[(0,0,0),(3,3,3),(0,1,2),(0,2,3),(3,3,1),(1,2,0),(0,1,0),(3,2,3),(2,2,3),(1,1,3),(3,1,0),(2,3,3),(1,0,2),(3,3,0),(1,0,0),(3,2,0)]
    c+=A('mappal',[sms(x) for x in MP])+A('mapxy',mn)
open('gen/data.c','w').write(c)
h='#ifndef DATA_H\n#define DATA_H\ntypedef struct{unsigned char bank;unsigned int ptr;unsigned char tbank;unsigned int tptr;unsigned int n;}Clip;\ntypedef struct{unsigned char bank;unsigned int ptr;unsigned char n,w[5],h[5],off[5];}Type;\n'+'\n'.join(hdr)
h+='''
extern const unsigned char bgpal[],sprpal[],titlepal[],depth_lo[],depth_hi[],combo_bank[],song_bank[];
extern const unsigned char fm_bank[],hero_bank[],mappal[],mapxy[];extern const unsigned int fm_ptr[],hero_ptr[];extern const Type types[6];
extern const Clip clips[][3];extern const char*const stage_name[];extern const unsigned int combo_ptr[],song_ptr[];
#endif
''';open('gen/data.h','w').write(h)
open('gen/banks.inc','w').write(f'T2_BANK .equ {T2}\nT3_BANK .equ {T3}\nTR_BANK .equ {TR}\n')
print('total banks',B0+len(blob)//BK,'fm bytes',sum(len(layout(s,0x8000)) for s in FMSONGS),'title tiles',len(tl),names)
