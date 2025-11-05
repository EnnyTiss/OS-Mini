#ifndef FILE_H
#define FILE_H
#include "queue.h"
#include "processus.h"
#include <stdbool.h>

#define NBQUEUE 8

typedef struct blocked_sender {
  processus_t *process;
  int message;
  int priority;
  link link;
  bool queue_resetted;
} blocked_sender_t;

typedef struct blocked_receiver {
  processus_t *process;
  int priority;
  int *message_ptr;
  link link;
  bool queue_resetted;
} blocked_receiver_t;

typedef struct message {
  int message;
  int priority;
  link link;
} message_t;

typedef struct mqueue {
  int fid;
  int queue_size;
  int nb_messages;
  link messages;
  link blocked_senders;
  link blocked_receivers;
} mqueue_t;

extern mqueue_t *all_mqueue[NBQUEUE];

extern int pcount(int fid, int *count);
extern int pcreate(int count);
extern int pdelete(int fid);
extern int preceive(int fid, int *message);
extern int preset(int fid);
extern int psend(int fid, int message);

#endif