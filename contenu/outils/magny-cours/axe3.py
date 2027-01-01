# axe cale sur les vrais bords : au bord interieur des virages quand la piste est plus large que W
import numpy as np
from alt_url import axis
from scipy.ndimage import gaussian_filter1d as g
q,P,H=axis(1.0);F=np.load('E.npy');HW=5.35;N=len(q)
k=g(np.gradient(np.unwrap(np.r_[H,H[:5]+round((H[-1]-H[0])/(2*np.pi))*2*np.pi]))[:N],7,mode='wrap')
t=np.clip(k*90,-1,1);t[(q>4262)|(q<110)]=1;t=g(t,8,mode='wrap')
ex=np.maximum(F.sum(1)-2*HW,0);
# a l'interieur des virages, 1 m au plus au-dela de la bande du jeu (pas de penalite quand on prend le vibreur)
lim=np.where((q>4262)|(q<110),ex/2,np.maximum(ex/2-1.0,0));a=(F[:,0]-F[:,1])/2+t*lim
lent=g(a,18,mode='wrap');a=g(a,5,mode='wrap');v=g(np.clip((np.abs(k)-.006)/.01,0,1),12,mode='wrap');a=a*v+lent*(1-v)
m=(q>4285)|(q<75);a[m]=np.median(a[m]);a=g(a,2,mode='wrap')
M=P+a[:,None]*np.c_[-np.sin(H),np.cos(H)];np.save('axe3.npy',M);np.save('p0.npy',M[0]);print('decalage',a.min(),a.max(),'large p95',np.percentile(F.sum(1),[5,50,95,99]))
