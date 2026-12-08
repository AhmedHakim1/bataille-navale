/**
 * @file sauvegarde.c
 * @brief Écriture et chargement validé des parties (format texte versionné v1).
 *
 * Responsable : Membre C
 *
 * Principe : le fichier ne contient que l'état minimal (joueurs, navires, coups).
 * Au chargement, les navires sont reposés avec placement_poser et chaque coup est
 * rejoué avec partie_jouer_coup : toutes les règles du jeu servent de validation.
 */
#include "sauvegarde.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "placement.h"
#include "utils.h"

#define ENTETE_SAUVEGARDE  "BATAILLE_NAVALE_SAUVEGARDE"
#define VERSION_SAUVEGARDE "v1"
#define TAILLE_LIGNE       128

/** Lecture d'un fichier ligne par ligne, découpée en mots. */
typedef struct {
    FILE *flux;
    char ligne[TAILLE_LIGNE];
    char *jetons[MAX_JETONS];
    int nb_jetons;
    int numero;              /* numéro de la dernière ligne lue (messages d'erreur) */
} Lecteur;

/* ======================================================================
 *  Outils de lecture
 * ====================================================================== */

/* Lit la ligne utile suivante. Renvoie le nombre de mots, -1 en fin de fichier,
   -2 si la ligne est trop longue ou contient trop de mots. */
static int lecteur_suivant(Lecteur *l)
{
    StatutLecture statut = lire_ligne_donnees(l->flux, l->ligne, sizeof l->ligne, &l->numero);

    l->nb_jetons = 0;
    if (statut == LECTURE_FIN) {
        return -1;
    }
    if (statut == LECTURE_TROP_LONGUE) {
        return -2;
    }
    l->nb_jetons = decouper_ligne(l->ligne, l->jetons, MAX_JETONS);
    if (l->nb_jetons < 0) {
        l->nb_jetons = 0;
        return -2;
    }
    return l->nb_jetons;
}

/* Lit une ligne « mot_cle valeur » dont la valeur est un entier de [min, max]. */
static int lire_entier_cle(Lecteur *l, const char *mot_cle, int min, int max, int *valeur)
{
    int v;

    if (lecteur_suivant(l) != 2 || strcmp(l->jetons[0], mot_cle) != 0) {
        return 0;
    }
    if (!convertir_entier(l->jetons[1], &v) || v < min || v > max) {
        return 0;
    }
    *valeur = v;
    return 1;
}

static const char *resultat_vers_texte(ResultatTir r)
{
    switch (r) {
    case TIR_MANQUE:
        return "manque";
    case TIR_TOUCHE:
        return "touche";
    case TIR_COULE:
        return "coule";
    default:
        return "?";
    }
}

static int resultat_depuis_texte(const char *texte, ResultatTir *r)
{
    if (strcmp(texte, "manque") == 0) {
        *r = TIR_MANQUE;
    } else if (strcmp(texte, "touche") == 0) {
        *r = TIR_TOUCHE;
    } else if (strcmp(texte, "coule") == 0) {
        *r = TIR_COULE;
    } else {
        return 0;
    }
    return 1;
}

/* Date au format AAAA-MM-JJ_HH:MM (un seul mot, donc facile à relire). */
static void date_actuelle(char *texte, size_t taille)
{
    time_t maintenant = time(NULL);
    struct tm *locale = (maintenant == (time_t)-1) ? NULL : localtime(&maintenant);

    if (locale == NULL || strftime(texte, taille, "%Y-%m-%d_%H:%M", locale) == 0) {
        copier_chaine(texte, taille, "inconnue");
    }
}

static int date_est_valide(const char *texte)
{
    size_t i;
    size_t longueur = strlen(texte);

    if (longueur == 0 || longueur >= TAILLE_DATE) {
        return 0;
    }
    for (i = 0; i < longueur; i++) {
        char c = texte[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == ':')) {
            return 0;
        }
    }
    return 1;
}

/* ======================================================================
 *  Écriture
 * ====================================================================== */

