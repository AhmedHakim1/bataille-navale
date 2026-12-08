# Étape 1 : Conception de la Bataille navale stratégique (C99, console)

## 0. Choix d'interprétation (là où l'énoncé est ambigu)

- **Flotte « configurable »** : la composition est lue dans `donnees/flotte.cfg` (format validé). Si ce fichier est absent ou invalide, on utilise la flotte classique 5-4-3-3-2.
- **Coordonnées** : la lettre désigne la ligne (A–J) et le nombre la colonne (1–10). `B3 H` part de B3 vers la droite, `B3 V` part de B3 vers le bas.
- **Navires collés** : deux navires peuvent se toucher. Seuls le dépassement de la grille et le chevauchement sont interdits, comme le demande l'énoncé.
- **Tours** : on alterne strictement, même après un tir réussi. Le joueur 1 commence toujours.
- **Annulation** : elle n'est possible que contre l'ordinateur et coûte 100 points. À deux joueurs, elle permettrait d'annuler le tir de l'adversaire.
- **Sauvegarde** : il y a 3 emplacements. Une partie reste liée à son emplacement et la sauvegarde est supprimée à la fin de la partie, ce qui empêche de rejouer une fin pour gagner des points.
- **« Touché »** ne donne pas le nom du navire. Seul « coulé » le donne, conformément aux règles officielles.

## 1. Architecture

Le programme est organisé en 4 couches. Chaque couche n'utilise que celles qui sont en dessous d'elle.

```
 ┌──────────────── Contrôleurs (dialogue) ────────────────┐
 │  main.c   menu.c (C)   jeu.c (B)   placement_manuel (A)│
 ├──────────────── Vue ───────────────────────────────────┤
 │  affichage.c (C) : tous les printf de grilles/messages │
 ├──────────────── Modèle et persistance (aucun printf) ───┤
 │  grille navire flotte placement (A)                    │
 │  tir file_entiers historique ia partie (B)             │
 │  sauvegarde scores (C)                                 │
 ├──────────────── Utilitaires ───────────────────────────┤
 │  utils.c (A) : fgets, parsing, fichiers, aléatoire     │
 └────────────────────────────────────────────────────────┘
```

**Pourquoi cette organisation ?** Le modèle est testable sans clavier ni écran : les tests unitaires appellent directement `partie_jouer_coup` ou `sauvegarde_charger`. L'affichage peut aussi changer (couleurs, interface graphique) sans toucher aux règles. Les en-têtes sont figés en premier, ce qui permet à chacun de compiler son module seul avec `make obj/tir.o`.

