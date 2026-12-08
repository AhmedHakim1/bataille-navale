/**
 * @file menu.h
 * @brief Menu principal et enchaînement des écrans (contrôleur de l'application).
 *
 * Responsable : Membre C
 * Dépend de   : tous les autres modules
 */
#ifndef MENU_H
#define MENU_H

#include "flotte.h"
#include "scores.h"
#include "sauvegarde.h"

#define DOSSIER_DONNEES_DEFAUT "donnees"

/** Données partagées par les écrans : regroupées ici plutôt qu'en variables globales. */
typedef struct {
    char dossier[TAILLE_CHEMIN];         /* dossier des fichiers de données          */
    char chemin_scores[TAILLE_CHEMIN];
    ConfigFlotte config;                 /* composition de la flotte                 */
    ArbreScores *scores;                 /* profils des joueurs (ABR par nom)        */
    int scores_actifs;                   /* 0 si le fichier de scores est inutilisable */
} Contexte;

/** Charge la configuration de flotte et les scores ; 0 en cas d'erreur grave. */
int contexte_initialiser(Contexte *ctx, const char *dossier);
void contexte_liberer(Contexte *ctx);

/** Boucle du menu principal, jusqu'à « Quitter » ou la fin de l'entrée standard. */
void menu_principal(Contexte *ctx);

#endif /* MENU_H */
