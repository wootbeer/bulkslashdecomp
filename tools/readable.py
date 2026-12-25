"""Gives the variables of a draft names, by what is put in them and what they are used for.

    python tools/readable.py PROGRAM [ROUTINE...]        shows the drafts that match, with names

Names change nothing in what the compiler makes; tools/adopt.py checks that all the same.
"""
import os
import re
import sys

from pycparser import c_ast as A, c_generator

import disc
import draft
import permute

ONE = {'objects': 'object', 'player_shots': 'shot', 'shots': 'shot', 'sparks': 'spark', 'weather': 'drop', 'parts': 'part', 'targets': 'target',
       'object_parts': 'kind', 'height_map': 'square', 'free_objects': 'free', 'object_kinds': 'kind'}
FIELD = {'position': 'place', 'flags': 'flags', 'after': 'next', 'before': 'previous', 'x': 'x', 'y': 'y', 'z': 'z', 'argument': 'argument'}
CALL = {'random': 'random_value', 'slSin': 'sine', 'slCos': 'cosine', 'slAtan': 'angle', 'slSquart': 'distance', 'slSquartFX': 'distance', 'slMulFX': 'product',
        'slDivFX': 'quotient', 'text_locate': 'text', 'slLocate': 'text', 'get_map_height': 'height', 'direction_to': 'direction', 'slHex2Dec': 'digits'}
KEYWORDS = set('auto break case char const continue default do double else enum extern float for goto if int long register return short signed sizeof static struct switch '
               'typedef union unsigned void volatile while asm inline typeof'.split())


def strip(e):
    while isinstance(e, A.Cast):
        e = e.expr
    return e


def last_field(e):
    e = strip(e)
    if isinstance(e, A.StructRef):
        return e.field.name
    return None


def base_name(e):
    e = strip(e)
    while isinstance(e, (A.ArrayRef, A.StructRef, A.UnaryOp, A.Cast)):
        e = e.name if isinstance(e, (A.ArrayRef, A.StructRef)) else e.expr
    return e.name if isinstance(e, A.ID) else None


def singular(n):
    return ONE.get(n) or (n[:-3] + 'y' if n.endswith('ies') else n[:-1] if n.endswith('s') and not n.endswith('ss') else n)


def noun(call):
    if call in CALL:
        return CALL[call]
    n = re.sub(r'^(get|find|new|choose|check|make|is|add|start|read|load|next|nearest)_', '', call)
    n = n.split('_of_')[0].split('_from')[0].split('_at')[0].split('_to_')[0]
    if call.startswith(('check_', 'is_')):
        return 'found' if len(n) > 14 else n
    return n if len(n) < 20 else n.split('_')[-1]


def difference(e):
    """a.x - b.x is dx"""
    e = strip(e)
    if isinstance(e, A.BinaryOp) and e.op in ('>>', '/', '*'):
        return difference(e.left)
    if isinstance(e, A.BinaryOp) and e.op == '-':
        f, g = last_field(e.left), last_field(e.right)
        if f in ('x', 'y', 'z') and (g == f or g is None or f):
            return 'd' + f if g == f else None
    return None


def by_value(e, names):
    e = strip(e)
    d = difference(e)
    if d:
        return d
    if isinstance(e, A.FuncCall) and isinstance(e.name, A.ID):
        return noun(e.name.name)
    if isinstance(e, A.StructRef):
        f = e.field.name
        if re.fullmatch(r'f\d+|unknown_\w+|work', f):
            return None
        return FIELD.get(f, f)
    if isinstance(e, A.UnaryOp) and e.op == '&':
        x = strip(e.expr)
        if isinstance(x, A.StructRef):
            return FIELD.get(x.field.name, x.field.name) if not re.fullmatch(r'f\d+|unknown_\w+', x.field.name) else 'p'
        b = base_name(x)
        return singular(b) if b and not re.match(r'data_|[vat]\d', b) else 'p'
    if isinstance(e, A.ArrayRef):
        b = base_name(e)
        if isinstance(strip(e.name), A.StructRef):
            f = strip(e.name).field.name
            return None if re.fullmatch(r'f\d+|unknown_\w+|work', f) else singular(f)
        if b and not re.match(r'data_|local|[vat]\d', b):
            return singular(b)
    if isinstance(e, A.UnaryOp) and e.op == '-':
        return by_value(e.expr, names)
    if isinstance(e, A.BinaryOp):
        if e.op in ('+', '-', '*', '/', '>>', '<<', '&', '%'):
            return by_value(e.left, names) or (by_value(e.right, names) if e.op in ('+', '*') else None)
    if isinstance(e, A.ID) and not re.fullmatch(r'data_\w+|[vat]\d+', e.name):
        return None if e.name in names else e.name + '_now'
    return None


