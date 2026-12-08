#!/usr/bin/env bash
# Scénarios automatisés du plan de tests (docs/PLAN_DE_TESTS.md).
#
# Chaque scénario part d'une COPIE NEUVE des données de test (dossier temporaire),
# envoie un fichier d'entrées au jeu (tests/scenarios/*.txt) et vérifie :
#   - que le programme se termine normalement (code 0, jamais de crash) ;
#   - que les messages attendus apparaissent ;
#   - éventuellement l'état des fichiers après coup.
#
#   ./tests/lancer_scenarios.sh              (depuis la racine du projet, après make)
#   VALGRIND=1 ./tests/lancer_scenarios.sh   (chaque scénario sous valgrind)
set -u
cd "$(dirname "$0")/.." || exit 1

EXEC=./bataille_navale
SCENARIOS=tests/scenarios
INVALIDES=tests/donnees
TMP=$(mktemp -d)
D="$TMP/donnees"
trap 'rm -rf "$TMP"' EXIT

reussis=0
echoues=0

if [ ! -x "$EXEC" ]; then
    echo "Compilez d'abord le jeu : make"
    exit 1
fi

# Dossier de données neuf, copie des données de test de référence.
preparer() {
    rm -rf "$D"
    mkdir -p "$D"
    cp donnees_test/scores.txt donnees_test/sauvegarde_1.txt \
       donnees_test/sauvegarde_2.txt donnees_test/flotte.cfg "$D/"
}

# lancer FICHIER_ENTREES : exécute le jeu (graine fixe) et garde la sortie.
lancer() {
    if [ "${VALGRIND:-0}" = "1" ]; then
        valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
                 --error-exitcode=99 -q \
                 "$EXEC" -d "$D" -g 42 < "$SCENARIOS/$1" > "$TMP/sortie.txt" 2> "$TMP/erreurs.txt"
    else
        "$EXEC" -d "$D" -g 42 < "$SCENARIOS/$1" > "$TMP/sortie.txt" 2> "$TMP/erreurs.txt"
    fi
}

# controler CODE "texte attendu"... : 0 si le code vaut 0 et si tous les textes sont présents.
controler() {
    local code=$1 attendu ok=0
    shift
    if [ "$code" -ne 0 ]; then
        ok=1
        echo "          code de sortie $code (99 = erreur détectée par valgrind)"
        sed 's/^/          /' "$TMP/erreurs.txt" | head -20
    fi
    for attendu in "$@"; do
        if ! grep -qF -- "$attendu" "$TMP/sortie.txt"; then
            ok=1
            echo "          absent de la sortie : $attendu"
        fi
    done
    return $ok
}

# bilan NOM STATUT (0 = réussi)
bilan() {
    if [ "$2" -eq 0 ]; then
        reussis=$((reussis + 1))
        echo "  [OK]    $1"
    else
        echoues=$((echoues + 1))
        echo "  [ECHEC] $1"
    fi
}

echo "Scénarios$([ "${VALGRIND:-0}" = "1" ] && echo " sous valgrind")"

# --- T1 : placement invalide -------------------------------------------------------
preparer
lancer 01_placement_invalide.txt
controler $? "Format attendu" "dépasse de la grille" "chevaucherait votre Porte-avions" \
             "placé en C1 V" "Que la bataille commence"
bilan "T1  placement invalide : format, hors grille, chevauchement" $?

# --- T2 : tir en double ------------------------------------------------------------
preparer
lancer 02_tir_double.txt
controler $? "déjà tiré en A1" "Case invalide"
bilan "T2  tir en double refusé, case hors grille refusée" $?

