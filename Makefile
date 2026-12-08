# Makefile - Bataille navale (C99)
# Responsable : Membre C
#
#   make              compile le jeu (cible all)
#   make run          compile puis lance le jeu (crée « donnees/ » s'il n'existe pas)
#   make test         tests unitaires + scénarios automatisés
#   make valgrind     scénarios sous valgrind (fuites et erreurs mémoire)
#   make clean        supprime les fichiers produits par la compilation
#   make reset-donnees  remet les données de test d'origine dans « donnees/ »
#   make obj/tir.o    compile un seul module (chacun peut compiler sa partie seul)

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -pedantic -g -Iinclude
LDFLAGS =

EXEC    = bataille_navale
TESTS   = tests/tests_unitaires
DONNEES = donnees

# Sources groupées par membre
SRC_A   = src/utils.c src/grille.c src/navire.c src/flotte.c src/placement.c
SRC_B   = src/tir.c src/file_entiers.c src/historique.c src/ia.c src/partie.c src/jeu.c
SRC_C   = src/sauvegarde.c src/scores.c src/affichage.c src/menu.c
SRC     = $(SRC_A) $(SRC_B) $(SRC_C)

OBJ      = $(SRC:src/%.c=obj/%.o)
OBJ_MAIN = obj/main.o

# Données de test copiées dans « donnees/ » au premier lancement
DONNEES_TEST = donnees_test/scores.txt donnees_test/sauvegarde_1.txt \
               donnees_test/sauvegarde_2.txt donnees_test/flotte.cfg

.PHONY: all run test valgrind clean reset-donnees

all: $(EXEC)

$(EXEC): $(OBJ) $(OBJ_MAIN)
	$(CC) $(OBJ) $(OBJ_MAIN) -o $@ $(LDFLAGS)

# -MMD -MP : recompile automatiquement un .c quand un .h qu'il inclut change
obj/%.o: src/%.c | obj
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

obj:
	mkdir -p obj

# « | $(DONNEES) » : le dossier n'est créé (et rempli) que s'il n'existe pas encore,
# pour ne jamais écraser les parties et les scores du joueur.
run: $(EXEC) | $(DONNEES)
	./$(EXEC) -d $(DONNEES)

$(DONNEES):
	mkdir -p $(DONNEES)
	cp $(DONNEES_TEST) $(DONNEES)/

reset-donnees:
	rm -rf $(DONNEES)
	mkdir -p $(DONNEES)
	cp $(DONNEES_TEST) $(DONNEES)/

$(TESTS): tests/tests_unitaires.c $(OBJ)
	$(CC) $(CFLAGS) tests/tests_unitaires.c $(OBJ) -o $@ $(LDFLAGS)

test: $(EXEC) $(TESTS)
	./$(TESTS)
	./tests/lancer_scenarios.sh

valgrind: $(EXEC) $(TESTS)
	valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
	         --error-exitcode=1 -q ./$(TESTS)
	VALGRIND=1 ./tests/lancer_scenarios.sh

clean:
	rm -rf obj $(EXEC) $(TESTS)

-include $(OBJ:.o=.d) $(OBJ_MAIN:.o=.d)