PREFIX = [('obj_', 'object'), ('shot_', 'shot'), ('pshot_', 'shot'), ('spark_', 'spark'), ('part_', 'part'), ('weather_stage', 'drop'), ('run_', 'routine')]
GIVEN = {}


def given_names(w, program):
    """What decomp/args.txt and the notes in decomp/symbols.txt say of the arguments: (kind, position, argument)"""
    out = {}
    for a, n in list(w.names['main'].items()) + list(w.names[program].items()):
        note = (w.notes[program].get(a) or w.notes['main'].get(a) or '').strip() if w.notes else ''
        m = re.match(r'\(([^()]*)\)', note)
        if m:
            names = []
            for x in m[1].split(','):
                x = x.split(':')[-1].split(' of ')[0].split(' for ')[0].split(' or ')[0].strip()
                x = re.sub(r"^(the|a|an|its|by|where to|from|to) ", '', x)
                x = re.sub(r'_\d+(_\d+)*$', '', re.sub(r'\W+', '_', x.replace("'s", '')).strip('_').lower())
                names.append(x if re.fullmatch(r'[a-z][a-z_0-9]*', x) and x.count('_') <= 2 and x not in KEYWORDS else None)
            out[n] = names
    path = os.path.join(disc.ROOT, 'decomp', 'args.txt')
    if os.path.exists(path):
        for line in open(path):
            p = line.split('#')[0].replace(',', ' ').split()
            if p:
                out[p[0]] = [None if x == '-' else x for x in p[1:]]
    return out


def renamed(d, avoid=()):
    """Draft -> the same with names"""
    own = [n for _, n in d.decls if n] + [re.search(r'(\w+)(?:\[.*\])?\)?(?:\(\))?$', p)[1] for p in d.params if p != 'void']
    for t, n in d.decls:
        if n is None:
            m = re.search(r'(\w+)(?:\[[^\]]*\])*(?: = .*)?$', t, re.S)
            if m:
                own.append(m[1])
    own = [n for n in own if re.fullmatch(r'[vat]\d+|local\d*|unused\d*', n)]
    params = {re.search(r'(\w+)$', p)[1] for p in d.params if re.search(r'(\w+)$', p)}
    seen = {x.name for x in permute.walk(d.body) if isinstance(x, A.ID)} - set(own)
    taken = seen | set(avoid) | KEYWORDS
    index, value, loops, back, passed, types = {}, {}, [], set(), {}, {}
    for t, n in d.decls:
        if n:
            types[n] = t
        else:
            m = re.search(r'(\w+)(?:\[[^\]]*\])*$', t)
            if m:
                types[m[1]] = t
    for p in d.params:
        m = re.search(r'(\w+)$', p)
        if m:
            types[m[1]] = p

    def note(where, n, x):
        if x:
            where.setdefault(n, []).append(x)
    for x in permute.walk(d.body):
        if isinstance(x, A.ArrayRef):
            i, b = strip(x.subscript), strip(x.name)
            if isinstance(i, A.ID) and i.name in own:
                note(index, i.name, singular(b.name) if isinstance(b, A.ID) and not re.match(r'data_|[vat]\d|local', b.name) else 'index')
        if isinstance(x, A.Assignment) and isinstance(x.lvalue, A.ID) and x.lvalue.name in own:
            r = x.rvalue
            while isinstance(r, A.Assignment):
                r = r.rvalue
            if x.op == '=':
                note(value, x.lvalue.name, by_value(r, own))
        if isinstance(x, (A.For, A.While, A.DoWhile)):
            step = [x.next] if isinstance(x, A.For) else (x.stmt.block_items or [])[-2:]
            for s in step:
                if isinstance(s, A.UnaryOp) and s.op in ('p++', '++', 'p--', '--') and isinstance(s.expr, A.ID) and s.expr.name not in loops:
                    if x.cond is not None and any(isinstance(y, A.ID) and y.name == s.expr.name for y in permute.walk(x.cond)):
                        loops.append(s.expr.name)
        if isinstance(x, A.Return) and x.expr is not None and isinstance(strip(x.expr), A.ID):
            back.add(strip(x.expr).name)
        if isinstance(x, A.FuncCall) and x.args is not None and isinstance(x.name, A.ID):
            for k, y in enumerate(x.args.exprs):
                y = strip(y)
                if isinstance(y, A.UnaryOp) and y.op == '&':
                    y = strip(y.expr)
                if isinstance(y, A.ID) and y.name in own:
                    note(passed, y.name, (x.name.name, k))
        if isinstance(x, A.Assignment) and isinstance(strip(x.rvalue), A.ID) and strip(x.rvalue).name in own:
            f = last_field(x.lvalue)
            if f and not re.fullmatch(r'f\d+|unknown_\w+|work', f):
                note(passed, strip(x.rvalue).name, f)
    new = {}

    def give(n, name):
        name = re.sub(r'\W', '', name) or 'value'
        k, base = 1, re.sub(r'\d+$', '', name) or 'value'
        while name in taken or name in new.values():
            k += 1
            name = f'{base}{k}'
        new[n] = name
    letters = iter('ijkmnpq')
    names = [re.search(r'(\w+)$', p)[1] for p in d.params if p != 'void']
    told = GIVEN.get(d.name, [])
    if len(told) == len(names):
        for n, x in zip(names, told):
            if x and n in own:
                taken.discard(x) if x not in seen else None
                give(n, x)
    for start, x in PREFIX:
        if d.name.startswith(start) and names and names[0] in own and names[0] not in new and x not in index.get(names[0], []) and not index.get(names[0]):
            give(names[0], x)
            break
    for n in own:
        if n in new:
            continue
        if n in loops:
            name = next((c for c in letters if c not in taken), 'i')
            give(n, name)
            continue
        i, v = index.get(n, []), value.get(n, [])
        i = [x for x in i if x != 'index'] or i
        t = types.get(n, '')
        if i:
            give(n, max(sorted(set(i)), key=i.count))
        elif v:
            give(n, v[0])
        elif n.startswith('unused'):
            give(n, 'unused')
        elif t.startswith('Vector') or 'Vector ' in t:
            give(n, 'place' if '*' in t or n.startswith('local') else 'vector')
        elif 'struct' not in t and [x for x in passed.get(n, []) if isinstance(x, str)]:
            give(n, FIELD.get(*[[x for x in passed[n] if isinstance(x, str)][0]] * 2))
        elif n in back:
            give(n, 'result')
        elif '*' in t:
            give(n, 'to' if n in params else 'p')
        elif '[' in t:
            give(n, 'values')
        elif n in params:
            give(n, {0: 'which', 1: 'value', 2: 'amount', 3: 'mode'}.get(int(n[1:]) if n[1:].isdigit() else 9, 'extra'))
        else:
            give(n, 'value')
    for x in permute.walk(d.body):
        if isinstance(x, A.ID) and x.name in new:
            x.name = new[x.name]
    put = lambda s: re.sub(r'\b(\w+)\b', lambda r: new.get(r[1], r[1]), s)
    d.decls = [[t if n else put(t), new.get(n, n)] for t, n in d.decls]
    d.params = [put(p) for p in d.params]
    return d


