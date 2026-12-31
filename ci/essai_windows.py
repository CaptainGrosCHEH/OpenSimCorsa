"""Try the Windows package on a real Windows : launcher, race from the launcher, way back, import.
Usage : essai_windows.py <folder of the game> <folder for the screenshots>"""
import csv
import ctypes
import glob
import os
import re
import shutil
import subprocess
import sys
import time
import zipfile

import pyautogui

pyautogui.FAILSAFE = False
game, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(out, exist_ok=True)
errors = []


def shot(name):
    pyautogui.screenshot().save(os.path.join(out, name + '.png'))


def running(exe):
    return exe.lower() in subprocess.run(['tasklist'], capture_output=True, text=True).stdout.lower()


def check(ok, what):
    print(('OK    ' if ok else 'ECHEC ') + what, flush=True)
    if not ok:
        errors.append(what)


def key(vk, scan, extended=0):
    # With the scan code of a real keyboard : SDL needs it, and pyautogui does not give it.
    ctypes.windll.user32.keybd_event(vk, scan, extended, 0)
    time.sleep(0.4)
    ctypes.windll.user32.keybd_event(vk, scan, extended | 2, 0)
    time.sleep(0.6)


def text(args, seconds=600):
    r = subprocess.run([os.path.join(game, 'bin', 'opensimracing-game.exe')] + args, cwd=game,
                       capture_output=True, text=True, errors='replace', timeout=seconds)
    return r.returncode, r.stdout + r.stderr


def direct():
    """Run the launcher with its log, and tell where it stops."""
    log = open(os.path.join(out, 'launcher.txt'), 'wb')
    p = subprocess.Popen([os.path.join(game, 'bin', 'opensimracing.exe')], cwd=game, stdout=log, stderr=log)
    try:
        code = p.wait(20)
        print('Arret du launcher, code', hex(code & 0xffffffff), flush=True)
        time.sleep(5)
        print(subprocess.run(['powershell', '-c', "Get-WinEvent -FilterHashtable @{LogName='Application';"
                              "ProviderName='Application Error'} -MaxEvents 3 | Format-List TimeCreated,Message"],
                             capture_output=True, text=True).stdout, flush=True)
    except subprocess.TimeoutExpired:
        p.kill()


direct()

# No music here: SDL writes the sound to a file that only one output can open.
for f in glob.glob(os.path.join(os.path.expanduser('~'), 'Documents', 'OpenSimRacing.settings', 'config', 'sound.xml')):
    xml = open(f, encoding='utf-8', newline='').read()
    xml = re.sub(r'(name="(?:music|menusfx) state"[^>]*val=")enabled', r'\1disabled', xml)
    open(f, 'w', encoding='utf-8', newline='').write(xml)
    print('Musique coupee', flush=True)

# From the .bat, like a player.
subprocess.run(['cmd', '/c', os.path.join(game, 'Lancer OpenSimRacing.bat')])
time.sleep(25)
shot('1-launcher')
check(running('opensimracing.exe'), 'le launcher tourne')
docs = [os.path.join(d, n) for d, dirs, _ in os.walk(os.path.expanduser('~')) for n in dirs
        if n == 'OpenSimRacing.settings']
print('Reglages :', docs, flush=True)
check(bool(docs), 'dossier de reglages')

w = pyautogui.getWindowsWithTitle('OpenSimRacing')
w = [x for x in w if x.title == 'OpenSimRacing']
if w:
    w = w[0]
    print('Fenetre :', w.left, w.top, w.width, w.height, 'ecran', pyautogui.size(), flush=True)
    w.activate()
    pyautogui.click(w.left + 80, w.top + 366)
    time.sleep(3)
    shot('1-pilotage')
    # Big button at the bottom right.
    pyautogui.click(w.left + w.width - 110, w.top + w.height - 45)
    time.sleep(60)
    shot('2-course')
    check(running('opensimracing-game.exe'), 'PILOTER lance le jeu')
    print('Au premier plan :', pyautogui.getActiveWindowTitle(), flush=True)
    key(0x0D, 0x1C)
    time.sleep(15)
    # On-screen telemetry
    key(0x49, 0x17)
    time.sleep(12)
    # Traction control off
    key(0x54, 0x14)
    shot('3-course-lancee')
    # Leave by the menu, as a player does
    key(0x1B, 0x01)
    time.sleep(4)
    for _ in range(5):
        key(0x28, 0x50, 1)
    shot('3-menu')
    key(0x0D, 0x1C)
    time.sleep(3)
    shot('3-quitter')
    key(0x0D, 0x1C)
    time.sleep(15)
    check(not running('opensimracing-game.exe'), 'le jeu se ferme')
    subprocess.run(['taskkill', '/im', 'opensimracing-game.exe', '/f'])
    time.sleep(6)
    shot('4-retour')
    check(running('opensimracing.exe'), 'retour au launcher')
else:
    check(False, 'fenetre du launcher')
subprocess.run(['taskkill', '/im', 'opensimracing.exe', '/f'])
if docs and os.path.exists(os.path.join(docs[0], 'journal.txt')):
    shutil.copy(os.path.join(docs[0], 'journal.txt'), out)
files = glob.glob(os.path.join(docs[0], 'telemetrie', '*.csv')) if docs else []
check(bool(files), 'telemetrie enregistree')
if files:
    shutil.copy(files[-1], os.path.join(out, 'telemetrie.csv'))
    lines = [x for x in open(files[-1], encoding='utf-8') if x[0] != '#']
    rows = list(csv.DictReader(lines))
    levels = [float(x['son_db']) for x in rows]
    print('Telemetrie :', len(rows), 'lignes, son de', min(levels), 'a', max(levels), 'dB', flush=True)
    check(max(levels) > -35, 'on entend la voiture')
for f in glob.glob(os.path.join(game, '**', 'sdlaudio.raw'), recursive=True) + glob.glob('sdlaudio.raw'):
    data = open(f, 'rb').read()
    print('Son enregistre :', f, len(data), flush=True)
    open(os.path.join(out, 'son.raw'), 'wb').write(data[-20 * 48000 * 8:])
journal = os.path.join(out, 'journal.txt')
check(os.path.exists(journal) and 'stereo output through SDL' in open(journal, errors='replace').read(),
      'son des voitures par SDL')

try:
    # The opponents alone (nobody can drive without a window), in the race prepared by the launcher.
    settings = os.path.join(docs[0], 'config')
    race = os.path.join(settings, 'raceman', 'launcher.xml')
    xml = open(race, encoding='utf-8').read()
    print('Pilotes :', re.findall(r'"module"[^>]*val="(\w+)"', xml), flush=True)
    code, log = text(['--startrace', 'launcher', '--textonly', '--oneshot'], 400)
    open(os.path.join(out, 'course-texte.txt'), 'w', encoding='utf-8').write(log)
    check(code == 0, 'course sans affichage, code %d' % code)
except subprocess.TimeoutExpired:
    print('Course sans affichage : trop longue', flush=True)

sys.exit(1 if errors else 0)

