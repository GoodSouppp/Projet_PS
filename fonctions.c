#include "fonctions.h"
 
key_t gen_cle(int n){
    key_t c = ftok(CHEMIN, n);
    if ( c == -1 )perror("gen_cle");
    return c;
}
 
smp_t init_smp(){//Setup de ce qui est possible de setup dans le smp
    smp_t res;
    res.tete = 0;
    res.nb_prets = 0;
    res.compteur_ticks = 0;
    res.etat = 1;
    for ( int i = 0 ; i < MAX_TASKS ; i ++ ){
        res.id_prets[i] = -1;
        res.tasks[i].task_id = -1;
    }
    for ( int i = 0 ; i < MAX_CPUS ; i ++ ){
        res.cpus[i].is_busy = 0;
        res.cpus[i].task_id = -1;
        res.cpus[i].real_pid = -1;
        res.cpus[i].cpu_pid = -1;   
    }
    return res;
}
 
int creer_smp(key_t cle){
    int c = shmget(cle, sizeof(smp_t), IPC_CREAT | 0660);
    if ( c == -1 ) {perror("creer_smp"); return -1;}
    return c;
}
 
int recup_smp(key_t cle){
    int r = shmget(cle, sizeof(smp_t), 0);
    if ( r == -1 ){perror("recup_smp"); return -1;}
    return r;
}
 
smp_t *attacher_smp(int ID){
    smp_t* s =  shmat(ID, NULL, 0);
    if ( s == (void*)-1 ){perror("attacher_smp"); return (void*)-1;}
    return s;
}
 
int detacher_smp(smp_t *adr){
    int r = shmdt(adr);
    if ( r == -1 ){perror("detacher_smp"); return -1;}
    return 1;
}
int detruire_smp( int ID ){
    int r = shmctl(ID, IPC_RMID, NULL);
    if ( r == -1 ){perror("detruire_smp"); return -1;}
    return 1;
}
 
int creer_sem(key_t cle){
    union semun base;
    base.val = 1;
    int ID =  semget(cle, 1, IPC_CREAT | 0660);//0660 pour les droits de modification
    if ( ID == -1 ){perror("creer_sem"); return -1;}
 
    int r = semctl(ID, 0, SETVAL, base);//initialise le semaphore à 1 ( avec base )
    if ( r == -1 ){perror("creer_sem"); detruire_sem(ID); return -1;}
 
    return ID;
}
 
int recup_sem(key_t cle){
    int ID = semget(cle, 1, 0);
    if ( ID == -1 ){perror("recup_sem"); return -1;}
 
    return ID;
}
 
int P(int ID){
    struct sembuf op = {0, -1, SEM_UNDO};
    int r = semop(ID, &op, 1);
    if ( r == -1 ){perror("P"); return -1;}
    return r;
}
 
int V(int ID){
    struct sembuf op = {0, 1, SEM_UNDO};
    int r =  semop(ID, &op, 1);
    if ( r == -1 ){perror("V"); return -1;}
    return r;
}

int detruire_sem(int ID){
    union semun arg;
    arg.val = 0;
    int r = semctl(ID, 0, IPC_RMID, arg);
    if ( r == -1 ){perror("detruire_sem"); return -1;}
    return 1;
}
 
int ajouter_proc_pret(smp_t *smp, int id ){//Ajoute un processus dans la liste des processus prets ( circulaire pour le coté pratique )
    if ( id < 0 || id >= MAX_TASKS ) return -1;
    if ( smp->nb_prets == MAX_TASKS ){
        return -1;
    }
    smp->id_prets[(smp->tete + smp->nb_prets) % MAX_TASKS] = id;
    smp->nb_prets += 1;
    return 1;
}

/*int ajouter_proc_pret(smp_t *smp, int id ){
    
    for ( int k = 0 ; k < smp->nb_prets ; k++ ){
        if ( smp->id_prets[(smp->tete + k) % MAX_TASKS] == id ) return 1;
    }
    if ( smp->nb_prets == MAX_TASKS ){
        return -1;
    }
    smp->id_prets[(smp->tete + smp->nb_prets) % MAX_TASKS] = id;
    smp->nb_prets += 1;
    return 1;
}*/

int retire_tete(smp_t *smp){//enleve la tete de la liste de processus prets et renvoie son ID
    if (smp->nb_prets == 0) return -1;
    int id_retire = smp->id_prets[smp->tete];
    smp->id_prets[smp->tete] = -1;
    smp->tete = (smp->tete + 1) % MAX_TASKS;
    smp->nb_prets -= 1;
    return id_retire;
}

int insere_proc(smp_t *smp, pcb_t proc){
    int ret = -1;
    for ( int i = 0 ; i < MAX_TASKS && ret == -1; i++ ){
        if ( smp->tasks[i].task_id == -1 ){
            proc.task_id = i;
            smp->tasks[i] = proc;
            ret = i;
        }
    }
    for ( int i = 0 ; i < MAX_TASKS && ret == -1; i++ ){
        if ( smp->tasks[i].state == STATE_TERMINATED && smp->tasks[i].cpu_assigned == -1 ){
            proc.task_id = i;
            smp->tasks[i] = proc;
            ret = i;
        }
    }
    return ret;
}

int creer_nb_proc(int nb, int a, int b, int type, smp_t * smp){//créé nb processus donnés ayant comme parametres a et b
    int i;
    int r;
    int r2;
    int inser = 1;
    int ret = 1;
    for ( i = 0 ; i < nb && ret != -1 ; i ++ ){
        pcb_t proc;
        proc.argument1 = a;
        proc.argument2 = b;
        if (type == RUN_COMPUTE) {
            strcpy(proc.binary_name,  "compute");
        } 
        else if (type == RUN_SERVICE) {
            strcpy(proc.binary_name, "service");
        }
        else {
            fprintf(stderr, "Le processus entré est invalide, annulation de l'insertion\n"), ret = -1;
            inser = 0;
        }
        if ( inser ){
            proc.ticks_consumed = 0;
            proc.temps_dodo_rest = 0;
            proc.state = STATE_READY;
            proc.real_pid = -1;
            proc.cpu_assigned = -1;
            proc.cpu_origin = -1;
            r = insere_proc(smp, proc);
            if ( r == -1 ) fprintf(stderr, "Il y a trop de processus pour en insérer de nouveaux, attendez que de l'espace soit libéré\n"), ret = -1;
            else {
                r2 = ajouter_proc_pret(smp, r);
                if ( r2 != 1 ) fprintf(stderr, "Il y a trop de processus pour en insérer de nouveaux, attendez que de l'espace soit libéré\n"), ret = -1;
            }
        }
    }
    return ret;
}

