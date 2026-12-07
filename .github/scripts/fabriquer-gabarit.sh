#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#
# fabriquer-gabarit.sh -- UN GABARIT D'EXPORT UNKENY, HORS DE WINDOWS (04/12/2026, unkeny-precompile-4)
# =============================================================================
# POURQUOI IL EXISTE
#   Un gabarit d'export est un UnkenyPlayer deja compile, par plateforme et par profil, livre avec l'editeur
#   (Applications/UnkenyEditor/src/Livraison/NkEditeurGabarit.h). Sous Windows, l'editeur le fabrique lui-meme :
#       UnkenyEditor --fabriquer-gabarit=windows --profil=developpement|expedition
#   Pour Linux, macOS et le Web, le flux du nuage (.github/workflows/unkeny-gabarits.yml) construit le joueur sur
#   la plateforme et appelle CE script, qui ecrit le MEME sceau (gabarit.txt) que NkFabriquerGabarit
#   (NkEditeurGabarit.cpp) : memes cles, meme ordre, ecrit en dernier par renommage.
#
#   ⚠️ DEUX ECRIVAINS DU MEME FORMAT (une dette, ecrite) : le C++ pour Windows, ce script ailleurs. Le JUGE reste
#   unique : NkLireGabarit (l'editeur relit, refuse une version, un format ou une empreinte qui ne sont pas les
#   siens). Preuve locale de l'accord : ce script, lance en « windows » sur le joueur Windows, donne un gabarit que
#   tools/banc_unkeny_gabarit.sh (GABARIT=...) accepte (s1, r2). La dette tombe quand l'editeur saura
#   --fabriquer-gabarit=linux|macos|web (ce script garde alors son role pour le seul Web, que l'editeur ne lance pas).
#
# USAGE
#   fabriquer-gabarit.sh <windows|linux|macos|web> <Debug|Release> <source> <racine des gabarits> [depot]
#     source : le fichier du joueur (windows, linux), son paquet UnkenyPlayer.app (macos), ou le dossier de sortie
#              de la construction Web (UnkenyPlayer.html, .js, .wasm, .data s'il y en a).
#     depot  : la racine des sources (pour le Web : la version et le format se lisent dans les en-tetes).
#   Ecrit <racine>/<Windows|Linux|MacOS|Web>-<Config>/ et son gabarit.txt. Sortie : « GABARIT FABRIQUE : ... ».
#
# LE WEB : le joueur Web ne se lance pas en ligne de commande (--gabarit-info) ; sa version et son format cuit
#   sont lus dans les en-tetes du meme commit (NK_UNKENY_VERSION, NK_LIVRAISON_VERSION), et le sceau le dit
#   (« info=sources »). L'empreinte couvre UnkenyPlayer.wasm.
# =============================================================================
set -u
set -o pipefail
PLATEFORME="${1:?plateforme (windows, linux, macos, web)}"
CONFIG="${2:?config (Debug, Release)}"
SOURCE="${3:?source (le joueur construit)}"
RACINE="${4:?racine des gabarits}"
DEPOT="${5:-.}"

case "$PLATEFORME" in
	windows) SYSTEME=Windows; EXE=UnkenyPlayer.exe ;;
	linux)   SYSTEME=Linux;   EXE=UnkenyPlayer ;;
	macos)   SYSTEME=MacOS;   EXE=UnkenyPlayer.app/Contents/MacOS/UnkenyPlayer ;;
	web)     SYSTEME=Web;     EXE=UnkenyPlayer.wasm ;;
	*) echo "GABARIT EN ECHEC : plateforme inconnue « $PLATEFORME » (windows, linux, macos, web)"; exit 2 ;;
esac
case "$CONFIG" in Debug|Release) ;; *) echo "GABARIT EN ECHEC : config « $CONFIG » (Debug ou Release)"; exit 2 ;; esac
[ -e "$SOURCE" ] || { echo "GABARIT EN ECHEC : joueur introuvable : $SOURCE (construire UnkenyPlayer d'abord)"; exit 1; }

