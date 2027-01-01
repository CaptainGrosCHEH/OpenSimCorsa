"""Ce que le jeu anime : feux et essuie-glaces. Accord : habillage/COCKPIT.md.  equipement_wrc.py <sortie>   Ecrit equipement.json (lu par contenu/outils/wrc.py) et equipement.pkl"""
from details import *
import json,equipement as EQ
OUT=sys.argv[1]; Z=pickle.load(open('details.pkl','rb')); P=Z['pieces']; r=lambda x:round(float(x),4)
def feux():
    L=[]; b=bvh(*M.join(P['w_feu'],Z['caisse'])); bp=bvh(*P['w_phare'])
    def ar(y,z): h=b.ray_cast(Vector((-4,y,z)),Vector((1,0,0))); return np.array(h[0])
    def verre(t,y,z0,z1,h,size,tex,s):
        A,B_,m,lo,hi=ar(y,z0),ar(y,z1),ar(y,(z0+z1)/2),ar(y-h*.4,(z0+z1)/2),ar(y+h*.4,(z0+z1)/2); n=np.cross(B_-A,hi-lo); n*=-np.sign(n[0]); n/=np.linalg.norm(n); m=m+n*.004
        L.append(dict(type=t,xpos=r(m[0]),ypos=r(-s*m[2]),zpos=r(m[1]),size=size,width=r(np.linalg.norm(B_-A)*1.01),height=h,texture=tex,yaw=r(math.degrees(math.atan2(-s*n[2],-n[0]))),pitch=r(math.degrees(math.asin(n[1])))))
    d=np.array([.94,.26,.22]); d/=np.linalg.norm(d); cote=lambda s:'right' if s>0 else 'left'
    for s in(1,-1):
        for t,z,y,R_,size in(('head1',.700,.642,.041,.20),('head2',.585,.622,.036,.16)):
            p=np.array(bp.ray_cast(Vector((3,y,z)),Vector((-1,0,0)))[0])+d*.004; k=dict(xpos=r(p[0]),ypos=r(-s*p[2]),zpos=r(p[1]),yaw=-s*13.2,pitch=15.1); L.append(dict(type=t,size=size,width=2*R_,height=2*R_,texture='feu-rond.png',**k)); L.append(dict(type='drl',size=.06,width=2*R_+.026,height=2*R_+.026,texture='feu-anneau.png',**k))
            if t=='head1': L.append(dict(type='indicator '+cote(s),size=.10,width=2*R_+.030,height=2*R_+.030,texture='feu-anneau.png',**k))
        for z0,z1 in((.525,.620),(.620,.715)): verre('rear',.680,z0,z1,.030,.05,'feu-ligne.png',s); verre('brake',.680,z0,z1,.078,.11,'feu-diodes.png',s)
        verre('indicator '+cote(s),.685,.745,.800,.050,.10,'feu-barre.png',s); verre('reverse',.680,.475,.510,.045,.06,'feu-barre.png',s)
    # troisieme feu stop : en haut de la lunette ; feu de pluie : au milieu du bouclier
    L.append(dict(type='brake2',xpos=-1.632,ypos=0,zpos=1.125,size=.07,width=.25,height=.022,texture='feu-diodes1.png',yaw=0,pitch=0)); q=P['sangle'][0]; q=q[(abs(q[:,2])<.08)&(q[:,0]<0)]; c=q.mean(0); L.append(dict(type='rain',xpos=r(q[:,0].min()-.002),ypos=0,zpos=r(c[1]),size=.12,width=.130,height=.036,texture='feu-barre.png',yaw=0,pitch=0,mode='steady')); return L
def balais():
    """estimation : 600 mm cote conducteur, 450 cote passager ; au repos couches au pied du pare-brise"""
    PB=G['parebrise'][:2]; b=bvh(*M.join(PB,G['caoutchouc'][:2],Z['caisse'])); sol=lambda x,z:np.array(b.ray_cast(Vector((x,1.6,z)),Vector((0,-1,0)))[0]); L=M.loops(M.clean(*PB,1e-4)[1]); V=M.clean(*PB,1e-4)[0]; bo=V[max(L,key=len)]; bo=bo[bo[:,0]>.80]; bo=bo[np.argsort(bo[:,2])]; bord=lambda z:np.interp(z,bo[:,2],bo[:,0])-.022; J=[]; st=[]
    for k,(zp,r0,r1) in enumerate(((-.50,.055,.655),(.095,.045,.495))):
        Z_=np.linspace(zp+r0,zp+r1,15); pv=sol(bord(zp)+.055,zp); g=np.array([sol(bord(z),z) for z in Z_]); S_=np.linspace(0,1,15)[:,None]; an=-82. if k==0 else -84.; TH=np.radians(an*np.linspace(0,1,15)); nv,H_=EQ.axe(sol,pv,g,S_,TH); pv=pv+nv*.022; base=pv-nv*.022; g=g-base; g=base+g-(g@nv)[:,None]*nv+H_*nv
        mi=g[7]+nv*.014; V,T=M.join(O.tube(list(g),.0028,8),O.tube([p+nv*.0075 for p in g[1:-1]],np.interp(np.linspace(0,1,13),[0,.5,1],[.0035,.0070,.0035]),8),O.tube(O.lisse([pv,pv*.72+mi*.28+nv*.007,mi],8),np.linspace(.0085,.0055,17),10),O.dehors(O.tour([(0,-.018),(.0125,-.018),(.0135,.004),(.010,.011),(0,.012)],pv,nv,20)),O.boite(mi-nv*.006,(.012,.012,.040),.003,2)); st.append((V,T))
        o=K.poser('b',(V-pv,T),mat('b',(.5,)*3),.6); o.data.uv_layers.new(name='uv').data.foreach_set('uv',np.tile((.5,.5),len(o.data.loops))); a=K.Acc(); a.ajoute(o,'BALAI_s_0','noir.png',1); a.ecrit(OUT+'balai-%s.acc'%'gd'[k]); J.append(dict(model='balai-%s.acc'%'gd'[k],xpos=pv[0],ypos=-pv[2],zpos=pv[1],xaxis=nv[0],yaxis=-nv[2],zaxis=nv[1],angle=an))
    o=K.poser('bb',M.join(*st),mat('b',(.5,)*3),.6); o.data.uv_layers.new(name='uv').data.foreach_set('uv',np.tile((.5,.5),len(o.data.loops))); a=K.Acc(); a.ajoute(o,'essuie-glace','noir.png',1); pickle.dump(a.o,open('equipement.pkl','wb')); return J
if __name__=='__main__':
    from PIL import Image; reset(); EQ.images(OUT); Image.new('RGB',(8,8),(20,20,21)).save(OUT+'noir.png'); Image.fromarray(np.clip(np.where((np.mgrid[0:64,0:128][0]<34)[...,None],[165,182,200],[62,66,66]),0,255).astype('uint8')).save(OUT+'retro.png')
    F_=feux(); W_=balais(); json.dump(dict(feux=F_,balais=W_),open(ICI+'/equipement.json','w'),indent=1,default=float); print(len(F_),'feux'); [print({k:v for k,v in q.items() if k in('type','xpos','ypos','zpos','yaw','pitch','width')}) for q in F_ if q['ypos']<=0]
