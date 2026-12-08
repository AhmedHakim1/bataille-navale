/**
 * @file tir.c
 * @brief Résolution d'un tir (manqué / touché / coulé), annulation et vue publique.
 *
 * Responsable : Membre B
 */
#include "tir.h"

#include <stddef.h>

ResultatTir tir_effectuer(Grille *g, Flotte *f, Coordonnee cible, int *id_navire)
{
    Case *k;
    Navire *n;

    if (id_navire != NULL) {
        *id_navire = AUCUN_NAVIRE;
    }
    if (g == NULL || f == NULL) {
        return TIR_IMPOSSIBLE;
    }
    k = grille_case(g, cible);
    if (k == NULL) {
        return TIR_HORS_GRILLE;
    }
    switch (k->etat) {
    case CASE_MANQUE:
    case CASE_TOUCHE:
        return TIR_DEJA_JOUE;               /* doublon refusé, rien ne change */

    case CASE_EAU:
        k->etat = CASE_MANQUE;
        return TIR_MANQUE;

    case CASE_NAVIRE:
        n = flotte_chercher(f, k->id_navire);
        if (n == NULL) {
            return TIR_IMPOSSIBLE;          /* grille incohérente : ne doit jamais arriver */
        }
        k->etat = CASE_TOUCHE;
        n->touches++;
        if (id_navire != NULL) {
            *id_navire = n->id;
        }
        return navire_est_coule(n) ? TIR_COULE : TIR_TOUCHE;
    }
    return TIR_IMPOSSIBLE;
}

int tir_annuler(Grille *g, Flotte *f, Coordonnee cible)
{
    Case *k = grille_case(g, cible);
    Navire *n;

    if (k == NULL) {
        return 0;
    }
    if (k->etat == CASE_MANQUE) {
        k->etat = CASE_EAU;
        return 1;
    }
    if (k->etat == CASE_TOUCHE) {
        n = flotte_chercher(f, k->id_navire);
        if (n != NULL && n->touches > 0) {
            n->touches--;                   /* un navire coulé redevient « touché » */
        }
        k->etat = CASE_NAVIRE;
        return 1;
    }
    return 0;                               /* case jamais visée : rien à annuler */
}

EtatVue tir_vue_case(const Grille *g, const Flotte *f, Coordonnee c)
{
    const Case *k = grille_case_const(g, c);
    const Navire *n;

    if (k == NULL) {
        return VUE_INCONNUE;
    }
    switch (k->etat) {
    case CASE_MANQUE:
        return VUE_MANQUE;
    case CASE_TOUCHE:
        n = flotte_chercher(f, k->id_navire);
        return (n != NULL && navire_est_coule(n)) ? VUE_COULE : VUE_TOUCHE;
    case CASE_EAU:
    case CASE_NAVIRE:
        break;                              /* un navire intact est invisible pour l'adversaire */
    }
    return VUE_INCONNUE;
}

int tir_est_reussi(ResultatTir r)
{
    return r == TIR_TOUCHE || r == TIR_COULE;
}
