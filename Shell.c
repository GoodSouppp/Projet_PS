#include <string.h>
#include "fonctions.h"

void boot(smp_t **smp, int *demarre, int *shmid, int *semaphore, int *file_mess, pid_t *pid_noyau, pid_t cpus[]) {
  key_t cle_smp, cle_sem, cle_fm;
  pid_t pid;
  char id_en_str[16];
  int i, j;

  //on regarde si l'OS a pas déjà démarré sinon bug
  if (*demarre == 1) {
    fprintf(stderr, "Erreur (Shell.c) SimOS a déjà démarré !\n");
    return;
  }
  //on creer les cles des IPC
  cle_smp = gen_cle(CLE_SMP);
  cle_sem = gen_cle(CLE_SEM);
  cle_fm = gen_cle(CLE_FM);
  if (cle_smp == -1 || cle_sem == -1 || cle_fm == -1) {
    return;
  }
  //on creer les 3 IPC avec les cles et on verifie bien a chaque fois sinon on vide ceux déjà créés
  *shmid = creer_smp(cle_smp);
  if (*shmid == -1) {
    return;
  }
  *smp = attacher_smp(*shmid);
  if (*smp == (void *)-1) {
    *smp = NULL;
    detruire_smp(*shmid);
    return;
  }
  *semaphore = creer_sem(cle_sem);
  if (*semaphore == -1) {
    detacher_smp(*smp);
    *smp = NULL;
    detruire_smp(*shmid);
    return;
  }
  *file_mess = msgget(cle_fm, IPC_CREAT | IPC_EXCL | 0660);
  if (*file_mess == -1) {
    perror("msgget boot (Shell.c)");
    detruire_sem(*semaphore);
    detacher_smp(*smp);
    *smp = NULL;
    detruire_smp(*shmid);
    return;
  }

  //on initialise la memoire partagee avec la protection P (fermeture) et V (ouverture)
  if (P(*semaphore) == -1) {
    msgctl(*file_mess, IPC_RMID, NULL);
    detruire_sem(*semaphore);
    detacher_smp(*smp);
    *smp = NULL;
    detruire_smp(*shmid);
    return;
  }
  **smp = init_smp();
  V(*semaphore);

  //on lance mtn le processus d'ordonnance
  pid = fork();
  if (pid < 0) { //erreur
    perror("fork ordonance (shell)");
    msgctl(*file_mess, IPC_RMID, NULL);
    detruire_sem(*semaphore);
    detacher_smp(*smp);
    *smp = NULL;
    detruire_smp(*shmid);
    return;
  } else if (pid == 0) { //dans le fils
    //on lance l'ordonanceur
    execl("./ordonanceur", "ordonanceur", NULL);
    perror("execl odonance (Shell.c)");
    exit(1);
  } else {
    *pid_noyau = pid;
  }

  for (i = 0; i < MAX_CPUS; i++) {
    snprintf(id_en_str, sizeof(id_en_str), "%d", i); //transforme int id en str id
    pid = fork();
    if (pid < 0) { //erreur
      perror("fork cpu (shell)");
      //en plus des ipc on doit tuer le noyau déjà créé et les cpu d'avant
      if (kill(*pid_noyau, SIGTERM) == -1 && errno != ESRCH) {
        perror("kill noyau fork cpu (Shell.c)");
      }
      waitpid(*pid_noyau, NULL, 0);

      for (j = 0; j < i; j++) {
        if (kill(cpus[j], SIGTERM) == -1 && errno != ESRCH) {
          perror("kill cpu dork cpu (Shell.c)");
        }
        waitpid(cpus[j], NULL, 0);
      }

      msgctl(*file_mess, IPC_RMID, NULL);
      detruire_sem(*semaphore);
      detacher_smp(*smp);
      *smp = NULL;
      detruire_smp(*shmid);
      return;
    } else if (pid == 0) { //dans le fils
      //on lance un cpu
      execl("./cpu", "cpu", id_en_str, NULL);
      perror("execl cpu (Shell.c)");
      exit(1);
    } else {
      P(*semaphore);
      (*smp)->cpus[i].cpu_pid = pid;
      V(*semaphore);
      cpus[i] = pid;
    }
  }
  *demarre = 1;
}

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

void afficher_cpu(smp_t*smp, int i){
  if (smp->cpus[i].is_busy == 1) {
    printf("CPU %d\n     [PID %d] : OCCUPE par la Tâche %d (PID fils %d)\n",i, smp->cpus[i].cpu_pid, smp->cpus[i].task_id, smp->cpus[i].real_pid);
  } else {
    printf("CPU %d\n     [PID %d] : LIBRE\n", i, smp->cpus[i].cpu_pid);
  }
}

void afficher_task(smp_t*smp, int i){
  if (smp->tasks[i].task_id != -1) {
    printf("ID %d (%s) PID: %d, Etat: %s, CPU: %d, Tics: %d, Dodo: %d\n",smp->tasks[i].task_id,smp->tasks[i].binary_name,smp->tasks[i].real_pid,str_etat(smp->tasks[i].state),smp->tasks[i].cpu_assigned,smp->tasks[i].ticks_consumed,smp->tasks[i].temps_dodo_rest);
    printf("Args: [%d, %d]\n",smp->tasks[i].argument1,smp->tasks[i].argument2);
  }
}

