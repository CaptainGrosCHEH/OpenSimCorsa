#!/usr/bin/env python3
"""Verifie que chaque fonction demandee a une DLL du paquet Windows y existe."""
import subprocess,re,pathlib,sys
r=pathlib.Path(sys.argv[1]); fs=[f for f in r.rglob('*') if f.suffix in('.dll','.exe')]
ex={};im={}
for f in fs:
    d=subprocess.run(['x86_64-w64-mingw32-objdump','-p',str(f)],capture_output=True,text=True,errors='replace').stdout
    k=d.find('[Ordinal/Name Pointer] Table'); ex[f.name.lower()]=set(re.findall(r'^\t\[\s*\d+\].*?(\S+)$',d[k:],re.M)) if k>=0 else set()
    im[f.name]=[(b.split('\n',1)[0].strip().lower(),re.findall(r'^\t[0-9a-f]+\s+\d+\s+(\S+)$',b,re.M)) for b in d.split('DLL Name:')[1:]]
n=bad=0
for f,l in im.items():
    for dll,syms in l:
        if dll in ex:
            for s in syms:
                n+=1
                if s not in ex[dll]: bad+=1; print('manque',f,dll,s) if bad<8 else None
print(n,'symboles verifies,',bad,'manquants')
sys.exit(bad>0)
