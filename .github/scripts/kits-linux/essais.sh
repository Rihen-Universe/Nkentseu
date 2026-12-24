#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# essais.sh : UN APPRENANT ORDINAIRE, sur une machine Linux qui n'a jamais vu le dépôt Nkentseu, prend les kits
# R3D et NKXR Linux x86_64 que build-kits-linux vient de fabriquer, et s'en sert DEPUIS ZÉRO, comme le dit le
# LISEZMOI du kit (Rodolf, 11/12/2026 : « tout doit être testé et validé et après utilisé dans un projet depuis
# zéro en générant ce kit comme un utilisateur lambda »). Modèle : .github/scripts/kits-mac/essais.sh (kits macOS
# 1.2.0, verts le 21/12/2026) ; les programmes depuis zéro, le critère des images et la lecture du .jenga dans le
# LISEZMOI sont LES MÊMES fichiers (dossier kits-mac) : un seul source pour les deux systèmes. Le lanceur à délai est
# celui de ce dossier (journal écrit ligne à ligne, pile des fils au délai dépassé).
#
# L'apprenant n'a QUE les archives et le Jenga publié (PYTHONPATH = le tag de Jenga, posé par le workflow) : ni le
# dépôt Nkentseu, ni les variables de la fabrication. Il installe les paquets que dit le LISEZMOI (la ligne
# « sudo apt install », lue dans le LISEZMOI de l'archive : la consigne écrite est éprouvée). Son dossier a des
# espaces et des accents. L'écran est un Xvfb (posé par le workflow, DISPLAY) : OpenGL par Mesa (llvmpipe).
# Chaque essai écrit une ligne VERT ou ROUGE dans <journaux>/resume-essais.md ; les CONTRE-ÉPREUVES doivent
# échouer (un critère qui ne peut pas échouer ne prouve rien) : une contre-épreuve qui passe est ROUGE.
#
#   bash essais.sh r3d-nkxr <version> <dossier des archives> <dossier des journaux> <nom de la machine>
# Code : 0 si tout est VERT, 1 sinon.
# =============================================================================
set -u
GROUPE="${1:?groupe manquant (r3d-nkxr)}"
VERSION="${2:?version manquante}"
ARCHIVES="$(cd "${3:?dossier des archives manquant}" && pwd)"
mkdir -p "${4:?dossier des journaux manquant}"
J="$(cd "$4" && pwd)"
MACHINE="${5:?nom de la machine manquant (ex. ubuntu-22.04)}"
ICI="$(cd "$(dirname "$0")" && pwd)"
COMMUN="$(cd "$ICI/../kits-mac" && pwd)"
ZERO="$COMMUN/depuis-zero"
CAPTURES="$J/captures"
mkdir -p "$CAPTURES"
# Le délai d'un programme qui ouvre une fenêtre et dessine en 3D : 300 s (celui du Mac), sauf si la sonde (plus
# bas) mesure que cette machine en demande davantage. ANCIEN : 300 en dur dans chaque appel.
DELAI_FENETRE=300
DELAI_SONDE=900

# Ce que l'apprenant n'a pas : les variables de la fabrication du kit.
unset NK_ENABLE_VULKAN ZERO_AR_DATE

ELEVE="${RUNNER_TEMP:-/tmp}/Élève Test"
TEL="$ELEVE/Téléchargements"
DOC="$ELEVE/Documents/Cours Linux"
rm -rf "$ELEVE"
mkdir -p "$TEL" "$DOC"

R="$J/resume-essais.md"
printf '| Essai | Verdict | Détail |\n|---|---|---|\n' > "$R"
ROUGES=0

Noter() { # <VERT|ROUGE> <essai> <detail>
	echo "| $2 | $1 | $3 |" >> "$R"
	echo "$1 - $2 : $3"
	if [ "$1" = "ROUGE" ]; then
		ROUGES=$((ROUGES + 1))
		echo "::error title=$2::$3"
	fi
	return 0
}

Archive() { # <Kit> : le chemin de l'archive Linux du kit (une seule, quelle que soit la variante du compilateur)
	local n
	n=$(find "$ARCHIVES" -maxdepth 1 -name "$1-$VERSION-linux-x86_64-*.zip" | wc -l | tr -d ' ')
	[ "$n" = "1" ] || { echo "$ARCHIVES/$1-$VERSION-linux-x86_64-(une archive attendue, $n trouvée(s)).zip"; return; }
	find "$ARCHIVES" -maxdepth 1 -name "$1-$VERSION-linux-x86_64-*.zip"
}

Deballer() { # <Kit> : l'archive décompressée dans Téléchargements, comme par un double-clic
	local A
	A="$(Archive "$1")"
	if [ ! -f "$A" ]; then Noter ROUGE "archive $1" "absente : $A"; return 1; fi
	(cd "$TEL" && unzip -q -o "$A")
	if [ ! -f "$TEL/$1/$1.jenga" ]; then Noter ROUGE "archive $1" "pas de $1/$1.jenga dans l'archive"; return 1; fi
	Noter VERT "archive $1" "$(basename "$A") décompressée, $1/$1.jenga présent"
}

