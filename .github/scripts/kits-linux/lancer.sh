#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# lancer.sh (Linux) : lance un programme des essais de build-kits-linux avec un délai, sa sortie dans un journal.
# Le lanceur des kits Mac (kits-mac/lancer.sh) en plus de deux choses, pour qu'un programme qui ne finit pas DISE
# où il en était (run 51655931555, ubuntu-22.04 : le projet 3D tué au délai laissait un journal vide ou coupé au
# milieu d'une ligne, sa sortie étant restée dans le tampon) :
#   - la sortie est écrite ligne à ligne (stdbuf -oL -eL ; l'exécutable lancé par `jenga run` en hérite) ;
#   - au délai dépassé, la pile de chaque fil du programme et de ses enfants (gdb, s'il est là) est écrite dans
#     <journal>.pile.txt, AVANT l'arrêt.
# Au délai dépassé : TERM puis KILL, au programme ET à ses enfants, et le code 124. Une ligne « duree N s » est
# ajoutée au journal dans tous les cas.
#
#   bash lancer.sh <delai en s> <journal> <programme> [arguments...]
# Rend le code du programme, ou 124 au délai dépassé.
# =============================================================================
set -u
DELAI="${1:?delai manquant}"
JOURNAL="${2:?journal manquant}"
shift 2
mkdir -p "$(dirname "$JOURNAL")"
LIGNE=()
command -v stdbuf > /dev/null 2>&1 && LIGNE=(stdbuf -oL -eL)
"${LIGNE[@]}" "$@" > "$JOURNAL" 2>&1 &
PID=$!
ECOULE=0
while [ "$ECOULE" -lt "$DELAI" ] && kill -0 "$PID" 2> /dev/null; do
	sleep 1
	ECOULE=$((ECOULE + 1))
done
if kill -0 "$PID" 2> /dev/null; then
	if command -v gdb > /dev/null 2>&1; then
		for P in "$PID" $(pgrep -P "$PID" 2> /dev/null); do
			{
				echo "=== pile du processus $P : $(tr '\0' ' ' < "/proc/$P/cmdline" 2> /dev/null | cut -c1-200)"
				sudo -n gdb -batch -p "$P" -ex "info threads" -ex "thread apply all bt 14" 2>&1 | grep -v "^\[New LWP\|^warning:" | head -400
			} >> "$JOURNAL.pile.txt"
		done
	else
		echo "gdb absent : pas de pile" >> "$JOURNAL.pile.txt"
	fi
	pkill -TERM -P "$PID" 2> /dev/null
	kill -TERM "$PID" 2> /dev/null
	sleep 2
	pkill -KILL -P "$PID" 2> /dev/null
	kill -KILL "$PID" 2> /dev/null
	wait "$PID" 2> /dev/null
	echo "delai depasse ($DELAI s) : $*" >> "$JOURNAL"
	echo "duree $ECOULE s" >> "$JOURNAL"
	exit 124
fi
wait "$PID"
CODE=$?
echo "duree $ECOULE s" >> "$JOURNAL"
exit $CODE
