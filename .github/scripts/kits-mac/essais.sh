#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# essais.sh — UN APPRENANT ORDINAIRE prend les kits macOS que build-kits-mac vient de fabriquer, et s'en sert
# DEPUIS ZÉRO, comme le dit le LISEZMOI du kit (Rodolf, 11/12/2026 : « tout doit être testé et validé et après
# utilisé dans un projet depuis zéro en générant ce kit comme un utilisateur lambda »).
#
# L'apprenant n'a QUE l'archive et le Jenga publié (PYTHONPATH = le tag de Jenga, posé par le workflow) : ni le
# dépôt Nkentseu, ni les variables de la fabrication. Son dossier a des espaces et des accents.
# Chaque essai écrit une ligne VERT ou ROUGE dans <journaux>/resume-essais.md ; les CONTRE-ÉPREUVES doivent
# échouer (un critère qui ne peut pas échouer ne prouve rien) : une contre-épreuve qui passe est ROUGE.
#
#   bash essais.sh r3d-nkxr     <arm64|x86_64> <version> <dossier des archives> <dossier des journaux>
#   bash essais.sh canvasreseau <arm64|x86_64> <version> <dossier des archives> <dossier des journaux>
# Code : 0 si tout est VERT, 1 sinon.
# =============================================================================
set -u
GROUPE="${1:?groupe manquant (r3d-nkxr ou canvasreseau)}"
ARCH="${2:?architecture manquante}"
VERSION="${3:?version manquante}"
ARCHIVES="$(cd "${4:?dossier des archives manquant}" && pwd)"
mkdir -p "${5:?dossier des journaux manquant}"
J="$(cd "$5" && pwd)"
ICI="$(cd "$(dirname "$0")" && pwd)"
ZERO="$ICI/depuis-zero"
CAPTURES="$J/captures"
mkdir -p "$CAPTURES"

# Ce que l'apprenant n'a pas : les variables de la fabrication du kit.
unset MACOSX_DEPLOYMENT_TARGET NK_ENABLE_VULKAN ZERO_AR_DATE

ELEVE="${RUNNER_TEMP:-/tmp}/Élève Test"
TEL="$ELEVE/Téléchargements"
DOC="$ELEVE/Documents/Cours Mac"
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

Archive() { # <Kit> : le chemin de l'archive du kit
	echo "$ARCHIVES/$1-$VERSION-macos-$ARCH-appleclang-libcxx-statique.zip"
}

Deballer() { # <Kit> : l'archive décompressée dans Téléchargements, comme par un double-clic
	local A
	A="$(Archive "$1")"
	if [ ! -f "$A" ]; then Noter ROUGE "archive $1" "absente : $A"; return 1; fi
	(cd "$TEL" && unzip -q -o "$A")
	if [ ! -f "$TEL/$1/$1.jenga" ]; then Noter ROUGE "archive $1" "pas de $1/$1.jenga dans l'archive"; return 1; fi
	Noter VERT "archive $1" "$(basename "$A") décompressée, $1/$1.jenga présent"
}

NouveauProjet() { # <dossier> <kit du LISEZMOI> <source main.cpp> <kits à poser...>
	local P="$1" LZ="$2" SRC="$3"
	shift 3
	rm -rf "$P"
	mkdir -p "$P/src" "$P/Kits"
	for K in "$@"; do cp -R "$TEL/$K" "$P/Kits/"; done
	cp "$SRC" "$P/src/main.cpp"
	python3 "$ICI/jenga_du_lisezmoi.py" "$TEL/$LZ/LISEZMOI.md" "$P/MonProjet.jenga" > /dev/null
}

Avertissements() { # <journal> : le nombre d'avertissements du compilateur et de l'éditeur de liens
	grep -a -c -E "warning:|ld: warning" "$1" 2> /dev/null || true
}

