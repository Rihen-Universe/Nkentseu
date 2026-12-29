#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
# =============================================================================
# banc_recursive_mutex.sh — NkRecursiveMutex est-il VRAIMENT récursif sous Linux ? (09/12/2026, nkcode-173-diag)
# Compile avec g++ le VRAI NkMutex.cpp et banc_recursive_mutex.cpp (critères m1 à m4 : voir le .cpp), puis lance le banc
# (20 s au plus). Sous Windows (Git Bash), le banc se relance lui-même dans WSL : le défaut n'existe que sur pthread.
#   bash Kernel/System/NKThreading/bancs/banc_recursive_mutex.sh                    le NkMutex.cpp du dépôt
#   ... --source=<NkMutex.cpp>                                                       un autre (ex. : git show HEAD:...)
#   ... --contre-essai   le NkMutex.cpp du dépôt MUTÉ (PTHREAD_MUTEX_RECURSIVE -> PTHREAD_MUTEX_NORMAL) : le banc DOIT rougir
# Codes : 0 vert (ou contre-essai réussi), 1 rouge, 2 instrument cassé.
# =============================================================================
set -u
ICI="$(cd "$(dirname "$0")" && pwd)"
case "$(uname -s)" in
	MINGW* | MSYS* | CYGWIN*)
		# chemins de Windows -> /mnt/<lettre>/... pour WSL
		versWsl() { local w; w="$(cygpath -m "$1")"; printf '/mnt/%s%s' "$(echo "${w:0:1}" | tr 'A-Z' 'a-z')" "${w:2}"; }
		args=()
		for a in "$@"; do
			case "$a" in --source=*) args+=("--source=$(versWsl "${a#--source=}")") ;; *) args+=("$a") ;; esac
		done
		# sans conversion de chemins par Git Bash (elle ferait de /mnt/d/... un C:/Program Files/Git/mnt/d/...)
		MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL='*' exec wsl.exe -e bash "$(versWsl "$ICI/banc_recursive_mutex.sh")" "${args[@]}"
		;;
esac
THR="$(cd "$ICI/.." && pwd)"                  # Kernel/System/NKThreading
KER="$(cd "$THR/../.." && pwd)"               # Kernel
SOURCE="$THR/src/NKThreading/NkMutex.cpp"
CONTRE=0
for a in "$@"; do
	case "$a" in
		--source=*) SOURCE="${a#--source=}" ;;
		--contre-essai) CONTRE=1 ;;
		*) echo "[banc-mutex] ECHEC D'INSTRUMENT : option inconnue $a"; exit 2 ;;
	esac
done
command -v g++ > /dev/null || { echo "[banc-mutex] ECHEC D'INSTRUMENT : g++ absent"; exit 2; }
[ -f "$SOURCE" ] || { echo "[banc-mutex] ECHEC D'INSTRUMENT : source introuvable : $SOURCE"; exit 2; }
T="$(mktemp -d)" || exit 2
trap 'rm -rf "$T"' EXIT
cp "$SOURCE" "$T/NkMutex.cpp"
if [ "$CONTRE" = 1 ]; then
	sed -i 's/constexpr int recursiveType = PTHREAD_MUTEX_RECURSIVE;/constexpr int recursiveType = PTHREAD_MUTEX_NORMAL;/' "$T/NkMutex.cpp"
	cmp -s "$SOURCE" "$T/NkMutex.cpp" && { echo "[banc-mutex] ECHEC D'INSTRUMENT : la mutation ne s'applique pas (ligne du type introuvable)"; exit 2; }
fi
if ! g++ -std=c++17 -O1 -pthread -Wall -Wextra \
	-I "$THR/src" -I "$KER/Foundation/NKCore/src" -I "$KER/Foundation/NKPlatform/src" \
	"$ICI/banc_recursive_mutex.cpp" "$T/NkMutex.cpp" -o "$T/banc" > "$T/compil.log" 2>&1; then
	echo "[banc-mutex] ECHEC D'INSTRUMENT : la compilation echoue"; tail -15 "$T/compil.log"; exit 2
fi
AVERT=$(grep -c "warning:" "$T/compil.log")
echo "[banc-mutex] source : $SOURCE$([ "$CONTRE" = 1 ] && echo ' (MUTEE : PTHREAD_MUTEX_NORMAL)') ; $AVERT avertissement(s)"
timeout -s KILL 20 "$T/banc"
rc=$?
[ "$rc" = 137 ] && { echo "[banc-mutex] le banc lui-meme a ete tue (20 s) : ROUGE"; rc=1; }
if [ "$CONTRE" = 1 ]; then
	if [ "$rc" = 1 ]; then echo "[banc-mutex] contre-essai : le banc a ROUGI sur la mutation -- REUSSI"; exit 0; fi
	echo "[banc-mutex] contre-essai : le banc N'A PAS ROUGI sur la mutation -- ECHOUE"; exit 1
fi
exit $rc
