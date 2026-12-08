# Bataille navale stratégique (C99, console)

Projet de première année, école d'ingénieurs informatique. Il s'agit d'une bataille navale en console : contre l'ordinateur (3 niveaux) ou à deux joueurs sur le même clavier. Le projet s'appuie sur des structures de données avancées (liste chaînée, file, pile, arbre binaire de recherche) et une sauvegarde persistante en fichiers texte versionnés.

```
  ----------------------------------------------------------------------
  Tour 25  |  Alice contre Bob
  ----------------------------------------------------------------------

   VOTRE FLOTTE (Alice)                   VOS TIRS SUR Bob
     1  2  3  4  5  6  7  8  9 10           1  2  3  4  5  6  7  8  9 10
 A   @  @  @  @  @  .  .  .  .  .       A   .  .  .  .  .  o  .  o  @  .
 B   .  .  .  .  o  .  .  .  o  .       B   .  .  .  .  .  @  .  .  @  .
 C   .  @  .  .  o  .  .  .  .  .       C   .  .  .  .  .  @  .  .  @  .
 ...
 J   @  @  .  .  .  .  .  #  .  .       J   .  .  .  .  .  .  .  o  X  .
   Légende : . eau/inconnu   # navire   o manqué   X touché   @ coulé

   Votre flotte                           Flotte de Bob
   Porte-avions (5)         COULÉ         Porte-avions (5)         COULÉ
   ...
   Sous-marin (3)           touché 2/3    Sous-marin (3)           COULÉ
   Torpilleur (2)           COULÉ         Torpilleur (2)           en mer

   Vos tirs : 24   touchés : 16   précision : 67 %
Alice, votre tir (ex. B7) ou une commande (? = aide) : J10

  >> Alice tire en J10 : TOUCHÉ, COULÉ ! Le Torpilleur de Bob sombre.
```

## Fonctionnalités

**Modules obligatoires**

| Module | Réalisation |
|---|---|
| 1. Grilles et flottes | Grille 10×10 (A–J × 1–10). La flotte est une **liste chaînée** de navires ; sa composition est configurable dans `flotte.cfg` (classique : 5, 4, 3, 3, 2) |
| 2. Placement et validation | Placement manuel `B3 H` / `B3 V` ou aléatoire (`auto` place le reste). Le programme refuse les navires hors grille et les chevauchements, en nommant le navire gênant |
| 3. Tirs et résultats | Manqué, touché ou coulé, avec le nom du navire coulé. Un tir en double est refusé. La grille de flotte et la grille de tirs sont affichées côte à côte |
| 4. Tours et fin de partie | L'ordre de passage est une **file** de joueurs. Un écran de transition cache les grilles à deux joueurs. Victoire quand toute la flotte adverse est coulée |
| 5. Suivi des navires et des attaques | État de chaque navire (intact, touché 2/4, coulé), flotte adverse (en mer / coulé), tirs, touchés, précision, journal des derniers coups |
| 6. Sauvegarde et reprise | 3 emplacements, sauvegarde en cours de partie, format texte versionné. Au chargement, tous les coups sont rejoués et validés : un fichier corrompu est signalé sans plantage |

**Modules complémentaires**

- **IA à 3 niveaux**. *Facile* tire au hasard. *Moyen* tire au hasard puis vise autour des touchés, grâce à une file de cibles. *Difficile* utilise une carte de probabilités. Sur 100 parties, l'IA coule la flotte en 95,6 tirs en moyenne au niveau facile, 61,5 au moyen et 45,1 au difficile.
- **Historique et annulation**, avec une **pile** : la commande `Z` annule votre dernier tir et la réponse de l'ordinateur (pénalité de 100 points), `L` affiche le journal.
- **Classement persistant**, avec un **ABR** : un profil par joueur (parties, victoires, meilleur score, précision), un top 10 et la recherche d'un joueur par son nom.

## Compilation et exécution

Il faut `gcc` et `make` : Linux, macOS, ou WSL / MSYS2 sous Windows.

