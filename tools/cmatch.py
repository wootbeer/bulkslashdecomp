"""Compiles C with the game's own compiler and compares each routine with the original, byte for byte.

  python tools/cmatch.py [--en] [-v] [--flags "-O2 -m2"] [FILE...]

FILE is match/PROGRAM/NAME.c (all of them if none is given); a routine is looked for in that program, by its name in
decomp/symbols.txt or as sub_ADDRESS. -v shows both sides of a routine that differs. A line of its own,
/* flags: ... */, gives a file other options.

Needs the compiler, Cygnus 2.7-96Q3 for the Saturn (CPP.EXE, CC1.EXE, GO32.EXE, EMU387), in compiler/ or where
COMPILER_DIR says; DOSBox (`dosbox` in PATH, or DOSBOX set to it), as it is a DOS program; and what build.py needs.
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import build
import disc
import modules
import names as names_
import sh2

MATCH = os.path.join(disc.ROOT, 'match')
COMPILER = os.environ.get('COMPILER_DIR', os.path.join(disc.ROOT, 'compiler'))
FLAGS = '-O -m2'


WRONG = re.compile(r'undeclared|has no member|parse error|syntax error|incomplete|invalid|too (?:many|few) arg')


def compile_all(sources, work, quiet=False):
    """[(path, flags)] -> [assembly or None], all in one run of DOSBox"""
    for f in ('CPP.EXE', 'CC1.EXE', 'GO32.EXE', 'EMU387'):
        p = os.path.join(COMPILER, f)
        if not os.path.exists(p):
            sys.exit(f'{p} not found: see BUILDING.md')
        shutil.copy(p, work)
    for h in glob.glob(os.path.join(MATCH, '*.h')):
        shutil.copy(h, os.path.join(work, os.path.basename(h).upper()))
    bat = ['@echo off', 'set GO32=2r1']         # its errors into the log as well
    for i, (path, flags) in enumerate(sources):
        shutil.copy(path, os.path.join(work, f'F{i}.C'))
        if quiet:       # drafts: this machine's own preprocessor, for speed
            subprocess.run([build.PREFIX + 'cpp' if shutil.which(build.PREFIX + 'cpp') else 'cpp', '-undef', '-nostdinc', '-P', '-I', MATCH, path,
                            os.path.join(work, f'F{i}.I')], stderr=subprocess.DEVNULL)
        else:
            bat.append(f'CPP.EXE -undef -I. F{i}.C F{i}.I > F{i}.LOG')
        bat.append(f'CC1.EXE -quiet {flags} F{i}.I -o F{i}.S >> F{i}.LOG')
        if os.path.getsize(path) == 0:
            sys.exit(f'{path} is empty')
    with open(os.path.join(work, 'RUN.BAT'), 'w', newline='') as f:
        f.write('\r\n'.join(bat + ['exit', '']))
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    conf = os.path.join(work, 'dosbox.cfg')
    with open(conf, 'w') as f:
        f.write('[cpu]\ncore=dynamic\ncycles=fixed 500000\n[dosbox]\nmemsize=32\n')
    try:
        subprocess.run([os.environ.get('DOSBOX', 'dosbox'), '-conf', conf, '-c', f'mount c "{work}"', '-c', 'c:',
                        '-c', 'RUN.BAT', '-c', 'exit'], env=env, timeout=60 + 10 * len(sources),
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except FileNotFoundError:
        sys.exit('DOSBox not found: install it or set DOSBOX')
    except subprocess.TimeoutExpired:
        sys.exit('DOSBox did not finish')
    out = []
    for i, (path, _) in enumerate(sources):
        s = os.path.join(work, f'F{i}.S')
        text = open(s, encoding='latin1').read().replace('\r', '') if os.path.exists(s) else ''
        if '_' not in text or 'gcc2_compiled.' not in text:
            text = None
            log = os.path.join(work, f'F{i}.LOG')
            log = open(log, errors='replace').read()[:2000] if os.path.exists(log) else ''
            if not quiet:
                print(f'{path}: not compiled', log)
        else:
            # it goes on after an error and leaves the statement out, so say so
            log = os.path.join(work, f'F{i}.LOG')
            log = open(log, errors='replace').read()[:2000] if os.path.exists(log) else ''
            log = '\n'.join(l for l in log.split('\n') if WRONG.search(l))
            if log and not quiet:
                print(f'{path}: {log}')
        if quiet:
            text = (text, log)
        out.append(text)
    return out


def routines(text):
    """The assembly cut into (name, piece): a piece starts after the routine before, so it has the routine's texts"""
    text = text[text.index('___gnu_compiled_c:') + len('___gnu_compiled_c:'):]
    cuts, last = [], 0
    for r in re.finditer(r'(?m)^_(\w+):\n', text):
        cuts.append((r[1], r.start()))
    out = []
    for i, (name, at) in enumerate(cuts):
        end = len(text)
        if i + 1 < len(cuts):
            # the next routine's texts (LC labels) and .align and .global are before its label
            end = cuts[i + 1][1]
            r = re.search(r'(?m)^LC\d+:', text[at:end])
            if r:
                end = at + r.start()
            end = at + len(re.sub(r'(?:\t\.(?:align \d+|global\t\w+|text|data)\n)+\Z', '', text[at:end]))
        out.append((name, text[last:end]))
        last = end
    return out


