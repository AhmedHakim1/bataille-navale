/**
 * @file affichage.h
 * @brief Tout l'affichage console (vue). Aucune fonction ne modifie le modèle.
 *
 * Responsable : Membre C
 * Dépend de   : partie.h, placement.h, sauvegarde.h, scores.h
 *
 * Symboles des grilles :
 *   .  eau / case inconnue    #  navire intact (votre flotte seulement)
 *   o  tir dans l'eau         X  navire touché          @  navire coulé
 */
#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "partie.h"
#include "placement.h"
#include "sauvegarde.h"
#include "scores.h"

/* ---------- Menus et textes ---------- */
void affichage_titre(void);
void affichage_menu_principal(void);
void affichage_regles(const ConfigFlotte *config);
void affichage_niveaux_ia(void);
void affichage_aide_commandes(int annulation_permise);

/* ---------- Messages ---------- */
void affichage_message(const char *message);
void affichage_erreur(const char *message);
void affichage_separateur(void);

/** Écran de transition entre deux joueurs humains (cache les grilles précédentes). */
void affichage_ecran_transition(const char *nom_joueur);

/* ---------- Placement ---------- */
void affichage_grille_placement(const Grille *g, const Flotte *f, const char *nom_joueur);
void affichage_erreur_placement(CodePlacement code, const char *nom_obstacle);

/* ---------- Partie ---------- */

/** Grille de flotte + grille de tirs côte à côte, état des flottes et statistiques. */
void affichage_plateau(const Partie *p, int joueur);

/** Résultat vu par le tireur (« Tir en B7 : coulé ! »). */
void affichage_tir_joue(const Partie *p, const Coup *coup);

/** Résultat vu par la cible (« Ordinateur a tiré en C4 : votre Croiseur est touché »). */
void affichage_tir_subi(const Partie *p, const Coup *coup);

/** Journal des @p nb_max derniers coups (lecture de la pile, du plus récent au plus ancien). */
void affichage_historique(const Partie *p, int nb_max);

/** Les deux flottes dévoilées, le vainqueur et les statistiques. */
void affichage_fin_partie(const Partie *p, int gagnant);

/* ---------- Sauvegardes ---------- */
void affichage_emplacements(const ResumeSauvegarde resumes[], int nombre);
void affichage_erreur_sauvegarde(CodeSauvegarde code, int ligne);

/* ---------- Scores ---------- */
void affichage_score_partie(const char *nom, int score, const ProfilJoueur *profil);
void affichage_classement(const ArbreScores *classement);
void affichage_profil(const ProfilJoueur *profil);

#endif /* AFFICHAGE_H */
