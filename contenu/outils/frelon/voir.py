"""Rendu de controle : voir.py prefixe"""
from details import *
Z=pickle.load(open('details.pkl','rb')); reset(); studio(1.0)
C=dict(caisse=(.62,.63,.65),laque=(.62,.63,.65),carbone=(.03,.031,.034),noir_piece=(.013,.013,.015),maille=(.02,.02,.022),inox=(.5,.48,.45),chrome=(.6,.6,.62),lentille=(.32,.38,.48),led=(1,1,1),feu_fond=(.45,.02,.02),bavette=(.02,.02,.02),sangle=(.6,.02,.02),glace_droite=(.5,.55,.6),glace_gauche=(.5,.55,.6))
def p(n,m,**k): K.poser(n,m,mat(n,C.get(n,(.02,.022,.025)),.35 if n in('caisse','laque') else .3,1 if n in('inox','chrome') else 0,1 if n in('caisse','laque') else 0,**k),.6)
if len(sys.argv)>2:                     # avec la peinture
    from peinture import uv_caisse
    o=K.poser('caisse',Z['caisse'],mat('peint',(.6,)*3,.28,0,1),.6); o.data.uv_layers.new(name='uv').data.foreach_set('uv',uv_caisse(*Z['caisse'])[0].ravel()); nt=o.data.materials[0].node_tree; x=nt.nodes.new('ShaderNodeTexImage'); x.image=bpy.data.images.load(os.path.abspath(sys.argv[2])); nt.links.new(x.outputs[0],nt.nodes['Principled BSDF'].inputs['Base Color'])
else: p('caisse',Z['caisse'])
for n,m in Z['pieces'].items():
    if not n.startswith('w_'): p(n,m,emit=1.5 if n=='led' else 0)
for n in('glaces','parebrise','lunette','caoutchouc','ouies','grille','plancher','poignees','prise'): p(n,G[n][:2])
for cx in(AV,AR):
    for s in(-1,1):
        v,f=O.tour([(0,-.06),(.19,-.07),(.229,-.10),(.235,-.105),(.30,-.105),(.325,-.085),(.325,.085),(.30,.10),(0,.1)],(cx,YR,s*.803),(0,0,1 if s<0 else -1),48); K.poser('r',(v,f),mat('pneu',(.03,.03,.03),.7),.5)
bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,SOL)); bpy.context.object.data.materials.append(mat('sol',(.3,.31,.33),.8))
for i,(e,t,l) in enumerate((((4.3,1.05,2.9),(.15,.42,0),55),((-4.4,1.35,3.0),(-.15,.45,0),55),((-.1,.5,7.5),(-.1,.5,0),62),((6.5,.8,0),(0,.5,0),75),((-6.5,.8,0),(0,.5,0),75),((2.2,.55,2.6),(.55,.35,.8),62),((3.6,.9,1.3),(1.6,.5,.25),70))): shot(sys.argv[1]+'%d.png'%i,B(e),B(t),l,size=(1000,560),spp=12)
