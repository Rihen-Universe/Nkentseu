#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#
# essai-installation-mac.sh — UN UTILISATEUR INSTALLE NKCODE SUR SON MAC, COMME CHEZ LUI (banc, 11/12/2026)
# =============================================================================
# POURQUOI IL EXISTE
#
#   « Ceux de Mac disent que la version de NKCode pour le Mac n'est pas installable, ils le font
#   manuellement et ça bug » (Rodolf, 11/12/2026). Nous n'avons pas de Mac : ce banc joue le parcours
#   d'un vrai utilisateur sur un executeur macOS de GitHub, et il dit VERT ou ROUGE.
#
# LE PARCOURS
#   1. le paquet arrive par un NAVIGATEUR : attribut com.apple.quarantine pose, comme Safari ;
#   2. .dmg : monte (parcours conseille) ; .tar.gz : decompresse (parcours d'avant, pour le DIAGNOSTIC) ;
#   3. NKCode.app copie dans /Applications par ditto (comme le Finder, attributs conserves) ;
#   4. ce que macOS exige : Info.plist, codesign --verify --deep --strict, chaque Mach-O signe et de
#      l'architecture de la machine, aucune dependance ni rpath vers la machine de construction ;
#   5. Gatekeeper : spctl --assess (le REJET est attendu pour une signature ad hoc : c'est le
#      « Ouvrir quand meme » de la page « Ouvrir NKCode ») ;
#   6. premier lancement par LaunchServices, comme un double-clic : capture d'ecran de l'executeur ;
#   7. l'utilisateur autorise : drapeau « approuve par l'utilisateur » (0x40) dans la quarantaine ; si
#      macOS refuse encore, la ligne « xattr -dr » de la page, et c'est DIT ;
#   8. NKCode doit etre VIVANT 15 s apres son lancement par LaunchServices ;
#   9. NKCode --version, puis le Jenga embarque construit et execute un projet, depuis le bundle installe ;
#  10. information : --selftest sans fenetre, le sceau apres usage ;
#  11. NKCode se relance encore par un double-clic apres cet usage.
#
# USAGE
#   essai-installation-mac.sh <paquet .dmg|.tar.gz> <sortie> [version de Jenga attendue]
#   Derniere ligne : « VERDICT : VERT » ou « VERDICT : ROUGE (n echecs) » ; code de sortie 0 ou 1.
#   Les captures (*.png), journaux et rapports de plantage vont dans <sortie>.
# =============================================================================
set -u

PAQ="${1:?paquet manquant}"
OUT="${2:?dossier de sortie manquant}"
JV="${3:-}"
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
ECHECS=0
BLOQUE=""
OUVERT=""
ARCH=$(uname -m)
H=$(mktemp -d)

ok() { echo "OK     $*"; }
ko() { echo "ECHEC  $*"; echo "::error::$*"; ECHECS=$((ECHECS + 1)); }
info() { echo "INFO   $*"; }
capture() { if screencapture -x "$OUT/$1.png" 2>/dev/null; then info "capture : $1.png"; else info "capture impossible ($1)"; fi; }
borne() { perl -e 'alarm shift; exec @ARGV' "$@"; } # macOS n'a pas « timeout »
vivant() { pgrep -f "NKCode.app/Contents/MacOS/NKCode" > /dev/null; }
arreter() { pkill -f "NKCode.app/Contents/MacOS/NKCode" 2> /dev/null; sleep 2; pkill -9 -f "NKCode.app/Contents/MacOS/NKCode" 2> /dev/null; true; }

echo "=== 0. La machine"
info "macOS $(sw_vers -productVersion) ($(sw_vers -buildVersion)), $ARCH"
info "Gatekeeper : $(spctl --status 2>&1 | tr '\n' ' ')"
if spctl --status 2>&1 | grep -qi disabled; then
	sudo spctl --global-enable 2>&1 || sudo spctl --master-enable 2>&1
	info "Gatekeeper apres reactivation : $(spctl --status 2>&1 | tr '\n' ' ')"
fi
info "SIP : $(csrutil status 2>&1 | head -1)"

echo "=== 1. Telecharge par un navigateur"
DL="$HOME/Downloads/essai-nkcode-$$"
mkdir -p "$DL"
F="$DL/$(basename "$PAQ")"
cp "$PAQ" "$F"
Q="0083;$(printf %x "$(date +%s)");Safari;$(uuidgen)"
xattr -w com.apple.quarantine "$Q" "$F"
info "quarantaine du telechargement : $(xattr -p com.apple.quarantine "$F")"

