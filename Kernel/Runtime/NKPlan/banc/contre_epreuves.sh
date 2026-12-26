#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# Les contre-épreuves du banc de NKPlan : chaque mutation volontaire (NK_PLAN_MUTATION) doit rendre le banc ROUGE.
# À lancer depuis la racine Nkentseu : bash Kernel/Runtime/NKPlan/banc/contre_epreuves.sh [Release|Debug]
# Code 0 si le banc est VERT sans mutation ET ROUGE sous chacune ; 1 sinon.
CFG="${1:-Release}"
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) SYS=Windows; EXT=.exe ;; Darwin) SYS=macOS; EXT= ;; *) SYS=Linux; EXT= ;; esac
EXE="Build/Bin/${CFG}-${SYS}/NKPlan/NKPlanBanc${EXT}"
[ -x "$EXE" ] || { echo "banc introuvable : $EXE"; exit 1; }
rc=0
NK_PLAN_MUTATION= "$EXE" > /dev/null 2>&1
if [ $? -eq 0 ]; then echo "VERT   sans mutation"; else echo "ROUGE  sans mutation (le banc doit être vert)"; rc=1; fi
for m in ecrivain_oublie_sens lecteur_laxiste murs_non_deduits sans_mur_ignore cloison_comme_mur regles_muettes \
	logements_ignores ouverts_ignores dessin_surface_brute dessin_cotes_serrees dessin_sans_logement \
	maquette_ouverture_pleine maquette_face_manquante dessin_meubles_sans_garde maquette_sans_normales \
	escalier_monte_ignore usages_naifs maquette_rainure maquette_toit_dernier_seul maquette_matiere_unique \
	maquette_sans_vitrage maquette_etages_sans_ouverture \
	elevation_hauteur_fixe elevation_face_inversee elevation_sans_occultation \
	forme_ecrivain_oublie forme_cercle_diametre forme_poly_sans_retrait forme_arc_sans_ouverture forme_colonne_carree \
	forme_coupole_aplatie forme_toit_pente_ignoree forme_quatre_pans_en_deux forme_escalier_sens_ignore \
	forme_marches_absentes forme_solides_retournes forme_coupe_ignoree forme_facade_ignoree forme_plan_ignore forme_tremie_absente \
	forme_toit_plein forme_pignon_tuile forme_poly_sans_ouverture forme_sphere_aplatie forme_voute_sans_tympan \
	forme_voute_aplatie forme_garde_corps_absent forme_acrotere_absent forme_trait_coupe_absent forme_masse_absente \
	forme_trait_coupe_demi forme_garde_corps_sur_axe forme_acrotere_ligne_ignoree forme_recul_englobant forme_rue_cote_ignore forme_emprise_axe \
	trou_boite_unique hauteur_mur_ignoree; do
	sortie=$(NK_PLAN_MUTATION=$m "$EXE" 2>&1)
	if [ $? -ne 0 ]; then
		echo "ROUGE  $m (attendu) : $(echo "$sortie" | grep -c '^ROUGE') contrôles rouges, dont $(echo "$sortie" | grep '^ROUGE' | head -1 | cut -c8-70)"
	else
		echo "VERT   $m : la mutation n'est PAS vue"; rc=1
	fi
done
exit $rc
