#ifndef __TRAITANT_H__
#define __TRAITANT_H__

#include <stdint.h>

extern void traitant_IT_32(void);
extern void traitant_IT_33(void);
extern void init_traitant_IT(int32_t num_IT, void (*traitant)(void));

#endif