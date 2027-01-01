"""Bois et haies lus sur la photo (ortho.jpg) : bois.npz (foret, pin), 2,5 m par pixel."""
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter as gf,binary_opening,binary_closing
I=np.asarray(Image.open('ortho.jpg').resize((1520,1600),Image.BOX),float);F=np.asarray(Image.open('ortho.jpg').convert('L'),float)
L=I.mean(2);m=gf(F,2.5);sd=np.sqrt(np.maximum(gf(F*F,2.5)-m*m,0));r=lambda a:a.reshape(1600,2,1520,2).mean((1,3))
m,sd=r(m),r(sd);v=gf(I[...,1]-I[...,0],1.5)
f=(m<66)&(sd>5.2)&(v>2)|(m<52)&(sd>4)&(v>2);f=binary_opening(binary_closing(f,iterations=4),iterations=1);f[:400,760:]=False
from PIL import ImageDraw
q=Image.new("L",(1520,1600));d=ImageDraw.Draw(q)   # plantations de pins, plus sombres et alignees sur la photo
d.polygon([(640,660),(780,620),(1000,800),(900,900),(840,880),(740,780)],fill=1);d.polygon([(1080,1110),(1150,1060),(1290,1120),(1280,1210),(1150,1200)],fill=1);d.polygon([(900,1340),(1000,1240),(1060,1190),(1050,1230),(960,1330)],fill=1)
p=f&(np.asarray(q)>0)
np.savez_compressed('bois.npz',foret=f,pin=p);print(f.mean(),p.mean())
v=I.copy();v[f]=v[f]*.4+np.array((0,150,0))*.6;v[p]=v[p]*.5+np.array((0,0,200))*.5
im=Image.fromarray(v.astype('uint8'));A=np.load('/tmp/A.npy')
from PIL import ImageDraw
d=ImageDraw.Draw(im);d.line([((x-871900)/2.5,(6762300-y)/2.5) for x,y in A],fill=(255,0,0),width=2);im.save('/tmp/b.png')
