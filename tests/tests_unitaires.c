/**
 * @file tests_unitaires.c
 * @brief Tests unitaires du modèle, sans clavier : utils, grille, placement, tirs,
 *        file, pile, ABR, partie, IA et sauvegarde (y compris fichiers corrompus).
 *
 * Lancement : make test   (ou, sous valgrind : make valgrind)
 * Les fichiers temporaires sont créés dans tests/ puis supprimés.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file_entiers.h"
#include "flotte.h"
#include "grille.h"
#include "historique.h"
#include "ia.h"
#include "partie.h"
#include "placement.h"
#include "sauvegarde.h"
#include "scores.h"
#include "tir.h"
#include "utils.h"

#define FICHIER_TMP "tests/tmp_test.txt"

/** Compteurs des tests (passés en paramètre : pas de variable globale). */
typedef struct {
    int total;
    int echecs;
} Bilan;

#define VERIFIER(b, condition) verifier((b), (condition), #condition, __LINE__)

static void verifier(Bilan *b, int ok, const char *texte, int ligne)
{
    b->total++;
    if (!ok) {
        b->echecs++;
        printf("  ECHEC ligne %d : %s\n", ligne, texte);
    }
}

/* ---------- Outils ---------- */

static Coordonnee cc(const char *texte)
{
    Coordonnee c = coord_creer(-1, -1);

    coord_depuis_texte(texte, &c);
    return c;
}

/* Écrit des lignes dans FICHIER_TMP ; la ligne d'indice @p remplace (si >= 0) est
   remplacée par @p nouvelle (ou supprimée si nouvelle vaut NULL). */
static void ecrire_variante(const char *const lignes[], int remplace, const char *nouvelle,
                            const char *ajout_final)
{
    FILE *f = fopen(FICHIER_TMP, "w");
    int i;

    if (f == NULL) {
        return;
    }
    for (i = 0; lignes[i] != NULL; i++) {
        if (i == remplace) {
            if (nouvelle != NULL) {
                fprintf(f, "%s\n", nouvelle);
            }
        } else {
            fprintf(f, "%s\n", lignes[i]);
        }
    }
    if (ajout_final != NULL) {
        fprintf(f, "%s\n", ajout_final);
    }
    fclose(f);
}

static CodeSauvegarde charger_tmp(void)
{
    Partie *p = NULL;
    int ligne;
    CodeSauvegarde code = sauvegarde_charger(FICHIER_TMP, &p, &ligne);

    partie_detruire(p);
    return code;
}

/* Partie contre l'IA avec flottes posées au hasard. */
static Partie *partie_prete(ModeJeu mode, NiveauIA niveau)
{
    ConfigFlotte config;
    Partie *p = partie_creer(mode, niveau, "Alice", "Bob");
    int i;

    config_flotte_classique(&config);
    if (p == NULL || partie_remplir_flottes(p, &config) != FLOTTE_OK) {
        partie_detruire(p);
        return NULL;
    }
    for (i = 0; i < NB_JOUEURS; i++) {
        placement_aleatoire(&p->joueurs[i].grille, p->joueurs[i].flotte);
    }
    return p;
}

/* ======================================================================
 *  Tests
 * ====================================================================== */

static void tester_utils(Bilan *b)
{
    char texte[32];
    char *jetons[4];
    int v = 0;

    VERIFIER(b, convertir_entier("42", &v) && v == 42);
    VERIFIER(b, convertir_entier("-7", &v) && v == -7);
    VERIFIER(b, !convertir_entier("", &v));
    VERIFIER(b, !convertir_entier("4x", &v));
    VERIFIER(b, !convertir_entier("99999999999", &v));      /* débordement */
    VERIFIER(b, nom_est_valide("Alice") && nom_est_valide("Jean-Luc_2"));
    VERIFIER(b, !nom_est_valide("") && !nom_est_valide("a b") && !nom_est_valide("Zo\xc3\xa9"));
    VERIFIER(b, !nom_est_valide("abcdefghijklmnop"));       /* 16 caractères */
    VERIFIER(b, comparer_sans_casse("alice", "ALICE") == 0 && comparer_sans_casse("a", "b") < 0);
    strcpy(texte, "   x  y   ");
    VERIFIER(b, strcmp(supprimer_espaces(texte), "x  y") == 0);
    strcpy(texte, "  un deux   trois ");
    VERIFIER(b, decouper_ligne(texte, jetons, 4) == 3 && strcmp(jetons[2], "trois") == 0);
    strcpy(texte, "a b c d e");
    VERIFIER(b, decouper_ligne(texte, jetons, 4) == -1);   /* trop de mots */
    VERIFIER(b, !copier_chaine(texte, 4, "trop long") && strcmp(texte, "tro") == 0);
}

