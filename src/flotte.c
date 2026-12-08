/**
 * @file flotte.c
 * @brief Flotte en liste chaînée et composition configurable (flotte.cfg).
 *
 * Responsable : Membre A
 */
#include "flotte.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

#define ENTETE_FLOTTE  "FLOTTE"
#define VERSION_FLOTTE "v1"
#define TAILLE_LIGNE   128

/* Flotte classique : constante (et non variable globale modifiable). */
static const TypeNavire FLOTTE_CLASSIQUE[] = {
    { "Porte-avions",      5 },
    { "Croiseur",          4 },
    { "Contre-torpilleur", 3 },
    { "Sous-marin",        3 },
    { "Torpilleur",        2 }
};

/* ======================================================================
 *  Configuration
 * ====================================================================== */

void config_flotte_classique(ConfigFlotte *config)
{
    size_t i;
    size_t nombre = sizeof FLOTTE_CLASSIQUE / sizeof FLOTTE_CLASSIQUE[0];

    config->nombre = 0;
    for (i = 0; i < nombre; i++) {
        config_flotte_ajouter(config, FLOTTE_CLASSIQUE[i].nom, FLOTTE_CLASSIQUE[i].taille);
    }
}

int config_flotte_ajouter(ConfigFlotte *config, const char *nom, int taille)
{
    int i;
    int total = 0;

    if (config == NULL || config->nombre >= NB_MAX_NAVIRES) {
        return 0;
    }
    if (!nom_navire_est_valide(nom) || taille < TAILLE_MIN_NAVIRE || taille > TAILLE_MAX_NAVIRE) {
        return 0;
    }
    for (i = 0; i < config->nombre; i++) {
        if (comparer_sans_casse(config->types[i].nom, nom) == 0) {
            return 0;                                   /* nom en double */
        }
        total += config->types[i].taille;
    }
    if (total + taille > MAX_CASES_FLOTTE) {
        return 0;                                       /* flotte trop grande */
    }
    copier_chaine(config->types[config->nombre].nom, TAILLE_NOM_NAVIRE, nom);
    config->types[config->nombre].taille = taille;
    config->nombre++;
    return 1;
}

/* Analyse le fichier déjà ouvert ; renvoie 1 si toute la configuration est valide. */
static int analyser_config(FILE *f, ConfigFlotte *lue, int *ligne)
{
    char tampon[TAILLE_LIGNE];
    char *jetons[MAX_JETONS];
    int nb_jetons;
    int nombre;
    int taille;
    int i;

    /* En-tête et version */
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK
        || decouper_ligne(tampon, jetons, MAX_JETONS) != 2
        || strcmp(jetons[0], ENTETE_FLOTTE) != 0 || strcmp(jetons[1], VERSION_FLOTTE) != 0) {
        return 0;
    }
    /* Nombre de navires */
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK
        || decouper_ligne(tampon, jetons, MAX_JETONS) != 2
        || strcmp(jetons[0], "navires") != 0
        || !convertir_entier(jetons[1], &nombre) || nombre < 1 || nombre > NB_MAX_NAVIRES) {
        return 0;
    }
    /* Une ligne « nom taille » par navire */
    lue->nombre = 0;
    for (i = 0; i < nombre; i++) {
        if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK) {
            return 0;
        }
        nb_jetons = decouper_ligne(tampon, jetons, MAX_JETONS);
        if (nb_jetons != 2 || !convertir_entier(jetons[1], &taille)
            || !config_flotte_ajouter(lue, jetons[0], taille)) {
            return 0;
        }
    }
    /* Marqueur de fin, puis plus rien */
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_OK
        || decouper_ligne(tampon, jetons, MAX_JETONS) != 1 || strcmp(jetons[0], "FIN") != 0) {
        return 0;
    }
    if (lire_ligne_donnees(f, tampon, sizeof tampon, ligne) != LECTURE_FIN) {
        (*ligne)++;
        return 0;
    }
    return 1;
}

CodeConfig config_flotte_charger(const char *chemin, ConfigFlotte *config, int *ligne_erreur)
{
    FILE *f;
    ConfigFlotte lue;          /* on ne touche à *config qu'en cas de succès */
    int ligne = 0;
    int valide;

    if (ligne_erreur != NULL) {
        *ligne_erreur = 0;
    }
    f = fopen(chemin, "r");
    if (f == NULL) {
        return CONFIG_FICHIER_ABSENT;
    }
    valide = analyser_config(f, &lue, &ligne);
    fclose(f);
    if (!valide) {
        if (ligne_erreur != NULL) {
            *ligne_erreur = ligne;
        }
        return CONFIG_ERREUR_FORMAT;
    }
    *config = lue;
    return CONFIG_OK;
}

