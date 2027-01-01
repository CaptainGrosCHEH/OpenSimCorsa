"""Peinture en 4096 et ecriture des modeles exterieurs."""
import os
from final import *
SRC=os.environ['DEPOT']+'/contenu/outils/boxer/ls2-boxer-96rsr.png'
F1='/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf'
a0=np.asarray(Image.open(SRC).convert('RGBA')).astype('f4'); TT=2048
r,g_,b=a0[...,0],a0[...,1],a0[...,2]; bleu=np.clip((b-r)/np.maximum(b,1)*2-.6,0,1)*(b>=g_); bleu[:int(.346*TT),:int(.49*TT)]=0; bleu[int(.115*TT):int(.225*TT),int(.59*TT):]=0
lum=np.clip(b/116.,0,1.25).astype('f4'); med=cv2.medianBlur((np.clip(lum,0,1)*255).astype('uint8'),25).astype('f4')/255; tr_=np.clip((med-lum)*3.2-.12,0,1)*(bleu>.5); tr_=cv2.resize(tr_,(N,N),interpolation=cv2.INTER_CUBIC); tr_=cv2.GaussianBlur(tr_,(0,0),.8); tr_=np.clip((tr_-.30)/.30,0,1); tr_=tr_*tr_*(3-2*tr_)
# les joints qui suivent le tour des ailes tombent la ou l'image est etiree : ils ondulent. On les retire.
_y,_x=np.mgrid[0:N,0:N].astype('f4'); _cx=(_x/N-.4875)/.1757
for _cy in((1-.0033-_y/N)/.1985,(_y/N-.357)/.1985):
    for _c,_r in((1.21,.585),(1.26,.80),(-1.17,.60)):
        _d=np.hypot(_cx-_c,_cy-.27); _bout=(_cy<.56)&(_cy>.40)&(np.sign(_c)==np.sign(_cx))&(abs(_cx)>abs(_c)+.40); tr_=np.where((_d>.36)&(_d<_r)&((_r<.7)|(_cx>1.0)&(_cx<1.62))&(_cy>.02)&(_cy<.80)&~_bout,0,tr_)
