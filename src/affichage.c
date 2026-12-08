/**
 * @file affichage.c
 * @brief Vue console : menus, grilles côte à côte, états des flottes, messages,
 *        emplacements de sauvegarde et classement. Ne modifie jamais le modèle.
 *
 * Responsable : Membre C
 */
#include "affichage.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "navire.h"

#define SYMBOLE_EAU     '.'
#define SYMBOLE_NAVIRE  '#'
#define SYMBOLE_MANQUE  'o'
#define SYMBOLE_TOUCHE  'X'
#define SYMBOLE_COULE   '@'

#define ECART_GRILLES       "      "                    /* espace entre deux grilles      */
#define LARGEUR_GRILLE      (3 + 3 * TAILLE_GRILLE)     /* " A " + 3 caractères par case  */
#define LARGEUR_NOM_NAVIRE  25
#define LARGEUR_STATUT      14
#define LIGNES_TRANSITION   40
#define TAILLE_TOP          10
#define MAX_JOURNAL         20
#define TAILLE_TEXTE        96

/** Une grille à dessiner, et si l'on doit masquer les navires intacts. */
typedef struct {
    const char *titre;
    const Grille *grille;
    const Flotte *flotte;
    int vue_publique;     /* 1 : grille de tirs (ce que l'adversaire sait) */
} GrilleAffichee;

/* ======================================================================
 *  Outils
 * ====================================================================== */

/* Nombre de caractères visibles d'un texte UTF-8 (les accents prennent 2 octets). */
static int largeur_affichee(const char *texte)
{
    const unsigned char *p;
    int largeur = 0;

    for (p = (const unsigned char *)texte; *p != '\0'; p++) {
        if ((*p & 0xC0) != 0x80) {          /* on ne compte pas les octets de continuation */
            largeur++;
        }
    }
    return largeur;
}

/* Affiche un texte puis le complète par des espaces jusqu'à @p largeur colonnes. */
static void afficher_colonne(const char *texte, int largeur)
{
    int n = largeur_affichee(texte);

    printf("%s", texte);
    while (n++ < largeur) {
        putchar(' ');
    }
}

static int pourcentage(int partie, int total)
{
    return total > 0 ? (100 * partie + total / 2) / total : 0;
}

/* Élision française : « la flotte d'Alice » mais « la flotte de Bob ». */
static int commence_par_voyelle(const char *nom)
{
    /* nom[0] testé d'abord : strchr trouverait aussi le '\0' final de "AEIOU".
       (Pas de Y : « de Yassine », « de Yanis ».) */
    return nom[0] != '\0' && strchr("AEIOU", toupper((unsigned char)nom[0])) != NULL;
}

static const char *de(const char *nom)
{
    return commence_par_voyelle(nom) ? "d'" : "de ";
}

static const char *de_majuscule(const char *nom)
{
    return commence_par_voyelle(nom) ? "D'" : "DE ";
}

static const char *texte_resultat(ResultatTir r)
{
    switch (r) {
    case TIR_MANQUE:
        return "manqué";
    case TIR_TOUCHE:
        return "touché";
    case TIR_COULE:
        return "coulé";
    default:
        return "?";
    }
}

void affichage_separateur(void)
{
    printf("  ----------------------------------------------------------------------\n");
}

void affichage_message(const char *message)
{
    printf("  %s\n", message);
}

void affichage_erreur(const char *message)
{
    printf("  [!] %s\n", message);
}

/* ======================================================================
 *  Grilles
 * ====================================================================== */

/* Symbole d'une case vue par son propriétaire (navires visibles). */
static char symbole_flotte(const Grille *g, const Flotte *f, Coordonnee c)
{
    const Case *k = grille_case_const(g, c);

    if (k == NULL) {
        return ' ';
    }
    switch (k->etat) {
    case CASE_EAU:
        return SYMBOLE_EAU;
    case CASE_NAVIRE:
        return SYMBOLE_NAVIRE;
    case CASE_MANQUE:
        return SYMBOLE_MANQUE;
    case CASE_TOUCHE:
        return navire_est_coule(flotte_chercher(f, k->id_navire)) ? SYMBOLE_COULE : SYMBOLE_TOUCHE;
    }
    return '?';
}

