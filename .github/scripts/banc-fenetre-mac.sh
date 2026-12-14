#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#
# banc-fenetre-mac.sh — LA FENETRE S'OUVRE-T-ELLE COMME SUR UN MAC ? (14/12/2026, nkcode-mac)
# =============================================================================
# Retour d'un utilisateur Mac (14/12) : barre de titre facon Windows, pas d'agrandissement ni de plein ecran.
# Rodolf : « en fonction du systeme elle s'ouvre comme sur ce dernier ». Aucun Mac chez Rihen : ce runner en est un.
#
# L'application (NKCode, Nogee, NKScena... tout ce qui passe par NKEditorKit) est lancee DEUX fois avec
# NK_SONDE_FENETRE_MAC=1 : la fenetre DIT alors ce qu'AppKit en pense (NkCocoaWindow.mm, NkCocoaSonderFenetre) et
# ESSAIE le zoom et le plein ecran, a la creation (Borderless, l'etat d'avant) puis apres l'integration (l'etat
# d'apres).
#   course 1 « integree »     : le correctif. Attendu : titree, pleine taille, redimensionnable, zoomable, plein
#                               ecran primaire ; zoom AGRANDIE ; plein ecran ENTRE ; bouton fermer a GAUCHE.
#   course 2 « sans-bordure » : CONTRE-EPREUVE, NK_MAC_BARRE=sans-bordure (le kit n'integre pas) : AUCUNE ligne
#                               « barre integree : titree=1 » ne doit paraitre. Si elle parait, le banc ne sait pas
#                               distinguer le correctif de son absence : il est ROUGE.
# Les lignes « creation (sans cadre) » sont le DIAGNOSTIC (l'etat d'avant) : imprimees, jamais bloquantes.
#
# (14/12/2026, fenetres-natives-2) Cmd FAIT CE QUE Ctrl FAIT AILLEURS (arbitrage de Rodolf). Les deux courses ont
# aussi NK_SONDE_CMD_MAC=1 : la pompe Cocoa se poste Cmd+C, Ctrl+C et C (NkCocoaEventSystem.mm, CocoaSondeCmdPoster)
# et dit les modificateurs qu'elle en tire ; elle dit aussi si Cmd+Q, Cmd+H, Cmd+M sont au menu du systeme.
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

course() { # course <nom> <valeur de NK_MAC_BARRE> <ligne attendue avant de couper> [valeur de NK_MAC_CMD]
	local nom="$1" barre="$2" fin="$3" cmd="${4:-}" H pid i
	H="$(mktemp -d)"
	# ${ARGS[@]+...} : un tableau vide sous `set -u` fait echouer le bash 3.2 de macOS.
	(cd "$RACINE" && exec env HOME="$H" NK_SONDE_FENETRE_MAC=1 NK_MAC_BARRE="$barre" NK_SONDE_CMD_MAC=1 NK_MAC_CMD="$cmd" \
		"$BIN" ${ARGS[@]+"${ARGS[@]}"}) \
		>"$OUT/$nom.txt" 2>&1 &
	pid=$!
	for i in $(seq 1 90); do
		sleep 1
		kill -0 "$pid" 2>/dev/null || break
		grep -q "$fin" "$OUT/$nom.txt" 2>/dev/null && { sleep 4; break; }
	done
	screencapture -x "$OUT/$nom.png" 2>/dev/null || echo "[banc-fenetre-mac] capture refusee ($nom)"
	if kill -0 "$pid" 2>/dev/null; then
		echo "vivant au bout de la course" >"$OUT/$nom.vie"
		kill "$pid" 2>/dev/null
		sleep 3
		kill -9 "$pid" 2>/dev/null
	else
		wait "$pid"
		echo "MORT avant la fin (code $?)" >"$OUT/$nom.vie"
	fi
	rm -rf "$H"
}

course integree "" "barre integree : plein ecran"
course sans-bordure "sans-bordure" "creation (sans cadre) : plein ecran" "brut"

V="$OUT/verdict.txt"
: >"$V"
rouge=0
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
exige integree "barre integree : titree=1 pleine-taille=1 redimensionnable=1" "fenetre titree, contenu pleine taille, redimensionnable"
exige integree "barre-transparente=1 zoomable=1 plein-ecran-primaire=1" "barre transparente, zoomable, plein ecran primaire"
exige integree "barre integree : zoom -> AGRANDIE" "le zoom agrandit la fenetre"
exige integree "barre integree : plein ecran -> ENTRE" "le plein ecran natif fonctionne"
exige integree "barre integree : bouton fermer x=[0-9]\{1,2\}\." "le bouton fermer est a gauche (x < 100 pt)"
refuse sans-bordure "barre integree : titree=1" "contre-epreuve : sans integration, aucune fenetre titree"
exige sans-bordure "creation (sans cadre) : titree=0" "contre-epreuve : la fenetre de creation est bien sans barre"
# (14/12/2026) Cmd = Ctrl. Motifs sans « [ » : grep les lirait comme une classe de caracteres.
exige integree "Cmd+C appui : ctrl=1 super=1" "Cmd+C arrive comme Ctrl+C (super garde)"
exige integree "Ctrl+C appui : ctrl=1 super=0" "Ctrl+C reste Ctrl+C"
exige integree "] C appui : ctrl=0 super=0" "C seul n'a aucun modificateur"
exige integree "menu Cmd+Q : SYSTEME" "Cmd+Q appartient au menu du systeme (non traduit)"
exige integree "menu Cmd+H : SYSTEME" "Cmd+H appartient au menu du systeme (non traduit)"
exige integree "menu Cmd+M : SYSTEME" "Cmd+M appartient au menu du systeme (non traduit)"
exige integree "menu Cmd+C : application" "Cmd+C appartient a l'application"
exige sans-bordure "Cmd+C appui : ctrl=0 super=1" "contre-epreuve NK_MAC_CMD=brut : Cmd n'est pas traduit"
echo "--- diagnostic (l'etat d'avant le correctif, informatif) ---" >>"$V"
grep -h "creation (sans cadre)" "$OUT/integree.txt" >>"$V" 2>/dev/null || true
echo "--- vie ---" >>"$V"
echo "integree : $(cat "$OUT/integree.vie" 2>/dev/null)" >>"$V"
echo "sans-bordure : $(cat "$OUT/sans-bordure.vie" 2>/dev/null)" >>"$V"
cat "$V"
exit "$rouge"
