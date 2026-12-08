/**
 * @file grille.h
 * @brief Grille 10x10 et coordonnées (module obligatoire 1 : grilles).
 *
 * Responsable : Membre A
 * Dépend de   : rien
 *
 * Une seule grille par joueur : elle contient sa flotte ET les tirs reçus.
 * La « grille de tirs » d'un joueur est la grille de son adversaire affichée
 * en vue masquée (voir tir_vue_case) : une seule source de vérité, donc
 * aucune incohérence possible entre deux grilles.
 */
#ifndef GRILLE_H
#define GRILLE_H

#include <stddef.h>

#define TAILLE_GRILLE      10    /* lignes A..J, colonnes 1..10        */
#define AUCUN_NAVIRE       (-1)  /* valeur de id_navire pour l'eau      */
#define TAILLE_TEXTE_COORD 4     /* "J10" + '\0'                        */

/** État physique d'une case. « Coulé » n'est pas stocké : il se déduit du navire. */
typedef enum {
    CASE_EAU,      /* eau, jamais visée                */
    CASE_NAVIRE,   /* morceau de navire intact         */
    CASE_MANQUE,   /* eau ayant reçu un tir            */
    CASE_TOUCHE    /* morceau de navire touché         */
} EtatCase;

typedef struct {
    EtatCase etat;
    int id_navire;   /* identifiant du navire présent, AUCUN_NAVIRE sinon */
} Case;

typedef struct {
    Case cases[TAILLE_GRILLE][TAILLE_GRILLE];   /* [ligne][colonne] */
} Grille;

typedef struct {
    int ligne;     /* 0..9  <->  'A'..'J' */
    int colonne;   /* 0..9  <->  1..10    */
} Coordonnee;

/** Remplit la grille d'eau. */
void grille_initialiser(Grille *g);

/** Accès à une case ; NULL si la coordonnée est hors grille. */
Case *grille_case(Grille *g, Coordonnee c);
const Case *grille_case_const(const Grille *g, Coordonnee c);

/** 1 si la case a déjà reçu un tir (manqué ou touché). */
int grille_a_recu_tir(const Grille *g, Coordonnee c);

Coordonnee coord_creer(int ligne, int colonne);
int coord_est_valide(Coordonnee c);

/** "B3", "b3", " J10 " -> coordonnée ; renvoie 1 si le texte est une case de la grille. */
int coord_depuis_texte(const char *texte, Coordonnee *c);

/** Coordonnée -> "B3" (taille >= TAILLE_TEXTE_COORD). */
void coord_vers_texte(Coordonnee c, char *texte, size_t taille);

/** Conversions coordonnée <-> entier 0..99 (pour ranger des cases dans une file d'entiers). */
int coord_vers_indice(Coordonnee c);
Coordonnee coord_depuis_indice(int indice);

#endif /* GRILLE_H */
