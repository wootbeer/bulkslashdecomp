/* A 68000. tests/m68k.py compares it with another one, instruction by instruction. */
#include "m68k.h"

static M68k *cpu;
#define D cpu->d
#define A cpu->a

enum { BYTE, WORD, LONG };
static const u32 masks[3] = { 0xFF, 0xFFFF, 0xFFFFFFFF }, tops[3] = { 0x80, 0x8000, 0x80000000u }, bytes[3] = { 1, 2, 4 };

/* ---- memory: each access takes 4 cycles ---- */

static u32 get(u32 a, int size)
{
    u32 high;

    cpu->cycles -= size == LONG ? 8 : 4;
    a &= 0xFFFFFF;
    if (size == BYTE)
        return m68k_read8(a);
    high = m68k_read16(a);
    return size == WORD ? high : high << 16 | m68k_read16((a + 2) & 0xFFFFFF);
}

static void put(u32 a, u32 v, int size)
{
    cpu->cycles -= size == LONG ? 8 : 4;
    a &= 0xFFFFFF;
    if (size == BYTE)
        m68k_write8(a, v & 0xFF);
    else if (size == WORD)
        m68k_write16(a, v & 0xFFFF);
    else {
        m68k_write16(a, v >> 16);
        m68k_write16((a + 2) & 0xFFFFFF, v & 0xFFFF);
    }
}

static u32 fetch(void)
{
    const u32 v = get(cpu->pc, WORD);
    cpu->pc += 2;
    return v;
}

static u32 fetch_size(int size)
{
    u32 v = fetch();
    if (size == LONG)
        v = v << 16 | fetch();
    return size == BYTE ? v & 0xFF : v;
}

static void push(u32 v, int size)
{
    A[7] -= bytes[size];
    put(A[7], v, size);
}

static u32 pop(int size)
{
    const u32 v = get(A[7], size);
    A[7] += bytes[size];
    return v;
}

static u32 extend(u32 v, int size) { return size == BYTE ? (u32)(s32)(s8)v : size == WORD ? (u32)(s32)(s16)v : v; }

static void set_low(u32 *reg, u32 v, int size) { *reg = (*reg & ~masks[size]) | (v & masks[size]); }

/* ---- the status ---- */

u32 m68k_status(const M68k *c)
{
    return c->trace << 15 | c->supervisor << 13 | c->mask << 8 | c->x << 4 | c->n << 3 | c->z << 2 | c->v << 1 | c->c;
}

static void set_flags(u32 v)
{
    cpu->x = v >> 4 & 1;
    cpu->n = v >> 3 & 1;
    cpu->z = v >> 2 & 1;
    cpu->v = v >> 1 & 1;
    cpu->c = v & 1;
}

void m68k_set_status(M68k *c, u32 v)
{
    cpu = c;
    if ((v >> 13 & 1) != c->supervisor) {
        const u32 sp = c->a[7];
        c->a[7] = c->other_sp;
        c->other_sp = sp;
        c->supervisor = v >> 13 & 1;
    }
    c->trace = v >> 15 & 1;
    c->mask = v >> 8 & 7;
    set_flags(v);
}

static void exception(u32 vector, u32 pc)
{
    const u32 status = m68k_status(cpu);

    m68k_set_status(cpu, (status | 0x2000) & 0x7FFF);
    push(pc, LONG);
    push(status, WORD);
    cpu->pc = get(vector * 4, LONG);
    cpu->cycles -= 14;
}

/* ---- operands ---- */

typedef struct {
    int kind;                       /* 0 data register, 1 address register, 2 memory, 3 the number itself */
    u32 at;
} Place;

static u32 indexed(u32 base)
{
    const u32 e = fetch();
    u32 i = e & 0x8000 ? A[e >> 12 & 7] : D[e >> 12 & 7];

    if (!(e & 0x800))
        i = extend(i, WORD);
    cpu->cycles -= 2;
    return base + extend(e, BYTE) + i;
}

