#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =====================================================================================================================
# rendre.sh <gabarit.nkexplique> <dossier de travail> [format ...]
#
# Rend une vidéo explicative de bout en bout, pour chaque format demandé (tous ceux du gabarit si aucun n'est donné),
# UN FORMAT APRÈS L'AUTRE (jamais deux atelier en même temps) :
#   1. NkExplique --preparer : la liste de l'atelier (une vue 3D par image) et ses réglages (atelier.env) ;
#   2. NKCraft, atelier en fenêtre cachée : les images 3D, rendues par notre moteur, dans <travail>/<format>/rendus ;
#   3. NkExplique --monter   : la composition (mots, étiquettes, cartes) et le film H.264, plus une planche de contrôle.
# Le film va où le gabarit le dit (« sortie », relatif au dossier de travail), avec _<format> dans son nom ; la planche
# dans <travail>/<format>/.
#
# Variables : NKCRAFT_EXE (défaut : Build/Bin/Release-Windows/NKCraft/NKCraft.exe), NKEXPLIQUE_EXE (défaut :
# Build/Bin/Release-Windows/NkExplique/NkExplique.exe), PAS=<n> (aperçu : une vue 3D toutes les n images, pas de film,
# seulement les images composées de ces vues dans <travail>/<format>/apercu), LOT=<n> (vues par lancement de NKCraft,
# 50 par défaut), MEMOIRE_MIN=<Mo> (mémoire libre exigée avant chaque lot, 8192 par défaut), ENGAGEE_MAX=<Mo> (mémoire
# engagée de la machine au-delà de laquelle on s'arrête, 51200 par défaut), REPRENDRE=0 (tout refaire).
# Le script se place à la racine de Nkentseu (les applications ne démarrent que de là). Aucune fenêtre n'est montrée.
#
# (24/12/2026) LES LOTS : NKCraft garde environ 33 Mo par « Rendre l'image » en 1080x1920 (chemin de sortie de
# NkDemo3D, constaté : 17 Go après ~500 vues). On relance donc NKCraft toutes les LOT vues, et on vérifie avant chaque
# lot qu'il reste MEMOIRE_MIN Mo libres et que la mémoire engagée reste sous ENGAGEE_MAX (sinon on s'arrête : la course reprend plus tard où elle en était). La version
# d'avant, d'un seul lancement : rendre_avant_lots.sh, gardée hors du dépôt.
# REPRISE : les vues dont l'image existe déjà ne sont pas refaites ; la plus récente (peut-être à moitié écrite quand
# la course a été arrêtée) est mise de côté dans <travail>/<format>/partiels et refaite.
# =====================================================================================================================
set -u
GABARIT="${1:?gabarit .nkexplique}"
TRAVAIL="${2:?dossier de travail}"
shift 2
RACINE="$(cd "$(dirname "$0")/../../.." && pwd)"
cd "$RACINE" || exit 2
NKCRAFT="${NKCRAFT_EXE:-Build/Bin/Release-Windows/NKCraft/NKCraft.exe}"
EXP="${NKEXPLIQUE_EXE:-Build/Bin/Release-Windows/NkExplique/NkExplique.exe}"
PAS="${PAS:-1}"
LOT="${LOT:-50}"
MEMOIRE_MIN="${MEMOIRE_MIN:-8192}"
ENGAGEE_MAX="${ENGAGEE_MAX:-51200}"
FORMATS="$*"
if [ -z "$FORMATS" ]; then
	FORMATS="$("$EXP" --formats "$GABARIT" | awk '{print $1}' | tr -d '\r' | tr '\n' ' ')"
fi
[ -n "$FORMATS" ] || { echo "[rendre] aucun format lu dans $GABARIT"; exit 1; }

# la mémoire physique libre et la mémoire engagée, en Mo : « <libre> <engagee> »
memoire_mo() {
	powershell.exe -NoProfile -Command "\$o = Get-CimInstance Win32_OperatingSystem; '{0} {1}' -f [int](\$o.FreePhysicalMemory/1024), [int]((\$o.TotalVirtualMemorySize - \$o.FreeVirtualMemory)/1024)" 2> /dev/null | tr -d '\r'
}

# la liste <entree> sans les vues dont l'image existe déjà -> <sortie>
reste() {
	local entree="$1" sortie="$2" pref="" ligne nom
	: > "$sortie"
	while IFS= read -r ligne; do
		case "$ligne" in
			objet\ *) pref=$(printf '%s\n' "$ligne" | awk '{print $3}') ;;
			camera\ *)
				nom=${ligne#camera }
				nom=${nom%% *}
				[ -f "${pref}_${nom}.png" ] && continue
				;;
		esac
		printf '%s\n' "$ligne" >> "$sortie"
	done < "$entree"
}

