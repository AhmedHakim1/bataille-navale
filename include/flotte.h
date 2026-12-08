/**
 * @file flotte.h
 * @brief Flotte = liste chaînée de navires, et composition configurable.
 *
 * Responsable : Membre A
 * Dépend de   : navire.h, utils.h
 *
 * Structure avancée n°1 : liste simplement chaînée avec pointeur de queue
 * (ajout en O(1), parcours en O(n), n <= NB_MAX_NAVIRES).
 */
#ifndef FLOTTE_H
#define FLOTTE_H

#include "navire.h"

#define NB_MAX_NAVIRES    10
#define TAILLE_MIN_NAVIRE 1
#define TAILLE_MAX_NAVIRE TAILLE_GRILLE
#define MAX_CASES_FLOTTE  40   /* au plus 40 % de la grille : le placement aléatoire réussit toujours */

/** Un type de navire de la configuration (ex. « Croiseur », 4 cases). */
typedef struct {
    char nom[TAILLE_NOM_NAVIRE];
    int taille;
} TypeNavire;

/** Composition d'une flotte, lue dans flotte.cfg ou classique par défaut. */
typedef struct {
    int nombre;
    TypeNavire types[NB_MAX_NAVIRES];
} ConfigFlotte;

typedef enum {
    CONFIG_OK,
    CONFIG_FICHIER_ABSENT,
    CONFIG_ERREUR_FORMAT
} CodeConfig;

typedef enum {
    FLOTTE_OK,
    FLOTTE_INVALIDE,        /* nom ou taille incorrects                 */
    FLOTTE_DOUBLON,         /* un navire porte déjà ce nom              */
    FLOTTE_PLEINE,          /* trop de navires ou trop de cases         */
    FLOTTE_ERREUR_MEMOIRE
} CodeFlotte;

typedef struct {
    Navire *tete;    /* premier navire de la liste                    */
    Navire *queue;   /* dernier navire : permet l'ajout en O(1)       */
    int nombre;
} Flotte;

/* ---------- Configuration ---------- */

/** Flotte classique : Porte-avions 5, Croiseur 4, Contre-torpilleur 3, Sous-marin 3, Torpilleur 2. */
void config_flotte_classique(ConfigFlotte *config);

/** Ajoute un type en vérifiant nom, taille, doublon et limites ; 1 si accepté. */
int config_flotte_ajouter(ConfigFlotte *config, const char *nom, int taille);

/**
 * Charge une composition depuis un fichier texte versionné (FLOTTE v1).
 * En cas d'erreur, @p config n'est pas modifiée et *ligne_erreur indique la ligne fautive.
 */
CodeConfig config_flotte_charger(const char *chemin, ConfigFlotte *config, int *ligne_erreur);

/* ---------- Liste chaînée ---------- */

Flotte *flotte_creer(void);
void flotte_detruire(Flotte *f);

/** Ajoute un navire (non placé) en fin de liste ; il est alors accessible par f->queue. */
CodeFlotte flotte_ajouter(Flotte *f, const char *nom, int taille);

/** Ajoute tous les navires d'une configuration. */
CodeFlotte flotte_remplir(Flotte *f, const ConfigFlotte *config);

/** Recherche séquentielle par identifiant ; NULL si absent. */
Navire *flotte_chercher(const Flotte *f, int id);

int flotte_nb_coules(const Flotte *f);
int flotte_est_detruite(const Flotte *f);     /* 1 si tous les navires sont coulés */
int flotte_est_placee(const Flotte *f);       /* 1 si tous les navires sont posés  */
int flotte_nb_cases(const Flotte *f);

/** 1 si les deux flottes ont les mêmes navires (noms et tailles) dans le même ordre. */
int flotte_meme_composition(const Flotte *a, const Flotte *b);

/** Remplit @p tailles avec la taille des navires non coulés ; renvoie leur nombre. */
int flotte_tailles_restantes(const Flotte *f, int tailles[], int max);

#endif /* FLOTTE_H */
