import bpy,math,numpy as np
from mathutils import Vector
# axes du jeu (x avant, y haut, z droite) -> blender (x avant, y gauche, z haut)
def B(p): return (p[0],-p[2],p[1])
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
def mat(name,col,rough=.5,metal=0,coat=0,trans=0,emit=0):
    m=bpy.data.materials.get(name)
    if m: return m
    m=bpy.data.materials.new(name); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=(*col,1); b.inputs['Roughness'].default_value=rough; b.inputs['Metallic'].default_value=metal
    b.inputs['Coat Weight'].default_value=coat; b.inputs['Transmission Weight'].default_value=trans
    if emit: b.inputs['Emission Color'].default_value=(*col,1); b.inputs['Emission Strength'].default_value=emit
    return m
def mesh(name,V,F,m=None,smooth=True):
    me=bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in V],[],[tuple(f) for f in F]); me.update()
    o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o)
    if m: me.materials.append(m)
    if smooth: me.polygons.foreach_set('use_smooth',[True]*len(me.polygons))
    return o
def studio(strength=.9):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.device='CPU'
    w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.6,.68,1); w.node_tree.nodes['Background'].inputs[1].default_value=strength*.6
    for loc,size,e in(((0,0,6),(7,1.6),420),((1,6,4),(6,.8),260),((1,-6,4),(6,.8),260),((7,0,3),(3,1),140),((-7,0,3),(3,1),140)):
        l=bpy.data.lights.new('a','AREA'); l.shape='RECTANGLE'; l.size,l.size_y=size; l.energy=e; o=bpy.data.objects.new('a',l); o.location=loc
        o.rotation_euler=(Vector((0,0,.5))-Vector(loc)).to_track_quat('-Z','Y').to_euler(); bpy.context.collection.objects.link(o)
def shot(path,eye,target,lens=50,ortho=None,size=(960,540),spp=24):
    s=bpy.context.scene; c=bpy.data.cameras.new('c'); o=bpy.data.objects.new('c',c); bpy.context.collection.objects.link(o)
    o.location=eye; o.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler(); c.clip_start=.02
    if ortho: c.type='ORTHO'; c.ortho_scale=ortho
    else: c.lens=lens
    s.camera=o; s.render.resolution_x,s.render.resolution_y=size; s.cycles.samples=spp; s.cycles.use_denoising=True; s.view_settings.view_transform='AgX' if 'AgX' in [v.name for v in s.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Standard'
    s.render.filepath=path; s.render.image_settings.file_format='PNG'; bpy.ops.render.render(write_still=True)
def load(path):
    out,name,tex,v,tri=[],'','',[],[]
    lines=open(path,encoding='latin1').read().replace('\r','').split('\n'); i=0
    while i<len(lines):
        l=lines[i]
        if l.startswith('OBJECT'): name=tex=''
        elif l.startswith('name'): name=l[6:-1]
        elif l.startswith('texture') and not tex: tex=l.split('"')[1]
        elif l.startswith('numvert'):
            n=int(l.split()[1]); v=[[float(x) for x in s.split()[:3]] for s in lines[i+1:i+1+n]]; i+=n; tri=[]
        elif l.startswith('SURF'):
            strip=int(l.split()[1],0)&15==4; n=int(lines[i+2].split()[1]); r=[int(s.split()[0]) for s in lines[i+3:i+3+n]]; i+=2+n
            for k in range(n-2):
                t=(r[k],r[k+1],r[k+2]) if strip else (r[0],r[k+1],r[k+2])
                if strip and k%2: t=t[::-1]
                if len(set(t))==3: tri.append(t)
        elif l.startswith('kids 0') and tex: out.append((name,tex,np.array(v),tri))
        i+=1
    return out
