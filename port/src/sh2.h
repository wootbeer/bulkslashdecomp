#ifndef SH2_H
#define SH2_H

extern u32 sh2_steps;
u32 sh2_run(u32 address, int only, int count, const u32 *args);

#endif
