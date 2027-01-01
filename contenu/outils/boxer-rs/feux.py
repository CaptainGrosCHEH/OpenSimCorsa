"""Images des feux allumes, en barre : rouge (stop, position, pluie), orange (clignotants), blanc (recul). python3 feux.py <dossier>"""
import sys,numpy as np
from PIL import Image
H,W=64,256; y,x=np.mgrid[0:H,0:W]; d=np.hypot(np.maximum(np.abs(x-127.5)-84,0),y-31.5)/32
halo=np.clip(1-d,0,1)**2; coeur=np.clip(1-d/.34,0,1)**.6
for nom,c in(('rouge',(255,22,10)),('orange',(255,120,6)),('blanc',(238,242,255))):
    rgb=np.array(c)[None,None]*(1-.55*coeur[...,None])+255*.55*coeur[...,None]; a=np.clip(.62*halo+coeur,0,1)*255
    Image.fromarray(np.dstack([rgb,a]).astype('uint8'),'RGBA').save(sys.argv[1]+'/feu-%s.png'%nom,optimize=True)
