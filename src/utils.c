/**
 * @file utils.c
 * @brief Saisies sécurisées (fgets), traitement de chaînes, fichiers, aléatoire.
 *
 * Responsable : Membre A
 */
#include "utils.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================
 *  Lecture de lignes
 * ====================================================================== */

StatutLecture lire_ligne_flux(FILE *flux, char *tampon, size_t taille)
{
    size_t longueur;
    int c;

    if (flux == NULL || tampon == NULL || taille < 2 || taille > (size_t)INT_MAX) {
        return LECTURE_FIN;
    }
    if (fgets(tampon, (int)taille, flux) == NULL) {
        tampon[0] = '\0';
        return LECTURE_FIN;          /* EOF (Ctrl+D) ou erreur de lecture */
    }

    longueur = strlen(tampon);
    if (longueur == 0 || tampon[longueur - 1] != '\n') {
        /* Pas de '\n' : la ligne remplissait tout le tampon, ou c'était la
           dernière ligne d'un fichier. On regarde le caractère suivant. */
        c = fgetc(flux);
        if (c != '\n' && c != EOF) {
            /* Ligne trop longue : on jette la fin pour ne pas la relire
               comme une nouvelle saisie. */
            while (c != '\n' && c != EOF) {
                c = fgetc(flux);
            }
            tampon[0] = '\0';
            return LECTURE_TROP_LONGUE;
        }
    }

    /* Retire le '\n' final et l'éventuel '\r' (fichiers écrits sous Windows). */
    while (longueur > 0 && (tampon[longueur - 1] == '\n' || tampon[longueur - 1] == '\r')) {
        tampon[--longueur] = '\0';
    }
    return LECTURE_OK;
}

StatutLecture lire_ligne(char *tampon, size_t taille)
{
    return lire_ligne_flux(stdin, tampon, taille);
}

StatutLecture lire_ligne_donnees(FILE *flux, char *tampon, size_t taille, int *numero_ligne)
{
    StatutLecture statut;
    const char *p;
    char *commentaire;

    for (;;) {
        statut = lire_ligne_flux(flux, tampon, taille);
        if (statut != LECTURE_FIN && numero_ligne != NULL) {
            (*numero_ligne)++;
        }
        if (statut != LECTURE_OK) {
            return statut;
        }
        /* Un commentaire va du '#' à la fin de la ligne (aucune donnée ne contient '#'). */
        commentaire = strchr(tampon, '#');
        if (commentaire != NULL) {
            *commentaire = '\0';
        }
        p = tampon;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p != '\0') {
            return LECTURE_OK;       /* ligne utile : ni vide, ni entièrement commentée */
        }
    }
}

/* ======================================================================
 *  Saisies contrôlées
 * ====================================================================== */

int saisir_texte(const char *invite, char *tampon, size_t taille)
{
    StatutLecture statut;

    for (;;) {
        if (invite != NULL) {
            printf("%s", invite);
            fflush(stdout);          /* l'invite doit s'afficher avant la lecture */
        }
        statut = lire_ligne(tampon, taille);
        if (statut == LECTURE_FIN) {
            printf("\n");
            return 0;
        }
        if (statut == LECTURE_TROP_LONGUE) {
            printf("  [!] Saisie trop longue (%lu caractères maximum).\n",
                   (unsigned long)(taille - 1));
            continue;
        }
        supprimer_espaces(tampon);
        return 1;
    }
}

int saisir_entier(const char *invite, int min, int max, int *valeur)
{
    char tampon[TAILLE_SAISIE];
    int nombre;

    for (;;) {
        if (!saisir_texte(invite, tampon, sizeof tampon)) {
            return 0;
        }
        if (convertir_entier(tampon, &nombre) && nombre >= min && nombre <= max) {
            *valeur = nombre;
            return 1;
        }
        printf("  [!] Saisie invalide : entrez un nombre entre %d et %d.\n", min, max);
    }
}

int saisir_oui_non(const char *invite, int *reponse)
{
    char tampon[TAILLE_SAISIE];

    for (;;) {
        if (!saisir_texte(invite, tampon, sizeof tampon)) {
            return 0;
        }
        if (comparer_sans_casse(tampon, "o") == 0 || comparer_sans_casse(tampon, "oui") == 0) {
            *reponse = 1;
            return 1;
        }
        if (comparer_sans_casse(tampon, "n") == 0 || comparer_sans_casse(tampon, "non") == 0) {
            *reponse = 0;
            return 1;
        }
        printf("  [!] Répondez par o (oui) ou n (non).\n");
    }
}

