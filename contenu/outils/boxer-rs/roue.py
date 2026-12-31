"""Roue de la Boxer RS : neuf doubles branches, ecrou central, pneu. Modelee en metres (diametre .70, largeur .30), l'exterieur vers -z."""
from vue import *
import outils3d as O,maille as M,cuisson as K,sys
from PIL import Image,ImageDraw,ImageFont
D,LG=.70,.30; NB=9
def jante():
    a=(0,0,1); g=[]
    lev=[(.236,-.120),(.243,-.137),(.249,-.143),(.2535,-.143),(.2560,-.137)]          # rebord
    fut=[(.243,-.137),(.238,-.125),(.232,-.10),(.226,-.05),(.224,.04),(.232,.10),(.246,.14)]
    g.append(O.vers(O.tour(lev[1:],(0,0,0),a,96),(0,0,-3))); V,T=O.tour(fut,(0,0,0),a,96); n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); c=V[T].mean(1); s=((c[:,:2]*n[:,:2]).sum(1)).sum(); g.append((V,T if s<0 else T[:,::-1]))
    # moyeu
    g.append(O.vers(O.tour([(.064,-.055),(.064,-.074),(.060,-.080),(.043,-.083),(.040,-.078),(.0,-.078)],(0,0,0),a,48),(0,0,-3)))
    b=[]
    for k in range(NB):
        for s in(-1,1):
            t0=2*math.pi*k/NB; R=[]
            for q in np.linspace(0,1,13):
                r=.048+.193*q; th=t0+s*(.055+.115*q**1.2); z=-.082-.046*q**1.8-.010*math.sin(math.pi*q)*-1; e=.034-.016*q; w=(.0135-.0030*math.sin(math.pi*q*.95))+.005*np.clip((q-.86)/.14,0,1)**2
                c,sn=math.cos(th),math.sin(th); er=np.array([c,sn,0]); et=np.array([-sn,c,0]); o=er*r
                sec=[(-w,e),(-w*1.0,.004),(-w*.72,0),(w*.72,0),(w*1.0,.004),(w,e)]
                R.append([o+et*x+np.array([0,0,z+y]) for x,y in sec])
            b.append(O.dehors(O.grille(R,ferme_v=True,bouts=True)))
    return M.join(*g),M.join(*b)
def ecrou():
    h=[(.034*math.cos(q),.034*math.sin(q)) for q in np.arange(6)*math.pi/3]
    return M.join(O.prisme(h,(0,0,-.092),(1,0,0),(0,1,0),.026,.003,2),O.vers(O.tour([(.036,-.082),(.036,-.088),(.030,-.090)],(0,0,0),(0,0,1),36),(0,0,-3)))
def cloche(): return O.vers(O.tour([(.118,-.028),(.118,-.040),(.100,-.046),(.064,-.050),(.05,-.050)],(0,0,0),(0,0,1),48),(0,0,-3))
def pneu():
    p=[(.2555,-.136),(.262,-.146),(.285,-.1495),(.310,-.1475),(.327,-.141),(.338,-.131),(.3445,-.115)]; r=.3485
    for z in(-.062,-.022,.022,.062): p+=[(r,z-.0065),(r-.0055,z-.0045),(r-.0055,z+.0045),(r,z+.0065)]
    p+=[(a,-b) for a,b in p[6::-1]]; V,T=O.tour(p,(0,0,0),(0,0,1),72); n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); c=V[T].mean(1); s=(c[:,:2]*n[:,:2]).sum(); return V,(T if s>0 else T[:,::-1])
T0=2048
def uv_pneu(o):
    """flanc : vu de cote, a gauche en haut ; bande de roulement : deroulee en bas"""
    me=o.data; uv=me.uv_layers.new(name='uv') if not me.uv_layers else me.uv_layers.active
    for f in me.polygons:
        c=f.center; r=math.hypot(c.x,c.z); flanc=r<.343 or abs(c.y)>.128 and r<.346
        a0=math.atan2(c.z,c.x)
        for li in f.loop_indices:
            v=me.vertices[me.loops[li].vertex_index].co; x,y=v.x,v.z; z=-v.y
            if flanc: uv.data[li].uv=(.25+x/.70*.49*(-1 if z<0 else 1),.75+y/.70*.49)
            else:
                a=math.atan2(y,x); a=a0+((a-a0+math.pi)%(2*math.pi)-math.pi); uv.data[li].uv=(a/(2*math.pi)*4,.02+(z+.150)/.30*.13)
