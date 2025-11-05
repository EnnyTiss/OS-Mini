#include "ordonnanceur.h"
#include "processus.h"
#include "context.h"
#include "horloge.h"
#include "mqueue.h"
#include <stddef.h>
#include <stdio.h>
#include "kbd.h"

#define WAKEUP_PROCESS(proc) \
    do { \
        (proc)->state = ACTIVATABLE; \
        (proc)->priority = (proc)->original_priority; \
        queue_del((proc), link); \
        queue_add((proc), &list_processus, processus_t, link, priority); \
    } while (0)

static inline void wakeup_waiting(void){
    processus_t *io_towake = NULL;

    processus_t *p;
    queue_for_each(p, &list_processus, processus_t, link) {
        if (p->state == WAITING){
            if(p->waiting_pid >= 0 && all_processus[p->waiting_pid] != NULL && all_processus[p->waiting_pid]->state == ZOMBIE) {
                WAKEUP_PROCESS(p);
            } else if (p->waiting_pid < 0 && p->nb_children > 0) {
                child_t *current_child = p->children;
                while(current_child != NULL){
                    if (current_child->process->state == ZOMBIE) {
                        WAKEUP_PROCESS(p);
                        p->waiting_pid = current_child->process->pid;
                        break;
                    }
                    current_child = current_child->next;
                }
            }
        }else if(p->state == ASLEEP) {
            if(p->wakeup_tick <= current_clock()) {
                WAKEUP_PROCESS(p);
            }
        }else if(p->state == WAIT_EMPTY_QUEUE) {
            if(p->waiting_fid >= 0
              && all_mqueue[p->waiting_fid] != NULL
              && all_mqueue[p->waiting_fid]->nb_messages > 0)
            {
                WAKEUP_PROCESS(p);
            }
        }else if(p->state == WAIT_FULL_QUEUE) {
            if(p->waiting_fid >= 0
                && all_mqueue[p->waiting_fid] != NULL
                && all_mqueue[p->waiting_fid]->nb_messages < all_mqueue[p->waiting_fid]->queue_size)
            {
               WAKEUP_PROCESS(p);
            }
        }else if (p->state == BLOCKED_IO)
        {
            if (kbd_is_line_ready())
            {
                // On réveille le processus bloqué sur l'E/S avec la plus haute priorité
                if (io_towake == NULL || p->original_priority > io_towake->original_priority) {
                    io_towake = p;
                }
            }
        }
    }
    if (io_towake != NULL) {
        WAKEUP_PROCESS(io_towake);
    }
}

void ordonnance(void) {
    context_t *old_context = actif->context;

    if( actif->state == ELECTED ) {
        actif->state = ACTIVATABLE;
        queue_add(actif, &list_processus, processus_t, link, priority);
    }
    else if( actif->state == WAITING || actif->state == ASLEEP || actif->state == WAIT_FULL_QUEUE || actif->state == WAIT_EMPTY_QUEUE || actif->state == BLOCKED_IO) {
    	queue_add(actif, &list_processus, processus_t, link, priority);
    }

    // On vérifie si des processus en attente peuvent être activés
    wakeup_waiting();

    processus_t *new_proc = queue_out(&list_processus, processus_t, link);

    new_proc->state = ELECTED;
    actif = new_proc;
    ctx_sw(old_context, actif->context);

}