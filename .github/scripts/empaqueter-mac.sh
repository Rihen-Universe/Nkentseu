#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#
# empaqueter-mac.sh — LE PAQUET macOS DE NKCODE QUI S'INSTALLE COMME UNE APPLICATION (11/12/2026)
# =============================================================================
# POURQUOI IL EXISTE
#
#   Les utilisateurs Mac disaient (Rodolf, 11/12/2026) : « la version Mac n'est pas installable, ils le font
#   manuellement et ça bug ». Le paquet publie jusqu'a la 1.8.0 etait un tar.gz d'un DOSSIER « NKCode/ »
#   (l'executable nu, data/, tools/) ou trainait un « NKCode.app » A MOITIE FAIT par Jenga :
#     - SANS Info.plist : Jenga (Builders/Macos.py, _CreateMacosAppBundle) copie l'executable dans le bundle
#       PUIS abandonne avant d'ecrire le plist quand Pillow manque pour convertir l'icone -- c'est le cas sur
#       la CI (« [macOS:icon] Pillow non installe ») ;
#     - SANS data/ ni tools/ a cote de son executable : NKCode les cherche a cote de lui, et son rpath
#       @executable_path/tools/python-embed/lib ne mene a rien depuis Contents/MacOS -> libpython introuvable.
#   L'utilisateur qui glisse ce NKCode.app dans Applications obtient une application qui ne demarre pas.
#
# CE QUE FAIT CE SCRIPT (sans compte Apple payant : signature AD HOC, aucune notarisation)
#
#   NKCode.app/Contents/
#     Info.plist                          identifiant, version, macOS minimum, textes de confidentialite
#     MacOS/NKCode, MacOS/NKCodeMaj       les executables (le programme d'aide de la mise a jour a cote)
#     MacOS/data  -> ../Resources/data    LIENS : NKCode cherche data/ et tools/ A COTE de son executable,
#     MacOS/tools -> ../Resources/tools   et codesign ne veut que du CODE dans Contents/MacOS
#     Resources/data, Resources/tools, Resources/AppIcon.icns
#
#   1. copie par ditto (droits, liens symboliques et attributs conserves) ;
#   2. le rpath de la machine de construction (/Users/runner/...) est retire de l'executable ;
#   3. chaque Mach-O est re-signe ad hoc, de l'interieur vers l'exterieur, puis le bundle entier : le sceau
#      couvre Info.plist et les ressources. Sur arm64, un binaire non signe ou retouche apres sa signature est
#      tue au lancement (« killed: 9 ») ; un sceau casse fait dire « endommagee » a macOS, sans recours ;
#   4. verification : codesign --verify --deep --strict ; architectures ; dependances ;
#   5. le dmg (HFS+, compresse) : NKCode.app, un lien vers /Applications, la page « Ouvrir NKCode ».
#
# USAGE
#   empaqueter-mac.sh <dossier NKCode/> <version> <arm64|x86_64> <sortie> [icone.png]
#   Ecrit <sortie>/NKCode.app et <sortie>/NKCode-<version>-macos-<arch>.dmg
#
# CONTRE-EPREUVES (NK_MAC_MUTATION, pour le banc essai-installation-mac.sh ; jamais dans un paquet publie) :
#   sans-signature : la signature de l'executable principal est retiree APRES la verification ;
#   sans-bits-x    : le bit d'execution de l'executable principal est retire APRES la verification.
# =============================================================================
set -euo pipefail

SRC="${1:?dossier NKCode/ manquant}"
V="${2:?version manquante}"
ARCH="${3:?architecture manquante (arm64|x86_64)}"
OUT="${4:?dossier de sortie manquant}"
ICONE="${5:-}"
ICI=$(cd "$(dirname "$0")" && pwd)
IDENT="com.rihen.nkentseu.nkcode" # le meme que l'application iOS (NKCode.jenga, iosbundleid)

test -f "$SRC/NKCode" || { echo "::error::$SRC/NKCode introuvable"; exit 1; }
mkdir -p "$OUT"
APP="$OUT/NKCode.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"

# ── 1. Copie ─────────────────────────────────────────────────────────────────
ditto "$SRC/NKCode" "$APP/Contents/MacOS/NKCode"
chmod 755 "$APP/Contents/MacOS/NKCode"
if [ -f "$SRC/NKCodeMaj" ]; then
	ditto "$SRC/NKCodeMaj" "$APP/Contents/MacOS/NKCodeMaj"
	chmod 755 "$APP/Contents/MacOS/NKCodeMaj"