void down(smp_t **smp, int *demarre, int shmid, int semaphore, int file_mess, pid_t pid_noyau, pid_t cpus[]) {
  int i;
  //on arrete ici tout ce qui est vivant avant de coper le programme
  //on kill les taches vivantes
  P(semaphore);
  (*smp)->etat = 0;
  for (i = 0; i < MAX_TASKS; i++) {
    if ((*smp)->tasks[i].task_id != -1 && (*smp)->tasks[i].state != STATE_TERMINATED && (*smp)->tasks[i].real_pid > 0) {
      if (kill((*smp)->tasks[i].real_pid, SIGKILL) == -1 && errno != ESRCH) {
        perror("kill tasks shutdown (Shell.c)");
      }
    }
  }
  V(semaphore);
  
  //on arrete les cpu et on attend leurs fermetures
  for (i = 0; i < MAX_CPUS; i++) {
    if (kill(cpus[i], SIGTERM) == -1 && errno != ESRCH) {
      perror("kill cpu shutdown (Shell.c)");
    }
    if (waitpid(cpus[i], NULL, 0) == -1) {
      perror("waitpid cpu shutdown (Shell.c)");
    }
  }

  //on kill le noyau pour evitr les nouvelles taches
  if (kill(pid_noyau, SIGTERM) == -1 && errno != ESRCH) {
    perror("kill noyau shutdown (Shell.c)");
  }
  if (waitpid(pid_noyau, NULL, 0) == -1) {
    perror("waitpid noyau shutdown (Shell.c)");
  }

  //et on detruit les ipc
  if (detacher_smp(*smp) == -1) {
    fprintf(stderr, "Erreur detacher_smp shutdown (Shell.c)\n");
  }
  *smp = NULL;

  if (detruire_smp(shmid) == -1) {
    fprintf(stderr, "Erreur detruire_smp shutdown (Shell.c)\n");
  }
  if (detruire_sem(semaphore) == -1) {
    fprintf(stderr, "Erreur detruire_sem shutdown (Shell.c)\n");
  }
  if (msgctl(file_mess, IPC_RMID, NULL) == -1) {
    perror("msgctl shutdown (Shell.c)");
  }

  *demarre = 0;
  printf("SimOS se coupe...\n");
}

int main() {
  smp_t *smp = NULL;
  char line[1024];
  int quitter = 0;
  int len;
  int demarre = 0;
  int shmid = -1, semaphore=-1, file_mess=-1;
  pid_t pid_noyau = -1;
  pid_t cpus[MAX_CPUS];
  int i, k, j;
  msg_t msg;
  int id_cible;
  int nb, a, b;
  char infos[40];
  struct sigaction sa;
  
  sa.sa_handler = SIG_IGN;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGINT, &sa, NULL) == -1) {
    perror("sigaction SIGINT (Shell.c)");
    exit(1);
  }
  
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
      boot(&smp, &demarre, &shmid, &semaphore, &file_mess, &pid_noyau, cpus);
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
      if (nb <= 0 || a <= 0 || b <= 0 || a>b){
	fprintf(stderr, "Erreur, (run compute) vous devez avoir un nombre > 0 et arg1<=arg2\n");
      }else if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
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
      if (nb <= 0 || a <= 0 || b <= 0){
	fprintf(stderr, "Erreur, (run service) vous devez avoir un nombre > 0 et arg1<=arg2\n");
      }else if (msgsnd(file_mess, &msg, sizeof(msg) - sizeof(long), 0) == -1){
	perror("msgsnd run_service (Shell.c)");
      }
    }else if (strcmp(line, "top") == 0){
      P(semaphore);
      //on affiche les infos sur l'etat de la simu
      printf("+---------------------------------------------+\n");
      printf("|          INFOS SUR LA SIMULATION            |\n");
      printf("+---------------------------------------------+\n\n");
      if (smp->etat == 1){
	strcpy(infos, "RUNNING");
      }else{
	strcpy(infos, "FREEZING");
      }
      printf("ETAT : %s\n", infos);
      printf("HORLOGE DE TICS : %d\n", smp->compteur_ticks);
      printf("FILE D'ATTENTE : %d\n", smp->nb_prets);
      printf("Contenu file d'attente : ");
      if (smp->nb_prets == 0) {
	printf("vide");
      } else {//affichage de la file d'atente dans l'ordre
	for (k = 0; k < smp->nb_prets; k++) {
	  j = (smp->tete + k) % MAX_TASKS;
	  printf("[%d] ", smp->id_prets[j]);
	}
      }
      printf("\n\n");
      
      printf("Infos sur CPUs : \n");
      for (i = 0; i < MAX_CPUS; i++) {
	afficher_cpu(smp, i);
      }
      printf("\nInfos sur Processus :\n");
      for (i = 0; i < MAX_TASKS; i++) {
        afficher_task(smp, i);
      }
      V(semaphore);
    }else if (sscanf(line, "cpu %d", &id_cible) == 1) {
      if (id_cible < 0 || id_cible >= MAX_CPUS) {
        fprintf(stderr, "Erreur, (Shell.c) id CPU impossible.\n");
      } else{
	P(semaphore);
	afficher_cpu(smp, id_cible);
	V(semaphore);
      }
    }else if (strcmp(line, "cpu") == 0) {
      P(semaphore);
      for (i = 0; i < MAX_CPUS; i++) {
	afficher_cpu(smp, i);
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
	  afficher_task(smp, id_cible);
	}
	V(semaphore);
      }
    }else if (strcmp(line, "pcb") == 0) {
      P(semaphore);
      for (i = 0; i < MAX_TASKS; i++) {
        afficher_task(smp, i);
      }
      V(semaphore);
    }else if (strcmp(line, "shutdown") == 0) {
      down(&smp, &demarre, shmid, semaphore, file_mess, pid_noyau, cpus);
    } else if (strlen(line) > 0) {
      //cas d'une commande innexistante, mal ecrite ou de rien
      fprintf(stderr, "Commande inconnue : %s\n", line);
    }

    
  }// fin while
  if (demarre == 1) {
    down(&smp, &demarre, shmid, semaphore, file_mess, pid_noyau, cpus);
  }

  exit(0);
}//fin main
