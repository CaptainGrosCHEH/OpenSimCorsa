"""Pilote du jeu aux couleurs de la Frelon, boucle de secours du son et compteurs de l'ancien affichage.  equipage.py <sortie>, depuis la racine du depot"""
import glob,os,sys,shutil,wave,colorsys,numpy as np
from PIL import Image
OUT,B=sys.argv[1],'contenu/cars/models/sc-boxer-rs/'
for f in glob.glob(B+'driver*.acc'): open(OUT+os.path.basename(f),'w',newline='\n').write(open(f,encoding='latin1').read().replace('driver-sc-boxer-rs.png','driver-wrc-frelon.png'))
i=Image.open(B+'driver-sc-boxer-rs.png'); a=np.asarray(i.convert('RGBA')).astype('f4').copy(); h=np.asarray(i.convert('RGB').convert('HSV')).astype('f4'); m=(h[...,1]>70)&(h[...,2]>40); v=h[...,2]/255
for k,c in enumerate((236,140,6)): a[...,k]=np.where(m,v*c*1.05,a[...,k])
Image.fromarray(a.clip(0,255).astype('uint8')).save(OUT+'driver-wrc-frelon.png',optimize=True); print('pilote recolore :',round(float(m.mean()),2),i.size)
for n in('rpm','speed'): shutil.copy(B+'sc-boxer-rs-%s.png'%n,OUT+'wrc-frelon-%s.png'%n)
w='/tmp/wrc-frelon-dehors.wav'          # ecrit par contenu/outils/banc/son.py wrc-frelon
if os.path.exists(w):
    q=wave.open(w); r=q.getframerate(); d=np.frombuffer(q.readframes(q.getnframes()),'i2').reshape(-1,q.getnchannels())[:,0]; print('son',r,len(d)/r,'s'); t=int(5.5*r); n=int(r*.99); x=d[t:t+n+2000].astype('f4'); f=np.linspace(0,1,2000); x[:2000]=x[:2000]*f+x[n:n+2000]*(1-f); x=x[:n]; x=x/abs(x).max()*26000; o=wave.open(OUT+'frelon.wav','w'); o.setnchannels(1); o.setsampwidth(2); o.setframerate(r); o.writeframes(x.astype('i2').tobytes()); o.close()
