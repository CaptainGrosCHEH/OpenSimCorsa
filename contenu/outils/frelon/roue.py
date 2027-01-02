"""Roue asphalte de la Frelon WRC : jante 8x18 a dix branches doubles en Y, pneu lisse raye, diametre .65 (annexe J art. 255A : 650 mm au plus), largeur .215.
En metres, l'exterieur vers -z.  roue.py <sortie> [terre]
Avec terre : jante 7x15 a huit branches epaisses (dossier de presse), pneu a crampons de 185 mm, meme diametre ; fichiers roue-te*."""
import os,sys; sys.path.insert(1,os.path.dirname(os.path.abspath(__file__))+'/../boxer-rs')
from vue import *
import outils3d as O,maille as M,cuisson as K
from PIL import Image,ImageDraw,ImageFont
D,LG,NB,T0=.65,.215,10,2048; F1='/usr/share/fonts/opentype/inter/InterDisplay-ExtraBoldItalic.otf'; TERRE='terre' in sys.argv; NOM='roue-te' if TERRE else 'roue-fr'; RB=.1975 if TERRE else .2355; A0=(0,0,1); DEH=(0,0,-3)
LEV=[(.228,-.100),(.2315,-.106),(.2345,-.106),(.2365,-.100)]
if TERRE: LG,NB=.185,8; LEV=[(r-.038,z*.86) for r,z in LEV]
def dedans(m,s=1):
    V,T=m; n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); return (V,T if ((V[T].mean(1)[:,:2]*n[:,:2]).sum())*s<0 else T[:,::-1])
def jante_terre():
    k=.038; z_=.86; g=[O.vers(O.tour(LEV,(0,0,0),A0,96),DEH),dedans(O.tour([(r-k,z*z_) for r,z in((.228,-.100),(.224,-.090),(.215,-.072),(.208,-.040),(.206,.03),(.214,.07),(.227,.100))],(0,0,0),A0,96))]
    g.append(O.vers(O.tour([(.074,-.020),(.074,-.040),(.069,-.047),(.046,-.050),(.042,-.045),(0,-.045)],(0,0,0),A0,48),DEH)); b=[]
    for j in range(NB):
        t0=2*math.pi*j/NB; R=[]; c,sn=math.cos(t0),math.sin(t0); et=np.array([-sn,c,0])
        for q in np.linspace(0,1,9):
            r=.055+.126*q; z=-.047-.022*q**1.8; e=.034-.014*q; w=.0190-.0045*math.sin(math.pi*q)+.007*q**4; o=np.array([c,sn,0])*r; R.append([o+et*x+np.array([0,0,z+y]) for x,y in((-w,e),(-w,.005),(-w*.72,0),(w*.72,0),(w,.005),(w,e))])
        b.append(O.dehors(O.grille(R,ferme_v=True,bouts=True)))
    return M.join(*g),M.join(*b)
def pneu_terre():
    """carcasse, puis quatre rangs de pains decales"""
    p=[(RB,-.085),(.206,-.0905),(.232,-.0925),(.262,-.0925),(.288,-.0885),(.303,-.0815),(.3125,-.070),(.3140,-.045),(.3140,.045)]; p+=[(a,-b) for a,b in p[6::-1]]; o=[dedans(O.tour(p,(0,0,0),A0,72),-1)]; n=34
    for i in range(n):
        for z0,z1,dec,in_ in((-.088,-.052,0,.006),(-.044,-.004,.5,0),(.004,.044,0,0),(.052,.088,.5,.006)):
            a=2*math.pi*(i+dec)/n; d=2*math.pi/n*.31; C=[]
            for zz,pen in((z0,-.06),(z1,.06)):
                for s in(-1,1):
                    th=a+s*d+pen*.35; hh=.325-(in_ if abs(zz)>.08 else 0); C+=[np.array([r*math.cos(th),r*math.sin(th),zz]) for r in(.305 if abs(zz)>.08 else .312,hh)]
            V=np.array(C); F_=np.array([(0,1,3),(0,3,2),(4,6,7),(4,7,5),(1,5,7),(1,7,3),(0,4,5),(0,5,1),(2,3,7),(2,7,6)]); m=V.mean(0); nn=np.cross(V[F_[:,1]]-V[F_[:,0]],V[F_[:,2]]-V[F_[:,0]]); bad=(nn*(V[F_].mean(1)-m)).sum(1)<0; F_[bad]=F_[bad][:,::-1]; o.append((V,F_))
    return M.join(*o)