BL=np.clip((cv2.resize(cv2.GaussianBlur(bleu.astype('f4'),(0,0),.7),(N,N),interpolation=cv2.INTER_CUBIC)-.5)*3+.5,0,1); HAUT=cv2.resize(a0,(N,N),interpolation=cv2.INTER_CUBIC).clip(0,255)
ao=np.load('ao.npy').astype('f4'); m=np.isnan(ao); q=np.where(m,0,ao); W_=(~m).astype('f4'); q2=cv2.GaussianBlur(q,(0,0),1.3); w2=cv2.GaussianBlur(W_,(0,0),1.3); ao=np.where(w2>.05,q2/np.maximum(w2,.05),1.); AO=cv2.resize(ao.astype('f4'),(N,N),interpolation=cv2.INTER_CUBIC).clip(0,1)
def peinture(rgb,encre,bande,nom):
    k=.36+.68*AO; c=np.array(rgb,'f4')*np.minimum(k,1.03)[...,None]; ecl=np.roll(np.roll(tr_,4,0),2,1); c=c*(1+.22*np.clip(ecl-tr_,0,1)[...,None]); c=c*(1-.93*tr_[...,None])
    img=HAUT.copy(); img[...,:3]=HAUT[...,:3]*(1-BL[...,None])+c*BL[...,None]
    # lame avant et diffuseur : carbone
    yy,xx=np.mgrid[0:N,0:N]; tis=np.where((xx//6+yy//6)%4<2,46,25)
    z=(slice(int(.53*N),int(.83*N)),slice(int(.965*N),int(.995*N))); u=(img[z][...,:3].max(-1)<40)&(BL[z]<.5); img[z][u]=np.dstack([tis,tis,tis*1.04,np.full_like(tis,255)])[z][u]
    # grille du bouclier : nid d'abeille ajoure
    x0,x1,y0,y1=int(.931*N),int(.992*N),int(.345*N),int(.52*N); y,x=np.mgrid[y0:y1,x0:x1].astype('f4'); s=15.; d=np.minimum(*[np.hypot((x-ox+s/2)%s-s/2,(y-oy+s*.866)%(s*1.732)-s*.866) for ox,oy in((0,0),(s/2,s*.866))]); trou=d<5.7; img[y0:y1,x0:x1,:3]=np.where(trou,4,46)[...,None]; img[y0:y1,x0:x1,3]=np.where(trou,150,255)
    im=Image.fromarray(img.clip(0,255).astype('uint8'),'RGBA'); d=ImageDraw.Draw(im)
    droite=lambda y:(1-.0033-.1985*y)*N; gauche=lambda y:N*.357+(droite(0)-droite(y))
    f=ImageFont.truetype(F1,4*96); t=Image.new('L',(3400,520)); ImageDraw.Draw(t).text((20,20),'BOXER  RS',font=f,fill=255); t=t.crop(t.getbbox()); t=t.resize((t.width//4,t.height//4),Image.LANCZOS); px=lambda x:(.1757*x+.4875)*N
    for y,dd,tt in((droite(.275),1,t),(gauche(.275),-1,t.transpose(Image.ROTATE_180))):
        im.paste((*encre,255),(int(px(-.02)-t.width/2),int(y-t.height/2)),tt)
        for h,e in((48,6),(62,2)): d.rectangle((px(-.78),y+dd*h-e,px(.80),y+dd*h+e),fill=(*bande,255))
    im.save(OUT+nom,optimize=True)
def feux():
    H,L=256,1024; y,x=np.mgrid[0:H,0:L].astype('f4'); v=1-y/H; im=np.zeros((H,L,3),'f4'); im[...,0]=74; im[...,1]=5; im[...,2]=5; im+= (8*np.sin(x/3.2)*np.sin(y/3.2))[...,None]*[1,.1,.1]
    for c,w,k in((.24,.060,1.),(.50,.060,1.),(.76,.060,1.)):
        g=np.exp(-((v-c)/w)**4); h=np.exp(-((v-c)/(w*2.6))**2); seg=.80+.20*np.cos(x/L*2*math.pi*46); im+=h[...,None]*np.array([70,4,3])*k; im=im*(1-g[...,None])+g[...,None]*(np.array([255,46,34])*seg[...,None])
    amb=np.clip((x/L-.80)/.012,0,1); a=np.exp(-((v-.5)/.30)**8)*amb; seg=.72+.28*np.cos(y/H*2*math.pi*11); im=im*(1-amb[...,None])+amb[...,None]*np.array([60,22,4]); im=im*(1-a[...,None])+a[...,None]*np.array([255,136,20])*seg[...,None]
    Image.fromarray(im.clip(0,255).astype('uint8')).save(OUT+'feux.png')
if __name__=='__main__':
    for rgb,e,b_,n in(((96,168,28),(12,13,14),(14,15,16),ID+'.png'),((224,86,12),(12,13,14),(14,15,16),ID+'-orange.png'),((220,222,224),(186,20,20),(186,20,20),ID+'-blanc.png')): peinture(rgb,e,b_,n)
    feux(); v=np.zeros((64,64,4),'uint8'); v[:32,:32]=(10,13,15,46); v[:32,32:]=(8,10,12,110); v[32:,:32]=(200,210,220,16); v[32:,32:]=(255,255,255,255); Image.fromarray(v,'RGBA').save(OUT+'verre.png')
    bpy.ops.wm.open_mainfile(filepath=os.path.abspath('corps.blend')); ob={o.name:o for o in bpy.data.objects}
    z=np.load('feu.npz'); fe=K.poser('feu_fond',(z['V'],z['T']),mat('f',(.5,)*3),.6); u=fe.data.uv_layers.new(name='uv'); P3=[fe.data.vertices[l.vertex_index].co for l in fe.data.loops]; S_=np.array([abs(p.y)+max(0,p.x+2.19)*.9 for p in P3]); Z_=np.array([p.z for p in P3]); X_=np.array([p.x for p in P3])
    lo,hi=S_.min(),S_.max(); print('feu',lo,hi)
    for i,(s_,h_) in enumerate(zip(S_,Z_)): u.data[i].uv=((s_-lo)/(hi-lo)*.98+.01,(h_-.505)/.165)
    def un(o,p):
        for d in o.data.uv_layers.active.data: d.uv=p
    un(ob['phare'],(.25,.25)); un(ob['feu'],(.25,.25))
    ve=ob['verre']; uv=ve.data.uv_layers.active
    for p in ve.data.polygons:
        t=(.25,.75) if p.center.x>.0 and p.normal.x>.25 and abs(p.normal.y)<.75 else (.75,.75)
        for i in p.loop_indices: uv.data[i].uv=t
    T_=ID+'.png'; c_=ob['caoutchouc']; uv=c_.data.uv_layers.active
    for p in c_.data.polygons:
        if uv.data[p.loop_indices[0]].uv[0]>.3:
            for i in p.loop_indices: uv.data[i].uv=(.047,.985)
    # doublure noire sous le toit et les montants : aucun jour entre la caisse et la garniture
    q=G['caisse_loin']; c=q[0][q[1]].mean(1); mm=(c[:,1]>.745)&(c[:,0]>-1.50)&(c[:,0]<.88)&(abs(c[:,2])<.80); nq=M.normals(q[0],q[1]); db=K.poser('doublure',(q[0]+nq*.012,q[1][mm][:,::-1]),mat('f',(.5,)*3),.6); db.data.uv_layers.new(name='uv'); un(db,(.047,.985))
    q=G['caoutchouc']; dc=K.poser('doublure2',(q[0]+M.normals(q[0],q[1])*.012,q[1][:,::-1]),mat('f',(.5,)*3),.6); dc.data.uv_layers.new(name='uv'); un(dc,(.047,.985))
    # faces de la caisse tournees vers l'habitacle : noires
    uv=ob['CAISSE'].data.uv_layers.active
    for p in ob['CAISSE'].data.polygons:
        x,y,z=p.center.x,p.center.z,-p.center.y
        if y>.75 and -1.5<x<.88 and abs(z)<.80 and (p.normal.x*(0-x)+p.normal.z*(.95-y)-p.normal.y*(0-z))>.02:
            for i in p.loop_indices: uv.data[i].uv=(.047,.985)
    # les triangles sans peinture prennent l'image des plastiques
    def partage(o):
        uv=o.data.uv_layers.active.data; o.data.materials.append(mat('plast',(.5,)*3)); n=0
        for p in o.data.polygons:
            x=sum(uv[i].uv[0] for i in p.loop_indices)/3; y=1-sum(uv[i].uv[1] for i in p.loop_indices)/3
            if BL[int(np.clip(y,0,.9999)*N),int(np.clip(x,0,.9999)*N)]<.5: p.material_index=1; n+=1
        print('plastiques',n,len(o.data.polygons))
    partage(ob['CAISSE']); partage(ob['LOIN']); P_='plastiques.png'
    def modele(L,loin=False):
        a=K.Acc()
        for o,n,t,m_,r_ in L:
            if r_<1: q=o.copy(); q.data=o.data.copy(); bpy.context.collection.objects.link(q); K.alleger(q,r_,False); o=q
            if n.startswith('CARROSSERIE'): a.ajoute(o,n,t,m_,garde=[0]); a.ajoute(o,'PLASTIQUES_s_0',P_,1,garde=[1])
            else: a.ajoute(o,n,t,m_)
        return a.o
    C_=[(ob['laque'],'LAQUE_s_0',T_,2),(ob['DETAILS'],'DETAILS_s_0','details.png',2),(ob['caoutchouc'],'JOINTS_s_0',P_,1),(ob['bouchon'],'BOUCHON_s_0',T_,2),(db,'DOUBLURE_s_0',P_,1),(dc,'DOUBLURE_s_1',P_,1),(fe,'FEUX_s_0','feux.png',1),(ob['maille'],'WIGRILLE_s_0',P_,1),(ve,'WIVITRES_s_0','verre.png',1),(ob['phare'],'WIPHARES_s_0','verre.png',2),(ob['feu'],'WIFEUX_s_0','verre.png',2)]
    pickle.dump((modele([(ob['CAISSE'],'CARROSSERIE_s_0',T_,2,1)]+[(*c,1) for c in C_]),modele([(ob['LOIN'],'CARROSSERIE_s_0',T_,2,1)]+[(*c,.25 if c[1] not in('WIGRILLE_s_0',) else 1) for c in C_])),open('exterieur.pkl','wb'))
    # ---- plastiques, carbones et grilles de la caisse : leur image, avec relief et brillance
    from matieres import sobel,sauve
    im=np.asarray(Image.open(OUT+ID+'.png')).astype('f4'); M2=2048; pl=cv2.resize(im,(M2,M2),interpolation=cv2.INTER_AREA); Image.fromarray(pl.clip(0,255).astype('uint8'),'RGBA').save(OUT+'plastiques.png',optimize=True)
    lum2=im[...,:3].max(-1); br=np.full((N,N),.20,'f4'); rel=np.zeros((N,N),'f4'); z=(slice(int(.53*N),int(.83*N)),slice(int(.965*N),int(.995*N))); br[z]=.80; yy,xx=np.mgrid[0:N,0:N]; q=(xx//6+yy//6)%4<2; e=np.where(q,(yy%6+.5)/6,(xx%6+.5)/6); rel[z]=(np.sin(e*math.pi)+.4*q)[z]*.8
    x0,x1,y0,y1=int(.931*N),int(.992*N),int(.345*N),int(.52*N); g=(lum2[y0:y1,x0:x1]>20).astype('f4'); rel[y0:y1,x0:x1]=cv2.GaussianBlur(g,(0,0),1.2)*3; br[y0:y1,x0:x1]=np.where(g>0,.34,0)
    sauve(sobel(cv2.resize(cv2.GaussianBlur(rel,(0,0),.9),(M2,M2),interpolation=cv2.INTER_AREA),.6),OUT+'plastiques-relief.png'); Image.fromarray((cv2.resize(br,(M2,M2),interpolation=cv2.INTER_AREA)*255).astype('uint8')).save(OUT+'plastiques-brillance.png',optimize=True)
