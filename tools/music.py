# Tideline GT: original tunes for the SN76489, compiled to per-channel bar streams (60 fps).
# Voices: 0 lead, 1 bass (with a kick-drum pitch drop mixed in), 2 chords, 3 drums.
# Stream bytes: 80-FF chip write (a tone latch is followed by its data byte), 01-7F wait, 00 end of bar.
import re
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def pc(s):
    k=N[s[0]];r=s[1:]
    if r[:1]=='#':k+=1;r=r[1:]
    elif r[:1]=='b':k-=1;r=r[1:]
    return k,r
def note(s):k,r=pc(s);return k+12*int(r)
def per(n):
    p=round(3579545/32/(440*2**((n-57)/12)));assert 1<=p<=1023,('out of range',n,p);return p
LOW=33 # A2, the lowest pitch the chip can play
def chord(c):
    k,q=pc(c);iv={'':(0,4,7),'m':(0,3,7),'7':(0,4,10),'m7':(0,3,7,10),'M7':(0,4,7,11)}[q];return k,[(k+i)%12 for i in iv]
def up(k,lo):
    n=k
    while n<lo:n+=12
    return n
class Ch:
    def __init__(s):s.f=[]
def enc(frames,c):
    """frames: list of (period|None, volume) for a tone voice or (mode|None, volume) for noise"""
    b=bytearray();lp=lv=None;w=0
    def fl():
        nonlocal w
        while w:n=min(w,127);b.append(n);w-=n
    for p,v in frames:
        e=bytearray()
        if v<15 and p is not None and p!=lp:
            e+=bytes((0xE0|p,)) if c==3 else bytes((0x80|c<<5|p&15,p>>4));lp=p
        if v!=lv:e.append(0x90|c<<5|v);lv=v
        if e:fl();b+=e
        w+=1
    fl();b.append(0);return bytes(b)
