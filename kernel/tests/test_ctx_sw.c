//#include "test_ctx_sw.h"
//#include <stdio.h>
//#include "cpu.h"
//#include "context.h"
//#include "processus.h"
//#include "mem.h"
//#include "ordonnanceur.h"
//
//void idle(void) {
//    sti();
//    for (;;) {
//      printf("[%s] pid = %d\n", mon_nom(), mon_pid());
//      for (int32_t i = 0; i < 100000000; i++);
//      ordonnance();
//    }
//}
//
//void proc1(void) {
//  for (;;) {
//    printf("[%s] pid = %d\n", mon_nom(), mon_pid());
//    for (int32_t i = 0; i < 100000000; i++);
//    ordonnance();
//  }
//}
//
//void proc2(void) {
//  for (;;) {
//    printf("[%s] pid = %d\n", mon_nom(), mon_pid());
//    for (int32_t i = 0; i < 100000000; i++);
//    ordonnance();
//  }
//}
//
//void proc3(void) {
//  for (;;) {
//    printf("[%s] pid = %d\n", mon_nom(), mon_pid());
//    for (int32_t i = 0; i < 100000000; i++);
//    ordonnance();
//  }
//}