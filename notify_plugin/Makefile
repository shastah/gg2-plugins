CC = gcc
OBJS = notify_plugin.o 
LIBS = libnotify_plugin.so

GTK2_CFLAGS = `pkg-config gtk+-2.0 --cflags`
GTK2_LIBS = `pkg-config gtk+-2.0 --libs`

GDK2_CFLAGS = `pkg-config gdk-2.0 --cflags`
GDK2_LIBS = `pkg-config gdk-2.0 --libs`

X_LIBS = -lgdk-x11-2.0 -lXt -lXext -lX11 -L/usr/X11R6/lib

GG2_CFLAGS = `pkg-config gg2_core --cflags`
GG2_LIBS = `pkg-config gg2_core --libs`
GG2_LIBS_PATH=`pkg-config --variable=libdir gg2_core`/gg2

CFLAGS = -g -O2 -pthread -Wall -Wno-uninitialized -Wchar-subscripts -Wnested-externs -Wpointer-arith -Wno-sign-compare -I/usr/include/glib-2.0 -I/usr/lib/glib-2.0/include 


.c.o:
	$(CC) $(CFLAGS) -Wall -c -o $@ $< \
	$(GTK2_CFLAGS) \
	$(GDK2_CFLAGS) \
	$(GG2_CFLAGS)

$(LIBS): $(OBJS)
	$(CC) -Wall -shared -o $(LIBS) $(OBJS) \
	-Wl,--rpath -Wl,$(GG2_LIBS_PATH) \
	-Wl,--export-dynamic \
	-Wl,-soname,$(LIBS) \
	$(GTK2_LIBS) \
	$(GG2_LIBS) \
	$(GDK2_LIBS) \
	$(X_LIBS)

install:
	cp $(LIBS) $(GG2_LIBS_PATH)
	
clean: 
	rm -f $(OBJS) $(LIBS)


