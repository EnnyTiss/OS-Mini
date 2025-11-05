#include "mqueue.h"
#include "mem.h"
#include "ordonnanceur.h"

#define INVALID_FID(fid) ((fid) < 0 || (fid) >= NBQUEUE || all_mqueue[(fid)] == NULL)

mqueue_t *all_mqueue[NBQUEUE] = { NULL };

static inline int get_available_fid(void) {
    for (int i = 0; i < NBQUEUE; i++) {
        if (all_mqueue[i] == NULL){
            return i;
        }
    }
  return -1;
}

int pcreate(int count){
    int fid = get_available_fid();
    if(fid == -1 || count < 0 || count > UINT16_MAX){
        return -1;
    }
    all_mqueue[fid] = mem_alloc(sizeof(mqueue_t));
    all_mqueue[fid]->fid = fid;
    all_mqueue[fid]->queue_size = count;
    all_mqueue[fid]->nb_messages = 0;
    INIT_LIST_HEAD(&all_mqueue[fid]->messages);
    INIT_LIST_HEAD(&all_mqueue[fid]->blocked_senders);
    INIT_LIST_HEAD(&all_mqueue[fid]->blocked_receivers);
    return fid;
}

int pdelete(int fid){
    if INVALID_FID(fid) {
        return -1;
    }
    blocked_receiver_t *receiver;
    queue_for_each(receiver, &all_mqueue[fid]->blocked_receivers, blocked_receiver_t, link){
        receiver->process->state = ACTIVATABLE;
        receiver->process->priority = receiver->process->original_priority;
        receiver->queue_resetted = true;
        queue_del(receiver->process, link);
        queue_add(receiver->process, &list_processus, processus_t, link, priority);
    }
    blocked_sender_t *sender;
    queue_for_each(sender, &all_mqueue[fid]->blocked_senders, blocked_sender_t, link){
        sender->process->state = ACTIVATABLE;
        sender->process->priority = sender->process->original_priority;
        sender->queue_resetted = true;
        queue_del(sender->process, link);
        queue_add(sender->process, &list_processus, processus_t, link, priority);
    }
    mem_free(all_mqueue[fid], sizeof(mqueue_t));
    all_mqueue[fid] = NULL;
    ordonnance();
    return 0;
}

int preset(int fid){
    if INVALID_FID(fid) {
        return -1;
    }
    // Reset des messages
    INIT_LIST_HEAD(&all_mqueue[fid]->messages);
    all_mqueue[fid]->nb_messages = 0;

    // Reset des processus en attente de file vide ou pleine
    blocked_receiver_t *receiver;
    queue_for_each(receiver, &all_mqueue[fid]->blocked_receivers, blocked_receiver_t, link){
        receiver->process->state = ACTIVATABLE;
        receiver->process->priority = receiver->process->original_priority;
        receiver->queue_resetted = true;
        queue_del(receiver->process, link);
        queue_add(receiver->process, &list_processus, processus_t, link, priority);
    }
    blocked_sender_t *sender;
    queue_for_each(sender, &all_mqueue[fid]->blocked_senders, blocked_sender_t, link){
        sender->process->state = ACTIVATABLE;
        sender->process->priority = sender->process->original_priority;
        sender->queue_resetted = true;
        queue_del(sender->process, link);
        queue_add(sender->process, &list_processus, processus_t, link, priority);
    }
    INIT_LIST_HEAD(&all_mqueue[fid]->blocked_senders);
    INIT_LIST_HEAD(&all_mqueue[fid]->blocked_receivers);

    ordonnance();
    return 0;
}

