/**
 * @file historique.c
 * @brief Pile chaînée des coups joués (sommet = dernier coup).
 *
 * Responsable : Membre B
 */
#include "historique.h"

#include <stdlib.h>

Historique *historique_creer(void)
{
    Historique *h = malloc(sizeof *h);

    if (h == NULL) {
        return NULL;
    }
    h->sommet = NULL;
    h->taille = 0;
    return h;
}

void historique_detruire(Historique *h)
{
    if (h == NULL) {
        return;
    }
    while (historique_depiler(h, NULL)) {
        /* chaque dépilement libère un maillon */
    }
    free(h);
}

int historique_empiler(Historique *h, const Coup *coup)
{
    NoeudCoup *nouveau;

    if (h == NULL || coup == NULL) {
        return 0;
    }
    nouveau = malloc(sizeof *nouveau);
    if (nouveau == NULL) {
        return 0;
    }
    nouveau->coup = *coup;
    nouveau->dessous = h->sommet;    /* le nouveau maillon se pose sur l'ancien sommet */
    h->sommet = nouveau;
    h->taille++;
    return 1;
}

int historique_depiler(Historique *h, Coup *coup)
{
    NoeudCoup *ancien;

    if (h == NULL || h->sommet == NULL) {
        return 0;
    }
    ancien = h->sommet;
    if (coup != NULL) {
        *coup = ancien->coup;
    }
    h->sommet = ancien->dessous;
    free(ancien);
    h->taille--;
    return 1;
}

int historique_sommet(const Historique *h, Coup *coup)
{
    if (h == NULL || h->sommet == NULL) {
        return 0;
    }
    if (coup != NULL) {
        *coup = h->sommet->coup;
    }
    return 1;
}

int historique_est_vide(const Historique *h)
{
    return h == NULL || h->sommet == NULL;
}

int historique_taille(const Historique *h)
{
    return h == NULL ? 0 : h->taille;
}

int historique_derniers(const Historique *h, Coup tab[], int max)
{
    const NoeudCoup *n;
    int nombre = 0;

    if (h == NULL || tab == NULL) {
        return 0;
    }
    for (n = h->sommet; n != NULL && nombre < max; n = n->dessous) {
        tab[nombre++] = n->coup;
    }
    return nombre;
}

int historique_vers_tableau(const Historique *h, Coup tab[], int taille_tab)
{
    const NoeudCoup *n;
    int i;

    if (h == NULL || tab == NULL || taille_tab < h->taille) {
        return 0;
    }
    /* Le sommet est le coup le plus récent : on remplit le tableau en partant de la fin. */
    i = h->taille;
    for (n = h->sommet; n != NULL; n = n->dessous) {
        tab[--i] = n->coup;
    }
    return h->taille;
}
