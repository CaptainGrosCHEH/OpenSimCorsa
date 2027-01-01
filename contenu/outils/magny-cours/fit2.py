import numpy as np, json
from scipy.optimize import least_squares
from scipy.ndimage import gaussian_filter1d as g
from axe import resample
m,l=resample(np.load('axe3.npy'),1.0)
# depart : milieu de la ligne droite des stands (mesure sur photo : grille vers 712445,6640437)
p0=np.load('p0.npy');i0=np.argmin(np.hypot(*(m-p0).T));m=np.roll(m,-i0,0)
n=len(m);t=np.roll(m,-1,0)-np.roll(m,1,0);th=np.unwrap(np.arctan2(t[:,1],t[:,0]))
ths=np.r_[th[:-1]] ; k=g(np.gradient(np.unwrap(np.r_[th,th[:1]+round((th[-1]-th[0])/(2*np.pi))*2*np.pi]))[:n],4,mode='wrap')
L=[];s=0
while s<l:
    kk=np.abs(k[int(s)%n:int(s)+25]).max() if int(s)<n-1 else .01
    d=np.clip(.4/max(kk,1e-5),5,24);L.append(d);s+=d
L=np.array(L);L*=l/L.sum();M=len(L)
def pts(p,sub=4):
    kk=p[:M];x,y,a=p[M:M+3];sc=p[M+3];P=[(x,y)]
    h=np.repeat(L*sc/sub,sub);kr=np.repeat(kk,sub)
    a_=a+np.r_[0,np.cumsum(kr*h)];am=(a_[:-1]+a_[1:])/2;c=np.sinc(kr*h/2/np.pi)
    X=x+np.r_[0,np.cumsum(h*c*np.cos(am))];Y=y+np.r_[0,np.cumsum(h*c*np.sin(am))]
    return X,Y,a_
sn=np.arange(n+1)*l/n;Mx=np.r_[m[:,0],m[0,0]];My=np.r_[m[:,1],m[0,1]]
from scipy.spatial import cKDTree
fine,_=resample(m,.25);T=cKDTree(fine);tf=np.roll(fine,-4,0)-np.roll(fine,4,0);tf/=np.hypot(*tf.T)[:,None]
turn=round((th[-1]-th[0])/(2*np.pi))*2*np.pi
lam=float(__import__('sys').argv[1]) if len(__import__('sys').argv)>1 else 60
def res(p):
    p=p.copy();p[:M][Z]=0
    X,Y,a=pts(p);P=np.c_[X,Y];_,i=T.query(P);d=P-fine[i]
    e=d[:,0]*-tf[i,1]+d[:,1]*tf[i,0]
    dk=np.diff(np.r_[p[:M],p[0]])
    w=lam/(1+60*np.abs(kini))
    return np.r_[e,dk*w*3,(X[-1]-X[0])*300,(Y[-1]-Y[0])*300,(a[-1]-a[0]-turn)*3000]
S=np.r_[0,np.cumsum(L)];thc=np.r_[th,th[0]+turn]
kini=np.array([(np.interp(S[i+1],sn,thc)-np.interp(S[i],sn,thc))/L[i] for i in range(M)])
Z=(S[:-1]>=S[-1]-170.6)|(S[1:]<=78)
kini[Z]=0
p=np.r_[kini,m[0],th[0],1.0]
for it in range(2):
    r=least_squares(res,p,x_scale=np.r_[np.full(M,.002),1,1,.01,.001],max_nfev=40);p=r.x
p[:M][Z]=0;X,Y,a=pts(p);_,i=T.query(np.c_[X,Y]);d=np.hypot(*(np.c_[X,Y]-fine[i]).T)
print('ligne droite',S[:-1][Z][-12:][0],S[1:][Z][:].tolist()[:4],'ecart',d[:16].max(),d[-40:].max());print('M',M,'long',(L*p[M+3]).sum(),'err max',d.max(),'moy',d.mean(),'ferm',X[-1]-X[0],Y[-1]-Y[0],a[-1]-a[0]-turn,'Rmin',1/np.abs(p[:M]).max())
np.savez('fit2.npz',k=p[:M],L=L*p[M+3],x0=p[M:M+3]);
s=np.r_[0,np.cumsum(L*p[M+3])]
import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
A=np.loadtxt;from axe import load;A,B=load()
f,ax=plt.subplots(1,2,figsize=(22,13));ax[0].plot(*np.vstack([A,A[:1]]).T,'k',lw=.5);ax[0].plot(*np.vstack([B,B[:1]]).T,'k',lw=.5);ax[0].plot(X,Y,'r',lw=1)
for j in range(0,M,5):ax[0].text(X[j*4],Y[j*4],f'{s[j]:.0f}',fontsize=8)
ax[0].set_aspect('equal');ax[1].step(s[:-1],p[:M],where='post');ax[1].plot(sn[:-1],k,lw=.4);plt.tight_layout();plt.savefig('fit2.png',dpi=65)
