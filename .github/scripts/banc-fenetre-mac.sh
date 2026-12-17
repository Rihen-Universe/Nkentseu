#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#
# banc-fenetre-mac.sh — LA FENETRE S'OUVRE-T-ELLE COMME SUR UN MAC ? (14/12/2026, nkcode-mac ; 17/12/2026, M1)
# =============================================================================
# Retour d'un utilisateur Mac (14/12) : barre de titre facon Windows, pas d'agrandissement ni de plein ecran.
# Rodolf : « en fonction du systeme elle s'ouvre comme sur ce dernier ». Aucun Mac chez Rihen : ce runner en est un.
#
# L'application (NKCode, Nogee, NKScena... tout ce qui passe par NKEditorKit) est lancee avec NK_SONDE_FENETRE_MAC=1 :
# la fenetre DIT alors ce qu'AppKit en pense (NkCocoaWindow.mm, NkCocoaSonderFenetre et la sonde des gestes) et ESSAIE
# zoom, plein ecran, placement, glisser, redimensionnement, a la creation (Borderless, l'etat d'avant) puis apres
# l'integration (l'etat d'apres).
#
# (17/12/2026, M1, fenetres-mac-1) Rodolf, apres l'essai d'un utilisateur : « les header ne sont pas encore correct et
# pas d'agrandissement ni de basculade a droite pour agrandire la fenetre comme les applications autre » ; « biensur ca
# doit etre sur nos system personaliser pas ceux natif ». Les boutons sont desormais les NOTRES (ceux du systeme
# caches) ; la sonde des gestes (T0, T1, T2 dans NkCocoaWindow.mm) lit sur AppKit : boutons caches, notre agrandir
# (idempotent), restaurer, dezoom sous le pointeur, placer a gauche/droite, menu de notre bouton, menu Fenetre, reduire,
# curseur natif, plein ecran, un VRAI redimensionnement en direct (images rendues pendant le suivi), les glisser natifs
# (sur l'appui, et d'une fenetre agrandie au premier glissement), la bande de titre laissee a l'application, Cmd+Q.
#
#   course 1 « integree »     : M1. Tout ce qui precede, VERT.
#   course 2 « sans-bordure » : CONTRE-EPREUVE du 14/12, NK_MAC_BARRE=sans-bordure (le kit n'integre pas) et
#                               NK_MAC_CMD=brut : aucune fenetre titree, Cmd non traduit.
#   course 3 « mutations »    : CONTRE-EPREUVES de M1, dans le MEME binaire, chacune sur SON temoin :
#                               NK_MAC_BARRE=boutons-systeme (l'etat du 14/12 : boutons du systeme visibles, a gauche),
#                               NK_MAC_GLISSER=sans-dezoom, NK_MAC_REDIM=fige, NK_MAC_PLACER=ecran, NK_MAC_CURSEUR=refus.
#                               Chaque temoin doit y montrer l'ancien defaut ; s'il ne le montre pas, le banc ne sait
#                               pas distinguer le correctif de son absence : il est ROUGE.
# Les gestes REELS (CGEventPost) exigent que le runner laisse poster des evenements souris : si la sonde n'en a recu
# aucun, leurs temoins sont INCONNU (jamais VERT) et le banc sort 2 (echec d'instrument) s'il n'est pas rouge ailleurs.
# Les lignes « creation (sans cadre) » sont le DIAGNOSTIC (l'etat d'avant) : imprimees, jamais bloquantes.
#
# (14/12/2026, fenetres-natives-2) Cmd FAIT CE QUE Ctrl FAIT AILLEURS (arbitrage de Rodolf). NK_SONDE_CMD_MAC=1 : la
# pompe Cocoa se poste Cmd+C, Ctrl+C et C (NkCocoaEventSystem.mm, CocoaSondeCmdPoster) et dit les modificateurs qu'elle
# en tire ; elle dit aussi si Cmd+Q, Cmd+H, Cmd+M sont au menu du systeme.
#   course 1 : Cmd+C -> ctrl=1 super=1 ; Ctrl+C -> ctrl=1 super=0 ; C -> ctrl=0 ; Cmd+Q/H/M -> SYSTEME, Cmd+C -> application.
#   course 2 : CONTRE-EPREUVE, NK_MAC_CMD=brut : Cmd+C -> ctrl=0 super=1 (l'ancien comportement).
#
# USAGE   banc-fenetre-mac.sh <binaire> <dossier-sortie> [arguments de l'application...]
# SORTIE  0 vert ; 1 rouge (le detail est dans <dossier-sortie>/verdict.txt) ; 2 echec d'instrument.
# =============================================================================
set -u
BIN="${1:?binaire}"
OUT="${2:?dossier de sortie}"
shift 2
ARGS=("$@")
mkdir -p "$OUT"
[ -x "$BIN" ] || { echo "[banc-fenetre-mac] ECHEC D'INSTRUMENT : $BIN n'est pas executable"; exit 2; }
BIN="$(cd "$(dirname "$BIN")" && pwd)/$(basename "$BIN")" # absolu : la course change de dossier
OUT="$(cd "$OUT" && pwd)"
RACINE="${GITHUB_WORKSPACE:-$(pwd)}" # les applications demarrent depuis la racine du depot