def jante():
    if TERRE: return jante_terre()
    g=[O.vers(O.tour(LEV,(0,0,0),A0,96),DEH),dedans(O.tour([(.228,-.100),(.224,-.090),(.215,-.072),(.208,-.040),(.206,.03),(.214,.07),(.227,.100)],(0,0,0),A0,96))]
    g.append(O.vers(O.tour([(.070,-.030),(.070,-.046),(.066,-.052),(.046,-.055),(.042,-.050),(0,-.050)],(0,0,0),A0,48),DEH)); b=[]
    for k in range(NB):
        t0=2*math.pi*k/NB
        for s in(-1,1):
            R=[]
            for q in np.linspace(0,1,13):
                r=.052+.170*q; th=t0+s*(.020+.118*np.clip((q-.30)/.70,0,1)**1.15); z=-.053-.030*q**2.2; e=.030-.015*q; w=.0088-.0016*math.sin(math.pi*q)+.004*np.clip((q-.88)/.12,0,1)**2; c,sn=math.cos(th),math.sin(th); er=np.array([c,sn,0]); et=np.array([-sn,c,0]); o=er*r
                R.append([o+et*x+np.array([0,0,z+y]) for x,y in((-w,e),(-w,.003),(-w*.7,0),(w*.7,0),(w,.003),(w,e))])
            b.append(O.dehors(O.grille(R,ferme_v=True,bouts=True)))
    return M.join(*g),M.join(*b)
def ecrou():
    """cinq ecrous, comme sur une voiture de rallye"""
    o=[]
    for i in range(5):
        q=2*math.pi*(i+.5)/5; c=(.050*math.cos(q),.050*math.sin(q),-.056); o.append(O.prisme([(.0105*math.cos(a),.0105*math.sin(a)) for a in np.arange(6)*math.pi/3],c,(1,0,0),(0,1,0),.022,.0015,1))
    return M.join(*o)
def pneu():
    if TERRE: return pneu_terre()
    p=[(RB,-.099),(.243,-.105),(.262,-.1075),(.284,-.1065),(.302,-.102),(.3135,-.095),(.3205,-.084)]; r=.325
    for z in(-.045,0,.045): p+=[(r,z-.005),(r-.005,z-.0035),(r-.005,z+.0035),(r,z+.005)]
    p+=[(a,-b) for a,b in p[6::-1]]; return dedans(O.tour(p,(0,0,0),A0,72),-1)
def uv_pneu(o):
    me=o.data; uv=me.uv_layers.new(name='uv')
    for f in me.polygons:
        c=f.center; flanc=abs(c.y)>(.0885 if TERRE else .080) or (TERRE and math.hypot(c.x,c.z)<.300); a0=math.atan2(c.z,c.x)
        for li in f.loop_indices:
            v=me.vertices[me.loops[li].vertex_index].co; x,y=v.x,v.z; z=-v.y
            if flanc: uv.data[li].uv=(.25+x/D*.49*(-1 if z<0 else 1),.75+y/D*.49)
            else: a=math.atan2(y,x); a=a0+((a-a0+math.pi)%(2*math.pi)-math.pi); uv.data[li].uv=(a/(2*math.pi)*4,.02+(z+.110)/.22*.13)
