#ifndef FONCTIONS_H
#define FONCTIONS_H

#include "simos.h"

smp_t init_smp();
int recup_smp();
smp_t *attacher_smp(int shmid);
int detacher_smp(smp_t *seg);

//semaphore associé
int recup_sem();
void P(int semid, int sem_num);
void V(int semid, int sem_num);

#endif