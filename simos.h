#ifndef SIMOS_H
#define SIMOS_H

#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <sys/ipc.h>




#define MAX_CPUS 8
#define MAX_TASKS 128
#define TICK_DURATION_MS 100
#define MIN 0
#define MAX 5
#define CHEMIN "simos.h"

#define CLE_SMP 'M'
#define CLE_FM 'Q'
#define CLE_SEM 'S'


typedef enum {
  BOOT,
  RUN_COMPUTE,
  RUN_SERVICE,
  TOP,
  CPU,
  PCB,
  FREEZE,
  RESUME,
  STOP,
  CONT,
  SHUTDOWN,
  QUIT
} type_cmd_t;

typedef enum {
  STATE_READY,
  STATE_RUNNING,
  STATE_IDLE,
  STATE_SUSPENDED,
  STATE_TERMINATED
} task_state_t;

typedef struct {
  int is_busy;
  int task_id;
  pid_t real_pid;
  pid_t cpu_pid;
} cpu_t;

typedef struct {
  int task_id;
  pid_t real_pid;
  char binary_name[64];
  task_state_t state;
  int cpu_assigned;
  int ticks_consumed;
  int temps_dodo_rest;
  int argument1;
  int argument2;
} pcb_t;


typedef struct {
  cpu_t cpus[MAX_CPUS];
  pcb_t tasks[MAX_TASKS];
  int id_prets[MAX_TASKS];
  int tete;
  int nb_prets;
  int compteur_ticks;
  int etat; //1 = running et 0 = freeze
} smp_t;

typedef struct {
  long mtype;
  type_cmd_t cmd;
  pid_t envoyeur_pid;
  int id_cible;
  char binary_name[64];
  int nb;
  int argument1;
  int argument2;
} msg_t;



#endif
