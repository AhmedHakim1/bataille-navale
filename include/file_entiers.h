/**
 * @file file_entiers.h
 * @brief File (FIFO) d'entiers en liste chaînée.
 *
 * Responsable : Membre B
 * Dépend de   : rien
 *
 * Structure avancée n°2, deux usages réels :
 *  - l'ordre de passage des joueurs (la tête est le joueur qui doit tirer) ;
 *  - les cases que l'IA « moyen » doit viser autour d'un navire touché.
 * Enfiler, défiler, tête et tourner sont en O(1) grâce aux pointeurs tête/queue.
 */
#ifndef FILE_ENTIERS_H
#define FILE_ENTIERS_H

typedef struct NoeudFile {
    int valeur;
    struct NoeudFile *suivant;
} NoeudFile;

typedef struct {
    NoeudFile *tete;     /* prochain élément à sortir     */
    NoeudFile *queue;    /* dernier élément entré         */
    int taille;
} FileEntiers;

FileEntiers *file_creer(void);
void file_detruire(FileEntiers *f);
void file_vider(FileEntiers *f);

/** Ajoute en queue ; 0 si mémoire insuffisante. */
int file_enfiler(FileEntiers *f, int valeur);

/** Retire la tête dans *valeur ; 0 si la file est vide. */
int file_defiler(FileEntiers *f, int *valeur);

/** Lit la tête sans la retirer ; 0 si la file est vide. */
int file_tete(const FileEntiers *f, int *valeur);

int file_est_vide(const FileEntiers *f);
int file_taille(const FileEntiers *f);

/** Recherche linéaire : évite d'enfiler deux fois la même case. */
int file_contient(const FileEntiers *f, int valeur);

/** Fait passer la tête en queue SANS allocation (rotation des tours, ne peut pas échouer). */
void file_tourner(FileEntiers *f);

#endif /* FILE_ENTIERS_H */
