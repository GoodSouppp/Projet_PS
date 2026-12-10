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

    while (!stop){
        ssize_t r = msgrcv(cle_msg, &msg, sizeof(msg_t) - sizeof(long), 0, IPC_NOWAIT);

        smp->compteur_ticks+=1;
    }


}
//analyse les requetes du shell ( a faire apres avoir fait shell )

