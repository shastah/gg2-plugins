FLAGS=`pkg-config glib-2.0 gnet-2.0 libxml-2.0 gg2_core libtlen-2.0 --cflags --libs`

all:
	gcc tlen2_plugin.c -o tlen2_plugin.so -shared $(FLAGS)
