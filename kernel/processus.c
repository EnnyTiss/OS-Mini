#include "processus.h"
#include <stdlib.h>
#include <stdio.h>
#include "mem.h"
#include "ordonnanceur.h"
#include "cpu.h"
#include "mqueue.h"
#include <string.h>

processus_t *actif = NULL;
link list_processus = LIST_HEAD_INIT(list_processus);
processus_t *all_processus[NBPROC] = { NULL };

extern void exit(int retval);

char * mon_nom() {
    if (actif == NULL) {
        return "Aucun processus actif";
    }
    return actif->name;
}

int32_t mon_pid() {
    if (actif == NULL) {
        return -1; // Indique qu'aucun processus n'est actif
    }
    return actif->pid;
}

void exit_processus(int retval){
    actif->state = ZOMBIE;
    actif->retval = retval;
    ordonnance();
    while (1);
}

void create_idle(void){
    // Initialisation du processus idle
    processus_t *idle_proc = mem_alloc(sizeof(processus_t));
    idle_proc->pid = 0;
    idle_proc->state = ELECTED;
    idle_proc->context = mem_alloc(sizeof(context_t)); // on sauvegarde 5 registres ebx, esp, ebp, esi, edi
    idle_proc->context->ebx = 0;
    idle_proc->context->ebp = 0;
    idle_proc->context->esi = 0;
    idle_proc->context->edi = 0;
    idle_proc->priority = 1; // Priorité la plus basse
    snprintf(idle_proc->name, sizeof(idle_proc->name), "idle");
    all_processus[0] = idle_proc;
    actif = idle_proc;
}

int cleanup_zombies(void) {
    int res = -1; // Valeur par défaut si aucun processus zombie n'est trouvé
    for (int i = 0; i < NBPROC; i++) {
        if (all_processus[i] && all_processus[i]->state == ZOMBIE) {
            // Libération de la mémoire du processus zombie
            mem_free(all_processus[i]->context, sizeof(context_t));
            mem_free(all_processus[i], sizeof(processus_t));
            all_processus[i] = NULL; // Marquer le processus comme libéré
            if (res == -1) res = i;
        }
    }
    return res;
}

static int get_available_pid(void) {
    for (int i = 1; i <= NBPROC; i++)
        if (!all_processus[i]) return i;
    return cleanup_zombies();
}

int start(int (*ptfunc)(void *), unsigned long ssize, int prio, const char *name, void *arg) {
    ssize = ssize; //eviter l'avertissement de variable inutilisée
    int pid = get_available_pid();
    if (pid == -1 || prio < 1 || prio > MAXPRIO || ssize > 256*1024) return -1;

    processus_t *proc = mem_alloc(sizeof(processus_t));
    if (!proc) return -1;

    proc->context = mem_alloc(sizeof(context_t));
    if (!proc->context) {
        mem_free(proc, sizeof(processus_t));
        return -1;
    }

    proc->pid = pid;
    strncpy(proc->name, name, sizeof(proc->name));
    proc->name[PROCESSUS_NAME_SIZE-1] = '\0';
    proc->state = ACTIVATABLE;
    proc->priority = prio;
    proc->original_priority = prio;
    proc->parent = actif;
    proc->nb_children = 0;
    proc->retval = 0;

    if (actif) {
        ADD_CHILD(actif, proc);
    }

    proc->stack[PROCESSUS_STACK_SIZE - 3] = (int)ptfunc;
    proc->stack[PROCESSUS_STACK_SIZE - 2] = (int)exit;
    proc->stack[PROCESSUS_STACK_SIZE - 1] = (int)arg;

    proc->context->ebx = 0;
    proc->context->esp = (uint32_t)&(proc->stack[PROCESSUS_STACK_SIZE - 3]);
    proc->context->ebp = 0;
    proc->context->esi = 0;
    proc->context->edi = 0;


    all_processus[pid] = proc;
    queue_add(proc, &list_processus, processus_t, link, priority);

    if(proc->priority > actif->priority) {
        ordonnance();
    }

    return pid;
}

int kill(int pid) {
    if (pid <= 0 || pid > NBPROC || !all_processus[pid] || all_processus[pid]->state == ZOMBIE) {
        return -1;
    }
    processus_t *proc = all_processus[pid];

    if (proc->state == ACTIVATABLE || proc->state == ASLEEP || proc->state == WAITING || proc->state == WAIT_FULL_QUEUE || proc->state == WAIT_EMPTY_QUEUE) {
        queue_del(proc, link);
        if(proc->state == WAIT_FULL_QUEUE) {
            blocked_sender_t *sender;
            queue_for_each(sender, &all_mqueue[proc->waiting_pid]->blocked_senders, blocked_sender_t, link) {
                if(sender->process->pid == pid){
                    queue_del(sender, link);
                    break;
                }
            }
        }
        if(proc->state == WAIT_EMPTY_QUEUE) {
            blocked_receiver_t *receiver;
            queue_for_each(receiver, &all_mqueue[proc->waiting_pid]->blocked_receivers, blocked_receiver_t, link) {
                if(receiver->process->pid == pid){
                    queue_del(receiver, link);
                    break;
                }
            }
        }
    }

    if (proc->state == ELECTED) {
        proc->state = ZOMBIE;
        ordonnance();
    }

    proc->state = ZOMBIE;

    processus_t *parent = proc->parent;
    if (!parent || parent->state == ZOMBIE) {
        mem_free(proc->context, sizeof(context_t));
        mem_free(proc, sizeof(processus_t));
        all_processus[pid] = NULL;
        return 0;
    }

    return 0;
}

