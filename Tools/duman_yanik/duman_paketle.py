import numpy as np,cv2
F=np.fromfile('puff.raw',np.float32).reshape(64,160,160,2)
S=np.zeros((2048,2048,4),np.uint8)
y,x=np.mgrid[0:256,0:256];r=np.hypot(x-127.5,y-127.5)/128;e=np.clip((0.98-r)/0.18,0,1);e=e*e*(3-2*e)
for i in range(64):
    c=cv2.resize(F[i,...,0],(256,256),interpolation=cv2.INTER_CUBIC);a=cv2.resize(F[i,...,1],(256,256),interpolation=cv2.INTER_CUBIC)
    c=np.clip(c,0,1)*255;a=np.clip(a,0,1)*e*255
    cy,cx=divmod(i,8);S[cy*256:cy*256+256,cx*256:cx*256+256]=np.dstack([c,c,c,a]).astype(np.uint8)
cv2.imwrite('T_Duman_8x8.png',S)
A=S[...,3:]/255.;P=(S[...,:3]*A*0.9+(1-A)*np.array([200,170,140])).astype(np.uint8)
cv2.imwrite('prev.jpg',np.vstack([np.hstack([P[r*256:r*256+256,q*256:q*256+256] for r,q in l]) for l in [((0,0),(1,0),(2,0),(3,0)),((4,0),(5,0),(6,0),(7,7))]]))
print(S[...,3].reshape(8,256,8,256).max(axis=(1,3))[0], S[::256,:,3].max())
