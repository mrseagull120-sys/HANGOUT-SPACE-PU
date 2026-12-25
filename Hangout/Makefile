CC ?= cc
CFLAGS += -std=c11 -O2 -Wall -Wextra $(shell pkg-config --cflags raylib libcurl)
LDLIBS += $(shell pkg-config --libs raylib libcurl) -lm

hangout: main.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f hangout
.PHONY: clean
