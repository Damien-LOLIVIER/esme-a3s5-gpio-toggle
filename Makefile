# Makefile du programme esme-gpio-toggle

CFLAGS += $(shell pkg-config --cflags libgpiod )
LDLIBS += $(shell pkg-config --libs libgpiod )

PROG        = esme-gpio-toggle
INSTALL_DIR ?= ./.install

.PHONY: all install clean

# Cible par defaut : construit le programme
all: $(PROG)

# Regles implicites de GNU Make : .c -> .o -> executable
$(PROG): $(PROG).o

# Installation dans $(INSTALL_DIR)/usr/bin
install: $(PROG)
	install -d $(INSTALL_DIR)/usr/bin
	install -m 0755 $(PROG) $(INSTALL_DIR)/usr/bin/

# Suppression des objets et du programme generes
clean:
	$(RM) $(PROG) *.o
