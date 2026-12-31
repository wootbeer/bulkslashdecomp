#!/usr/bin/env python3
"""Names the routines of a crash in a player's log.txt: crash.py PROGRAM LOG, with the program of the same release.

Needs nm (binutils; for bulkslash.exe x86_64-w64-mingw32-nm does as well)."""
import bisect
import os
import re
import subprocess
import sys


def names(program):
    out = subprocess.run(["nm", "-n", program], capture_output=True, text=True, check=True).stdout
    found = [(int(a, 16), n) for a, n in re.findall(r"^([0-9a-f]+) [tT] (\S+)$", out, re.M)]
    if not found:
        sys.exit(f"error: {program} has no names in it")
    base = 0
    if program.lower().endswith(".exe"):            # there nm adds where the file wants to be in memory
        head = subprocess.run(["objdump", "-p", program], capture_output=True, text=True, check=True).stdout
        base = int(re.search(r"ImageBase\s+([0-9a-f]+)", head).group(1), 16)
    return [a - base for a, _ in found], [n for _, n in found]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    program = sys.argv[1]
    places, called = names(program)
    for line in open(sys.argv[2], encoding="utf-8", errors="replace"):
        line = line.rstrip()
        m = re.search(r"([^\s+]+)\+([0-9a-f]+)$", line)
        if m and m.group(1).lower() == os.path.basename(program).lower():
            at = int(m.group(2), 16)
            i = bisect.bisect_right(places, at) - 1
            if i >= 0:
                line += f"  {called[i]}+{at - places[i]:x}"
        print(line)


if __name__ == "__main__":
    main()
