# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Génère l'en-tête de compatibilité des anciens noms : Kernel/Foundation/NKCore/src/NKCore/NkLegacyNames.h.

Décision de Rodolf (25/12/2026) : avant la fusion de la refonte dans main, un en-tête garde les anciens noms publics,
marqués obsolètes, pendant une version. Aucun code de Nkentseu ne l'inclut ; un projet d'utilisateur aux anciens
noms l'inclut en premier (ou par -include) et compile en avertissant, le temps de migrer avec l'outil de migration.

Ce qui est couvert : chaque ancien nom PRÉFIXÉ (Nk..., NK_..., NKENTSEU_..., nk...) d'un type, d'une fonction, d'une
méthode, d'un champ, d'une valeur d'énumération, d'une variable ou d'une macro, lu dans les tables de renommage
(Tools/EnglishNaming/tables/rename_*.tsv et rename_table*.tsv), devient une macro vers son nouveau nom, marquée
obsolète pour clang (#pragma clang deprecated). Une macro remplace un mot partout : elle marche aussi pour
`NkType::ANCIEN` d'une enum class, où un alias est impossible.
Ce qui ne l'est pas, exprès :
  - les noms sans préfixe (Left, Update, taille, Ajouter...) : une macro casserait le code de l'utilisateur et les
    en-têtes du système ; l'outil de migration les traite ;
  - un ancien nom qui a deux nouveaux noms (homonymes de modules différents) : ambigu ;
  - un ancien nom encore employé dans l'arbre (il nomme autre chose aujourd'hui) : la macro le casserait ;
  - les variables locales, paramètres, espaces de noms (pas publics, ou dangereux).
Les modules privés n'ont pas leurs tables ici : leurs noms n'entrent jamais dans cet en-tête.