static void tester_coordonnees(Bilan *b)
{
    Coordonnee c;
    char texte[TAILLE_TEXTE_COORD];

    VERIFIER(b, coord_depuis_texte("B3", &c) && c.ligne == 1 && c.colonne == 2);
    VERIFIER(b, coord_depuis_texte("j10", &c) && c.ligne == 9 && c.colonne == 9);
    VERIFIER(b, coord_depuis_texte("  a1 ", &c) && c.ligne == 0 && c.colonne == 0);
    VERIFIER(b, !coord_depuis_texte("K1", &c) && !coord_depuis_texte("A0", &c));
    VERIFIER(b, !coord_depuis_texte("A11", &c) && !coord_depuis_texte("B", &c));
    VERIFIER(b, !coord_depuis_texte("3B", &c) && !coord_depuis_texte("B3x", &c));
    VERIFIER(b, !coord_depuis_texte("", &c) && !coord_depuis_texte("B100", &c));
    coord_vers_texte(coord_creer(9, 9), texte, sizeof texte);
    VERIFIER(b, strcmp(texte, "J10") == 0);
    coord_vers_texte(coord_creer(1, 2), texte, sizeof texte);
    VERIFIER(b, strcmp(texte, "B3") == 0);
    coord_vers_texte(coord_creer(12, 0), texte, sizeof texte);
    VERIFIER(b, strcmp(texte, "??") == 0);
    c = coord_depuis_indice(coord_vers_indice(coord_creer(7, 4)));
    VERIFIER(b, c.ligne == 7 && c.colonne == 4);
}

static void tester_flotte_et_placement(Bilan *b)
{
    ConfigFlotte config;
    Grille g;
    Flotte *f = flotte_creer();
    Coordonnee origine;
    Orientation o;
    int obstacle = AUCUN_NAVIRE;
    int nb_cases;
    int essai;
    int l;
    int c;

    config_flotte_classique(&config);
    VERIFIER(b, config.nombre == 5);
    VERIFIER(b, !config_flotte_ajouter(&config, "croiseur", 2));     /* nom en double */
    VERIFIER(b, f != NULL && flotte_remplir(f, &config) == FLOTTE_OK && f->nombre == 5);
    VERIFIER(b, flotte_ajouter(f, "Torpilleur", 2) == FLOTTE_DOUBLON);
    VERIFIER(b, flotte_ajouter(f, "Mauvais nom", 2) == FLOTTE_INVALIDE);
    VERIFIER(b, flotte_nb_cases(f) == 17 && !flotte_est_placee(f));

    grille_initialiser(&g);
    VERIFIER(b, placement_poser(&g, f->tete, cc("A1"), HORIZONTAL, NULL) == PLACEMENT_OK);
    VERIFIER(b, placement_poser(&g, f->tete, cc("C1"), HORIZONTAL, NULL) == PLACEMENT_DEJA_PLACE);
    VERIFIER(b, placement_verifier(&g, 4, cc("A3"), VERTICAL, &obstacle) == PLACEMENT_CHEVAUCHEMENT
                && obstacle == 0);
    VERIFIER(b, placement_verifier(&g, 5, cc("A8"), HORIZONTAL, NULL) == PLACEMENT_HORS_GRILLE);
    VERIFIER(b, placement_verifier(&g, 4, cc("H1"), VERTICAL, NULL) == PLACEMENT_HORS_GRILLE);
    VERIFIER(b, placement_verifier(&g, 4, cc("G1"), VERTICAL, NULL) == PLACEMENT_OK);
    VERIFIER(b, placement_analyser("b3 h", &origine, &o) && origine.ligne == 1 && o == HORIZONTAL);
    VERIFIER(b, placement_analyser("J1V", &origine, &o) && origine.ligne == 9 && o == VERTICAL);
    VERIFIER(b, !placement_analyser("B3 X", &origine, &o) && !placement_analyser("B3", &origine, &o));
    VERIFIER(b, !placement_analyser("K3 H", &origine, &o));

    /* Le placement aléatoire complète la flotte en gardant le navire posé à la main. */
    VERIFIER(b, placement_aleatoire(&g, f) && flotte_est_placee(f));
    VERIFIER(b, f->tete->origine.ligne == 0 && f->tete->origine.colonne == 0);
    for (essai = 0; essai < 300; essai++) {          /* robustesse : 300 tirages */
        placement_retirer_tout(&g, f);
        if (!placement_aleatoire(&g, f)) {
            break;
        }
    }
    VERIFIER(b, essai == 300);
    nb_cases = 0;
    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (c = 0; c < TAILLE_GRILLE; c++) {
            nb_cases += (g.cases[l][c].etat == CASE_NAVIRE);
        }
    }
    VERIFIER(b, nb_cases == 17);                     /* aucun chevauchement */
    flotte_detruire(f);
}

