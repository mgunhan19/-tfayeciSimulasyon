# Oyun seslerini gercek kayitlardan hazirlar. Kaynak: ESC-50 (https://github.com/karolpiczak/ESC-50), yalniz CC0 ve CC BY klipler.
import numpy as np, sys, os, json
from scipy.io import wavfile
from scipy import signal
SRC,OUT=sys.argv[1],sys.argv[2]; SR=44100; rng=np.random.default_rng(4); USED={}; CUR=None
def clip(n):
    f=[x for x in os.listdir(SRC) if x.startswith(n+'-')][0]; USED.setdefault(CUR,[]).append(n)
    x=wavfile.read(os.path.join(SRC,f))[1].astype(float)/32768
    e=np.abs(x)>1e-4; i=np.where(e)[0]; return x[i[0]:i[-1]+1]
def bp(x,lo=None,hi=None,o=3):
    if lo: x=signal.sosfilt(signal.butter(o,lo,'hp',fs=SR,output='sos'),x)
    if hi: x=signal.sosfilt(signal.butter(o,hi,'lp',fs=SR,output='sos'),x)
    return x
def rms(x,db=-20): return x*10**(db/20)/np.sqrt(np.mean(x**2)+1e-12)
def pitch(x,k): return signal.resample(x,int(len(x)/k))
def lim(x,th=.5):  # yumusak tepe sinirlama: cam gibi sivri vuruslari kirar
    a=np.abs(x); y=np.where(a>th,th+(1-th)*np.tanh((a-th)/(1-th)),a); return np.sign(x)*y
def comp(x,win=.02,p=.45):
    e=np.sqrt(signal.fftconvolve(x**2,np.ones(int(SR*win))/(SR*win),'same').clip(1e-9)); m=np.median(e); g=(np.maximum(e,m)/m)**(-p); return x*g
def loop(cs,fade=.9):
    n=int(fade*SR); w=np.sin(np.linspace(0,np.pi/2,n)); y=cs[0].copy()
    for c in cs[1:]: y=np.concatenate([y[:-n],y[-n:]*w[::-1]+c[:n]*w,c[n:]])
    return np.concatenate([y[-n:]*w[::-1]+y[:n]*w,y[n:-n]])
def fade(x,i=.005,o=.05):
    x=x.copy(); a,b=int(i*SR),int(o*SR); x[:a]*=np.linspace(0,1,a); x[-b:]*=np.linspace(1,0,b)**1.5; return x
def pad(x,n): return np.resize(x,n)
def evt(x,th=.12,lead=.03,tail=.35,maxs=1.6):
    e=np.sqrt(signal.fftconvolve(x**2,np.ones(882)/882,'same').clip(0)); i=np.where(e>e.max()*th)[0]; a=max(0,i[0]-int(lead*SR)); g=np.where(np.diff(i)>int(.25*SR))[0]; b=i[g[0]] if len(g) else i[-1]
    return x[a:min(len(x),b+int(tail*SR),a+int(maxs*SR))]
def save(n,x,pk=.85):
    x=x/np.abs(x).max()*pk; wavfile.write(f'{OUT}/{n}.wav',SR,(x*32767).astype(np.int16))
def S(n):
    global CUR; CUR=n
