#include "simos.h"
#include "fonctions.h"
#include "ordonanceur.h"
#include <sys/msg.h>


volatile sig_atomic_t stop = 0;

void signal_SIGTERM(int sig) {
    (void)sig; // Évite un avertissement de variable inutilisée
    stop = 1;
}

int main(){

    //setup IPC
    key_t cle_msg = gen_cle(CLE_FM);
    key_t cle_SEM = gen_cle(CLE_SEM);
    key_t cle_SMP = gen_cle(CLE_SMP);
    if ( cle_msg == -1 || cle_SEM == -1 || cle_SMP == -1 ) exit(EXIT_FAILURE);

    int ID_SMP = recup_smp(cle_SMP);
    if ( ID_SMP == -1 ) exit(EXIT_FAILURE);
    smp_t *smp = attacher_smp(ID_SMP);
    int ID_SEM = recup_sem(cle_SEM);
    if ( smp == (void*)-1 ) exit(EXIT_FAILURE);
    else if ( ID_SEM == -1 ) detacher_smp(ID_SMP);
    int IDMSG = msgget(cle_msg, 0 );
    if ( IDMSG == -1 ){ perror("Ordonanceur"); return -1;}

    struct sigaction sa; //partie pour gérer SIGTERM
    sa.sa_handler = signal_SIGTERM;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; 
    int sig;
    if ( ( sig = sigaction(SIGTERM, &sa, NULL)) == -1 ){
        perror("sigaction");
        return -1;
    };

    msg_t msg;
    ssize_t r;
    int id;
    int j;
    int res;
    int freeze = 0;
    int a, b, nb;
    while (!stop){
        r = msgrcv(cle_msg, &msg, sizeof(msg_t) - sizeof(long), 0, IPC_NOWAIT);
        if (r == -1){
            if ( errno == EINTR ){
                //signal arret recu, arret propre
                detacher_smp(smp); return -1;
            }
            else if ( errno != ENOMSG ) {detacher_smp(smp); perror("Erreur réception msg"); return -1;}
        }
        else if ( r >= 0 && !stop ){
            P(ID_SEM);//on prend le controle du SMP
            //execution contenu msg
            if ( msg.cmd == FREEZE ){
                freeze = 1;
            }
            else if ( msg.cmd == RESUME ){
                freeze = 0;
            }
            else if ( msg.cmd == STOP ){
                id = msg.id_cible;
                for ( j = 0 ; j < MAX_TASKS ; j ++ ){
                    if ( smp->tasks[j].task_id == id ){
                        smp->tasks[j].state = STATE_SUSPENDED;
                    }
                }
            }
            else if ( msg.cmd == CONT ){
                id = msg.id_cible;
                for ( j = 0 ; j < MAX_TASKS ; j ++ ){
                    if ( smp->tasks[j].task_id == id ){
                        smp->tasks[j].state = STATE_READY;
                    }
                }
            }
            else if ( msg.cmd == RUN_COMPUTE ){
                a = msg.argument1;
                b = msg.argument2;
                nb = msg.nb;
                creer_nb_proc( nb, a, b, RUN_COMPUTE, smp);
                //creer nb processus COMPUTE avec a et b
            }
            else if ( msg.cmd == RUN_SERVICE ){
                a = msg.argument1;
                b = msg.argument2;
                nb = msg.nb;
                creer_nb_proc(nb, a, b, RUN_SERVICE,  smp);
            }
            V(ID_SEM);
        }
        if ( freeze == 0 ){
            P(ID_SEM);
            for ( j = 0 ; j < MAX_TASKS && !stop ; j ++ ){
                if ( smp->tasks[j].state == STATE_IDLE){
                    smp->tasks[j].temps_dodo_rest -= 100;
                    if ( smp->tasks[j].temps_dodo_rest >= 0){
                        smp->tasks[j].state = STATE_READY;
                        res = ajouter_proc(smp, smp->tasks[j].task_id);
                        if ( res == -1 ) fprintf(stdout, "Plus de place pour ajouter un processus\n");
                    }
                

                }
            }
            for ( j = 0 ; j < MAX_CPUS && !stop ; j ++ ){
                if ( smp->cpus[j].is_busy == STATE_READY){
                    id = retire_tete(smp);
                    if (id != -1){
                        smp->cpus[j].is_busy = 1;
                        smp->cpus[j].task_id = id;
                    }
                    //faire tourner le processus id sur le cpi[j]

                }
            }
            V(ID_SEM);
            smp->compteur_ticks+=1;
        }
        if ( !stop ) usleep(TICK_DURATION_MS * 1000);

        
    }


}


