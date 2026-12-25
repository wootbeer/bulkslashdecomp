"""Takes drafts that nearly match and changes them a little, over and over, until they match.

    python tools/permute.py PROGRAM [-t SECONDS] [-m MOST] [-k TRIES] [-j JOBS] [ROUTINE...]

Starts from build/draft/PROGRAM/NAME.c (tools/autodraft.py) and writes there what is better. What a change does to the
meaning is not looked at: only the bytes the compiler makes of it count, and equal bytes mean the same thing.
"""
import copy
import difflib
import multiprocessing
import os
import pickle
import random
import re
import subprocess
import sys
import tempfile
import time

from pycparser import c_ast as A, c_generator, c_parser

import autodraft
import cmatch
import disc
import draft

TYPES = ['s32', 's32', 's32', 's16', 's16', 'u16', 'u32', 's8', 'u8']
GEN = c_generator.CGenerator()


def typedefs(header):
    """What the header calls its types"""
    text = subprocess.run(['cpp', '-P', '-I', os.path.join(disc.ROOT, 'match'), '-'], input=f'#include "{header}"\n', capture_output=True, text=True).stdout
    names = set(re.findall(r'(?m)^typedef [^{;]*?\b(\w+)(?:\[\w*\])*;', text)) | set(re.findall(r'(?m)^\} ?(\w+);', text)) \
        | set(re.findall(r'(?m)\} ?(\w+)(?:\[\w*\])*;$', text)) | set(re.findall(r'typedef [^;{]*?\(\*(\w+)\)', text))
    return names


class Draft:
    def __init__(self, text, names):
        body = text[text.index('\n') + 1:] if text.startswith('/*') else text
        k = [m.start() for m in re.finditer(r'(?m)^\w[^;{}\n]*\([^;{}\n]*\)\n\{', body)][-1]
        self.head = body[:k]
        fakes = names | set(re.findall(r'(?m)^typedef .*?\b(\w+);$', self.head))
        func = re.sub(r'/\*.*?\*/', '', body[k:], flags=re.S)
        odd = re.findall(r'(?m)^    (__typeof__\(.*\)) (\w+);$', func)
        func = re.sub(r'(?m)^    __typeof__\(.*\) \w+;\n', '', func)
        tree = c_parser.CParser().parse(''.join(f'typedef int {n}; ' for n in sorted(fakes)) + '\n' + func)
        f = tree.ext[-1]
        sig = re.match(r'(.*?)\b(\w+)\((.*)\)\n', func)
        self.returns, self.name = sig[1].strip(), sig[2]
        self.params = [x.strip() for x in sig[3].split(',')]
        self.decls = [list(x) for x in odd]
        items = f.body.block_items or []
        n = 0
        for x in items:
            if not isinstance(x, A.Decl):
                break
            n += 1
            t = GEN.visit(x)
            r = re.fullmatch(r'(\w+) (\w+)', t)
            self.decls.append([r[1], r[2]] if r else [t, None])
        self.body = A.Compound(items[n:])
        braces(self.body)
        self.count = 0

    def names(self):
        return [d for d in self.decls if d[1]]

    def new(self, type_, at=0):
        used = {d[1] for d in self.decls}
        while f't{self.count}' in used:
            self.count += 1
        n = f't{self.count}'
        self.decls.append([type_, n])
        return n

    def text(self):
        used = set()
        for x in walk(self.body):
            if isinstance(x, A.ID):
                used.add(x.name)
        lines = [f'    {t} {n};' if n else f'    {t};' for t, n in self.decls if n is None or n in used or n.startswith('unused')]
        body = GEN.visit(self.body)
        body = body[body.index('{') + 1:]
        text = f'{self.head}{self.returns} {self.name}({", ".join(self.params)})\n{{\n' + '\n'.join(lines) + '\n' + body.lstrip('\n')
        return re.sub(r'\n+$', '\n', text)


def fields(x):
    for s in x.__slots__:
        if s not in ('coord', '__weakref__') and s not in x.attr_names:
            yield s


def walk(x):
    yield x
    for s in fields(x):
        v = getattr(x, s)
        for y in v if isinstance(v, list) else [v]:
            if isinstance(y, A.Node):
                yield from walk(y)


def places(x, left=False):
    """Every expression in there, with how to put another in its place: (get, set, is it assigned to)"""
    for s in fields(x):
        v = getattr(x, s)
        if isinstance(v, list):
            for i, y in enumerate(v):
                if isinstance(y, A.Node):
                    yield x, s, i, y, False
                    yield from places(y)
        elif isinstance(v, A.Node):
            l = isinstance(x, A.Assignment) and s == 'lvalue' or isinstance(x, A.UnaryOp) and x.op in ('&', '++', '--', 'p++', 'p--') \
                or left and isinstance(x, (A.ArrayRef, A.StructRef)) and s == 'name'
            yield x, s, None, v, l
            yield from places(v, l)