static Place place(u32 mode, u32 reg, int size)
{
    Place p = { 2, 0 };
    const u32 step = size == BYTE && reg == 7 ? 2 : bytes[size];

    switch (mode) {
    case 0: p.kind = 0; p.at = reg; break;
    case 1: p.kind = 1; p.at = reg; break;
    case 2: p.at = A[reg]; break;
    case 3: p.at = A[reg]; A[reg] += step; break;
    case 4: p.at = A[reg] -= step; cpu->cycles -= 2; break;
    case 5: p.at = A[reg] + extend(fetch(), WORD); break;
    case 6: p.at = indexed(A[reg]); break;
    case 7:
        switch (reg) {
        case 0: p.at = extend(fetch(), WORD); break;
        case 1: p.at = fetch_size(LONG); break;
        case 2: p.at = cpu->pc; p.at += extend(fetch(), WORD); break;
        case 3: p.at = indexed(cpu->pc); break;
        default: p.kind = 3; p.at = fetch_size(size);
        }
    }
    return p;
}

static u32 value(Place p, int size)
{
    switch (p.kind) {
    case 0: return D[p.at] & masks[size];
    case 1: return A[p.at] & masks[size];
    case 2: return get(p.at, size);
    }
    return p.at;
}

static void assign(Place p, u32 v, int size)
{
    if (p.kind == 0)
        set_low(&D[p.at], v, size);
    else if (p.kind == 1)
        A[p.at] = extend(v, size);
    else if (p.kind == 2)
        put(p.at, v, size);
}

/* ---- arithmetic ---- */

static void logic_flags(u32 v, int size)
{
    cpu->n = (v & tops[size]) != 0;
    cpu->z = (v & masks[size]) == 0;
    cpu->v = cpu->c = 0;
}

static u32 add(u32 a, u32 b, u32 x, int size, int with_x)
{
    const u32 r = a + b + x, t = tops[size];
    const u32 carry = ((a & b) | ((a | b) & ~r)) & t;

    cpu->n = (r & t) != 0;
    cpu->v = ((a ^ r) & (b ^ r) & t) != 0;
    cpu->c = cpu->x = carry != 0;
    if (!with_x)
        cpu->z = 1;
    if (r & masks[size])
        cpu->z = 0;
    return r & masks[size];
}

/* a - b */
static u32 sub(u32 a, u32 b, u32 x, int size, int with_x)
{
    const u32 r = a - b - x, t = tops[size];
    const u32 borrow = ((b & ~a) | ((b | ~a) & r)) & t;

    cpu->n = (r & t) != 0;
    cpu->v = ((a ^ b) & (a ^ r) & t) != 0;
    cpu->c = cpu->x = borrow != 0;
    if (!with_x)
        cpu->z = 1;
    if (r & masks[size])
        cpu->z = 0;
    return r & masks[size];
}

static void compare(u32 a, u32 b, int size)
{
    const u32 x = cpu->x;
    sub(a, b, 0, size, 0);
    cpu->x = x;
}

static u32 add_decimal(u32 a, u32 b)
{
    u32 r = (a & 15) + (b & 15) + cpu->x, plain, carry;

    plain = a + b + cpu->x;
    if (r > 9)
        r += 6;
    r += (a & 0xF0) + (b & 0xF0);
    carry = r > 0x9F;
    if (carry)
        r += 0x60;
    cpu->v = (~plain & r & 0x80) != 0;
    cpu->n = r >> 7 & 1;
    cpu->x = cpu->c = carry;
    if (r & 0xFF)
        cpu->z = 0;
    return r & 0xFF;
}

static u32 sub_decimal(u32 a, u32 b)
{
    const u32 plain = a - b - cpu->x;
    s32 low = (s32)(a & 15) - (s32)(b & 15) - (s32)cpu->x, r = (s32)plain;
    const u32 carry = (s32)plain < 0;

    if (low < 0)
        r -= 6;
    if (carry)
        r -= 0x60;
    cpu->c = cpu->x = carry || r < 0;
    cpu->v = (plain & ~(u32)r & 0x80) != 0;
    cpu->n = (u32)r >> 7 & 1;
    if (r & 0xFF)
        cpu->z = 0;
    return (u32)r & 0xFF;
}

static int holds(u32 condition)
{
    int r;

    switch (condition >> 1) {
    case 0: r = 1; break;
    case 1: r = !cpu->c && !cpu->z; break;
    case 2: r = !cpu->c; break;
    case 3: r = !cpu->z; break;
    case 4: r = !cpu->v; break;
    case 5: r = !cpu->n; break;
    case 6: r = cpu->n == cpu->v; break;
    default: r = cpu->n == cpu->v && !cpu->z;
    }
    return r != (int)(condition & 1);
}

