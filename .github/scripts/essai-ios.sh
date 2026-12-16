#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# essai-ios.sh — VOIR une application s'ouvrir dans le simulateur d'iPhone (16/12/2026, nkora-ios-1).
#
#   essai-ios.sh <App.app> <dossier de sortie> <nom> [options de la partie...]
#
# Sur un petit iPhone (SE, sans encoche) puis sur un grand (avec encoche), dans un simulateur NEUF à chaque fois :
#   1. installer, ouvrir                                   -> <nom>-<appareil>-1-accueil.png
#   2. rouvrir avec les options (--mode=..., --toucher=...) -> 2-page.png (avant le toucher), 3-partie.png (après)
#   3. partir en arrière-plan (les Réglages passent devant) -> 4-ailleurs.png
#   4. revenir : le MÊME processus, et une image            -> 5-retour.png
# Chaque étape continue après une étape rouge : une machine Mac s'attend longtemps, un essai doit tout apprendre.
# Sortie : les images, les journaux de l'application, bilan.tsv (une ligne par vérification). Code 1 si une est rouge.
# Aucune commande d'Apple ne touche l'écran : le toucher est joué par l'application (NkCanvasApp, --toucher=).
# =============================================================================
set -u
APP="${1:?App.app}"; SORTIE="${2:?dossier de sortie}"; NOM="${3:?nom}"; shift 3
ICI=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$SORTIE"; SORTIE=$(cd "$SORTIE" && pwd)
BILAN="$SORTIE/bilan.tsv"
[ -f "$BILAN" ] || printf 'application\tappareil\tverification\tverdict\tdetail\n' > "$BILAN"
ROUGE=0

dire() { # dire <appareil> <vérification> <VERT|ROUGE|INFO> <détail>
	printf '%s\t%s\t%s\t%s\t%s\n' "$NOM" "$1" "$2" "$3" "$4" >> "$BILAN"
	echo "[$3] $NOM / $1 / $2 : $4"
	if [ "$3" = ROUGE ]; then ROUGE=1; echo "::warning title=$NOM $1::$2 : $4"; fi
}
borne() { # borne <secondes> <commande...> : macOS n'a pas « timeout »
	perl -e 'alarm shift; exec @ARGV or exit 127' "$@"
}

