"""The game's files, read from your copy of the disc in gamefiles/.

  python tools/disc.py        take the files out of the disc image, to build/disc/

The image can be a .chd (needs chdman, from MAME, in PATH or CHDMAN set to it), a .bin (its .cue isn't
needed) or an .iso. Files already loose in gamefiles/ (1ST.BIN, TITLE.ALL...) are used as they are.
"""
import hashlib
import os
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAMEFILES = os.path.join(ROOT, 'gamefiles')
OUT = os.path.join(ROOT, 'build', 'disc')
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


def find_image():
    names = sorted(os.listdir(GAMEFILES)) if os.path.isdir(GAMEFILES) else []
    for ext in ('.iso', '.bin', '.chd'):
        for n in names:
            p = os.path.join(GAMEFILES, n)
            if n.lower().endswith(ext) and os.path.getsize(p) > 50 << 20:
                return p
    sys.exit('put your disc image (.chd, .bin or .iso) in gamefiles/')


def extract():
    image = find_image()
    os.makedirs(OUT, exist_ok=True)
    temp = None
    if image.lower().endswith('.chd'):
        chdman = os.environ.get('CHDMAN') or shutil.which('chdman')
        if not chdman:
            sys.exit('a .chd needs chdman (part of MAME) in PATH, or CHDMAN set to it')
        temp = os.path.join(ROOT, 'build', 'disc.bin')
        subprocess.run([chdman, 'extractcd', '-f', '-i', image, '-o', os.path.join(ROOT, 'build', 'disc.cue'),
                        '-ob', temp], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        image = temp
    with open(image, 'rb') as f:
        listing, sector = files(f)
        with open(os.path.join(OUT, 'IP.BIN'), 'wb') as o:
            o.write(b''.join(sector(i) for i in range(16)))
        for name, (lba, size) in listing.items():
            if name.endswith('.SD2'):       # the two audio tracks
                continue
            with open(os.path.join(OUT, os.path.basename(name)), 'wb') as o:
                left = size
                while left > 0:
                    o.write(sector(lba)[:left])
                    lba, left = lba + 1, left - SECTOR
    if temp:
        os.remove(temp)


def read(name):
    loose = os.path.join(GAMEFILES, name)
    path = loose if os.path.exists(loose) else os.path.join(OUT, name)
    if not os.path.exists(path):
        extract()
    with open(path, 'rb') as f:
        return f.read()


def main():
    extract()
    for n in sorted(os.listdir(OUT)):
        with open(os.path.join(OUT, n), 'rb') as f:
            d = f.read()
        print(f'{hashlib.sha1(d).hexdigest()}  {len(d):9} {n}')


if __name__ == '__main__':
    main()
