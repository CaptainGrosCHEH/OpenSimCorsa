#!/usr/bin/env python3
"""Affiche un fichier de telemetrie du jeu.
Usage : telemetrie.py [debut] [fin] [une ligne sur n] [colonnes separees par des virgules]
Le dernier fichier de outils/essai.sh est lu, ou celui que donne la variable FICHIER
(par exemple un fichier envoye par le joueur)."""
import csv, glob, os, sys
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
T=os.environ.get('TRAVAIL',R+'/.travail')
f=os.environ.get('FICHIER') or sorted(glob.glob(T+'/reglages/.opensimracing/telemetrie/*.csv'))[-1]
r=list(csv.DictReader(l for l in open(f) if l[0]!='#'))
lo=float(sys.argv[1]) if len(sys.argv)>1 else -99; hi=float(sys.argv[2]) if len(sys.argv)>2 else 1e9; st=int(sys.argv[3]) if len(sys.argv)>3 else 1
c=sys.argv[4].split(',') if len(sys.argv)>4 else 't,vitesse_kmh,regime,rapport,accel,frein,g_long,avg_charge_kg,arg_charge_kg,avg_gliss,arg_gliss,avg_pneu_c,arg_pneu_c,avg_frein_c'.split(',')
print(' '.join(x[:9].rjust(9) for x in c))
for x in [x for x in r if lo<=float(x['t'])<=hi][::st]: print(' '.join(str(x[k])[:9].rjust(9) for k in c))
