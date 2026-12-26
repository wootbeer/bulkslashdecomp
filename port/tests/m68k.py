"""Compares src/m68k.c with Musashi, one random instruction at a time.

  pip install machine68k
  python port/tests/m68k.py [how many] [seed]
"""
import collections
import ctypes
import os
import random
import subprocess
import sys
import tempfile

import machine68k
from machine68k import Register as Reg

HERE = os.path.dirname(os.path.abspath(__file__))
SIZE = 0x40000
GLUE = '''
#include "m68k.h"
u8 *memory; static u8 ram[1 << 24]; int outside;
static u32 in(u32 a) { if (a >= 0x40000) outside = 1; return a; }
u32 m68k_read8(u32 a) { return ram[in(a)]; }
u32 m68k_read16(u32 a) { if (a & 1) outside = 1; return (u32)ram[in(a)] << 8 | ram[(a + 1) & 0xFFFFFF]; }
void m68k_write8(u32 a, u32 v) { ram[in(a)] = (u8)v; }
void m68k_write16(u32 a, u32 v) { if (a & 1) outside = 1; ram[in(a)] = (u8)(v >> 8); ram[(a + 1) & 0xFFFFFF] = (u8)v; }
int m68k_interrupt(void) { return 0; }
static M68k c;
u8 *test_ram(void) { return ram; }
/* r: d0-7, a0-7, usp, pc, sr */
int test_step(u32 *r)
{
    int i;
    memset(&c, 0, sizeof c); c.supervisor = 1; outside = 0;
    for (i = 0; i < 8; i++) { c.d[i] = r[i]; c.a[i] = r[8 + i]; }
    c.other_sp = r[16]; c.pc = r[17]; m68k_set_status(&c, r[18]);
    m68k_run(&c, 1);
    for (i = 0; i < 8; i++) { r[i] = c.d[i]; r[8 + i] = c.a[i]; }
    r[16] = c.other_sp; r[17] = c.pc; r[18] = m68k_status(&c);
    return outside;
}
'''


def main():
    count, seed = int(sys.argv[1]) if len(sys.argv) > 1 else 200000, int(sys.argv[2]) if len(sys.argv) > 2 else 1
    d = tempfile.mkdtemp()
    with open(d + '/glue.c', 'w') as f:
        f.write(GLUE)
    subprocess.run(['cc', '-O1', '-shared', '-fPIC', '-I', HERE + '/../src', '-o', d + '/m.so', d + '/glue.c', HERE + '/../src/m68k.c'], check=True)
    ours = ctypes.CDLL(d + '/m.so')
    ours.test_ram.restype = ctypes.c_void_p
    ram = (ctypes.c_uint8 * SIZE).from_address(ours.test_ram())
    m = machine68k.Machine(machine68k.CPUType.M68000, SIZE // 1024)
    cpu, mem = m.cpu, m.mem
    hit = []
    mem.set_invalid_func(lambda *a: hit.append(1))
    rnd = random.Random(seed)
    cpu.pulse_reset()
    regs = [getattr(Reg, f'D{i}') for i in range(8)] + [getattr(Reg, f'A{i}') for i in range(8)]
    base = bytes(rnd.randrange(256) for _ in range(SIZE))
    vectors = b''.join((0x30000 + i * 16).to_bytes(4, 'big') for i in range(256))
    base = vectors + base[len(vectors):]
    mem.w_block(0, base)
    ram[:] = base
    wrong, done, kinds = collections.Counter(), 0, set()
    for n in range(count):
        op = rnd.randrange(0x10000)
        if op >> 12 in (10, 15) or op in (0x4E70, 0x4E72):
            continue
        words = [op] + [rnd.choice([rnd.randrange(0x10000), rnd.randrange(4), rnd.randrange(0, 0x4000, 2)]) & 0xFFFF for _ in range(4)]
        code = b''.join(w.to_bytes(2, 'big') for w in words)
        pc = 0x20000
        r = [rnd.choice([rnd.getrandbits(32), rnd.randrange(0, 0x8000, 2), 0xFFFFFFFF, 0x80000000, rnd.randrange(16)]) for _ in range(8)]
        if op & 0xB1F0 == 0x8100 or op & 0xFFF8 == 0x4800:   # decimal: with digits up to 9
            r = [int(str(rnd.randrange(100)), 16) for _ in range(8)]
        r += [rnd.randrange(0x10000, 0x18000, 2) for _ in range(8)] + [0x19000, pc, 0x2700 | rnd.randrange(32)]
        before = list(r)
        mem.w_block(pc, code)
        ctypes.memmove(ctypes.addressof(ram) + pc, code, 10)
        cpu.w_sr(r[18])
        for x, v in zip(regs, r):
            cpu.w_reg(x, v)
        cpu.w_usp(r[16])
        cpu.w_pc(pc)
        hit.clear()
        cpu.execute(1)
        theirs = [cpu.r_reg(x) for x in regs] + [cpu.r_usp() if cpu.r_sr() & 0x2000 else cpu.r_isp(), cpu.r_pc(), cpu.r_sr()]
        a = (ctypes.c_uint32 * 19)(*r)
        outside = ours.test_step(a)
        mine = list(a)
        got = mem.r_block(0, SIZE)
        same = bytes(got) == bytes(ram)
        name = cpu.disassemble(pc)[1].split()[0]
        ignore = 0
        if name == 'dc.w' or name in ('abcd', 'sbcd', 'nbcd') and op & (8 if name != 'nbcd' else 0x38):
            hit.append(1)                       # no instruction; decimal from memory, where the digits may be anything
        if name in ('abcd', 'sbcd', 'nbcd'):
            ignore = 10                         # N and V mean nothing
        if name.startswith('div') and mine[18] & 2 and theirs[18] & 2:
            ignore = 13                         # N, Z and C mean nothing when it doesn't fit
        if name == 'chk':
            ignore = 15
        if name.startswith('div') and (theirs[17] == 0x30050 or before[op >> 9 & 7] == 0x80000000):
            hit.append(1)                       # by zero: C means nothing; Musashi's own answer to 80000000 / -1
        if theirs[17] == pc and op >> 12 != 6:
            hit.append(1)                       # it was still busy with an exception
        bad = not outside and not hit and (mine[:18] != theirs[:18] or (mine[18] ^ theirs[18]) & ~ignore or not same and name != 'chk')
        if not outside and not hit:
            done += 1
            kinds.add(name.split('.')[0])
        if bad:
            wrong[name] += 1
            if wrong[name] <= 2:
                print(f'{op:04X}', cpu.disassemble(pc)[1], '' if same else 'MEMORY')
                for i, (x, y, z) in enumerate(zip(before, mine, theirs)):
                    if y != z:
                        print(f'   {"d0 d1 d2 d3 d4 d5 d6 d7 a0 a1 a2 a3 a4 a5 a6 a7 usp pc sr".split()[i]}: {x:X} -> {y:X}, not {z:X}')
        if not same:
            mem.w_block(0, base)
            ram[:] = base
    print(f'{done} instructions of {len(kinds)} kinds compared, {sum(wrong.values())} differ', dict(wrong))
    return bool(wrong)


if __name__ == '__main__':
    sys.exit(main())
