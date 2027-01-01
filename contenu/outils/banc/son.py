#!/usr/bin/env python3
"""Rend le son du moteur d'une voiture hors du jeu, d'apres son son.xml, et le mesure dehors et dans l'habitacle.

Usage : contenu/outils/banc/son.py voiture [dossier]      ecrit <voiture>-dehors.wav et <voiture>-dedans.wav (/tmp par defaut)
Paliers a 30 % de gaz puis pied au plancher, et une montee en regime. Ni vent, ni pneus, ni petarades. Pour le son complet : outils/essai.sh puis outils/niveau-son.py.
Le calcul est celui du jeu (firing-order.cpp), calibrage compris : sans lui, les souffles sont beaucoup trop forts et les mesures fausses.
"""
import os, re, subprocess, sys, wave
import numpy as np
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
car = sys.argv[1]; S = sys.argv[2] if len(sys.argv) > 2 else '/tmp'
x = open(next(p for p in (R + '/%s/cars/models/%s/son.xml' % (d, car) for d in ('contenu', 'habillage/data')) if os.path.exists(p))).read()
x = re.sub(r'<!--.*?-->', '', x, flags=re.S)


def partie(t, nom):      # une section, avec ses sous-sections
    i = t.find('<section name="%s">' % nom); n = 0
    if i < 0: return ''
    for m in re.compile(r'<(/?)section').finditer(t, i):
        n += -1 if m[1] else 1
        if not n: return t[i:m.end()]


val = lambda t, k, d=None: (re.search(r'name="%s"[^>]*\bval="([^"]*)"' % re.escape(k), t) or [0, d])[1]
e = partie(x, 'Engine Sound'); cyl = partie(e, 'Cylinders'); ex = partie(e, 'Exhaust'); tete = e[:e.index('<section name="Cylinders">')]
o = ['EngineSpec s;s.name="essai";']
o += ['s.%s=%s;' % q for q in re.findall(r'attnum name="(\w+)"[^>]*val="([^"]+)"', tete)] + ['s.block[%d]=%s;' % (int(i) - 1, v) for i, v in re.findall(r'name="block (\d)"[^>]*val="([^"]+)"', tete)]
o += ['s.%s=%s;' % (k, 'true' if v == 'yes' else 'false') for k, v in re.findall(r'attstr name="(\w+)" in="yes,no" val="(\w+)"', tete)]
for k, e1, noms in (('kind', 'Kind', dict(zip(('four-stroke', 'two-stroke', 'rotary'), ('FourStroke', 'TwoStroke', 'Rotary')))), ('blown', 'Blown', dict(none='None', turbo='Turbo', roots='Roots')),
                    ('bov', 'Valve', {'none': 'None', 'blow-off': 'BlowOff', 'flutter': 'Flutter'})): o.append('s.%s=%s::%s;' % (k, e1, noms[val(tete, k)]))
o += ['s.cyl.clear();s.exhaust.clear();']
o += ['s.cyl.push_back({%s});' % ','.join(val(b, k) for k in ('fireDeg', 'bank', 'headerLen', 'header')) for b in re.findall(r'<section name="\d+">(.*?)</section>', cyl, re.S)]
o += ['s.exhaust.push_back({%s});' % ','.join(val(b, k) for k in ('len', 'dia', 'lossHz', 'gain')) for b in re.findall(r'<section name="\d+">(.*?)</section>', ex, re.S)]
m, c = partie(x, 'Muffler'), partie(x, 'Cabin')
if m: o.append('s.muffler=Muff::%s;s.valves=%s;s.valvesOpen=%s;s.valvesFull=%s;s.valvesThrottle=%s/100.;' % (val(m, 'kind', 'none').capitalize(), 'true' if val(m, 'valves') == 'yes' else 'false', val(m, 'valves open', 4000), val(m, 'valves full', 0), val(m, 'valves throttle', 60)))
o.append('s.cabinHz[0]=%s;s.cabinLevel[0]=%s;s.cabinWall=%s;s.crackle=0;' % (val(c, 'resonance', 95), val(c, 'level', .9), val(c, 'wall', 400)))
T = S + '/son-banc'; PAL = ((2500, .3), (4000, 1), (6500, 1), (.95 * float(val(tete, 'redline')), 1))
open(T + '.cpp', 'w').write('#define FIRING_ORDER_NO_APP\n#include "%s/src/modules/sound/snddefault/firing-order/firing-order.cpp"\n' % R + '''
int main(int,char**v){flushDenormals();''' + '\n'.join(o) + '''
 Engine e(s);Studio st;st.cabin(s.cabinHz[0],s.cabinLevel[0],0,0);st.walls(s.cabinWall);st.mic=atoi(v[1]);st.volume=1.15;st.levelControl=.8;e.warmStart();
 std::vector<float>b(960);FILE*f=fopen(v[2],"wb");auto pas=[&](double r,double g){e.hold(r,g,false,true,.03);st.render(e,b.data(),480);fwrite(b.data(),4,960,f);};
 double P[][2]={''' + ','.join('{%g,%g}' % p for p in PAL) + '''};for(auto&p:P)for(int i=0;i<200;i++)pas(p[0],p[1]);for(int i=0;i<500;i++)pas(3000+(P[3][0]-3000)*i/500.,1);fclose(f);}''')
subprocess.run(['g++', '-std=c++17', '-O2', '-w', T + '.cpp', '-o', T, '-lpthread'], check=True)
B = [(20, 250), (250, 600), (600, 1200), (1200, 2400), (2400, 5000), (5000, 12000)]; N = {}
for i, nom in ((0, 'dehors'), (2, 'dedans')):
    subprocess.run([T, str(i), T + '.raw'], check=True); y = np.fromfile(T + '.raw', '<f4').reshape(-1, 2)
    w = wave.open('%s/%s-%s.wav' % (S, car, nom), 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes((np.clip(y, -1, 1) * 32767).astype('<i2').tobytes()); w.close()
    for k in range(4):
        q = y[int((2 * k + .7) * 48000):(2 * k + 2) * 48000].mean(1); W = np.hanning(8192); f = np.fft.rfftfreq(8192, 1 / 48000)
        P = np.mean([abs(np.fft.rfft(q[j:j + 8192] * W)) ** 2 for j in range(0, len(q) - 8192, 4096)], 0) / (W ** 2).sum() / 4096
        N[i, k] = [10 * np.log10(P[(f >= l) & (f < h)].sum() + 1e-14) for l, h in B]
print('dB, bandes en Hz :', *('%d-%d' % b for b in B))
for k, p in enumerate(PAL): print('%5d tr/min, gaz %3.0f %% : dehors' % (p[0], 100 * p[1]), *('%4.0f' % v for v in N[0, k]), '| dedans', *('%4.0f' % v for v in N[2, k]), '| ecart', *('%4.0f' % (a - b) for a, b in zip(N[2, k], N[0, k])))