def put(place, new):
    x, s, i, _, _ = place
    if i is None:
        setattr(x, s, new)
    else:
        getattr(x, s)[i] = new


def braces(x):
    """A body is always a list"""
    for y in list(walk(x)):
        for s in ('stmt', 'iftrue', 'iffalse'):
            if s in getattr(y, '__slots__', ()) and not isinstance(y, (A.Case, A.Default, A.Label, A.TernaryOp)):
                v = getattr(y, s)
                if v is not None and not isinstance(v, A.Compound):
                    setattr(y, s, A.Compound([v]))
                elif v is not None and v.block_items is None:
                    v.block_items = []


def lists(x):
    for y in walk(x):
        if isinstance(y, A.Compound) and y.block_items is not None:
            yield y.block_items
        if isinstance(y, (A.Case, A.Default)) and y.stmts is not None:
            yield y.stmts


EXPR = (A.ID, A.Constant, A.BinaryOp, A.UnaryOp, A.ArrayRef, A.StructRef, A.FuncCall, A.Cast, A.TernaryOp, A.Assignment)
VALUE = (A.BinaryOp, A.UnaryOp, A.ArrayRef, A.StructRef, A.FuncCall, A.Cast, A.TernaryOp)


def exprs(d, kinds=EXPR):
    return [p for p in places(d.body) if isinstance(p[3], kinds) and not (isinstance(p[0], A.StructRef) and p[1] == 'field')
            and not (isinstance(p[0], A.FuncCall) and p[1] == 'name') and not isinstance(p[0], (A.Compound, A.Case, A.Default))]


def same(a, b):
    return type(a) is type(b) and GEN.visit(a) == GEN.visit(b)


def ID(n):
    return A.ID(n)


def cast(t, e):
    return A.Cast(A.Typename(None, [], None, A.TypeDecl(None, [], None, A.IdentifierType([t]))), e)


def assign(n, e, op='='):
    return A.Assignment(op, ID(n) if isinstance(n, str) else n, e)


def statement_of(d, node):
    """The list and the place in it that holds this expression"""
    best = None
    for l in lists(d.body):
        for i, s in enumerate(l):
            if any(y is node for y in walk(s)):
                best = l, i         # the innermost comes last
    return best


# ---- the changes

def new_variable(d, r):
    c = [p for p in exprs(d, VALUE) if not p[4]]
    if not c:
        return
    p = r.choice(c)
    e = p[3]
    at = statement_of(d, e)
    if not at:
        return
    l, i = at
    if isinstance(e, A.UnaryOp) and e.op == '&':
        t = f'__typeof__({GEN.visit(e)})'
        if re.search(r'\b[vt]\d+\b', t):
            return
    else:
        t = r.choice(TYPES)
    old = [x for x in d.names() if not x[0].startswith('__')]
    n = r.choice(old)[1] if old and r.random() < .25 and not t.startswith('__') else d.new(t)
    if r.random() < .5:
        for q in list(places(l[i])):
            if q[3] is not e and not q[4] and same(q[3], e):
                put(q, ID(n))
    if r.random() < .15:            # x = e inside the expression
        put(p, assign(n, e))
        return True
    put(p, ID(n))
    s = l[i]
    k = i
    while k and r.random() < .3:
        k -= 1
    l.insert(k, assign(n, e))
    if isinstance(s, (A.While, A.For, A.DoWhile)) and r.random() < .5 and s.stmt.block_items is not None:
        s.stmt.block_items.append(assign(n, copy.deepcopy(e)))
    return True


def base_pointer(d, r):
    c = {}
    for p in exprs(d, (A.ArrayRef,)):
        if isinstance(p[0], A.StructRef) and p[1] == 'name':
            c.setdefault(GEN.visit(p[3]), []).append(p)
    c = {k: v for k, v in c.items() if not re.search(r'\b[t]\d+\b', k)}
    if not c:
        return
    k = r.choice(sorted(c))
    use = c[k]
    if r.random() < .3 and len(use) > 1:
        use = use[r.randrange(len(use)):]
    at = statement_of(d, use[0][3])
    if not at:
        return
    name = re.match(r'\w+', k)
    if not name:
        return
    n = d.new(f'__typeof__(&{name[0]}[0])')
    first = copy.deepcopy(use[0][3])
    for p in use:
        p[0].name, p[0].type = ID(n), '->'
    l, i = at if r.random() < .5 else (d.body.block_items, 0)
    l.insert(i, assign(n, A.UnaryOp('&', first)))
    return True


