"""Drafts C for many routines, each in several ways, compiles all and says which come out the same.

    python tools/autodraft.py PROGRAM [-j JOBS] [ROUTINE...]

Writes build/draft/PROGRAM/NAME.c for each: the best draft, with /* MATCH */ or /* 5 of 60 words differ */ on top.
"""
import bisect
import difflib
import multiprocessing
import os
import pickle
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor

import cmatch
import disc
import draft
import draftdiff
import modules

WAYS = ['flip', 'keep', 'once', 'int', 'raw', 'apart', 'regs', 'apart2', 'calls', 'chain', 'tails', 'copy', 'plain', 'unsigned', 'before', 'values',
        'returns', 'own', 'late', 'inline', 'memory', 'steps', 'ifs', 'shared', 'bounds', 'reuse', 'for', 'high', 'apart3', 'reload', 'embed', 'sums', 'constants', 'pointers', 'untail', 'inits', 'spills', 'spills2', 'hoist', 'ternary', 'absolute', 'sgl', 'fold', 'pieces', 'frames', 'saved', 'saved2', 'held', 'zero', 'shifts', 'votes', 'stores', 'tail', 'meeting', 'ranges', 'chosen', 'stops', 'cuts', 'wide', 'regs2', 'strides', 'results', 'params', 'choose', 'sink', 'sinks', 'dead', 'lines', 'parts', 'initials']


def is_c(w, program, a):
    """Made by the compiler, not by hand: it sets up a frame. That can come late, after other instructions"""
    p = w.progs[program]
    return any(p.map.ins[x].word == 0x6EF3 for x in p.body[a])


# from here on a program is Sega's libraries (SGL, CPK, STM) and the C library
LIBRARIES = {'main': 0x06008494, 'movie': 0x0602664C, 'ending': 0x0602C000}


def todo(w, program, everything=False):
    """What the program has that no earlier one has, and no C yet (or all of it)"""
    done = set()
    for folder, _, files in [] if everything else os.walk(cmatch.MATCH):
        for f in files:
            if f.endswith('.c'):
                with open(os.path.join(folder, f)) as h:
                    done |= set(re.findall(r'(?m)^\w[\w \*]*?\b(\w+)\([^;{]*\)[^{}()]*\{', h.read()))
    seen = set()
    for n in modules.FILES:
        p = w.progs[n]
        if n == program:
            break
        seen |= {p.shape[s] for s in p.shape if len(p.body[s]) >= 6}
    p = w.progs[program]
    return [a for a in sorted(p.map.functions) if a < LIBRARIES.get(program, 1 << 32) and p.shape[a] not in seen and is_c(w, program, a) and w.label(program, a) not in done
            and not w.label(program, a).startswith('_')]


def apart(ours, theirs, m, at, want):
    """How many instructions have to change, in, out or to another"""
    plain = lambda s: [re.sub(r'\+-?\d+$', '', x) for x in draftdiff.until_return(s)]
    a = plain(draftdiff.side(ours, at))
    b = draftdiff.side(m.data[at - m.base:at - m.base + want], at)
    n = 0
    for tag, i, j, k, l in difflib.SequenceMatcher(None, a, plain(b), False).get_opcodes():
        if tag != 'equal':
            n += max(j - i, l - k)
    return max(n, 1)


def apart_names(text, k):
    """The draft with names of its own, so that many fit in one file"""
    body = text[text.index('\n', text.index('#include')) + 1:]
    own = set(re.findall(r'(?m)^extern [^;]*?(\w+)(?:\[\w*\]|\(\))*;$', body)) | set(re.findall(r'(?m)^typedef .*?(\w+);$', body)) \
        | set(re.findall(r'(?m)^(?:s32|void) (\w+)\(', body))
    return '\n'.join(x if x.startswith('#') else re.sub(r'(?<![.>\w])\w+', lambda r: f'{r[0]}__{k}' if r[0] in own else r[0], x) for x in body.split('\n'))


def bad_ones(texts, head):
    """Which of these does this machine's own compiler refuse? One that is wrong would take the whole file along"""
    if not shutil.which('gcc'):
        return set()
    source, starts = head + '\n', []
    for t in texts:
        starts.append(source.count('\n') + 1)
        source += t + '\n'
    err = subprocess.run(['gcc', '-std=gnu89', '-w', '-fsyntax-only', '-fmax-errors=0', '-I', cmatch.MATCH, '-x', 'c', '-'], input=source, capture_output=True, text=True).stderr
    return {max(0, bisect.bisect_right(starts, int(r[1])) - 1) for r in re.finditer(r'(?m)^<stdin>:(\d+):\d+: error', err)}


def include(batch):
    return re.search(r'(?m)^#include.*', batch[0][2])[0]


