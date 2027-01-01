"""Recolle les photos IGN (releves/*.jpg, 1520x800) : ortho.jpg a 1,25 m/pixel et proche.jpg a 0,5 m/pixel. Lambert 93."""
import sys,glob,shutil,os
from PIL import Image
G=[(871900,6761300),(871900,6760300),(873800,6760300),(871900,6759300),(873800,6759300),(871900,6758300),(873800,6758300)]
F=[(872500,6761020),(872950,6760640),(873700,6759850),(873750,6759400),(873650,6758780),(874350,6758850),(874800,6758650)]
X0,Y0,X1,Y1=871900,6758300,875700,6762300
if len(sys.argv)>1:      # ranger les photos du navigateur, dans l'ordre ou elles ont ete prises
    os.makedirs('releves',exist_ok=True)
    for n,(a,(x,y)) in enumerate(zip(sys.argv[1:],G+F)): shutil.copy(a,f'releves/{"large" if n<7 else "proche"}-{x}-{y}.jpg')
Image.MAX_IMAGE_PIXELS=None
def colle(liste,nom,r,w,h):
    im=Image.new('RGB',(round((X1-X0)/r),round((Y1-Y0)/r)))
    for x,y in liste:
        t=Image.open(f'releves/{nom}-{x}-{y}.jpg').convert('RGB').resize((round(w/r),round(h/r)),Image.LANCZOS)
        im.paste(t,(round((x-X0)/r),round((Y1-y-h)/r)))
    return im
if __name__=='__main__':
    o=colle(G,'large',1.25,1900,1000);o.save('ortho.jpg',quality=88)
    p=o.resize((7600,8000),Image.BICUBIC);f=colle(F,'proche',.5,760,400)
    m=f.convert('L').point(lambda v:255 if v else 0)
    for x,y in F: p.paste(f.crop((int((x-X0)*2),int((Y1-y-400)*2),int((x-X0+760)*2),int((Y1-y)*2))),(int((x-X0)*2),int((Y1-y-400)*2)))
    p.save('/tmp/proche.png');print(o.size,p.size)
