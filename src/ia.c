/**
 * @file ia.c
 * @brief Ordinateur adversaire : niveaux facile, moyen (chasse/cible) et difficile
 *        (carte de probabilités). Uniquement fondé sur la vue publique de la grille.
 *
 * Responsable : Membre B
 */
#include "ia.h"

#include <stdlib.h>

#include "navire.h"
#include "utils.h"

#define NB_CASES     (TAILLE_GRILLE * TAILLE_GRILLE)
#define BONUS_TOUCHE 50   /* poids d'une position passant par une case touchée */

/* Recopie la vue publique de toute la grille (évite de la recalculer case par case). */
static void calculer_vue(const Grille *g, const Flotte *f, EtatVue vue[TAILLE_GRILLE][TAILLE_GRILLE])
{
    int l;
    int c;

    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (c = 0; c < TAILLE_GRILLE; c++) {
            vue[l][c] = tir_vue_case(g, f, coord_creer(l, c));
        }
    }
}

/* Niveau facile (et secours) : une case inconnue au hasard. */
static int choisir_au_hasard(const Grille *g, const Flotte *f, Coordonnee *choix)
{
    int candidats[NB_CASES];
    int nombre = 0;
    int l;
    int c;

    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (c = 0; c < TAILLE_GRILLE; c++) {
            if (tir_vue_case(g, f, coord_creer(l, c)) == VUE_INCONNUE) {
                candidats[nombre++] = coord_vers_indice(coord_creer(l, c));
            }
        }
    }
    if (nombre == 0) {
        return 0;
    }
    *choix = coord_depuis_indice(candidats[alea_entier(0, nombre - 1)]);
    return 1;
}

/* Enfile les voisins inconnus d'une case touchée (sans doublon dans la file). */
static void ajouter_voisins(IA *ia, const Grille *g, const Flotte *f, Coordonnee c)
{
    static const int DL[4] = { -1, 1, 0, 0 };
    static const int DC[4] = { 0, 0, -1, 1 };
    Coordonnee voisin;
    int indice;
    int k;

    for (k = 0; k < 4; k++) {
        voisin = coord_creer(c.ligne + DL[k], c.colonne + DC[k]);
        if (!coord_est_valide(voisin) || tir_vue_case(g, f, voisin) != VUE_INCONNUE) {
            continue;
        }
        indice = coord_vers_indice(voisin);
        if (!file_contient(ia->cibles, indice)) {
            /* Si la mémoire manque, l'IA reviendra simplement au tir au hasard. */
            file_enfiler(ia->cibles, indice);
        }
    }
}

/* Niveau moyen : vider la file des cibles, sinon tirer au hasard. */
static int choisir_moyen(IA *ia, const Grille *g, const Flotte *f, Coordonnee *choix)
{
    int indice;
    Coordonnee c;

    while (file_defiler(ia->cibles, &indice)) {
        c = coord_depuis_indice(indice);
        if (tir_vue_case(g, f, c) == VUE_INCONNUE) {   /* la case a pu être visée depuis */
            *choix = c;
            return 1;
        }
    }
    return choisir_au_hasard(g, f, choix);
}

/*
 * Niveau difficile : pour chaque navire restant, on essaie toutes les positions
 * (origine x orientation). Une position est possible si elle ne passe ni par un
 * tir manqué ni par un navire déjà coulé. Chaque case inconnue reçoit le nombre de
 * positions possibles qui la couvrent ; les positions passant par des cases
 * touchées pèsent bien plus (on finit le navire entamé). On tire sur le maximum.
 */
