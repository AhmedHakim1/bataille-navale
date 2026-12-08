/**
 * @file scores.c
 * @brief Profils des joueurs en ABR, classement par tri par ABR, fichier de scores.
 *
 * Responsable : Membre C
 */
#include "scores.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTETE_SCORES  "BATAILLE_NAVALE_SCORES"
#define VERSION_SCORES "v1"
#define TAILLE_LIGNE   128
#define MAX_JOUEURS    100000    /* borne de validation du fichier */

/* ======================================================================
 *  Arbre binaire de recherche
 * ====================================================================== */

ArbreScores *scores_creer(CritereTri critere)
{
    ArbreScores *a = malloc(sizeof *a);

    if (a == NULL) {
        return NULL;
    }
    a->racine = NULL;
    a->critere = critere;
    a->taille = 0;
    return a;
}

/* Parcours postfixe : on libère les deux sous-arbres avant le nœud lui-même. */
static void detruire_noeuds(NoeudScore *n)
{
    if (n == NULL) {
        return;
    }
    detruire_noeuds(n->gauche);
    detruire_noeuds(n->droite);
    free(n);
}

void scores_detruire(ArbreScores *a)
{
    if (a == NULL) {
        return;
    }
    detruire_noeuds(a->racine);
    free(a);
}

/* < 0 : x va à gauche de y ; > 0 : à droite ; 0 : même clé (doublon). */
static int comparer_profils(CritereTri critere, const ProfilJoueur *x, const ProfilJoueur *y)
{
    if (critere == TRI_PAR_SCORE) {
        /* Meilleur score décroissant, puis victoires décroissantes, puis nom :
           les noms étant uniques, deux profils ne sont jamais à égalité. */
        if (x->meilleur_score != y->meilleur_score) {
            return x->meilleur_score > y->meilleur_score ? -1 : 1;
        }
        if (x->victoires != y->victoires) {
            return x->victoires > y->victoires ? -1 : 1;
        }
    }
    return comparer_sans_casse(x->nom, y->nom);
}

CodeScores scores_inserer(ArbreScores *a, const ProfilJoueur *profil)
{
    NoeudScore *parent = NULL;
    NoeudScore *courant;
    NoeudScore *nouveau;
    int cmp = 0;

    if (a == NULL || profil == NULL) {
        return SCORES_ERREUR_FORMAT;
    }
    /* Descente depuis la racine jusqu'à une place libre, en O(hauteur). */
    courant = a->racine;
    while (courant != NULL) {
        cmp = comparer_profils(a->critere, profil, &courant->profil);
        if (cmp == 0) {
            return SCORES_DOUBLON;           /* clé déjà présente : refus */
        }
        parent = courant;
        courant = (cmp < 0) ? courant->gauche : courant->droite;
    }
    nouveau = malloc(sizeof *nouveau);
    if (nouveau == NULL) {
        return SCORES_ERREUR_MEMOIRE;
    }
    nouveau->profil = *profil;
    nouveau->gauche = NULL;
    nouveau->droite = NULL;
    if (parent == NULL) {
        a->racine = nouveau;                 /* arbre vide */
    } else if (cmp < 0) {
        parent->gauche = nouveau;
    } else {
        parent->droite = nouveau;
    }
    a->taille++;
    return SCORES_OK;
}

ProfilJoueur *scores_chercher(const ArbreScores *a, const char *nom)
{
    NoeudScore *n;
    int cmp;

    if (a == NULL || nom == NULL || a->critere != TRI_PAR_NOM) {
        return NULL;
    }
    n = a->racine;
    while (n != NULL) {
        cmp = comparer_sans_casse(nom, n->profil.nom);
        if (cmp == 0) {
            return &n->profil;
        }
        n = (cmp < 0) ? n->gauche : n->droite;
    }
    return NULL;
}

