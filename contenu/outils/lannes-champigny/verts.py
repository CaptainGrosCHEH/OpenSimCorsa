"""Mesure la vegetation d'images (captures ou photos) : luminosite, saturation (0-255), part tres sombre (luminosite < 45).
Usage : verts.py image... ; bande du milieu, sans le ciel ni la route claire. Sert a comparer le jeu a de vraies photos."""
import sys,numpy as np
from PIL import Image
def mesure(f,haut=.0,bas=1.):
    a=np.asarray(Image.open(f).convert('RGB').resize((640,360)),float);a=a[int(haut*360):int(bas*360)];r,g,b=a[...,0],a[...,1],a[...,2];L=.299*r+.587*g+.114*b;mx,mn=a.max(-1),a.min(-1);S=np.where(mx>0,(mx-mn)/np.maximum(mx,1)*255,0)
    v=((g>=r*.97)&(g>b*1.06))|((L<45)&(b<=g*1.12));v&=~((S<22)&(L>60));return v.mean(),L[v].mean(),S[v].mean(),(L[v]<45).mean(),np.percentile(L[v],(10,50,90))
if __name__=='__main__':
    for f in sys.argv[1:]:
        p,l,s,d,q=mesure(f,.0,.62);print('%-34s part %2.0f %%  luminosite %3.0f  saturation %3.0f  tres sombre %2.0f %%  p10/50/90 %s'%(f[-34:],p*100,l,s,d*100,q.round()))
