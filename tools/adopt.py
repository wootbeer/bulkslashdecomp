"""Puts the drafts that match in match/PROGRAM/FILE.c, with names, and checks each file against the game.

    python tools/adopt.py PROGRAM...

match/files.txt says which routine goes where. A file is made anew from build/draft/PROGRAM; the C that was written by hand
in files with other names is left alone.
"""
import collections
import os
import re
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import autodraft
import cmatch
import disc
import draft
import permute
import readable

SMALL = re.compile(r'(s16|u16|s8|u8|ANGLE)$')
ALONE = '/* by itself: its declarations differ from the others\' */'
# a text that two routines have is there once if they are in one file
TOGETHER = {'draw_mission_failure': 'draw_mission_complete', 'draw_target_cleared': 'draw_target_destroyed'}
NOT_OURS = {'run_main', 'voice_task_2'}      # pieces of the library's start and of voice_task


def plan():
    out, program = collections.OrderedDict(), None
    with open(os.path.join(cmatch.MATCH, 'files.txt')) as f:
        for line in f:
            p = line.split('#')[0].split()
            if len(p) == 1:
                program = out.setdefault(p[0], [])
            elif p:
                program.append((int(p[0], 16), p[1]))
    return out


def tidy(text):
    """A struct on its variable's line, and no empty lines at the end"""
    return re.sub(r'(?m)\bstruct ?\n\{ ', 'struct { ', text).rstrip() + '\n'


def one_each(source):
    """extern s32 a, b[]; -> a line for each"""
    def split(m):
        return '\n'.join(f'extern {m[1]}{x.strip()};' for x in m[2].split(','))
    source = re.sub(r'; +(?=(extern|typedef) )', ';\n', source)
    return re.sub(r'(?m)^extern ((?:volatile |struct )?\w+ )((?:\**\w+(?:\[\w*\])*(?:\(\))?, *)+\**\w+(?:\[\w*\])*(?:\(\))?);', split, source)


def suited(source, data):
    """The routine with the variables declared as the others of its file have them"""
    k = source.index('\n{')
    head, body = source[:k], source[k:]
    for n, line in data.items():
        m = re.search(r'(?m)^extern (.*?)(\w+)((?:\[\w*\])*);$', '\n'.join(x for x in head.split('\n') if re.search(r'\b%s(\[|;)' % n, x)))
        o = re.fullmatch(r'extern (.*?)(\w+)((?:\[\w*\])*);', line)
        if not m or not o or m[0] == line:
            continue
        mine, many = m[1].strip(), bool(m[3])
        theirs, array = o[1].strip(), bool(o[3])
        there = n if array else '&' + n
        if mine == theirs:
            new = f'(&{n})' if many else f'{n}[0]'
        else:
            new = f'(({mine} *){there})' if many else f'(*({mine} *){there})'
        if mine != theirs and many:         # *(s16 *)x of an s16 x is x
            body = re.sub(r'\*\(%s \*\)%s\b(?!\[)' % (theirs, n), '\x00', body)
        if not many:
            body = re.sub(r'&%s\b' % n, '\x01', body)
        body = re.sub(r'(?<![\w.>"])%s\b' % n, lambda _: new, body)
        body = body.replace('\x00', n + '[0]' if array else n).replace('\x01', there if mine == theirs else f'({mine} *){there}')
        head = head.replace(m[0], line)
    return head + body


def split(head):
    """Its lines, with a declaration of several names as one for each"""
    for line in head.split('\n'):
        m = re.fullmatch(r'extern ((?:volatile )?\w+) ([^{}]*,[^{}]*);', line)
        if not m:
            yield line
            continue
        for n in m[2].split(','):
            if n.strip():
                yield f'extern {m[1]} {n.strip()};'


class Piece:
    """One routine: its declarations and its text"""
    def __init__(self, source, types, avoid):
        source = source[source.index('\n') + 1:]
        self.source = source
        d = permute.Draft('/* */\n' + source, types)
        self.name = d.name
        self.data, self.calls, self.types = {}, {}, {}
        for line in split(d.head):
            m = re.fullmatch(r'extern (\w+) (\w+)\(\);', line)
            if m:
                self.calls[m[2]] = m[1]
                continue
            m = re.fullmatch(r'extern (.*?)(\w+)((?:\[\w*\])*);', line)
            if m:
                self.data[m[2]] = line
                continue
            m = re.fullmatch(r'typedef .*?\b(\w+);', line)
            if m:
                self.types[m[1]] = line
            elif line.strip() and not line.startswith('#'):
                self.data[line] = line
        self.used = {x.name for x in permute.walk(d.body) if isinstance(x, permute.A.ID)} | set(re.findall(r'\w+', d.head))
        self.d = readable.renamed(d, avoid)
        self.returns = d.returns

    def text(self, old_style):
        t = readable.text(self.d)
        if not old_style or self.d.params == ['void']:
            return t
        star = '' if self.d.returns.endswith('*') else ' '
        names = [re.search(r'(\w+)$', p)[1] for p in self.d.params]
        return f'{self.d.returns}{star}{self.d.name}({", ".join(names)})\n' + '\n'.join(f'    {p};' for p in self.d.params) + '\n' + t[t.index('\n{') + 1:]