ID=$(/usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$APP/Info.plist" 2>/dev/null)
EXE=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$APP/Info.plist" 2>/dev/null)
[ -n "$ID" ] && [ -n "$EXE" ] || { dire - "Info.plist" ROUGE "illisible dans $APP"; exit 1; }
for cle in UILaunchScreen MinimumOSVersion UISupportedInterfaceOrientations; do
	if /usr/libexec/PlistBuddy -c "Print $cle" "$APP/Info.plist" > /dev/null 2>&1; then dire - "Info.plist $cle" VERT présente
	else dire - "Info.plist $cle" ROUGE absente; fi
done
file "$APP/$EXE" | sed 's/^/    /'

# Le système le plus récent installé ici (identifiant, par exemple com.apple.CoreSimulator.SimRuntime.iOS-26-5).
SYSTEME=$(xcrun simctl list runtimes -j | python3 -c '
import json, sys
r = [x for x in json.load(sys.stdin)["runtimes"] if x.get("isAvailable") and x["identifier"].split(".")[-1].startswith("iOS-")]
r.sort(key=lambda x: [int(n) for n in x["version"].split(".")])
print(r[-1]["identifier"] if r else "")')
[ -n "$SYSTEME" ] || { dire - "simulateur iOS" ROUGE "aucun système iOS installé"; exit 1; }

creer() { # creer <nom> <types, du préféré au dernier recours...> : l'identifiant du simulateur
	local nom="$1" t u; shift
	for t in "$@"; do
		u=$(xcrun simctl create "nk-$nom" "com.apple.CoreSimulator.SimDeviceType.$t" "$SYSTEME" 2>/dev/null) && [ -n "$u" ] && {
			echo "$u $t"; return 0; }
	done
	return 1
}
photo() { # photo <udid> <appareil> <étape> <verification>
	local f="$SORTIE/$NOM-$2-$3.png" r
	borne 60 xcrun simctl io "$1" screenshot "$f" > /dev/null 2>&1
	r=$(python3 "$ICI/juger-capture-ios.py" "$f" 2>&1); local c=$?
	if [ $c -eq 0 ]; then dire "$2" "$4" VERT "$r"; else dire "$2" "$4" ROUGE "$r"; fi
}
vivant() { # vivant <udid> : le numéro du processus de l'application, vide s'il est mort
	xcrun simctl spawn "$1" launchctl list 2>/dev/null | awk -v id="$ID" 'index($3, id) && $1 != "-" { print $1; exit }'
}

un_appareil() { # un_appareil <petit|grand> <types...>
	local a="$1" u t paire p1 p2; shift
	paire=$(creer "$a" "$@") || { dire "$a" "créer le simulateur" ROUGE "aucun type : $*"; return; }
	u=${paire%% *}; t=${paire##* }
	dire "$a" "créer le simulateur" INFO "$t, $SYSTEME"
	xcrun simctl boot "$u" 2>&1 | sed 's/^/    /'
	if ! borne 420 xcrun simctl bootstatus "$u" -b > /dev/null 2>&1; then dire "$a" "allumer" ROUGE "pas prêt en 7 minutes"; fi
	sleep 10
	if borne 180 xcrun simctl install "$u" "$APP" > "$SORTIE/$NOM-$a-installer.log" 2>&1; then dire "$a" "installer" VERT "$ID"
	else dire "$a" "installer" ROUGE "$(tail -2 "$SORTIE/$NOM-$a-installer.log" | tr '\n\t' '  ')"; xcrun simctl delete "$u"; return; fi

	# 1. l'ouverture, comme un joueur
	borne 90 xcrun simctl launch --stdout="$SORTIE/$NOM-$a-1.log" --stderr="$SORTIE/$NOM-$a-1.err" "$u" "$ID" 2>&1 | sed 's/^/    /'
	sleep 12
	photo "$u" "$a" 1-accueil "l'accueil"
	p1=$(vivant "$u")
	if [ -n "$p1" ]; then dire "$a" "vivant après 12 s" VERT "processus $p1"; else dire "$a" "vivant après 12 s" ROUGE "l'application s'est fermée"; fi
	xcrun simctl terminate "$u" "$ID" > /dev/null 2>&1

	# 2. une page, un toucher joué (les options du script), puis la partie
	borne 90 xcrun simctl launch --stdout="$SORTIE/$NOM-$a-2.log" --stderr="$SORTIE/$NOM-$a-2.err" "$u" "$ID" ${OPTIONS[@]+"${OPTIONS[@]}"} 2>&1 | sed 's/^/    /'
	sleep 8 # l'ecran d'ouverture de Rihen passe d'abord ; les touchers viennent apres 12 s
	photo "$u" "$a" 2-page "une page (avant le toucher)"
	sleep 11
	photo "$u" "$a" 3-partie "une partie (après le toucher)"
	if cmp -s "$SORTIE/$NOM-$a-2-page.png" "$SORTIE/$NOM-$a-3-partie.png"; then dire "$a" "le toucher change l'image" ROUGE "deux captures identiques"
	else dire "$a" "le toucher change l'image" VERT "les deux captures diffèrent"; fi
	if grep -q -- '--toucher : pose' "$SORTIE/$NOM-$a-2.log" "$SORTIE/$NOM-$a-2.err" 2>/dev/null; then dire "$a" "le toucher est parti" VERT "au journal"
	else dire "$a" "le toucher est parti" INFO "pas au journal (les options sont-elles arrivées ?)"; fi

	# 3. l'arrière-plan : les Réglages passent devant, puis on rappelle l'application (sans la tuer)
	p1=$(vivant "$u")
	borne 60 xcrun simctl launch "$u" com.apple.Preferences > /dev/null 2>&1
	sleep 10
	photo "$u" "$a" 4-ailleurs "les Réglages devant"
	borne 60 xcrun simctl launch "$u" "$ID" > /dev/null 2>&1
	sleep 6
	photo "$u" "$a" 5-retour "le retour"
	p2=$(vivant "$u")
	if [ -n "$p1" ] && [ "$p1" = "$p2" ]; then dire "$a" "même processus au retour" VERT "$p1"
	else dire "$a" "même processus au retour" ROUGE "avant ${p1:-mort}, après ${p2:-mort}"; fi
	for mot in "arriere-plan : rendu suspendu" "retour au premier plan"; do
		if grep -q "$mot" "$SORTIE/$NOM-$a-2.log" "$SORTIE/$NOM-$a-2.err" 2>/dev/null; then dire "$a" "journal : $mot" VERT oui
		else dire "$a" "journal : $mot" ROUGE absent; fi
	done

	# Ce qu'iOS dit de l'application (cycle de vie par scènes, Metal, refus), borné.
	xcrun simctl spawn "$u" log show --last 4m --style compact --predicate "process == \"$EXE\"" 2>/dev/null |
		grep -i -E "uiscene|metal|drawable|fault|error|crash|assert|launch" | tail -80 > "$SORTIE/$NOM-$a-systeme.log"
	xcrun simctl shutdown "$u" > /dev/null 2>&1
	xcrun simctl delete "$u" > /dev/null 2>&1
}

OPTIONS=("$@")
un_appareil petit iPhone-SE-3rd-generation iPhone-16e iPhone-17e
un_appareil grand iPhone-17-Pro-Max iPhone-16-Pro-Max iPhone-17-Pro

# Les plantages : le rapport de macOS en clair (exception, pile), par l'outil qui sert deja au Mac.
NB=$(find "$HOME/Library/Logs/DiagnosticReports" -name "$EXE*.ips" 2>/dev/null | wc -l | tr -d ' ')
if [ "$NB" -gt 0 ]; then
	python3 "$ICI/rapport-plantage.py" "$EXE" 2>&1 | head -60 > "$SORTIE/$NOM-plantage.txt"
	dire - "plantages" ROUGE "$NB, voir $NOM-plantage.txt"
else
	dire - "plantages" VERT aucun
fi
echo "== bilan $NOM"; cat "$BILAN"
exit $ROUGE
