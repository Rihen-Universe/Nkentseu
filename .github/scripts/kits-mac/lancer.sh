#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# lancer.sh — Lance un programme des essais de build-kits-mac avec un délai (macOS n'a pas `timeout`), sa sortie
# dans un journal. Au délai dépassé : TERM puis KILL, au programme ET à ses enfants (`jenga run` lance l'exécutable
# comme enfant de Python), et le code 124.
#
#   bash lancer.sh <delai en s> <journal> <programme> [arguments...]
# Rend le code du programme, ou 124 au délai dépassé.
# =============================================================================
set -u
DELAI="${1:?delai manquant}"
JOURNAL="${2:?journal manquant}"
shift 2
mkdir -p "$(dirname "$JOURNAL")"
"$@" > "$JOURNAL" 2>&1 &
PID=$!
ECOULE=0
while [ "$ECOULE" -lt "$DELAI" ] && kill -0 "$PID" 2> /dev/null; do
	sleep 1
	ECOULE=$((ECOULE + 1))
done
if kill -0 "$PID" 2> /dev/null; then
	pkill -TERM -P "$PID" 2> /dev/null
	kill -TERM "$PID" 2> /dev/null
	sleep 2
	pkill -KILL -P "$PID" 2> /dev/null
	kill -KILL "$PID" 2> /dev/null
	wait "$PID" 2> /dev/null
	echo "delai depasse ($DELAI s) : $*" >> "$JOURNAL"
	exit 124
fi
wait "$PID"
exit $?