def lead_bar(txt,step,style):
    out=[];last=None
    for w in txt.split():
        n,l=w.split(':');l=int(l)*step
        if n=='-':
            # a rest catches a quiet echo of the note before it
            for f in range(l):
                on=last is not None and step//2<=f<step*2
                out.append((per(last),10+f//(step)) if on else (None,15))
            continue
        k=note(n);p=per(k)
        for f in range(l):
            if style=='soft':v=[5,3,2][f] if f<3 else 2+min(4,(f-3)//10)
            else:v=[3,1][f] if f<2 else 1+min(4,(f-2)//7)
            q=p
            if f<2 and style=='slide' and last is not None:q=(per(last)+p*(f+1))//(f+2)
            if f>=14:q=p+round([0,.5,1,.5,0,-.5,-1,-.5][(f//2)%8]*max(1,p/130))
            if f>=l-2 and l>4:v=min(15,v+5*(f-l+3))
            out.append((q,v))
        last=k
    return out
def bass_bar(ch,pat,step,drums):
    r=up(ch[0],LOW);out=[];cur=None;age=0
    for i in range(16):
        c=pat[i]
        if c!='-':cur={'x':r,'o':r+12,'5':r+7 if r+7<LOW+19 else r-5,'.':None}[c];age=0
        for f in range(step):
            if drums[i]=='k' and f<4:out.append((per([57,49,42,36][f]),[1,0,0,1][f]))
            elif cur is None:out.append((None,15))
            else:
                v=2+min(5,age//5)
                if f>=step-1 and i<15 and pat[i+1]!='-':v=min(15,v+5)
                out.append((per(cur),v))
            age+=1
    return out
def harm_bar(ch,style,step):
    ns=[up(k,45) for k in ch[1]];ns=sorted(ns);out=[]
    for i in range(16):
        for f in range(step):
            t=i*step+f
            if style=='stab':   # off-beat chords: quick cycling through the chord tones
                on={2:0,3:1,6:0,7:1,10:0,11:1,14:0,15:1}.get(i);
                if on is None:out.append((None,15));continue
                a=on*step+f;v=5+a//2;out.append((per(ns[(t//2)%len(ns)]),v) if v<14 else (None,15))
            elif style=='push': # syncopated 3-3-2 stabs
                s=[0,3,6,8,11,14];st=max(x for x in s if x<=i);a=(i-st)*step+f;v=5+a//2;out.append((per(ns[(t//2)%len(ns)]),v) if v<13 else (None,15))
            elif style=='arp':
                q=(ns+[ns[0]+12])[[0,1,2,3,2,1][i%6]%(len(ns)+1)];out.append((per(q),5+min(7,f)))
            elif style=='pad':
                out.append((per(ns[(t//3)%len(ns)]),7 if t>5 else 10-t//2))
    return out
DR={'k':(6,[4,7,11]),'s':(5,[1,2,3,5,7,8,10,12,14]),'h':(4,[7,10,13]),'H':(4,[6,7,8,9,10,11,12,13]),'g':(5,[9,11,13]),'c':(4,[2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13,14])}
def drum_bar(pat,step,crash=False):
    out=[];m=None;e=[];a=0
    for i in range(16):
        c='c' if crash and i==0 else pat[i]
        if c!='.' and not(a<20 and m==4 and len(e)>20 and c=='h' and i<4):m,e=DR[c];a=0
        for f in range(step):out.append((m,e[a]) if m is not None and a<len(e) else (None,15));a+=1
    return out
BASS={'drive':'x.x-o.x-x.x-o.5-','eight':'x-x-x-x-x-x-o-5-','push':'x--x--x-x--o--5-','easy':'x---..x-5---x-..','run':'xxoxxxoxxxoxx5ox','long':'x-------x---5---'}
DRUM={'four':'k.h.s.h.k.h.s.h.','rock':'k.h.s.hkh.k.s.h.','busy':'k.hhs.hgk.khs.hh','easy':'k...h.h.s...h.h.','fast':'k.h.s.k.h.k.s.hh','break':'k...h...h...h...','none':'................','fill':'k.h.s.h.k.s.ssss','fill2':'k.hhs.sgs.s.ssgs'}
def section(name,chords,lead,harm,bass,drum,fill='fill',style='slide',crash=True):
    ch=chords.split();ld=[x.strip() for x in lead.split('|')] if lead else ['-:16']*len(ch)
    assert len(ld)==len(ch),(name,len(ld),len(ch))
    for i,l in enumerate(ld):
        t=0
        for w in l.split():
            n,k=w.split(':')
            if n!='-' and t%8==0 and int(k)>1 and pc(n)[0] not in chord(ch[i])[1]:print('check: non-chord tone on a strong beat',name,i+1,n,ch[i])
            t+=int(k)
        assert t==16,(name,i+1,t)
    return [(ch[i],ld[i],harm,BASS[bass],DRUM[fill if fill and i==len(ch)-1 else drum],style,crash and i==0) for i in range(len(ch))]
def build(step,secs,loop):
    """loop: index of the bar to return to, or None for a one-shot"""
    bars=[b for s in secs for b in s];pool=[{} for _ in range(4)];order=[[] for _ in range(4)]
    for c,l,h,b,d,st,cr in bars:
        ch=chord(c);fr=[lead_bar(l,step,st),bass_bar(ch,b,step,d),harm_bar(ch,h,step),drum_bar(d,step,cr)]
        for i in range(4):
            assert len(fr[i])==16*step;e=enc(fr[i],i);order[i].append(pool[i].setdefault(e,len(pool[i])))
    return dict(pool=[list(p) for p in pool],order=order,loop=loop,frames=len(bars)*16*step,bars=len(bars),src=bars,step=step)
# ---------------- YM2413 version of the same scores.  Stream bytes: reg|80,data = chip write, 01-7F wait, 00 end of bar.
# Voices: 0 lead (two detuned channels), 1 bass, 2 three-note chords, 3 rhythm.
def fnum(n):
    f=440*2**((n-57)/12)
    for b in range(8):
        k=round(f*2**(19-b)/49716)
        if k<512:return k,b
def key(ch,n,on,det=0):
    k,b=fnum(n);k=min(511,k+det);return [(0x10+ch,k&255),(0x20+ch,(0x10 if on else 0)|b<<1|k>>8)]
def fmenc(ev,frames):
    """ev: {frame: [(reg,val)]}"""
    b=bytearray();t=0
    for f in sorted(ev):
        w=f-t
        while w:n=min(w,127);b.append(n);w-=n
        t=f
        for r,v in ev[f]:b+=bytes((0x80|r,v))
    w=frames-t
    while w:n=min(w,127);b.append(n);w-=n
    b.append(0);return bytes(b)
def fm_lead(txt,step,p):
    ev={};t=0;ev[0]=[(0x30,p[0]<<4|p[1]),(0x31,p[2]<<4|p[3])];frames=16*step
    for w in txt.split():
        n,l=w.split(':');l=int(l)*step
        if n!='-':
            k=note(n);ev.setdefault(t,[]).extend(key(0,k,0)[1:]+key(1,k,0)[1:]+key(0,k,1)+key(1,k,1,1));off=t+max(2,l-max(2,l//8))
            ev.setdefault(off,[]).extend(key(0,k,0)[1:]+key(1,k,0)[1:])
        t+=l
    return fmenc(ev,frames)
def fm_bass(ch,pat,step,p):
    r=up(ch[0],21);ev={0:[(0x32,p[0]<<4|p[1])]};last=None      # a full octave or more below what the PSG can reach
    for i,c in enumerate(pat):
        if c=='-':continue
        if last is not None:ev.setdefault(i*step,[]).extend(key(2,last,0)[1:])
        if c=='.':last=None;continue
        last={'x':r,'o':r+12,'5':r+7}[c];ev.setdefault(i*step,[]).extend(key(2,last,1))
    if last is not None:ev.setdefault(16*step-1,[]).extend(key(2,last,0)[1:])
    return fmenc(ev,16*step)
def fm_chord(ch,style,step,p):
    ns=sorted(up(k,45) for k in ch[1]);ns=(ns[1:] if len(ns)>3 else ns)
    pat={'stab':{2:2,6:2,10:2,14:2},'push':{0:3,3:3,6:2,8:3,11:3,14:2},'arp':None,'pad':{0:16}}[style]
    ev={0:[(0x33+i,p[0]<<4|p[1]) for i in range(3)]}
    if pat is None:
        for i in range(16):
            c=[0,1,2,1][i%4];ev.setdefault(i*step,[]).extend(key(3+c,ns[c]+(12 if i%8==6 else 0),0)[1:]+key(3+c,ns[c]+(12 if i%8==6 else 0),1))
        ev.setdefault(16*step-1,[]).extend(key(3,ns[0],0)[1:]+key(4,ns[1],0)[1:]+key(5,ns[2],0)[1:])
    else:
        for i,l in pat.items():
            for c in range(3):
                ev.setdefault(i*step,[]).extend(key(3+c,ns[c],1));ev.setdefault((i+l)*step-2,[]).extend(key(3+c,ns[c],0)[1:])
    return fmenc(ev,16*step)
def fm_drum(pat,step,crash):
    B={'k':0x10,'s':0x08,'h':0x01,'H':0x01,'g':0x08};ev={0:[(0x36,1),(0x37,0x42),(0x38,0x32)]}
    for i,c in enumerate(pat):
        b=B.get(c,0)|(2 if crash and i==0 else 0)
        if b:
            e=ev.setdefault(i*step,[])
            if c=='g':e.append((0x37,0x47))
            elif c=='s':e.append((0x37,0x42))
            e.extend([(0x0E,0x20),(0x0E,0x20|b)])
    return fmenc(ev,16*step)
def build_fm(s,lead,bass,chd):
    pool=[{} for _ in range(4)];order=[[] for _ in range(4)];step=s['step']
    for c,l,h,b,d,st,cr in s['src']:
        ch=chord(c);e=[fm_lead(l,step,lead),fm_bass(ch,b,step,bass),fm_chord(ch,h,step,chd),fm_drum(d,step,cr)]
        for i in range(4):order[i].append(pool[i].setdefault(e[i],len(pool[i])))
    return dict(pool=[list(p) for p in pool],order=order,loop=s['loop'],frames=s['frames'],bars=s['bars'])
def layout(s,base):
    """header: 4 x (order pointer, loop pointer); order lists end with 0000 (loop) or FFFF (stop)"""
    pos=base+16;blob=bytearray();ptr=[]
    for p in s['pool']:
        q=[]
        for e in p:q.append(pos);blob+=e;pos+=len(e)
        ptr.append(q)
    head=bytearray()
    for c in range(4):
        head+=pos.to_bytes(2,'little')+((pos+2*(s['loop'] or 0)).to_bytes(2,'little'))
        for x in s['order'][c]:blob+=ptr[c][x].to_bytes(2,'little')
        blob+=b'\0\0' if s['loop'] is not None else b'\xff\xff';pos+=2*len(s['order'][c])+2
    return bytes(head+blob)
# ------------------------------------------------------------------ Salt Spray, G major
A1='D5:3 G5:3 B5:4 A5:2 G5:4|A5:3 F#5:3 D5:6 -:2 D5:2|E5:3 G5:3 B5:4 D6:2 B5:4|G5:6 E5:2 C5:4 -:4|D5:3 G5:3 B5:4 C6:2 B5:4|A5:3 D6:3 A5:4 F#5:2 A5:4|G5:3 E5:3 G5:2 C6:4 B5:2 A5:2|A5:8 F#5:4 -:4'
B1='B5:4 G5:2 E5:4 G5:2 B5:4|F#5:6 D5:2 F#5:4 -:4|G5:2 E5:2 G5:2 C6:6 B5:2 G5:2|B5:6 D6:2 B5:4 G5:4|C6:4 A5:2 E5:4 A5:2 C6:4|B5:4 F#5:2 D5:4 F#5:2 B5:4|C6:2 B5:2 G5:2 E5:2 G5:4 C6:4|D6:8 A5:4 F#5:4'
C1='-:2 E5:2 G5:2 C6:2 -:2 G5:2 E5:4|-:2 F#5:2 A5:2 D6:2 -:2 A5:2 F#5:4|-:2 D5:2 F#5:2 B5:2 -:2 F#5:2 D5:4|B5:2 G5:2 E5:2 G5:2 B5:8|C6:3 C6:3 B5:2 G5:4 E5:4|D6:3 D6:3 A5:2 F#5:4 A5:4|B5:4 D6:4 G5:8|-:4 D5:2 G5:2 A5:2 B5:2 D6:4'
cA,cB,cC='G D Em C G D C D','Em Bm C G Am Bm C D','C D Bm Em C D G G'
S1=build(7,[section('S1 intro','G D C D',None,'stab','drive','four'),section('S1 A',cA,A1,'stab','drive','four'),section('S1 B',cB,B1,'push','eight','rock'),section('S1 A2',cA,A1,'stab','drive','busy'),section('S1 C',cC,C1,'arp','push','rock','fill2')],4)
# ------------------------------------------------------------------ Lanterns Out, E minor
A2='E5:2 -:1 E5:1 G5:4 B5:4 A5:2 G5:2|G5:4 E5:4 C5:6 -:2|F#5:2 -:1 F#5:1 A5:4 D6:4 C6:2 A5:2|B5:6 A5:2 F#5:6 -:2|E5:2 -:1 E5:1 G5:4 B5:4 D6:2 B5:2|C6:4 B5:2 G5:2 E5:6 -:2|A5:4 C6:4 E6:4 C6:4|B5:4 D#5:4 F#5:4 B5:4'
B2='G5:6 E5:2 C6:8|A5:6 F#5:2 D6:8|B5:4 G5:4 E5:4 G5:4|D6:6 B5:2 G5:8|E6:6 C6:2 G5:4 C6:4|D6:6 A5:2 F#5:4 A5:4|B5:2 F#5:2 D#5:2 F#5:2 B5:4 D#6:4|B5:8 -:8'
C2='C5:4 E5:2 G5:2 A5:4 G5:2 E5:2|B4:4 E5:2 F#5:2 G5:4 -:4|C5:2 E5:2 A5:2 B5:2 C6:4 A5:4|G5:4 B5:4 E5:8|C6:2 G5:2 E5:2 G5:2 C6:2 G5:2 E5:4|A5:2 E5:2 C5:2 E5:2 A5:2 C6:2 A5:4|F#5:2 D#5:2 B4:2 D#5:2 F#5:2 B5:6|D#6:4 B5:4 F#5:4 A5:4'
cA,cB,cC='Em C D Bm Em C Am B','C D Em G C D B B','Am Em Am Em C Am B B'
S2=build(7,[section('S2 intro','Em Em C D',None,'arp','push','easy'),section('S2 A',cA,A2,'arp','push','rock'),section('S2 B',cB,B2,'stab','eight','four'),section('S2 A2',cA,A2,'push','drive','busy'),section('S2 C',cC,C2,'arp','long','easy','fill2')],4)
# ------------------------------------------------------------------ Sunday Harbor, C major
A3='E5:6 G5:2 B5:4 G5:4|A5:6 E5:2 C5:4 -:4|F5:4 A5:4 C6:6 A5:2|B5:4 G5:4 D5:4 -:4|G5:6 B5:2 E5:8|A5:2 C6:2 A5:2 G5:2 E5:4 -:4|D5:4 F5:4 A5:4 C6:4|B5:8 G5:4 -:4'
B3='A5:3 C6:3 A5:2 F5:4 A5:4|B5:3 D6:3 B5:2 G5:8|G5:3 B5:3 G5:2 E5:4 G5:4|C6:4 B5:2 A5:2 E5:8|F5:2 A5:2 C6:4 A5:4 C6:4|D6:4 B5:4 G5:4 F5:4|E5:6 G5:2 C6:8|-:4 G5:4 E5:4 G5:4'
C3='A5:2 -:2 C6:2 -:2 E6:4 C6:4|A5:2 -:2 C6:2 -:2 A5:4 F5:4|G5:2 -:2 C6:2 -:2 E6:4 C6:4|D6:4 B5:4 G5:8|F5:4 A5:4 D5:8|G5:4 B5:4 E5:8|A5:4 C6:4 F5:4 A5:4|G5:4 B5:4 D6:8'
cA,cB,cC='CM7 Am7 FM7 G Em7 Am7 Dm7 G','F G Em Am F G C C','Am F C G Dm Em F G'
S3=build(8,[section('S3 intro','CM7 Am7 Dm7 G',None,'stab','easy','easy'),section('S3 A',cA,A3,'stab','easy','easy',style='soft'),section('S3 B',cB,B3,'push','eight','four',style='soft'),section('S3 A2',cA,A3,'arp','easy','rock',style='soft'),section('S3 C',cC,C3,'stab','push','rock','fill2',style='soft')],4)
# ------------------------------------------------------------------ Redline Mirage, D minor
A4='D5:2 A5:2 F5:2 A5:2 D6:4 C6:2 A5:2|Bb5:4 F5:2 D5:6 -:4|C5:2 G5:2 E5:2 G5:2 C6:4 Bb5:2 G5:2|A5:4 E5:2 C5:6 -:4|D5:2 A5:2 F5:2 A5:2 D6:4 F6:2 D6:2|D6:4 Bb5:2 F5:6 -:4|G5:2 Bb5:2 D6:4 Bb5:2 G5:2 D5:4|E5:2 A5:2 C#6:4 E6:4 A5:4'
B4='A5:6 C6:2 F6:4 C6:4|G5:6 C6:2 E6:4 C6:4|Bb5:6 D6:2 G5:8|A5:6 F5:2 D5:8|D6:6 Bb5:2 F5:4 Bb5:4|C6:6 A5:2 F5:8|Bb5:4 A5:4 G5:4 D6:4|C#6:4 E6:4 A5:8'
C4='D5:1 -:1 D5:1 -:1 F5:2 D5:2 A5:2 -:2 F5:2 D5:2|D5:1 -:1 D5:1 -:1 F5:2 D5:2 D6:4 A5:4|D5:1 -:1 D5:1 -:1 F5:2 D5:2 Bb5:2 -:2 F5:2 D5:2|F5:2 Bb5:2 D6:4 Bb5:8|G5:1 -:1 G5:1 -:1 Bb5:2 G5:2 D6:2 -:2 Bb5:2 G5:2|D6:2 Bb5:2 G5:2 Bb5:2 D6:8|C#5:2 E5:2 A5:2 C#6:2 E6:4 C#6:4|A5:8 E5:4 A5:4'
cA,cB,cC='Dm Bb C Am Dm Bb Gm A','F C Gm Dm Bb F Gm A','Dm Dm Bb Bb Gm Gm A A'
S4=build(6,[section('S4 intro','Dm Dm Bb A',None,'push','run','four'),section('S4 A',cA,A4,'push','run','fast'),section('S4 B',cB,B4,'arp','drive','rock'),section('S4 A2',cA,A4,'stab','run','busy'),section('S4 C',cC,C4,'push','eight','fast','fill2')],4)
# ------------------------------------------------------------------ title and finish
T0='B5:6 A5:2 G5:4 D5:4|G5:6 E5:2 B5:8|C6:6 B5:2 G5:4 E5:4|A5:8 F#5:4 -:4|B5:6 D6:2 G5:4 B5:4|G5:4 B5:4 E5:8|E5:4 G5:4 C6:4 B5:2 G5:2|A5:12 -:4'
ST=build(8,[section('title 1','G Em C D G Em C D',None,'pad','long','none',None,crash=False)[:4],section('title 2','G Em C D G Em C D',T0,'pad','long','break',None,'soft'),section('title 3','G Em C D G Em C D',T0,'arp','easy','easy',style='soft')],4)
SF=build(7,[section('finish','G C D G','G5:2 B5:2 D6:4 B5:2 D6:6|E6:4 C6:4 G5:4 C6:4|D6:4 A5:2 D6:2 F#5:4 A5:4|G5:16','push','eight','four','fill')],None)
SONGS=[ST,S1,S2,SF,S3,S4]
# (patch,attenuation) pairs. patches: 3 piano 4 flute 7 trumpet 8 organ 10 synth 12 vibes 13 synth bass 14 acoustic bass 15 guitar
FMSONGS=[build_fm(ST,(4,1,12,5),(14,1),(1,6)),build_fm(S1,(7,1,10,4),(13,0),(3,3)),build_fm(S2,(12,0,6,4),(13,0),(8,6)),build_fm(SF,(7,0,10,3),(13,0),(3,3)),build_fm(S3,(4,0,12,3),(14,0),(3,3)),build_fm(S4,(15,1,10,4),(13,0),(10,6))]
if __name__=='__main__':
    for n,s in zip(('title','salt','lanterns','finish','harbor','redline'),SONGS):print(n,s['bars'],'bars %.0f s'%(s['frames']/59.92),len(layout(s,0x8000)),'bytes')