/* Symbole d'une case vue par l'adversaire (navires intacts cachés). */
static char symbole_tirs(const Grille *g, const Flotte *f, Coordonnee c)
{
    switch (tir_vue_case(g, f, c)) {
    case VUE_INCONNUE:
        return SYMBOLE_EAU;
    case VUE_MANQUE:
        return SYMBOLE_MANQUE;
    case VUE_TOUCHE:
        return SYMBOLE_TOUCHE;
    case VUE_COULE:
        return SYMBOLE_COULE;
    }
    return '?';
}

static void afficher_entete_colonnes(void)
{
    int c;

    printf("   ");
    for (c = 0; c < TAILLE_GRILLE; c++) {
        printf("%3d", c + 1);
    }
}

static void afficher_rangee(const GrilleAffichee *ga, int ligne)
{
    Coordonnee x;
    int c;

    printf(" %c ", 'A' + ligne);
    for (c = 0; c < TAILLE_GRILLE; c++) {
        x = coord_creer(ligne, c);
        printf("  %c", ga->vue_publique ? symbole_tirs(ga->grille, ga->flotte, x)
                                         : symbole_flotte(ga->grille, ga->flotte, x));
    }
}

/* Dessine 1 ou 2 grilles côte à côte, avec leurs titres. */
static void afficher_grilles(const GrilleAffichee grilles[], int nombre)
{
    int i;
    int l;

    printf("\n");
    for (i = 0; i < nombre; i++) {
        printf("   ");
        afficher_colonne(grilles[i].titre, LARGEUR_GRILLE - 3);
        if (i < nombre - 1) {
            printf(ECART_GRILLES);
        }
    }
    printf("\n");
    for (i = 0; i < nombre; i++) {
        afficher_entete_colonnes();
        if (i < nombre - 1) {
            printf(ECART_GRILLES);
        }
    }
    printf("\n");
    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (i = 0; i < nombre; i++) {
            afficher_rangee(&grilles[i], l);
            if (i < nombre - 1) {
                printf(ECART_GRILLES);
            }
        }
        printf("\n");
    }
}

static void afficher_legende(void)
{
    printf("   Légende : %c eau/inconnu   %c navire   %c manqué   %c touché   %c coulé\n",
           SYMBOLE_EAU, SYMBOLE_NAVIRE, SYMBOLE_MANQUE, SYMBOLE_TOUCHE, SYMBOLE_COULE);
}

/* ======================================================================
 *  Menus et textes fixes
 * ====================================================================== */