echo "=== 2. Ouvrir le paquet"
MNT=""
X=""
case "$F" in
	*.dmg)
		MNT="$DL/volume"
		mkdir -p "$MNT"
		if hdiutil attach -nobrowse -noautoopen -readonly -mountpoint "$MNT" "$F" > "$OUT/hdiutil.txt" 2>&1; then
			ok "dmg monte"
		else
			ko "dmg non montable : $(tail -2 "$OUT/hdiutil.txt" | tr '\n' ' ')"
		fi
		ls -la "$MNT" | tee "$OUT/volume.txt"
		SRCAPP="$MNT/NKCode.app"
		if [ -L "$MNT/Applications" ]; then ok "lien vers Applications dans le dmg"; else ko "pas de lien vers Applications dans le dmg"; fi
		if ls "$MNT"/LISEZ-MOI* > /dev/null 2>&1; then ok "page « Ouvrir NKCode » dans le dmg"; else ko "pas de page LISEZ-MOI dans le dmg"; fi
		info "quarantaine vue sur le volume : $(xattr -p com.apple.quarantine "$SRCAPP" 2>&1 | head -1)"
		;;
	*.tar.gz | *.tgz)
		X="$DL/extrait"
		mkdir -p "$X"
		tar -xzf "$F" -C "$X" || ko "tar.gz illisible"
		if xattr -p com.apple.quarantine "$X/NKCode/NKCode" > /dev/null 2>&1; then
			info "tar propage la quarantaine aux fichiers extraits"
		else
			info "tar ne propage pas la quarantaine : posee sur tout, comme l'Utilitaire d'archive du Finder"
			xattr -r -w com.apple.quarantine "$Q" "$X" 2> /dev/null
		fi
		ls -la "$X/NKCode" | tee "$OUT/dossier.txt"
		SRCAPP="$X/NKCode/NKCode.app"
		;;
	*)
		ko "format de paquet inconnu : $F"
		SRCAPP="$DL/absent.app"
		;;
esac
[ -d "$SRCAPP" ] && ok "NKCode.app dans le paquet" || ko "pas de NKCode.app dans le paquet"

echo "=== 3. Glisse dans Applications"
APP=/Applications/NKCode.app
rm -rf "$APP"
if ditto "$SRCAPP" "$APP"; then ok "copie dans /Applications (ditto)"; else ko "copie dans /Applications impossible"; fi
if ! xattr -p com.apple.quarantine "$APP" > /dev/null 2>&1; then
	info "la copie ne porte pas la quarantaine : posee sur tout, comme le Finder depuis un telechargement"
	xattr -r -w com.apple.quarantine "$Q" "$APP" 2> /dev/null
fi
info "quarantaine de l'application installee : $(xattr -p com.apple.quarantine "$APP" 2>&1)"

echo "=== 4. Ce que macOS exige"
PL="$APP/Contents/Info.plist"
EXEN=NKCode
if [ -f "$PL" ]; then
	ok "Info.plist present"
	EXEN=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$PL" 2> /dev/null || echo NKCode)
	info "Info.plist : $(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$PL" 2> /dev/null) $(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$PL" 2> /dev/null), macOS $(/usr/libexec/PlistBuddy -c 'Print :LSMinimumSystemVersion' "$PL" 2> /dev/null)+"
else
	ko "Info.plist ABSENT : macOS ne sait pas quel programme lancer"
fi
EXE="$APP/Contents/MacOS/$EXEN"
[ -f "$EXE" ] && ok "executable $EXEN present" || ko "executable $EXEN absent"
[ -x "$EXE" ] && ok "executable $EXEN : bit d'execution" || ko "executable $EXEN SANS bit d'execution"
if codesign --verify --deep --strict --verbose=2 "$APP" > "$OUT/codesign-verify.txt" 2>&1; then
	ok "codesign --verify --deep --strict"
else
	ko "codesign --verify --deep --strict : $(tail -3 "$OUT/codesign-verify.txt" | tr '\n' ' ')"
fi
codesign -dv "$APP" > "$OUT/codesign-dv.txt" 2>&1
grep -E "^(Identifier|Format|Signature|CodeDirectory|Info.plist|Sealed)" "$OUT/codesign-dv.txt" | sed 's/^/INFO   /'
NM=0
NMKO=0
while IFS= read -r -d '' f; do
	file -b "$f" | grep -q "Mach-O" || continue
	NM=$((NM + 1))
	a=$(lipo -archs "$f" 2> /dev/null)
	case " $a " in
		*" $ARCH "*) : ;;
		*) ko "${f#$APP/} : architecture « $a », la machine est $ARCH"; NMKO=$((NMKO + 1)) ;;
	esac
	if ! codesign -v "$f" 2> /dev/null; then ko "${f#$APP/} : signature absente ou invalide (arm64 le tue)"; NMKO=$((NMKO + 1)); fi
