/**
 * @file menu.c
 * @brief Menu principal et enchaînement des écrans : nouvelle partie, reprise,
 *        classement, règles ; enregistrement des scores en fin de partie.
 *
 * Responsable : Membre C
 *
 * Convention : chaque écran renvoie 1 pour revenir au menu, 0 si l'entrée
 * standard est fermée (le programme s'arrête alors proprement).
 */
#include "menu.h"

#include <stdio.h>

#include "affichage.h"
#include "jeu.h"
#include "partie.h"
#include "placement.h"
#include "utils.h"

#define NOM_FICHIER_SCORES "scores.txt"
#define NOM_FICHIER_FLOTTE "flotte.cfg"
#define SUFFIXE_CORROMPU   ".corrompu"
#define TAILLE_MESSAGE     (TAILLE_CHEMIN + 128)

/* ======================================================================
 *  Contexte (données partagées, sans variable globale)
 * ====================================================================== */

static int construire_chemin(char *chemin, size_t taille, const char *dossier, const char *fichier)
{
    int n = snprintf(chemin, taille, "%s/%s", dossier, fichier);

    return n >= 0 && (size_t)n < taille;
}

int contexte_initialiser(Contexte *ctx, const char *dossier)
{
    char chemin_flotte[TAILLE_CHEMIN];
    char chemin_corrompu[TAILLE_CHEMIN + 16];
    char message[TAILLE_MESSAGE];
    CodeConfig code_config;
    CodeScores code_scores;
    int ligne = 0;

    ctx->scores = NULL;
    ctx->scores_actifs = 0;
    if (dossier == NULL || !copier_chaine(ctx->dossier, sizeof ctx->dossier, dossier)
        || !construire_chemin(ctx->chemin_scores, sizeof ctx->chemin_scores, dossier, NOM_FICHIER_SCORES)
        || !construire_chemin(chemin_flotte, sizeof chemin_flotte, dossier, NOM_FICHIER_FLOTTE)) {
        affichage_erreur("Chemin du dossier de données trop long.");
        return 0;
    }

    /* 1. Composition de la flotte : flotte.cfg s'il est valide, sinon la classique. */
    config_flotte_classique(&ctx->config);
    code_config = config_flotte_charger(chemin_flotte, &ctx->config, &ligne);
    if (code_config == CONFIG_ERREUR_FORMAT) {
        snprintf(message, sizeof message, "%s invalide (ligne %d) : la flotte classique est utilisée.",
                 chemin_flotte, ligne);
        affichage_erreur(message);
    }

    /* 2. Profils des joueurs (ABR). */
    code_scores = scores_charger(ctx->chemin_scores, &ctx->scores, &ligne);
    if (code_scores == SCORES_OK || code_scores == SCORES_FICHIER_ABSENT) {
        ctx->scores_actifs = 1;
        return 1;
    }
    if (code_scores == SCORES_ERREUR_MEMOIRE) {
        affichage_erreur("Mémoire insuffisante.");
        return 0;
    }
    /* Fichier corrompu : on le met de côté plutôt que de l'écraser plus tard. */
    snprintf(message, sizeof message, "Fichier de scores illisible : %s (ligne %d).",
             scores_message(code_scores), ligne);
    affichage_erreur(message);
    snprintf(chemin_corrompu, sizeof chemin_corrompu, "%s%s", ctx->chemin_scores, SUFFIXE_CORROMPU);
    if (fichier_remplacer(ctx->chemin_scores, chemin_corrompu)) {
        snprintf(message, sizeof message, "Il a été renommé en %s ; le classement repart de zéro.",
                 chemin_corrompu);
        affichage_message(message);
        ctx->scores_actifs = 1;
    } else {
        affichage_erreur("Impossible de le mettre de côté : les scores ne seront pas enregistrés.");
    }
    ctx->scores = scores_creer(TRI_PAR_NOM);
    if (ctx->scores == NULL) {
        affichage_erreur("Mémoire insuffisante.");
        return 0;
    }
    return 1;
}

void contexte_liberer(Contexte *ctx)
{
    if (ctx == NULL) {
        return;
    }
    scores_detruire(ctx->scores);
    ctx->scores = NULL;
}

/* ======================================================================
 *  Préparation d'une partie
 * ====================================================================== */

/* Nom valide, différent de l'autre joueur et du nom réservé à l'IA. */
static int saisir_nom_joueur(const char *invite, char *nom, const char *autre_nom)
{
    for (;;) {
        if (!saisir_nom(invite, nom, TAILLE_NOM)) {
            return 0;
        }
        if (comparer_sans_casse(nom, NOM_ORDINATEUR) == 0) {
            affichage_erreur("Ce nom est réservé à l'ordinateur.");
        } else if (autre_nom != NULL && comparer_sans_casse(nom, autre_nom) == 0) {
            affichage_erreur("Ce nom est déjà pris par l'autre joueur.");
        } else {
            return 1;
        }
    }
}

