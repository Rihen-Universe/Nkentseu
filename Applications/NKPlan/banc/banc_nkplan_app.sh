#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# Banc de NKPlan.exe (la fenêtre), par sa sonde : aucune fenêtre visible (NK_FENETRE_CACHEE=1), la vraie souris
# n'entre pas (NK_SONDE=1), le dorsal logiciel par défaut (la carte graphique n'est pas prise).
# Usage, depuis la racine Nkentseu : bash Applications/NKPlan/banc/banc_nkplan_app.sh <dossier_de_sortie> [dorsal]
#
# Chaque passe ouvre une COPIE de l'exemple livré (un plan INVENTÉ), posée dans son dossier : Ctrl+S n'écrit jamais
# dans exemples/.
#   1. normale : l'aller-retour du .nkplan redonne les mêmes octets ; les trois réglages (acrotère, hauteur du
#      niveau, côté de la rue) passent ; le plan du niveau, le plan de masse et le volume CHANGENT (empreintes du
#      dessin), les volumes de la maquette aussi ; le plan changé, enregistré puis relu, est le même ;
#      (24/12, nkplan-2) LA SOURIS : par les gestes de NK_EVENEMENTS (rejoués dans le processus), le mur x = 14 m du
#      rez-de-chaussée est saisi, glissé et relâché un mètre à l'ouest : le séjour rétrécit, la chambre et l'escalier
#      grandissent, les deux portes posées sur ce mur le suivent, le plan et le volume changent ; puis Ctrl+S enregistre
#      le fichier ouvert, qui relu est le document à l'écran ; 7 captures ;
#   2. contre-épreuve NK_PLAN_APP_MUTATION=reglage_debranche : les portes des réglages ne font rien, le plan et le
#      volume doivent rester IDENTIQUES (et la vérification de la passe 1 doit rougir) ;
#   3. contre-épreuve NK_PLAN_MUTATION=forme_ecrivain_oublie (l'écrivain du cœur oublie les formes) : l'aller-retour
#      et la relecture doivent rougir ;
#   4. (nkplan-2) contre-épreuve NK_PLAN_APP_MUTATION=souris_debranchee : la porte du mur glissé ne fait rien, les
#      pièces restent où elles étaient et la vérification doit rougir ;
#   5. (nkplan-2) contre-épreuve NK_PLAN_APP_MUTATION=enregistrer_debranche : Ctrl+S n'écrit rien, le fichier relu
#      n'est pas le document à l'écran et la vérification doit rougir ;
#   6. (nkplan-2) contre-épreuve NK_PLAN_APP_MUTATION=annuler_debranche : Ctrl+Z ne fait rien, le mur reste glissé et
#      la vérification doit rougir (la passe normale exige le retour du mur à x = 14 m) ;
#   7. (nkplan-2) contre-épreuve NK_PLAN_APP_MUTATION=hauteur_brute : la hauteur des vues prise sans la découpe (le
#      défaut du premier banc : vues d'un million de pixels, plan hors de l'écran) ; « VUES dedans=0 », doit rougir.
#   (24/12, nkplan-2, lot 2) la passe normale exige aussi : les règles des pièces vérifiées dès l'ouverture ; le niveau
#      « Jardin » choisi au panneau par la souris de la sonde, le local glissé tout entier (-0,50 m en x, +1 m en y)
#      avec sa porte vers le dehors ; au rez-de-chaussée, l'outil Fenêtre puis un clic sur le mur est de l'escalier
#      (une fenêtre de 1,20 m), l'outil Porte puis un clic sur le mur nord de la chambre (une porte chambre-escalier),
#      l'outil Gomme et un clic sur la nouvelle fenêtre (retirée) ; chaque ligne du panneau visée tient dans sa découpe ;
#      12 captures.
#   8. contre-épreuve NK_PLAN_APP_MUTATION=piece_debranchee : la porte de la pièce glissée ne fait rien, doit rougir ;
#   9. contre-épreuve NK_PLAN_APP_MUTATION=outil_debranche : poser et retirer ne font rien, doit rougir ;
#  10. contre-épreuve NK_PLAN_MUTATION=trou_boite_unique (la règle d'avant : UNE boîte pour tout le niveau) : les
#      règles sont « à revoir » dès l'ouverture, doit rougir.
# Sortie : une ligne par passe, puis « BANC VERT » ou « BANC ROUGE » (code 0 ou 1).
# =============================================================================
set -u
SORTIE=${1:?dossier de sortie}
DORSAL=${2:-software}
EXE=./Build/Bin/Release-Windows/NKPlan/NKPlan.exe
EXEMPLE=Applications/NKPlan/exemples/maison_exemple.nkplan
# (24/12, nkplan-2) Une PAUSE des fenêtres demandée par le coordinateur (Rodolf se sert de la vraie souris : une fenêtre
# de banc, même cachée, prendrait le premier plan) : tant que le fichier NK_PLAN_BANC_PAUSE existe (par défaut
# ../Tests/agents_14-10/pause_fenetres_nkplan, le dossier des agents), rien ne part.
NK_PLAN_BANC_PAUSE=${NK_PLAN_BANC_PAUSE:-../Tests/agents_14-10/pause_fenetres_nkplan}
if [ -e "$NK_PLAN_BANC_PAUSE" ]; then
	echo "BANC EN PAUSE : $NK_PLAN_BANC_PAUSE existe, aucune fenetre lancee"
	exit 2
