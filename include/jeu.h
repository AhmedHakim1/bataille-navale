/**
 * @file jeu.h
 * @brief Boucle des tours de jeu (contrôleur) : saisie des tirs, commandes, IA.
 *
 * Responsable : Membre B
 * Dépend de   : partie.h, affichage.h, sauvegarde.h, utils.h
 *
 * Pendant son tour, un joueur humain peut taper une case (ex. B7) ou une commande :
 *   S = sauvegarder, Z = annuler (contre l'ordinateur), L = journal des coups,
 *   Q = quitter, ? = aide.
 */
#ifndef JEU_H
#define JEU_H

#include "partie.h"

typedef enum {
    ISSUE_TERMINEE,      /* un joueur a coulé toute la flotte adverse          */
    ISSUE_INTERROMPUE,   /* le joueur est revenu au menu                       */
    ISSUE_FIN_ENTREE,    /* l'entrée standard est fermée (EOF)                 */
    ISSUE_ERREUR         /* erreur grave (mémoire) : la partie est abandonnée  */
} IssuePartie;

/** Joue la partie jusqu'à sa fin ou son interruption. Les sauvegardes vont dans @p dossier. */
IssuePartie jeu_lancer(Partie *p, const char *dossier);

#endif /* JEU_H */