def put_in(d, r):
    """A variable that has one value: used in its place"""
    c = []
    for l in lists(d.body):
        for i, s in enumerate(l):
            if isinstance(s, A.Assignment) and s.op == '=' and isinstance(s.lvalue, A.ID) and re.fullmatch(r'[vt]\d+', s.lvalue.name):
                c.append((l, i, s))
    if not c:
        return
    l, i, s = r.choice(c)
    n = s.lvalue.name
    if any(isinstance(x, A.ID) and x.name == n for x in walk(s.rvalue)):
        return
    whole = r.random() < .7
    done = False
    for t in l[i + 1:]:
        for q in list(places(t)):
            if isinstance(q[3], A.ID) and q[3].name == n and not q[4]:
                put(q, copy.deepcopy(s.rvalue))
                done = True
                if not whole:
                    break
        if any(isinstance(x, A.Assignment) and isinstance(x.lvalue, A.ID) and x.lvalue.name == n for x in walk(t)):
            break
        if done and not whole:
            break
    if whole or not done:
        l.remove(s)
    return True


def change_type(d, r):
    c = [x for x in d.names() if x[0] in TYPES]
    k = r.randrange(len(c) + 1) if c else 0
    if c and k < len(c):
        t = r.choice(TYPES)
        if t == c[k][0]:
            return
        c[k][0] = t
        return True
    return parameter_type(d, r)


def parameter_type(d, r):
    c = [i for i, p in enumerate(d.params) if re.fullmatch(r'(s32|s16|u16|u32|s8|u8) \w+', p)]
    if r.random() < .3 or not c:
        if d.returns == 'void':
            return
        t = r.choice(['s32', 's16', 'u16', 's8', 'u8', 'u32'])
        if t == d.returns:
            return
        d.returns = t
        return True
    i = r.choice(c)
    t, n = d.params[i].split()
    m = r.choice(TYPES)
    d.params[i] = f'{m} {n}'
    return m != t


FLIP = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!=', '+': '+', '*': '*', '&': '&', '|': '|', '^': '^'}
NOT = {'<': '>=', '>': '<=', '<=': '>', '>=': '<', '==': '!=', '!=': '=='}


def swap(d, r):
    c = [p[3] for p in exprs(d, (A.BinaryOp,)) if p[3].op in FLIP]
    if not c:
        return
    e = r.choice(c)
    e.left, e.right, e.op = e.right, e.left, FLIP[e.op]
    return True


def regroup(d, r):
    c = [p[3] for p in exprs(d, (A.BinaryOp,)) if p[3].op in '+*&|^' and (isinstance(p[3].left, A.BinaryOp) and p[3].left.op == p[3].op or isinstance(p[3].right, A.BinaryOp) and p[3].right.op == p[3].op)]
    if not c:
        return
    e = r.choice(c)
    if isinstance(e.left, A.BinaryOp) and e.left.op == e.op:
        a, b, x = e.left.left, e.left.right, e.right
        if r.random() < .5:
            e.left, e.right = a, A.BinaryOp(e.op, b, x)
        else:
            e.left, e.right = A.BinaryOp(e.op, a, x), b
    else:
        a, b, x = e.left, e.right.left, e.right.right
        e.left, e.right = A.BinaryOp(e.op, a, b), x
    return True


def spread(d, r):
    """a * (b + c), a * b + a * c"""
    c = [p for p in exprs(d, (A.BinaryOp,)) if p[3].op in ('*', '<<') and isinstance(p[3].left, A.BinaryOp) and p[3].left.op in '+-']
    if not c:
        return
    p = r.choice(c)
    e = p[3]
    put(p, A.BinaryOp(e.left.op, A.BinaryOp(e.op, e.left.left, e.right), A.BinaryOp(e.op, e.left.right, copy.deepcopy(e.right))))
    return True


def change_cast(d, r):
    c = exprs(d, (A.Cast,))
    if c and r.random() < .5:
        p = r.choice(c)
        if r.random() < .6:
            put(p, p[3].expr)
        else:
            t = p[3].to_type.type
            if isinstance(t, A.TypeDecl) and isinstance(t.type, A.IdentifierType):
                t.type.names = [r.choice(['s32', 's16', 'u16', 'u8', 's8', 'u32'])]
        return True
    c = [p for p in exprs(d) if not p[4] and not isinstance(p[3], A.Constant)]
    if not c:
        return
    p = r.choice(c)
    put(p, cast(r.choice(['s32', 's16', 'u16', 'u8', 's8', 'u32']), p[3]))
    return True


def move(d, r):
    c = [l for l in lists(d.body) if len(l) > 1]
    if not c:
        return
    l = r.choice(c)
    i = r.randrange(len(l))
    s = l.pop(i)
    l.insert(max(0, min(len(l), i + r.choice([-3, -2, -1, -1, 1, 1, 2, 3]))), s)
    return True


