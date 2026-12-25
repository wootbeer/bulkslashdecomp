#!/usr/bin/env python3
"""Which of the game's own routines have no C in match/ yet.

    python3 tools/left.py

A routine that several programs share is counted in the first that has it. Sega's libraries and the C library are left out.
"""
import autodraft
import draft
import modules


# found as routines, but not: pieces of the library's start and of voice_task, and four texts of one letter
NOT_ROUTINES = {'run_main', 'voice_task_2', 'sub_060274DC'}


def main():
    w = draft.World()
    ours = left = size = 0
    for program in modules.FILES:
        everything = [a for a in autodraft.todo(w, program, True) if w.label(program, a) not in NOT_ROUTINES]
        names = [w.label(program, a) for a in autodraft.todo(w, program) if w.label(program, a) not in NOT_ROUTINES]
        ours += len(everything)
        left += len(names)
        print(f'{program}: {len(everything) - len(names)} of {len(everything)}', *names)
    print(f'{ours - left} of {ours} routines have C')


if __name__ == '__main__':
    main()
