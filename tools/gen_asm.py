"""Makes the assembly of each program from your copy of the game: decomp/MODULE.s, for the GNU assembler
(decomp/en/MODULE.s for the English patch).

  python tools/gen_asm.py [--en] [MODULE...]
"""
import os
import re
import sys

import disc
import modules
import names as names_

DECOMP = os.path.join(disc.ROOT, 'decomp', *(['en'] if disc.VERSION == 'en' else []))


class Writer:
    def __init__(self, prog, names, notes, hardware, resident):
        self.p, self.m, self.c = prog, prog.m, prog.map
        self.names, self.notes, self.hardware, self.resident = names, notes, hardware, resident
        self.outside = {}          # name -> address, for what isn't in this program
        self.inside = {}           # address -> label

    def label(self, a):
        """What a constant that is an address is called, or None if it isn't one"""
        m = self.m
        if m.has(a):
            if a not in self.inside:
                self.inside[a] = self.names.get(a) or \
                    ('sub_%08X' if a in self.c.functions else 'data_%08X') % a
            return self.inside[a]
        if a in self.hardware:
            n = self.hardware[a]
        elif a in self.names:
            n = self.names[a]
        elif m.name != 'main' and a in self.resident:
            n = self.resident[a]
        elif 0x06004000 <= a < 0x06100000:
            n = 'ram_%08X' % a
        else:
            return None
        self.outside[n] = a
        return n

    def data_pointer(self, a):
        """A long in the data: is it an address? Only if it points to something known"""
        v = self.m.long(a)
        if v in self.c.functions or v in self.names or v in self.inside:
            return self.label(v)
        return None

    def write(self):
        m, c = self.m, self.c
        local = {a: '.L%08X' % a for a in c.labels}
        pool = {}
        for a, n in c.pools.items():
            pool[a] = '.Lk%08X' % a
        for a in c.functions:
            self.label(a)
        constant = {}
        for a, n in c.pools.items():
            if n == 4:
                v = m.long(a)
                constant[a] = local[v] if v in local and v not in c.functions and v not in self.names \
                    else self.label(v)
        for a in self.names:
            if m.has(a):
                self.label(a)
        for i in c.ins.values():       # tables and mova's data
            if i.kind == 'mova' and i.target not in c.tables:
                self.label(i.target)
        body, a = [], m.base
        items = []
        out = body.append
        starts = sorted(set(c.ins) | set(c.pools) | set(c.tables))
        k = 0
        placed = set()

        def put_labels(x, size):
            for y in range(x, x + size):
                if y in self.inside:
                    if y == x:
                        out(f'{self.inside[y]}:')
                    else:
                        out(f'\t.set {self.inside[y]}, . + {y - x}')
                    placed.add(y)
        while a < m.end:
            while k < len(starts) and starts[k] < a:
                k += 1
            nxt = starts[k] if k < len(starts) else m.end
            if a < nxt:
                self.free(a, nxt, out, placed)
                a = nxt
                continue
            if a in c.ins:
                i = c.ins[a]
                if a in c.functions:
                    out('')
                    note = self.notes.get(a)
                    out(f'! {a:08X}' + (f': {note}' if note else ''))
                put_labels(a, 2)
                if a in local:
                    out(f'{local[a]}:')
                text = i.text
                if i.target is not None:
                    t = i.target
                    if i.kind in ('pcw', 'pcl'):
                        n = pool[t]
                    elif i.kind == 'mova':
                        n = '.Lt%08X' % t if t in c.tables else self.inside[t]
                    elif i.kind == 'bsr':
                        n = self.inside[t] if t in self.inside else local.get(t)
                    else:
                        n = local[t]
                    if n is None:
                        n = '. + %d' % (t - a)
                    text = text.replace('{}', n)
                out('\t' + text)
                a += 2
            elif a in c.pools:
                n = c.pools[a]
                put_labels(a, n)
                out(f'{pool[a]}:')
                if n == 2:
                    out('\t.short 0x%04x' % m.half(a))
                else:
                    for y in (a + 2,):
                        if y in pool:
                            out(f'\t.set {pool[y]}, . + 2')
                    v = m.long(a)
                    out('\t.long ' + (constant.get(a) or '0x%08x' % v))
                a += n
            else:
                t = c.tables[a]
                put_labels(a, 2 * len(t))
                out('.Lt%08X:' % a)
                for x in t:
                    out('\t.short %s - .Lt%08X' % (local[x], a))
                a += 2 * len(t)
        missing = set(self.inside) - placed
        if missing:
            raise SystemExit(f'{m.name}: labels with no place: ' + ' '.join('%08X' % x for x in sorted(missing)[:9]))
        head = [f'! {m.file}, loaded at 0x{m.base:08X}. Made by tools/gen_asm.py from your copy of the game:',
                '! change decomp/symbols.txt, not this file.', '']
        for n, a in sorted(self.outside.items(), key=lambda x: x[1]):
            head.append(f'\t.set {n}, 0x{a:08x}')
        return '\n'.join(head + ['', '\t.text', f'start_{m.name}:'] + body) + '\n'

    def free(self, a, end, out, placed):
        m = self.m
        cuts = sorted(x for x in self.inside if a < x < end) + [end]
        for cut in cuts:
            if a in self.inside:
                out(f'{self.inside[a]}:')
                placed.add(a)
            self.stretch(a, cut, out)
            a = cut

    def stretch(self, a, end, out):
        """Data with no label inside: texts, addresses, zeros, and else plain numbers"""
        m = self.m
        d = m.data
        while a < end:
            o = a - m.base
            left = end - a
            z = 0
            while z < left and d[o + z] == 0:
                z += 1
            if z >= 8 or z == left:
                out(f'\t.space {z}')
                a += z
                continue
            r = re.compile(rb'[\x20-\x7e]{6,}(?=\0)').match(d, o, o + min(left, 400) + 1)
            if r and a % 4 == 0 and sum(65 <= x <= 122 or x == 32 for x in r[0]) * 5 >= len(r[0]) * 4:
                n = len(r[0])
                if n <= left:
                    s = r[0].decode().replace('\\', '\\\\').replace('"', '\\"')
                    out(f'\t.ascii "{s}"')
                    a += n
                    continue
            if a & 1 or left == 1:
                out('\t.byte 0x%02x' % d[o])
                a += 1
                continue
            if a & 2 or left < 4:
                out('\t.short 0x%04x' % m.half(a))
                a += 2
                continue
            p = self.data_pointer(a)
            if p:
                out(f'\t.long {p}')
                a += 4
                continue
            row = []
            while len(row) < 4 and end - a >= 4 and not self.data_pointer(a) and any(d[a - m.base:a - m.base + 8]):
                row.append('0x%08x' % m.long(a))
                a += 4
                if d[a - m.base:a - m.base + 8] == bytes(8):
                    break
            if row:
                out('\t.long ' + ', '.join(row))
            else:
                out('\t.long 0x%08x' % m.long(a))
                a += 4