# ---- yangin
S('Fire_Rumble'); r=loop([rms(bp(comp(clip(c)),45,1500),-20) for c in ('4-164661-A','5-213802-A','1-46272-A','4-181563-A')]); save('Fire_Rumble',lim(r*3)/3,.5)
S('Fire_Crackle'); c=loop([rms(lim(comp(bp(clip(k),120,6200),.004,.35)*2.2),-22) for k in ('1-17150-A','2-30322-B','1-17565-A','2-61311-A','5-189212-A')]); c/=c.std(); save('Fire_Crackle',lim(c/9)*9,.85)
S('Fire_Loop'); a=loop([rms(bp(clip(k),50,5000),-20) for k in ('1-46272-A','5-189212-A','4-164661-A')]); save('Fire_Loop',lim(a*2))
S('Fire_Pop'); x=bp(clip('3-147965-A'),90,3200); i=np.argmax(np.abs(x)); i=min(max(i,2000),len(x)-30000); y=x[i-900:i+26000]; save('Fire_Pop',fade(y*np.exp(-np.arange(len(y))/SR*5),.004,.2),.6)
S('Fire_Whoosh'); x=rms(bp(clip('4-164661-A'),50,2600),-14)[:int(1.8*SR)]; t=np.linspace(0,1,len(x)); save('Fire_Whoosh',lim(x*np.sin(np.pi*t**.55)**1.6*2),.8)
S('Fire_Sizzle'); x=loop([rms(bp(clip(k),1500,9500),-20) for k in ('3-157615-A','2-73027-A')]); save('Fire_Sizzle',x[:5*SR]*(1+.25*np.interp(np.arange(5*SR),np.linspace(0,5*SR,40),rng.standard_normal(40))),.6)
S('Fire_Extinguished'); x=bp(clip('3-157615-A'),900,8500)[:int(2.4*SR)]; t=np.arange(len(x))/SR; save('Fire_Extinguished',fade(x*np.minimum(1,t/.05)*np.exp(-t*1.7),.01,.4),.6)
# ---- su
S('Hose_Water_Spray'); x=loop([rms(bp(comp(clip(k)),180,8000),-18) for k in ('5-202898-A','1-54958-A','2-117625-A')]); save('Hose_Water_Spray',lim(x*2.2),.75)
# ---- hayvanlar
S('Animal_Deer'); x=evt(bp(clip('1-32318-A'),120,3000)); save('Animal_Deer',fade(pitch(x,.82),.01,.15),.8)
S('Animal_Fox'); x=evt(bp(clip('1-97392-A'),250,6000)); save('Animal_Fox',fade(pitch(x,1.38),.01,.12),.7)
S('Animal_Bird'); x=evt(bp(clip('4-159609-A'),700,10000),maxs=2.2); save('Animal_Bird',fade(x,.01,.2),.6)
S('Cat_Meow'); x=evt(bp(clip('5-256452-A'),200,9000),maxs=2.0); save('Cat_Meow',fade(x,.01,.2),.8)
S('Animal_Panic'); x=evt(bp(clip('1-32318-A'),120,3000)); save('Animal_Panic',fade(pitch(x,.9),.01,.15),.8)
# ---- insan, bina, arac
S('Civilian_Cough'); save('Civilian_Cough',fade(bp(clip('2-87795-A'),100,7000)[:int(2.6*SR)],.01,.3),.8)
S('Glass_Break'); save('Glass_Break',fade(clip('3-203371-A')[:int(2*SR)],.002,.3),.8)
S('Structure_Creak'); save('Structure_Creak',fade(pitch(clip('1-51805-A')[:int(3*SR)],.72),.02,.4),.7)
S('Truck_Engine'); save('Truck_Engine',lim(loop([rms(bp(clip(k),40,2600),-18) for k in ('5-209992-A','5-209992-B')])*2),.8)
# ---- ortam
W=lambda ks,lo,hi:loop([rms(bp(clip(k),lo,hi),-26) for k in ks])
def mix(*p):
    n=max(len(a) for a,_ in p); y=sum(np.resize(a,n)*g for a,g in p); f=int(.05*SR); y=y.copy(); y[:f]*=np.linspace(0,1,f); y[-f:]*=np.linspace(1,0,f); return y
S('Amb_Orman'); save('Amb_Orman',mix((W(('3-117504-A','3-117504-B','5-179496-A','1-51036-A'),60,1800),1),(loop([rms(bp(clip(k),1200,11000),-32) for k in ('5-242490-A','5-243459-A','5-242491-A','5-243459-B')]),.8),(rms(bp(clip('3-134802-A'),2500,9000),-38),.6)),.6)
S('Amb_Gece'); save('Amb_Gece',mix((W(('5-217186-B','5-217186-C','1-51035-A'),50,900),1),(loop([rms(bp(clip(k),2200,8500),-34) for k in ('4-163697-A','3-134802-A','4-163697-A')]),.7)),.5)
S('Amb_Yol'); save('Amb_Yol',mix((W(('5-217186-C','1-51035-A','2-104952-B'),50,900),1),(loop([rms(bp(clip(k),45,420),-28) for k in ('2-106015-A','2-106015-B','4-186936-A')]),.7)),.5)
S('Amb_Fabrika'); save('Amb_Fabrika',mix((loop([rms(bp(clip(k),40,500),-24) for k in ('5-243773-B','5-232272-A','5-243773-B')]),1),(W(('5-217186-B','2-104952-A'),60,700),.6)),.5)
S('Helikopter'); save('Helikopter',lim(loop([rms(bp(clip(k),40,4000),-18) for k in ('3-150979-B','3-150979-C')])*2),.8)
json.dump(USED,open(OUT+'/kaynak.json','w'))
