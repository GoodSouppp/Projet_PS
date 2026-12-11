CC = gcc
CFLAGS = -Wall -Wextra -g

EXECS = Shell ordonanceur cpu compute service
OBJS = fonctions.o Shell.o ordonanceur.o cpu.o

all: $(EXECS)

Shell: Shell.o fonctions.o
	$(CC) $(CFLAGS) -o $@ $^

ordonanceur: ordonanceur.o fonctions.o
	$(CC) $(CFLAGS) -o $@ $^

cpu: cpu.o fonctions.o
	$(CC) $(CFLAGS) -o $@ $^

compute: task_compute.c simos.h
	$(CC) $(CFLAGS) -o $@ task_compute.c

service: task_service.c simos.h
	$(CC) $(CFLAGS) -o $@ task_service.c

fonctions.o: fonctions.c fonctions.h simos.h
	$(CC) $(CFLAGS) -c $<

Shell.o: Shell.c fonctions.h simos.h
	$(CC) $(CFLAGS) -c $<

ordonanceur.o: ordonanceur.c ordonanceur.h fonctions.h simos.h
	$(CC) $(CFLAGS) -c $<

cpu.o: cpu.c fonctions.h simos.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJS) $(EXECS)