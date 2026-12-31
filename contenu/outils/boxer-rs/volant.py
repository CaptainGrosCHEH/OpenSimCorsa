"""Volant : jante en daim, trois branches, molettes, palettes. Centre sur l'axe, plan de la jante a x = -.385."""
from habitacle import *
XV=-.385
def formes():
    G={}
    def put(k,m): G.setdefault(k,[]).append(m)
    R=.178; u=np.linspace(0,2*math.pi,121)[:-1]; ray=np.array([R if math.sin(q)>-.80 else min(R,.150/abs(math.sin(q))) for q in u]); ray=np.array([ray[(np.arange(i-3,i+4))%120].mean() for i in range(120)])
    def anneau(i0,i1,k,ferme=False,e=0):
        g=[]
        for i in range(i0,i1+1):
            q=u[i%120]; r=ray[i%120]; er=np.array([0,math.sin(q),math.cos(q)]); 
            ep=.0148+.0022*max(0,1-abs(math.sin(q)-.35)/.25)+e; g.append([np.array([XV,0,0])+er*(r+ep*math.cos(p)*.95)+np.array([1,0,0])*ep*1.12*math.sin(p) for p in np.linspace(0,2*math.pi,19)[:-1]])
        put(k,O.dehors(O.grille(g,ferme_v=True)))
    anneau(0,27,'alcantara'); anneau(27,33,'fil_jaune'); anneau(33,120,'alcantara')
    couture([np.array([XV-.002,0,0])+np.array([0,math.sin(q),math.cos(q)])*(r-.0143) for q,r in zip(u,ray)],put,.0095,.006,.0009)
    # moyeu et coussin
    x0=XV+.030; 
    put('metal_noir',O.dehors(O.tour([(0,.06),(.030,.06),(.036,.03),(.050,.012),(.052,.0),(0,.0)],(x0,0,0),(1,0,0),48)))
    pol=M.rounded([(-.066,.028),(-.040,.046),(.040,.046),(.066,.028),(.060,-.030),(.030,-.056),(-.030,-.056),(-.060,-.030)],.016,5); g=[]
    for h,k in((.012,.97),(.0,1.0),(-.008,.985),(-.014,.94),(-.018,.80),(-.0195,.5),(-.020,.0)): g.append([(x0+h,b*k,a*k) for a,b in pol])
    put('cuir',O.dehors(O.grille(g,ferme_v=True))); couture([(x0-.0165,b*.88,a*.88) for a,b in np.vstack([pol,pol[:1]])],put,.007,.0045,.0006)
    # branches : deux larges, une double en bas
    for s in(-1,1):
        g=[]
        for t in np.linspace(0,1,12):
            z=s*(.050+.122*t); w=.021-.0075*math.sin(math.pi*min(1,t*1.1))+.004*t**3; y=.006+.004*t; x=x0-.004-.024*t**1.3; e=.0055; g.append([(x-e,y+w*.86,z),(x-e*.4,y+w,z),(x+e,y+w,z),(x+e,y-w,z),(x-e*.4,y-w,z),(x-e,y-w*.86,z)])
        put('metal_noir',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
        g=[]
        for t in np.linspace(0,1,10): z=s*(.020+.020*t); y=-.050-.092*t; x=x0+.002-.026*t**1.4; w=.0085; e=.005; g.append([(x-e,y,z-w*.8),(x-e*.4,y,z-w),(x+e,y,z-w),(x+e,y,z+w),(x-e*.4,y,z+w),(x-e,y,z+w*.8)])
        put('metal',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
        # commandes
        c=np.array([x0-.017,.010,s*.098]); put('noir_mat',O.prisme(M.rounded([(-.026,-.015),(.026,-.015),(.026,.015),(-.026,.015)],.006),c,(0,0,1),(0,1,0),.010,.0025))
        for j,(a,k) in enumerate(((-.013,'rouge' if s>0 else 'vert'),(.013,'jaune' if s>0 else 'blanc'))): put(k,O.dehors(O.tour([(0,0),(.0082,0),(.0082,-.0035),(.0070,-.0048),(0,-.0048)],c+[-.005,.0,a],(1,0,0),24)))
        c=np.array([x0-.012,-.036,s*.070]); put('metal_noir',O.dehors(O.tour([(0,.01),(.0155,.01),(.0155,-.004),(.0140,-.010),(.0125,-.012),(0,-.012)],c,(1,0,0),30))); put('rouge' if s>0 else 'metal',O.vers(O.tour([(.0168,.002),(.0168,-.002),(.0155,-.003)],c,(1,0,0),30),c+[-1,0,0])); put('blanc',O.boite(c+[-.0122,.0075,0],(.0008,.007,.0016),.0003,1))
        # palettes
        P=M.rounded([(.050,-.040),(.118,-.062),(.142,-.048),(.144,-.006),(.128,.004),(.085,.002),(.050,-.002)],.012); put('carbone',O.prisme([(s*a,b) for a,b in P],(x0+.022,.006,0),(0,0,1),(0,1,0),.0035,.0012)); put('metal_noir',O.boite((x0+.016,.0,s*.052),(.012,.022,.022),.003))
    put('ecusson',O.vers(O.tour([(.0205,.0),(.0205,-.0022),(.0190,-.003),(0,-.003)],(x0-.0195,0,0),(1,0,0),40),(-2,0,0)))
    return {k:M.join(*m) for k,m in G.items()}
if __name__=='__main__':
    COUL.update(fil_jaune=(.45,.68,.05),vert=(.10,.45,.05),ecusson=(.012,.012,.013)); reset(); G=formes(); s=bpy.context.scene
    ob=[K.poser('v_'+k,m,matiere(k),.6) for k,m in G.items()]; o=K.reunir(ob,'VOLANT'); K.deplier(o,.002)
    w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[1].default_value=1.0; w.light_settings.distance=.10
    a=K.cuire(o,2048,'AO',48,5)[...,0]; c=K.cuire(o,2048,'DIFFUSE',4,5,{'COLOR'})[...,:3]
    Image.fromarray((K.srgb(c*(.25+1.1*np.clip(a,0,1))[...,None])*255).astype('uint8')).save(OUT+'volant.png',optimize=True)
    m=('MATERIAL "volant" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.16 0.16 0.16 spec 0.04 0.04 0.04 shi 12 trans 0 ',)
    im=Image.new('RGB',(256,256),(14,14,16)); d=ImageDraw.Draw(im); d.ellipse((6,6,250,250),outline=(150,152,156),width=6); d.text((128,130),'RS',font=ImageFont.truetype(F1,112),anchor='mm',fill=(150,220,40)); im.save(OUT+'ecusson.png')
    for f,r in(('steerhr.acc',1),('steerlr.acc',.18)):
        q=o
        if r<1: q=o.copy(); q.data=o.data.copy(); bpy.context.collection.objects.link(q); K.alleger(q,r,False)
        ac=K.Acc(m); ac.ajoute(q,'VOLANT_s_0','volant.png',0)
        e=bpy.data.meshes.new('e'); t=np.linspace(0,2*math.pi,33)[:-1]; x=XV+.030-.0195-.0032; e.from_pydata([B((x,.0188*math.sin(p),.0188*math.cos(p))) for p in t],[],[tuple(range(32))]); e.update(); uv=e.uv_layers.new(name='uv')
        for l in e.loops: p=t[l.vertex_index]; uv.data[l.index].uv=(.5+.48*math.cos(p),.5+.48*math.sin(p))
        eo=bpy.data.objects.new('e',e); bpy.context.collection.objects.link(eo); ac.ajoute(eo,'ECUSSON_s_0','ecusson.png',0); ac.ecrit(OUT+f)