CodeScores scores_enregistrer_resultat(ArbreScores *a, const char *nom, int victoire,
                                       int score, int tirs, int touches)
{
    ProfilJoueur *profil;
    ProfilJoueur nouveau;

    if (a == NULL || a->critere != TRI_PAR_NOM || !nom_est_valide(nom)
        || score < 0 || tirs < 0 || touches < 0 || touches > tirs
        || tirs > TAILLE_GRILLE * TAILLE_GRILLE) {
        return SCORES_ERREUR_FORMAT;
    }
    if (score > SCORE_MAX) {
        score = SCORE_MAX;
    }
    profil = scores_chercher(a, nom);
    if (profil != NULL) {
        /* On ne modifie jamais la clé (le nom) d'un nœud : l'ordre de l'ABR reste valide. */
        if (profil->parties >= PARTIES_MAX) {
            return SCORES_OK;                /* profil saturé : on ne compte plus */
        }
        profil->parties++;
        if (victoire) {
            profil->victoires++;
        }
        if (score > profil->meilleur_score) {
            profil->meilleur_score = score;
        }
        profil->total_tirs += tirs;
        profil->total_touches += touches;
        return SCORES_OK;
    }
    copier_chaine(nouveau.nom, sizeof nouveau.nom, nom);
    nouveau.parties = 1;
    nouveau.victoires = victoire ? 1 : 0;
    nouveau.meilleur_score = score;
    nouveau.total_tirs = tirs;
    nouveau.total_touches = touches;
    return scores_inserer(a, &nouveau);
}

/* Copie chaque profil dans l'arbre de destination (parcours préfixe). */
static CodeScores copier_noeuds(ArbreScores *destination, const NoeudScore *n)
{
    CodeScores code;

    if (n == NULL) {
        return SCORES_OK;
    }
    code = scores_inserer(destination, &n->profil);
    if (code != SCORES_OK) {
        return code;
    }
    code = copier_noeuds(destination, n->gauche);
    if (code != SCORES_OK) {
        return code;
    }
    return copier_noeuds(destination, n->droite);
}

ArbreScores *scores_classement(const ArbreScores *par_nom)
{
    ArbreScores *classement;

    if (par_nom == NULL) {
        return NULL;
    }
    classement = scores_creer(TRI_PAR_SCORE);
    if (classement == NULL) {
        return NULL;
    }
    if (copier_noeuds(classement, par_nom->racine) != SCORES_OK) {
        scores_detruire(classement);
        return NULL;
    }
    return classement;
}

/* Parcours infixe (gauche, nœud, droite) : donne les profils dans l'ordre de l'arbre. */
static void parcours_infixe(const NoeudScore *n, const ProfilJoueur *tab[], int max, int *nombre)
{
    if (n == NULL || *nombre >= max) {
        return;
    }
    parcours_infixe(n->gauche, tab, max, nombre);
    if (*nombre < max) {
        tab[(*nombre)++] = &n->profil;
    }
    parcours_infixe(n->droite, tab, max, nombre);
}

int scores_vers_tableau(const ArbreScores *a, const ProfilJoueur *tab[], int max)
{
    int nombre = 0;

    if (a == NULL || tab == NULL || max <= 0) {
        return 0;
    }
    parcours_infixe(a->racine, tab, max, &nombre);
    return nombre;
}

int scores_taille(const ArbreScores *a)
{
    return a == NULL ? 0 : a->taille;
}

static int hauteur_noeud(const NoeudScore *n)
{
    int g;
    int d;

    if (n == NULL) {
        return 0;
    }
    g = hauteur_noeud(n->gauche);
    d = hauteur_noeud(n->droite);
    return 1 + (g > d ? g : d);
}

int scores_hauteur(const ArbreScores *a)
{
    return a == NULL ? 0 : hauteur_noeud(a->racine);
}

/* ======================================================================
 *  Fichier de scores
 * ====================================================================== */

