#!/usr/bin/env python3
"""Lit la telemetrie affichee (touche I) dans une video de 1600x900 du joueur.
A utiliser seulement s'il n'a pas envoye le fichier CSV, bien plus precis.
Demande : ffmpeg, tesseract, python3-opencv.
Usage :
  mkdir images; ffmpeg -i video.mkv -vf "fps=5,crop=420:530:1180:70" -q:v 2 images/%04d.jpg
  lire-video.py images resultat.json     (une entree par image, 5 par seconde)"""
import cv2,subprocess,sys,re,json,numpy as np
from multiprocessing import Pool
def cell(im,x0,y0,x1,y1,s=3):
    g=im[y0:y1,x0:x1].max(axis=2); g=cv2.resize(g,None,fx=s,fy=s,interpolation=cv2.INTER_CUBIC); return 255-cv2.normalize(g,None,0,255,cv2.NORM_MINMAX) if g.max()>120 else 255*np.ones_like(g)
# panel origin (1180,70)
R={'t':(195,10,275,30),'v':(30,30,103,65),'n':(255,30,346,65),'acc':(325,71,374,91),'fr':(325,93,374,113),'emb':(325,115,374,135),'vol':(325,159,392,179),'ffb':(325,181,392,201),
 'gx':(270,209,328,229),'gy':(270,230,328,250),'lac':(270,251,328,271),'der':(270,272,328,292)}
rows=['sus','cha','gli','ang','pn','frn']
for i,r in enumerate(rows):
    for k,c in enumerate(['fl','fr','rl','rr']): R[r+'_'+c]=(107+78*k if i==0 else 95+78*k,361+20*i,168+78*k,381+20*i)
def one(f):
    im=cv2.imread(f); names=list(R); W=330; H=64
    page=255*np.ones((H*len(names),W),np.uint8)
    for i,n in enumerate(names):
        x0,y0,x1,y1=R[n]; c=cell(im,x0,y0,x1,y1,3 if n not in('v','n') else 1.7); h,w=c.shape; h=min(h,H); w=min(w,W-20)
        page[H*i+1:H*i+1+h-1,10:10+w]=c[:h-1,:w]
    p='/tmp/pg_'+f[-8:-4]+'.png'; cv2.imwrite(p,page)
    o=subprocess.run(['tesseract',p,'-','--psm','6','-c','tessedit_char_whitelist=0123456789+-.%DGts=','tsv'],capture_output=True,text=True,env={'OMP_THREAD_LIMIT':'1','PATH':'/usr/local/bin:/usr/bin:/bin'}).stdout
    subprocess.run(['rm',p]); d={}
    for l in o.split('\n')[1:]:
        q=l.split('\t')
        if len(q)>11 and q[11].strip():
            i=(int(q[7])+int(q[9])//2)//H
            if i<len(names): d[names[i]]=d.get(names[i],'')+q[11]
    d['f']=int(f[-8:-4]); return d
if __name__=='__main__':
    import glob
    fs=sorted(glob.glob(sys.argv[1]+'/*.jpg'))
    with Pool(2) as p: r=p.map(one,fs,4)
    json.dump(r,open(sys.argv[2],'w'))