done < <(find "$APP" -type f -print0)
info "Mach-O du bundle : $NM, en defaut : $NMKO"
if [ -f "$EXE" ]; then
	otool -L "$EXE" | tail -n +2 | awk '{print $1}' > "$OUT/otool-L.txt"
	otool -l "$EXE" | awk '/cmd LC_RPATH/{f=1} f && $1=="path"{print $2; f=0}' > "$OUT/rpaths.txt"
	ABS=$(grep -v "^@rpath\|^@executable_path\|^@loader_path\|^/usr/lib/\|^/System/" "$OUT/otool-L.txt" | tr '\n' ' ')
	[ -z "$ABS" ] && ok "aucune dependance absolue hors systeme" || ko "dependances absolues : $ABS"
	RABS=$(grep -v "^@" "$OUT/rpaths.txt" | tr '\n' ' ')
	[ -z "$RABS" ] && ok "aucun rpath vers la machine de construction" || ko "rpath de la machine de construction : $RABS (masque l'absence d'une bibliotheque sur la CI)"
	for d in $(grep "^@rpath/" "$OUT/otool-L.txt"); do
		n=${d#@rpath/}
		trouve=""
		while read -r r; do
			case "$r" in @*) : ;; *) continue ;; esac
			rr=${r/@executable_path/$(dirname "$EXE")}
			rr=${rr/@loader_path/$(dirname "$EXE")}
			[ -e "$rr/$n" ] && trouve="$rr/$n"
		done < "$OUT/rpaths.txt"
		[ -n "$trouve" ] && ok "$n trouvee par rpath (${trouve#$APP/})" || ko "$n INTROUVABLE depuis le bundle (rpaths : $(tr '\n' ' ' < "$OUT/rpaths.txt"))"
	done
fi

echo "=== 5. Gatekeeper"
spctl --assess --type execute -vvv "$APP" > "$OUT/spctl.txt" 2>&1
info "spctl --assess (code $?) : $(tr '\n' ' ' < "$OUT/spctl.txt")"
if command -v syspolicy_check > /dev/null; then
	syspolicy_check distribution "$APP" > "$OUT/syspolicy_check.txt" 2>&1
	info "syspolicy_check distribution : $(head -12 "$OUT/syspolicy_check.txt" | tr '\n' ' ')"
fi

lancer() { # lancer <etiquette> : par LaunchServices (le double-clic), 15 s, puis vivant ou non
	local tag=$1 t0
	t0=$(date "+%Y-%m-%d %H:%M:%S")
	arreter
	# (11/12/2026, 1re course) « open » ne rend PAS la main tant que la fenetre de Gatekeeper attend une
	# reponse : lance en avant-plan, il a tenu le banc 43 min jusqu'a la limite du job. Il part donc en fond ;
	# encore la apres 15 s = macOS attend une decision de l'utilisateur.
	open --stdout "$OUT/$tag.out" --stderr "$OUT/$tag.err" "$APP" > "$OUT/$tag.open.txt" 2>&1 &
	local po=$!
	BLOQUE=""
	sleep 15
	capture "$tag"
	if kill -0 "$po" 2> /dev/null; then
		BLOQUE=1
		info "open attend encore apres 15 s : macOS demande une decision a l'utilisateur (fenetre de Gatekeeper, voir $tag.png)"
		kill "$po" 2> /dev/null
		# La fenetre reste sinon a l'ecran de l'executeur (machine jetable de la CI) et bloquerait le
		# lancement suivant : son agent est relance par le systeme.
		pkill -x CoreServicesUIAgent 2> /dev/null
		sleep 3
	else
		wait "$po"
		info "open (code $?) : $(tr '\n' ' ' < "$OUT/$tag.open.txt")"
	fi
	log show --start "$t0" --style compact --predicate 'eventMessage CONTAINS[c] "NKCode"' 2> /dev/null | tail -80 > "$OUT/$tag.journal.txt"
	grep -i "gatekeeper\|quarantin\|translocat\|killed\|denied\|reject\|malware\|damaged\|code signature\|not valid\|unsigned" "$OUT/$tag.journal.txt" | tail -8 | sed 's/^/INFO   journal : /'
	for c in "$HOME"/Library/Logs/DiagnosticReports/NKCode*; do [ -f "$c" ] && cp "$c" "$OUT/" && info "rapport de plantage : $(basename "$c")"; done
	# (2e course) Pendant que la fenetre attend, le processus EXISTE deja (traduit, en attente) : il ne
	# compte pas comme un demarrage. Code 2 = bloque par une decision demandee a l'utilisateur.
	if [ -n "$BLOQUE" ]; then
		arreter
		return 2
	fi
	if vivant; then
		info "processus : $(pgrep -fl "NKCode.app/Contents/MacOS/NKCode" | head -2 | tr '\n' ' ')"
		return 0
	fi
	info "sortie : $(tail -5 "$OUT/$tag.err" 2> /dev/null | tr '\n' ' ')"
	return 1
}