void affichage_titre(void)
{
    printf("\n");
    printf("  ======================================================================\n");
    printf("                    B A T A I L L E     N A V A L E\n");
    printf("  ======================================================================\n");
    printf("                               __|__\n");
    printf("                         __|__/_____\\__|__\n");
    printf("                    ____|_________________|____\n");
    printf("                    \\   o    o    o    o    o /\n");
    printf("           ~~~~~~~~~~\\_______________________/~~~~~~~~~~\n");
    printf("             ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
}

void affichage_menu_principal(void)
{
    printf("\n  MENU PRINCIPAL\n");
    printf("   1. Nouvelle partie contre l'ordinateur\n");
    printf("   2. Nouvelle partie à deux joueurs\n");
    printf("   3. Reprendre une partie sauvegardée\n");
    printf("   4. Classement des joueurs\n");
    printf("   5. Règles du jeu\n");
    printf("   0. Quitter\n");
}

void affichage_niveaux_ia(void)
{
    printf("\n  Niveaux de l'ordinateur :\n");
    printf("   1. Facile    : tire au hasard                                   (score x1)\n");
    printf("   2. Moyen     : au hasard, puis vise autour de chaque touché     (score x1,5)\n");
    printf("   3. Difficile : carte de probabilités des navires restants       (score x2)\n");
}

void affichage_aide_commandes(int annulation_permise)
{
    printf("\n  Pendant votre tour, tapez :\n");
    printf("   B7    pour tirer sur la case B7 (lettre A-J puis nombre 1-10)\n");
    printf("   S     pour sauvegarder la partie\n");
    if (annulation_permise) {
        printf("   Z     pour annuler votre dernier tir et la réponse de l'ordinateur (-%d points)\n",
               PENALITE_ANNULATION);
    } else {
        printf("   Z     (annulation indisponible à deux joueurs)\n");
    }
    printf("   L     pour voir le journal des derniers coups\n");
    printf("   Q     pour quitter et revenir au menu\n");
    printf("   ?     pour afficher cette aide\n");
}

void affichage_regles(const ConfigFlotte *config)
{
    int i;
    int total = 0;

    printf("\n");
    affichage_separateur();
    printf("  RÈGLES DU JEU\n");
    affichage_separateur();
    printf("  Chaque camp cache sa flotte sur une grille de %d x %d (lignes A-%c, colonnes 1-%d).\n",
           TAILLE_GRILLE, TAILLE_GRILLE, 'A' + TAILLE_GRILLE - 1, TAILLE_GRILLE);
    printf("  Placement : « B3 H » pose un navire à partir de B3 vers la droite, « B3 V » vers\n");
    printf("  le bas. Les navires ne doivent ni dépasser de la grille ni se chevaucher\n");
    printf("  (ils peuvent se toucher). Tapez « auto » pour placer le reste au hasard.\n");
    printf("  Les joueurs tirent chacun leur tour sur une case : manqué, touché ou coulé\n");
    printf("  (le nom du navire est annoncé quand il coule). On ne tire jamais deux fois\n");
    printf("  sur la même case. Le premier qui coule toute la flotte adverse gagne.\n");
    printf("  À deux joueurs, un écran de transition cache les grilles entre les tours.\n\n");

    for (i = 0; i < config->nombre; i++) {
        total += config->types[i].taille;
    }
    printf("  Flotte utilisée (%d navires, %d cases) :\n", config->nombre, total);
    for (i = 0; i < config->nombre; i++) {
        printf("   - %-20s %d cases\n", config->types[i].nom, config->types[i].taille);
    }
    printf("\n  Score d'une partie (classement) :\n");
    printf("   victoire : 1000 + 10 x (100 - nombre de tirs) ; défaite : 10 x nombre de touchés\n");
    printf("   multiplié par 1 (deux joueurs, IA facile), 1,5 (IA moyen) ou 2 (IA difficile),\n");
    printf("   moins %d points par annulation.\n", PENALITE_ANNULATION);
    affichage_aide_commandes(1);
}

/* ======================================================================
 *  Placement
 * ====================================================================== */

void affichage_grille_placement(const Grille *g, const Flotte *f, const char *nom_joueur)
{
    GrilleAffichee ga;
    char titre[TAILLE_TEXTE];
    char texte[TAILLE_TEXTE_COORD];
    const Navire *n;

    snprintf(titre, sizeof titre, "FLOTTE %s%s", de_majuscule(nom_joueur), nom_joueur);
    ga.titre = titre;
    ga.grille = g;
    ga.flotte = f;
    ga.vue_publique = 0;
    afficher_grilles(&ga, 1);

    printf("\n   Navires :\n");
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (n->est_place) {
            coord_vers_texte(n->origine, texte, sizeof texte);
            printf("   - %-20s %2d cases   placé en %s %c\n", n->nom, n->taille, texte,
                   orientation_vers_caractere(n->orientation));
        } else {
            printf("   - %-20s %2d cases   à placer\n", n->nom, n->taille);
        }
    }
}

void affichage_erreur_placement(CodePlacement code, const char *nom_obstacle)
{
    char message[TAILLE_TEXTE];

    switch (code) {
    case PLACEMENT_HORS_GRILLE:
        affichage_erreur("Le navire dépasse de la grille : changez de case ou d'orientation.");
        break;
    case PLACEMENT_CHEVAUCHEMENT:
        if (nom_obstacle != NULL) {
            snprintf(message, sizeof message, "Le navire chevaucherait votre %s.", nom_obstacle);
            affichage_erreur(message);
        } else {
            affichage_erreur("Le navire chevaucherait un autre navire.");
        }
        break;
    case PLACEMENT_DEJA_PLACE:
        affichage_erreur("Ce navire est déjà placé.");
        break;
    case PLACEMENT_INVALIDE:
        affichage_erreur("Position invalide.");
        break;
    case PLACEMENT_OK:
        break;
    }
}

/* ======================================================================
 *  Partie
 * ====================================================================== */