# Les paquets du système, installés EXACTEMENT comme le dit le LISEZMOI du kit (sa ligne « sudo apt install ») ;
# puis chacun est vérifié installé. Le runner a déjà beaucoup de paquets : un oubli du LISEZMOI peut passer
# inaperçu ici (limite dite dans le résumé du workflow), mais une ligne absente ou fausse est ROUGE.
PaquetsDuLisezmoi() { # <Kit>
	local LZ="$TEL/$1/LISEZMOI.md" LIGNE P manquants=""
	# Une LIGNE de commande (en début de ligne, au moins un paquet), pas la mention de la commande dans le texte.
	LIGNE="$(grep -m1 -E '^sudo apt install [a-z0-9][a-z0-9 .+-]*$' "$LZ" 2> /dev/null | sed 's/ *$//')"
	if [ -z "$LIGNE" ]; then Noter ROUGE "paquets du LISEZMOI $1" "aucune ligne « sudo apt install <paquets> » dans $1/LISEZMOI.md"; return 1; fi
	# shellcheck disable=SC2086
	if ! sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq ${LIGNE#sudo apt install } > "$J/paquets_$1.log" 2>&1; then
		Noter ROUGE "paquets du LISEZMOI $1" "« $LIGNE » échoue ($(tail -2 "$J/paquets_$1.log" | head -1 | cut -c1-160))"
		return 1
	fi
	for P in ${LIGNE#sudo apt install }; do
		dpkg -s "$P" > /dev/null 2>&1 || manquants="$manquants $P"
	done
	if [ -n "$manquants" ]; then Noter ROUGE "paquets du LISEZMOI $1" "installés mais absents de dpkg :$manquants"; return 1; fi
	Noter VERT "paquets du LISEZMOI $1" "« $LIGNE » : installés"
}

NouveauProjet() { # <dossier> <kit du LISEZMOI> <source main.cpp> <kits à poser...>
	local P="$1" LZ="$2" SRC="$3"
	shift 3
	rm -rf "$P"
	mkdir -p "$P/src" "$P/Kits"
	for K in "$@"; do cp -R "$TEL/$K" "$P/Kits/"; done
	cp "$SRC" "$P/src/main.cpp"
	python3 "$COMMUN/jenga_du_lisezmoi.py" "$TEL/$LZ/LISEZMOI.md" "$P/MonProjet.jenga" > /dev/null
}

Avertissements() { # <journal> : le nombre d'avertissements du compilateur et de l'éditeur de liens
	grep -a -c -E "warning:" "$1" 2> /dev/null || true
}

Construire() { # <dossier> <nom de l'essai> [Debug|Release|les-deux] [option de Jenga...] : 0 si tout se construit
	local P="$1" NOM="$2" QUOI="${3:-les-deux}" r=0 W C L
	shift 3 2> /dev/null || shift $#
	for C in Debug Release; do
		[ "$QUOI" != "les-deux" ] && [ "$QUOI" != "$C" ] && continue
		L="$J/${NOM}_build_$C.log"
		(cd "$P" && python3 -m Jenga build --config "$C" --no-daemon "$@" > "$L" 2>&1) || r=1
		W=$(Avertissements "$L")
		if [ "${W:-0}" != "0" ]; then echo "::warning title=$NOM $C::$W avertissement(s), voir $(basename "$L")"; fi
	done
	return $r
}

Executable() { # <dossier> <Debug|Release> <nom de l'exécutable>
	find "$1/Build/Bin" -type f -name "$3" -perm -u+x -path "*$2*" 2> /dev/null | head -1
}

# Le compilateur qui a VRAIMENT compilé le main.cpp de l'apprenant : la section .comment de son objet (clang y
# écrit « clang version », gcc « GCC: (...) »). Lu dans l'objet, pas deviné d'après la commande.
CompilateurDuMain() { # <dossier du projet> <Debug|Release>
	local O
	# Jenga nomme l'objet d'après le chemin de la source dans le projet (src/main.cpp -> src_main.o, Builder.py
	# v2.12.1 l. 1105-1140). ANCIEN : -name 'main*.o', qui ne le trouvait pas (run 51655931555 : « objet main
	# introuvable »).
	O="$(find "$1/Build/Obj" -type f \( -name 'src_main.o' -o -name 'main*.o' \) -path "*$2*" 2> /dev/null | head -1)"
	[ -n "$O" ] || { echo "objet main introuvable"; return; }
	if readelf -p .comment "$O" 2> /dev/null | grep -q "clang version"; then
		echo "clang ($(readelf -p .comment "$O" | grep -o 'clang version [0-9.]*' | head -1))"
	elif readelf -p .comment "$O" 2> /dev/null | grep -q "GCC: ("; then
		echo "gcc ($(readelf -p .comment "$O" | grep -o 'GCC: ([^)]*) [0-9.]*' | head -1))"
	else
		echo "inconnu"
	fi
}

Juger() { # <critère> <image> <nom> : rend le code de critere_image.py (0 tenu, 1 manqué, 2 illisible)
	python3 "$COMMUN/critere_image.py" "$1" "$2" "$3" > "$J/critere_$(echo "$3" | tr ' /' '__').txt" 2>&1
	local c=$?
	tail -2 "$J/critere_$(echo "$3" | tr ' /' '__').txt" | head -1
	return $c
}

KitCharge() { # <journal> <Kit> : Jenga dit le numéro du kit au chargement
	grep -a -q "\[kit $2 $VERSION\] charge depuis" "$1"
}

# ---------------------------------------------------------------------------------------------------------------
# Un projet qui dessine : construit, lancé en Debug PAR `jenga run` (la commande du LISEZMOI) et en Release par son
# exécutable, chaque capture jugée ; puis la contre-épreuve : la ligne <marque> retirée du source, le critère DOIT
# manquer.
#   EssaiDessin <nom> <dossier> <Kit chargé> <critère> <marque> <arguments de capture : modèle avec @PNG@>
# ---------------------------------------------------------------------------------------------------------------
EssaiDessin() {
	local NOM="$1" P="$2" KIT="$3" CRIT="$4" MARQUE="$5" MODELE="$6" C X PNG ARGS code VERDICT
	if ! Construire "$P" "$NOM"; then
		Noter ROUGE "$NOM : construction" "jenga build échoue ($(grep -a -i -E "error|erreur" "$J/${NOM}_build_Debug.log" "$J/${NOM}_build_Release.log" 2> /dev/null | head -1 | cut -c1-200))"
		return
	fi
	if KitCharge "$J/${NOM}_build_Debug.log" "$KIT"; then
		Noter VERT "$NOM : construction" "Debug et Release ; [kit $KIT $VERSION] charge depuis Kits/$KIT ; main.cpp compilé par $(CompilateurDuMain "$P" Debug) ; avertissements : $(Avertissements "$J/${NOM}_build_Debug.log") + $(Avertissements "$J/${NOM}_build_Release.log")"
	else
		Noter ROUGE "$NOM : construction" "construit, mais Jenga ne dit pas [kit $KIT $VERSION] au chargement"
	fi
	for C in Debug Release; do
		PNG="$CAPTURES/${NOM}-$MACHINE-$C.png"
		rm -f "$PNG"
		ARGS="${MODELE//@PNG@/$PNG}"
		if [ "$C" = "Debug" ]; then
			# shellcheck disable=SC2086
			(cd "$P" && bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}_run_$C.log" python3 -m Jenga run --no-daemon --args $ARGS)
		else
			X="$(Executable "$P" "$C" MonProjet)"
			if [ -z "$X" ]; then Noter ROUGE "$NOM : $C" "exécutable introuvable sous Build/Bin"; continue; fi
			# shellcheck disable=SC2086
			(cd "$P" && bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}_run_$C.log" "$X" $ARGS)
		fi
		code=$?
		if [ ! -s "$PNG" ]; then
			Noter ROUGE "$NOM : $C" "aucune capture (code $code ; $(grep -a -i -E "error|erreur|refus|echec" "$J/${NOM}_run_$C.log" | head -1 | cut -c1-200))"
			continue
		fi
		if VERDICT="$(Juger "$CRIT" "$PNG" "$NOM $C")"; then
			Noter VERT "$NOM : $C" "code $code ; $VERDICT ; $(grep -a -h -o "API graphique : [A-Za-z0-9 ]*" "$J/${NOM}_run_$C.log" | head -1)"
		else
			Noter ROUGE "$NOM : $C" "code $code ; $VERDICT"
		fi
	done
	# La contre-épreuve : l'apprenant oublie la ligne qui dessine l'objet.
	local PC="$P-contre-epreuve"
	rm -rf "$PC"
	cp -R "$P" "$PC"
	rm -rf "$PC/Build"
	grep -v "$MARQUE" "$P/src/main.cpp" > "$PC/src/main.cpp"
	if cmp -s "$P/src/main.cpp" "$PC/src/main.cpp"; then
		Noter ROUGE "$NOM : contre-épreuve" "la ligne $MARQUE n'existe pas : rien n'a été retiré"
		return
	fi
	PNG="$CAPTURES/${NOM}-$MACHINE-contre-epreuve.png"
	rm -f "$PNG"
	ARGS="${MODELE//@PNG@/$PNG}"
	if ! Construire "$PC" "${NOM}-contre-epreuve" Release; then
		Noter ROUGE "$NOM : contre-épreuve" "le projet sans $MARQUE ne se construit pas"
		return
	fi
	X="$(Executable "$PC" Release MonProjet)"
	# shellcheck disable=SC2086
	(cd "$PC" && bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}-contre-epreuve_run.log" "$X" $ARGS)
	if [ ! -s "$PNG" ]; then
		Noter ROUGE "$NOM : contre-épreuve" "aucune capture : la contre-épreuve ne juge rien"
		return
	fi
	VERDICT="$(Juger "$CRIT" "$PNG" "$NOM contre-epreuve")"
	if [ $? -eq 1 ]; then
		Noter VERT "$NOM : contre-épreuve" "sans la ligne $MARQUE, le critère MANQUE comme attendu ; $VERDICT"
	else
		Noter ROUGE "$NOM : contre-épreuve" "sans la ligne $MARQUE, le critère ne manque pas : il ne prouve rien ; $VERDICT"
	fi
}

# Le même projet 3D compilé par g++ (l'apprenant qui n'a installé que gcc : `--toolchain host-gcc`). Les archives du
# kit viennent de clang, avec la libstdc++ du système : gcc doit les lier. Le compilateur du main.cpp est LU dans
# son objet (gcc attendu) ; le projet compilé par clang (EssaiDessin) a dit « clang » : l'instrument distingue.
EssaiGcc() { # <nom> <dossier> <dossier du même projet compilé par clang (EssaiDessin)>
	local NOM="$1" P="$2" PCLANG="$3" X PNG VERDICT QUI QUICLANG code
	if ! command -v g++ > /dev/null 2>&1; then Noter ROUGE "$NOM" "g++ absent de la machine"; return; fi
	if ! Construire "$P" "$NOM" Release --toolchain host-gcc; then
		Noter ROUGE "$NOM : construction" "jenga build --toolchain host-gcc échoue ($(grep -a -i -E "error|erreur" "$J/${NOM}_build_Release.log" | head -1 | cut -c1-200))"
		return
	fi
	QUI="$(CompilateurDuMain "$P" Release)"
	QUICLANG="$(CompilateurDuMain "$PCLANG" Release)"
	case "$QUI/$QUICLANG" in
		gcc*/clang*) Noter VERT "$NOM : construction" "Release ; main.cpp compilé par $QUI (le projet sans option : $QUICLANG) ; avertissements : $(Avertissements "$J/${NOM}_build_Release.log")" ;;
		*) Noter ROUGE "$NOM : construction" "main.cpp compilé par « $QUI » (gcc attendu), le projet sans option par « $QUICLANG » (clang attendu) : l'essai ne prouve rien"; return ;;
	esac
	X="$(Executable "$P" Release MonProjet)"
	PNG="$CAPTURES/${NOM}-$MACHINE-Release.png"
	rm -f "$PNG"
	(cd "$P" && bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}_run_Release.log" "$X" --images 120 --capture "$PNG")
	code=$?
	if [ -s "$PNG" ] && VERDICT="$(Juger rouge "$PNG" "$NOM Release")"; then
		Noter VERT "$NOM : Release" "code $code ; $VERDICT"
	else
		Noter ROUGE "$NOM : Release" "code $code ; ${VERDICT:-aucune capture}"
	fi
}

