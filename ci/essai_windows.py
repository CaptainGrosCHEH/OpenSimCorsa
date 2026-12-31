"""Try the Windows package on a real Windows : launcher, race from the launcher, way back, import.
Usage : essai_windows.py <folder of the game> <folder for the screenshots>"""
import array
import ctypes
import math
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


def loudness(wav):
    """Level of each second of a 32-bit float stereo recording, in dB."""
    data = open(wav, 'rb').read()
    data = data[data.find(b'data') + 8:]
    a = array.array('f', data[:len(data) // 4 * 4])
    n = 2 * 48000
    return [round(10 * math.log10(sum(x * x for x in a[i:i + n:7]) / (n / 7) + 1e-12))
            for i in range(0, len(a) - n, n)]


def text(args, seconds=600):
    r = subprocess.run([os.path.join(game, 'bin', 'speed-dreams-2.exe')] + args, cwd=game,
                       capture_output=True, text=True, errors='replace', timeout=seconds)
    return r.returncode, r.stdout + r.stderr


def direct():
    """Run the launcher with its log, and tell where it stops."""
    log = open(os.path.join(out, 'launcher.txt'), 'wb')
    p = subprocess.Popen([os.path.join(game, 'bin', 'opensimcorsa.exe')], cwd=game, stdout=log, stderr=log)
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

# From the .bat, like a player.
subprocess.run(['cmd', '/c', os.path.join(game, 'Lancer OpenSimCorsa.bat')])
time.sleep(25)
shot('1-launcher')
check(running('opensimcorsa.exe'), 'le launcher tourne')
docs = [os.path.join(d, n) for d, dirs, _ in os.walk(os.path.expanduser('~')) for n in dirs
        if n == 'OpenSimCorsa.settings']
print('Reglages :', docs, flush=True)
check(bool(docs), 'dossier de reglages')

w = pyautogui.getWindowsWithTitle('OpenSimCorsa')
w = [x for x in w if x.title == 'OpenSimCorsa']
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
    check(running('speed-dreams-2.exe'), 'PILOTER lance le jeu')
    print('Au premier plan :', pyautogui.getActiveWindowTitle(), flush=True)
    key(0x0D, 0x1C)
    time.sleep(15)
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
    check(not running('speed-dreams-2.exe'), 'le jeu se ferme')
    subprocess.run(['taskkill', '/im', 'speed-dreams-2.exe', '/f'])
    time.sleep(6)
    shot('4-retour')
    check(running('opensimcorsa.exe'), 'retour au launcher')
else:
    check(False, 'fenetre du launcher')
subprocess.run(['taskkill', '/im', 'opensimcorsa.exe', '/f'])
if docs and os.path.exists(os.path.join(docs[0], 'journal.txt')):
    shutil.copy(os.path.join(docs[0], 'journal.txt'), out)
if os.path.exists('jeu.wav'):
    levels = loudness('jeu.wav')
    print('Niveau du son :', levels, flush=True)
    check(max(levels[-15:] or [-99]) > -35, 'on entend la voiture')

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
