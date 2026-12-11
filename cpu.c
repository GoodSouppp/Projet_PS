#include "fonctions.h"
#include <string.h>

volatile sig_atomic_t continu = 1;

void handle_sigterm(int sig){
  (void)sig;
  continu = 0;
}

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
  struct sigaction sa;
  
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

  //on prepare notre sigaction si shutdown
  sa.sa_handler = handle_sigterm;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGTERM, &sa, NULL) == -1) {
    perror("sigaction SIGTERM (cpu.c)");
    exit(1);
  }
  
  //genere cle pour sem et smp
  cle_smp = gen_cle(CLE_SMP);
  cle_sem = gen_cle(CLE_SEM);
  if (cle_smp == -1 || cle_sem == -1) {
    exit(1);
  }
  //recup du segment de memoire partagee
  shmid = recup_smp(cle_smp);
  if (shmid == -1) {
    exit(1);
  }
  smp = attacher_smp(shmid);
  if (smp == (void *)-1) {
    exit(1);
  }
  //recup du semaphore
  semaphore = recup_sem(cle_sem);
  if (semaphore == -1) {
    detacher_smp(smp);
    exit(1);
  }

  //on enregistre le pid du cpu dans sa propre case de la meoire
  if (P(semaphore) == -1) {
    detacher_smp(smp);
    exit(1);
  }//on ferme le semaphore
  smp->cpus[id].cpu_pid = getpid();
  V(semaphore);//on reouvre 

  while (continu){
    
    if (P(semaphore)==-1){
      if (!continu) break;
      continue;
    }
    etat = smp->etat;
    is_busy = smp->cpus[id].is_busy;
    task_id = smp->cpus[id].task_id;
    if (etat == 0){
      V(semaphore);
      usleep(10000);
      continue;
    }

    if (is_busy == 1){
      if (task_id < 0 || task_id >= MAX_TASKS) { //verification si la tache existe ou est possible
        smp->cpus[id].is_busy = 0;
        smp->cpus[id].task_id = -1;
        smp->cpus[id].real_pid = -1;
        V(semaphore);
        continue;
      }
      real_pid = smp->tasks[task_id].real_pid;
      strcpy(binary_name, smp->tasks[task_id].binary_name);//on colle le nom de l'executable necessaire a ce processus donc task_compute ou service

      //on recupere nos deux arguments pour la ligne de commande
      arg1 = smp->tasks[task_id].argument1;
      arg2 = smp->tasks[task_id].argument2;
      V(semaphore);

      //si noter real_pid est 0 ou -1 on doit lancer une nouvelle tâche
      if (real_pid<=0){
	if (!continu) break; // on evite de fork pendant shutdown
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
    if (P(semaphore) != -1) {
	    smp->tasks[task_id].state = STATE_TERMINATED;
	    smp->tasks[task_id].cpu_assigned = -1;
	    smp->cpus[id].is_busy = 0;
	    smp->cpus[id].task_id = -1;
	    smp->cpus[id].real_pid = -1;
	    V(semaphore);
	  }
	  usleep(10000);
	  continue; //pour eviter le waitpid
	}else if (pid == 0){//si on est dans le fiston
	  execlp(chemin, binary_name, str1, str2, NULL);// on donne l'exe, le argv0, argv1 et argv2
	  perror("execlp (cpu.c)");
	  exit(1);
	}else{//si on et dans le padre
	  real_pid = pid;
	  if (P(semaphore) == -1) break;
	  smp->tasks[task_id].cpu_origin = id;
	  smp->cpus[id].real_pid = pid;
	  smp->tasks[task_id].real_pid = pid;
	  smp->tasks[task_id].cpu_assigned = id;
	  smp->tasks[task_id].state = STATE_RUNNING;
	  V(semaphore);
	}
	
      }else {//sinon dans le cas où il y a deja une tache on la relance
	if (kill(real_pid, SIGCONT) == -1) {//on relance la tache 
          perror("kill SIGCONT (cpu.c)");
          if (P(semaphore) == -1) break;
          if (errno == ESRCH) {
            smp->tasks[task_id].state = STATE_TERMINATED;
          }
	  smp->tasks[task_id].cpu_assigned = -1;
	  smp->cpus[id].is_busy = 0;
	  smp->cpus[id].task_id = -1;
	  smp->cpus[id].real_pid = -1;
	  V(semaphore);
	  continue;
	}
	if (P(semaphore) == -1) break;
  smp->cpus[id].real_pid = real_pid;
	smp->tasks[task_id].cpu_assigned = id;
	smp->tasks[task_id].state = STATE_RUNNING;
	V(semaphore);
      }
      while (continu) {
	while (continu && (res = waitpid(real_pid, &status, WNOHANG | WUNTRACED)) == 0){
	  usleep(10000); //pour eviter de perdreen performa,ce avec un cpu trop utilisé
	}
	if (!continu) break;
	
	if (res>0){
	  if (P(semaphore) == -1) break;
	  if (WIFEXITED(status) || WIFSIGNALED(status)){//si on a fait task_compute alors la tache est fini on change donc l'etat en terminé
	    smp->tasks[task_id].state = STATE_TERMINATED;
      smp->tasks[task_id].real_pid = -1;
	    //on libere le cpu
	    smp->tasks[task_id].cpu_assigned = -1;
	    smp->cpus[id].is_busy = 0;
	    smp->cpus[id].task_id = -1;
	    smp->cpus[id].real_pid = -1;
	    V(semaphore);
	    break;
	  }else if (WIFSTOPPED(status)){
	    if (smp->etat == 0) {
              //Dans le cas d'un freeze on attend resume
              V(semaphore);
              while (continu) {
                if (P(semaphore) == -1) break;
                etat = smp->etat;
                V(semaphore);
                if (etat == 1) break;
                usleep(10000);
              }
              if (!continu) break;
              // Si la tâche a été suspendue (stop <id>) pendant le freeze, on libère le CPU
              if (P(semaphore) == -1) break;
              if (smp->tasks[task_id].state != STATE_RUNNING) {
                smp->tasks[task_id].cpu_assigned = -1;
                smp->cpus[id].is_busy = 0;
                smp->cpus[id].task_id = -1;
                smp->cpus[id].real_pid = -1;
                V(semaphore);
                break;
              }
              V(semaphore);
              continue;
	    }
	    // si on a fait task_service alors la tache est en pause on change donc l'etat et le temps de dodo
            if (smp->tasks[task_id].state == STATE_RUNNING) {
              smp->tasks[task_id].state = STATE_IDLE;
              smp->tasks[task_id].temps_dodo_rest = smp->tasks[task_id].argument2;
            }
            smp->tasks[task_id].cpu_assigned = -1;
            smp->cpus[id].is_busy = 0;
            smp->cpus[id].task_id = -1;
            smp->cpus[id].real_pid = -1;
            V(semaphore);
            break;
	  }
	  V(semaphore);
	}else{//si res<0
	  if (errno == EINTR) continue;
	  perror("waitpid (cpu.c)");
	  if (P(semaphore) == -1) break;
	  if (smp->tasks[task_id].cpu_assigned == id) {
	    smp->tasks[task_id].cpu_assigned = -1;
	  }
	  smp->cpus[id].is_busy = 0;
	  smp->cpus[id].task_id = -1;
	  smp->cpus[id].real_pid = -1;
	  V(semaphore);
	  break;
	}
      }
      
    }else{
      V(semaphore);
      usleep(10000); //pareil que tout à l'heure pour eviter qu'il tourne trop pour rien, n ajoute un peu de delay pour ralentir la demande au cpu
    }
    
    
  }
  while (waitpid(-1, NULL, 0) > 0);//pour eviter que des processus restent pour rien
  detacher_smp(smp);
  exit(0);
  
}