# course <nom> <ligne attendue avant la capture> <1 : attendre la fin d'elle-meme apres Cmd+Q> [VAR=valeur...]
course() {
	local nom="$1" fin="$2" cmdq="$3" H pid i vu code
	shift 3
	H="$(mktemp -d)"
	# ${ARGS[@]+...} : un tableau vide sous `set -u` fait echouer le bash 3.2 de macOS.
	(cd "$RACINE" && exec env HOME="$H" NK_SONDE_FENETRE_MAC=1 NK_SONDE_CMD_MAC=1 "$@" \
		"$BIN" ${ARGS[@]+"${ARGS[@]}"}) \
		>"$OUT/$nom.txt" 2>&1 &
	pid=$!
	vu=0
	for i in $(seq 1 150); do
		sleep 1
		kill -0 "$pid" 2>/dev/null || break
		if grep -q "$fin" "$OUT/$nom.txt" 2>/dev/null; then
			vu=1
			sleep 2
			break
		fi
	done
	screencapture -x "$OUT/$nom.png" 2>/dev/null || echo "[banc-fenetre-mac] capture refusee ($nom)"
	if [ "$cmdq" = 1 ] && [ "$vu" = 1 ]; then
		# Cmd+Q vient 6 s apres la fin des gestes : la demande va aux fenetres, l'application decide (NKCode sans
		# document ferme d'elle-meme).
		for i in $(seq 1 30); do
			sleep 1
			kill -0 "$pid" 2>/dev/null || break
		done
	fi
	if kill -0 "$pid" 2>/dev/null; then
		echo "vivant au bout de la course" >"$OUT/$nom.vie"
		kill "$pid" 2>/dev/null
		sleep 3
		kill -9 "$pid" 2>/dev/null
	else
		wait "$pid"
		code=$?
		if [ "$vu" = 1 ]; then
			echo "finie d'elle-meme apres la sonde (code $code)" >"$OUT/$nom.vie"
		else
			echo "MORT avant la fin (code $code)" >"$OUT/$nom.vie"
		fi
	fi
	rm -rf "$H"
}

course integree "gestes : fin" 1
course sans-bordure "creation (sans cadre) : plein ecran" 0 NK_MAC_BARRE=sans-bordure NK_MAC_CMD=brut
course mutations "gestes : fin" 1 NK_MAC_BARRE=boutons-systeme NK_MAC_GLISSER=sans-dezoom NK_MAC_REDIM=fige \
	NK_MAC_PLACER=ecran NK_MAC_CURSEUR=refus