fi
[ -x "$EXE" ] || { echo "BANC ROUGE : $EXE absent (construire NKPlanApp)"; exit 1; }
[ -s "$EXEMPLE" ] || { echo "BANC ROUGE : $EXEMPLE absent"; exit 1; }

# (nkplan-2) Les gestes : appui sur le bord est du séjour (x = 14 m), glisser à -0,5 m puis -1 m, relâcher ; Ctrl+S.
GESTES="22:d:@sejour.est;24:m:@sejour.est-0.5;26:m:@sejour.est-1;28:u:@sejour.est-1;34:k:ctrl+s;40:k:ctrl+z"
# (nkplan-2, lot 2) Puis : le niveau Jardin au panneau, le local glissé ; le rez-de-chaussée ; Fenêtre, clic ; Porte,
# clic ; Gomme, survol, clic. Chaque appui suit un DÉPLACEMENT de la souris une ou deux images plus tôt, comme une
# main : NKGui ne donne le clic qu'au panneau survolé à l'image PRÉCÉDENTE (hoveredWindowId) ; un appui « téléporté »
# sur une ligne du panneau était perdu (banc 6 : niveau et outil jamais choisis).
GESTES="$GESTES;44:m:@niveau.1.0;46:d:@niveau.1.0;48:u:@niveau.1.0;50:m:@loc.centre;52:d:@loc.centre"
GESTES="$GESTES;54:m:@loc.centre/x-0.25/y+0.5;56:m:@loc.centre/x-0.5/y+1;58:u:@loc.centre/x-0.5/y+1"
GESTES="$GESTES;60:m:@niveau.0.0;62:d:@niveau.0.0;64:u:@niveau.0.0;65:m:@outil.fenetre;66:d:@outil.fenetre;68:u:@outil.fenetre"
GESTES="$GESTES;69:m:@esc.est;70:d:@esc.est;72:u:@esc.est;73:m:@outil.porte;74:d:@outil.porte;76:u:@outil.porte"
GESTES="$GESTES;77:m:@ch.nord;78:d:@ch.nord;80:u:@ch.nord;81:m:@outil.gomme;82:d:@outil.gomme;84:u:@outil.gomme"
GESTES="$GESTES;85:m:@esc.est;88:d:@esc.est;90:u:@esc.est"
# Ce que la pièce glissée et les outils doivent donner (unités de 0,1 mm).
PIECE_AVANT="^PIECE_AVANT niveau=1.0 loc=350000,180000,390000,220000 porte_loc=v,350000,200000,9000 gar=280000,180000,340000,220000 cadrage=1"
PIECE_APRES="^PIECE_APRES loc=345000,190000,385000,230000 porte_loc=v,345000,210000,9000 gar=280000,180000,340000,220000 modifie=1 plan=change volume=change"
OUTILS_AVANT="^OUTILS_AVANT niveau=0.0 outil=2 fenetres_esc=aucune portes_ch_esc=aucune portes=4 fenetres=3"
FENETRE_POSEE="^FENETRE_POSEE fenetres_esc=v,180000,135000,12000 portes=4 fenetres=4"
PORTE_POSEE="^PORTE_POSEE outil=1 portes_ch_esc=h,120000,160000,9000 portes=5 fenetres=4"
GOMME="^GOMME outil=3 fenetres_esc=aucune portes_ch_esc=h,120000,160000,9000 portes=5 fenetres=3 annulations=7"
# Ce que le mur glissé doit donner (unités de 0,1 mm), et ce qu'il y avait avant.
AVANT_SOURIS="^SOURIS_AVANT sejour=60000,80000,140000,150000 ch=140000,80000,180000,120000 esc=140000,120000,180000,150000 ouvertures_x14=2 ouvertures_x13=0 cadrage=1"
APRES_SOURIS="^SOURIS_APRES sejour=60000,80000,130000,150000 ch=130000,80000,180000,120000 esc=130000,120000,180000,150000 ouvertures_x14=0 ouvertures_x13=2 modifie=1 plan=change volume=change"
ENREGISTRE="^ENREGISTRE_CLAVIER identique modifie=0 relu_sejour=60000,80000,130000,150000 fichier=plan.nkplan"
# Ctrl+Z : le mur revient ; restent les trois réglages à annuler.
ANNULE="^ANNULE sejour=60000,80000,140000,150000 ch=140000,80000,180000,120000 ouvertures_x14=2 modifie=1 reste=3"

