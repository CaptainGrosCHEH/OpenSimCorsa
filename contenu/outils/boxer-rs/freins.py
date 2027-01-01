"""Freins de la Boxer RS : disques ventiles et perces sur bol, etriers monoblocs. En metres, roue gauche, l'exterieur vers -z."""
from vue import *
import outils3d as O,maille as M,cuisson as K,sys
from PIL import Image
OUT=sys.argv[1]; T0=1024
def disque(Re,Ri,c,ep=.036):
    """c : distance du milieu du disque au plan de la roue, vers l'exterieur"""
    a=(0,0,1); e=ep/2; F=(0,0,-c-e); G={}
    def p(k,m): G.setdefault(k,[]).append(m)
    p('piste',O.vers(O.tour([(Re-.0015,-c-e),(Ri,-c-e)],(0,0,0),a,96),(0,0,-3))); p('piste',O.vers(O.tour([(Re-.0015,-c+e),(Ri,-c+e)],(0,0,0),a,96),(0,0,3)))
    ou=lambda m:(lambda V,T:(V,T) if ((V[T].mean(1)[:,:2])*np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]])[:,:2]).sum()>0 else (V,T[:,::-1]))(*m)
    de=lambda m:(lambda q:(q[0],q[1][:,::-1]))(ou(m))
    p('tranche',ou(O.tour([(Re-.0015,-c-e),(Re,-c-e+.0015),(Re,-c-.007)],(0,0,0),a,96))); p('tranche',ou(O.tour([(Re,-c+.007),(Re,-c+e-.0015),(Re-.0015,-c+e)],(0,0,0),a,96)))
    p('creux',ou(O.tour([(Re-.014,-c-.007),(Re-.014,-c+.007)],(0,0,0),a,96)))
    for i in range(48):                       # ailettes de ventilation
        q=2*math.pi*i/48; d=.10; A=np.array([math.cos(q),math.sin(q)]); Bq=np.array([math.cos(q+d),math.sin(q+d)]); t=np.array([-A[1],A[0]])*.0016
        g=[[(*(A*(Re-.0006)+s*t),z) for s in(-1,1)] for z in(-c-.007,-c+.007)]; h=[[(*(Bq*(Re-.016)+s*t),z) for s in(-1,1)] for z in(-c-.007,-c+.007)]
        p('tranche',O.dehors(O.grille(np.array([[g[0][0],g[0][1],h[0][1],h[0][0]],[g[1][0],g[1][1],h[1][1],h[1][0]]]),ferme_v=True)))
    p('tranche',de(O.tour([(Ri,-c-e),(Ri,-c+e)],(0,0,0),a,96)))
    # bol et pions flottants
    zb=-c-e; p('bol',O.vers(O.tour([(Ri-.003,zb+.010),(Ri-.003,zb+.001),(Ri-.008,zb-.001),(Ri-.022,zb-.002),(Ri-.030,zb-.006),(Ri-.036,zb-.014),(.066,zb-.0155),(.040,zb-.0155)],(0,0,0),a,72),(0,0,-3)))
    for i in range(10):
        q=2*math.pi*(i+.5)/10; o=((Ri+.001)*math.cos(q),(Ri+.001)*math.sin(q),zb); p('pion',O.vers(O.tour([(.0078,.004),(.0078,-.0020),(.0066,-.0030),(.0040,-.0030),(.0036,-.0012),(0,-.0012)],o,a,18),(o[0],o[1],-3)))
        q=2*math.pi*i/10; r=(Ri+.066)/2-.012; o=(r*math.cos(q),r*math.sin(q),zb-.0146); p('creux',O.vers(O.tour([(.0085,-.0008),(0,-.0006)],o,a,18),(o[0],o[1],-3)))
    return {k:M.join(*m) for k,m in G.items()}