static CodeSauvegarde ecrire_contenu(FILE *f, const Partie *p)
{
    char date[TAILLE_DATE];
    char texte[TAILLE_TEXTE_COORD];
    const Navire *n;
    Coup *coups;
    int nb_coups;
    int i;
    int ok = 1;

    /* Les coups sont écrits dans l'ordre chronologique : on copie la pile dans un tableau. */
    nb_coups = historique_taille(p->historique);
    coups = malloc((size_t)(nb_coups > 0 ? nb_coups : 1) * sizeof *coups);
    if (coups == NULL) {
        return SAUV_ERREUR_MEMOIRE;
    }
    historique_vers_tableau(p->historique, coups, nb_coups);
    date_actuelle(date, sizeof date);

    /* « ok && ... » : dès qu'une écriture échoue, on n'essaie plus les suivantes. */
    ok = ok && fprintf(f, "# Bataille navale - sauvegarde de partie (format texte versionne)\n") >= 0;
    ok = ok && fprintf(f, "%s %s\n", ENTETE_SAUVEGARDE, VERSION_SAUVEGARDE) >= 0;
    ok = ok && fprintf(f, "date %s\n", date) >= 0;
    ok = ok && fprintf(f, "mode %d\n", (int)p->mode) >= 0;
    ok = ok && fprintf(f, "niveau %d\n", (int)p->niveau) >= 0;
    ok = ok && fprintf(f, "annulations %d\n", p->nb_annulations) >= 0;
    for (i = 0; i < NB_JOUEURS && ok; i++) {
        ok = fprintf(f, "joueur %d %s %s\n", i,
                     p->joueurs[i].est_ordinateur ? "ordinateur" : "humain", p->joueurs[i].nom) >= 0;
    }
    for (i = 0; i < NB_JOUEURS && ok; i++) {
        ok = fprintf(f, "navires %d %d\n", i, p->joueurs[i].flotte->nombre) >= 0;
        for (n = p->joueurs[i].flotte->tete; n != NULL && ok; n = n->suivant) {
            coord_vers_texte(n->origine, texte, sizeof texte);
            ok = fprintf(f, "%s %d %s %c\n", n->nom, n->taille, texte,
                         orientation_vers_caractere(n->orientation)) >= 0;
        }
    }
    ok = ok && fprintf(f, "coups %d\n", nb_coups) >= 0;
    for (i = 0; i < nb_coups && ok; i++) {
        coord_vers_texte(coups[i].cible, texte, sizeof texte);
        ok = fprintf(f, "%d %s %s\n", coups[i].joueur, texte, resultat_vers_texte(coups[i].resultat)) >= 0;
    }
    ok = ok && fprintf(f, "prochain %d\n", partie_joueur_courant(p)) >= 0;
    ok = ok && fprintf(f, "FIN\n") >= 0;

    free(coups);
    return ok ? SAUV_OK : SAUV_ERREUR_ECRITURE;
}

CodeSauvegarde sauvegarde_ecrire(const Partie *p, const char *chemin)
{
    char temporaire[TAILLE_CHEMIN + 8];
    CodeSauvegarde code;
    FILE *f;
    int n;

    if (p == NULL || chemin == NULL) {
        return SAUV_ERREUR_ECRITURE;
    }
    if (!partie_est_prete(p) || partie_est_terminee(p, NULL)) {
        return SAUV_ERREUR_INCOHERENCE;      /* on ne sauvegarde qu'une partie en cours */
    }
    n = snprintf(temporaire, sizeof temporaire, "%s.tmp", chemin);
    if (n < 0 || (size_t)n >= sizeof temporaire) {
        return SAUV_ERREUR_ECRITURE;
    }
    /* 1) écriture complète dans un fichier temporaire... */
    f = fopen(temporaire, "w");
    if (f == NULL) {
        return SAUV_ERREUR_ECRITURE;
    }
    code = ecrire_contenu(f, p);
    if (fclose(f) != 0 && code == SAUV_OK) {
        code = SAUV_ERREUR_ECRITURE;         /* fclose vide le tampon : il peut échouer */
    }
    /* 2) ...puis renommage : l'ancienne sauvegarde n'est remplacée que si tout a réussi. */
    if (code == SAUV_OK && !fichier_remplacer(temporaire, chemin)) {
        code = SAUV_ERREUR_ECRITURE;
    }
    if (code != SAUV_OK) {
        remove(temporaire);
    }
    return code;
}

/* ======================================================================
 *  Chargement
 * ====================================================================== */