# Ce que la passe normale exige. Écrit « OK » ou « ROUGE <raisons> ».
verifier() {
	local d=$1 j=$1/journal.txt r=""
	[ -s "$j" ] || { echo "ROUGE pas_de_journal"; return; }
	grep -q "^ALLER_RETOUR identique" "$j" || r="$r aller_retour"
	grep -q "^REGLAGES acrotere=1 hauteur_niveau=1 cote_rue=1" "$j" || r="$r reglages"
	grep -q "^RELU identique" "$j" || r="$r relu"
	for v in plan_niveau plan_masse volume volume_boites volume_acroteres; do
		grep -Eq "^VERDICT.*(^| )$v=change( |$)" "$j" || r="$r $v"
	done
	# (nkplan-2) les deux vues tiennent dans la fenêtre, et chaque point visé tombe dans la vue du plan (le premier
	# banc les avait d'un million de pixels de haut, le plan dessiné à y = 500 000, hors de l'écran)
	grep -q "^VUES .* dedans=1" "$j" || r="$r vues_hors_fenetre"
	[ "$(grep -c '^POINT .* dans_vue=1' "$j")" -ge 4 ] && ! grep -q '^POINT .* dans_vue=0' "$j" || r="$r points_hors_vue"
	grep -q "$AVANT_SOURIS" "$j" || r="$r souris_avant"
	grep -q "^PENDANT_SOURIS tenu=1 delta=-10000$" "$j" || r="$r souris_pendant"
	grep -q "$APRES_SOURIS" "$j" || r="$r souris_apres"
	grep -q "$ENREGISTRE" "$j" || r="$r enregistre_clavier"
	grep -q "$ANNULE" "$j" || r="$r annule"
	# (nkplan-2, lot 2) les règles à l'ouverture, la pièce entière, les outils
	grep -q "^REGLES_OUVERTURE ok=1" "$j" || r="$r regles_ouverture"
	[ "$(grep -c '^CIBLE .* visible=1' "$j")" -ge 8 ] && ! grep -q '^CIBLE .* visible=0' "$j" || r="$r cibles_panneau"
	grep -q "$PIECE_AVANT" "$j" || r="$r piece_avant"
	grep -q "^PENDANT_PIECE tenu=1 dx=-5000 dy=10000$" "$j" || r="$r piece_pendant"
	grep -q "$PIECE_APRES" "$j" || r="$r piece_apres"
	grep -q "$OUTILS_AVANT" "$j" || r="$r outils_avant"
	grep -q "$FENETRE_POSEE" "$j" || r="$r fenetre_posee"
	grep -q "$PORTE_POSEE" "$j" || r="$r porte_posee"
	grep -q "^GOMME_SURVOL trouve=1 porte=0" "$j" || r="$r gomme_survol"
	grep -q "$GOMME" "$j" || r="$r gomme"
	for f in avant_niveau avant_masse apres_masse apres_niveau pendant_souris apres_souris pendant_piece apres_piece apres_outils gomme_survol apres_gomme; do
		[ -s "$d/$f.bmp" ] || r="$r $f.bmp"
	done
	grep -q "^FIN" "$j" || r="$r fin"
	[ -z "$r" ] && echo "OK" || echo "ROUGE$r"
}