def etrier(Re,c,ouv,sens,pist,jeu=.0188):
    """ouv : angle couvert ; sens : -1 derriere l'essieu, 1 devant ; pist : pistons par cote"""
    G={}
    def p(k,m): G.setdefault(k,[]).append(m)
    r0,r1=Re-.074,Re+.0125; h=.056; prof=[(r0,.024),(r0,h-.006),(r0+.008,h),(r1-.017,h),(r1-.003,h-.011),(r1,.022),(r1,-.022),(r1-.003,-h+.011),(r1-.017,-h),(r0+.008,-h),(r0,-h+.006),(r0,-.024),(Re+.0035,-.024),(Re+.0035,.024)]
    pr=M.rounded(prof,[.002,.005,.005,.006,.006,.003,.003,.006,.006,.005,.005,.002,.002,.002],3); mid=(r0+r1)/2; a0=math.pi if sens<0 else 0.; L=[]
    for t in np.linspace(-1,1,41):
        u=max(0,(abs(t)-.80)/.20); k=math.sqrt(max(0,1-u**2.4))*.42+.58; w=1-.22*u**2; creux=.0045*(.5+.5*math.cos(t*.86*pist*math.pi*2/1)) if abs(t)<.86 else 0
        q=a0+t*ouv/2; row=[]
        for r,y in pr:
            rr=r if r>Re else max(r,0)+(Re-.004-r)*(1-k)*.9; yy=y*w; 
            if abs(y)>h-.012 and r<r1-.02: yy-=math.copysign(creux,y)
            row.append((rr*math.cos(q),rr*math.sin(q),-c-yy))
        L.append(row)
    p('etrier',O.dehors(O.grille(L,ferme_v=True,bouts=True)))
    pt=lambda r,an,y:np.array([r*math.cos(a0+an),r*math.sin(a0+an),-c-y])
    for s in(-1,1):                           # plaquettes
        g=[[pt(r,an,s*y) for r,y in((Re-.066,jeu),(Re-.002,jeu),(Re-.002,.0300),(Re-.066,.0300))] for an in np.linspace(-ouv*.33,ouv*.33,14)]; p('plaquette',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    for an in(-.40,-.14,.14,.40):             # vis du pont
        er=np.array([math.cos(a0+an*ouv),math.sin(a0+an*ouv),0]); o=pt(r1,an*ouv,0)
        for s in(-1,1): q=o+[0,0,s*.0150]; p('vis',O.vers(O.tour([(.0052,-.002),(.0052,.0016),(.0046,.0022),(.0026,.0022),(.0024,.0006),(0,.0006)],q,er,14),q+er))
    g=[[pt(r1+.0004,an,y) for y in(-.0085,.0085)] for an in np.linspace(-ouv*.27,ouv*.27,14)]; p('creux',O.vers(O.grille(g),pt(r1+1,0,0)))
    for an in(-ouv*.5+.035,ouv*.5-.035): o=pt(mid+.006,an,h*.86); p('vis',O.vers(O.tour([(.0066,.004),(.0066,-.0042),(.0056,-.0052),(.0032,-.0052),(.003,-.002),(0,-.002)],o,(0,0,1),18),o+[0,0,-1]))
    return {k:M.join(*m) for k,m in G.items()}
def image_piste(path,Re,Ri):
    """face du disque : fonte grise rectifiee, a creux peu profonds (fiche technique 911 GT3 RS, 08/2022) ; 1 px = .41 mm"""
    n=1024; rng=np.random.default_rng(5); y,x=(np.mgrid[0:n,0:n]-n/2+.5)*(2*Re*1.01/n); r=np.hypot(x,y); th=np.arctan2(y,x); import cv2
    base=112+8*cv2.GaussianBlur(rng.standard_normal((n,n)).astype('f4'),(0,0),1.1)*2; br=np.interp(r,np.linspace(0,Re*1.1,1200),cv2.GaussianBlur(rng.standard_normal((1,1200)).astype('f4'),(0,0),1.2)[0]); base=base+10*br
    base=base*(1-.35*np.clip((Ri+.006-r)/.006,0,1))*(1-.25*np.clip((r-Re+.004)/.004,0,1)); W=(Re-Ri)
    for g in range(12):
        for k in range(6):
            f=(k+.5)/6; a=2*math.pi*(g+f*.62)/12; 
            for d in(0,.262): q=a+d*1.0; rr=Ri+W*(.10+.80*f); dd=np.hypot(x-rr*math.cos(q),y-rr*math.sin(q)); base=np.where(dd<.0039,base*1.16,base); base=np.where(dd<.0032,62+44*np.clip(((y-rr*math.sin(q))/.0032+1)/2,0,1),base)
    return np.clip(np.dstack([base,base*.985,base*.97]),0,255)
def fabriquer(AV_=(.204,.136),AR_=(.190,.128),pieces=None,rouge=(.46,.008,.006)):
    """AV_, AR_ : rayons du disque et de son bord interieur ; pieces : (nom, formes)"""
    reset(); s=bpy.context.scene; s.render.engine='CYCLES'; w=bpy.data.worlds.new('w'); s.world=w; w.light_settings.distance=.06
    COL=dict(piste=(.5,.5,.5),tranche=(.090,.087,.084),creux=(.006,.006,.006),bol=(.150,.150,.154),pion=(.38,.37,.35),etrier=rouge,plaquette=(.03,.028,.026),vis=(.30,.30,.31))
    im=np.zeros((2048,2048,3),'uint8'); PI={}
    for i,(Re,Ri) in enumerate((AV_,AR_)): im[:1024,i*1024:(i+1)*1024]=image_piste('',Re,Ri); PI[Re]=i
    obs=[]; fich={}
    for nom,G in pieces or (('disque-av',disque(.204,.136,.016)),('disque-ar',disque(.190,.128,.030,.030)),('etrier-av',etrier(.204,.016,math.radians(72),-1,3)),('etrier-ar',etrier(.190,.030,math.radians(58),1,2,.0158))):
        for k,m in G.items():
            o=K.poser(nom+'_'+k,m,mat('f_'+k,COL[k],.5),.6); o.data.uv_layers.new(name='uv'); fich.setdefault(nom,[]).append((k,o))
            if k=='piste':
                Re=(AV_ if nom.endswith('av') else AR_)[0]; uv=o.data.uv_layers.active.data
                for l in o.data.loops: v=o.data.vertices[l.vertex_index].co; uv[l.index].uv=((PI[Re]+.5+v.x/(2*Re*1.01))*.5,.5+(.5-v.z/(2*Re*1.01))*.5)
    # le reste : depliage commun dans la moitie basse, ombres et couleur
    reste=[o for l in fich.values() for k,o in l if k!='piste']; 
    for nom,l in fich.items():
        for k,o in l: o['f']=nom
    K.sel(*reste); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(66),island_margin=.0); bpy.ops.uv.average_islands_scale(); bpy.ops.uv.pack_islands(margin=.003); bpy.ops.object.mode_set(mode='OBJECT')
    bas=np.zeros((1024,2048,3),'f4'); cuits=[]
    # chaque piece est cuite a part : disque et etrier se recouvrent dans l'espace, pas dans l'image
    for nom,l in fich.items():
        for m_,lm in fich.items():
            for k,o in lm: o.hide_render=m_!=nom
        q=[o for k,o in l if k!='piste']; c=[]
        for o in q: d=o.copy(); d.data=o.data.copy(); bpy.context.collection.objects.link(d); c.append(d); o.hide_render=True
        j=K.reunir(c,'j'); a=K.cuire(j,(2048,1024),'AO',64,4); al=K.cuire(j,(2048,1024),'DIFFUSE',1,4,{'COLOR'}); z=al[...,:3]*(.22+.85*np.clip(a[...,:1],0,1)); net=K.cuire(j,(2048,1024),'DIFFUSE',1,0,{'COLOR'})[...,3]>0; cuits.append((a[...,3]>0,net,z)); bpy.data.objects.remove(j)
    for u,_,z in cuits: bas[u]=z[u]              # les bords debordent, puis chaque piece reprend sa place exacte
    for _,u,z in cuits: bas[u]=z[u]
    im[1024:]=(K.srgb(bas)*255).astype('uint8'); Image.fromarray(im).save(OUT+'frein.png',optimize=True)
    for o in reste:
        for d in o.data.uv_layers.active.data: d.uv=(d.uv[0],d.uv[1]*.5)
    mats=('MATERIAL "etrier" rgb 1 1 1 amb 1 1 1 emis 0 0 0 spec 0.55 0.55 0.55 shi 60 trans 0 ','MATERIAL "disque" rgb 1 1 1 amb 1 1 1 emis 0 0 0 spec 0.30 0.30 0.30 shi 22 trans 0 ')
    for nom,l in fich.items():
        a=K.Acc(mats)
        for k,o in l: a.ajoute(o,k.upper()+'_s_0','frein.png',0 if k in('etrier','vis','pion') else 1)
        a.ecrit(OUT+'%s.acc'%nom)
    # vue de controle, avec la roue
    if '-v' in sys.argv:
        studio(1.0); im_=bpy.data.images.load(OUT+'frein.png')
        for nom,l in fich.items():
            for k,o in l:
                o.hide_render=not nom.endswith('av'); m=mat('v_'+k,(.5,)*3,.35,.3 if k!='etrier' else 0,1 if k=='etrier' else 0); nt=m.node_tree
                if not any(n.type=='TEX_IMAGE' for n in nt.nodes): x=nt.nodes.new('ShaderNodeTexImage'); x.image=im_; nt.links.new(x.outputs[0],nt.nodes['Principled BSDF'].inputs['Base Color'])
                o.data.materials[0]=m
        import roue; al=mat('al',(.06,.06,.065),.35,.6); shot('fr1.png',(.25,.85,.22),(0,0,0),lens=60,size=(900,800),spp=48)
        J,Br=roue.jante(); [K.poser('r',(m[0]*[1,1,.917],m[1]),al,.7) for m in(J,Br,roue.ecrou())]; K.poser('p',(lambda m:(m[0]*[1,1,.917],m[1]))(roue.pneu()),mat('pn',(.02,.02,.02),.8),.7); shot('fr2.png',(.25,1.1,.15),(0,0,0),lens=50,size=(900,800),spp=48)
if __name__=='__main__': fabriquer()
