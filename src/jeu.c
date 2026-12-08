/**
 * @file jeu.c
 * @brief Boucle des tours de jeu : saisie des tirs et des commandes, tour de l'IA,
 *        écran de transition en mode deux joueurs, détection de la fin de partie.
 *
 * Responsable : Membre B
 */
#include "jeu.h"

#include <stdio.h>

#include "affichage.h"
#include "sauvegarde.h"
#include "utils.h"

#define NB_COUPS_JOURNAL 10
#define TAILLE_MESSAGE   (TAILLE_CHEMIN + 96)

/** Ce qui s'est passé pendant le tour d'un joueur humain. */
typedef enum {
    ACTION_TIR,          /* un tir a été joué : le tour est terminé  */
    ACTION_QUITTER,
    ACTION_FIN_ENTREE,
    ACTION_ERREUR
} ActionTour;

/* Reconnaît une commande (lettre ou mot) ; renvoie 'S', 'Z', 'L', 'Q', '?' ou 0.
   Les lettres choisies (après J) ne peuvent pas être confondues avec une case. */
static char analyser_commande(const char *saisie)
{
    static const struct {
        const char *mot;
        char commande;
    } MOTS[] = {
        { "s", 'S' }, { "sauver", 'S' }, { "sauvegarder", 'S' },
        { "z", 'Z' }, { "annuler", 'Z' },
        { "l", 'L' }, { "journal", 'L' }, { "historique", 'L' },
        { "q", 'Q' }, { "quitter", 'Q' },
        { "?", '?' }, { "aide", '?' }
    };
    size_t i;

    for (i = 0; i < sizeof MOTS / sizeof MOTS[0]; i++) {
        if (comparer_sans_casse(saisie, MOTS[i].mot) == 0) {
            return MOTS[i].commande;
        }
    }
    return 0;
}

/*
 * Sauvegarde interactive. Une partie reste liée à un seul emplacement : la première
 * fois on le choisit (confirmation si occupé), ensuite on réécrit le même.
 * *sauvee vaut 1 si l'écriture a réussi. Renvoie 0 si l'entrée est fermée.
 */
static int sauvegarder_partie(Partie *p, const char *dossier, int *sauvee)
{
    ResumeSauvegarde resumes[NB_EMPLACEMENTS];
    char chemin[TAILLE_CHEMIN];
    char message[TAILLE_MESSAGE];
    CodeSauvegarde code;
    int emplacement = p->emplacement;
    int confirme;

    *sauvee = 0;
    if (emplacement == 0) {
        sauvegarde_resumer_tous(dossier, resumes);
        affichage_emplacements(resumes, NB_EMPLACEMENTS);
        if (!saisir_entier("Emplacement de sauvegarde (1-3, 0 pour annuler) : ",
                           0, NB_EMPLACEMENTS, &emplacement)) {
            return 0;
        }
        if (emplacement == 0) {
            affichage_message("Sauvegarde annulée.");
            return 1;
        }
        if (resumes[emplacement - 1].etat != EMPLACEMENT_VIDE) {
            if (!saisir_oui_non("Cet emplacement est occupé : l'écraser ? (o/n) : ", &confirme)) {
                return 0;
            }
            if (!confirme) {
                affichage_message("Sauvegarde annulée.");
                return 1;
            }
        }
    }
    if (!sauvegarde_chemin(dossier, emplacement, chemin, sizeof chemin)) {
        affichage_erreur("Chemin de sauvegarde trop long.");
        return 1;
    }
    code = sauvegarde_ecrire(p, chemin);
    if (code != SAUV_OK) {
        affichage_erreur_sauvegarde(code, 0);
        return 1;
    }
    p->emplacement = emplacement;
    *sauvee = 1;
    snprintf(message, sizeof message, "Partie sauvegardée dans l'emplacement %d (%s).",
             emplacement, chemin);
    affichage_message(message);
    return 1;
}

