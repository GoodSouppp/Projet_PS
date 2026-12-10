#include <string.h>
#include "fonctions.h"

char *str_etat(task_state_t etat) {//pour affiche l'etat d'une tache
  switch (etat) {
  case STATE_READY:      return "READY";
  case STATE_RUNNING:    return "RUNNING";
  case STATE_IDLE:       return "IDLE";
  case STATE_SUSPENDED:  return "SUSPENDED";
  case STATE_TERMINATED: return "TERMINATED";
  default:               return "INCONNU";
  }
}

int main() {
  smp_t *smp = NULL;
  char line[1024];
  int quitter = 0;
  int len;
  int demarre = 0;
  int shmid, semaphore, file_mess;
  key_t cle_smp, cle_sem, cle_fm;
  pid_t pid_noyau, pid;
  pid_t cpus[MAX_CPUS];
  char id_en_str[16];
  int i;
  msg_t msg;
  int id_cible;
  int nb, a, b;
  char infos[40];
  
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
	execl("./ordonanceur", "ordonanceur", NULL);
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
    }else if (strcmp(line, "quit") == 0) {
      if (demarre == 1){
	fprintf(stderr, "Erreur, vous devez faire un shutdown avant de quit.\n");
      }else{
	quitter = 1;
      }
    }else if (demarre == 0){
      	fprintf(stderr, "Erreur, vous devez faire un boot pour démarrer.\n");
    }else if (strcmp(line, "freeze") == 0){
      memset(&msg, 0, sizeof(msg_t));//remet à zéro pour éviter d'avoir des copies dans certaines variables de la structure
      //et maintenant j'iitialise ma structure
      msg.mtype = 1;
      msg.cmd = FREEZE;
      msg.envoyeur_pid = getpid();
      msg.nb = 1;
      //on envoie le msg dans la file
      if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd freeze (Shell.c)");
      }
    }else if (strcmp(line, "resume") == 0){
      memset(&msg, 0, sizeof(msg_t));//remet à zéro pour éviter d'avoir des copies dans certaines variables de la structure
      //et maintenant j'iitialise ma structure
      msg.mtype = 1;
      msg.cmd = RESUME;
      msg.envoyeur_pid = getpid();
      msg.nb = 1;
      if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd resume (Shell.c)");
      }
    }else if (sscanf(line, "stop %d", &id_cible) == 1){
      memset(&msg, 0, sizeof(msg_t));
      msg.mtype = 1;
      msg.cmd = STOP;
      msg.envoyeur_pid = getpid();
      msg.id_cible = id_cible;
      msg.nb = 1;
      if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd stop (Shell.c)");
      }
    }else if (sscanf(line, "cont %d", &id_cible) == 1){
      memset(&msg, 0, sizeof(msg_t));
      msg.mtype = 1;
      msg.cmd = CONT;
      msg.envoyeur_pid = getpid();
      msg.id_cible = id_cible;
      msg.nb = 1;
      if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd cont (Shell.c)");
      }
    }else if (sscanf(line, "run compute %d %d %d",&nb, &a, &b) == 3){
      memset(&msg, 0, sizeof(msg_t));
      msg.mtype = 1;
      msg.cmd = RUN_COMPUTE;
      strcpy(msg.binary_name, "task_compute");
      msg.envoyeur_pid = getpid();
      msg.argument1 = a;
      msg.argument2 = b;
      msg.nb = nb;
      if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd run_compute (Shell.c)");
      }
      
    }else if (sscanf(line, "run service %d %d %d",&nb, &a, &b) == 3){
      memset(&msg, 0, sizeof(msg_t));
      msg.mtype = 1;
      msg.cmd = RUN_SERVICE;
      strcpy(msg.binary_name, "task_service");
      msg.envoyeur_pid = getpid();
      msg.argument1 = a;
      msg.argument2 = b;
      msg.nb = nb;
      if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd run_service (Shell.c)");
      }
    }else if (strcmp(line, "top") == 0){
      P(semaphore);
      //on affiche les infos sur l'etat de la simu
      printf("+---------------------------------------------+\n");
      printf("+          INFOS SUR LA SIMULATOIN            |\n");
      printf("+---------------------------------------------+\n");
      if (smp->etat == 1){
	strcpy(infos, "RUNNING");
      }else{
	strcpy(infos, "FREEZING");
      }
      printf("|                 ETAT : %s              +\n", infos);
      printf("+---------------------------------------------+\n");
      printf("|            HORLOGE DE TICS : %d             |\n", smp->compteur_ticks);
      printf("+---------------------------------------------+\n");
      printf("|            FILE D'ATTENTE : %d              |\n", smp->nb_prets);
      printf("+---------------------------------------------+\n\n");
      
      printf("Infos sur CPUs : \n");
      for (i = 0; i < MAX_CPUS; i++) {
	if (smp->cpus[i].is_busy == 1) {
	  printf("CPU %d\n     [PID %d] : OCCUPE par la Tâche %d (PID fils %d)\n",i, smp->cpus[i].cpu_pid, smp->cpus[i].task_id, smp->cpus[i].real_pid);
	} else {
	  printf("CPU %d\n     [PID %d] : LIBRE\n", i, smp->cpus[i].cpu_pid);
	}
      }
      printf("\nInfos sur Processus :\n");
      for (i = 0; i < MAX_TASKS; i++) {
        if (smp->tasks[i].task_id != -1) {
	  printf("ID %d (%s) PID: %d, Etat: %s, CPU: %d, Tics: %d, Dodo: %d\n",smp->tasks[i].task_id,smp->tasks[i].binary_name,smp->tasks[i].real_pid,str_etat(smp->tasks[i].state),smp->tasks[i].cpu_assigned,smp->tasks[i].ticks_consumed,smp->tasks[i].temps_dodo_rest);
        }
      }
      V(semaphore);
    }else if (sscanf(line, "cpu %d", &id_cible) == 1) {
      if (id_cible < 0 || id_cible >= MAX_CPUS) {
        fprintf(stderr, "Erreur, (Shell.c) id CPU impossible.\n");
      } else{
	P(semaphore);
	if (smp->cpus[id_cible].is_busy == 1){
	  printf("CPU %d\n     [PID %d] : OCCUPE par la Tâche %d (PID fils %d)\n",id_cible, smp->cpus[id_cible].cpu_pid, smp->cpus[id_cible].task_id, smp->cpus[id_cible].real_pid);
	} else {
	  printf("CPU %d\n     [PID %d] : LIBRE\n", id_cible, smp->cpus[id_cible].cpu_pid);
	}
	V(semaphore);
      }
    }else if (strcmp(line, "cpu") == 0) {
      P(semaphore);
      for (i = 0; i < MAX_CPUS; i++) {
	if (smp->cpus[i].is_busy == 1) {
	  printf("CPU %d\n     [PID %d] : OCCUPE par la Tâche %d (PID fils %d)\n",i, smp->cpus[i].cpu_pid, smp->cpus[i].task_id, smp->cpus[i].real_pid);
	} else {
	  printf("CPU %d\n     [PID %d] : LIBRE\n", i, smp->cpus[i].cpu_pid);
	}
      }
      V(semaphore);
    }else if (sscanf(line, "pcb %d", &id_cible) == 1) {
      if (id_cible < 0 || id_cible >= MAX_TASKS) {
        fprintf(stderr, "Erreur, (Shell.c) id tâche impossible.\n");
      } else {
	P(semaphore);
	if (smp->tasks[id_cible].task_id == -1){
	  printf("Aucune tâche à l'id %d\n", id_cible);
	}else {
	  printf("ID %d (%s) PID: %d, Etat: %s, CPU: %d, Tics: %d, Dodo: %d\n",smp->tasks[id_cible].task_id,smp->tasks[id_cible].binary_name,smp->tasks[id_cible].real_pid,str_etat(smp->tasks[id_cible].state),smp->tasks[id_cible].cpu_assigned,smp->tasks[id_cible].ticks_consumed,smp->tasks[id_cible].temps_dodo_rest);
	}
	V(semaphore);
      }
    }else if (strcmp(line, "pcb") == 0) {
      P(semaphore);
      for (i = 0; i < MAX_TASKS; i++) {
        if (smp->tasks[i].task_id != -1) {
	  printf("ID %d (%s) PID: %d, Etat: %s, CPU: %d, Tics: %d, Dodo: %d\n",smp->tasks[i].task_id,smp->tasks[i].binary_name,smp->tasks[i].real_pid,str_etat(smp->tasks[i].state),smp->tasks[i].cpu_assigned,smp->tasks[i].ticks_consumed,smp->tasks[i].temps_dodo_rest);
        }
      }
      V(semaphore);
    }else if (strcmp(line, "shutdown") == 0) {
      //dans cette partie de ifelse on doit tout couper pour fermer le programme
      //on commence par les tâches en cours
      P(semaphore);
      for (i = 0; i < MAX_TASKS; i++) {
        if (smp->tasks[i].task_id != -1 && smp->tasks[i].state != STATE_TERMINATED && smp->tasks[i].real_pid > 0) {
          kill(smp->tasks[i].real_pid, SIGKILL);
        }
      }
      V(semaphore);

      //kill cpu et on attend gentillement qui se terminent
      for (i = 0; i < MAX_CPUS; i++) {
        kill(cpus[i], SIGTERM);
        waitpid(cpus[i], NULL, 0);
      }

      //kill le noyau et on attend
      kill(pid_noyau, SIGTERM);
      waitpid(pid_noyau, NULL, 0);

      //supprime les 3 IPC, file de mess, segment et semaphore
      detacher_smp(smp);
      smp = NULL;
      detruire_smp(shmid);
      detruire_sem(semaphore);
      msgctl(file_mess, IPC_RMID, NULL);

      demarre = 0;//pour dire que c'est fini a la boucle
      printf("SimOS se coupe...\n");
    } else if (strlen(line) > 0) {
      //cas d'une commande innexistante, mal ecrite ou de rien
      fprintf(stderr, "Commande inconnue : %s\n", line);
    }

    
    }// fin while

  exit(0);
}//fin main