def cut_batch(batch, many=16):
    """[(name, way, text)] -> files of 16: [[(number, text with names of its own)]], and those that cannot be compiled"""
    files, bad = [], set()
    for i in range(0, len(batch), many):
        some = [(i + k, apart_names(x[2], k)) for k, x in enumerate(batch[i:i + many])]
        wrong = bad_ones([t for _, t in some], include(batch))
        bad |= {some[k][0] for k in wrong}
        files.append([x for k, x in enumerate(some) if k not in wrong])
    return [x for x in files if x], bad


def one(job):
    """Compiles a batch of (name, way, text) and compares"""
    program, batch, addresses = job
    with open(addresses, 'rb') as f:
        ad = pickle.load(f)
    out = []
    with tempfile.TemporaryDirectory() as work:
        src = os.path.join(work, 'src')
        os.mkdir(src)
        many, files, parts = 16, [], cut_batch(batch)[0]
        for i, some in enumerate(parts):
            p = os.path.join(src, f'{i}.c')
            with open(p, 'w') as f:
                f.write('\n'.join([include(batch)] + [t for _, t in some]) + '\n')
            files.append((p, cmatch.FLAGS))
        got = {}
        for i, s in enumerate(cmatch.compile_all(files, work, quiet=True)):
            i = parts[i][0][0] // many
            if s[0]:
                texts = cmatch.texts_of(s[0])
                for n, piece in cmatch.routines(s[0]):
                    r = re.fullmatch(r'(\w+)__(\d+)', n)
                    if r:
                        got[i * many + int(r[2])] = (re.sub(r'(_\w+?)__\d+\b', r'\1', piece), texts)
        for i, (name, way, text) in enumerate(batch):
            if i not in got:
                out.append((name, way, None, 'not compiled', text))
                continue
            same, message, ours, theirs, _ = cmatch.compare(ad, program, name, got[i][0], got[i][1], os.path.join(work, f'r{i}'), alone=True)
            want = ad.size[program].get(ad.find(program, name), 0)
            x = 0 if same else 1000000 if not ours else apart(ours, theirs, ad.modules[program], ad.find(program, name), want)
            out.append((name, way, x, message, text))
    return out


def try_all(program, jobs, addresses, cores=4, size=160):
    batches = [jobs[i:i + size] for i in range(0, len(jobs), size)]
    with ProcessPoolExecutor(cores) as pool:
        for r in pool.map(one, [(program, b, addresses) for b in batches]):
            yield from r


def address_file(w):
    path = os.path.join(disc.ROOT, 'build', 'addresses.pickle')
    ad = cmatch.Addresses.__new__(cmatch.Addresses)
    ad.hardware = w.hardware
    ad.by = {p: {n: a for a, n in w.names[p].items()} for p in w.names}
    ad.hw = {n: a for a, n in w.hardware.items()}
    ad.modules = {n: p.m for n, p in w.progs.items()}
    ad.size = {n: {a: 2 * len(b) for a, b in p.body.items()} for n, p in w.progs.items()}
    with open(path, 'wb') as f:
        pickle.dump(ad, f)
    return path


W = None        # the world, that the processes that draft get by fork


def learn_some(job):
    """Draft some routines, to see what each routine is given, and by which register it is called"""
    p, some = job
    w = W
    w.noting = True
    for a in some:
        try:
            draft.draft(w, p, a)
        except Exception:
            pass
    return w.seen_args, w.by_register, w.votes, w.seen_fields, w.signs


def learn(w, program, cores):
    global W
    path = os.path.join(disc.ROOT, 'build', f'learnt_{program}.pickle')
    parts = []
    for p in ['main', program] if program != 'main' else ['main']:
        c = [a for a in sorted(w.progs[p].map.functions) if is_c(w, p, a) and (p != 'main' or a < 0x06008494)]
        parts += [(p, c[k::cores]) for k in range(cores)]
    for _ in range(2):
        W = w
        with multiprocessing.get_context('fork').Pool(cores, maxtasksperchild=1) as pool:
            for seen, reg, votes, fields, signs in pool.imap(learn_some, parts, chunksize=1):
                for k, s in seen.items():
                    for n, t in s.items():
                        w.seen_args.setdefault(k, {}).setdefault(n, set()).update(t)
                for k, s in fields.items():
                    w.seen_fields.setdefault(k, set()).update(s)
                for k, s in signs.items():
                    for x, n in s.items():
                        w.signs.setdefault(k, {}).setdefault(x, set()).update(n)
                for k, s in votes.items():
                    w.votes.setdefault(k, set()).update(s)
                for k, s in reg.items():
                    w.by_register[k] = s
        for k, s in w.seen_args.items():
            for n, t in s.items():
                t = t - {None}
                if len(t) == 1:
                    w.args.setdefault(k, {})[n] = next(iter(t))
    with open(path, 'wb') as f:
        pickle.dump((w.args, w.seen_args, w.by_register, w.votes, w.seen_fields, w.signs), f)


