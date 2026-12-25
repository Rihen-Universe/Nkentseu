#!/bin/sh
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# Banc des DISPOSITIONS de NKPlan (25/12/2026) : par la sonde des dispositions (NK_PLAN_DISPO_SONDE), fenêtre cachée,
# hors écran (NK_FENETRE_CACHEE=1, NK_SONDE=1, NK_SONDE_HORS_ECRAN=1), dorsal logiciel (la carte graphique n'est pas
# prise), la vraie souris n'entre pas : les gestes viennent de NK_EVENEMENTS et visent les composants par leur nom
# (« @dispo.outil.piece », « @##dispo.cote.largeur ») ou les pièces du plan (« @sejour.centre/x-4.5/y+0.5 »).
# Les réglages du banc vont dans son dossier (NK_PLAN_REGLAGES), jamais dans ceux de l'utilisateur.
#
# La passe normale, depuis « Origine » (l'écran d'avant) :
#   1. la couche de données à côté du cœur (pièces, surfaces nettes, règles en mots, « regles_coeur » de l'état) ;
#   2. la porte du menu choisit A, le choix est relu dans le fichier des réglages, le panneau Réglages se ferme ;
#   3. le parcours du débutant en A, compté : tracer une pièce (outil Pièce, type Bureau, un glisser : 3 gestes),
#      poser une porte (outil Porte, un clic sur le mur : 2), changer une cote (Sélection, la pièce dans la liste,
#      le champ Largeur, la valeur, Entrée : 3 clics et une valeur) ;
#   4. A avec les règles (porte du menu) : la même pièce choisie, la colonne des règles.
# Les contre-épreuves (NK_PLAN_DISPO_MUTATION) doivent rougir, chacune pour sa raison.
# Usage (depuis la racine Nkentseu) : sh Applications/NKPlan/banc/banc_dispositions.sh [dossier de sortie]
# =============================================================================
EXE=./Build/Bin/Release-Windows/NKPlan/NKPlan.exe
EXEMPLE=Applications/NKPlan/exemples/maison_exemple.nkplan
SORTIE=${1:-D:/Rihen_Rendus/NKPlan/banc_dispositions}
DORSAL=${NK_PLAN_DORSAL:-software}
[ -x "$EXE" ] || { echo "BANC ROUGE : $EXE absent (construire NKPlanApp)"; exit 1; }
[ -s "$EXEMPLE" ] || { echo "BANC ROUGE : $EXEMPLE absent"; exit 1; }

# Les gestes : chaque appui suit un déplacement une ou deux images plus tôt (NKGui donne le clic au panneau survolé à
# l'image précédente).
G="14:m:@dispo.outil.piece;15:d:@dispo.outil.piece;17:u:@dispo.outil.piece"
G="$G;19:m:@dispo.type.bureau;20:d:@dispo.type.bureau;22:u:@dispo.type.bureau"
G="$G;24:m:@sejour.centre/x-4.5/y+0.5;25:d:@sejour.centre/x-4.5/y+0.5;27:m:@sejour.centre/x-6/y-1.5;29:m:@sejour.centre/x-8/y-3.5"
G="$G;33:u:@sejour.centre/x-8/y-3.5"
G="$G;40:m:@dispo.outil.porte;41:d:@dispo.outil.porte;43:u:@dispo.outil.porte;45:m:@p1.nord;50:d:@p1.nord;52:u:@p1.nord"
G="$G;58:m:@dispo.outil.selection;59:d:@dispo.outil.selection;61:u:@dispo.outil.selection"
G="$G;63:m:@dispo.piece.1;64:d:@dispo.piece.1;66:u:@dispo.piece.1"
G="$G;68:m:@##dispo.cote.largeur;69:d:@##dispo.cote.largeur;71:u:@##dispo.cote.largeur;73:k:end;75:k:back;77:k:back;79:k:back;81:k:back"
G="$G;83:t:4,5;88:k:enter"
# B (pas à pas) : Pièce au dock, Bureau au catalogue, un clic au nord du rangement (posée à sa taille de départ) ; un clic
# sur le mur sud de la pièce posée, « Porte » ; la chambre choisie dans la liste, sa largeur tapée (4), Entrée.
G="$G;112:m:@dispo.dock.piece;113:d:@dispo.dock.piece;115:u:@dispo.dock.piece;117:m:@dispo.catalogue.bureau;118:d:@dispo.catalogue.bureau"
G="$G;120:u:@dispo.catalogue.bureau;122:m:@rang.centre/y+3;126:d:@rang.centre/y+3;128:u:@rang.centre/y+3"
G="$G;132:m:@p2.sud;134:d:@p2.sud;136:u:@p2.sud;140:m:@dispo.mur.porte;141:d:@dispo.mur.porte;143:u:@dispo.mur.porte"
G="$G;147:m:@dispo.piece.1;148:d:@dispo.piece.1;150:u:@dispo.piece.1;152:m:@##dispo.cote.largeur;153:d:@##dispo.cote.largeur"
G="$G;155:u:@##dispo.cote.largeur;157:k:end;159:k:back;161:k:back;163:k:back;165:k:back;167:t:4;172:k:enter"
# C, et LA PARTIE IA : la phrase témoin, la proposition (rien ne change), Accepter ; puis une phrase que le plan refuse.
# (un pas « t: » arrive en une image, mais NKGui ne garde que 32 caractères par image : la phrase se tape en deux pas,
# coupés au milieu d'un mot pour ne pas dépendre d'une espace en tête de pas)
G="$G;184:m:@##dispo.ia;185:d:@##dispo.ia;187:u:@##dispo.ia;189:t:pose une porte entre la cha;191:t:mbre et l'escalier;240:k:enter"
G="$G;248:m:@dispo.ia.accepter;249:d:@dispo.ia.accepter;251:u:@dispo.ia.accepter"
G="$G;258:m:@##dispo.ia;259:d:@##dispo.ia;261:u:@##dispo.ia;263:t:ajoute une chambre de 4 x 4 a;265:t:u nord du rangement;316:k:enter"
SUITE="5:a;96:ar;106:b;178:c;322:origine"
PHOTOS="12:A_base;31:A_e1;38:A_e1b;48:A_e2;56:A_e2b;86:A_e3;93:A_e3b;100:AR_e3;110:B_base;124:B_e1;131:B_e1b;139:B_e2;146:B_e2b"
PHOTOS="$PHOTOS;170:B_e3;176:B_e3b;182:C_base;245:C_ia;255:C_ia_b;321:C_ia2;327:O_retour"
FIN=330