def step(d, r):
    """x = a + b, x = a; x += b"""
    c = []
    for l in lists(d.body):
        for i, s in enumerate(l):
            if isinstance(s, A.Assignment) and s.op == '=':
                if isinstance(s.rvalue, A.BinaryOp) and s.rvalue.op in ('+', '-', '*', '&', '|', '^', '<<', '>>', '/'):
                    c.append((l, i, 0))
                if i and isinstance(l[i - 1], A.Assignment) and l[i - 1].op == '=' and same(l[i - 1].lvalue, s.lvalue):
                    c.append((l, i, 1))
            elif isinstance(s, A.Assignment) and i and isinstance(l[i - 1], A.Assignment) and l[i - 1].op == '=' and same(l[i - 1].lvalue, s.lvalue):
                c.append((l, i, 2))
            elif isinstance(s, A.Assignment) and s.op != '=':
                c.append((l, i, 3))
    if not c:
        return
    l, i, k = r.choice(c)
    s = l[i]
    if k == 0:
        l[i:i + 1] = [A.Assignment('=', s.lvalue, s.rvalue.left), A.Assignment(s.rvalue.op + '=', copy.deepcopy(s.lvalue), s.rvalue.right)]
    elif k == 1:
        for q in list(places(s)):
            if not q[4] and same(q[3], s.lvalue):
                put(q, copy.deepcopy(l[i - 1].rvalue))
        del l[i - 1]
    elif k == 2:
        l[i - 1:i + 1] = [A.Assignment('=', s.lvalue, A.BinaryOp(s.op[:-1], l[i - 1].rvalue, s.rvalue))]
    else:
        l[i] = A.Assignment('=', s.lvalue, A.BinaryOp(s.op[:-1], copy.deepcopy(s.lvalue), s.rvalue))
    return True


def merge(d, r):
    """One variable for two"""
    c = d.names()
    if len(c) < 2:
        return
    a, b = r.sample(c, 2)
    for x in walk(d.body):
        if isinstance(x, A.ID) and x.name == b[1]:
            x.name = a[1]
    d.decls.remove(b)
    return True


def split(d, r):
    """From here on another variable"""
    c = d.names() + [[p.split()[0], p.split()[-1]] for p in d.params if re.fullmatch(r'\w+ \w+', p) and p != 'void']
    if not c:
        return
    a = r.choice(c)
    spots = [(l, i) for l in lists(d.body) for i, s in enumerate(l) if any(isinstance(x, A.ID) and x.name == a[1] for x in walk(s))]
    if not spots:
        return
    l, i = r.choice(spots)
    n = d.new(a[0] if a[0] in TYPES else 's32')
    for s in l[i:]:
        for x in walk(s):
            if isinstance(x, A.ID) and x.name == a[1]:
                x.name = n
    if not (isinstance(l[i], A.Assignment) and isinstance(l[i].lvalue, A.ID) and l[i].lvalue.name == n):
        l.insert(i, assign(n, ID(a[1])))
    return True


def chain(d, r):
    c = []
    for l in lists(d.body):
        for i, s in enumerate(l):
            if isinstance(s, A.Assignment) and s.op == '=':
                if isinstance(s.rvalue, A.Assignment):
                    c.append((l, i, 0))
                elif i and isinstance(l[i - 1], A.Assignment) and l[i - 1].op == '=':
                    q = l[i - 1].rvalue
                    while isinstance(q, A.Assignment):
                        q = q.rvalue
                    if same(q, s.rvalue) or same(q, s.lvalue) or same(l[i - 1].lvalue, s.rvalue):
                        c.append((l, i, 1))
    if not c:
        return
    l, i, k = r.choice(c)
    s = l[i]
    if k:
        a, b = l[i - 1], s
        if r.random() < .5 and same(a.rvalue, b.rvalue):
            a, b = b, a
        l[i - 1:i + 1] = [A.Assignment('=', b.lvalue, a)]
    else:
        inner = s.rvalue
        value = inner
        while isinstance(value, A.Assignment):
            value = value.rvalue
        l[i:i + 1] = [inner, A.Assignment('=', s.lvalue, copy.deepcopy(r.choice([value, inner.lvalue])))]
        if r.random() < .3:
            l[i], l[i + 1] = l[i + 1], l[i]
    return True


def negated(c):
    if isinstance(c, A.UnaryOp) and c.op == '!':
        return c.expr
    if isinstance(c, A.BinaryOp) and c.op in NOT:
        return A.BinaryOp(NOT[c.op], c.left, c.right)
    if isinstance(c, A.BinaryOp) and c.op in ('&&', '||'):
        return A.BinaryOp('||' if c.op == '&&' else '&&', negated(c.left), negated(c.right))
    return A.UnaryOp('!', c)


def leaves(l):
    return bool(l) and isinstance(l[-1], (A.Return, A.Break, A.Continue, A.Goto))