int psend(int fid, int message){
    if INVALID_FID(fid) {
        return -1;
    }
    if(all_mqueue[fid]->nb_messages == 0 && queue_empty(&all_mqueue[fid]->blocked_receivers) == 0){
		blocked_receiver_t *receiver = queue_out(&all_mqueue[fid]->blocked_receivers, blocked_receiver_t, link);
        receiver->process->state = ACTIVATABLE;
        receiver->process->priority = receiver->process->original_priority;
        queue_del(receiver->process, link);
        queue_add(receiver->process, &list_processus, processus_t, link, priority);
        if(receiver->message_ptr != NULL) *(receiver->message_ptr) = message;
        ordonnance();
    }else if(all_mqueue[fid]->nb_messages == all_mqueue[fid]->queue_size){
    	actif->state = WAIT_FULL_QUEUE;
        actif->waiting_fid = fid;
        actif->priority = 0;
        blocked_sender_t *sender = mem_alloc(sizeof(blocked_sender_t));
        sender->process = actif;
        sender->message = message;
        sender->priority = actif->original_priority;
        queue_add(sender, &all_mqueue[fid]->blocked_senders, blocked_sender_t, link, priority);
        ordonnance();
        //On peut arriver ici après qu'un WAIT_FULL_QUEUE soit débloqué à cause d'un preset ou pdelete
        if(sender->queue_resetted){
          sender->queue_resetted = false;
          mem_free(sender, sizeof(blocked_sender_t));
          return -1;
        }
        mem_free(sender, sizeof(blocked_sender_t));
    }else{
    	message_t *new_message = mem_alloc(sizeof(message_t));
        new_message->message = message;
        new_message->priority = 1;
        queue_add(new_message, &all_mqueue[fid]->messages, message_t, link, priority);
        all_mqueue[fid]->nb_messages++;
    }
    return 0;
}

int preceive(int fid, int *message) {
    if (!message) message = mem_alloc(sizeof(int));
	if (INVALID_FID(fid)) return -1;
    if (all_mqueue[fid]->nb_messages >= all_mqueue[fid]->queue_size && queue_empty(&all_mqueue[fid]->blocked_senders) == 0) {
		message_t *new_message = queue_out(&all_mqueue[fid]->messages, message_t, link);
        *message = new_message->message;
        mem_free(new_message, sizeof(message_t));
        blocked_sender_t *sender = queue_out(&all_mqueue[fid]->blocked_senders, blocked_sender_t, link);
        sender->process->state = ACTIVATABLE;
        sender->process->priority = sender->process->original_priority;
        queue_del(sender->process, link);
        queue_add(sender->process, &list_processus, processus_t, link, priority);
        new_message = mem_alloc(sizeof(message_t));
        new_message->message = sender->message;
        new_message->priority = 1;
        queue_add(new_message, &all_mqueue[fid]->messages, message_t, link, priority);
        ordonnance();
        return 0;
    } else if (all_mqueue[fid]->nb_messages == 0 && queue_empty(&all_mqueue[fid]->blocked_senders) != 0) {
    	actif->state = WAIT_EMPTY_QUEUE;
        actif->priority = 0;
        actif->waiting_fid = fid;
    	blocked_receiver_t *receiver = mem_alloc(sizeof(blocked_receiver_t));
        receiver->process = actif;
        receiver->message_ptr = message;
        receiver->priority = actif->original_priority;
        queue_add(receiver, &all_mqueue[fid]->blocked_receivers, blocked_receiver_t, link, priority);
        ordonnance();
        // On peut arriver ici après un preset ou un pdelete
        if(receiver->queue_resetted){
          receiver->queue_resetted = false;
          mem_free(receiver, sizeof(blocked_receiver_t));
          return -1;
        }
        mem_free(receiver, sizeof(blocked_receiver_t));
        return 0;
    } else {
		message_t *new_message = queue_out(&all_mqueue[fid]->messages, message_t, link);
        *message = new_message->message;
        mem_free(new_message, sizeof(message_t));
        all_mqueue[fid]->nb_messages--;
        return 0;
    }
	return -1;
}

int pcount(int fid, int *count) {
    if (INVALID_FID(fid)) return -1;
    if(all_mqueue[fid]->nb_messages == 0) {
        int nb_blocked_receivers = 0;
        blocked_receiver_t *receiver;
        queue_for_each(receiver, &all_mqueue[fid]->blocked_receivers, blocked_receiver_t, link) {
            nb_blocked_receivers++;
        }
        if(count != NULL) {
            *count = -nb_blocked_receivers;
        }
    }else {
        int nb_blocked_senders = 0;
        blocked_sender_t *sender;
        queue_for_each(sender, &all_mqueue[fid]->blocked_senders, blocked_sender_t, link) {
            nb_blocked_senders++;
        }
        if(count != NULL) {
            *count = all_mqueue[fid]->nb_messages + nb_blocked_senders;
        }
    }
    return 0;
}