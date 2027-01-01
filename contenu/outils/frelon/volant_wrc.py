"""Volant de la Frelon WRC : rond, 350 mm, creux, trois branches, daim, repere en haut. Centre sur l'axe ; plan de la jante a x = 0.  volant_wrc.py <sortie>"""
from habitacle_wrc import *
from PIL import Image,ImageDraw,ImageFont
import json
F1='/usr/share/fonts/opentype/inter/InterDisplay-ExtraBoldItalic.otf'
def formes():
    G={}
    def put(k,m): G.setdefault(k,[]).append((np.asarray(m[0],float),np.asarray(m[1])))
    Rv=.160; er=lambda q:np.array([0,math.sin(q),math.cos(q)])
    def anneau(a0,a1,k,e=0):
        g=[]
        for q in np.radians(np.linspace(a0,a1,max(3,int((a1-a0)/3)+1))): ep=.0155+.0018*max(0,1-abs(math.sin(q)-.35)/.25)+e; g.append([er(q)*(Rv+ep*math.cos(p))+np.array([1,0,0])*ep*1.08*math.sin(p) for p in np.linspace(0,2*math.pi,17)[:-1]])
        put(k,O.dehors(O.grille(g,ferme_v=True)))
    anneau(0,84,'alcantara'); anneau(84,96,'jaune'); anneau(96,360,'alcantara'); q=np.radians(np.linspace(0,360,160)); H.couture([er(a)*(Rv-.0150)+[-.002,0,0] for a in q],lambda *a:put(*a),.0095,.006,.0009)
    x0=.055        # le moyeu est en retrait de la jante
    put('metal_noir',O.dehors(O.tour([(0,.075),(.030,.075),(.034,.030),(.050,.014),(.053,0),(.050,-.003),(0,-.003)],(x0,0,0),(1,0,0),40)))
    for a in(0,180,270):
        g=[]; a_=math.radians(a); u=er(a_); w=np.array([0,math.cos(a_),-math.sin(a_)])
        for t in np.linspace(0,1,11): r=.040+.112*t; l=.021-.006*math.sin(math.pi*t)+.003*t**3; x=x0-.002-.053*t**1.5; g.append([u*r+w*b*l+np.array([x+c,0,0]) for b,c in((-.9,-.0025),(.9,-.0025),(1,-.001),(1,.0025),(-1,.0025),(-1,-.001))])
        put('metal_noir',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
        if a!=270:
            for r in(.070,.095,.118): t=(r-.040)/.112; put('noir_mat',O.vers(O.tour([(.0072,0),(0,0)],u*r+[x0-.002-.053*t**1.5-.0030,0,0],(1,0,0),18),u*r+[-1,0,0]))
    put('noir_mat',O.prisme(M.rounded([(-.060,-.034),(.060,-.034),(.060,.034),(-.060,.034)],.012),(x0-.010,0,0),(0,0,1),(0,1,0),.014,.003))
    for j,(a,b,k) in enumerate(((-.043,.016,'vert'),(-.043,-.016,'jaune'),(.043,.016,'rouge'),(.043,-.016,'bleu'))): put(k,O.dehors(O.tour([(0,0),(.0082,0),(.0082,-.0035),(.0070,-.0048),(0,-.0048)],(x0-.017,b,a),(1,0,0),20))); put('metal',O.vers(O.tour([(.0105,0),(.0105,-.002),(.0088,-.003)],(x0-.017,b,a),(1,0,0),20),(-1,b,a)))
    put('ecusson',O.vers(O.tour([(.0225,0),(.0225,-.0022),(.0210,-.003),(0,-.003)],(x0-.017,0,0),(1,0,0),36),(-2,0,0))); return {k:M.join(*m) for k,m in G.items()},x0-.0203
if __name__=='__main__':
    OUT=sys.argv[1]; json.dump(list(VOL),open(ICI+'/volant.json','w')); H.COUL.update(vert=(.04,.34,.05),bleu=(.03,.10,.50),ecusson=(.012,.012,.013)); reset(); G,xe=formes(); s=bpy.context.scene; ob=[K.poser('v_'+k,m,H.matiere(k),.6) for k,m in G.items()]; o=K.reunir(ob,'VOLANT'); K.deplier(o,.002)
    w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[1].default_value=1.0; w.light_settings.distance=.10; a=K.cuire(o,1024,'AO',64,5)[...,0]; c=K.cuire(o,1024,'DIFFUSE',4,5,{'COLOR'})[...,:3]; Image.fromarray((K.srgb(c*(.25+1.1*np.clip(a,0,1))[...,None])*255).astype('uint8')).save(OUT+'volant.png',optimize=True)
    im=Image.new('RGB',(256,256),(14,14,16)); d=ImageDraw.Draw(im); d.ellipse((6,6,250,250),outline=(236,140,6),width=8); [d.polygon([(70+i*44+q,y) for q,y in((20,62),(48,62),(28,194),(0,194))],fill=(236,140,6)) for i in range(3)]; im.save(OUT+'ecusson.png')
    m=('MATERIAL "volant" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.16 0.16 0.16 spec 0.04 0.04 0.04 shi 12 trans 0 ',)
    for f,r in(('steerhr.acc',1),('steerlr.acc',.18)):
        q=o
        if r<1: q=o.copy(); q.data=o.data.copy(); bpy.context.collection.objects.link(q); K.alleger(q,r,False)
        ac=K.Acc(m); ac.ajoute(q,'VOLANT_s_0','volant.png',0); e=bpy.data.meshes.new('e'); t=np.linspace(0,2*math.pi,33)[:-1]; e.from_pydata([B((xe-.0012,.0208*math.sin(p),.0208*math.cos(p))) for p in t],[],[tuple(range(32))]); e.update(); uv=e.uv_layers.new(name='uv')
        for l in e.loops: p=t[l.vertex_index]; uv.data[l.index].uv=(.5+.48*math.cos(p),.5+.48*math.sin(p))
        eo=bpy.data.objects.new('e',e); bpy.context.collection.objects.link(eo); ac.ajoute(eo,'ECUSSON_s_0','ecusson.png',0); ac.ecrit(OUT+f)
