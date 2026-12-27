CFLAGS ?= -O2 -g
CFLAGS += -Wall -Wextra

all: out/ev3dev-permissions

out/%: src/%.c
	mkdir -p out
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $<

install: all
	install -D -m 755 out/ev3dev-permissions $(DESTDIR)/usr/lib/udev/ev3dev-permissions

clean:
	rm -rf out

.PHONY: all install clean