# Le kit amputé de son module principal : le projet ne doit PLUS se lier (la preuve qu'il se liait au kit).
EssaiKitAmpute() { # <nom> <dossier du projet> <Kit> <module, ex. NKRenderer>
	local NOM="$1" P="$2" KIT="$3" M="$4" PA="$2-kit-ampute" n
	rm -rf "$PA"
	cp -R "$P" "$PA"
	rm -rf "$PA/Build"
	n=$(find "$PA/Kits/$KIT/lib" \( -name "$M.a" -o -name "lib$M.a" \) | wc -l | tr -d ' ')
	find "$PA/Kits/$KIT/lib" \( -name "$M.a" -o -name "lib$M.a" \) -delete
	if [ "$n" = "0" ]; then Noter ROUGE "$NOM : kit amputé" "$M.a absent du kit : rien n'a été retiré"; return; fi
	if Construire "$PA" "${NOM}-kit-ampute" Release; then
		Noter ROUGE "$NOM : kit amputé" "$M.a retiré ($n fichier(s)) et le projet se construit encore : il ne se liait pas au kit"
	else
		Noter VERT "$NOM : kit amputé" "$M.a retiré ($n fichier(s)) : la construction échoue, comme attendu ($(grep -a -i -E "error|undefined|introuvable" "$J/${NOM}-kit-ampute_build_Release.log" | head -1 | cut -c1-160))"
	fi
}

