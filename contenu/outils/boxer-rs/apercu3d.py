"""Images du launcher, d'apres les fichiers du jeu. python3 apercu3d.py <dossier de la voiture> <sortie> [peinture ...]"""
from vue import *
import sys,re,os
D,OUT,SK=sys.argv[1],sys.argv[2],['']+[a for a in sys.argv[3:] if a!='-g']; GR='-g' in sys.argv
def lire(path):
    L=open(path,encoding='latin1').read().split('\n'); i=0; out=[]
    while i<len(L):
        if L[i].startswith('name'): n=L[i][6:-1]
        elif L[i].startswith('texture') and 'base' in L[i]: t=L[i].split('"')[1]
        elif L[i].startswith('numvert'): k=int(L[i].split()[1]); V=np.array([[float(q) for q in l.split()[:3]] for l in L[i+1:i+1+k]]); i+=k
        elif L[i].startswith('numsurf'):
            k=int(L[i].split()[1]); R=[[s.split() for s in L[i+4+6*j:i+7+6*j]] for j in range(k)]; T=[[int(q[0]) for q in r] for r in R]; U=[[float(q[1]),float(q[2])] for r in R for q in r]; out.append((n,t,V,T,U)); i+=6*k
        i+=1
    return out
def matt(t,sk,n):
    b,e=t.rsplit('.',1); f=D+'%s-%s.%s'%(b,sk,e) if sk and os.path.exists(D+'%s-%s.%s'%(b,sk,e)) else D+t; m=bpy.data.materials.new(t); m.use_nodes=True; nt=m.node_tree; p=nt.nodes['Principled BSDF']; x=nt.nodes.new('ShaderNodeTexImage'); x.image=bpy.data.images.load(f); nt.links.new(x.outputs[0],p.inputs['Base Color'])
    if n.startswith(('WI','RIM')): nt.links.new(x.outputs[1],p.inputs['Alpha']); p.inputs['Roughness'].default_value=.02
    elif n.startswith(('CARR','LAQ','BOUCH','DETAILS')): p.inputs['Roughness'].default_value=.38; p.inputs['Coat Weight'].default_value=1; p.inputs['Coat Roughness'].default_value=.03
    elif n.startswith(('FEUX','CADR','DASH','ECRAN')): nt.links.new(x.outputs[0],p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=.8
    else: p.inputs['Roughness'].default_value=.6
    return m
def piece(ps,sk,f=lambda V:V,flip=False):
    for n,t,V,T,U in ps:
        if n.startswith('DOUBLURE'): continue
        o=mesh(n,[B(v) for v in f(V)],[q[::-1] if flip else q for q in T],matt(t,sk,n)); u=o.data.uv_layers.new(name='uv'); U2=[c for k in range(len(T)) for c in (U[3*k:3*k+3][::-1] if flip else U[3*k:3*k+3])]
        for i,c in enumerate(U2): u.data[i].uv=c
corps=lire(D+'sc-boxer-rs.acc'); roue=lire(D+'roue-rs0.acc'); vol=lire(D+'steerhr.acc'); FR={(q,a):lire(D+q+('-av' if a else '-ar')+'.acc') for q in('disque','etrier') for a in(True,False)}
for sk in SK:
    reset(); studio(1.0); piece(corps,sk)
    a=math.radians(12); piece(vol,sk,lambda V:np.c_[.70+V[:,0]*math.cos(a)+V[:,1]*math.sin(a)*1,.597+V[:,1]*math.cos(a)-V[:,0]*math.sin(a),V[:,2]-.2924])
    for x,z,d,w,y in((1.249,.815,.70,.275,.270),(-1.208,.791,.7344,.335,.287)):
        for s in(-1,1):
            r=s*(0.0 if x<0 else -.38); c_,s_=math.cos(r),math.sin(r)
            def f(V,s=s): P=V*[d,d,w]; P=P if s<0 else P*[-1,1,-1]; r=-.35 if x>0 else 0; P=np.c_[P[:,0]*math.cos(r)+P[:,2]*math.sin(r),P[:,1],-P[:,0]*math.sin(r)+P[:,2]*math.cos(r)]; return P+[x,y,s*z]
            piece(roue,sk,f)
            def g(V,s=s): P=V*[1,1,1 if s<0 else -1]; r=-.35 if x>0 else 0; return np.c_[P[:,0]*math.cos(r)+P[:,2]*math.sin(r),P[:,1],-P[:,0]*math.sin(r)+P[:,2]*math.cos(r)]+[x,y,s*z]
            for q in('disque','etrier'): piece(FR[q,x>0],sk,g,flip=s>0)
    bpy.ops.mesh.primitive_plane_add(size=60,location=(0,0,-.08)); bpy.context.object.data.materials.append(mat('sol',(.035,.036,.04),.35))
    bpy.context.scene.world.node_tree.nodes['Background'].inputs[1].default_value=.22
    b=OUT+'sc-boxer-rs'+('-'+sk if sk else ''); shot('/tmp/ap.png',B((4.75,1.05,3.05)),B((.12,.42,.0)),lens=42,size=(800,500),spp=36)
    from PIL import Image; Image.open('/tmp/ap.png').convert('RGB').save(b+'-preview.jpg',quality=93)
    if GR and not sk:
        for i,(e,t,l) in enumerate((((5.0,1.0,-2.7),(.3,.42,0),50),((-4.9,1.5,-3.0),(-.3,.45,0),50),((4.1,.95,1.75),(1.75,.42,.35),50),((-.05,.93,-.2924),(.9,.70,-.18),17))): shot(OUT+'vue%d.png'%i,B(e),B(t),lens=l,size=(1100,620),spp=36)
