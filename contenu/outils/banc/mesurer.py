#!/usr/bin/env python3
"""Mesure une voiture sur la piste d'essai, comme un magazine : a comparer aux chiffres de la vraie.

Usage : contenu/outils/banc/mesurer.py voiture [mesures] [Section:attribut=valeur ...]
  mesures : a (acceleration, vitesse maximale, appui), f (freinage), l (virage : G et derive), s (frein en virage), h (frein a main tire une seconde a l'entree d'un virage). Par defaut : afls
            v (coup de volant a 150 km/h), b (pedale qui bloque, a 60, 80, 110 et 150 km/h), m (levier de frein a main qui bloque), i (frein a l'entree d'un virage), j (mise en virage juste apres un freinage : roue libre, 25 % de frein, plein gaz), r (volant lache en plein virage ; BANC_LAG=0.4 : volant lent, 0.15 par defaut)
            p (pedale dosee de 30 a 100 % : quelles roues se bloquent), d (frein a main en ligne droite), c (appel-contre-appel, pied leve), e (epingle, volant tenu a 171 degres sur 270 : glisse avant et arriere), u (bosses : charge des roues et secousses, avec SOL=terre)
  ex. : mesurer.py sc-boxer-rs fl "Brake System:max pressure=20000"   essaie un reglage sans toucher au depot
Le fichier de la voiture est relu dans contenu/ (ou habillage/data, ou speed-dreams-data) a chaque fois. BANC=dossier si ce n'est pas /tmp/banc. SOL=terre : la meme piste, en terre ; BOSSES=0.02 : bosses de 20 mm au lieu de 8.
"""
import csv, math, os, re, statistics, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
D = os.environ.get('BANC', '/tmp/banc'); G = D + '/.travail/jeu/share/games/opensimracing/cars/'
PISTE = 'essai-terre' if os.environ.get('SOL') == 'terre' else 'essai-long'
if PISTE == 'essai-terre':     # la meme piste, sur la terre de Lannes - Champigny : 12 mm de gravier, bosses de 8 mm
    P = D + '/.travail/jeu/share/games/opensimracing/tracks/circuit/'; os.makedirs(P + PISTE, exist_ok=True); t = open(P + 'essai-long/essai-long.xml', encoding='latin1').read().replace('essai-long', PISTE)
    t = t.replace('&default-surfaces;', '&default-surfaces;<section name="essai-dirt"><attnum name="friction" val="0.8"/><attnum name="rolling resistance" val="0.03"/><attnum name="loose depth" unit="m" val="0.012"/>'
                  '<attnum name="roughness" unit="m" val="' + os.environ.get('BOSSES', '0.008') + '"/><attnum name="roughness wavelength" unit="m" val="3"/></section>', 1).replace('val="asphalt"', 'val="essai-dirt"')
    open(P + PISTE + '/' + PISTE + '.xml', 'w', encoding='latin1').write(t)
car = sys.argv[1]; reste = sys.argv[2:]
quoi = reste.pop(0) if reste and '=' not in reste[0] else 'afls'

src = next(p for p in [R + '/contenu/variantes/%s/%s.xml' % (car, car)] + [R + '/%s/cars/models/%s/%s.xml' % (d, car, car) for d in ('contenu', 'habillage/data', 'speed-dreams-data/data')] if os.path.exists(p))
x = open(src, encoding='latin1').read()
for a in reste:
    cle, v = a.rsplit('=', 1); sec, att = cle.rsplit(':', 1)
    debut = x.index('<section name="%s">' % sec); i = re.compile(r'(<att\w+ name="%s"[^>]*?\bval=")[^"]*' % re.escape(att)).search(x, debut)
    x = x[:i.start()] + i[1] + v + x[i.end():]
x = re.sub(r'(name="initial temperature"[^>]*val=")[^"]*', r'\g<1>80', x)     # pneus chauds, comme pour un essai de magazine
if reste: x = re.sub(r' (min|max)="[^"]*"', '', x)     # un essai peut sortir des limites
open(G + 'models/%s/%s.xml' % (car, car), 'w', encoding='latin1').write(x)
cat = re.search(r'name="category"[^>]*val="([^"]+)"', x)[1]


def essai(mode, v=0, braquage=0, frein=None):
    f = D + '/mesure.csv'
    if os.path.exists(f): os.remove(f)
    e = dict(os.environ, TRAVAIL=D + '/.travail', BANC=mode, BANC_V=str(v), BANC_R=str(braquage), BANC_F=f, DUREE='90'); e.pop('BANC_B', 0)
    if frein is not None: e['BANC_B'] = str(frein)
    subprocess.run([D + '/outils/course-ia.sh', 'car=' + car, 'track=' + PISTE, 'laps=3', 'number=1', 'robots=shadow', 'classes=%s=50;' % cat, 'practice=0', 'qualif=0'],
                   env=e, cwd=D, stdout=subprocess.DEVNULL)
    return [{k: float(w) for k, w in r.items()} for r in csv.DictReader(open(f)) if None not in r.values() and None not in r and '' not in r.values()]


