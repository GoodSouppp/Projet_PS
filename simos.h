#ifndef SIMOS_H
#define SIMOS_H

#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/shm.h>
#include <sys/sem.h>


#define MAX_CPUS 8
#define MAX_TASKS 128
#define TICK_DURATION_MS 100
#define min 0
#define max 5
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
    int quantum_consumed;
    int sleep_remaining;
} pcb_t;


//Pour la liste d'attente, faire en sorte que les CPU devenus libres envoient un signal pour le signaler aux processus en attente, il envoie a l ordonnanceur puis l ordonnanceur au processus qui doit s exec
//Table Processus, Table CPU, file d'attente processus

#endif