/* Tour d'un joueur humain : boucle jusqu'à un tir valide, une sortie ou EOF. */
static ActionTour tour_humain(Partie *p, const char *dossier)
{
    char saisie[TAILLE_SAISIE];
    char message[TAILLE_MESSAGE];
    char texte[TAILLE_TEXTE_COORD];
    int joueur = partie_joueur_courant(p);
    int adversaire = partie_adversaire(joueur);
    int afficher = 1;
    int reponse;
    int sauvee;
    Coordonnee cible;
    Coup coup;
    ResultatTir resultat;

    /* À deux joueurs, un écran vide sépare les tours : personne ne voit la flotte de l'autre. */
    if (p->mode == MODE_DEUX_JOUEURS) {
        affichage_ecran_transition(p->joueurs[joueur].nom);
        if (!attendre_entree("Appuyez sur Entrée quand vous êtes prêt(e)... ")) {
            return ACTION_FIN_ENTREE;
        }
        if (historique_sommet(p->historique, &coup) && coup.joueur == adversaire) {
            affichage_tir_subi(p, &coup);     /* ce que l'adversaire vient de faire */
        }
    }

    for (;;) {
        if (afficher) {
            affichage_plateau(p, joueur);
            afficher = 0;
        }
        snprintf(message, sizeof message, "%s, votre tir (ex. B7) ou une commande (? = aide) : ",
                 p->joueurs[joueur].nom);
        if (!saisir_texte(message, saisie, sizeof saisie)) {
            return ACTION_FIN_ENTREE;
        }
        if (saisie[0] == '\0') {
            continue;
        }

        switch (analyser_commande(saisie)) {
        case 'S':
            if (!sauvegarder_partie(p, dossier, &sauvee)) {
                return ACTION_FIN_ENTREE;
            }
            continue;

        case 'Z':
            if (p->mode != MODE_CONTRE_IA) {
                affichage_erreur("L'annulation n'est possible que contre l'ordinateur.");
            } else if (partie_annuler_tour(p) == 0) {
                affichage_erreur("Rien à annuler : vous n'avez pas encore tiré.");
            } else {
                affichage_message("Annulé : votre dernier tir et la réponse de l'ordinateur sont effacés.");
                afficher = 1;
            }
            continue;

        case 'L':
            affichage_historique(p, NB_COUPS_JOURNAL);
            continue;

        case 'Q':
            if (!saisir_oui_non("Sauvegarder avant de quitter ? (o/n) : ", &reponse)) {
                return ACTION_FIN_ENTREE;
            }
            if (reponse) {
                if (!sauvegarder_partie(p, dossier, &sauvee)) {
                    return ACTION_FIN_ENTREE;
                }
                if (!sauvee) {
                    if (!saisir_oui_non("La partie n'est pas sauvegardée. Quitter quand même ? (o/n) : ",
                                        &reponse)) {
                        return ACTION_FIN_ENTREE;
                    }
                    if (!reponse) {
                        continue;
                    }
                }
            }
            return ACTION_QUITTER;

        case '?':
            affichage_aide_commandes(p->mode == MODE_CONTRE_IA);
            continue;

        default:
            break;                            /* ce n'est pas une commande : c'est un tir */
        }

        if (!coord_depuis_texte(saisie, &cible)) {
            affichage_erreur("Case invalide : une lettre de A à J suivie d'un nombre de 1 à 10 (ex. B7).");
            continue;
        }
        resultat = partie_jouer_coup(p, cible, &coup);
        if (resultat == TIR_DEJA_JOUE) {
            coord_vers_texte(cible, texte, sizeof texte);
            snprintf(message, sizeof message, "Vous avez déjà tiré en %s : choisissez une autre case.", texte);
            affichage_erreur(message);
            continue;
        }
        if (resultat != TIR_MANQUE && resultat != TIR_TOUCHE && resultat != TIR_COULE) {
            affichage_erreur("Tir impossible (mémoire insuffisante) : la partie est interrompue.");
            return ACTION_ERREUR;
        }
        affichage_tir_joue(p, &coup);
        if (p->mode == MODE_DEUX_JOUEURS && !partie_est_terminee(p, NULL)) {
            if (!attendre_entree("Appuyez sur Entrée puis passez le clavier... ")) {
                return ACTION_FIN_ENTREE;
            }
        }
        return ACTION_TIR;
    }
}

/* Tour de l'ordinateur : choix de la case, tir, apprentissage, compte rendu. */
static int tour_ordinateur(Partie *p)
{
    int ordinateur = partie_joueur_courant(p);
    const Joueur *cible = &p->joueurs[partie_adversaire(ordinateur)];
    Coordonnee choix;
    Coup coup;
    ResultatTir resultat;

    if (!ia_choisir_tir(p->ia, &cible->grille, cible->flotte, &choix)) {
        return 0;
    }
    resultat = partie_jouer_coup(p, choix, &coup);
    if (resultat != TIR_MANQUE && resultat != TIR_TOUCHE && resultat != TIR_COULE) {
        return 0;
    }
    ia_apprendre(p->ia, &cible->grille, cible->flotte, choix, resultat);
    affichage_tir_subi(p, &coup);
    return 1;
}

IssuePartie jeu_lancer(Partie *p, const char *dossier)
{
    int gagnant = 0;
    int courant;

    if (p == NULL || dossier == NULL || !partie_est_prete(p)) {
        return ISSUE_ERREUR;
    }
    while (!partie_est_terminee(p, &gagnant)) {
        courant = partie_joueur_courant(p);
        if (courant < 0) {
            return ISSUE_ERREUR;
        }
        if (p->joueurs[courant].est_ordinateur) {
            if (!tour_ordinateur(p)) {
                affichage_erreur("L'ordinateur n'a pas pu jouer : la partie est interrompue.");
                return ISSUE_ERREUR;
            }
            continue;
        }
        switch (tour_humain(p, dossier)) {
        case ACTION_TIR:
            break;
        case ACTION_QUITTER:
            return ISSUE_INTERROMPUE;
        case ACTION_FIN_ENTREE:
            return ISSUE_FIN_ENTREE;
        case ACTION_ERREUR:
            return ISSUE_ERREUR;
        }
    }
    affichage_fin_partie(p, gagnant);
    return ISSUE_TERMINEE;
}