def turn_if(d, r):
    c = [(l, i, s) for l in lists(d.body) for i, s in enumerate(l) if isinstance(s, A.If)]
    if not c:
        return
    l, i, s = r.choice(c)
    k = r.randrange(6)
    no = s.iffalse.block_items if s.iffalse else None
    yes = s.iftrue.block_items
    if k == 0 and no is not None:
        s.cond, s.iftrue, s.iffalse = negated(s.cond), s.iffalse, s.iftrue
    elif k == 1 and no is not None and leaves(yes):
        s.iffalse = None
        l[i + 1:i + 1] = no
    elif k == 1 and no is None and leaves(yes) and l[i + 1:]:
        s.iffalse = A.Compound(l[i + 1:])
        del l[i + 1:]
    elif k == 2 and no is None and l is d.body.block_items and d.returns == 'void':
        rest = l[i + 1:]
        if not rest:
            s.cond, s.iftrue = negated(s.cond), A.Compound([A.Return(None)])
            l[i + 1:] = yes
        elif leaves(yes) and len(yes) == 1:
            s.cond, s.iftrue = negated(s.cond), A.Compound(rest)
            del l[i + 1:]
    elif k == 3 and no is not None and yes and no and same(yes[-1], no[-1]):
        l.insert(i + 1, yes.pop())
        no.pop()
    elif k == 3 and no is not None and i + 1 < len(l):
        yes.append(l[i + 1])
        no.append(copy.deepcopy(l.pop(i + 1)))
    elif k == 4 and no is not None and len(yes) == len(no) == 1 and isinstance(yes[0], A.Assignment) and isinstance(no[0], A.Assignment) and same(yes[0].lvalue, no[0].lvalue):
        if r.random() < .5:
            l[i:i + 1] = [no[0], A.If(s.cond, s.iftrue, None)]
        else:
            l[i] = A.Assignment('=', yes[0].lvalue, A.TernaryOp(s.cond, yes[0].rvalue, no[0].rvalue))
    elif k == 5 and isinstance(s.cond, A.BinaryOp) and s.cond.op == '&&' and no is None:
        s.iftrue, s.cond = A.Compound([A.If(s.cond.right, s.iftrue, None)]), s.cond.left
    elif k == 5 and no is None and len(yes) == 1 and isinstance(yes[0], A.If) and not yes[0].iffalse:
        s.cond, s.iftrue = A.BinaryOp('&&', s.cond, yes[0].cond), yes[0].iftrue
    else:
        return
    return True


def turn_loop(d, r):
    c = [(l, i, s) for l in lists(d.body) for i, s in enumerate(l) if isinstance(s, (A.For, A.While, A.DoWhile))]
    if not c:
        return
    l, i, s = r.choice(c)
    if isinstance(s, A.For):
        k = r.randrange(3)
        if k == 0 and s.init is None and i:
            s.init = l.pop(i - 1) if isinstance(l[i - 1], A.Assignment) else None
        elif k == 0 and s.init is not None:
            l.insert(i, s.init)
            s.init = None
        elif k == 1 and s.cond is not None:
            l[i:i + 1] = ([s.init] if s.init else []) + [A.DoWhile(s.cond, A.Compound((s.stmt.block_items or []) + ([s.next] if s.next else [])))]
        elif s.cond is not None:
            l[i:i + 1] = ([s.init] if s.init else []) + [A.While(s.cond, A.Compound((s.stmt.block_items or []) + ([s.next] if s.next else [])))]
        else:
            return
    elif isinstance(s, A.While):
        l[i] = A.DoWhile(s.cond, s.stmt) if r.random() < .5 or not s.stmt.block_items else A.For(None, s.cond, s.stmt.block_items.pop(), s.stmt)
    else:
        if not s.stmt.block_items:
            return
        last = s.stmt.block_items[-1]
        if isinstance(last, (A.UnaryOp, A.Assignment)) and r.random() < .6:
            s.stmt.block_items.pop()
            l[i] = A.For(None, s.cond, last, s.stmt)
        else:
            l[i] = A.While(s.cond, s.stmt)
    return True


def compare(d, r):
    """x < 5, x <= 4"""
    c = [p[3] for p in exprs(d, (A.BinaryOp,)) if p[3].op in ('<', '<=', '>', '>=') and isinstance(p[3].right, A.Constant)]
    if not c:
        return
    e = r.choice(c)
    try:
        v = int(e.right.value, 0)
    except ValueError:
        return
    op, k = {'<': ('<=', -1), '<=': ('<', 1), '>': ('>=', 1), '>=': ('>', -1)}[e.op]
    e.op, e.right = op, A.Constant('int', str(v + k))
    return True


