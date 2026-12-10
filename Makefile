CC = gcc
CFLAGS = -Wall -Wextra -g
TARGETS = simos kernel cpu compute service
OBJS_COMMON = utilitaires.o

all: $(TARGETS)

simos: simos.o $(OBJS_COMMON)
	$(CC) $(CFLAGS) -o $@ $^

kernel: kernel.o $(OBJS_COMMON)
	$(CC) $(CFLAGS) -o $@ $^

cpu: cpu.o $(OBJS_COMMON)
	$(CC) $(CFLAGS) -o $@ $^

compute: compute.o
	$(CC) $(CFLAGS) -o $@ $^

service: service.o
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c simos.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f .o $(TARGETS)

archive: clean
	tar -czvf L3_PROJET_Berdiel_Mael_Claude_Martin.tgz .c .h Makefile