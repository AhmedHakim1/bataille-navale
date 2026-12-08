/**
 * @file file_entiers.c
 * @brief File FIFO d'entiers en liste chaînée (tête = sortie, queue = entrée).
 *
 * Responsable : Membre B
 */
#include "file_entiers.h"

#include <stdlib.h>

FileEntiers *file_creer(void)
{
    FileEntiers *f = malloc(sizeof *f);

    if (f == NULL) {
        return NULL;
    }
    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
    return f;
}

void file_vider(FileEntiers *f)
{
    int ignore;

    if (f == NULL) {
        return;
    }
    while (file_defiler(f, &ignore)) {
        /* chaque défilement libère un maillon */
    }
}

void file_detruire(FileEntiers *f)
{
    if (f == NULL) {
        return;
    }
    file_vider(f);
    free(f);
}

int file_enfiler(FileEntiers *f, int valeur)
{
    NoeudFile *nouveau;

    if (f == NULL) {
        return 0;
    }
    nouveau = malloc(sizeof *nouveau);
    if (nouveau == NULL) {
        return 0;
    }
    nouveau->valeur = valeur;
    nouveau->suivant = NULL;
    if (f->queue == NULL) {          /* file vide : le maillon est à la fois tête et queue */
        f->tete = nouveau;
    } else {
        f->queue->suivant = nouveau;
    }
    f->queue = nouveau;
    f->taille++;
    return 1;
}

int file_defiler(FileEntiers *f, int *valeur)
{
    NoeudFile *ancien;

    if (f == NULL || f->tete == NULL) {
        return 0;
    }
    ancien = f->tete;
    if (valeur != NULL) {
        *valeur = ancien->valeur;
    }
    f->tete = ancien->suivant;
    if (f->tete == NULL) {
        f->queue = NULL;
    }
    free(ancien);
    f->taille--;
    return 1;
}

int file_tete(const FileEntiers *f, int *valeur)
{
    if (f == NULL || f->tete == NULL) {
        return 0;
    }
    if (valeur != NULL) {
        *valeur = f->tete->valeur;
    }
    return 1;
}

int file_est_vide(const FileEntiers *f)
{
    return f == NULL || f->tete == NULL;
}

int file_taille(const FileEntiers *f)
{
    return f == NULL ? 0 : f->taille;
}

int file_contient(const FileEntiers *f, int valeur)
{
    const NoeudFile *n;

    if (f == NULL) {
        return 0;
    }
    for (n = f->tete; n != NULL; n = n->suivant) {
        if (n->valeur == valeur) {
            return 1;
        }
    }
    return 0;
}

void file_tourner(FileEntiers *f)
{
    NoeudFile *premier;

    if (f == NULL || f->tete == NULL || f->tete == f->queue) {
        return;                      /* 0 ou 1 élément : rien à faire */
    }
    /* On décroche le maillon de tête et on le raccroche en queue : aucun malloc/free. */
    premier = f->tete;
    f->tete = premier->suivant;
    premier->suivant = NULL;
    f->queue->suivant = premier;
    f->queue = premier;
}