| Fichier | Resp. | Rôle | Dépend de |
|---|---|---|---|
| `utils.h/.c` | A | Saisies `fgets`, `strtol`, découpage de lignes, fichiers, aléatoire | — |
| `grille.h/.c` | A | Grille 10×10, `Coordonnee`, conversion `"B3"` ↔ (1,2) | — |
| `navire.h/.c` | A | Maillon `Navire`, cases occupées, orientation | grille, utils |
| `flotte.h/.c` | A | **Liste chaînée** de navires, configuration `flotte.cfg` | navire, utils |
| `placement.h/.c` | A | Validation (limites, chevauchement), pose, aléatoire, saisie `B3 H` | grille, flotte, utils, affichage |
| `tir.h/.c` | B | Tir manqué/touché/coulé, annulation d'un tir, vue publique | grille, flotte |
| `file_entiers.h/.c` | B | **File** chaînée (ordre des tours, cibles de l'IA) | — |
| `historique.h/.c` | B | **Pile** des coups (annulation, journal, sauvegarde) | grille, tir |
| `ia.h/.c` | B | IA facile / moyen / difficile | grille, flotte, tir, file_entiers, utils |
| `partie.h/.c` | B | État complet d'une partie, tours, fin de partie | tous les modules du modèle |
| `jeu.h/.c` | B | Boucle de tours, commandes S/Z/L/Q/?, écran de transition | partie, affichage, sauvegarde, utils |
| `sauvegarde.h/.c` | C | Format texte versionné, écriture atomique, chargement validé | partie, placement, utils |
| `scores.h/.c` | C | **ABR** des profils, classement, fichier de scores | partie, utils |
| `affichage.h/.c` | C | Vue : grilles côte à côte, états, messages, classement | partie, placement, sauvegarde, scores |
| `menu.h/.c` | C | Menu principal, nouvelle partie, reprise, classement, règles | tous |
| `main.c` | C | Options `-d dossier`, `-g graine`, lancement | menu, utils |

Les dépendances entre en-têtes ne forment aucun cycle : `grille ← navire ← flotte ← tir ← historique ← partie ← sauvegarde/scores ← affichage ← menu`.

## 2. Structures de données

| Structure | Où | Rôle réel | Opérations et complexité |
|---|---|---|---|
| Tableau 2D `Case[10][10]` | `Grille` | Accès direct à une case lors d'un tir ou d'un placement | Accès O(1) ; taille fixe, donc pas de `malloc` |
| **Liste chaînée** (tête + queue) | `Flotte` | Navires d'un joueur : état, coulés, sauvegarde, affichage | Ajout O(1), recherche par id O(n) avec n ≤ 10 |
| **File** chaînée | `Partie.tours`, `IA.cibles` | 1) Ordre de passage : la tête est le joueur courant, `file_tourner` passe au suivant. 2) Cases voisines d'un « touché » à viser dans l'ordre d'arrivée (parcours en largeur) | Enfiler, défiler et tourner en O(1) ; `contient` en O(n) |
| **Pile** chaînée | `Partie.historique` | Le dernier coup joué est le premier à défaire (annulation), puis journal et sauvegarde | Empiler et dépiler en O(1) ; copie de l'historique en O(n) |
| **ABR** | `ArbreScores` | 1) Profils des joueurs indexés par nom, sans doublon. 2) Classement par tri par ABR | Recherche et insertion en O(h), soit O(log n) en moyenne ; parcours infixe O(n) |

**Points à défendre :**
- **Une seule grille par joueur.** La « grille de tirs » de A est la grille de B affichée sans ses navires intacts (`tir_vue_case`). Il n'y a donc jamais deux grilles à tenir cohérentes, et annuler un tir ne restaure qu'une seule case.
- **« Coulé » n'est pas stocké** : on le déduit de `touches == taille`. L'annulation ne fait que décrémenter un compteur.
- **`file_tourner`** déplace le maillon de tête en queue sans `free` ni `malloc`. Passer au joueur suivant ne peut donc jamais échouer.
- **L'ABR est sauvegardé en parcours préfixe** : relu dans cet ordre, il retrouve exactement la même forme. Un parcours infixe produirait des noms triés, et l'arbre rechargé dégénérerait en liste, avec une recherche en O(n).

## 3. Structures principales (extraits des en-têtes)

```c
typedef struct { EtatCase etat; int id_navire; } Case;   /* EAU, NAVIRE, MANQUE, TOUCHE */
typedef struct { Case cases[TAILLE_GRILLE][TAILLE_GRILLE]; } Grille;

typedef struct Navire {                 /* maillon de la liste chaînée */
    int id; char nom[TAILLE_NOM_NAVIRE]; int taille, touches, est_place;
    Coordonnee origine; Orientation orientation;
    struct Navire *suivant;
} Navire;
typedef struct { Navire *tete, *queue; int nombre; } Flotte;

typedef struct { int joueur; Coordonnee cible; ResultatTir resultat; int id_navire; } Coup;
typedef struct NoeudCoup { Coup coup; struct NoeudCoup *dessous; } NoeudCoup;
typedef struct { NoeudCoup *sommet; int taille; } Historique;          /* pile */

typedef struct NoeudFile { int valeur; struct NoeudFile *suivant; } NoeudFile;
typedef struct { NoeudFile *tete, *queue; int taille; } FileEntiers;   /* file */

typedef struct {
    char nom[TAILLE_NOM]; int est_ordinateur;
    Grille grille; Flotte *flotte; int nb_tirs, nb_touches;
} Joueur;
typedef struct {
    ModeJeu mode; NiveauIA niveau; Joueur joueurs[NB_JOUEURS];
    FileEntiers *tours; Historique *historique; IA *ia;
    int nb_annulations, emplacement;
} Partie;

typedef struct NoeudScore { ProfilJoueur profil; struct NoeudScore *gauche, *droite; } NoeudScore;
typedef struct { NoeudScore *racine; CritereTri critere; int taille; } ArbreScores;   /* ABR */
```