if __name__=='__main__':
    OUT=sys.argv[1]; reset()
    al=mat('alu',(.5,.5,.5),.35,.0); J,Br=jante(); ob=[K.poser('j',J,al,.7),K.poser('b',Br,al,.7),K.poser('e',ecrou(),mat('ecrou',(.5,.5,.5),.4),.5),K.poser('c',cloche(),mat('cloche',(.5,.5,.5),.4),.6)]
    Pn=K.poser('p',pneu(),mat('pneu',(.5,.5,.5),.8),.7); w=bpy.data.worlds.new('w'); bpy.context.scene.world=w; w.light_settings.distance=.12
    fond=K.poser('f',O.vers(O.tour([(.24,.02),(0,.02)],(0,0,0),(0,0,1),24),(0,0,-3)),mat('noir2',(.0,.0,.0)),3)
    nat=[len(o.data.polygons) for o in ob]; R=K.reunir(ob,'jante'); K.deplier(R,.004); ao=K.cuire(R,1024,'AO',64,4)[...,0]
    uv=R.data.uv_layers.active.data
    # place de la jante dans l'image : quart droit du haut
    for d in uv: d.uv=(.5+d.uv[0]*.5,.5+d.uv[1]*.5)
    uv_pneu(Pn)
    mid=np.zeros(len(R.data.polygons),int); R.data.polygons.foreach_get('material_index',mid); noms=[m.name for m in R.data.materials]
    # couleur par matiere : image d'identite
    idm=Image.new('L',(1024,1024),0); dr=ImageDraw.Draw(idm)
    for f in R.data.polygons: 
        pts=[((uv[i].uv[0]-.5)*2*1024,(1-(uv[i].uv[1]-.5)*2)*1024) for i in f.loop_indices]; dr.polygon(pts,fill=noms.index(R.data.materials[f.material_index].name)+1)
        dr.line(pts+pts[:1],fill=noms.index(R.data.materials[f.material_index].name)+1,width=5)
    ida=np.asarray(idm); f1='/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf'
    rng=np.random.default_rng(3)
    def texture(name,alu,ec):
        img=np.zeros((T0,T0,3)); lin=np.array([alu,alu,ec,(.12,.12,.125)])
        a=np.clip(ao,0,1)**1.15; c=lin[np.clip(ida-1,0,3)]*(.16+.84*a)[...,None]; img[:1024,1024:]=K.srgb(c)*255
        yy,xx=np.mgrid[0:1024,0:1024]; r=np.hypot(xx-511.5,yy-511.5)/2048*.70/.49  # metres
        g=30+2.5*rng.standard_normal((1024,1024)); g+=np.where((r>.262)&(r<.268),8,0)-6*np.clip((r-.33)/.02,0,1); 
        fl=Image.fromarray(np.clip(np.dstack([g,g,g*1.03]),0,255).astype('uint8')); dd=ImageDraw.Draw(fl); 
        # lettres sur le flanc, en rond
        txt=Image.new('L',(1024,1024),0); ft=ImageFont.truetype(f1,62); rm=.298/.70*.49*2048
        for w0,mot in((-90,'BOXER RS'),(90,'TRACK 21')):
            for i,ch in enumerate(mot):
                an=w0+(i-(len(mot)-1)/2)*6.4; t=Image.new('L',(110,110)); ImageDraw.Draw(t).text((55,55),ch,font=ft,anchor='mm',fill=255); t=t.rotate(-an-90,resample=Image.BICUBIC); q=math.radians(an); txt.paste(255,(int(511.5+rm*math.cos(q)-55),int(511.5+rm*math.sin(q)-55)),t)
        fl.paste((112,112,114),(0,0),txt); img[:1024,:1024]=np.asarray(fl)
        yy,xx=np.mgrid[0:1024,0:2048]; v=1-(yy+.5)/1024; z=(v-.04)/.26*.30-.15; g=34+4*rng.standard_normal((1024,2048)); 
        for q in(-.062,-.022,.022,.062): g=np.where(abs(z-q)<.0052,9,g)
        d=((xx/2048*22+abs(z)*14)%1)<.045; g=np.where(d&(abs(z)>.07)&(abs(z)<.145),13,g); img[1024:]=np.dstack([g]*3)
        Image.fromarray(np.clip(img,0,255).astype('uint8')).convert('RGBA').save(OUT+name,optimize=True)
    for n,a,e in(('wheel3d.png',(.055,.056,.060),(.42,.42,.44)),('wheel3d-orange.png',(.055,.056,.060),(.62,.10,.02)),('wheel3d-blanc.png',(.50,.51,.53),(.45,.02,.02))): texture(n,a,e)
    # images floues, pour les vitesses 1 a 3 : la jante tournee et moyennee
    s=bpy.context.scene; s.render.film_transparent=True; Pn.hide_render=True; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(1,1,1,1); w.node_tree.nodes['Background'].inputs[1].default_value=1.0; fond.hide_render=True
    im0=Image.open(OUT+'wheel3d.png')
    def rendu(tex):
        m=mat('t'+tex,(1,1,1),1.0); nt=m.node_tree; n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(OUT+tex); em=nt.nodes.new('ShaderNodeEmission'); nt.links.new(n.outputs[0],em.inputs[0]); nt.links.new(em.outputs[0],nt.nodes['Material Output'].inputs[0]); old=[x for x in R.data.materials]
        for i in range(len(old)): R.data.materials[i]=m
        s.view_settings.view_transform='Standard'; s.render.image_settings.color_mode='RGBA'
        c=bpy.data.cameras.new('c'); o=bpy.data.objects.new('c',c); bpy.context.collection.objects.link(o); c.type='ORTHO'; c.ortho_scale=.52; o.location=(0,2,0); o.rotation_euler=(math.pi/2,0,math.pi); s.camera=o; s.render.resolution_x=s.render.resolution_y=1024; s.cycles.samples=16; s.cycles.use_denoising=False; s.render.filepath='/tmp/j.png'; bpy.ops.render.render(write_still=True)
        for i,x in enumerate(old): R.data.materials[i]=x
        return Image.open('/tmp/j.png').convert('RGBA')
    for sk in('','-orange','-blanc'):
        im=np.asarray(rendu('wheel3d%s.png'%sk)).astype('f4'); im[...,:3]*=im[...,3:]/255; big=Image.new('RGBA',(2048,2048)); 
        for j,arc in((1,16),(2,40),(3,80)):
            n=int(arc*3); acc=np.zeros((1024,1024,4),'f4'); base=[Image.fromarray(im[...,k]) for k in range(4)]
            for q in range(n): acc+=np.dstack([np.asarray(b.rotate(arc*(q/n-.5),resample=Image.BILINEAR)) for b in base])
            acc/=n; al_=np.maximum(acc[...,3:],1e-3)/255; acc[...,:3]=acc[...,:3]/al_; big.paste(Image.fromarray(np.clip(acc,0,255).astype('uint8'),'RGBA'),((j%2)*1024,(j//2)*1024))
        big.save(OUT+'roue-floue%s.png'%sk,optimize=True)
    # modeles
    ech=(1/D,1/D,1/LG); mats=('MATERIAL "pneu" rgb 1 1 1 amb 0.5 0.5 0.5 emis 0.12 0.12 0.12 spec 0.05 0.05 0.05 shi 10 trans 0 ','MATERIAL "jante" rgb 1 1 1 amb 0.5 0.5 0.5 emis 0.12 0.12 0.12 spec 0.55 0.55 0.55 shi 60 trans 0 ')
    a=K.Acc(mats); a.ajoute(Pn,'PNEU_s_0','wheel3d.png',0,ech); a.ajoute(R,'JANTE_s_0','wheel3d.png',1,ech); a.ecrit(OUT+'roue-rs0.acc')
    # disque floute : cone qui suit les branches ; le rebord et le fut restent nets
    bpy.ops.object.select_all(action='DESELECT')
    net=K.poser('net',O.vers(O.tour([(.243,-.137),(.249,-.143),(.2535,-.143),(.2560,-.137)],(0,0,0),(0,0,1),96),(0,0,-3)),al,.7); net.data.uv_layers.new(name='uv')
    # un point clair de la jante, pour le rebord
    for f in R.data.polygons:
        if f.center.y>.1405: ref=uv[f.loop_indices[0]].uv[:]; break
    for d in net.data.uv_layers.active.data: d.uv=ref
    for j in(1,2,3):
        r=[(0,-.095),(.06,-.095),(.11,-.093),(.16,-.103),(.21,-.119),(.243,-.137)]; d=K.poser('d',O.vers(O.tour(r,(0,0,0),(0,0,1),48),(0,0,-3)),al,3); d.data.uv_layers.new(name='uv'); u=d.data.uv_layers.active.data; ox,oy=(j%2)*.5,.5-(j//2)*.5
        for l in d.data.loops: v=d.data.vertices[l.vertex_index].co; u[l.index].uv=(ox+(.5-v.x/.52)*.5,oy+(.5+v.z/.52)*.5)
        a=K.Acc(mats); a.ajoute(Pn,'PNEU_s_0','wheel3d.png',0,ech); a.ajoute(net,'JANTE_s_0','wheel3d.png',1,ech); a.ajoute(d,'RIM_s_0','roue-floue.png',1,ech); a.ecrit(OUT+'roue-rs%d.acc'%j)
