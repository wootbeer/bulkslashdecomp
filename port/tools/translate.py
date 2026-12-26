#!/usr/bin/env python3
"""Makes the C in match/ into C for today's machines: port/gen/.

    python3 port/tools/translate.py [--en]

The game's C counts on a Saturn: 32-bit pointers, the high byte first, its variables and tables at fixed addresses,
fourteen programs that share memory. Here every variable stays at its address in a piece of memory laid out as the
Saturn's (src/memory.h), and only the way to reach it is written out: `player.position.x` becomes `r32s(0x0605C9F8u)`.
So the C in match/ is the one source of the game, and all data comes from the player's disc when the port runs.

Each program gets one file. A routine that several programs share is written once for each, with that program's
addresses, which tools/names.py finds by comparing the code. Calls to Sega's libraries go to src/ (hle.h lists what is
there); for one that isn't there, gen/missing.c has a routine that says so once.

Needs pycparser, and the disc as the decomp does.
"""
import argparse
import glob
import os
import re
import sys

from pycparser import c_ast as A
from pycparser import c_parser

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
if '--en' in sys.argv:
    os.environ['BULKSLASH_VERSION'] = 'en'

import modules             # noqa: E402
import names as names_     # noqa: E402

MATCH = os.path.join(ROOT, 'match')
GEN = os.path.join(ROOT, 'port', 'gen')
HLE = os.path.join(ROOT, 'port', 'src', 'hle.h')
LIBRARIES = {'main': 0x06008494, 'movie': 0x0602664C, 'ending': 0x0602C000}     # from here on Sega's
LIBRARY_NAMES = ('CPK_', 'cpk_', 'CPKD_', 'STM', 'STL_', 'stm_', 'mem', 'GFS_', 'PCM_', 'SND_', '_')
ALIAS = {'voice_task_2': 'voice_task', 'abs': 'game_abs'}       # the same routine: this address is a few instructions into it
SKIP = {'run_main'}
STRINGS = 0x07D00000                          # the texts in the C go here

# What draws is told who asked (src/motion.c), so that a thing is known again in the next frame: the place of the call,
# and for these routines the variable that says which of many it is; for the others, which call of the frame it is.
DRAWS = {'slPutPolygon': 0, 'slPutPolygonS': 0, 'slDispPolygon': 8, 'slPutSprite': 1, 'slDispSprite': 8}
WHICH = {'draw_objects': '{n}', 'draw_shots': '{i}', 'draw_sparks': '{n}', 'draw_player_shots': '{n}', 'draw_weather': '{i}',
         'draw_map': '{part} * 64 + {k}'}
RADAR = {'draw_player_on_map', 'draw_map_targets'}
SHINES = {'draw_sparks', 'draw_shots', 'draw_player_shots'}     # explosions, engines, shots
# variables of the stages that src/wide.c and src/motion.c look at
STAGE_PLACES = ('view_matrix cameras camera view_distance far_fade_distance map_parts building_sizes building_hidden '
                'talk_scene second_battle stage').split()


# ---------------------------------------------------------------- the preprocessor, as much as match/ needs

