CC = gcc
CFLAGS = -O2 -Wall -I$(MGBA_SRC)/include -I$(MGBA_BUILD)/include $(shell sdl2-config --cflags)
LIBS = $(MGBA_BUILD)/libmgba.a $(shell sdl2-config --libs) -lz -lpng -lm -lpthread

EmuladorGBA: main.c ; $(CC) $(CFLAGS) main.c -o EmuladorGBA $(LIBS)
