#include "console.h"
#include <string.h>
#include "cpu.h"
#include "horloge.h"
#include "kbd.h"
#include "ordonnanceur.h"
#include "processus.h"

int echo_in_cons = 0;

uint16_t *ptr_mem(uint32_t lig, uint32_t col){
    return (uint16_t *)(0xB8000 + 2 * (lig * 80 + col));
}

void ecrit_car(uint32_t lig, uint32_t col, char c){
    uint16_t *ptr = ptr_mem(lig, col);
    *ptr = (uint16_t)c | 0x0a00; // couleur texte vert, fond noir
}

void place_curseur(uint32_t lig, uint32_t col){
    uint16_t pos = lig * 80 + col;
    outb(0x0F, 0x3D4); // Commande pour la partie basse
    outb(pos & 0xFF, 0x3D5); // Partie basse
    outb(0x0E, 0x3D4); // Commande pour la partie haute
    outb((pos >> 8) & 0xFF, 0x3D5); // Partie haute
}

void efface_ecran(void){
    for (uint32_t lig = 0; lig < 25; lig++) {
        for (uint32_t col = 0; col < 80; col++) {
            ecrit_car(lig, col, ' ');
        }
    }
    place_curseur(0, 0);
}

void defilement(void){
    // Déplace tout le contenu d'une ligne vers le haut
    memmove(
        (void*)0xB8000,
        (void*)(0xB8000 + 2 * 80),
        2 * 80 * (25 - 1)
    );
    // Efface la dernière ligne
    for (uint32_t col = 0; col < 80; col++) {
        ecrit_car(24, col, ' ');
    }
    // Réécrit le temps en haut à droite
    console_write_topright(temps, 8);
}

void traite_car(char c){
    static uint32_t lig = 0, col = 0;
    if (c == '\n') {
        lig++;
        col = 0;
    } else if (c == '\r') {
        col = 0;
    } else if (c == '\b')
    {
        if (col > 0) {
            col--;
        } else if (lig > 0) {
            lig--;
            col = 79; // Revenir à la fin de la ligne précédente
        }
    // } else if (c == '\t') { // Tabulation
    //     // On avance jusqu'à la prochaine position de tabulation
    //     col += 8 - (col % 8);
    //     if (col >= 80) {
    //         col = 0;
    //         lig++;
    //     }
    } else if (c == 27) { // Échap
        // On ignore l'échappement pour l'instant
    } else {
        ecrit_car(lig, col, c);
        col++;
        if (col >= 80) {
            col = 0;
            lig++;
        }
    }
    if (lig >= 25) {
        defilement();
        lig = 24; // On reste sur la dernière ligne après le défilement
    }
    place_curseur(lig, col);
}

void console_putbytes(const char *s, int len){
    for (int i = 0; i < len; i++) {
        traite_car(s[i]);
    }
}

void console_write_topright(const char *s, int len) {
    uint32_t col = len < 80 ? 80 - len : 0;
    uint32_t lig = 0;
    for (int i = 0; i < len; i++) {
        ecrit_car(lig, col + i, s[i]);
    }
}

void cons_write(const char *str, unsigned long size) {
    console_putbytes(str, size);
}

/*
cons_read - Lecture sur le terminal

int cons_read(char *string, unsigned long length);

Si length est nul, cette fonction retourne 0. Sinon, elle attend que l'utilisateur ait tapé une ligne complète terminée par le caractère 13 puis transfère dans le tableau string soit la ligne entière (caractère 13 non compris), si sa longueur est strictement inférieure à length, soit les length premiers caractères de la ligne. Finalement, la fonction retourne à l'appelant le nombre de caractères effectivement transmis. Les caractères frappés et non prélevés restent dans le tampon associé au clavier et seront prélevés aux appels suivants. Le caractère de fin de ligne (13) n'est jamais transmis à l'appelant.

Lorsque length est exactement égal au nombre de caractères frappés, fin de ligne non comprise, le marqueur de fin de ligne reste dans le tampon. Le prochain appel récupèrera une ligne vide.

 * */
int cons_read(char *string, unsigned long length){
    if (length == 0){
        return 0;
    }
    unsigned long i = 0;
    while (i < length) {
        char c;
        while ((c = kbd_get_char()) == '\0') {
            // Attendre un caractère du clavier
            actif->state = BLOCKED_IO;
            actif->priority = 0;
            ordonnance();
        }
        if (c == '\n' || c == '\r') { // Fin de ligne
            break;
        }
        if (i < length) {
            string[i++] = c; // On stocke le caractère dans le tableau
        }
    }
    return i; // On retourne le nombre de caractères lus
    // char c;
    // while (i < length) {
    //     c = kbd_get_char(); // On attend un caractère du clavier
    //     if (c == '\n' || c == '\r') { // Fin de ligne
    //         break;
    //     }
    //     string[i++] = c; // On stocke le caractère dans le tableau
    //     traite_car(c); // On affiche le caractère à l'écran
    // }
    //
    // string[i] = '\0'; // On termine la chaîne de caractères
    //
    // return i; // On retourne le nombre de caractères lus
}

void cons_echo(int on) {
    // if (on) {
    //    // outb(0x01, 0x60);
    //     inb(0x60);
    // } else {
    //     // Désactiver l'écho
    //     outb(0x00, 0x60);
    // }
    echo_in_cons = on;
}