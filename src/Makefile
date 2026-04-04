CC=gcc
CFLAGS=-Wall -Wextra -O0 -g

all: run #basically implement all and all depends on test

run: uthread.c immidiate_test.c
	$(CC) $(CFLAGS) -o test uthread.c immidiate_test.c

clean:
	rm -f test