# Une passe : $1 dossier, $2 mutation de l'application, $3 mutation du cœur.
lancer() {
	mkdir -p "$1"
	rm -f "$1/journal.txt" "$1/console.txt" "$1"/*.bmp "$1"/*.nkplan
	cp "$EXEMPLE" "$1/plan.nkplan"
	local w
	w=$(cygpath -m "$1")
	NK_FENETRE_CACHEE=1 NK_SONDE=1 NK_SONDE_HORS_ECRAN=1 NK_PLAN_SONDE="$w" NK_PLAN_APP_MUTATION="$2" NK_PLAN_MUTATION="$3" \
		NK_EVENEMENTS="$GESTES" timeout 180 "$EXE" "$w/plan.nkplan" "--backend=$DORSAL" > "$1/console.txt" 2>&1
	echo $?
}

vert=1
c=$(lancer "$SORTIE/normale" "" "")
v=$(verifier "$SORTIE/normale")
echo "normale (code $c) : $v"
[ "$v" = "OK" ] || vert=0

c=$(lancer "$SORTIE/reglage_debranche" "reglage_debranche" "")
j="$SORTIE/reglage_debranche/journal.txt"
v=$(verifier "$SORTIE/reglage_debranche")
if grep -q "^VERDICT plan_niveau=identique plan_masse=identique volume=identique volume_boites=identique volume_acroteres=identique" "$j" &&
	grep -q "^REGLAGES acrotere=0 hauteur_niveau=0 cote_rue=0" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve reglage_debranche (code $c) : plan et volume identiques, verification $v (attendu)"
else
	echo "contre-epreuve reglage_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

c=$(lancer "$SORTIE/ecrivain_oublie" "" "forme_ecrivain_oublie")
j="$SORTIE/ecrivain_oublie/journal.txt"
if grep -q "^ALLER_RETOUR different" "$j" && grep -q "^RELU different" "$j"; then
	echo "contre-epreuve forme_ecrivain_oublie (code $c) : aller-retour et relecture rouges (attendu)"
else
	echo "contre-epreuve forme_ecrivain_oublie (code $c) : NE ROUGIT PAS"
	vert=0
fi

# (nkplan-2) la souris débranchée : les pièces n'ont pas bougé, le plan est identique, la vérification rougit
c=$(lancer "$SORTIE/souris_debranchee" "souris_debranchee" "")
j="$SORTIE/souris_debranchee/journal.txt"
v=$(verifier "$SORTIE/souris_debranchee")
if grep -q "^SOURIS_APRES sejour=60000,80000,140000,150000 ch=140000,80000,180000,120000 .* plan=identique volume=identique" "$j" &&
	[ "$v" != "OK" ]; then
	echo "contre-epreuve souris_debranchee (code $c) : pieces immobiles, plan et volume identiques, verification $v (attendu)"
else
	echo "contre-epreuve souris_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (nkplan-2) l'enregistrement débranché : Ctrl+S n'écrit rien, le fichier relu garde le séjour d'avant
c=$(lancer "$SORTIE/enregistrer_debranche" "enregistrer_debranche" "")
j="$SORTIE/enregistrer_debranche/journal.txt"
v=$(verifier "$SORTIE/enregistrer_debranche")
if grep -q "^ENREGISTRE_CLAVIER different modifie=1 relu_sejour=60000,80000,140000,150000" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve enregistrer_debranche (code $c) : fichier inchange, verification $v (attendu)"
else
	echo "contre-epreuve enregistrer_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (nkplan-2) l'annulation débranchée : Ctrl+Z ne fait rien, le séjour garde le mur glissé
c=$(lancer "$SORTIE/annuler_debranche" "annuler_debranche" "")
j="$SORTIE/annuler_debranche/journal.txt"
v=$(verifier "$SORTIE/annuler_debranche")
if grep -q "^ANNULE sejour=60000,80000,130000,150000 .* reste=4" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve annuler_debranche (code $c) : mur toujours glisse, verification $v (attendu)"
else
	echo "contre-epreuve annuler_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (nkplan-2) la hauteur brute (AvailHeight seul, l'erreur du premier banc) : les vues sortent de la fenêtre
c=$(lancer "$SORTIE/hauteur_brute" "hauteur_brute" "")
j="$SORTIE/hauteur_brute/journal.txt"
v=$(verifier "$SORTIE/hauteur_brute")
if grep -q "^VUES .* dedans=0" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve hauteur_brute (code $c) : vues hors de la fenetre, verification $v (attendu)"
else
	echo "contre-epreuve hauteur_brute (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

PIECE_IMMOBILE="^PIECE_APRES loc=350000,180000,390000,220000 porte_loc=v,350000,200000,9000 .* plan=identique volume=identique"
# (nkplan-2, lot 2) la pièce glissée débranchée : le local reste où il était, avec sa porte
c=$(lancer "$SORTIE/piece_debranchee" "piece_debranchee" "")
j="$SORTIE/piece_debranchee/journal.txt"
v=$(verifier "$SORTIE/piece_debranchee")
if grep -q "$PIECE_IMMOBILE" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve piece_debranchee (code $c) : local immobile, verification $v (attendu)"
else
	echo "contre-epreuve piece_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (nkplan-2, lot 2) les outils débranchés : ni fenêtre ni porte posée
c=$(lancer "$SORTIE/outil_debranche" "outil_debranche" "")
j="$SORTIE/outil_debranche/journal.txt"
v=$(verifier "$SORTIE/outil_debranche")
if grep -q "^FENETRE_POSEE fenetres_esc=aucune portes=4 fenetres=3" "$j" && grep -q "^PORTE_POSEE outil=1 portes_ch_esc=aucune portes=4" "$j" &&
	[ "$v" != "OK" ]; then
	echo "contre-epreuve outil_debranche (code $c) : rien de pose, verification $v (attendu)"
else
	echo "contre-epreuve outil_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (nkplan-2, lot 2) la règle du trou d'avant (une seule boîte par niveau) : « à revoir » dès l'ouverture
c=$(lancer "$SORTIE/trou_boite_unique" "" "trou_boite_unique")
j="$SORTIE/trou_boite_unique/journal.txt"
v=$(verifier "$SORTIE/trou_boite_unique")
if grep -q "^REGLES_OUVERTURE ok=0" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve trou_boite_unique (code $c) : regles a revoir des l'ouverture, verification $v (attendu)"
else
	echo "contre-epreuve trou_boite_unique (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

[ $vert = 1 ] && { echo "BANC VERT"; exit 0; }
echo "BANC ROUGE"
exit 1