def result(d, r):
    """return e, x = e; return x"""
    c = [(l, i) for l in lists(d.body) for i, s in enumerate(l) if isinstance(s, A.Return) and s.expr is not None]
    if not c:
        return
    if r.random() < .5:
        l, i = r.choice(c)
        n = d.new(r.choice([d.returns] * 2 + ['s32'])) if d.returns in TYPES else d.new('s32')
        l[i:i + 1] = [assign(n, l[i].expr), A.Return(ID(n))]
        return True
    n = d.new(d.returns if d.returns in TYPES else 's32')
    top = d.body.block_items
    for l, i in c:
        if l is top and i == len(l) - 1:
            l[i] = assign(n, l[i].expr)
    if len(c) == 2 and isinstance(top[-2 if len(top) > 1 else 0], A.If):
        k = top[-2]
        last = top.pop()
        for l in lists(k):
            for i, s in enumerate(l):
                if isinstance(s, A.Return) and s.expr is not None:
                    l[i] = assign(n, s.expr)
        if k.iffalse is None:
            k.iffalse = A.Compound([last])
        else:
            top.append(last)
    else:
        for l, i in c:
            if isinstance(l[i], A.Return):
                l[i:i + 1] = [assign(n, l[i].expr), A.Return(ID(n))]
    top.append(A.Return(ID(n)))
    return True


def unused(d, r):
    old = [x for x in d.decls if x[1] and x[1].startswith('unused')]
    if old and r.random() < .5:
        d.decls.remove(r.choice(old))
    else:
        d.decls.insert(0 if r.random() < .5 else len(d.decls), [f's32', f'unused{r.randrange(100)}[{r.choice([1, 1, 2, 3, 4])}]'])
    return True


def order(d, r):
    if len(d.decls) < 2:
        return
    x = d.decls.pop(r.randrange(len(d.decls)))
    d.decls.insert(r.randrange(len(d.decls) + 1), x)
    return True


def again(d, r):
    """A value that was just stored is read again, or is kept in a variable"""
    c = []
    for l in lists(d.body):
        for i, s in enumerate(l[:-1]):
            if isinstance(s, A.Assignment) and s.op == '=' and not isinstance(s.lvalue, A.ID):
                c.append((l, i, s))
    if not c:
        return
    l, i, s = r.choice(c)
    if isinstance(s.rvalue, A.ID):
        for q in list(places(l[i + 1])):
            if same(q[3], s.rvalue) and not q[4]:
                put(q, copy.deepcopy(s.lvalue))
        return True
    hit = [q for q in places(l[i + 1]) if not q[4] and (same(q[3], s.lvalue))]
    if hit:
        if r.random() < .5:
            put(hit[0], s)
            del l[i]
        else:
            n = d.new(r.choice(TYPES))
            l.insert(i, assign(n, s.rvalue))
            s.rvalue = ID(n)
            for q in hit:
                put(q, ID(n))
        return True


def join(d, r):
    """x = e; and its first use: made in the use"""
    c = [(l, i, s) for l in lists(d.body) for i, s in enumerate(l[:-1]) if isinstance(s, A.Assignment) or isinstance(s, A.UnaryOp) and s.op in ('p++', 'p--', '++', '--')]
    r.shuffle(c)
    for l, i, s in c:
        x = s.lvalue if isinstance(s, A.Assignment) else s.expr
        for q in places(l[i + 1]):
            if not q[4] and same(q[3], x):
                put(q, s if isinstance(s, A.Assignment) else A.UnaryOp(s.op[-2:], s.expr))
                del l[i]
                return True


def apart_step(d, r):
    """++x or x++ in an expression: a statement of its own"""
    c = [p for p in exprs(d, (A.UnaryOp, A.Assignment)) if isinstance(p[3], A.Assignment) or p[3].op in ('++', '--', 'p++', 'p--')]
    if not c:
        return
    p = r.choice(c)
    at = statement_of(d, p[3])
    if not at or isinstance(p[0], A.For):
        return
    l, i = at
    x = p[3].lvalue if isinstance(p[3], A.Assignment) else p[3].expr
    put(p, copy.deepcopy(x))
    l.insert(i + (isinstance(p[3], A.UnaryOp) and p[3].op.startswith('p')), p[3])
    return True


CHANGES = [(new_variable, 8), (base_pointer, 2), (put_in, 6), (change_type, 7), (swap, 6), (regroup, 2), (spread, 1), (change_cast, 6), (move, 6), (step, 4),
           (merge, 4), (split, 3), (chain, 3), (turn_if, 5), (turn_loop, 3), (compare, 2), (result, 2), (unused, 1), (order, 2), (again, 3), (join, 3), (apart_step, 2)]


def change(d, r):
    n = r.choice([1, 1, 1, 2, 2, 3])
    done = []
    for _ in range(30):
        f = r.choices([x for x, _ in CHANGES], [y for _, y in CHANGES])[0]
        try:
            if f(d, r):
                done.append(f.__name__)
        except (ValueError, IndexError, AttributeError, TypeError):
            return None
        if len(done) == n:
            return done


# ---- how near