def appui(r, z, part=True):
    av, ar = (r['fz0'] + r['fz1'] - z['fz0'] - z['fz1']), (r['fz2'] + r['fz3'] - z['fz2'] - z['fz3'])
    return 'appui %.0f kg' % (av + ar) + (', dont %.0f %% sur les roues avant' % (100 * av / (av + ar)) if part and av + ar > 100 else '')


if 'a' in quoi:
    r = [q for q in essai('a') if q['phase'] == 1]; z = r[0]
    print('acceleration :', ', '.join('0 a %d en %.2f s' % (v, q['t'] - z['t']) for v in (50, 100, 160, 200, 250) for q in [next((q for q in r if q['v'] >= v), None)] if q))
    print('vitesse maximale : %.0f km/h, rapport %d, %d tr/min' % (max(q['v'] for q in r), r[-1]['gear'], r[-1]['rpm']))
    for v in (200, 285):
        q = next((q for q in r if q['v'] >= v), None)
        if q: print('  a %d km/h, en acceleration (aero active ouverte, s il y en a) : %s' % (v, appui(q, z, False)))
if 'f' in quoi:
    for v in (100, 200):
        r = [q for q in essai('b', v + .5) if q['phase'] == 2]
        if not r: print('freinage de %d : vitesse non atteinte' % v); continue
        r = r[max(i for i, q in enumerate(r) if q['v'] >= v):]; d = r[-1]['d'] - r[0]['d']
        print('freinage %d a 0 : %.1f m, %.2f g de moyenne' % (v, d, (v / 3.6) ** 2 / 2 / 9.81 / d))
if 'l' in quoi:
    for v in (83, 150, 230):
        t = essai('l', v, .08); z = t[0]; r = [q for q in t if q['phase'] == 2]
        if len(r) < 26: print('virage a %d km/h : vitesse non atteinte' % v); continue
        m, k = max((abs(statistics.mean(q['gy'] for q in r[i:i + 25])), i + 12) for i in range(len(r) - 25)); q = r[k]
        print('virage a %.0f km/h : %.2f g, derive %.1f degres, roulis %.1f degres, %s' % (q['v'], m, abs(math.degrees(q['beta'])), statistics.mean(abs(math.degrees(w['roll'])) for w in r[k - 12:k + 13]), appui(q, z)))
if 's' in quoi:
    for v, b in ((105, .14), (150, .09), (200, .06)):
        o = []
        for f in (.0001, .3, .6):
            r = [q for q in essai('s', v, b, f) if q['phase'] == 2]
            if not r: o.append('vitesse non atteinte'); continue
            o.append('%.0f' % max(abs(math.degrees(q['beta'])) for q in r if q['t'] - r[0]['t'] > 1.5))
        print('frein en virage a %d km/h : derive maximale %s degres (frein 0, 30, 60 %%) ; plus de 15 : tete-a-queue probable' % (v, ' / '.join(o)))
if 'h' in quoi:
    for v in (60, 90):
        r = [q for q in essai('h', v, .25) if q['phase'] == 2]; t0 = r[0]['t']; a = [q for q in r if .9 < q['t'] - t0 < 1.8]
        print('frein a main a %d km/h : roues arriere ralenties de %.0f %%, roues avant de %.0f %%, lacet %.0f degres/s, derive %.0f degres' % (v, 100 * max(q['s2'] for q in a), 100 * max(q['s0'] for q in a), max(abs(math.degrees(q['yaw'])) for q in r), max(abs(math.degrees(q['beta'])) for q in r)))
if 'p' in quoi:          # une roue est dite bloquee quand elle tourne trois fois moins vite que la route ; glissements releves entre 60 et 30 km/h
    for v in (80,):
        for f in (.3, .4, .5, .6, .7, .8, .9, 1):
            r = [q for q in essai('b', v, 0, f) if q['phase'] == 2]; t0 = r[0]['t']; a = [q for q in r if 30 < q['v'] < 60]; k = [next((q['t'] - t0 for q in r if q[s] > .67 and q['v'] > 15), None) for s in ('s0', 's2')]
            d = r[-1]['d'] - r[0]['d']; print('pedale %3d %% a %d km/h : %.1f m, %.2f g ; glissement avant %.0f %%, arriere %.0f %% ; %s' % (100 * f, v, d, (v / 3.6) ** 2 / 2 / 9.81 / d, 100 * statistics.mean(q['s0'] for q in a), 100 * statistics.mean(q['s2'] for q in a),
                  ', '.join('%s bloque a %.2f s' % (n, x) for n, x in zip(('avant', 'arriere'), k) if x is not None) or 'rien ne bloque'))
