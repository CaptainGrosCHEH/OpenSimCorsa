"""Exterieur : pieces noires, carbone et metal dans une image commune, feux, vitres, glaces, version allegee. Ecrit exterieur.pkl et feux.npz.  exterieur.py <sortie>"""
from peinture import *
from matieres import sobel,sauve
OUT=sys.argv[1]
COL=dict(carbone=(.030,.031,.034),noir_piece=(.014,.014,.016),maille=(.012,.012,.014),inox=(.34,.32,.30),chrome=(.46,.47,.50),lentille=(.32,.38,.48),led=(1.,1.,1.),bavette=(.012,.012,.013),sangle=(.46,.012,.010),joint=(.011,.011,.012),fond=(.010,.010,.011),prise=(.030,.031,.034))
BRI=dict(carbone=.80,noir_piece=.30,maille=.15,inox=.74,chrome=.95,lentille=1.,led=.5,bavette=.10,sangle=.12,joint=.12,fond=.05,prise=.80)
def feux():
    """blocs arriere : trois lames de diodes, clignotant en bout, recul vers le milieu"""
    H,L=256,1024; y,x=np.mgrid[0:H,0:L].astype('f4'); v=1-y/H; im=np.zeros((H,L,3),'f4'); im[...,0]=70; im[...,1]=5; im[...,2]=5; im+=(8*np.sin(x/3.2)*np.sin(y/3.2))[...,None]*[1,.1,.1]
    for c in(.27,.50,.73): g=np.exp(-((v-c)/.055)**4); h=np.exp(-((v-c)/.14)**2); seg=.80+.20*np.cos(x/L*2*math.pi*46); im+=h[...,None]*np.array([70,4,3]); im=im*(1-g[...,None])+g[...,None]*(np.array([255,46,34])*seg[...,None])
    for a,b,c0,c1 in((.80,2.,(60,22,4),(255,136,20)),(-1.,.13,(60,62,66),(225,228,232))):
        k=np.clip((x/L-a)/.012,0,1)*np.clip((b-x/L)/.012,0,1); a_=np.exp(-((v-.5)/.24)**8)*k; seg=.72+.28*np.cos(y/H*2*math.pi*11); im=im*(1-k[...,None])+k[...,None]*np.array(c0); im=im*(1-a_[...,None])+a_[...,None]*np.array(c1)*seg[...,None]
    Image.fromarray(im.clip(0,255).astype('uint8')).save(OUT+'feux.png')
def uv_feu(P): return np.stack([np.clip((np.abs(P[...,2])+np.maximum(0,P[...,0]+1.86)*.9-.455)/.50,.005,.995),np.clip((P[...,1]-.615)/.135,.01,.99)],-1)
def un(o,p):
    u=o.data.uv_layers.active or o.data.uv_layers.new(name='uv'); u.data.foreach_set('uv',np.tile(p,len(o.data.loops)))