def group(lines):
    """extern s16 a; extern s16 b; on one line"""
    by = collections.OrderedDict()
    out = []
    for x in lines:
        m = re.fullmatch(r'extern ((?:volatile )?\w+) (\*?\w+(?:\[\w*\])*|\w+\(\));', x)
        if m:
            by.setdefault((m[1], m[2].endswith(')')), []).append(m[2])
        else:
            out.append(x)
    for (t, _), names in by.items():
        line = f'extern {t} '
        for k, n in enumerate(names):
            if len(line) + len(n) > 145:
                out.append(line.rstrip(' ,') + ';')
                line = f'extern {t} '
            line += n + ', '
        out.append(line.rstrip(' ,') + ';')
    return out


def file_text(title, header, pieces, old, value):
    data, calls, types = collections.OrderedDict(), collections.OrderedDict(), collections.OrderedDict()
    apart = []
    votes = collections.defaultdict(collections.Counter)
    for p in pieces:
        for n, x in p.data.items():
            votes[n][x] += 1
    for p in pieces:
        for n, x in p.types.items():
            if types.setdefault(n, x) != x:
                apart.append(p.name)
        for n in p.data:
            data[n] = votes[n].most_common(1)[0][0]
            if p.data[n] != data[n]:
                apart.append(p.name)
    own = {p.name for p in pieces}
    done = set()
    texts = []
    for p in pieces:
        for n, t in p.calls.items():
            if n in done:
                continue
            if n in own:
                calls[n] = value.get(n) or next(q.returns for q in pieces if q.name == n)
            else:
                t2 = calls.setdefault(n, t)
                if t2 != t:
                    calls[n] = 's32'
        done.add(p.name)
        if p.name in value:
            p.d.returns = value[p.name]
        texts.append(p.text(p.name in old))
    said = set(re.findall(r'\w+', '\n'.join(texts)))              # what a draft declares and does not use
    calls = {n: t for n, t in calls.items() if n in said}
    data = {n: x for n, x in data.items() if n in said or not re.fullmatch(r'\w+', n)}
    types = {n: x for n, x in types.items() if n in said or re.search(r'\b%s\b' % n, '\n'.join(data.values()))}
    lines = list(types.values()) + group(list(data.values()) + [f'extern {t} {n}();' for n, t in calls.items() if '*' not in t])
    lines += [f'extern {t}{n}();' for n, t in calls.items() if '*' in t]
    return f'/* {title} */\n#include "{header}"\n\n' + '\n'.join(lines) + '\n\n' + '\n'.join(texts), set(apart)


def check(program, files, ad):
    """{file: text} -> {file: {routine: does it match}}"""
    out = {n: {} for n in files}
    with tempfile.TemporaryDirectory() as work:
        os.mkdir(os.path.join(work, 'src'))
        order = list(files)
        for i, n in enumerate(order):
            with open(os.path.join(work, 'src', f'{i}.c'), 'w') as f:
                f.write(tidy(files[n]))
        got = cmatch.compile_all([(os.path.join(work, 'src', f'{i}.c'), cmatch.FLAGS) for i in range(len(order))], work, quiet=True)
        jobs = []
        for i, (s, _) in enumerate(got):
            if s:
                t = cmatch.texts_of(s)
                for k, (name, piece) in enumerate(cmatch.routines(s)):
                    jobs.append((order[i], name, piece, t, os.path.join(work, f'r{i}_{k}')))
        with ThreadPoolExecutor(os.cpu_count()) as pool:
            for (n, name, *_), r in zip(jobs, pool.map(lambda j: cmatch.compare(ad, program, *j[1:]), jobs)):
                out[n][name] = r[0]
    return out