static void tester_tirs(Bilan *b)
{
    Grille g;
    Flotte *f = flotte_creer();
    int id = 0;

    grille_initialiser(&g);
    flotte_ajouter(f, "Torpilleur", 2);
    placement_poser(&g, f->tete, cc("A1"), HORIZONTAL, NULL);

    VERIFIER(b, tir_vue_case(&g, f, cc("A1")) == VUE_INCONNUE);     /* navire caché */
    VERIFIER(b, tir_effectuer(&g, f, cc("B1"), &id) == TIR_MANQUE && id == AUCUN_NAVIRE);
    VERIFIER(b, tir_effectuer(&g, f, cc("B1"), &id) == TIR_DEJA_JOUE);
    VERIFIER(b, tir_effectuer(&g, f, coord_creer(10, 0), &id) == TIR_HORS_GRILLE);
    VERIFIER(b, tir_effectuer(&g, f, cc("A1"), &id) == TIR_TOUCHE && id == 0);
    VERIFIER(b, tir_vue_case(&g, f, cc("A1")) == VUE_TOUCHE);
    VERIFIER(b, tir_effectuer(&g, f, cc("A2"), &id) == TIR_COULE);
    VERIFIER(b, tir_vue_case(&g, f, cc("A1")) == VUE_COULE && flotte_est_detruite(f));
    VERIFIER(b, tir_annuler(&g, f, cc("A2")) && f->tete->touches == 1 && !flotte_est_detruite(f));
    VERIFIER(b, tir_vue_case(&g, f, cc("A1")) == VUE_TOUCHE);
    VERIFIER(b, !tir_annuler(&g, f, cc("J10")));                    /* jamais visée */
    flotte_detruire(f);
}

static void tester_file(Bilan *b)
{
    FileEntiers *f = file_creer();
    int v = 0;

    VERIFIER(b, f != NULL && file_est_vide(f) && !file_defiler(f, &v));
    file_enfiler(f, 1);
    file_enfiler(f, 2);
    file_enfiler(f, 3);
    VERIFIER(b, file_taille(f) == 3 && file_contient(f, 2) && !file_contient(f, 9));
    VERIFIER(b, file_defiler(f, &v) && v == 1);                     /* premier entré, premier sorti */
    file_tourner(f);                                                /* [2,3] -> [3,2] */
    VERIFIER(b, file_tete(f, &v) && v == 3 && file_taille(f) == 2);
    VERIFIER(b, file_defiler(f, &v) && v == 3 && file_defiler(f, &v) && v == 2);
    VERIFIER(b, file_est_vide(f));
    file_enfiler(f, 5);
    file_tourner(f);                                                /* un seul élément */
    VERIFIER(b, file_tete(f, &v) && v == 5);
    file_vider(f);
    VERIFIER(b, file_est_vide(f) && file_taille(f) == 0);
    file_detruire(f);
}

