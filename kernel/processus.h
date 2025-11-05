#ifndef PROCESSUS_H
#define PROCESSUS_H
#include <stdint.h>
#include "context.h"
#include "../shared/queue.h"

#define PROCESSUS_STACK_SIZE 512
#define MAXPRIO 256
#define NBPROC 40
#define PROCESSUS_NAME_SIZE 32

#define ADD_CHILD(parent_proc, child_proc)                   \
do {                                                         \
  child_t *new_child = mem_alloc(sizeof(child_t));           \
  if (new_child) {                                           \
    new_child->process = (child_proc);                       \
    new_child->next = (parent_proc)->children;               \
    (parent_proc)->children = new_child;                     \
    (parent_proc)->nb_children++;                            \
  }                                                          \
} while (0)

#define REMOVE_CHILD(parent_proc, child_proc)                        \
do {                                                                 \
  child_t **curr = &((parent_proc)->children);                       \
  while (*curr) {                                                    \
    if ((*curr)->process == (child_proc)) {                          \
      child_t *to_delete = *curr;                                    \
      *curr = (*curr)->next;                                         \
      mem_free(to_delete, sizeof(child_t));                          \
      (parent_proc)->nb_children--;                                  \
      break;                                                         \
    }                                                                \
    curr = &((*curr)->next);                                         \
  }                                                                  \
} while (0)

typedef struct processus processus_t;

typedef struct child {
  struct processus *process;
  struct child *next;
} child_t;

struct processus {
  link link;
  int32_t pid;
  char name[PROCESSUS_NAME_SIZE];
  enum { ELECTED, ACTIVATABLE, ASLEEP, ZOMBIE, BLOCKED_IO, WAITING, WAIT_EMPTY_QUEUE, WAIT_FULL_QUEUE } state;
  int priority;
  int original_priority;
  uint32_t wakeup_tick; // pour la gestion du sommeil
  context_t *context; //registres
  uint32_t stack[PROCESSUS_STACK_SIZE]; //pile
  int retval;
  processus_t *parent;
  child_t *children;
  int nb_children;
  int waiting_pid;
  int waiting_fid;
};


extern link list_processus;
extern processus_t *actif;
extern processus_t *all_processus[NBPROC];

extern char * mon_nom(void);
extern int32_t mon_pid(void);
extern void create_idle(void);
extern int start(int (*ptfunc)(void *), unsigned long ssize, int prio, const char *name, void *arg);
extern void exit_processus(int retval);
extern int kill(int pid);
extern int chprio(int pid, int newprio);
extern int getpid(void);
extern int getprio(int pid);
extern int waitpid(int pid, int *retvalp);

#endif
