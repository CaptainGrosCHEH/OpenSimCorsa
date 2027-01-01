import sys;sys.path.insert(0,'.')
import numpy as np,os
T=os.environ.get('TAG','')
from strip import sample
from alt_url import axis
from scipy.ndimage import median_filter,gaussian_filter1d
from PIL import Image,ImageDraw
q,P,H=axis(1.0);off=np.arange(-22,22.01,.1);n=np.c_[-np.sin(H),np.cos(H)];Z=len(off)//2
S=sample(P[None]+off[:,None,None]*n[None]).astype(float)
# lisse un peu le long de la piste (3 m), pas en travers
S=np.stack([median_filter(S[...,c],size=(1,3),mode='wrap') for c in range(3)],-1)
N=len(q);E=np.zeros((N,2))
for i in range(N):
    for j,sg in enumerate((1,-1)):
        # reference : bitume entre 1 et 3,5 m de l'axe de ce cote
        k=np.arange(5,36);ref=np.median(S[Z+sg*k,i],axis=0);o=36
        while o<215:
            d=S[Z+sg*o,i]-ref
            if max(abs(d).max(),0)>24: break
            o+=1
        E[i,j]=o*.1
BR=[(1412,1430),(2046,2064),(3003,3021),(3732,3757)]   # ombres des ponts
if T: 
    m=np.load('conv.npy');BR=[tuple(np.interp(b,m[:,0],m[:,1])) for b in BR]
for a,b in BR:
    a,b=int(a),int(b)
    for j in(0,1): E[a:b,j]=np.interp(np.arange(a,b),[a-4,b+4],[np.median(E[a-10:a,j]),np.median(E[b:b+10,j])])
F=np.stack([gaussian_filter1d(median_filter(E[:,j],11,mode='wrap'),2,mode='wrap') for j in(0,1)],1)+.3  # jusqu'au bord exterieur de la ligne
np.save(f'E{T}.npy',F)
for s in range(0,N,40): print(s,'%.1f+%.1f=%.1f'%(F[s,0],F[s,1],F[s].sum()),end='  ' if (s//40)%8!=7 else '\n')
# controle visuel
rows=6;L=750
for t in range(2):
    C=Image.new('RGB',(1500,rows//2*330*1),(0,0,0))
    C=Image.new('RGB',(1500,6*265));d=ImageDraw.Draw(C)
    for r in range(6):
        a=(t*6+r)*375
        if a>=N:break
        seg=S[Z-150:Z+151,a:a+375][::-1].astype(np.uint8);w=seg.shape[1]*4
        C.paste(Image.fromarray(seg).resize((w,255)),(0,r*265))
        for j,sg in((0,1),(1,-1)):
            d.line([((x)*4,r*265+127-sg*F[a+x,j]*8.47) for x in range(seg.shape[1])],fill=(255,0,255))
        for x in range(0,375,50): d.text((x*4,r*265),str(a+x),fill='yellow')
    C.save(f'e{T}{t}.png')