Chaque structure dynamique a son couple `xxx_creer` / `xxx_detruire`. Les fonctions `_detruire` acceptent `NULL`, ce qui permet de libérer proprement une partie à moitié construite.

## 4. Modules complémentaires (non redondants avec les 6 obligatoires)

1. **IA à 3 niveaux (B)**, dans `ia.c` :
   - *facile* : tir au hasard ;
   - *moyen* : « chasse et cible ». On tire au hasard, puis on enfile les voisins de chaque touché ;
   - *difficile* : carte de probabilités. Pour chaque case, on compte les positions encore possibles des navires restants ; une position qui passe par un touché pèse 51 fois plus.

   Dans tous les cas, l'IA ne voit que la vue publique, donc elle ne triche pas.
2. **Historique et annulation (B)**, avec la pile : la commande `Z` annule la réponse de l'IA et votre dernier tir. Le journal `L` liste les 10 derniers coups. Chaque annulation compte (pénalité de score) et l'historique est sauvegardé, donc on peut encore annuler après une reprise.
3. **Classement persistant (C)**, avec l'ABR : profil par joueur (parties, victoires, meilleur score, précision), top 10 trié par meilleur score et recherche d'un joueur par son nom.

En bonus, la flotte est configurable par fichier (A).

## 5. Formats de fichiers (texte, versionnés, validés à la lecture)

Règles communes :
- La 1re ligne utile est `<EN-TÊTE> v1`. Un autre numéro de version est refusé avec un message explicite.
- Un commentaire va d'un `#` à la fin de la ligne. Les lignes vides ou entièrement commentées sont ignorées.
- Un mot-clé ouvre chaque ligne ; le nombre de mots et la plage de chaque valeur sont vérifiés.
- Le fichier se termine obligatoirement par `FIN` : un fichier tronqué est donc détecté. Rien n'est accepté après `FIN`.
- Une ligne de plus de 127 caractères rend le fichier invalide.
- L'erreur est signalée avec son numéro de ligne, et le programme continue sans planter.
- L'écriture se fait d'abord dans `fichier.tmp`, contrôlé par `fprintf` et `fclose`, puis on le renomme : on ne laisse jamais un fichier à moitié écrit.

**Sauvegarde** (`donnees/sauvegarde_<1..3>.txt`) :
```
BATAILLE_NAVALE_SAUVEGARDE v1
date 2026-12-07_14:30
mode 1                      # 1 = contre l'ordinateur, 2 = deux joueurs
niveau 2                    # 1..3 contre l'IA, 0 à deux joueurs
annulations 0
joueur 0 humain Alice
joueur 1 ordinateur Ordinateur
navires 0 5                 # joueur 0, 5 navires : nom taille case orientation
Porte-avions 5 A1 H
...
navires 1 5
...
coups 6                     # ordre chronologique : tireur case résultat
0 E5 manque
1 C2 touche
...
prochain 0
FIN
```
Validation au chargement :
- le type des joueurs doit correspondre au mode, les noms doivent être valides et distincts, et « Ordinateur » est réservé à l'IA ;
- chaque navire est posé avec `placement_poser`, qui refuse un dépassement ou un chevauchement ;
- les deux flottes doivent avoir la même composition ;
- chaque coup est rejoué avec `partie_jouer_coup`, qui vérifie le bon tour, refuse les doublons et contrôle que le résultat recalculé est identique au résultat écrit ;
- `prochain` doit correspondre au joueur courant ;
- une partie déjà terminée est refusée.