static void tester_pile(Bilan *b)
{
    Historique *h = historique_creer();
    Coup coup;
    Coup tab[3];
    int i;

    VERIFIER(b, h != NULL && historique_est_vide(h) && !historique_depiler(h, &coup));
    for (i = 0; i < 3; i++) {
        coup.joueur = i % 2;
        coup.cible = coord_creer(i, i);
        coup.resultat = TIR_MANQUE;
        coup.id_navire = AUCUN_NAVIRE;
        historique_empiler(h, &coup);
    }
    VERIFIER(b, historique_taille(h) == 3);
    VERIFIER(b, historique_sommet(h, &coup) && coup.cible.ligne == 2);     /* dernier entré */
    VERIFIER(b, historique_derniers(h, tab, 2) == 2 && tab[0].cible.ligne == 2 && tab[1].cible.ligne == 1);
    VERIFIER(b, historique_vers_tableau(h, tab, 3) == 3 && tab[0].cible.ligne == 0 && tab[2].cible.ligne == 2);
    VERIFIER(b, historique_vers_tableau(h, tab, 2) == 0);                    /* tableau trop petit */
    VERIFIER(b, historique_depiler(h, &coup) && coup.cible.ligne == 2 && historique_taille(h) == 2);
    historique_detruire(h);
}

static void tester_abr(Bilan *b)
{
    static const char *const NOMS[] = { "Mia", "Bob", "Zed", "alice", "Lou" };
    ArbreScores *a = scores_creer(TRI_PAR_NOM);
    ArbreScores *classement;
    ArbreScores *relu = NULL;
    const ProfilJoueur *tab[10];
    ProfilJoueur p;
    FILE *f;
    int ligne;
    int i;

    for (i = 0; i < 5; i++) {
        copier_chaine(p.nom, sizeof p.nom, NOMS[i]);
        p.parties = 2;
        p.victoires = 1;
        p.meilleur_score = 100 * (i + 1);
        p.total_tirs = 100;
        p.total_touches = 30;
        VERIFIER(b, scores_inserer(a, &p) == SCORES_OK);
    }
    copier_chaine(p.nom, sizeof p.nom, "MIA");
    VERIFIER(b, scores_inserer(a, &p) == SCORES_DOUBLON);      /* doublon, casse ignorée */
    VERIFIER(b, scores_taille(a) == 5 && scores_hauteur(a) == 3);
    VERIFIER(b, scores_chercher(a, "ALICE") != NULL && scores_chercher(a, "Inconnu") == NULL);

    /* Parcours infixe de l'arbre par nom = ordre alphabétique. */
    VERIFIER(b, scores_vers_tableau(a, tab, 10) == 5 && strcmp(tab[0]->nom, "alice") == 0
                && strcmp(tab[4]->nom, "Zed") == 0);

    /* Enregistrement de résultats : création puis mise à jour d'un profil. */
    VERIFIER(b, scores_enregistrer_resultat(a, "Leo", 1, 1500, 40, 17) == SCORES_OK);
    VERIFIER(b, scores_enregistrer_resultat(a, "leo", 0, 90, 60, 9) == SCORES_OK);
    VERIFIER(b, scores_chercher(a, "Leo")->parties == 2 && scores_chercher(a, "Leo")->victoires == 1
                && scores_chercher(a, "Leo")->meilleur_score == 1500);
    VERIFIER(b, scores_enregistrer_resultat(a, "Leo", 0, 10, 5, 9) == SCORES_ERREUR_FORMAT);

    /* Classement : tri par ABR sur le meilleur score décroissant. */
    classement = scores_classement(a);
    VERIFIER(b, classement != NULL && scores_vers_tableau(classement, tab, 10) == 6);
    VERIFIER(b, strcmp(tab[0]->nom, "Leo") == 0 && tab[1]->meilleur_score == 500
                && tab[5]->meilleur_score == 100);
    scores_detruire(classement);

    /* Fichier : aller-retour en parcours préfixe -> même arbre, même hauteur. */
    VERIFIER(b, scores_sauvegarder(a, FICHIER_TMP) == SCORES_OK);
    VERIFIER(b, scores_charger(FICHIER_TMP, &relu, &ligne) == SCORES_OK && relu != NULL);
    VERIFIER(b, scores_taille(relu) == 6 && scores_hauteur(relu) == scores_hauteur(a));
    scores_detruire(relu);

    /* Fichiers invalides : jamais de crash, jamais d'arbre partiel. */
    VERIFIER(b, scores_charger("tests/donnees/scores_corrompu.txt", &relu, &ligne) == SCORES_ERREUR_FORMAT
                && relu == NULL && ligne == 5);
    VERIFIER(b, scores_charger("tests/donnees/scores_doublon.txt", &relu, &ligne) == SCORES_DOUBLON
                && relu == NULL);
    VERIFIER(b, scores_charger("tests/fichier_absent.txt", &relu, &ligne) == SCORES_FICHIER_ABSENT
                && relu != NULL && scores_taille(relu) == 0);
    scores_detruire(relu);
    f = fopen(FICHIER_TMP, "w");
    if (f != NULL) {
        fprintf(f, "BATAILLE_NAVALE_SCORES v1\njoueurs 2\nAlice 1 1 1000 20 17\n");   /* tronqué */
        fclose(f);
    }
    VERIFIER(b, scores_charger(FICHIER_TMP, &relu, &ligne) == SCORES_ERREUR_FORMAT && relu == NULL);
    VERIFIER(b, scores_charger("donnees_test/scores.txt", &relu, &ligne) == SCORES_OK
                && scores_taille(relu) == 9 && scores_hauteur(relu) == 4);
    scores_detruire(relu);
    scores_detruire(a);
    remove(FICHIER_TMP);
}

