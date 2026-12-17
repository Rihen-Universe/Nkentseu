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
# Réglages (variables) : ATTENTE_PAGE (secondes avant l'image 2, 8 par défaut), ATTENTE_PARTIE (entre 2 et 3, 11),
# POLICE_PAR_ECRAN=1 (la police de la coquille doit valoir 3,6 % du petit côté : les jeux de plateau),
# APPAREILS (« petit grand » par défaut ; un seul coûte deux fois moins de minutes),
# MOTS_1 et MOTS_2 (ce que le journal de la première et de la seconde ouverture doit dire, séparé par « | » : un jeu
# d'Unkeny y écrit ce que ses scripts ont fait, par exemple une sauvegarde relue).
# Aucune commande d'Apple ne touche l'écran : le toucher est joué par l'application (NkCanvasApp, --toucher=).
# =============================================================================
set -u
APP="${1:?App.app}"; SORTIE="${2:?dossier de sortie}"; NOM="${3:?nom}"; shift 3
ICI=$(cd "$(dirname "$0")" && pwd)
PLISTBUDDY="${PLISTBUDDY:-/usr/libexec/PlistBuddy}" # factice sans Mac : banc-essai-ios.sh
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

ID=$("$PLISTBUDDY" -c 'Print CFBundleIdentifier' "$APP/Info.plist" 2>/dev/null)
EXE=$("$PLISTBUDDY" -c 'Print CFBundleExecutable' "$APP/Info.plist" 2>/dev/null)
[ -n "$ID" ] && [ -n "$EXE" ] || { dire - "Info.plist" ROUGE "illisible dans $APP"; exit 1; }
for cle in UILaunchScreen MinimumOSVersion UISupportedInterfaceOrientations; do
	if "$PLISTBUDDY" -c "Print $cle" "$APP/Info.plist" > /dev/null 2>&1; then dire - "Info.plist $cle" VERT présente
	else dire - "Info.plist $cle" ROUGE absente; fi
done
file "$APP/$EXE" | sed 's/^/    /'

# Le téléphone et le système : choisir-iphone.py (16/12/2026, nkora-ios-2 ; avant : une liste fixe de modèles, dans le
# dernier système de la liste, qui n'en acceptait aucun sur la machine xcode-27).
LISTE="$SORTIE/simulateurs.json"
xcrun simctl list -j > "$LISTE" 2>/dev/null