Rien n'est donc « cru sur parole » : grilles, compteurs et file des tours sont recalculés.

**Scores** (`donnees/scores.txt`), écrit en parcours préfixe de l'ABR :
```
BATAILLE_NAVALE_SCORES v1
joueurs 9
# nom parties victoires meilleur_score total_tirs total_touches
Ines 6 4 2980 340 98
...
FIN
```
On vérifie que le nombre de joueurs correspond, qu'il n'y a pas de nom en double (même avec une casse différente), que `0 ≤ victoires ≤ parties`, que `touches ≤ tirs ≤ parties × 100` et que les scores sont dans les bornes. Un fichier corrompu est mis de côté (`scores.txt.corrompu`) et le classement repart à vide : il n'est jamais écrasé sans copie.

**Flotte** (`donnees/flotte.cfg`) : `FLOTTE v1`, `navires <n>`, puis *n* lignes `nom taille`, puis `FIN`. Les noms sont uniques, de taille 1 à 10, et la flotte occupe au plus 40 cases.

## 6. Fiabilité (exigences de l'énoncé, et où elles sont traitées)

- **Saisies** : uniquement `fgets` (`lire_ligne_flux`). Une ligne trop longue est vidée et refusée. Les entiers passent par `strtol` avec vérification de la fin et de `ERANGE`. Une fin de fichier (Ctrl+D) remonte jusqu'à `main`, qui libère tout et quitte proprement.
- **Doublons et incohérences refusés** : tir déjà joué, navire déjà placé, noms de joueurs identiques, profil en double, case déjà en file pour l'IA, annulation sans coup ou à deux joueurs, tir après la fin de partie, reprise d'un emplacement vide ou corrompu.
- **Mémoire** : chaque `malloc` est vérifié. En cas d'échec, l'opération est annulée : un coup dont l'empilement échoue est retiré de la grille. Chaque `_creer` a son `_detruire`. Le programme n'utilise aucune variable globale modifiable (les données partagées sont dans `Contexte`). Le résultat est de zéro fuite sous valgrind.

## 7. Workflow Git et jalons d'intégration

- **Branches** : `main` compile toujours. `dev` sert à l'intégration. Chaque membre travaille sur ses branches `feature/A-flotte`, `feature/B-ia`, `feature/C-sauvegarde`, etc.
- **Commits** : petits et en français, du type `feat(tir): refuse les tirs en double` ou `fix(sauvegarde): vérifie fclose`. Les types utilisés sont `feat`, `fix`, `test`, `docs` et `refactor`.
- **Fusion** : par pull request vers `dev`, relue par un autre membre. Avant toute fusion, il faut que `make` passe sans warning, que `make test` réussisse et que valgrind ne signale aucune fuite. On fusionne `dev` dans `main` à chaque jalon, avec un tag.
- **Règle d'or** : un `.h` figé ne change qu'après accord des 3 membres. Le changement fait l'objet d'un commit séparé `refactor(api): ...` et d'une annonce au groupe.

| Jalon | Contenu | Critère de validation |
|---|---|---|
| **J1 : API figée** (fin de semaine 1) | Tous les `.h`, des souches `.c` qui compilent, le Makefile et le squelette du README | `make` sans warning ; chaque module compile seul |
| **J2 : partie jouable** (semaine 2) | Placement manuel et aléatoire, tirs, file des tours, fin de partie, IA facile, affichage | Une partie complète contre l'IA ; tests unitaires grille, placement, tir, file et pile |
| **J3 : version finale** (semaine 3) | Sauvegarde et reprise, ABR et classement, IA moyen et difficile, annulation, mode 2 joueurs, données de test | `make test` tout vert ; valgrind : 0 fuite et 0 erreur ; tag `v1.0` |
