/**
 * @file placement.c
 * @brief Validation des positions, pose des navires, placement aléatoire et manuel.
 *
 * Responsable : Membre A
 */
#include "placement.h"

#include <stdio.h>
#include <string.h>

#include "affichage.h"
#include "utils.h"

#define MAX_ESSAIS_NAVIRE 1000   /* positions tirées au hasard pour un navire      */
#define MAX_ESSAIS_FLOTTE 100    /* nouveaux départs si la flotte est dans l'impasse */

/* ======================================================================
 *  Règles de placement (aucun affichage)
 * ====================================================================== */

CodePlacement placement_verifier(const Grille *g, int taille, Coordonnee origine,
                                 Orientation o, int *id_obstacle)
{
    int i;
    const Case *k;

    if (id_obstacle != NULL) {
        *id_obstacle = AUCUN_NAVIRE;
    }
    if (g == NULL || taille < 1 || taille > TAILLE_GRILLE) {
        return PLACEMENT_INVALIDE;
    }
    /* 1) Limites : le navire est rectiligne, il suffit de tester ses deux extrémités. */
    if (!coord_est_valide(origine) || !coord_est_valide(navire_position_case(origine, o, taille - 1))) {
        return PLACEMENT_HORS_GRILLE;
    }
    /* 2) Chevauchement : chaque case doit être de l'eau libre. */
    for (i = 0; i < taille; i++) {
        k = grille_case_const(g, navire_position_case(origine, o, i));
        if (k->id_navire != AUCUN_NAVIRE) {
            if (id_obstacle != NULL) {
                *id_obstacle = k->id_navire;
            }
            return PLACEMENT_CHEVAUCHEMENT;
        }
        if (k->etat != CASE_EAU) {
            return PLACEMENT_INVALIDE;     /* case déjà visée : jamais avant la partie */
        }
    }
    return PLACEMENT_OK;
}

CodePlacement placement_poser(Grille *g, Navire *n, Coordonnee origine,
                              Orientation o, int *id_obstacle)
{
    CodePlacement code;
    Case *k;
    int i;

    if (id_obstacle != NULL) {
        *id_obstacle = AUCUN_NAVIRE;
    }
    if (g == NULL || n == NULL) {
        return PLACEMENT_INVALIDE;
    }
    if (n->est_place) {
        return PLACEMENT_DEJA_PLACE;
    }
    code = placement_verifier(g, n->taille, origine, o, id_obstacle);
    if (code != PLACEMENT_OK) {
        return code;
    }
    for (i = 0; i < n->taille; i++) {
        k = grille_case(g, navire_position_case(origine, o, i));
        k->etat = CASE_NAVIRE;
        k->id_navire = n->id;
    }
    n->origine = origine;
    n->orientation = o;
    n->est_place = 1;
    return PLACEMENT_OK;
}

void placement_retirer(Grille *g, Navire *n)
{
    Case *k;
    int i;

    if (g == NULL || n == NULL || !n->est_place) {
        return;
    }
    for (i = 0; i < n->taille; i++) {
        k = grille_case(g, navire_position_case(n->origine, n->orientation, i));
        if (k != NULL && k->id_navire == n->id) {
            k->etat = CASE_EAU;
            k->id_navire = AUCUN_NAVIRE;
        }
    }
    n->est_place = 0;
}

void placement_retirer_tout(Grille *g, Flotte *f)
{
    Navire *n;

    grille_initialiser(g);
    if (f == NULL) {
        return;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        n->est_place = 0;
        n->touches = 0;
    }
}

