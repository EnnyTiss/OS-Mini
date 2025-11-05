#include "horloge.h"
#include "cpu.h"
#include "console.h"
#include "ordonnanceur.h"
#include <stdio.h>
#include "processus.h"

char temps[9] = "00:00:00";

void regler_horloge(void) {
    // Envoie de la commande pour préparer le réglage de la fréquence
    outb(0x34, 0x43);

    // Calcul des octets de fréquence
    uint8_t low = ((QUARTZ / CLOCKFREQ) % 256) & 0xFF;
    uint8_t high = (QUARTZ / CLOCKFREQ) >> 8;

    // Envoi des octets de fréquence
    outb(low, 0x40);
    outb(high, 0x40);
}

// Variables pour le temps
static unsigned long nb_ticks = 0;
static uint32_t secondes = 0;
static uint32_t minutes = 0;
static uint32_t heures = 0;

void tic_PIT(void){
    // Acquitter l'interruption
    outb(0x20, 0x20);


    nb_ticks++;
    if (nb_ticks % CLOCKFREQ == 0) {
        secondes++;
        //nb_ticks = 0;
    }
    if (secondes == 60) {
        secondes = 0;
        minutes++;
    }
    if (minutes == 60) {
        minutes = 0;
        heures++;
    }

    // Formater l'heure en chaîne de caractères (HH:MM:SS)
    sprintf(temps, "%02d:%02d:%02d", heures, minutes, secondes);

    // Afficher l'heure en haut à droite
    console_write_topright(temps, 8);

    ordonnance();
}

void wait_clock(unsigned long clock) {
    if (clock == 0) return;

    actif->state = ASLEEP;
    actif->priority = 0;
    actif->wakeup_tick = clock;
    ordonnance();
}

unsigned long current_clock() {
    return nb_ticks;
}

void clock_settings(unsigned long *quartz, unsigned long *ticks) {
    if (quartz) {
        *quartz = QUARTZ;
    }
    if (ticks) {
        *ticks = QUARTZ/CLOCKFREQ;
    }
}