"""Builds the game's programs back from assembly and checks they are the same, byte for byte.

  python tools/build.py [--en] [MODULE...]

--en: the English patch in place of the original.

Needs GNU binutils for sh-elf (sh-elf-as, sh-elf-ld, sh-elf-objcopy in PATH, or SH_PREFIX set to what comes
before `as`, such as C:/sh/bin/sh-elf-) and your disc in gamefiles/.
"""
import hashlib
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import disc
import gen_asm
import modules

PREFIX = os.environ.get('SH_PREFIX', 'sh-elf-')
BUILD = os.path.join(disc.ROOT, 'build', disc.VERSION)


def build(name):
    m = modules.Module(name)
    base = os.path.join(BUILD, name)
    try:
        subprocess.run([PREFIX + 'as', '-big', '--isa=sh2', '-o', base + '.o',
                        os.path.join(gen_asm.DECOMP, name + '.s')], check=True)
        subprocess.run([PREFIX + 'ld', '-EB', '-e', '0x%x' % m.base, '-Ttext', '0x%x' % m.base,
                        '-Map', base + '.map', '-o', base + '.elf', base + '.o'], check=True)
        subprocess.run([PREFIX + 'objcopy', '-O', 'binary', '-j', '.text', base + '.elf', base + '.code'], check=True)
    except FileNotFoundError as e:
        sys.exit(f'{e.filename} not found: install GNU binutils for sh-elf or set SH_PREFIX')
    except subprocess.CalledProcessError as e:
        return False, f'{name}: failed ({e.cmd[0]})'
    with open(base + '.code', 'rb') as f:
        code = f.read()
    # an overlay's other sections are pictures, maps and sound: they come from your disc as they are
    new = m.whole[:m.at] + code + m.whole[m.at + len(m.data):]
    with open(os.path.join(BUILD, m.file), 'wb') as f:
        f.write(new)
    if new != m.whole:
        bad = [i for i, (a, b) in enumerate(zip(code, m.data)) if a != b]
        return False, f'{m.file}: DIFFERENT: {len(bad)} bytes, code {len(code)} and {len(m.data)} long; first at ' + \
            ' '.join('%08X' % (m.base + i) for i in bad[:8])
    return True, f'{m.file:12} the same: {len(code):7} bytes built from {name}.s, file SHA-1 {hashlib.sha1(new).hexdigest()}'


def main():
    only = sys.argv[1:]
    for n in only:
        if n not in modules.FILES:
            sys.exit(f'{n}: not one of ' + ' '.join(modules.FILES))
    os.makedirs(BUILD, exist_ok=True)
    gen_asm.write_all(only)
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        results = list(pool.map(build, only or modules.FILES))
    for good, text in results:
        print(text)
    if not all(good for good, _ in results):
        sys.exit(1)


if __name__ == '__main__':
    main()
