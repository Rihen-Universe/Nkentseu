#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# mesure-mac.sh (17/12/2026) : ouvre UnkenyEditor sur macOS, AVEC sa vraie fenêtre, 45 s ; relève chaque seconde le
# processeur et la mémoire, et à 20 s dix secondes de « sample » du processus (où le fil principal passe son temps).
# Pourquoi : « unkeny est tres lent sur macos et en plus ca fais tourner le curseur tout le temps » (Rodolf, 17/12).
#
#   mesure-mac.sh <UnkenyEditor> <cas> [arguments de l'éditeur...]      depuis la racine Nkentseu
#
# Écrit mesures/<cas>-cpu.tsv, mesures/<cas>-dorsal.txt, mesures/<cas>-pile.txt (noms privés masqués par
# mesure-mac-pile.py) et une ligne dans mesures/bilan.txt. Le journal entier et la pile brute restent dans prives/,
# qui ne sort pas de la machine.
# =============================================================================
#
# (17/12/2026, unkeny-releve-mac-1) CAS « PROJET LOURD » : NK_MESURE_LOURD=<dossier Contenu du projet> fabrique avant le
# lancement NK_MESURE_LOURD_FICHIERS fichiers (20 000 par defaut, 100 par dossier), comme
# le Contenu du testeur dont le `sample` montrait 78,8 % du fil principal dans le releve des scripts (Contenu/Lourd/Dn/fm.png).
# Rien de prive : des noms fabriques ici.
# =============================================================================
set +e
EDITEUR=$1
CAS=$2
shift 2
mkdir -p mesures prives
LOURD=""
if [ -n "$NK_MESURE_LOURD" ] && [ -d "$NK_MESURE_LOURD" ]; then
  N=${NK_MESURE_LOURD_FICHIERS:-20000}
  t0=$(date +%s)
  i=0
  d=0
  while [ "$i" -lt "$N" ]; do
    dossier="$NK_MESURE_LOURD/Lourd/D$d"
    mkdir -p "$dossier"
    f=0
    while [ "$f" -lt 100 ] && [ "$i" -lt "$N" ]; do
      printf x > "$dossier/f$f.png" # sans sous-processus : 20 000 fichiers en quelques secondes
      f=$((f + 1))
      i=$((i + 1))
    done
    d=$((d + 1))
  done
  LOURD="	contenu lourd : $i fichiers fabriques en $(( $(date +%s) - t0 )) s"
fi
# La vraie fenêtre, comme chez l'utilisateur : l'essai sur iPhone la cache, pas cette mesure.
unset NK_FENETRE_CACHEE
"$EDITEUR" "$@" > "prives/$CAS.log" 2>&1 &
PID=$!
printf 't\tcpu\trss_mo\n' > "mesures/$CAS-cpu.tsv"
FIN="vivant a 45 s"
SP=""
LANCE=""
# (17/12/2026) Le TEMOIN du curseur qui tourne : macOS dit-il que l'application a FINI de se lancer ? Lu depuis un
# AUTRE processus (NSRunningApplication.finishedLaunching), pas par l'application elle-meme. Run 50092522288 : « oui »
# sur les DEUX chemins de NkCocoaMain.mm (defaut et NK_COCOA_LANCEMENT=fini) : ce temoin NE DEPARTAGE PAS ; garde
# comme information, il ne juge rien.
lance_fini() {
  osascript -l JavaScript -e "ObjC.import('AppKit'); var a = \$.NSRunningApplication.runningApplicationWithProcessIdentifier($1); (a.isNil() ? 'absent' : (a.finishedLaunching ? 'oui' : 'non'))" 2> /dev/null || echo "illisible"
}
for t in $(seq 1 45); do
  sleep 1
  if ! kill -0 "$PID" 2> /dev/null; then
    FIN="arrete seul a $t s"
    break
  fi
  ps -o %cpu=,rss= -p "$PID" | awk -v t="$t" '{printf "%d\t%s\t%.0f\n", t, $1, $2/1024}' >> "mesures/$CAS-cpu.tsv"
  if [ "$t" -eq 10 ] || [ "$t" -eq 40 ]; then
    LANCE="$LANCE ${t}s=$(lance_fini "$PID")"
  fi
  if [ "$t" -eq 20 ]; then
    ( sample "$PID" 10 -mayDie -file "prives/$CAS.sample" > /dev/null 2>&1 \
      || sudo -n sample "$PID" 10 -mayDie -file "prives/$CAS.sample" > /dev/null 2>&1 ) &
    SP=$!
  fi
done
[ -n "$SP" ] && wait "$SP"
kill "$PID" 2> /dev/null
sleep 2
kill -9 "$PID" 2> /dev/null
wait "$PID" 2> /dev/null

# Le dorsal choisi : les lignes de NKCanvas (code public) qui le disent ; sans « [Fichier.cpp:ligne in Fonction] ».
grep -a -E '\[nkcanvasapp\]|backend|Vulkan|MoltenVK|Metal|OpenGL|logiciel|software' "prives/$CAS.log" \
  | perl -pe 's/\s*\[[\w.]+\.(?:c|cpp|h|hpp|m|mm):\d+(?: in [^\]]*)?\]\s*(?:->)?//g' \
  | grep -a -v -E '\.(cpp|mm|h):[0-9]+' | cut -c1-200 | head -20 > "mesures/$CAS-dorsal.txt"

if [ -s "prives/$CAS.sample" ]; then
  python3 .github/scripts/mesure-mac-pile.py "prives/$CAS.sample" . "$(basename "$EDITEUR")" > "mesures/$CAS-pile.txt" 2>&1
else
  echo "pas de sample (processus arrete avant 20 s, ou sample refuse)" > "mesures/$CAS-pile.txt"
fi

MOY=$(awk -F'\t' 'NR>1 && $1>=5 {s+=$2; n++} END {if (n) printf "%.0f", s/n; else printf "-"}' "mesures/$CAS-cpu.tsv")
MAX=$(awk -F'\t' 'NR>1 {if ($3>m) m=$3} END {printf "%.0f", m}' "mesures/$CAS-cpu.tsv")
printf '%s\t%s\tprocesseur moyen %s %%\tmemoire max %s Mo\tlancement fini :%s%s\n' "$CAS" "$FIN" "$MOY" "$MAX" "$LANCE" "$LOURD" >> mesures/bilan.txt
exit 0