class Addresses:
    def __init__(self):
        names, _, self.hardware = names_.load()
        progs = {n: names_.Program(n) for n in modules.FILES}
        names_.spread(progs, names)
        self.by = {p: {n: a for a, n in names[p].items()} for p in names}
        self.hw = {n: a for a, n in self.hardware.items()}
        self.modules = {n: p.m for n, p in progs.items()}

    def find(self, program, name):
        for d in (self.by[program], self.by['main'], self.hw):
            if name in d:
                return d[name]
        r = re.fullmatch(r'(?:sub|data|ram)_([0-9A-F]{8})', name)
        return int(r[1], 16) if r else None


def run(*args):
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(r.stderr.strip()[:600])
    return r.stdout


def texts_of(text):
    """The strings of a compiled file, by label"""
    out = {}
    for label, line in re.findall(r'(?m)^(LC\d+):\n\t\.ascii "(.*)"$', text):
        out[label] = re.sub(rb'\\([0-7]{1,3})|\\(.)', lambda r: bytes([int(r[1], 8)]) if r[1] else r[2], line.encode('latin1'))
    return out


def compare(addresses, program, name, piece, texts, base, alone=False):
    r = compare_at(0, addresses, program, name, piece, texts, base, alone)
    if not r[0] and r[2] and not piece.lstrip().startswith('.global') and '.align 1' in piece:
        # the routine's data may start between two longs
        r2 = compare_at(2, addresses, program, name, piece, texts, base, alone)
        if r2[0]:
            return r2
    return r


