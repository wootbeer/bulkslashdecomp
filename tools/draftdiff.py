"""Shows drafts (build/draft/PROGRAM/NAME.c) beside the original, lined up.  python tools/draftdiff.py PROGRAM NAME..."""
import difflib
import os
import re
import sys
import tempfile

import cmatch
import disc
import sh2


def side(b, at):
    """Instructions without the addresses that only their place decides"""
    out = []
    for i in range(0, len(b) - 1, 2):
        x = sh2.decode(b[i] << 8 | b[i + 1], at + i)
        t = x.text if x else '.short %02x%02x' % (b[i], b[i + 1])
        if x and x.target is not None:
            if x.kind in ('pcl', 'pcw'):
                o = x.target - at
                n = 4 if x.kind == 'pcl' else 2
                t = t.replace('{}', '=' + b[o:o + n].hex() if 0 <= o < len(b) else '?')
            else:
                t = t.replace('{}', '+%d' % ((x.target - at - i) // 2))
        out.append(t)
    return out


def until_return(x):
    k = next((k for k, y in enumerate(x) if y == 'rts' and not any('+' in z and z[0] == 'b' and int(z.split('+')[1]) + j > k for j, z in enumerate(x[:k]))), len(x))
    return x[:k + 2]


def show(ours, m, at):
    a = until_return(side(ours, at))
    b = until_return(side(m.data[at - m.base:at - m.base + len(ours) + 40], at))
    for tag, i, j, k, l in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
        if tag == 'equal':
            if j - i > 4:
                print('      ', ' | '.join(a[i:i + 2]), '...', ' | '.join(a[j - 2:j]))
            else:
                print('      ', ' | '.join(a[i:j]))
        else:
            if i != j:
                print('  ours   ', ' | '.join(a[i:j]))
            if k != l:
                print('  original', ' | '.join(b[k:l]))


def main():
    program, names = sys.argv[1], sys.argv[2:]
    files = [n if n.endswith('.c') else os.path.join(disc.ROOT, 'build', 'draft', program, n + '.c') for n in names]
    ad = cmatch.Addresses()
    with tempfile.TemporaryDirectory() as work:
        texts = cmatch.compile_all([(f, cmatch.FLAGS) for f in files], work)
        for f, s in zip(files, texts):
            if s is None:
                continue
            with open(f) as h:
                print(re.sub(r'(?m)^(extern|#include).*\n', '', h.read()).strip())
            for n, piece in cmatch.routines(s):
                same, message, ours, theirs, at = cmatch.compare(ad, program, n, piece, cmatch.texts_of(s), os.path.join(work, 'x'), alone=True)
                print('==', n, 'MATCH' if same else message)
                if same or not ours:
                    continue
                show(ours, ad.modules[program], at)


if __name__ == '__main__':
    main()
