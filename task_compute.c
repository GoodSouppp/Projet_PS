#include "simos.h"
#include <time.h>

int main (int argc, char*argv[]){
  int minimum;
  int maximum;
  int i;
  int D;
  srand(time(NULL) ^ getpid());
  //on verifie qu'il ya deux arguments et qu'ils sont strictement positif
  if (argc < 3 || atoi(argv[1]) <=0 || atoi(argv[2]) <=0){
    fprintf(stderr,"Erreur, le main (task_compute.c) demande 2 arguments et ils doivent être supérieur à 0 !\n");
    exit(1);
  }

  //on initialise notre nbr de tics minimum et maximum
  minimum = atoi(argv[1]);
  maximum = atoi(argv[2]);

  //on verifie les valeurs 
  if (maximum < minimum){
    fprintf(stderr,"Erreur, (task_compute.c) le minimum doit être plus petit que le maximum !\n");
    exit(1);
  }
  //on tire la charge D
  D = minimum + rand() % (maximum - minimum +1);
  
  //on endors le processus le nombre de fois necessaire
  for (i = 0; i<D; i++){
    usleep(TICK_DURATION_MS * 1000);//on passe de millisecondes à micro pour usleep
  }
  exit(0);
}
