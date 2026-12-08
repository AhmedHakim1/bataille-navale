/**
 * @file historique.h
 * @brief Historique des coups = pile (LIFO) en liste chaînée.
 *
 * Responsable : Membre B
 * Dépend de   : grille.h, tir.h
 *
 * Structure avancée n°3. Le sommet est le dernier coup joué : c'est exactement
 * celui qu'il faut défaire en premier pour l'annulation (empiler/dépiler en O(1)).
 * Elle sert aussi au journal des derniers coups et à la sauvegarde.
 */
#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#include "grille.h"
#include "tir.h"

/** Un coup joué : tout ce qu'il faut pour l'afficher, le sauvegarder ou l'annuler. */
typedef struct {
    int joueur;             /* index du tireur (0 ou 1)                  */
    Coordonnee cible;
    ResultatTir resultat;   /* TIR_MANQUE, TIR_TOUCHE ou TIR_COULE        */
    int id_navire;          /* navire touché, AUCUN_NAVIRE si manqué      */
} Coup;

typedef struct NoeudCoup {
    Coup coup;
    struct NoeudCoup *dessous;   /* coup joué juste avant */
} NoeudCoup;

typedef struct {
    NoeudCoup *sommet;
    int taille;
} Historique;

Historique *historique_creer(void);
void historique_detruire(Historique *h);

/** Empile un coup ; 0 si mémoire insuffisante. */
int historique_empiler(Historique *h, const Coup *coup);

/** Dépile le dernier coup dans *coup ; 0 si l'historique est vide. */
int historique_depiler(Historique *h, Coup *coup);

/** Consulte le sommet sans le retirer ; 0 si vide. */
int historique_sommet(const Historique *h, Coup *coup);

int historique_est_vide(const Historique *h);
int historique_taille(const Historique *h);

/** Copie au plus @p max coups, du plus récent au plus ancien ; renvoie le nombre copié. */
int historique_derniers(const Historique *h, Coup tab[], int max);

/**
 * Copie tout l'historique dans l'ordre chronologique (le plus ancien en tab[0]).
 * @p taille_tab doit valoir au moins historique_taille(h) ; renvoie le nombre copié.
 */
int historique_vers_tableau(const Historique *h, Coup tab[], int taille_tab);

#endif /* HISTORIQUE_H */