/* Lit « navires <indice> <n> » puis n lignes « nom taille case orientation ». */
static CodeSauvegarde lire_flotte(Lecteur *l, Partie *p, int indice)
{
    Joueur *j = &p->joueurs[indice];
    Coordonnee origine;
    Orientation o;
    CodeFlotte code;
    int numero;
    int nombre;
    int taille;
    int k;

    if (lecteur_suivant(l) != 3 || strcmp(l->jetons[0], "navires") != 0
        || !convertir_entier(l->jetons[1], &numero) || numero != indice
        || !convertir_entier(l->jetons[2], &nombre) || nombre < 1 || nombre > NB_MAX_NAVIRES) {
        return SAUV_ERREUR_FORMAT;
    }
    for (k = 0; k < nombre; k++) {
        if (lecteur_suivant(l) != 4 || !convertir_entier(l->jetons[1], &taille)
            || !coord_depuis_texte(l->jetons[2], &origine)
            || strlen(l->jetons[3]) != 1 || !orientation_depuis_caractere(l->jetons[3][0], &o)) {
            return SAUV_ERREUR_FORMAT;
        }
        code = flotte_ajouter(j->flotte, l->jetons[0], taille);
        if (code == FLOTTE_ERREUR_MEMOIRE) {
            return SAUV_ERREUR_MEMOIRE;
        }
        if (code == FLOTTE_INVALIDE) {
            return SAUV_ERREUR_FORMAT;
        }
        if (code != FLOTTE_OK) {
            return SAUV_ERREUR_INCOHERENCE;  /* nom en double ou flotte trop grande */
        }
        /* Mêmes règles que pendant le jeu : pas de dépassement, pas de chevauchement. */
        if (placement_poser(&j->grille, j->flotte->queue, origine, o, NULL) != PLACEMENT_OK) {
            return SAUV_ERREUR_INCOHERENCE;
        }
    }
    return SAUV_OK;
}

/* Lit « joueur case resultat » et rejoue le coup avec le moteur du jeu. */
static CodeSauvegarde lire_coup(Lecteur *l, Partie *p)
{
    ResultatTir attendu;
    ResultatTir obtenu;
    Coordonnee cible;
    int joueur;

    if (lecteur_suivant(l) != 3
        || !convertir_entier(l->jetons[0], &joueur) || joueur < 0 || joueur >= NB_JOUEURS
        || !coord_depuis_texte(l->jetons[1], &cible)
        || !resultat_depuis_texte(l->jetons[2], &attendu)) {
        return SAUV_ERREUR_FORMAT;
    }
    if (partie_est_terminee(p, NULL) || joueur != partie_joueur_courant(p)) {
        return SAUV_ERREUR_INCOHERENCE;      /* coup après la fin, ou mauvais tour */
    }
    obtenu = partie_jouer_coup(p, cible, NULL);
    if (obtenu == TIR_IMPOSSIBLE) {
        return SAUV_ERREUR_MEMOIRE;          /* la partie est prête : seule la mémoire peut manquer */
    }
    if (obtenu != attendu) {
        return SAUV_ERREUR_INCOHERENCE;      /* tir en double, ou résultat faux */
    }
    return SAUV_OK;
}

/* Analyse tout le fichier. *sortie reçoit la partie dès sa création pour que
   l'appelant puisse la libérer si une erreur survient ensuite. */