/* kind: 0 arithmetic, 1 logical, 2 rotate through X, 3 rotate */
static u32 shift(u32 v, u32 count, int size, u32 kind, int left)
{
    const u32 t = tops[size], m = masks[size], sign = v & t;
    u32 out = 0, i;

    cpu->v = cpu->c = 0;
    if (kind == 2)
        cpu->c = cpu->x;
    for (i = 0; i < count; i++) {
        if (left) {
            out = (v & t) != 0;
            v = (v << 1 & m) | (kind == 2 ? cpu->x : kind == 3 ? out : 0);
            if (kind == 0 && (v & t) != sign)
                cpu->v = 1;
        } else {
            out = v & 1;
            v = v >> 1 | ((kind == 0 ? sign != 0 : kind == 2 ? cpu->x : kind == 3 ? out : 0) ? t : 0);
        }
        cpu->c = out;
        if (kind != 3)
            cpu->x = out;
    }
    cpu->cycles -= (s32)count * 2;
    cpu->n = (v & t) != 0;
    cpu->z = v == 0;
    return v;
}

/* ---- the instructions, by their first four bits ---- */

static void bad(void)
{
    cpu->pc -= 2;
    exception(4, cpu->pc);
}

static void bit(u32 op, u32 number)
{
    const u32 mode = op >> 3 & 7, what = op >> 6 & 3;
    const int size = mode ? BYTE : LONG;
    const Place p = place(mode, op & 7, size);
    const u32 v = value(p, size), b = 1u << (number & (mode ? 7 : 31));

    cpu->z = !(v & b);
    if (what == 1)
        assign(p, v ^ b, size);
    else if (what == 2)
        assign(p, v & ~b, size);
    else if (what == 3)
        assign(p, v | b, size);
}

static void group0(u32 op)
{
    const u32 mode = op >> 3 & 7, reg = op & 7, what = op >> 9 & 7;
    const int size = op >> 6 & 3;
    u32 number, v;
    Place p;

    if ((op & 0x138) == 0x108) {                    /* movep */
        u32 *d = &D[what], a = A[reg] + extend(fetch(), WORD);
        int i, n = op & 0x40 ? 4 : 2;
        if (op & 0x80)
            for (i = 0; i < n; i++)
                put(a + (u32)i * 2, *d >> ((n - 1 - i) * 8), BYTE);
        else {
            for (v = 0, i = 0; i < n; i++)
                v = v << 8 | get(a + (u32)i * 2, BYTE);
            set_low(d, v, n == 4 ? LONG : WORD);
        }
        return;
    }
    if (op & 0x100) {
        bit(op, D[what]);
        return;
    }
    if (what == 4) {
        bit(op, fetch());
        return;
    }
    if (size == 3 || what == 7) {
        bad();
        return;
    }
    number = fetch_size(size);
    if (mode == 7 && reg == 4) {                    /* the flags, or the whole status */
        const u32 s = m68k_status(cpu);
        v = what == 0 ? s | number : what == 1 ? s & (size == BYTE ? number | 0xFF00 : number) : s ^ number;
        if (size == BYTE)
            set_flags(v);
        else if (cpu->supervisor)
            m68k_set_status(cpu, v & 0xA71F);
        else {
            cpu->pc -= 4;
            exception(8, cpu->pc);
        }
        return;
    }
    p = place(mode, reg, size);
    v = value(p, size);
    switch (what) {
    case 0: v |= number; logic_flags(v, size); break;
    case 1: v &= number; logic_flags(v, size); break;
    case 2: v = sub(v, number, 0, size, 0); break;
    case 3: v = add(v, number, 0, size, 0); break;
    case 5: v ^= number; logic_flags(v, size); break;
    case 6: compare(v, number, size); return;
    }
    assign(p, v, size);
}

static void move(u32 op, int size)
{
    const u32 v = value(place(op >> 3 & 7, op & 7, size), size), mode = op >> 6 & 7;

    if (mode == 1) {
        A[op >> 9 & 7] = extend(v, size);
        return;
    }
    if (mode == 4)
        cpu->cycles += 2;
    assign(place(mode, op >> 9 & 7, size), v, size);
    logic_flags(v, size);
}