/* « intact », « touché 2/4 » ou « COULÉ » pour un navire de sa propre flotte. */
static void etat_navire(const Navire *n, char *texte, size_t taille)
{
    if (navire_est_coule(n)) {
        snprintf(texte, taille, "COULÉ");
    } else if (n->touches > 0) {
        snprintf(texte, taille, "touché %d/%d", n->touches, n->taille);
    } else {
        snprintf(texte, taille, "intact");
    }
}

/* Deux colonnes : sa flotte (état détaillé) et la flotte adverse (coulé ou non, seulement). */
static void afficher_etat_flottes(const Joueur *moi, const Joueur *adversaire)
{
    const Navire *a = moi->flotte->tete;
    const Navire *b = adversaire->flotte->tete;
    char texte[TAILLE_TEXTE];

    printf("\n   ");
    afficher_colonne("Votre flotte", LARGEUR_NOM_NAVIRE + LARGEUR_STATUT);
    printf("Flotte %s%s\n", de(adversaire->nom), adversaire->nom);
    while (a != NULL || b != NULL) {
        printf("   ");
        if (a != NULL) {
            snprintf(texte, sizeof texte, "%s (%d)", a->nom, a->taille);
            afficher_colonne(texte, LARGEUR_NOM_NAVIRE);
            etat_navire(a, texte, sizeof texte);
            afficher_colonne(texte, LARGEUR_STATUT);
            a = a->suivant;
        } else {
            afficher_colonne("", LARGEUR_NOM_NAVIRE + LARGEUR_STATUT);
        }
        if (b != NULL) {
            snprintf(texte, sizeof texte, "%s (%d)", b->nom, b->taille);
            afficher_colonne(texte, LARGEUR_NOM_NAVIRE);
            printf("%s", navire_est_coule(b) ? "COULÉ" : "en mer");
            b = b->suivant;
        }
        printf("\n");
    }
}

void affichage_plateau(const Partie *p, int joueur)
{
    const Joueur *moi;
    const Joueur *adversaire;
    GrilleAffichee grilles[2];
    char titre_flotte[TAILLE_TEXTE];
    char titre_tirs[TAILLE_TEXTE];

    if (p == NULL || joueur < 0 || joueur >= NB_JOUEURS) {
        return;
    }
    moi = &p->joueurs[joueur];
    adversaire = &p->joueurs[partie_adversaire(joueur)];

    printf("\n");
    affichage_separateur();
    printf("  Tour %d  |  %s contre %s", partie_numero_tour(p), moi->nom, adversaire->nom);
    if (p->mode == MODE_CONTRE_IA) {
        printf(" (niveau %s)", ia_nom_niveau(p->niveau));
    }
    printf("\n");
    affichage_separateur();

    snprintf(titre_flotte, sizeof titre_flotte, "VOTRE FLOTTE (%s)", moi->nom);
    snprintf(titre_tirs, sizeof titre_tirs, "VOS TIRS SUR %s", adversaire->nom);
    grilles[0].titre = titre_flotte;
    grilles[0].grille = &moi->grille;
    grilles[0].flotte = moi->flotte;
    grilles[0].vue_publique = 0;
    grilles[1].titre = titre_tirs;
    grilles[1].grille = &adversaire->grille;      /* la grille adverse, en vue masquée */
    grilles[1].flotte = adversaire->flotte;
    grilles[1].vue_publique = 1;
    afficher_grilles(grilles, 2);
    afficher_legende();

    afficher_etat_flottes(moi, adversaire);
    printf("\n   Vos tirs : %d   touchés : %d   précision : %d %%\n",
           moi->nb_tirs, moi->nb_touches, pourcentage(moi->nb_touches, moi->nb_tirs));
}

void affichage_tir_joue(const Partie *p, const Coup *coup)
{
    const Joueur *tireur = &p->joueurs[coup->joueur];
    const Joueur *cible = &p->joueurs[partie_adversaire(coup->joueur)];
    const Navire *n = flotte_chercher(cible->flotte, coup->id_navire);
    char texte[TAILLE_TEXTE_COORD];

    coord_vers_texte(coup->cible, texte, sizeof texte);
    switch (coup->resultat) {
    case TIR_MANQUE:
        printf("\n  >> %s tire en %s : manqué, dans l'eau.\n", tireur->nom, texte);
        break;
    case TIR_TOUCHE:
        printf("\n  >> %s tire en %s : TOUCHÉ !\n", tireur->nom, texte);
        break;
    case TIR_COULE:
        printf("\n  >> %s tire en %s : TOUCHÉ, COULÉ ! Le %s %s%s sombre.\n", tireur->nom, texte,
               n != NULL ? n->nom : "navire", de(cible->nom), cible->nom);
        break;
    default:
        break;
    }
}

