# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 GNULinuxBP
# Based on classic-menu by Andres Cortez (https://gitlab.com/AnddyCort/classic-menu)

CC = gcc
NAME = bpmenu-lxde
SRCS = $(wildcard src/*.c)
HDRS = $(wildcard src/*.h)
PKGS = gtk+-3.0 lxpanel libfm-gtk3
LOCALEDIR = /usr/share/locale

ifeq ($(ARCH),i386)
    PLUGIN = $(NAME)-i386.so
    export PKG_CONFIG_LIBDIR = /usr/lib/i386-linux-gnu/pkgconfig:/usr/share/pkgconfig
    ARCH_FLAGS = -m32
else
    PLUGIN = $(NAME).so
    ARCH_FLAGS =
endif

LXPANEL_INCLUDE = $(shell pkg-config --variable=includedir lxpanel)
LXPANEL_LIBDIR = $(shell pkg-config --variable=pkglibdir lxpanel)
CFLAGS = -Wall -fPIC -shared -fvisibility=hidden $(ARCH_FLAGS) -DLOCALEDIR=\"$(LOCALEDIR)\" $(shell pkg-config --cflags $(PKGS)) -I$(LXPANEL_INCLUDE)
LIBS = $(shell pkg-config --libs $(PKGS)) -lX11 -Wl,-rpath,$(LXPANEL_LIBDIR)
PLUGINDIR = $(shell pkg-config --variable=pluginsdir lxpanel)

PO_FILES = $(wildcard lang/*.po)
MO_FILES = $(PO_FILES:.po=.mo)

all: $(PLUGIN) $(MO_FILES)

$(PLUGIN): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $(PLUGIN) $(SRCS) $(LIBS)

lang/%.mo: lang/%.po
	msgfmt --check -o $@ $<

pot:
	xgettext -k_ -kN_ --from-code=UTF-8 --package-name="BPMenu LXDE" --copyright-holder=GNULinuxBP -o lang/$(NAME).pot $(SRCS)
	sed -i -e 's/^# SOME DESCRIPTIVE TITLE\./# Translation template for BPMenu LXDE./' -e 's/^# Copyright (C) YEAR/# Copyright (C) 2026/' -e '/^# FIRST AUTHOR/d' lang/$(NAME).pot

update-po: pot
	for f in $(PO_FILES); do msgmerge --update --backup=none $$f lang/$(NAME).pot; done

install: $(PLUGIN) $(MO_FILES)
	install -d $(DESTDIR)$(PLUGINDIR)
	install -m 644 $(PLUGIN) $(DESTDIR)$(PLUGINDIR)/$(NAME).so
	for f in $(MO_FILES); do \
		lang=$$(basename $$f .mo); \
		install -d $(DESTDIR)$(LOCALEDIR)/$$lang/LC_MESSAGES; \
		install -m 644 $$f $(DESTDIR)$(LOCALEDIR)/$$lang/LC_MESSAGES/$(NAME).mo; \
	done

clean:
	rm -f $(NAME).so $(NAME)-i386.so lang/*.mo

.PHONY: all pot update-po install clean