static void tester_partie(Bilan *b)
{
    ConfigFlotte config;
    Partie *p;
    Coup coup;
    int gagnant = -1;
    int l;
    int c;
    int fini;

    config_flotte_classique(&config);
    VERIFIER(b, partie_creer(MODE_DEUX_JOUEURS, IA_AUCUNE, "Alice", "alice") == NULL);  /* même nom */
    VERIFIER(b, partie_creer(MODE_DEUX_JOUEURS, IA_AUCUNE, "Ordinateur", "Bob") == NULL);
    VERIFIER(b, partie_creer(MODE_CONTRE_IA, IA_AUCUNE, "Alice", NULL) == NULL);         /* niveau */
    VERIFIER(b, partie_creer(MODE_CONTRE_IA, IA_FACILE, "a b", NULL) == NULL);          /* nom */

    /* Pas de tir avant le placement. */
    p = partie_creer(MODE_CONTRE_IA, IA_MOYEN, "Alice", NULL);
    VERIFIER(b, p != NULL && partie_remplir_flottes(p, &config) == FLOTTE_OK);
    VERIFIER(b, partie_jouer_coup(p, cc("A1"), NULL) == TIR_IMPOSSIBLE);
    partie_detruire(p);

    /* Alternance des tours (file) et annulation (pile). */
    p = partie_prete(MODE_CONTRE_IA, IA_MOYEN);
    VERIFIER(b, p != NULL && partie_est_prete(p) && partie_joueur_courant(p) == 0);
    VERIFIER(b, partie_annuler_tour(p) == 0);                       /* rien à annuler */
    VERIFIER(b, partie_jouer_coup(p, cc("A1"), &coup) >= TIR_MANQUE && partie_joueur_courant(p) == 1);
    VERIFIER(b, partie_jouer_coup(p, cc("A1"), &coup) >= TIR_MANQUE && partie_joueur_courant(p) == 0);
    VERIFIER(b, partie_jouer_coup(p, cc("A1"), &coup) == TIR_DEJA_JOUE && partie_joueur_courant(p) == 0);
    VERIFIER(b, partie_numero_tour(p) == 2 && p->joueurs[0].nb_tirs == 1);
    VERIFIER(b, partie_annuler_tour(p) == 2 && historique_est_vide(p->historique));
    VERIFIER(b, partie_joueur_courant(p) == 0 && p->joueurs[0].nb_tirs == 0 && p->nb_annulations == 1);
    VERIFIER(b, !grille_a_recu_tir(&p->joueurs[1].grille, cc("A1")));

    /* Partie jouée jusqu'au bout : chacun tire sur toutes les cases dans l'ordre. */
    fini = 0;
    for (l = 0; l < TAILLE_GRILLE && !fini; l++) {
        for (c = 0; c < TAILLE_GRILLE && !fini; c++) {
            partie_jouer_coup(p, coord_creer(l, c), NULL);
            if (!partie_est_terminee(p, NULL)) {
                partie_jouer_coup(p, coord_creer(l, c), NULL);
            }
            fini = partie_est_terminee(p, &gagnant);
        }
    }
    VERIFIER(b, fini && (gagnant == 0 || gagnant == 1));
    VERIFIER(b, partie_jouer_coup(p, cc("J10"), NULL) == TIR_IMPOSSIBLE);    /* après la fin */
    VERIFIER(b, partie_annuler_tour(p) == 0);
    VERIFIER(b, scores_calculer(p, gagnant) >= 1000 - 100);                   /* victoire */
    partie_detruire(p);

    /* À deux joueurs, l'annulation est refusée. */
    p = partie_prete(MODE_DEUX_JOUEURS, IA_AUCUNE);
    partie_jouer_coup(p, cc("A1"), NULL);
    partie_jouer_coup(p, cc("A1"), NULL);
    VERIFIER(b, p != NULL && partie_annuler_tour(p) == 0 && historique_taille(p->historique) == 2);
    partie_detruire(p);
}

