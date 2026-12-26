# The soundtrack, computed. No samples, no recordings: sines, noise and filters on the film's own clock.
import numpy as np, sys
from scipy.signal import fftconvolve, butter, sosfilt, stft, istft
from scipy.io import wavfile
SR=48000; DUR=62.0; N=int(SR*DUR); T=np.arange(N)/SR; rng=np.random.default_rng(7)
T0,TC,SPAN,R=3.0,44.0,41.0,0.9434
tof=lambda n: TC-SPAN*R**np.asarray(n,float)
nof=np.where(T<=T0,0,np.log(np.maximum(TC-T,1e-6)/SPAN)/np.log(R))
ss=lambda a,b,x: (lambda u:u*u*(3-2*u))(np.clip((x-a)/(b-a),0,1))
dry=np.zeros((N,2)); wet=np.zeros((N,2)); post=np.zeros((N,2)); postwet=np.zeros((N,2))
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo,hi],'band',fs=SR,output='sos'),x,axis=0)
def lp(x,f,o=2): return sosfilt(butter(o,f,'low',fs=SR,output='sos'),x,axis=0)
def hp(x,f,o=2): return sosfilt(butter(o,f,'high',fs=SR,output='sos'),x,axis=0)
def put(bus,t,x,g=1.,pan=0.):
    i=int(t*SR); 
    if i>=N or i<0: return
    x=x[:N-i]; a=(pan+1)*np.pi/4
    bus[i:i+len(x),0]+=x*g*np.cos(a)*1.414; bus[i:i+len(x),1]+=x*g*np.sin(a)*1.414
def env(d,a=.002,dec=6.): t=np.arange(int(d*SR))/SR; return t,np.minimum(1,t/a)*np.exp(-t*dec)
def bell(f,d=3.,br=1.):
    t,e=env(d,.0015,1.7); o=0
    for r,a,k in [(1,1,1),(2.0,.55,1.6),(2.76,.34*br,2.6),(4.07,.22*br,3.6),(5.4,.15*br,5),(8.93,.07*br,8)]: o=o+a*np.sin(2*np.pi*f*r*t+rng.random()*6)*np.exp(-t*k)
    return o*e*.4
def kick(d=.9,f0=95,f1=36,dec=5.5): t,e=env(d,.002,dec); return np.sin(2*np.pi*(f1*t+(f0-f1)/28*(1-np.exp(-28*t))))*e
D=36.708
# --- drone: opens slowly, sours as it goes
def saw(f,ph=0): 
    p=np.cumsum(np.broadcast_to(f,(N,)))/SR+ph; o=0
    for k in range(1,15): o=o+np.sin(2*np.pi*k*p)/k
    return o
for side in (0,1):
    d=0
    for f,g,t_in in [(D,1.0,0),(2*D,.5,0),(3*D,.22,9),(4*D*1.0595,.14,24),(6*D*.944,.13,30),(8*D*1.0595,.08,35)]:
        d=d+g*saw(f*(1+(.0017 if side else -.0017)*(1+f/200)),rng.random())*ss(t_in,t_in+7,T)
    lo=lp(d,170,2); hi=lp(d,1400,2); m=ss(26,43.9,T)
    a=(.035*ss(0,3,T)+.10*ss(8,26,T)+.16*ss(27,43,T))
    dry[:,side]+=(lo*(1-m*.6)+hi*m*.75)*a
# --- 1958: left, then right
put(wet,1.75,bell(8*D*2,2.5),.16,-1); put(wet,2.65,bell(8*D*2*1.4983,2.5),.16,1)
# --- every doubling is an octave: strikes on each beat, Shepard-weighted so it climbs for ever
sc=[0,7,3,10,5,12,8,1]
for n in range(1,75):
    t=float(tof(n)); dt=float(tof(n+1)-tof(n)); g=min(1.,.55+.03*n)*min(1,(dt/.12)**.6)
    put(dry,t,kick(min(1.1,max(.08,dt*1.1)),95+n,36+.25*n,5.5 if dt>.5 else 3.2/dt),.62*g)
    base=4*D*2**(sc[n%8]/12)
    for o in range(5):
        f=base*2**(o+(n/6)%1); w=np.exp(-((np.log2(f/520))/1.25)**2)
        if w>.05 and f<9000: put(wet,t,bell(f,min(3.2,max(.12,dt*2.4))),.20*g*w*(1 if n<30 else .7),(-1)**n*.6*(o%2*.8+.2))
