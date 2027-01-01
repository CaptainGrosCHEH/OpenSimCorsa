"""Ecrit les modeles du jeu : pres et loin.  assemble.py <sortie>"""
import pickle,sys,os
OUT=sys.argv[1]; E=pickle.load(open('exterieur.pkl','rb')); H=pickle.load(open('hab.pkl','rb')) if os.path.exists('hab.pkl') else dict(pres=[],loin=[]); Q=pickle.load(open('equipement.pkl','rb')) if os.path.exists('equipement.pkl') else []
M=['MATERIAL "tissu" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.16 0.16 0.16 spec 0 0 0 shi 0 trans 0 ','MATERIAL "satin" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.14 0.14 0.14 spec 0.22 0.22 0.22 shi 40 trans 0 ','MATERIAL "laque" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.05 0.05 0.05 spec 0.8 0.8 0.8 shi 100 trans 0 ']
def ecrit(f,objs): L=['AC3Db']+M+['OBJECT world','kids %d'%len(objs)]+[l for o in objs for l in o]; open(f,'w',newline='\n').write('\n'.join(L)+'\n'); print(f,sum(l=='refs 3' for l in L),'triangles')
ecrit(OUT+'wrc-frelon.acc',E['pres']+H['pres']+Q+E['pres_verre']); ecrit(OUT+'wrc-frelon-loin.acc',E['loin']+H['loin']+E['loin_verre'])
