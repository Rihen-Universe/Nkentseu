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
  - un ancien nom qui a deux nouveaux noms (homonymes de modules différents) : ambigu ; de même (30/12/2026) un ancien
    nom dont la chaîne de renommages finit sur un tel nom (NK_CORDE -> NK_ROPE -> deux noms) ;
  - un ancien nom encore employé dans l'arbre (il nomme autre chose aujourd'hui) : la macro le casserait ;
  - les variables locales, paramètres, espaces de noms (pas publics, ou dangereux).
Les modules privés n'ont pas leurs tables ici : leurs noms n'entrent jamais dans cet en-tête.

L'en-tête du noyau est découpé (29/12/2026, aucun fichier au-dessus de 1 500 lignes) : NkLegacyNames.h garde son nom
et inclut un morceau par module, dans LegacyNames/ à côté de lui. Un module trop gros pour un seul morceau se partage
en « Values » (NK_..., NKENTSEU_... : valeurs et macros) et « Symbols » (Nk..., nk... : types et fonctions).
Un nom présent dans les tables de plusieurs modules va dans le premier par ordre alphabétique.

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
DOSSIER_MORCEAUX = "LegacyNames"   # à côté de l'en-tête du noyau
LIGNES_MAXIMALES = 1500
# (30/12/2026) L'en-tête de chaque fichier produit : un seul bloc Doxygen (§ 4 de CONVENTIONS_CODE.md, décision du
# 29/12/2026), celui que les morceaux suivis portent depuis le commit 123e6e092. Avant, l'outil écrivait encore le
# bloc « // AUTEUR » : chaque régénération défaisait l'en-tête des 41 morceaux.
AUTEUR = "TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech"
COPYRIGHT = "(c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés."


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


def lire_modules(fichiers, retenus):
    """Rend {ancien nom: module} : le premier module, par ordre alphabétique, qui donne ce nouveau nom."""
    modules = {}
    for chemin in fichiers:
        for ligne in open(chemin, encoding="utf-8"):
            if ligne.startswith(("#", "module")):
                continue
            c = ligne.rstrip("\n").split("\t")
            if len(c) < 4 or c[1] in GENRES_EXCLUS:
                continue
            ancien = c[2].split("::")[-1].split("(")[0]
            if ancien in retenus and c[3].strip() == retenus[ancien]:
                modules[ancien] = min(c[0], modules.get(ancien, c[0]))
    return modules


