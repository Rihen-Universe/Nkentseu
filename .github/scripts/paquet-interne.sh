#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# paquet-interne.sh : l'archive INTERNE de NKAgency et de TAIM (28/12/2026), pour Linux et macOS.
#
#   paquet-interne.sh <racine de l'arbre construit> <nom du systeme> <dossier de sortie>
#
# Usage interne a l'entreprise seulement : ce paquet ne se publie jamais (ni version, ni artefact en clair).
# L'archive garde la disposition de la racine (Build/Bin/<config>/<application>, Resources, Applications/.../interface) :
# les deux applications se lancent « depuis la racine », leurs lanceurs s'y placent d'abord.
# Ecrit : <sortie>/NKAgency-TAIM-<systeme>.tar.gz, et son contenu sur la sortie standard (noms de fichiers seulement).
# =============================================================================
set -eu

RACINE=${1:?racine de l arbre construit}
SYSTEME=${2:?nom du systeme}
SORTIE=${3:?dossier de sortie}

NOM="NKAgency-TAIM-$SYSTEME"
TRAVAIL=$(mktemp -d)
trap 'rm -rf "$TRAVAIL"' EXIT
P="$TRAVAIL/$NOM"
mkdir -p "$P" "$SORTIE"

cd "$RACINE"
CONFIG=$(find Build/Bin -maxdepth 1 -type d -name 'Release-*' | head -1)
[ -n "$CONFIG" ] || { echo "paquet-interne : aucun dossier Build/Bin/Release-*" >&2; exit 1; }

# Les binaires : les trois dossiers de sortie, sans les bancs (ils servent a la preuve, pas a l'usage).
for d in NKAgency TAIM NKMission; do
	[ -d "$CONFIG/$d" ] || { echo "paquet-interne : $CONFIG/$d absent" >&2; exit 1; }
	mkdir -p "$P/$CONFIG/$d"
	cp -R "$CONFIG/$d/." "$P/$CONFIG/$d/"
	find "$P/$CONFIG/$d" -mindepth 1 -maxdepth 1 \( -name '*Banc' -o -name '*Banc.*' \) -exec rm -rf {} +
done

# Ce que les applications lisent au lancement, aux memes chemins que dans l'arbre.
mkdir -p "$P/Resources/Fonts" "$P/Applications/NKAgency"
cp -R Resources/Fonts/newfonts "$P/Resources/Fonts/"
cp -R Applications/NKAgency/interface "$P/Applications/NKAgency/"

# L'executable d'une application : le fichier nu (Linux), ou celui du paquet .app (macOS).
executable() { # executable <dossier> <nom>
	if [ -f "$P/$CONFIG/$1/$2" ]; then echo "$CONFIG/$1/$2"
	elif [ -f "$P/$CONFIG/$1/$2.app/Contents/MacOS/$2" ]; then echo "$CONFIG/$1/$2.app/Contents/MacOS/$2"
	else echo "paquet-interne : executable $2 introuvable" >&2; exit 1; fi
}
lanceur() { # lanceur <fichier> <executable relatif>
	printf '%s\n' '#!/bin/sh' \
		'# Lanceur interne : se place a la racine du paquet, puis lance l application avec les memes arguments.' \
		'cd "$(dirname "$0")" || exit 1' \
		"exec \"./$2\" \"\$@\"" > "$P/$1"
	chmod +x "$P/$1"
}
EXE_AGENCY=$(executable NKAgency NKAgency)
EXE_TAIM=$(executable TAIM TAIM)
lanceur nkagency.sh "$EXE_AGENCY"
lanceur taim.sh "$EXE_TAIM"
chmod +x "$P/$EXE_AGENCY" "$P/$EXE_TAIM"

{
	echo "NKAgency et TAIM, paquet INTERNE ($SYSTEME), $(date -u +%Y-%m-%d)"
	echo "Usage interne a l'entreprise seulement : ne pas diffuser."
	echo
	echo "Lancer : ./nkagency.sh    ou    ./taim.sh"
	echo "Sans carte graphique : ./taim.sh --backend=software"
	echo "Les lanceurs se placent dans ce dossier : les applications y lisent Resources/ et Applications/."
	echo "macOS, si le systeme refuse d'ouvrir : xattr -dr com.apple.quarantine ."
	echo "Linux : il faut X11 et OpenGL (libX11, libXext, libGL)."
	# La glibc de la machine de construction borne les systemes ou le paquet se lance : on l'ecrit.
	if [ "$(uname -s)" = Linux ]; then echo "Linux : construit avec $(getconf GNU_LIBC_VERSION 2>/dev/null || echo 'glibc inconnue') ; il faut cette version ou une plus recente."; fi
	# PAQUET_NOTE : une ligne de plus, dite par qui fabrique le paquet (ce qui a ete essaye, ou non).
	if [ -n "${PAQUET_NOTE:-}" ]; then echo "$PAQUET_NOTE"; fi
} > "$P/LISEZMOI.txt"

tar -C "$TRAVAIL" -czf "$SORTIE/$NOM.tar.gz" "$NOM"
tar -tzf "$SORTIE/$NOM.tar.gz" | grep -v -E '/(newfonts|interface)/.+' | sed -n '1,40p'
echo "paquet : $NOM.tar.gz ($(wc -c < "$SORTIE/$NOM.tar.gz" | tr -d ' ') octets)"
