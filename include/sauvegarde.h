/**
 * @file sauvegarde.h
 * @brief Sauvegarde et reprise d'une partie en cours (module obligatoire 6).
 *
 * Responsable : Membre C
 * Dépend de   : partie.h, placement.h, utils.h
 *
 * Format texte versionné « BATAILLE_NAVALE_SAUVEGARDE v1 » (voir docs/CONCEPTION.md).
 * Le fichier ne contient que l'état minimal : joueurs, positions des navires et
 * liste chronologique des coups. Au chargement, chaque coup est REJOUÉ par le
 * moteur du jeu : grilles, compteurs, tour courant et IA sont recalculés, et tout
 * coup impossible (doublon, mauvais tour, résultat faux) rend le fichier invalide.
 * Module de persistance pur : aucune fonction n'affiche ni ne lit au clavier.
 */
#ifndef SAUVEGARDE_H
#define SAUVEGARDE_H

#include <stddef.h>
#include "partie.h"

#define NB_EMPLACEMENTS 3     /* sauvegarde_1.txt .. sauvegarde_3.txt */
#define TAILLE_CHEMIN   256
#define TAILLE_DATE     20    /* "2026-12-07_14:30" */

typedef enum {
    SAUV_OK,
    SAUV_ERREUR_OUVERTURE,     /* fichier absent ou illisible               */
    SAUV_ERREUR_ECRITURE,      /* écriture impossible (disque, dossier...)  */
    SAUV_ERREUR_VERSION,       /* version de format non prise en charge     */
    SAUV_ERREUR_FORMAT,        /* ligne mal formée ou fichier tronqué       */
    SAUV_ERREUR_INCOHERENCE,   /* données bien formées mais impossibles     */
    SAUV_ERREUR_MEMOIRE
} CodeSauvegarde;

typedef enum {
    EMPLACEMENT_VIDE,
    EMPLACEMENT_VALIDE,
    EMPLACEMENT_ILLISIBLE
} EtatEmplacement;

/** Résumé d'un emplacement, pour la liste « Reprendre une partie ». */
typedef struct {
    EtatEmplacement etat;
    CodeSauvegarde erreur;               /* si ILLISIBLE                       */
    int ligne_erreur;
    char date[TAILLE_DATE];
    ModeJeu mode;
    NiveauIA niveau;
    char noms[NB_JOUEURS][TAILLE_NOM];
    int nb_coups;
} ResumeSauvegarde;

/** Construit "<dossier>/sauvegarde_<n>.txt" ; 0 si emplacement invalide ou chemin trop long. */
int sauvegarde_chemin(const char *dossier, int emplacement, char *chemin, size_t taille);

/** Écrit la partie (fichier temporaire puis renommage : jamais de fichier à moitié écrit). */
CodeSauvegarde sauvegarde_ecrire(const Partie *p, const char *chemin);

/**
 * Charge et valide une partie. En cas de succès *partie reçoit une partie prête à jouer
 * (à libérer avec partie_detruire) ; sinon *partie vaut NULL et *ligne_erreur indique
 * la ligne fautive (0 si l'erreur ne concerne pas une ligne précise).
 */
CodeSauvegarde sauvegarde_charger(const char *chemin, Partie **partie, int *ligne_erreur);

/** Lit un emplacement pour en faire le résumé (VIDE, VALIDE ou ILLISIBLE). */
void sauvegarde_resumer(const char *chemin, ResumeSauvegarde *resume);

/** Résume les NB_EMPLACEMENTS emplacements du dossier. */
void sauvegarde_resumer_tous(const char *dossier, ResumeSauvegarde resumes[]);

/** Supprime un fichier de sauvegarde ; 1 si réussi. */
int sauvegarde_supprimer(const char *chemin);

/** Message lisible associé à un code. */
const char *sauvegarde_message(CodeSauvegarde code);

#endif /* SAUVEGARDE_H */
