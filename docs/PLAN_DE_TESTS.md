# Plan de tests

Deux niveaux de tests sont lancés par `make test` :

1. **Tests unitaires** (`tests/tests_unitaires.c`, 162 vérifications). Ils appellent directement les fonctions du modèle, sans clavier ni affichage.
2. **Scénarios de bout en bout** (`tests/lancer_scenarios.sh`, 16 scénarios). Le vrai programme reçoit un fichier d'entrées (`tests/scenarios/*.txt`) et travaille sur une copie neuve des données de test. Le script vérifie les messages affichés, le code de sortie et l'état des fichiers.

`make valgrind` relance tout sous valgrind. La moindre fuite ou erreur mémoire fait échouer le test (code 99).

```bash
make test        # tests unitaires + scénarios
make valgrind    # la même chose sous valgrind
```

Commande valgrind pour une session manuelle :

```bash
valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
         --error-exitcode=1 ./bataille_navale -d donnees
```

Résultat attendu : `All heap blocks were freed -- no leaks are possible` et `ERROR SUMMARY: 0 errors`.

## Scénarios demandés par l'énoncé

| N° | Cas testé | Entrées (fichier) | Résultat attendu | Vérifié par |
|---|---|---|---|---|
| T1 | **Placement invalide** | `01_placement_invalide.txt` : `K3 H`, `A8 H` (porte-avions), `A3 V` sur le porte-avions, `B3 X` | « Format attendu… », « Le navire dépasse de la grille », « chevaucherait votre Porte-avions ». Le navire est redemandé à chaque fois et `C1 V` est accepté | scénario + `tester_flotte_et_placement` |
| T2 | **Tir en double** | `02_tir_double.txt` : `A1` deux fois, puis `K5` | « Vous avez déjà tiré en A1 », « Case invalide ». Aucun tour n'est consommé | scénario + `tester_tirs`, `tester_partie` |
| T3 | **Sauvegarde / reprise** | `03a_sauvegarde.txt` (2 tirs, `S`, emplacement 3), puis `03b_reprise.txt` | Le fichier `sauvegarde_3.txt` contient `coups 4` et aucun `.tmp` ne reste. La reprise affiche « Tour 3 » et le journal contient `-> B2` | scénario + aller-retour mémoire identique (`memcmp` des grilles) |
| T4 | **Fichier corrompu** | Sauvegarde tronquée, incohérente (chevauchement), version `v9`, octets aléatoires ; `scores.txt` corrompu | L'emplacement est marqué « [illisible] » avec la raison et la ligne, la reprise est refusée sans crash. Le fichier de scores corrompu est renommé `scores.txt.corrompu` | scénarios T4a à T4e + 22 cas d'erreur dans `tester_sauvegarde` |
| T5 | **Fin de partie** | `05_fin_de_partie.txt` : reprise de `sauvegarde_2.txt` (proche de la fin), tir `J10` | « FIN DE LA PARTIE : Alice a coulé toute la flotte de Bob », 1750 points pour Alice et 160 pour Bob. La ligne `Alice 8 6 3120 405 129` est écrite et `sauvegarde_2.txt` est supprimée | scénario + `tester_partie` |

## Tests complémentaires

| N° | Cas testé | Résultat attendu |
|---|---|---|
| T6 | Fin de l'entrée (Ctrl+D / EOF) au milieu d'une saisie | « Au revoir ! », code 0 et aucune fuite. Vérifié aussi pendant un placement, un tir et un écran de transition |
| T7 | Annulation contre l'IA (`Z` deux fois, puis `L`) | « Annulé… », puis « Rien à annuler », puis « Annulations utilisées : 1 » |
| T8 | Mode deux joueurs | Nom en double refusé, « Ordinateur » réservé, écrans de transition, compte rendu du tir adverse, annulation refusée |
| T9 | `flotte.cfg` invalide (nom en double, ligne 5) | Message avec la ligne, puis la flotte classique est utilisée (5 navires, 17 cases) |
| T10 | `flotte.cfg` personnalisée | Les règles affichent 3 navires, 9 cases, dont « Fregate » |
| T11 | Saisies invalides | `abc`, `9`, `-1`, une ligne de 200 caractères, un nom avec espace, un nom accentué, le niveau `7` : tout est refusé avec un message, puis redemandé |
| T12 | Règles, classement (ABR) et recherche d'un profil | Karim est 1er, son profil s'affiche, « Aucun joueur nommé « Inconnu » » |

## Couverture des tests unitaires

| Fonction de test | Ce qui est vérifié |
|---|---|
| `tester_utils` | `strtol` strict (débordement, caractères en trop), noms valides, découpage, copie bornée |
| `tester_coordonnees` | `B3`, `j10`, ` a1 ` sont acceptés ; `K1`, `A0`, `A11`, `3B`, `B3x`, `B100` sont refusés ; conversions inverses |
| `tester_flotte_et_placement` | Doublons, hors grille, chevauchement (avec le navire gênant), navire déjà placé, saisie `B3 H`, 300 placements aléatoires sans chevauchement |
| `tester_tirs` | Manqué, touché, coulé, doublon, hors grille, annulation d'un tir, vue publique (un navire intact reste invisible) |
| `tester_file` / `tester_pile` | Ordre FIFO et LIFO, `file_tourner`, `historique_vers_tableau` dans l'ordre chronologique |
| `tester_abr` | Insertion, doublon insensible à la casse, recherche, infixe = ordre alphabétique, classement, préfixe = même hauteur au rechargement, fichiers corrompus |
| `tester_partie` | Noms identiques ou réservés refusés, pas de tir avant le placement ni après la fin, alternance des tours, annulation, partie jouée jusqu'au bout |
| `tester_ia` | 300 parties : l'IA ne tire jamais deux fois au même endroit. Moyennes mesurées : facile 95,6 tirs, moyen 61,5, difficile 45,1 |
| `tester_sauvegarde` | Aller-retour identique ; commentaire en fin de ligne accepté ; 15 variantes corrompues générées (version, sans `FIN`, texte après `FIN`, chevauchement, dépassement, tir en double, résultat faux, mauvais tour, `prochain` faux, niveau incohérent, ordinateur déclaré humain, coup manquant, mode invalide, valeur mise en commentaire, ligne trop longue), plus un fichier binaire, un fichier vide, un fichier absent et les 4 fichiers de `tests/donnees/`. On vérifie aussi l'écriture dans un dossier inexistant et le refus de sauvegarder une partie finie |
