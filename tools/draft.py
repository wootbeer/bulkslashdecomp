"""Drafts C for a routine, from its machine code: a start for the C in match/, to be named and corrected by hand.

    python tools/draft.py PROGRAM ROUTINE...

It knows only what this game's compiler (GCC 2.7 with -O) makes. Structs come from match/*.h, by the sizes and
the comments `/* objects[112] */` after them (see structs()).
"""
import functools
import glob
import math
import os
import re
import sys

import disc
import modules
import names as names_
import sh2

RAM = names_.RAM
CLOBBER = [0, 1, 2, 3, 4, 5, 6, 7, 'T', 'macl', 'mach']
SIZE = {'b': 1, 'w': 2, 'l': 4}
SHIFT = {'__ashiftrt_r4_%d' % n: n for n in range(33)}
DIVIDE = {'__sdivsi3': ('/', 1), '__udivsi3': ('/', 0)}


def C(v):
    return ('c', v)


def s32(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v >> 31 else v


def s16(v):
    return v - 65536 if v & 0x8000 else v


# ---- expressions ----

def add(a, b):
    if a[0] == 'c' and b[0] == 'c':
        return C(s32(a[1] + b[1]))
    if a[0] == 'c':
        a, b = b, a
    if b[0] == 'c':
        if b[1] == 0:
            return a
        if a[0] == '+' and a[2][0] == 'c':
            return add(a[1], C(a[2][1] + b[1]))
        if a[0] == 'sym':
            return ('+', a, b)
    ka, xa = scaled(a)
    kb, xb = scaled(b)
    if xa == xb and xa[0] != 'c':
        return mul(xa, ka + kb)
    return ('+', a, b)


def scaled(e):
    if e[0] == '*' and e[2][0] == 'c':
        return e[2][1], e[1]
    return 1, e


def mul(a, k):
    if a[0] == 'c':
        return C(s32(a[1] * k))
    if a[0] == '*' and a[2][0] == 'c':
        if SHIFTS and k in (2, 4, 8, 16) and a[2][1] & a[2][1] - 1 and a[2][1] > 5:
            return ('<<', a, C(k.bit_length() - 1))
        return mul(a[1], a[2][1] * k)
    if k == 1:
        return a
    if k == 256 and a[0] == '>>u' and a[2] in (C(1), C(2)) and scaled(a[1])[0] % 256 == 0:
        return mul(a[1], 256 >> a[2][1])
    return ('*', a, C(k))


def kids(e):
    """The expressions in an expression"""
    if e[0] == 'hold':
        return (e[1][2],) + e[1][3]
    return [x for x in e[1:] if isinstance(x, tuple)]


def pure(e):
    """No memory is read and nothing is called"""
    if e[0] in ('ld', 'call', 'callx'):
        return False
    return all(pure(x) for x in e[1:] if isinstance(x, tuple))


def parts(e, kind):
    if e[0] == 'hold':
        for x in (e[1][2],) + e[1][3]:
            yield from parts(x, kind)
        return
    if e[0] == kind:
        yield e
    for x in e[1:]:
        if isinstance(x, tuple):
            yield from parts(x, kind)


@functools.lru_cache(200000)
def vars_of(e):
    return tuple(parts(e, 'v'))


def ext(size, signed, e):
    if e[0] == 'c':
        v = e[1] & (0xFF if size == 1 else 0xFFFF)
        if signed and v >> (size * 8 - 1):
            v -= 1 << size * 8
        return C(v)
    if e[0] == 'ld' and e[1] == size:
        return ('ld', size, signed, e[3])
    if e[0] == 'ext' and e[1] == size and e[2] == signed:
        return e
    if e[0] == 'ld' and e[1] == 2 and size == 1 and not signed:
        return ('&', e, C(255))
    if e[0] == 'swapw' and size == 2:
        return ('>>', e[1], C(16)) if signed else ('>>u', e[1], C(16))
    return ('ext', size, signed, e)


def neg_cond(c):
    op = {'==': '!=', '!=': '==', '<': '>=', '>=': '<', '>': '<=', '<=': '>', '<u': '>=u', '>=u': '<u', '>u': '<=u', '<=u': '>u'}
    if c[0] in op:
        return (op[c[0]],) + c[1:]
    if c[0] == '!':
        return c[1]
    return ('!', c)


# ---- one instruction ----

MEM = re.compile(r'@\((\d+),r(\d+)\)|@\(r0,r(\d+)\)|@(-?)r(\d+)(\+?)|@\((\d+),gbr\)')


class Routine:
    def __init__(self, world, program, start):
        self.w, self.program, self.start = world, program, start
        self.prog = world.progs[program]
        self.m = self.prog.m
        self.ins = {a: self.prog.map.ins[a] for a in self.prog.body[start]}
        self.addresses = sorted(self.ins)
        self.blocks()

    def effects(self, a):
        """The instruction as a list of ('set', reg, e) ('store', size, address, e) ('call', target) ('push', e)"""
        i = self.ins[a]
        t = i.text
        op, _, rest = t.partition(' ')
        R = lambda n: ('r', n)
        n, m = i.n, i.m
        if i.kind == 'pcl':
            v = self.m.long(i.target)
            if self.w.name(self.program, v) and v != 0x06000000 or 0x06004000 <= v < RAM[1]:
                return [('set', n, ('+', ('sym', WITHIN[v][0]), C(WITHIN[v][1])) if v in WITHIN else ('sym', v))]
            return [('set', n, C(s32(v)))]
        if i.kind == 'pcw':
            v = s16(self.m.half(i.target))
            return [('set', n, C(v & 0xFFFF if -128 <= v < 0 else v))]
        if i.kind == 'mova':
            return [('set', 0, ('sym', i.target))]
        if op.startswith('mov.'):
            size = SIZE[op[4]]
            x, y = re.fullmatch(r'(.*?),((?:@\(.*\)|@?-?r?\w+\+?))', rest).groups() if not rest.startswith('@(') \
                else re.fullmatch(r'(@\([^)]*\)),(.*)', rest).groups()
            load = x[0] == '@'
            g = MEM.fullmatch(x if load else y)
            if g[2]:
                at, base = add(R(int(g[2])), C(int(g[1]))), None
            elif g[3]:
                at = ('+', R(int(g[3])), R(0))
            elif g[7]:
                at = ('+', ('gbr',), C(int(g[7])))
            else:
                at = R(int(g[5]))
            reg = int((y if load else x)[1:])
            if load:
                out = [('set', reg, ('ld', size, None, at))]
                if g[6]:
                    out.append(('set', int(g[5]), add(at, C(size))))
                return out
            if g[4]:
                if int(g[5]) == 15:
                    return [('push', R(reg))]
                return [('set', int(g[5]), add(at, C(-size))), ('store', size, at, R(reg))]
            return [('store', size, at, R(reg))]
        two = {'and': '&', 'or': '|', 'xor': '^'}
        if op == 'mov':
            return [('set', n, C(s32(i.word & 255) - (256 if i.word & 128 else 0)) if '#' in rest else R(m))]
        if op == 'add':
            return [('set', n, add(R(n), C((i.word & 255) - (256 if i.word & 128 else 0))) if '#' in rest else add(R(n), R(m)))]
        if op == 'sub':
            return [('set', n, ('-', R(n), R(m)))]
        if op in two:
            return [('set', 0, (two[op], R(0), C(i.word & 255))) if '#' in rest else ('set', n, (two[op], R(n), R(m)))]
        if op == 'neg':
            return [('set', n, ('neg', R(m)))]
        if op == 'not':
            return [('set', n, ('~', R(m)))]
        if op in ('shll', 'shal', 'shll2', 'shll8', 'shll16'):
            return [('set', n, ('<<', R(n), C(int(op[4:] or 1))))]
        if op in ('shlr', 'shlr2', 'shlr8', 'shlr16'):
            return [('set', n, ('>>u', R(n), C(int(op[4:] or 1))))]
        if op == 'shar':
            return [('set', n, ('>>', R(n), C(1)))]
        if op in ('extu.b', 'extu.w', 'exts.b', 'exts.w'):
            return [('set', n, ('ext', SIZE[op[5]], op[3] == 's', R(m)))]
        if op == 'swap.w':
            return [('set', n, ('swapw', R(m)))]
        if op == 'swap.b':
            return [('set', n, ('swapb', R(m)))]
        if op == 'mul.l':
            return [('set', 'macl', ('*', R(n), R(m)))]
        if op in ('muls.w', 'mulu.w'):
            s = op[3] == 's'
            return [('set', 'macl', ('*', ('ext', 2, s, R(n)), ('ext', 2, s, R(m))))]
        if op == 'subc' and n == m:
            return [('set', n, ('asm', 'subc', R(n)))]
        if op == 'lds' and rest.endswith(',macl'):
            return [('set', 'macl', R(n))]
        if op == 'sts' and rest.startswith('mac'):
            return [('set', n, R(rest[:4]))]
        if op == 'rotl':
            return [('set', 'T', ('>>u', R(n), C(31))), ('set', n, ('asm', 'rotl', R(n)))]
        if op == 'movt':
            return [('set', n, R('T'))]
        if op == 'tst':
            x = ('&', R(0), C(i.word & 255)) if '#' in rest else R(n) if n == m else ('&', R(n), R(m))
            return [('set', 'T', ('==', x, C(0)))]
        cmps = {'cmp/eq': '==', 'cmp/hs': '>=u', 'cmp/ge': '>=', 'cmp/hi': '>u', 'cmp/gt': '>'}
        if op in cmps:
            if '#' in rest:
                return [('set', 'T', ('==', R(0), C((i.word & 255) - (256 if i.word & 128 else 0))))]
            return [('set', 'T', (cmps[op], R(n), R(m)))]
        if op == 'cmp/pz':
            return [('set', 'T', ('>=', R(n), C(0)))]
        if op == 'cmp/pl':
            return [('set', 'T', ('>', R(n), C(0)))]
        if op == 'jsr':
            return [('call', R(n))]
        if op == 'bsr':
            return [('call', ('sym', i.target))]
        if op in ('nop', 'bra', 'bt', 'bf', 'bt.s', 'bf.s', 'rts', 'jmp', 'sts.l', 'lds.l'):
            return []
        if op in ('dmulu.l', 'dmuls.l'):
            return [('set', 'mach', ('mulh', op[4] == 's', R(n), R(m))), ('set', 'macl', ('*', R(n), R(m)))]
        # what a C compiler wouldn't write
        self.strange.append(f'{a:08X} {t}')
        out = [('set', n, ('asm', op, R(n)) + ((R(m),) if m is not None else ()))] if n is not None else []
        return out

    # ---- blocks ----

    def blocks(self):
        self.strange = []
        ins, table = self.ins, self.prog.map.tables
        leaders = {self.start}
        slots = set()
        for a in self.addresses:
            i = ins[a]
            if i.kind in sh2.DELAYED:
                slots.add(a + 2)
            if i.kind in ('bra', 'bt', 'bts'):
                leaders.add(i.target)
                leaders.add(a + (4 if i.kind != 'bt' else 2))
            elif i.kind in ('rts', 'jmp'):
                leaders.add(a + 4)
        tables = {t: v for t, v in table.items()}
        self.order, self.code, self.next = [], {}, {}
        for t, v in tables.items():
            if any(x in ins for x in v):
                leaders |= set(x for x in v if x in ins)
        lead = sorted(x for x in leaders if x in ins)
        for b in lead:
            code, a, nxt = [], b, None
            while True:
                if a not in ins:
                    nxt = ('ret',)
                    break
                i = ins[a]
                if i.kind in sh2.DELAYED:
                    slot = [a + 2] if a + 2 in ins else []
                    if i.kind in ('jsr', 'bsr'):
                        code += slot + [a]
                        a += 4
                    else:
                        code += slot
                        code.append(a)
                        if i.kind == 'bts':
                            nxt = ('if', i.word >> 8 & 0xF == 0xD, i.target, a + 4)
                        elif i.kind == 'bra':
                            nxt = ('go', i.target)
                        elif i.kind == 'jmp':
                            near = [y for y in tables if a < y < a + 12]
                            nxt = ('switch', tables[near[0]], near[0]) if near else ('ret',)
                        else:
                            nxt = ('ret',)
                        break
                elif i.kind == 'bt':
                    code.append(a)
                    nxt = ('if', i.word >> 8 & 0xF == 9, i.target, a + 2)
                    break
                else:
                    code.append(a)
                    a += 2
                if a in leaders:
                    nxt = ('go', a)
                    break
            self.order.append(b)
            self.code[b], self.next[b] = code, nxt

    def successors(self, b):
        n = self.next[b]
        out = [n[1]] if n[0] == 'go' else list(n[2:]) if n[0] == 'if' else list(dict.fromkeys(list(n[1]) + list(n[4:]))) if n[0] == 'switch' else []
        return [x for x in out if x in self.code]

    # ---- frame, calls ----

    def prepare(self):
        """self.ops[block] = [(op, address)], without the prologue and what it saves"""
        saved = []
        first = self.code[self.start]
        self.saves = 0
        self.frame = 0
        k = 0
        body = {}
        entry = {}
        for a in first:
            i = self.ins[a]
            t = i.text
            if t in ('mov.l r8,@-r15', 'mov.l r9,@-r15', 'mov.l r10,@-r15', 'mov.l r11,@-r15', 'mov.l r12,@-r15',
                     'mov.l r13,@-r15', 'mov.l r14,@-r15', 'sts.l pr,@-r15', 'sts.l macl,@-r15', 'sts.l mach,@-r15'):
                entry[a] = 1
                self.saves += 4
            elif i.kind in ('jsr', 'bsr'):
                break
        framed = any(self.ins[a].text == 'mov r15,r14' for a in self.addresses)
        self.framed = framed
        ops = {}
        for b in self.order:
            out, r0 = [], None
            for a in self.code[b]:
                i = self.ins[a]
                t = i.text
                was, r0 = r0, i.word & 255 if i.word >> 8 == 0xE0 and not i.word & 128 else \
                    r0 if i.kind not in ('jsr', 'bsr') and not t.endswith(',r0') else None
                if a in entry or t == 'mov r15,r14' or t == 'mov r14,r15' or t.startswith('lds.l @r15+') \
                        or re.fullmatch(r'mov\.l @r15\+,r(8|9|10|11|12|13|14)', t):
                    continue
                if b == self.start and re.fullmatch(r'add r\d+,r15', t):
                    for x in self.code[b]:
                        if x < a and self.ins[x].kind == 'pcw' and self.ins[x].n == i.m:
                            self.frame = -s16(self.m.half(self.ins[x].target))
                        elif x < a and self.ins[x].kind == 'pcl' and self.ins[x].n == i.m:
                            self.frame = -s32(self.m.long(self.ins[x].target))
                    drop = [k for k, (e, _) in enumerate(out) if e[0] == 'set' and e[1] == i.m]
                    if drop:
                        del out[drop[-1]]
                    continue
                if t.endswith(',r15') and t.startswith('add '):
                    if b == self.start and i.word & 128 and not self.frame:
                        self.frame = 256 - (i.word & 255)
                    continue
                if t == 'sub r1,r15' or t == 'sub r2,r15' or t == 'sub r3,r15' or t == 'sub r7,r15':
                    for x in self.code[b]:
                        if self.ins[x].kind == 'pcw' and self.ins[x].n == i.n or self.ins[x].kind == 'pcw' and self.ins[x].n == i.m:
                            self.frame = s16(self.m.half(self.ins[x].target))
                    continue
                if t.startswith('add ') and t.endswith(',r14') and self.next[b][0] == 'ret':
                    continue
                for e in self.effects(a):
                    if was is not None:
                        e = tuple(indexed(x, was) if isinstance(x, tuple) else x for x in e)
                    out.append((e, a))
            ops[b] = out
        self.ops = ops


def indexed(e, r0):
    """@(r0,rN) on the stack, with the constant in r0"""
    if e[0] == '+' and e[2] == ('r', 0) and e[1] in (('r', 14), ('r', 15)):
        return ('+', e[1], C(r0))
    return tuple(indexed(x, r0) if isinstance(x, tuple) else x for x in e)


def reads(e, out):
    if e[0] == 'r':
        out.append(e[1])
    else:
        for x in e[1:]:
            if isinstance(x, tuple):
                reads(x, out)
    return out


class World:
    def __init__(self):
        self.names, self.notes, self.hardware = names_.load()
        import pickle
        self.progs = {}
        for n in modules.FILES:
            path = os.path.join(disc.BUILD if hasattr(disc, 'BUILD') else os.path.join(disc.ROOT, 'build'), f'map_{n}.pickle')
            stamp = max(os.path.getmtime(os.path.join(disc.ROOT, x)) for x in
                        ('tools/codemap.py', 'tools/names.py', 'tools/sh2.py', 'decomp/entries.txt'))
            if os.path.exists(path) and os.path.getmtime(path) > stamp:
                with open(path, 'rb') as f:
                    self.progs[n] = pickle.load(f)
            else:
                self.progs[n] = names_.Program(n)
                with open(path, 'wb') as f:
                    pickle.dump(self.progs[n], f)
        names_.spread(self.progs, self.names)
        self.live_in = {}
        self.routines = {}
        self.structs()
        self.returns = {}

    def name(self, program, a):
        return self.names[program].get(a) or self.names['main'].get(a) or self.hardware.get(a)

    def label(self, program, a):
        n = self.name(program, a)
        if n:
            return n
        p = self.owner(program, a)
        if p and a in self.progs[p].map.functions:
            return 'sub_%08X' % a
        return 'data_%08X' % a

    def owner(self, program, a):
        for p in (program, 'main'):
            if self.progs[p].m.has(a):
                return p

    @staticmethod
    def header(program):
        return 'stage.h' if program.startswith('stage') else 'menu.h' if program in ('title', 'select', 'ranking', 'ending') else 'game.h'

    # ---- structs ----

    def structs(self):
        """self.struct[name] = (size, {offset: (field, type, count)}); self.objects = {name: (struct, count)}"""
        self.struct, self.objects = {}, {}
        self.types = {'s8': (1, 1), 'u8': (1, 0), 'char': (1, 1), 's16': (2, 1), 'u16': (2, 0), 'int': (4, 1), 's32': (4, 1),
                      'u32': (4, 0), 'FIXED': (4, 1), 'ANGLE': (2, 1)}
        for path in sorted(glob.glob(os.path.join(disc.ROOT, 'match', '*.h'))):
            with open(path) as f:
                text = f.read()
            for r in re.finditer(r'typedef struct(?: \w+)? \{(.*?)\n\} (\w+);[ \t]*(?:/\* (.*?) \*/)?', text, re.S):
                off, fields, align = 0, {}, 1
                body = re.sub(r'/\*.*?\*/', '', r[1], flags=re.S)
                for d in body.split(';'):
                    d = d.strip()
                    if not d:
                        continue
                    if '(*' in d:
                        d = re.sub(r'\(\*(\w+)\)\(.*\)', r'*\1', d)
                    g = re.match(r'((?:struct )?\w+)\s+(.*)', d, re.S)
                    t = g[1]
                    for x in g[2].split(','):
                        x = x.strip()
                        h = re.fullmatch(r'(\**)\s*(\w+)((?:\[\w+\])*)', x)
                        n = 1
                        for q in re.findall(r'\[(\w+)\]', h[3]):
                            n *= int(q, 0)
                        size = 4 if h[1] else self.types[t][0] if t in self.types else self.struct[t][0]
                        al = min(4, size) if h[1] or t in self.types else self.align[t]
                        align = max(align, al)
                        off = (off + al - 1) // al * al
                        fields[off] = (h[2], t + h[1], n if h[3] else 0, size)
                        off += size * n
                self.align = getattr(self, 'align', {})
                self.align[r[2]] = align
                self.struct[r[2]] = ((off + align - 1) // align * align, fields)
                for g in re.finditer(r'(\w+)(\[(\d*)\])?', r[3] or ''):
                    if g[2] or g[1] in ('player',):
                        self.objects[g[1]] = (r[2], int(g[3]) if g[3] else 1 if not g[2] else 9999)

    def place(self, program, a):
        """(name, struct, offset) if the address is in a known array or struct"""
        if not hasattr(self, 'ranges'):
            self.ranges = {}
        if program not in self.ranges:
            r = []
            for b, n in {**self.names['main'], **self.names[program]}.items():
                if n in self.objects:
                    s, c = self.objects[n]
                    r.append((b, b + self.struct[s][0] * c, n, s))
            self.ranges[program] = r
        for lo, hi, n, s in self.ranges[program]:
            if lo <= a < hi:
                return n, s, a - lo
        return None

    # ---- what a routine takes ----

    def routine(self, program, a):
        k = (program, a)
        if k not in self.routines:
            r = Routine(self, program, a)
            r.prepare()
            self.routines[k] = r
        return self.routines[k]

    def takes(self, program, a, deep=0):
        """How many of r4 to r7 it reads before they are set"""
        p = self.owner(program, a)
        if not p or a not in self.progs[p].map.functions:
            return None
        k = (p, a)
        n = self.names[p].get(a)
        if n in GIVES:
            return GIVES[n]
        if k in self.live_in:
            return self.live_in[k]
        self.live_in[k] = None
        r = self.routine(p, a)
        live = {b: set() for b in r.order}
        change = True
        while change:
            change = False
            for b in reversed(r.order):
                s = set()
                for x in r.successors(b):
                    s |= live[x]
                for op, at in reversed(r.ops[b]):
                    if op[0] == 'call':
                        n = 0
                        t = self.target(r, b, at, op)
                        if t is not None and deep < 12:
                            n = self.takes(p, t, deep + 1) or 0
                        s -= {0, 1, 2, 3, 4, 5, 6, 7}
                        s |= {4 + x for x in range(n)}
                        s |= set(reads(op[1], []))
                    elif op[0] == 'set':
                        s.discard(op[1])
                        s |= set(reads(op[2], []))
                    elif op[0] == 'store':
                        s |= set(reads(op[2], []) + reads(op[3], []))
                    elif op[0] == 'push':
                        s |= set(reads(op[1], []))
                if s != live[b]:
                    live[b] = s
                    change = True
        n = 0
        for x in (4, 5, 6, 7):
            if x in live[r.start]:
                n = x - 3
        self.live_in[k] = n
        r.live0 = live[r.start]
        return n

    def target(self, r, b, at, op):
        """The address a call goes to, if a constant that one instruction puts in the register"""
        if op[1][0] == 'sym':
            return op[1][1]
        reg = op[1][1]
        found = None
        for x, y in reversed([o for o in r.ops[b] if o[1] != at or o[0] == op][:self.index(r.ops[b], op, at)]):
            if x[0] == 'set' and x[1] == reg:
                return x[2][1] if x[2][0] == 'sym' else None
        if reg >= 8:
            v = {x[2] for q in r.order for x, _ in r.ops[q] if x[0] == 'set' and x[1] == reg}
            if len(v) == 1 and next(iter(v))[0] == 'sym':
                return next(iter(v))[1]
            # the nearest before, in the order of the code
            before = [x[2] for q in r.order for x, y in r.ops[q] if x[0] == 'set' and x[1] == reg and y < at]
            if before and before[-1][0] == 'sym':
                return before[-1][1]
        return None

    @staticmethod
    def index(ops, op, at):
        for k, (x, y) in enumerate(ops):
            if y == at and x == op:
                return k
        return 0


# ---- from registers to variables ----

def subst(e, f):
    """Every ('v', use) replaced by f(use)"""
    if e[0] == 'v':
        return f(e)
    if e[0] == 'hold':
        return e
    return simplify((e[0],) + tuple(subst(x, f) if isinstance(x, tuple) else x for x in e[1:]))


LITERALS = {}
# the last elements of the lists for what hits what
WITHIN = {a + n: (a, n) for a, n in ((0x0605F7A0, 64), (0x060681D0, 64), (0x0605F700, 112), (0x06067D00, 112), (0x06068220, 112), (0x0605DF00, 48))}
SHIFTS = set()
# arguments that are given but not read, or not where it can be seen
GIVES = {'slDispSprite': 3, 'slPageNbg1': 3, 'slPageNbg2': 3, 'slPageNbg3': 3, 'slPageRbg0': 3, 'slRequestCommand': 2, 'voice_task': 1}


def by_constant(q, sign):
    """x / N, from the high half of x * M"""
    s = 0
    if q[0] == '>>' and q[2][0] == 'c':
        q, s = q[1], q[2][1]
    more = None
    if q[0] == '+':
        for a, b in (q[1:], q[:0:-1]):
            if a[0] == 'mulh':
                q, more = a, b
    if q[0] != 'mulh' or not q[1]:
        return None
    for x, y in (q[2:], q[:1:-1]):
        if y[0] == 'c' and (x == sign or sign is None) and (more is None or more == x):
            m = y[1] if more is None else y[1] & 0xFFFFFFFF
            if m > 0:
                return ('/', x, C(round((1 << 32 + s) / m)))
    return None


def simplify(e):
    k = e[0]
    if k == 'asm' and e[1] == 'subc' and len(e) == 3:
        z, x = scaled(e[2])
        if z % 2 == 0:
            return ('>>', mul(x, z // 2), C(31))
    if k == '-' and e[2][0] == '>>' and e[2][2] == C(31):
        q = by_constant(e[1], e[2][1])
        if q:
            return q
    if k == '>>' and e[2] == C(1) and e[1][0] == '+':
        for x, y in (e[1][1:], e[1][:0:-1]):
            if y == ('>>u', x, C(31)):
                return ('/', x, C(2))
    if k == 'ld' and e[1] == 4 and e[3][0] == 'sym' and e[3][1] in LITERALS:
        return C(LITERALS[e[3][1]])
    if k == '>>u' and e[1][0] == '/u' and e[2][0] == 'c' and e[2][1] < 5:
        return ('/u', e[1][1], C(e[1][2][1] << e[2][1]))
    if k == 'half':
        z, x = scaled(e[1])
        return mul(x, z // 2) if z % 2 == 0 else C(e[1][1] // 2) if e[1][0] == 'c' else e
    if k == '+':
        return add(e[1], e[2])
    if k == '*':
        if e[2][0] == 'c':
            return mul(e[1], e[2][1])
        if e[1][0] == 'c':
            return mul(e[2], e[1][1])
        return e
    if k == '<<' and e[2][0] == 'c' and not (SHIFTS and e[1][0] == '*'):
        return mul(e[1], 1 << e[2][1]) if e[2][1] < 31 else e
    if k == '-' and not (any(True for _ in parts(e[1], 'mulh')) and e[2][0] in ('v', 'r', '>>', 'asm') or e[2][0] == '*' and e[2][1][0] in ('/', '/u')):
        if e[2][0] == 'c':
            return add(e[1], C(-e[2][1]))
        if e[1] == e[2]:
            return C(0)
        ka, xa = scaled(e[1])
        kb, xb = scaled(e[2])
        if xa == xb and pure(xa) and ka > kb:
            return mul(xa, ka - kb)
        if e[1] == C(0):
            return ('neg', e[2])
        return e
    if k == '>>u' and e[2] == C(8) and e[1][0] == '*' and e[1][2] in (C(2), C(4)) and e[1][1][0] == '>>u' \
            and e[1][1][2] in (C(8), C(16)):
        return ('>>u', e[1][1][1], C(e[1][1][2][1] + 8 - (1 if e[1][2] == C(2) else 2)))
    if k in ('>>u', '>>') and e[2][0] == 'c' and e[1][0] != 'mulh':
        if e[1][0] == k and e[1][2][0] == 'c':
            return simplify((k, e[1][1], C(e[1][2][1] + e[2][1])))
        if k == '>>u' and e[2][1] == 31 and e[1][0] == 'v':
            return ('<', e[1], C(0))
        return e
    if k == 'ext':
        return ext(e[1], e[2], e[3])
    if k == 'swapw' and e[1][0] == 'c':
        v = e[1][1] & 0xFFFFFFFF
        return C(s32(v << 16 | v >> 16))
    if k == '&':
        if e[1][0] == 'c' and e[2][0] == 'c':
            return C(e[1][1] & e[2][1])
        if e[1][0] == 'c':
            return simplify(('&', e[2], e[1]))
        if e[2] == C(255) and e[1][0] == 'ld' and e[1][1] == 1:
            return ext(1, False, e[1])
        return e
    if k in ('|', '^') and e[1][0] == 'c':
        return (k, e[2], e[1])
    if k in ('>>u', '>>') and e[1][0] == 'mulh' and e[1][1] == (k == '>>') and e[2][0] == 'c' and k == '>>u':
        for x, y in (e[1][2:], e[1][:1:-1]):
            if y[0] == 'c':
                d = round((1 << 32 + e[2][1]) / (y[1] & 0xFFFFFFFF))
                return ('/u', x, C(d))
    if k == '-' and e[1][0] == '>>' and e[1][1][0] == 'mulh' and e[2][0] == '>>' and e[2][2] == C(31):
        for x, y in (e[1][1][2:], e[1][1][:1:-1]):
            if y[0] == 'c' and x == e[2][1]:
                return ('/', x, C(round((1 << 32 + e[1][2][1]) / y[1])))
    if k == '-' and e[2][0] == '*' and e[2][1][0] in ('/', '/u') and e[2][1][2] == e[2][2] and e[2][1][1] == e[1]:
        return ('%' + e[2][1][0][1:], e[1], e[2][2])
    if k in ('neg', '~') and e[1][0] == 'c':
        return C(-e[1][1] if k == 'neg' else ~e[1][1])
    if k == '==' and e[1][0] in NEG and e[2] == C(0):
        return neg_cond(e[1])
    if k == '==' and e[1][0] == 'ext' and e[2] == C(0) and e[1][3][0] == 'ld' and e[1][3][1] == e[1][1]:
        return e
    return e


NEG = {'==', '!=', '<', '>=', '>', '<=', '<u', '>=u', '>u', '<=u'}


class Def:
    __slots__ = ('id', 'reg', 'e', 'block', 'web', 'reach')


class Drafter:
    def __init__(self, world, program, start, options=()):
        self.w, self.program, self.start = world, program, start
        self.sizes = {z for z, _ in world.struct.values() if z > 12}
        self.options = set(options)
        self.r = world.routine(program, start)
        LITERALS.clear()
        SHIFTS.clear()
        if 'shifts' in self.options:
            SHIFTS.add(1)
        g = self.r
        for a in g.addresses:
            i = g.ins[a]
            if i.kind == 'pcl':
                v = g.m.long(i.target)
                if start - 0x1000 < v < g.addresses[-1] + 0x1000 and v % 4 == 0 and not world.name(program, v) and v not in g.ins:
                    LITERALS[v] = s32(g.m.long(v))
        self.n = world.takes(program, start) or 0
        self.graph()
        self.link()
        self.fold()

    # the ops of each block, with calls that know their arguments, and delay slots where they belong

    def graph(self):
        r = self.r
        self.order = list(r.order)
        self.ops, self.next = {}, dict(r.next)
        frame, saves = r.frame, r.saves
        r.ops = self.direct(r)
        taken = False
        for b in r.order:
            for op, a in r.ops[b]:
                for e in op[1:]:
                    if isinstance(e, tuple):
                        s = self.stack(e if op[0] != 'store' or e is not op[2] else C(0))
                        taken = taken or s
        fp = 14 if r.framed else 15
        whole = False
        if not taken and frame >= 8:
            # a struct put together in the frame and given in registers: parts of 2 bytes, read by 4
            short, long = set(), set()
            for b in r.order:
                for op, a in r.ops[b]:
                    if op[0] == 'store' and op[1] < 4 and (op[2] == ('r', fp) or op[2][0] == '+' and op[2][1] == ('r', fp) and op[2][2][0] == 'c'):
                        short.add(0 if op[2] == ('r', fp) else op[2][2][1] & ~3)
                    for e in op[1:]:
                        if isinstance(e, tuple):
                            for x in parts(e, 'ld'):
                                if x[1] == 4 and (x[3] == ('r', fp) or x[3][0] == '+' and x[3][1] == ('r', fp) and x[3][2][0] == 'c'):
                                    long.add(0 if x[3] == ('r', fp) else x[3][2][1])
            taken = whole = bool({x for x in short if x < frame} & long)
        # filled and never read: not the compiler's own places
        dead, read = set(), set()
        for b in r.order:
            for op, a in r.ops[b]:
                if op[0] == 'store' and (op[2] == ('r', fp) or op[2][0] == '+' and op[2][1] == ('r', fp) and op[2][2][0] == 'c'):
                    dead.add(0 if op[2] == ('r', fp) else op[2][2][1])
                for e in op[1:]:
                    if isinstance(e, tuple):
                        for x in parts(e, 'ld'):
                            if x[3] == ('r', fp) or x[3][0] == '+' and x[3][1] == ('r', fp) and x[3][2][0] == 'c':
                                read.add(0 if x[3] == ('r', fp) else x[3][2][1])
        dead = {o for o in dead if o < frame and o & ~3 not in {x & ~3 for x in read}} if 'dead' not in self.options else set()
        taken = taken or bool(dead)
        self.taken, given = taken, 0
        if taken:
            # a struct given in registers is put at the start: the rest are the compiler's own places, if no address of them is taken
            for op, a in r.ops[self.start][:8]:
                if op[0] == 'store' and op[1] == 4 and op[3] == ('r', 4 + given) and op[2] == (('r', fp) if not given else ('+', ('r', fp), C(4 * given))):
                    given += 1
            for b in r.order:
                for op, a in r.ops[b]:
                    for e in op[1:]:
                        if isinstance(e, tuple):
                            for x in parts(e, '+'):
                                if x[1] == ('r', fp) and x[2][0] == 'c' and x[2][1] >= 4 * given and not (
                                        op[0] == 'store' and x is op[2]) and not any(y[3] is x for y in parts(e, 'ld')):
                                    given = 0
            if given < 2:
                given = 0

        # what the compiler had no register for: 4 bytes each, after all that has an address
        spill = frame
        if taken:
            single, other = set(), {0}
            for b in r.order:
                for op, a in r.ops[b]:
                    todo = [op[2:] if op[0] == 'store' else op[1:]]
                    where = [(op[1], op[2])] if op[0] == 'store' else []
                    while todo:
                        for e in todo.pop():
                            if not isinstance(e, tuple) or not e:
                                continue
                            if op[0] == 'store' and e is op[2] and (e == ('r', fp) or e[0] == '+' and e[1] == ('r', fp) and e[2][0] == 'c'):
                                continue
                            if e[0] == 'ld' and (e[3] == ('r', fp) or e[3][0] == '+' and e[3][1] == ('r', fp) and e[3][2][0] == 'c'):
                                where.append((e[1], e[3]))
                                continue
                            if e == ('r', fp):
                                other.add(0)
                            elif e[0] == '+' and e[1] == ('r', fp) and e[2][0] == 'c':
                                other.add(e[2][1])
                            else:
                                todo.append(e[1:])
                    for z, e in where:
                        o = 0 if e == ('r', fp) else e[2][1] if e[0] == '+' and e[1] == ('r', fp) and e[2][0] == 'c' else None
                        if o is not None:
                            if z == 4 or o % 4 == 4 - z:
                                single.add(o & ~3)
                            else:
                                other.add(o)
            # a struct whose address is taken has more parts than the first
            floor = max(x for x in other if x < frame)
            floor = floor + 8 if floor + 12 in range(4, frame + 1) and 'spills2' not in self.options else floor
            floor = max({floor} | dead)
            while spill - 4 in single and spill - 4 > floor:
                spill -= 4
            # where the address of a local waits is no local
            kept, local = [], lambda e: e == ('r', fp) or e[0] == '+' and e[1] == ('r', fp) and e[2][0] == 'c'
            for b in r.order:
                held = {}
                for op, a in r.ops[b]:
                    if op[0] == 'set':
                        held[op[1]] = local(op[2]) or op[2][0] == '+' and op[2][2][0] == 'c' and op[2][1][0] == 'r' and held.get(op[2][1][1])
                    elif op[0] == 'store' and op[1] == 4 and op[2] != ('r', fp) and local(op[2]) and (local(op[3]) or op[3][0] == 'r' and held.get(op[3][1])):
                        kept.append(op[2][2][1])
            for o in sorted(kept):
                if o < spill and all(x in single for x in range(o, frame, 4)) and not any(o <= x < frame for x in dead) and not any(o < x < frame for x in other):
                    spill = o
                    break
            if 'spills' in self.options or whole:
                spill = frame
        self.spill = spill

        def slot(e):
            """The offset in the frame of an address"""
            if e == ('r', fp):
                return 0
            if e[0] == '+' and e[1] == ('r', fp) and e[2][0] == 'c':
                return e[2][1]

        def loads(e):
            if e[0] == 'ld':
                o = slot(e[3])
                if o is not None:
                    if o >= frame + saves:
                        k = (o - frame - saves) // 4
                        self.n = max(self.n, 5 + k)
                        v = ('r', 'a%d' % (4 + k))
                    elif not taken or given and o >= 4 * given or o >= spill:
                        v = ('r', 's%d' % (o & ~3))
                    else:
                        return ('ld', e[1], e[2], ('+', ('frame',), C(o)))
                    return v if e[1] == 4 else ('ext', e[1], True, v) if o % 4 == 4 - e[1] else ('ld', e[1], e[2], ('odd', v))
            if e == ('r', fp):
                return ('frame',)
            return (e[0],) + tuple(loads(x) if isinstance(x, tuple) else x for x in e[1:])
        for b in r.order:
            out, pushed = [], []
            for op, a in r.ops[b]:
                if op[0] == 'call':
                    t = r.w.target(r, b, a, op)
                    name = r.w.name(self.program, t) if t is not None else None
                    if name in SHIFT:
                        out.append((('set', 4, ('>>', ('r', 4), C(SHIFT[name]))), a))
                        continue
                    if name in DIVIDE:
                        o, s = DIVIDE[name]
                        out.append((('set', 0, (o if s else o + 'u', ('r', 4), ('r', 5))), a))
                        continue
                    n = r.w.takes(self.program, t) if t is not None else None
                    if n is None:
                        n = 0
                        for x, _ in reversed(out):
                            if x[0] == 'call':
                                break
                            if x[0] == 'set' and x[1] in (4, 5, 6, 7):
                                n = max(n, x[1] - 3)
                    if pushed:
                        n = 4
                    tgt = ('sym', t) if t is not None else loads(op[1])
                    how = op[1][1] if op[1][0] == 'r' else None
                    out.append((('call', tgt, tuple(('r', 4 + k) for k in range(n)) + tuple(reversed(pushed)), how), a))
                    pushed = []
                elif op[0] == 'push':
                    # its value now, in a variable of its own
                    v = 'p%X' % a
                    out.append((('set', v, loads(op[1])), a))
                    pushed.append(('r', v))
                elif op[0] == 'store':
                    o = slot(op[2])
                    if o is not None and (not taken or given and o >= 4 * given or o >= spill) and o < frame:
                        out.append((('set', 's%d' % (o & ~3), loads(op[3])), a))
                    elif o is not None and o >= frame + saves and (op[1] == 4 or o % 4 == 4 - op[1]):
                        k = (o - frame - saves) // 4
                        self.n = max(self.n, 5 + k)
                        out.append((('set', 'a%d' % (4 + k), loads(op[3])), a))
                    else:
                        out.append((('store', op[1], loads(op[2]), loads(op[3])), a))
                else:
                    out.append((('set', op[1], loads(op[2])), a))
            self.ops[b] = out
        self.loaded = {}
        for b in r.order:
            at = {}
            for op, a in r.ops[b]:
                if op[0] == 'store':
                    x = [at[q] for q in reads(op[2], []) if q in at]
                    if x:
                        self.loaded[a] = max(x)
                elif op[0] == 'set':
                    at.pop(op[1], None)
                    if op[2][0] == 'sym' or op[2][0] == '+' and op[2][2][0] == 'c' and op[2][1][0] == 'r' or op[2][0] == 'c':
                        at[op[1]] = a
        self.sums = set()
        if 'raw' not in self.options:
            for b in r.order:
                self.ops[b] = self.in_order(self.ops[b])
        for b in r.order:
            n = self.next[b]
            if n[0] == 'switch':
                ops = self.ops[b]
                k = next((k for k, (o, _) in enumerate(ops) if o[0] == 'set' and o[2] == ('sym', n[2])), None)
                j = next((j for j, (o, _) in enumerate(ops) if k is not None and j > k and o[0] == 'set' and o[2][0] == 'ld' and o[2][3][0] == '+'
                          and ('r', ops[k][0][1]) in o[2][3]), None)
                if j is None:
                    continue
                x = [y for y in ops[j][0][2][3][1:] if y != ('r', ops[k][0][1])][0]
                self.next[b] = n + (('half', x),)
                self.ops[b] = [o for i, o in enumerate(ops) if i not in (k, j) and i < j]
        self.twice()
        if 'hoist' not in self.options:
            self.hoist()
        if 'untail' in self.options or 'tail' not in self.options:
            self.untail('untail' not in self.options)
        self.returns()
        self.slots()
        if self.value and 'returns' in self.options:
            for b in [b for b in self.order if self.next[b][0] == 'ret' and not self.ops[b]]:
                for p in self.order:
                    if self.next[p] == ('go', b):
                        self.next[p] = ('ret',)
            self.order = [b for b in self.order if b == self.start or any(b in self.succ(p) for p in self.order)]

    def direct(self, r):
        """r1 = frame + 8; ... *r1 is *(frame + 8)"""
        fp = 14 if r.framed else 15
        if getattr(r, 'direct', False):
            return r.ops
        r.direct = True
        r.parts = set()             # places whose address is put in a register to get at what comes after them
        new, frame = {}, r.frame
        for b in r.order:
            held, out, const = {}, [], {}

            def place(e):
                if e[0] == '+' and e[1] in const and e[2] == ('r', fp):
                    return ('+', e[2], C(const[e[1]]))
                if e[0] == '+' and e[2] in const and (e[1] == ('r', fp) or e[1][0] == 'r' and e[1][1] in held):
                    return ('+', e[1], C(const[e[2]])) if e[1] == ('r', fp) else add(held[e[1][1]], C(const[e[2]]))
                if e[0] == 'r' and e[1] in held:
                    return held[e[1]]
                if e[0] == '+' and e[1][0] == 'r' and e[1][1] in held and e[2][0] == 'c':
                    return add(held[e[1][1]], e[2])
                return e

            def loads(e):
                if e[0] == 'ld':
                    return ('ld', e[1], e[2], place(e[3]))
                return (e[0],) + tuple(loads(x) if isinstance(x, tuple) else x for x in e[1:])
            for op, a in r.ops[b]:
                if op[0] == 'store':
                    if op[1] == 4 and op[2][0] == '+' and op[2][1][0] == 'r' and op[2][1][1] in held and op[2][2][0] == 'c' and op[2][2][1] > 0:
                        x = held[op[2][1][1]]
                        o = 0 if x == ('r', fp) else x[2][1]
                        if o + op[2][2][1] <= 60:
                            r.parts.add(o)
                    out.append((('store', op[1], place(op[2]), loads(op[3])), a))
                    continue
                if op[0] == 'set':
                    e = loads(op[2])
                    x = place(e)
                    if x == ('r', fp) or x[0] == '+' and x[1] == ('r', fp) and x[2][0] == 'c':
                        held[op[1]] = x
                        const.pop(('r', op[1]), None)
                        out.append((('set', op[1], x), a))
                        continue
                    held.pop(op[1], None)
                    const.pop(('r', op[1]), None)
                    if e[0] == 'c' and frame > 60:
                        const['r', op[1]] = e[1]
                    out.append((('set', op[1], e), a))
                    continue
                if op[0] == 'call':
                    for q in CLOBBER:
                        held.pop(q, None)
                        const.pop(('r', q), None)
                out.append((op, a))
            new[b] = out

        def read_later(b, k, reg):
            seen, todo = set(), [(b, k + 1)]
            while todo:
                x, at = todo.pop()
                for op, a in new[x][at:]:
                    if op[0] == 'call':
                        n = reg in (4, 5, 6, 7) or op[1] == ('r', reg)
                        if n:
                            return True
                        if reg in CLOBBER:
                            break
                    else:
                        if reg in [q for e in op[2:] if isinstance(e, tuple) for q in reads(e, [])]:
                            return True
                        if op[0] == 'set' and op[1] == reg:
                            break
                        if op[0] == 'push' and reg in reads(op[1], []):
                            return True
                else:
                    if self.next[x][0] == 'ret' and reg == 0:
                        return True
                    for y in r.successors(x):
                        if y not in seen:
                            seen.add(y)
                            todo.append((y, 0))
            return False
        for b in r.order:
            new[b] = [(op, a) for k, (op, a) in enumerate(new[b]) if not (
                op[0] == 'set' and (op[2] == ('r', fp) or op[2][0] == '+' and op[2][1] == ('r', fp) and op[2][2][0] == 'c')
                and op[1] != fp and not read_later(b, k, op[1]))]
        return new

    FLIP = {'==': '==', '!=': '!=', '>': '<', '>=': '<=', '>u': '<u', '>=u': '<=u'}

    def in_order(self, ops):
        """a + b and a > b with the side first that was computed first"""
        at, out, const = {}, [], set()
        for k, (op, a) in enumerate(ops):
            if op[0] == 'set' and op[2][0] in ('+', '&', '|', '^', '*', *self.FLIP):
                x, y = op[2][1:]
                rx, ry = [z[3] if z[0] == 'ext' else z for z in (x, y)]
                if rx[0] == ry[0] == 'r' and rx[1] in at and ry[1] in at and at[ry[1]] < at[rx[1]]:
                    if op[2][0] in ('+', '|', '^', '&') and op[1] == rx[1] and x[0] == y[0] == 'r' and rx[1] not in const and ry[1] not in const:
                        self.sums.add(a)
                    op = ('set', op[1], (self.FLIP.get(op[2][0], op[2][0]), y, x))
            if op[0] == 'set':
                (const.add if op[2][0] in ('c', 'sym') else const.discard)(op[1])
                # a step or a copy of itself doesn't count
                if op[2][0] == 'r' and isinstance(op[2][1], int):
                    at.pop(op[1], None)
                elif not (op[2][0] in ('+', 'ext', '<<', '>>', '>>u') and op[1] in reads(op[2], [])):
                    at[op[1]] = k
            elif op[0] == 'call':
                at = {q: v for q, v in at.items() if q not in CLOBBER}
                at[0] = k
            out.append((op, a))
        return out

    def hoist(self):
        """What every way into a block does last is the block's own first: a branch had it in its slot"""
        self.value = getattr(self, 'value', False)
        for _ in range(3):
            moved = False
            for b in list(self.order):
                preds = [p for p in self.order if b in self.succ(p)]
                if len(preds) < 2 or b not in [y for p in preds if p >= b for y in self.succ(p)] or any(not self.ops[p] or self.next[p][0] == 'switch' for p in preds):
                    continue
                last = {repr(self.ops[p][-1][0]) for p in preds}
                op = self.ops[preds[0]][-1][0]
                if len(last) != 1 or op[0] != 'set' or not isinstance(op[1], int) or op[2][0] not in ('r', 'ld', '+', '*'):
                    continue
                live = self.live()
                if any(op[1] in live[y] for p in preds for y in self.succ(p) if y != b):
                    continue
                at = min(self.ops[p][-1][1] for p in preds)
                for p in preds:
                    self.ops[p] = self.ops[p][:-1]
                self.ops[b] = [(op, at)] + self.ops[b]
                moved = True
            if not moved:
                break

    def twice(self):
        """if (c) r = f; else r = g; (*r)() is two calls"""
        for b in list(self.order):
            ops = self.ops[b]
            k = next((k for k, (op, _) in enumerate(ops) if op[0] == 'call'), None)
            if k is None or ops[k][0][1][0] != 'r' or any(o[0] == 'set' and o[1] == ops[k][0][1][1] for o, _ in ops[:k]):
                continue
            reg = ops[k][0][1][1]
            preds = [p for p in self.order if b in self.succ(p)]
            if reg in (8, 9, 10, 11, 12, 13) or len(preds) < 2:
                continue
            last = [next((o[2] for o, _ in reversed(self.ops[p]) if o[0] == 'set' and o[1] == reg), None) for p in preds]
            if not all(x and x[0] == 'sym' for x in last):
                continue
            rest = b + 0.25
            most = max((self.w.takes(self.program, x[1]) or 0 for x in last), default=0) if 'own' not in self.options else 0
            self.ops[rest], self.next[rest] = ops[k + 1:], self.next[b]
            self.order.append(rest)
            for j, (p, x) in enumerate(zip(preds, last)):
                new = p + 0.125
                call = ops[k][0]
                n = self.w.takes(self.program, x[1])
                if n is not None:
                    n = max(n, most)
                    call = (call[0], x, tuple(('r', 4 + q) for q in range(n)) + call[2][4:], call[3])
                self.ops[new] = ops[:k] + [(call, ops[k][1])]
                self.next[new] = ('go', rest)
                m = self.next[p]
                self.next[p] = tuple(new if y == b and i else y for i, y in enumerate(m)) if m[0] != 'switch' else m
                self.order.append(new)
            self.order.remove(b)
            self.order.sort()

    def untail(self, sure=False):
        """if (c) r1 = x; else r1 = y; and then what is done with r1: done in both"""
        for b in list(self.order):
            preds = [p for p in self.order if b in self.succ(p)]
            if len(preds) != 2 or any(p >= b for p in preds):
                continue
            for p in preds:
                if self.next[p][0] == 'switch':
                    break
            else:
                ops, unset, last = self.ops[b], set(), None
                gone = set()
                for k, (op, _) in enumerate(ops[:10]):
                    rs = {q for e in op[1:] if isinstance(e, tuple) and e and isinstance(e[0], str) for q in reads(e, [])} | ({q for x in op[2] for q in reads(x, [])} if op[0] == 'call' else set())
                    if any(q in (0, 1, 2, 3, 7) and q not in gone for q in rs):
                        last = k
                        unset |= {q for q in rs if q in (0, 1, 2, 3, 7) and q not in gone}
                    if op[0] == 'set':
                        gone.add(op[1])
                    if op[0] == 'call':
                        gone |= {0, 1, 2, 3, 7}
                if last is None or not all(any(o[0] == 'set' and o[1] in unset for o, _ in self.ops[p][-4:]) for p in preds):
                    continue
                if sure:        # both load the same address for it
                    def sets(p, q):
                        return next((o[2] for o, _ in reversed(self.ops[p][-4:]) if o[0] == 'set' and o[1] == q), None)
                    if not any(sets(preds[0], q) == sets(preds[1], q) != None and sets(preds[0], q)[0] == 'sym' for q in unset):
                        continue
                # up to where nothing of it is left
                mine = {o[1] for o, _ in ops[:last + 1] if o[0] == 'set'}
                while last + 1 < len(ops) and mine & {q for e in ops[last + 1][0][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) for q in reads(e, [])}:
                    last += 1
                    mine |= {ops[last][0][1]} if ops[last][0][0] == 'set' else set()
                whole = last + 1 == len(ops)
                rest = b + 0.25
                if not whole:
                    self.ops[rest], self.next[rest] = ops[last + 1:], self.next[b]
                    self.order.append(rest)
                for p in preds:
                    new = p + 0.125
                    self.ops[new] = ops[:last + 1]
                    self.next[new] = self.next[b] if whole else ('go', rest)
                    self.next[p] = tuple(new if y == b and i else y for i, y in enumerate(self.next[p]))
                    self.order.append(new)
                self.order.remove(b)
                self.order.sort()

    def stack(self, e):
        fp = 14 if self.r.framed else 15
        if e[0] == 'ld':
            x = e[3]
            if x == ('r', fp) or x[0] == '+' and x[1] == ('r', fp) and x[2][0] == 'c':
                return False
        if e == ('r', fp):
            return True
        return any(self.stack(x) for x in e[1:] if isinstance(x, tuple))

    def succ(self, b):
        n = self.next[b]
        out = [n[1]] if n[0] == 'go' else list(n[2:4]) if n[0] == 'if' else list(dict.fromkeys(list(n[1]) + list(n[4:]))) if n[0] == 'switch' else []
        return [x for x in out if x in self.ops]

    def live(self):
        live = {b: set() for b in self.order}
        change = True
        while change:
            change = False
            for b in reversed(self.order):
                s = set()
                for x in self.succ(b):
                    s |= live[x]
                n = self.next[b]
                if n[0] == 'if':
                    s |= set(reads(n[4] if len(n) > 4 else ('r', 'T'), []))
                if n[0] == 'ret' and self.value:
                    s.add(0)
                if n[0] == 'switch' and len(n) > 3:
                    s |= set(reads(n[3], []))
                for op, _ in reversed(self.ops[b]):
                    s = self.before(op, s)
                if s != live[b]:
                    live[b] = s
                    change = True
        return live

    @staticmethod
    def before(op, s):
        s = set(s)
        if op[0] == 'call':
            s -= set(CLOBBER)
            for x in op[2]:
                s |= set(reads(x, []))
            s |= set(reads(op[1], []))
        elif op[0] == 'set':
            s.discard(op[1])
            s |= set(reads(op[2], []))
        else:
            s |= set(reads(op[2], []) + reads(op[3], []))
        return s

    def returns(self):
        """Does it return something: is r0 set for nothing else?"""
        known = self.w.returns.get((self.w.owner(self.program, self.start), self.start))
        self.value = False
        if known is False:
            return
        rets = [b for b in self.order if self.next[b][0] == 'ret']
        # what reaches the end in r0
        for b in self.order:
            ops = self.ops[b]
            for k, (op, a) in enumerate(ops):
                if op[0] == 'set' and op[1] == 0:
                    seen, todo, used, end = set(), [(b, k + 1)], False, False
                    while todo and not used:
                        x, at = todo.pop()
                        over = False
                        for o, _ in self.ops[x][at:]:
                            if o[0] == 'set':
                                if 0 in reads(o[2], []):
                                    used = True
                                if o[1] == 0:
                                    over = True
                            elif o[0] == 'call':
                                if 0 in reads(o[1], []):
                                    used = True
                                over = True
                            elif 0 in reads(o[2], []) + reads(o[3], []):
                                used = True
                            if over or used:
                                break
                        if over or used:
                            continue
                        if self.next[x][0] == 'ret':
                            end = True
                        if self.next[x][0] == 'switch':
                            used = True
                        for y in self.succ(x):
                            if y not in seen:
                                seen.add(y)
                                todo.append((y, 0))
                    if end and not used:
                        self.value = True
        if known:
            self.value = True

    def slots(self):
        """What a delay slot does belongs before the branch or on one of its two ways"""
        r = self.r
        live = self.live()
        k = 0
        for b in list(self.order):
            n = self.next[b]
            if n[0] != 'if' or not r.code.get(b):
                continue
            last = r.code[b][-1]
            if r.ins[last].kind != 'bts':
                continue
            mine = [x for x in self.ops[b] if x[1] == last + 2]
            if not mine or self.ops[b][-len(mine):] != mine:
                continue
            sets = {x[0][1] for x in mine if x[0][0] == 'set'}
            stores = any(x[0][0] != 'set' for x in mine)
            t, f = n[2], n[3]
            cond = [x[0] for x in self.ops[b][:-len(mine)] if x[0][0] == 'set' and x[0][1] == 'T'][-1:]
            if not stores and sets and cond and not sets & set(reads(cond[0][2], [])):
                move = len(mine) == 1 and mine[0][0][2][0] == 'r' and mine[0][0][2] in kids(cond[0][2]) and cond[0][2][0] in ('<', '>=', '<=', '>')
                if 'before' in self.options or move:
                    continue
            on_t = t in live and sets & live[t]
            on_f = f in live and sets & live[f]
            if stores or not sets or (on_t and on_f):
                # is a register of the condition changed?
                cond = [x[0] for x in self.ops[b][:-len(mine)] if x[0][0] == 'set' and x[0][1] == 'T'][-1:]
                if not cond or not sets & set(reads(cond[0][2], [])):
                    continue
                ways = [(2, t), (3, f)]
            elif on_t and t <= b and r.m.half(int(t) - 2) != r.ins[last + 2].word and not self.in_test(b, mine, sets):
                continue
            elif on_t:
                ways = [(2, t)]
            elif on_f:
                ways = [(3, f)]
            else:
                ways = []
            self.ops[b] = self.ops[b][:-len(mine)]
            n = list(n)
            for w, to in ways:
                k += 1
                new = to - k / 4096 if w == 2 else b + 0.5
                self.ops[new] = list(mine)
                self.next[new] = ('go', to)
                n[w] = new
                self.order.append(new)
            self.next[b] = tuple(n)
        for b in self.order:
            self.lift(b)
        self.order.sort()
        # only what can be reached
        seen, todo = {self.start}, [self.start]
        while todo:
            for y in self.succ(todo.pop()):
                if y not in seen:
                    seen.add(y)
                    todo.append(y)
        self.order = [b for b in self.order if b in seen]
        # a return of its own for each way to an end that does nothing
        for b in [b for b in self.order if self.next[b][0] == 'ret' and not self.ops[b]]:
            preds = [p for p in self.order if self.next[p] == ('go', b)]
            for p in preds:
                if self.value and 'returns' in self.options:
                    self.next[p] = ('ret',)
        seen, todo = {self.start}, [self.start]
        while todo:
            for y in self.succ(todo.pop()):
                if y not in seen:
                    seen.add(y)
                    todo.append(y)
        self.order = [b for b in self.order if b in seen]

    def lift(self, b):
        """What the compiler moved into the delay slot at the end came before the steps i++"""
        ops = self.ops[b]
        code = self.r.code.get(b)
        if 'late' in self.options or not ops or not code or self.r.ins[code[-1]].kind not in ('bts', 'bra', 'rts') or ops[-1][1] != code[-1] + 2:
            return
        op, a = ops[-1]
        if op[0] == 'call' or op[0] == 'set' and op[1] == 'T':
            return
        k = len(ops) - 1
        if op[0] == 'set' and op[2][0] == '+' and op[2][1] == ('r', op[1]) and op[2][2][0] == 'c':
            while k:
                p = ops[k - 1][0]
                if p[0] == 'call' or op[1] in reads(p[2], []) + (reads(p[3], []) if p[0] == 'store' else []) or p[0] == 'set' and p[1] == op[1]:
                    break
                k -= 1
            ops.insert(k, ops.pop())
            return
        if op[0] == 'store' and op[3][0] == 'r' and 'stores' not in self.options:
            # x += n: stored as soon as it is made
            j = next((j for j in range(k - 1, -1, -1) if ops[j][0][0] == 'set' and ops[j][0][1] == op[3][1]), None)
            if j is not None and ops[j][0][2][0] in ('+', '-') and all(p[0] == 'set' and pure(p[2]) and p[1] not in reads(op[2], []) for p, _ in ops[j + 1:k]):
                ops.insert(j + 1, ops.pop())
                return
        used = set(reads(op[2], []) + (reads(op[3], []) if op[0] == 'store' else []))
        while k:
            p = ops[k - 1][0]
            step = p[0] == 'set' and (p[1] == 'T' or p[2][0] in ('+', 'ext', '-') and p[2][1:2] and pure(p[2]))
            if not step or p[1] in used or op[0] == 'set' and (op[1] in reads(p[2], []) or op[1] == p[1]) \
                    or p[1] == 'T' and op[0] == 'store' and not pure(p[2]):
                break
            k -= 1
        while k < len(ops) - 1 and ops[k][0][1] == 'T':
            k += 1
        ops.insert(k, ops.pop())

    def in_test(self, b, mine, sets):
        cond = [x[0] for x in self.ops[b][:-len(mine)] if x[0][0] == 'set' and x[0][1] == 'T'][-1:]
        return not cond or bool(sets & set(reads(cond[0][2], [])))

    # which definition each use sees

    def link(self):
        self.defs = []
        self.copied = {}

        def new(reg, e, b):
            d = Def()
            d.id, d.reg, d.e, d.block, d.web = len(self.defs), reg, e, b, len(self.defs)
            self.defs.append(d)
            return d.id
        params = {}
        for k in range(self.n):
            reg = 4 + k if k < 4 else 'a%d' % k
            params[reg] = new(reg, ('param', k), None)
        self.square_ops = {b: [(op, a) for op, a in self.ops[b] if op[0] == 'set'] for b in self.order}
        # number the definitions
        for b in self.order:
            for k, (op, a) in enumerate(self.ops[b]):
                if op[0] == 'set':
                    d = new(op[1], None, b)
                    if op[2][0] == 'r' and k and self.ops[b][k - 1][0][0] == 'set' and self.ops[b][k - 1][0][1] == op[2][1]:
                        self.copied[d] = self.ops[b][k - 1][0][3]
                    self.ops[b][k] = (op + (d,), a)
                elif op[0] == 'call':
                    self.ops[b][k] = (op + (new(0, ('call',), b),), a)
        into = {b: {} for b in self.order}
        into[self.start] = {reg: frozenset([d]) for reg, d in params.items()}

        def run(b, state, keep=False):
            state = dict(state)

            def use(e):
                if e[0] == 'r':
                    return ('v', state.get(e[1], frozenset()))
                return (e[0],) + tuple(use(x) if isinstance(x, tuple) else x for x in e[1:])
            out = []
            for op, a in self.ops[b]:
                if op[0] == 'set':
                    if keep:
                        out.append((('set', op[3], use(op[2])), a, dict(state)))
                    state[op[1]] = frozenset([op[3]])
                elif op[0] == 'call':
                    if keep:
                        out.append((('call', op[4], use(op[1]), tuple(use(x) for x in op[2]), op[3]), a, dict(state)))
                    for x in CLOBBER:
                        state.pop(x, None)
                    state[0] = frozenset([op[4]])
                elif keep:
                    out.append((('store', op[1], use(op[2]), use(op[3])), a, dict(state)))
            if keep:
                n = self.next[b]
                if n[0] == 'if':
                    c = use(('r', 'T'))
                    self.next[b] = ('if', n[1], n[2], n[3], c)
                elif n[0] == 'switch' and len(n) > 3:
                    self.next[b] = n[:3] + (use(n[3]),)
                elif n[0] == 'ret':
                    self.next[b] = ('ret', use(('r', 0)) if self.value else None)
                self.code[b] = out
                self.last[b] = dict(state)
            return state
        todo = list(self.order)
        done = set()
        while todo:
            b = todo.pop(0)
            done.add(b)
            s = run(b, into[b])
            for x in self.succ(b):
                old = into[x]
                m = dict(old)
                for reg, d in s.items():
                    m[reg] = m.get(reg, frozenset()) | d
                if m != old or x not in done:
                    into[x] = m
                    if x not in todo:
                        todo.append(x)
        self.code, self.last = {}, {}
        for b in self.order:
            run(b, into[b], True)
        self.into = into

    def web(self, d):
        while self.defs[d].web != d:
            d = self.defs[d].web
        return d

    # expressions put where they are used

    def fold(self):
        self.cuts = {}              # results of calls that are cut to a short
        self.meant = {}
        self.totals = set()
        self.many = set()           # definitions that some use sees together with others
        for b in self.order:
            for e in [e for op, _, _ in self.code[b] for e in self.inputs(op)] + \
                    [e for e in self.next[b][1:] if isinstance(e, tuple) and e and isinstance(e[0], str)]:
                for v in parts(e, 'v'):
                    if len(v[1]) > 1:
                        self.many |= v[1]
        for d in self.defs:
            d.web = d.id
        for round_ in range(60):
            uses = {}

            def count(e, where):
                for v in vars_of(e):
                    uses.setdefault(v[1], []).append(where)
            for b in self.order:
                for k, (op, a, st) in enumerate(self.code[b]):
                    for e in self.inputs(op):
                        count(e, (b, k))
                n = self.next[b]
                if n[0] == 'switch' and len(n) > 3:
                    count(n[3], (b, len(self.code[b])))
                if n[0] == 'if':
                    count(n[4], (b, len(self.code[b])))
                elif n[0] == 'ret' and n[1]:
                    count(n[1], (b, len(self.code[b])))
            where = {}
            for b in self.order:
                for k, (op, a, st) in enumerate(self.code[b]):
                    if op[0] in ('set', 'call'):
                        where[op[1]] = (b, k)
            by_def = {}
            for s, u in uses.items():
                for d in s:
                    by_def.setdefault(d, []).append((s, u))
            change = False
            # what nobody uses
            for b in self.order:
                keep = []
                for c in self.code[b]:
                    op = c[0]
                    if op[0] == 'set' and op[1] not in by_def and not any(x for x in parts(op[2], 'call')):
                        change = True
                        continue
                    keep.append(c)
                self.code[b] = keep
            if change:
                continue
            swap = {}
            for s, u in uses.items():
                if not s or not all(d in where for d in s):
                    continue
                if any(len(by_def[d]) != 1 for d in s):
                    # partly shared with another use: only when all say the same constant
                    pass
                es = []
                for d in sorted(s):
                    b, k = where[d]
                    op = self.code[b][k][0]
                    es.append(op[2] if op[0] == 'set' else None)
                if None in es:
                    continue
                es = self.computed(es, sorted(s), where)
                if any(e != es[0] for e in es) and not self.same(es):
                    continue
                e = es[0]
                one = len(s) == 1
                many = sum(len(x[1]) for x in by_def[min(s)])
                again = one and min(s) in self.many and 'shared' not in self.options and all(self.here(s, x) for x in u)
                if again and e[0] == 'c' and self.defs[min(s)].block == u[0][0] and all(self.kept(x, s) for x in u):
                    continue
                if one and e[0] == 'c' and len(u) > 1 and 'constants' not in self.options and self.put_and_used(s, u):
                    continue
                if e[0] == 'c' and self.bound(s, u) and 'bounds' not in self.options:
                    continue
                if e[0] == 'sym' and one and 'pointers' in self.options and all(x[0] != self.defs[min(s)].block for x in u):
                    continue
                if e[0] in ('c', 'sym') or e == ('frame',) or e[0] == '+' and e[1] == ('frame',) and e[2][0] == 'c' and 'frames' not in self.options:
                    swap[s] = e
                    continue
                if again and e[0] not in ('v', 'ext'):
                    continue
                if any(True for _ in parts(e, 'call')):
                    continue
                if one and e[0] in ('<<', '*') and e[2] == C(1 if e[0] == '<<' else 2) and all(
                        k < len(self.code[b]) and any(x[1:] == ('subc', ('v', s)) for y in self.inputs(self.code[b][k][0]) for x in parts(y, 'asm')) for b, k in u):
                    swap[s] = mul(e[1], 2)
                    continue
                if one and 'sums' not in self.options and (self.part_of_sum(min(s), e, u) or min(s) in self.totals):
                    continue
                if one and (self.gathered(min(s), e, where, u) or self.squared(min(s), e, where, u)):
                    continue
                if one and e[0] == 'ext' and self.defs[min(s)].reg in range(8, 14) and 'held' not in self.options and not (e[3][0] == 'v' and min(e[3][1]) < self.n) and where.get(min(s)) and \
                        any(x[0] == where[min(s)][0] and any(o[0][0] == 'call' for o in self.code[x[0]][where[min(s)][1] + 1:x[1] + 1]) for x in u):
                    continue        # cut to a short and kept for after a call: a variable
                together = len({x for q in by_def[min(s)] for x in q[1]}) == 1 and 'apart2' not in self.options and self.weight(e) <= 14
                if one and many > 1 and 'results' not in self.options and e[0] in ('<<', '>>', '>>u', '*', '+', '-') and self.of_result(e, uses, where, by_def):
                    continue
                if not together and not self.worth(e, many):
                    continue
                if any(not self.same_there(e, s, where, x) for x in u):
                    continue
                if not pure(e):
                    if not one:
                        continue
                    b, k = where[min(s)]
                    if any(self.changed(b, k, x, e) for x in u) or len(by_def[min(s)]) != 1:
                        continue
                swap[s] = self.joined(es)
            if not swap:
                break
            # one at a time where they depend on each other
            clean = {s: e for s, e in swap.items() if not any(v[1] in swap for v in vars_of(e))}
            f = lambda v: clean.get(v[1], v)
            hit = lambda e: any(v[1] in clean for v in vars_of(e))
            for b in self.order:
                self.code[b] = [(self.change(op, f), a, st) if any(hit(e) for e in self.inputs(op)) else (op, a, st)
                                for op, a, st in self.code[b]]
                n = self.next[b]
                if n[0] == 'switch' and len(n) > 3 and hit(n[3]):
                    self.next[b] = n[:3] + (subst(n[3], f),)
                if n[0] == 'if' and not hit(n[4]) or n[0] == 'ret' and n[1] and not hit(n[1]):
                    continue
                if n[0] == 'if':
                    self.next[b] = n[:4] + (subst(n[4], f),)
                elif n[0] == 'ret' and n[1]:
                    self.next[b] = ('ret', subst(n[1], f))
            if not clean:
                break
        if 'strides' not in self.options:
            self.strides()
        # the variables: definitions that a use sees together
        if 'values' not in self.options:
            self.through_memory()
        self.copies()
        uses = set()
        for b in self.order:
            for e in [e for op, _, _ in self.code[b] for e in self.inputs(op)] + \
                    [e for e in self.next[b][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels']:
                uses |= {v[1] for v in parts(e, 'v')}
        for s in uses:
            s = sorted(s)
            for d in s[1:]:
                x, y = self.web(s[0]), self.web(d)
                if x != y:
                    self.defs[max(x, y)].web = min(x, y)
        for b in self.order:
            for op, a, _ in self.code[b]:
                if a in self.sums and op[0] == 'set' and op[2][0] in ('+', '|', '^', '&') and op[2][1][0] == 'v' and len(op[2][1][1]) == 1:
                    x, y = self.web(op[1]), self.web(min(op[2][1][1]))
                    if y >= self.n and x != y:
                        self.defs[max(x, y)].web = min(x, y)
        uses_of = {x for s in uses for x in s}
        # a counter that is used again for the next loop
        if 'apart' not in self.options:
            sets = {}
            for b in self.order:
                for op, _, _ in self.code[b]:
                    if op[0] == 'set':
                        sets.setdefault(self.web(op[1]), []).append(op)
            steps = {}
            for k, ops in sets.items():
                if len(ops) > 1 and any(o[2][0] == '+' and o[2][1][0] == 'v' and o[2][2][0] == 'c' and k in {self.web(q) for q in o[2][1][1]} or
                                        o[2][0] == 'ext' and o[2][3][0] == '+' for o in ops) and any(o[2][0] == 'c' for o in ops):
                    steps.setdefault((self.defs[k].reg, tuple(sorted({o[2][1:3] for o in ops if o[2][0] == 'ext'}))), []).append(k)
            for ks in steps.values():
                for k in ks[1:]:
                    self.defs[k].web = min(ks)
            if 'reuse' in self.options:
                for k in sets:
                    k = self.web(k)
                    if k >= self.n and self.defs[k].reg in range(4, 4 + self.n):
                        self.defs[k].web = self.defs[k].reg - 4
            if 'saved' in self.options or 'saved2' in self.options:
                # one variable for all that a saved register holds
                again = {}
                for k, x in enumerate(self.defs):
                    if x is not None and x.reg in range(8, 14) and (self.web(k) >= self.n or 'saved' in self.options) and (k in uses_of or self.web(k) in sets):
                        again.setdefault(x.reg, set()).add(self.web(k))
                for ks in again.values():
                    for k in ks:
                        if sum(1 for x in ks if x < self.n) < 2:
                            self.defs[k].web = min(ks)
            if 'regs' in self.options or 'regs2' in self.options:
                again = {}
                for k, ops in sets.items():
                    k = self.web(k)
                    if (len(ops) > 1 or 'regs2' in self.options) and k >= self.n and isinstance(self.defs[k].reg, int):
                        again.setdefault(self.defs[k].reg, set()).add(k)
                for ks in again.values():
                    for k in ks:
                        self.defs[k].web = min(ks)

    def of_result(self, e, uses, where, by_def):
        """r = f() << 16, and r used more than once: not f() that is shifted each time"""
        vs = [v[1] for v in vars_of(e)]
        if len(vs) != 1 or len(vs[0]) != 1:
            return False
        d = min(vs[0])
        return d in where and self.code[where[d][0]][where[d][1]][0][0] == 'call' and sum(len(x[1]) for x in by_def.get(d, ())) == 1

    def strides(self):
        """v = x * 16; table + v: v = x; table[v]"""
        good, bad = {}, set()

        def look(e, inside):
            if e[0] == 'v':
                if inside:
                    good.setdefault(e[1], 0)
                else:
                    bad.update(e[1])
                return
            if e[0] == '+':
                tops, todo = [], [e]
                while todo:
                    x = todo.pop()
                    if x[0] == '+':
                        todo += [x[1], x[2]]
                    else:
                        tops.append(x)
                base = any(x[0] in ('sym', 'frame') for x in tops)
                for x in tops:
                    look(x, base)
                return
            for x in kids(e):
                look(x, False)
        for b in self.order:
            for op, _, _ in self.code[b]:
                for e in self.inputs(op):
                    look(e, False)
            for e in self.next[b][1:]:
                if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels':
                    look(e, False)
        found = {}
        for b in self.order:
            for k, (op, a, st) in enumerate(self.code[b]):
                if op[0] == 'set' and op[2][0] == '*' and op[2][2][0] == 'c' and (op[2][2][1] >= 4 and op[2][1][0] in ('ld', 'ext', '+', '-') or op[2][1][0] == '<<' and op[2][1][2][0] == 'c') and \
                        op[1] not in bad and frozenset([op[1]]) in good and not any(op[1] in s and len(s) > 1 for s in good):
                    if op[2][1][0] == '<<' and op[2][1][2][0] == 'c':
                        op = ('set', op[1], ('*', op[2][1][1], C(op[2][2][1] << op[2][1][2][1])))
                    found[frozenset([op[1]])] = op[2][2]
                    self.code[b][k] = (('set', op[1], op[2][1]), a, st)
        if found:
            f = lambda v: ('*', v, found[v[1]]) if v[1] in found else v
            for b in self.order:
                self.code[b] = [(self.change(op, f), a, st) for op, a, st in self.code[b]]
                n = self.next[b]
                if n[0] == 'if':
                    self.next[b] = n[:4] + (subst(n[4], f),)
                elif n[0] == 'ret' and n[1]:
                    self.next[b] = ('ret', subst(n[1], f))

    def part_of_sum(self, d, e, uses):
        """v = a; v += b: the sum is where b was"""
        if len(uses) != 1 or e[0] in ('v', 'c', 'sym'):
            return False
        b, k = uses[0]
        if k >= len(self.code[b]):
            return False
        op, a, _ = self.code[b][k]
        if a in self.sums and op[0] == 'set' and op[2][0] in ('+', '|', '^', '&') and op[2][1] == ('v', frozenset([d])):
            self.totals.add(op[1])
            return True
        return False

    def put_and_used(self, s, uses):
        """A constant that is put somewhere and then used in a calculation: x = 1; if (c) x |= 128"""
        v, stored, used = ('v', s), 0, 0
        for b, k in uses:
            for e in self.inputs(self.code[b][k][0]) if k < len(self.code[b]) else []:
                if e == v and self.code[b][k][0][0] == 'store':
                    stored += 1
                for o in ('|', '&', '+', '^'):
                    used += any(v in x[1:] and x[2][0] == 'c' for x in parts(e, o))
        return stored == 1 and used == 1

    def set_between(self, at, use, ds, stops=frozenset()):
        """Is one of the definitions made on the way from one place to another? A way through one of stops doesn't count"""
        (b, k), (x, j) = at, use
        code = lambda y, i, z: any(op[0] in ('set', 'call') and op[1] in ds for op, _, _ in self.code[y][i:z])
        if b == x and k < j:
            return code(b, k + 1, j)
        # blocks on the way
        def reach(start, step):
            seen, todo = set(), list(step(start))
            while todo:
                y = todo.pop()
                if y not in seen:
                    seen.add(y)
                    if y != b and y != x and y not in stops:
                        todo += step(y)
            return seen
        ahead = reach(b, self.succ)
        behind = reach(x, lambda y: [p for p in self.order if y in self.succ(p)])
        return code(b, k + 1, None) or code(x, 0, j) or any(code(y, 0, None) for y in (ahead & behind) - {b, x} - stops)

    def here(self, s, use):
        b, k = use
        now = self.code[b][k][2] if k < len(self.code[b]) else self.last[b]
        return now.get(self.defs[min(s)].reg) == s

    def kept(self, use, s):
        """Is what it is used for a store of the variable itself?"""
        b, k = use
        return k < len(self.code[b]) and self.code[b][k][0][0] == 'store' and self.code[b][k][0][3] == ('v', s)

    def bound(self, s, uses):
        """i < 28 is made i <= 27: a 28 to compare with is a variable"""
        for b, k in uses:
            n = self.next[b]
            if k < len(self.code[b]) or n[0] != 'if' or n[4][0] not in ('<', '>=') or n[4][2] != ('v', s):
                return False
        b = self.defs[min(s)].block
        x = next((o[2] for o, _, _ in self.code[b] if o[:2] == ('set', min(s))), None)
        return bool(x) and x[1] > 0

    def squared(self, d, e, where, uses):
        """x = ...; z = ...; x * x + z * z: something else was computed in between"""
        if e[0] not in ('>>', 'ext', '-') or 'inline' in self.options or len(set(uses)) != 1:
            return False
        x, j = uses[0]
        b, k = where[d]
        if x != b or j >= len(self.code[b]):
            return False
        me = ('v', frozenset([d]))
        at = [a for op, a in self.square_ops.get(b, []) if op[2][0] == '*' and op[2][1] == op[2][2] and self.code[b][k][1] < a]
        op = next((q for q in parts(('x',) + tuple(self.inputs(self.code[x][j][0])), '*') if q[1] == me == q[2]), None)
        if not op or not at:
            return False
        reg = self.defs[d].reg
        first = next((a for o, a in self.square_ops[b] if a > self.code[b][k][1] and o[2][0] == '*' and o[2][1] == ('r', reg) == o[2][2]), None)
        return first is not None and any(self.code[b][k][1] < a < first and (o[2][0] == 'ld' or o[2][0] == '*' and o[2][1] == o[2][2]) for o, a in self.square_ops[b])

    def gathered(self, d, e, where, uses):
        """v = v | f(), and used only after another call"""
        reg = self.defs[d].reg
        if e[0] not in ('|', '+', '&', '^', '-') or reg not in (8, 9, 10, 11, 12, 13) or not any(
                v[0] == 'v' and len(v[1]) == 1 and self.defs[min(v[1])].reg in (0, reg) and min(v[1]) in where
                and self.code[where[min(v[1])][0]][where[min(v[1])][1]][0][0] == 'call' for v in kids(e)):
            return False
        b, k = where[d]
        return any(x != b or any(op[0] == 'call' for op, _, _ in self.code[b][k + 1:j]) for x, j in uses)

    def through_memory(self):
        """v = e; m = v; f(v): m = e; f(m)"""
        def place(e):
            return (e[1], e[2][1]) if e[0] == '+' and e[2][0] == 'c' else (e, 0)

        def apart(a, x, b, y):
            (p, i), (q, j) = place(a), place(b)
            if p == q:
                return i + x <= j or j + y <= i
            return p[0] == 'sym' and q[0] == 'sym' or 'sym' in (p[0], q[0]) and 'frame' in (p[0], q[0])
        for b in self.order:
            k = 0
            while k < len(self.code[b]):
                op = self.code[b][k][0]
                k += 1
                if op[0] != 'store':
                    continue
                v = op[3][3] if op[3][0] == 'ext' else op[3]
                if v[0] != 'v' or len(v[1]) != 1 or min(v[1]) < self.n:
                    continue
                d = min(v[1])
                at = next((j for j in range(k - 2, -1, -1) if self.code[b][j][0][0] in ('set', 'call') and self.code[b][j][0][1] == d), None)
                if at is None or any(o[0] != 'set' and j or o[1] in {x for q in vars_of(op[2]) for x in q[1]} for j, (o, _, _) in enumerate(self.code[b][at:k - 1])):
                    continue
                if self.code[b][at][0][0] == 'set' and self.code[b][at][0][2][0] == 'ld' and self.code[b][at][0][2][3] != op[2]:
                    continue
                uses = [u for u in self.all_uses().get(d, []) if (u[0], u[1]) != (b, k - 1)]
                if not uses or any(u[2] != v[1] or u[0] == b and u[1] < k for u in uses):
                    continue
                # where the memory still holds it
                fine, seen, todo = set(), {b}, [(b, k)]
                while todo:
                    x, j = todo.pop()
                    for q, (o, _, _) in list(enumerate(self.code[x]))[j:]:
                        fine.add((x, q))
                        if o[0] == 'call' or o[0] == 'store' and not apart(op[2], op[1], o[2], o[1]) or \
                                o[0] == 'set' and self.defs[o[1]].reg in {self.defs[z].reg for w in vars_of(op[2]) for z in w[1]}:
                            break
                    else:
                        fine.add((x, len(self.code[x])))
                        for y in self.succ(x):
                            if y not in seen and sum(1 for p in self.order if y in self.succ(p)) == 1:
                                seen.add(y)
                                todo.append((y, 0))
                if any((u[0], u[1]) not in fine for u in uses):
                    continue
                size = op[1]
                e = self.code[b][at][0][2]
                if len(uses) == 1 and uses[0][0] == b and uses[0][1] == k and 'reload' not in self.options and self.code[b][at][0][0] == 'set' and \
                        (e[0] == '+' and e[2][0] == 'c' and abs(e[2][1]) == 1 or 'embed' in self.options):
                    new = ('put', size, op[2], e)
                    g = lambda w: new if w[1] == v[1] else w

                    def cut(e):
                        if e[0] == 'ext' and e[3] == v and e[1] == size:
                            return new
                        return g(e) if e[0] == 'v' else (e[0],) + tuple(cut(x) if isinstance(x, tuple) else x for x in e[1:])
                    if k < len(self.code[b]):
                        o, a, st = self.code[b][k]
                        ins = self.inputs(o)
                        if sum(1 for x in ins for w in parts(x, 'v') if w == v) == 1:
                            o = o[:2] + (cut(o[2]),) if o[0] == 'set' else o[:2] + (cut(o[2]), cut(o[3])) if o[0] == 'store' else \
                                o[:2] + (cut(o[2]), tuple(cut(y) for y in o[3])) + o[4:]
                            self.code[b][k] = (o, a, st)
                            del self.code[b][k - 1], self.code[b][at]
                            k = 0
                            continue
                    else:
                        n = self.next[b]
                        if sum(1 for y in n if isinstance(y, tuple) and y and isinstance(y[0], str) for w in parts(y, 'v') if w == v) == 1:
                            self.next[b] = tuple(cut(y) if isinstance(y, tuple) and y and isinstance(y[0], str) else y for y in n)
                            del self.code[b][k - 1], self.code[b][at]
                            k = 0
                            continue

                def f(w):
                    return ('ld', size, True, op[2]) if w[1] == v[1] else w

                def put(e):
                    if e[0] == 'ext' and e[3] == v and e[1] == size:
                        return ('ext', size, True, ('ld', size, False, op[2])) if e[2] else ('ld', size, False, op[2])
                    if e[0] == 'v':
                        return f(e)
                    return (e[0],) + tuple(put(x) if isinstance(x, tuple) else x for x in e[1:])
                for x, j in {(u[0], u[1]) for u in uses}:
                    if j < len(self.code[x]):
                        o, a, st = self.code[x][j]
                        o = o[:2] + (put(o[2]),) if o[0] == 'set' else o[:2] + (put(o[2]), put(o[3])) if o[0] == 'store' else \
                            o[:2] + (put(o[2]), tuple(put(y) for y in o[3])) + o[4:]
                        self.code[x][j] = (o, a, st)
                    else:
                        n = self.next[x]
                        if n[0] == 'if' and n[4][0] in ('<', '<=', '<u', '<=u') and vars_of(n[4][1]) and not vars_of(n[4][2]):
                            o = n[4]
                            n = n[:4] + (({'<': '>', '<=': '>=', '<u': '>u', '<=u': '>=u'}[o[0]], o[2], o[1]),)
                        self.next[x] = tuple(put(y) if isinstance(y, tuple) and y and isinstance(y[0], str) else y for y in n)
                if self.code[b][at][0][0] == 'call':
                    continue
                e = self.code[b][at][0][2]
                self.code[b][k - 1] = (op[:3] + (e,),) + self.code[b][k - 1][1:]
                del self.code[b][at]
                k -= 1

    def copies(self):
        """x = v + 1; v = x; and then x where v would do: v = v + 1"""
        uses = self.all_uses()
        self.copies_of(uses)

    def all_uses(self):
        uses = {}
        for b in self.order:
            rows = [(k, e, st) for k, (op, _, st) in enumerate(self.code[b]) for e in self.inputs(op)]
            rows += [(len(self.code[b]), e, self.last[b]) for e in self.next[b][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels']
            for k, e, st in rows:
                for v in parts(e, 'v'):
                    for x in v[1]:
                        uses.setdefault(x, []).append((b, k, v[1], st))
        return uses

    def again(self, b):
        """Is it in a loop?"""
        seen, todo = set(), [b]
        while todo:
            for y in self.succ(todo.pop()):
                if y == b:
                    return True
                if y not in seen:
                    seen.add(y)
                    todo.append(y)
        return False

    def copies_of(self, uses):
        for b in self.order:
            k = 0
            while k < len(self.code[b]):
                op = self.code[b][k][0]
                x = op[2] if op[0] == 'set' else None
                if x and x[0] == 'ext':
                    x = x[3]
                if not x or x[0] != 'v' or len(x[1]) != 1:
                    k += 1
                    continue
                d1, d2 = min(x[1]), op[1]
                at = next((j for j in range(k) if self.code[b][j][0][0] in ('set', 'call') and self.code[b][j][0][1] == d1), None)
                reg = self.defs[d2].reg
                if d1 < self.n and 'copy' not in self.options and self.defs[d2].web == d2 and not self.again(b):
                    fine = True
                    for u in uses.get(d1, []):
                        if (u[0], u[1]) == (b, k) or u[0] == b and u[1] < k and b not in self.succ(b):
                            continue
                        if u[2] != x[1] or u[3].get(reg) != frozenset([d2]):
                            fine = False
                    if fine:
                        self.defs[d2].web = d1
                        del self.code[b][k]
                        for q in self.code:
                            pass
                        uses = self.all_uses()
                        continue
                ok = at is not None and all(u[2] == x[1] for u in uses.get(d1, []))
                for u in uses.get(d1, []) if ok else []:
                    if (u[0], u[1]) != (b, k) and u[3].get(reg) != frozenset([d2]):
                        ok = False
                if ok:
                    for j in range(at + 1, k):
                        for e in self.inputs(self.code[b][j][0]):
                            for v in parts(e, 'v'):
                                if any(self.defs[q].reg == reg for q in v[1]):
                                    ok = False
                if ok:
                    self.defs[self.web(d2)].web = self.web(d1)
                    if op[2][0] == 'ext':
                        o = self.code[b][at]
                        if o[0][0] == 'set':
                            self.code[b][at] = (('set', d1, op[2][:3] + (o[0][2],)),) + o[1:]
                        elif o[0][0] == 'call':
                            self.cuts[d1] = op[2][1:3]
                    del self.code[b][k]
                    continue
                k += 1

    def computed(self, es, s, where):
        """A constant that is another's expression with its variable's first value: 63 * 112 before a loop"""
        e = next((x for x in es if x[0] != 'c'), None)
        if e is None or all(x[0] != 'c' for x in es) or not pure(e):
            return es
        vs = list(parts(e, 'v'))
        if len(vs) != 1:
            return es
        reg = {self.defs[d].reg for d in vs[0][1]}
        out = []
        for d, x in zip(s, es):
            if x[0] == 'c' and len(reg) == 1:
                b, k = where[d]
                near = [c[0] for c in self.code[b] if c[0][0] == 'set' and self.defs[c[0][1]].reg in reg]
                if near and near[-1][2][0] == 'c' and subst(e, lambda v: near[-1][2]) == x:
                    x = subst(e, lambda v: ('v', frozenset([near[-1][1]])))
                    self.meant[d] = x
            out.append(x)
        return out

    @staticmethod
    def same(es):
        """The same but for which definitions a variable comes from"""
        def shape(e):
            return ('v',) if e[0] == 'v' else tuple(shape(x) if isinstance(x, tuple) else x for x in e)
        return all(shape(e) == shape(es[0]) for e in es)

    @staticmethod
    def joined(es):
        def go(*x):
            if x[0][0] == 'v':
                return ('v', frozenset().union(*(y[1] for y in x)))
            return tuple(go(*(y[k] for y in x)) if isinstance(x[0][k], tuple) else x[0][k] for k in range(len(x[0])))
        return go(*es) if len(es) > 1 else es[0]

    def worth(self, e, uses):
        if any(True for _ in parts(e, 'mulh')):
            return True
        if uses == 1:
            return True
        if not pure(e):
            return 'once' not in self.options and self.weight(e) <= 5
        if e[0] == 'v':
            return True
        if 'keep' in self.options:
            return e[0] in ('ext', '*') and self.weight(e) <= 3
        return self.weight(e) <= 15 and any(True for _ in parts(e, 'sym')) or self.weight(e) <= 3 \
            or e[0] == '*' and e[2][0] == 'c' and e[2][1] in self.sizes and self.weight(e) <= 6

    def weight(self, e):
        return 1 + sum(self.weight(x) for x in e[1:] if isinstance(x, tuple))

    def same_there(self, e, s, where, use):
        """Do the variables of e have the same values at the use as where it was computed?"""
        b, k = use
        now = self.code[b][k][2] if k < len(self.code[b]) else self.last[b]
        need = {}
        stops = {where[d][0] for d in s} if len(s) > 1 and 'stops' not in self.options else frozenset()
        for d in s:
            x, y = where[d]
            op = self.code[x][y][0]
            for n, v in enumerate(vars_of(self.meant.get(d, op[2]))):
                need.setdefault(n, set()).update(v[1])
        for v in need.values():
            if not v:
                return False
            reg = self.defs[min(v)].reg
            if (len(v) > 1 or v & self.many) and (now.get(reg, frozenset()) != frozenset(v) or any(self.set_between(where[d], use, v, stops) for d in s)):
                return False
        return True

    def changed(self, b, k, use, e):
        """Is memory changed on the way, or is it not one way?"""
        x, end = use
        for _ in range(6):
            if x == b:
                return self.stored(b, k, end, e)
            if self.stored(x, -1, end, e):
                return True
            preds = [p for p in self.order if x in self.succ(p)]
            if len(preds) != 1:
                return True
            x, end = preds[0], len(self.code[preds[0]])
        return True

    def stored(self, b, k, to, e):
        """Is memory changed between the two?"""
        for op, _, _ in self.code[b][k + 1:to]:
            if op[0] in ('store', 'call'):
                return True
        return False

    @staticmethod
    def inputs(op):
        return [op[2]] if op[0] == 'set' else [op[2], op[3]] if op[0] == 'store' else [op[2], *op[3]]

    @staticmethod
    def change(op, f):
        if op[0] == 'set':
            return ('set', op[1], subst(op[2], f))
        if op[0] == 'store':
            return ('store', op[1], subst(op[2], f), subst(op[3], f))
        return ('call', op[1], subst(op[2], f), tuple(subst(x, f) for x in op[3]), op[4])


# ---- C ----

PREC = {'*': 13, '/': 13, '/u': 13, '%': 13, '%u': 13, '+': 12, '-': 12, '<<': 11, '>>': 11, '>>u': 11, '<': 10, '>': 10, '<=': 10, '>=': 10,
        '<u': 10, '>u': 10, '<=u': 10, '>=u': 10, '==': 9, '!=': 9, '&': 8, '^': 7, '|': 6, '&&': 5, '||': 4}
MIX = {8, 7, 6, 11}
TYPE = {(1, True): 's8', (1, False): 'u8', (2, True): 's16', (2, False): 'u16', (4, True): 's32', (4, False): 'u32', (4, None): 's32',
        (2, None): 's16', (1, None): 's8'}


class Writer:
    """Drafter -> the text of a routine. `world.globals` = {name: declaration}, filled as it goes"""

    def __init__(self, d, name):
        self.d, self.w, self.name = d, d.w, name
        self.structure = {}
        self.vars, self.types = {}, {}
        self.externs, self.calls, self.my_register, self.blocks, self.valued = {}, {}, {}, set(), set()
        self.assigned_too = set()
        if self.w.noting:
            self.walk_memory()
        self.steps()
        self.inline_calls()
        self.collapse()
        self.initial = {}
        if 'pieces' not in d.options:
            self.copies()
        self.places, self.given = {}, None
        self.find_types()
        self.find_locals()
        self.structs_given()

    def copies(self):
        """Loads and stores of all parts in a row, with the pointer stepped on: a struct or an array copied at once"""
        d, ins = self.d, self.d.r.ins

        def part(op):
            if op[0] != 'store' or op[3][0] != 'ld' or op[3][1] != op[1]:
                return None
            r = []
            for e in (op[2], op[3][3]):
                if e[0] == '+' and e[2][0] == 'c':
                    r += [e[1], e[2][1]]
                else:
                    r += [e, 0]
            return r

        for b in d.order:
            code, k = d.code[b], 0
            while k < len(code):
                x, z = part(code[k][0]), code[k][0][1]
                n = 1
                while x and k + n < len(code) and code[k + n][0][1] == z and part(code[k + n][0]) == [x[0], x[1] + n * z, x[2], x[3] + n * z]:
                    n += 1
                if n > 1:
                    lo, hi = sorted((code[k][1], code[k + n - 1][1]))
                    stepped = sum(1 for a in d.r.addresses if lo - 12 <= a < hi and a in ins and ins[a].word & 0xF00F in (0x6004, 0x6005, 0x6006))
                    if stepped >= n - 1:
                        op = code[k][0]
                        code[k:k + n] = [(('store', z, op[2], ('block', n, z, op[3][3])),) + tuple(code[k + n - 1][1:])]
                k += 1

    def voted(self, name):
        """The type of a variable: what most say, but signed where this routine never extends it as unsigned"""
        t, many = self.w.voted(name)
        if t in ('u16', 'u8') and 'votes' not in self.d.options:
            if self.read_as is None:
                self.read_as = {}
                d = self.d
                for b in d.order:
                    for e in [e for op, _, _ in d.code[b] for e in d.inputs(op)] + [e for e in d.next[b][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels']:
                        for x in parts(e, 'ld'):
                            if x[1] < 4:
                                sym = self.flat(x[3])[0]
                                cut = [y for y in parts(e, 'ext') if y[1] == x[1] and y[2] is False and y[3][0] in '&|^' and x in y[3][1:]]
                                if cut and sym is not None:
                                    self.read_as.setdefault(self.w.label(d.program, sym), set()).add(False)
                                if sym is not None:
                                    self.read_as.setdefault(self.w.label(d.program, sym), set()).add(x[2])
            s = self.read_as.get(name)
            if s and False not in s:
                t = 's' + t[1:]
        return t, many

    read_as = None

    def own_data(self, a, named=False):
        """Is it a text or table of the routine or of one before it in its file: between two routines?"""
        p = self.w.progs[self.d.program]
        if self.w.name(self.d.program, a) and not named or not self.d.start - 0x3000 < a < self.d.start:
            return False
        before = max((x for x in p.map.functions if x <= a), default=0)
        return a > max(p.body[before], default=0) if before in p.body else False

    def text_at(self, a):
        if not self.own_data(a):
            return None
        m, s = self.d.r.m, b''
        while m.has(a) and m.data[a - m.base] and len(s) < 200:
            s += m.data[a - m.base:a - m.base + 1]
            a += 1
        if s and all(32 <= c < 127 or c in (10, 13, 9) for c in s):
            return '"' + s.decode().replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\r', '\\r').replace('\t', '\\t') + '"'

    def whole(self, e, size, z):
        """A thing of this size at an address"""
        s = self.on_stack(e) if self.places else None
        if s:
            o = 0 if e == ('frame',) else e[2][1]
            if o in self.places:
                t = self.places[o][1].split()[0]
                if t in self.w.struct and self.w.struct[t][0] == size:
                    return self.places[o][0]
        else:
            r = self.address(1, e, None, True)
            if r and r[1] in self.w.struct and self.w.struct[r[1]][0] == size:
                return r[0][1:] if r[0][0] == '&' else '*' + self.paren(r[0])
            s = r[0] if r else self.expr(e, 14)
        self.blocks.add((size, z))
        return f'*(Block{size}{ {4: "", 2: "h", 1: "b"}[z]} *){self.paren(s)}'

    def begin(self, o, a, size):
        """The first values of the local at an offset, from the program's own data, or None"""
        name, text, fields = self.places[o]
        m = self.d.r.m
        t = text.split()[0]
        end = min([x for x in self.places if x > o] + [self.d.spill]) - o
        if not size <= end < size + 4:
            return None

        def number(x, z, signed=True):
            v = int.from_bytes(m.data[x - m.base:x - m.base + z], 'big')
            if signed and v >> 8 * z - 1:
                v -= 1 << 8 * z
            if z == 4 and m.has(v) or z == 4 and 0x06000000 <= v < 0x06100000:
                self.externs.setdefault(self.w.label(self.d.program, v), None)
                n = self.w.label(self.d.program, v)
                self.w.votes.setdefault(n, set()).add('array')
                return n
            return self.expr(C(v))
        if text.endswith(']') and t in self.w.types:
            shape = text[text.index('['):] if text.count('[') > 1 else None
            z, u = self.w.types[t]
            if size % z:
                return None
            v = [number(a + k, z, u) for k in range(0, size, z)]
            b = m.data[a - m.base:a - m.base + size]
            if z == 1 and b[-1] == 0 and b.rstrip(b'\0') and all(32 <= c < 127 for c in b.rstrip(b'\0')):
                return f'{t} {name}[{size}] = "' + b.rstrip(b'\0').decode().replace('\\', '\\\\').replace('"', '\\"') + '"'
            while len(v) > 1 and v[-1] == '0':
                v.pop()
            return f'{t} {name}{shape or "[%d]" % (size // z)} = {{ {", ".join(v)} }}'
        if t in ('Vector', 'Point', 'Angles') and self.w.struct[t][0] == size:
            z = size // 3
            return f'{text} = {{ {", ".join(number(a + k, z) for k in range(0, size, z))} }}'
        if text.startswith('struct') and 'pad' not in text and fields:
            return f'{text} = {{ {", ".join(number(a + k, fields[k][1]) for k in sorted(fields))} }}'
        return None

    def steps(self):
        """v = a[i]; i++; m = v: m = a[i++]"""
        d = self.d
        if 'steps' in d.options:
            return
        uses = {}
        for b in d.order:
            for e in [e for op, _, _ in d.code[b] for e in d.inputs(op)] + [e for e in d.next[b][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels']:
                for v in parts(e, 'v'):
                    for x in v[1]:
                        uses.setdefault(x, []).append(v[1])
        web = lambda v: d.web(min(v[1])) if v[1] else -1
        for b in d.order:
            k = 0
            while k + 2 < len(d.code[b]) + (d.next[b][0] in ('if', 'ret')):
                code = d.code[b]
                k += 1
                op, step = code[k - 1][0], code[k][0] if k < len(code) else None
                if not step or op[0] != 'set' or step[0] != 'set' or step[2][0] != '+' or step[2][1][0] != 'v' or step[2][2][0] != 'c':
                    continue
                w = d.web(step[1])
                if web(step[2][1]) != w or uses.get(op[1]) != [frozenset([op[1]])] or op[2][0] not in ('ld', 'ext'):
                    continue
                inside = [v for v in parts(op[2], 'v') if web(v) == w]
                if len(inside) != 1:
                    continue
                me = lambda e: any(v[1] == frozenset([op[1]]) for v in parts(e, 'v'))
                j = next((j for j in range(k + 1, len(code)) if any(me(e) for e in d.inputs(code[j][0]))), None)
                if j is None or any(web(v) == w for q in range(k + 1, j + 1) for e in d.inputs(code[q][0]) for v in parts(e, 'v')) or \
                        any(code[q][0][0] != 'set' for q in range(k + 1, j)):
                    continue
                new = subst(op[2], lambda v: ('post', v, step[2][2][1]) if web(v) == w else v)
                code[j] = (d.change(code[j][0], lambda v: new if v[1] == frozenset([op[1]]) else v),) + code[j][1:]
                self.assigned_too.add(w)
                del code[k - 1:k + 1]
                k -= 1

    def inline_calls(self):
        """A call whose result only the next statement uses"""
        d = self.d
        uses = {}
        for b in d.order:
            for e in [e for op, _, _ in d.code[b] for e in d.inputs(op)] + [e for e in d.next[b][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels']:
                for v in parts(e, 'v'):
                    for x in v[1]:
                        uses.setdefault(x, []).append(v[1])
        if 'calls' in d.options:
            for b in d.order:
                for (o, _, _), (q, _, _) in zip(d.code[b], d.code[b][1:]):
                    if o[0] == 'call' and q[0] == 'set' and d.defs[q[1]].reg == 0 and len(uses.get(o[1], ())) and \
                            all(v[1] == frozenset([o[1]]) for v in parts(q[2], 'v')) and all(u == frozenset([o[1]]) for u in uses[o[1]]):
                        x, y = sorted((d.web(o[1]), d.web(q[1])))
                        d.defs[y].web = x
            return
        for b in d.order:
            code, k = d.code[b], 0
            while k < len(code):
                op = code[k][0]
                if op[0] == 'call' and len(uses.get(op[1], ())) == 1 and uses[op[1]][0] == frozenset([op[1]]):
                    x = ('callx', ('hold', op))
                    f = lambda v: x if v[1] == frozenset([op[1]]) else v
                    has = lambda e: any(v[1] == frozenset([op[1]]) for v in parts(e, 'v'))
                    if k + 1 < len(code) and any(has(e) for e in d.inputs(code[k + 1][0])):
                        code[k + 1] = (d.change(code[k + 1][0], f),) + code[k + 1][1:]
                        del code[k]
                        continue
                    n = d.next[b]
                    if k + 1 == len(code) and n[0] == 'if' and has(n[4]):
                        d.next[b] = n[:4] + (subst(n[4], f),)
                        del code[k]
                        continue
                    if k + 1 == len(code) and n[0] == 'ret' and n[1] and has(n[1]):
                        d.next[b] = ('ret', subst(n[1], f))
                        del code[k]
                        continue
                k += 1

    # names and types of variables

    def var(self, e):
        d = min(e[1]) if e[1] else None
        if d is None:
            return 'unset'
        k = self.d.web(d)
        return self.vars.setdefault(k, 'v%d' % k)

    def key(self, e):
        if e[0] == 'post':
            e = e[1]
        return self.d.web(min(e[1])) if e[1] else -1

    def find_types(self):
        d = self.d
        defs = {}
        for b in d.order:
            for op, a, _ in d.code[b]:
                if op[0] == 'set':
                    defs.setdefault(d.web(op[1]), []).append(op[2])
                elif op[0] == 'call':
                    cut = getattr(d, 'cuts', {}).get(op[1]) if 'cuts' not in d.options else None
                    defs.setdefault(d.web(op[1]), []).append(('ext', *cut, ('call',)) if cut else ('call',))
        used = {}

        def look(e, outer):
            if e[0] == 'v':
                used.setdefault(self.key(e), []).append(outer)
            for x in kids(e):
                look(x, e)
        for b in d.order:
            for op, a, _ in d.code[b]:
                for k, e in enumerate(d.inputs(op)):
                    look(e, ('to', op[1]) if op[0] == 'store' and k == 1 else None)
            n = d.next[b]
            for e in n[1:]:
                if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels':
                    look(e, None)
        # parameters: int, or what they are always cut to
        sig = self.w.args.get((self.w.owner(d.program, d.start), d.start), {})
        self.params = []
        for k in range(d.n):
            t = sig.get(k)
            u = used.get(k, [])
            cut = {(o[1], o[2]) if o and o[0] == 'ext' else ('to', o[1]) if o and o[0] == 'to' else None for o in u}
            if k in defs:
                cut = {None}
            if not t:
                firm = {x for x in cut if x and x[0] != 'to'}
                if len(firm) == 1 and None not in cut:
                    t = TYPE[next(iter(firm))]
                elif cut and all(x and x[0] == 'to' and x[1] < 4 for x in cut):
                    t = TYPE[(min(x[1] for x in cut), True)]
                else:
                    t = 's32'
            fits = {'s8': (-128, 127), 'u8': (0, 255), 's16': (-32768, 32767), 'u16': (0, 65535)}
            if k in defs and t in fits and all(e[0] == 'ext' and TYPE[e[1], e[2]] == t or e[0] == 'ld' and e[1] < 4 and TYPE[e[1], e[2] is not False] == t or e[0] == 'c' and fits[t][0] <= e[1] <= fits[t][1] for e in defs[k]):
                pass
            elif k in defs and not t.endswith(' *'):
                t = self.w.param_types.get((d.start, k), 's32')
            if 'params' in self.d.options and t in fits:
                t = 's32'
            self.types[k] = t
            self.vars[k] = 'a%d' % k
            self.params.append(k)
        for k, es in defs.items():
            if k in self.types and k >= d.n:
                continue
            cut = set()
            for e in es:
                if e[0] == 'ext':
                    cut.add((e[1], e[2]))
                elif e[0] == 'ld' and e[1] < 4:
                    cut.add((e[1], e[2] is not False))
                elif e[0] == 'c':
                    cut.add(('c', e[1]))
                else:
                    cut.add(None)
            kinds = {x for x in cut if x and x[0] != 'c'}
            fits = {(1, True): (-128, 127), (1, False): (0, 255), (2, True): (-32768, 32767), (2, False): (0, 65535)}
            t = 's32'
            if len(kinds) == 1 and None not in cut and 'int' not in self.d.options:
                lo, hi = fits[next(iter(kinds))]
                if all(lo <= x[1] <= hi for x in cut if x[0] == 'c'):
                    t = TYPE[next(iter(kinds))]
            if t == 's32' and 'int' not in self.d.options and (len(es) < 2 or any(e != ('call',) for e in es)) == ('wide' not in self.d.options):
                u = {(o[1], o[2]) if o and o[0] == 'ext' else None for o in used.get(k, [])
                     if not (o and (o[0] == 'to' and o[1] < 4 or o[0] in ('+', '-', '&', '|', '^') and o[2][0] == 'c'))}
                if len(u) == 1 and None not in u:
                    t = TYPE[next(iter(u))]
            if k < d.n and (self.types[k] != 's32' or 'params' in self.d.options):
                continue
            self.types[k] = t
        if 'unsigned' in self.d.options:
            for k, u in used.items():
                if self.types.get(k) == 's32' and any(o and o[0] in ('>>u', '/u', '%u', '<u', '>u', '<=u', '>=u') for o in u):
                    self.types[k] = 'u32'
        # pointers, from what is put in them
        for _ in range(4):
            for k, es in defs.items():
                if '*' in self.types[k]:
                    continue
                ps = {self.points(e) for e in es if e != C(0)}
                if len(ps) == 1 and None not in ps:
                    self.types[k] = next(iter(ps)) + ' *'
        # and from what is read through them
        seen = {}

        def through(size, sign, e):
            if e[0] in ('v', 'post'):
                seen.setdefault(self.key(e), []).append((size, sign, 0))
            elif e[0] == '+' and e[2][0] == 'c' and e[1][0] == 'v':
                seen.setdefault(self.key(e[1]), []).append((size, sign, e[2][1]))
            elif e[0] == '+':
                for x, y in (e[1:], e[:0:-1]):
                    if x[0] in ('v', 'post') and scaled(y)[0] % size == 0:
                        number = scaled(y)[1]
                        firm = scaled(y)[0] > 1 or number[0] in ('v', 'post') and self.key(x) in self.params and (
                            self.types.get(self.key(number)) in ('s8', 'u8', 's16', 'u16') or any(q[0] == 'c' for q in defs.get(self.key(number), ())))
                        seen.setdefault(self.key(x), []).append((size, sign, None, firm))

        def walk(e, cut=None):
            if e[0] == 'ld':
                through(e[1], e[2], e[3])
            for x in kids(e):
                walk(x)
        for b in d.order:
            for op, a, _ in d.code[b]:
                if op[0] == 'store':
                    through(op[1], None, op[2])
                for e in d.inputs(op):
                    walk(e)
            for e in d.next[b][1:]:
                if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels':
                    walk(e)
        for k, s in seen.items():
            if self.types.get(k) not in ('s32', 'u32') or k == -1:
                continue
            sizes, offs = {x[0] for x in s}, {x[2] for x in s}
            if (sizes == {4} or sizes == {2, 4} and all(x[2] in (0, 4, 8) for x in s)) and offs <= {0, 4, 8} and len(offs) > 1 and k in self.params:
                self.types[k] = 'Vector *'
            elif len(sizes) == 1 and all(x is None or x % min(sizes) == 0 for x in offs) and (offs != {None} or all(len(x) > 3 and x[3] for x in s)) and 'plain' not in d.options:
                z = min(sizes)
                self.types[k] = TYPE[z, False if (z, False) in {x[:2] for x in s} and z < 4 else True] + ' *'

    def points(self, e):
        """The struct an address is the start of"""
        if e[0] == 'v':
            t = self.types.get(self.key(e), '')
            return t[:-2] if t.endswith(' *') else None
        if e[0] not in ('+', 'sym', '*'):
            return None
        sym, const, terms = self.flat(e)
        if sym is not None:
            p = self.w.place(self.d.program, sym + const)
            if p and p[1] and all(k % self.w.struct[p[1]][0] == 0 for k, _ in terms):
                return self.inner(p[1], p[2] % self.w.struct[p[1]][0])
            t = self.w.known.get(self.w.label(self.d.program, sym), ('',))[0]
            if t in self.w.struct and const >= 0 and all(k % self.w.struct[t][0] == 0 for k, _ in terms):
                return self.inner(t, const % self.w.struct[t][0])
            return None
        for n, (k, x) in enumerate(terms):
            if k == 1 and x[0] == 'v':
                s = self.points(x)
                if s and all(q % self.w.struct[s][0] == 0 for m, (q, _) in enumerate(terms) if m != n):
                    return self.inner(s, const) if const >= 0 else None
        return None

    def inner(self, s, off):
        """The struct that starts at an offset of another, or None"""
        size, fields = self.w.struct[s]
        if off == 0:
            return s
        for o, (name, t, n, z) in fields.items():
            if o <= off < o + z * max(n, 1) and t in self.w.struct:
                return self.inner(t, (off - o) % z)
        return None

    @staticmethod
    def flat(e):
        sym, const, terms = None, 0, []
        todo = [(1, e)]
        while todo:
            k, x = todo.pop()
            if x[0] == '+':
                todo += [(k, x[2]), (k, x[1])]
            elif x[0] == '*' and x[2][0] == 'c' and x[1][0] == '+':
                todo.append((k * x[2][1], x[1]))
            elif x[0] == '*' and x[2][0] == 'c':
                todo.append((k * x[2][1], x[1]))
            elif x[0] == 'c':
                const += k * x[1]
            elif x[0] == 'sym' and k == 1 and sym is None:
                sym = x[1]
            else:
                terms.append((k, x))
        return sym, const, terms

    # expressions

    def index(self, terms, size, const=0):
        """terms / size + const as text"""
        out = ''
        e = None
        for k, x in terms:
            t = mul(x, k // size)
            e = t if e is None else ('+', e, t)
        if e is None:
            return str(const)
        out = self.expr(e, 12)
        if const:
            out += f' {"+" if const > 0 else "-"} {abs(const)}'
        return out

    def member(self, base, s, off, terms, size, sign, address=False):
        """The field of a struct: base is `x.` or `p->`"""
        z, fields = self.w.struct[s]
        for o, (name, t, n, fz) in fields.items():
            if not o <= off < o + fz * max(n, 1):
                continue
            inner = off - o
            if t in self.w.struct:
                rest = [x for x in terms if x[0] % fz]
                at = [x for x in terms if x[0] % fz == 0]
                if not n and terms and size == 4 and all(k % 4 == 0 for k, _ in terms) and inner % 4 == 0 and not address and all(x[3] == 4 for x in self.w.struct[t][1].values()):
                    return f'((s32 *)&{base}{name})[{self.index(terms, 4, inner // 4)}]', 's32'
                if n:
                    base2 = f'{base}{name}[{self.index(at, fz, inner // fz)}].'
                else:
                    if at:
                        return None
                    rest = terms
                    base2 = f'{base}{name}.'
                if address and inner % fz == 0 and not rest:
                    return '&' + base2[:-1], t
                return self.member(base2, t, inner % fz, rest, size, sign, address)
            fs, fu = self.w.types.get(t, (4, 1))
            if n:
                if inner % fz or any(k % fz for k, _ in terms):
                    if terms:
                        return None
                    if address:
                        return None
                else:
                    text = f'{base}{name}[{self.index(terms, fz, inner // fz)}]'
                    if address:
                        return ('&' + text if inner or terms else base + name), t
                    if size == fz:
                        return text, t
                    text = '&' + text if inner or terms else base + name
                    return f'*({TYPE[size, sign]} *){text}', None
            elif terms:
                return None
            if address:
                return (f'&{base}{name}', t) if inner == 0 else None
            if inner == 0 and size == 2 and fz == 4 and not self.storing and 'high' not in self.d.options:
                return f'(s16)({base}{name} >> 16)' if False else f'({base}{name} >> 16)', None
            if inner == 0 and size == fz:
                self.w.signs.setdefault((s, name), {}).setdefault(self.how_read, set()).add(self.name) if self.w.noting and size < 4 else None
                return base + name, t
            if inner + size == fz and size < fz and not self.storing:
                return f'({TYPE[size, sign is not False]}){base}{name}', TYPE[size, sign is not False]
            return f'*({TYPE[size, sign]} *)&{base}{name}' if inner == 0 else f'*({TYPE[size, sign]} *)((u8 *)&{base}{name} + {inner})', None
        return None

    def structs_given(self):
        """Parameters that are put on the stack at once and used only there: a struct"""
        d = self.d
        code = d.code[d.start]
        k = 0
        while k < len(code) and k < 4 and code[k][0][0] == 'store' and code[k][0][3] == ('v', frozenset([k])) \
                and code[k][0][2] == (('frame',) if not k else ('+', ('frame',), C(4 * k))):
            k += 1
        if k < 2 or 0 not in self.places:
            return
        name, text, fields = self.places[0]
        self.given = name
        self.size_given = 4 * k
        self.own_struct = f'typedef {text.replace(name, "Given", 1) if False else self.as_struct(text, name)} Given_{self.name};'
        self.places[0] = (name, text, {o: (f[0].replace(name + '[', name + '.x['), f[1]) for o, f in fields.items()})
        if ']' in text and not text.startswith('struct'):
            self.places[0] = (name, 'struct ' + text.rstrip(']') + '] ', self.places[0][2])
        del code[:k]
        self.params = self.params[k:]

    @staticmethod
    def as_struct(text, name):
        if text.startswith('struct'):
            return text[:-len(name)].strip()
        t, n = text.split(None, 1)
        return f'struct {{ {t} x{n[len(name):]}; }}' if '[' in n else t

    own_struct = ''
    storing, how_read = False, None
    assigned_too = ()

    def find_locals(self):
        """self.places = {offset: (name, declaration, {offset: (field, size)})}"""
        d, seen, starts = self.d, {}, {0}
        self.places, self.rows, self.alias = {}, {}, {}
        if not d.taken:
            return

        def at(e):
            if e == ('frame',):
                return 0
            if e[0] == '+' and e[1] == ('frame',) and e[2][0] == 'c':
                return e[2][1]

        indexed, filled, tables = {}, [], []

        def number(e):
            sym, const, terms = self.flat(e)
            rest = tuple(sorted((k, repr(x)) for k, x in terms if x != ('frame',)))
            if len(rest) == len(terms) - 1 and rest and sym is None:
                return const, rest, terms

        def walk(e, size=None):
            if e[0] == '+' and at(e) is None and number(e):
                c, key, terms = number(e)
                indexed.setdefault(key, set()).add((c, size))
                for k, x in terms:
                    walk(x)
                starts.discard(0) if False else None
                return
            if e[0] == 'ld' and at(e[3]) is None and e[3][0] == '+' and number(e[3]):
                walk(e[3], e[1])
                return
            if e[0] == 'ld' and at(e[3]) is not None:
                seen.setdefault(at(e[3]), set()).add((e[1], e[2]))
                return
            if at(e) is not None:
                starts.add(at(e))
                return
            for x in kids(e):
                walk(x)
        for b in d.order:
            for op, a, _ in d.code[b]:
                if op[0] == 'store' and at(op[2]) is None and op[2][0] == '+' and number(op[2]):
                    walk(op[2], op[1])
                    walk(op[3])
                    continue
                if op[0] == 'store' and op[3][0] == 'block' and at(op[2]) is not None:
                    starts.add(at(op[2]))
                    filled.append((at(op[2]), op[3][1] * op[3][2], op[3][2]))
                    walk(op[3])
                    continue
                if op[0] == 'store' and at(op[2]) is not None:
                    seen.setdefault(at(op[2]), set()).add((op[1], None))
                    walk(op[3])
                    continue
                if op[0] == 'call' and 'pieces' not in d.options and len(op[3]) == 3 and op[2][0] == 'sym' and op[3][2][0] == 'c' and at(op[3][0]) is not None and self.w.label(d.program, op[2][1]) == 'memcpy':
                    tables.append((at(op[3][0]), at(op[3][0]) + op[3][2][1]))
                if op[0] == 'call' and len([x for x in op[3] if x[0] == 'ld' and x[1] == 4 and at(x[3]) is not None]) >= 2:
                    # a struct given as it is
                    for x in op[3]:
                        if not (x[0] == 'ld' and at(x[3]) is not None):
                            walk(x)
                    starts.add(min(at(x[3]) for x in op[3] if x[0] == 'ld' and at(x[3]) is not None))
                    continue
                for e in d.inputs(op):
                    walk(e)
            for e in d.next[b][1:]:
                if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels':
                    walk(e)
        for o, size, z in filled:
            for x in range(o, o + size, z):
                if not any(y <= x < y + s[0] or x <= y < x + z for y, v in seen.items() for s in v):
                    seen[x] = {(z, None)}
        rows = {}
        known = set(starts) | {x for cs in indexed.values() for x, _ in cs if x % 4 == 0}
        for key, cs in indexed.items():
            # local[i - 1]
            first = min(x for x, _ in cs)
            for x, z in list(cs):
                if x > first >= 0 and first % 4 == 0:
                    continue        # a field after the first one
                near = [y for y in known if x < y <= x + 8 * (z or 1) and y != x and y >= 4]
                if x % 4 and near and not any(lo < x < hi for lo, hi in tables):
                    self.alias[x] = min(near)
                    cs.discard((x, z))
                    if z:
                        seen.setdefault(min(near), set()).add((z, None))
            if not cs:
                continue
            c = min(x for x, _ in cs)
            c = next((lo for lo, hi in tables if lo <= c < hi), c)
            starts.add(c)
            for x, z in cs:
                if z:
                    seen.setdefault(x, set()).add((z, None))
            z = {z for _, z in cs}
            if len(z) == 1 and None not in z and len(key) == 1 and key[0][0] > min(z) and key[0][0] % min(z) == 0:
                rows[c] = key[0][0] // min(z)
        # an array of structs: which part of one each place is
        self.lines = {}
        if 'lines' not in d.options:
            for key, cs in indexed.items():
                if len(key) != 1 or not cs or any(z is None for _, z in cs):
                    continue
                step, c = key[0][0], min(x for x, _ in cs)
                c = max([x for x in starts if x <= c and c - x < step], default=c)
                made = [x for x in getattr(d.r, 'parts', ()) if x > c and (x - c) % step == 0]
                if step < 4 or step % 2 or not made and len({z for _, z in cs}) == 1 or any(x - c >= step for x, _ in cs):
                    continue
                end = min([x for x in starts if x > c and ((x - c) % step or x not in made)] + [d.spill])
                parts_ = {}
                for o, s in seen.items():
                    if c <= o < end:
                        parts_.setdefault((o - c) % step, set()).update(x[0] for x in s)
                for x, z in cs:
                    parts_.setdefault(x - c, set()).add(z)
                off, fine = 0, end - c >= step
                for o in sorted(parts_):
                    z = parts_[o]
                    if len(z) != 1 or o < off or o - off >= min(z):
                        fine = False
                        break
                    off = o + min(z)
                if fine and off <= step < off + 4:
                    self.lines[c] = (step, {o: min(z) for o, z in parts_.items()})
                    starts -= {x for x in starts if c < x < end}
                    starts.add(c)
        if 'parts' not in d.options:
            starts |= {x for x in getattr(d.r, 'parts', ()) if not any(c < x and (x - c) % self.lines[c][0] == 0 for c in self.lines) and x not in rows and
                       not any(c < x and x < c + 200 for c in rows)}
        code, k = d.code[d.start], 0
        while k < len(code) and k < 4 and code[k][0][0] == 'store' and code[k][0][3] == ('v', frozenset([k])) \
                and code[k][0][2] == (('frame',) if not k else ('+', ('frame',), C(4 * k))):
            k += 1
        if k >= 2:
            for j in range(k):
                if any(x[0] != 4 for o in range(4 * j, 4 * j + 4) for x in seen.get(o, ())):
                    seen.get(4 * j, set()).discard((4, None))
                    if not seen.get(4 * j, 1):
                        del seen[4 * j]
        for o, s in list(seen.items()):
            for z, sign in list(s):
                for big in (4, 2):
                    if big > z and any(x[0] == big for x in seen.get(o + z - big, ())):
                        s.discard((z, sign))
                        break
            if not s:
                del seen[o]
        if k >= 2:
            starts = {x for x in starts if x >= 4 * k} | {0, 4 * k}
            for o in range(1, 4 * k, 2):
                if o in seen and o - 1 not in seen:
                    seen[o - 1] = {(2, None)}
                    del seen[o]
        starts = sorted(x for x in starts if 0 <= x < d.spill and (x in seen or x < 4 * k or not k))
        for lo, hi in zip(starts, starts[1:] + [d.spill]):
            own = {o - lo: s for o, s in seen.items() if lo <= o < hi}
            name = 'local' + (str(lo) if lo else '')
            sizes = {x[0] for s in own.values() for x in s}
            if lo in self.lines:
                step, fs = self.lines[lo]
                n = (hi - lo) // step
                text = ' '.join(f'{TYPE[z, True]} f{o};' for o, z in sorted(fs.items()))
                self.places[lo] = (name, f'struct {{ {text} }} {name}[{n}]', {k * step + o: (f'{name}[{k}].f{o}', z) for k in range(n) for o, z in fs.items()})
                continue
            if len(sizes) > 1 and any(len({x[0] for x in s}) > 1 for s in own.values()) or not sizes:
                self.places[lo] = (name, f'u8 {name}[{hi - lo}]', {})
                continue
            z = min(sizes)
            if len(sizes) == 1 and all(o % z == 0 for o in own):
                n = (hi - lo) // z
                if lo in rows and n >= rows[lo]:
                    m = rows[lo]
                    t = TYPE[z, not (z < 4 and any(False is x[1] for s in own.values() for x in s))]
                    self.places[lo] = (name, f'{t} {name}[{n // m}][{m}]', {o: (f'{name}[{o // z // m}][{o // z % m}]', z) for o in range(0, hi - lo, z)})
                    self.rows[lo] = m
                    continue
                if z == 4 and n == 3:
                    self.places[lo] = (name, f'Vector {name}', {0: (f'{name}.x', 4), 4: (f'{name}.y', 4), 8: (f'{name}.z', 4)})
                    continue
                if z == 2 and n in (3, 4) and max(own) <= 4:
                    self.places[lo] = (name, f'Point {name}', {0: (f'{name}.x', 2), 2: (f'{name}.y', 2), 4: (f'{name}.z', 2)})
                    continue
                t = TYPE[z, False if z < 4 and any(False is x[1] for s in own.values() for x in s) else True]
                self.places[lo] = (name, f'{t} {name}[{n}]', {o: (f'{name}[{o // z}]', z) for o in range(0, hi - lo, z)})
                continue
            fields, at_, pad, text = {}, 0, 0, ''
            for o in sorted(own):
                z = next(iter(own[o]))[0]
                if o < at_:
                    continue
                if o > at_ and (o - at_ >= z or at_ % z):
                    text += f' u8 pad{pad}[{o - at_}];'
                    pad += 1
                text += f' {TYPE[z, True]} f{o};'
                fields[o] = (f'{name}.f{o}', z)
                at_ = o + z
            if hi - lo > at_ and hi - lo - at_ >= 4:
                text += f' u8 pad{pad}[{hi - lo - at_}];'
            self.places[lo] = (name, f'struct {{{text} }} {name}', fields)

    def on_stack(self, e, size=None, sign=None):
        """The text of an address in the frame (size None) or of what is there"""
        o = 0 if e == ('frame',) else e[2][1] if e[0] == '+' and e[1] == ('frame',) and e[2][0] == 'c' else None
        if o is None and size and e[0] == '+':
            sym, const, terms = self.flat(e)
            rest = [x for x in terms if x[1] != ('frame',)]
            lo = self.alias.get(const, max([x for x in self.places if x <= const], default=None))
            if lo not in self.places:
                lo = max([x for x in self.places if x <= const], default=None)
            if sym is None and len(rest) == len(terms) - 1 and lo is not None:
                name, text, fields = self.places[lo]
                t, m = text.split()[0], self.rows.get(lo, 1)
                if lo in self.lines:
                    step, fs = self.lines[lo]
                    o = (const - lo) % step
                    if fs.get(o) == size and all(k % step == 0 for k, _ in rest):
                        return f'{name}[{self.index(rest, step, (const - lo) // step)}].f{o}', TYPE[size, sign is not False]
                    return None
                if text.endswith(']') and t in self.w.types and self.w.types[t][0] == size and (const - lo) % size == 0 and all(k % size == 0 for k, _ in rest):
                    if m == 1:
                        return f'{name}[{self.index(rest, size, (const - lo) // size)}]', t
                    outer, inner = [x for x in rest if x[0] % (m * size) == 0], [x for x in rest if x[0] % (m * size)]
                    c = (const - lo) // size
                    return f'{name}[{self.index(outer, m * size, c // m)}][{self.index(inner, size, c % m)}]', t
            return None
        if o is None:
            return None
        lo = max([x for x in self.places if x <= o], default=None)
        if lo is None:
            return None
        name, text, fields = self.places[lo]
        array = text.endswith(']')
        if size is None:
            if o == lo:
                return name if array else '&' + name
            f = fields.get(o - lo)
            return '&' + f[0] if f else f'(u8 *){"" if array else "&"}{name} + {o - lo}'
        f = fields.get(o - lo)
        if f and f[1] == size:
            return f[0], text.split()[0] if text.split()[0] in self.w.types else {4: 's32', 2: 's16', 1: 's8'}[size]
        for big in (4, 2):
            f = fields.get(o - lo + size - big)
            if f and f[1] == big > size:
                return f'({TYPE[size, sign is not False]}){f[0]}', TYPE[size, sign is not False]
        return None

    def lvalue(self, size, e, sign):
        """(text, type) of the thing of this size at an address"""
        s = self.on_stack(e, size, sign) if self.places else None
        if s:
            return s
        at = self.address(size, e, sign, False)
        if at:
            return at
        return f'*({TYPE[size, sign]} *){self.paren(self.expr(e, 14, True))}', None

    @staticmethod
    def paren(t):
        return t if re.fullmatch(r'&?\w+', t) or t[0] == '(' and t[-1] == ')' and t.count('(') == 1 else f'({t})'

    def address(self, size, e, sign, address):
        w, p = self.w, self.d.program
        sym, const, terms = self.flat(e)
        if sym is not None and const and 'fold' in self.d.options and w.name(p, sym) is None and not w.place(p, sym):
            sym, const = sym + const, 0
        if sym is not None:
            at = w.place(p, sym + const)
            if not at and w.place(p, sym):
                at = None
            if at:
                name, s, off = at
                z = w.struct[s][0]
                single = w.objects[name][1] == 1
                inner = [x for x in terms if x[0] % z]
                outer = [x for x in terms if x[0] % z == 0]
                if not (single and outer):
                    self.externs[name] = f'extern {s} {name}' + ('' if single else f'[{w.objects[name][1]}]')
                    base = name if single else f'{name}[{self.index(outer, z, off // z)}]'
                    if address and off % z == 0 and not inner:
                        return (f'&{name}' if single else f'&{base}' if outer or off else name), s
                    r = self.member(base + '.', s, off % z, inner, size, sign, address)
                    if r:
                        return r
            name = w.label(p, sym)
            if name in w.objects:
                if address:
                    return ('&' + name if w.objects[name][1] == 1 else name, w.objects[name][0]) if not terms and not const else None
                return None
            if name.startswith('sub_') or w.owner(p, sym) and not (w.owner(p, sym) != p and sym in w.names[p]) and sym in w.progs[w.owner(p, sym)].map.functions:
                self.calls.setdefault(name, sym)
                return (name, None) if address and not terms and not const else None
            known = w.known.get(name)
            self.w.votes.setdefault(name, set())
            if known:
                t, count = known
                fz = w.types[t][0] if t in w.types else w.struct[t][0] if t in w.struct else 4
                self.externs[name] = f'extern {t} {name}{"[]" if count else ""}' if t in w.guessed else None
                if address:
                    if not terms and not const:
                        return (name if count else '&' + name), t
                    if count and all(k % fz == 0 for k, _ in terms) and const % fz == 0:
                        return f'&{name}[{self.index(terms, fz, const // fz)}]', t
                    return None
                if t in w.struct:
                    inner = [x for x in terms if x[0] % fz]
                    outer = [x for x in terms if x[0] % fz == 0]
                    if count or not outer and const < fz:
                        return self.member((f'{name}[{self.index(outer, fz, const // fz)}]' if count else name) + '.', t,
                                           const % fz, inner, size, sign)
                    return None
                if count and size == fz and all(k % fz == 0 for k, _ in terms) and const % fz == 0:
                    return f'{name}[{self.index(terms, fz, const // fz)}]', t
                if not count and size == fz and not terms and not const:
                    return name, t
                if not terms and not const:
                    return f'*({TYPE[size, sign]} *){"" if count else "&"}{name}', None
                return None
            v = self.w.votes[name]
            if address:
                v.add('array')
                if not terms and not const:
                    return name, None
                return None
            if terms or const:
                v.add('array')
                if all(k % size == 0 for k, _ in terms) and const % size == 0:
                    v.add((size, sign))
                    t, many = self.voted(name)
                    if w.types.get(t, (0,))[0] == size:
                        return f'{name}[{self.index(terms, size, const // size)}]', t
                return None
            v.add((size, sign))
            t, many = self.voted(name)
            if w.types.get(t, (0,))[0] == size:
                return (name + '[0]' if many else name), t
            return None
        for n, (k, x) in enumerate(terms):
            if k == 1 and x[0] in ('v', 'ld', 'post'):
                t = self.types.get(self.key(x), '') if x[0] != 'ld' else self.lvalue(x[1], x[3], x[2])[1] or '' if x[1] == 4 else ''
                if not t.endswith('*'):
                    continue
                name = self.expr(x, 15)
                s = t[:-1].strip()
                rest = terms[:n] + terms[n + 1:]
                if s not in w.struct:
                    fz = w.types.get(s, (0,))[0]
                    if fz and address and const % fz == 0 and all(q % fz == 0 for q, _ in rest):
                        return f'{name} + {self.index(rest, fz, const // fz)}', s
                    if fz and not address and fz == size and all(q % fz == 0 for q, _ in rest) and const % fz == 0:
                        if not rest and not const:
                            return '*' + name, s
                        return f'{name}[{self.index(rest, fz, const // fz)}]', s
                    return None
                z = w.struct[s][0]
                inner = [q for q in rest if q[0] % z]
                outer = [q for q in rest if q[0] % z == 0]
                if const < 0 or const >= z:
                    outer = outer or [(z, C(0))]
                base = f'{name}[{self.index([q for q in outer if q[1] != C(0)], z, const // z)}]' if outer else name
                if address and const % z == 0 and not inner:
                    return ('&' + base if outer else base), s
                return self.member(base + ('.' if outer else '->'), s, const % z, inner, size, sign, address)
        return None

    def typed(self, e):
        """(size, signed) of an expression's value, or None: an int"""
        if e[0] == 'ext':
            return e[1], e[2]
        if e[0] == 'v':
            t = self.types.get(self.key(e))
            return (self.w.types[t][0], bool(self.w.types[t][1])) if t in self.w.types else None

    def expr(self, e, prec=0, value=False, bits=False):
        """bits: only so many low bytes matter (0: all), so the sign of what is loaded doesn't"""
        t = self._expr(e, bits)
        text, p = t
        return f'({text})' if p < prec else text

    def _expr(self, e, bits=False):
        k = e[0]
        if k == 'c':
            v = e[1]
            if abs(v) >= 0x1000 and (v % 10 or v % 256 == 0):
                return (('-' if v < 0 else '') + '0x%X' % abs(v)).replace('0X', '0x'), 15 if v >= 0 else 14
            return str(v), 15 if v >= 0 else 14
        if k == 'v':
            return self.var(e), 15
        if k == 'put':
            text = self.statement(('store', e[1], e[2], e[3]))[:-1]
            r = re.fullmatch(r'(.*)(\+\+|--)', text)
            return (r[2] + r[1], 14) if r else (text, 1)
        if k == 'post':
            t = self.types.get(self.key(e), '')
            z = e[2]
            if t.endswith(' *'):
                z //= self.w.types[t[:-2]][0] if t[:-2] in self.w.types else self.w.struct[t[:-2]][0] if t[:-2] in self.w.struct else 4
            v = self.var(e[1])
            return (f'{v}++' if z == 1 else f'{v}--' if z == -1 else f'({v} += {z})'), 15
        if k == 'unset':
            return 'unset', 15
        if k in ('sym', 'frame', '+', '*') and (k in ('sym', 'frame') or self.has_base(e)):
            r = self.address(1, e, None, True) if k != 'frame' else None
            if r:
                return r[0], 15 if re.fullmatch(r'\w+', r[0]) else 14 if r[0][0] == '&' else 12
            if k == 'sym' and e[1] in (0x200000, 0x6000000):
                return hex(e[1]), 15
            if k == 'sym' and self.text_at(e[1]):
                return self.text_at(e[1]), 15
            if k == 'sym':
                n = self.w.label(self.d.program, e[1])
                return n, 15
            if k == 'frame':
                return self.on_stack(e) or 'local', 14
            if self.places and self.on_stack(e):
                s = self.on_stack(e)
                return s, 14 if s[0] == '&' else 12
            if k == '+':
                sym, const, terms = self.flat(e)
                if sym is not None or any(q == ('frame',) for _, q in terms):
                    if sym is None:
                        lo = self.alias.get(const, max([x for x in self.places if x <= const], default=min(self.places, default=0)))
                        base = self.places[lo] if lo in self.places else ('local', 'local[]', {})
                        base, const = base[0] if base[1].endswith(']') else '&' + base[0], const - lo
                    else:
                        base = self._expr(('sym', sym), False)[0]
                    rest = [q for q in terms if q[1] != ('frame',)]
                    out = f'(u8 *){base}'
                    z = min([c & -c for c, _ in rest] + [4]) if const % 4 == 0 else 1
                    if rest and z > 1:
                        x = None
                        for c, q in rest:
                            x = mul(q, c // z) if x is None else ('+', x, mul(q, c // z))
                        out += f' + {self.expr(x, 13)} * {z}'
                    elif rest:
                        x = None
                        for c, q in rest:
                            x = mul(q, c) if x is None else ('+', x, mul(q, c))
                        out += ' + ' + self.expr(x, 13)
                    if const:
                        out += f' {"+" if const > 0 else "-"} {abs(const)}'
                    return out, 12
        if k == 'callx':
            return self.call(e[1][1], True), 15
        if k == 'ld':
            old, self.how_read = self.how_read, None if bits and e[1] >= bits else e[2] is None
            text, t = self.lvalue(e[1], e[3], e[2])
            self.how_read = old
            if t and (not bits or e[1] < bits) and e[1] < 4:
                want = e[2] is not False
                s = self.w.types.get(t)
                if s and bool(s[1]) != want:
                    return f'({TYPE[e[1], want]}){text}', 14
            return text, 14 if text[0] in '*(' else 15
        if k == 'ext':
            if self.typed(e[3]) == (e[1], e[2]):
                return self._expr(e[3], bits)
            if e[3][0] == '==' or e[3][0] in NEG:
                return self._expr(e[3])
            return f'({TYPE[e[1], e[2]]}){self.expr(e[3], 14, bits=e[1])}', 14
        if k == 'neg':
            return '-' + self.expr(e[1], 14, bits=bits), 14
        if k == '~':
            return '~' + self.expr(e[1], 14, bits=bits), 14
        if k == '!':
            return '!' + self.expr(e[1], 14), 14
        if k in ('mulh', 'swapw', 'swapb', 'asm', 'odd', 'gbr', 'call', 'param'):
            return f'{k}({", ".join(self.expr(x) if isinstance(x, tuple) else str(x) for x in e[1:])})', 15
        p = PREC[k]
        if k in ('+', '-') and any(x[0] == 'v' and self.types.get(self.key(x), '').endswith(' *') for x in e[1:]):
            f = lambda x: '(s32)' + self.var(x) if x[0] == 'v' and self.types.get(self.key(x), '').endswith(' *') else self.expr(x, 13)
            if e[2][0] == 'c' and e[2][1] < 0 and k == '+':
                return f'{f(e[1])} - {-e[2][1]}', 12
            return f'{f(e[1])} {k} {f(e[2])}', 12
        if k in ('==', '!=') and e[2] == C(0):
            x = e[1]
            if self.boolean:
                z = 1 if 'zero' in self.d.options else 0
                return (self._expr(x, z) if k == '!=' else ('!' + self.expr(x, 14, bits=z), 14))
        if k == '+' and e[2][0] == 'c' and e[2][1] < 0:
            return f'{self.expr(e[1], 12, bits=bits)} - {self.expr(C(-e[2][1]))}', 12
        if k == '+' and 'memory' in self.d.options and e[2][0] == 'ld' and e[1][0] != 'ld':
            e = (k, e[2], e[1])
        o = k.rstrip('u')
        low = bits if k in ('+', '-', '*', '&', '|', '^') else 0
        if k == '&' and e[2][0] == 'c' and 0 <= e[2][1] < 0x8000:
            low = 1 if e[2][1] < 256 or low == 1 else 2
        a = self.expr(e[1], p if p not in MIX else max(p, 12), bits=low)
        if k == '-' and bits == 2 and e[1][0] == '+' and e[1][2][0] == 'c' and e[2][0] != 'c':
            a = f'(s16)({a})'       # or the constant would come last
        b = self.expr(e[2], p + 1 if p not in MIX else max(p, 12) + (e[2][0] != k), bits=low)
        if k in ('|', '&', '^', '-', '*', '%', '/', '<<', '>>'):
            a, b = ('(s32)' + x if re.match(r'&\w|\(u8 \*\)', x) else x if not x.startswith('((u8 *)') else '(s32)' + x for x in (a, b))
        if k.endswith('u'):
            if not (self.small(e[1]) and (o in ('>>', '/') or self.small(e[2]))):
                a = '(u32)' + self.expr(e[1], 14)
        if k == '+' and e[2][0] == '-' and False:
            pass
        return f'{a} {o} {b}', p

    boolean = False

    def small(self, e):
        """Never negative, by its type"""
        if e[0] == 'c':
            return e[1] >= 0
        t = self.typed(e)
        return bool(t and t[0] < 4 and not t[1]) or e[0] == 'ld' and e[1] < 4 and e[2] is False

    def has_base(self, e):
        sym, const, terms = self.flat(e)
        if sym is not None:
            return True
        return any(k == 1 and (x == ('frame',) or x[0] in ('v', 'post') and self.types.get(self.key(x), '').endswith(' *') or
                               x[0] == 'ld' and x[1] == 4 and (self.lvalue(4, x[3], x[2])[1] or '').endswith('*')) for k, x in terms)

    def cond(self, e):
        if e[0] == '&&' or e[0] == '||':
            p = PREC[e[0]]
            sides = []
            for x in e[1:]:
                t = self.cond(x)
                sides.append(f'({t})' if x[0] in ('&&', '||') and x[0] != e[0] else t)
            return f' {e[0]} '.join(sides)
        self.boolean = True
        if e[0] == '==' and e[2] == C(0) and e[1][0] == 'ld' and 'zero' in self.d.options:
            e = ('!', e[1])
        t = self._expr(e, 0 if 'zero' not in self.d.options or e[0] != 'ld' else 1)[0]
        self.boolean = False
        return t

    # statements

    def statements(self, b):
        out = []
        code = self.d.code[b]
        k = 0
        while k < len(code):
            op, a, _ = code[k]
            chain = [op]
            before = code[k - 1][1] if k else 0
            while op[0] == 'store' and k + 1 < len(code) and code[k + 1][0][0] == 'store' and code[k + 1][0][3] == op[3] \
                    and (self.d.loaded.get(code[k + 1][1], 1 << 40) < self.d.loaded.get(code[k][1], 0) or
                         before < self.d.loaded.get(code[k + 1][1], 0) < a) and 'chain' not in self.d.options:
                k += 1
                chain.append(code[k][0])
            if op[0] == 'call' and op[2][0] == 'sym' and 'pieces' not in self.d.options and self.w.label(self.d.program, op[2][1]) == 'memcpy' and len(op[3]) == 3 and op[3][2][0] == 'c' and op[3][1][0] == 'sym':
                text = self.statement(('store', 1, op[3][0], ('block', op[3][2][1], 0, op[3][1])))
                out.append(text if not text.startswith('memcpy') else self.statement(op))
                k += 1
                continue
            if op[0] == 'set' and op[2][0] == 'c' and k + 1 < len(code) and code[k + 1][0][0] == 'set' and code[k + 1][0][2] == op[2] \
                    and self.d.copied.get(code[k + 1][0][1]) == op[1] and 'chain' not in self.d.options:
                self.assigned.add(self.key(('v', frozenset([code[k + 1][0][1]]))))
                out.append(f"{self.var(('v', frozenset([code[k + 1][0][1]])))} = {self.statement(op)}")
                k += 2
                continue
            if op[0] == 'set' and op[2][0] == 'c' and k + 1 < len(code) and code[k + 1][0][0] == 'store' and 'apart3' not in self.d.options and \
                    code[k + 1][0][3] in (('v', frozenset([op[1]])), op[2]) and code[k + 1][0][2][0] == 'sym' and op[1] in self.d.many:
                text = self.statement(op)
                out += [text, self.lvalue(code[k + 1][0][1], code[k + 1][0][2], None)[0] + f' = {self.var(("v", frozenset([op[1]])))};']
                k += 2
                continue
            if len(chain) > 1:
                last = self.statement(chain[0])
                self.storing = True
                for o in chain[1:]:
                    last = self.lvalue(o[1], o[2], None)[0] + ' = ' + last
                self.storing = False
                out.append(last)
            else:
                out.append(self.statement(op))
            k += 1
        return [x for x in out if x]

    def statement(self, op):
        if op[0] == 'store' and op[3][0] == 'block':
            n, z, e = op[3][1:]
            size = n * z or n
            o = 0 if op[2] == ('frame',) else op[2][2][1] if op[2][0] == '+' and op[2][1] == ('frame',) and op[2][2][0] == 'c' else None
            if o in self.places and e[0] == 'sym' and self.own_data(e[1], z == 0) and o not in self.initial:
                text = self.begin(o, e[1], size)
                if text:
                    self.initial[o] = text
                    return ''
            if not z:
                return f'memcpy({self.expr(op[2])}, {self.expr(e)}, {n});'
            return f'{self.whole(op[2], n * z, z)} = {self.whole(e, n * z, z)};'
        if op[0] == 'store':
            size, at, e = op[1:]
            self.storing, self.how_read = True, False if e[0] == 'c' and size == 2 and e[1] >= 0xFF80 else None
            left, t = self.lvalue(size, at, None)
            self.storing = False
            return self.assign(left, ('ld', size, None, at), e, bits=size if size < 4 else 0)
        if op[0] == 'set':
            v = ('v', frozenset([op[1]]))
            k = self.key(v)
            self.assigned.add(k)
            e = op[2]
            t = self.w.types.get(self.types.get(k))
            if e[0] == 'ext' and t and (e[1], e[2]) == (t[0], bool(t[1])):
                e = e[3]
            return self.assign(self.var(v), v, e, bits=t[0] if t and t[0] < 4 else 0)
        used = op[1] in self.used or any(self.d.copied.get(x) == op[1] for x in self.used) or any(self.d.web(x) == self.d.web(op[1]) for x in self.dropped)
        call = self.call(op, used)
        v = ('v', frozenset([op[1]]))
        if used:
            self.assigned.add(self.key(v))
            return f'{self.var(v)} = {call};'
        return call + ';'

    def call(self, op, value=False):
        target, args = op[2], op[3]
        args = args[:next((k for k, x in enumerate(args) if x == ('v', frozenset())), len(args))]
        sig = {}
        if target[0] == 'sym':
            name = self.w.label(self.d.program, target[1])
            own = (self.w.owner(self.d.program, target[1]), target[1])
            if value:
                self.valued.add(name)
            self.calls[name] = target[1]
            sig = self.w.args.get(own, {})
            at = lambda x: x[3][2][1] if x[0] == 'ld' and x[1] == 4 and x[3][0] == '+' and x[3][1] == ('frame',) and x[3][2][0] == 'c' else \
                0 if x[0] == 'ld' and x[1] == 4 and x[3] == ('frame',) else None
            n = 1
            while n < len(args) and at(args[0]) is not None and at(args[n]) == at(args[0]) + 4 * n:
                n += 1
            if n > 1:
                e = ('frame',) if not at(args[0]) else ('+', ('frame',), C(at(args[0])))
                text = self.on_stack(e)
                self.blocks.add((4 * n, 4))
                rest = ', '.join(self.expr(x) for x in args[n:])
                if op[4] in (0, 1):
                    self.my_register.setdefault(name, []).append(op[4])
                return f'{name}(*(Block{4 * n} *){text}{", " if rest else ""}{rest})'
            for k, x in enumerate(args):
                p = self.points(x)
                if p:
                    self.w.seen_args.setdefault(own, {}).setdefault(k, set()).add(p + ' *')
                elif x != C(0):
                    self.w.seen_args.setdefault(own, {}).setdefault(k, set()).add(None)
            if op[4] in (0, 1):
                self.w.by_register.setdefault(name, []).append(op[4])
                self.my_register.setdefault(name, []).append(op[4])
        else:
            name = f'(*({"s32" if value else "void"} (*)()){self.expr(target, 14)})'
            if target[0] == 'ld':
                name = f'(*({"s32" if value else "void"} (**)()){self.paren(self.address_text(target[3]))})'
        return f'{name}({", ".join(self.expr(x, bits={"s16": 2, "u16": 2, "s8": 1, "u8": 1}.get(sig.get(k), 0)) for k, x in enumerate(args))})'

    def address_text(self, e):
        r = self.address(1, e, None, True)
        return r[0] if r else self.expr(e)

    def step(self, same, e):
        """v + 4 with v an int * is v + 1"""
        t = self.types.get(self.key(same), '') if same[0] == 'v' else ''
        if t.endswith(' *') and e[0] == '+' and e[1][0] == 'v' and e[2][0] == 'c':
            z = self.w.types.get(t[:-2], (0,))[0] or self.w.struct.get(t[:-2], (0,))[0]
            if z and e[2][1] % z == 0:
                return ('+', e[1], C(e[2][1] // z))
        return e

    def assign(self, left, same, e, bits):
        if same[0] == 'v' and e[0] == '+' and self.alike(e[1], same):
            e = self.step(same, e)
        if e[0] in ('+', '-', '&', '|', '^', '*', '<<', '>>') and self.alike(e[1], same):
            o = e[0]
            x = e[2]
            if o == '+' and x[0] == 'c':
                if abs(x[1]) == 1:
                    return (f'({left})' if left[0] in '*(' else left) + ('++;' if x[1] > 0 else '--;')
                if x[1] < 0:
                    return f'{left} -= {self.expr(C(-x[1]))};'
            return f'{left} {o}= {self.expr(x, bits=bits)};'
        if e[0] in ('+', '|', '&', '^') and self.alike(e[2], same):
            return f'{left} {e[0]}= {self.expr(e[1], bits=bits)};'
        return f'{left} = {self.expr(e, bits=bits)};'

    def walk_memory(self):
        """Notes how each variable's parts are read and written, for structs of its own (World.guess)"""
        d, w = self.d, self.w

        def note(size, sign, e):
            sym, const, terms = self.flat(e)
            if sym is None or w.place(d.program, sym):
                return
            n = w.label(d.program, sym)
            w.seen_fields.setdefault(n, set()).add((tuple(sorted({abs(k) for k, _ in terms})), const, size, sign))

        def points(size, sign, e):
            for k, x in self.flat(e)[2]:
                if k == 1 and x[0] == 'ld' and x[1] == 4:
                    note(4, ('to', size, sign is not False), x[3])

        def look(e, bits):
            if e[0] == 'ld':
                points(e[1], e[2], e[3])
                note(e[1], None if bits or e[1] == 4 else e[2] is None, e[3])
                look(e[3], False)
                return
            low = bits and e[0] in ('+', '-', '*', '&', '|', '^', 'neg', '~') or e[0] == 'ext' or e[0] == '&' and e[2][0] == 'c'
            for x in kids(e):
                look(x, low)
        for b in d.order:
            for op, _, _ in d.code[b]:
                if op[0] == 'store':
                    note(op[1], False if op[3][0] == 'c' and op[1] == 2 and op[3][1] >= 0xFF80 else None, op[2])
                    points(op[1], None, op[2])
                    look(op[2], False)
                    look(op[3], op[1] < 4)
                elif op[0] == 'call':
                    for x in op[3]:
                        look(x, False)
                        sym, const, terms = self.flat(x)
                        if sym is not None and terms and not w.place(d.program, sym):
                            w.seen_fields.setdefault(w.label(d.program, sym), set()).add((tuple(sorted({abs(k) for k, _ in terms})), const, 0, None))
                else:
                    look(op[2], False)
            for e in d.next[b][1:]:
                if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels':
                    look(e, False)

    def alike(self, a, b):
        if a[0] == 'v' and b[0] == 'v':
            return self.key(a) == self.key(b)
        if a[0] == 'ld' and b[0] == 'ld':
            return a[1] == b[1] and a[3] == b[3]
        return a[0] == 'ext' and b[0] != 'ext' and self.alike(a[3], b)

    # blocks to if, while, for, switch

    def collapse(self):
        """&& and ||; empty blocks away"""
        d = self.d

        def thread(b, seen=()):
            while b in d.code and not d.code[b] and d.next[b][0] == 'go' and d.next[b][1] in d.code and d.next[b][1] != b and b not in seen:
                seen = seen + (b,)
                b = d.next[b][1]
            return b
        # ends that are the same: the last one
        last = {}
        for b in d.order:
            if not d.code[b] and d.next[b][0] == 'ret' and d.next[b][1] and d.next[b][1][0] == 'c':
                last[repr(d.next[b])] = b
        for b in list(d.order):
            n = d.next[b]
            to = {x: last[repr(d.next[x])] for x in self.succ(b) if not d.code[x] and repr(d.next[x]) in last}
            if to:
                d.next[b] = tuple([to.get(y, y) for y in x] if isinstance(x, list) else to.get(x, x) if isinstance(x, (int, float)) and not isinstance(x, bool) else x for x in n)
        if 'ifs' not in d.options:
            self.trees(thread)
        if 'sinks' not in d.options:
            self.sink()
        if 'chosen' not in d.options:
            self.chosen()
        change = True
        while change:
            change = False
            for b in d.order:
                n = d.next[b]
                if n[0] == 'go' and thread(n[1]) != n[1]:
                    d.next[b] = ('go', thread(n[1]))
                    change = True
                elif n[0] == 'if':
                    t, f = thread(n[2]), thread(n[3])
                    if (t, f) != n[2:4]:
                        d.next[b] = ('if', n[1], t, f, n[4])
                        change = True
                    if n[1] is not None:
                        # the condition as it is for n[2]
                        d.next[b] = ('if', None, t, f, n[4] if n[1] else neg_cond(n[4]))
                elif n[0] == 'switch':
                    x = [thread(x) for x in n[1]]
                    if x != n[1] or len(n) > 4 and thread(n[4]) != n[4]:
                        d.next[b] = ('switch', x, n[2]) + n[3:4] + tuple(thread(x) for x in n[4:])
                        change = True
            self.reach()
            preds = self.preds()
            for b in list(d.order):
                if b not in d.code:
                    continue
                n = d.next[b]
                if n[0] == 'go' and n[1] != d.start and n[1] != b and len(preds[n[1]]) == 1:
                    c = n[1]
                    d.code[b] = d.code[b] + d.code[c]
                    d.last[b] = d.last[c]
                    d.next[b] = d.next[c]
                    del d.code[c]
                    d.order.remove(c)
                    change = True
                    break
                if n[0] == 'if' and n[4][0] in ('>u', '<=u') and n[4][2][0] == 'c':
                    c, other = (n[3], n[2]) if n[4][0] == '>u' else (n[2], n[3])
                    m = d.next.get(c)
                    if c in d.code and not d.code[c] and m[0] == 'switch' and len(m) == 4 and len(preds[c]) == 1 and len(m[1]) == n[4][2][1] + 1 \
                            and self.d.same([m[3], n[4][1]]):
                        d.next[b] = m + (other,)
                        d.order.remove(c)
                        del d.code[c]
                        change = True
                        break
                if n[0] != 'if' or n[2] == n[3]:
                    if n[0] == 'if':
                        d.next[b] = ('go', n[2])
                        change = True
                    continue
                for way in (2, 3):
                    c, other = n[way], n[5 - way]
                    if c == b or c not in d.code or d.code[c] or len(preds[c]) != 1 or d.next[c][0] != 'if':
                        continue
                    m = d.next[c]
                    if other not in m[2:4]:
                        continue
                    first = n[4] if way == 2 else neg_cond(n[4])      # true: go on to c
                    if m[2] == other:
                        e = ('||', self.negate(first), m[4])
                        d.next[b] = ('if', None, m[2], m[3], e)
                    else:
                        e = ('&&', first, m[4])
                        d.next[b] = ('if', None, m[2], m[3], e)
                    d.order.remove(c)
                    del d.code[c]
                    change = True
                    break
                if change:
                    break

    COMPARE = {'==': lambda a, b: a == b, '!=': lambda a, b: a != b, '<': lambda a, b: a < b, '>': lambda a, b: a > b,
               '<=': lambda a, b: a <= b, '>=': lambda a, b: a >= b}

    def trees(self, thread):
        """Tests of one value against several constants, one right after the other, and then what they lead to: a switch"""
        d = self.d
        preds = self.preds()

        def test(b):
            n = d.next.get(b)
            if n and n[0] == 'if' and n[4][0].rstrip('u') in self.COMPARE and n[4][2][0] == 'c' and n[4][1][0] != 'c':
                return n[4][0], n[4][1], n[4][2][1], (thread(n[2]), thread(n[3])) if n[1] in (None, True) else (thread(n[3]), thread(n[2]))
        for b in list(d.order):
            if b not in d.code or not test(b):
                continue
            value = test(b)[1]
            nodes, todo = [b], list(test(b)[3])
            while todo:
                x = todo.pop()
                t = test(x)
                if x in nodes or not t or d.code[x] or t[1] != value or len(preds.get(x, ())) != 1:
                    continue
                nodes.append(x)
                todo += t[3]
            equal = {}
            for x in nodes:
                o, _, c, (yes, no) = test(x)
                if o in ('==', '!='):
                    equal[c] = yes if o == '==' else no
            if 'ranges' not in d.options and self.ranges(b, nodes, equal, test):
                preds = self.preds()
                continue
            if len(equal) < 2 or len(set(equal.values())) < 2:
                continue
            after = [y for x in nodes for y in test(x)[3] if y not in nodes]
            if len(nodes) != len(equal) + len([x for x in nodes if test(x)[0] not in ('==', '!=')]) or min(set(equal.values())) < max(nodes) or \
                    any(min(nodes) < y < max(nodes) for y in after):
                continue

            def walk(v):
                x = b
                while x in nodes:
                    o, _, c, ways = test(x)
                    u, w = (v & 0xFFFFFFFF, c & 0xFFFFFFFF) if o.endswith('u') else (v, c)
                    x = ways[0 if self.COMPARE[o.rstrip('u')](u, w) else 1]
                return x
            cs = {test(x)[2] for x in nodes}
            others = {walk(v) for c in cs for v in (c - 1, c + 1) if v not in equal} | {walk(max(cs) + 1), walk(min(cs) - 1)}
            if len(others) != 1:
                continue
            default = others.pop()
            labels = tuple(sorted(equal))
            d.next[b] = ('switch', [walk(v) for v in labels], ('labels', labels), value, default)
            for x in nodes[1:]:
                d.order.remove(x)
                del d.code[x]
            preds = self.preds()

    def chosen(self):
        """x = y; switch (x): switch (y), if x is not used again"""
        d = self.d
        for b in d.order:
            n = d.next[b]
            if n[0] == 'switch' and len(n) > 3 and n[3][0] == 'v' and d.code[b]:
                op = d.code[b][-1][0]
                if op[0] != 'set' or op[1] not in n[3][1] or op[2][0] != 'ld':
                    continue
                used = sum(1 for x in d.order for p, _, _ in d.code[x] for e in d.inputs(p) for v in parts(e, 'v') if op[1] in v[1])
                used += sum(1 for x in d.order for e in d.next[x][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels' for v in parts(e, 'v') if op[1] in v[1])
                if used == 1:
                    d.code[b] = d.code[b][:-1]
                    d.next[b] = n[:3] + (op[2],) + n[4:]

    def sink(self):
        """if (c) v = x; else v = y; *p = v: the store is written in both"""
        d = self.d
        change = True
        while change:
            change = False
            preds = self.preds()
            for b in list(d.order):
                ps = preds.get(b, ())
                if len(ps) < 2 or any(p >= b or d.next[p][0] != 'go' or not d.code[p] for p in ps) or not d.code[b]:
                    continue
                op = d.code[b][0][0]
                if op[0] != 'store' or op[3][0] != 'v' or not all(d.code[p][-1][0][0] == 'set' and d.code[p][-1][0][1] in op[3][1] for p in ps):
                    continue
                if not all(d.code[p][-1][0][2][0] == 'ld' for p in ps) and 'sink' not in d.options:
                    continue
                used = sum(1 for x in d.order for q, _, _ in d.code[x] for e in d.inputs(q) for v in parts(e, 'v') if v[1] & op[3][1])
                used += sum(1 for x in d.order for e in d.next[x][1:] if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels' for v in parts(e, 'v') if v[1] & op[3][1])
                if used != 1 or any(d.code[p][-1][0][1] in v[1] for p in ps for v in parts(op[2], 'v')):
                    continue
                for p in ps:
                    s = d.code[p][-1]
                    d.code[p][-1] = (('store', op[1], op[2], s[0][2]),) + tuple(s[1:])
                del d.code[b][0]
                change = True

    def ranges(self, b, nodes, equal, test):
        """case 1: case 2: next to each other are one test of the range"""
        d = self.d
        if not equal or len(nodes) < 3 or len(nodes) == len(equal):
            return False
        cs = {test(x)[2] for x in nodes}
        if max(cs) - min(cs) > 40:
            return False
        narrow = test(b)[1]
        low = 0 if narrow[0] == 'ld' and narrow[1] < 4 and narrow[2] is False else None

        def walk(v):
            x = b
            while x in nodes:
                o, _, c, ways = test(x)
                u, w = (v & 0xFFFFFFFF, c & 0xFFFFFFFF) if o.endswith('u') else (v, c)
                x = ways[0 if self.COMPARE[o.rstrip('u')](u, w) else 1]
            return x
        default = walk(max(cs) + 1)
        if low is None and walk(min(cs) - 1) != default:
            return False
        labels = [v for v in range(min(cs) - 1, max(cs) + 2) if walk(v) != default and (low is None or v >= low)]
        runs = [v for v in labels if v + 1 in labels and walk(v) == walk(v + 1)]
        if not runs or len({walk(v) for v in labels}) < 2:
            return False
        d.next[b] = ('switch', [walk(v) for v in labels], ('labels', tuple(labels)), test(b)[1], default)
        for x in nodes[1:]:
            d.order.remove(x)
            del d.code[x]
        return True

    def negate(self, e):
        if e[0] == '&&':
            return ('||', self.negate(e[1]), self.negate(e[2]))
        if e[0] == '||':
            return ('&&', self.negate(e[1]), self.negate(e[2]))
        return neg_cond(e)

    def reach(self):
        d = self.d
        seen, todo = {d.start}, [d.start]
        while todo:
            for y in self.succ(todo.pop()):
                if y not in seen:
                    seen.add(y)
                    todo.append(y)
        for b in d.order:
            if b not in seen:
                d.code.pop(b, None)
        d.order = [b for b in d.order if b in seen]

    def succ(self, b):
        n = self.d.next[b]
        out = [n[1]] if n[0] == 'go' else list(n[2:4]) if n[0] == 'if' else list(dict.fromkeys(list(n[1]) + list(n[4:]))) if n[0] == 'switch' else []
        return [x for x in out if x in self.d.code]

    def preds(self):
        p = {b: [] for b in self.d.order}
        for b in self.d.order:
            for x in self.succ(b):
                p[x].append(b)
        return p

    def dominators(self, order, succ, start):
        preds = {b: [] for b in order}
        for b in order:
            for x in succ(b):
                if x in preds:
                    preds[x].append(b)
        full = set(order)
        dom = {b: set(full) for b in order}
        dom[start] = {start}
        change = True
        while change:
            change = False
            for b in order:
                if b == start:
                    continue
                s = None
                for p in preds[b]:
                    s = set(dom[p]) if s is None else s & dom[p]
                s = (s or set()) | {b}
                if s != dom[b]:
                    dom[b] = s
                    change = True
        return dom

    def text(self):
        d = self.d
        self.used = set()
        for b in d.order:
            for op, _, _ in d.code[b]:
                for e in d.inputs(op):
                    for v in parts(e, 'v'):
                        self.used |= v[1]
            for e in d.next[b][1:]:
                if isinstance(e, tuple) and e and isinstance(e[0], str) and e[0] != 'labels':
                    for v in parts(e, 'v'):
                        self.used |= v[1]
        self.assigned = set(self.assigned_too)
        self.dom = self.dominators(d.order, self.succ, d.start)
        end = 'end'
        back = {b: [] for b in d.order + [end]}
        for b in d.order:
            for x in self.succ(b) or [end]:
                back[x].append(b)
        # every block must get to the end
        reach, todo = {end}, [end]
        while todo:
            for y in back[todo.pop()]:
                if y not in reach:
                    reach.add(y)
                    todo.append(y)
        order = [end] + [b for b in reversed(d.order)]
        self.dropped = self.used - {op[1] for b in d.order for op, _, _ in d.code[b] if op[0] in ('set', 'call')} - set(range(d.n))
        self.pdom = self.dominators(order, lambda b: back[b], end)
        self.loops = {}
        for b in d.order:
            for h in self.succ(b):
                if h in self.dom[b]:
                    body = self.loops.setdefault(h, {h})
                    todo = [b]
                    while todo:
                        x = todo.pop()
                        if x not in body:
                            body.add(x)
                            todo += [y for y in back[x]]
        self.done, self.labels = set(), set()
        out = self.region(d.start, None, None, None, 1)
        while out and out[-1].strip() == 'return;' and out[-1].startswith('    return'):
            out.pop()
        out = [x for x in out if not (re.match(r'L_\w+:', x) and x.split(':')[0] not in self.labels)]
        out = [x for x in out if not re.fullmatch(r' *\w+ = unset;', x)]
        ret = 's32' if d.value else 'void'
        for k, v in self.vars.items():
            if k not in self.assigned and k not in self.params and k in self.types and any(re.search(r'\b%s\b' % v, x) for x in out):
                self.assigned.add(k)
        head = f'{ret} {self.name}({"Given_" + self.name + " " + self.given + (", " if self.params else "") if self.given else ""}{", ".join(self.decl(self.types[k], self.vars[k]) for k in self.params) or ("" if self.given else "void")})\n{{\n'
        kinds = {}
        for k in sorted(self.assigned):
            if k not in self.params:
                kinds.setdefault(self.types[k], []).append(self.vars[k])
        for t, v in kinds.items():
            head += '    ' + (t[:-2] + ' ' + ', '.join('*' + x for x in v) if t.endswith(' *') else t + ' ' + ', '.join(v)) + ';\n'
        if d.taken:
            head += ''.join(f'    {self.initial.get(o, x[1])};\n' for o, x in self.places.items() if x[0] != self.given)
        elif d.r.frame and not any(isinstance(x.reg, str) and x.reg[0] == 's' for x in d.defs):
            head += f'    {"Point unused" if d.r.frame == 8 else "Vector unused" if d.r.frame == 12 else "s32 unused[%d]" % (d.r.frame // 4)};\n'
        self.returns_value = d.value
        return head + ('\n' if kinds or d.taken else '') + '\n'.join(out) + '\n}\n'

    @staticmethod
    def decl(t, n):
        return t + n if t.endswith('*') else f'{t} {n}'

    def ipdom(self, b):
        s = self.pdom[b] - {b}
        best = None
        for x in s:
            if best is None or len(self.pdom[x]) > len(self.pdom[best]):
                best = x
        return best

    def region(self, b, stop, brk, cont, depth):
        """The statements from b until stop; brk and cont: where break and continue go"""
        d, out, ind = self.d, [], '    ' * depth
        while b is not None and b != 'end':
            first, self.inside = b == self.inside, None
            if first:
                pass
            elif b == stop:
                break
            elif b == brk:
                return out + [ind + 'break;']
            elif b == cont:
                return out + [ind + 'continue;']
            elif b in self.done:
                n = d.next[b]
                if n[0] == 'ret' and len(d.code[b]) <= 2:
                    for op, _, _ in d.code[b]:
                        out.append(ind + self.statement(op))
                    return out + [ind + (f'return {self.expr(n[1])};' if n[1] else 'return;')]
                if n[0] == 'go' and len(d.code[b]) <= 4 and 'tails' not in d.options and b not in self.loops and n[1] not in self.loops:
                    out += [ind + x for x in self.statements(b)]
                    b = n[1]
                    continue
                again = self.few(b, {stop, brk, cont, None, 'end'}) if 'tails' not in d.options else None
                if again:
                    # the compiler puts the same ends together: written in both
                    self.done -= again
                    out += self.region(b, stop, brk, cont, depth)
                    self.done |= again
                    return out
                l = 'L_%X' % int(b)
                self.labels.add(l)
                return out + [f'{ind}goto {l};']
            if b in self.loops and not first:
                text, b = self.loop(b, stop, depth)
                out += text
                continue
            self.done.add(b)
            out.append('L_%X:' % int(b))
            out += [ind + x for x in self.statements(b)]
            n = d.next[b]
            if n[0] == 'ret':
                return out + [ind + (f'return {self.expr(n[1])};' if n[1] else 'return;')]
            if n[0] == 'go':
                b = n[1]
                continue
            if n[0] == 'if':
                text, b = self.choice(b, n, stop, brk, cont, depth)
                out += text
                continue
            # switch
            join = self.ipdom(b)
            if 'meeting' not in d.options:
                join = self.meeting(b, join, {stop, brk, cont, None, 'end'}) if stop is None or join != stop else join
            if join in (None, 'end'):
                # the last end that more than one case gets to
                into = [self.from_here(t) for t in set(self.succ(b))]
                ends = [x for x in d.order if d.next[x][0] == 'ret' and x not in self.done and sum(1 for s in into if x in s) > 1]
                if ends:
                    join = max(ends)
                    if len(n) > 4 and n[4] != join and not d.code[n[4]] and d.next[n[4]] == d.next[join] and not d.code[join]:
                        n = n[:4] + (join,)
            out.append(f'{ind}switch ({self.expr(n[3]) if len(n) > 3 else "?"}) {{')
            cases = {}
            for k, t in enumerate(n[1]):
                cases.setdefault(t, []).append(n[2][1][k] if isinstance(n[2], tuple) else k)
            if len(n) > 4:
                if n[4] in cases:
                    for k in cases[n[4]]:
                        cases[n[4]] = []
                if n[4] != join:
                    cases.setdefault(n[4], []).append('default')
                elif n[4] in cases:
                    del cases[n[4]]
            for t in sorted(cases):
                for k in cases[t]:
                    out.append(f'{ind}case {k}:' if k != 'default' else f'{ind}default:')
                if t == join:
                    out.append(f'{ind}    break;')
                    continue
                text = self.region(t, join, None, cont, depth + 1)
                out += text
                if not text or not re.match(r'\s*(return|goto|continue)\b', text[-1]):
                    out.append(f'{ind}    break;')
            out.append(ind + '}')
            b = join
        return out

    def from_here(self, b):
        seen, todo = {b}, [b]
        while todo:
            for y in self.succ(todo.pop()):
                if y not in seen:
                    seen.add(y)
                    todo.append(y)
        return seen

    def few(self, b, ends):
        """The blocks from b to one of the ends, if they are few and do little"""
        seen, todo, ops = set(), [b], 0
        while todo:
            x = todo.pop()
            if x in ends or x in seen:
                continue
            n = self.d.next[x]
            if x in self.loops or n[0] == 'switch' or len(seen) > 6 or x not in self.done:
                return None
            seen.add(x)
            ops += len(self.d.code[x])
            todo += [n[1]] if n[0] == 'go' else list(n[2:4]) if n[0] == 'if' else []
        return seen if ops <= 6 else None

    def meeting(self, b, join, ends):
        """Where the cases of a switch come together, if some of them return instead"""
        def reach(t):
            seen, todo = set(), [t]
            while todo:
                x = todo.pop()
                if x not in seen and x not in ends:
                    seen.add(x)
                    todo += self.succ(x)
            return seen
        into = [reach(t) for t in set(self.succ(b))]
        if len(into) < 2:
            return join
        both = [x for x in self.d.order if x not in self.done and x not in self.loops and all(x in s for s in into) and b in self.dom[x]]
        if not both:
            return join
        return max(both, key=lambda x: (len(reach(x)), -x))

    inside = None

    def switch_value(self, b):
        """What the jump table is read with"""
        for op, _, st in reversed(self.d.code[b]):
            pass
        v = getattr(self.d, 'switched', {}).get(b)
        return self.expr(v) if v else '?'

    def choice(self, b, n, stop, brk, cont, depth):
        ind = '    ' * depth
        t, f, c = n[2], n[3], n[4]
        if brk is not None and brk in (t, f) and brk != stop:
            if f == brk:
                t, f, c = f, t, self.negate(c)
            return [f'{ind}if ({self.cond(c)})', ind + '    break;'], f
        join = self.ipdom(b)
        if join is None:
            join = 'end'
        # the arm that comes first in memory is the one after the condition
        if join == f or t < f and join != t:
            t, f, c = f, t, self.negate(c)
        # now f is the way the code falls into: `if (not c) {f} else {t}`
        yes, no, c = f, t, self.negate(c)
        if join == 'end' and stop is not None:
            join2 = stop
        else:
            join2 = join
        a = self.region(yes, join2, brk, cont, depth + 1) if yes != join2 else []
        ends = a and re.match(r'\s*(return|goto|break|continue)\b', a[-1])
        if no == join2:
            return self.braced(f'{ind}if ({self.cond(c)})', a), (join2 if join2 != 'end' else None)
        if ends and 'flip' in self.d.options and no not in (brk, cont, stop):
            z = self.region(no, join2, brk, cont, depth + 1)
            if len(z) and re.match(r'\s*(return|goto|break|continue)\b', z[-1]):
                return self.braced(f'{ind}if ({self.cond(self.negate(c))})', z) + [x[4:] if x.startswith('    ') else x for x in a], None
            return self.braced(f'{ind}if ({self.cond(c)})', a) + [x[4:] if x.startswith('    ') else x for x in z], (join2 if join2 != 'end' else None)
        if ends:
            return self.braced(f'{ind}if ({self.cond(c)})', a), no
        z = self.region(no, join2, brk, cont, depth + 1)
        out = self.braced(f'{ind}if ({self.cond(c)})', a)
        if len(z) and z[0].startswith('L_') and len(z) > 1 and re.match(r'\s*if ', z[1]) and self.whole_if(z[1:], depth + 1):
            rest = [x[4:] if x.startswith('    ') else x for x in z[1:]]
            tail = [f'{ind}else {rest[0].strip()}'] + rest[1:]
        else:
            tail = self.braced(f'{ind}else', z)
        if out[-1] == ind + '}':
            out[-1] = ind + '} ' + tail[0].strip()
            tail = tail[1:]
        return out + tail, (join2 if join2 != 'end' else None)

    def whole_if(self, z, depth):
        ind = '    ' * depth
        for x in z[1:]:
            if x.startswith(ind) and x[len(ind)] not in ' }' and not x[len(ind):].startswith('else'):
                return False
        return sum(1 for x in z if x.startswith(ind + 'if ')) == 1

    def braced(self, head, body):
        if len([x for x in body if not x.startswith('L_')]) == 1:
            return [head] + body
        return [head + ' {'] + body + [head[:len(head) - len(head.lstrip())] + '}']

    def loop(self, h, stop, depth):
        d, ind = self.d, '    ' * depth
        body = self.loops[h]
        exits = [x for b in sorted(body) for x in self.succ(b) if x not in body]
        latches = [b for b in body if h in self.succ(b)]
        follow = None
        n = d.next[latches[0]] if len(latches) == 1 else None
        if n and n[0] == 'if':
            follow = n[3] if n[2] == h else n[2]
        elif exits:
            follow = max(set(exits), key=lambda x: (exits.count(x), x))
        latch = latches[0] if len(latches) == 1 else None
        if latch is not None and n[0] == 'if' and follow not in body:
            c = n[4] if n[2] == h else self.negate(n[4])
            if latch == h:
                self.done.add(h)
                text = [ind + '    ' + x for x in self.statements(h)]
            else:
                self.inside = h
                text = self.region(h, latch, follow, latch, depth + 1)
                text += ['L_%X:' % int(latch)] if 'L_%X' % int(latch) in self.labels else []
                text += [ind + '    ' + x for x in self.statements(latch)]
                self.done.add(latch)
            return [ind + 'do {'] + text + [f'{ind}}} while ({self.cond(c)});'], follow
        self.inside = h
        text = self.region(h, None, follow, h, depth + 1)
        if text and text[-1].strip() == 'continue;':
            text.pop()
        return [ind + 'for (;;) {'] + text + [ind + '}'], follow


def less(x):
    return x[4:] if x.startswith('    ') else x


def initials(lines):
    """local.x = 1; local.y = 2; ... at the start, all of it: Vector local = { 1, 2, 3 };"""
    k = next((k for k, x in enumerate(lines) if x == '{'), None)
    if k is None:
        return
    decls, j = {}, k + 1
    while j < len(lines) and re.match(r'    (struct \{.*\}|\w+) [^=]*;$', lines[j]):
        r = re.fullmatch(r'    (struct \{(.*)\}|\w+) (local\d*)((?:\[\d+\])*);', lines[j])
        if r:
            dims = [int(x) for x in re.findall(r'\d+', r[4])]
            fields = ['.' + x for x in re.findall(r'\w+ (\w+);', r[2])] if r[2] else ['.x', '.y', '.z'] if r[1] in ('Vector', 'Point', 'Angles') else ['']
            if 'pad' not in (r[2] or ''):
                want = ['']
                for n in dims:
                    want = [w + f'[{i}]' for w in want for i in range(n)]
                if len(want) < 200:
                    decls[r[3]] = (j, [r[3] + w + f for w in want for f in fields], dims, len(fields))
        j += 1
    while j < len(lines) and not lines[j]:
        j += 1
    given, at = {}, j
    while at < len(lines):
        r = re.fullmatch(r'    (local\d*)(\S*) = ([^;=(]*);', lines[at])
        if not r or r[1] not in decls or r[1] + r[2] not in decls[r[1]][1] or re.search(r'\b(a\d|v\d+|local\d*)\b', r[3]) or '[' in r[3]:
            break
        given.setdefault(r[1], {})[r[1] + r[2]] = r[3]
        at += 1
    left = []
    for n, v in given.items():
        line, want, dims, f = decls[n]
        if list(v) != [w for w in want if w in v] or len(v) < len(want) and any(w in v for w in want[len(v):]) or len(v) < 2:
            left.append(n)
            continue
        vs = [v[w] for w in want if w in v]
        for size in [f] * (f > 1 and bool(dims)) + [d for d in dims[:0:-1]]:
            vs = ['{ ' + ', '.join(vs[i:i + size]) + ' }' for i in range(0, len(vs), size)]
        lines[line] = lines[line][:-1] + ' = { ' + ', '.join(vs) + ' };'
    lines[j:at] = [x for x in lines[j:at] if x.split('=')[0].strip().split('.')[0].split('[')[0] in left]


def tidy(text, ways=()):
    """do-while with a count to for"""
    lines = text.split('\n')
    if 'initials' not in ways:
        initials(lines)
    k = 0
    while k < len(lines):
        r = re.match(r'( *)do \{$', lines[k])
        if r:
            ind = r[1]
            end = next(j for j in range(k + 1, len(lines)) if lines[j].startswith(ind + '} while ('))
            c = lines[end][len(ind) + 9:-2]
            step = lines[end - 1].strip()
            g = re.match(r'(\w+)(\+\+|--| \+= \S+| -= \S+);$', step)
            if g and end > k + 2 and re.search(r'\b%s\b' % g[1], c):
                v = g[1]
                start = None
                for j in range(k - 1, max(-1, k - 8), -1):
                    s = re.fullmatch(r'%s(%s = [^;]*);' % (ind, v), lines[j])
                    if s:
                        between = '\n'.join(lines[j + 1:k])
                        if v not in re.findall(r'\w+', between) and not re.search(r'[{}]|\b(if|else)\b', between):
                            try:        # a first test that is always true is left out by the compiler
                                sure = eval(re.sub(r'\b%s\b' % v, s[1].split(' = ', 1)[1], c), {})
                            except Exception:
                                sure = False
                            if sure:
                                start = j
                                early = bool(between.strip())
                        break
                    if re.search(r'[{}]|^L_', lines[j]):
                        break
                guard = None
                if start is None:
                    # if (0 < n) do ... : a for whose first test isn't known
                    pass
                body = lines[k + 1:end - 1]
                if any(re.match(r'\s*continue;', x) for x in body):
                    pass
                if start is None and 'for' in ways:
                    k += 1
                    continue
                if start is not None and early and 'inits' not in ways:
                    head = f'{ind}for (/**/; {c}; {step[:-1]}) {{'
                    start = None
                else:
                    head = f'{ind}for ({lines[start].strip()[:-1] if start is not None else ""}; {c}; {step[:-1]}) {{'
                lines[k:end + 1] = [head] + body + [ind + '}']
                if start is not None:
                    del lines[start]
                    k -= 1
        k += 1
    if 'absolute' not in ways:
        # x = a; if (a < 0) x = -a; y = the high half of x: y = (a >= 0 ? a : -a) >> 16
        # x = E; if (x < 0) x = -x; and x used once
        k = 0
        while k + 3 < len(lines):
            m = re.fullmatch(r'( *)(\w+) = (.*);', lines[k])
            if m and lines[k + 1:k + 3] == [f'{m[1]}if ({m[2]} < 0)', f'{m[1]}    {m[2]} = -{m[2]};'] and '(' not in m[3] and '=' not in m[3] and \
                    len(re.findall(r'\b%s\b' % m[2], '\n'.join(x for x in lines if not re.match(r'    (s32|u32|s16|u16|s8|u8) [^=]*;$', x)))) == 5 and \
                    len(re.findall(r'\b%s\b' % m[2], lines[k + 3])) == 1 and not re.match(r' *(do|while|for|if)\b', lines[k + 3]):
                minus = f'-({m[3]})' if ' ' in re.sub(r'\[[^][]*\]', '', m[3]) else '-' + m[3]
                a = f'{m[3]} >= 0 ? {m[3]} : {minus}'
                lines[k:k + 4] = [re.sub(r'\b%s\b' % m[2], lambda _: a if lines[k + 3].endswith(f' = {m[2]};') else f'({a})', lines[k + 3])]
            k += 1
        k = 0
        while k + 3 < len(lines):
            m = re.fullmatch(r'( *)(\w+) = (\w+);', lines[k])
            if m and lines[k + 1:k + 3] == [f'{m[1]}if ({m[3]} < 0)', f'{m[1]}    {m[2]} = -{m[3]};']:
                v, a = m[2], f'({m[3]} >= 0 ? {m[3]} : -{m[3]})'
                n = len(re.findall(r'\b%s\b' % v, '\n'.join(x for x in lines if not re.match(r'    (s32|u32|s16|u16|s8|u8) [^=]*;$', x))))
                if n == 3 and len(re.findall(r'\b%s\b' % v, lines[k + 3])) == 1 and not re.match(r' *(do|while|for)\b', lines[k + 3]):
                    h = re.fullmatch(r' *(\w+) = swapw\(%s\);' % v, lines[k + 3])
                    if h:
                        lines[k:k + 4] = [f'{m[1]}{h[1]} = {a} >> 16;']
                        for j, x in enumerate(lines):
                            d = re.fullmatch(r'    s16 ((?:\w+, )*\w+);', x)
                            if d and h[1] in d[1].split(', '):
                                left = [y for y in d[1].split(', ') if y != h[1]]
                                lines[j:j + 1] = [f'    s32 {h[1]};'] + ([f'    s16 {", ".join(left)};'] if left else [])
                                k += len([1 for _ in lines[j:j + 1]]) if left else 0
                                break
                    else:
                        lines[k:k + 4] = [re.sub(r'\b%s\b' % v, lambda _: a, lines[k + 3])]
                else:
                    lines[k:k + 3] = [f'{m[1]}{v} = {a[1:-1]};']
            k += 1
    if 'choose' in ways:
        # x = a; if (c) x = b: x = c ? b : a
        k = 0
        while k + 2 < len(lines):
            m = re.fullmatch(r'( *)(\w+) = ([^=]*);', lines[k])
            r = m and re.fullmatch(r'%sif \((.*)\)' % m[1], lines[k + 1])
            a = r and re.fullmatch(r'%s    %s = ([^=]*);' % (m[1], m[2]), lines[k + 2])
            if a and not re.search(r'\b%s\b' % m[2], r[1]) and not (k + 3 < len(lines) and lines[k + 3] == m[1] + 'else'):
                lines[k:k + 3] = [f'{m[1]}{m[2]} = {r[1]} ? {a[1]} : {m[3]};']
            k += 1
    if 'ternary' not in ways:
        k = 0
        while k + 4 < len(lines):
            r = re.fullmatch(r'( *)if \((.*)\)', lines[k])
            a = r and re.fullmatch(r'%s    (\w+) = (.*);' % r[1], lines[k + 1])
            z = a and lines[k + 2] == r[1] + 'else' and re.fullmatch(r'%s    %s = (.*);' % (r[1], a[1]), lines[k + 3])
            if z and len(re.findall(r'\b%s\b' % a[1], '\n'.join(x for x in lines if not re.match(r'    (s32|u32|s16|u16|s8|u8) [^=]*;$', x)))) == 3 \
                    and re.search(r'\b%s\b' % a[1], lines[k + 4]) and not re.match(r' *(do|while|for)\b', lines[k + 4]):
                lines[k:k + 5] = [re.sub(r'\b%s\b' % a[1], lambda _: f'({r[2]} ? {a[2]} : {z[1]})', lines[k + 4])]
            k += 1
    # if (c) { i = 0; do ... while (c); }: i = 0 before the test
    for k in range(len(lines) - 3):
        r = re.match(r'( *)if \((.*)\) \{$', lines[k])
        g = re.fullmatch(r' *(\w+) = -?\w+;', lines[k + 1])
        if r and g and re.match(r' *do \{$', lines[k + 2]) and not re.search(r'\b%s\b' % g[1], r[2]):
            end = next(j for j in range(k + 3, len(lines)) if lines[j].startswith(r[1] + '    } while ('))
            if lines[end] == f'{r[1]}    }} while ({r[2]});' and lines[end + 1] == r[1] + '}':
                lines[k], lines[k + 1] = lines[k + 1][4:], lines[k]
    k = 0
    while k + 1 < len(lines):
        r = re.match(r'( *)if \((.*)\) \{$', lines[k])
        if r and lines[k + 1] == r[1] + '    do {':
            end = next(j for j in range(k + 2, len(lines)) if lines[j].startswith(r[1] + '    } while ('))
            if lines[end] == f'{r[1]}    }} while ({r[2]});' and lines[end + 1] == r[1] + '}':
                lines[k:end + 2] = [f'{r[1]}while ({r[2]}) {{'] + [less(x) for x in lines[k + 2:end]] + [r[1] + '}']
        k += 1
    # the test before a loop is its own first one
    k = 0
    while k + 2 < len(lines):
        r = re.match(r'( *)if \((.*)\) \{$', lines[k])
        g = re.match(r' *for \(; (.*); (\w+)(\S*.*)\) \{$', lines[k + 1])
        if r and g:
            end = next((j for j in range(k + 2, len(lines)) if lines[j] == r[1] + '    }'), None)
            if end and lines[end + 1] == r[1] + '}':
                v = g[2]
                if r[2] == g[1]:
                    lines[k:end + 2] = [less(x).replace('for (;', 'for (/**/;') if x is lines[k + 1] else less(x) for x in lines[k + 1:end + 1]]
                    continue
                for j in range(k - 1, max(-1, k - 12), -1):
                    s = re.fullmatch(r' *%s = ([^;]*);' % v, lines[j])
                    if s:
                        first = re.sub(r'\b%s\b' % v, s[1], g[1])
                        flip = lambda x: re.sub(r'^(.*) (<=?|>=?) (.*)$', lambda q: f'{q[3]} {dict(zip(("<", ">", "<=", ">="), (">", "<", ">=", "<=")))[q[2]]} {q[1]}', x)
                        if r[2] in (first, flip(first)):
                            lines[k:end + 2] = [f'{r[1]}for ({v} = {s[1]}; {g[1]}; {v}{g[3]}) {{'] + [less(x) for x in lines[k + 2:end]] + [r[1] + '}']
                            del lines[j]
                            k -= 1
                        break
        k += 1
    # no test before the first time: it is do-while after all
    k = 0
    while k < len(lines):
        r = re.match(r'( *)for \(; (.*); (.*)\) \{$', lines[k])
        if r:
            end = next(j for j in range(k + 1, len(lines)) if lines[j] == r[1] + '}')
            if not any('continue;' in x for x in lines[k:end]):
                lines[k:end + 1] = [r[1] + 'do {'] + lines[k + 1:end] + [f'{r[1]}    {r[3]};', f'{r[1]}}} while ({r[2]});']
        k += 1
    return '\n'.join(lines).replace('for (/**/;', 'for (;')


# what the calls of Sega's library give, where it is no int
SGL = {'slAtan': 's16', 'slSquart': 'u32'}


def externs(w, x):
    """The declarations a drafted routine needs"""
    out = [f'typedef struct {{ {TYPE[z, True]} x[{b // z}]; }} Block{b}{ {4: "", 2: "h", 1: "b"}[z]};' for b, z in sorted(x.blocks)] + ([x.own_struct] if x.own_struct else [])
    for n, t in sorted(x.externs.items()):
        if t:
            if 'Of_' + n in w.guessed:
                out.append(w.guessed['Of_' + n])
            out.append(t + ';')
    for n in sorted(x.w.votes_of(x)):
        t, many = x.voted(n)
        out.append(f'extern {t} {n}{"[]" if many else ""};')
    for n, a in sorted(x.calls.items()):
        if n in w.known_functions or n == x.name:
            continue
        r = [0] if n in x.valued else x.my_register.get(n) or w.by_register.get(n, [])
        if n in SGL and 'sgl' not in x.d.options:
            out.append(f'extern {SGL[n]} {n}();')
            continue
        out.append(f'extern {"s32" if r and r.count(0) * 2 >= len(r) else "void"} {n}();')
    return '\n'.join(out)


def _voted(self, name):
    v = self.votes.get(name, set())
    kinds = {x for x in v if x != 'array'}
    sizes = {x[0] for x in kinds}
    if len(sizes) != 1:
        return ('u8', True)
    size = next(iter(sizes))
    s = False if (size, False) in kinds or (size, True) in kinds and size > 1 else True
    return TYPE[size, s if size < 4 else True], 'array' in v


def _votes_of(self, x):
    return [n for n in x.names_seen]


World.voted = _voted
World.votes_of = _votes_of


def draft(w, program, start, options=(), times=2):
    """(declarations, text)"""
    name = w.label(program, start)
    for _ in range(times):      # the second time with the types the first has found
        d = Drafter(w, program, start, options)
        x = Writer(d, name)
        text = x.text()
    x.names_seen = {n for n in w.votes if re.search(r'\b%s\b' % n, text) and n not in w.known}
    return externs(w, x), tidy(re.sub(r'(?m)^(L_\w+:)$', r'\1', text), options)


def guess(w):
    """Structs for the variables that have parts of several sizes, or steps that are no size of a number"""
    w.guessed = {}
    for n, seen in w.seen_fields.items():
        if n in w.known or n in w.objects or n not in w.votes and not seen:
            continue
        steps = {k for s, _, _, _ in seen for k in s}
        sizes = {z for _, _, z, _ in seen if z}
        if len(sizes) <= 1 and all(k in sizes for k in steps) or not sizes:
            continue
        if any(c < 0 for _, c, _, _ in seen):
            continue
        top = max(c + max(z, 1) for _, c, z, _ in seen)
        big = [k for k in steps if k > max(sizes) or k == max(sizes) and len(sizes) > 1]
        step = 0
        if big:
            step = functools.reduce(math.gcd, big)
            if step < max(sizes) or step % max(sizes) and step % 2:
                continue
        elif steps:
            continue
        elif len(sizes) == 1:
            continue
        fields = {}
        for s, c, z, sign in seen:
            if not z:
                continue
            c = c % step if step else c
            inner = [k for k in s if step and k % step]
            if c % z or inner and inner != [z]:
                break
            f = fields.setdefault(c, [0, set(), False])
            f[0] = max(f[0], z)
            f[1].add(sign)
            f[2] |= bool(inner)
        else:
            text, at, put, pad = '', 0, {}, 0
            for c in sorted(fields):
                z, signs, many = fields[c]
                if c < at:
                    continue
                if c > at:
                    text += f' u8 pad{pad}[{c - at}];'
                    pad += 1
                kind = TYPE[z, not (False in signs and True not in signs) if z < 4 else True]
                to = {x[1:] for x in signs if isinstance(x, tuple)}
                if z == 4 and len({x[0] for x in to}) == 1:
                    kind = TYPE[next(iter(to))[0], all(x[1] for x in to)] + ' *'
                count = 0
                if many:
                    after = min([x for x in fields if x > c] + [step])
                    count = (after - c) // z
                text += f' {kind} f{c}' + (f'[{count}]' if many else '') + ';'
                put[c] = (f'f{c}', kind, count, z)
                at = c + z * max(count, 1)
            size = step or at
            if size > at and step:
                text += f' u8 pad{pad}[{size - at}];'
            align = max(z for _, _, _, z in put.values())
            if size % align and step:
                continue
            size = (size + align - 1) // align * align
            name = 'Of_' + n
            w.struct[name] = (size, put)
            w.align[name] = align
            w.guessed[name] = f'typedef struct {{{text} }} {name};'
            w.known[n] = (name, bool(step))


def prepare(w):
    w.args, w.seen_args, w.by_register, w.votes, w.known, w.known_functions = {}, {}, {}, {}, {}, {}
    for path in glob.glob(os.path.join(disc.ROOT, 'match', '*.h')):
        with open(path) as f:
            for r in re.finditer(r'(?m)^extern (?:volatile )?(\w+) (\**)(\w+)((?:\[\w*\])*);', f.read()):
                w.known[r[3]] = (r[1] + (' ' + r[2] if r[2] else ''), bool(r[4]))
    w.returns = {}
    w.noting, w.seen_fields, w.signs, w.guessed = False, {}, {}, {}
    w.program_pointers = True
    w.param_types = {}


def main():
    w = World()
    prepare(w)
    program = sys.argv[1]
    by = {n: a for a, n in w.names[program].items()}
    for n in sys.argv[2:]:
        a = by.get(n) or int(n.split('_')[-1], 16)
        e, t = draft(w, program, a)
        print(e + '\n\n' + t)


if __name__ == '__main__':
    main()