# un lancement de l'atelier sur la liste <liste> ; rend son code
atelier() {
	local liste="$1" journal="$2"
	(
		# shellcheck disable=SC1091
		source "$T/atelier.env"
		export NK_FENETRE_CACHEE=1 NK_SONDE=1 NK_SONDE_HORS_ECRAN=1
		export NK_ATELIER="$liste" NK_ATELIER_RENDUS="$T/sortie_atelier"
		"$NKCRAFT" > "$journal" 2>&1
	)
}

for F in $FORMATS; do
	T="$TRAVAIL/$F"
	mkdir -p "$T"
	echo "[rendre] format $F : preparation"
	"$EXP" --preparer "$GABARIT" "$T" --format="$F" --pas="$PAS" > "$T/journal_preparer.txt" 2>&1 || { tail -3 "$T/journal_preparer.txt"; exit 1; }
	t0=$(date +%s)
	if [ "$PAS" -gt 1 ]; then
		# un aperçu : peu de vues, un seul lancement, tout est refait
		echo "[rendre] format $F : atelier de NKCraft ($(grep -c '^camera' "$T/atelier.txt") vue(s), apercu)"
		atelier "$T/atelier.txt" "$T/journal_atelier.txt"
		code=$?
		echo "[rendre] format $F : atelier fini en $(( $(date +%s) - t0 )) s, code $code ; $(grep -a -c 'VUE f[0-9]* .*: ecrite' "$T/journal_atelier.txt") vue(s) ecrite(s)"
		[ "$code" = "0" ] || exit 2
		N=$(grep -c '^camera' "$T/atelier.txt")
		for v in $(grep '^camera' "$T/atelier.txt" | awk '{print $2}' | sed 's/^f0*//; s/^$/0/'); do
			"$EXP" --monter "$GABARIT" "$T" --format="$F" --seule="$v" --images="$T/apercu" > /dev/null 2>&1 || echo "[rendre] apercu de l'image $v en echec"
		done
		echo "[rendre] format $F : $N apercu(s) dans $T/apercu"
		continue
	fi
	# la course complète, par lots, avec reprise
	if [ "${REPRENDRE:-1}" = 1 ] && ls "$T"/rendus/*.png > /dev/null 2>&1; then
		mkdir -p "$T/partiels"
		mv "$(ls -t "$T"/rendus/*.png | head -1)" "$T/partiels/" 2>/dev/null
	elif [ "${REPRENDRE:-1}" = 0 ] && ls "$T"/rendus/*.png > /dev/null 2>&1; then
		# tout refaire : les images d'avant sont déplacées, pas effacées
		ancien="$T/anciens_$(date +%H%M%S)"
		mkdir -p "$ancien"
		mv "$T"/rendus/*.png "$ancien/" 2>/dev/null
	fi
	total=$(grep -c '^camera' "$T/atelier.txt")
	k=0
	while true; do
		reste "$T/atelier.txt" "$T/atelier_reste.txt"
		n=$(grep -c '^camera' "$T/atelier_reste.txt")
		[ "$n" -gt 0 ] || break
		read -r libre engagee <<< "$(memoire_mo)"
		if [ -z "${libre:-}" ] || [ -z "${engagee:-}" ] || [ "$libre" -lt "$MEMOIRE_MIN" ] || [ "$engagee" -gt "$ENGAGEE_MAX" ]; then
			echo "[rendre] format $F : ARRET, ${libre:-?} Mo libres (il en faut $MEMOIRE_MIN), ${engagee:-?} Mo engages (au plus $ENGAGEE_MAX) ; $n vue(s) restent, relancer plus tard"
			exit 3
		fi
		k=$((k + 1))
		# le lot : les LOT premières vues qui restent, chacune avec la ligne « objet » de son groupe
		awk -v lot="$LOT" '
			/^objet / { objet = $0; ecrit = 0; next }
			/^camera / { if (n >= lot) exit; if (!ecrit) { print objet; ecrit = 1 } print; n++; next }
			{ print }
		' "$T/atelier_reste.txt" > "$T/atelier_lot.txt"
		echo "[rendre] format $F : lot $k, $(grep -c '^camera' "$T/atelier_lot.txt") vue(s) ($n restent sur $total, $libre Mo libres, $engagee Mo engages)"
		atelier "$T/atelier_lot.txt" "$T/journal_atelier_lot$k.txt"
		code=$?
		if [ "$code" != "0" ]; then
			grep -a -E "\[atelier\] (FIN|ECHEC)" "$T/journal_atelier_lot$k.txt" | tail -2
			exit 2
		fi
	done
	echo "[rendre] format $F : atelier fini en $(( $(date +%s) - t0 )) s, $(ls "$T"/rendus/*.png 2> /dev/null | wc -l) image(s), $k lot(s)"
	echo "[rendre] format $F : montage"
	"$EXP" --monter "$GABARIT" "$T" --format="$F" --planche="$T/planche_$F.png" > "$T/journal_montage.txt" 2>&1
	code=$?
	tail -1 "$T/journal_montage.txt"
	[ "$code" = "0" ] || exit 2
done
echo "[rendre] fini"
