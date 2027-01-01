#!/usr/bin/env python3
"""Verifie que toutes les DLL dont le jeu a besoin sont dans le paquet."""
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(sys.argv[1])
files = [f for f in root.rglob('*') if f.suffix.lower() in ('.dll', '.exe')]
shipped = {f.name.lower() for f in files}
system = {f.name[3:-2].lower() + '.dll'
          for f in pathlib.Path('/usr/x86_64-w64-mingw32/lib').glob('lib*.a')}
missing = {}

for f in files:
    dump = subprocess.run(['x86_64-w64-mingw32-objdump', '-p', str(f)],
                          capture_output=True, text=True).stdout
    for name in re.findall(r'DLL Name: (\S+)', dump):
        if name.lower() not in shipped and name.lower() not in system:
            missing.setdefault(name, []).append(f.name)

print(len(files), 'binaires verifies')
for name, users in missing.items():
    print('MANQUANT', name, 'pour', ', '.join(users))
sys.exit(bool(missing))