int chprio(int pid, int newprio) {
    if (pid <= 0 || pid >= NBPROC || !all_processus[pid] || newprio < 1 || newprio > MAXPRIO || all_processus[pid]->state == ZOMBIE) {
        return -1;
    }
    processus_t *proc = all_processus[pid];
    int oldprio = proc->original_priority;
    proc->original_priority = newprio;
    if( proc->state == WAITING || proc->state == ASLEEP || proc->state == WAIT_FULL_QUEUE || proc->state == WAIT_EMPTY_QUEUE ){
        proc->priority = 0;
    }else{
      proc->priority = newprio;
    }

    // Réinsérer le processus dans la file avec la nouvelle priorité
    if(proc != actif) {
    	queue_del(proc, link);
    	queue_add(proc, &list_processus, processus_t, link, priority);
    }

    // Réinsérer dans la file d'attente si il est bloqué sur file vide
    if(proc->state == WAIT_EMPTY_QUEUE){
    	blocked_receiver_t *receiver;
        queue_for_each(receiver, &all_mqueue[proc->waiting_fid]->blocked_receivers, blocked_receiver_t, link) {
            if (receiver->process == proc) {
                receiver->priority = newprio;
                queue_del(receiver, link);
                queue_add(receiver, &all_mqueue[proc->waiting_fid]->blocked_receivers, blocked_receiver_t, link, priority);
                break;
            }
        }
    }else if(proc->state == WAIT_FULL_QUEUE){
        blocked_sender_t *sender;
        queue_for_each(sender, &all_mqueue[proc->waiting_fid]->blocked_senders, blocked_sender_t, link) {
            if (sender->process == proc) {
                sender->priority = newprio;
                queue_del(sender, link);
                queue_add(sender, &all_mqueue[proc->waiting_fid]->blocked_senders, blocked_sender_t, link, priority);
                break;
            }
        }
    }

    ordonnance();

    return oldprio;
}

int getpid(void) {
    if (actif == NULL) {
        return -1; // Aucun processus actif
    }
    return actif->pid;
}

int getprio(int pid) {
    if (pid <= 0 || pid >= NBPROC || !all_processus[pid]) {
        return -1; // Processus invalide
    }
    return all_processus[pid]->priority;
}

int waitpid(int pid, int *retvalp){
	if(pid < 0){
        if(actif->nb_children == 0) {
            return -1;
        }
        child_t *current_child = actif->children;
        while(current_child != NULL){
            if(current_child->process->state == ZOMBIE) {
                if (retvalp) {
                    *retvalp = current_child->process->retval;
                }
                int child_pid = current_child->process->pid;
                REMOVE_CHILD(actif, current_child->process);
                return child_pid;
            }
            current_child = current_child->next;
        }
        actif->waiting_pid = -1;
        actif->priority = 0;
        actif->state = WAITING;
        ordonnance();
        // Si on revient ici, c'est qu'un enfant est devenu ZOMBIE et son pid est actif->waiting_pid
        if (retvalp) {
            *retvalp = all_processus[actif->waiting_pid]->retval;
        }
	    REMOVE_CHILD(actif, all_processus[actif->waiting_pid]);
        mem_free(all_processus[actif->waiting_pid]->context, sizeof(context_t));
        mem_free(all_processus[actif->waiting_pid], sizeof(processus_t));
        all_processus[actif->waiting_pid] = NULL;
    } else {
    	if(all_processus[pid] == NULL || all_processus[pid]->parent != actif) {
            return -1;
        }
        if(all_processus[pid]->state == ZOMBIE) {
            if (retvalp) {
                *retvalp = all_processus[pid]->retval;
            }
            REMOVE_CHILD(actif, all_processus[pid]);
            mem_free(all_processus[pid]->context, sizeof(context_t));
            mem_free(all_processus[pid], sizeof(processus_t));
            all_processus[pid] = NULL;
            return pid;
        }
        actif->state = WAITING;
        actif->priority = 0; // On met la priorité à 0 pour ne pas être élu
        actif->waiting_pid = pid;
        ordonnance();
        // quand on revient ici, c'est que le fils est devenu ZOMBIE
        if (retvalp) {
            *retvalp = all_processus[pid]->retval;
        }
        REMOVE_CHILD(actif, all_processus[pid]);
        mem_free(all_processus[pid]->context, sizeof(context_t));
        mem_free(all_processus[pid], sizeof(processus_t));
        all_processus[pid] = NULL;
    }
    return actif->waiting_pid;
}