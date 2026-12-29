#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# paquet-nkcode-interne.sh : l'archive INTERNE de NKCode (28/12/2026), pour Linux et macOS.
#
#   paquet-nkcode-interne.sh <racine de l'arbre construit> <nom du systeme> <dossier de sortie>
#
# Meme contenu que le paquet de build-remote.yml (etape « Empaqueter ce qui a ete produit ») : le dossier de
# l'executable, data/, tools/python-embed (le Python embarque, s'il a ete pose dans Externals/Libs/PythonEmbed),
# tools/jenga-src (Jenga extrait du wheel dans Build/_jenga-embed) et le lanceur tools/jenga. Sur macOS :
# libpython par @rpath, rpath absolus retires, signature ad hoc. Pas de dmg ici : une archive et un lanceur.
# Ecrit : <sortie>/NKCode-<systeme>.tar.gz. Ne se publie pas : l'appelant le chiffre.
# =============================================================================
set -eu

RACINE=${1:?racine de l arbre construit}
SYSTEME=${2:?nom du systeme}
SORTIE=${3:?dossier de sortie}

NOM="NKCode-$SYSTEME"
TRAVAIL=$(mktemp -d)
trap 'rm -rf "$TRAVAIL"' EXIT
P="$TRAVAIL/$NOM"
mkdir -p "$P" "$SORTIE"

cd "$RACINE"
OUT=$(find Build/Bin -maxdepth 2 -type d -name NKCode -path '*Release*' | head -1)
[ -n "$OUT" ] || { echo "paquet-nkcode-interne : aucun dossier Build/Bin/Release-*/NKCode" >&2; exit 1; }
cp -R "$OUT" "$P/NKCode"
APP="$P/NKCode"
[ -f "$APP/NKCode" ] || { echo "paquet-nkcode-interne : executable NKCode introuvable" >&2; exit 1; }

[ -d "$APP/data" ] || cp -R Applications/NKCode/data "$APP/data"
case "$(uname -s)" in Darwin) PYSRC=Externals/Libs/PythonEmbed/macos ;; *) PYSRC=Externals/Libs/PythonEmbed/linux ;; esac
PYTHON=non
mkdir -p "$APP/tools"
if [ -d "$PYSRC" ]; then
	[ -d "$APP/tools/python-embed" ] || cp -R "$PYSRC" "$APP/tools/python-embed"
	PYTHON=oui
fi
JENGA=non
if [ -d Build/_jenga-embed/Jenga ]; then
	mkdir -p "$APP/tools/jenga-src"
	[ -d "$APP/tools/jenga-src/Jenga" ] || cp -R Build/_jenga-embed/Jenga "$APP/tools/jenga-src/Jenga"
	JENGA=oui
fi
# La commande « jenga » du paquet : le Python embarque, les sources Jenga du paquet, aucun Python du systeme.
printf '%s\n' '#!/bin/sh' \
	'# Jenga par le Python embarque du paquet NKCode (aucun Python du systeme requis).' \
	'DIR="$(cd "$(dirname "$0")" && pwd)"' \
	'PYTHONPATH="$DIR/jenga-src" exec "$DIR/python-embed/bin/python3" -m Jenga "$@"' > "$APP/tools/jenga"
chmod +x "$APP/tools/jenga"

if [ "$(uname -s)" = Darwin ]; then
	BIN="$APP/NKCode"
	PYDEP=$(otool -L "$BIN" | awk '/libpython/{print $1; exit}')
	case "$PYDEP" in
		"" | @rpath/*) : ;;
		*) install_name_tool -change "$PYDEP" "@rpath/$(basename "$PYDEP")" "$BIN" ;;
	esac
	# Un rpath absolu de la machine de construction trouverait libpython a la place du paquet : on le retire.
	for r in $(otool -l "$BIN" | awk '/cmd LC_RPATH/{f=1} f && $1=="path"{print $2; f=0}'); do
		case "$r" in @*) : ;; *) install_name_tool -delete_rpath "$r" "$BIN" ;; esac
	done
	# Le NKCode.app que Jenga pose a cote de l'executable est incomplet (ni data/ ni tools/) : il sort du paquet.
	rm -rf "$APP/NKCode.app"
	find "$APP" -type f -print0 | while IFS= read -r -d '' f; do
		if file -b "$f" | grep -q "Mach-O"; then codesign --force -s - "$f" 2> /dev/null || true; fi
	done
fi

printf '%s\n' '#!/bin/sh' \
	'# Lanceur interne de NKCode : l application lit data/ et tools/ a cote de son executable.' \
	'exec "$(cd "$(dirname "$0")" && pwd)/NKCode/NKCode" "$@"' > "$P/nkcode.sh"
chmod +x "$P/nkcode.sh" "$APP/NKCode"

{
	echo "NKCode, paquet INTERNE ($SYSTEME), $(date -u +%Y-%m-%d)"
	echo "Usage interne a l'entreprise seulement : ne pas diffuser."
	echo
	echo "Lancer : ./nkcode.sh"
	echo "Python embarque : $PYTHON ; Jenga embarque : $JENGA (sans les deux, les boutons Construire et Executer ne marchent pas)."
	echo "Pour construire du C++ depuis NKCode, il faut un compilateur sur la machine :"
	echo "  macOS : les outils de ligne de commande d'Xcode (xcode-select --install) ;"
	echo "  Linux : clang, et pour une fenetre libx11-dev, libxext-dev, libgl1-mesa-dev."
	echo "macOS, si le systeme refuse d'ouvrir : xattr -dr com.apple.quarantine ."
	if [ "$(uname -s)" = Linux ]; then echo "Linux : construit avec $(getconf GNU_LIBC_VERSION 2>/dev/null || echo 'glibc inconnue') ; il faut cette version ou une plus recente."; fi
	if [ -n "${PAQUET_NOTE:-}" ]; then echo "$PAQUET_NOTE"; fi
} > "$P/LISEZMOI.txt"

tar -C "$TRAVAIL" -czf "$SORTIE/$NOM.tar.gz" "$NOM"
echo "paquet : $NOM.tar.gz ($(wc -c < "$SORTIE/$NOM.tar.gz" | tr -d ' ') octets) ; python embarque $PYTHON ; jenga embarque $JENGA"
