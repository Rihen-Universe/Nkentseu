#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
# Les contre-épreuves du banc de la structure de NKPlan : chaque mutation volontaire (NK_PLAN_STRUCTURE_MUTATION) doit
# rendre le banc ROUGE ; puis les semelles de l'exemple livré sont comparées au témoin indépendant (Python).
# À lancer depuis la racine Nkentseu : bash Kernel/Runtime/NKPlan/banc/structure_counter_tests.sh [Release|Debug] [exe]
# Code 0 si le banc est VERT sans mutation, ROUGE sous chacune, et égal au témoin ; 1 sinon.
CFG="${1:-Release}"
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) SYS=Windows; EXT=.exe ;; Darwin) SYS=macOS; EXT= ;; *) SYS=Linux; EXT= ;; esac
EXE="${2:-Build/Bin/${CFG}-${SYS}/NKPlan/NKPlanStructureBanc${EXT}}"
# la copie de l'exemple propre au banc ; son empreinte est gravée : si elle change, relancer le témoin et regraver le banc
EXAMPLE="$(dirname "$0")/structure_example.nkplan"
export NK_PLAN_STRUCTURE_EXAMPLE="$EXAMPLE"
WITNESS="$(dirname "$0")/structure_witness.py"
[ -x "$EXE" ] || { echo "banc introuvable : $EXE"; exit 1; }
rc=0
if [ "$(md5sum "$EXAMPLE" | cut -c1-32)" = "a5bceee2535bf85988bf327a3ba2f1ec" ]; then echo "VERT   copie de l'exemple (empreinte)"; else echo "ROUGE  la copie de l'exemple a changé : regraver"; rc=1; fi
NK_PLAN_STRUCTURE_MUTATION= "$EXE" > /dev/null 2>&1
if [ $? -eq 0 ]; then echo "VERT   sans mutation"; else echo "ROUGE  sans mutation (le banc doit être vert)"; rc=1; fi
for m in dalle_un_seul_sens_toujours reactions_egales mur_oublie poids_propre_oublie poteau_non_continu \
	elu_sans_coefficients toiture_oubliee volee_oubliee reglage_ignore formes_silencieuses garde_fou_absent usage_unique portee_longue_silencieuse entete_tableau_non_repete; do
	sortie=$(NK_PLAN_STRUCTURE_MUTATION=$m "$EXE" 2>&1)
	if [ $? -ne 0 ]; then
		echo "ROUGE  $m (attendu) : $(echo "$sortie" | grep -c '^ROUGE') contrôles rouges, dont $(echo "$sortie" | grep '^ROUGE' | head -1 | cut -c8-70)"
	else
		echo "VERT   $m : la mutation n'est PAS vue"; rc=1
	fi
done
# le témoin : mêmes semelles à 1 N près, pour les deux bâtiments de l'exemple
PY=python; command -v python > /dev/null 2>&1 || PY=python3
for b in maison annexe; do
	releve=$(NK_PLAN_STRUCTURE_MUTATION= "$EXE" --releve "$EXAMPLE" "$b" | grep '^SEMELLE' | awk '{printf "%.4f %.4f %d %d\n", $4, $6, $8, $10}' | sort)
	temoin=$("$PY" -B "$WITNESS" "$EXAMPLE" "$b" | grep '^SEMELLE' | awk '{printf "%.4f %.4f %d %d\n", $3, $5, $7, $9}' | sort)
	ecarts=$(paste -d' ' <(echo "$releve") <(echo "$temoin") | awk '{dg=$3-$7; dq=$4-$8; if ($1!=$5 || $2!=$6 || dg>1 || dg<-1 || dq>1 || dq<-1) n++} END {print n+0}')
	lignes=$(echo "$releve" | grep -c .)
	if [ "$ecarts" = "0" ] && [ "$lignes" -gt 0 ] && [ "$lignes" = "$(echo "$temoin" | grep -c .)" ]; then
		echo "VERT   témoin $b : $lignes semelles égales à 1 N près"
	else
		echo "ROUGE  témoin $b : $ecarts écarts sur $lignes semelles"; rc=1
	fi
done
exit $rc
