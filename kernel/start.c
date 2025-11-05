#include "debugger.h"
#include "cpu.h"
#include <stdio.h>
#include "console.h"
#include "traitant.h"
#include "horloge.h"
#include "masque_irq.h"
#include "processus.h"
#include "shell.h"
#include "string.h"

extern int test_run(int n);
extern void create_processus(void (*code)(void));

void idle(void) {
	for (;;) {
		sti();
		hlt();
		cli();
	}
}

void run_all_tests(void) {
    for (int i = 1; i <= 20; i++) {
        char name[16];
        snprintf(name, sizeof(name), "test_run_%d", i);
        printf("----------\ntest %d: %s\n", i, name);
        int pid = start((void *)test_run, 4000, 128, name, (void *)i);
        int retval;
        waitpid(pid, &retval); // Attend la fin du test et supprime le processus
    }
}

void run_test(int n) {
    char name[16];
    snprintf(name, sizeof(name), "test_run_%d", n);
    printf("\n----------\ntest %d: %s\n", n, name);
    int pid = start((void *)test_run, 4000, 128, name, (void *)n);
    int retval;
    waitpid(pid, &retval); // Attend la fin du test et supprime le processus
}

void kernel_start(void) {
    init_traitant_IT(32, traitant_IT_32);
    masque_IRQ(0, false);
    regler_horloge();
	efface_ecran();

    init_traitant_IT(33, traitant_IT_33);
    masque_IRQ(1, false);
    create_idle();
    cons_echo(1);

    start((void *)shell, 4000, 128, "shell", NULL);
    // start((void *)run_all_tests, 4000, 128, "run_all_tests", NULL);

    idle();

	while(1)
	    hlt();

	return;
}
