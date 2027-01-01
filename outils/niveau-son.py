#!/usr/bin/env python3
# Niveaux du son enregistre par outils/essai.sh (.travail/son.raw), toutes les demi-secondes :
# temps, dB de 20-300, 300-600, 600-1500 et 1500-6000 Hz, total, crete. Effacer son.raw avant un essai.
import os
import numpy as np
b=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','.travail','son.raw'),'rb').read()
f=np.frombuffer(b[:len(b)//4*4],'<f4'); f=np.where(np.isfinite(f)&(np.abs(f)<4),f,0)
x=f[::2]; sr=44100; n=sr//2
z=np.nonzero(np.abs(x)>1e-3)[0]; x=x[z[0]:z[-1]]
def band(s,lo,hi):
    S=np.abs(np.fft.rfft(s*np.hanning(len(s))))**2; fr=np.fft.rfftfreq(len(s),1/sr)
    return 10*np.log10(S[(fr>=lo)&(fr<hi)].sum()/len(s)**2*8/3*2+1e-12)
print('duree',len(x)/sr)
for k in range(len(x)//n):
    s=x[k*n:(k+1)*n]; print(k/2,*[round(band(s,*q)) for q in((20,300),(300,600),(600,1500),(1500,6000))],round(10*np.log10((s**2).mean()+1e-12)),'crete %.2f'%np.abs(s).max())
