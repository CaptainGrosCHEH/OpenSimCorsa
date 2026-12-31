import pickle,re,sys
OUT=sys.argv[1]; hab=sys.argv[2]
ext,leg=pickle.load(open('exterieur.pkl','rb'))
M=['MATERIAL "tissu" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.16 0.16 0.16 spec 0 0 0 shi 0 trans 0 ','MATERIAL "satin" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.14 0.14 0.14 spec 0.22 0.22 0.22 shi 40 trans 0 ','MATERIAL "laque" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.05 0.05 0.05 spec 0.8 0.8 0.8 shi 100 trans 0 ']
H=[]
if hab.endswith('.acc'):
    s=open(hab,encoding='latin1').read(); 
    for o in s.split('OBJECT poly\n')[1:]:
        if re.match('name "(HABIT|DASH)',o): H.append(['OBJECT poly']+[re.sub('^mat 1','mat 1',l) for l in o.strip().split('\n')])
else: H=pickle.load(open(hab,'rb'))
def ecrit(f,objs):
    L=['AC3Db']+M+['OBJECT world','kids %d'%len(objs)]+[l for o in objs for l in o]; open(f,'w',newline='\n').write('\n'.join(L)+'\n'); print(f,sum(l=='refs 3' for l in L),'triangles')
verre=[o for o in ext if '"WI' in o[1]]; ecrit(OUT+'sc-boxer-rs.acc',[o for o in ext if '"WI' not in o[1]]+H+verre); ecrit(OUT+'sc-boxer-rs-loin.acc',[o for o in leg if '"WI' not in o[1]]+pickle.load(open('hab_loin.pkl','rb'))+[o for o in leg if '"WI' in o[1]])
