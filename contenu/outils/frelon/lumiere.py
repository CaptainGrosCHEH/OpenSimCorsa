"""Lumiere, couleur, relief et brillance de l'habitacle (outils de la Boxer RS).  lumiere.py <sortie>"""
import os,sys; sys.path.insert(1,os.path.dirname(os.path.abspath(__file__))+'/../boxer-rs')
OUT=sys.argv[1]; sys.argv=['x',OUT,'160']; import cuire_hab, matieres as MA
from PIL import Image
MA.BRI.update(peinture=.36,toit=.20,arceau=.42,mousse=.06,papier=.10,combi=.05,kevlar=.40,verre_noir=.9,orange=.34,bleu=.34,noir_mat=.14); MA.REL.update(mousse=(.0008,.5),combi=(.0006,.4)); MA.REL.pop('toit'); MA.cuire_habitacle()
for n,t in(('habitacle-relief',2048),('habitacle-brillance',1024)): f=OUT+n+'.png'; i=Image.open(f); i.resize((t,t),Image.BOX).save(f,optimize=True) if i.width>t else None