```bash
make            # compile (gcc -Wall -Wextra -std=c99 -pedantic : 0 warning)
make run        # lance le jeu ; crée donnees/ avec les données de test au premier lancement
make clean      # supprime obj/ et l'exécutable
make test       # tests unitaires (162 vérifications) + 16 scénarios de bout en bout
make valgrind   # les mêmes tests sous valgrind (0 fuite, 0 erreur)
make reset-donnees   # remet les données de test d'origine dans donnees/
```

Lancement direct : `./bataille_navale [-d dossier] [-g graine]`
- `-d` choisit le dossier des données (`donnees` par défaut). Ce dossier doit exister ; `make run` le crée.
- `-g` fixe la graine du hasard, ce qui permet de rejouer exactement la même partie.

Sous Windows, tapez `chcp 65001` avant de lancer le jeu pour que les accents s'affichent correctement.

Chacun peut compiler son module seul, puisque tous les en-têtes sont figés : `make obj/tir.o`.

## Utilisation

Le **menu** propose : 1. Nouvelle partie contre l'ordinateur, 2. Nouvelle partie à deux joueurs, 3. Reprendre une partie sauvegardée, 4. Classement, 5. Règles, 0. Quitter.

Pour le **placement**, tapez la case de départ puis l'orientation : `B3 H` (vers la droite) ou `B3 V` (vers le bas). Tapez `auto` pour placer au hasard les navires restants. Une fois la flotte posée, le jeu vous demande de valider ou de recommencer.

**Pendant votre tour**, vous pouvez taper :