static void movem(u32 op)
{
    const int size = op & 0x40 ? LONG : WORD;
    const u32 list = fetch(), mode = op >> 3 & 7, reg = op & 7;
    u32 a;
    int i;

    if (mode == 4) {
        const u32 was = A[reg];
        a = was;
        for (i = 0; i < 16; i++)
            if (list >> i & 1) {
                a -= bytes[size];
                put(a, i < 8 ? A[7 - i] : D[15 - i], size);
            }
        A[reg] = a;
        return;
    }
    a = mode == 3 ? A[reg] : place(mode, reg, size).at;
    for (i = 0; i < 16; i++)
        if (list >> i & 1) {
            u32 *r = i < 8 ? &D[i] : &A[i - 8];
            if (op & 0x400)
                *r = extend(get(a, size), size);
            else
                put(a, *r, size);
            a += bytes[size];
        }
    if (mode == 3)
        A[reg] = a;
}

static void privileged(void)
{
    cpu->pc -= 2;
    exception(8, cpu->pc);
}

static void group4(u32 op)
{
    const u32 mode = op >> 3 & 7, reg = op & 7;
    const int size = op >> 6 & 3;
    Place p;
    u32 v;

    if ((op & 0x1C0) == 0x1C0) {                    /* lea */
        A[op >> 9 & 7] = place(mode, reg, LONG).at;
        return;
    }
    if ((op & 0x1C0) == 0x180) {                    /* chk */
        const s32 n = (s16)D[op >> 9 & 7], most = (s16)value(place(mode, reg, WORD), WORD);
        cpu->z = n == 0;
        cpu->v = cpu->c = 0;
        if (n < 0 || n > most) {
            cpu->n = n < 0;
            exception(6, cpu->pc);
        }
        return;
    }
    if (op & 0x100) {
        bad();
        return;
    }
    switch (op >> 9 & 7) {
    case 0:
        p = place(mode, reg, size == 3 ? WORD : size);
        if (size == 3) {
            assign(p, m68k_status(cpu), WORD);
            return;
        }
        assign(p, sub(0, value(p, size), cpu->x, size, 1), size);
        return;
    case 1:
        if (size == 3)
            break;
        p = place(mode, reg, size);
        value(p, size);
        assign(p, 0, size);
        logic_flags(0, size);
        return;
    case 2:
        p = place(mode, reg, size == 3 ? WORD : size);
        if (size == 3) {
            set_flags(value(p, WORD));
            return;
        }
        assign(p, sub(0, value(p, size), 0, size, 0), size);
        return;
    case 3:
        if (size == 3) {
            if (!cpu->supervisor)
                privileged();
            else
                m68k_set_status(cpu, value(place(mode, reg, WORD), WORD) & 0xA71F);
            return;
        }
        p = place(mode, reg, size);
        v = ~value(p, size) & masks[size];
        assign(p, v, size);
        logic_flags(v, size);
        return;
    case 4:
        if (size == 0) {
            p = place(mode, reg, BYTE);
            assign(p, sub_decimal(0, value(p, BYTE)), BYTE);
        } else if (size == 1 && mode == 0) {
            D[reg] = D[reg] << 16 | D[reg] >> 16;
            logic_flags(D[reg], LONG);
        } else if (size == 1)
            push(place(mode, reg, LONG).at, LONG);
        else if (mode == 0) {
            if (size == 2)
                set_low(&D[reg], extend(D[reg], BYTE), WORD);
            else
                D[reg] = extend(D[reg], WORD);
            logic_flags(D[reg], size == 2 ? WORD : LONG);
        } else
            movem(op);
        return;
    case 5:
        if (op == 0x4AFC)
            break;
        p = place(mode, reg, size == 3 ? BYTE : size);
        v = value(p, size == 3 ? BYTE : size);
        logic_flags(v, size == 3 ? BYTE : size);
        if (size == 3)
            assign(p, v | 0x80, BYTE);
        return;
    case 6:
        if (size >= 2) {
            movem(op);
            return;
        }
        break;
    case 7:
        if (size == 2) {
            v = place(mode, reg, LONG).at;
            push(cpu->pc, LONG);
            cpu->pc = v;
            return;
        }
        if (size == 3) {
            cpu->pc = place(mode, reg, LONG).at;
            return;
        }
        if (size != 1)
            break;
        switch (mode) {
        case 0: case 1:
            exception(32 + (op & 15), cpu->pc);
            return;
        case 2:
            v = extend(fetch(), WORD);
            A[7] -= 4;
            put(A[7], A[reg], LONG);
            A[reg] = A[7];
            A[7] += v;
            return;
        case 3:
            A[7] = A[reg];
            v = pop(LONG);
            A[reg] = v;
            return;
        case 4: case 5:
            if (!cpu->supervisor)
                privileged();
            else if (mode == 4)
                cpu->other_sp = A[reg];
            else
                A[reg] = cpu->other_sp;
            return;
        case 6:
            if (!cpu->supervisor && (reg == 0 || reg == 2 || reg == 3)) {
                privileged();
                return;
            }
            switch (reg) {
            case 0: case 1:
                return;
            case 2:
                m68k_set_status(cpu, fetch() & 0xA71F);
                cpu->stopped = 1;
                return;
            case 3:
                v = pop(WORD);
                cpu->pc = pop(LONG);
                m68k_set_status(cpu, v & 0xA71F);
                return;
            case 5:
                cpu->pc = pop(LONG);
                return;
            case 6:
                if (cpu->v)
                    exception(7, cpu->pc);
                return;
            case 7:
                set_flags(pop(WORD));
                cpu->pc = pop(LONG);
                return;
            }
        }
    }
    bad();
}

