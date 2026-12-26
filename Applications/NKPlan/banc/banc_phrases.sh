#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# Banc des PHRASES de la barre IA (26/12/2026) : ce que les règles de NkPlanAppComprendre comprennent, phrase par phrase,
# sur le niveau montré de l'exemple fictif (le rez-de-chaussée), par la sonde des dispositions (NK_PLAN_PHRASES : un
# fichier, une phrase par ligne ; lignes PHRASE du journal). Fenêtre cachée, dorsal logiciel, aucun geste, rien d'écrit
# dans le document.
# Critères (écrits avant le code, ETAT du 26/12) :
#   A1 les PIÈGES, qui citent un type de pièce sans verbe d'ajout, ne sont pas compris (aucune pièce) ;
#   A2 les AJOUTS explicites (« ajoute », « crée », « mets », « une nouvelle ») restent compris comme ajouts (verbe=1) ;
#   A3 la porte et la cote restent comprises (verbe=2, verbe=4).
# Contre-épreuve NK_PLAN_DISPO_MUTATION=ajout_sans_verbe (l'ancienne lecture) : les pièges redeviennent des ajouts.
# Usage (depuis la racine Nkentseu) : bash Applications/NKPlan/banc/banc_phrases.sh [dossier de sortie]
# =============================================================================
EXE=./Build/Bin/Release-Windows/NKPlan/NKPlan.exe
EXEMPLE=Applications/NKPlan/exemples/maison_exemple.nkplan
SORTIE=${1:-D:/Rihen_Rendus/NKPlan/banc_phrases}
[ -x "$EXE" ] || { echo "BANC ROUGE : $EXE absent (construire NKPlanApp)"; exit 1; }
[ -s "$EXEMPLE" ] || { echo "BANC ROUGE : $EXEMPLE absent"; exit 1; }

PIEGES=("j'aimerais aller de la chambre a l'escalier" "la cuisine est trop petite" "montre le bureau"
	"le séjour donne sur la terrasse" "il manque de la place dans la chambre")
AJOUTS=("ajoute une chambre de 4 x 4 au nord du rangement" "crée un bureau de 3 x 3 à l'est de la chambre"
	"mets une cuisine au sud du séjour" "une nouvelle chambre à l'ouest du séjour")
AUTRES=("pose une porte entre la chambre et l'escalier|2" "la chambre fait 4,50 de large|4")

lancer() {
	mkdir -p "$1"
	rm -f "$1/journal.txt" "$1/console.txt" "$1/reglages.cfg"
	cp "$EXEMPLE" "$1/plan.nkplan"
	: > "$1/phrases.txt"
	for p in "${PIEGES[@]}" "${AJOUTS[@]}"; do echo "$p" >> "$1/phrases.txt"; done
	for p in "${AUTRES[@]}"; do echo "${p%|*}" >> "$1/phrases.txt"; done
	w=$(cygpath -m "$1")
	NK_FENETRE_CACHEE=1 NK_SONDE=1 NK_SONDE_HORS_ECRAN=1 NK_PLAN_DISPO_SONDE="$w" NK_PLAN_REGLAGES="$w/reglages.cfg" \
		NK_PLAN_PHRASES="$w/phrases.txt" NK_PLAN_DISPO_MUTATION="$2" NK_PLAN_DISPO_FIN=8 \
		timeout 300 "$EXE" "$w/plan.nkplan" "--backend=software" > "$1/console.txt" 2>&1
	echo "code $?" >> "$1/console.txt"
}

# verifier <dossier> : « OK » ou « ROUGE <raisons> »
verifier() {
	local j=$1/journal.txt r="" n
	[ -s "$j" ] || { echo "ROUGE pas_de_journal"; return; }
	n=$(grep -c '^PHRASE ' "$j")
	[ "$n" = "11" ] || r="$r phrases_lues=$n"
	for p in "${PIEGES[@]}"; do
		grep -qF -- "| phrase=$p" "$j" && grep -F -- "| phrase=$p" "$j" | grep -q '^PHRASE comprise=0 ' || r="$r piege"
	done
	for p in "${AJOUTS[@]}"; do
		grep -F -- "| phrase=$p" "$j" | grep -q '^PHRASE comprise=1 verbe=1 ligne=piece ' || r="$r ajout"
	done
	for p in "${AUTRES[@]}"; do
		grep -F -- "| phrase=${p%|*}" "$j" | grep -q "^PHRASE comprise=1 verbe=${p##*|} " || r="$r autre"
	done
	[ -z "$r" ] && echo "OK" || echo "ROUGE$(echo "$r" | tr ' ' '\n' | sort -u | tr '\n' ' ' | sed 's/^/ /')"
}

vert=1
lancer "$SORTIE/normale" ""
v=$(verifier "$SORTIE/normale")
echo "normale : $v"
[ "$v" = "OK" ] || vert=0

lancer "$SORTIE/ajout_sans_verbe" "ajout_sans_verbe"
v=$(verifier "$SORTIE/ajout_sans_verbe")
if echo "$v" | grep -q " piege"; then
	echo "ajout_sans_verbe : rouge comme attendu ($v)"
else
	echo "ajout_sans_verbe : NE ROUGIT PAS ($v)"
	vert=0
fi

[ $vert = 1 ] && { echo "BANC DES PHRASES VERT"; exit 0; }
echo "BANC DES PHRASES ROUGE"
exit 1
