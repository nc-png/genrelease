CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra
LDLIBS  := -lz-ng

genrelease: genrelease.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f genrelease

.PHONY: clean
