#!/usr/bin/env bash
# =============================================================================
# NKCore/bancs/banc_aligne.sh : NkAllocateAligned / NkFreeAligned sur le Web.
#
#   bash banc_aligne.sh <dossier des .a Release-Web> <dossier de travail> [NkPlatform.cpp] [n]
#
# Construit banc_aligne.cpp par em++ (C:\emsdk), le lie aux NKCore.a et
# NKPlatform.a d'une construction Web (par exemple Build/Lib/Release-Web d'un
# export NKORA), puis le lance sous node. Si un NkPlatform.cpp est donné, il est
# compilé SEUL avec les mêmes options et lié AVANT les archives : ses
# NkAllocateAligned / NkFreeAligned remplacent ceux de NKCore.a. C'est la
# contre-épreuve : l'ancienne chaîne (git show HEAD~:…/NkPlatform.cpp, ou la
# version d'avant le 11/12/2026) doit rendre ROUGE, la nouvelle VERT.
# Verdict : la dernière ligne « BANC ALIGNE VERT|ROUGE » ; un arrêt de node sans
# cette ligne compte ROUGE.
#
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# DATE : 2026-12-11
# =============================================================================
set -u
LIBS=${1:?dossier des .a Release-Web}
TRAVAIL=${2:?dossier de travail}
SOURCE=${3:-}
N=${4:-2000}
ICI="$(cd "$(dirname "$0")" && pwd)"
CORE="$(cd "$ICI/.." && pwd)"
PLATEFORME="$(cd "$CORE/../NKPlatform" && pwd)"
EMSDK_RACINE=${EMSDK_RACINE:-/c/emsdk}
NODE=$(ls "$EMSDK_RACINE"/node/*/node.exe "$EMSDK_RACINE"/node/*/bin/node.exe 2>/dev/null | head -1)
[ -n "$NODE" ] || { echo "node introuvable sous $EMSDK_RACINE/node"; exit 9; }
export EMSDK="$(cygpath -m "$EMSDK_RACINE")"
export EM_CONFIG="$EMSDK/.emscripten"
export PATH="$EMSDK_RACINE/upstream/emscripten:$(dirname "$NODE"):$PATH"
mkdir -p "$TRAVAIL"
OPTIONS=(-std=c++20 -O2 -DNDEBUG -DRELEASE -DNKENTSEU_RELEASE
	-I"$(cygpath -m "$CORE/src")" -I"$(cygpath -m "$CORE/src/NKCore")" -I"$(cygpath -m "$CORE/pch")" -I"$(cygpath -m "$PLATEFORME/src")")
OBJETS=()
if [ -n "$SOURCE" ]; then
	echo "[banc_aligne] NkPlatform.cpp compile seul : $SOURCE"
	em++ "${OPTIONS[@]}" -c "$(cygpath -m "$SOURCE")" -o "$(cygpath -m "$TRAVAIL/NkPlatform_banc.o")" \
		> "$TRAVAIL/compile_source.log" 2>&1 || { tail -5 "$TRAVAIL/compile_source.log"; echo "BANC ALIGNE ROUGE (compilation)"; exit 2; }
	OBJETS+=("$(cygpath -m "$TRAVAIL/NkPlatform_banc.o")")
fi
em++ "${OPTIONS[@]}" "$(cygpath -m "$ICI/banc_aligne.cpp")" "${OBJETS[@]}" \
	"$(cygpath -m "$LIBS/NKCore.a")" "$(cygpath -m "$LIBS/NKPlatform.a")" \
	-sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=node -o "$(cygpath -m "$TRAVAIL/banc_aligne.js")" \
	> "$TRAVAIL/lier.log" 2>&1 || { tail -8 "$TRAVAIL/lier.log"; echo "BANC ALIGNE ROUGE (edition de liens)"; exit 2; }
grep -a -i "warning" "$TRAVAIL/lier.log" "$TRAVAIL/compile_source.log" 2>/dev/null | head -5
"$NODE" "$(cygpath -m "$TRAVAIL/banc_aligne.js")" "$N" > "$TRAVAIL/banc_aligne.out" 2>&1
code=$?
cat "$TRAVAIL/banc_aligne.out"
if [ "$(tail -1 "$TRAVAIL/banc_aligne.out")" = "BANC ALIGNE VERT" ] && [ $code = 0 ]; then
	exit 0
fi
[ "$(tail -1 "$TRAVAIL/banc_aligne.out")" = "BANC ALIGNE ROUGE" ] || echo "BANC ALIGNE ROUGE (node, code $code)"
exit 1
