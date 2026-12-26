/* The Saturn's memory, as the game's C sees it: 32-bit addresses, the high byte first.
 *
 * All of the 128 MB that its processors can address is one piece (only the pages used take up real memory), so an
 * address needs no looking up. Bits 27-31 only chose how the cache was used. */
#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <string.h>

typedef int8_t s8;
typedef uint8_t u8;
typedef int16_t s16;
typedef uint16_t u16;
typedef int32_t s32;
typedef uint32_t u32;
typedef int64_t s64;
typedef uint64_t u64;

#ifdef _MSC_VER
#include <stdlib.h>
#define SWAP16(x) _byteswap_ushort(x)
#define SWAP32(x) _byteswap_ulong(x)
#else
#define SWAP16(x) __builtin_bswap16(x)
#define SWAP32(x) __builtin_bswap32(x)
#endif

#define MEMORY_SIZE 0x08000000u
extern u8 *memory;
extern u32 guest_sp;            /* the stack for locals that need an address */

static inline u8 *at(u32 a) { return memory + (a & (MEMORY_SIZE - 1)); }

static inline u8 r8u(u32 a) { return *at(a); }
static inline s8 r8s(u32 a) { return (s8)*at(a); }
static inline u16 r16u(u32 a) { u16 v; memcpy(&v, at(a), 2); return SWAP16(v); }
static inline s16 r16s(u32 a) { return (s16)r16u(a); }
static inline u32 r32u(u32 a) { u32 v; memcpy(&v, at(a), 4); return SWAP32(v); }
static inline s32 r32s(u32 a) { return (s32)r32u(a); }
static inline float rf32(u32 a) { u32 v = r32u(a); float f; memcpy(&f, &v, 4); return f; }

static inline u8 w8u(u32 a, u32 v) { return *at(a) = (u8)v; }
static inline s8 w8s(u32 a, u32 v) { return (s8)(*at(a) = (u8)v); }
static inline u16 w16u(u32 a, u32 v) { u16 x = SWAP16((u16)v); memcpy(at(a), &x, 2); return (u16)v; }
static inline s16 w16s(u32 a, u32 v) { return (s16)w16u(a, v); }
static inline u32 w32u(u32 a, u32 v) { u32 x = SWAP32(v); memcpy(at(a), &x, 4); return v; }
static inline s32 w32s(u32 a, u32 v) { return (s32)w32u(a, v); }
static inline float wf32(u32 a, float f) { u32 v; memcpy(&v, &f, 4); w32u(a, v); return f; }

static inline u32 copy(u32 to, u32 from, u32 size) { memmove(at(to), at(from), size); return to; }
static inline void zero(u32 to, u32 size) { memset(at(to), 0, size); }

/* GCC's division for the SH-2 has no trap */
static inline s32 divs(s32 a, s32 b) { return b == 0 ? 0 : b == -1 ? (s32)(0u - (u32)a) : a / b; }
static inline s32 mods(s32 a, s32 b) { return b == 0 ? a : b == -1 ? 0 : a % b; }
static inline u32 divu(u32 a, u32 b) { return b ? a / b : 0; }
static inline u32 modu(u32 a, u32 b) { return b ? a % b : a; }

#endif