# --- the tick: beats subdivided until rhythm turns into pitch
def ticks(K,n0,n1,g,f0,q,pan):
    imp=np.zeros(N+2); m=np.arange(int(n0*K),int(n1*K)); tm=tof(m/K); iv=np.gradient(tm); x=tm*SR; i=x.astype(int); fr=x-i; ok=(i<N-1)&(tm<TC-.004)
    a=g*np.clip(iv/.03,.02,1)**.55*np.clip((m/K-n0)/3,0,1)*(1+.5*((m%K)==0)); np.add.at(imp,i[ok],(a*(1-fr))[ok]); np.add.at(imp,i[ok]+1,(a*fr)[ok])
    t=np.arange(int(.05*SR))/SR; ir=np.sin(2*np.pi*f0*t)*np.exp(-t*q)+.35*rng.standard_normal(len(t))*np.exp(-t*q*2.5)
    s=fftconvolve(imp[:N],ir)[:N]; b=(pan+1)*np.pi/4; dry[:,0]+=s*np.cos(b); dry[:,1]+=s*np.sin(b); wet[:,0]+=.25*s*np.sin(b); wet[:,1]+=.25*s*np.cos(b)
ticks(4,2,190,.20,2100,190,-.5); ticks(8,6,190,.17,3300,260,.5); ticks(16,13,190,.15,1250,170,-.15); ticks(32,20,190,.13,4700,320,.25)
# --- Risset glissando locked to n(t)
for side in (0,1):
    o=0
    for i in range(9):
        p=(i+nof/7.0+.03*side)%9; f=27.5*2**p; o=o+np.sin(2*np.pi*np.cumsum(np.minimum(f,14000))/SR+i)*np.exp(-((p-4.3)/1.7)**2)
    a=.012*ss(19,28,T)+.055*ss(33,43.8,T); dry[:,side]+=o*a; wet[:,side]+=o*a*.5
# --- choir: many throats, one vowel, a cluster that never resolves
def formant_env(f,F,B,A): 
    e=0
    for a,b,c in zip(F,B,A): e=e+c/(1+((f-a)/(b/2))**2)
    return e
fr=np.fft.rfftfreq(N,1/SR)
def choir(notes,F,seedg):
    out=np.zeros((N,2))
    for f in notes:
        for v in range(4):
            vib=1+.004*np.sin(2*np.pi*(4.6+rng.random())*T+rng.random()*6)+.0025*lp(rng.standard_normal(N),3,1)*60*.02
            gl=2**(ss(36,44,T)*(4+rng.random()*9)/12*ss(33,40,T)); p=np.cumsum(f*(1+rng.normal(0,.004))*vib*gl)/SR+rng.random()
            s=2*(p%1)-1; pn=rng.random()*2-1; a=(pn+1)*np.pi/4; out[:,0]+=s*np.cos(a); out[:,1]+=s*np.sin(a)
    out+=rng.standard_normal((N,2))*.9; S=np.fft.rfft(out,axis=0); e=formant_env(fr,F,[90,110,160,220],[1,.55,.22,.12])*(fr>90); return np.fft.irfft(S*e[:,None],N,axis=0)
ch=choir([4*D,6*D,8*D,8*D*1.0595,12*D*.944,16*D*1.0595],[640,1080,2500,3300],1)
ch/=np.abs(ch).max(); ca=(.10*ss(26.5,30.5,T)+.22*ss(33,41,T)+.12*ss(41,43.9,T))[:,None]; wet+=ch*ca*1.3; dry+=ch*ca*.5
# --- a crowd whispering
for v in range(46):
    t=33.4+rng.random()*10; 
    for s in range(rng.integers(3,8)):
        d=.05+.13*rng.random(); L=int(d*SR); w=np.hanning(L)*rng.standard_normal(L); c=[700,1200,1900,2600,5200][rng.integers(5)]; put(wet,t,bp(w,c*.8,c*1.25)*3,.05*ss(33,39,np.array(t)),rng.random()*2-1); t+=d*(.8+.7*rng.random())
