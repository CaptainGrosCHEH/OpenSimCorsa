"""Images faites avec les fichiers du jeu.  apercu.py <dossier de la voiture> <sortie> [-p : images du launcher] [peinture ...]   Vues : 0 avant, 1 arriere, 2 cote, 3 pilote, 4 habitacle, 5 loin"""
import os,sys; ICI=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(1,ICI+'/../boxer-rs')
from vue import *
D,S=sys.argv[1].rstrip('/')+'/',sys.argv[2]; V_=os.path.basename(D[:-1]) if 'wrc-frelon' in D else 'wrc-frelon'; TERRE=V_.endswith('terre'); RN,RL,DY=('roue-te',.185,-.07) if TERRE else ('roue-fr',.215,0); SK=[a for a in sys.argv[3:] if a[0]!='-'] or ['']; LAU='-p' in sys.argv; VUES=[int(q) for a in sys.argv if a.startswith('-v') for q in a[2:]] or [0,1,2,3,4,5]
_s=open(ICI+'/../boxer-rs/apercu3d.py').read(); exec(_s[_s.index("def lire(path):"):_s.index("def matt(")]); exec(_s[_s.index("def piece("):_s.index("corps=lire(")])
def matt(t,sk,n):
    b,e=t.rsplit('.',1); f=D+'%s-%s.%s'%(b,sk,e) if sk and os.path.exists(D+'%s-%s.%s'%(b,sk,e)) else D+t; m=bpy.data.materials.new(t); m.use_nodes=True; nt=m.node_tree; p=nt.nodes['Principled BSDF']; x=nt.nodes.new('ShaderNodeTexImage'); x.image=bpy.data.images.load(os.path.abspath(f)); nt.links.new(x.outputs[0],p.inputs['Base Color'])
    if n.startswith(('WI','RIM','pare')): nt.links.new(x.outputs[1],p.inputs['Alpha']); p.inputs['Roughness'].default_value=.02
    elif n.startswith(('CARR','LAQ')): p.inputs['Roughness'].default_value=.34; p.inputs['Coat Weight'].default_value=1; p.inputs['Coat Roughness'].default_value=.03
    elif n.startswith(('FEUX','CADR','DASH','ECRAN')): nt.links.new(x.outputs[0],p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=.8
    else: p.inputs['Roughness'].default_value=.5
    return m
for sk in SK:
    sk=sk.strip('-') if sk!='base' else ''
    def scene(corps,det=True):
        reset(); studio(1.0); piece(corps,sk)
        if det and os.path.exists(D+'steerhr.acc'):
            import json; X,Y,Z_,A_=json.load(open(ICI+'/volant.json')); a=math.radians(A_); piece(lire(D+'steerhr.acc'),sk,lambda V:np.c_[X+V[:,0]*math.cos(a)+V[:,1]*math.sin(a),Y+V[:,1]*math.cos(a)-V[:,0]*math.sin(a),V[:,2]+Z_])
        for x in(1.083,-1.378):
            r=-.35 if x>0 else 0; R_=lambda P:np.c_[P[:,0]*math.cos(r)+P[:,2]*math.sin(r),P[:,1],-P[:,0]*math.sin(r)+P[:,2]*math.cos(r)]
            for s in(-1,1):
                piece(roue,sk,lambda V,s=s:R_(V*[.65,.65,RL]*([1,1,1] if s<0 else [-1,1,-1]))+[x,.215+DY,s*.809])
                for q in('disque','etrier'): piece(FR[q,x>0],sk,lambda V,s=s:R_(V*[1,1,1 if s<0 else -1])+[x,.215+DY,s*.809],flip=s>0)
        bpy.ops.mesh.primitive_plane_add(size=60,location=(0,0,-.11+DY)); bpy.context.object.data.materials.append(mat('sol',(.035,.036,.04) if LAU else (.25,.26,.27),.35 if LAU else .8))
    roue=lire(D+RN+'0.acc'); FR={(q,a):lire(D+q+('-av' if a else '-ar')+'.acc') for q in('disque','etrier') for a in(True,False)}; scene(lire(D+V_+'.acc'))
    if LAU:
        bpy.context.scene.world.node_tree.nodes['Background'].inputs[1].default_value=.22; shot('/tmp/ap.png',B((4.35,1.05,2.95)),B((.0,.46,.0)),lens=42,size=(800,500),spp=48)
        from PIL import Image; Image.open('/tmp/ap.png').convert('RGB').save(S+V_+('-'+sk if sk else '')+'-preview.jpg',quality=93); continue
    for i,(e,t,l) in enumerate((((4.3,1.05,-2.9),(.1,.42,0),55),((-4.4,1.35,-3.0),(-.1,.45,0),55),((-.1,.6,-7.5),(-.1,.5,0),62),((-.42,.93,-.36),(1,.74,-.20),17),((-1.25,1.10,.05),(.6,.55,0),16),((4.3,1.05,-2.9),(.1,.42,0),55))):
        if i not in VUES: continue
        if i==5: scene(lire(D+V_+'-loin.acc'),False)
        shot(S+'%d.png'%i,B(e),B(t),lens=l,size=(1000,560),spp=20)