static CodeSauvegarde analyser(Lecteur *l, Partie **sortie, char *date, size_t taille_date)
{
    char noms[NB_JOUEURS][TAILLE_NOM];
    int est_ordinateur[NB_JOUEURS];
    int mode, niveau, annulations, nb_coups, prochain, numero, i;
    CodeSauvegarde code;
    Partie *p;

    /* 1. En-tête et version */
    if (lecteur_suivant(l) != 2 || strcmp(l->jetons[0], ENTETE_SAUVEGARDE) != 0) {
        return SAUV_ERREUR_FORMAT;
    }
    if (strcmp(l->jetons[1], VERSION_SAUVEGARDE) != 0) {
        return SAUV_ERREUR_VERSION;
    }

    /* 2. Paramètres de la partie */
    if (lecteur_suivant(l) != 2 || strcmp(l->jetons[0], "date") != 0 || !date_est_valide(l->jetons[1])) {
        return SAUV_ERREUR_FORMAT;
    }
    copier_chaine(date, taille_date, l->jetons[1]);
    if (!lire_entier_cle(l, "mode", MODE_CONTRE_IA, MODE_DEUX_JOUEURS, &mode)
        || !lire_entier_cle(l, "niveau", IA_AUCUNE, IA_DIFFICILE, &niveau)) {
        return SAUV_ERREUR_FORMAT;
    }
    if ((mode == MODE_CONTRE_IA) != (niveau != IA_AUCUNE)) {
        return SAUV_ERREUR_INCOHERENCE;      /* niveau 1-3 contre l'IA, 0 à deux joueurs */
    }
    if (!lire_entier_cle(l, "annulations", 0, MAX_ANNULATIONS, &annulations)) {
        return SAUV_ERREUR_FORMAT;
    }
    if (mode == MODE_DEUX_JOUEURS && annulations != 0) {
        return SAUV_ERREUR_INCOHERENCE;      /* pas d'annulation à deux joueurs */
    }

    /* 3. Joueurs */
    for (i = 0; i < NB_JOUEURS; i++) {
        if (lecteur_suivant(l) != 4 || strcmp(l->jetons[0], "joueur") != 0
            || !convertir_entier(l->jetons[1], &numero) || numero != i
            || !nom_est_valide(l->jetons[3])) {
            return SAUV_ERREUR_FORMAT;
        }
        if (strcmp(l->jetons[2], "humain") == 0) {
            est_ordinateur[i] = 0;
        } else if (strcmp(l->jetons[2], "ordinateur") == 0) {
            est_ordinateur[i] = 1;
        } else {
            return SAUV_ERREUR_FORMAT;
        }
        copier_chaine(noms[i], sizeof noms[i], l->jetons[3]);
    }
    /* Types cohérents avec le mode, noms distincts, « Ordinateur » réservé à l'IA. */
    if (est_ordinateur[0] || est_ordinateur[1] != (mode == MODE_CONTRE_IA)
        || comparer_sans_casse(noms[0], noms[1]) == 0
        || (mode == MODE_CONTRE_IA && strcmp(noms[1], NOM_ORDINATEUR) != 0)
        || (mode == MODE_DEUX_JOUEURS && (comparer_sans_casse(noms[0], NOM_ORDINATEUR) == 0
                                         || comparer_sans_casse(noms[1], NOM_ORDINATEUR) == 0))) {
        return SAUV_ERREUR_INCOHERENCE;
    }

    /* 4. Création (tous les paramètres sont validés : un échec ne peut venir que de la mémoire) */
    p = partie_creer((ModeJeu)mode, (NiveauIA)niveau, noms[0], noms[1]);
    if (p == NULL) {
        return SAUV_ERREUR_MEMOIRE;
    }
    *sortie = p;
    p->nb_annulations = annulations;

    /* 5. Flottes, posées avec les règles du jeu */
    for (i = 0; i < NB_JOUEURS; i++) {
        code = lire_flotte(l, p, i);
        if (code != SAUV_OK) {
            return code;
        }
    }
    if (!flotte_meme_composition(p->joueurs[0].flotte, p->joueurs[1].flotte)) {
        return SAUV_ERREUR_INCOHERENCE;
    }

    /* 6. Coups rejoués un par un */
    if (!lire_entier_cle(l, "coups", 0, MAX_COUPS, &nb_coups)) {
        return SAUV_ERREUR_FORMAT;
    }
    for (i = 0; i < nb_coups; i++) {
        code = lire_coup(l, p);
        if (code != SAUV_OK) {
            return code;
        }
    }

    /* 7. Joueur courant : doit correspondre à la file des tours recalculée */
    if (!lire_entier_cle(l, "prochain", 0, NB_JOUEURS - 1, &prochain)) {
        return SAUV_ERREUR_FORMAT;
    }
    if (prochain != partie_joueur_courant(p) || partie_est_terminee(p, NULL)) {
        return SAUV_ERREUR_INCOHERENCE;      /* une partie terminée ne se reprend pas */
    }

    /* 8. Marqueur de fin (détecte un fichier tronqué), puis plus rien */
    if (lecteur_suivant(l) != 1 || strcmp(l->jetons[0], "FIN") != 0) {
        return SAUV_ERREUR_FORMAT;
    }
    if (lecteur_suivant(l) != -1) {
        return SAUV_ERREUR_FORMAT;
    }

    partie_synchroniser_ia(p);               /* l'IA retrouve ses cibles */
    return SAUV_OK;
}