creer() { # creer <petit|grand> : « identifiant type système taille » du premier téléphone qui se crée ; sinon la cause
	local t s e u cause=""
	while IFS=$'\t' read -r t s e; do
		u=$(xcrun simctl create "nk-$1" "$t" "$s" 2> "$SORTIE/creer-$1.err") && [ -n "$u" ] && {
			echo "$u ${t##*.} ${s##*.} $e"; return 0; }
		cause="$cause ${t##*.}"
	done < <(python3 "$ICI/choisir-iphone.py" "$1" "$LISTE" 2> "$SORTIE/choisir-$1.err" | head -6)
	# (17/12/2026, nkora-ios-3) la liste de la machine reste dans les artefacts quand aucun iPhone ne se crée : le 16/12 le poste
	# « xcode-27 » listait ses systèmes iOS 27 et disait pourtant « aucun iPhone simulable », sans que rien ne permette de savoir pourquoi.
	cp "$LISTE" "$SORTIE/simulateurs-echec.json" 2>/dev/null
	echo "essayés :${cause:- aucun} ; $(cat "$SORTIE/choisir-$1.err" "$SORTIE/creer-$1.err" 2>/dev/null | tail -2 | tr '\n\t' '  ')"
	return 1
}
# (16/12/2026, nkora-ios-2) LE JOURNAL DE L'APPLICATION. Le premier essai n'en avait aucun : une construction Release ne met à
# la sortie que les erreurs, et « logs/app.log », chemin relatif, ne s'écrit nulle part dans un iPhone. NKLogger écrit
# désormais, sur iOS, à la sortie (comme sur Android) ET dans <bac à sable>/Library/Caches/logs/app.log : on prend les deux.
prendre_journal() { # prendre_journal <udid> <appareil> <partie 1|2> : copie le fichier du bac à sable
	local d; d=$(borne 30 xcrun simctl get_app_container "$1" "$ID" data 2>/dev/null)
	[ -n "$d" ] && cp "$d/Library/Caches/logs/app.log" "$SORTIE/$NOM-$2-$3-fichier.log" 2>/dev/null
}
octets() { if [ -f "$1" ]; then wc -c < "$1" | tr -d ' '; else echo 0; fi; }
au_journal() { # au_journal <appareil> <mots> [partie, 2 par défaut] : les mots sont-ils à la sortie ou dans le fichier ?
	local n="$SORTIE/$NOM-$1-${3:-2}"
	grep -q -a -F -- "$2" "$n.log" "$n.err" "$n-fichier.log" 2>/dev/null
}
mots_attendus() { # mots_attendus <appareil> <partie> <mots séparés par |>
	local mot; local -a liste=()
	[ -n "$3" ] || return 0
	IFS='|' read -r -a liste <<< "$3"
	for mot in "${liste[@]}"; do
		if au_journal "$1" "$mot" "$2"; then dire "$1" "ouverture $2 : $mot" VERT oui; else dire "$1" "ouverture $2 : $mot" ROUGE "absent du journal"; fi
	done
}
# (17/12/2026, nkora-ios-3) LA CAPTURE : « simctl io screenshot » peut échouer ou dépasser ses 60 s quand le simulateur est occupé
# (le 16/12, NkLudo petit : le fichier de l'étape 3 n'a JAMAIS été écrit, la sortie d'erreur partait à /dev/null, et « le toucher
# change l'image » restait VERT sur un fichier absent). Maintenant : trois essais, une pause entre eux, la sortie d'erreur gardée
# dans <nom>-<appareil>-capture.err, et la variable CAPTURE_OK dit si le fichier existe vraiment (non vide).
CAPTURE_OK=0
photo() { # photo <udid> <appareil> <étape> <verification>
	local f="$SORTIE/$NOM-$2-$3.png" r c essai
	CAPTURE_OK=0
	rm -f "$f"
	for essai in 1 2 3; do
		borne 60 xcrun simctl io "$1" screenshot "$f" > /dev/null 2>> "$SORTIE/$NOM-$2-capture.err"
		[ -s "$f" ] && break
		echo "$3 : essai $essai sans fichier" >> "$SORTIE/$NOM-$2-capture.err"
		rm -f "$f"; sleep 3
	done
	if [ ! -s "$f" ]; then dire "$2" "$4" ROUGE "capture absente après 3 essais (voir $NOM-$2-capture.err)"; return; fi
	CAPTURE_OK=1
	r=$(python3 "$ICI/juger-capture-ios.py" "$f" 2>&1); c=$?
	if [ $c -eq 0 ]; then dire "$2" "$4" VERT "$r"; else dire "$2" "$4" ROUGE "$r"; fi
}
vivant() { # vivant <udid> : le numéro du processus de l'application, vide s'il est mort
	xcrun simctl spawn "$1" launchctl list 2>/dev/null | awk -v id="$ID" 'index($3, id) && $1 != "-" { print $1; exit }'
}

