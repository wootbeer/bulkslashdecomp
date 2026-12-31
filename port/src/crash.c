/* If the program crashes, log.txt says where: the place in it, and those on the stack that it may have come from.
 * port/tools/crash.py finds the names of the routines. Android makes such reports itself. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     /* dladdr, and the registers */
#endif
#include "main.h"
#include "phone.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined __linux__ && !PHONE
#include <dlfcn.h>
#include <signal.h>
#include <sys/uio.h>
#include <ucontext.h>
#include <unistd.h>
extern const char __executable_start[], etext[];        /* from the linker: the program's code */
#endif

#if defined _WIN32 || (defined __linux__ && !PHONE)
enum { PLACES = 40, WORDS = 2048 };     /* so many are written, from so much of the stack */

/* The file that an address is in, without its folder, and where in it. 0: in none */
static int file_at(u64 address, char name[64], u64 *from)
{
#ifdef _WIN32
    char path[MAX_PATH];
    HMODULE module;
    const char *slash;

    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (const char *)(uintptr_t)address, &module) ||
        !GetModuleFileNameA(module, path, sizeof path))
        return 0;
    slash = strrchr(path, '\\');
    *from = address - (u64)(uintptr_t)module;
#else
    Dl_info info;
    const char *path, *slash;

    if (!dladdr((void *)(uintptr_t)address, &info) || !info.dli_fname)
        return 0;
    path = info.dli_fname;
    slash = strrchr(path, '/');
    *from = address - (u64)(uintptr_t)info.dli_fbase;
#endif
    SDL_strlcpy(name, slash ? slash + 1 : path, 64);
    return 1;
}

static int is_our_code(u64 address)
{
#ifdef _WIN32
    MEMORY_BASIC_INFORMATION m;

    return VirtualQuery((void *)(uintptr_t)address, &m, sizeof m) && m.AllocationBase == GetModuleHandleA(NULL) &&
           m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
#else
    return address >= (u64)(uintptr_t)__executable_start && address < (u64)(uintptr_t)etext;
#endif
}

/* The system reads it: where the stack ends there is only no answer */
static int read_stack(u64 at, u64 *word)
{
#ifdef _WIN32
    SIZE_T n;
    return ReadProcessMemory(GetCurrentProcess(), (void *)(uintptr_t)at, word, sizeof *word, &n) && n == sizeof *word;
#else
    const struct iovec to = { word, sizeof *word }, from = { (void *)(uintptr_t)at, sizeof *word };
    return process_vm_readv(getpid(), &to, 1, &from, 1, 0) == (ssize_t)sizeof *word;
#endif
}

/* Each line is written at once: the next one may be too much for what is left of the program */
static void tell(const char *what, u64 pc, u64 sp)
{
    char name[64] = "?";
    u64 from = pc, word;
    int i, n = 0;

    file_at(pc, name, &from);
    log_line("CRASH: %s, at %s+%llx", what, name, (unsigned long long)from);
    log_line("in %s, stage %d, frame %d", overlay ? overlay->name : "main", stage_number + 1, frame_number());
    for (i = 0; i < WORDS && n < PLACES && sp && read_stack(sp + (u64)i * sizeof word, &word); i++)
        if (is_our_code(word) && file_at(word, name, &from)) {
            log_line("  from %s+%llx", name, (unsigned long long)from);
            n++;
        }
}
#endif

#ifdef _WIN32
/* The game has a stack of its own (state.c), and Windows doesn't look below it for who catches this: so be asked first */
static LONG CALLBACK caught(EXCEPTION_POINTERS *e)
{
    static LONG told;
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    char what[80];
    u64 pc = (u64)(uintptr_t)r->ExceptionAddress, sp = 0;

    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION && r->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION &&
        r->ExceptionCode != EXCEPTION_INT_DIVIDE_BY_ZERO && r->ExceptionCode != EXCEPTION_IN_PAGE_ERROR && r->ExceptionCode != EXCEPTION_STACK_OVERFLOW)
        return EXCEPTION_CONTINUE_SEARCH;
    if (InterlockedIncrement(&told) > 3)                    /* a driver may catch its own */
        return EXCEPTION_CONTINUE_SEARCH;
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters > 1)
        SDL_snprintf(what, sizeof what, "%s of %llx", r->ExceptionInformation[0] == 1 ? "write" : r->ExceptionInformation[0] ? "run" : "read",
                     (unsigned long long)r->ExceptionInformation[1]);
    else
        SDL_snprintf(what, sizeof what, "exception %lx", (unsigned long)r->ExceptionCode);
#ifdef _M_ARM64
    pc = e->ContextRecord->Pc;
    sp = e->ContextRecord->Sp;
#elif defined _WIN64
    pc = e->ContextRecord->Rip;
    sp = e->ContextRecord->Rsp;
#endif
    tell(what, pc, sp);
    return EXCEPTION_CONTINUE_SEARCH;
}

void crash_begin(void) { AddVectoredExceptionHandler(1, caught); }

#elif defined __linux__ && !PHONE && !defined __SANITIZE_ADDRESS__ && !defined __SANITIZE_THREAD__
/* Afterwards it happens again, and then the system does with it what it always does */
static void caught(int number, siginfo_t *info, void *registers)
{
    const mcontext_t *m = &((const ucontext_t *)registers)->uc_mcontext;
    char what[80];
    u64 pc = 0, sp = 0;

#if defined __x86_64__
    pc = (u64)m->gregs[REG_RIP];
    sp = (u64)m->gregs[REG_RSP];
#elif defined __aarch64__
    pc = m->pc;
    sp = m->sp;
#else
    (void)m;
#endif
    if (number == SIGSEGV || number == SIGBUS)
        SDL_snprintf(what, sizeof what, "signal %d for %llx", number, (unsigned long long)(uintptr_t)info->si_addr);
    else
        SDL_snprintf(what, sizeof what, "signal %d", number);
    tell(what, pc, sp);
    if (number == SIGABRT || info->si_code <= 0)            /* sent, not from the program's own code */
        raise(number);
}

void crash_begin(void)
{
    static const int numbers[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
    static char room[65536];                                /* its own stack may be what is wrong */
    const stack_t s = { .ss_sp = room, .ss_size = sizeof room };
    struct sigaction a;
    int i;

    SDL_zero(a);
    a.sa_sigaction = caught;
    a.sa_flags = SA_SIGINFO | SA_ONSTACK | (int)SA_RESETHAND;
    sigaltstack(&s, NULL);
    for (i = 0; i < (int)SDL_arraysize(numbers); i++)
        sigaction(numbers[i], &a, NULL);
}

#else
void crash_begin(void) { }
#endif