lancer() {
	mkdir -p "$1"
	rm -f "$1/journal.txt" "$1/console.txt" "$1"/*.bmp "$1"/*.nkplan "$1/reglages.cfg"
	cp "$EXEMPLE" "$1/plan.nkplan"
	w=$(cygpath -m "$1")
	NK_FENETRE_CACHEE=1 NK_SONDE=1 NK_SONDE_HORS_ECRAN=1 NK_PLAN_DISPO_SONDE="$w" NK_PLAN_REGLAGES="$w/reglages.cfg" \
		NK_PLAN_DISPO_MUTATION="$2" NK_PLAN_DISPO_SUITE="$SUITE" NK_PLAN_DISPO_PHOTOS="$PHOTOS" NK_PLAN_DISPO_FIN="$FIN" \
		NK_EVENEMENTS="$G" timeout 900 "$EXE" "$w/plan.nkplan" "--backend=$DORSAL" > "$1/console.txt" 2>&1
	echo "code $?" >> "$1/console.txt"
}

# Ce que la passe normale exige. Écrit « OK » ou « ROUGE <raisons> ».
verifier() {
	j=$1/journal.txt r=""
	[ -s "$j" ] || { echo "ROUGE pas_de_journal"; return; }
	grep -q "^DEPART dispo=origine" "$j" || r="$r depart"
	grep -q "^POLICES socle=10" "$j" || r="$r polices"
	grep -q "^VUE pieces=5 .*regles=2/2 regles_coeur=1 niveaux=3 batiments=2" "$j" || r="$r vue"
	grep -q "^PIECE 0 Séjour sejour " "$j" && grep -q "^PIECE 1 Chambre chambre " "$j" || r="$r pieces_vue"
	grep -q "^CHOIX a montree=a relue=a reglages=ferme" "$j" || r="$r choix_a"
	grep -q "^PHOTO A_e1 capture=1 .* dispo=a outil=4 pieces=5 " "$j" || r="$r trace_en_cours"
	grep -q "^PHOTO A_e1b capture=1 .* pieces=6 .* choisie=5 " "$j" || r="$r piece_ajoutee"
	grep -q "^  PIECE 5 Bureau bureau " "$j" || r="$r piece_typee"
	p1=$(grep "^PHOTO A_e2 " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	p2=$(grep "^PHOTO A_e2b " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	[ -n "$p1" ] && [ -n "$p2" ] && [ "$p2" -eq $((p1 + 1)) ] || r="$r porte_posee"
	grep -q "^PHOTO A_e3b .* choisie=1 " "$j" || r="$r piece_choisie"
	sed -n '/^PHOTO A_e3b /,/^PHOTO AR_e3 /p' "$j" | grep -q "^  PIECE 1 Chambre chambre .* 4,50x4,00" || r="$r cote_appliquee"
	grep -q "^CHOIX ar montree=ar relue=ar reglages=ferme" "$j" || r="$r choix_ar"
	b=$(grep "^PHOTO A_base " "$j" | sed 's/.* plan=\([0-9a-f]*\) .*/\1/')
	e1=$(grep "^PHOTO A_e1 " "$j" | sed 's/.* plan=\([0-9a-f]*\) .*/\1/')
	[ -n "$b" ] && [ "$b" != "$e1" ] || r="$r plan_fige"
	for f in A_base A_e1 A_e1b A_e2 A_e2b A_e3 A_e3b AR_e3 B_base B_e1 B_e1b B_e2 B_e2b B_e3 B_e3b C_base C_ia C_ia_b C_ia2 O_retour; do
		[ -s "$1/$f.bmp" ] || r="$r $f.bmp"
	done
	grep -q "^CHOIX b montree=b relue=b reglages=ferme" "$j" || r="$r choix_b"
	grep -q "^PHOTO B_e1b capture=1 .* pieces=7 " "$j" && sed -n '/^PHOTO B_e1b /,/^PHOTO B_e2 /p' "$j" | grep -q "^  PIECE 6 Bureau bureau .* 4,00x4,00" || r="$r b_piece_posee"
	q1=$(grep "^PHOTO B_e2 " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	q2=$(grep "^PHOTO B_e2b " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	[ -n "$q1" ] && [ -n "$q2" ] && [ "$q2" -eq $((q1 + 1)) ] || r="$r b_porte"
	sed -n '/^PHOTO B_e3b /,/^PHOTO C_base /p' "$j" | grep -q "^  PIECE 1 Chambre chambre .* 4,00x4,00" || r="$r b_cote"
	# le mur cliqué avec une pièce choisie (B, image 134) : la carte de la pièce relit son rang, aucune lecture hors bornes
	grep -q "^PHOTO B_e3b capture=1 .* horsbornes=0 " "$j" || r="$r b_bornes"
	grep -q "^CHOIX c montree=c relue=c reglages=ferme" "$j" || r="$r choix_c"
	c0=$(grep "^PHOTO C_base " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	c1=$(grep "^PHOTO C_ia " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	c2=$(grep "^PHOTO C_ia_b " "$j" | sed 's/.* portes=\([0-9]*\) .*/\1/')
	sed -n '/^PHOTO C_ia /,/^PHOTO C_ia_b /p' "$j" | grep -q "^  PROPOSITION ouverte=1 comprise=1 admise=1 cassees=0 ligne=porte ch esc" || r="$r ia_comprise"
	[ -n "$c0" ] && [ "$c1" = "$c0" ] || r="$r ia_attend"
	[ -n "$c2" ] && [ "$c2" -eq $((c0 + 1)) ] && sed -n '/^PHOTO C_ia_b /,/^PHOTO C_ia2 /p' "$j" | grep -Eq "^  PORTE (ch esc|esc ch) 120000 160000" || r="$r ia_porte"
	sed -n '/^PHOTO C_ia2 /,$p' "$j" | grep -q "^  PROPOSITION ouverte=1 comprise=1 admise=0 " || r="$r ia_refus"
	grep -q "^CHOIX origine montree=origine relue=origine reglages=ouvert" "$j" || r="$r retour_origine"
	grep -q "^FIN" "$j" || r="$r fin"
	! grep -q "est saute" "$1/console.txt" || r="$r geste_saute"
	# l'application finit d'elle-même (code 0) : un plantage n'est jamais la raison attendue d'une contre-épreuve
	grep -q "^code 0$" "$1/console.txt" || r="$r plantage"
	[ -z "$r" ] && echo "OK" || echo "ROUGE$r"
}

total=0
echo "== normale"
lancer "$SORTIE/normale" ""
v=$(verifier "$SORTIE/normale"); echo "normale : $v"
[ "$v" = "OK" ] || total=1
# les contre-épreuves : chacune doit rougir, et pour sa raison
for m in menu_debranche:choix_a reglage_oublie:choix_a type_oublie:piece_typee cote_ignoree:cote_appliquee outil_ignore:trace_en_cours polices_absentes:polices \
		pose_debranchee:b_piece_posee ia_sans_accepter:ia_attend ia_mauvais_mur:ia_porte plan_sous_cartes:b_piece_posee \
		choix_perime:b_bornes; do
	nom=${m%%:*}; raison=${m##*:}
	[ -n "$NK_PLAN_DISPO_SEULE" ] && [ "$NK_PLAN_DISPO_SEULE" != "$nom" ] && continue
	lancer "$SORTIE/$nom" "$nom"
	v=$(verifier "$SORTIE/$nom")
	# (le nom entier de la raison, et jamais par un plantage)
	case "$v " in
		*" plantage "*) echo "$nom : CONTRE-EPREUVE MANQUEE, l'application a plante ($v)"; total=1 ;;
		*" $raison "*) echo "$nom : rouge comme attendu ($v)" ;;
		*) echo "$nom : CONTRE-EPREUVE MANQUEE ($v)"; total=1 ;;
	esac
done
[ $total -eq 0 ] && echo "BANC DES DISPOSITIONS VERT" || echo "BANC DES DISPOSITIONS ROUGE"
exit $total
