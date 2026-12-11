#ifndef FONCTIONS_H
#define FONCTIONS_H

#include "simos.h"
#include <string.h>


union semun {//Structure pour le semaphore
   int val;
   struct semid_ds *buf;
   ushort *tab;
};

//Les fonctions se font en 3 étapes ; 1 - appel systeme, 2 - verification erreur, 3 - renvoie etat ou resultat

key_t gen_cle(int n);

//fonctions usuelles et simplifiées pour segment de memoire partagee
smp_t init_smp();
int creer_smp(key_t cle);
int recup_smp(key_t cle);
smp_t *attacher_smp(int ID);
int detacher_smp(smp_t *seg);
int detruire_smp(int ID);

//fonctions usuelles et simplifiées pour semaphore
int creer_sem(key_t cle);
int recup_sem(key_t cle);
int P(int ID);
int V(int ID);
int detruire_sem(int ID);

//manipulation structure
int ajouter_proc_pret(smp_t *smp, int id );
int retire_tete(smp_t *smp);
int insere_proc(smp_t *smp, pcb_t proc);
int creer_nb_proc(int nb, int a, int b, int type, smp_t * smp);
#endif