Construire() { # <dossier> <nom de l'essai> [Debug|Release|les-deux] : rend 0 si tout se construit
	local P="$1" NOM="$2" QUOI="${3:-les-deux}" r=0 W
	for C in Debug Release; do
		[ "$QUOI" != "les-deux" ] && [ "$QUOI" != "$C" ] && continue
		local L="$J/${NOM}_build_$C.log"
		if [ "$C" = "Debug" ]; then
			(cd "$P" && python3 -m Jenga build --no-daemon > "$L" 2>&1) || r=1
		else
			(cd "$P" && python3 -m Jenga build --config Release --no-daemon > "$L" 2>&1) || r=1
		fi
		W=$(Avertissements "$L")
		if [ "${W:-0}" != "0" ]; then echo "::warning title=$NOM $C::$W avertissement(s), voir $(basename "$L")"; fi
	done
	return $r
}

Executable() { # <dossier> <Debug|Release> <nom de l'exécutable>
	find "$1/Build/Bin" -type f -name "$3" -perm -u+x -path "*$2*" 2> /dev/null | head -1
}

Juger() { # <critère> <image> <nom> : rend le code de critere_image.py (0 tenu, 1 manqué, 2 illisible)
	python3 "$ICI/critere_image.py" "$1" "$2" "$3" > "$J/critere_$(echo "$3" | tr ' /' '__').txt" 2>&1
	local c=$?
	tail -2 "$J/critere_$(echo "$3" | tr ' /' '__').txt" | head -1
	return $c
}

KitCharge() { # <journal> <Kit> : Jenga dit le numéro du kit au chargement
	grep -a -q "\[kit $2 $VERSION\] charge depuis" "$1"
}

