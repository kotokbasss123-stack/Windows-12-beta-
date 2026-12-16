CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -O2
AR ?= ar

all: libw12kernel.a

presence.o: presence.c presence.h
	$(CC) $(CFLAGS) -c presence.c -o $@

power.o: power.c power.h
	$(CC) $(CFLAGS) -c power.c -o $@

sandbox.o: sandbox.c sandbox.h
	$(CC) $(CFLAGS) -c sandbox.c -o $@

libw12kernel.a: presence.o power.o sandbox.o
	$(AR) rcs $@ $^

clean:
	rm -f *.o libw12kernel.a

.PHONY: all clean