if 'd' in quoi:
    for v in (60, 100):
        r = [q for q in essai('d', v) if q['phase'] == 2]; t0 = r[0]['t'] + .5; k = next((q['t'] - t0 for q in r if q['s2'] > .9), None)
        print('frein a main, tout droit, a %d km/h : arriere %s, avant ralenti de %.0f %%' % (v, 'bloque en %.2f s' % k if k is not None else 'ralenti de %.0f %% seulement' % (100 * max(q['s2'] for q in r)), 100 * max(q['s0'] for q in r)))
if 'c' in quoi:
    for v, b in ((70, .5), (90, .35)):
        r = [q for q in essai('c', v, b) if q['phase'] == 2]; t0 = r[0]['t']; a = [q for q in r if 1 < q['t'] - t0 < 1.7]
        print('appel-contre-appel a %d km/h, pied leve : lacet %.0f degres/s, derive %.0f degres a la remise des gaz, %.0f au plus' % (v, max(abs(math.degrees(q['yaw'])) for q in a), abs(math.degrees(a[-1]['beta'])), max(abs(math.degrees(q['beta'])) for q in r)))
if 'e' in quoi:
    g = lambda r, k: math.degrees(math.atan(statistics.mean(abs(q[k]) for q in r)))
    for v, b in ((60, .633), (80, .633)):
        r = [q for q in essai('e', v, b) if q['phase'] == 2]; t0 = r[0]['t']; f = [q for q in r if .9 < q['t'] - t0 < 1.4]; a = [q for q in r if q['t'] - t0 > 1.6]
        h = 0; t9 = None
        for p, q in zip(r, r[1:]):
            h += abs(math.degrees(q['yaw'])) * (q['t'] - p['t'])
            if t9 is None and h >= 90: t9 = q['t'] - t0
        print('epingle a %d km/h, volant 171 degres : glisse a l inscription avant %.0f, arriere %.0f ; aux gaz avant %.0f, arriere %.0f ; lacet %.0f degres/s ; 90 degres en %s s ; rayon %.0f m' % (v, g(f, 'a0'), g(f, 'a2'), g(a, 'a0'), g(a, 'a2'),
              max(abs(math.degrees(q['yaw'])) for q in r), '%.1f' % t9 if t9 else '-', statistics.median(q['v'] / 3.6 / max(.01, abs(q['yaw'])) for q in a)))
if 'v' in quoi:          # coup de volant et pied leve a grande vitesse
    for v, b in ((150, .12), (150, .2)):
        r = [q for q in essai('c', v, b) if q['phase'] == 2]; print('coup de volant a %d km/h (%.0f degres au volant), pied leve : lacet %.0f degres/s, derive %.0f degres au plus, %.0f a la fin' % (v, b * 270, max(abs(math.degrees(q['yaw'])) for q in r), max(abs(math.degrees(q['beta'])) for q in r), abs(math.degrees(r[-1]['beta']))))
if 'r' in quoi:          # volant lache : il suit les roues avant avec un retard, BANC_LAG (estimation)
    for v, b in ((80, .5), (120, .3)):
        r = [q for q in essai('r', v, b) if q['phase'] == 2]; t0 = r[0]['t'] + 2; a = [q for q in r if q['t'] > t0]
        print('volant lache en virage a %d km/h : derive %.0f degres avant, %.0f au plus apres, %.0f a la fin ; volant jusqu a %.0f degres%s' % (v, abs(math.degrees(a[0]['beta'])), max(abs(math.degrees(q['beta'])) for q in a), abs(math.degrees(a[-1]['beta'])), 270 * max(abs(q['steer']) for q in a),
              ' ; TETE-A-QUEUE' if max(abs(q['beta']) for q in a) > .9 else ''))
if 'b' in quoi:          # a partir de quelle pedale une roue bloque, a trois vitesses ; BANC_TF=400 : freins gardes a 400 degres au moins
    for v in (60, 80, 110, 150):
        o = []
        for f in (.5, .55, .6, .65, .7, .75, .8, .85, .9, .95, 1):
            r = [q for q in essai('b', v, 0, f) if q['phase'] == 2]; d = r[-1]['d'] - r[0]['d']
            b = [n for n, s in (('avant', 's0'), ('arriere', 's2')) if any(q[s] > .67 and q['v'] > 20 for q in r)]
            if b: o.append((f, b, d)); break
        print('blocage a %d km/h : %s' % (v, 'pedale %.0f %%, %s, arret en %.1f m' % (100 * o[0][0], ' et '.join(o[0][1]), o[0][2]) if o else 'aucun a 100 %'))
