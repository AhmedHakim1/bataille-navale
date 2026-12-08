/**
 * @file utils.h
 * @brief Saisies clavier sécurisées, traitement de chaînes, fichiers et aléatoire.
 *
 * Responsable : Membre A
 * Dépend de   : bibliothèque standard uniquement
 *
 * Règles du module :
 *  - toutes les lectures passent par fgets (jamais de scanf) ;
 *  - les fonctions saisir_* redemandent tant que la saisie est invalide et
 *    renvoient 0 si l'entrée standard est fermée (EOF), 1 sinon ;
 *  - les fonctions de traitement de chaînes n'affichent rien (testables seules).
 */
#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stddef.h>

#define TAILLE_SAISIE 128   /* taille du tampon d'une ligne tapée au clavier  */
#define TAILLE_NOM    16    /* nom de joueur : 15 caractères + '\0'           */
#define MAX_JETONS    8     /* nombre maximal de mots par ligne de fichier    */

/** Résultat de la lecture d'une ligne. */
typedef enum {
    LECTURE_OK,           /* une ligne complète a été lue                     */
    LECTURE_TROP_LONGUE,  /* ligne trop longue : la fin a été lue et ignorée  */
    LECTURE_FIN           /* fin de fichier (EOF) ou erreur de lecture        */
} StatutLecture;

/* ---------- Lecture de lignes ---------- */

/** Lit une ligne de @p flux sans le '\n' (ni le '\r' des fichiers Windows). */
StatutLecture lire_ligne_flux(FILE *flux, char *tampon, size_t taille);

/** Lit une ligne sur l'entrée standard. */
StatutLecture lire_ligne(char *tampon, size_t taille);

/**
 * Lit la prochaine ligne « utile » d'un fichier de données : un commentaire va
 * d'un '#' à la fin de la ligne, et les lignes vides ou entièrement commentées
 * sont sautées. *numero_ligne est incrémenté pour chaque ligne lue (utile aux
 * messages d'erreur).
 */
StatutLecture lire_ligne_donnees(FILE *flux, char *tampon, size_t taille,
                                 int *numero_ligne);

/* ---------- Saisies contrôlées (affichent l'invite, redemandent si invalide) ---------- */

/** Saisit une ligne de texte (espaces de début et de fin retirés). */
int saisir_texte(const char *invite, char *tampon, size_t taille);

/** Saisit un entier compris dans [min, max]. */
int saisir_entier(const char *invite, int min, int max, int *valeur);

/** Saisit o/oui ou n/non : *reponse vaut 1 pour oui, 0 pour non. */
int saisir_oui_non(const char *invite, int *reponse);

/** Saisit un nom de joueur valide (voir nom_est_valide). */
int saisir_nom(const char *invite, char *nom, size_t taille);

/** Affiche @p message et attend que l'utilisateur appuie sur Entrée. */
int attendre_entree(const char *message);

/* ---------- Traitement de chaînes (fonctions pures, sans affichage) ---------- */

/** Retire les espaces de début et de fin, sur place ; renvoie @p texte. */
char *supprimer_espaces(char *texte);

/** Convertit un texte en entier (strtol) ; 0 si le texte n'est pas un entier exact. */
int convertir_entier(const char *texte, int *valeur);

/** Compare deux chaînes sans tenir compte de la casse (comme strcmp). */
int comparer_sans_casse(const char *a, const char *b);

/** Nom de joueur : 1 à TAILLE_NOM-1 caractères parmi lettres, chiffres, '-' et '_'. */
int nom_est_valide(const char *nom);

/** Copie sûre : renvoie 1 si @p source tient entièrement dans @p destination. */
int copier_chaine(char *destination, size_t taille, const char *source);

/**
 * Découpe @p ligne (modifiée sur place) en mots séparés par des espaces.
 * Renvoie le nombre de mots, ou -1 s'il y en a plus que @p max_jetons.
 */
int decouper_ligne(char *ligne, char *jetons[], int max_jetons);

/* ---------- Fichiers ---------- */

/**
 * Remplace @p destination par @p source (renommage). Sert à l'écriture
 * « atomique » : on écrit d'abord un fichier temporaire, puis on le renomme.
 */
int fichier_remplacer(const char *source, const char *destination);

/** Renvoie 1 si le fichier existe et peut être ouvert en lecture. */
int fichier_existe(const char *chemin);

/* ---------- Aléatoire ---------- */

void alea_initialiser(unsigned int graine);

/** Entier aléatoire uniforme dans [min, max]. */
int alea_entier(int min, int max);

#endif /* UTILS_H */