/* Fait jouer l'IA seule contre une flotte aléatoire ; renvoie le nombre de tirs (-1 si erreur). */
static int partie_ia_seule(NiveauIA niveau)
{
    ConfigFlotte config;
    Grille g;
    Flotte *f = flotte_creer();
    IA *ia = ia_creer(niveau);
    Coordonnee c;
    ResultatTir r;
    int tirs = 0;

    config_flotte_classique(&config);
    grille_initialiser(&g);
    if (f == NULL || ia == NULL || flotte_remplir(f, &config) != FLOTTE_OK || !placement_aleatoire(&g, f)) {
        tirs = -1;
    }
    while (tirs >= 0 && !flotte_est_detruite(f)) {
        if (!ia_choisir_tir(ia, &g, f, &c)) {
            tirs = -1;
            break;
        }
        r = tir_effectuer(&g, f, c, NULL);
        if (r < TIR_MANQUE) {                  /* l'IA ne doit jamais tirer en double */
            tirs = -1;
            break;
        }
        ia_apprendre(ia, &g, f, c, r);
        tirs++;
    }
    ia_detruire(ia);
    flotte_detruire(f);
    return tirs;
}

static void tester_ia(Bilan *b)
{
    static const NiveauIA NIVEAUX[3] = { IA_FACILE, IA_MOYEN, IA_DIFFICILE };
    double moyennes[3];
    int total;
    int tirs;
    int erreurs;
    int n;
    int i;

    VERIFIER(b, ia_creer(IA_AUCUNE) == NULL);
    for (n = 0; n < 3; n++) {
        total = 0;
        erreurs = 0;
        for (i = 0; i < 100; i++) {
            tirs = partie_ia_seule(NIVEAUX[n]);
            if (tirs < 17 || tirs > TAILLE_GRILLE * TAILLE_GRILLE) {
                erreurs++;
            } else {
                total += tirs;
            }
        }
        VERIFIER(b, erreurs == 0);
        moyennes[n] = total / 100.0;
    }
    printf("  IA, tirs moyens pour couler la flotte (100 parties) : facile %.1f, moyen %.1f, difficile %.1f\n",
           moyennes[0], moyennes[1], moyennes[2]);
    VERIFIER(b, moyennes[2] < moyennes[1] && moyennes[1] < moyennes[0]);
}

