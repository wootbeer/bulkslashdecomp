#!/usr/bin/env python3
"""Which of the game's own routines have no C in match/ yet.

    python3 tools/left.py

A routine that several programs share is counted once, in the first that has it. Two with one name but not the same code
are two. Sega's libraries and the C library are left out.
"""
import glob
import os
import re

import autodraft
import cmatch
import draft
import modules


# found as routines, but not: pieces of the library's start and of voice_task, and four texts of one letter
NOT_ROUTINES = {'run_main', 'voice_task_2', 'sub_060274DC'}
DEFINED = re.compile(r'(?m)^\w[\w \*]*?\b(\w+)\([^;{]*\)[^{}()]*\{')


def main():
    w = draft.World()
    has = {}
    for program in modules.FILES:
        has[program] = set()
        for path in glob.glob(os.path.join(cmatch.MATCH, program, '*.c')):
            with open(path) as f:
                has[program] |= set(DEFINED.findall(f.read()))
    where = {}          # (name, code) -> the programs with it
    for program in modules.FILES:
        p = w.progs[program]
        for a in sorted(p.map.functions):
            name = w.label(program, a)
            if a < autodraft.LIBRARIES.get(program, 1 << 32) and autodraft.is_c(w, program, a) and name not in NOT_ROUTINES and not name.startswith(('_', 'CPK_')):
                where.setdefault((name, p.shape[a]), []).append(program)
    done = 0
    for program in modules.FILES:
        own = [(n, programs) for (n, _), programs in where.items() if programs[0] == program]
        left = [n for n, programs in own if not any(n in has[x] for x in programs)]
        done += len(own) - len(left)
        print(f'{program}: {len(own) - len(left)} of {len(own)}', *left)
    print(f'{done} of {len(where)} routines have C')


if __name__ == '__main__':
    main()
