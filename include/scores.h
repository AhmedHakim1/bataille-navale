/**
 * @file scores.h
 * @brief Profils des joueurs et classement persistant en arbre binaire de recherche
 *        (module complémentaire 3).
 *
 * Responsable : Membre C
 * Dépend de   : partie.h, utils.h
 *
 * Structure avancée n°4 : ABR.
 *  - Arbre TRI_PAR_NOM   : un nœud par joueur, clé = nom (sans tenir compte de la casse).
 *                          Recherche/insertion en O(h), unicité des noms garantie.
 *  - Arbre TRI_PAR_SCORE : construit à la demande à partir du précédent (tri par ABR) ;
 *                          son parcours infixe donne directement le classement.
 * Le fichier est écrit en parcours PRÉFIXE : relu dans cet ordre, il redonne exactement
 * le même arbre (un parcours infixe, trié, produirait un arbre dégénéré en liste).
 */
#ifndef SCORES_H
#define SCORES_H

#include "partie.h"

#define PENALITE_ANNULATION 100       /* points retirés par annulation          */
#define SCORE_MAX           1000000   /* borne de validation des fichiers       */
#define PARTIES_MAX         1000000

typedef struct {
    char nom[TAILLE_NOM];
    int parties;
    int victoires;
    int meilleur_score;
    int total_tirs;
    int total_touches;
} ProfilJoueur;

typedef struct NoeudScore {
    ProfilJoueur profil;
    struct NoeudScore *gauche;
    struct NoeudScore *droite;
} NoeudScore;

typedef enum {
    TRI_PAR_NOM,     /* clé : nom (ordre alphabétique, insensible à la casse)          */
    TRI_PAR_SCORE    /* clé : meilleur score décroissant, puis victoires, puis nom    */
} CritereTri;

typedef struct {
    NoeudScore *racine;
    CritereTri critere;
    int taille;
} ArbreScores;

typedef enum {
    SCORES_OK,
    SCORES_FICHIER_ABSENT,   /* premier lancement : pas une erreur          */
    SCORES_DOUBLON,
    SCORES_ERREUR_VERSION,
    SCORES_ERREUR_FORMAT,
    SCORES_ERREUR_ECRITURE,
    SCORES_ERREUR_MEMOIRE
} CodeScores;

ArbreScores *scores_creer(CritereTri critere);
void scores_detruire(ArbreScores *a);

/** Insère une copie du profil ; SCORES_DOUBLON si la clé existe déjà. */
CodeScores scores_inserer(ArbreScores *a, const ProfilJoueur *profil);

/** Recherche par nom (arbre TRI_PAR_NOM uniquement) ; NULL si absent. */
ProfilJoueur *scores_chercher(const ArbreScores *a, const char *nom);

/** Ajoute le résultat d'une partie au profil du joueur (créé s'il n'existe pas). */
CodeScores scores_enregistrer_resultat(ArbreScores *a, const char *nom, int victoire,
                                       int score, int tirs, int touches);

/** Construit l'arbre de classement (TRI_PAR_SCORE) ; NULL si mémoire insuffisante. */
ArbreScores *scores_classement(const ArbreScores *par_nom);

/** Parcours infixe : remplit au plus @p max pointeurs ; renvoie le nombre rempli. */
int scores_vers_tableau(const ArbreScores *a, const ProfilJoueur *tab[], int max);

int scores_taille(const ArbreScores *a);
int scores_hauteur(const ArbreScores *a);

/**
 * Charge le fichier de scores (BATAILLE_NAVALE_SCORES v1) dans un nouvel arbre par nom.
 * SCORES_OK ou SCORES_FICHIER_ABSENT : *resultat est un arbre valide (éventuellement vide).
 * Autre code : *resultat vaut NULL et *ligne_erreur indique la ligne fautive.
 */
CodeScores scores_charger(const char *chemin, ArbreScores **resultat, int *ligne_erreur);

/** Écrit l'arbre en parcours préfixe (fichier temporaire puis renommage). */
CodeScores scores_sauvegarder(const ArbreScores *a, const char *chemin);

/**
 * Score d'un joueur humain à la fin d'une partie :
 *   victoire : (1000 + 10 x (100 - tirs)) x coefficient
 *   défaite  : 10 x touchés x coefficient
 *   coefficient : 1 (2 joueurs, IA facile), 1,5 (IA moyen), 2 (IA difficile)
 *   puis - PENALITE_ANNULATION par annulation (minimum 0).
 */
int scores_calculer(const Partie *p, int joueur);

const char *scores_message(CodeScores code);

#endif /* SCORES_H */
