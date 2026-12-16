#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# journal-public.sh : ce qu'on a le droit de MONTRER du journal d'une construction privée (16/12/2026, nkora-ios-2).
#
#   journal-public.sh <journal> [lignes au plus, 60]
#
# Les journaux d'un dépôt public sont lus par tout le monde. Une erreur de clang y recopie les LIGNES DE CODE fautives, et
# un journal de Jenga nomme chaque fichier : rien de cela ne sort pour Unkeny, NKBlueprint et les autres dépôts privés. Ce
# script ne rend que : « fichier:ligne: error: message » (le nom du fichier sans son dossier, le message à 160 signes au
# plus), les symboles absents de l'édition de liens, et le compte des avertissements. Le journal entier reste sur la
# machine, qui est détruite à la fin. Banc : journal-public.sh --essai.
# =============================================================================
set -u

filtrer() { # filtrer <journal> <lignes>
	perl -CSD -ne '
		s/\e\[[0-9;?]*[A-Za-z]//g; s/[\r\n]+$//;
		if (m{([^/\\\s:]+\.(?:c|cc|cpp|h|hpp|inl|m|mm|metal)):(\d+):(?:\d+:)?\s*((?:fatal )?error):\s*(.*)}) { print "$1:$2: $3: ".substr($4, 0, 160)."\n" }
		elsif (m{^\s*"?(_[A-Za-z0-9_\$]+|[A-Za-z_][\w:~<>, \*&\(\)]*)"?, referenced from:}) { print "symbole absent : ".substr($1, 0, 160)."\n" }
		elsif (m{^(?:ld|clang[+]*): (?:error: )?((?:library|framework|symbol|linker|file|undefined|duplicate)[^/]*)}) { print "edition de liens : ".substr($1, 0, 160)."\n" }
	' "$1" | awk '!vu[$0]++' | head -"$2"
	printf 'avertissements : %s\n' "$(grep -a -c 'warning: ' "$1")"
}

if [ "${1:-}" = --essai ]; then
	T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
	printf '%s\n' '[12/88] Compilation de Engine/Unkeny/src/Secret/NkSecret.cpp' \
		'/Users/runner/work/Engine/Unkeny/src/Secret/NkSecret.cpp:42:7: error: use of undeclared identifier '"'sysconf'" \
		'   42 |     const long secret = sysconf(_SC_PAGESIZE) * cleInterne;' '      |                         ^' \
		'Engine/Unkeny/src/Secret/NkSecret.h:9:3: warning: unused variable' \
		'  "_NkChoseAbsente", referenced from:' '      NkSecret::Interne() in NkSecret.o' \
		'ld: framework not found AdSupport' "ld: symbol(s) not found for architecture arm64" > "$T/j"
	filtrer "$T/j" 60 > "$T/vu"; cat "$T/vu"
	printf '%s\n' "NkSecret.cpp:42: error: use of undeclared identifier 'sysconf'" 'symbole absent : _NkChoseAbsente' \
		'edition de liens : framework not found AdSupport' 'edition de liens : symbol(s) not found for architecture arm64' \
		'avertissements : 1' > "$T/attendu"
	if diff "$T/attendu" "$T/vu" > /dev/null && ! grep -q -E 'cleInterne|Engine/|Interne\(\)' "$T/vu"; then echo "[VERT] rien que les messages"; exit 0; fi
	echo "[ROUGE] autre chose que les messages attendus"; exit 1
fi
[ -f "${1:?journal}" ] || { echo "journal absent"; exit 0; }
filtrer "$1" "${2:-60}"
