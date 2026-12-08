/**
 * @file partie.h
 * @brief État d'une partie, tours de jeu et fin de partie (modules obligatoires 4 et 5).
 *
 * Responsable : Membre B
 * Dépend de   : grille.h, flotte.h, tir.h, file_entiers.h, historique.h, ia.h, utils.h
 *
 * Modèle pur : aucune fonction de ce module n'affiche ni ne lit au clavier.
 * Toute modification de l'état passe par partie_jouer_coup / partie_annuler_coup,
 * ce qui garantit la cohérence entre grilles, navires, historique et file des tours.
 */
#ifndef PARTIE_H
#define PARTIE_H

#include "grille.h"
#include "flotte.h"
#include "tir.h"
#include "file_entiers.h"
#include "historique.h"
#include "ia.h"
#include "utils.h"

#define NB_JOUEURS      2
#define NOM_ORDINATEUR  "Ordinateur"
#define MAX_COUPS       (NB_JOUEURS * TAILLE_GRILLE * TAILLE_GRILLE)
#define MAX_ANNULATIONS 1000

typedef enum {
    MODE_CONTRE_IA    = 1,
    MODE_DEUX_JOUEURS = 2
} ModeJeu;

typedef struct {
    char nom[TAILLE_NOM];
    int est_ordinateur;
    Grille grille;        /* sa flotte et les tirs qu'il a reçus */
    Flotte *flotte;       /* liste chaînée de ses navires        */
    int nb_tirs;          /* statistiques de ses attaques        */
    int nb_touches;
} Joueur;

typedef struct {
    ModeJeu mode;
    NiveauIA niveau;               /* IA_AUCUNE en mode deux joueurs             */
    Joueur joueurs[NB_JOUEURS];    /* en mode contre IA : 0 = humain, 1 = IA     */
    FileEntiers *tours;            /* ordre de passage ; tête = joueur courant   */
    Historique *historique;        /* pile de tous les coups joués               */
    IA *ia;                        /* NULL en mode deux joueurs                  */
    int nb_annulations;
    int emplacement;               /* emplacement de sauvegarde lié (0 = aucun)  */
} Partie;

/**
 * Crée une partie avec deux flottes vides. En mode contre IA, @p nom2 est ignoré
 * (l'adversaire s'appelle NOM_ORDINATEUR). Renvoie NULL si les noms sont invalides
 * ou identiques, si le niveau est incorrect, ou si la mémoire manque.
 */
Partie *partie_creer(ModeJeu mode, NiveauIA niveau, const char *nom1, const char *nom2);
void partie_detruire(Partie *p);

/** Ajoute à chaque flotte les navires de la configuration. */
CodeFlotte partie_remplir_flottes(Partie *p, const ConfigFlotte *config);

/** 1 si les deux flottes sont complètes et entièrement posées. */
int partie_est_prete(const Partie *p);

/** Index du joueur qui doit tirer (tête de la file des tours), -1 si erreur. */
int partie_joueur_courant(const Partie *p);
int partie_adversaire(int joueur);

/**
 * Le joueur courant tire en @p cible. En cas de succès (MANQUE/TOUCHE/COULE),
 * le coup est empilé, les statistiques mises à jour et le tour passe à l'adversaire.
 * Un résultat négatif (doublon, hors grille, impossible) ne modifie rien.
 */
ResultatTir partie_jouer_coup(Partie *p, Coordonnee cible, Coup *coup_joue);

/** Défait le dernier coup (grille, navire, stats, tour) ; 0 si l'historique est vide. */
int partie_annuler_coup(Partie *p, Coup *coup_annule);

/**
 * Contre l'IA uniquement : annule la réponse de l'IA puis le dernier tir du joueur.
 * Renvoie le nombre de coups annulés (2), ou 0 si l'annulation est impossible.
 */
int partie_annuler_tour(Partie *p);

/** Remet l'IA en phase avec la grille (après chargement ou annulation). */
void partie_synchroniser_ia(Partie *p);

/** 1 si une flotte est entièrement coulée ; *gagnant reçoit alors l'index du vainqueur. */
int partie_est_terminee(const Partie *p, int *gagnant);

/** Numéro du tour en cours (1 au départ, +1 quand les deux joueurs ont tiré). */
int partie_numero_tour(const Partie *p);

#endif /* PARTIE_H */
