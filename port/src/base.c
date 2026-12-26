/* What the translated game stands on: its memory, and calls to routines by their address */
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "port.h"
#include "../gen/addresses.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/mman.h>
#endif

u8 *memory;
u32 guest_sp = 0x06001C00u + 0x01B00000u;     /* out of the way of the 1 MB the game uses */
const Program *overlay;

void memory_init(void)
{
    int i;

#ifdef _WIN32
    memory = VirtualAlloc(0, MEMORY_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
    memory = mmap(0, MEMORY_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (memory == MAP_FAILED)
        memory = 0;
#endif
    if (!memory)
        fail("Not enough memory");
    for (i = 0; i < text_count; i++)
        memcpy(at(texts[i].address), texts[i].bytes, (size_t)texts[i].size);
}

void set_overlay(const char *file)
{
    int i;

    stage_number = -1;
    for (i = 1; i < program_count - 1; i++)
        if (!strcmp(programs[i].file, file))
            overlay = &programs[i];
}

static const Routine *find(const Program *p, u32 address)
{
    int low = 0, high = p->count - 1, middle;

    while (low <= high) {
        middle = (low + high) / 2;
        if (p->routines[middle].address == address)
            return &p->routines[middle];
        if (p->routines[middle].address < address)
            low = middle + 1;
        else
            high = middle - 1;
    }
    return 0;
}

const Routine *routine_at(u32 address)
{
    const Routine *r;

    address &= MEMORY_SIZE - 1;
    r = find(&programs[0], address);
    if (!r && overlay)
        r = find(overlay, address);
    if (!r)
        r = find(&programs[program_count - 1], address);
    return r;
}

u32 call_at(u32 address, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h)
{
    const Routine *r = routine_at(address);

    if (address >= HOST_CALLS && address < HOST_CALLS + 0x1000)
        return host_call((address - HOST_CALLS) / 4, a, b, c, d);
    if (!r) {
        u32 args[8] = { a, b, c, d, e, f, g, h };
        static u32 said;
        if (said != address)
            printf("run from the disc: %08X\n", said = address);
        return sh2_run(address, 0, 8, args);
    }
    switch (r->arguments) {
    case 0: return ((u32 (*)(void))r->code)();
    case 1: return ((u32 (*)(u32))r->code)(a);
    case 2: return ((u32 (*)(u32, u32))r->code)(a, b);
    case 3: return ((u32 (*)(u32, u32, u32))r->code)(a, b, c);
    case 4: return ((u32 (*)(u32, u32, u32, u32))r->code)(a, b, c, d);
    case 5: return ((u32 (*)(u32, u32, u32, u32, u32))r->code)(a, b, c, d, e);
    case 6: return ((u32 (*)(u32, u32, u32, u32, u32, u32))r->code)(a, b, c, d, e, f);
    case 7: return ((u32 (*)(u32, u32, u32, u32, u32, u32, u32))r->code)(a, b, c, d, e, f, g);
    case 8: return ((u32 (*)(u32, u32, u32, u32, u32, u32, u32, u32))r->code)(a, b, c, d, e, f, g, h);
    }
    fail("%s has too many arguments", r->name);
    return 0;
}

u32 not_translated(const char *name)
{
    fail("%s is not translated", name);
    return 0;
}