/* Parcours préfixe (nœud, gauche, droite) : relu dans cet ordre, il redonne le même arbre. */
static int ecrire_prefixe(FILE *f, const NoeudScore *n)
{
    if (n == NULL) {
        return 1;
    }
    if (fprintf(f, "%s %d %d %d %d %d\n", n->profil.nom, n->profil.parties, n->profil.victoires,
                n->profil.meilleur_score, n->profil.total_tirs, n->profil.total_touches) < 0) {
        return 0;
    }
    return ecrire_prefixe(f, n->gauche) && ecrire_prefixe(f, n->droite);
}

CodeScores scores_sauvegarder(const ArbreScores *a, const char *chemin)
{
    char temporaire[TAILLE_LIGNE * 4];
    FILE *f;
    int ok;
    int n;

    if (a == NULL || chemin == NULL) {
        return SCORES_ERREUR_ECRITURE;
    }
    n = snprintf(temporaire, sizeof temporaire, "%s.tmp", chemin);
    if (n < 0 || (size_t)n >= sizeof temporaire) {
        return SCORES_ERREUR_ECRITURE;
    }
    f = fopen(temporaire, "w");
    if (f == NULL) {
        return SCORES_ERREUR_ECRITURE;
    }
    ok = fprintf(f, "# Bataille navale - profils des joueurs (ABR ecrit en parcours prefixe)\n") >= 0
      && fprintf(f, "%s %s\n", ENTETE_SCORES, VERSION_SCORES) >= 0
      && fprintf(f, "joueurs %d\n", a->taille) >= 0
      && fprintf(f, "# nom parties victoires meilleur_score total_tirs total_touches\n") >= 0
      && ecrire_prefixe(f, a->racine)
      && fprintf(f, "FIN\n") >= 0;
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (!ok || !fichier_remplacer(temporaire, chemin)) {
        remove(temporaire);
        return SCORES_ERREUR_ECRITURE;
    }
    return SCORES_OK;
}

/* Valide une ligne « nom parties victoires meilleur tirs touches ». */
static int lire_profil(char *jetons[], int nb_jetons, ProfilJoueur *p)
{
    if (nb_jetons != 6 || !nom_est_valide(jetons[0])
        || !convertir_entier(jetons[1], &p->parties)
        || !convertir_entier(jetons[2], &p->victoires)
        || !convertir_entier(jetons[3], &p->meilleur_score)
        || !convertir_entier(jetons[4], &p->total_tirs)
        || !convertir_entier(jetons[5], &p->total_touches)) {
        return 0;
    }
    /* Cohérence des statistiques (aucune valeur impossible n'est acceptée). */
    if (p->parties < 1 || p->parties > PARTIES_MAX
        || p->victoires < 0 || p->victoires > p->parties
        || p->meilleur_score < 0 || p->meilleur_score > SCORE_MAX
        || p->total_tirs < 0 || p->total_tirs > p->parties * TAILLE_GRILLE * TAILLE_GRILLE
        || p->total_touches < 0 || p->total_touches > p->total_tirs) {
        return 0;
    }
    copier_chaine(p->nom, sizeof p->nom, jetons[0]);
    return 1;
}

