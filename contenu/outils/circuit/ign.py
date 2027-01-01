#!/usr/bin/env python3
"""Adresses des donnees libres de l'IGN (France), a ouvrir dans un navigateur : photos, routes, altitudes, relief fin.
Le reseau de ces machines bloque data.geopf.fr depuis le terminal : ouvrir l'adresse dans le navigateur de la discussion, puis recopier le resultat.

  ign.py photo X Y LARGEUR [HAUTEUR]   photo aerienne (BD ORTHO, 20 cm), en metres Lambert 93, X Y = coin bas gauche
  ign.py date X Y                      date de prise de vue de cette photo
  ign.py route X0 Y0 X1 Y1             routes de la BD TOPO : axe, largeur, nature, altitude en chaque point
  ign.py alti FICHIER [fin]            altitudes des points « x y » du fichier (un par ligne) ; fin : LiDAR HD a 50 cm, sinon RGE ALTI
  ign.py l93 LON LAT                   longitude et latitude vers Lambert 93
Licence Ouverte 2.0 : citer « IGN » et la date dans le readme.txt."""
import sys
from pyproj import Transformer
B='https://data.geopf.fr/'
def photo(x,y,w,h=None,px=1400):
    h=h or w*.6
    return f'{B}wms-r/wms?SERVICE=WMS&VERSION=1.3.0&REQUEST=GetMap&LAYERS=ORTHOIMAGERY.ORTHOPHOTOS.BDORTHO&STYLES=&CRS=EPSG:2154&BBOX={x:.0f},{y:.0f},{x+w:.0f},{y+h:.0f}&WIDTH={px}&HEIGHT={round(px*h/w)}&FORMAT=image/jpeg'
def date(x,y): return f'{B}wfs/ows?SERVICE=WFS&VERSION=2.0.0&REQUEST=GetFeature&TYPENAMES=ORTHOIMAGERY.ORTHOPHOTOS.GRAPHE-MOSAIQUAGE:graphe_bdortho&SRSNAME=EPSG:2154&BBOX={x:.0f},{y:.0f},{x+10:.0f},{y+10:.0f},EPSG:2154&OUTPUTFORMAT=application/json&COUNT=3&PROPERTYNAME=date_vol,pva,res'
def route(a,b,c,d): return f'{B}wfs/ows?SERVICE=WFS&VERSION=2.0.0&REQUEST=GetFeature&TYPENAMES=BDTOPO_V3:troncon_de_route&SRSNAME=EPSG:2154&BBOX={a:.0f},{b:.0f},{c:.0f},{d:.0f},EPSG:2154&OUTPUTFORMAT=application/json&COUNT=200'
def alti(P,fin=False,n=150):
    """150 points par adresse au plus"""
    T=Transformer.from_crs(2154,4326,always_xy=True);r='ign_lidar_hd_mnt_mono_wld' if fin else 'ign_rge_alti_wld';o=[]
    for i in range(0,len(P),n):
        q=[T.transform(*p) for p in P[i:i+n]]
        o.append(f'{B}altimetrie/1.0/calcul/alti/rest/elevation.json?resource={r}&delimiter=,&zonly=true&lon='+','.join('%.6f'%a for a,_ in q)+'&lat='+','.join('%.6f'%b for _,b in q))
    return o
if __name__=='__main__':
    a=sys.argv[1:]
    if not a: sys.exit(__doc__)
    if a[0]=='alti': print('\n\n'.join(alti([tuple(map(float,l.split()[:2])) for l in open(a[1]) if l.strip()],len(a)>2)))
    elif a[0]=='l93': print(*('%.1f'%v for v in Transformer.from_crs(4326,2154,always_xy=True).transform(float(a[1]),float(a[2]))))
    else: print({'photo':photo,'date':date,'route':route}[a[0]](*map(float,a[1:])))