static void tester_sauvegarde(Bilan *b)
{
    /* Sauvegarde valide de référence (même contenu que donnees_test/sauvegarde_1.txt). */
    static const char *const BASE[] = {
        "BATAILLE_NAVALE_SAUVEGARDE v1", "date 2026-12-07_14:30", "mode 1", "niveau 2",
        "annulations 0", "joueur 0 humain Alice", "joueur 1 ordinateur Ordinateur",
        "navires 0 5", "Porte-avions 5 A1 H", "Croiseur 4 C2 V", "Contre-torpilleur 3 E5 H",
        "Sous-marin 3 H8 V", "Torpilleur 2 J1 H",
        "navires 1 5", "Porte-avions 5 B6 V", "Croiseur 4 H1 H", "Contre-torpilleur 3 A9 V",
        "Sous-marin 3 E2 H", "Torpilleur 2 J9 H",
        "coups 6", "0 E5 manque", "1 C2 touche", "0 C6 touche", "1 D2 touche", "0 D6 touche",
        "1 B2 manque", "prochain 0", "FIN", NULL
    };
    char longue[300];
    Partie *p;
    Partie *relue = NULL;
    FILE *f;
    int ligne = 0;
    int i;

    /* Aller-retour : on sauvegarde une partie entamée et on la relit à l'identique. */
    p = partie_prete(MODE_CONTRE_IA, IA_DIFFICILE);
    for (i = 0; i < 15; i++) {
        partie_jouer_coup(p, coord_depuis_indice(i * 7 % 100), NULL);
    }
    p->nb_annulations = 2;
    VERIFIER(b, sauvegarde_ecrire(p, FICHIER_TMP) == SAUV_OK);
    VERIFIER(b, sauvegarde_charger(FICHIER_TMP, &relue, &ligne) == SAUV_OK && relue != NULL);
    if (relue != NULL) {
        VERIFIER(b, historique_taille(relue->historique) == historique_taille(p->historique));
        VERIFIER(b, partie_joueur_courant(relue) == partie_joueur_courant(p));
        VERIFIER(b, relue->nb_annulations == 2 && relue->niveau == IA_DIFFICILE);
        for (i = 0; i < NB_JOUEURS; i++) {
            VERIFIER(b, memcmp(&relue->joueurs[i].grille, &p->joueurs[i].grille, sizeof(Grille)) == 0);
            VERIFIER(b, relue->joueurs[i].nb_tirs == p->joueurs[i].nb_tirs
                        && relue->joueurs[i].nb_touches == p->joueurs[i].nb_touches);
        }
    }
    partie_detruire(relue);
    VERIFIER(b, sauvegarde_ecrire(p, "dossier/inexistant/sauvegarde.txt") == SAUV_ERREUR_ECRITURE);
    partie_detruire(p);

    /* Données de test fournies. */
    VERIFIER(b, sauvegarde_charger("donnees_test/sauvegarde_1.txt", &relue, &ligne) == SAUV_OK);
    VERIFIER(b, relue != NULL && historique_taille(relue->historique) == 6
                && relue->joueurs[0].nb_touches == 2 && partie_joueur_courant(relue) == 0);
    partie_detruire(relue);
    VERIFIER(b, sauvegarde_charger("donnees_test/sauvegarde_2.txt", &relue, &ligne) == SAUV_OK);
    VERIFIER(b, relue != NULL && relue->mode == MODE_DEUX_JOUEURS
                && flotte_nb_coules(relue->joueurs[1].flotte) == 4);
    if (relue != NULL) {
        VERIFIER(b, partie_jouer_coup(relue, cc("J10"), NULL) == TIR_COULE && partie_est_terminee(relue, &i) && i == 0);
        VERIFIER(b, sauvegarde_ecrire(relue, FICHIER_TMP) == SAUV_ERREUR_INCOHERENCE);   /* finie */
    }
    partie_detruire(relue);

    /* Variantes corrompues : chaque erreur est détectée, avec la bonne ligne. */
    ecrire_variante(BASE, -1, NULL, NULL);
    VERIFIER(b, charger_tmp() == SAUV_OK);
    ecrire_variante(BASE, 2, "mode 1    # 1 = contre l'ordinateur", NULL);   /* commentaire de fin */
    VERIFIER(b, charger_tmp() == SAUV_OK);
    ecrire_variante(BASE, 2, "mode #1", NULL);                            /* valeur commentée */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    ecrire_variante(BASE, 0, "BATAILLE_NAVALE_SAUVEGARDE v2", NULL);
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_VERSION);
    ecrire_variante(BASE, 27, NULL, NULL);                               /* sans FIN */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    ecrire_variante(BASE, -1, NULL, "texte en trop");
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    ecrire_variante(BASE, 17, "Sous-marin 3 B5 H", NULL);                /* chevauchement */
    VERIFIER(b, sauvegarde_charger(FICHIER_TMP, &relue, &ligne) == SAUV_ERREUR_INCOHERENCE
                && relue == NULL && ligne == 18);
    ecrire_variante(BASE, 18, "Torpilleur 2 J10 H", NULL);               /* dépasse */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 24, "0 C6 touche", NULL);                       /* tir en double */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 21, "1 C2 manque", NULL);                       /* résultat faux */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 22, "1 C6 touche", NULL);                       /* mauvais tour */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 26, "prochain 1", NULL);
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 3, "niveau 0", NULL);                           /* IA sans niveau */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 6, "joueur 1 humain Ordinateur", NULL);
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_INCOHERENCE);
    ecrire_variante(BASE, 19, "coups 7", NULL);                           /* un coup manque */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    ecrire_variante(BASE, 2, "mode 3", NULL);
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    memset(longue, 'x', sizeof longue - 1);
    longue[sizeof longue - 1] = '\0';
    ecrire_variante(BASE, 1, longue, NULL);                               /* ligne trop longue */
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);

    f = fopen(FICHIER_TMP, "wb");                                          /* octets quelconques */
    if (f != NULL) {
        for (i = 0; i < 500; i++) {
            fputc((i * 37 + 11) % 256, f);
        }
        fclose(f);
    }
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    f = fopen(FICHIER_TMP, "w");                                           /* fichier vide */
    if (f != NULL) {
        fclose(f);
    }
    VERIFIER(b, charger_tmp() == SAUV_ERREUR_FORMAT);
    VERIFIER(b, sauvegarde_charger("tests/fichier_absent.txt", &relue, &ligne) == SAUV_ERREUR_OUVERTURE);
    VERIFIER(b, sauvegarde_charger("tests/donnees/sauvegarde_tronquee.txt", &relue, &ligne)
                == SAUV_ERREUR_FORMAT);
    VERIFIER(b, sauvegarde_charger("tests/donnees/sauvegarde_incoherente.txt", &relue, &ligne)
                == SAUV_ERREUR_INCOHERENCE);
    VERIFIER(b, sauvegarde_charger("tests/donnees/sauvegarde_version.txt", &relue, &ligne)
                == SAUV_ERREUR_VERSION);
    VERIFIER(b, sauvegarde_charger("tests/donnees/sauvegarde_tir_double.txt", &relue, &ligne)
                == SAUV_ERREUR_INCOHERENCE);
    remove(FICHIER_TMP);
}

