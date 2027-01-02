"""Freins de la Frelon WRC, reglage asphalte : disques de 355 mm devant, 300 derriere (dossier de presse), etriers a quatre pistons.  freins_wrc.py <sortie> [terre]
Sur terre : 300 mm aux quatre roues, pour des jantes de 15 pouces."""
import os,sys,math; sys.path.insert(1,os.path.dirname(os.path.abspath(__file__))+'/../boxer-rs')
import freins as F
A=math.radians
if 'terre' in sys.argv: F.fabriquer((.150,.100),(.150,.100),(('disque-av',F.disque(.150,.100,-.004,.030)),('disque-ar',F.disque(.150,.100,-.002,.026)),('etrier-av',F.etrier(.150,-.004,A(74),-1,2,.0150)),('etrier-ar',F.etrier(.150,-.002,A(66),1,2,.0138))),(.60,.20,.01))
else: F.fabriquer((.1775,.115),(.150,.100),(('disque-av',F.disque(.1775,.115,-.004,.032)),('disque-ar',F.disque(.150,.100,-.002,.026)),('etrier-av',F.etrier(.1775,-.004,A(74),-1,2,.0168)),('etrier-ar',F.etrier(.150,-.002,A(66),1,2,.0138))),(.60,.20,.01))