/* ======================================================================
 *  Liste chaînée
 * ====================================================================== */

Flotte *flotte_creer(void)
{
    Flotte *f = malloc(sizeof *f);

    if (f == NULL) {
        return NULL;
    }
    f->tete = NULL;
    f->queue = NULL;
    f->nombre = 0;
    return f;
}

void flotte_detruire(Flotte *f)
{
    Navire *courant;
    Navire *suivant;

    if (f == NULL) {
        return;
    }
    courant = f->tete;
    while (courant != NULL) {
        suivant = courant->suivant;      /* on mémorise le suivant AVANT de libérer */
        navire_detruire(courant);
        courant = suivant;
    }
    free(f);
}

CodeFlotte flotte_ajouter(Flotte *f, const char *nom, int taille)
{
    Navire *n;

    if (f == NULL || !nom_navire_est_valide(nom) || taille < TAILLE_MIN_NAVIRE
        || taille > TAILLE_MAX_NAVIRE) {
        return FLOTTE_INVALIDE;
    }
    if (f->nombre >= NB_MAX_NAVIRES || flotte_nb_cases(f) + taille > MAX_CASES_FLOTTE) {
        return FLOTTE_PLEINE;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (comparer_sans_casse(n->nom, nom) == 0) {
            return FLOTTE_DOUBLON;
        }
    }
    n = navire_creer(f->nombre, nom, taille);    /* id = position dans la liste */
    if (n == NULL) {
        return FLOTTE_ERREUR_MEMOIRE;
    }
    /* Ajout en queue en O(1) grâce au pointeur de queue. */
    if (f->queue == NULL) {
        f->tete = n;
    } else {
        f->queue->suivant = n;
    }
    f->queue = n;
    f->nombre++;
    return FLOTTE_OK;
}

CodeFlotte flotte_remplir(Flotte *f, const ConfigFlotte *config)
{
    int i;
    CodeFlotte code;

    if (f == NULL || config == NULL) {
        return FLOTTE_INVALIDE;
    }
    for (i = 0; i < config->nombre; i++) {
        code = flotte_ajouter(f, config->types[i].nom, config->types[i].taille);
        if (code != FLOTTE_OK) {
            return code;
        }
    }
    return FLOTTE_OK;
}

Navire *flotte_chercher(const Flotte *f, int id)
{
    Navire *n;

    if (f == NULL) {
        return NULL;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (n->id == id) {
            return n;
        }
    }
    return NULL;
}

int flotte_nb_coules(const Flotte *f)
{
    const Navire *n;
    int nombre = 0;

    if (f == NULL) {
        return 0;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (navire_est_coule(n)) {
            nombre++;
        }
    }
    return nombre;
}

int flotte_est_detruite(const Flotte *f)
{
    return f != NULL && f->nombre > 0 && flotte_nb_coules(f) == f->nombre;
}

int flotte_est_placee(const Flotte *f)
{
    const Navire *n;

    if (f == NULL || f->nombre == 0) {
        return 0;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (!n->est_place) {
            return 0;
        }
    }
    return 1;
}

int flotte_nb_cases(const Flotte *f)
{
    const Navire *n;
    int total = 0;

    if (f == NULL) {
        return 0;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        total += n->taille;
    }
    return total;
}

int flotte_meme_composition(const Flotte *a, const Flotte *b)
{
    const Navire *na;
    const Navire *nb;

    if (a == NULL || b == NULL || a->nombre != b->nombre) {
        return 0;
    }
    for (na = a->tete, nb = b->tete; na != NULL && nb != NULL; na = na->suivant, nb = nb->suivant) {
        if (na->taille != nb->taille || strcmp(na->nom, nb->nom) != 0) {
            return 0;
        }
    }
    return na == NULL && nb == NULL;
}

int flotte_tailles_restantes(const Flotte *f, int tailles[], int max)
{
    const Navire *n;
    int nombre = 0;

    if (f == NULL) {
        return 0;
    }
    for (n = f->tete; n != NULL && nombre < max; n = n->suivant) {
        if (!navire_est_coule(n)) {
            tailles[nombre++] = n->taille;
        }
    }
    return nombre;
}
