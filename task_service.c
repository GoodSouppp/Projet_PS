#include "simos.h"

int main(int argc, char *argv[]){
  int travail;
  int i;
  // On verifie le nombre d'arguments et si les durees sont pas nulles ou negatives
  if (argc < 3 || atoi(argv[1]) <= 0 || atoi(argv[2]) <= 0){
    fprintf(stderr,"Erreur, le main (task_service.c) demande 2 argument et ils doivent être supérieur à 0 !\n");
    return 1;
  }

  //on initialise notre duree de travail
  travail = atoi(argv[1]);

  //boucle infini
  while (1){
    //on met notre boucle de travail
    for (i=0; i<travail; i++){
      usleep(TICK_DURATION_MS * 1000);
      
    }
    //fin de boucle donc fin du travail, le processus "s'auto suspend"
    kill(getpid(), SIGSTOP);
  }

  return 0;
    
}