int placement_aleatoire(Grille *g, Flotte *f)
{
    int deja_place[NB_MAX_NAVIRES] = { 0 };
    int essai_flotte;
    int essai;
    int reussi;
    int ligne_max;
    int colonne_max;
    Navire *n;
    Orientation o;
    Coordonnee origine;

    if (g == NULL || f == NULL) {
        return 0;
    }
    /* Les navires déjà posés (à la main) ne bougeront pas. */
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (n->id >= 0 && n->id < NB_MAX_NAVIRES) {
            deja_place[n->id] = n->est_place;
        }
    }

    for (essai_flotte = 0; essai_flotte < MAX_ESSAIS_FLOTTE; essai_flotte++) {
        reussi = 1;
        for (n = f->tete; n != NULL && reussi; n = n->suivant) {
            if (n->est_place) {
                continue;
            }
            reussi = 0;
            for (essai = 0; essai < MAX_ESSAIS_NAVIRE && !reussi; essai++) {
                o = (alea_entier(0, 1) == 0) ? HORIZONTAL : VERTICAL;
                /* On ne tire que des origines où le navire tient dans la grille. */
                ligne_max = (o == VERTICAL) ? TAILLE_GRILLE - n->taille : TAILLE_GRILLE - 1;
                colonne_max = (o == HORIZONTAL) ? TAILLE_GRILLE - n->taille : TAILLE_GRILLE - 1;
                origine = coord_creer(alea_entier(0, ligne_max), alea_entier(0, colonne_max));
                reussi = (placement_poser(g, n, origine, o, NULL) == PLACEMENT_OK);
            }
        }
        if (reussi) {
            return 1;
        }
        /* Impasse : on retire les navires posés pendant cet essai et on recommence. */
        for (n = f->tete; n != NULL; n = n->suivant) {
            if (n->est_place && n->id >= 0 && n->id < NB_MAX_NAVIRES && !deja_place[n->id]) {
                placement_retirer(g, n);
            }
        }
    }
    return 0;
}

int placement_analyser(const char *texte, Coordonnee *origine, Orientation *o)
{
    char copie[TAILLE_SAISIE];
    size_t longueur;
    Orientation lue;
    Coordonnee c;

    if (texte == NULL || origine == NULL || o == NULL) {
        return 0;
    }
    if (!copier_chaine(copie, sizeof copie, texte)) {
        return 0;
    }
    supprimer_espaces(copie);
    longueur = strlen(copie);
    if (longueur < 3) {
        return 0;                                  /* au minimum "A1H" */
    }
    /* Le dernier caractère est l'orientation, le reste est la case. */
    if (!orientation_depuis_caractere(copie[longueur - 1], &lue)) {
        return 0;
    }
    copie[longueur - 1] = '\0';
    if (!coord_depuis_texte(copie, &c)) {
        return 0;
    }
    *origine = c;
    *o = lue;
    return 1;
}

/* ======================================================================
 *  Placement manuel (contrôleur : saisie + appel des règles + affichage)
 * ====================================================================== */

int placement_manuel(Grille *g, Flotte *f, const char *nom_joueur)
{
    char saisie[TAILLE_SAISIE];
    char invite[TAILLE_SAISIE];
    Navire *n;
    const Navire *obstacle;
    Coordonnee origine;
    Orientation o;
    CodePlacement code;
    int id_obstacle;

    if (g == NULL || f == NULL) {
        return 0;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (n->est_place) {
            continue;
        }
        affichage_grille_placement(g, f, nom_joueur);
        snprintf(invite, sizeof invite, "Position du %s (%d cases), ex. B3 H, ou auto : ",
                 n->nom, n->taille);
        for (;;) {
            if (!saisir_texte(invite, saisie, sizeof saisie)) {
                return 0;                                   /* EOF */
            }
            if (saisie[0] == '\0') {
                continue;
            }
            if (comparer_sans_casse(saisie, "auto") == 0) {
                if (placement_aleatoire(g, f)) {
                    return 1;                               /* le reste est placé */
                }
                affichage_erreur("Placement automatique impossible : placez ce navire vous-même.");
                continue;
            }
            if (!placement_analyser(saisie, &origine, &o)) {
                affichage_erreur("Format attendu : une case (A-J et 1-10) puis H ou V, par exemple B3 H.");
                continue;
            }
            code = placement_poser(g, n, origine, o, &id_obstacle);
            if (code == PLACEMENT_OK) {
                break;
            }
            obstacle = flotte_chercher(f, id_obstacle);
            affichage_erreur_placement(code, obstacle != NULL ? obstacle->nom : NULL);
        }
    }
    return 1;
}