TaillePng() { # <image.png> : « LxH », lu dans l'en-tête IHDR ; « absente » ou « illisible » sinon
	[ -s "$1" ] || { echo "absente"; return; }
	python3 -c 'import struct,sys
d = open(sys.argv[1], "rb").read(24)
print("%dx%d" % struct.unpack(">II", d[16:24]) if d[:8] == b"\x89PNG\r\n\x1a\n" else "illisible")' "$1"
}

# LA PLACE RETENUE DE LA FENÊTRE (voie générique de NKWindow, posée dans NkXLibWindow le 21/12/2026, « construite,
# non prouvée » sous Linux). Le même programme lancé 3 fois, place ACTIVE dans un dossier du banc (NK_PLACE_DOSSIER,
# jamais celui de l'utilisateur), doit garder la même taille, lue dans sa capture. La contre-épreuve rejoue le défaut
# vu sur Mac DANS LE FICHIER de la place (la hauteur retenue perd 32 px après le 1er lancement) : le critère DOIT
# manquer ; s'il tient, la place n'est pas rendue. Sous Xvfb il n'y a pas de gestionnaire de fenêtres (pas de cadre) :
# l'essai prouve que la place est écrite et rendue, pas l'écart cadre / contenu d'un vrai bureau.
EssaiPlace() { # <nom> <dossier du projet> <exécutable> <arguments de capture : modèle avec @PNG@>
	local NOM="$1" P="$2" EXE="$3" MODELE="$4" X CAS PLACE TAILLES i PNG ARGS F LIGNE egales
	X="$(Executable "$P" Release "$EXE")"
	if [ -z "$X" ]; then Noter ROUGE "$NOM : place retenue" "exécutable Release introuvable"; return; fi
	for CAS in essai contre-epreuve; do
		PLACE="$J/place-$NOM-$CAS"
		rm -rf "$PLACE"
		mkdir -p "$PLACE"
		TAILLES=""
		LIGNE=""
		F=""
		for i in 1 2 3; do
			PNG="$CAPTURES/${NOM}-place-$CAS-$i.png"
			rm -f "$PNG"
			ARGS="${MODELE//@PNG@/$PNG}"
			# shellcheck disable=SC2086
			(cd "$P" && NK_PLACE_DOSSIER="$PLACE" bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}_place_${CAS}_$i.log" "$X" $ARGS)
			TAILLES="$TAILLES $(TaillePng "$PNG")"
			F="$(find "$PLACE" -name '*.place' | head -1)"
			[ -n "$F" ] && LIGNE="$(grep -a "^fenetre=" "$F" | head -1)"
			if [ "$CAS" = "contre-epreuve" ] && [ "$i" = "1" ] && [ -n "$F" ]; then
				awk -F'[=|]' '/^fenetre=/ { printf "fenetre=%s|%s|%s|%d\n", $2, $3, $4, $5 - 32; next } { print }' "$F" > "$F.tmp" \
					&& mv "$F.tmp" "$F"
			fi
		done
		# shellcheck disable=SC2086
		set -- $TAILLES
		egales=1
		{ [ "$1" = "$2" ] && [ "$2" = "$3" ] && case "$1" in *x*) true ;; *) false ;; esac; } || egales=0
		if [ "$CAS" = "essai" ]; then
			if [ -z "$F" ]; then
				Noter ROUGE "$NOM : place retenue" "aucun fichier .place écrit dans le dossier du banc : la place n'est pas active ; relevé :$TAILLES"
			elif [ $egales -eq 1 ]; then
				Noter VERT "$NOM : place retenue" "3 lancements, même taille ; relevé :$TAILLES ; $LIGNE"
			else
				Noter ROUGE "$NOM : place retenue" "la taille change d'un lancement à l'autre ; relevé :$TAILLES ; $LIGNE"
			fi
		else
			if [ $egales -eq 0 ]; then
				Noter VERT "$NOM : place retenue, contre-épreuve" "hauteur retenue -32 px : le critère MANQUE comme attendu ; relevé :$TAILLES"
			else
				Noter ROUGE "$NOM : place retenue, contre-épreuve" "hauteur retenue -32 px et la taille ne change pas : la place n'est pas rendue ; relevé :$TAILLES"
			fi
		fi
	done
}

