#!/usr/bin/env python3
"""Affiche les resultats des courses du launcher. Usage : resultats.py <dossier de reglages>"""
import glob
import re
import sys

for f in glob.glob(sys.argv[1] + '/results/launcher/*.xml'):
    s=open(f).read(); s=s[:s.find('name="Standings"')]
    for ses in re.split(r'(?=<section name="(?:Essais|Qualifications|Course|Speciale)">)',s)[1:]:
        print('==',ses[15:32].split('"')[0])
        for m in re.split(r'<attstr name="name"',ses.split('name="Rank"',1)[-1])[1:]:
            g=lambda k:(re.search(r'name="%s" val="([^"]*)"'%k,m) or [0,'-'])[1]
            print('  %-22s %-8s %-18s laps %s time %s best %s dmg %s pits %s dnf %s cl %s'%(re.match(r' val="([^"]*)',m)[1],g('module'),g('car name'),g('laps'),g('time'),g('best lap time'),g('damages'),g('pit stops'),g('dnf'),g('class position')))
