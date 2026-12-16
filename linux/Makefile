# Light Leak screensaver — Linux build
CC ?= gcc
CFLAGS ?= -O2 -Wall
LIBS = -lX11 -lGL -lm

light-leak: light-leak.c ../shaders/shaders.h
	$(CC) $(CFLAGS) -o $@ light-leak.c $(LIBS)

install: light-leak
	install -Dm755 light-leak $(DESTDIR)/usr/local/bin/light-leak

clean:
	rm -f light-leak