def programs():
    return {n: names_.Program(n) for n in modules.FILES}


def write_all(only=None):
    names, notes, hardware = names_.load()
    progs = programs()
    came = names_.spread(progs, names)
    for n in progs:
        for a, (q, b) in came[n].items():
            while (q, b) not in [(q, x) for x in notes[q]] and b in came[q]:
                q, b = came[q][b]
            if a in progs[n].map.functions:
                notes[n][a] = notes[q].get(b) or ''
    resident = {a: n for a, n in names['main'].items() if a < 0x06026000}
    for a in progs['main'].map.functions:
        if a < 0x06026000:
            resident.setdefault(a, 'sub_%08X' % a)
    done = {}
    os.makedirs(DECOMP, exist_ok=True)
    for n in only or progs:
        w = Writer(progs[n], names[n], notes[n], hardware, resident)
        path = os.path.join(DECOMP, n + '.s')
        with open(path, 'w', newline='\n') as f:
            f.write(w.write())
        done[n] = (progs[n], names[n])
    return done


def main():
    total = [0, 0]
    for n, (p, names) in write_all(sys.argv[1:]).items():
        f = p.map.functions
        named = sum(1 for a in f if a in names)
        total[0] += named
        total[1] += len(f)
        print(f'{n:8} {len(f):4} routines, {named:4} with a name')
    print(f'all      {total[1]:4} routines, {total[0]:4} with a name')


if __name__ == '__main__':
    main()
