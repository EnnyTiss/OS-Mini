#include "shell.h"
#include "console.h"
#include "processus.h"
#include "string.h"
#include <stdlib.h>

#define MAX_CMD_LEN 128
#define MAX_HISTORY 128

char* history[MAX_HISTORY];

extern void exit(int retval);

void afficher_processus(void) {
    cons_write("Liste des processus :\n", 22);
    for (int i = 0; i < NBPROC; i++) {
        if (all_processus[i] != NULL) {
            processus_t *proc = all_processus[i];
            char buffer[64];

            snprintf(buffer, sizeof(buffer), "PID: %d, Etat: %d, Nom: %s\n",
                     proc->pid, proc->state, proc->name);
            cons_write(buffer, strlen(buffer));
        }
    }
}

extern void run_all_tests(void);
extern void run_test(int n);

char *trim(char *str) {
    // Supprimer les espaces en début
    while (*str == ' ' || *str == '\t' || *str == '\n') str++;

    // Si tout est vide
    if (*str == '\0') return str;

    // Supprimer les espaces en fin
    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n')) {
        *end = '\0';
        end--;
    }

    return str;
}

void print_help(void) {
    cons_write("Commandes disponibles :\n", 24);
    cons_write(" - ps : Afficher les informations sur les processus existants\n", 62);
    cons_write(" - clear : Effacer l'ecran\n", 27);
    cons_write(" - echo : Faire passer l'affichage en mode echo on ou echo off\n", 63);
    cons_write(" - exit : Quitter le shell\n", 27);
    cons_write(" - tests : Lancer tous les tests du noyau\n", 42);
    cons_write(" - test <n> : Lancer le test n du noyau\n", 40);
    cons_write(" - noui : Afficher le logo du noyau et un message de bienvenue\n", 63);
    cons_write(" - help : Afficher cette aide\n", 30);
}

void noui(void) {
    /* print this :
    *



    Q                                    TA                   SC
    UTSA       TA TTA      TT TSTF  T    STA  TT     TGMTA   S TTA
    XXWWWA     TUTTTA  T TTTTAAATTTTTA   TTTTTTTS   LTTTTTTLTTTTTTA
    11ZZZA      WWA  VVUUUA      TTTTTA   TTTA       STTA   TTTR
    44W443Y2A   11   YYYXA        AUUUT   TTTA       STTA   TTTS
    88AE76665A  44  33322          XXXWA  WWVA       STS    TTTR
    aaA  099988A87  66651          2211A  ZYYA        VV    TTTS
    ddA    bbbaaaa  89999          5544A  332A  Z     YY    WWWG
    hgAg    Aeeddd   AbbbA aaAY0  9988A   6665  4A   33Z    11ZM
    kkkjA     hhhgA    eeedddUcccbbb0A    09999A887A766A   5444V
    AkkkkkkA     dkkA      3hhgggfffAA       Abbbbaaaa0A    A887776



    */
    const char *logo[] = {
        "                                                                      ",
        "                                                                      ",
        "     Q                                    TA                   SC     ",
        "    UTSA       TA TTA      TT TSTF  T    STA  TT     TGMTA   S TTA    ",
        "    XXWWWA     TUTTTA  T TTTTAAATTTTTA   TTTTTTTS   LTTTTTTLTTTTTTA   ",
        "     11ZZZA      WWA  VVUUUA      TTTTTA   TTTA       STTA   TTTR     ",
        "     44W443Y2A   11   YYYXA        AUUUT   TTTA       STTA   TTTS     ",
        "     88AE76665A  44  33322          XXXWA  WWVA       STS    TTTR     ",
        "     aaA  099988A87  66651          2211A  ZYYA        VV    TTTS     ",
        "     ddA    bbbaaaa  89999          5544A  332A        YY    WWWG     ",
        "     hgAg    Aeeddd   AbbbA aaAY0  9988A   6665 74A   33Z    11ZM     ",
        "     kkkjA     hhhgA    eeedddUcccbbb0A    09999A887A766A   5444V     ",
        "   AkkkkkkA     dkkA      3hhgggfffAA       Abbbbaaaa0A    A887776    ",
        "                                                                      ",
        "                                                                      "
    };

    for (unsigned int i = 0; i < sizeof(logo)/sizeof(logo[0]); i++) {
        cons_write(logo[i], strlen(logo[i]));
        cons_write("\n", 1);
    }

    cons_write("Bienvenue dans le shell du noyau !\n", 35);
    cons_write("Tapez 'help' pour afficher les commandes disponibles.\n", 54);
    cons_write("Pour quitter le shell, tapez 'exit'.\n", 37);

}

void shell(void) {
    char buffer[MAX_CMD_LEN];
    cons_echo(1);

    noui();

    while (1) {
        cons_write("\nshell> ", 7);
        // réinitialiser le buffer
        int n = cons_read(buffer, MAX_CMD_LEN);
        buffer[n] = '\0';

        // Retire les espaces en début et fin
        char *cmd = trim(buffer);

        // Si la commande est vide ou ne contient que des espaces, on ignore
        if (strlen(cmd) == 0) continue;
        if (strcmp(cmd, "ps") == 0) {
            afficher_processus();
        } else if (strcmp(cmd, "clear") == 0) {
            efface_ecran();
        } else if (strcmp(cmd, "echo") == 0) {
            cons_write("Parametres a utiliser :\n", 24);
            cons_write(" - on : Activer l'echo\n", 23);
            cons_write(" - off : Desactiver l'echo\n", 27);
        } else if (strcmp(cmd, "echo on") == 0) {
            cons_echo(1);
            cons_write("\nEcho active.\n", 18);
        } else if (strcmp(cmd, "echo off") == 0) {
            cons_echo(0);
            cons_write("Echo desactive.\n", 19);
        } else if (strcmp(cmd, "help") == 0) {
            print_help();
        } else if (strcmp(cmd, "exit") == 0) {
            cons_write("Arret du systeme...\n", 20);
            exit(0);
        } else if (strcmp(cmd, "tests") == 0) {
            cons_write("Execution des tests...\n", 23);
            int pid = start((void *)run_all_tests, 4000, 128, "run_all_tests", NULL);
            int retval;
            waitpid(pid, &retval);
        } else if (strcmp(cmd, "test") == 0) {
            cons_write("Choisir le test a effectuer : 1 a 20\n", 37);
        } else if (strncmp(cmd, "test ", 5) == 0) {
            char *endptr;
            long num = strtol(cmd + 5, &endptr, 10);

            // Vérifie que la conversion s’est bien faite
            if (*endptr != '\0' || num < 1 || num > 20) {
                cons_write("Numero de test invalide. Choisissez entre 1 et 20.\n", 53);
                continue;
            }
            int pid = start((void *)run_test, 4000, 128, "run_all_tests", (void *)num);
            int retval;
            waitpid(pid, &retval);
        } else if (strcmp(cmd, "noui") == 0) {
            noui();
        } else {
            cons_write(cmd, n);
            cons_write(" : Commande inconnue. Tapez 'help' pour voir les commandes disponibles.\n", 72);
        }
    }
}