| Saisie | Effet |
|---|---|
| `B7` | tirer sur la case B7 |
| `S` | sauvegarder (la partie reste liée à son emplacement) |
| `Z` | annuler votre dernier tir et la réponse de l'ordinateur (contre l'IA seulement, −100 points) |
| `L` | journal des 10 derniers coups |
| `Q` | quitter (le jeu propose de sauvegarder d'abord) |
| `?` | aide |

**Score** :
- en cas de victoire : `1000 + 10 × (100 − tirs)` ;
- en cas de défaite : `10 × touchés` ;
- le résultat est multiplié par 1 (deux joueurs, IA facile), 1,5 (IA moyen) ou 2 (IA difficile), puis on retire 100 points par annulation.

À la fin d'une partie, sa sauvegarde est supprimée : on ne peut pas rejouer la fin pour gagner des points.

## Organisation du projet

```
bataille-navale/
├── Makefile                 all, run, clean, test, valgrind, reset-donnees
├── README.md
├── .gitignore
├── include/                 en-têtes figés avant le code (API de chaque module)
├── src/                     un .c par .h, plus main.c
├── donnees_test/            données de test de référence (jamais modifiées par le jeu)
│   ├── scores.txt           9 joueurs pré-remplis (ABR équilibré, écrit en préfixe)
│   ├── sauvegarde_1.txt     début de partie contre l'IA (6 coups)
│   ├── sauvegarde_2.txt     partie à deux joueurs proche de la fin (48 coups, J10 gagne)
│   └── flotte.cfg           composition de la flotte (classique)
├── tests/
│   ├── tests_unitaires.c    162 vérifications du modèle (sans clavier)
│   ├── lancer_scenarios.sh  16 scénarios de bout en bout (VALGRIND=1 possible)
│   ├── scenarios/           fichiers d'entrées clavier des scénarios
│   └── donnees/             fichiers volontairement invalides (tronqué, incohérent...)
└── docs/
    ├── CONCEPTION.md        étape 1 : architecture, structures, formats, Git
    ├── PLAN_DE_TESTS.md     étape 3 : plan de tests et commande valgrind
    └── SOUTENANCE.md        étape 4 : résumé, questions du jury, améliorations
```

| Fichiers | Resp. | Rôle | Dépend de |
|---|---|---|---|
| `utils` | A | Saisies `fgets`, `strtol`, découpage, fichiers, aléatoire | — |
| `grille` | A | Grille 10×10, coordonnées `B3` | — |
| `navire`, `flotte` | A | Navire, **liste chaînée**, `flotte.cfg` | grille, utils |
| `placement` | A | Règles de placement, aléatoire, saisie `B3 H` | grille, flotte, affichage |
| `tir` | B | Manqué/touché/coulé, annulation d'un tir, vue publique | grille, flotte |
| `file_entiers` | B | **File** (tours, cibles de l'IA) | — |
| `historique` | B | **Pile** des coups | tir |
| `ia` | B | 3 niveaux d'IA | tir, file_entiers |
| `partie` | B | État de la partie, tours, fin de partie | tout le modèle |
| `jeu` | B | Boucle de tours, commandes, transition | partie, affichage, sauvegarde |
| `sauvegarde` | C | Format versionné, écriture atomique, chargement validé | partie, placement |
| `scores` | C | **ABR** des profils, classement, fichier de scores | partie |
| `affichage` | C | Vue : tout l'affichage console | partie, sauvegarde, scores |
| `menu`, `main` | C | Menu, enchaînement des écrans, options | tout |

Le détail de l'architecture, des structures, de leur complexité et des formats de fichiers est dans [docs/CONCEPTION.md](docs/CONCEPTION.md).

## Fiabilité

- **Saisies** : uniquement par `fgets`, aucun `scanf`. Les lignes trop longues sont vidées puis refusées, les nombres sont convertis par `strtol` avec contrôle complet, et une fin de fichier (Ctrl+D) provoque un arrêt propre.
- **Aucun doublon, aucune opération incohérente** : tir en double, noms identiques, profil en double, annulation impossible, tir après la fin, reprise d'une partie terminée ou corrompue sont tous refusés.
- **Fichiers** : chaque `fopen`, `fprintf` et `fclose` est vérifié. L'écriture passe par un fichier temporaire puis un renommage. La lecture valide la version, chaque champ, le nombre de lignes et la cohérence avec les règles du jeu, puis exige `FIN`. Un fichier de scores corrompu est mis de côté, jamais écrasé.
- **Mémoire** : chaque `malloc` est vérifié et chaque structure a son couple `_creer` / `_detruire`. Aucune variable globale modifiable n'est utilisée, et valgrind ne détecte aucune fuite.
- **Séparation modèle / vue** : aucun `printf` dans le modèle. Tout l'affichage est dans `affichage.c`.

## Tests

```bash
make test
make valgrind
# session manuelle sous valgrind :
valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
         --error-exitcode=1 ./bataille_navale -d donnees
```

Le plan de tests couvre le placement invalide, le tir en double, la sauvegarde et la reprise, les fichiers corrompus, la fin de partie, la fin de l'entrée, l'annulation et le mode deux joueurs. Il est détaillé dans [docs/PLAN_DE_TESTS.md](docs/PLAN_DE_TESTS.md).

## Contribution de chacun

| Membre | Modules | Lignes environ |
|---|---|---|
| **A — [Prénom A]** | `utils`, `grille`, `navire`, `flotte` (liste chaînée, `flotte.cfg`), `placement` (règles, aléatoire, manuel) ; tests de coordonnées, de placement et de flotte | ~1 500 |
| **B — [Prénom B]** | `tir`, `file_entiers` (file), `historique` (pile), `ia` (3 niveaux), `partie` (tours, fin de partie, annulation), `jeu` (boucle de jeu) ; tests des tirs, de la file, de la pile, de la partie et de l'IA | ~1 500 |
| **C — [Prénom C]** | `sauvegarde`, `scores` (ABR), `affichage`, `menu`, `main`, Makefile, données de test, scénarios, README ; tests de l'ABR et des sauvegardes | ~2 500 |

Les trois membres ont figé ensemble les en-têtes (jalon J1) et relu leurs pull requests de façon croisée.

## Workflow Git

Le dépôt utilise une branche `main` (toujours compilable), une branche `dev` (intégration) et des branches `feature/<membre>-<sujet>`. Les commits suivent la forme `feat(tir): ...`. Une pull request n'est fusionnée qu'après relecture, et seulement si `make test` et `make valgrind` passent. Il y a 3 jalons : **J1** API figée, **J2** partie jouable, **J3** version finale `v1.0`. Le détail est dans [docs/CONCEPTION.md](docs/CONCEPTION.md#7-workflow-git-et-jalons-dintégration).

## Pour aller plus loin

Le résumé pour la soutenance, les questions probables du jury et les améliorations possibles (rejeu d'une partie, ABR équilibré, couleurs, réseau...) sont dans [docs/SOUTENANCE.md](docs/SOUTENANCE.md).