static CodeScores analyser_scores(FILE *f, ArbreScores *a, int *ligne)
{
    char tampon[TAILLE_LIGNE];
    char *jetons[MAX_JETONS];
    ProfilJoueur profil;
    CodeScores code;
    int nombre;
    int nb_jetons;
    int i;

    /* En-tête et version */
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK
        || decouper_ligne(tampon, jetons, MAX_JETONS) != 2 || strcmp(jetons[0], ENTETE_SCORES) != 0) {
        return SCORES_ERREUR_FORMAT;
    }
    if (strcmp(jetons[1], VERSION_SCORES) != 0) {
        return SCORES_ERREUR_VERSION;
    }
    /* Nombre de joueurs annoncé */
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK
        || decouper_ligne(tampon, jetons, MAX_JETONS) != 2 || strcmp(jetons[0], "joueurs") != 0
        || !convertir_entier(jetons[1], &nombre) || nombre < 0 || nombre > MAX_JOUEURS) {
        return SCORES_ERREUR_FORMAT;
    }
    /* Un profil par ligne, inséré dans l'ABR (un nom en double est refusé). */
    for (i = 0; i < nombre; i++) {
        if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK) {
            return SCORES_ERREUR_FORMAT;
        }
        nb_jetons = decouper_ligne(tampon, jetons, MAX_JETONS);
        if (!lire_profil(jetons, nb_jetons, &profil)) {
            return SCORES_ERREUR_FORMAT;
        }
        code = scores_inserer(a, &profil);
        if (code != SCORES_OK) {
            return code;
        }
    }
    /* FIN obligatoire (fichier tronqué sinon), puis plus rien. */
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK
        || decouper_ligne(tampon, jetons, MAX_JETONS) != 1 || strcmp(jetons[0], "FIN") != 0) {
        return SCORES_ERREUR_FORMAT;
    }
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_FIN) {
        return SCORES_ERREUR_FORMAT;
    }
    return SCORES_OK;
}

CodeScores scores_charger(const char *chemin, ArbreScores **resultat, int *ligne_erreur)
{
    ArbreScores *a;
    CodeScores code;
    FILE *f;
    int ligne = 0;

    if (resultat == NULL) {
        return SCORES_ERREUR_FORMAT;
    }
    *resultat = NULL;
    if (ligne_erreur != NULL) {
        *ligne_erreur = 0;
    }
    a = scores_creer(TRI_PAR_NOM);
    if (a == NULL) {
        return SCORES_ERREUR_MEMOIRE;
    }
    f = (chemin != NULL) ? fopen(chemin, "r") : NULL;
    if (f == NULL) {
        *resultat = a;                       /* premier lancement : classement vide */
        return SCORES_FICHIER_ABSENT;
    }
    code = analyser_scores(f, a, &ligne);
    fclose(f);
    if (code != SCORES_OK) {
        scores_detruire(a);                  /* rien de partiel n'est conservé */
        if (ligne_erreur != NULL) {
            *ligne_erreur = ligne;
        }
        return code;
    }
    *resultat = a;
    return SCORES_OK;
}

/* ======================================================================
 *  Calcul du score d'une partie
 * ====================================================================== */

int scores_calculer(const Partie *p, int joueur)
{
    const Joueur *j;
    int coefficient = 100;     /* en pourcentage : 100 = x1 */
    int gagnant = -1;
    int base;
    int score;

    if (p == NULL || joueur < 0 || joueur >= NB_JOUEURS) {
        return 0;
    }
    j = &p->joueurs[joueur];
    if (p->mode == MODE_CONTRE_IA) {
        if (p->niveau == IA_MOYEN) {
            coefficient = 150;
        } else if (p->niveau == IA_DIFFICILE) {
            coefficient = 200;
        }
    }
    if (partie_est_terminee(p, &gagnant) && gagnant == joueur) {
        base = 1000 + 10 * (TAILLE_GRILLE * TAILLE_GRILLE - j->nb_tirs);   /* moins de tirs = mieux */
    } else {
        base = 10 * j->nb_touches;
    }
    score = base * coefficient / 100 - PENALITE_ANNULATION * p->nb_annulations;
    return score < 0 ? 0 : score;
}

const char *scores_message(CodeScores code)
{
    switch (code) {
    case SCORES_OK:
        return "opération réussie";
    case SCORES_FICHIER_ABSENT:
        return "fichier de scores absent";
    case SCORES_DOUBLON:
        return "joueur présent en double";
    case SCORES_ERREUR_VERSION:
        return "version de format non prise en charge";
    case SCORES_ERREUR_FORMAT:
        return "format invalide ou fichier tronqué";
    case SCORES_ERREUR_ECRITURE:
        return "écriture impossible (le dossier de données existe-t-il ?)";
    case SCORES_ERREUR_MEMOIRE:
        return "mémoire insuffisante";
    }
    return "erreur inconnue";
}