nz=rng.standard_normal((N,2)); dry+=hp(nz,1800)*(.0025*ss(20,34,T)+.075*ss(40.2,44,T)**2)[:,None]
def boom(d=4,f=33,dec=1.1): t,e=env(d,.003,dec); return np.tanh(2.2*np.sin(2*np.pi*(f*t+2.4*(1-np.exp(-18*t))))*np.exp(-t*dec))
def slam(d=1.8): t,e=env(d,.001,3.4); return lp(rng.standard_normal(len(t)),900)*e*1.5
put(dry,float(tof(20)),boom(2.2,41,1.8),.45); put(wet,float(tof(20)),slam(),.28)       # eyes open
put(dry,32.6,boom(3.,36,1.4),.35)
# ================= after the cut =================
t=T-44.02; post+=(np.sin(2*np.pi*6270*T)*.0045*np.exp(-np.maximum(t,0)*1.1)*(t>0))[:,None]
g=ss(46.35,47.0,T)*(T<47.05); post+=bp(nz,350,2400)*(g*.055)[:,None]                    # breath in
put(post,47.05,boom(3.4,31,1.0),.75); put(postwet,47.05,slam(),.55); put(postwet,47.06,bell(8*D*1.0595,4),.12,.3)
def heart(t,g): put(post,t,kick(.35,70,38,13),.60*g); put(post,t+.21,kick(.3,62,34,16),.38*g)
for i,x in enumerate([47.95,48.85,49.72]): heart(x,.8+.1*i)
put(post,50.55,bp(rng.standard_normal(int(.05*SR)),900,3800)*np.exp(-np.arange(int(.05*SR))/SR*90),.16)     # lid
for side,dt in ((0,.997),(1,1.003)):                                                     # ignition
    b=0; e=ss(50.72,50.80,T)*np.exp(-np.maximum(T-50.8,0)*.55)*(T<58.2)
    for f,gx in [(D,1),(D*1.5*.944,.4),(2*D,.8),(2*D*1.0595,.55),(4*D,.35),(3*D,.4)]: b=b+gx*saw(f*dt,rng.random())
    c=ss(50.7,51.0,T)*np.exp(-np.maximum(T-51,0)*.9); b=np.tanh(lp(b,220)*(1-c)*1.0+lp(b,1900)*c*.9); post[:,side]+=b*e*.34; postwet[:,side]+=b*e*.12
put(post,50.72,boom(4.5,29,.75),.75); put(postwet,50.72,slam(2.5),.6)
for x in (51.9,53.1,54.2,55.1,55.85,56.45,56.95,57.35,57.68,57.93,58.1): heart(x,.75)
for side in (0,1):
    o=0; fall=np.maximum(T-53.8,0)
    for i in range(9): p=(i-fall**1.7*.42+.03*side)%9; o=o+np.sin(2*np.pi*np.cumsum(27.5*2**p)/SR+i)*np.exp(-((p-4)/1.8)**2)
    post[:,side]+=o*.085*ss(53.8,57.8,T)*(T<58.2); 
post+=(hp(lp(nz,5200),300)*(.10*ss(54.6,58.2,T)**2.2*(T<58.2))[:,None])
# --- voice: source + time-varying formants (F1..F4), nothing recorded
PH={ # dur, voice, noise, F1,F2,F3, noise band lo,hi
'W':(.09,.75,0,300,640,2250),'EH':(.13,1,0,560,1800,2520),'L':(.075,.8,0,360,1050,2750),'Kc':(.055,0,0,400,1700,2300),'K':(.035,0,.9,450,1500,2350,1200,3000),'AH':(.13,1,0,620,1220,2520),'M':(.17,.55,0,260,1050,2250),
'Tc':(.05,0,0,350,1700,2600),'T':(.045,0,.9,350,1700,2600,3200,7500),'UW':(.12,.95,0,330,1000,2300),'DH':(.05,.5,.12,300,1450,2550,1500,6000),'AX':(.09,.9,0,500,1450,2500),
'S':(.15,0,.75,350,1750,2600,4300,8800),'IH':(.11,1,0,410,1980,2560),'NG':(.10,.55,0,280,2200,2780),'G':(.035,.35,.45,300,2150,2600,1500,2900),'Y':(.075,.85,0,280,2250,3050),'UH':(.08,.95,0,430,1350,2400),
'AE':(.17,1.1,0,640,1700,2450),'R':(.085,.85,0,430,1280,1620),'DX':(.028,.35,.1,350,1750,2600,2500,6000),'IY':(.24,1,0,290,2280,3020),'A1':(.12,1,0,730,1150,2500),'I1':(.11,.95,0,380,2050,2650),'UU':(.28,.95,0,320,900,2250),'_':(.05,0,0,400,1500,2500)}
def say(ph,rate,f0a,f0b,whisper=.10,seed=1):
    r=np.random.default_rng(seed); seg=[]; t=.03
    for p in ph: d=PH[p][0]*rate; seg.append((t,t+d,PH[p])); t+=d
    L=int((t+.15)*SR); tt=np.arange(L)/SR; keyt=[];K=[]
    for a,b,p in seg:
        m=min(.022*rate,(b-a)*.35)
        for q in (a+m,b-m): keyt.append(q); K.append([p[1],p[2],p[3],p[4],p[5]])
    K=np.array(K); I=lambda j:np.interp(tt,keyt,K[:,j],left=0 if j<2 else K[0,j],right=0 if j<2 else K[-1,j])
    f0=np.interp(tt,[0,t*.25,t*.8,t],[f0a,f0a*1.06,f0b*1.03,f0b])*(1+.006*np.sin(2*np.pi*4.7*tt)); p=np.cumsum(f0)/SR; x=p%1
    src=np.where(x<.6,.5*(1-np.cos(np.pi*x/.6)),np.maximum(0,1-(x-.6)/.12)); src=np.diff(src,prepend=0)*18
    nzv=r.standard_normal(L)
    f,tf,V=stft(src*I(0)+nzv*I(0)*whisper*.6,SR,nperseg=1024,noverlap=896); _,_,Nz=stft(nzv*I(1),SR,nperseg=1024,noverlap=896)
    j=np.minimum((tf*SR).astype(int),L-1); F1,F2,F3=(I(k)[j] for k in (2,3,4)); f=f[:,None]
    res=lambda F,B:1/np.sqrt((1-(f/F)**2)**2+(f*B/F**2)**2)
    E=res(F1,75)*res(F2,95)*res(F3,140)*res(3550,220)*res(4600,300); E=E*(1+(f/900))**1.15
    nb=np.zeros_like(E)
    for a,b,pp in seg:
        if len(pp)>6: w=np.clip(np.minimum((tf-a)/.012+1,(b-tf)/.012+1),0,1); nb+=w*(1/(1+(pp[6]/np.maximum(f,1))**8)/(1+(f/pp[7])**8))
    _,y=istft(V*E,SR,nperseg=1024,noverlap=896); _,z=istft(Nz*nb,SR,nperseg=1024,noverlap=896); n=min(len(y),len(z),L); y=y[:n]/np.abs(y).max(); z=z[:n]; return y+z*.34