fi
for e in "$SRC"/*; do
	n=$(basename "$e")
	case "$n" in
		# NKCode.app : le bundle A MOITIE FAIT de Jenga (voir l'en-tete), remplace par celui-ci.
		NKCode | NKCodeMaj | NKCode.app) continue ;;
	esac
	ditto "$e" "$APP/Contents/Resources/$n"
	ln -s "../Resources/$n" "$APP/Contents/MacOS/$n"
done
echo "contenu : $(ls "$APP/Contents/MacOS" | tr '\n' ' ')"

# ── 2. Liens de l'executable ─────────────────────────────────────────────────
EXE="$APP/Contents/MacOS/NKCode"
PYDEP=$(otool -L "$EXE" | awk '/libpython/ && !p {print $1; p=1}') # sans « exit » : pipefail et SIGPIPE
case "$PYDEP" in
	"" | @rpath/*) : ;;
	*) install_name_tool -change "$PYDEP" "@rpath/$(basename "$PYDEP")" "$EXE" ;;
esac
for r in $(otool -l "$EXE" | awk '/cmd LC_RPATH/{f=1} f && $1=="path"{print $2; f=0}'); do
	case "$r" in
		@*) : ;;
		*) install_name_tool -delete_rpath "$r" "$EXE" 2>/dev/null && echo "rpath de la machine de construction retire : $r" ;;
	esac
done

# ── Icone (sips et iconutil : les outils du systeme, Pillow n'est pas requis) ─
ICNS=""
if [ -n "$ICONE" ] && [ -f "$ICONE" ]; then
	IS="$OUT/AppIcon.iconset"
	rm -rf "$IS"
	mkdir -p "$IS"
	for t in 16 32 128 256 512; do
		sips -z "$t" "$t" "$ICONE" --out "$IS/icon_${t}x${t}.png" >/dev/null
		sips -z $((t * 2)) $((t * 2)) "$ICONE" --out "$IS/icon_${t}x${t}@2x.png" >/dev/null
	done
	iconutil -c icns "$IS" -o "$APP/Contents/Resources/AppIcon.icns" && ICNS="AppIcon"
	rm -rf "$IS"
fi

# ── Info.plist ───────────────────────────────────────────────────────────────
P="$APP/Contents/Info.plist"
cat > "$P" << PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleDevelopmentRegion</key><string>fr</string>
	<key>CFBundleExecutable</key><string>NKCode</string>
	<key>CFBundleIdentifier</key><string>$IDENT</string>
	<key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
	<key>CFBundleName</key><string>NKCode</string>
	<key>CFBundleDisplayName</key><string>NKCode</string>
	<key>CFBundlePackageType</key><string>APPL</string>
	<key>CFBundleShortVersionString</key><string>$V</string>
	<key>CFBundleVersion</key><string>$V</string>
	<key>LSMinimumSystemVersion</key><string>12.0</string>
	<key>LSApplicationCategoryType</key><string>public.app-category.developer-tools</string>
	<key>NSHighResolutionCapable</key><true/>
	<key>NSHumanReadableCopyright</key><string>Rihen</string>
	<key>NSMicrophoneUsageDescription</key><string>NKCode utilise le micro seulement si tu le demandes (son, voix).</string>
	<key>NSCameraUsageDescription</key><string>NKCode utilise la camera seulement si tu le demandes.</string>
	<key>NSLocalNetworkUsageDescription</key><string>NKCode echange sur le reseau local pour la collaboration en direct.</string>
</dict>
</plist>
PLIST
if [ -n "$ICNS" ]; then
	plutil -insert CFBundleIconFile -string "$ICNS" "$P"
fi
plutil -lint "$P"

# ── Bytecode Python compile d'avance ─────────────────────────────────────────
# (11/12/2026, 2e course de essai-installation-mac) Apres un « jenga build » depuis l'application installee,
# codesign disait « a sealed resource is missing or invalid » : Python ecrit ses __pycache__ A COTE des
# sources (tools/jenga-src, la bibliotheque standard) s'il ne les trouve pas, donc DANS le bundle scelle.
# Compiles ici, avec le Python embarque lui-meme, AVANT la signature : ils sont scelles avec le reste, et
# Python ne reecrit pas un .pyc a jour (date et taille de la source, conservees par ditto et le dmg).
PYE="$APP/Contents/Resources/tools/python-embed/bin/python3"
if [ -x "$PYE" ]; then
	for d in "$APP/Contents/Resources/tools/jenga-src" "$APP/Contents/Resources/tools/python-embed/lib"; do
		# « || true » : quelques fichiers de test de la bibliotheque standard sont volontairement invalides.
		[ -d "$d" ] && { "$PYE" -m compileall -q -j 0 "$d" > /dev/null 2>&1 || true; }
	done
	echo "bytecode compile : $(find "$APP/Contents/Resources/tools" -name '*.pyc' | wc -l | tr -d ' ') .pyc"
fi

# ── 3. Signature ad hoc, de l'interieur vers l'exterieur ─────────────────────
signer() { codesign --force --sign - --timestamp=none "$1"; }
N=0
while IFS= read -r -d '' f; do
	case "$(file -b "$f")" in
		*Mach-O*)
			signer "$f"
			N=$((N + 1))
			;;
	esac
done < <(find "$APP/Contents/Resources" -type f -print0)
echo "Mach-O des ressources signes ad hoc : $N"
if [ -f "$APP/Contents/MacOS/NKCodeMaj" ]; then signer "$APP/Contents/MacOS/NKCodeMaj"; fi
codesign --force --sign - --timestamp=none --identifier "$IDENT" "$APP"

# ── 4. Verification (le paquet ne part pas si elle echoue) ───────────────────
codesign --verify --deep --strict --verbose=2 "$APP"
codesign -dv "$APP" 2>&1 | grep -E "^(Identifier|Format|Signature|CodeDirectory)" || true
for f in "$EXE" "$APP/Contents/MacOS/NKCodeMaj"; do
	[ -f "$f" ] || continue
	A=$(lipo -archs "$f")
	echo "$(basename "$f") : $A"
	case " $A " in *" $ARCH "*) : ;; *) echo "::error::$(basename "$f") n'est pas $ARCH ($A)"; exit 1 ;; esac
done
if otool -L "$EXE" | tail -n +2 | awk '{print $1}' | grep -v "^@rpath\|^@executable_path\|^@loader_path\|^/usr/lib/\|^/System/"; then
	echo "::error::dependance a un chemin absolu de la machine de construction"
	exit 1
fi

# ── Contre-epreuves (banc seulement) ─────────────────────────────────────────
case "${NK_MAC_MUTATION:-}" in
	"") : ;;
	sans-signature)
		codesign --remove-signature "$EXE"
		echo "::warning::CONTRE-EPREUVE sans-signature : l'executable principal n'est plus signe" ;;
	sans-bits-x)
		chmod a-x "$EXE"
		echo "::warning::CONTRE-EPREUVE sans-bits-x : l'executable principal n'est plus executable" ;;
	*) echo "::error::NK_MAC_MUTATION inconnue : ${NK_MAC_MUTATION}"; exit 1 ;;
esac

# ── 5. Le dmg ────────────────────────────────────────────────────────────────
ST="$OUT/dmg-contenu"
rm -rf "$ST"
mkdir -p "$ST"
ditto "$APP" "$ST/NKCode.app"
ln -s /Applications "$ST/Applications"
cp "$ICI/mac/Ouvrir NKCode sur Mac.txt" "$ST/LISEZ-MOI - Ouvrir NKCode.txt"
DMG="$OUT/NKCode-$V-macos-$ARCH.dmg"
rm -f "$DMG"
# (11/12/2026) « hdiutil: create failed - Resource busy » arrive par intermittence sur les executeurs de
# GitHub (vu sur macos-15-intel, 2e course) : quelques essais espaces.
for essai in 1 2 3 4 5; do
	if hdiutil create -volname "NKCode $V" -srcfolder "$ST" -fs HFS+ -format UDZO -imagekey zlib-level=9 -ov "$DMG" > /dev/null; then
		break
	fi
	[ "$essai" = 5 ] && { echo "::error::hdiutil create a echoue 5 fois"; exit 1; }
	echo "hdiutil create a echoue (essai $essai) : nouvel essai dans 15 s"
	rm -f "$DMG"
	sleep 15
done
hdiutil verify "$DMG" >/dev/null
rm -rf "$ST"
ls -l "$DMG"
shasum -a 256 "$DMG"
