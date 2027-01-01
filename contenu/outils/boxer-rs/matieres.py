"""Relief (-relief.png) et brillance (-brillance.png) : habitacle, pieces, plastiques de la carrosserie."""
import os
from habitacle import *
import cv2
BRI=dict(alcantara=.03,cuir=.27,plastique=.24,noir_mat=.14,carbone=.42,metal=.56,metal_noir=.46,alu=.38,moquette=.0,tissu=.04,rouge=.16,rouge_laque=.55,fil=.14,arceau=.46,toit=.0,grille=.26,glace=.85,diode=.62,jaune=.42,blanc=.34)
REL=dict(alcantara=(.00045,.5),toit=(.00045,.4),cuir=(.0008,.42),plastique=(.0005,.5),noir_mat=(.0004,.4),carbone=(.0005,.28),moquette=(.0007,.45),tissu=(.0006,.45),rouge=(.0006,.45),alu=(.0003,.35))
def sobel(h,f):
    """hauteur -> relief, vert vers le haut"""
    gx=cv2.Sobel(h.astype('f4'),-1,1,0,ksize=3)*f/8; gy=cv2.Sobel(h.astype('f4'),-1,0,1,ksize=3)*f/8; n=np.dstack([-gx,gy,np.ones_like(gx)]); n/=np.linalg.norm(n,axis=2)[...,None]; return n
def sauve(n,path): a=np.clip(n*127.5+128,0,255); Image.fromarray((np.round(a/3)*3).clip(0,255).astype('uint8')).save(path,optimize=True)
def grain(k):
    """image de hauteur de chaque matiere"""
    N=512; y,x=np.mgrid[0:N,0:N].astype('f4'); rng=np.random.default_rng(11); per=lambda s:(lambda a:(a-a.min())/(a.max()-a.min()))(A.noise(N,s))
    if k=='cuir':              # cellules du cuir
        p=rng.random((900,2))*N; d=np.full((2,N,N),1e9,'f4')
        for ox in(-N,0,N):
            for oy in(-N,0,N):
                for a,b in p+[ox,oy]:
                    if -30<a<N+30 and -30<b<N+30:
                        x0,x1,y0,y1=[int(np.clip(q,0,N)) for q in(a-45,a+46,b-45,b+46)]; q=np.hypot(x[y0:y1,x0:x1]-a,y[y0:y1,x0:x1]-b); s=d[:,y0:y1,x0:x1]; m=q<s[0]; s[1]=np.where(m,s[0],np.minimum(s[1],q)); s[0]=np.where(m,q,s[0])
        return np.clip((d[1]-d[0])/5,0,1)**.6*.9+.1*per(1.5),.045
    if k=='carbone': q=(x//32+y//32)%4<2; e=np.where(q,(y%32)/32,(x%32)/32); return np.sin(e*math.pi)**.6*.8+np.where(q,.2,0),.032
    if k in('tissu','moquette'): return np.abs(np.sin(x/N*math.pi*16))*np.where((y//32)%2==0,1,.4)+.2*per(1.2),.05
    if k=='rouge': return np.abs(np.sin(x/N*math.pi*40)),.10
    if k in('alcantara','toit'): return .6*per(1.2)+.4*per(3),.10
    return per(1.8),.06
def cuire_habitacle():
    bpy.ops.wm.open_mainfile(filepath=os.path.abspath('habitacle.blend')); h=bpy.data.objects['HABITACLE']; bpy.context.scene.render.engine='CYCLES'
    noms=[m.name[2:].split('.')[0] for m in h.data.materials]
    for m,k in zip(h.data.materials,noms):
        if k not in REL: continue
        g,t=grain(k); ht=(np.clip(g,0,1)*65535).astype('uint16'); p='/tmp/haut-%s.png'%k; cv2.imwrite(p,ht); nt=m.node_tree; b=nt.nodes['Principled BSDF']; im=bpy.data.images.load(p); im.colorspace_settings.name='Non-Color'
        x=nt.nodes.new('ShaderNodeTexImage'); x.image=im; x.projection='BOX'; x.projection_blend=.15; tc=nt.nodes.new('ShaderNodeTexCoord'); mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(1/t,)*3; nt.links.new(tc.outputs['Object'],mp.inputs[0]); nt.links.new(mp.outputs[0],x.inputs[0])
        bu=nt.nodes.new('ShaderNodeBump'); bu.inputs['Distance'].default_value=REL[k][0]; bu.inputs['Strength'].default_value=REL[k][1]; nt.links.new(x.outputs[0],bu.inputs['Height']); nt.links.new(bu.outputs[0],b.inputs['Normal'])
    a=K.cuire(h,4096,'NORMAL',4,4); n=a[...,:3]*2-1; n[a[...,3]<=0]=(0,0,1); sauve(n,OUT+'habitacle-relief.png'); print('pente',np.abs(n[...,:2]).mean(),np.percentile(np.abs(n[...,0]),99))
    im=Image.new('L',(2048,2048)); d=ImageDraw.Draw(im); uv=h.data.uv_layers.active.data
    for f in h.data.polygons:
        p=[(uv[i].uv[0]*2048,(1-uv[i].uv[1])*2048) for i in f.loop_indices]; c=int(255*BRI.get(noms[f.material_index],.2)); d.polygon(p,fill=c); d.line(p+p[:1],fill=c,width=2)
    im.save(OUT+'habitacle-brillance.png',optimize=True)
if __name__=='__main__':
    cuire_habitacle()
    # ---- pieces exterieures
    bpy.ops.wm.open_mainfile(filepath=os.path.abspath('corps.blend')); dt=bpy.data.objects['DETAILS']; B2=dict(carbone=.80,noir_piece=.30,grille_fond=.10,inox=.74,chrome=.95,lentille=1.,led=.5); N=2048
    im=Image.new('L',(N,N)); d=ImageDraw.Draw(im); mc=Image.new('L',(N,N)); dc=ImageDraw.Draw(mc); uv=dt.data.uv_layers.active.data; nm=[m.name[2:].split('.')[0] for m in dt.data.materials]; print(nm)
    for f in dt.data.polygons:
        p=[(uv[i].uv[0]*N,(1-uv[i].uv[1])*N) for i in f.loop_indices]; k=nm[f.material_index]; c=int(255*B2.get(k,.3)); d.polygon(p,fill=c); d.line(p+p[:1],fill=c,width=2)
        if k=='carbone': dc.polygon(p,fill=255)
    im.save(OUT+'details-brillance.png',optimize=True); yy,xx=np.mgrid[0:N,0:N]; q=(xx//5+yy//5)%4<2; e=np.where(q,(yy%5+.5)/5,(xx%5+.5)/5); ht=(np.sin(e*math.pi)+.4*q)*(np.asarray(mc)>0); sauve(sobel(cv2.GaussianBlur(ht.astype('f4'),(0,0),.7),.55),OUT+'details-relief.png')