def main():
    w = draft.World()
    where = plan()
    ad = cmatch.Addresses()
    for program in sys.argv[1:]:
        header = w.header(program)
        types = permute.typedefs(header)
        readable.GIVEN.clear()
        readable.GIVEN.update(readable.given_names(w, program))
        folder = os.path.join(disc.ROOT, 'build', 'draft', program)
        by = {n: a for a, n in w.names[program].items()}
        avoid = set(w.names[program].values()) | set(w.names['main'].values())
        files, alone = collections.OrderedDict((n, []) for _, n in where[program]), {}
        for f in os.listdir(folder) if os.path.isdir(folder) else []:
            if f.endswith('.c'):
                source = one_each(open(os.path.join(folder, f)).read())
                if source.startswith('/* MATCH'):
                    if f[:-2] not in by:
                        print(f'  {f[:-2]}: no routine has this name')
                        continue
                    a = by[f[:-2]]
                    if f[:-2] in NOT_OURS:
                        continue
                    try:
                        piece = Piece(source, types, avoid)
                    except Exception:
                        alone[f[:-2]] = source
                        continue
                    files[[n for x, n in where[program] if x <= a][-1]].append((a, piece))
        files = {n: [p for _, p in sorted(ps, key=lambda x: x[0])] for n, ps in files.items() if ps}
        old, value, spare = {n: set() for n in files}, {n: {} for n in files}, {n: [] for n in files}
        for n, ps in files.items():
            seen = set()
            for p in ps:
                for c, t in p.calls.items():
                    q = next((q for q in ps if q.name == c), None)
                    if q:
                        if t == 's32' and q.returns == 'void':
                            value[n][c] = 's32'
                        if c not in seen and any(SMALL.match(x.rsplit(' ', 1)[0]) for x in q.d.params):
                            old[n].add(c)
                seen.add(p.name)
        def settle():
          for turn in range(4):
            texts = {}
            for n, ps in files.items():
                for tried in range(20):
                    texts[n], apart = file_text(n.replace('_', ' ').capitalize(), header, ps, old[n], value[n])
                    if not apart:
                        break
                    if not tried:
                        votes = collections.defaultdict(collections.Counter)
                        for p in ps:
                            for x, line in p.data.items():
                                votes[x][line] += 1
                        most = {x: v.most_common(1)[0][0] for x, v in votes.items()}
                        for i, p in enumerate(ps):
                            if p.name in apart:
                                try:
                                    ps[i] = Piece('\n' + suited(p.source, {x: most[x] for x in p.data}), types, avoid)
                                except permute.c_parser.ParseError if hasattr(permute, 'c_parser') else Exception as e:
                                    print(f'  {p.name}: not suited to the others ({e})')
                        continue
                    spare[n] += [p for p in ps if p.name in apart]
                    ps[:] = [p for p in ps if p.name not in apart]
            got = check(program, texts, ad)
            again = False
            for n, ps in files.items():
                bad = [p for p in ps if not got[n].get(p.name)]
                if not got[n] and ps:
                    print(f'{program}/{n}.c does not compile')
                    with open(os.path.join(disc.ROOT, 'build', f'bad_{n}.c'), 'w') as f:
                        f.write(tidy(texts[n]))
                    # by halves
                    half = ps[len(ps) // 2:]
                    if len(ps) > 1:
                        spare[n] += half
                        del ps[len(ps) // 2:]
                        again = True
                    continue
                for p in bad:
                    again = True
                    more = {c for c in p.calls if any(q.name == c for q in ps)} - old[n]
                    if more and turn < 3:
                        old[n] |= more
                    else:
                        spare[n].append(p)
                        ps.remove(p)
            if not again:
                break

        settle()
        # what does not go with the others' declarations: in a file of its own
        for n in list(files):
            if spare[n]:
                m = n + '_more'
                files[m] = [Piece('\n' + p.source, types, avoid) for p in sorted(spare[n], key=lambda p: by[p.name])]
                old[m], value[m], spare[m], spare[n] = set(), {}, [], []
        settle()
        for n in files:
            alone.update((p.name, open(os.path.join(folder, p.name + '.c')).read()) for p in spare[n])
        files = {n: ps for n, ps in files.items() if ps or not n.endswith('_more')}
        out = os.path.join(cmatch.MATCH, program)
        os.makedirs(out, exist_ok=True)
        good = 0
        for n, ps in files.items():
            text, _ = file_text(n.replace('_', ' ').capitalize(), header, ps, old[n], value[n])
            with open(os.path.join(out, n + '.c'), 'w') as f:
                f.write(tidy(text))
            good += len(ps)
        # and what can't be put with others at all: as it was written
        for f in os.listdir(out):
            if open(os.path.join(out, f)).read().startswith(ALONE) and f[:-2] not in alone:
                os.remove(os.path.join(out, f))
        for n, first in TOGETHER.items():
            if n in alone and first in alone:
                rest = alone.pop(n)
                have = set(alone[first].split('\n'))
                head = rest[rest.index('\n', rest.index('#include')) + 1:]
                alone[first] += '\n' + '\n'.join(x for x in head.split('\n') if not (x.startswith('extern') and x in have))
                if os.path.exists(os.path.join(out, n + '.c')):
                    os.remove(os.path.join(out, n + '.c'))
        for n, source in alone.items():
            with open(os.path.join(out, n + '.c'), 'w') as f:
                f.write(tidy(ALONE + '\n' + source[source.index('\n') + 1:]))
        there = '\n'.join(open(os.path.join(out, f)).read() for f in os.listdir(out))
        for f in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
            if f[:-2] in by and f[:-2] not in NOT_OURS and open(os.path.join(folder, f)).read().startswith('/* MATCH') \
                    and not re.search(r'(?m)^\w[^;\n]*\b%s\([^;{]*\)[^{}()]*\{' % f[:-2], there):
                print(f'{program}: {f[:-2]} got lost')
        print(f'{program}: {good} routines in {len(files)} files, by themselves:', ' '.join(alone) or 'none')


if __name__ == '__main__':
    main()
