"""Depliage, ombres douces et couleurs calculees par Cycles, et ecriture des modeles .acc"""
import bpy,numpy as np,math
from vue import B,mat
from PIL import Image,ImageFilter
def poser(name,m,material,angle=.6):
    V,T=m; me=bpy.data.meshes.new(name); me.from_pydata([B(v) for v in V],[],[tuple(map(int,t)) for t in T]); me.update(); me.validate(); o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o); me.materials.append(material)
    me.polygons.foreach_set('use_smooth',[True]*len(me.polygons))
    if angle<3: sel(o); bpy.ops.object.shade_smooth_by_angle(angle=angle)
    return o
def sel(*obs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
def reunir(obs,name):
    sel(*obs); bpy.ops.object.join() if len(obs)>1 else None; o=bpy.context.view_layer.objects.active; o.name=name; return o
def deplier(o,marge=.002,angle=66):
    if not o.data.uv_layers: o.data.uv_layers.new(name='uv')
    sel(o); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(angle),island_margin=marge,scale_to_bounds=False)
    bpy.ops.uv.average_islands_scale(); bpy.ops.uv.pack_islands(margin=marge); bpy.ops.object.mode_set(mode='OBJECT')
def cuire(o,size,kind='AO',spp=32,marge=6,passes=None,use_denoise=False):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=spp; s.cycles.use_denoising=use_denoise
    w,h=(size,size) if isinstance(size,int) else size
    im=bpy.data.images.new('b',w,h,float_buffer=True,alpha=True); im.colorspace_settings.name='Non-Color' if kind=='AO' else 'Linear Rec.709'
    ns=[]
    for m in o.data.materials:
        n=m.node_tree.nodes.new('ShaderNodeTexImage'); n.image=im; m.node_tree.nodes.active=n; ns.append((m,n))
    sel(o); kw=dict(type=kind,margin=marge,margin_type='EXTEND',use_clear=True)
    if passes: kw['pass_filter']=passes
    bpy.ops.object.bake(**kw); a=np.array(im.pixels[:],'f4').reshape(h,w,4)[::-1].copy()
    for m,n in ns: m.node_tree.nodes.remove(n)
    bpy.data.images.remove(im); return a
def alleger(o,ratio,bords=True):
    if ratio>=1: return o
    if bords:
        import bmesh; g=o.vertex_groups.new(name='b'); bm=bmesh.new(); bm.from_mesh(o.data); idx=[v.index for v in bm.verts if not v.is_boundary]; bm.free(); g.add(idx,1.0,'REPLACE')
    m=o.modifiers.new('d','DECIMATE'); m.ratio=ratio
    if bords: m.vertex_group='b'; m.vertex_group_factor=10
    sel(o); bpy.ops.object.modifier_apply(modifier='d'); return o
class Acc:
    """fichier .acc : objets faits de triangles ; les sommets aux aretes vives sont dedoubles, le jeu lisse les autres"""
    def __init__(s,mats=('MATERIAL "tissu" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.16 0.16 0.16 spec 0 0 0 shi 0 trans 0 ','MATERIAL "satin" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.14 0.14 0.14 spec 0.22 0.22 0.22 shi 40 trans 0 ')): s.mats,s.o,s.n=mats,[],0
    def ajoute(s,o,name,texture,mat=1,echelle=(1,1,1),garde=None):
        me=o.data if hasattr(o,'data') else o; me.calc_loop_triangles(); nl=len(me.loops); LV=np.zeros(nl,int); me.loops.foreach_get('vertex_index',LV)
        N=np.zeros(nl*3); me.corner_normals.foreach_get('vector',N); N=N.reshape(-1,3); UV=np.zeros(nl*2); me.uv_layers.active.data.foreach_get('uv',UV); UV=UV.reshape(-1,2)
        P=np.zeros(len(me.vertices)*3); me.vertices.foreach_get('co',P); P=P.reshape(-1,3); T=np.zeros(len(me.loop_triangles)*3,int); me.loop_triangles.foreach_get('loops',T); T=T.reshape(-1,3)
        if garde is not None:
            mi=np.zeros(len(T),int); me.loop_triangles.foreach_get('material_index',mi); T=T[np.isin(mi,garde)]
        LV0=LV; k=np.c_[LV,np.round(N*20).astype(int)]; _,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); inv=inv.reshape(-1)
        p=P[LV[i]]; n=N[i]; f=lambda q:np.c_[q[:,0],q[:,2],-q[:,1]]; p=f(p)*echelle; n=f(n)
        q=p[inv[T]]; ok=np.linalg.norm(np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]),axis=1)>1e-10; T=T[ok]; us=np.unique(inv[T]); mp=np.full(len(p),-1); mp[us]=np.arange(len(us)); p,n,inv=p[us],n[us],mp[inv]
        L=['OBJECT poly','name "%s"'%name]+['texture "%s" base'%texture]+['numvert %d'%len(p)]
        L+=['%.5f %.5f %.5f %.3f %.3f %.3f'%(*a,*b) for a,b in zip(p,n)]; L.append('numsurf %d'%len(T))
        for t in T:
            L+=['SURF 0x14','mat %d'%mat,'refs 3']
            for l in t: u='%.5f %.5f'%tuple(UV[l]); L.append('%d %s'%(inv[l],u))
        L.append('kids 0'); s.o.append(L); s.n+=len(T)
    def ecrit(s,path):
        open(path,'w',newline='\n').write('\n'.join(['AC3Db',*s.mats,'OBJECT world','kids %d'%len(s.o)]+[l for o in s.o for l in o])+'\n'); print(path,s.n,'triangles')
def srgb(a): a=np.clip(a,0,None); return np.clip(np.where(a<.0031308,a*12.92,1.055*np.maximum(a,1e-9)**(1/2.4)-.055),0,1)
