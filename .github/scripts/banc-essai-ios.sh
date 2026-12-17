#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# banc-essai-ios.sh : essayer essai-ios.sh SANS MAC (16/12/2026, nkora-ios-2). Un Mac s'attend longtemps et une faute de
# script y coûte un lancement entier : ici, « xcrun », « perl » et PlistBuddy sont FACTICES (un simulateur de papier, deux
# images différentes, un journal d'application comme NKLogger l'écrit). On juge le script, pas l'application.
#
#   bash .github/scripts/banc-essai-ios.sh [python]
#
# Les cas : tout va bien ; journal vide ; journal sans la ligne du retour ; textes à 34 pixels ; une sauvegarde qui ne
# revient pas à la seconde ouverture ; aucun iPhone. Chaque cas rouge doit l'être pour SA raison, et le cas sain doit être entièrement vert.
# =============================================================================
set -u
ICI=$(cd "$(dirname "$0")" && pwd)
PY="${1:-python3}"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir -p "$T/outils" "$T/Jeu.app" "$T/bac/Library/Caches/logs" "$T/types"
: > "$T/Jeu.app/Jeu"; : > "$T/Jeu.app/Info.plist"

# --- Les outils factices ------------------------------------------------------
cat > "$T/outils/plistbuddy" << 'FIN'
#!/usr/bin/env bash
case "$2" in *CFBundleIdentifier) echo com.essai.jeu ;; *CFBundleExecutable) echo Jeu ;; *) echo present ;; esac
FIN
cat > "$T/outils/sleep" << 'FIN'
#!/usr/bin/env bash
exit 0
FIN
cat > "$T/outils/perl" << 'FIN'
#!/usr/bin/env bash
shift 2; shift; exec "$@"
FIN
printf '#!/usr/bin/env bash\nexec "%s" "$@"\n' "$(command -v "$PY")" > "$T/outils/python3"
cat > "$T/outils/xcrun" << 'FIN'
#!/usr/bin/env bash
# simctl de papier : $T = le dossier du banc, $CAS = le cas joué
shift # simctl
verbe="$1"; shift
case "$verbe" in
	list) cat "$T/liste.json" ;;
	create) echo "$2" > "$T/type"; echo 0 > "$T/ouvertures"; echo UDID-1 ;;
	io) n=$(cat "$T/photos" 2>/dev/null || echo 0); n=$((n + 1)); echo "$n" > "$T/photos"
		# sans-capture : le fichier de la partie n'est jamais écrit (le raté de NkLudo petit, 16/12/2026)
		if [ "$CAS" = sans-capture ]; then case "$3" in *3-partie.png) exit 1 ;; esac; fi
		python3 "$T/image.py" "$3" "$n" ;;
	spawn) if [ "$2" = launchctl ]; then
			# mort-1 : l'application se ferme à son premier lancement seulement (NkDames, 16/12/2026)
			[ "$CAS" = mort-1 ] && [ "$(cat "$T/ouvertures")" = 1 ] && exit 0
			printf '4242\t0\tUIKitApplication:com.essai.jeu[1]\n'
		fi ;;
	get_app_container) echo "$T/bac" ;;
	launch)
		sortie=/dev/null; jeu=0
		for a in "$@"; do case "$a" in --stdout=*) sortie="${a#--stdout=}" ;; com.essai.jeu) jeu=1 ;; esac; done
		[ "$jeu" = 1 ] || exit 0
		# « launch » sans --stdout : l'application rappelée au premier plan, pas une nouvelle ouverture.
		[ "$sortie" != /dev/null ] || exit 0
		n=$(($(cat "$T/ouvertures") + 1)); [ "$CAS" = sans-sauvegarde ] && n=1; echo "$n" > "$T/ouvertures"
		case "$(cat "$T/type")" in *Max) e="1320 x 2868, densite 3"; c=47.52 ;; *) e="750 x 1334, densite 2"; c=27 ;; esac
		[ "$CAS" = textes-34 ] && [ "$c" = 47.52 ] && c=34
		{ echo "[nkcanvasgui] polices : corps $c px, ecran $e"
		  echo "petit jeu : ouverture $n, sauvegarde ecrite"
		  echo "[nkcanvasapp] --toucher : pose en (1, 2) a 12 s"
		  echo "[nkcanvasapp] arriere-plan : rendu suspendu"
		  [ "$CAS" = sans-retour ] || echo "[nkcanvasapp] retour au premier plan : surface recreee = true"; } > "$T/j"
		[ "$CAS" = sans-journal ] && : > "$T/j"
		cp "$T/j" "$sortie" 2>/dev/null; cp "$T/j" "$T/bac/Library/Caches/logs/app.log" ;;
