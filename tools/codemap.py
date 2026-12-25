"""Finds the code in a program: follows it from where it starts, through branches, calls, GCC's switch
tables and the addresses in the constants after each routine, then looks for routines in what is left.

  python tools/codemap.py [--en] [MODULE...]      how much of each is code
"""
import os
import sys

import modules
import sh2

FREE, CODE, POOL2, POOL4, TABLE = range(5)
ENTRIES = os.path.join(modules.disc.ROOT, 'decomp', 'entries.txt')


def entries(name):
    """Where a program starts, and code that can't be found by following it: decomp/entries.txt"""
    out, here = [], None
    with open(ENTRIES) as f:
        for line in f:
            line = line.split('#')[0].strip()
            if line.startswith('['):
                here = line[1:-1]
            elif line and here == name:
                out.append(int(line, 16))
    return out


def writes_n(i):
    """Does it change register n itself? Stores and tests don't"""
    return i.text.endswith(f',r{i.n}') and not i.text.startswith(('cmp', 'tst')) or i.text == f'movt r{i.n}'


class CodeMap:
    def __init__(self, m):
        self.m = m
        n = len(m.data)
        self.kind = bytearray(n)           # by byte; the first byte of an item says what it is
        self.owner = bytearray(n)          # 1 where a byte belongs to an item
        self.ins = {}                      # address -> Ins
        self.functions = set()
        self.labels = set()                # branch targets
        self.pools = {}                    # address -> 2 or 4
        self.tables = {}                   # address -> [targets]
        self.table_of = {}
        self.run()

    # A walk is made on the side, and kept only if all of it holds together.
    def walk(self, start):
        m = self.m
        ins, labels, pools, tables, calls, refs = {}, set(), {}, {}, set(), set()
        todo = [start]
        slots = set()                      # seen only as a delay slot: a branch may go to it as well
        while todo:
            pc = todo.pop()
            delay = None                   # the instruction before, if this is its delay slot
            held = {}                      # registers that hold a constant: what a jsr or jmp goes to
            while True:
                if delay is None and (pc in ins or pc in self.ins):
                    if pc not in slots:
                        break
                    slots.discard(pc)
                elif delay is not None and pc not in ins and pc not in self.ins:
                    slots.add(pc)
                if pc & 1 or not m.has(pc) or not m.has(pc + 1):
                    return None
                o = pc - m.base
                if pc not in self.ins and (self.owner[o] or self.owner[o + 1]):
                    return None
                i = sh2.decode(m.half(pc), pc)
                if i is None or i.kind in ('trapa', 'rte') and delay is not None:
                    return None
                ins[pc] = i
                if i.kind in ('bra', 'bt', 'bts'):
                    if delay is not None or not m.has(i.target):
                        return None
                    labels.add(i.target)
                    todo.append(i.target)
                elif i.kind == 'bsr':
                    if not m.has(i.target):
                        return None
                    calls.add(i.target)
                elif i.kind == 'jmp' and i.n in held and m.has(held[i.n]) and self.far_branch(pc, i.n):
                    labels.add(held[i.n])
                    todo.append(held[i.n])
                elif i.kind in ('jsr', 'jmp') and i.n in held:
                    calls.add(held[i.n])
                elif i.kind in ('pcw', 'pcl', 'mova'):
                    if delay is not None and delay.kind in ('bra', 'jmp', 'rts', 'bts', 'jsr', 'bsr') and i.kind == 'mova':
                        return None
                    if not m.has(i.target) or not m.has(i.target + 3):
                        return None
                    if i.kind == 'pcw':
                        pools[i.target] = 2
                    elif i.kind == 'pcl':
                        pools[i.target] = 4
                        refs.add(m.long(i.target))
                        held[i.n] = m.long(i.target)
                    else:
                        t = self.switch(pc, i.target)
                        if not t:
                            calls.update(self.addresses(pc, i.target))
                        if t:
                            tables[i.target] = t
                            labels.update(t)
                            todo.extend(t)
                if i.kind != 'pcl' and i.n in held and i.kind not in ('jsr', 'jmp') and writes_n(i):
                    del held[i.n]
                if delay is not None:
                    if i.kind in sh2.DELAYED or i.kind == 'bt':
                        return None
                    if delay.kind in sh2.ENDS:
                        break
                    delay = None
                elif i.kind in sh2.DELAYED:
                    delay = i
                pc += 2
        # no two uses of the same bytes
        used = {}
        for a in ins:
            used[a] = 'i'
        for a, n in pools.items():
            for b in range(a, a + n, 2):
                if used.get(b, 'p') != 'p' or b in self.ins or self.owner[b - m.base] and b not in self.pool_halves:
                    return None
                used[b] = 'p'
        for a, t in tables.items():
            for b in range(a, a + 2 * len(t), 2):
                if b in used or b in self.ins:
                    return None
                used[b] = 't'
        return ins, labels, pools, tables, calls, refs

    def far_branch(self, pc, n):
        """GCC's branch to a place too far for bra, inside the routine: mov.l rN,@-r15 / mov.l PLACE,rN / jmp @rN / mov.l @r15+,rN"""
        m = self.m
        i = [sh2.decode(m.half(pc + k), pc + k) for k in (-4, 2)]
        return None not in i and i[0].text == f'mov.l r{n},@-r15' and i[1].text == f'mov.l @r15+,r{n}'

    def switch(self, pc, table):
        """mova table,r0 / mov.w @(r0,rX),rX / add rX,r0 / jmp @r0: the table's targets"""
        m = self.m
        seq = [sh2.decode(m.half(pc + k), pc + k) for k in (2, 4, 6) if m.has(pc + k + 1)]
        if len(seq) < 3 or None in seq or not seq[0].text.startswith('mov.w @(r0,') \
                or not seq[1].text.startswith('add ') or seq[2].text != 'jmp @r0':
            return None
        out, a, low = [], table, m.end
        most = self.switch_size(pc)        # else the table ends where its first case starts
        while a < low and m.has(a + 1) and (most is None or len(out) < most):
            d = m.half(a)
            t = table + (d - 65536 if d & 0x8000 else d)
            if t & 1 or not m.has(t):
                break
            out.append(t)
            if t > table:
                low = min(low, t)
            a += 2
        return out

    def addresses(self, pc, table):
        """mova of data: routines from a table of addresses, mova table,r0 / mov.l @(r0,rX),rY / ... jmp @rY"""
        m, a, out = self.m, table, []
        while m.has(a + 3) and (m.long(a) == 0 or m.has(m.long(a)) and not m.long(a) & 1):
            out.append(m.long(a))
            self.data.update((a, a + 2))
            a += 4
        self.data.add(table)
        i = [sh2.decode(m.half(pc + k), pc + k) for k in range(2, 10, 2)]
        if None not in i and i[0].text.startswith('mov.l @(r0,') and f'jmp @r{i[0].n}' in [x.text for x in i]:
            return {t for t in out if t}
        return set()

    def switch_size(self, pc):
        """How many cases, from the test before: mov #N,rX (or mov.w) / cmp/hi rX,rY / bt"""
        m, x = self.m, None
        for k in range(2, 26, 2):
            i = sh2.decode(m.half(pc - k), pc - k) if m.has(pc - k) else None
            if i is None:
                return None
            if x is None:
                if i.text.startswith('cmp/hi '):
                    x = i.m
                elif i.kind in ('jsr', 'bsr', 'rts'):
                    return None
            elif i.n == x and i.kind == 'pcw':
                return m.half(i.target) + 1
            elif i.n == x and i.text.startswith('mov #'):
                return int(i.text[5:i.text.index(',')]) + 1
        return None

    @property
    def pool_halves(self):
        return self._pool_halves

    def add(self, start):
        if start in self.functions:
            return True
        if start in self.ins:
            self.functions.add(start)
            return True
        w = self.walk(start)
        if w is None or not w[0]:
            return False
        ins, labels, pools, tables, calls, refs = w
        b = self.m.base
        self.functions.add(start)
        self.ins.update(ins)
        self.labels |= labels
        for a in ins:
            self.owner[a - b] = self.owner[a - b + 1] = 1
        for a, n in pools.items():
            self.pools[a] = max(n, self.pools.get(a, 0))
            for k in range(n):
                self.owner[a - b + k] = 1
                self._pool_halves.add(a + k)
        for a, t in tables.items():
            self.tables[a] = t
            for k in range(2 * len(t)):
                self.owner[a - b + k] = 1
        self.todo |= {t for t in calls if self.m.has(t) and not t & 1}
        self.maybe |= {r for r in refs if self.m.has(r) and not r & 1}
        return True

    def plausible(self, a):
        """Does a routine start here? For addresses that could be data's too."""
        m = self.m
        if a & 1 or not m.has(a + 7) or a in self.pool_halves or a in self.data:
            return False
        first = m.half(a)
        if first & 0xFF0F == 0x2F06 or first in (0x4F22, 0x6EF3):
            return True
        # without a prologue it must come to an rts soon, and not look like a run of data
        w = self.walk(a)
        if not w or not 2 <= len(w[0]) <= 400:
            return False
        words = [i.word for i in w[0].values()]
        return 0x000B in words and len(set(words)) * 3 >= len(words) and words.count(0x0009) * 2 <= len(words) \
            and self.touches_code(a)

    def touches_code(self, a):
        """Right after code or its constants, but for padding"""
        o = a - self.m.base
        for back in range(1, 5):
            if o - back < 0 or self.owner[o - back]:
                return True
        return False

    def run(self):
        m = self.m
        self._pool_halves = set()
        self.data = set()                  # what a mova takes the address of
        self.todo, self.maybe = set(entries(m.name)), set()
        tried = set()
        if m.name != 'main':
            self.maybe.add(m.base)
        while True:
            while self.todo or self.maybe - tried:
                while self.todo:
                    self.add(self.todo.pop())
                for a in sorted(self.maybe - tried):
                    tried.add(a)
                    if self.plausible(a):
                        self.add(a)
            if not self.sweep() and not self.pointers():
                break
            tried = set()

    def pointers(self):
        """Routines that tables in the data point to. One in the middle of known code is a chance: entries.txt has the real ones."""
        m, found = self.m, False
        for a in range((m.base + 3) & ~3, m.end - 3, 4):
            if self.owner[a - m.base]:
                continue
            t = m.long(a)
            if m.has(t) and t not in self.ins and self.plausible(t) and self.add(t):
                found = True
        return found

    def sweep(self):
        """Routines nothing points to in a way seen here: right after another's end."""
        m, found, o = self.m, False, 0
        while o < len(m.data) - 8:
            if self.owner[o] or o & 1:
                o += 1
                continue
            a = m.base + o
            word = m.half(a)
            if word & 0xFF0F == 0x2F06 or word in (0x4F22, 0x6EF3) or \
                    (word not in (0, 9) and self.touches_code(a) and self.plausible(a)):
                w = self.walk(a)
                if w and len(w[0]) >= 3 and self.add(a):
                    found = True
                    continue
            o += 2
        return found


def main():
    for name in sys.argv[1:] or modules.FILES:
        m = modules.Module(name)
        c = CodeMap(m)
        code = 2 * len(c.ins)
        pools = sum(c.pools.values())
        rts = sum(1 for o in range(0, len(m.data) - 1, 2) if m.data[o:o + 2] == b'\0\x0b' and m.base + o not in c.ins)
        end = max(c.ins) if c.ins else 0
        print(f'{name:8} {m.base:08X}-{m.end:08X} {len(c.functions):5} routines {code:7} bytes of code {pools:6} of constants '
              f'{len(c.tables):4} switches  last code {end:08X}  rts words outside code {rts}')


if __name__ == '__main__':
    main()
