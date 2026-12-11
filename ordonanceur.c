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
    int tentatives;
    int a, b, nb;
    int ID_SMP, ID_SEM, IDMSG;
    struct sigaction sa;
    smp_t *smp;
    //setup des clés IPC
    key_t cle_msg = gen_cle(CLE_FM);
    key_t cle_SEM = gen_cle(CLE_SEM);
    key_t cle_SMP = gen_cle(CLE_SMP);
    pid_t pid;

    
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
    if ( ( sigaction(SIGTERM, &sa, NULL)) == -1 ){
        detacher_smp(smp);
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    
    while (!stop){//Boucle principale
        if (P(ID_SEM) == -1){
            detacher_smp(smp);
            exit(EXIT_FAILURE);
        }

        r = msgrcv(IDMSG, &msg, sizeof(msg_t) - sizeof(long), 0, IPC_NOWAIT);
        if (r < 0){
            if ( errno != ENOMSG ) {
                //cas d'echec ou d'erreur de la fonction autre que pas de message recu, on stop
                detacher_smp(smp); 
                perror("Erreur réception msg"); 
                V(ID_SEM);  exit(EXIT_FAILURE);
            }
        }
        else{
            if ( !stop && msg.cmd == FREEZE ){//Message freeze
                smp->etat = 0;
                for ( int k = 0 ; k < MAX_TASKS ; k++ ){
                    if ( smp->tasks[k].task_id != -1 && smp->tasks[k].state == STATE_RUNNING && smp->tasks[k].real_pid > 0 ){
                        //On envoie un signal SIGSTOP à tous les processus qui tournent
                        kill(smp->tasks[k].real_pid, SIGSTOP);
                    }
                }
            }
            else if ( !stop && msg.cmd == RESUME ){//message resume
                smp->etat = 1;
                for ( int k = 0 ; k < MAX_TASKS ; k++ ){
                    if ( smp->tasks[k].task_id != -1 && smp->tasks[k].state == STATE_RUNNING && smp->tasks[k].real_pid > 0 ){
                        //On envoie un signal pour reprendre ( ce n'est pas le state du processus qui change c'est pour ça qu'il run toujours, mais bien le state du smp )
                        kill(smp->tasks[k].real_pid, SIGCONT);
                    }
                }
            }
            else if ( !stop && msg.cmd == STOP ){ //Stop un processus
                id = msg.id_cible;
           
                if ( id >=0 && id < MAX_TASKS && smp->tasks[id].task_id == id &&  smp->tasks[id].state != STATE_TERMINATED && smp->tasks[id].state != STATE_SUSPENDED){
                    pid = smp->tasks[id].real_pid;
                 
                    if ( pid <= 0 ){
                        smp->tasks[id].state = STATE_SUSPENDED;
                        //On stop le processus
                    }
                    else if ( kill(pid, SIGSTOP) == -1 ){
                        perror("Kill processus, on le garde, veuillez réessayer");
                        //Erreur  lors de la suspension, on ignore c'est plus simple
                    }
                    else {
                        smp->tasks[id].state = STATE_SUSPENDED;
                    }
                }
                
            }
            else if ( !stop && msg.cmd == CONT ){//Message continuer
                id = msg.id_cible;
                if ( id >= 0 && id < MAX_TASKS && smp->tasks[id].task_id == id && smp->tasks[id].state == STATE_SUSPENDED ){
                    int deja = 0, k;
                    for ( k = 0 ; k < smp->nb_prets ; k ++ ) {
                        if ( smp->id_prets[(smp->tete + k) % MAX_TASKS] == id ) deja = 1;
                        //Est ce que le processess est deja dans la liste de prets (possible erreur)
                    }
                    smp->tasks[id].state = STATE_READY;//repasse à ready dans la liste de taches
                    if ( !deja && ajouter_proc_pret(smp, id) == -1 ){
                        //dans le cas où n'est pas dans la liste des prets, et ne peut pas y rentrer
                        fprintf(stderr, "File pleine, impossible de relancer %d\n", id);
                    }
                }
            }
            else if ( !stop && msg.cmd == RUN_COMPUTE ){
                a = msg.argument1;
                b = msg.argument2;
                nb = msg.nb;
                creer_nb_proc(nb, a, b, RUN_COMPUTE, smp);
                //creer nb processus COMPUTE avec a et b
            }
            else if ( !stop && msg.cmd == RUN_SERVICE ){
                a = msg.argument1;
                b = msg.argument2;
                nb = msg.nb;
                creer_nb_proc(nb, a, b, RUN_SERVICE, smp);
            }//creer nb processus COMPUTE avec a et b
        }
        
        if ( !stop && smp->etat == 1 ){ //Si l'utilisateur ne nous a pas dit de freeze freeze vaut 1
            for ( j = 0 ; j < MAX_TASKS && !stop ; j ++ ){//On decremente le temps restant en IDLE des processus qui le sont
                if ( smp->tasks[j].task_id != -1 && smp->tasks[j].state == STATE_IDLE){
                    smp->tasks[j].temps_dodo_rest -= 1;
                    if ( smp->tasks[j].temps_dodo_rest <= 0){
                        smp->tasks[j].state = STATE_READY;
                        res = ajouter_proc_pret(smp, smp->tasks[j].task_id);
                        if ( res == -1 ) fprintf(stdout, "Plus de place pour ajouter un processus\n");
                        //si plus de place dans la file, on l'oublie
                    }
                }
            }
            for ( j = 0 ; j < MAX_CPUS && !stop ; j ++ ){//Si un CPU est libre on lui redonne du travail
                
                if ( smp->cpus[j].is_busy == 0){
                    tentatives = smp->nb_prets;
                    while ( smp->cpus[j].is_busy == 0 && smp->nb_prets > 0 && tentatives > 0 ){
                        tentatives--;
                        while ( smp->nb_prets > 0 && smp->tasks[smp->id_prets[smp->tete]].state != STATE_READY ){
                            retire_tete(smp);
                        }//Par sécurité on verifie que le processus tete est bien pret ( sinon peut creer bug )
                        if ( smp->nb_prets == 0 ) break;
                        id = smp->id_prets[smp->tete];
                        if (id >= 0){

                            if ( smp->tasks[id].cpu_origin != j && smp->tasks[id].cpu_origin != -1 ){
                                //si le processus a deja eu un cpu assigné seul lui peut le reprendre pour des problèmes de waitpid ( raison pour laquelle on garde le pid du cpu )
                                if ( smp->cpus[smp->tasks[id].cpu_origin].is_busy == 0 ){
                                    id = retire_tete(smp);
                                    smp->cpus[smp->tasks[id].cpu_origin].is_busy = 1;
                                    smp->cpus[smp->tasks[id].cpu_origin].task_id = id;
                                }  
                                else{
                                    //si le processus en tete bloque, on le renvoie derrière
                                    id = retire_tete(smp);
                                    ajouter_proc_pret(smp, id);
                                }
                            }

                            else if ( smp->tasks[id].cpu_origin == -1 || smp->tasks[id].cpu_origin == j ){
                                //sinon si on peut le remettre dans j on le fait
                                id = retire_tete(smp);
                                
                                smp->cpus[j].is_busy = 1;
                                smp->cpus[j].task_id = id;
                            }
                        }
                    }
                }
                else {//sinon on incrémentes le nb de ticks utilisés par le processus
                    id = smp->cpus[j].task_id;
                    if ( id >= 0 ) smp->tasks[id].ticks_consumed ++;
                }
            }
            smp->compteur_ticks+=1;//incremente ticks
           
            
        }
        if ( V(ID_SEM) == - 1 ) detacher_smp(smp), exit(EXIT_FAILURE);//On rend le SMP
        if ( !stop ) usleep(TICK_DURATION_MS * 1000);//Attente 

        
    }
    detacher_smp(smp);

}