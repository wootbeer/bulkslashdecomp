"""The best draft of some routines, and where its code differs from the original's.

python3 tools/look.py PROGRAM FILE [-option,option] ROUTINE...

FILE gets the drafts, in the form tools/trydraft.py reads: change them there and try again."""
import os
import pickle
import re
import subprocess
import sys

import disc
import draft


def main():
    program, out = sys.argv[1:3]
    ways = next((tuple(x[1:].split(',')) for x in sys.argv[3:] if x[0] == '-'), None)
    w = draft.World()
    draft.prepare(w)
    with open(os.path.join(disc.ROOT, 'build', f'learnt_{program}.pickle'), 'rb') as f:
        w.args, w.seen_args, w.by_register, w.votes, w.seen_fields, w.signs = pickle.load(f)
    draft.guess(w)
    by = {n: a for a, n in w.names[program].items()}
    with open(out, 'w') as f:
        f.write(f'#include "{w.header(program)}"\n')
        for n in sys.argv[3:]:
            if n[0] == '-':
                continue
            way = ways
            near = os.path.join(disc.ROOT, 'build', 'draft', program, n + '.c')
            if way is None and os.path.exists(near):
                with open(near) as g:
                    r = re.match(r'/\* .*?bytes, ?(.*?) \*/', g.readline())
                    way = tuple(r[1].split()) if r else ()
            try:
                e, t = draft.draft(w, program, by[n], way or (), 1)
            except Exception as x:
                e, t = '', f'/* no draft: {x!r} */'
            f.write(f'//// {n}\n{e}\n{t}\n')
    print(open(out).read())
    sys.stdout.flush()
    subprocess.run([sys.executable, os.path.join(disc.ROOT, 'tools', 'trydraft.py'), program, out])


if __name__ == '__main__':
    main()
