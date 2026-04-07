CC      = cc
CFLAGS  = -O2 -Wall -Wextra
PREFIX  = /usr/local

all: libtree2dot

libtree2dot: libtree2dot.c
	$(CC) $(CFLAGS) -o $@ $<

install: libtree2dot
	install -Dm755 libtree2dot $(DESTDIR)$(PREFIX)/bin/libtree2dot

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/libtree2dot

clean:
	rm -f libtree2dot

.PHONY: all install uninstall clean