class Expressions(c_generator.CGenerator):
    """Without brackets that are not needed, but with those that a reader wants"""
    def __init__(self):
        super().__init__(reduce_parentheses=True)

    def visit_Cast(self, n):
        return f'({self._generate_type(n.to_type, emit_declname=False)}){self._parenthesize_unless_simple(n.expr)}'

    def visit_BinaryOp(self, n):
        def side(x, right):
            s = self.visit(x)
            if isinstance(x, (A.Assignment, A.TernaryOp)):
                return f'({s})'
            if isinstance(x, A.BinaryOp):
                a, b = self.precedence_map[n.op], self.precedence_map[x.op]
                if b < a or b == a and right or n.op == '||' and x.op == '&&' or n.op in ('&', '|', '^') and x.op != n.op and x.op not in ('==', '!='):
                    return f'({s})'
            return s
        return f'{side(n.left, False)} {n.op} {side(n.right, True)}'

    def visit_Constant(self, n):
        v = n.value
        if re.fullmatch(r'-?\d+', v) and abs(int(v)) >= 0x2000 and abs(int(v)) % 10:
            return ('-' if int(v) < 0 else '') + '0x%X' % abs(int(v))
        return v


SHOW = Expressions()


def show(x):
    if isinstance(x, A.Decl):
        return SHOW.visit(x)
    if isinstance(x, A.ExprList):
        return ', '.join(show(y) for y in x.exprs)
    s = SHOW.visit(x)
    return re.sub(r'\*\(\((\w+) \*\) ', r'*(\1 *)', s)


def body(x):
    """The statements of a part, and may it go without { }"""
    items = x.block_items or [] if isinstance(x, A.Compound) else [x]
    return items