def compare_at(between, addresses, program, name, piece, texts, base, alone):
    """(bytes that are the same or None, message, ours, the original's). alone: a text that an earlier routine
    of the original's file has is taken from there"""
    a = addresses.find(program, name)
    m = addresses.modules[program]
    if a is None or not m.has(a):
        return False, 'has no address: name it in decomp/symbols.txt', b'', b'', 0
    # Hitachi's syntax as gas takes it; the alignment after the routine isn't its own
    piece = re.sub(r'(\t\.align \d+\n)+\Z', '', piece)
    if alone:
        for label, s in texts_of(piece).items():
            o = a - m.base
            at = m.data.rfind(s, 0, o)
            if at >= 0 and m.data.rfind(b'\x00\x0b', 0, o - 4) > at:       # an rts after it
                piece = re.sub(r'(?m)(^\t\.align \d+\n)?^%s:\n\t\.ascii ".*"\n' % label, '', piece)
                texts = dict(texts, **{label: s})
    body = re.sub(r'(?m)^\t\.(text|data)\n', '', piece).rstrip('\n')
    try:
        with open(base + '.s', 'w') as f:
            f.write('\t.text\n' + '\t.short 9\n' * (between // 2) + body + '\n__end:\n')
        run(build.PREFIX + 'as', '-big', '--isa=sh2', '-o', base + '.o', base + '.s')
        args, unknown = [], []
        at = end = None
        for line in run(build.PREFIX + 'nm', base + '.o').splitlines():
            p = line.split()
            if p[0] == 'U':
                x = addresses.find(program, p[1][1:])
                if p[1] in texts:
                    # a string that an earlier routine of the file has too is there, once
                    x = m.data.rfind(texts[p[1]], 0, a - m.base)
                    x = x + m.base if x >= 0 else None
                if x is None:
                    unknown.append(p[1])
                else:
                    args.append(f'--defsym={p[1]}={x:#x}')
            elif p[2] == '_' + name:
                at = int(p[0], 16)
            elif p[2] == '__end':
                end = int(p[0], 16)
        if unknown:
            return False, 'not known: ' + ' '.join(unknown), b'', b'', a
        run(build.PREFIX + 'ld', '-EB', '-e', '0', f'-Ttext={a - at:#x}', *args, '-o', base + '.elf', base + '.o')
        run(build.PREFIX + 'objcopy', '-O', 'binary', '-j', '.text', base + '.elf', base + '.out')
    except RuntimeError as e:
        return False, str(e), b'', b'', a
    with open(base + '.out', 'rb') as f:
        ours = f.read()[between:end]
    at -= between
    o = a - at - m.base
    theirs = m.data[o:o + len(ours)]
    bad = sum(1 for i in range(0, len(ours), 2) if ours[i:i + 2] != theirs[i:i + 2])
    return bad == 0, f'{len(ours)} bytes' if not bad else f'{bad} of {len(ours) // 2} words differ', ours, theirs, a - at


def listing(b, at):
    out = []
    for i in range(0, len(b) - 1, 2):
        w = b[i] << 8 | b[i + 1]
        x = sh2.decode(w, at + i)
        t = x.text if x else '.short'
        if x and x.target is not None:
            t = t.replace('{}', '%08X' % x.target)
        out.append(f'{w:04x} {t}')
    return out


def main():
    args, verbose, flags, only = sys.argv[1:], False, FLAGS, []
    while args:
        x = args.pop(0)
        if x == '-v':
            verbose = True
        elif x == '--flags':
            flags = args.pop(0)
        else:
            only.append(x)
    files = only or sorted(glob.glob(os.path.join(MATCH, '*', '*.c')))
    sources = []
    for f in files:
        with open(f) as h:
            r = re.search(r'(?m)^/\* flags: (.*?) \*/$', h.read())
        sources.append((f, r[1] if r else flags))
    addresses = Addresses()
    good = total = size = 0
    with tempfile.TemporaryDirectory() as work:
        texts = compile_all(sources, work)
        jobs = []
        for i, ((path, _), text) in enumerate(zip(sources, texts)):
            program = os.path.basename(os.path.dirname(os.path.abspath(path)))
            if program not in modules.FILES:
                sys.exit(f'{path}: its folder must be one of ' + ' '.join(modules.FILES))
            if text is None:
                total += 1
                continue
            for k, (name, piece) in enumerate(routines(text)):
                jobs.append((path, program, name, piece, texts_of(text), os.path.join(work, f'r{i}_{k}')))
        with ThreadPoolExecutor(os.cpu_count()) as pool:
            results = list(pool.map(lambda j: compare(addresses, *j[1:]), jobs))
    for (path, program, name, _, _, _), (same, message, ours, theirs, at) in zip(jobs, results):
        total += 1
        good += same
        size += len(ours) if same else 0
        print(f'{"MATCH " if same else "differs"} {os.path.relpath(path)} {name}: {message}')
        if verbose and not same and ours:
            for i, (x, y) in enumerate(zip(listing(ours, at), listing(theirs, at))):
                print(f'   {at + 2 * i:08X} {"  " if x == y else "* "}{x:32} {y}')
    print(f'{good} of {total} routines match, {size} bytes')
    sys.exit(good != total)


if __name__ == '__main__':
    main()