void affichage_tir_subi(const Partie *p, const Coup *coup)
{
    const Joueur *tireur = &p->joueurs[coup->joueur];
    const Joueur *cible = &p->joueurs[partie_adversaire(coup->joueur)];
    const Navire *n = flotte_chercher(cible->flotte, coup->id_navire);
    char texte[TAILLE_TEXTE_COORD];

    coord_vers_texte(coup->cible, texte, sizeof texte);
    switch (coup->resultat) {
    case TIR_MANQUE:
        printf("  << %s a tiré en %s : manqué.\n", tireur->nom, texte);
        break;
    case TIR_TOUCHE:
        if (n != NULL) {
            printf("  << %s a tiré en %s : votre %s est touché (%d/%d).\n", tireur->nom, texte,
                   n->nom, n->touches, n->taille);
        }
        break;
    case TIR_COULE:
        if (n != NULL) {
            printf("  << %s a tiré en %s : votre %s est COULÉ !\n", tireur->nom, texte, n->nom);
        }
        break;
    default:
        break;
    }
}

void affichage_historique(const Partie *p, int nb_max)
{
    Coup coups[MAX_JOURNAL];
    char texte[TAILLE_TEXTE_COORD];
    int nombre;
    int total;
    int i;

    if (nb_max > MAX_JOURNAL) {
        nb_max = MAX_JOURNAL;
    }
    nombre = historique_derniers(p->historique, coups, nb_max);     /* lecture de la pile */
    total = historique_taille(p->historique);
    printf("\n  Journal des derniers coups (du plus récent au plus ancien) :\n");
    if (nombre == 0) {
        printf("   (aucun coup joué)\n");
    }
    for (i = 0; i < nombre; i++) {
        coord_vers_texte(coups[i].cible, texte, sizeof texte);
        printf("   %3d. %-15s -> %-3s : %s\n", total - i, p->joueurs[coups[i].joueur].nom, texte,
               texte_resultat(coups[i].resultat));
    }
    if (p->nb_annulations > 0) {
        printf("   Annulations utilisées : %d\n", p->nb_annulations);
    }
}

void affichage_fin_partie(const Partie *p, int gagnant)
{
    GrilleAffichee grilles[NB_JOUEURS];
    char titres[NB_JOUEURS][TAILLE_TEXTE];
    const Joueur *j;
    int i;

    printf("\n");
    affichage_separateur();
    printf("  FIN DE LA PARTIE : %s a coulé toute la flotte %s%s !\n", p->joueurs[gagnant].nom,
           de(p->joueurs[partie_adversaire(gagnant)].nom), p->joueurs[partie_adversaire(gagnant)].nom);
    affichage_separateur();

    for (i = 0; i < NB_JOUEURS; i++) {        /* les deux flottes sont dévoilées */
        snprintf(titres[i], sizeof titres[i], "FLOTTE %s%s", de_majuscule(p->joueurs[i].nom), p->joueurs[i].nom);
        grilles[i].titre = titres[i];
        grilles[i].grille = &p->joueurs[i].grille;
        grilles[i].flotte = p->joueurs[i].flotte;
        grilles[i].vue_publique = 0;
    }
    afficher_grilles(grilles, NB_JOUEURS);
    afficher_legende();

    printf("\n  Statistiques :\n");
    for (i = 0; i < NB_JOUEURS; i++) {
        j = &p->joueurs[i];
        printf("   %-15s tirs : %3d   touchés : %3d   précision : %3d %%   navires perdus : %d/%d\n",
               j->nom, j->nb_tirs, j->nb_touches, pourcentage(j->nb_touches, j->nb_tirs),
               flotte_nb_coules(j->flotte), j->flotte->nombre);
    }
    if (p->nb_annulations > 0) {
        printf("   Annulations utilisées : %d\n", p->nb_annulations);
    }
}