static void group5(u32 op)
{
    const u32 mode = op >> 3 & 7, reg = op & 7, count = (op >> 9 & 7) ? op >> 9 & 7 : 8;
    const int size = op >> 6 & 3;
    Place p;

    if (size == 3) {
        const int yes = holds(op >> 8 & 15);
        if (mode == 1) {                            /* dbcc */
            const u32 to = cpu->pc + extend(fetch(), WORD);
            if (!yes) {
                set_low(&D[reg], D[reg] - 1, WORD);
                if ((D[reg] & 0xFFFF) != 0xFFFF)
                    cpu->pc = to;
            }
            cpu->cycles -= 2;
            return;
        }
        p = place(mode, reg, BYTE);
        value(p, BYTE);
        assign(p, yes ? 0xFF : 0, BYTE);
        return;
    }
    if (mode == 1) {
        A[reg] += op & 0x100 ? 0u - count : count;
        cpu->cycles -= 4;
        return;
    }
    p = place(mode, reg, size);
    assign(p, op & 0x100 ? sub(value(p, size), count, 0, size, 0) : add(value(p, size), count, 0, size, 0), size);
}

static void branch(u32 op)
{
    const u32 from = cpu->pc, to = from + (op & 0xFF ? extend(op, BYTE) : extend(fetch(), WORD));

    cpu->cycles -= 2;
    if ((op >> 8 & 15) == 1)
        push(cpu->pc, LONG);
    else if (!holds(op >> 8 & 15))
        return;
    cpu->pc = to;
}

static void divide(u32 op, int is_signed)
{
    u32 *d = &D[op >> 9 & 7];
    const u32 by = value(place(op >> 3 & 7, op & 7, WORD), WORD);

    cpu->c = 0;
    if (!by) {
        exception(5, cpu->pc);
        return;
    }
    cpu->cycles -= 130;
    if (is_signed) {
        const s64 n = (s32)*d, q = n / (s16)by, r = n % (s16)by;
        cpu->v = q != (s16)q;
        if (cpu->v) {
            cpu->n = 1;
            cpu->z = 0;
            return;
        }
        *d = (u32)r << 16 | (u16)q;
    } else {
        const u32 q = *d / by, r = *d % by;
        cpu->v = q > 0xFFFF;
        if (cpu->v) {
            cpu->n = 1;
            cpu->z = 0;
            return;
        }
        *d = r << 16 | q;
    }
    cpu->n = *d >> 15 & 1;
    cpu->z = (*d & 0xFFFF) == 0;
}

static void multiply(u32 op, int is_signed)
{
    u32 *d = &D[op >> 9 & 7];
    const u32 by = value(place(op >> 3 & 7, op & 7, WORD), WORD);

    *d = is_signed ? (u32)((s32)(s16)*d * (s32)(s16)by) : (*d & 0xFFFF) * by;
    logic_flags(*d, LONG);
    cpu->cycles -= 46;
}

