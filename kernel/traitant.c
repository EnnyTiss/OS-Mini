#include <stdbool.h>
#include <stdio.h>
#include "console.h"
#include "cpu.h"
#include "segment.h"
#include "horloge.h"
#include "traitant.h"
#include "ordonnanceur.h"

void init_traitant_IT(int32_t num_IT, void (*traitant)(void)){
    uint32_t *IDT_entry = (uint32_t *)0x1000 + num_IT * 2; // chaque entrée est composée de 2 mots de 4 octets
    // on met KERNEL_CS sur les 16 bits supérieurs et les bits de poids faibles de l'adresse du traitant sur les 16 bits inférieurs
    IDT_entry[0] = (KERNEL_CS << 16) | ((uint32_t)traitant & 0xFFFF);
    // on met les bits de poids forts de l'adresse du traitant sur les 16 bits supérieurs et on met les bits d'accès sur les 16 bits inférieurs
    IDT_entry[1] = ((uint32_t)traitant & 0xFFFF0000) | 0x8E00;
}