# Le projet VR depuis zéro : simulateur de NKXR, sans fenêtre ; Debug par `jenga run`, Release par l'exécutable ;
# critère stereo ; contre-épreuve NK_XR_SIM_IPD=0 (les deux yeux confondus : le critère DOIT manquer) ; un casque
# demandé (OpenXR) est refusé en le disant, code 2, jamais un plantage (sous Linux, pas de casque).
EssaiVR() { # <nom> <dossier> <Kit chargé>
	local NOM="$1" P="$2" KIT="$3" C X IMG code VERDICT tenu
	if ! Construire "$P" "$NOM"; then
		Noter ROUGE "$NOM : construction" "jenga build échoue ($(grep -a -i -E "error|erreur" "$J/${NOM}_build_Debug.log" "$J/${NOM}_build_Release.log" 2> /dev/null | head -1 | cut -c1-200))"
		return
	fi
	if KitCharge "$J/${NOM}_build_Debug.log" "$KIT"; then
		Noter VERT "$NOM : construction" "Debug et Release ; [kit $KIT $VERSION] charge depuis Kits/$KIT ; avertissements : $(Avertissements "$J/${NOM}_build_Debug.log") + $(Avertissements "$J/${NOM}_build_Release.log")"
	else
		Noter ROUGE "$NOM : construction" "construit, mais Jenga ne dit pas [kit $KIT $VERSION] au chargement"
	fi
	for C in Debug Release; do
		IMG="$CAPTURES/${NOM}-$MACHINE-$C.bmp"
		rm -f "$IMG"
		if [ "$C" = "Debug" ]; then
			(cd "$P" && bash "$ICI/lancer.sh" 120 "$J/${NOM}_run_$C.log" python3 -m Jenga run --no-daemon --args --images 30 --capture "$IMG")
		else
			X="$(Executable "$P" "$C" MonProjet)"
			(cd "$P" && bash "$ICI/lancer.sh" 120 "$J/${NOM}_run_$C.log" "$X" --images 30 --capture "$IMG")
		fi
		code=$?
		if [ ! -s "$IMG" ]; then Noter ROUGE "$NOM : $C" "aucune image (code $code)"; continue; fi
		VERDICT="$(Juger stereo "$IMG" "$NOM $C")"
		tenu=$?
		# Le code de `jenga run` (Debug) n'est pas celui du programme : en Debug, l'image juge ; en Release,
		# l'exécutable est lancé seul et son code compte aussi.
		if [ $tenu -eq 0 ] && { [ "$C" = "Debug" ] || [ "$code" = "0" ]; }; then
			Noter VERT "$NOM : $C" "code $code ; $VERDICT ; $(grep -a -h -o "systeme XR : [A-Za-z0-9 ]*" "$J/${NOM}_run_$C.log" | head -1)"
		else
			Noter ROUGE "$NOM : $C" "code $code ; $VERDICT"
		fi
	done
	X="$(Executable "$P" Release MonProjet)"
	IMG="$CAPTURES/${NOM}-$MACHINE-ipd0.bmp"
	rm -f "$IMG"
	(cd "$P" && NK_XR_SIM_IPD=0 bash "$ICI/lancer.sh" 120 "$J/${NOM}_run_ipd0.log" "$X" --images 30 --capture "$IMG")
	VERDICT="$(Juger stereo "$IMG" "$NOM IPD 0")"
	if [ $? -eq 1 ]; then
		Noter VERT "$NOM : contre-épreuve" "NK_XR_SIM_IPD=0 : le critère MANQUE comme attendu ; $VERDICT"
	else
		Noter ROUGE "$NOM : contre-épreuve" "NK_XR_SIM_IPD=0 : le critère ne manque pas ; $VERDICT"
	fi
	X="$(Executable "$P" Debug MonProjet)"
	(cd "$P" && NK_XR_BACKEND=openxr bash "$ICI/lancer.sh" 120 "$J/${NOM}_run_openxr.log" "$X" --images 5 --capture "$CAPTURES/${NOM}-openxr.bmp")
	code=$?
	if [ "$code" = "2" ] && grep -a -q "non port" "$J/${NOM}_run_openxr.log"; then
		Noter VERT "$NOM : casque OpenXR demandé" "refus nommé (« Backend OpenXR non porté sur cette plateforme »), code 2, aucun plantage"
	else
		Noter ROUGE "$NOM : casque OpenXR demandé" "code $code (attendu : 2 et le message « non porté ») ; $(grep -a -i "openxr" "$J/${NOM}_run_openxr.log" | head -1 | cut -c1-200)"
	fi
}

