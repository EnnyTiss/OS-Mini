#include "masque_irq.h"
#include "cpu.h"

void masque_IRQ(uint32_t num_IRQ, bool masque) {
    uint8_t mask = inb(0x21);  // Lire l'état actuel des masques d'IRQ
    if (masque) {
        mask |= (1 << num_IRQ);  // Masquer l'IRQ
    } else {
        mask &= ~(1 << num_IRQ); // Démasquer l'IRQ
    }
    outb(mask, 0x21);  // Écrire le nouveau masque
}
