#include <string.h>
#include "fonctions.h"

int main() {
  smp_t *smp = NULL;
  char line[1024];
  int quitter = 0;
  int len;
  int demarre= 0;
  int shmid, semaphore, file_mess;
  key_t cle_smp, cle_sem, cle_fm;
  pid_t pid_noyau, pid;
  pid_t cpus[MAX_CPUS];
  char id_en_str[16];
  int i;

  while (!quitter) {
    printf("\n>> ");
    fflush(stdout);
        
    if (!fgets(line, sizeof(line), stdin)) {
      break;
    }
    //on eneleve \n du fgets 
    len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
      line[len - 1] = '\0';
    }
    
    if (strcmp(line, "boot") == 0) {
      //on regarde si l'OS a pas déjà démarré sinon bug
      if (demarre == 1){
	fprintf(stderr, "Erreur (Shell.c) SimOS a déjà démarré !\n");
	continue;
      }
      //on creer les cles des IPC
      cle_smp = gen_cle(CLE_SMP);
      cle_sem = gen_cle(CLE_SEM);
      cle_fm = gen_cle(CLE_FM);
      //on creer les 3 IPC avec les cles
      shmid = creer_smp(cle_smp);
      smp = attacher_smp(shmid);
      semaphore = creer_sem(cle_sem);
      file_mess = msgget(cle_fm, IPC_CREAT | 0666);
      //on initialise la memoire partagee avec la protection P (fermeture) et V (ouverture)
      P(semaphore);
      *smp = init_smp();
      V(semaphore);
      //on lance mtn le processus d'ordonnance
      pid = fork();
      if (pid < 0){//erreur
	perror("fork ordonance (shell)");
	exit(1);
      }else if (pid == 0){//dans le fils
	//on lance l'ordonanceur
	execl("./kernel", "kernel", NULL);
	perror("execl odonance (Shell.c)");
	exit(1);
      }else{
	pid_noyau = pid;
      }

      for (i = 0; i<MAX_CPUS; i++){
	snprintf(id_en_str, sizeof(id_en_str), "%d", i);//transforme int id en str id
	pid = fork();
	if (pid < 0){//erreur
	  perror("fork cpu (shell)");
	  exit(1);
	}else if (pid == 0){//dans le fils
	  //on lance un cpu
	  execl("./cpu", "cpu", id_en_str, NULL);
	  perror("execl cpu (Shell.c)");
	  exit(1);
	}else{
	  cpus[i] = pid;
	}
      }
      demarre = 1;
    }
    
  }

  exit(0);
}