/* Placement de la flotte d'un joueur humain. 1 : posée ; 0 : EOF ; -1 : impossible. */
static int placer_flotte(Partie *p, int indice)
{
    Joueur *j = &p->joueurs[indice];
    char invite[TAILLE_MESSAGE];
    int choix;
    int valide;

    if (p->mode == MODE_DEUX_JOUEURS) {
        affichage_ecran_transition(j->nom);
        if (!attendre_entree("Appuyez sur Entrée pour placer votre flotte... ")) {
            return 0;
        }
    }
    snprintf(invite, sizeof invite, "%s, placement de la flotte (1 = manuel, 2 = aléatoire) : ", j->nom);
    if (!saisir_entier(invite, 1, 2, &choix)) {
        return 0;
    }
    for (;;) {
        placement_retirer_tout(&j->grille, j->flotte);
        if (choix == 1) {
            if (!placement_manuel(&j->grille, j->flotte, j->nom)) {
                return 0;
            }
        } else if (!placement_aleatoire(&j->grille, j->flotte)) {
            return -1;
        }
        affichage_grille_placement(&j->grille, j->flotte, j->nom);
        if (!saisir_oui_non("Valider ce placement ? (o/n) : ", &valide)) {
            return 0;
        }
        if (valide) {
            break;                         /* sinon : on recommence (nouveau tirage ou saisie) */
        }
    }
    if (p->mode == MODE_DEUX_JOUEURS
        && !attendre_entree("Placement terminé. Appuyez sur Entrée pour masquer votre flotte... ")) {
        return 0;
    }
    return 1;
}

/* Après une partie : scores, suppression de la sauvegarde liée, retour au menu. */
static int terminer_partie(Contexte *ctx, const Partie *p, IssuePartie issue)
{
    char chemin[TAILLE_CHEMIN];
    char message[TAILLE_MESSAGE];
    CodeScores code;
    int gagnant = -1;
    int score;
    int i;

    switch (issue) {
    case ISSUE_INTERROMPUE:
        affichage_message("Retour au menu principal.");
        return 1;
    case ISSUE_FIN_ENTREE:
        return 0;
    case ISSUE_ERREUR:
        return 1;
    case ISSUE_TERMINEE:
        break;
    }
    partie_est_terminee(p, &gagnant);

    /* 1. Résultat de chaque joueur humain dans son profil (ABR). */
    printf("\n");
    for (i = 0; i < NB_JOUEURS; i++) {
        if (p->joueurs[i].est_ordinateur) {
            continue;
        }
        score = scores_calculer(p, i);
        code = scores_enregistrer_resultat(ctx->scores, p->joueurs[i].nom, i == gagnant, score,
                                           p->joueurs[i].nb_tirs, p->joueurs[i].nb_touches);
        if (code != SCORES_OK) {
            affichage_erreur(scores_message(code));
        }
        affichage_score_partie(p->joueurs[i].nom, score, scores_chercher(ctx->scores, p->joueurs[i].nom));
    }
    if (ctx->scores_actifs) {
        code = scores_sauvegarder(ctx->scores, ctx->chemin_scores);
        if (code != SCORES_OK) {
            snprintf(message, sizeof message, "Classement non enregistré : %s.", scores_message(code));
            affichage_erreur(message);
        }
    }

    /* 2. Une partie terminée ne doit plus pouvoir être reprise (sinon on pourrait
          rejouer la fin et compter plusieurs fois la même victoire). */
    if (p->emplacement != 0 && sauvegarde_chemin(ctx->dossier, p->emplacement, chemin, sizeof chemin)
        && sauvegarde_supprimer(chemin)) {
        snprintf(message, sizeof message,
                 "La sauvegarde de l'emplacement %d a été supprimée (partie terminée).", p->emplacement);
        affichage_message(message);
    }
    return attendre_entree("\nAppuyez sur Entrée pour revenir au menu... ");
}