# ---------------------------------------------------------------------------------------------------------------
# Un projet qui dessine (3D ou 2D) : construit, lancé en Debug PAR `jenga run` (la commande du LISEZMOI) et en
# Release par son exécutable, chaque capture jugée ; puis la contre-épreuve : la ligne <marque> retirée du
# source, le critère DOIT manquer.
#   EssaiDessin <nom> <dossier> <Kit chargé> <critère> <marque> <arguments de capture : modèle avec @PNG@>
# ---------------------------------------------------------------------------------------------------------------
EssaiDessin() {
	local NOM="$1" P="$2" KIT="$3" CRIT="$4" MARQUE="$5" MODELE="$6" C X PNG ARGS code
	if ! Construire "$P" "$NOM"; then
		Noter ROUGE "$NOM : construction" "jenga build échoue ($(tail -3 "$J/${NOM}_build_Debug.log" "$J/${NOM}_build_Release.log" 2> /dev/null | grep -a -i error | head -1 | cut -c1-200))"
		return
	fi
	if KitCharge "$J/${NOM}_build_Debug.log" "$KIT"; then
		Noter VERT "$NOM : construction" "Debug et Release ; [kit $KIT $VERSION] charge depuis Kits/$KIT"
	else
		Noter ROUGE "$NOM : construction" "construit, mais Jenga ne dit pas [kit $KIT $VERSION] au chargement"
	fi
	for C in Debug Release; do
		PNG="$CAPTURES/${NOM}-$ARCH-$C.png"
		rm -f "$PNG"
		ARGS="${MODELE//@PNG@/$PNG}"
		if [ "$C" = "Debug" ]; then
			# shellcheck disable=SC2086
			(cd "$P" && bash "$ICI/lancer.sh" 300 "$J/${NOM}_run_$C.log" python3 -m Jenga run --no-daemon --args $ARGS)
		else
			X="$(Executable "$P" "$C" MonProjet)"
			if [ -z "$X" ]; then Noter ROUGE "$NOM : $C" "exécutable introuvable sous Build/Bin"; continue; fi
			# shellcheck disable=SC2086
			(cd "$P" && bash "$ICI/lancer.sh" 300 "$J/${NOM}_run_$C.log" "$X" $ARGS)
		fi
		code=$?
		if [ ! -s "$PNG" ]; then
			Noter ROUGE "$NOM : $C" "aucune capture (code $code ; $(grep -a -i -E "error|erreur|refus|echec" "$J/${NOM}_run_$C.log" | head -1 | cut -c1-200))"
			continue
		fi
		local VERDICT
		VERDICT="$(Juger "$CRIT" "$PNG" "$NOM $C")"
		if [ $? -eq 0 ]; then
			Noter VERT "$NOM : $C" "code $code ; $VERDICT ; $(grep -a -h -o "API graphique : [A-Za-z0-9 ]*\|backend graphique retenu = [A-Za-z0-9 ]*\|API selectionnee = [A-Za-z0-9 ]*" "$J/${NOM}_run_$C.log" | head -1)"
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
	PNG="$CAPTURES/${NOM}-$ARCH-contre-epreuve.png"
	rm -f "$PNG"
	ARGS="${MODELE//@PNG@/$PNG}"
	if ! Construire "$PC" "${NOM}-contre-epreuve" Release; then
		Noter ROUGE "$NOM : contre-épreuve" "le projet sans $MARQUE ne se construit pas"
		return
	fi
	X="$(Executable "$PC" Release MonProjet)"
	# shellcheck disable=SC2086
	(cd "$PC" && bash "$ICI/lancer.sh" 300 "$J/${NOM}-contre-epreuve_run.log" "$X" $ARGS)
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

# Le kit amputé de son module principal : le projet ne doit PLUS se lier (la preuve qu'il se liait au kit).
EssaiKitAmpute() { # <nom> <dossier du projet> <Kit> <archive retirée, ex. NKRenderer.a>
	local NOM="$1" P="$2" KIT="$3" A="$4" PA="$2-kit-ampute" n
	rm -rf "$PA"
	cp -R "$P" "$PA"
	rm -rf "$PA/Build"
	n=$(find "$PA/Kits/$KIT/lib" -name "$A" | wc -l | tr -d ' ')
	find "$PA/Kits/$KIT/lib" -name "$A" -delete
	if [ "$n" = "0" ]; then Noter ROUGE "$NOM : kit amputé" "$A absent du kit : rien n'a été retiré"; return; fi
	if Construire "$PA" "${NOM}-kit-ampute" Release; then
		Noter ROUGE "$NOM : kit amputé" "$A retiré ($n fichier(s)) et le projet se construit encore : il ne se liait pas au kit"
	else
		Noter VERT "$NOM : kit amputé" "$A retiré ($n fichier(s)) : la construction échoue, comme attendu ($(grep -a -i -E "error|undefined|introuvable" "$J/${NOM}-kit-ampute_build_Release.log" | head -1 | cut -c1-160))"
	fi
}

TaillePng() { # <image.png> : « LxH », lu dans l'en-tête IHDR ; « absente » ou « illisible » sinon
	[ -s "$1" ] || { echo "absente"; return; }
	python3 -c 'import struct,sys
d = open(sys.argv[1], "rb").read(24)
print("%dx%d" % struct.unpack(">II", d[16:24]) if d[:8] == b"\x89PNG\r\n\x1a\n" else "illisible")' "$1"
}

# LA PLACE RETENUE DE LA FENÊTRE (21/12/2026). Sur Mac, la fenêtre rapetissait à chaque lancement : 640x400, puis
# 368, puis 336 (arm64 ; -28 px sur Intel ; runs 50754714945 et 50757922584) : la place retenue rendait la taille
# du CADRE comme taille du CONTENU. Le même programme lancé 3 fois de suite, place ACTIVE dans un dossier du banc
# (NK_PLACE_DOSSIER : jamais celui de l'utilisateur), doit garder la même taille, lue dans sa capture (sa cible a la
# taille du contenu de la fenêtre). La contre-épreuve rejoue l'ancien défaut DANS LE FICHIER de la place (la hauteur
# retenue perd 32 px après le 1er lancement) : le critère DOIT manquer ; s'il tient, la place n'est pas rendue.
EssaiPlace() { # <nom> <dossier du projet> <exécutable> <arguments de capture : modèle avec @PNG@>
	local NOM="$1" P="$2" EXE="$3" MODELE="$4" X CAS PLACE TAILLES i PNG ARGS F LIGNE
	X="$(Executable "$P" Release "$EXE")"
	if [ -z "$X" ]; then Noter ROUGE "$NOM : place retenue" "exécutable Release introuvable"; return; fi
	for CAS in essai contre-epreuve; do
		PLACE="$J/place-$NOM-$CAS"
		rm -rf "$PLACE"
		mkdir -p "$PLACE"
		TAILLES=""
		LIGNE=""
		for i in 1 2 3; do
			PNG="$CAPTURES/${NOM}-place-$CAS-$i.png"
			rm -f "$PNG"
			ARGS="${MODELE//@PNG@/$PNG}"
			# shellcheck disable=SC2086
			(cd "$P" && NK_PLACE_DOSSIER="$PLACE" bash "$ICI/lancer.sh" 300 "$J/${NOM}_place_${CAS}_$i.log" "$X" $ARGS)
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
		local egales=1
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
# critère stereo ; contre-épreuve NK_XR_SIM_IPD=0 (les deux yeux confondus : le critère DOIT manquer).
EssaiVR() { # <nom> <dossier> <Kit chargé>
	local NOM="$1" P="$2" KIT="$3" C X IMG code VERDICT
	if ! Construire "$P" "$NOM"; then
		Noter ROUGE "$NOM : construction" "jenga build échoue ($(grep -a -i error "$J/${NOM}_build_Debug.log" "$J/${NOM}_build_Release.log" 2> /dev/null | head -1 | cut -c1-200))"
		return
	fi
	if KitCharge "$J/${NOM}_build_Debug.log" "$KIT"; then
		Noter VERT "$NOM : construction" "Debug et Release ; [kit $KIT $VERSION] charge depuis Kits/$KIT"
	else
		Noter ROUGE "$NOM : construction" "construit, mais Jenga ne dit pas [kit $KIT $VERSION] au chargement"
	fi
	for C in Debug Release; do
		IMG="$CAPTURES/${NOM}-$ARCH-$C.bmp"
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
		local tenu=$?
		# Le code de `jenga run` (Debug) n'est pas celui du programme (piège connu : Jenga peut rendre autre chose) :
		# en Debug, l'image juge ; en Release, l'exécutable est lancé seul et son code compte aussi.
		if [ $tenu -eq 0 ] && { [ "$C" = "Debug" ] || [ "$code" = "0" ]; }; then
			Noter VERT "$NOM : $C" "code $code ; $VERDICT ; $(grep -a -h -o "systeme XR : [A-Za-z0-9 ]*" "$J/${NOM}_run_$C.log" | head -1)"
		else
			Noter ROUGE "$NOM : $C" "code $code ; $VERDICT"
		fi
	done
	X="$(Executable "$P" Release MonProjet)"
	IMG="$CAPTURES/${NOM}-$ARCH-ipd0.bmp"
	rm -f "$IMG"
	(cd "$P" && NK_XR_SIM_IPD=0 bash "$ICI/lancer.sh" 120 "$J/${NOM}_run_ipd0.log" "$X" --images 30 --capture "$IMG")
	VERDICT="$(Juger stereo "$IMG" "$NOM IPD 0")"
	if [ $? -eq 1 ]; then
		Noter VERT "$NOM : contre-épreuve" "NK_XR_SIM_IPD=0 : le critère MANQUE comme attendu ; $VERDICT"
	else
		Noter ROUGE "$NOM : contre-épreuve" "NK_XR_SIM_IPD=0 : le critère ne manque pas ; $VERDICT"
	fi
	# Un casque demandé sur Mac (OpenXR) : refus NOMMÉ, code 2 du programme, jamais un plantage.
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
	# (run 50754714945) sans son dossier parent, `cp -R` échouait en silence pour le PREMIER exemple : le projet
	# n'avait que Kits/, et Jenga disait « No .jenga workspace file found ».
	mkdir -p "$(dirname "$3")"
	cp -R "$TEL/$1/Exemples/$2" "$3"
	if [ ! -f "$3/$2.jenga" ]; then Noter ROUGE "Exemple $2" "copie de l'exemple ratée : pas de $2.jenga"; fi
	mkdir -p "$3/Kits"
	cp -R "$TEL/$1" "$3/Kits/"
}

if [ "$GROUPE" = "r3d-nkxr" ]; then
	Deballer R3D && Deballer NKXR
	if [ $ROUGES -eq 0 ]; then
		NouveauProjet "$DOC/3D/MonProjet" R3D "$ZERO/3D/main.cpp" R3D
		EssaiDessin "3D-depuis-zero" "$DOC/3D/MonProjet" R3D rouge CUBE_ROUGE "--images 120 --capture @PNG@"
		EssaiKitAmpute "3D-depuis-zero" "$DOC/3D/MonProjet" R3D NKRenderer.a
		EssaiPlace "3D-depuis-zero" "$DOC/3D/MonProjet" MonProjet "--images 30 --capture @PNG@"

		NouveauProjet "$DOC/VR kit R3D/MonProjet" R3D "$ZERO/VR/main.cpp" R3D
		EssaiVR "VR-depuis-zero-kit-R3D" "$DOC/VR kit R3D/MonProjet" R3D

		NouveauProjet "$DOC/VR kit NKXR/MonProjet" NKXR "$ZERO/VR/main.cpp" NKXR
		EssaiVR "VR-depuis-zero-kit-NKXR" "$DOC/VR kit NKXR/MonProjet" NKXR
		EssaiKitAmpute "VR-depuis-zero-kit-NKXR" "$DOC/VR kit NKXR/MonProjet" NKXR NKXR.a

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
			PNG="$CAPTURES/MonProjetR3D-$ARCH-Release.png"
			VERDICT=""
			(cd "$P" && bash "$ICI/lancer.sh" 300 "$J/Exemple-MonProjetR3D_run.log" "$X" --images 60 --capture "$PNG")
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
			(cd "$P" && bash "$ICI/lancer.sh" 300 "$J/Exemple-MonProjetVR_run.log" "$X" --images 60)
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
elif [ "$GROUPE" = "canvasreseau" ]; then
	Deballer NKCanvasReseau
	if [ $ROUGES -eq 0 ]; then
		NouveauProjet "$DOC/2D/MonProjet" NKCanvasReseau "$ZERO/Canvas/main.cpp" NKCanvasReseau
		EssaiDessin "2D-depuis-zero" "$DOC/2D/MonProjet" NKCanvasReseau magenta RECTANGLE_MAGENTA \
			"--backend=metal --capture=@PNG@ --capture-frame=30"
		EssaiKitAmpute "2D-depuis-zero" "$DOC/2D/MonProjet" NKCanvasReseau NKGui.a
		EssaiPlace "2D-depuis-zero" "$DOC/2D/MonProjet" MonProjet "--backend=metal --capture=@PNG@ --capture-frame=10"

		P="$DOC/Exemples/MonProjetCanvas"
		CopierExemple NKCanvasReseau MonProjetCanvas "$P"
		if Construire "$P" "Exemple-MonProjetCanvas"; then
			X="$(Executable "$P" Release MonProjetCanvas)"
			PNG="$CAPTURES/MonProjetCanvas-$ARCH-Release.png"
			VERDICT=""
			(cd "$P" && bash "$ICI/lancer.sh" 300 "$J/Exemple-MonProjetCanvas_run.log" "$X" --backend=metal "--capture=$PNG" --capture-frame=30)
			code=$?
			if [ -s "$PNG" ] && VERDICT="$(Juger scene "$PNG" "MonProjetCanvas Release")"; then
				Noter VERT "Exemple MonProjetCanvas" "code $code ; $VERDICT"
			else
				Noter ROUGE "Exemple MonProjetCanvas" "code $code ; ${VERDICT:-aucune capture}"
			fi
		else
			Noter ROUGE "Exemple MonProjetCanvas" "ne se construit pas"
		fi
	fi
else
	echo "groupe inconnu : $GROUPE"
	exit 1
fi

echo
cat "$R"
[ -n "${GITHUB_STEP_SUMMARY:-}" ] && { echo "### Essais depuis zéro : $GROUPE, macOS $ARCH, kits $VERSION"; cat "$R"; } >> "$GITHUB_STEP_SUMMARY"
if [ $ROUGES -ne 0 ]; then
	echo "$ROUGES essai(s) ROUGE(S)"
	exit 1
fi
echo "Tous les essais sont VERTS"
exit 0
