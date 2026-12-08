/**
 * @file tir.h
 * @brief Tirs et résultats : manqué / touché / coulé (module obligatoire 3).
 *
 * Responsable : Membre B
 * Dépend de   : grille.h, flotte.h
 */
#ifndef TIR_H
#define TIR_H

#include "grille.h"
#include "flotte.h"

typedef enum {
    TIR_IMPOSSIBLE  = -3,   /* partie non prête/terminée ou mémoire insuffisante */
    TIR_HORS_GRILLE = -2,
    TIR_DEJA_JOUE   = -1,   /* doublon refusé : la case a déjà été visée          */
    TIR_MANQUE      = 0,
    TIR_TOUCHE      = 1,
    TIR_COULE       = 2
} ResultatTir;

/**
 * Ce que le tireur a le droit de savoir d'une case adverse (vue « publique »).
 * L'affichage de la grille de tirs ET l'IA n'utilisent que cette vue : l'IA ne triche pas.
 */
typedef enum {
    VUE_INCONNUE,   /* jamais visée                          */
    VUE_MANQUE,     /* tir dans l'eau                        */
    VUE_TOUCHE,     /* navire touché, pas encore coulé       */
    VUE_COULE       /* case d'un navire coulé                */
} EtatVue;

/**
 * Tire sur la case @p cible de la grille @p g (flotte @p f).
 * Si un navire est touché, *id_navire reçoit son identifiant (AUCUN_NAVIRE sinon).
 * Les résultats négatifs ne modifient rien.
 */
ResultatTir tir_effectuer(Grille *g, Flotte *f, Coordonnee cible, int *id_navire);

/** Annule un tir (utilisé par l'annulation) ; 1 si la case a été rétablie. */
int tir_annuler(Grille *g, Flotte *f, Coordonnee cible);

/** Vue publique d'une case de la grille adverse. */
EtatVue tir_vue_case(const Grille *g, const Flotte *f, Coordonnee c);

/** 1 pour TIR_TOUCHE et TIR_COULE. */
int tir_est_reussi(ResultatTir r);

#endif /* TIR_H */
