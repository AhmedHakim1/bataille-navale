/**
 * @file placement.h
 * @brief Placement et validation des positions (module obligatoire 2).
 *
 * Responsable : Membre A
 * Dépend de   : grille.h, flotte.h, utils.h ; affichage.h (placement_manuel seulement)
 *
 * Les fonctions de règles (verifier, poser, aleatoire, analyser) n'affichent rien.
 * Seul placement_manuel dialogue avec l'utilisateur (rôle de contrôleur).
 */
#ifndef PLACEMENT_H
#define PLACEMENT_H

#include "grille.h"
#include "flotte.h"

typedef enum {
    PLACEMENT_OK,
    PLACEMENT_HORS_GRILLE,      /* le navire dépasse de la grille        */
    PLACEMENT_CHEVAUCHEMENT,    /* une case est déjà occupée             */
    PLACEMENT_DEJA_PLACE,       /* ce navire est déjà posé               */
    PLACEMENT_INVALIDE          /* paramètres incorrects                 */
} CodePlacement;

/**
 * Vérifie qu'un navire de @p taille cases peut être posé en @p origine.
 * En cas de chevauchement, *id_obstacle reçoit l'identifiant du navire gênant.
 */
CodePlacement placement_verifier(const Grille *g, int taille, Coordonnee origine,
                                 Orientation o, int *id_obstacle);

/** Vérifie puis pose le navire @p n sur la grille. */
CodePlacement placement_poser(Grille *g, Navire *n, Coordonnee origine,
                              Orientation o, int *id_obstacle);

/** Retire un navire posé (ses cases redeviennent de l'eau). */
void placement_retirer(Grille *g, Navire *n);

/** Vide la grille et marque tous les navires comme non placés et intacts. */
void placement_retirer_tout(Grille *g, Flotte *f);

/** Place au hasard tous les navires non encore placés ; 1 si toute la flotte est posée. */
int placement_aleatoire(Grille *g, Flotte *f);

/** Analyse une saisie du type "B3 H", "b3h", "J1 v" ; 1 si correcte. */
int placement_analyser(const char *texte, Coordonnee *origine, Orientation *o);

/**
 * Placement interactif navire par navire (« auto » place le reste au hasard).
 * Renvoie 1 quand la flotte est posée, 0 si l'entrée standard est fermée.
 */
int placement_manuel(Grille *g, Flotte *f, const char *nom_joueur);

#endif /* PLACEMENT_H */