V="$OUT/verdict.txt"
: >"$V"
rouge=0
inconnu=0
exige() { # exige <fichier> <motif> <libelle>
	if grep -q -- "$2" "$OUT/$1.txt"; then
		echo "VERT  $3" >>"$V"
	else
		echo "ROUGE $3 (motif absent : $2)" >>"$V"
		rouge=1
	fi
}
refuse() { # refuse <fichier> <motif> <libelle>
	if grep -q -- "$2" "$OUT/$1.txt"; then
		echo "ROUGE $3 (motif present : $2)" >>"$V"
		rouge=1
	else
		echo "VERT  $3" >>"$V"
	fi
}
# Les gestes REELS : sans aucun evenement souris recu par la sonde, le temoin n'a rien vu -> INCONNU, jamais VERT.
exige_geste() { # exige_geste <fichier> <motif> <libelle>
	local n
	n="$(grep -o 'evenements souris recus=[0-9]*' "$OUT/$1.txt" 2>/dev/null | tail -1 | sed 's/.*=//')"
	if [ -z "$n" ] || [ "$n" = 0 ]; then
		echo "INCONNU $3 (aucun evenement souris recu : le runner ne laisse pas poster)" >>"$V"
		inconnu=1
		return
	fi
	exige "$@"
}

# ── course 1 : M1 ────────────────────────────────────────────────────────────
exige integree "barre integree : titree=1 pleine-taille=1 redimensionnable=1" "fenetre titree, contenu pleine taille, redimensionnable"
exige integree "barre-transparente=1 zoomable=1 plein-ecran-primaire=1" "barre transparente, zoomable, plein ecran primaire"
exige integree "barre integree : zoom -> AGRANDIE" "le zoom agrandit la fenetre"
exige integree "barre integree : plein ecran -> ENTRE" "le plein ecran natif fonctionne"
# (17/12/2026, M1) Les boutons du systeme sont CACHES (ce sont les notres). Avant : « bouton fermer x=.. » (a gauche),
# desormais exige dans la course 3 (l'etat du 14/12).
exige integree "barre integree : bouton fermer cache" "bouton fermer du systeme cache"
exige integree "barre integree : bouton reduire cache" "bouton reduire du systeme cache"
exige integree "barre integree : bouton zoom cache" "bouton zoom du systeme cache"
exige integree "gestes : boutons du systeme caches=3/3" "les boutons du systeme restent caches quand l'application tourne"
exige integree "notre agrandir -> AGRANDIE ; deux fois -> TOUJOURS AGRANDIE" "notre agrandir (Maximize) zoome, et deux fois ne bascule pas"
exige integree "notre restaurer -> CADRE D'AVANT" "notre restaurer rend le cadre d'avant"
exige integree "dezoom sous le pointeur -> TAILLE D'AVANT, SOUS LE POINTEUR" "une fenetre agrandie reprend sa taille sous le pointeur"
exige integree "placer a gauche -> MOITIE GAUCHE" "placer a gauche = moitie gauche de l'ecran utile"
exige integree "placer a droite -> MOITIE DROITE" "placer a droite = moitie droite de l'ecran utile"
exige integree "restaurer apres placement -> CADRE D'AVANT" "restaurer apres un placement rend le cadre d'avant"
exige integree "menu agrandir : .*-> MOITIE DROITE" "le menu de notre bouton agrandir place a droite"
exige integree "menu Agrandir (performZoom:) -> AGRANDIE" "le menu Fenetre agrandit (boutons du systeme caches)"
exige integree "menu Reduire (performMiniaturize:) -> REDUITE" "Cmd+M reduit (boutons du systeme caches)"
exige integree "notre reduire -> REDUITE ; puis restauree -> OUI" "notre reduire (Minimize), puis Restore"
exige integree "curseur ResizeWE -> NATIF ; TextInput -> NATIF ; Arrow -> NATIF" "SetCursor pose les curseurs natifs"
exige integree "notre plein ecran -> ENTRE ; boutons du systeme en plein ecran caches=3/3 ; sortie -> OUI ; apres caches=3/3" "plein ecran par notre bouton, nos boutons restent les seuls"
exige_geste integree "redimensionnement en direct (tentative [12]) : suivis=[1-9][0-9]* images=[1-9]" "images rendues pendant le redimensionnement en direct"
exige_geste integree "bande de titre sans BeginDragMove : .*-> IMMOBILE" "la bande de titre reste a l'application (AppKit ne deplace pas seul)"
exige_geste integree "double-clic dans la bande de titre : .*-> RIEN" "le double-clic de la bande reste a l'application (pas de double zoom)"
exige_geste integree "glisser natif (appui) : .*-> SUIT LE POINTEUR" "le glisser natif lance sur l'appui deplace la fenetre"
exige_geste integree "glisser natif (agrandie, premier glissement) : .*-> DEZOOMEE, SOUS LE POINTEUR" "tirer une fenetre agrandie la dezoome sous le pointeur"
exige integree "Cmd+Q : terminate: est revenu (annule)" "Cmd+Q demande la fermeture aux fenetres puis annule (l'application decide)"
# (14/12/2026) Cmd = Ctrl. Motifs sans « [ » : grep les lirait comme une classe de caracteres.
exige integree "Cmd+C appui : ctrl=1 super=1" "Cmd+C arrive comme Ctrl+C (super garde)"
exige integree "Ctrl+C appui : ctrl=1 super=0" "Ctrl+C reste Ctrl+C"
exige integree "] C appui : ctrl=0 super=0" "C seul n'a aucun modificateur"
exige integree "menu Cmd+Q : SYSTEME" "Cmd+Q appartient au menu du systeme (non traduit)"
exige integree "menu Cmd+H : SYSTEME" "Cmd+H appartient au menu du systeme (non traduit)"
exige integree "menu Cmd+M : SYSTEME" "Cmd+M appartient au menu du systeme (non traduit)"
exige integree "menu Cmd+C : application" "Cmd+C appartient a l'application"

