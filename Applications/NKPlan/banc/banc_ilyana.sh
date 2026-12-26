#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# Banc de « DEMANDER À ILYANA » (26/12/2026) : par la sonde des dispositions (NK_PLAN_DISPO_SONDE), fenêtre cachée, hors
# écran, dorsal logiciel, la vraie souris n'entre pas (gestes de NK_EVENEMENTS, composants visés par leur nom).
# AUCUN APPEL À UN MODÈLE : la réponse d'Ilyana est écrite d'avance (NK_PLAN_IA_REPONSE) et passe par la MÊME lecture
# que la vraie (NkPlanAppIlyanaLire puis NkPlanAppLireVerbe) ; double garde, NK_IA_DOSSIER pointe un dossier du banc
# dont le fichier des fournisseurs déclare UN seul fournisseur, local, sur un port mort (127.0.0.1:9), SANS modèle
# choisi : NKConverse refuse alors la demande avant toute connexion (diag « modele absent »). (26/12) Un fichier vide
# ne suffisait pas : NKConverse remet alors ses fournisseurs par défaut, dont un qui n'exige pas de modèle.
#
# En disposition C, sur le plan fictif de l'exemple : une phrase que les règles ne comprennent pas (« fais un passage
# de ch vers esc »), Entrée (la carte dit « pas comprise »), « Demander à Ilyana », puis « Accepter ».
# Critères (écrits avant le code, ETAT du 26/12) :
#   C1 la consigne nomme chaque pièce du niveau et les 4 verbes (ILYANA consigne_pieces=5/5 verbes=4) ;
#   C2 la réponse donne une proposition comprise et admise (porte ch esc) ; rien ne change avant « Accepter » (même
#      nombre de portes, modifie=0) ; après, la porte chambre-escalier existe ;
#   C3 la réponse est entourée de prose et d'accents graves : la ligne est extraite ;
#   C4 (passe « sans_verbe ») une réponse sans verbe : refus « Ilyana n'a pas rendu de verbe lisible », rien ne change ;
#   C5 avec une réponse écrite d'avance, aucune demande n'est confiée à NKConverse (demandes=0) ;
#   C6 (passe « sans_modele ») sans réponse écrite, le fournisseur du banc sans modèle : NKConverse refuse avant toute
#      connexion (demandes=1, diag=modele absent), la carte dit « Ilyana n'a pas répondu : Choisissez un modèle… »,
#      rien ne bloque. (Critère réécrit le 26/12 : NKConverse ne rend jamais une liste vide de fournisseurs, le cas
#      « aucun fournisseur déclaré » n'arrive pas ; le refus réel est celui du modèle non choisi.)
# Contre-épreuves (NK_PLAN_DISPO_MUTATION) : ilyana_reponse_ignoree (C2), ilyana_lecture_stricte (C3),
# ilyana_applique_aussitot (C2, le plan change avant « Accepter »).
# Usage (depuis la racine Nkentseu) : bash Applications/NKPlan/banc/banc_ilyana.sh [dossier de sortie]
# =============================================================================
EXE=./Build/Bin/Release-Windows/NKPlan/NKPlan.exe
EXEMPLE=Applications/NKPlan/exemples/maison_exemple.nkplan
SORTIE=${1:-D:/Rihen_Rendus/NKPlan/banc_ilyana}
DORSAL=${NK_PLAN_DORSAL:-software}
[ -x "$EXE" ] || { echo "BANC ROUGE : $EXE absent (construire NKPlanApp)"; exit 1; }
[ -s "$EXEMPLE" ] || { echo "BANC ROUGE : $EXEMPLE absent"; exit 1; }

# Le texte se tape une lettre par image, 32 au plus par pas. La phrase ne porte AUCUN mot que les règles reconnaissent
# (un type de pièce, « porte », « fenetre », une mesure) : au banc 16, « j'aimerais aller de la chambre a l'escalier »
# était lue par les règles comme « ajoute une chambre » (le mot « chambre »), et Ilyana n'était jamais demandée.
G="20:m:@##dispo.ia;21:d:@##dispo.ia;23:u:@##dispo.ia;25:t:fais un passage de ch vers esc;95:k:enter"
G="$G;105:m:@dispo.ia.ilyana;106:d:@dispo.ia.ilyana;108:u:@dispo.ia.ilyana"
G="$G;135:m:@dispo.ia.accepter;136:d:@dispo.ia.accepter;138:u:@dispo.ia.accepter"
SUITE="5:c"
PHOTOS="15:C_depart;100:C_pas_comprise;125:C_ilyana;150:C_accepte"
FIN=160
REPONSE_PROSE='Bien sûr. Voici la ligne : `porte ch esc`.'
REPONSE_SANS_VERBE='Je ne sais pas faire cela.'

