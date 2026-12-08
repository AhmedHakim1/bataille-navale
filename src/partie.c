/**
 * @file partie.c
 * @brief État d'une partie : création, coups, annulation, tours, fin de partie.
 *
 * Responsable : Membre B
 */
#include "partie.h"

#include <stdlib.h>

/* Prépare un joueur : grille d'eau, flotte vide, statistiques à zéro. */
static int initialiser_joueur(Joueur *j, const char *nom, int est_ordinateur)
{
    if (!copier_chaine(j->nom, sizeof j->nom, nom)) {
        return 0;
    }
    j->est_ordinateur = est_ordinateur;
    grille_initialiser(&j->grille);
    j->nb_tirs = 0;
    j->nb_touches = 0;
    j->flotte = flotte_creer();
    return j->flotte != NULL;
}

Partie *partie_creer(ModeJeu mode, NiveauIA niveau, const char *nom1, const char *nom2)
{
    Partie *p;
    int i;

    /* Vérifications avant toute allocation */
    if (mode != MODE_CONTRE_IA && mode != MODE_DEUX_JOUEURS) {
        return NULL;
    }
    if (mode == MODE_CONTRE_IA) {
        if (!niveau_ia_est_valide((int)niveau)) {
            return NULL;
        }
        nom2 = NOM_ORDINATEUR;
    } else {
        niveau = IA_AUCUNE;
    }
    if (!nom_est_valide(nom1) || !nom_est_valide(nom2) || comparer_sans_casse(nom1, nom2) == 0) {
        return NULL;                         /* deux joueurs ne portent jamais le même nom */
    }
    if (mode == MODE_DEUX_JOUEURS && (comparer_sans_casse(nom1, NOM_ORDINATEUR) == 0
                                      || comparer_sans_casse(nom2, NOM_ORDINATEUR) == 0)) {
        return NULL;                         /* « Ordinateur » est réservé à l'IA */
    }

    p = malloc(sizeof *p);
    if (p == NULL) {
        return NULL;
    }
    /* Tous les pointeurs à NULL d'abord : partie_detruire peut alors libérer
       proprement une partie à moitié construite. */
    p->tours = NULL;
    p->historique = NULL;
    p->ia = NULL;
    for (i = 0; i < NB_JOUEURS; i++) {
        p->joueurs[i].flotte = NULL;
    }
    p->mode = mode;
    p->niveau = niveau;
    p->nb_annulations = 0;
    p->emplacement = 0;

    if (!initialiser_joueur(&p->joueurs[0], nom1, 0)
        || !initialiser_joueur(&p->joueurs[1], nom2, mode == MODE_CONTRE_IA)) {
        partie_detruire(p);
        return NULL;
    }
    p->tours = file_creer();
    p->historique = historique_creer();
    if (p->tours == NULL || p->historique == NULL) {
        partie_detruire(p);
        return NULL;
    }
    for (i = 0; i < NB_JOUEURS; i++) {          /* le joueur 0 commence */
        if (!file_enfiler(p->tours, i)) {
            partie_detruire(p);
            return NULL;
        }
    }
    if (mode == MODE_CONTRE_IA) {
        p->ia = ia_creer(niveau);
        if (p->ia == NULL) {
            partie_detruire(p);
            return NULL;
        }
    }
    return p;
}

void partie_detruire(Partie *p)
{
    int i;

    if (p == NULL) {
        return;
    }
    for (i = 0; i < NB_JOUEURS; i++) {
        flotte_detruire(p->joueurs[i].flotte);
    }
    file_detruire(p->tours);
    historique_detruire(p->historique);
    ia_detruire(p->ia);
    free(p);
}

CodeFlotte partie_remplir_flottes(Partie *p, const ConfigFlotte *config)
{
    CodeFlotte code;
    int i;

    if (p == NULL || config == NULL) {
        return FLOTTE_INVALIDE;
    }
    for (i = 0; i < NB_JOUEURS; i++) {
        code = flotte_remplir(p->joueurs[i].flotte, config);
        if (code != FLOTTE_OK) {
            return code;
        }
    }
    return FLOTTE_OK;
}

int partie_est_prete(const Partie *p)
{
    int i;

    if (p == NULL) {
        return 0;
    }
    for (i = 0; i < NB_JOUEURS; i++) {
        if (!flotte_est_placee(p->joueurs[i].flotte)) {
            return 0;
        }
    }
    return 1;
}

int partie_joueur_courant(const Partie *p)
{
    int joueur;

    if (p == NULL || !file_tete(p->tours, &joueur)) {
        return -1;
    }
    return joueur;
}

int partie_adversaire(int joueur)
{
    return (joueur + 1) % NB_JOUEURS;
}