if __name__=='__main__':
    OUT=sys.argv[1]; reset(); al=mat('alu',(.5,.5,.5),.35,.0); J,Br=jante(); ob=[K.poser('j',J,al,.7),K.poser('b',Br,al,.7),K.poser('e',ecrou(),mat('ecrou',(.5,.5,.5),.4),.5)]
    Pn=K.poser('p',pneu(),mat('pneu',(.5,.5,.5),.8),.7); w=bpy.data.worlds.new('w'); bpy.context.scene.world=w; w.light_settings.distance=.10; fond=K.poser('f',O.vers(O.tour([(RB-.0155,.02),(0,.02)],(0,0,0),A0,24),DEH),mat('noir2',(.0,.0,.0)),3)
    R=K.reunir(ob,'jante'); K.deplier(R,.004); ao=K.cuire(R,1024,'AO',64,4)[...,0]; uv=R.data.uv_layers.active.data
    for d in uv: d.uv=(.5+d.uv[0]*.5,.5+d.uv[1]*.5)
    uv_pneu(Pn); noms=[m.name for m in R.data.materials]; idm=Image.new('L',(1024,1024),0); dr=ImageDraw.Draw(idm)
    for f in R.data.polygons:
        pts=[((uv[i].uv[0]-.5)*2048,(1-(uv[i].uv[1]-.5)*2)*1024) for i in f.loop_indices]; k=1 if noms[f.material_index]=='alu' else 2; dr.polygon(pts,fill=k); dr.line(pts+pts[:1],fill=k,width=5)
    ida=np.asarray(idm); rng=np.random.default_rng(3)
    def texture(name,alu):
        img=np.zeros((T0,T0,3)); lin=np.array([alu,(.30,.30,.32)]); c=lin[np.clip(ida.astype(int)-1,0,1)]*(.14+.86*np.clip(ao,0,1)**1.15)[...,None]; img[:1024,1024:]=K.srgb(c)*255
        yy,xx=np.mgrid[0:1024,0:1024]; r=np.hypot(xx-511.5,yy-511.5)/2048*D/.49; g=30+2.5*rng.standard_normal((1024,1024)); g+=np.where((r>RB+.0115)&(r<RB+.0155),8,0)-6*np.clip((r-.305)/.02,0,1); fl=Image.fromarray(np.clip(np.dstack([g,g,g*1.03]),0,255).astype('uint8')); txt=Image.new('L',(1024,1024),0); ft=ImageFont.truetype(F1,66); rm=(.255 if TERRE else .279)/D*.49*2048
        for w0,mot in((-90,'FRELON WRC'),(90,'TERRE' if TERRE else 'ASPHALTE')):
            for i,ch in enumerate(mot): an=w0+(i-(len(mot)-1)/2)*6.6; t=Image.new('L',(110,110)); ImageDraw.Draw(t).text((55,55),ch,font=ft,anchor='mm',fill=255); t=t.rotate(-an-90,resample=Image.BICUBIC); q=math.radians(an); txt.paste(255,(int(511.5+rm*math.cos(q)-55),int(511.5+rm*math.sin(q)-55)),t)
        fl.paste((190,188,180),(0,0),txt); img[:1024,:1024]=np.asarray(fl); yy,xx=np.mgrid[0:1024,0:2048]; v=1-(yy+.5)/1024; z=(v-.04)/.26*.22-.11; g=36+4*rng.standard_normal((1024,2048))
        if TERRE: g=np.broadcast_to(np.array([1.25,1.08,.88]),(1024,2048,3))*(g+10*(np.abs(z)<.05))[...,None]; img[1024:]=g; fl=fl.convert('RGB'); img[:1024,:1024]=np.asarray(fl)*[1.18,1.05,.90]+[14,9,3]
        for q in() if TERRE else(-.045,0,.045): g=np.where(abs(z-q)<.0042,9,g)
        d=((xx/2048*13+abs(z)*9)%1)<.035; img[1024:]=g if TERRE else np.dstack([np.where(d&(abs(z)>.012)&(abs(z)<.095),13,g)]*3); Image.fromarray(np.clip(img,0,255).astype('uint8')).convert('RGBA').resize((1024,1024),Image.BOX).save(OUT+name,optimize=True)
    SK=(('',(.62,.62,.60)),('-bleu',(.52,.30,.075)))
    for s_,a in SK: texture('wheel3d%s.png'%s_,a)
    # jante floue, pour les vitesses 1 a 3 : tournee et moyennee
    s=bpy.context.scene; s.render.film_transparent=True; Pn.hide_render=True; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[1].default_value=1.0; fond.hide_render=True; L_=.48
    def rendu(tex):
        m=mat('t'+tex,(1,1,1),1.0); nt=m.node_tree; n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(os.path.abspath(OUT+tex)); em=nt.nodes.new('ShaderNodeEmission'); nt.links.new(n.outputs[0],em.inputs[0]); nt.links.new(em.outputs[0],nt.nodes['Material Output'].inputs[0]); old=list(R.data.materials)
        for i in range(len(old)): R.data.materials[i]=m
        s.view_settings.view_transform='Standard'; s.render.image_settings.color_mode='RGBA'; c=bpy.data.cameras.new('c'); o=bpy.data.objects.new('c',c); bpy.context.collection.objects.link(o); c.type='ORTHO'; c.ortho_scale=L_; o.location=(0,2,0); o.rotation_euler=(math.pi/2,0,math.pi); s.camera=o; s.render.resolution_x=s.render.resolution_y=512; s.cycles.samples=16; s.cycles.use_denoising=False; s.render.filepath='/tmp/j.png'; bpy.ops.render.render(write_still=True)
        for i,x in enumerate(old): R.data.materials[i]=x
        return Image.open('/tmp/j.png').convert('RGBA')
    for sk,_ in SK:
        im=np.asarray(rendu('wheel3d%s.png'%sk)).astype('f4').copy(); im[...,:3]*=im[...,3:]/255; big=Image.new('RGBA',(1024,1024))
        for j,arc in((1,16),(2,40),(3,80)):
            n=arc*3; acc=np.zeros((512,512,4),'f4'); base=[Image.fromarray(im[...,k]) for k in range(4)]
            for q in range(n): acc+=np.dstack([np.asarray(b.rotate(arc*(q/n-.5),resample=Image.BILINEAR)) for b in base])
            acc/=n; acc[...,:3]/=np.maximum(acc[...,3:],1e-3)/255; big.paste(Image.fromarray(np.clip(acc,0,255).astype('uint8'),'RGBA'),((j%2)*512,(j//2)*512))
        big.save(OUT+'roue-floue%s.png'%sk,optimize=True)
    ech=(1/D,1/D,1/LG); mats=('MATERIAL "pneu" rgb 1 1 1 amb 0.5 0.5 0.5 emis 0.12 0.12 0.12 spec 0.05 0.05 0.05 shi 10 trans 0 ','MATERIAL "jante" rgb 1 1 1 amb 0.5 0.5 0.5 emis 0.12 0.12 0.12 spec 0.55 0.55 0.55 shi 60 trans 0 ')
    a=K.Acc(mats); a.ajoute(Pn,'PNEU_s_0','wheel3d.png',0,ech); a.ajoute(R,'JANTE_s_0','wheel3d.png',1,ech); a.ecrit(OUT+NOM+'0.acc')
    net=K.poser('net',O.vers(O.tour(LEV,(0,0,0),A0,96),DEH),al,.7); net.data.uv_layers.new(name='uv'); uv=R.data.uv_layers.active.data; ref=next(tuple(uv[f.loop_indices[0]].uv) for f in R.data.polygons if f.center.y>(.0895 if TERRE else .1045))
    for d in net.data.uv_layers.active.data: d.uv=ref
    for j in(1,2,3):
        d=K.poser('d',O.vers(O.tour([(0,-.048),(.060,-.048),(.10,-.053),(.14,-.060),(.18,-.070),(.191,-.086)] if TERRE else [(0,-.056),(.066,-.056),(.11,-.060),(.16,-.068),(.20,-.079),(.229,-.100)],(0,0,0),A0,48),DEH),al,3); d.data.uv_layers.new(name='uv'); u=d.data.uv_layers.active.data; ox,oy=(j%2)*.5,.5-(j//2)*.5
        for l in d.data.loops: v=d.data.vertices[l.vertex_index].co; u[l.index].uv=(ox+(.5-v.x/L_)*.5,oy+(.5+v.z/L_)*.5)
        a=K.Acc(mats); a.ajoute(Pn,'PNEU_s_0','wheel3d.png',0,ech); a.ajoute(net,'JANTE_s_0','wheel3d.png',1,ech); a.ajoute(d,'RIM_s_0','roue-floue.png',1,ech); a.ecrit(OUT+NOM+'%d.acc'%j)
