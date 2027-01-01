"""Transforme l'axe releve (axe.txt) en droites et en virages (fit.npz). Le jeu ne connait que des arcs de rayon constant."""
import numpy as np
from scipy.optimize import least_squares
from scipy.ndimage import gaussian_filter1d as g
from scipy.spatial import cKDTree
P=np.loadtxt('axe.txt')
def ech(P,pas):
    s=np.r_[0,np.cumsum(np.hypot(*np.diff(P,axis=0).T))];n=int(s[-1]/pas);t=np.linspace(0,s[-1],n+1);return np.c_[np.interp(t,s,P[:,0]),np.interp(t,s,P[:,1])],s[-1]
m,l=ech(P,1.);m=np.c_[g(m[:,0],1.5,mode='nearest'),g(m[:,1],1.5,mode='nearest')];m,l=ech(m,1.);n=len(m)-1
t=np.gradient(m,axis=0);th=np.unwrap(np.arctan2(t[:,1],t[:,0]));k=g(np.gradient(th),2.5)
L=[];s=0.
while s<l:
    kk=np.abs(k[int(s):int(s)+25]).max() if s<n else .01;d=np.clip(.35/max(kk,1e-5),4.5,30);L.append(d);s+=d
L=np.array(L)*l/sum(L);M=len(L);S=np.r_[0,np.cumsum(L)];sub=4;h=np.repeat(L/sub,sub)
def pts(p):
    kr=np.repeat(p[:M],sub);x,y,a=p[M:];a_=a+np.r_[0,np.cumsum(kr*h)];am=(a_[:-1]+a_[1:])/2;c=np.sinc(kr*h/2/np.pi)
    return x+np.r_[0,np.cumsum(h*c*np.cos(am))],y+np.r_[0,np.cumsum(h*c*np.sin(am))],a_
fine,_=ech(m,.25);T=cKDTree(fine);tf=np.gradient(fine,axis=0);tf/=np.hypot(*tf.T)[:,None]
k0=np.diff(np.interp(S,np.arange(n+1)*l/n,th))/L;w=18/(1+150*np.abs(k0[1:]))
def res(p):
    X,Y,a=pts(p);Q=np.c_[X,Y];_,i=T.query(Q);d=Q-fine[i];return np.r_[-d[:,0]*tf[i,1]+d[:,1]*tf[i,0],np.diff(p[:M])*w*3,(X[0]-m[0,0])*3,(Y[0]-m[0,1])*3]
p=np.r_[k0,m[0],th[0]]
# d'abord par morceaux croissants : l'erreur d'angle s'accumule sur 5,6 km
r=least_squares(res,p,x_scale=np.r_[np.full(M,.002),1,1,.01],max_nfev=60);p=r.x
X,Y,a=pts(p);d,_=T.query(np.c_[X,Y]);print('segments',M,'longueur',l,'ecart max',d.max(),'moyen',d.mean(),'rayon mini',1/np.abs(p[:M]).max())
K=p[:M];i=np.argsort(-np.abs(K))[:12];print([(round(S[j]),round(1/K[j],1)) for j in sorted(i)])
np.savez('fit.npz',k=K,L=L,x0=p[M:])
