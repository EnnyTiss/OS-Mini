#ifndef HORLOGE_H
#define HORLOGE_H

#define QUARTZ 0x1234DD
#define CLOCKFREQ 50

#include <stdint.h>

extern char temps[9];

extern void regler_horloge(void);
extern void tic_PIT(void);
extern void wait_clock(unsigned long clock);
extern unsigned long current_clock(void);
extern void clock_settings(unsigned long *quartz, unsigned long *ticks);

#endif
