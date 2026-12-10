#ifndef FONCTIONS_H
#define FONCTIONS_H

#include "simos.h"

union semun {
   int val;
   struct semid_ds *buf;
   ushort *tab;
};


key_t gen_cle(int n);

//segment de memoire partagee
smp_t init_smp();
int creer_smp(key_t cle);
int recup_smp(key_t cle);
smp_t *attacher_smp(int ID);
int detacher_smp(smp_t *seg);
int detruire_smp(int ID);

//semaphore associe
int creer_sem(key_t cle);
int recup_sem(key_t cle);
int P(int ID);
int V(int ID);
int detruire_sem(int ID);

//manipulation structure
int ajouter_proc(smp_t *smp, int id );
int retire_tete(smp_t *smp);
int creer_proc(int nb, int a, int b, int type);
#endif