W1=['W','EH','L','Kc','K','AH','M']; W2=['Tc','T','UW','DH','AX','S','IH','NG','G','Y','UH','L','AE','R','IH','DX','IY']; W3=['A1','I1','S','IY','Y','UU']
def voice(ph,rate,a,b):
    v=say(ph,rate,a,b); lo=say(ph,rate,a/2,b/2); wh=say(ph,rate,a,b,whisper=9.,seed=5); n=min(map(len,(v,lo,wh))); return v[:n],lo[:n],wh[:n]
def place(ph,t,rate,a,b,g,B,Bw):
    v,lo,wh=voice(ph,rate,a,b); wh=wh/np.abs(wh).max()
    put(B,t,v,g); put(B,t,lp(lo,1500),g*.55); put(B,t+.011,wh,g*.22,-.9); put(B,t+.019,wh,g*.22,.9); put(Bw,t,v+wh*.4,g*.35)
place(W3,31.35,1.55,98,80,.20,dry,wet)
place(W1,49.05,1.45,96,82,.42,post,postwet); place(W2,51.45,1.30,98,74,.46,post,postwet)
put(postwet,58.45,bell(8*D*2,2.),.20,-1); put(postwet,59.1,bell(8*D*2*1.4983,2.),.20,1)
if len(sys.argv)>2:
    q=np.concatenate([np.zeros(9000),say(W1,1.45,96,82),np.zeros(12000),say(W2,1.30,98,74),np.zeros(9000)]); wavfile.write(sys.argv[2],SR,(q/np.abs(q).max()*28000).astype(np.int16))
# --- room
def ir(d,dec,seed):
    r=np.random.default_rng(seed); t=np.arange(int(d*SR))/SR; x=r.standard_normal((len(t),2))*np.exp(-t*dec)[:,None]; b=ss(0,.012,t)[:,None]; y=lp(x,5200,1)*b; return hp(y,120,1)/np.sqrt((y**2).sum(0))
I1=ir(4.5,1.5,3); rv=lambda b:np.stack([fftconvolve(b[:,c],I1[:,c])[:N] for c in (0,1)],1)
A=dry+wet*.7+rv(wet)*.85
pump=np.ones(N)
for n in range(12,60): t=float(tof(n)); dt=float(tof(n+1)-tof(n)); i=int(t*SR); L=int(dt*SR); pump[i:i+L]=1-.42*np.exp(-np.arange(min(L,N-i))/SR/(dt*.3))*min(1,dt/.1)
A*=pump[:,None]; A*=(1+.5*ss(40,43.9,T))[:,None]
A[T>=TC-.0015]=0   # the cut takes the reverb with it
Bx=post+postwet*.7+rv(postwet)*.8; k=(T>58.2)&(T<58.42); Bx[k]*=np.linspace(1,0,k.sum())[:,None]**.5
M=A+Bx; M=hp(M,24); M=np.tanh(M*1.25)/1.12; M*=(1-ss(61.3,61.98,T))[:,None]
M/=np.abs(M).max()/.94; wavfile.write(sys.argv[1],SR,(M*32767).astype(np.int16)); print('ok',[round(float(np.sqrt((M[int(a*SR):int((a+2)*SR)]**2).mean())),3) for a in range(0,60,4)])
