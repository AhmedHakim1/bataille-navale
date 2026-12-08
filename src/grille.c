/**
 * @file grille.c
 * @brief Grille 10x10 et conversions de coordonnées.
 *
 * Responsable : Membre A
 */
#include "grille.h"

#include <ctype.h>

void grille_initialiser(Grille *g)
{
    int l;
    int c;

    if (g == NULL) {
        return;
    }
    for (l = 0; l < TAILLE_GRILLE; l++) {
        for (c = 0; c < TAILLE_GRILLE; c++) {
            g->cases[l][c].etat = CASE_EAU;
            g->cases[l][c].id_navire = AUCUN_NAVIRE;
        }
    }
}

Coordonnee coord_creer(int ligne, int colonne)
{
    Coordonnee c;

    c.ligne = ligne;
    c.colonne = colonne;
    return c;
}

int coord_est_valide(Coordonnee c)
{
    return c.ligne >= 0 && c.ligne < TAILLE_GRILLE
        && c.colonne >= 0 && c.colonne < TAILLE_GRILLE;
}

Case *grille_case(Grille *g, Coordonnee c)
{
    if (g == NULL || !coord_est_valide(c)) {
        return NULL;
    }
    return &g->cases[c.ligne][c.colonne];
}

const Case *grille_case_const(const Grille *g, Coordonnee c)
{
    if (g == NULL || !coord_est_valide(c)) {
        return NULL;
    }
    return &g->cases[c.ligne][c.colonne];
}

int grille_a_recu_tir(const Grille *g, Coordonnee c)
{
    const Case *k = grille_case_const(g, c);

    return k != NULL && (k->etat == CASE_MANQUE || k->etat == CASE_TOUCHE);
}

int coord_depuis_texte(const char *texte, Coordonnee *c)
{
    const char *p = texte;
    Coordonnee resultat;
    int numero = 0;
    int nb_chiffres = 0;

    if (texte == NULL || c == NULL) {
        return 0;
    }
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    /* Une lettre (la ligne)... */
    if (!isalpha((unsigned char)*p)) {
        return 0;
    }
    resultat.ligne = toupper((unsigned char)*p) - 'A';
    p++;
    /* ...suivie de 1 ou 2 chiffres (la colonne, numérotée à partir de 1). */
    while (isdigit((unsigned char)*p)) {
        if (nb_chiffres == 2) {
            return 0;
        }
        numero = numero * 10 + (*p - '0');
        nb_chiffres++;
        p++;
    }
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (nb_chiffres == 0 || *p != '\0') {
        return 0;                       /* rien après la lettre, ou caractères en trop */
    }
    resultat.colonne = numero - 1;
    if (!coord_est_valide(resultat)) {
        return 0;                       /* ex. K5, A0 ou A11 */
    }
    *c = resultat;
    return 1;
}

void coord_vers_texte(Coordonnee c, char *texte, size_t taille)
{
    char tampon[TAILLE_TEXTE_COORD] = "??";
    int numero = c.colonne + 1;
    size_t i;

    if (texte == NULL || taille == 0) {
        return;
    }
    if (coord_est_valide(c)) {
        /* Construction directe : une lettre puis 1 ou 2 chiffres (TAILLE_GRILLE <= 26 et <= 99). */
        tampon[0] = (char)('A' + c.ligne);
        if (numero >= 10) {
            tampon[1] = (char)('0' + numero / 10);
            tampon[2] = (char)('0' + numero % 10);
            tampon[3] = '\0';
        } else {
            tampon[1] = (char)('0' + numero);
            tampon[2] = '\0';
        }
    }
    /* Copie bornée par la taille du tableau de destination. */
    for (i = 0; i + 1 < taille && tampon[i] != '\0'; i++) {
        texte[i] = tampon[i];
    }
    texte[i] = '\0';
}

int coord_vers_indice(Coordonnee c)
{
    return c.ligne * TAILLE_GRILLE + c.colonne;
}

Coordonnee coord_depuis_indice(int indice)
{
    return coord_creer(indice / TAILLE_GRILLE, indice % TAILLE_GRILLE);
}