def wanted(w, program, name, at):
    """The original's instructions, with what a constant's place holds"""
    p = w.progs[program]
    out = []
    for a in sorted(p.body[at]):
        x = p.map.ins[a]
        s = x.text
        if x.target is not None:
            if x.kind in ('pcl', 'pcw'):
                n = 4 if x.kind == 'pcl' else 2
                s = s.replace('{}', '=' + p.m.data[x.target - p.m.base:x.target - p.m.base + n].hex())
            else:
                s = s.replace('{}', '+')
        out.append(s)
    return out


def made(piece, find):
    """The compiler's text in the same form"""
    values, code, label = {}, [], []
    size = 4
    for line in piece.split('\n'):
        if line.endswith(':'):
            label.append(line[:-1])
            continue
        s = line.strip().split('\t')
        if s[0] in ('.long', '.short'):
            v = s[1]
            r = re.fullmatch(r'_(\w+)([+-]\d+)?', v)
            if r:
                x = find(r[1])
                v = None if x is None else x + int(r[2] or 0)
            else:
                try:
                    v = int(v, 0)
                except ValueError:
                    v = None
            for x in label:
                values[x] = '=?' if v is None else '=%0*x' % ((8, v & 0xFFFFFFFF) if s[0] == '.long' else (4, v & 0xFFFF))
            label = []
        elif s[0] and s[0][0] not in '.!':
            label = []
            code.append(s)
    out = []
    for s in code:
        x = s[1] if len(s) > 1 else ''
        r = re.match(r'(L\w+)(,.*)?$', x)
        if r and s[0] in ('mov.l', 'mov.w'):
            x = values.get(r[1], '=?') + r[2]
        elif r:
            x = '+' + (r[2] or '')
        out.append(s[0].strip() + (' ' + x.strip() if x else ''))
    return out


KINDS = {}


def kind(s):
    if s not in KINDS:
        KINDS[s] = re.sub(r'\br\d+\b', 'r', s)
    return KINDS[s]


def distance(a, b):
    ka, kb = [kind(x) for x in a], [kind(x) for x in b]
    n = 0
    for tag, i, j, k, l in difflib.SequenceMatcher(None, ka, kb, False).get_opcodes():
        if tag == 'equal':
            for x, y in zip(a[i:j], b[k:l]):
                if x != y:
                    n += sum(p != q for p, q in zip(re.findall(r'\br\d+\b', x), re.findall(r'\br\d+\b', y)))
        else:
            for x, y in zip(ka[i:j], kb[k:l]):
                if '=?' in x and x.split(' ')[0] == y.split(' ')[0] and '=' in y:
                    n += not x.split(',')[1] == y.split(',')[1]
                else:
                    n += 3 if x.split(' ')[0] == y.split(' ')[0] else 6
            n += 6 * abs((j - i) - (l - k))
    return n


def compiled(batch):
    """[(name, way, text)] -> the distance of each, None where it does not compile"""
    out = [None] * len(batch)
    with tempfile.TemporaryDirectory(dir='/dev/shm' if os.path.isdir('/dev/shm') else None) as work:
        os.mkdir(os.path.join(work, 'src'))
        parts, files = autodraft.cut_batch(batch)[0], []
        for i, some in enumerate(parts):
            p = os.path.join(work, 'src', f'{i}.c')
            with open(p, 'w') as f:
                f.write('\n'.join([autodraft.include(batch)] + [t for _, t in some]) + '\n')
            files.append((p, cmatch.FLAGS))
        if not files:
            return out
        for i, s in enumerate(cmatch.compile_all(files, work, quiet=True)):
            for n, piece in cmatch.routines(s[0]) if s[0] else []:
                r = re.fullmatch(r'(\w+)__(\d+)', n)
                if r:
                    k = parts[i][0][0] // 16 * 16 + int(r[2])
                    code = made(piece, lambda x: FIND(re.sub(r'__\d+$', '', x)))
                    out[k] = distance(code, WANT[batch[k][0]])
    return out


def work_on(job):
    """Some routines: changed and compiled. Returns what is near"""
    todo, seed = job
    r = random.Random(seed)
    batch, ds, texts = [], [], set()
    for name, pool, k in todo:
        for _ in range(k):
            x, d = pool[min(len(pool) - 1, int(r.expovariate(1.0)))]
            d = copy.deepcopy(d)
            done = change(d, r)
            if not done:
                continue
            try:
                text = d.text()
            except (AttributeError, TypeError, ValueError):
                continue
            if text not in texts:
                texts.add(text)
                batch.append((name, ' '.join(done), text))
                ds.append(d)
    best = {name: pool[0][0] for name, pool, _ in todo}
    got = compiled(batch) if batch else []
    return len(batch), sum(x is None for x in got), [(b[0], b[1], x, b[2], d) for b, x, d in zip(batch, got, ds) if x is not None and x <= best[b[0]] + 4]


