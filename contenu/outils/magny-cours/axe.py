import numpy as np
def load():
    t=open('bords.txt').read().split('\n')
    f=lambda s:np.array([[float(v) for v in p.split()] for p in s.split(',')])
    return f(t[1]),f(t[3])
def resample(P,ds):
    Q=np.vstack([P,P[:1]]);s=np.r_[0,np.cumsum(np.hypot(*np.diff(Q,axis=0).T))]
    n=int(round(s[-1]/ds));u=np.arange(n)*s[-1]/n
    return np.c_[np.interp(u,s,Q[:,0]),np.interp(u,s,Q[:,1])],s[-1]
if __name__=='__main__':
    A,B=load();a,la=resample(A,1);b,lb=resample(B,1)
    from scipy.spatial import cKDTree
    d,i=cKDTree(b).query(a);d2,j=cKDTree(a).query(b)
    print(la,lb,d.min(),np.median(d),d.max(),np.median(d2),d2.max())
    m=(a+b[i])/2
    # smooth
    from scipy.ndimage import gaussian_filter1d as g
    m,l=resample(m,1);m=np.c_[g(m[:,0],4,mode='wrap'),g(m[:,1],4,mode='wrap')];m,l=resample(m,1);print('axe',l)
    np.save('axe0.npy',m)
    area=lambda P:.5*np.sum(P[:,0]*np.roll(P[:,1],-1)-P[:,1]*np.roll(P[:,0],-1));print(area(a),area(b))