def dossier_des_morceaux(sortie_rel):
    """Le dossier des morceaux d'un en-tête, avec la barre finale."""
    parent = os.path.dirname(sortie_rel)
    return (parent + "/" if parent else "") + DOSSIER_MORCEAUX + "/"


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
        chemin = rel.replace("\\", "/")
        if not rel or chemin == sortie_rel or chemin.startswith(dossier_des_morceaux(SORTIE)) or is_private(rel):
            continue
        try:
            texte = open(os.path.join(racine, rel), encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        vus.update(m for m in mot.findall(hors_code.sub(" ", texte)) if m in candidats)
    return vus


def composer(ancien, directs, ambigus=frozenset()):
    """
    (30/12/2026) Le dernier nom d'une chaîne de renommages. Deux lots successifs ont pu renommer le même nom :
    NK_AR_GRAY8 -> NK_ArImageFormat_Gray_8 (le lot des valeurs), puis NK_ArImageFormat_Gray_8 -> NK_ArImageFormat_Gray8
    (la règle des chiffres collés). Le préprocesseur suivait déjà la chaîne en développant la macro, mais le message
    d'obsolescence de NK_AR_GRAY8 nommait le maillon intermédiaire, qui n'existe plus.
    @param directs {ancien: nouveau} des noms retenus (un seul nouveau nom, plus employés dans l'arbre) : un maillon
                   ambigu ou encore employé n'y est pas, il arrête la chaîne.
    @param ambigus Les noms qui ont plusieurs nouveaux noms (toutes tables). (30/12/2026) Une chaîne qui finit sur l'un
                   d'eux n'a pas de dernier nom : NK_CORDE -> NK_ROPE, puis NK_ROPE -> NK_MaterialP2D_Rope ET
                   NK_PresetP2D_Rope. Garder NK_CORDE -> NK_ROPE menait à un nom qui n'existe plus ; l'ancien nom est
                   donc ambigu lui aussi, et l'outil de migration le traite.
    @return Le dernier maillon ; le nom direct si la chaîne boucle (deux tables qui se contredisent) ; None si la chaîne
            finit sur un nom ambigu.
    """
    vus = {ancien}
    nom = directs[ancien]
    while nom in directs:
        if nom in vus:
            return directs[ancien]
        vus.add(nom)
        nom = directs[nom]
    return None if nom in ambigus else nom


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
    directs = {a: n for a, n in uniques.items() if a not in employes}
    # (30/12/2026) Chaque ancien nom va au DERNIER nom de sa chaîne (voir composer) ; le module se cherche avec le
    # nom direct, celui que la ligne de table porte.
    # (30/12/2026) Une chaîne qui finit sur un nom ambigu (plusieurs nouveaux noms, toutes tables) rend l'ancien nom
    # ambigu : il rejoint les écartés pour ambiguïté (voir composer).
    plusieurs = {a for a, n in noms.items() if len(n) > 1}
    composes = {a: composer(a, directs, plusieurs) for a in directs}
    ambigus = sorted(ambigus + [a for a, n in composes.items() if n is None])
    retenus = {a: n for a, n in composes.items() if n is not None}
    fichier, groupe, qui = ("NkLegacyNames.h", "NKCore", "Nkentseu") if module is None \
        else (os.path.basename(sortie_rel), module, module)
    if module is None:
        textes = decouper(retenus, lire_modules(fichiers_tables, directs), len(ambigus), len(uniques) - len(directs))
        return textes, retenus, ambigus
    lignes = [
        "/**",
        f" * @file {fichier}",
        f" * @brief Les anciens noms publics de {qui} (avant les noms en anglais), marqués obsolètes, pour une version.",
        f" * @ingroup {groupe}",
        " *",
        " *          Un projet écrit avec les anciens noms inclut cet en-tête EN PREMIER (ou le passe par -include) : il compile",
        " *          et chaque ancien nom employé avertit (clang : -Wdeprecated-pragma), le temps de migrer avec l'outil de",
        f" *          migration. Aucun code de {qui} ne l'inclut. Couverts : les anciens noms préfixés (Nk, NK_, NKENTSEU_, nk)",
        " *          qui n'ont qu'un nouveau nom et ne nomment plus rien dans le moteur ; les autres (sans préfixe, ambigus)",
        " *          relèvent de l'outil de migration.",
        " *",
        " *          Généré par Tools/EnglishNaming/nk_compat_header.py depuis les tables de renommage : ne pas modifier à la main.",
        f" *          {len(retenus)} noms ; écartés : {len(ambigus)} ambigus, {len(uniques) - len(directs)} encore employés.",
        f" * @author {AUTEUR}",
        f" * @copyright {COPYRIGHT}",
        " */",
        "#pragma once",
        "",
    ]
    for ancien in sorted(retenus):
        lignes.append(f"#define {ancien} {retenus[ancien]}")
    lignes += ["", "#if defined(__clang__)"]
    for ancien in sorted(retenus):
        lignes.append(f'#pragma clang deprecated({ancien}, "ancien nom, remplacé par {retenus[ancien]}")')
    lignes += [
        "#elif defined(__GNUC__) || defined(_MSC_VER)",
        "// Ni GCC ni MSVC ne marquent une macro obsolète à chaque emploi : un seul avertissement, à l'inclusion.",
        f"#pragma message(\"{fichier} : anciens noms de {qui}, obsolètes ; migrer avec l'outil de migration\")",
        "#endif",
        "",
    ]
    return {fichier: "\n".join(lignes)}, retenus, ambigus


def bloc_des_noms(noms, retenus):
    """Les macros puis leurs marques d'obsolescence, pour les noms donnés (déjà triés)."""
    lignes = [f"#define {ancien} {retenus[ancien]}" for ancien in noms]
    lignes += ["", "#if defined(__clang__)"]
    lignes += [f'#pragma clang deprecated({ancien}, "ancien nom, remplacé par {retenus[ancien]}")' for ancien in noms]
    lignes += ["#endif"]
    return lignes


def morceau(nom, garde, description, noms, retenus):
    """Le texte d'un morceau de l'en-tête du noyau."""
    lignes = [
        "/**",
        f" * @file {nom}",
        f" * @brief {description}",
        " * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :",
        " *          ne pas modifier à la main.",
        f" * @author {AUTEUR}",
        f" * @copyright {COPYRIGHT}",
        " */",
        "",
        "#pragma once",
        "",
        f"#ifndef {garde}",
        f"#define {garde}",
        "",
    ]
    lignes += bloc_des_noms(noms, retenus)
    lignes += ["", f"#endif // {garde}", ""]
    return "\n".join(lignes)


def decouper(retenus, modules, ambigus, employes):
    """
    Rend {chemin relatif au dossier de NkLegacyNames.h: texte} : l'en-tête d'ensemble et ses morceaux.
    @param ambigus  Nombre d'anciens noms écartés parce qu'ambigus.
    @param employes Nombre d'anciens noms écartés parce qu'encore employés.
    """
    par_module = collections.defaultdict(list)
    for ancien in sorted(retenus):
        par_module[modules[ancien]].append(ancien)
    textes, inclusions = {}, []
    for module in sorted(par_module):
        noms = par_module[module]
        parts = [("", noms, f"Les anciens noms publics du module {module}, marqués obsolètes.")]
        # Deux lignes par nom, plus l'en-tête du morceau.
        if 2 * len(noms) + 30 > LIGNES_MAXIMALES:
            valeurs = [n for n in noms if n.startswith(("NK_", "NKENTSEU_"))]
            symboles = [n for n in noms if not n.startswith(("NK_", "NKENTSEU_"))]
            parts = [("Values", valeurs, f"Les anciennes valeurs et macros (NK_...) du module {module}, obsolètes."),
                     ("Symbols", symboles, f"Les anciens types et fonctions (Nk..., nk...) du module {module}, obsolètes.")]
        # Une liste encore trop longue se coupe en tranches numérotées (2, 3...), dans l'ordre alphabétique.
        tranche = (LIGNES_MAXIMALES - 30) // 2
        parts = [(suffixe + (str(i // tranche + 1) if i else ""), liste[i:i + tranche], description)
                 for suffixe, liste, description in parts for i in range(0, len(liste), tranche)]
        for suffixe, liste, description in parts:
            nom = f"NkLegacyNames{module}{suffixe}.h"
            garde = f"__NKENTSEU_NKCORE_{nom[:-2].upper()}_H__"
            textes[f"{DOSSIER_MORCEAUX}/{nom}"] = morceau(nom, garde, description, liste, retenus)
            inclusions.append(f'#include "{DOSSIER_MORCEAUX}/{nom}"')
    garde = "__NKENTSEU_NKCORE_NKLEGACYNAMES_H__"
    lignes = [
        "/**",
        " * @file NkLegacyNames.h",
        " * @brief Les anciens noms publics de Nkentseu (avant les noms en anglais), marqués obsolètes, pour une version.",
        " * @ingroup NKCore",
        " *",
        " *          Un projet écrit avec les anciens noms inclut cet en-tête EN PREMIER (ou le passe par -include) : il compile",
        " *          et chaque ancien nom employé avertit (clang : -Wdeprecated-pragma), le temps de migrer avec l'outil de",
        " *          migration. Aucun code de Nkentseu ne l'inclut. Couverts : les anciens noms préfixés (Nk, NK_, NKENTSEU_, nk)",
        " *          qui n'ont qu'un nouveau nom et ne nomment plus rien dans le moteur ; les autres (sans préfixe, ambigus)",
        " *          relèvent de l'outil de migration. Les noms sont rangés par module dans LegacyNames/.",
        " *",
        " *          Généré par Tools/EnglishNaming/nk_compat_header.py depuis les tables de renommage : ne pas modifier à la main.",
        f" *          {len(retenus)} noms ; écartés : {ambigus} ambigus, {employes} encore employés.",
        f" * @author {AUTEUR}",
        f" * @copyright {COPYRIGHT}",
        " */",
        "",
        "#pragma once",
        "",
        f"#ifndef {garde}",
        f"#define {garde}",
        "",
    ]
    lignes += inclusions
    lignes += [
        "",
        "#if !defined(__clang__) && (defined(__GNUC__) || defined(_MSC_VER))",
        "// Ni GCC ni MSVC ne marquent une macro obsolète à chaque emploi : un seul avertissement, à l'inclusion.",
        "#pragma message(\"NkLegacyNames.h : anciens noms de Nkentseu, obsolètes ; migrer avec l'outil de migration\")",
        "#endif",
        "",
        f"#endif // {garde}",
        "",
    ]
    textes["NkLegacyNames.h"] = "\n".join(lignes)
    return textes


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
    textes, retenus, ambigus = construire(racine, fichiers, a.module, sortie_rel)
    # La clé de l'en-tête d'ensemble est son nom ; --out peut lui en donner un autre.
    ensemble = "NkLegacyNames.h" if a.module is None else next(iter(textes))
    chemins = {rel: sortie if rel == ensemble else os.path.join(os.path.dirname(sortie), rel) for rel in textes}
    morceaux = os.path.join(os.path.dirname(sortie), DOSSIER_MORCEAUX)
    perimes = []
    if a.module is None and os.path.isdir(morceaux):
        perimes = sorted(n for n in os.listdir(morceaux) if f"{DOSSIER_MORCEAUX}/{n}" not in textes)
    for nom in perimes:
        print(f"morceau qui n'est plus produit, à retirer : {DOSSIER_MORCEAUX}/{nom}")
    if a.check:
        a_jour = not perimes and all(
            os.path.isfile(c) and open(c, encoding="utf-8").read() == textes[rel] for rel, c in chemins.items())
        print(f"NkLegacyNames.h {'à jour' if a_jour else 'PAS à jour'} ({len(retenus)} noms)")
        return 0 if a_jour else 1
    for rel, chemin in chemins.items():
        os.makedirs(os.path.dirname(chemin) or ".", exist_ok=True)
        with open(chemin, "w", encoding="utf-8", newline="\n") as f:
            f.write(textes[rel])
    print(f"{sortie} : {len(retenus)} noms, {len(ambigus)} ambigus écartés")
    return 0


if __name__ == "__main__":
    sys.exit(main())
