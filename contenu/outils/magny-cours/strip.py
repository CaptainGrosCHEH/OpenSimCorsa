"""Deroule les photos aeriennes de l'IGN (releves/) le long de la piste : 60 m de chaque cote, une graduation tous les 50 m.
   python3 strip.py ecrit strip0.png, strip1.png et strip.npy. sample(P) donne la couleur de la photo en tout point (x, y)."""
import numpy as np,glob,sys
from PIL import Image,ImageDraw
from alt_url import axis
fs=sorted(glob.glob('releves/photo-*.jpg'))
# coin bas gauche et largeur de chaque photo, en metres (Lambert 93 moins 712000 et 6640000)
bb=[(130,100,600),(380,400,600),(480,640,500),(380,-140,600),(480,140,500)]
order=[2,4,1,0,3]
im=[np.asarray(Image.open(f).convert('RGB')).astype(np.uint8) for f in fs]
def sample(P):
    out=np.zeros(P.shape[:-1]+(3,),np.uint8);done=np.zeros(P.shape[:-1],bool)
    for j in order:
        x0,y0,w=bb[j];h=w*.6;I=im[j];r=I.shape[1]/w
        c=((P[...,0]-x0)*r).astype(int);l=((y0+h-P[...,1])*r).astype(int)
        ok=(c>=0)&(l>=0)&(c<I.shape[1])&(l<I.shape[0])&~done
        out[ok]=I[l[ok],c[ok]];done|=ok
    return out
if __name__=='__main__':
    q,P,H=axis(.5);off=np.arange(-60,60.01,.4)[::-1]  # + = gauche (haut)
    n=np.c_[-np.sin(H),np.cos(H)]
    G=P[None]+off[:,None,None]*n[None]
    S=sample(G);np.save('strip.npy',S)
    I=Image.fromarray(S);W=I.width
    step=1125*2//2
    rows=[I.crop((a,0,min(a+1500,W),I.height)) for a in range(0,W,1500)]
    for k in range(0,len(rows),3):
        C=Image.new('RGB',(1500,3*320));
        for m,r in enumerate(rows[k:k+3]):
            C.paste(r,(0,m*320));d=ImageDraw.Draw(C)
            for x in range(0,1500,100): d.text((x,m*320+2),str(((k+m)*1500+x)//2),fill=(255,255,0));d.line((x,m*320,x,m*320+300),fill=(255,255,0),width=1)
            for o in (5.35,-5.35):
                y=m*320+int((60-o)/.4);d.line((0,y,1500,y),fill=(255,0,255))
        C.save(f'strip{k//3}.png')