# --- T3 : sauvegarde puis reprise --------------------------------------------------
preparer
lancer 03a_sauvegarde.txt
controler $? "Partie sauvegardée dans l'emplacement 3"
r1=$?
grep -q "^coups 4$" "$D/sauvegarde_3.txt" 2>/dev/null
r2=$?
ls "$D"/*.tmp > /dev/null 2>&1 && r2=1         # aucun fichier temporaire ne doit rester
lancer 03b_reprise.txt
controler $? "Zoe contre Ordinateur (niveau difficile)" "Partie reprise" "Tour 3" "-> B2"
r3=$?
bilan "T3  sauvegarde en cours de partie puis reprise (journal conservé)" $((r1 + r2 + r3))

# --- T4 : fichiers corrompus -------------------------------------------------------
preparer
cp "$INVALIDES/sauvegarde_tronquee.txt" "$D/sauvegarde_3.txt"
lancer 04_reprise_fichier_invalide.txt
controler $? "[illisible] format invalide ou fichier tronqué" "Impossible de reprendre" "Au revoir"
bilan "T4a sauvegarde tronquée : signalée, pas de crash" $?

preparer
cp "$INVALIDES/sauvegarde_incoherente.txt" "$D/sauvegarde_3.txt"
lancer 04_reprise_fichier_invalide.txt
controler $? "données incohérentes" "(ligne 19)" "Impossible de reprendre"
bilan "T4b sauvegarde incohérente (navires qui se chevauchent)" $?

preparer
cp "$INVALIDES/sauvegarde_version.txt" "$D/sauvegarde_3.txt"
lancer 04_reprise_fichier_invalide.txt
controler $? "version de format non prise en charge"
bilan "T4c version de format inconnue" $?

preparer
head -c 600 /dev/urandom > "$D/sauvegarde_3.txt"
lancer 04_reprise_fichier_invalide.txt
controler $? "[illisible]" "Au revoir"
bilan "T4d octets aléatoires dans une sauvegarde" $?

preparer
cp "$INVALIDES/scores_corrompu.txt" "$D/scores.txt"
lancer 04_classement.txt
controler $? "Fichier de scores illisible" "(ligne 5)" "renommé en" "Aucun joueur enregistré"
r1=$?
[ -f "$D/scores.txt.corrompu" ]
bilan "T4e scores corrompus : mis de côté, jamais écrasés" $((r1 + $?))

# --- T5 : fin de partie ------------------------------------------------------------
preparer
lancer 05_fin_de_partie.txt
controler $? "FIN DE LA PARTIE : Alice a coulé toute la flotte de Bob" \
             "Alice : 1750 points" "Bob : 160 points" "emplacement 2 a été supprimée"
r1=$?
[ ! -e "$D/sauvegarde_2.txt" ]
r2=$?
grep -q "^Alice 8 6 3120 405 129$" "$D/scores.txt"
r3=$?
bilan "T5  fin de partie : vainqueur, scores enregistrés, sauvegarde supprimée" $((r1 + r2 + r3))

# --- Tests complémentaires ---------------------------------------------------------
preparer
lancer 06_fin_entree.txt
controler $? "Niveau de l'ordinateur" "Au revoir"
bilan "T6  fin de l'entrée (EOF / Ctrl+D) au milieu d'une saisie" $?

preparer
lancer 07_annulation.txt
controler $? "Annulé : votre dernier tir" "Rien à annuler" "Annulations utilisées : 1"
bilan "T7  annulation (pile) contre l'ordinateur" $?

preparer
lancer 08_deux_joueurs.txt
controler $? "déjà pris par l'autre joueur" "réservé à l'ordinateur" "Au tour d'Anna" \
             "Au tour de Bob" "Anna a tiré en A1" "annulation n'est possible que contre"
bilan "T8  deux joueurs : noms distincts, écran de transition, pas d'annulation" $?

preparer
cp "$INVALIDES/flotte_invalide.cfg" "$D/flotte.cfg"
lancer 09_regles.txt
controler $? "flotte.cfg invalide (ligne 5)" "Flotte utilisée (5 navires, 17 cases)"
bilan "T9  flotte.cfg invalide : flotte classique utilisée" $?

preparer
cp "$INVALIDES/flotte_perso.cfg" "$D/flotte.cfg"
lancer 09_regles.txt
controler $? "Flotte utilisée (3 navires, 9 cases)" "Fregate"
bilan "T10 flotte.cfg personnalisée prise en compte" $?

preparer
lancer 10_saisies_invalides.txt
controler $? "entre 0 et 5" "Saisie trop longue" "Nom invalide" "entre 1 et 3" "Au revoir"
bilan "T11 saisies invalides au menu, nom, niveau (fgets + strtol)" $?

preparer
lancer 11_regles_classement.txt
controler $? "RÈGLES DU JEU" "CLASSEMENT DES JOUEURS" "1  Karim" "Profil de Karim" \
             "Aucun joueur nommé « Inconnu »"
bilan "T12 règles, classement (ABR) et recherche d'un profil" $?

echo "  $reussis scénario(s) réussi(s), $echoues échec(s)"
[ "$echoues" -eq 0 ]