# Un exemple du kit, copié comme le dit le LISEZMOI (section 3), construit, lancé par son exécutable.
CopierExemple() { # <Kit> <Exemple> <dossier>
	rm -rf "$3"
	mkdir -p "$(dirname "$3")"
	cp -R "$TEL/$1/Exemples/$2" "$3"
	if [ ! -f "$3/$2.jenga" ]; then Noter ROUGE "Exemple $2" "copie de l'exemple ratée : pas de $2.jenga"; fi
	mkdir -p "$3/Kits"
	cp -R "$TEL/$1" "$3/Kits/"
}

# LA SONDE DE DURÉE (run 51655931555 : sur ubuntu-22.04, Mesa 23.2 et LLVM 15, le projet 3D tué à 300 s sans
# capture, dans tous ses lancements ; sur ubuntu-24.04, LLVM 20, 120 images en 12 s). Le projet 3D en Debug (son
# journal dit l'image atteinte), lancé UNE fois avec un délai long : s'il finit, sa durée est écrite et le délai des
# programmes à fenêtre est porté à 3 fois cette durée (900 s au plus) ; s'il ne finit pas, la pile de ses fils est
# résumée (le lanceur l'écrit au délai) : on sait s'il calcule ou s'il attend. Le critère des images ne change pas.
Sonde3D() { # <dossier du projet 3D>
	local P="$1" X PNG code D IMG PILE C0 C1 GL
	if ! Construire "$P" "3D-sonde" Debug; then Noter ROUGE "3D sonde : durée" "le projet ne se construit pas"; return; fi
	X="$(Executable "$P" Debug MonProjet)"
	PNG="$CAPTURES/3D-sonde-$MACHINE.png"
	rm -f "$PNG"
	C0=$(du -sk "$HOME/.cache/mesa_shader_cache" 2> /dev/null | cut -f1)
	(cd "$P" && bash "$ICI/lancer.sh" "$DELAI_SONDE" "$J/3D-sonde_run.log" "$X" --images 120 --capture "$PNG")
	code=$?
	C1=$(du -sk "$HOME/.cache/mesa_shader_cache" 2> /dev/null | cut -f1)
	D=$(grep -a -o "^duree [0-9]*" "$J/3D-sonde_run.log" | tail -1 | grep -o "[0-9]*")
	IMG=$(grep -a -o "Execute frame=[0-9]*\|(image [0-9]*)" "$J/3D-sonde_run.log" | tail -1)
	GL=$(grep -a -o "Initialized (GL [^)]*)[^)]*)" "$J/3D-sonde_run.log" | head -1)
	if [ "$code" = "0" ] && [ -s "$PNG" ]; then
		Noter VERT "3D sonde : durée" "120 images et la capture en ${D:-?} s (délai $DELAI_SONDE s) ; $GL ; cache de Mesa ${C0:-0} -> ${C1:-0} Ko"
		if [ -n "$D" ] && [ "$D" -gt 100 ]; then
			DELAI_FENETRE=$((D * 3))
			[ "$DELAI_FENETRE" -gt 900 ] && DELAI_FENETRE=900
			echo "::warning title=3D sonde::$MACHINE : $D s pour 120 images ; délai des programmes à fenêtre : $DELAI_FENETRE s"
		fi
	else
		PILE="$(grep -a -o -E ' in [A-Za-z_][A-Za-z0-9_:~]* \(' "$J/3D-sonde_run.log.pile.txt" 2> /dev/null | sed 's/^ in //; s/ ($//' \
			| sort | uniq -c | sort -rn | head -6 | awk '{ printf "%s x%s ; ", $2, $1 }')"
		# Un diagnostic, qui ne juge rien et ne change pas le rouge : le même programme par softpipe, le rasteriseur
		# de Mesa SANS compilation par LLVM (run 51668091451, 22.04 : bloqué dans glMemoryBarrier, les fils de
		# llvmpipe dans leur code compilé, à l'image 3). S'il dépasse l'image 3, le blocage tient à la compilation de
		# llvmpipe (LLVM 15) ; s'il s'arrête au même endroit, il tient au programme de rendu.
		local CS IS GS DS
		(cd "$P" && GALLIUM_DRIVER=softpipe bash "$ICI/lancer.sh" 600 "$J/3D-sonde-softpipe_run.log" "$X" --images 6)
		CS=$?
		IS=$(grep -a -o "Execute frame=[0-9]*\|(image [0-9]*)" "$J/3D-sonde-softpipe_run.log" | tail -1)
		GS=$(grep -a -o "Initialized (GL [^)]*)[^)]*)" "$J/3D-sonde-softpipe_run.log" | head -1)
		DS=$(grep -a -o "^duree [0-9]*" "$J/3D-sonde-softpipe_run.log" | tail -1 | grep -o "[0-9]*")
		Noter ROUGE "3D sonde : durée" "code $code en ${D:-?} s ; dernière image dite : ${IMG:-aucune} ; $GL ; cache de Mesa ${C0:-0} -> ${C1:-0} Ko ; pile : ${PILE:-aucune} ; diagnostic softpipe (6 images, sans LLVM) : code $CS en ${DS:-?} s, dernière image dite : ${IS:-aucune}, ${GS:-GL non dit}"
	fi
}

