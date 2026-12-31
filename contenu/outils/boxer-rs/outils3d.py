"""Pieces simples faites avec Blender, en axes du jeu (x avant, y haut, z droite). Chaque fonction renvoie (sommets, triangles)."""
import bpy,bmesh,math,numpy as np
from mathutils import Vector
B=lambda p:(p[0],-p[2],p[1])
def fin(o):
    dg=bpy.context.evaluated_depsgraph_get(); e=o.evaluated_get(dg); me=e.to_mesh(); me.calc_loop_triangles()
    V=np.array([v.co[:] for v in me.vertices]).reshape(-1,3); T=np.array([t.vertices[:] for t in me.loop_triangles]).reshape(-1,3); e.to_mesh_clear(); d=o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(d)
    return np.c_[V[:,0],V[:,2],-V[:,1]],T
def obj(V,F):
    me=bpy.data.meshes.new('t'); me.from_pydata([B(v) for v in V],[],[tuple(map(int,f)) for f in F]); me.update(); bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(me); bm.free()
    o=bpy.data.objects.new('t',me); bpy.context.collection.objects.link(o); return o
def bev(o,w,seg=3,angle=30):
    if w>0:
        m=o.modifiers.new('b','BEVEL'); m.width=w; m.segments=seg; m.limit_method='ANGLE'; m.angle_limit=math.radians(angle); m.use_clamp_overlap=True
    return o
def prisme(poly,origin,u,v,ep,b=.002,seg=2):
    """plaque : contour 2D dans le plan (u, v), epaisseur ep suivant u x v, aretes arrondies"""
    O,u,v=(np.asarray(q,float) for q in(origin,u,v)); w=np.cross(u,v); w/=np.linalg.norm(w); n=len(poly); P=[O+u*a+v*c-w*ep/2 for a,c in poly]+[O+u*a+v*c+w*ep/2 for a,c in poly]
    F=[list(range(n))[::-1],list(range(n,2*n))]+[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]
    return fin(bev(obj(P,F),b,seg))
def boite(c,t,b=.004,seg=3,rot=(0,0,0)):
    h=np.asarray(t,float)/2; P=np.array([[x,y,z] for x in(-1,1) for y in(-1,1) for z in(-1,1)])*h; F=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]
    a,bb,g=(math.radians(q) for q in rot); Rx=np.array([[1,0,0],[0,math.cos(a),-math.sin(a)],[0,math.sin(a),math.cos(a)]]); Ry=np.array([[math.cos(bb),0,math.sin(bb)],[0,1,0],[-math.sin(bb),0,math.cos(bb)]]); Rz=np.array([[math.cos(g),-math.sin(g),0],[math.sin(g),math.cos(g),0],[0,0,1]])
    V,T=fin(bev(obj(P,F),min(b,h.min()*.95),seg)); return V@(Rz@Ry@Rx).T+np.asarray(c),T
def grille(P,ferme_u=False,ferme_v=False,bouts=False):
    """surface tendue sur une grille de points (n, m, 3)"""
    P=np.asarray(P,float); n,m=P.shape[:2]; V=P.reshape(-1,3); F=[]
    for i in range(n if ferme_u else n-1):
        for j in range(m if ferme_v else m-1):
            a,b,c,d=i*m+j,((i+1)%n)*m+j,((i+1)%n)*m+(j+1)%m,i*m+(j+1)%m; F+=[(a,b,c),(a,c,d)]
    if bouts:
        V=np.vstack([V,P[0].mean(0),P[-1].mean(0)]); k=n*m
        for j in range(m if ferme_v else m-1): F+=[(k,j,(j+1)%m),(k+1,(n-1)*m+(j+1)%m,(n-1)*m+j)]
    F=np.array(F); return V,F
def dehors(m,c=None):
    """oriente un volume ferme vers l'exterieur"""
    V,T=m; vol=(V[T[:,0]]*np.cross(V[T[:,1]],V[T[:,2]])).sum()
    return (V,T[:,::-1]) if vol<0 else (V,T)
def lisse(pts,n=8):
    p=np.asarray(pts,float); p=np.vstack([2*p[0]-p[1],p,2*p[-1]-p[-2]]); o=[]
    for i in range(1,len(p)-2):
        a,b,c,d=p[i-1:i+3]
        for t in np.arange(n)/n: o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return np.array(o+[p[-2]])
def tube(path,r,n=14,bouts=True):
    p=np.asarray(path,float); t=np.gradient(p,axis=0); t/=np.linalg.norm(t,axis=1)[:,None]; r=np.broadcast_to(np.asarray(r,float),(len(p),)); ref=np.array([.13,.31,.94]) if abs(t@[.13,.31,.94]).max()<.93 else np.array([.9,.4,.1])
    a=np.cross(t[0],ref); a/=np.linalg.norm(a); R=[]
    for i in range(len(p)):
        a=a-t[i]*(a@t[i]); a/=np.linalg.norm(a); b=np.cross(t[i],a); th=np.arange(n)*2*math.pi/n; R.append(p[i]+r[i]*(np.cos(th)[:,None]*a+np.sin(th)[:,None]*b))
    return dehors(grille(R,ferme_v=True,bouts=bouts))
def tour(profil,centre,axe,n=48,ouvert=True):
    """revolution d'un profil (rayon, position sur l'axe)"""
    k=np.asarray(axe,float)/np.linalg.norm(axe); a=np.cross(k,[.2,.9,.37]); a/=np.linalg.norm(a); b=np.cross(k,a); th=np.arange(n)*2*math.pi/n; C=np.asarray(centre,float)
    return grille([[C+k*z+r*(math.cos(q)*a+math.sin(q)*b) for q in th] for r,z in profil],ferme_v=True)
def vers(m,point):
    """oriente une surface ouverte pour qu'on la voie depuis ce point"""
    V,T=m; n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); c=V[T].mean(1); return (V,T[:,::-1]) if ((np.asarray(point)-c)*n).sum()<0 else (V,T)
def double(m): V,T=m; return np.vstack([V,V]),np.vstack([T,T[:,::-1]+len(V)])