D="${RACINE%/}/$SYSTEME-$CONFIG"
mkdir -p "$D"
# Le sceau d'abord retire : tant que la copie n'est pas finie, ce dossier n'est pas un gabarit.
rm -f "$D/gabarit.txt"
case "$PLATEFORME" in
	windows|linux) cp -p "$SOURCE" "$D/$EXE" ;;
	macos)         rm -rf "$D/UnkenyPlayer.app" && cp -R "$SOURCE" "$D/UnkenyPlayer.app" ;;
	web)
		n=0
		for f in "$SOURCE"/UnkenyPlayer.*; do
			[ -f "$f" ] || continue
			cp -p "$f" "$D/" && n=$((n + 1))
		done
		[ -f "$D/UnkenyPlayer.html" ] && [ -f "$D/UnkenyPlayer.js" ] && [ -f "$D/UnkenyPlayer.wasm" ] ||
			{ echo "GABARIT EN ECHEC : la sortie Web n'a pas UnkenyPlayer.html, .js et .wasm ($n fichier(s) dans $SOURCE)"; exit 1; } ;;
esac
[ -f "$D/$EXE" ] || { echo "GABARIT EN ECHEC : copie impossible : $D/$EXE manque"; exit 1; }

# Ce que le joueur DIT de lui-meme (le chiffre vient du produit) ; le Web, depuis ses en-tetes.
VERSION=""; FORMAT=""; INFO=joueur
if [ "$PLATEFORME" = web ]; then
	INFO=sources
	# Les definitions seules (« NK_UNKENY_VERSION = "1.0.0" », « NK_LIVRAISON_VERSION = 1 »), pas une mention en commentaire.
	VERSION=$(grep -rhoE 'NK_UNKENY_VERSION *= *"[^"]+"' "$DEPOT/Engine/Unkeny/src/Unkeny/Livraison" 2>/dev/null | head -1 | sed -E 's/.*"([^"]+)"/\1/')
	FORMAT=$(grep -rhoE 'NK_LIVRAISON_VERSION *= *[0-9]+' "$DEPOT/Engine/Unkeny/src/Unkeny/Livraison" 2>/dev/null | head -1 | grep -oE '[0-9]+$')
else
	chmod +x "$D/$EXE" 2>/dev/null
	DIT=$( cd "$D" && "./$EXE" --gabarit-info 2>/dev/null | tr -d '\r' )
	code=$?
	VERSION=$(printf '%s\n' "$DIT" | sed -n 's/^version=//p' | head -1)
	FORMAT=$(printf '%s\n' "$DIT" | sed -n 's/^format_cuit=//p' | head -1)
	[ "$code" = 0 ] || VERSION=""
fi
if [ -z "$VERSION" ] || [ -z "$FORMAT" ]; then
	echo "GABARIT EN ECHEC : version ou format inconnus (info=$INFO : le joueur ne dit pas ce qu'il est, ou les en-tetes manquent)"
	exit 1
fi
if command -v sha256sum >/dev/null 2>&1; then SHA=$(sha256sum "$D/$EXE" | cut -d' ' -f1); else SHA=$(shasum -a 256 "$D/$EXE" | cut -d' ' -f1); fi
TAILLE=$(wc -c < "$D/$EXE" | tr -d ' ')
[ "${#SHA}" = 64 ] || { echo "GABARIT EN ECHEC : empreinte illisible : $D/$EXE"; exit 1; }

# Le sceau, memes cles et meme ordre que NkFabriquerGabarit ; « info » en plus (le lecteur ignore les cles inconnues).
{
	printf '%s\n' "# Gabarit d'export Unkeny : un UnkenyPlayer precompile. NE PAS RETOUCHER : le sha256 scelle l'executable."
	printf '%s\n' "gabarit=1" "plateforme=$SYSTEME" "config=$CONFIG" "executable=$EXE" "version=$VERSION" \
		"format_cuit=$FORMAT" "taille=$TAILLE" "sha256=$SHA" "info=$INFO"
} > "$D/gabarit.txt.ecriture" && mv -f "$D/gabarit.txt.ecriture" "$D/gabarit.txt" ||
	{ echo "GABARIT EN ECHEC : sceau impossible a ecrire : $D/gabarit.txt"; exit 1; }
echo "GABARIT FABRIQUE : gabarit $SYSTEME-$CONFIG, Unkeny $VERSION, format $FORMAT, sha256 $SHA ($INFO), dans $D"