if 'm' in quoi:          # levier du frein a main : a partir d'ou l'arriere bloque
    for v in (50, 80):
        for l in (.3, .4, .5, .55, .6, .65, .7, .8, .9, 1):
            os.environ['BANC_L'] = str(l); r = [q for q in essai('d', v) if q['phase'] == 2]; os.environ.pop('BANC_L')
            k = next((q['t'] - r[0]['t'] - .5 for q in r if q['s2'] > .9), None)
            if k is not None: break
        print('frein a main a %d km/h : %s' % (v, 'bloque a %.0f %% du levier, en %.2f s' % (100 * l, k) if k is not None else 'ne bloque pas'))
if 'i' in quoi:          # frein a l'entree d'un virage : la voiture tourne-t-elle encore, et l'arriere tient-il
    for v, b in ((80, .45), (110, .3)):
        for f in (.0001, .2, .3, .4):
            r = [q for q in essai('s', v, b, f) if q['phase'] == 2]; a = [q for q in r if 1.5 < q['t'] - r[0]['t'] < 3.5 and q['v'] > 25]
            print('entree de virage a %d km/h, frein %.0f %% : tourne de %.0f degres en 2 s, derive %.0f degres au plus' % (v, 100 * f, abs(math.degrees(sum(q['yaw'] * (w['t'] - q['t']) for q, w in zip(a, a[1:])))), max(abs(math.degrees(q['beta'])) for q in a)))
if 'j' in quoi:          # mise en virage apres un freinage : pedale relachee en 0,3 s en braquant ; derive des pneus, et lacet
    g = lambda r, k: math.degrees(math.asin(min(1, statistics.mean(abs(q[k]) for q in r)))) if r else 0
    for w in (80, 105):
        for deg in (90, 150):
            for s, nom in (('r', 'roue libre'), ('f', '25 % de frein'), ('g', 'plein gaz')):
                os.environ.update(BANC_W=str(w), BANC_S=s); r = [q for q in essai('j', w + 35, deg / 270) if q['phase'] == 2]
                i = next((k for k, q in enumerate(r) if abs(q['steer']) > .1 and q['v'] <= w), None)
                if i is None: print('mise en virage : vitesse non atteinte'); continue
                t0 = r[i]['t'] - .1; f = [q for q in r[:i] if q['v'] < w + 15]; a = [q for q in r if .6 < q['t'] - t0 < 1.2]; b = [q for q in r if 1.5 < q['t'] - t0 < 2.5 and q['v'] > 25]
                c = [q for q in r if 0 <= q['t'] - t0 < 2]; tourne = abs(math.degrees(sum(q['yaw'] * (n['t'] - q['t']) for q, n in zip(c, c[1:])))); ch = lambda r: 100 * statistics.mean((q['fz0'] + q['fz1']) / max(1, sum(q['fz%d' % k] for k in range(4))) for q in r) if r else 0
                print('mise en virage a %3d km/h, %3d degres, %-13s : frein %.2f g, %2.0f %% devant ; a 0,9 s avant %4.1f arriere %4.1f ; a 2 s avant %4.1f arriere %4.1f, %2.0f %% devant ; lacet max %2.0f ; tourne de %2.0f degres en 2 s ; derive max %2.0f' % (w, deg, nom,
                      -statistics.mean(q['gx'] for q in f) if f else 0, ch(f), g(a, 'a0'), g(a, 'a2'), g(b, 'a0'), g(b, 'a2'), ch(b), max(abs(math.degrees(q['yaw'])) for q in c), tourne, max(abs(math.degrees(q['beta'])) for q in r[i:])))
if 'u' in quoi:          # ecart type de la charge : plus il est petit, plus le pneu accroche ; secousses : ce que sent le pilote
    for v in (80, 140):
        t = essai('u', v); z = t[0]; r = [q for q in t if q['phase'] == 2]; r = [q for q in r if q['t'] - r[0]['t'] > 2]
        e = lambda n: 100 * statistics.pstdev(q[n] for q in r) / z[n]
        print('bosses a %d km/h : charge variable de %.0f %% devant, %.0f %% derriere ; roue en l air %.1f %% du temps ; secousses de caisse %.2f g ; debattement %.0f mm devant, %.0f mm derriere'
              % (v, e('fz0'), e('fz2'), 100 * statistics.mean(min(q['fz%d' % i] for i in range(4)) <= 0 for q in r), statistics.pstdev(q['gz'] for q in r), *(1000 * (max(q[n] for q in r) - min(q[n] for q in r)) for n in ('sx0', 'sx2'))))