int saisir_nom(const char *invite, char *nom, size_t taille)
{
    char tampon[TAILLE_SAISIE];

    for (;;) {
        if (!saisir_texte(invite, tampon, sizeof tampon)) {
            return 0;
        }
        if (nom_est_valide(tampon) && copier_chaine(nom, taille, tampon)) {
            return 1;
        }
        printf("  [!] Nom invalide : 1 à %d caractères parmi les lettres sans accent,"
               " les chiffres, '-' et '_'.\n", TAILLE_NOM - 1);
    }
}

int attendre_entree(const char *message)
{
    char tampon[TAILLE_SAISIE];
    StatutLecture statut;

    printf("%s", message != NULL ? message : "Appuyez sur Entrée pour continuer...");
    fflush(stdout);
    statut = lire_ligne(tampon, sizeof tampon);
    if (statut == LECTURE_FIN) {
        printf("\n");
        return 0;
    }
    return 1;                        /* le contenu tapé est ignoré */
}

/* ======================================================================
 *  Traitement de chaînes
 * ====================================================================== */

char *supprimer_espaces(char *texte)
{
    size_t debut = 0;
    size_t longueur;

    if (texte == NULL) {
        return NULL;
    }
    while (texte[debut] != '\0' && isspace((unsigned char)texte[debut])) {
        debut++;
    }
    longueur = strlen(texte + debut);
    memmove(texte, texte + debut, longueur + 1);     /* +1 : copie aussi le '\0' */
    while (longueur > 0 && isspace((unsigned char)texte[longueur - 1])) {
        texte[--longueur] = '\0';
    }
    return texte;
}

int convertir_entier(const char *texte, int *valeur)
{
    char *fin;
    long nombre;

    if (texte == NULL || valeur == NULL || *texte == '\0') {
        return 0;
    }
    errno = 0;
    nombre = strtol(texte, &fin, 10);
    /* Refus si rien n'a été lu, s'il reste des caractères ou en cas de débordement. */
    if (fin == texte || *fin != '\0' || errno == ERANGE || nombre < INT_MIN || nombre > INT_MAX) {
        return 0;
    }
    *valeur = (int)nombre;
    return 1;
}

int comparer_sans_casse(const char *a, const char *b)
{
    int ca;
    int cb;

    do {
        ca = tolower((unsigned char)*a++);
        cb = tolower((unsigned char)*b++);
    } while (ca == cb && ca != '\0');
    return ca - cb;
}

int nom_est_valide(const char *nom)
{
    size_t i;
    size_t longueur;

    if (nom == NULL) {
        return 0;
    }
    longueur = strlen(nom);
    if (longueur == 0 || longueur > TAILLE_NOM - 1) {
        return 0;
    }
    for (i = 0; i < longueur; i++) {
        unsigned char c = (unsigned char)nom[i];
        if (!isalnum(c) && c != '-' && c != '_') {
            return 0;
        }
    }
    return 1;
}

int copier_chaine(char *destination, size_t taille, const char *source)
{
    size_t longueur;

    if (destination == NULL || taille == 0 || source == NULL) {
        return 0;
    }
    longueur = strlen(source);
    if (longueur >= taille) {
        memcpy(destination, source, taille - 1);    /* copie tronquée mais terminée */
        destination[taille - 1] = '\0';
        return 0;
    }
    memcpy(destination, source, longueur + 1);
    return 1;
}

int decouper_ligne(char *ligne, char *jetons[], int max_jetons)
{
    int nombre = 0;
    char *p = ligne;

    while (*p != '\0') {
        while (*p == ' ' || *p == '\t') {            /* saute les séparateurs */
            p++;
        }
        if (*p == '\0') {
            break;
        }
        if (nombre == max_jetons) {
            return -1;                               /* trop de mots sur la ligne */
        }
        jetons[nombre++] = p;
        while (*p != '\0' && *p != ' ' && *p != '\t') {
            p++;
        }
        if (*p != '\0') {
            *p = '\0';                               /* termine le mot sur place */
            p++;
        }
    }
    return nombre;
}

/* ======================================================================
 *  Fichiers
 * ====================================================================== */

int fichier_remplacer(const char *source, const char *destination)
{
    if (rename(source, destination) == 0) {
        return 1;
    }
    /* Sous Windows, rename échoue si la destination existe : on la supprime d'abord. */
    remove(destination);
    return rename(source, destination) == 0;
}

int fichier_existe(const char *chemin)
{
    FILE *f = fopen(chemin, "r");

    if (f == NULL) {
        return 0;
    }
    fclose(f);
    return 1;
}

/* ======================================================================
 *  Aléatoire
 * ====================================================================== */

void alea_initialiser(unsigned int graine)
{
    srand(graine);
}

int alea_entier(int min, int max)
{
    double r;

    if (max <= min) {
        return min;
    }
    /* Division plutôt que modulo : répartition plus uniforme. */
    r = (double)rand() / ((double)RAND_MAX + 1.0);
    return min + (int)(r * (double)(max - min + 1));
}