def statement(x, ind, last=False):
    pad = '    ' * ind
    if x is None or isinstance(x, A.EmptyStatement):
        return [pad + ';']
    if isinstance(x, A.Compound):
        return [y for s in x.block_items or [] for y in statement(s, ind)]
    if isinstance(x, A.If):
        return choice(x, ind)
    if isinstance(x, (A.For, A.While)):
        if isinstance(x, A.For):
            c = [show(y) if y is not None else '' for y in (x.init, x.cond, x.next)]
            head = f'for ({c[0]};{" " + c[1] if c[1] else ""};{" " + c[2] if c[2] else ""})'
        else:
            head = f'while ({show(x.cond)})'
        items = body(x.stmt)
        if not items:
            return [pad + head, pad + '    ;']
        inside = [y for s in items for y in statement(s, ind + 1)]
        if len(items) == 1 and len(inside) == 1:
            return [pad + head] + inside
        return [pad + head + ' {'] + inside + [pad + '}']
    if isinstance(x, A.DoWhile):
        return [pad + 'do {'] + [y for s in body(x.stmt) for y in statement(s, ind + 1)] + [f'{pad}}} while ({show(x.cond)});']
    if isinstance(x, A.Switch):
        out = [f'{pad}switch ({show(x.cond)}) {{']
        for s in body(x.stmt):
            if isinstance(s, (A.Case, A.Default)):
                out.append(pad + (f'case {show(s.expr)}:' if isinstance(s, A.Case) else 'default:'))
                out += [y for q in s.stmts or [] for y in statement(q, ind + 1)]
            else:
                out += statement(s, ind + 1)
        return out + [pad + '}']
    if isinstance(x, A.Label):
        return [x.name + ':'] + (statement(x.stmt, ind) if x.stmt is not None else [])
    if isinstance(x, A.Return):
        return [pad + ('return;' if x.expr is None else f'return {show(x.expr)};')]
    if isinstance(x, A.Goto):
        return [f'{pad}goto {x.name};']
    if isinstance(x, A.Break):
        return [pad + 'break;']
    if isinstance(x, A.Continue):
        return [pad + 'continue;']
    return [pad + show(x) + ';']


def choice(x, ind, lead=None):
    pad = '    ' * ind
    yes = body(x.iftrue)
    no = body(x.iffalse) if x.iffalse is not None else None
    a = [y for s in yes for y in statement(s, ind + 1)] or [pad + '    ;']
    long = len(yes) != 1 or no is not None and isinstance(yes[0], (A.If, A.For, A.While)) and len(a) > 1 and ends_if(yes[0])
    out = [(lead if lead is not None else pad) + f'if ({show(x.cond)})' + (' {' if long else '')] + a
    if no is None:
        return out + ([pad + '}'] if long else [])
    start = pad + ('} else' if long else 'else')
    if len(no) == 1 and isinstance(no[0], A.If):
        return out + choice(no[0], ind, start + ' ')
    b = [y for s in no for y in statement(s, ind + 1)] or [pad + '    ;']
    if len(no) != 1:
        return out + [start + ' {'] + b + [pad + '}']
    return out + [start] + b


def ends_if(x):
    """Would an else after this belong to it?"""
    while True:
        if isinstance(x, A.If):
            if x.iffalse is None:
                return True
            x = x.iffalse
        elif isinstance(x, (A.For, A.While)):
            x = x.stmt
        else:
            return False
        if isinstance(x, A.Compound):
            if len(x.block_items or []) != 1:
                return False
            x = x.block_items[0]


def text(d):
    used = {x.name for x in permute.walk(d.body) if isinstance(x, A.ID)}
    groups, lines = {}, []
    for t, n in d.decls:
        if n is None:
            lines.append('    ' + (re.sub(r'\{\s*', '{ ', re.sub(r';\s*\n?\s*', '; ', t)) if 'struct' in t else t) + ';')
        elif n in used:
            m = re.fullmatch(r'__typeof__\(&(\w+)\[0\]\)', t)
            groups.setdefault(t, []).append(n)
        elif n.startswith('unused'):
            lines.append(f'    {t} {n};')
    for t, ns in groups.items():
        lines.append(f'    {t} {", ".join(ns)};')
    if lines:
        lines.append('')
    star = '' if d.returns.endswith('*') else ' '
    return f'{d.returns}{star}{d.name}({", ".join(d.params)})\n{{\n' + '\n'.join(lines + statement(d.body, 1)) + '\n}\n'


def main():
    program, names = sys.argv[1], sys.argv[2:]
    w = draft.World()
    GIVEN.update(given_names(w, program))
    types = permute.typedefs(w.header(program))
    folder = os.path.join(disc.ROOT, 'build', 'draft', program)
    for f in sorted(os.listdir(folder)):
        if not f.endswith('.c') or names and f[:-2] not in names:
            continue
        source = open(os.path.join(folder, f)).read()
        if not source.startswith('/* MATCH '):
            continue
        d = permute.Draft(source, types)
        print(text(renamed(d, w.names[program].values())))


if __name__ == '__main__':
    main()
