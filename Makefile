# Makefile EcoBots — macOS / Linux (sous Windows, CLion utilise CMakeLists.txt)
#   make            compile la version console      ->  ./ecobots
#   make graphique  compile la version raylib       ->  ./ecobots_graphique
#   make tests      compile et lance les tests du moteur
#   make clean      supprime les fichiers compilés
#
# Version graphique sur Mac : installer raylib une fois avec  brew install raylib

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -g

MOTEUR            = simulation.c dechets.c pilote_auto.c carte.c
SOURCES_CONSOLE   = main.c $(MOTEUR) affichage.c affichage_console.c saisie.c
SOURCES_GRAPHIQUE = main_raylib.c $(MOTEUR) affichage_raylib.c vue_monde.c vue_classique.c raylib_outils.c son.c

# Options pour raylib : Homebrew sur Mac, paquets du système sous Linux.
# On peut les remplacer :  make graphique RAYLIB="-I... -L... -lraylib ..."
ifeq ($(shell uname),Darwin)
    BREW   := $(shell brew --prefix 2>/dev/null)
    RAYLIB ?= -I$(BREW)/include -L$(BREW)/lib -lraylib \
              -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
    RAYLIB ?= -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

ecobots: $(SOURCES_CONSOLE) simulation.h affichage.h affichage_console.h saisie.h
	$(CC) $(CFLAGS) -o ecobots $(SOURCES_CONSOLE)

graphique: $(SOURCES_GRAPHIQUE) simulation.h affichage_raylib.h raylib_outils.h polices.h son.h
ifeq ($(shell uname),Darwin)
	@test -n "$(BREW)" || { echo ""; echo "Homebrew n'est pas installe : voir la section 'Version graphique' du README."; echo ""; exit 1; }
	@test -f "$(BREW)/include/raylib.h" || { echo ""; echo "raylib n'est pas installe. Tapez :  brew install raylib"; echo ""; exit 1; }
endif
	$(CC) $(CFLAGS) -o ecobots_graphique $(SOURCES_GRAPHIQUE) $(RAYLIB)

tests: tests.c $(MOTEUR) simulation.h
	$(CC) $(CFLAGS) -O2 -o lancer_tests tests.c $(MOTEUR)   # -O2 : les tests jouent beaucoup de parties
	./lancer_tests

clean:
	rm -f ecobots ecobots_graphique lancer_tests

.PHONY: graphique tests clean
