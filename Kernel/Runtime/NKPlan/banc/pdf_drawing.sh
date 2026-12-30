#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# Le dossier PDF d'un plan : imprime le HTML écrit par NKPlan (NkPlanHtmlDrawingSet, A3 paysage, une page par niveau)
# avec Chrome SANS FENÊTRE (--headless=new), dans un profil JETABLE (un dossier neuf, effacé ensuite : un profil
# partagé peut être verrouillé par un autre Chrome). Puis, si pdftoppm est là, une image PNG par page pour la regarder.
#   bash Kernel/Runtime/NKPlan/banc/pdf_drawing.sh <dossier.html> <sortie.pdf> [<base des png> [<dpi>]]
# Code 0 si le PDF est écrit (et plus récent que le lancement).
set -u
HTML="${1:?dossier.html}"; PDF="${2:?sortie.pdf}"; PNG="${3:-}"; DPI="${4:-60}"
CHROME="/c/Program Files/Google/Chrome/Application/chrome.exe"
[ -x "$CHROME" ] || { echo "Chrome introuvable : $CHROME"; exit 1; }
PROFIL=$(mktemp -d "${TMPDIR:-/tmp}/nkplan_chrome_XXXXXX")
avant=$(date +%s)
URL="file:///$(cygpath -m "$HTML" 2>/dev/null || echo "$HTML")"
SORTIE_W=$(cygpath -w "$PDF" 2>/dev/null || echo "$PDF")
PROFIL_W=$(cygpath -w "$PROFIL" 2>/dev/null || echo "$PROFIL")
timeout 120 "$CHROME" --headless=new --disable-gpu --disable-background-networking --no-first-run --mute-audio \
	"--user-data-dir=$PROFIL_W" --no-pdf-header-footer "--print-to-pdf=$SORTIE_W" "$URL" > /dev/null 2>&1
rm -rf "$PROFIL"
if [ ! -f "$PDF" ] || [ "$(date -r "$PDF" +%s)" -lt "$avant" ]; then echo "PDF NON ÉCRIT : $PDF"; exit 1; fi
echo "PDF $PDF ($(( $(stat -c %s "$PDF") / 1024 )) Ko)"
if [ -n "$PNG" ] && command -v pdftoppm > /dev/null; then
	pdftoppm -r "$DPI" -png "$PDF" "$PNG" && echo "PNG $PNG-*.png"
fi
exit 0
