//#include "test_ctx_sw.h"
//#include <stdio.h>
//#include "cpu.h"
//#include "context.h"
//#include "processus.h"
//#include "mem.h"
//#include "ordonnanceur.h"
//
//void idle(void) {
//  for (;;) {
//    sti();
//    hlt();
//    cli();
//  }
//}
//
//void proc1(void) {
//  for (int i=0; i<1000;i++) {
//    printf("[processus 1] pid = %i\n", mon_pid());
//    sti();
//    hlt();
//    cli();
//  }
//}
//
//void proc2(void) {
//  for (int i=0; i<1000;i++) {
//    printf("[processus 2] pid = %i\n", mon_pid());
//    sti();
//    hlt();
//    cli();
//  }
//}
//
//void proc3(void) {
//  for (int i=0; i<1000;i++) {
//    printf("[processus 3] pid = %i\n", mon_pid());
//    sti();
//    hlt();
//    cli();
//  }
//}