# ── course 2 : la contre-epreuve du 14/12 ─────────────────────────────────────
refuse sans-bordure "barre integree : titree=1" "contre-epreuve : sans integration, aucune fenetre titree"
exige sans-bordure "creation (sans cadre) : titree=0" "contre-epreuve : la fenetre de creation est bien sans barre"
exige sans-bordure "Cmd+C appui : ctrl=0 super=1" "contre-epreuve NK_MAC_CMD=brut : Cmd n'est pas traduit"

# ── course 3 : les contre-epreuves de M1 (chaque temoin doit montrer l'ancien defaut) ─────────────
exige mutations "barre integree : bouton fermer x=[0-9]\{1,2\}\." "contre-epreuve boutons-systeme : bouton fermer du systeme visible, a gauche (x < 100 pt)"
exige mutations "gestes : boutons du systeme caches=0/3" "contre-epreuve boutons-systeme : le temoin des boutons caches rougit"
exige mutations "dezoom sous le pointeur -> AUTRE TAILLE" "contre-epreuve sans-dezoom : le temoin du dezoom rougit"
exige mutations "placer a gauche -> AUTRE CADRE" "contre-epreuve ecran : le temoin de la moitie gauche rougit"
exige mutations "curseur ResizeWE -> AUTRE" "contre-epreuve refus : le temoin du curseur natif rougit"
exige_geste mutations "redimensionnement en direct (tentative [12]) : suivis=[1-9][0-9]* images=0 " "contre-epreuve fige : redimensionnement suivi mais aucune image"
exige_geste mutations "glisser natif (agrandie, premier glissement) : .*-> TOUJOURS GRANDE" "contre-epreuve sans-dezoom : la fenetre agrandie tiree reste grande"

echo "--- gestes (course integree, informatif) ---" >>"$V"
grep -h "gestes :\|Cmd+Q :" "$OUT/integree.txt" >>"$V" 2>/dev/null || true
echo "--- diagnostic (l'etat d'avant le correctif, informatif) ---" >>"$V"
grep -h "creation (sans cadre)" "$OUT/integree.txt" >>"$V" 2>/dev/null || true
echo "--- vie ---" >>"$V"
for c in integree sans-bordure mutations; do
	echo "$c : $(cat "$OUT/$c.vie" 2>/dev/null)" >>"$V"
done
cat "$V"
if [ "$rouge" = 1 ]; then
	exit 1
fi
if [ "$inconnu" = 1 ]; then
	exit 2
fi
exit 0
