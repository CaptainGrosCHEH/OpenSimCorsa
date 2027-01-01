from vue import *
import sys,pickle,lissage as LI,maille as M,outils3d as O,cuisson as K
src=open('ap_vieux.py').read(); a=src.index("def lire(path):"); exec(src[a:src.index("PEINT=(")])
P=lire('src/sc-boxer-rs.acc'); SAUT=('HABIT','DASH','INT','REARWING','REARFLAP','WINGENDS','FINS','FLCASE','EXHAUST_s','EXHAUSTREAR','REARLIGHTIN')
def grouper(noms,non=()):
    V,T,U,k=[],[],[],0
    for n,t,v,f,u in P:
        if n.startswith(noms) and not n.startswith(SAUT) and not(non and n.startswith(non)): V.append(v); T.append(np.array(f)+k); U.append(np.array(u).reshape(-1,3,2)); k+=len(v)
    return np.vstack(V),np.vstack(T),np.vstack(U)
VERRE=('WI','RUBBER','SUNSHADE'); G={}
def fin(noms,n,**k): return LI.raffiner(*LI.souder(*grouper(noms)),n=n,**k)
if __name__=='__main__':
    tous=tuple(n for n,*_ in P if not n.startswith(VERRE)); lou=1 if '-l' in sys.argv else 4
    G['caisse']=fin(tous,4); G['caisse_loin']=fin(tous,2,lisse=6)
    for k,n in(('verre',('WIMAIN',)),('caoutchouc',('RUBBER','SUNSHADE')),('phare',('WIFRONTLIGH',)),('feu',('WIREARLIGHT',)),('maille',('WIMESH',)),('bouchon',('WIO1',))): G[k]=fin(n,4 if k!='maille' else 1,lisse=8 if k in('verre','phare','feu') else 0)
    pickle.dump(G,open('caisse.pkl','wb')); print({k:len(g[1]) for k,g in G.items()})
    reset(); studio(1.0); m=mat('p',(.10,.28,.02),.35,0,1); k=mat('k',(.015,.016,.018),.05)
    for q,g in G.items():
        if q!='caisse_loin': o=K.poser(q,(g[0],g[1]),m if q=='caisse' else k,.6)
    shot('a1.png',B((5.0,1.0,-2.7)),B((.3,.42,0)),lens=50,size=(1100,640)); shot('a2.png',B((-4.9,1.5,-3.0)),B((-.3,.45,0)),lens=50,size=(1100,640))
