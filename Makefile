CC = gcc
SRC = classic-menu.c
PKGS = gtk+-3.0 lxpanel libfm-gtk3
BINDIR = /usr/local/bin

ifeq ($(ARCH),i386)
    PLUGIN = classic-menu-i386.so
    export PKG_CONFIG_LIBDIR = /usr/lib/i386-linux-gnu/pkgconfig:/usr/share/pkgconfig
    ARCH_FLAGS = -m32
else
    PLUGIN = classic-menu.so
    ARCH_FLAGS =
endif

LXPANEL_INCLUDE = $(shell pkg-config --variable=includedir lxpanel)
LXPANEL_LIBDIR = $(shell pkg-config --variable=pkglibdir lxpanel)
CFLAGS = -Wall -fPIC -shared $(ARCH_FLAGS) $(shell pkg-config --cflags $(PKGS)) -I$(LXPANEL_INCLUDE)
LIBS = $(shell pkg-config --libs $(PKGS)) -lX11 -Wl,-rpath,$(LXPANEL_LIBDIR)
PLUGINDIR = $(shell pkg-config --variable=pluginsdir lxpanel)

all: $(PLUGIN)

$(PLUGIN): $(SRC)
	$(CC) $(CFLAGS) -o $(PLUGIN) $(SRC) $(LIBS)

install: $(PLUGIN)
	install -d $(DESTDIR)$(PLUGINDIR)
	install -m 644 $(PLUGIN) $(DESTDIR)$(PLUGINDIR)/classic-menu.so

clean:
	rm -f classic-menu.so classic-menu-i386.so

.PHONY: all install clean