def main():
    args = sys.argv[1:]
    opts = {'-t': 300, '-m': 100, '-k': 16, '-j': os.cpu_count() or 4, '-s': 1}
    for o in opts:
        if o in args:
            i = args.index(o)
            opts[o] = float(args[i + 1])
            del args[i:i + 2]
    program, args = args[0], args[1:]
    w = draft.World()
    addresses = autodraft.address_file(w)
    by = {n: a for a, n in w.names[program].items()}
    global FIND, WANT
    with open(addresses, 'rb') as f:
        ad = pickle.load(f)
    FIND = lambda n: ad.find(program, n)
    folder = os.path.join(disc.ROOT, 'build', 'draft', program)
    names = typedefs(w.header(program))
    pools, seen, first = {}, {}, {}
    for f in sorted(os.listdir(folder)):
        n = f[:-2]
        if not f.endswith('.c') or args and n not in args:
            continue
        near = os.path.join(folder, n + '.near')
        text = open(os.path.join(folder, f)).read()
        if text.startswith('/* MATCH '):
            continue
        for text in [text] + ([open(near).read()] if os.path.exists(near) else []):
            try:
                pools.setdefault(n, []).append((None, Draft(text, names)))
            except Exception as e:
                print('not read:', n, str(e)[:100])
    pools = {n: p for n, p in pools.items() if p}
    WANT = {n: wanted(w, program, n, by[n]) for n in pools}
    cores = int(opts['-j'])
    rng = random.Random(opts['-s'])
    with multiprocessing.get_context('fork').Pool(cores) as pool:
        jobs = [(n, k, d.text()) for n, p in pools.items() for k, (_, d) in enumerate(p)]
        parts = [jobs[i:i + 64] for i in range(0, len(jobs), 64)]
        for part, xs in zip(parts, pool.map(compiled, parts, chunksize=1)):
            for (n, k, text), x in zip(part, xs):
                pools[n][k] = (x, pools[n][k][1])
                seen.setdefault(n, set()).add(text)
        for n in list(pools):
            if all(x is None for x, _ in pools[n]):
                print('not compiled:', n)
            pools[n] = sorted([y for y in pools[n] if y[0] is not None and y[0] <= opts['-m']], key=lambda y: y[0])
            if pools[n]:
                first[n] = pools[n][0][0]
            else:
                del pools[n]
        size = dict(first)
        print(len(pools), 'to work on', flush=True)
        start = time.time()
        end = start + opts['-t']
        count = failed = matched = 0
        shown = start
        waiting, turn = [], []
        while pools and (time.time() < end or waiting):
            while len(waiting) < cores + 1 and time.time() < end and pools:
                todo = []
                while sum(k for _, _, k in todo) < 192:
                    if not turn:
                        turn = list(pools)
                        rng.shuffle(turn)
                    n = turn.pop()
                    if n in pools:
                        todo.append((n, pools[n], int(opts['-k'])))
                waiting.append(pool.apply_async(work_on, ((todo, rng.random()),)))
            waiting[0].wait(.2)
            for q in [q for q in waiting if q.ready()]:
                waiting.remove(q)
                tried, bad, got = q.get()
                count += tried
                failed += bad
                for n, way, x, text, d in got:
                    if n not in pools or text in seen[n]:
                        continue
                    seen[n].add(text)
                    if x == 0:
                        ok = list(autodraft.try_all(program, [(n, way, text)], addresses, 1))[0]
                        if ok[2] != 0:
                            x = 1         # a branch, or a constant that is not known by name
                    if x == 0:
                        with open(os.path.join(folder, n + '.c'), 'w') as f:
                            f.write(f'/* MATCH , made by small changes */\n{text}')
                        print(f'{int(time.time() - start)}s MATCH {n} (from {first[n]}) {way}', flush=True)
                        del pools[n]
                        matched += 1
                        continue
                    p = pools[n]
                    best = p[0][0]
                    if x <= best + 4:
                        p.append((x, d))
                        p.sort(key=lambda y: y[0])
                        rows, kept = {}, []
                        for y in p:
                            rows[y[0]] = rows.get(y[0], 0) + 1
                            if rows[y[0]] <= 4:
                                kept.append(y)
                        pools[n] = kept[:10]
                    if x < best:
                        size[n] = x
                        with open(os.path.join(folder, n + '.near'), 'w') as f:
                            f.write(f'/* {x} away, {way} */\n{text}')
            if time.time() - shown > 60:
                shown = time.time()
                print(f'{int(shown - start)}s {count} tried, {failed} not compiled, {matched} matched, {sum(size[n] for n in pools)} away', flush=True)
    print(f'{count} tried, {failed} not compiled, {matched} matched')
    print(' '.join(f'{first[n]}>{size[n]}:{n}' for n in sorted(pools, key=lambda n: size[n])))


if __name__ == '__main__':
    main()