un_appareil() { # un_appareil <petit|grand>
	local a="$1" u t paire p1 p2 o f ok2 ok3 i t0 chrono mort
	paire=$(creer "$a") || { dire "$a" "créer le simulateur" ROUGE "$paire"; return; }
	u=${paire%% *}; t=${paire#* }
	dire "$a" "créer le simulateur" INFO "$t"
	xcrun simctl boot "$u" 2>&1 | sed 's/^/    /'
	if ! borne 420 xcrun simctl bootstatus "$u" -b > /dev/null 2>&1; then dire "$a" "allumer" ROUGE "pas prêt en 7 minutes"; fi
	sleep 10
	if borne 180 xcrun simctl install "$u" "$APP" > "$SORTIE/$NOM-$a-installer.log" 2>&1; then dire "$a" "installer" VERT "$ID"
	else dire "$a" "installer" ROUGE "$(tail -2 "$SORTIE/$NOM-$a-installer.log" | tr '\n\t' '  ')"; xcrun simctl delete "$u"; return; fi

	# 1. l'ouverture, comme un joueur
	# (17/12/2026, nkora-ios-3) NkDames s'est fermé à ce premier lancement (sans argument, donc sur son MENU : jamais vu sur iOS, la
	# seconde ouverture saute le menu par --mode=) sur les deux iPhone, sans trace : le journal système n'était pris qu'APRÈS
	# 4 minutes (--last 4m, puis tail -80) et le premier lancement en sortait. Ici on garde la preuve : le processus est regardé
	# toutes les 2 s (quand meurt-il ?), l'état de sortie de launchctl est noté, le journal système est pris TOUT DE SUITE, et les
	# rapports de plantage sont copiés. Si l'application est morte, un SECOND lancement identique dit « raté du premier
	# démarrage » (il vit) ou « défaut reproductible » (il meurt aussi).
	t0=$(date +%s); mort=""
	borne 90 xcrun simctl launch --stdout="$SORTIE/$NOM-$a-1.log" --stderr="$SORTIE/$NOM-$a-1.err" "$u" "$ID" 2>&1 | sed 's/^/    /'
	: > "$SORTIE/$NOM-$a-1-chrono.log"
	for i in 1 2 3 4 5 6; do
		sleep 2
		p1=$(vivant "$u"); chrono=$(( $(date +%s) - t0 ))
		echo "t+${chrono}s : ${p1:-mort}" >> "$SORTIE/$NOM-$a-1-chrono.log"
		[ -z "$p1" ] && [ -z "$mort" ] && mort="$chrono"
	done
	photo "$u" "$a" 1-accueil "l'accueil"
	p1=$(vivant "$u")
	xcrun simctl spawn "$u" launchctl list 2>/dev/null | grep -a -F -- "$ID" >> "$SORTIE/$NOM-$a-1-chrono.log"
	xcrun simctl spawn "$u" log show --last 3m --style compact 2>/dev/null |
		grep -a -i -F -e "$EXE" -e "$ID" | grep -a -i -E "exit|terminat|crash|signal|jetsam|kill|abort|assert|fault|scene|launch" | tail -200 > "$SORTIE/$NOM-$a-1-systeme.log"
	if [ -n "$p1" ]; then dire "$a" "vivant après 12 s" VERT "processus $p1"
	else dire "$a" "vivant après 12 s" ROUGE "l'application s'est fermée (vue morte à t+${mort:-?} s, voir $NOM-$a-1-chrono.log et -1-systeme.log)"; fi
	prendre_journal "$u" "$a" 1
	xcrun simctl terminate "$u" "$ID" > /dev/null 2>&1
	if [ -z "$p1" ]; then
		borne 90 xcrun simctl launch --stdout="$SORTIE/$NOM-$a-1b.log" --stderr="$SORTIE/$NOM-$a-1b.err" "$u" "$ID" 2>&1 | sed 's/^/    /'
		sleep 12; p2=$(vivant "$u")
		if [ -n "$p2" ]; then dire "$a" "second lancement identique" INFO "vivant (processus $p2) : raté du premier démarrage"
		else dire "$a" "second lancement identique" INFO "mort aussi : défaut reproductible au lancement sans argument"; fi
		xcrun simctl terminate "$u" "$ID" > /dev/null 2>&1
	fi

	# 2. une page, un toucher joué (les options du script), puis la partie
	borne 90 xcrun simctl launch --stdout="$SORTIE/$NOM-$a-2.log" --stderr="$SORTIE/$NOM-$a-2.err" "$u" "$ID" ${OPTIONS[@]+"${OPTIONS[@]}"} 2>&1 | sed 's/^/    /'
	sleep "${ATTENTE_PAGE:-8}" # l'ecran d'ouverture de Rihen passe d'abord ; les touchers viennent apres 12 s
	photo "$u" "$a" 2-page "une page (avant le toucher)"; ok2=$CAPTURE_OK
	sleep "${ATTENTE_PARTIE:-11}"
	photo "$u" "$a" 3-partie "une partie (après le toucher)"; ok3=$CAPTURE_OK
	# (nkora-ios-3) « cmp » sur un fichier absent rend 2 : ce n'était pas « identiques », donc le critère passait au vert. Il faut les DEUX images.
	if [ "$ok2" != 1 ] || [ "$ok3" != 1 ]; then dire "$a" "le toucher change l'image" ROUGE "capture manquante (page : $ok2, partie : $ok3), rien à comparer"
	elif cmp -s "$SORTIE/$NOM-$a-2-page.png" "$SORTIE/$NOM-$a-3-partie.png"; then dire "$a" "le toucher change l'image" ROUGE "deux captures identiques"
	else dire "$a" "le toucher change l'image" VERT "les deux captures diffèrent"; fi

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
	# 4. le journal : d'abord qu'il EXISTE (un journal vide rend rouge, il ne rend pas les lignes suivantes muettes)
	prendre_journal "$u" "$a" 2
	o=$(octets "$SORTIE/$NOM-$a-2.log"); f=$(octets "$SORTIE/$NOM-$a-2-fichier.log")
	if [ "$o" -gt 0 ] && [ "$f" -gt 0 ]; then dire "$a" "le journal" VERT "sortie $o octets, fichier $f octets"
	else dire "$a" "le journal" ROUGE "sortie $o octets, fichier $f octets (les deux sont attendus)"; fi
	set -- "arriere-plan : rendu suspendu" "retour au premier plan"
	case " ${OPTIONS[*]-} " in *" --toucher="*) set -- "--toucher : pose" "$@" ;; esac
	for mot in "$@"; do
		if au_journal "$a" "$mot"; then dire "$a" "journal : $mot" VERT oui; else dire "$a" "journal : $mot" ROUGE absent; fi
	done
	mots_attendus "$a" 1 "${MOTS_1:-}"
	mots_attendus "$a" 2 "${MOTS_2:-}"
	# 5. la taille des textes (le premier essai : 34 pixels au plus, deux fois trop petits sur un grand écran)
	p1=$(cat "$SORTIE/$NOM-$a-2-fichier.log" "$SORTIE/$NOM-$a-2.log" 2>/dev/null | grep -a -o 'polices : corps .* densite [0-9.]*' | tail -1)
	if [ "${POLICE_PAR_ECRAN:-0}" = 1 ]; then
		p2=$(printf '%s\n' "$p1" | awk '{ c = $4 + 0; l = $7 + 0; h = $9 + 0; m = l < h ? l : h; if (m > 0) printf "%.2f", 100 * c / m }')
		case "$p2" in 3.5[5-9]|3.6[0-5]) dire "$a" "la taille des textes" VERT "$p1 : $p2 % du petit côté" ;;
			*) dire "$a" "la taille des textes" ROUGE "${p1:-pas au journal} : ${p2:-?} % du petit côté, 3.6 attendus" ;; esac
	else
		dire "$a" "la taille des textes" INFO "${p1:-pas au journal}"
	fi

	# Ce qu'iOS dit de l'application (cycle de vie par scènes, Metal, refus), borné.
	xcrun simctl spawn "$u" log show --last 4m --style compact --predicate "process == \"$EXE\"" 2>/dev/null |
		grep -i -E "uiscene|metal|drawable|fault|error|crash|assert|launch" | tail -80 > "$SORTIE/$NOM-$a-systeme.log"
	xcrun simctl shutdown "$u" > /dev/null 2>&1
	xcrun simctl delete "$u" > /dev/null 2>&1
}

OPTIONS=("$@")
for appareil in ${APPAREILS:-petit grand}; do un_appareil "$appareil"; done
rm -f "$LISTE" "$SORTIE"/creer-*.err "$SORTIE"/choisir-*.err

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
