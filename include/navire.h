/**
 * @file navire.h
 * @brief Un navire : maillon de la liste chaînée qui forme la flotte.
 *
 * Responsable : Membre A
 * Dépend de   : grille.h, utils.h
 */
#ifndef NAVIRE_H
#define NAVIRE_H

#include "grille.h"

#define TAILLE_NOM_NAVIRE 20   /* 19 caractères + '\0' */

typedef enum {
    HORIZONTAL,   /* le navire s'étend vers la droite (B3, B4, B5...) */
    VERTICAL      /* le navire s'étend vers le bas   (B3, C3, D3...)  */
} Orientation;

typedef struct Navire {
    int id;                          /* identifiant unique dans la flotte (0, 1, 2...) */
    char nom[TAILLE_NOM_NAVIRE];
    int taille;                      /* nombre de cases                                 */
    int touches;                     /* nombre de cases touchées (suivi de l'état)      */
    int est_place;                   /* 1 si le navire est posé sur la grille           */
    Coordonnee origine;              /* case de départ (la plus en haut / à gauche)     */
    Orientation orientation;
    struct Navire *suivant;          /* navire suivant dans la liste chaînée            */
} Navire;

/** Alloue un navire non placé ; NULL si paramètre invalide ou mémoire insuffisante. */
Navire *navire_creer(int id, const char *nom, int taille);
void navire_detruire(Navire *n);

int navire_est_coule(const Navire *n);

/** i-ème case (0 <= i < taille) d'un navire posé en @p origine avec l'orientation @p o. */
Coordonnee navire_position_case(Coordonnee origine, Orientation o, int i);

/** 'H'/'h' -> HORIZONTAL, 'V'/'v' -> VERTICAL ; 0 si caractère inconnu. */
int orientation_depuis_caractere(char c, Orientation *o);
char orientation_vers_caractere(Orientation o);

/** Nom de navire : 1 à TAILLE_NOM_NAVIRE-1 caractères parmi lettres, chiffres, '-' et '_'. */
int nom_navire_est_valide(const char *nom);

#endif /* NAVIRE_H */