def preprocess(path):
    macros, out = {}, []

    def file(p):
        text = re.sub(r'/\*.*?\*/', lambda m: ' ' + '\n' * m[0].count('\n'), open(p).read(), flags=re.S)
        for line in text.replace('\\\n', ' ').split('\n'):
            r = re.match(r'\s*#\s*(\w+)\s*(.*)', line)
            if not r:
                out.append(expand(line))
            elif r[1] == 'include':
                file(os.path.join(MATCH, r[2].strip().strip('"')))
            elif r[1] == 'define':
                m = re.match(r'(\w+)(?:\(([^)]*)\))?\s*(.*)', r[2])
                macros[m[1]] = (None if m[2] is None else [x.strip() for x in m[2].split(',')], m[3].strip())
            else:
                raise SystemExit(f'{p}: #{r[1]}')

    def expand(line, inside=()):
        def simple(m):
            n = m[0]
            if n in macros and n not in inside and macros[n][0] is None:
                return expand(macros[n][1], inside + (n,))
            return n
        i, res = 0, []
        for m in re.finditer(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*', line):
            if m.start() < i:
                continue
            res.append(line[i:m.start()])
            i, n = m.end(), m[0]
            if n not in macros or n in inside:
                res.append(n)
            elif macros[n][0] is None:
                res.append(expand(macros[n][1], inside + (n,)))
            else:
                j = i
                while line[j] == ' ':
                    j += 1
                if line[j] != '(':
                    res.append(n)
                    continue
                args, depth, start = [], 0, j + 1
                for k in range(j, len(line)):
                    if line[k] == '(':
                        depth += 1
                    elif line[k] == ')':
                        depth -= 1
                        if not depth:
                            break
                    elif line[k] == ',' and depth == 1:
                        args.append(line[start:k])
                        start = k + 1
                else:
                    raise SystemExit(f'{path}: a macro over several lines: {line}')
                args.append(line[start:k])
                i = k + 1
                given = dict(zip(macros[n][0], (expand(a, inside) for a in args)))
                res.append(expand(re.sub(r'\b[A-Za-z_]\w*\b', lambda x: given.get(x[0], x[0]), macros[n][1]), inside + (n,)))
        return ''.join(res) + line[i:]

    file(path)
    return '\n'.join(out)


# ---------------------------------------------------------------- types

class Struct:
    def __init__(self):
        self.fields, self.size, self.align = {}, 0, 1


INT = {'char': ('i', 1, True), 'short': ('i', 2, True), 'int': ('i', 4, True), 'long': ('i', 4, True)}
S32, U32, VOID, FLOAT = ('i', 4, True), ('i', 4, False), ('v',), ('f',)


def size(t):
    k = t[0]
    if k == 'i':
        return t[1]
    if k in 'pfF':
        return 4
    if k == 'a':
        return size(t[1]) * (t[2] or 0)
    if k == 's':
        return t[1].size
    return 1


def align(t):
    return align(t[1]) if t[0] == 'a' else t[1].align if t[0] == 's' else size(t)


class Value:
    """An expression: its C, its type (after decay to a pointer), whether it calls or changes something"""

    def __init__(self, code, type, call=False, const=None):
        self.code, self.type, self.call, self.const = code, type, call, const

    @property
    def fixed(self):
        return self.const is not None


class Error(Exception):
    pass


class File:
    """A file of match/: its types and declarations"""

    def __init__(self, path):
        self.path = path
        self.tree = c_parser.CParser().parse(preprocess(path), path)
        self.typedefs, self.tags, self.enums, self.vars, self.functions = {}, {}, {}, {}, {}
        for d in self.tree.ext:
            if isinstance(d, A.Typedef):
                self.typedefs[d.name] = self.type(d.type)
            elif isinstance(d, A.FuncDef):
                self.functions[d.decl.name] = d
                self.vars[d.decl.name] = self.type(d.decl.type)
            elif isinstance(d, A.Decl):
                t = self.type(d.type)
                if d.name:
                    self.vars[d.name] = t

    def type(self, n):
        if isinstance(n, A.TypeDecl):
            return self.type(n.type)
        if isinstance(n, A.PtrDecl):
            return ('p', self.type(n.type))
        if isinstance(n, A.ArrayDecl):
            return ('a', self.type(n.type), None if n.dim is None else self.number(n.dim))
        if isinstance(n, A.FuncDecl):
            return ('F', self.type(n.type))
        if isinstance(n, A.Typename):
            return self.type(n.type)
        if isinstance(n, A.IdentifierType):
            words = n.names
            if len(words) == 1 and words[0] in self.typedefs:
                return self.typedefs[words[0]]
            if words == ['void']:
                return VOID
            if 'float' in words or 'double' in words:
                return FLOAT
            t = next((INT[w] for w in ('char', 'short', 'long', 'int') if w in words), S32)
            return ('i', t[1], 'unsigned' not in words)
        if isinstance(n, (A.Struct, A.Union)):
            key = (type(n).__name__, n.name)
            s = self.tags.get(key) if n.name else None
            if s is None:
                s = Struct()
                if n.name:
                    self.tags[key] = s
            if n.decls:
                at = 0
                for d in n.decls:
                    if d.bitsize:
                        raise Error('bit field')
                    t = self.type(d.type)
                    a = align(t)
                    at = (at + a - 1) // a * a
                    s.fields[d.name] = (0 if isinstance(n, A.Union) else at, t)
                    s.align = max(s.align, a)
                    s.size = max(s.size, at + size(t))
                    at = 0 if isinstance(n, A.Union) else at + size(t)
                s.size = (s.size + s.align - 1) // s.align * s.align
            return ('s', s)
        if isinstance(n, A.Enum):
            v = 0
            for e in n.values.enumerators if n.values else ():
                v = self.number(e.value) if e.value else v
                self.enums[e.name] = v
                v += 1
            return S32
        raise Error(type(n).__name__)

    def number(self, n):
        if isinstance(n, A.Constant):
            return int(re.sub('[uUlL]', '', n.value), 0)
        if isinstance(n, A.BinaryOp):
            a, b = self.number(n.left), self.number(n.right)
            return {'+': a + b, '-': a - b, '*': a * b, '/': a // b if b else 0, '<<': a << b}[n.op]
        if isinstance(n, A.UnaryOp) and n.op == '-':
            return -self.number(n.expr)
        if isinstance(n, A.UnaryOp) and n.op == 'sizeof':
            return size(self.type(n.expr))
        if isinstance(n, A.ID) and n.name in self.enums:
            return self.enums[n.name]
        raise Error('constant')


def signed(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v >> 31 else v


def literal(v, t=S32):
    v &= 0xFFFFFFFF
    if t[0] == 'i' and t[2]:
        v = signed(v)
        return f'({v})' if v < 0 and v != -(1 << 31) else '((s32)0x80000000u)' if v < 0 else str(v)
    return f'0x{v:X}u' if v > 9 else f'{v}u'


ESCAPES = {'n': 10, 't': 9, 'r': 13, '0': 0, 'a': 7, 'b': 8, 'f': 12, 'v': 11, 'e': 27}


def text_bytes(s):
    out = b''
    for part in re.findall(r'"((?:\\.|[^"\\])*)"', s):
        for m in re.finditer(r'\\x([0-9a-fA-F]+)|\\([0-7]{1,3})|\\(.)|([^\\])', part, re.S):
            if m[1]:
                out += bytes([int(m[1], 16) & 255])
            elif m[2]:
                out += bytes([int(m[2], 8) & 255])
            elif m[3]:
                out += bytes([ESCAPES[m[3]]]) if m[3] in ESCAPES else m[3].encode()
            else:
                out += m[4].encode('latin1')
    return out


# ---------------------------------------------------------------- one routine

class Routine:
    def __init__(self, gen, file, node, program, source, name, where):
        self.g, self.f, self.node, self.program, self.source, self.name = gen, file, node, program, source, name
        self.where = where          # {address in the source program: address in this one}
        self.scopes, self.locals, self.frame, self.temps, self.used = [{}], [], 0, 0, set()
        self.alone, self.last = None, False
        self.memory = set()         # locals whose address is taken
        self.find_memory(node.body)

    def find_memory(self, n):
        if isinstance(n, A.UnaryOp) and n.op == '&':
            e = n.expr
            while isinstance(e, (A.StructRef, A.ArrayRef)) and not (isinstance(e, A.StructRef) and e.type == '->'):
                e = e.name
            if isinstance(e, A.ID):
                self.memory.add(e.name)
        for _, c in n.children():
            self.find_memory(c)

    def temp(self):
        self.temps += 1
        return f't{self.temps}'

    # ---- names

    def local(self, name, t, param=False):
        if t[0] in 'as' or name in self.memory:
            a = max(align(t), 4 if t[0] != 'i' else 1)
            self.frame = (self.frame + a - 1) // a * a
            v = ('mem', self.frame, t)
            self.frame += size(t)
        else:
            n, k = name + '_', 2
            while n in self.used:
                n, k = f'{name}_{k}', k + 1
            self.used.add(n)
            if not param:
                self.locals.append((n, t))
            v = ('var', n, t)
        self.scopes[-1][name] = v
        return v

    def find(self, name):
        for s in reversed(self.scopes):
            if name in s:
                return s[name]

    def address(self, name):
        a = self.g.lookup(self.source, name)
        if a is None:
            raise Error(f'{name}: no address')
        if self.program == self.source or names_.resident(a):
            return a
        if a in self.where:
            return self.where[a]
        b = self.g.by[self.program].get(name)
        if b is not None:
            return b
        near = min(self.where, key=lambda x: abs(x - a), default=None)
        b = self.g.everywhere(self.source, self.program).get(a)
        if b is not None:
            return b
        self.g.guess.append((self.program, self.name, name, near and near - a))
        if near is not None and abs(near - a) < 0x1000:
            return a + self.where[near] - near
        raise Error(f'{name}: not found in {self.program}')

    # ---- expressions

    def raw(self, v):
        """as u32, to pass on"""
        if v.type == FLOAT:
            return f'(u32)(s32)({v.code})'
        return v.code if v.code.endswith('u') and v.fixed else f'(u32){paren(v.code)}'

    def keep(self, v, first):
        """v's value in a temporary, worked out in `first`"""
        if v.fixed:
            return v
        t = self.temp()
        first.append(f'{t} = {self.raw(v)}')
        return Value(cast(v.type, t, True), v.type)

    def ordered(self, values, first):
        """C leaves open what is worked out first; the game's compiler went from left to right, calls included"""
        if sum(not v.fixed for v in values) > 1 and any(v.call for v in values):
            return [self.keep(v, first) for v in values]
        return values

    def wrap(self, first, code):
        return f'({", ".join(first + [code])})' if first else code

    def load(self, at, t, call=False):
        if t[0] == 'a':
            return Value(at, ('p', t[1]), call)
        if t[0] == 'F':
            return Value(at, ('p', t), call)
        if t[0] == 's':
            return Value(at, t, call)
        if t[0] == 'f':
            return Value(f'rf32({at})', t, call)
        if t[0] == 'p':
            return Value(f'r32u({at})', t, call)
        return Value(f'r{t[1] * 8}{"s" if t[2] else "u"}({at})', t, call)

    def convert(self, v, t):
        """v as it is after being put in a t"""
        if t[0] == 'v':
            return Value(v.code, VOID, v.call)
        if t[0] == 'f':
            return v if v.type == FLOAT else Value(f'(float){paren(v.code)}', FLOAT, v.call)
        if v.fixed and t[0] in 'ip':
            c = v.const
            if t[0] == 'i' and t[1] < 4:
                c &= (1 << t[1] * 8) - 1
                if t[2] and c >> t[1] * 8 - 1:
                    c -= 1 << t[1] * 8
            return Value(literal(c, t), t, const=signed(c) if t == S32 else c)
        if v.type == t and not (t[0] == 'i' and t[1] < 4 and not v.code.startswith(('r8', 'r16'))):
            return v
        return Value(cast(t, paren(v.code), v.type != FLOAT), t, v.call)

    def lvalue(self, n):
        """('var', name, type) or ('mem', address, type, call)"""
        if isinstance(n, A.ID):
            v = self.find(n.name)
            if v:
                return v if v[0] == 'var' else ('mem', f'(fp + {v[1]}u)', v[2], False)
            t = self.f.vars.get(n.name)
            if t is None:
                t = ('F', S32)
            if t[0] == 'F':
                return ('mem', self.g.function_address(self, n.name), t, False)
            return ('mem', f'0x{self.address(n.name):08X}u', t, False)
        if isinstance(n, A.UnaryOp) and n.op == '*':
            v = self.value(n.expr)
            if v.type[0] != 'p':
                raise Error('* of no pointer')
            return ('mem', self.raw(v), v.type[1], v.call)
        if isinstance(n, A.ArrayRef):
            v = self.binary('+', self.value(n.name), self.value(n.subscript))
            return ('mem', self.raw(v), v.type[1], v.call)
        if isinstance(n, A.StructRef):
            if n.type == '->':
                v = self.value(n.name)
                at, t, call = self.raw(v), v.type[1], v.call
            else:
                l = self.lvalue(n.name)
                if l[0] != 'mem':
                    raise Error('a member of a value')
                _, at, t, call = l
            if t[0] != 's' or n.field.name not in t[1].fields:
                raise Error(f'member {n.field.name}')
            off, ft = t[1].fields[n.field.name]
            return ('mem', plus(at, off), ft, call)
        if isinstance(n, A.Cast):       # (T)x as something to assign to, a habit of that GCC
            l = self.lvalue(n.expr)
            if l[0] == 'mem':
                return ('mem', l[1], self.f.type(n.to_type), l[3])
        raise Error(f'{type(n).__name__} to assign to')

    def rvalue(self, l):
        if l[0] == 'var':
            return Value(l[1], l[2])
        return self.load(l[1], l[2], l[3])

    def store(self, l, v):
        """The assignment as an expression with the value it leaves"""
        t = l[2]
        if t[0] == 's':
            return Value(f'copy({l[1]}, {v.code}, {t[1].size}u)', t, True)
        c = self.convert(v, t)
        if l[0] == 'var':
            return Value(f'({l[1]} = {c.code})', t, True)
        name = 'wf32' if t[0] == 'f' else 'w32u' if t[0] == 'p' else f'w{t[1] * 8}{"s" if t[2] else "u"}'
        code = c.code if t[0] == 'f' else self.raw(v if v.type != FLOAT else c)
        if v.call and l[3] or v.call and re.search(r'r\d|[a-z]_\b', l[1]):
            k = self.temp()
            return Value(f'({k} = {code}, {name}({l[1]}, {k}))', t, True)
        return Value(f'{name}({l[1]}, {code})', t, True)

    def value(self, n):
        k = type(n).__name__
        m = getattr(self, 'x_' + k, None)
        if not m:
            raise Error(k)
        return m(n)

    def x_Constant(self, n):
        if n.type == 'string':
            return Value(f'0x{self.g.text(text_bytes(n.value), self):08X}u', ('p', ('i', 1, True)))
        if n.type == 'char':
            c = n.value[1:-1]
            v = text_bytes(f'"{c}"')[0]
            return Value(str(v), S32, const=v)
        if 'float' in n.type or 'double' in n.type:
            return Value(n.value.rstrip('fF') + 'f', FLOAT)
        v = int(re.sub('[uUlL]', '', n.value), 0) if not re.fullmatch('0[0-7]+', n.value) else int(n.value, 8)
        t = U32 if 'u' in n.value.lower().replace('0x', '') or v >> 31 else S32
        if self.where.get(v, v) != v and n.value.lower().startswith('0x') and v > 0x06000000:
            # an address that C gives as a number, in a routine from another program: here it is another one
            self.g.moved.add((self.name, v))
            v = self.where[v]
        return Value(literal(v, t), t, const=v)

    def x_ID(self, n):
        if n.name in self.f.enums and not self.find(n.name):
            v = self.f.enums[n.name]
            return Value(literal(v), S32, const=v)
        return self.rvalue(self.lvalue(n))

    def x_StructRef(self, n):
        return self.rvalue(self.lvalue(n))

    x_ArrayRef = x_StructRef

    def x_Cast(self, n):
        t = self.f.type(n.to_type)
        v = self.value(n.expr)
        if t[0] == 's':
            return v
        return self.convert(v, t)

    def x_Assignment(self, n):
        l = self.lvalue(n.lvalue)
        if n.op == '=':
            return self.store(l, self.value(n.rvalue))
        op, right = n.op[:-1], self.value(n.rvalue)
        if l[0] == 'var':
            return self.store(l, self.binary(op, self.rvalue(l), right))
        first = []
        if right.call:
            right = self.keep(right, first)
        t = self.temp()
        first.append(f'{t} = {l[1]}')
        l = ('mem', t, l[2], False)
        v = self.store(l, self.binary(op, self.rvalue(l), right))
        return Value(self.wrap(first, v.code), v.type, True)

    def step(self, n, op, after):
        l = self.lvalue(n)
        one = Value('1', S32, const=1)
        if l[0] == 'var':
            now = self.rvalue(l)
            if not after:
                return self.store(l, self.binary(op, now, one))
            t = self.temp()
            s = self.store(l, self.binary(op, now, one))
            return Value(f'({t} = {self.raw(now)}, {s.code}, {cast(l[2], t, True)})', l[2], True)
        a, t = self.temp(), self.temp()
        l2 = ('mem', a, l[2], False)
        now = self.rvalue(l2)
        s = self.store(l2, self.binary(op, now, one))
        if not after:
            return Value(f'({a} = {l[1]}, {s.code})', l[2], True)
        kept = Value(cast(l[2], t, True), l[2])
        s = self.store(l2, self.binary(op, kept, one))
        return Value(f'({a} = {l[1]}, {t} = {self.raw(now)}, {s.code}, {kept.code})', l[2], True)

    def x_UnaryOp(self, n):
        op = n.op
        if op in ('p++', 'p--'):
            return self.step(n.expr, op[1], True)
        if op in ('++', '--'):
            return self.step(n.expr, op[0], False)
        if op == '&':
            if isinstance(n.expr, A.UnaryOp) and n.expr.op == '*':
                return self.value(n.expr.expr)
            l = self.lvalue(n.expr)
            if l[0] != 'mem':
                raise Error('& of a register')
            return Value(l[1], ('p', l[2]), l[3])
        if op == '*':
            v = self.value(n.expr)
            if v.type[0] == 'p' and v.type[1][0] == 'F':
                return v
            return self.rvalue(self.lvalue(n))
        if op == 'sizeof':
            t = self.f.type(n.expr) if isinstance(n.expr, A.Typename) else self.lvalue(n.expr)[2]
            return Value(str(size(t)), U32, const=size(t))
        v = self.value(n.expr)
        if op == '!':
            return Value(f'(!{paren(v.code)})', S32, v.call)
        v = self.promote(v)
        if op == '+':
            return v
        if v.type == FLOAT:
            return Value(f'(-{paren(v.code)})', FLOAT, v.call)
        if v.fixed:
            c = -v.const if op == '-' else ~v.const
            return Value(literal(c, v.type), v.type, const=signed(c) if v.type == S32 else c & 0xFFFFFFFF)
        if op == '-':
            return Value(f'(s32)(0u - (u32){paren(v.code)})' if v.type == S32 else f'(0u - {paren(v.code)})', v.type, v.call)
        return Value(f'(~{paren(v.code)})', v.type, v.call)

    def promote(self, v):
        if v.type[0] == 'i' and v.type[1] < 4:
            return Value(v.code, S32, v.call, v.const)
        return v

    def x_BinaryOp(self, n):
        if n.op in ('&&', '||'):
            a, b = self.value(n.left), self.value(n.right)
            return Value(f'({paren(a.code)} {n.op} {paren(b.code)})', S32, a.call or b.call)
        first = []
        a, b = self.ordered([self.value(n.left), self.value(n.right)], first)
        v = self.binary(n.op, a, b)
        return Value(self.wrap(first, v.code), v.type, v.call or bool(first), None if first else v.const)

    def binary(self, op, a, b):
        a, b = self.promote(a), self.promote(b)
        call = a.call or b.call
        if op in ('+', '-') and (a.type[0] == 'p' or b.type[0] == 'p'):
            if a.type[0] != 'p':
                a, b = b, a
            each = size(a.type[1]) or 1
            if b.type[0] == 'p':
                d = f'(s32)({self.raw(a)} - {self.raw(b)})'
                return Value(f'({d} / {each})' if each > 1 else d, S32, call)
            if b.fixed:
                return Value(plus(self.raw(a), b.const * each * (1 if op == '+' else -1)), a.type, call)
            x = self.raw(b) if each == 1 else f'{self.raw(b)} * {each}u'
            return Value(f'({self.raw(a)} {op} {x})', a.type, call)
        if a.type == FLOAT or b.type == FLOAT:
            t = S32 if op in ('<', '>', '<=', '>=', '==', '!=') else FLOAT
            return Value(f'({self.convert(a, FLOAT).code} {op} {self.convert(b, FLOAT).code})', t, call)
        if op in ('<<', '>>'):
            by = str(b.const & 31) if b.fixed else f'({paren(b.code)} & 31)'
            if a.type != S32:
                return Value(f'({self.raw(a)} {op} {by})', U32, call)
            if op == '<<':
                return Value(f'(s32)({self.raw(a)} << {by})', S32, call)
            return Value(f'({paren(a.code)} >> {by})', S32, call)
        both = S32 if a.type == S32 and b.type == S32 else U32
        x, y = (a.code, b.code) if both == S32 else (self.raw(a), self.raw(b))
        if op in ('<', '>', '<=', '>=', '==', '!='):
            return Value(f'({paren(x)} {op} {paren(y)})', S32, call)
        if op in ('/', '%'):
            if b.fixed and b.const:
                return Value(f'({paren(x)} {op} {y})', both, call)
            return Value(f'{"div" if op == "/" else "mod"}{"s" if both == S32 else "u"}({x}, {y})', both, call)
        if both == S32 and op in '+-*':       # as it wraps
            return Value(f'(s32)({self.raw(a)} {op} {self.raw(b)})', S32, call)
        return Value(f'({paren(x)} {op} {paren(y)})', both, call)

    def x_TernaryOp(self, n):
        c, a, b = self.value(n.cond), self.promote(self.value(n.iftrue)), self.promote(self.value(n.iffalse))
        t = a.type if a.type[0] in 'pf' else b.type if b.type[0] in 'pf' else S32 if a.type == b.type == S32 else U32
        if a.type[0] in 'vs' or b.type[0] in 'vs':
            return Value(f'({paren(c.code)} ? {a.code} : {b.code})', a.type, True)
        x, y = (a.code, b.code) if t in (S32, FLOAT) else (self.raw(a), self.raw(b))
        return Value(f'({paren(c.code)} ? {x} : {y})', t, a.call or b.call or c.call)

    def x_ExprList(self, n):
        vs = [self.value(e) for e in n.exprs]
        return Value('(' + ', '.join(v.code for v in vs) + ')', vs[-1].type, True)

    def x_FuncCall(self, n):
        args = [self.value(a) for a in n.args.exprs] if n.args else []
        first = []
        f = n.name
        while isinstance(f, A.UnaryOp) and f.op == '*':
            f = f.expr
        direct = isinstance(f, A.ID) and not self.find(f.name) and self.f.vars.get(f.name, ('F', S32))[0] == 'F'
        if direct:
            t = self.f.vars.get(f.name, ('F', S32))
            args = self.ordered(args, first)
            code = self.g.call(self, f.name, [self.raw(a) for a in args])
        else:
            v = self.value(n.name)
            t = v.type
            while t[0] == 'p':
                t = t[1]
            if t[0] != 'F':
                t = ('F', S32)
            args = self.ordered(args, first)
            if len(args) > 8:
                raise Error('more than 8 arguments')
            code = f'call_at({", ".join([self.raw(v)] + [self.raw(a) for a in args] + ["0u"] * (8 - len(args)))})'
        t = t[1]
        code = self.wrap(first, code)
        if n is not self.alone:
            if direct:
                self.g.used.add(self.g.called)
        elif self.last:                     # what a routine without a return leaves in r0
            code = f'last = {code}'
        if t[0] == 'v':
            return Value(code, U32, True)
        return Value(code if t == U32 else cast(t, code, True), t, True)

    # ---- statements

    def condition(self, n):
        return self.value(n).code

    def body(self, n, depth):
        """a statement as lines"""
        pad = '    ' * depth
        if n is None or isinstance(n, A.EmptyStatement):
            return [pad + ';']
        if isinstance(n, A.Compound):
            self.scopes.append({})
            out = [pad + '{']
            for s in n.block_items or ():
                out += self.body(s, depth + 1)
            self.scopes.pop()
            return out + [pad + '}']
        if isinstance(n, A.Decl):
            return self.declare(n, pad)
        if isinstance(n, A.Typedef):
            self.f.typedefs[n.name] = self.f.type(n.type)
            return []
        if isinstance(n, A.DeclList):
            return [l for d in n.decls for l in self.declare(d, pad)]
        inner = lambda s: self.body(s if isinstance(s, A.Compound) else A.Compound([s] if s else []), depth)
        if isinstance(n, A.If):
            out = [f'{pad}if ({self.condition(n.cond)})'] + inner(n.iftrue)
            if n.iffalse:
                out += [pad + 'else'] + inner(n.iffalse)
            return out
        if isinstance(n, A.While):
            return [f'{pad}while ({self.condition(n.cond)})'] + inner(n.stmt)
        if isinstance(n, A.DoWhile):
            out = [pad + 'do'] + inner(n.stmt)
            return out + [f'{pad}while ({self.condition(n.cond)});']
        if isinstance(n, A.For):
            out = []
            if isinstance(n.init, A.DeclList):
                raise Error('for with declarations')
            a = self.value(n.init).code if n.init else ''
            return out + [f'{pad}for ({a}; {self.condition(n.cond) if n.cond else ""}; {self.value(n.next).code if n.next else ""})'] + inner(n.stmt)
        if isinstance(n, A.Switch):
            return [f'{pad}switch ({self.condition(n.cond)})'] + inner(n.stmt)
        if isinstance(n, A.Case):
            out = [f'{pad}case {literal(self.value(n.expr).const)}:']
            for s in n.stmts or ():
                out += self.body(s, depth + 1)
            return out + [pad + '    ;']
        if isinstance(n, A.Default):
            out = [pad + 'default:']
            for s in n.stmts or ():
                out += self.body(s, depth + 1)
            return out + [pad + '    ;']
        if isinstance(n, A.Break):
            return [pad + 'break;']
        if isinstance(n, A.Continue):
            return [pad + 'continue;']
        if isinstance(n, A.Goto):
            return [f'{pad}goto {n.name}_;']
        if isinstance(n, A.Label):
            return [f'{pad}{n.name}_:'] + self.body(n.stmt, depth)
        if isinstance(n, A.Return):
            if n.expr is None:
                self.falls = True
                return [f'{pad}RETURN({"last" if self.last else "0u"});']
            t = self.returns if self.returns[0] != 'v' else S32
            return [f'{pad}RETURN({self.raw(self.convert(self.value(n.expr), t))});']
        self.alone = n
        return [f'{pad}{self.value(n).code};']

    def declare(self, d, pad):
        t = self.f.type(d.type)
        if 'extern' in d.storage or t[0] == 'F':
            self.f.vars.setdefault(d.name, t)
            return []
        if t[0] == 'a' and t[2] is None:
            if isinstance(d.init, A.InitList):
                t = ('a', t[1], len(d.init.exprs))
            else:
                t = ('a', t[1], len(text_bytes(d.init.value)) + 1)
        v = self.local(d.name, t)
        if d.init is None:
            return []
        if v[0] == 'var':
            e = d.init.exprs[0] if isinstance(d.init, A.InitList) else d.init
            return [pad + self.store(v, self.value(e)).code + ';']
        out = []
        if isinstance(d.init, A.InitList) or isinstance(d.init, A.Constant) and t[0] == 'a':
            out.append(f'{pad}zero(fp + {v[1]}u, {size(t)}u);')
        self.fill(v[1], t, d.init, out, pad)
        return out

    def fill(self, at, t, n, out, pad):
        if t[0] == 'a' and isinstance(n, A.Constant) and n.type == 'string':
            b = text_bytes(n.value) + b'\0'
            for i, c in enumerate(b[:t[2]]):
                if c:
                    out.append(f'{pad}w8u(fp + {at + i}u, {c}u);')
        elif isinstance(n, A.InitList) and t[0] in 'as':
            self.flat(at, t, list(n.exprs), out, pad)
        else:
            if isinstance(n, A.InitList):
                n = n.exprs[0]
            out.append(pad + self.store(('mem', f'(fp + {at}u)', t, False), self.value(n)).code + ';')

    def flat(self, at, t, items, out, pad):
        """What is in braces, with or without braces of its own for the parts"""
        parts = [(i * size(t[1]), t[1]) for i in range(t[2])] if t[0] == 'a' else list(t[1].fields.values())
        for off, pt in parts:
            if not items:
                return
            if pt[0] in 'as' and not isinstance(items[0], A.InitList) and not (isinstance(items[0], A.Constant) and items[0].type == 'string' and pt[0] == 'a'):
                self.flat(at + off, pt, items, out, pad)
            else:
                self.fill(at + off, pt, items.pop(0), out, pad)

    def write(self):
        ft = self.node.decl.type
        self.returns = self.f.type(ft)[1]
        params, before = [], []
        decls = []
        if ft.args:
            types = {d.name: d for d in self.node.param_decls or ()}
            for p in ft.args.params:
                if isinstance(p, A.EllipsisParam):
                    continue
                p = types.get(p.name, p)
                if isinstance(p, A.ID):
                    t, name = S32, p.name
                else:
                    t, name = self.f.type(p.type), p.name
                if t == VOID:
                    continue
                if t[0] == 'a':
                    t = ('p', t[1])
                if t[0] == 'F':
                    t = ('p', t)
                decls.append((name, t))
        for i, (name, t) in enumerate(decls):
            params.append(f'u32 a{i}')
            v = self.local(name, t)
            if v[0] == 'mem':
                if t[0] == 's':
                    before.append(f'    copy(fp + {v[1]}u, a{i}, {t[1].size}u);')
                    continue
            before.append('    ' + self.store(v if v[0] == 'var' else ('mem', f'(fp + {v[1]}u)', t, False), Value(f'a{i}', U32)).code + ';')
        self.falls = not ends(self.node.body)
        self.scopes.append({})
        lines = []
        for s in self.node.body.block_items or ():
            lines += self.body(s, 1)
        out = [f'u32 {self.g.label(self.program, self.name)}({", ".join(params) or "void"})', '{']
        frame = (self.frame + 7) // 8 * 8
        if frame:
            out.append(f'    const u32 fp = guest_sp -= {frame}u;')
        kinds = {}
        for n, t in self.locals:
            kinds.setdefault(ctype(t), []).append(n)
        for k, ns in kinds.items():
            for i in range(0, len(ns), 8):
                out.append(f'    {k} ' + ', '.join(f'{x} = 0' for x in ns[i:i + 8]) + ';')
        if self.last:
            out.append('    u32 last = 0;')
        for i in range(0, self.temps, 10):
            out.append('    u32 ' + ', '.join(f't{k + 1}' for k in range(i, min(self.temps, i + 10))) + ';')
        text = '\n'.join(out + before + lines)
        done = f'return guest_sp = fp + {frame}u, ' if frame else 'return '

        def ret(m):
            x = m[1]
            if frame and re.search(r'\br\d+[su]?\(|rf32|\(', x) and not re.fullmatch(r'\d+u', x):
                return f'{{ const u32 result = {x}; guest_sp = fp + {frame}u; return result; }}'
            return f'{{ {done}{x}; }}' if frame else f'return {x};'
        text = re.sub(r'RETURN\((.*)\);(?=\n|$)', ret, text)
        return len(params), text + ('\n    guest_sp = fp + %du;' % frame if frame else '') + ('\n    return last;\n}\n' if self.last else '\n    return 0;\n}\n')


def ends(n):
    """Does a statement never go on to the next one?"""
    if isinstance(n, A.Compound):
        return bool(n.block_items) and ends(n.block_items[-1])
    if isinstance(n, A.If):
        return bool(n.iffalse) and ends(n.iftrue) and ends(n.iffalse)
    if isinstance(n, (A.While, A.DoWhile, A.For)):
        return n.cond is None or isinstance(n.cond, A.Constant)
    if isinstance(n, A.Label):
        return ends(n.stmt)
    return isinstance(n, (A.Return, A.Goto))


def ctype(t):
    if t[0] == 'f':
        return 'float'
    if t[0] == 'i':
        return ('s' if t[2] else 'u') + str(t[1] * 8)
    return 'u32'


def cast(t, code, plain):
    return f'({ctype(t)}){paren(code)}'


def paren(code):
    if re.fullmatch(r'\w+', code):
        return code
    if code[0] == '(' or re.match(r'\w+\(', code):       # one pair around all of it?
        depth = 0
        for i, c in enumerate(code):
            depth += (c == '(') - (c == ')')
            if not depth and c == ')':
                if i == len(code) - 1:
                    return code
                break
    return f'({code})'


def plus(at, n):
    if not n:
        return at
    m = re.fullmatch(r'0x([0-9A-F]+)u', at)
    if m:
        return f'0x{(int(m[1], 16) + n) & 0xFFFFFFFF:08X}u'
    m = re.fullmatch(r'\(fp \+ (\d+)u\)', at)
    if m and int(m[1]) + n >= 0:
        return f'(fp + {int(m[1]) + n}u)'
    return f'({at} + {n}u)' if n > 0 else f'({at} - {-n}u)'


# ---------------------------------------------------------------- all of it

class Generator:
    def __init__(self):
        names, _, hardware = names_.load()
        self.programs = {n: names_.Program(n) for n in modules.FILES}
        names_.spread(self.programs, names)
        self.names = names
        self.by = {p: {n: a for a, n in names[p].items()} for p in names}
        self.hw = {n: a for a, n in hardware.items()}
        self.files, self.has = {}, {}
        for p in modules.FILES:
            self.has[p] = {}
            for path in sorted(glob.glob(os.path.join(MATCH, p, '*.c'))):
                f = File(path)
                for n in f.functions:
                    self.has[p].setdefault(n, f)
        self.hle = {}
        for m in re.finditer(r'(?m)^u32 (\w+)\(([^)]*)\);', open(HLE).read()):
            self.hle[m[1]] = 0 if m[2].strip() in ('', 'void') else m[2].count(',') + 1
        self.from_disc = {}
        self.used, self.called, self.guess, self.missing, self.texts, self.next, self.maps = set(), '', [], {}, {}, STRINGS, {}
        self.routines = {p: {} for p in modules.FILES}      # {address: (name, source program, file)}
        self.arity, self.lasts, self.moved = {}, [], set()
        self.sites = {}
        self.on_disc = 0
        self.choose()

    def lookup(self, program, name):
        for d in (self.by[program], self.by['main'], self.hw):
            if name in d:
                return d[name]
        r = re.fullmatch(r'(?:sub|data|ram)_([0-9A-F]{8})', name)
        return int(r[1], 16) if r else None

    def choose(self):
        """Which C each routine of each program is made from"""
        shapes = {}
        for q in modules.FILES:
            for a, s in self.programs[q].shape.items():
                n = self.names[q].get(a)
                if n in self.has[q]:
                    shapes.setdefault((n, s), (q, a))
        for p in modules.FILES:
            prog = self.programs[p]
            for a in sorted(prog.map.functions):
                n = self.names[p].get(a) or f'sub_{a:08X}'
                if n in SKIP or a >= LIBRARIES.get(p, 1 << 32) or n.startswith(LIBRARY_NAMES) and n not in ('memory',):
                    continue
                if n in self.has[p]:
                    self.routines[p][a] = (n, p, a)
                elif (n, prog.shape[a]) in shapes:
                    self.routines[p][a] = (n, *shapes[n, prog.shape[a]])
            inlined = {n for n, f in self.has[p].items() if 'inline' in f.functions[n].decl.funcspec}
            for i, n in enumerate(sorted(inlined)):
                self.routines[p][0x07C00000 + i * 4] = (n, p, 0)
            for a, (n, q, b) in self.routines[p].items():
                f = self.has[q][n].functions[n].decl.type
                ps = [x for x in f.args.params if not (isinstance(x, A.Typename) and x.name is None)] if f.args else []
                self.arity[p, n] = len(ps)

    def everywhere(self, q, p):
        """{address in q: address in p} by all routines the two share"""
        if (q, p) not in self.maps:
            votes = {}
            for a, (n, src, b) in self.routines[p].items():
                if src == q and q != p:
                    votes.setdefault(b, {})[a] = 1
                    for x, y in zip(self.programs[q].uses[b], self.programs[p].uses[a]):
                        votes.setdefault(x, {}).setdefault(y, 0)
                        votes[x][y] += 1
            self.maps[q, p] = {x: max(ys, key=ys.get) for x, ys in votes.items()}
        return self.maps[q, p]

    def label(self, p, name):
        return f'{p}_{name}'

    def text(self, b, r):
        """Where a text is: on the disc right before the routine that has it, so that it is the English one there"""
        m = self.programs[r.program].m
        at = m.data.rfind(b.rstrip(b'\0') + b'\0', 0, r.start - m.base)
        while at >= 0 and at % 4:
            at = m.data.rfind(b.rstrip(b'\0') + b'\0', 0, at + len(b) - 1)
        if b.strip(b'\0') and at >= 0 and r.start - m.base - at < 0x800:
            self.on_disc += 1
            return m.base + at
        if b not in self.texts:
            self.texts[b] = self.next
            self.next = (self.next + len(b) + 4) & ~3
        return self.texts[b]

    def target(self, r, name):
        """The routine meant by a name: (label, number of arguments)"""
        name = ALIAS.get(name, name)
        a = self.lookup(r.source, name)
        if name in self.hle:
            return name, self.hle[name]
        for p in (r.program, 'main'):
            if a is not None:
                b = a if p == r.source or names_.resident(a) else r.where.get(a) or self.everywhere(r.source, p).get(a)
                if b in self.routines[p]:
                    n = self.routines[p][b][0]
                    return self.label(p, n), self.arity[p, n]
            if (p, name) in self.arity:
                return self.label(p, name), self.arity[p, name]
        self.missing.setdefault(name, set()).add(r.program)
        return name, None

    def call(self, r, name, args):
        if name == 'overlay_start':
            return f'call_at(0x{self.lookup(r.source, name):08X}u' + ', 0u' * 8 + ')'
        label, count = self.target(r, name)
        self.called = label
        who = self.who(r, name)
        if name in ('slPutSprite', 'slDispSprite'):
            return f'draw_sprite_by({who}, 0x{r.address(name):08X}u, ' + ', '.join((args + ['0u'] * 3)[:3]) + ')'
        if name == 'slCheckOnScreen':
            return f'on_screen(0x{r.address(name):08X}u, {int(r.name == "draw_objects")}, ' + ', '.join((args + ['0u'] * 2)[:2]) + ')'
        if name in DRAWS:
            return f'(drawn_by({who}), {label}({", ".join(args)}))'
        if name == 'draw_model_tree' and r.name != name:
            return f'(tree_by({who}), {label}({", ".join(args)}))'
        if name in ('sound_play', 'sound_play_2'):
            return f'(effect_asked({args[0]}, 0u), {label}({args[0]}))'
        if name in ('sound_play_at', 'sound_play_at_2'):
            return f'(effect_asked({args[0]}, {args[1]}), {label}({args[0]}, {args[1]}))'
        if name == 'draw_map':
            return f'(before_map(), {label}({", ".join((args + ["0u"] * count)[:count])}), draw_wide_map())'
        if count is None:
            a = self.lookup(r.source, label)
            if a is not None and r.program != r.source and not names_.resident(a):
                a = r.address(label)
            if a is not None:
                self.from_disc.setdefault(label, set()).add(r.program)
                self.missing.pop(label, None)
                return f'library(0x{a:08X}u' + ''.join(f', (u32)({x})' for x in [str(len(args)), *args]).replace('(u32)', '', 1) + ')'
            return f'missing_{label}()'
        args = (args + ['0u'] * count)[:count]
        return f'{label}({", ".join(args)})'

    def who(self, r, name):
        """The place of a call, what kind of drawing it is, and which of many things it is for"""
        if name not in DRAWS and name != 'draw_model_tree':
            return ''
        r.draws = getattr(r, 'draws', 0) + 1
        site = self.sites.setdefault((r.name, 0 if r.name in WHICH else r.draws), len(self.sites) + 1)
        kind = DRAWS.get(name, 0) | (2 if r.name in RADAR else 0) | (4 if r.name == 'draw_model_tree' else 0) | \
            (16 if r.name in SHINES else 32 if r.name == 'draw_objects' and name == 'slPutSprite' else 0)
        which = re.sub(r'\{(\w+)\}', lambda m: f'(u32){r.value(A.ID(m[1])).code}', WHICH.get(r.name, '-1'))
        return f'{site}, {kind}, (int)({which})'

    def function_address(self, r, name):
        name = ALIAS.get(name, name)
        a = self.lookup(r.source, name)
        if a is None:
            raise Error(f'{name}: no address')
        if r.program != r.source and not names_.resident(a):
            a = r.address(name)
        return f'0x{a:08X}u'

    def run(self):
        os.makedirs(GEN, exist_ok=True)
        errors, total = [], 0
        head = ['/* Made by port/tools/translate.py from match/: change that, not this. */', '#include "game.h"', '#include "english.h"', '']
        tables, falls, outs = [], [], {}
        for p in modules.FILES:
            out, protos, entries = [], [], []
            for a, (n, q, b) in sorted(self.routines[p].items()):
                f = self.has[q][n]
                where = {}
                if p != q:
                    where = dict(zip(self.programs[q].uses[b], self.programs[p].uses[a]))
                    where[b] = a
                r = Routine(self, f, f.functions[n], p, q, n, where)
                r.start = a
                try:
                    count, text = r.write()
                    text = for_english(n, count, text)
                    if r.falls:
                        falls.append((len(out), a, n, p, q, f, where, r.returns != VOID))
                except Error as e:
                    errors.append(f'{p}/{n} ({os.path.relpath(f.path, MATCH)}): {e}')
                    self.routines[p][a] = (n, q, b)
                    count = self.arity[p, n]
                    ps = ', '.join(f'u32 a{i}' for i in range(count)) or 'void'
                    text = f'u32 {self.label(p, n)}({ps})\n{{\n    return not_translated("{p}_{n}");\n}}\n'
                if count != self.arity[p, n]:
                    raise SystemExit(f'{p} {n}: {count} arguments, not {self.arity[p, n]}')
                protos.append(text.split('\n')[0] + ';')
                entries.append((a, self.label(p, n), count))
                out.append(f'/* {a:08X} */\n{text}')
                total += 1
            extra = f'#include "{p}.h"\n' + ('#include "main.h"\n' if p != 'main' else '')
            write(os.path.join(GEN, p + '.h'), '\n'.join(head[:1] + protos) + '\n')
            outs[p] = '\n'.join(head[:3]) + '\n' + extra + '\n', out
            tables.append((p, entries))
        # a result that is used, of a routine that doesn't always give one: what its last call left there
        for i, a, n, p, q, f, where, gives in falls:
            if gives or self.label(p, n) in self.used:
                r = Routine(self, f, f.functions[n], p, q, n, where)
                r.start = a
                r.last = True
                text = for_english(n, self.arity[p, n], r.write()[1])
                if '(last = ' not in text and ' last = call' not in text and self.label(p, n) in self.used:
                    print('  no result, but it is used:', self.label(p, n))
                outs[p][1][i] = f'/* {a:08X} */\n{text}'
                self.lasts.append(self.label(p, n))
        for p, (start, out) in outs.items():
            write(os.path.join(GEN, p + '.c'), start + '\n'.join(out))
        t = head[:3] + [f'#include "{p}.h"' for p in modules.FILES] + ['']
        for p, entries in tables:
            t.append(f'static const Routine {p}_routines[] = {{')
            t += [f'    {{ 0x{a:08X}u, (void (*)(void)){n}, {c}, "{n}" }},' for a, n, c in entries] + ['};']
        t.append('static const Routine library_routines[] = {')
        lib = sorted((self.by['main'][n], n, c) for n, c in self.hle.items() if n in self.by['main'])
        t += [f'    {{ 0x{a:08X}u, (void (*)(void)){n}, {c}, "{n}" }},' for a, n, c in lib] + ['};', 'const Program programs[] = {']
        for p, entries in tables:
            t.append(f'    {{ "{p}", "{modules.FILES[p]}", {p}_routines, {len(entries)} }},')
        t.append(f'    {{ "library", 0, library_routines, {len(lib)} }},')
        t += ['};', f'const int program_count = {len(tables) + 1};', '', 'const Text texts[] = {']
        for b, a in self.texts.items():
            t.append(f'    {{ 0x{a:08X}u, {len(b)}, "' + ''.join(f'\\{c:03o}' for c in b) + '" },')
        t += [] if self.texts else ['    { 0, 0, "" },']
        t += ['};', f'const int text_count = {len(self.texts)};', '']
        write(os.path.join(GEN, 'tables.c'), '\n'.join(t))
        m = head[:3] + ['#include <stdio.h>', '']
        for n in sorted(self.missing):
            m.append(f'u32 missing_{n}(void) {{ static int said; if (!said++) printf("not in the port yet: {n}\\n"); return 0; }}'
                     f'  /* {", ".join(sorted(self.missing[n]))} */')
        write(os.path.join(GEN, 'missing.c'), '\n'.join(m) + '\n')
        write(os.path.join(GEN, 'missing.h'), '\n'.join(f'u32 missing_{n}(void);' for n in sorted(self.missing)) + '\n')
        a = head[:1] + [f'#define A_{n} 0x{v:08X}u' for n, v in sorted({**self.hw, **self.by['main']}.items())]
        write(os.path.join(GEN, 'addresses.h'), '\n'.join(a) + '\n')
        t = head[:1] + ['typedef struct { u32 ' + ', '.join(STAGE_PLACES) + '; } StagePlaces;', 'static const StagePlaces stage_places[7] = {']
        for i in range(1, 8):
            t.append('    { ' + ', '.join(f'0x{self.lookup(f"stage{i}", n):08X}u' for n in STAGE_PLACES) + ' },')
        write(os.path.join(GEN, 'stages.h'), '\n'.join(t + ['};', f'/* the calls that draw, from 1 on; then the one in wide.c */', f'enum {{ DRAW_SITES = {len(self.sites) + 1} }};']) + '\n')
        print(f'{total} routines in {len(modules.FILES)} programs, {len(errors)} not translated, {len(self.from_disc)} library routines run from the disc, {len(self.missing)} missing')
        for e in errors:
            print(' ', e)
        for g in self.guess[:20]:
            print('  address by its neighbour:', *g)
        print(' ', len(self.guess), 'by neighbour')
        print(f'  texts: {self.on_disc} from the disc, {len(self.texts)} from the C')
        print('  results left by the last call:', len(self.lasts))
        print('  numbers that are addresses, moved:', ', '.join(f'{n} {v:08X}' for n, v in sorted(self.moved)))
        return bool(errors)


# The English patch changed the code of these routines; src/english.c has what it does in their place.
REWRITTEN = {'set_buttons', 'part_pad_cursor', 'draw_pad_menu', 'pad_menu_step'}
# And in these only a number: the buttons that show the map, X, Y and Z (112), can be others.
RADAR_BUTTONS = {'player_face_boss': 2, 'map_task': 2}


def for_english(name, count, text):
    if name in REWRITTEN:
        args = ', '.join(f'a{i}' for i in range(count))
        return text.replace('\n{\n', f'\n{{\n    if (english)\n        return english_{name}({args});\n', 1)
    if name in RADAR_BUTTONS:
        text, n = re.subn(r'\b112\b', 'radar_buttons()', text)
        if n != RADAR_BUTTONS[name]:
            raise SystemExit(f'{name}: 112 is there {n} times')
    if name == 'map_task':
        text, n = re.subn(r'\n( *)w32s\((0x[0-9A-F]+u), \(u32\)0\);\n( *)\}\n( *)else', r'\n\1w32s(\2, (u32)english);\n\3}\n\4else', text)
        if n != 1:
            raise SystemExit('map_task: big_map_shown')
    return text


def write(path, text):
    """only if it changed, so that make has less to do"""
    if os.path.exists(path) and open(path).read() == text:
        return
    with open(path, 'w', newline='\n') as f:
        f.write(text)


if __name__ == '__main__':
    argparse.ArgumentParser().add_argument('--en', action='store_true')
    sys.exit(Generator().run())
