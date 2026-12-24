import numpy as np,cv2
rng=np.random.default_rng(5);n=1024
def noise(f,o=6,s=0):
    r=np.zeros((n,n),np.float32);a=1.;q=0
    for i in range(o):
        m=rng.random((f*2**i+3,f*2**i+3)).astype(np.float32)
        r+=a*cv2.resize(m,(n,n),interpolation=cv2.INTER_CUBIC);q+=a;a*=.55
    r/=q;return (r-r.min())/(r.max()-r.min())
y,x=np.mgrid[0:n,0:n];X=(x-n/2+.5)/(n/2);Y=(y-n/2+.5)/(n/2);r=np.hypot(X,Y);th=np.arctan2(Y,X)
pol=rng.random((1,90)).astype(np.float32);pol=np.hstack([pol,pol[:,:3]])
k=((th+np.pi)/(2*np.pi)*90).astype(np.float32);streak=cv2.remap(np.repeat(pol,4,0),k,np.ones_like(k),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
N1=noise(5);N2=noise(14,6)
rr=r/(0.62+0.42*N1+0.20*(streak-.5)*np.clip(r*1.4,0,1))
f=np.clip(1-rr*0.92,0,1)
f=np.clip(f*1.55+(N2-.5)*0.30*np.clip(f*6,0,1),0,1)
f*=np.clip((0.96-r)/0.14,0,1)          # kenarda kesin sıfır: kare görünmez
N3=noise(24,5);N4=noise(9,6)
col=np.clip(0.25+0.9*(N3-.5)+1.5*np.clip(N4-.62,0,1)*np.clip(1-r*2.0,0,1),0,1)
c=noise(16,4);cr=np.clip(1-np.abs(2*c-1)*9,0,1)*np.clip(1.15-r*2.3,0,1)*np.clip((N4-.35)*3,0,1)
img=(np.clip(np.dstack([cr,col,f]),0,1)*255).astype(np.uint8)
cv2.imwrite('T_YanikIzi.png',img)
print('kenar',img[0,:,2].max(),img[-1,:,2].max(),img[:,0,2].max(),img[:,-1,2].max(),'merkez',img[500:524,500:524,2].mean())
def ren(g,glow):
    op=np.clip((f-(1-g))/0.30,0,1);op=op*op*(3-2*op)*.94
    base=np.dstack([noise(40,3)*50+70,noise(40,3)*60+110,noise(40,3)*40+85])
    dark=(6+42*col)[...,None]*np.array([1,1.02,1.08])
    o=base*(1-op[...,None])+dark*op[...,None]+np.array([10,90,255])*(cr*op*glow)[...,None]
    return cv2.resize(np.clip(o,0,255).astype(np.uint8),(480,480),interpolation=cv2.INTER_AREA)
cv2.imwrite('prev2.jpg',np.hstack([ren(.4,1),ren(.7,1),ren(1,0)]))