esac
exit 0
FIN
cat > "$T/image.py" << 'FIN'
import struct, sys, zlib
# Une image de telephone : beaucoup de teintes jusqu'aux bords, differente a chaque numero.
l, h, n = 320, 640, int(sys.argv[2])
brut = b"".join(b"\0" + bytes((x * 3 + y * k + n * 40) & 255 for x in range(l) for k in (1, 2, 5)) for y in range(h))
def bloc(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
open(sys.argv[1], "wb").write(b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">2I5B", l, h, 8, 2, 0, 0, 0)) + bloc(b"IDAT", zlib.compress(brut)) + bloc(b"IEND", b""))
FIN
cat > "$T/liste.py" << 'FIN'
import json, os, plistlib, sys
d = sys.argv[1]
def t(nom, mod, l, h, e):
    b = os.path.join(d, nom); os.makedirs(os.path.join(b, "Contents", "Resources"), exist_ok=True)
    plistlib.dump({"mainScreenWidth": l, "mainScreenHeight": h, "mainScreenScale": e}, open(os.path.join(b, "Contents", "Resources", "profile.plist"), "wb"))
    return {"identifier": "com.apple.CoreSimulator.SimDeviceType." + nom, "bundlePath": b, "productFamily": "iPhone", "modelIdentifier": mod}
types = [t("iPhone-SE-3rd-generation", "iPhone14,6", 750, 1334, 2), t("iPhone-17-Pro-Max", "iPhone18,2", 1320, 2868, 3)]
r = [] if sys.argv[2] == "aucun-iphone" else [{"identifier": "com.apple.CoreSimulator.SimRuntime.iOS-27-2", "version": "27.2", "isAvailable": True, "supportedDeviceTypes": types}]
json.dump({"devicetypes": types, "runtimes": r}, sys.stdout)
FIN
chmod +x "$T/outils/"*
export T PATH="$T/outils:$PATH" PLISTBUDDY="$T/outils/plistbuddy" HOME="$T" POLICE_PAR_ECRAN=1 MOTS_1='petit jeu : ouverture 1' MOTS_2='petit jeu : ouverture 2, sauvegarde ecrite|--toucher' PYTHONIOENCODING=utf-8

# --- Les cas ------------------------------------------------------------------
RATES=0
cas() { # cas <nom> <mots attendus sur les lignes rouges, « - » si aucune> [lignes vertes attendues au moins, 36]
	local s="$T/sortie-$1" rouges code
	rm -rf "$T/photos" "$s"; export CAS="$1"
	python3 "$T/liste.py" "$T/types" "$1" > "$T/liste.json"
	bash "$ICI/essai-ios.sh" "$T/Jeu.app" "$s" Jeu --mode=duo --toucher=12,0.5,0.5 > "$T/$1.log" 2>&1; code=$?
	rouges=$(awk -F'\t' '$4 == "ROUGE" { print $2 " / " $3 }' "$s/bilan.tsv" 2>/dev/null)
	if [ "$2" = - ]; then
		if [ $code -eq 0 ] && [ -z "$rouges" ] && [ "$(grep -c VERT "$s/bilan.tsv")" -ge "${3:-36}" ]; then echo "[VERT] $1 : tout vert ($(grep -c VERT "$s/bilan.tsv") lignes)"
		else echo "[ROUGE] $1 : code $code, rouges : ${rouges:-aucun}"; tail -15 "$T/$1.log"; RATES=$((RATES + 1)); fi
	elif [ $code -eq 1 ] && [ -n "$rouges" ] && [ -z "$(printf '%s\n' "$rouges" | grep -v -E "$2")" ]; then
		echo "[VERT] $1 : rouge, et pour sa raison ($(printf '%s\n' "$rouges" | wc -l | tr -d ' ') lignes)"
	else echo "[ROUGE] $1 : code $code, rouges : ${rouges:-aucun}"; RATES=$((RATES + 1)); fi
}
cas sain -
cas sans-journal 'le journal|journal : |la taille des textes|ouverture [12] : '
cas sans-retour 'journal : retour au premier plan'
cas textes-34 'grand / la taille des textes'
cas sans-sauvegarde 'ouverture 2 : petit jeu : ouverture 2'
cas aucun-iphone 'créer le simulateur'
cas sans-capture 'une partie \(après le toucher\)|le toucher change l.image'
cas mort-1 'vivant après 12 s|ouverture [12] : '
APPAREILS=grand cas sain - 19 # un seul appareil : moitié moins de lignes
echo "== $RATES cas rates"
exit $((RATES > 0))
