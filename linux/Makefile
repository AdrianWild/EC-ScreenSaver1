# Eclectic Designs screensaver — Linux build
CC ?= gcc
CFLAGS ?= -O2 -Wall
LIBS = -lX11 -lGL -lm

eclectic-designs: eclectic-designs.c ../shaders/shaders.h
	$(CC) $(CFLAGS) -o $@ eclectic-designs.c $(LIBS)

install: eclectic-designs
	install -Dm755 eclectic-designs $(DESTDIR)/usr/local/bin/eclectic-designs

clean:
	rm -f eclectic-designs
