"""The game's files, read from your copy of the disc in gamefiles/.

  python tools/disc.py        take the files out of the disc images, to build/VERSION/disc/

An image can be a .chd (needs chdman, from MAME, in PATH or CHDMAN set to it), a .bin (track 1 if there are more; its
.cue isn't needed) or an .iso. There are two versions of the game, told apart by their 1ST.BIN: jp, the original,
and en, the English patch 1.001. The tools work on jp, or on en if they are given --en.
"""
import hashlib
import os
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAMEFILES = os.path.join(ROOT, 'gamefiles')
# SHA-1 of 1ST.BIN
VERSIONS = {'jp': 'a77616a014df36ab76b4942452a3d4bd6ce90122', 'en': 'ca6e334e589e82d9cbf55cef6e65ecaf100b43e3'}
VERSION = 'jp'
if '--en' in sys.argv:
    sys.argv.remove('--en')
    VERSION = 'en'
SECTOR = 2048


def sector_reader(f):
    """(size of a sector in the file, where its 2048 bytes start)"""
    f.seek(0)
    if f.read(12) == b'\0' + b'\xff' * 10 + b'\0':
        return 2352, 16
    return 2048, 0


def files(f):
    """name -> (first sector, size) of the disc's root folder; the game has no others"""
    step, skip = sector_reader(f)

    def sector(n):
        f.seek(n * step + skip)
        return f.read(SECTOR)
    pvd = sector(16)
    if pvd[1:6] != b'CD001':
        sys.exit('this is not an image of the disc')
    lba, size = struct.unpack('<I', pvd[158:162])[0], struct.unpack('<I', pvd[166:170])[0]
    out = {}
    for s in range((size + SECTOR - 1) // SECTOR):
        d, p = sector(lba + s), 0
        while p < SECTOR and d[p]:
            r = d[p:p + d[p]]
            name = r[33:33 + r[32]].decode('latin1').split(';')[0]
            if not r[25] & 2:
                out[name] = (struct.unpack('<I', r[2:6])[0], struct.unpack('<I', r[10:14])[0])
            p += d[p]
    return out, sector


def folder(version):
    return os.path.join(ROOT, 'build', version, 'disc')


def find_images():
    names = sorted(os.listdir(GAMEFILES)) if os.path.isdir(GAMEFILES) else []
    out = [os.path.join(GAMEFILES, n) for n in names if n.lower().endswith(('.iso', '.bin', '.chd'))]
    return [p for p in out if os.path.getsize(p) > 50 << 20]


def extract_image(image):
    """Takes an image's files out; returns its version, or None if it isn't one that is known"""
    temp = None
    os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
    if image.lower().endswith('.chd'):
        chdman = os.environ.get('CHDMAN') or shutil.which('chdman')
        if not chdman:
            sys.exit('a .chd needs chdman (part of MAME) in PATH, or CHDMAN set to it')
        temp = os.path.join(ROOT, 'build', 'disc.bin')
        subprocess.run([chdman, 'extractcd', '-f', '-i', image, '-o', os.path.join(ROOT, 'build', 'disc.cue'),
                        '-ob', temp], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        image = temp
    try:
        with open(image, 'rb') as f:
            listing, sector = files(f)

            def content(name):
                lba, size = listing[name]
                return b''.join(sector(lba + i) for i in range((size + SECTOR - 1) // SECTOR))[:size]
            sha = hashlib.sha1(content('1ST.BIN')).hexdigest() if '1ST.BIN' in listing else None
            version = next((v for v, x in VERSIONS.items() if x == sha), None)
            if not version:
                return None
            out = folder(version)
            os.makedirs(out, exist_ok=True)
            with open(os.path.join(out, 'IP.BIN'), 'wb') as o:
                o.write(b''.join(sector(i) for i in range(16)))
            for name in listing:
                if not name.endswith('.SD2'):       # the two audio tracks
                    with open(os.path.join(out, os.path.basename(name)), 'wb') as o:
                        o.write(content(name))
            return version
    finally:
        if temp:
            os.remove(temp)


def extract():
    found = {}
    for image in find_images():
        v = extract_image(image)
        found[image] = v
        if not v:
            print(f'{os.path.basename(image)}: not a version of the game that is known')
    return found


def read(name):
    path = os.path.join(folder(VERSION), name)
    if not os.path.exists(path):
        extract()
    if not os.path.exists(path):
        sys.exit({'jp': 'put an image of the Japanese disc (.chd, .bin or .iso) in gamefiles/',
                  'en': 'put an image of the English patch 1.001 (.chd, .bin or .iso) in gamefiles/'}[VERSION])
    with open(path, 'rb') as f:
        return f.read()


def main():
    for image, version in extract().items():
        if version:
            print(f'{os.path.basename(image)}: {version}')
            for n in sorted(os.listdir(folder(version))):
                with open(os.path.join(folder(version), n), 'rb') as f:
                    d = f.read()
                print(f'  {hashlib.sha1(d).hexdigest()}  {len(d):9} {n}')


if __name__ == '__main__':
    main()