# lancer <dossier> <mutation> <réponse écrite d'avance (vide : aucune)>
lancer() {
	mkdir -p "$1/ia"
	rm -f "$1/journal.txt" "$1/console.txt" "$1"/*.bmp "$1"/*.nkplan "$1/reglages.cfg"
	# un seul fournisseur : « banc », genre inconnu (donc le serveur local du protocole par défaut), port mort, sans modèle
	printf 'actif = banc\n[fournisseur]\nid = banc\ngenre = banc\nnom = banc\nadresse = http://127.0.0.1:9\n' > "$1/ia/fournisseurs.txt"
	cp "$EXEMPLE" "$1/plan.nkplan"
	w=$(cygpath -m "$1")
	NK_FENETRE_CACHEE=1 NK_SONDE=1 NK_SONDE_HORS_ECRAN=1 NK_PLAN_DISPO_SONDE="$w" NK_PLAN_REGLAGES="$w/reglages.cfg" \
		NK_IA_DOSSIER="$w/ia" NK_PLAN_IA_REPONSE="$3" NK_PLAN_DISPO_MUTATION="$2" NK_PLAN_DISPO_SUITE="$SUITE" \
		NK_PLAN_DISPO_PHOTOS="$PHOTOS" NK_PLAN_DISPO_FIN="$FIN" NK_EVENEMENTS="$G" \
		timeout 600 "$EXE" "$w/plan.nkplan" "--backend=$DORSAL" > "$1/console.txt" 2>&1
	echo "code $?" >> "$1/console.txt"
}

# portes <journal> <photo> : le nombre de portes du niveau montré à cette photo
portes() { grep "^PHOTO $2 " "$1" | sed 's/.* portes=\([0-9]*\) .*/\1/' | head -1; }
# bloc <journal> <photo> <motif> : une ligne du bloc de cette photo (entre sa ligne PHOTO et la suivante)
bloc() { awk -v p="PHOTO $2 " 'index($0,p)==1{b=1;next} /^PHOTO /{b=0} b' "$1" | grep -E "$3" | head -1; }

# La passe normale (C1, C2, C3, C5). Écrit « OK » ou « ROUGE <raisons> ».
verifier() {
	local j=$1/journal.txt r=""
	[ -s "$j" ] || { echo "ROUGE pas_de_journal"; return; }
	grep -q "^PHOTO C_ilyana capture=1 .* dispo=c " "$j" || r="$r photos"
	[ -n "$(bloc "$j" C_pas_comprise '^  PROPOSITION ouverte=1 comprise=0 ')" ] || r="$r pas_comprise"
	[ -n "$(bloc "$j" C_ilyana '^  ILYANA phase=2 demandes=0 envois_ecrits=1 consigne_pieces=5/5 verbes=4 ')" ] || r="$r consigne"
	[ -n "$(bloc "$j" C_ilyana '^  PROPOSITION ouverte=1 comprise=1 admise=1 cassees=0 ligne=porte ch esc ')" ] || r="$r proposition"
	local p0 p1 p2
	p0=$(portes "$j" C_depart)
	p1=$(portes "$j" C_ilyana)
	p2=$(portes "$j" C_accepte)
	[ -n "$p0" ] && [ "$p1" = "$p0" ] && grep -q "^PHOTO C_ilyana .* modifie=0 " "$j" || r="$r change_avant_accepter"
	[ -n "$p0" ] && [ "$p2" = "$((p0 + 1))" ] && [ -n "$(bloc "$j" C_accepte '^  PORTE (ch esc|esc ch) ')" ] || r="$r porte_acceptee"
	grep -q "demandes=[1-9]" "$j" && r="$r demande_confiee"
	[ -z "$r" ] && echo "OK" || echo "ROUGE$r"
}

vert=1
lancer "$SORTIE/normale" "" "$REPONSE_PROSE"
v=$(verifier "$SORTIE/normale")
echo "normale : $v"
[ "$v" = "OK" ] || vert=0

# C4 : une réponse sans verbe
lancer "$SORTIE/sans_verbe" "" "$REPONSE_SANS_VERBE"
j="$SORTIE/sans_verbe/journal.txt"
r=""
[ -n "$(bloc "$j" C_ilyana "^  PROPOSITION ouverte=1 comprise=0 .*raison=Ilyana n'a pas rendu de verbe lisible")" ] || r="$r refus"
[ -n "$(portes "$j" C_depart)" ] && [ "$(portes "$j" C_accepte)" = "$(portes "$j" C_depart)" ] && grep -q "^PHOTO C_accepte .* modifie=0 " "$j" || r="$r plan_change"
grep -q "demandes=[1-9]" "$j" && r="$r demande_confiee"
[ -z "$r" ] && echo "sans_verbe : OK" || { echo "sans_verbe : ROUGE$r"; vert=0; }

# C6 : aucune réponse écrite ; le fournisseur du banc n'a pas de modèle : NKConverse refuse avant toute connexion
lancer "$SORTIE/sans_modele" "" ""
j="$SORTIE/sans_modele/journal.txt"
r=""
[ -n "$(bloc "$j" C_ilyana '^  ILYANA phase=3 demandes=1 envois_ecrits=0 .* diag=modele absent .*raison=Choisissez un modèle')" ] || r="$r echec_dit"
[ -n "$(bloc "$j" C_ilyana "^  PROPOSITION ouverte=1 comprise=0 .*raison=Ilyana n'a pas répondu : Choisissez un modèle")" ] || r="$r carte"
grep -q "^PHOTO C_accepte " "$j" || r="$r bloque"
[ -z "$r" ] && echo "sans_modele : OK" || { echo "sans_modele : ROUGE$r"; vert=0; }

# Les contre-épreuves : chacune doit rougir, pour sa raison.
for m in ilyana_reponse_ignoree:proposition ilyana_lecture_stricte:proposition ilyana_applique_aussitot:change_avant_accepter; do
	nom=${m%%:*}
	raison=${m##*:}
	lancer "$SORTIE/$nom" "$nom" "$REPONSE_PROSE"
	v=$(verifier "$SORTIE/$nom")
	if echo "$v" | grep -q " $raison"; then
		echo "$nom : rouge comme attendu ($v)"
	else
		echo "$nom : NE ROUGIT PAS ($v)"
		vert=0
	fi
done

[ $vert = 1 ] && { echo "BANC ILYANA VERT"; exit 0; }
echo "BANC ILYANA ROUGE"
exit 1