if __name__=='__main__':
    Z=pickle.load(open('details.pkl','rb')); P=Z['pieces']; V,T=Z['caisse']; feux()
    v=np.zeros((64,64,4),'uint8'); v[:32,:32]=(10,13,15,46); v[:32,32:]=(8,10,12,120); v[32:,:32]=(200,210,220,16); v[32:,32:]=(255,255,255,255); Image.fromarray(v,'RGBA').save(OUT+'verre.png'); Image.new('RGBA',(8,8),(10,13,15,46)).save(OUT+'pare-brise.png')
    y,x=np.mgrid[0:64,0:128]+.5; c=np.where((y<34)[...,None],np.array([150,168,188])+(34-y)[...,None]*.9,np.array([66,70,70])-(y-34)[...,None]*.5); Image.fromarray(np.clip(c,0,255).astype('uint8')).save(OUT+'retro.png',optimize=True)
    reset(); monde(); g=mat('g',(.5,.5,.5),.5); cai=K.poser('CAISSE',(V,T),g,.6); cai.data.uv_layers.new(name='uv').data.foreach_set('uv',uv_caisse(V,T)[0].ravel())
    pl={k:P[k] for k in('noir_piece','maille','carbone','inox','chrome','lentille','led','bavette','sangle')}; pl.update(joint=G['caoutchouc'][:2],fond=M.join(G['grille'][:2],G['ouies'][:2],G['plancher'][:2]),prise=G['prise'][:2])
    pl['noir_piece']=M.join(pl['noir_piece'],G['poignees'][:2]); nom=list(pl)
    dt=[K.poser('d_'+k,m,mat('c_'+k,COL[k]),.6) for k,m in pl.items()]; dt=K.reunir(dt,'DETAILS'); K.deplier(dt,.0014)
    a=K.cuire(dt,N,'AO',48,5); al=K.cuire(dt,N,'DIFFUSE',1,5,{'COLOR'})[...,:3]; yy,xx=np.mgrid[0:N,0:N]; tw=np.where((xx//5+yy//5)%4<2,1.35,.72); car=np.abs(al-np.array(COL['carbone'])).sum(-1)<.006
    al=np.where(car[...,None],al*tw[...,None],al); led=al.min(-1)>.9; k=np.where(led,1.15,.22+.80*np.clip(a[...,0],0,1)); Image.fromarray((K.srgb(al*k[...,None])*255).astype('uint8')).save(OUT+'details.png',optimize=True)
    im=Image.new('L',(N,N)); d=ImageDraw.Draw(im); mc=Image.new('L',(N,N)); dc=ImageDraw.Draw(mc); uv=dt.data.uv_layers.active.data; nm=[m.name[2:].split('.')[0] for m in dt.data.materials]
    for f in dt.data.polygons:
        p=[(uv[i].uv[0]*N,(1-uv[i].uv[1])*N) for i in f.loop_indices]; k=nm[f.material_index]; c=int(255*BRI[k]); d.polygon(p,fill=c); d.line(p+p[:1],fill=c,width=2)
        if k in('carbone','prise'): dc.polygon(p,fill=255)
    im.resize((1024,1024),Image.BOX).save(OUT+'details-brillance.png',optimize=True); q=(xx//5+yy//5)%4<2; e=np.where(q,(yy%5+.5)/5,(xx%5+.5)/5); ht=(np.sin(e*math.pi)+.4*q)*(np.asarray(mc)>0); sauve(cv2.resize(sobel(cv2.GaussianBlur(ht.astype('f4'),(0,0),.7),.55),(1024,1024),interpolation=cv2.INTER_AREA),OUT+'details-relief.png')
    # ---- objets du jeu
    lq=K.poser('laque',P['laque'],g,.6); q=plan(np.array([.02,1.25,.35]),np.array(2)); un(lq,(q[0]/N,1-q[1]/N))
    fe=K.poser('feu',P['feu_fond'],g,.6); fe.data.uv_layers.new(name='uv'); W=np.array([[fe.data.vertices[l.vertex_index].co[j] for j in(0,2,1)] for l in fe.data.loops]); fe.data.uv_layers.active.data.foreach_set('uv',uv_feu(W).ravel())
    def verre(n,m,p): o=K.poser(n,m,g,.6); un(o,p); return o
    teinte,clair,fonce=(.25,.25),(.25,.25),(.75,.75); CL=(.25,.75); SO=(.75,.75)        # verre.png : haut gauche 46, haut droite 120
    vit=[(verre('gl',M.join(G['glaces'][:2],G['lunette'][:2]),SO),'WIVITRES_s_0',1),(verre('ph',P['w_phare'],(.25,.25)),'WIPHARES_s_0',2),(verre('fe',P['w_feu'],(.25,.25)),'WIFEUX_s_0',2)]
    def projete(n,m):
        V_,T_=m; lo,hi=V_.min(0),V_.max(0); o=K.poser(n,(V_,T_),g,.6); u=(V_[:,[2,1]]-lo[[2,1]])/(hi-lo)[[2,1]]; i=np.array([l.vertex_index for l in o.data.loops]); o.data.uv_layers.new(name='uv').data.foreach_set('uv',u[i].ravel()); return o
    pb=projete('pb',O.vers(G['parebrise'][:2],(4,2.2,0))); gl=[(projete('g'+s,P['glace_'+s]),'retro-'+s) for s in('gauche','droite')]
    VL,TL=G['caisse_loin'][:2]; nL=np.cross(VL[TL[:,1]]-VL[TL[:,0]],VL[TL[:,2]]-VL[TL[:,0]])
    if (nL*(VL[TL].mean(1)-[0,.55,0])*[.3,1,1]).sum()<0: TL=TL[:,::-1]
    lo=K.poser('LOIN',(VL,TL),g,.6); lo.data.uv_layers.new(name='uv').data.foreach_set('uv',uv_caisse(VL,TL)[0].ravel())
    S=ID+'.png'; A_=K.Acc(); A_.ajoute(cai,'CARROSSERIE_s_0',S,2); A_.ajoute(lq,'LAQUE_s_0',S,2); A_.ajoute(dt,'DETAILS_s_0','details.png',2); A_.ajoute(fe,'FEUX_s_0','feux.png',1)
    for o,n in gl: A_.ajoute(o,'retro-'+('droit' if n.endswith('droite') else 'gauche'),'retro.png',1)
    n1=A_.n; B_=K.Acc()
    for o,n,m_ in vit: B_.ajoute(o,n,'verre.png',m_)
    B_.ajoute(pb,'pare-brise','pare-brise.png',1)
    C_=K.Acc(); C_.ajoute(lo,'CARROSSERIE_s_0',S,2); E_=K.Acc()
    def leger(o,r): q=o.copy(); q.data=o.data.copy(); bpy.context.collection.objects.link(q); return K.alleger(q,r,False)
    C_.ajoute(leger(lq,.3),'LAQUE_s_0',S,2); C_.ajoute(leger(dt,.07),'DETAILS_s_0','details.png',2)
    for o,n,m_ in vit[:1]: E_.ajoute(leger(o,.4),n,'verre.png',m_)
    E_.ajoute(leger(pb,.3),'pare-brise','pare-brise.png',1); pickle.dump(dict(pres=A_.o,pres_verre=B_.o,loin=C_.o,loin_verre=E_.o),open('exterieur.pkl','wb')); print('exterieur',n1+B_.n,'loin',C_.n+E_.n)