/* or, sub, cmp and eor, and, add */
static void arithmetic(u32 op)
{
    const u32 kind = op >> 12, mode = op >> 3 & 7, reg = op & 7, other = op >> 9 & 7;
    const int size = op >> 6 & 3, to_place = op >> 8 & 1;
    u32 v;
    Place p;

    if (size == 3) {
        if (kind == 8)
            divide(op, to_place);
        else if (kind == 12)
            multiply(op, to_place);
        else {                                      /* with an address register: all of it, no flags */
            const int s = to_place ? LONG : WORD;
            v = extend(value(place(mode, reg, s), s), s);
            if (kind == 9)
                A[other] -= v;
            else if (kind == 13)
                A[other] += v;
            else
                compare(A[other], v, LONG);
            cpu->cycles -= 4;
        }
        return;
    }
    if (!to_place) {
        v = value(place(mode, reg, size), size);
        switch (kind) {
        case 8: v |= D[other]; logic_flags(v, size); break;
        case 9: v = sub(D[other] & masks[size], v, 0, size, 0); break;
        case 11: compare(D[other] & masks[size], v, size); return;
        case 12: v &= D[other]; logic_flags(v, size); break;
        default: v = add(D[other] & masks[size], v, 0, size, 0);
        }
        set_low(&D[other], v, size);
        return;
    }
    if (mode <= 1 && kind != 11) {
        if (kind == 9 || kind == 13 || ((kind == 8 || kind == 12) && size == BYTE)) {   /* with X, or decimal */
            const Place from = place(mode ? 4 : 0, reg, size);
            u32 a;
            v = value(from, size);
            p = place(mode ? 4 : 0, other, size);
            a = value(p, size);
            assign(p, kind == 9 ? sub(a, v, cpu->x, size, 1) : kind == 13 ? add(a, v, cpu->x, size, 1) :
                      kind == 8 ? sub_decimal(a, v) : add_decimal(a, v), size);
            return;
        }
        if (kind == 12) {                           /* exg */
            u32 *x = size == WORD && mode ? &A[other] : &D[other], *y = mode ? &A[reg] : &D[reg];
            v = *x;
            *x = *y;
            *y = v;
            cpu->cycles -= 2;
            return;
        }
        bad();
        return;
    }
    if (kind == 11 && mode == 1) {                  /* cmpm */
        v = value(place(3, reg, size), size);
        compare(value(place(3, other, size), size), v, size);
        return;
    }
    p = place(mode, reg, size);
    v = value(p, size);
    switch (kind) {
    case 8: v |= D[other] & masks[size]; logic_flags(v, size); break;
    case 9: v = sub(v, D[other] & masks[size], 0, size, 0); break;
    case 11: v ^= D[other] & masks[size]; logic_flags(v, size); break;
    case 12: v &= D[other]; logic_flags(v, size); break;
    default: v = add(v, D[other] & masks[size], 0, size, 0);
    }
    assign(p, v, size);
}

static void shifts(u32 op)
{
    const int size = op >> 6 & 3, left = op >> 8 & 1;

    if (size == 3) {
        const Place p = place(op >> 3 & 7, op & 7, WORD);
        assign(p, shift(value(p, WORD), 1, WORD, op >> 9 & 3, left), WORD);
    } else {
        const u32 n = op >> 9 & 7, count = op & 0x20 ? D[n] & 63 : n ? n : 8;
        set_low(&D[op & 7], shift(D[op & 7] & masks[size], count, size, op >> 3 & 3, left), size);
        cpu->cycles -= 2;
    }
}

static void step(void)
{
    const u32 op = fetch();

    switch (op >> 12) {
    case 0: group0(op); break;
    case 1: move(op, BYTE); break;
    case 2: move(op, LONG); break;
    case 3: move(op, WORD); break;
    case 4: group4(op); break;
    case 5: group5(op); break;
    case 6: branch(op); break;
    case 7:
        D[op >> 9 & 7] = extend(op, BYTE);
        logic_flags(op, BYTE);
        break;
    case 10: case 15:
        cpu->pc -= 2;
        exception(op >> 12 == 10 ? 10 : 11, cpu->pc);
        break;
    case 14: shifts(op); break;
    default: arithmetic(op);
    }
}

void m68k_reset(M68k *c)
{
    memset(c, 0, sizeof *c);
    cpu = c;
    c->supervisor = 1;
    c->mask = 7;
    A[7] = get(0, LONG);
    c->pc = get(4, LONG);
    c->cycles = 0;
}

void m68k_run(M68k *c, int cycles)
{
    cpu = c;
    c->cycles += cycles;
    while (c->cycles > 0) {
        const u32 level = (u32)m68k_interrupt();
        if (level > c->mask) {
            c->stopped = 0;
            exception(24 + level, c->pc);
            c->mask = level;
        }
        if (c->stopped) {
            c->cycles = 0;
            return;
        }
        step();
    }
}
