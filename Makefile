CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -pedantic
LDFLAGS ?= 
LDLIBS ?= -lX11 -lm
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

TARGET = rueda_color
SRC = rueda_color.c
VERSION ?= $(shell git describe --tags --abbrev=0 2>/dev/null | sed 's/^v//' || echo "1.0.0")
ARCH ?= $(shell dpkg --print-architecture 2>/dev/null || uname -m)

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(LDFLAGS) $(SRC) -o $(TARGET) $(LDLIBS)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)
	install -Dm644 packaging/rueda_color.desktop $(DESTDIR)$(PREFIX)/share/applications/rueda_color.desktop

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	rm -f $(DESTDIR)$(PREFIX)/share/applications/rueda_color.desktop

deb: $(TARGET)
	rm -rf pkg
	mkdir -p pkg/DEBIAN pkg/usr/bin pkg/usr/share/applications
	install -m755 $(TARGET) pkg/usr/bin/$(TARGET)
	install -m644 packaging/rueda_color.desktop pkg/usr/share/applications/rueda_color.desktop
	sed -e 's/@VERSION@/$(VERSION)/g' -e 's/@ARCH@/$(ARCH)/g' packaging/deb-control > pkg/DEBIAN/control
	dpkg-deb --build --root-owner-group pkg $(TARGET)_$(VERSION)_$(ARCH).deb
	rm -rf pkg

clean:
	rm -rf $(TARGET) *.o *.deb *.sha256 pkg

.PHONY: all install uninstall deb clean

