"""Names: decomp/symbols.txt and decomp/hardware.txt, and the same routine found in several programs.

The overlays share much of their code: each was linked with its own copy, at other addresses. A routine
named in one of them gets its name in all of them, and so do the variables it uses.
"""
import os
import re

import codemap
import disc
import modules

SYMBOLS = os.path.join(disc.ROOT, 'decomp', 'symbols.txt')
HARDWARE = os.path.join(disc.ROOT, 'decomp', 'hardware.txt')
RAM = (0x06000000, 0x06100000)


def load():
    """({module: {address: name}}, {module: {address: note}}, {address: name} of the hardware)"""
    names = {m: {} for m in modules.FILES}
    notes = {m: {} for m in modules.FILES}
    here = None
    with open(SYMBOLS) as f:
        for number, line in enumerate(f, 1):
            line = line.strip()
            if not line or line[0] == '#':
                continue
            if line[0] == '[':
                here = line[1:-1]
                continue
            text, _, note = line.partition(';')
            r = re.fullmatch(r'([0-9A-Fa-f]{8})\s+([A-Za-z_]\w*)', text.strip())
            if not r or here not in names:
                raise SystemExit(f'symbols.txt:{number}: not understood: {line}')
            a, name = int(r[1], 16), r[2]
            if a in names[here] or name in names[here].values():
                raise SystemExit(f'symbols.txt:{number}: {line}: this address or name is there already')
            names[here][a], notes[here][a] = name, note.strip()
    hardware = {}
    with open(HARDWARE) as f:
        for line in f:
            line = line.split('#')[0].split()
            if line:
                hardware[int(line[0], 16)] = line[1]
    return names, notes, hardware


class Program:
    """A module, its code map, and what tells its routines apart."""

    def __init__(self, name):
        self.m = modules.Module(name)
        self.map = codemap.CodeMap(self.m)
        starts = sorted(self.map.functions)
        code = sorted(self.map.ins)
        self.body, k = {}, 0
        for i, s in enumerate(starts):
            end = starts[i + 1] if i + 1 < len(starts) else self.m.end
            while k < len(code) and code[k] < s:
                k += 1
            j = k
            while j < len(code) and code[j] < end:
                j += 1
            self.body[s], k = code[k:j], j
        self.shape, self.uses = {}, {}
        for s, body in self.body.items():
            self.describe(s, body)

    def describe(self, s, body):
        """shape: the routine without its addresses; uses: the addresses, in order"""
        shape, uses = [], []
        for a in body:
            i = self.map.ins[a]
            shape.append(a - s)
            if i.kind == 'bsr':
                shape.append('bsr')
                uses.append(i.target)
                continue
            shape.append(i.word)
            if i.kind == 'pcl':
                v = self.m.long(i.target)
                if self.m.name != 'main' and self.m.has(v) or RAM[0] <= v < RAM[1]:
                    shape.append('address')
                    uses.append(v)
                else:
                    shape.append(v)
            elif i.kind == 'pcw':
                shape.append(self.m.half(i.target))
        self.shape[s], self.uses[s] = tuple(shape), uses


def resident(a):
    """Addresses that mean the same in every overlay: the resident program's"""
    return modules.RESIDENT <= a < 0x06026000 or not RAM[0] <= a < RAM[1]


def pair(pairs, a, b):
    if a != b:
        pairs.setdefault(a, set()).add(b)
        pairs.setdefault(b, set()).add(a)


def spread(programs, names):
    """Gives names to the same routines and variables in the other programs. What it finds goes in `names`;
    returns {module: {address: (module, address) it was named from}}."""
    came = {p: {} for p in programs}
    index = {}
    for p, prog in programs.items():
        for s, shape in prog.shape.items():
            if len(prog.body[s]) >= 6:
                index.setdefault(shape, {}).setdefault(p, []).append(s)
    pairs = {}      # (module, address) -> the same in others
    for where in index.values():
        single = [(p, s[0]) for p, s in where.items() if len(s) == 1]
        for i, (q, t) in enumerate(single):
            for p, s in single[i + 1:]:
                pair(pairs, (q, t), (p, s))
                for x, y in zip(programs[q].uses[t], programs[p].uses[s]):
                    if not resident(x) and not resident(y):
                        pair(pairs, (q, x), (p, y))
    todo = [(p, a, n) for p in programs for a, n in list(names[p].items())]
    while todo:
        p, a, n = todo.pop()
        by_module = {}
        for q, b in pairs.get((p, a), ()):
            by_module.setdefault(q, set()).add(b)
        for q, bs in by_module.items():
            if len(bs) == 1:
                b = next(iter(bs))
                if b not in names[q] and n not in names[q].values():
                    names[q][b] = n
                    came[q][b] = (p, a)
                    todo.append((q, b, n))
    return came
