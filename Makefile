CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra

all: rastertoet2720fast

rastertoet2720fast: rastertoet2720fast.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f rastertoet2720fast

install: rastertoet2720fast
	install -m 0755 -o root -g root rastertoet2720fast /usr/lib/cups/filter/rastertoet2720fast
	install -m 0644 -o root -g root Epson-ET-2720-Fast180.ppd /usr/share/ppd/Epson-ET-2720-Fast180.ppd

.PHONY: all clean install
