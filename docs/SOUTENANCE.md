# Étape 4 : Soutenance

## Résumé (10 lignes)

1. Bataille navale en console, écrite en C99. On joue contre l'ordinateur (3 niveaux) ou à deux joueurs, sur une grille 10×10.
2. L'architecture comporte 4 couches : utilitaires, modèle sans `printf`, vue (`affichage.c`) et contrôleurs (`menu.c`, `jeu.c`). Les 15 en-têtes ont été figés avant d'écrire le code.
3. Quatre structures avancées jouent un rôle réel : une **liste chaînée** (la flotte), une **file** (les tours et les cibles de l'IA), une **pile** (historique et annulation) et un **ABR** (profils et classement).
4. Chaque joueur n'a qu'une seule grille. Sa grille de tirs est la grille adverse en vue masquée, si bien qu'il ne peut jamais y avoir de désaccord entre deux grilles.
5. Le placement est manuel (`B3 H`) ou aléatoire. Les dépassements et chevauchements sont refusés, et la flotte est configurable par un fichier.
6. Chaque tir est manqué, touché ou coulé, avec le nom du navire coulé. Les doublons sont refusés et un écran de transition sépare les tours à deux joueurs.
7. La sauvegarde est un fichier texte versionné, sur 3 emplacements. Au chargement, chaque coup est rejoué par le moteur du jeu : un fichier corrompu ou incohérent est refusé, sans plantage.
8. Modules complémentaires : IA facile, moyen et difficile (95, 61 et 45 tirs en moyenne), annulation grâce à la pile, classement persistant grâce à l'ABR.
9. Fiabilité : `fgets` + `strtol`, gestion du EOF, chaque `malloc` vérifié, écriture atomique, zéro fuite sous valgrind, zéro warning en `-Wall -Wextra -std=c99 -pedantic`.
10. Validation : 162 tests unitaires et 16 scénarios de bout en bout, aussi exécutés sous valgrind (`make test`, `make valgrind`).

## Démonstration conseillée (5 minutes)

1. `make test` : tout est vert, avec les moyennes de l'IA.
2. `make run`, menu 3, emplacement 2, tir `J10` : fin de partie, scores enregistrés, sauvegarde supprimée.
3. Menu 4 : classement (ABR), puis recherche du profil « Alice ».
4. Menu 1 : placement manuel avec `A8 H` (dépasse) puis un chevauchement ; tir en double ; `Z` (annulation) ; `S` (sauvegarde) ; `Q` ; reprise.
5. Corrompre `donnees/sauvegarde_1.txt` à la main, puis menu 3 : le fichier est signalé « [illisible] … (ligne N) », sans plantage.

## Questions probables du jury

**1. (A) Pourquoi une liste chaînée pour la flotte plutôt qu'un tableau ?**
Le nombre de navires dépend de `flotte.cfg` : il n'est pas connu à la compilation. Le pointeur de queue permet l'ajout en O(1). La recherche d'un navire par identifiant est en O(n), ce qui est négligeable avec au plus 10 navires. Toutes les opérations parcourent la flotte dans l'ordre (état, sauvegarde, affichage), et la liste s'y prête naturellement. La grille stocke l'identifiant du navire dans chaque case, ce qui donne un accès direct depuis une case.

**2. (A) Comment vérifiez-vous qu'un placement est valide ?**
`placement_verifier` procède en deux temps. D'abord, les deux extrémités du navire doivent être dans la grille : comme il est rectiligne, cela suffit ; sinon la fonction renvoie `PLACEMENT_HORS_GRILLE`. Ensuite, chaque case doit être libre ; sinon on renvoie `PLACEMENT_CHEVAUCHEMENT` avec l'identifiant du navire gênant, pour un message précis. `placement_poser` n'écrit rien avant la fin de la vérification. Le même code valide les navires lors du chargement d'une sauvegarde.

**3. (B) Pourquoi une file pour les tours, alors qu'il n'y a que deux joueurs ?**
La tête de la file est le joueur courant. `file_tourner` passe au suivant en O(1) en déplaçant un maillon, sans `malloc` : l'opération ne peut donc pas échouer. Le même code fonctionnerait à N joueurs. Pour l'annulation, on fait tourner la file jusqu'au tireur du coup annulé. La même structure sert aussi à l'IA moyen, qui y range les cases voisines d'un touché.

**4. (B) Comment fonctionne l'annulation ?**
Chaque coup (joueur, case, résultat, navire) est empilé. `Z` dépile deux coups, celui de l'IA puis le vôtre. `tir_annuler` remet chaque case dans son état d'avant (`MANQUE` redevient `EAU`, `TOUCHE` redevient `NAVIRE`) et décrémente le compteur `touches` du navire. Comme « coulé » n'est jamais stocké, il n'y a rien d'autre à défaire. L'IA reconstruit ensuite sa file de cibles à partir de la grille. L'annulation est refusée sans coup à annuler, à deux joueurs, et après la fin de la partie.

**5. (B) L'IA difficile triche-t-elle ?**
Non. Elle ne lit la grille adverse qu'à travers `tir_vue_case`, exactement la vue du joueur humain. Elle connaît les navires restants, puisque « coulé » est annoncé. Pour chacun, elle énumère toutes les positions encore possibles, c'est-à-dire sans case manquée ni case coulée. Chaque case inconnue reçoit le nombre de positions qui la couvrent, multiplié par 51 si la position passe par un touché. L'IA tire sur la case de poids maximal. Résultat : 45 tirs en moyenne, contre 96 au hasard.

**6. (C) Que se passe-t-il si un fichier de sauvegarde est corrompu ?**
La lecture se fait ligne par ligne avec `fgets` :
- la version est vérifiée, chaque champ est contrôlé et la ligne `FIN` est obligatoire ;
- les navires sont reposés avec `placement_poser` et les coups rejoués avec `partie_jouer_coup`, ce qui détecte chevauchement, doublon, mauvais tour ou résultat faux ;
- en cas d'erreur, la fonction renvoie un code et un numéro de ligne, et la partie à moitié chargée est libérée.

Le menu affiche alors « [illisible] … (ligne N) ». Nous avons testé avec des octets aléatoires sous valgrind : aucun plantage, aucune fuite.

**7. (C) Pourquoi le fichier de scores est-il écrit en parcours préfixe ?**
En préfixe, la racine est écrite en premier : relu dans cet ordre, le fichier redonne exactement le même arbre. En infixe, les noms sortiraient triés, et l'arbre rechargé dégénérerait en liste, avec une recherche en O(n) au lieu de O(log n). Le classement par score s'obtient par un tri par ABR : on réinsère les profils dans un second arbre ordonné par score, dont le parcours infixe donne directement le classement.

**8. (Tous) Comment garantissez-vous l'absence de fuites mémoire ?**
Chaque structure a son couple `_creer` / `_detruire`, et les `_detruire` acceptent `NULL` : on peut donc libérer une partie à moitié construite. Chaque `malloc` est vérifié avec un retour arrière : par exemple, un coup dont l'empilement échoue est retiré de la grille. Une fin de fichier remonte jusqu'à `main`, qui libère tout. `make valgrind` lance 162 tests et 16 scénarios avec `--errors-for-leak-kinds=all` et ne trouve aucune fuite. Nous avons aussi vérifié que ce banc de test détecte bien une fuite introduite volontairement.

## Améliorations possibles

- **Rejeu** d'une partie terminée, coup par coup : l'historique contient déjà toute l'information nécessaire.
- **ABR équilibré** (AVL) ou table de hachage si le nombre de joueurs devient grand. Aujourd'hui, le chargement en préfixe garde l'arbre tel qu'il était.
- **Variantes de règles** en option : rejouer après un tir réussi, interdire aux navires de se toucher, plus de deux joueurs (la file des tours le permet déjà).
- **IA plus fine** : placement intelligent de sa propre flotte, prise en compte de la parité et des navires collés.
- **Confort** : couleurs ANSI désactivables, vrai effacement de l'écran, sauvegarde automatique à chaque tour.
- **Réseau** : partie à deux sur deux machines, par sockets.
- **Intégration continue** : une GitHub Action qui lance `make test` et `make valgrind` à chaque pull request.
