/**
 * @file ia.h
 * @brief Ordinateur adversaire à trois niveaux (module complémentaire 1).
 *
 * Responsable : Membre B
 * Dépend de   : grille.h, flotte.h, tir.h, navire.h, file_entiers.h, utils.h
 *
 *  - facile    : tir au hasard parmi les cases jamais visées ;
 *  - moyen     : « chasse et cible » : au hasard, puis file des cases voisines d'un touché ;
 *  - difficile : carte de probabilités (on compte, pour chaque case, les positions
 *                possibles des navires restants ; les positions qui passent par un
 *                touché comptent beaucoup plus).
 * L'IA ne lit la grille adverse qu'au travers de tir_vue_case : elle ne triche pas.
 */
#ifndef IA_H
#define IA_H

#include "grille.h"
#include "flotte.h"
#include "tir.h"
#include "file_entiers.h"

typedef enum {
    IA_AUCUNE    = 0,   /* partie à deux joueurs humains */
    IA_FACILE    = 1,
    IA_MOYEN     = 2,
    IA_DIFFICILE = 3
} NiveauIA;

typedef struct {
    NiveauIA niveau;
    FileEntiers *cibles;   /* cases à viser en priorité (niveau moyen) */
} IA;

IA *ia_creer(NiveauIA niveau);
void ia_detruire(IA *ia);

/** Choisit une case jamais visée de la grille adverse ; 0 s'il n'en reste aucune. */
int ia_choisir_tir(IA *ia, const Grille *g_adverse, const Flotte *f_adverse, Coordonnee *choix);

/** Informe l'IA du résultat de son tir (met à jour la file de cibles). */
void ia_apprendre(IA *ia, const Grille *g_adverse, const Flotte *f_adverse,
                  Coordonnee tir, ResultatTir resultat);

/** Recalcule l'état interne depuis la grille (après un chargement ou une annulation). */
void ia_reconstruire(IA *ia, const Grille *g_adverse, const Flotte *f_adverse);

int niveau_ia_est_valide(int niveau);       /* 1 pour 1, 2 ou 3 */
const char *ia_nom_niveau(NiveauIA niveau); /* "facile", "moyen", "difficile" */

#endif /* IA_H */