echo "=== 6. Premier lancement (double-clic), application en quarantaine"
lancer 6-premier-lancement
case $? in
	0) info "NKCode demarre DES le premier double-clic (Gatekeeper ne l'a pas arrete sur cet executeur)" ;;
	2) info "premier double-clic : macOS demande l'autorisation (attendu pour une signature ad hoc, voir 6-premier-lancement.png)" ;;
	*) info "premier double-clic : NKCode s'arrete aussitot (voir 6-premier-lancement.err et le rapport de plantage)" ;;
esac
arreter

echo "=== 7-8. L'utilisateur autorise (« Ouvrir quand meme »), puis lance"
q=$(xattr -p com.apple.quarantine "$APP" 2> /dev/null)
OUVERT=""
if [ -n "$q" ]; then
	fl=${q%%;*}
	nf=$(printf "%04x" $((0x$fl | 0x40)))
	xattr -w com.apple.quarantine "$nf;${q#*;}" "$APP"
	info "quarantaine approuvee : $(xattr -p com.apple.quarantine "$APP")"
	if lancer 7-apres-autorisation; then OUVERT="ouvrir-quand-meme"; fi
fi
if [ -z "$OUVERT" ]; then
	arreter
	xattr -dr com.apple.quarantine "$APP"
	info "quarantaine retiree (la ligne « xattr -dr » de la page « Ouvrir NKCode »)"
	if lancer 8-apres-xattr; then OUVERT="xattr-dr"; fi
fi
case "$OUVERT" in
	ouvrir-quand-meme) ok "NKCode vivant 15 s apres « Ouvrir quand meme »" ;;
	xattr-dr) ok "NKCode vivant 15 s apres la ligne xattr -dr (« Ouvrir quand meme » seul n'a pas suffi : voir 7-*)" ;;
	*) ko "NKCode ne reste pas vivant, meme sans quarantaine (sortie : $(tail -5 "$OUT/8-apres-xattr.err" 2> /dev/null | tr '\n' ' '))" ;;
esac
arreter

echo "=== 9. L'application installee travaille"
if [ -x "$EXE" ]; then
	VOUT=$(borne 60 env -i PATH=/usr/bin:/bin HOME="$H" "$EXE" --version 2>&1 | tail -3 | tr '\n' ' ')
	echo "$VOUT" | grep -q "[0-9]\+\.[0-9]\+\.[0-9]\+" && ok "NKCode --version : $VOUT" || ko "NKCode --version : $VOUT"