static int choisir_difficile(const Grille *g, const Flotte *f, Coordonnee *choix)
{
    EtatVue vue[TAILLE_GRILLE][TAILLE_GRILLE];
    int poids[TAILLE_GRILLE][TAILLE_GRILLE] = { { 0 } };
    int tailles[NB_MAX_NAVIRES];
    int meilleurs[NB_CASES];
    int nb_tailles;
    int nb_meilleurs = 0;
    int poids_max = 0;
    int t, o, l, c, k;
    int possible, nb_touches, bonus;
    Orientation orientation;
    Coordonnee origine;
    Coordonnee x;

    calculer_vue(g, f, vue);
    nb_tailles = flotte_tailles_restantes(f, tailles, NB_MAX_NAVIRES);

    for (t = 0; t < nb_tailles; t++) {
        for (o = 0; o < 2; o++) {
            orientation = (o == 0) ? HORIZONTAL : VERTICAL;
            for (l = 0; l < TAILLE_GRILLE; l++) {
                for (c = 0; c < TAILLE_GRILLE; c++) {
                    origine = coord_creer(l, c);
                    possible = 1;
                    nb_touches = 0;
                    for (k = 0; k < tailles[t] && possible; k++) {
                        x = navire_position_case(origine, orientation, k);
                        if (!coord_est_valide(x) || vue[x.ligne][x.colonne] == VUE_MANQUE
                            || vue[x.ligne][x.colonne] == VUE_COULE) {
                            possible = 0;
                        } else if (vue[x.ligne][x.colonne] == VUE_TOUCHE) {
                            nb_touches++;
                        }
                    }
                    if (!possible) {
                        continue;
                    }
                    bonus = 1 + BONUS_TOUCHE * nb_touches;
                    for (k = 0; k < tailles[t]; k++) {
                        x = navire_position_case(origine, orientation, k);
                        if (vue[x.ligne][x.colonne] == VUE_INCONNUE) {
                            poids[x.ligne][x.colonne] += bonus;
                        }
                    }
                }
            }
        }
    }

    /* Cases de poids maximal ; les ex æquo sont départagés au hasard. */
    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (c = 0; c < TAILLE_GRILLE; c++) {
            if (vue[l][c] != VUE_INCONNUE || poids[l][c] == 0) {
                continue;
            }
            if (poids[l][c] > poids_max) {
                poids_max = poids[l][c];
                nb_meilleurs = 0;
            }
            if (poids[l][c] == poids_max) {
                meilleurs[nb_meilleurs++] = coord_vers_indice(coord_creer(l, c));
            }
        }
    }
    if (nb_meilleurs == 0) {
        return choisir_au_hasard(g, f, choix);
    }
    *choix = coord_depuis_indice(meilleurs[alea_entier(0, nb_meilleurs - 1)]);
    return 1;
}

/* ======================================================================
 *  Interface publique
 * ====================================================================== */

IA *ia_creer(NiveauIA niveau)
{
    IA *ia;

    if (!niveau_ia_est_valide((int)niveau)) {
        return NULL;
    }
    ia = malloc(sizeof *ia);
    if (ia == NULL) {
        return NULL;
    }
    ia->niveau = niveau;
    ia->cibles = file_creer();
    if (ia->cibles == NULL) {
        free(ia);
        return NULL;
    }
    return ia;
}

void ia_detruire(IA *ia)
{
    if (ia == NULL) {
        return;
    }
    file_detruire(ia->cibles);
    free(ia);
}

int ia_choisir_tir(IA *ia, const Grille *g_adverse, const Flotte *f_adverse, Coordonnee *choix)
{
    if (ia == NULL || g_adverse == NULL || f_adverse == NULL || choix == NULL) {
        return 0;
    }
    switch (ia->niveau) {
    case IA_MOYEN:
        return choisir_moyen(ia, g_adverse, f_adverse, choix);
    case IA_DIFFICILE:
        return choisir_difficile(g_adverse, f_adverse, choix);
    case IA_FACILE:
    case IA_AUCUNE:
        break;
    }
    return choisir_au_hasard(g_adverse, f_adverse, choix);
}

void ia_apprendre(IA *ia, const Grille *g_adverse, const Flotte *f_adverse,
                  Coordonnee tir, ResultatTir resultat)
{
    if (ia == NULL || ia->niveau != IA_MOYEN) {
        return;                      /* seuls les niveaux à mémoire en ont besoin */
    }
    if (resultat == TIR_TOUCHE) {
        ajouter_voisins(ia, g_adverse, f_adverse, tir);
    } else if (resultat == TIR_COULE) {
        /* Navire coulé : ses voisins ne servent plus, mais un autre navire touché
           peut rester entamé. On reconstruit la file à partir de la grille. */
        ia_reconstruire(ia, g_adverse, f_adverse);
    }
}

void ia_reconstruire(IA *ia, const Grille *g_adverse, const Flotte *f_adverse)
{
    int l;
    int c;

    if (ia == NULL) {
        return;
    }
    file_vider(ia->cibles);
    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (c = 0; c < TAILLE_GRILLE; c++) {
            if (tir_vue_case(g_adverse, f_adverse, coord_creer(l, c)) == VUE_TOUCHE) {
                ajouter_voisins(ia, g_adverse, f_adverse, coord_creer(l, c));
            }
        }
    }
}

int niveau_ia_est_valide(int niveau)
{
    return niveau == IA_FACILE || niveau == IA_MOYEN || niveau == IA_DIFFICILE;
}

const char *ia_nom_niveau(NiveauIA niveau)
{
    switch (niveau) {
    case IA_FACILE:
        return "facile";
    case IA_MOYEN:
        return "moyen";
    case IA_DIFFICILE:
        return "difficile";
    case IA_AUCUNE:
        break;
    }
    return "aucun";
}
