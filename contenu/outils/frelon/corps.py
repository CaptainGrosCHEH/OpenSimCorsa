"""Caisse de la Frelon WRC : part de la compacte de rallye de Speed Dreams (depart.acc, Xavier Bertaux), la met aux cotes
de la fiche (empattement 2,461, longueur 3,948, largeur 1,82) et la lisse. Axes du jeu : x avant, y haut, z droite ; sol a -0,110."""
import sys,os; ICI=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(1,ICI+'/../boxer-rs')
from vue import *
import pickle,lissage as LI,maille as M,outils3d as O,cuisson as K
from scipy.interpolate import PchipInterpolator as PC
_s=open(ICI+'/../boxer-rs/ap_vieux.py').read(); exec(_s[_s.index("def lire(path):"):_s.index("PEINT=(")])
AV,AR,YR,RR,SOL=1.083,-1.378,.215,.325,-.110
_x=PC([-2.10,-2.02,-1.76,-1.36,-.96,.74,1.14,1.54,2.01,2.10],[-2.145,-2.065,-1.778,-1.378,-.978,.683,1.083,1.483,1.883,1.963])
def cotes(V): V=np.asarray(V,float); return np.c_[_x(V[:,0]),V[:,1]+.022,V[:,2]*1.010]
PIECES=[(n,t,cotes(v),f,u) for n,t,v,f,u in lire(ICI+'/depart.acc') if len(f)]
CAISSE=('BODY','HOOD_','FRONT_','FRONTP2','DOORS','EDGEDOOR','TRUNK','RFENDERJUMP','FFENDERJUMP','SIDESKIRTCR','RBUMP','FLFRAME','MATERIAL0','MATERIAL2','SIDEAIRDAMS','FRONTAIRDAM','FWINGUPPER','HOODAIRDAM')
BOUCHE=('WIFLCOVER','RLGT','WIHOODAIRDA')     # anciens feux et ouvertures, refermes : les neufs sont decoupes ensuite
def grouper(noms):
    V,T,U,k=[],[],[],0
    for n,t,v,f,u in PIECES:
        if n.startswith(noms): V.append(v); T.append(np.array(f)+k); U.append(np.array(u).reshape(-1,3,2)); k+=len(v)
    return np.vstack(V),np.vstack(T),np.vstack(U)
def fin(noms,n,**k): return LI.raffiner(*LI.souder(*grouper(noms)),n=n,**k)
if __name__=='__main__':
    G=dict(caisse=fin(CAISSE+BOUCHE[:2],4),caisse_loin=fin(CAISSE+BOUCHE,1,lisse=0))
    for k,n in(('glaces',('WISIDE',)),('parebrise',('WIFRONT_',)),('lunette',('WIREAR',)),('caoutchouc',('RUBBER','SUNSHADE','EMAIL')),('ouies',('WIHOODAIRDA',)),('grille',('WIGRILLE','WIFRONTAIRD')),('plancher',('FLOORPAN',)),('poignees',('HANDLE',)),('prise',('RSCOOP','ROOFSCOOPIN')),('feu_ar',('RLGT',)),('retro',('RVMIRROR',))): G[k]=fin(n,3,lisse=6 if k in('glaces','parebrise','lunette') else 0)
    pickle.dump(G,open('caisse.pkl','wb')); print({k:len(g[1]) for k,g in G.items()})
    V=G['caisse'][0]; print(V.min(0).round(3),V.max(0).round(3))
    reset(); studio(1.0); C=dict(caisse=(.55,.56,.58),feu_ar=(.5,.05,.03))
    for q,g in G.items():
        if q!='caisse_loin': K.poser(q,(g[0],g[1]),mat(q,C.get(q,(.02,.022,.025)),.35 if q=='caisse' else .15,0,1 if q=='caisse' else 0),.6)
    bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,SOL)); bpy.context.object.data.materials.append(mat('sol',(.3,.31,.33),.8))
    for i,(e,t,l) in enumerate((((4.6,1.25,2.9),(.1,.42,0),55),((-4.7,1.5,3.0),(-.1,.45,0),55),((-.1,.5,7.5),(-.1,.5,0),62),((6.5,.8,0),(0,.5,0),75))): shot('v%d.png'%i,B(e),B(t),l,size=(1000,560),spp=12)
