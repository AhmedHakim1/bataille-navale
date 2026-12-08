/**
 * @file main.c
 * @brief Point d'entrée : options de la ligne de commande, initialisation, menu.
 *
 * Responsable : Membre C
 *
 * Usage : bataille_navale [-d dossier] [-g graine]
 *   -d : dossier des données (scores, sauvegardes, flotte.cfg), « donnees » par défaut ;
 *   -g : graine du hasard, pour rejouer exactement la même partie (tests).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "menu.h"
#include "utils.h"

static void afficher_usage(void)
{
    printf("Usage : bataille_navale [-d dossier] [-g graine]\n");
    printf("  -d dossier : dossier des données (par défaut : %s)\n", DOSSIER_DONNEES_DEFAUT);
    printf("  -g graine  : graine du hasard (entier >= 0) pour rejouer une partie à l'identique\n");
}

int main(int argc, char *argv[])
{
    Contexte ctx;
    const char *dossier = DOSSIER_DONNEES_DEFAUT;
    unsigned int graine = (unsigned int)time(NULL);
    int valeur;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            dossier = argv[++i];
        } else if (strcmp(argv[i], "-g") == 0 && i + 1 < argc) {
            if (!convertir_entier(argv[++i], &valeur) || valeur < 0) {
                afficher_usage();
                return EXIT_FAILURE;
            }
            graine = (unsigned int)valeur;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--aide") == 0) {
            afficher_usage();
            return EXIT_SUCCESS;
        } else {
            afficher_usage();
            return EXIT_FAILURE;
        }
    }

    alea_initialiser(graine);
    if (!contexte_initialiser(&ctx, dossier)) {
        contexte_liberer(&ctx);
        return EXIT_FAILURE;
    }
    menu_principal(&ctx);
    contexte_liberer(&ctx);                  /* toute la mémoire est rendue avant de quitter */
    return EXIT_SUCCESS;
}