Usage (depuis la racine de l'arbre) :
    python Tools/EnglishNaming/nk_compat_header.py            écrit l'en-tête
    python Tools/EnglishNaming/nk_compat_header.py --check    rend 1 si l'en-tête n'est pas à jour
    python Tools/EnglishNaming/nk_compat_header.py --tables <dossier> --out <fichier>   (bancs)
"""

import argparse
import collections
import glob
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from nk_compile_db import is_private  # noqa: E402

SORTIE = "Kernel/Foundation/NKCore/src/NKCore/NkLegacyNames.h"
MODULES_A_PART = ("Noge", "Unkeny")   # modules au-dessus du noyau (et privés), chacun son en-tête (--module)
GENRES_EXCLUS = {"local", "parameter", "template_parameter", "token", "namespace"}
PREFIXES = ("Nk", "NK_", "NKENTSEU_", "nk")
IDENTIFIANT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def lire_tables(fichiers):
    """Rend {ancien nom court: {nouveaux noms}} pour les genres publics."""
    noms = collections.defaultdict(set)
    for chemin in fichiers:
        for ligne in open(chemin, encoding="utf-8"):
            if ligne.startswith(("#", "module")):
                continue
            c = ligne.rstrip("\n").split("\t")
            if len(c) < 4 or c[1] in GENRES_EXCLUS:
                continue
            ancien = c[2].split("::")[-1].split("(")[0]
            nouveau = c[3].strip()
            if ancien and nouveau and ancien != nouveau and IDENTIFIANT.match(ancien) and IDENTIFIANT.match(nouveau):
                noms[ancien].add(nouveau)
    return noms


def noms_employes(racine, candidats, sortie_rel=SORTIE):
    """Les candidats encore écrits comme mots entiers dans les sources suivies de l'arbre (l'en-tête produit à part)."""
    # (25/12/2026) Une première version passait les candidats à « git grep -w -F -f » : plus de dix minutes pour
    # 3 500 motifs. Lire chaque source suivie une fois et en tirer ses mots est l'affaire de quelques secondes.
    if not candidats:
        return set()
    liste = subprocess.run(["git", "-C", racine, "ls-files", "-z", "--", "*.h", "*.hpp", "*.inl", "*.cpp", "*.c",
                            "*.mm"], capture_output=True).stdout.decode("utf-8", "replace").split("\0")
    mot = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
    # Une macro ne touche ni les commentaires ni les chaînes : un ancien nom qui n'y survit que là reste couvert.
    hors_code = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'', re.S)
    vus = set()
    for rel in liste:
        if not rel or rel.replace("\\", "/") == sortie_rel or is_private(rel):
            continue
        try:
            texte = open(os.path.join(racine, rel), encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        vus.update(m for m in mot.findall(hors_code.sub(" ", texte)) if m in candidats)
    return vus


def construire(racine, fichiers_tables, module=None, sortie_rel=SORTIE):
    """
    @param module     None : l'en-tête des tables du moteur (NkLegacyNames.h de NKCore) ; un nom de module (Noge) :
                      l'en-tête de ce module seul, à côté de son code (25/12/2026, noms français de Noge).
    @param sortie_rel Chemin de l'en-tête produit, relatif à la racine : il ne compte pas comme un emploi.
    """
    noms = lire_tables(fichiers_tables)
    prefixes = {a: n for a, n in noms.items() if a.startswith(PREFIXES)}
    ambigus = sorted(a for a, n in prefixes.items() if len(n) > 1)
    uniques = {a: next(iter(n)) for a, n in prefixes.items() if len(n) == 1}
    employes = noms_employes(racine, set(uniques), sortie_rel)
    retenus = {a: n for a, n in uniques.items() if a not in employes}
    fichier, groupe, qui = ("NkLegacyNames.h", "NKCore", "Nkentseu") if module is None \
        else (os.path.basename(sortie_rel), module, module)
    lignes = [
        "// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen",
        "/**",
        f" * @file {fichier}",
        " * @author TEUGUIA TADJUIDJE Rodolf Séderis",
        f" * @brief Les anciens noms publics de {qui} (avant les noms en anglais), marqués obsolètes, pour une version.",
        f" * @ingroup {groupe}",
        " *",
        " * Un projet écrit avec les anciens noms inclut cet en-tête EN PREMIER (ou le passe par -include) : il compile",
        " * et chaque ancien nom employé avertit (clang : -Wdeprecated-pragma), le temps de migrer avec l'outil de",
        f" * migration. Aucun code de {qui} ne l'inclut. Couverts : les anciens noms préfixés (Nk, NK_, NKENTSEU_, nk)",
        " * qui n'ont qu'un nouveau nom et ne nomment plus rien dans le moteur ; les autres (sans préfixe, ambigus)",
        " * relèvent de l'outil de migration.",
        " *",
        " * Généré par Tools/EnglishNaming/nk_compat_header.py depuis les tables de renommage : ne pas modifier à la main.",
        f" * {len(retenus)} noms ; écartés : {len(ambigus)} ambigus, {len(uniques) - len(retenus)} encore employés.",
        " */",
        "#pragma once",
        "",
    ]
    for ancien in sorted(retenus):
        lignes.append(f"#define {ancien} {retenus[ancien]}")
    lignes += ["", "#if defined(__clang__)"]
    for ancien in sorted(retenus):
        lignes.append(f'#pragma clang deprecated({ancien}, "ancien nom : {retenus[ancien]}")')
    lignes += [
        "#elif defined(__GNUC__) || defined(_MSC_VER)",
        "// Ni GCC ni MSVC ne marquent une macro obsolète à chaque emploi : un seul avertissement, à l'inclusion.",
        f"#pragma message(\"{fichier} : anciens noms de {qui}, obsolètes ; migrer avec l'outil de migration\")",
        "#endif",
        "",
    ]
    return "\n".join(lignes), retenus, ambigus


def main():
    p = argparse.ArgumentParser(description="En-tête de compatibilité des anciens noms.")
    p.add_argument("--root", default=".")
    p.add_argument("--tables", default=None, help="dossier des tables (défaut : Tools/EnglishNaming)")
    p.add_argument("--out", default=None)
    p.add_argument("--check", action="store_true")
    p.add_argument("--module", default=None,
                   help="en-tête d'un module seul (ex. Noge) : --tables ne doit contenir que ses tables, --out son chemin")
    a = p.parse_args()
    racine = os.path.abspath(a.root)
    base = a.tables or os.path.join(racine, "Tools", "EnglishNaming")
    fichiers = sorted(glob.glob(os.path.join(base, "tables", "rename_*.tsv")) +
                      glob.glob(os.path.join(base, "rename_table*.tsv")))
    # (25/12/2026) Un module qui a son propre en-tête (Noge, Unkeny, au-dessus du noyau) : ses tables n'entrent pas dans
    # NkLegacyNames.h (le noyau ne nomme rien de ces modules), et son en-tête ne prend que ses tables.
    a_part = lambda f, m: os.path.basename(f).startswith(f"rename_{m}.") or os.path.basename(f).startswith(f"rename_{m}_")
    if a.module:
        fichiers = [f for f in fichiers if a_part(f, a.module)]
    else:
        fichiers = [f for f in fichiers if not any(a_part(f, m) for m in MODULES_A_PART)]
    sortie = a.out or os.path.join(racine, SORTIE)
    # Le fichier qui ne compte pas comme un emploi : l'en-tête du noyau dans l'arbre (même si --out écrit ailleurs),
    # ou celui du module.
    sortie_rel = SORTIE
    if a.module:
        try:
            sortie_rel = os.path.relpath(os.path.abspath(sortie), racine).replace("\\", "/")
        except ValueError:   # un autre disque : l'en-tête produit n'est pas dans l'arbre, rien à écarter
            sortie_rel = ""
    texte, retenus, ambigus = construire(racine, fichiers, a.module, sortie_rel)
    if a.check:
        actuel = open(sortie, encoding="utf-8").read() if os.path.isfile(sortie) else ""
        a_jour = actuel == texte
        print(f"NkLegacyNames.h {'à jour' if a_jour else 'PAS à jour'} ({len(retenus)} noms)")
        return 0 if a_jour else 1
    with open(sortie, "w", encoding="utf-8", newline="\n") as f:
        f.write(texte)
    print(f"{sortie} : {len(retenus)} noms, {len(ambigus)} ambigus écartés")
    return 0


if __name__ == "__main__":
    sys.exit(main())