static int nouvelle_partie(Contexte *ctx, ModeJeu mode)
{
    char nom1[TAILLE_NOM];
    char nom2[TAILLE_NOM];
    int niveau = IA_AUCUNE;
    int resultat = 1;
    int i;
    Partie *p;
    IssuePartie issue;

    nom2[0] = '\0';
    if (!saisir_nom_joueur(mode == MODE_CONTRE_IA ? "Votre nom : " : "Nom du joueur 1 : ", nom1, NULL)) {
        return 0;
    }
    if (mode == MODE_DEUX_JOUEURS) {
        if (!saisir_nom_joueur("Nom du joueur 2 : ", nom2, nom1)) {
            return 0;
        }
    } else {
        affichage_niveaux_ia();
        if (!saisir_entier("Niveau de l'ordinateur (1-3) : ", IA_FACILE, IA_DIFFICILE, &niveau)) {
            return 0;
        }
    }

    p = partie_creer(mode, (NiveauIA)niveau, nom1, nom2);
    if (p == NULL || partie_remplir_flottes(p, &ctx->config) != FLOTTE_OK) {
        affichage_erreur("Impossible de créer la partie (mémoire insuffisante).");
        partie_detruire(p);
        return 1;
    }
    for (i = 0; i < NB_JOUEURS && resultat == 1; i++) {
        if (p->joueurs[i].est_ordinateur) {
            resultat = placement_aleatoire(&p->joueurs[i].grille, p->joueurs[i].flotte) ? 1 : -1;
        } else {
            resultat = placer_flotte(p, i);
        }
    }
    if (resultat != 1) {
        if (resultat == -1) {
            affichage_erreur("Placement aléatoire impossible avec cette flotte.");
        }
        partie_detruire(p);
        return resultat == -1;               /* -1 : retour au menu ; 0 : EOF */
    }

    affichage_message("Que la bataille commence !");
    issue = jeu_lancer(p, ctx->dossier);
    resultat = terminer_partie(ctx, p, issue);
    partie_detruire(p);
    return resultat;
}

/* ======================================================================
 *  Autres écrans
 * ====================================================================== */

static int reprendre_partie(Contexte *ctx)
{
    ResumeSauvegarde resumes[NB_EMPLACEMENTS];
    char chemin[TAILLE_CHEMIN];
    CodeSauvegarde code;
    IssuePartie issue;
    Partie *p;
    int emplacement;
    int ligne;
    int resultat;

    sauvegarde_resumer_tous(ctx->dossier, resumes);
    affichage_emplacements(resumes, NB_EMPLACEMENTS);
    if (!saisir_entier("Emplacement à reprendre (1-3, 0 = retour) : ", 0, NB_EMPLACEMENTS, &emplacement)) {
        return 0;
    }
    if (emplacement == 0) {
        return 1;
    }
    if (resumes[emplacement - 1].etat == EMPLACEMENT_VIDE) {
        affichage_erreur("Cet emplacement est vide.");
        return 1;
    }
    if (!sauvegarde_chemin(ctx->dossier, emplacement, chemin, sizeof chemin)) {
        affichage_erreur("Chemin de sauvegarde trop long.");
        return 1;
    }
    code = sauvegarde_charger(chemin, &p, &ligne);
    if (code != SAUV_OK) {
        affichage_erreur_sauvegarde(code, ligne);
        affichage_message("Impossible de reprendre cette partie ; le fichier n'a pas été modifié.");
        return 1;
    }
    p->emplacement = emplacement;            /* la partie reste liée à cet emplacement */
    affichage_message("Partie reprise. Bonne chance !");
    issue = jeu_lancer(p, ctx->dossier);
    resultat = terminer_partie(ctx, p, issue);
    partie_detruire(p);
    return resultat;
}

static int afficher_classement(Contexte *ctx)
{
    char nom[TAILLE_SAISIE];
    char message[TAILLE_MESSAGE];
    const ProfilJoueur *profil;
    ArbreScores *classement;

    /* Tri par ABR : on réinsère les profils dans un arbre ordonné par score. */
    classement = scores_classement(ctx->scores);
    if (classement == NULL) {
        affichage_erreur("Mémoire insuffisante pour construire le classement.");
        return 1;
    }
    affichage_classement(classement);
    scores_detruire(classement);

    for (;;) {
        if (!saisir_texte("\nNom d'un joueur pour voir son profil (Entrée = retour) : ", nom, sizeof nom)) {
            return 0;
        }
        if (nom[0] == '\0') {
            return 1;
        }
        profil = scores_chercher(ctx->scores, nom);        /* recherche dans l'ABR par nom */
        if (profil != NULL) {
            affichage_profil(profil);
        } else {
            snprintf(message, sizeof message, "Aucun joueur nommé « %s ».", nom);
            affichage_erreur(message);
        }
    }
}

void menu_principal(Contexte *ctx)
{
    int choix;
    int continuer = 1;

    affichage_titre();
    while (continuer) {
        affichage_menu_principal();
        if (!saisir_entier("Votre choix : ", 0, 5, &choix)) {
            break;                           /* EOF */
        }
        switch (choix) {
        case 1:
            continuer = nouvelle_partie(ctx, MODE_CONTRE_IA);
            break;
        case 2:
            continuer = nouvelle_partie(ctx, MODE_DEUX_JOUEURS);
            break;
        case 3:
            continuer = reprendre_partie(ctx);
            break;
        case 4:
            continuer = afficher_classement(ctx);
            break;
        case 5:
            affichage_regles(&ctx->config);
            continuer = attendre_entree("\nAppuyez sur Entrée pour revenir au menu... ");
            break;
        default:
            continuer = 0;                   /* 0 : quitter */
            break;
        }
    }
    affichage_message("Au revoir !");
}