fi
J="$APP/Contents/MacOS/tools/jenga"
if [ -x "$J" ]; then
	JOUT=$(borne 120 env -i PATH=/usr/bin:/bin HOME="$H" "$J" --version 2>&1 | tail -1)
	if [ -n "$JV" ]; then
		echo "$JOUT" | grep -q "$JV" && ok "Jenga embarque : $JOUT" || ko "Jenga embarque : « $JOUT », attendu $JV"
	else
		[ -n "$JOUT" ] && ok "Jenga embarque : $JOUT" || ko "Jenga embarque muet"
	fi
	P=$(mktemp -d)
	printf '%s\n' 'from Jenga import *' 'with workspace("Vierge"):' '    configurations(["Debug"])' \
		'    with project("Hello"):' '        consoleapp()' '        language("C++")' '        files(["*.cpp"])' > "$P/w.jenga"
	printf '%s\n' '#include <cstdio>' 'int main() { std::puts("vierge-ok"); return 0; }' > "$P/main.cpp"
	(cd "$P" && borne 600 env -i PATH=/usr/bin:/bin HOME="$H" "$J" build --no-daemon) > "$OUT/jenga-build.txt" 2>&1
	HELLO=$(find "$P/Build/Bin" -type f -name Hello 2> /dev/null | head -1)
	if [ -n "$HELLO" ] && env -i PATH=/usr/bin:/bin "$HELLO" | grep -q vierge-ok; then
		ok "le Jenga du bundle construit et execute un projet"
	else
		ko "le Jenga du bundle ne construit pas : $(tail -3 "$OUT/jenga-build.txt" | tr '\n' ' ')"
	fi
else
	ko "tools/jenga absent ou non executable a cote de l'executable du bundle"
fi

echo "=== 10. Information"
if [ -x "$EXE" ]; then
	(cd "$H" && borne 600 env -i PATH=/usr/bin:/bin HOME="$H" TMPDIR="${TMPDIR:-/tmp}" USER="${USER:-runner}" NK_FENETRE_CACHEE=1 \
		NK_COLLAB_BOUCLE_LOCALE=1 "$EXE" --selftest) > "$OUT/selftest.txt" 2>&1
	info "--selftest (code $?) : $(grep -i "reussi\|echec\|bilan\|total" "$OUT/selftest.txt" | tail -3 | tr '\n' ' ')"
fi
if codesign --verify --deep --strict --verbose=4 "$APP" > "$OUT/codesign-apres.txt" 2>&1; then
	info "sceau intact apres usage"
else
	info "sceau MODIFIE apres usage : $(grep -c "^file " "$OUT/codesign-apres.txt") fichier(s), dont : $(grep "^file " "$OUT/codesign-apres.txt" | head -6 | sed "s#$APP/##" | tr '\n' ' ')"
fi
# (2e course) Apres usage (Jenga, --selftest), l'application se relance-t-elle encore, comme le lendemain
# chez l'utilisateur ? Un bundle modifie par lui-meme ne doit pas devenir « endommage ».
if [ -n "$OUVERT" ]; then
	if lancer 11-relance-apres-usage; then
		ok "NKCode se relance apres usage (double-clic)"
	else
		ko "NKCode ne se relance plus apres usage (voir 11-relance-apres-usage.png et .err)"
	fi
	arreter
fi
if [ -n "$X" ] && [ -f "$X/NKCode/NKCode" ]; then
	# Parcours d'avant : le dossier et son executable nu. Un double-clic dans le Finder l'ouvre dans Terminal,
	# encore en quarantaine.
	open -a Terminal "$X/NKCode/NKCode" > "$OUT/10-dossier-terminal.open.txt" 2>&1 &
	PO=$!
	sleep 15
	capture 10-dossier-terminal
	kill "$PO" 2> /dev/null # meme raison que dans lancer() : open peut attendre une decision
	pkill -x CoreServicesUIAgent 2> /dev/null
	if pgrep -f "$X/NKCode/NKCode" > /dev/null; then
		info "dossier : l'executable nu, en quarantaine, DEMARRE par Terminal"
	else
		info "dossier : l'executable nu, en quarantaine, NE demarre PAS par Terminal"
	fi
	pkill -f "$X/NKCode/NKCode" 2> /dev/null
	xattr -dr com.apple.quarantine "$X" 2> /dev/null
	info "dossier, executable nu : $(borne 60 env -i PATH=/usr/bin:/bin HOME="$H" "$X/NKCode/NKCode" --version 2>&1 | tail -2 | tr '\n' ' ')"
	info "NKCode.app du dossier, son executable : $(borne 60 env -i PATH=/usr/bin:/bin HOME="$H" "$X/NKCode/NKCode.app/Contents/MacOS/NKCode" --version 2>&1 | tail -3 | tr '\n' ' ')"
fi
arreter
[ -n "$MNT" ] && hdiutil detach "$MNT" -force > /dev/null 2>&1

if [ "$ECHECS" -eq 0 ]; then
	echo "VERDICT : VERT"
	exit 0
fi
echo "VERDICT : ROUGE ($ECHECS echecs)"
exit 1