def ways(job):
    program, a, wanted, seen = job
    w, out = W, []
    name = w.label(program, a)
    for way in wanted:
        try:
            e, t = draft.draft(w, program, a, way, 1)
        except Exception as x:
            if way == ():
                out.append((name, None, repr(x)[:80]))
            continue
        if t not in seen:
            seen.add(t)
            out.append((name, way, f'#include "{w.header(program)}"\n\n{e}\n\n{t}'))
    return out


def main():
    program, args, cores = sys.argv[1], sys.argv[2:], 4
    if '-j' in args:
        k = args.index('-j')
        cores = int(args[k + 1])
        del args[k:k + 2]
    done, options = [], [x for x in args if x == '-a']
    args = [x for x in args if x != '-a']
    rounds = 2
    if '-r' in args:
        k = args.index('-r')
        rounds = int(args[k + 1])
        del args[k:k + 2]
    w = draft.World()
    draft.prepare(w)
    known = os.path.join(disc.ROOT, 'build', f'learnt_{program}.pickle')
    if '-l' in args or not os.path.exists(known):
        w.noting = True
        args = [x for x in args if x != '-l']
        learn(w, program, cores)
        draft.guess(w)
        w.noting = False
        if '-s' in args:
            return
    else:
        with open(known, 'rb') as f:
            w.args, w.seen_args, w.by_register, w.votes, w.seen_fields, w.signs = pickle.load(f)
    draft.guess(w)
    by = {n: a for a, n in w.names[program].items()}
    want = [by.get(n) or int(n.split('_')[-1], 16) for n in args] or todo(w, program)
    global W
    W = w
    best, tried, addresses = {}, {}, address_file(w)
    if '-a' not in options:         # those that match already are left alone
        folder = os.path.join(disc.ROOT, 'build', 'draft', program)
        for a in list(want):
            f = os.path.join(folder, w.label(program, a) + '.c')
            if os.path.exists(f) and open(f).read(9) == '/* MATCH ':
                want.remove(a)
                done.append(a)
        print(f'{len(done)} match already, {sum(2 * len(w.progs[program].body[a]) for a in done)} bytes')
    broken = []
    for round_ in range(rounds):
        jobs, plan = [], []
        for a in want:
            name = w.label(program, a)
            if round_ and (name not in best or best[name][0] in (0, None)):
                continue
            if round_ > 2 and best[name][4] < round_ - 1:
                continue        # no better in the last round
            now = best[name][2] if round_ else ()
            plan.append((program, a, [(), ('returns',), ('saved',)] if not round_ else
                         [tuple(sorted(set(now) ^ {x})) for x in WAYS], tried.setdefault(name, set())))
        with multiprocessing.get_context('fork').Pool(cores) as pool:
            for r in pool.imap(ways, plan, chunksize=2):
                jobs += [x for x in r if x[1] is not None]
                broken += [(x[0], x[2]) for x in r if x[1] is None]
        for name, way, text in jobs:
            tried[name].add(text)
        if not round_:
            print(f'{len(want)} routines, {len(broken)} without a draft', flush=True)
            for n, x in broken:
                print('  ', n, x)
        for name, way, x, message, text in try_all(program, jobs, addresses, cores):
            if name not in best or (x is not None and (best[name][0] is None or x < best[name][0])):
                best[name] = (x, message, way, text, round_)
        print(f'round {round_}: {len(jobs)} drafts, {sum(1 for x in best.values() if x[0] == 0)} match', flush=True)
    out = os.path.join(disc.ROOT, 'build', 'draft', program)
    os.makedirs(out, exist_ok=True)
    good = size = 0
    for a in want:
        name = w.label(program, a)
        if name not in best:
            continue
        x, message, way, text, _ = best[name]
        n = 2 * len(w.progs[program].body[a])
        if x == 0:
            good += 1
            size += n
        path = os.path.join(out, name + '.c')
        if x and os.path.exists(path) and open(path).read(9) == '/* MATCH ':
            continue        # matched by hand meanwhile
        with open(os.path.join(out, name + '.c'), 'w') as f:
            f.write(f'/* {"MATCH" if x == 0 else message} of {n} bytes, {" ".join(way)} */\n{text}')
        print(f'{"MATCH" if x == 0 else x} {name} {n} {" ".join(way)} {message if x is None else ""}'.replace('\n', ' ')[:200])
    print(f'{good} of {len(want)} routines, {size} bytes')


if __name__ == '__main__':
    main()
