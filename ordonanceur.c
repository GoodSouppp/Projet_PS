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
    msg_t msg;
    ssize_t r;
    int id;
    int j;
    int res;
    int freeze = 0;
    int a, b, nb;
    int ID_SMP, ID_SEM, IDMSG;
    int sig;
    struct sigaction sa;
    smp_t *smp;
    //setup des clés IPC
    key_t cle_msg = gen_cle(CLE_FM);
    key_t cle_SEM = gen_cle(CLE_SEM);
    key_t cle_SMP = gen_cle(CLE_SMP);

    
    if ( cle_msg == -1 || cle_SEM == -1 || cle_SMP == -1 ) exit(EXIT_FAILURE);
    //setup Segment de Memoire Partage
    ID_SMP = recup_smp(cle_SMP);
    if ( ID_SMP == -1 ) exit(EXIT_FAILURE);
    smp = attacher_smp(ID_SMP);
    if ( smp == (void*)-1 ) exit(EXIT_FAILURE);
    //setup Semaphore
    ID_SEM = recup_sem(cle_SEM);
    if ( ID_SEM == -1 ) detacher_smp(smp), exit(EXIT_FAILURE);
    //setup File de Messages
    IDMSG = msgget(cle_msg, 0 );
    if ( IDMSG == -1 ){ perror("Ordonanceur"); detacher_smp(smp); exit(EXIT_FAILURE);}

    //setup Réception Signal SIGTERM
    sa.sa_handler = signal_SIGTERM;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; 
    if ( ( sig = sigaction(SIGTERM, &sa, NULL)) == -1 ){
        detacher_smp(smp);
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    
    while (!stop){//Boucle principale
        r = msgrcv(IDMSG, &msg, sizeof(msg_t) - sizeof(long), 0, IPC_NOWAIT);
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
                smp->etat = STATE_IDLE;
            }
            else if ( msg.cmd == RESUME ){
                freeze = 0;
                smp->etat = STATE_RUNNING;
            }
            else if ( msg.cmd == STOP ){
                id = msg.id_cible;
                
                if ( smp->tasks[id].task_id == id && id >=0 ){
                    smp->tasks[id].state = STATE_SUSPENDED;
                    int k;
                    if ( (k = kill(smp->tasks[id].real_pid, SIGSTOP)) == -1) perror("Kill processus, on le garde, veuillez réessayer"), smp->tasks[id].state = STATE_RUNNING;
                }
                
            }
            else if ( msg.cmd == CONT ){
                id = msg.id_cible;
                if ( smp->tasks[j].task_id == id ){
                    smp->tasks[j].state = STATE_READY;
                    ajouter_proc_pret(smp, id);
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
            }//creer nb processus COMPUTE avec a et b
            V(ID_SEM);//on lache le SMP
        }
        if ( freeze == 0 ){ //Si l'utilisateur ne nous a pas dit de freeze
            P(ID_SEM);
            for ( j = 0 ; j < MAX_TASKS && !stop ; j ++ ){//On decremente le temps restant en IDLE des processus qui le sont
                if ( smp->tasks[j].state == STATE_IDLE){
                    smp->tasks[j].temps_dodo_rest -= TICK_DURATION_MS;
                    if ( smp->tasks[j].temps_dodo_rest <= 0){
                        smp->tasks[j].state = STATE_READY;
                        res = ajouter_proc_pret(smp, smp->tasks[j].task_id);
                        if ( res == -1 ) fprintf(stdout, "Plus de place pour ajouter un processus\n");
                    }
                

                }
            }
            for ( j = 0 ; j < MAX_CPUS && !stop ; j ++ ){//Si un CPU est libre on lui redonne du travail
                
                if ( smp->cpus[j].is_busy == 0){
                    id = smp->tete;
                    
                    if (id != -1){
                        
                        if ( smp->tasks[id].cpu_origin == -1 || smp->tasks[id].cpu_origin == j ){
                            id = retirer_tete(smp);
                            smp->cpus[j].is_busy = 1;
                            smp->cpus[j].task_id = id;
                        }
                        

                    }
                    

                }
                else {
                    id = smp->cpus[j].task_id;
                    smp->tasks[id].ticks_consumed ++;
                }
            }
            smp->compteur_ticks+=1;
            V(ID_SEM);//On rend le SMP
            
        }
        if ( !stop ) usleep(TICK_DURATION_MS * 1000);//Attente 

        
    }
    detacher_smp(smp);


}


