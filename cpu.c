#include "fonctions.h"
#include <string.h>

int main (int argc, char * argv[]){
  int status;
  int id;
  int shmid;
  int semaphore;
  key_t cle_smp, cle_sem;
  smp_t *smp = NULL;
  int etat;
  int is_busy;
  int task_id;
  pid_t real_pid;
  char binary_name[64], chemin[80];//taille de binary_name avec en plus ./ mais dans le doute on met bien plus grand;
  int arg1, arg2;
  char str1[20], str2[20];//arg1 et arg2 mais leurs version str pour plus tard
  pid_t pid, res;
  
  //verif arguments
  if (argc < 2){
    fprintf(stderr,"Erreur, le main (cpu.c) attend 1 argument ! \n");
    exit(1);
  }
  //recup id
  id = atoi(argv[1]);
  //on verifie que l'id du cpu est possible donc entre 0 et 8
  if (id < 0 || id >= MAX_CPUS){
    fprintf(stderr,"Erreur, (cpu.c) votre id de cpu doit être en 0 et MAX_CPUS (8)\n");
    exit(1);
  }
  
  //genere cle pour la memoire partagee
  cle_smp = gen_cle(CLE_SMP);
  //recupere et attache la mem-partagee
  shmid = recup_smp(cle_smp);
  smp = attacher_smp(shmid);
  

  //recupere le semaphore
  cle_sem = gen_cle(CLE_SEM);
  semaphore = recup_sem(cle_sem);

  //on enregistre le pid du cpu dans sa propre case de la meoire
  P(semaphore);//on ferme le semaphore
  smp->cpus[id].cpu_pid = getpid();
  V(semaphore);//on reouvre 

  while (1){
    
    P(semaphore);
    etat = smp->etat;
    is_busy = smp->cpus[id].is_busy;
    task_id = smp->cpus[id].task_id;
    V(semaphore);
    if (etat == 0){
      usleep(10000);
      continue;
    }

    if (is_busy == 1){
      P(semaphore);
      real_pid = smp->tasks[task_id].real_pid;
      strcpy(binary_name, smp->tasks[task_id].binary_name);//on colle le nom de l'executable necessaire a ce processus donc task_compute ou service

      //on recupere nos deux arguments pour la ligne de commande
      arg1 = smp->tasks[task_id].argument1;
      arg2 = smp->tasks[task_id].argument2;
      V(semaphore);

      //si noter real_pid est 0 ou -1 on doit lancer une nouvelle tâche
      if (real_pid<=0){
	//on prepare le chemin de l'exe
	snprintf(chemin, sizeof(chemin), "./%s", binary_name);
	//on transforme nos argument en chaine pour la ligne de commande
	snprintf(str1, sizeof(str1), "%d", arg1);
	snprintf(str2, sizeof(str2), "%d", arg2);

	//creation du processus fils avec fork
	pid = fork();
	//si on a une rreur
	if (pid<0){
	  perror("fork (cpu.c)");
	}else if (pid == 0){//si on est dans le fiston
	  execl(chemin, binary_name, str1, str2, NULL);// on donne l'exe, le argv0, argv1 et argv2
	  perror("execl (cpu.c)");
	  exit(1);
	}else{//si on et dans le padre
	  real_pid = pid;
	  P(semaphore);
	  smp->cpus[id].real_pid = pid;
	  smp->tasks[task_id].real_pid = pid;
	  smp->tasks[task_id].cpu_assigned = id;
	  smp->tasks[task_id].state = STATE_RUNNING;
	  V(semaphore);
	}
	
      }else {//sinon dans le cas où il y a deja une tache on la relance
	kill(real_pid, SIGCONT);//reveil du processus
	P(semaphore);
	smp->tasks[task_id].cpu_assigned = id;
	smp->tasks[task_id].state = STATE_RUNNING;
	V(semaphore);
      }

      while ((res = waitpid(real_pid, &status, WNOHANG | WUNTRACED)) == 0){
	usleep(10000); //pour eviter de perdreen performa,ce avec un cpu trop utilisé
      }
      if (res>0){
	P(semaphore);
	if (WIFEXITED(status)){//si on a fait task_compute alors la tache est fini on change donc l'etat en terminé
	  smp->tasks[task_id].state = STATE_TERMINATED;
	  //on libere le cpu
	  smp->tasks[task_id].cpu_assigned = -1;
	  smp->cpus[id].is_busy = 0;
	  smp->cpus[id].task_id = -1;
	  smp->cpus[id].real_pid = -1;
	}else if (WIFSTOPPED(status)){// si on a fait task_server alors la tache est en pause on change donc l'etat et le temps de dodo
	  if (smp->etat == 1){
	    smp->tasks[task_id].state = STATE_IDLE;
	    smp->tasks[task_id].temps_dodo_rest = smp->tasks[task_id].argument2;
	    //on libere le cpu
	    smp->tasks[task_id].cpu_assigned = -1;
	    smp->cpus[id].is_busy = 0;
	    smp->cpus[id].task_id = -1;
	    smp->cpus[id].real_pid = -1;
	  }
	}
	V(semaphore);
      }
      
      
    }else{
      usleep(10000); //pareil que tout à l'heure pour eviter qu'il tourne trop pour rien, n ajoute un peu de delay pour ralentir la demande au cpu
    }
    
    
  }
  
  detacher_smp(smp);
  exit(0);
  
}
