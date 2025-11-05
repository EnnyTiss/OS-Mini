#ifndef __CONSOLE_H__
#define __CONSOLE_H__
#include <stdint.h>

/*
 * This is the function called by printf to send its output to the screen. You
 * have to implement it in the kernel and in the user program.
 */
extern int echo_in_cons;

extern void console_putbytes(const char *s, int len);

extern void efface_ecran(void);

extern void place_curseur(uint32_t lig, uint32_t col);

extern void console_write_topright(const char *s, int len);

extern void cons_write(const char *str, unsigned long size);

extern int cons_read(char *string, unsigned long length);

extern void cons_echo(int on);

#endif