static void tester_config_flotte(Bilan *b)
{
    ConfigFlotte config;
    int ligne = 0;

    config_flotte_classique(&config);
    VERIFIER(b, config_flotte_charger("donnees_test/flotte.cfg", &config, &ligne) == CONFIG_OK
                && config.nombre == 5);
    VERIFIER(b, config_flotte_charger("tests/donnees/flotte_perso.cfg", &config, &ligne) == CONFIG_OK
                && config.nombre == 3 && config.types[0].taille == 4);
    VERIFIER(b, config_flotte_charger("tests/donnees/flotte_invalide.cfg", &config, &ligne)
                == CONFIG_ERREUR_FORMAT && ligne == 5 && config.nombre == 3);   /* inchangée */
    VERIFIER(b, config_flotte_charger("tests/absent.cfg", &config, &ligne) == CONFIG_FICHIER_ABSENT);
}

int main(void)
{
    Bilan bilan = { 0, 0 };

    alea_initialiser(2026);          /* graine fixe : tests reproductibles */
    printf("Tests unitaires\n");
    tester_utils(&bilan);
    tester_coordonnees(&bilan);
    tester_flotte_et_placement(&bilan);
    tester_tirs(&bilan);
    tester_file(&bilan);
    tester_pile(&bilan);
    tester_abr(&bilan);
    tester_partie(&bilan);
    tester_ia(&bilan);
    tester_sauvegarde(&bilan);
    tester_config_flotte(&bilan);
    printf("  %d vérifications, %d échec(s)\n", bilan.total, bilan.echecs);
    return bilan.echecs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