void affichage_ecran_transition(const char *nom_joueur)
{
    int i;

    for (i = 0; i < LIGNES_TRANSITION; i++) {     /* fait défiler l'écran précédent */
        putchar('\n');
    }
    affichage_separateur();
    printf("  Au tour %s%s. Les autres joueurs ne regardent pas l'écran !\n", de(nom_joueur), nom_joueur);
    affichage_separateur();
}

/* ======================================================================
 *  Sauvegardes
 * ====================================================================== */

void affichage_emplacements(const ResumeSauvegarde resumes[], int nombre)
{
    const ResumeSauvegarde *r;
    char date[TAILLE_DATE];
    char *souligne;
    int i;

    printf("\n  Emplacements de sauvegarde :\n");
    for (i = 0; i < nombre; i++) {
        r = &resumes[i];
        printf("   %d. ", i + 1);
        switch (r->etat) {
        case EMPLACEMENT_VIDE:
            printf("[vide]\n");
            break;
        case EMPLACEMENT_VALIDE:
            copier_chaine(date, sizeof date, r->date);
            souligne = strchr(date, '_');          /* 2026-12-07_14:30 -> 2026-12-07 14:30 */
            if (souligne != NULL) {
                *souligne = ' ';
            }
            if (r->mode == MODE_CONTRE_IA) {
                printf("%s contre %s (niveau %s)", r->noms[0], r->noms[1], ia_nom_niveau(r->niveau));
            } else {
                printf("%s contre %s (deux joueurs)", r->noms[0], r->noms[1]);
            }
            printf(" - tour %d - %s\n", r->nb_coups / NB_JOUEURS + 1, date);
            break;
        case EMPLACEMENT_ILLISIBLE:
            printf("[illisible] %s", sauvegarde_message(r->erreur));
            if (r->ligne_erreur > 0) {
                printf(" (ligne %d)", r->ligne_erreur);
            }
            printf("\n");
            break;
        }
    }
}

void affichage_erreur_sauvegarde(CodeSauvegarde code, int ligne)
{
    if (ligne > 0) {
        printf("  [!] Sauvegarde : %s (ligne %d).\n", sauvegarde_message(code), ligne);
    } else {
        printf("  [!] Sauvegarde : %s.\n", sauvegarde_message(code));
    }
}

/* ======================================================================
 *  Scores
 * ====================================================================== */

void affichage_score_partie(const char *nom, int score, const ProfilJoueur *profil)
{
    printf("  %s : %d points pour cette partie", nom, score);
    if (profil != NULL) {
        printf(" (meilleur score %d, %d victoire(s) en %d partie(s))",
               profil->meilleur_score, profil->victoires, profil->parties);
    }
    printf(".\n");
}

void affichage_classement(const ArbreScores *classement)
{
    const ProfilJoueur *top[TAILLE_TOP];
    int nombre;
    int i;

    printf("\n");
    affichage_separateur();
    printf("  CLASSEMENT DES JOUEURS (meilleur score)\n");
    affichage_separateur();
    nombre = scores_vers_tableau(classement, top, TAILLE_TOP);   /* parcours infixe */
    if (nombre == 0) {
        printf("   Aucun joueur enregistré pour l'instant.\n");
        return;
    }
    printf("   Rang  Joueur           Meilleur  Parties  Victoires  Précision\n");
    printf("   ----  ---------------  --------  -------  ---------  ---------\n");
    for (i = 0; i < nombre; i++) {
        printf("   %4d  %-15s  %8d  %7d  %9d  %7d %%\n", i + 1, top[i]->nom, top[i]->meilleur_score,
               top[i]->parties, top[i]->victoires,
               pourcentage(top[i]->total_touches, top[i]->total_tirs));
    }
    printf("\n   %d joueur(s) enregistré(s) ; arbre de classement de hauteur %d.\n",
           scores_taille(classement), scores_hauteur(classement));
}

void affichage_profil(const ProfilJoueur *profil)
{
    printf("\n  Profil %s%s\n", de(profil->nom), profil->nom);
    printf("   Parties jouées    : %d\n", profil->parties);
    printf("   Victoires         : %d (%d %%)\n", profil->victoires,
           pourcentage(profil->victoires, profil->parties));
    printf("   Meilleur score    : %d\n", profil->meilleur_score);
    printf("   Précision moyenne : %d %% (%d touchés sur %d tirs)\n",
           pourcentage(profil->total_touches, profil->total_tirs),
           profil->total_touches, profil->total_tirs);
}
