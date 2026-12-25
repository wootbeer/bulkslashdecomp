#!/usr/bin/env python3
"""Compiles pieces of C against the original and shows what differs.

    python3 tools/trydraft.py stage1 FILE       FILE holds one or more versions of routines, each
                                                begun by a line "//// NAME"; what comes before the
                                                first such line is put before every one of them
"""
import os
import pickle
import re
import sys
import tempfile

import autodraft
import cmatch
import disc
import draftdiff


def main():
    save = '-w' in sys.argv             # keep what matches as the routine's draft, for tools/adopt.py
    program, path = [x for x in sys.argv[1:] if x != '-w'][:2]
    pieces = re.split(r'(?m)^//// *(\w+).*\n', open(path).read())
    ad = pickle.load(open(os.path.join(disc.ROOT, 'build', 'addresses.pickle'), 'rb'))
    head = pieces[0] or '#include "stage.h"\n'
    m = ad.modules[program]
    for k in range(1, len(pieces), 2):
        name, body = pieces[k], pieces[k + 1]
        draft = os.path.join(disc.ROOT, 'build', 'draft', program, name + '.c')
        if os.path.exists(draft):       # what the draft declares, unless it is declared here
            for x in re.findall(r'(?m)^(?:extern|typedef) .*\n', open(draft).read()):
                n = re.search(r'(\w+)(?:\[\w*\]|\(\))*;$', x)
                if not n or not re.search(r'(?m)^(extern|typedef).*\b%s\b.*;' % n[1], body + pieces[0]):
                    body = x + body
        text = head + body
        with tempfile.TemporaryDirectory() as work:
            p = os.path.join(work, 'x.c')
            with open(p, 'w') as f:
                f.write(text)
            s, log = cmatch.compile_all([(p, cmatch.FLAGS)], work, quiet=True)[0]
            r = dict(cmatch.routines(s)) if s else {}
            if s and log and 'rror' in log or 'undeclared' in str(log):
                print(log)
            if name not in r:
                print(f'== {k // 2 + 1} {name}: not compiled\n{log}')
                continue
            same, message, ours, theirs, _ = cmatch.compare(ad, program, name, r[name], cmatch.texts_of(s), work, alone=True)
            at = ad.find(program, name)
            print(f'== {k // 2 + 1} {name}:', 'MATCH' if same else f'{autodraft.apart(ours, theirs, m, at, ad.size[program].get(at, 0))} apart')
            if not same:
                draftdiff.show(ours, m, at)
            elif save:
                with open(draft, 'w') as f:
                    f.write('/* MATCH , by hand */\n' + text)


if __name__ == '__main__':
    main()