ResultatTir partie_jouer_coup(Partie *p, Coordonnee cible, Coup *coup_joue)
{
    ResultatTir resultat;
    Joueur *adversaire;
    Coup coup;
    int tireur;
    int id_navire;

    if (p == NULL || !partie_est_prete(p) || partie_est_terminee(p, NULL)) {
        return TIR_IMPOSSIBLE;               /* pas de tir avant le placement ni après la fin */
    }
    tireur = partie_joueur_courant(p);
    if (tireur < 0) {
        return TIR_IMPOSSIBLE;
    }
    adversaire = &p->joueurs[partie_adversaire(tireur)];

    resultat = tir_effectuer(&adversaire->grille, adversaire->flotte, cible, &id_navire);
    if (resultat != TIR_MANQUE && resultat != TIR_TOUCHE && resultat != TIR_COULE) {
        return resultat;                     /* doublon ou hors grille : rien n'a changé */
    }

    coup.joueur = tireur;
    coup.cible = cible;
    coup.resultat = resultat;
    coup.id_navire = id_navire;
    if (!historique_empiler(p->historique, &coup)) {
        /* Plus de mémoire : on défait le tir pour garder un état cohérent. */
        tir_annuler(&adversaire->grille, adversaire->flotte, cible);
        return TIR_IMPOSSIBLE;
    }

    p->joueurs[tireur].nb_tirs++;
    if (tir_est_reussi(resultat)) {
        p->joueurs[tireur].nb_touches++;
    }
    file_tourner(p->tours);                  /* au tour de l'adversaire */
    if (coup_joue != NULL) {
        *coup_joue = coup;
    }
    return resultat;
}

int partie_annuler_coup(Partie *p, Coup *coup_annule)
{
    Joueur *adversaire;
    Coup coup;
    int tete;
    int rotations;

    if (p == NULL || !historique_depiler(p->historique, &coup)) {
        return 0;
    }
    adversaire = &p->joueurs[partie_adversaire(coup.joueur)];
    tir_annuler(&adversaire->grille, adversaire->flotte, coup.cible);
    p->joueurs[coup.joueur].nb_tirs--;
    if (tir_est_reussi(coup.resultat)) {
        p->joueurs[coup.joueur].nb_touches--;
    }
    /* Le tour revient au tireur : on fait tourner la file jusqu'à lui
       (au plus NB_JOUEURS - 1 rotations, valable pour N joueurs). */
    for (rotations = 0; rotations < NB_JOUEURS; rotations++) {
        if (!file_tete(p->tours, &tete) || tete == coup.joueur) {
            break;
        }
        file_tourner(p->tours);
    }
    if (coup_annule != NULL) {
        *coup_annule = coup;
    }
    return 1;
}

int partie_annuler_tour(Partie *p)
{
    Coup dernier;
    Coup avant_dernier;
    Coup tab[2];

    if (p == NULL || p->mode != MODE_CONTRE_IA || partie_est_terminee(p, NULL)) {
        return 0;
    }
    /* Il faut : au sommet la réponse de l'IA, juste dessous le tir de l'humain. */
    if (historique_derniers(p->historique, tab, 2) != 2) {
        return 0;
    }
    dernier = tab[0];
    avant_dernier = tab[1];
    if (!p->joueurs[dernier.joueur].est_ordinateur || p->joueurs[avant_dernier.joueur].est_ordinateur) {
        return 0;
    }
    partie_annuler_coup(p, NULL);            /* tir de l'IA       */
    partie_annuler_coup(p, NULL);            /* tir de l'humain   */
    p->nb_annulations++;
    partie_synchroniser_ia(p);               /* l'IA oublie ce qu'elle avait appris */
    return 2;
}

void partie_synchroniser_ia(Partie *p)
{
    int i;
    const Joueur *cible;

    if (p == NULL || p->ia == NULL) {
        return;
    }
    for (i = 0; i < NB_JOUEURS; i++) {
        if (p->joueurs[i].est_ordinateur) {
            cible = &p->joueurs[partie_adversaire(i)];
            ia_reconstruire(p->ia, &cible->grille, cible->flotte);
        }
    }
}

int partie_est_terminee(const Partie *p, int *gagnant)
{
    int i;

    if (p == NULL) {
        return 0;
    }
    for (i = 0; i < NB_JOUEURS; i++) {
        if (flotte_est_detruite(p->joueurs[i].flotte)) {
            if (gagnant != NULL) {
                *gagnant = partie_adversaire(i);
            }
            return 1;
        }
    }
    return 0;
}

int partie_numero_tour(const Partie *p)
{
    return historique_taille(p != NULL ? p->historique : NULL) / NB_JOUEURS + 1;
}