static CodeSauvegarde charger_interne(const char *chemin, Partie **partie, int *ligne_erreur,
                                      char *date, size_t taille_date)
{
    Lecteur lecteur;
    Partie *p = NULL;
    CodeSauvegarde code;

    *partie = NULL;
    if (ligne_erreur != NULL) {
        *ligne_erreur = 0;
    }
    if (chemin == NULL) {
        return SAUV_ERREUR_OUVERTURE;
    }
    lecteur.flux = fopen(chemin, "r");
    if (lecteur.flux == NULL) {
        return SAUV_ERREUR_OUVERTURE;
    }
    lecteur.numero = 0;
    lecteur.nb_jetons = 0;

    code = analyser(&lecteur, &p, date, taille_date);
    fclose(lecteur.flux);                    /* lecture seule : rien à vérifier de plus */

    if (code != SAUV_OK) {
        if (ligne_erreur != NULL) {
            *ligne_erreur = lecteur.numero;
        }
        partie_detruire(p);                  /* libère une partie à moitié chargée */
        return code;
    }
    *partie = p;
    return SAUV_OK;
}

/* ======================================================================
 *  Interface publique
 * ====================================================================== */

int sauvegarde_chemin(const char *dossier, int emplacement, char *chemin, size_t taille)
{
    int n;

    if (dossier == NULL || chemin == NULL || emplacement < 1 || emplacement > NB_EMPLACEMENTS) {
        return 0;
    }
    n = snprintf(chemin, taille, "%s/sauvegarde_%d.txt", dossier, emplacement);
    return n >= 0 && (size_t)n < taille;
}

CodeSauvegarde sauvegarde_charger(const char *chemin, Partie **partie, int *ligne_erreur)
{
    char date[TAILLE_DATE];

    if (partie == NULL) {
        return SAUV_ERREUR_OUVERTURE;
    }
    return charger_interne(chemin, partie, ligne_erreur, date, sizeof date);
}

void sauvegarde_resumer(const char *chemin, ResumeSauvegarde *resume)
{
    Partie *p;
    int i;

    resume->etat = EMPLACEMENT_VIDE;
    resume->erreur = SAUV_OK;
    resume->ligne_erreur = 0;
    resume->date[0] = '\0';
    resume->mode = MODE_CONTRE_IA;
    resume->niveau = IA_AUCUNE;
    resume->nb_coups = 0;
    for (i = 0; i < NB_JOUEURS; i++) {
        resume->noms[i][0] = '\0';
    }
    if (chemin == NULL || !fichier_existe(chemin)) {
        return;
    }
    /* On charge vraiment le fichier : un emplacement « valide » est garanti reprenable. */
    resume->erreur = charger_interne(chemin, &p, &resume->ligne_erreur, resume->date, sizeof resume->date);
    if (resume->erreur != SAUV_OK) {
        resume->etat = EMPLACEMENT_ILLISIBLE;
        return;
    }
    resume->etat = EMPLACEMENT_VALIDE;
    resume->mode = p->mode;
    resume->niveau = p->niveau;
    resume->nb_coups = historique_taille(p->historique);
    for (i = 0; i < NB_JOUEURS; i++) {
        copier_chaine(resume->noms[i], TAILLE_NOM, p->joueurs[i].nom);
    }
    partie_detruire(p);
}

void sauvegarde_resumer_tous(const char *dossier, ResumeSauvegarde resumes[])
{
    char chemin[TAILLE_CHEMIN];
    int k;

    for (k = 1; k <= NB_EMPLACEMENTS; k++) {
        if (sauvegarde_chemin(dossier, k, chemin, sizeof chemin)) {
            sauvegarde_resumer(chemin, &resumes[k - 1]);
        } else {
            sauvegarde_resumer(NULL, &resumes[k - 1]);   /* chemin trop long : vu comme vide */
        }
    }
}

int sauvegarde_supprimer(const char *chemin)
{
    return chemin != NULL && remove(chemin) == 0;
}

const char *sauvegarde_message(CodeSauvegarde code)
{
    switch (code) {
    case SAUV_OK:
        return "opération réussie";
    case SAUV_ERREUR_OUVERTURE:
        return "fichier absent ou illisible";
    case SAUV_ERREUR_ECRITURE:
        return "écriture impossible (le dossier de données existe-t-il ?)";
    case SAUV_ERREUR_VERSION:
        return "version de format non prise en charge";
    case SAUV_ERREUR_FORMAT:
        return "format invalide ou fichier tronqué";
    case SAUV_ERREUR_INCOHERENCE:
        return "données incohérentes (chevauchement, tir en double, mauvais tour ou partie finie)";
    case SAUV_ERREUR_MEMOIRE:
        return "mémoire insuffisante";
    }
    return "erreur inconnue";
}