# LE RENDU LOGICIEL DE NKRHI, que le LISEZMOI conseille sans carte graphique (NK_GFX_BACKEND=software) : le projet 3D
# en Debug (son journal dit l'API retenue), le cube rouge doit se voir et l'API doit être « Software ». Ce rendu
# peint des faces unies (7 couleurs dans l'image, run 51668091451) : il est jugé par le critère rouge-plat, pas par
# le critère rouge du rendu lissé, qui reste celui d'OpenGL ; sa contre-épreuve est le projet sans CUBE_ROUGE.
EssaiLogiciel() { # <nom> <dossier du projet 3D>
	local NOM="$1" P="$2" X PNG code VERDICT API
	X="$(Executable "$P" Debug MonProjet)"
	if [ -z "$X" ]; then Noter ROUGE "$NOM" "exécutable Debug introuvable"; return; fi
	PNG="$CAPTURES/${NOM}-$MACHINE-Debug.png"
	rm -f "$PNG"
	(cd "$P" && NK_GFX_BACKEND=software bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}_run_Debug.log" "$X" --images 120 --capture "$PNG")
	code=$?
	API="$(grep -a -h -o "API graphique : [A-Za-z0-9 ]*" "$J/${NOM}_run_Debug.log" | head -1)"
	if [ -s "$PNG" ] && VERDICT="$(Juger rouge-plat "$PNG" "$NOM Debug")" && [ "$API" = "API graphique : Software" ]; then
		Noter VERT "$NOM" "NK_GFX_BACKEND=software : code $code ; $VERDICT ; $API ; $(grep -a -o "^duree [0-9]* s" "$J/${NOM}_run_Debug.log" | tail -1)"
	else
		Noter ROUGE "$NOM" "NK_GFX_BACKEND=software : code $code ; ${VERDICT:-aucune capture} ; ${API:-API non dite} ; $(grep -a -o "^duree [0-9]* s" "$J/${NOM}_run_Debug.log" | tail -1)"
	fi
	# La contre-épreuve du rendu logiciel : le projet sans la ligne CUBE_ROUGE (construit en Release par EssaiDessin),
	# lancé en rendu logiciel : le critère rouge-plat doit MANQUER.
	X="$(Executable "$P-contre-epreuve" Release MonProjet)"
	if [ -z "$X" ]; then Noter ROUGE "$NOM : contre-épreuve" "exécutable de la contre-épreuve introuvable"; return; fi
	PNG="$CAPTURES/${NOM}-$MACHINE-contre-epreuve.png"
	rm -f "$PNG"
	(cd "$P-contre-epreuve" && NK_GFX_BACKEND=software bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/${NOM}-contre-epreuve_run.log" "$X" --images 120 --capture "$PNG")
	code=$?
	if [ ! -s "$PNG" ]; then
		Noter ROUGE "$NOM : contre-épreuve" "aucune capture (code $code) : la contre-épreuve ne juge rien"
		return
	fi
	VERDICT="$(Juger rouge-plat "$PNG" "$NOM contre-epreuve")"
	if [ $? -eq 1 ]; then
		Noter VERT "$NOM : contre-épreuve" "sans la ligne CUBE_ROUGE, le critère rouge-plat MANQUE comme attendu ; $VERDICT"
	else
		Noter ROUGE "$NOM : contre-épreuve" "sans la ligne CUBE_ROUGE, le critère rouge-plat ne manque pas : il ne prouve rien ; $VERDICT"
	fi
}

if [ "$GROUPE" != "r3d-nkxr" ]; then
	echo "groupe inconnu : $GROUPE"
	exit 1
fi

echo "Machine : $MACHINE ; $(. /etc/os-release && echo "$PRETTY_NAME") ; $(ldd --version | head -1) ; DISPLAY=${DISPLAY:-aucun}"
echo "Compilateurs : $(clang++ --version 2> /dev/null | head -1) ; $(g++ --version 2> /dev/null | head -1)"
Deballer R3D && Deballer NKXR && PaquetsDuLisezmoi R3D && PaquetsDuLisezmoi NKXR
if [ $ROUGES -eq 0 ]; then
	NouveauProjet "$DOC/3D/MonProjet" R3D "$ZERO/3D/main.cpp" R3D
	Sonde3D "$DOC/3D/MonProjet"
	EssaiDessin "3D-depuis-zero" "$DOC/3D/MonProjet" R3D rouge CUBE_ROUGE "--images 120 --capture @PNG@"
	EssaiLogiciel "3D-depuis-zero-logiciel" "$DOC/3D/MonProjet"
	EssaiKitAmpute "3D-depuis-zero" "$DOC/3D/MonProjet" R3D NKRenderer
	# Ce que l'exécutable demande au système (NEEDED), et que chacune se trouve sur cette machine (ldd).
	X="$(Executable "$DOC/3D/MonProjet" Release MonProjet)"
	if [ -n "$X" ]; then
		BESOINS="$(readelf -d "$X" | grep -o 'NEEDED.*\[.*\]' | sed 's/.*\[\(.*\)\]/\1/' | tr '\n' ' ')"
		if ldd "$X" > "$J/3D-depuis-zero_ldd.txt" 2>&1 && ! grep -q "not found" "$J/3D-depuis-zero_ldd.txt"; then
			Noter VERT "3D-depuis-zero : bibliothèques du système" "toutes trouvées (ldd) : $BESOINS"
		else
			Noter ROUGE "3D-depuis-zero : bibliothèques du système" "$(grep "not found" "$J/3D-depuis-zero_ldd.txt" | tr -s ' \t' ' ' | tr '\n' ';') ; demandées : $BESOINS"
		fi
	fi
	EssaiPlace "3D-depuis-zero" "$DOC/3D/MonProjet" MonProjet "--images 30 --capture @PNG@"

	NouveauProjet "$DOC/3D gcc/MonProjet" R3D "$ZERO/3D/main.cpp" R3D
	EssaiGcc "3D-depuis-zero-gcc" "$DOC/3D gcc/MonProjet" "$DOC/3D/MonProjet"

	NouveauProjet "$DOC/VR kit R3D/MonProjet" R3D "$ZERO/VR/main.cpp" R3D
	EssaiVR "VR-depuis-zero-kit-R3D" "$DOC/VR kit R3D/MonProjet" R3D

	NouveauProjet "$DOC/VR kit NKXR/MonProjet" NKXR "$ZERO/VR/main.cpp" NKXR
	EssaiVR "VR-depuis-zero-kit-NKXR" "$DOC/VR kit NKXR/MonProjet" NKXR
	EssaiKitAmpute "VR-depuis-zero-kit-NKXR" "$DOC/VR kit NKXR/MonProjet" NKXR NKXR

	# Les deux kits de la MÊME livraison dans un projet : la garde « un module, une origine » les accepte.
	P="$DOC/R3D et NKXR/MonProjet"
	NouveauProjet "$P" R3D "$ZERO/VR/main.cpp" R3D NKXR
	awk '{ print } /loadkit\("R3D"\)/ { sub(/loadkit\("R3D"\).*/, "loadkit(\"NKXR\")"); print } /user3d\(\)/ { sub(/user3d\(\).*/, "usenkxr()"); print }' \
		"$P/MonProjet.jenga" > "$P/MonProjet.jenga.tmp" && mv "$P/MonProjet.jenga.tmp" "$P/MonProjet.jenga"
	if Construire "$P" "R3D-et-NKXR" Release && KitCharge "$J/R3D-et-NKXR_build_Release.log" NKXR; then
		Noter VERT "R3D et NKXR ensemble" "même livraison : le projet charge les deux kits et se construit"
	else
		Noter ROUGE "R3D et NKXR ensemble" "$(grep -a -i -E "deux constructions|error" "$J/R3D-et-NKXR_build_Release.log" | head -1 | cut -c1-220)"
	fi

	# Les deux exemples du kit R3D.
	P="$DOC/Exemples/MonProjetR3D"
	CopierExemple R3D MonProjetR3D "$P"
	if Construire "$P" "Exemple-MonProjetR3D"; then
		X="$(Executable "$P" Release MonProjetR3D)"
		PNG="$CAPTURES/MonProjetR3D-$MACHINE-Release.png"
		VERDICT=""
		(cd "$P" && bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/Exemple-MonProjetR3D_run.log" "$X" --images 60 --capture "$PNG")
		code=$?
		if [ -s "$PNG" ] && VERDICT="$(Juger scene "$PNG" "MonProjetR3D Release")"; then
			Noter VERT "Exemple MonProjetR3D" "code $code ; $VERDICT"
		else
			Noter ROUGE "Exemple MonProjetR3D" "code $code ; ${VERDICT:-aucune capture}"
		fi
	else
		Noter ROUGE "Exemple MonProjetR3D" "ne se construit pas"
	fi
	P="$DOC/Exemples/MonProjetVR"
	CopierExemple R3D MonProjetVR "$P"
	if Construire "$P" "Exemple-MonProjetVR"; then
		X="$(Executable "$P" Debug MonProjetVR)"
		(cd "$P" && bash "$ICI/lancer.sh" "$DELAI_FENETRE" "$J/Exemple-MonProjetVR_run.log" "$X" --images 60)
		code=$?
		V="$(grep -a -h -o "vues localisees : [0-9]*" "$J/Exemple-MonProjetVR_run.log" | tail -1)"
		if [ "$code" = "0" ] && [ "$V" = "vues localisees : 60" ]; then
			Noter VERT "Exemple MonProjetVR" "code 0 ; 60 images, $V ; $(grep -a -h -o "systeme XR : [A-Za-z0-9 ]*" "$J/Exemple-MonProjetVR_run.log" | head -1)"
		else
			Noter ROUGE "Exemple MonProjetVR" "code $code (2 : session refusée ; 5 : aucune vue) ; ${V:-pas de ligne vues localisees}"
		fi
	else
		Noter ROUGE "Exemple MonProjetVR" "ne se construit pas"
	fi
fi

echo
cat "$R"
[ -n "${GITHUB_STEP_SUMMARY:-}" ] && { echo "### Essais depuis zéro : R3D et NKXR $VERSION, Linux x86_64, $MACHINE"; cat "$R"; } >> "$GITHUB_STEP_SUMMARY"
if [ $ROUGES -ne 0 ]; then
	echo "$ROUGES essai(s) ROUGE(S)"
	exit 1
fi
echo "Tous les essais sont VERTS"
exit 0
