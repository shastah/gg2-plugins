# Makefile for auto-away plugin for GNU Gadu 2
# by Slawek Mikula <zorba@silesianet.pl>

CC = gcc
OBJS = aaway.o
LIBS = libaaway.so

GTK2_CFLAGS = `pkg-config gtk+-2.0 --cflags`
GTK2_LIBS = `pkg-config gtk+-2.0 --libs`

X_LIBS = -lgdk-x11-2.0 -lXt -lXext -lX11 -L/usr/X11R6/lib -lXss

GG2_CFLAGS = `pkg-config gg2_core --cflags`
GG2_LIBS = `pkg-config gg2_core --libs`
GG2_LIBS_PATH=`pkg-config --variable=libdir gg2_core`/gg2


.c.o:
	$(CC) -Wall -c -o $@ $< \
	$(GTK2_CFLAGS) \
	$(GG2_CFLAGS)

$(LIBS): $(OBJS)
	$(CC) -Wall -shared -o $(LIBS) $(OBJS) \
	-Wl,--rpath -Wl,$(GG2_LIBS_PATH) \
	-Wl,--export-dynamic \
	-Wl,-soname,$(LIBS) \
	$(GTK2_LIBS) \
	$(GG2_LIBS) \
	$(X_LIBS)

install:
	cp $(LIBS) $(GG2_LIBS_PATH)
	
clean: 
	rm -f $(OBJS) $(LIBS)
