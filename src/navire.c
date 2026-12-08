/**
 * @file navire.c
 * @brief Création, état et géométrie d'un navire.
 *
 * Responsable : Membre A
 */
#include "navire.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

Navire *navire_creer(int id, const char *nom, int taille)
{
    Navire *n;

    if (!nom_navire_est_valide(nom) || taille < 1 || taille > TAILLE_GRILLE) {
        return NULL;
    }
    n = malloc(sizeof *n);
    if (n == NULL) {
        return NULL;
    }
    n->id = id;
    copier_chaine(n->nom, sizeof n->nom, nom);   /* tient forcément : nom validé */
    n->taille = taille;
    n->touches = 0;
    n->est_place = 0;
    n->origine = coord_creer(0, 0);
    n->orientation = HORIZONTAL;
    n->suivant = NULL;
    return n;
}

void navire_detruire(Navire *n)
{
    free(n);
}

int navire_est_coule(const Navire *n)
{
    return n != NULL && n->touches >= n->taille;
}

Coordonnee navire_position_case(Coordonnee origine, Orientation o, int i)
{
    if (o == HORIZONTAL) {
        return coord_creer(origine.ligne, origine.colonne + i);
    }
    return coord_creer(origine.ligne + i, origine.colonne);
}

int orientation_depuis_caractere(char c, Orientation *o)
{
    switch (toupper((unsigned char)c)) {
    case 'H':
        *o = HORIZONTAL;
        return 1;
    case 'V':
        *o = VERTICAL;
        return 1;
    default:
        return 0;
    }
}

char orientation_vers_caractere(Orientation o)
{
    return o == HORIZONTAL ? 'H' : 'V';
}

int nom_navire_est_valide(const char *nom)
{
    size_t i;
    size_t longueur;

    if (nom == NULL) {
        return 0;
    }
    longueur = strlen(nom);
    if (longueur == 0 || longueur > TAILLE_NOM_NAVIRE - 1) {
        return 0;
    }
    for (i = 0; i < longueur; i++) {
        unsigned char c = (unsigned char)nom[i];
        if (!isalnum(c) && c != '-' && c != '_') {
            return 0;
        }
    }
    return 1;
}
