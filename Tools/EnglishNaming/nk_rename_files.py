# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Renommage REJOUABLE des noms de FICHIERS, d'après la table `file_table.tsv`.

Complément de nk_rename.py, qui renomme les noms du code : ici, un fichier change de
nom (la sortie standard de NKCore est devenue `NkOutput.h`), et toutes les mentions de son chemin suivent
(`#include`, listes des `.jenga`, scripts, commentaires, documents). Comme pour les
noms du code, on ne fusionne pas ce renommage : on REJOUE l'outil sur le code du jour.

Comment il décide : pour un fichier `a/b/c/Nom.h` devenu `a/b/c/Name.h`, il remplace
les suffixes du chemin, du plus long au plus court (`a/b/c/Nom.h`, `b/c/Nom.h`,
`c/Nom.h`, `Nom.h`), chacun par le suffixe correspondant du nouveau chemin. Un suffixe
n'est employé que s'il désigne CE fichier seul dans l'arbre : `tests/test_x.cpp`
présent dans deux modules n'est remplacé que sous sa forme longue (`NKA/tests/...`),
sauf dans la portée (`scope`) donnée par la ligne, un dossier où la forme courte est
sans ambiguïté (le module du fichier). Un suffixe n'est remplacé qu'entre deux bornes
(ni lettre, ni chiffre, ni `_` de part et d'autre). Une mention commence un chemin : jamais
après un `.` ni `->` (`ui.ia.h` est un accès à un membre, pas le fichier `ia.h`). Dans du
code, un nom SANS dossier ne compte que dans une chaîne, un commentaire ou une directive.

Alias (colonne `alias` à `garder`, en-têtes seulement) : l'ancien chemin reste, réduit
à un en-tête qui inclut le nouveau. Les branches qui incluent encore l'ancien nom
compilent toujours ; on retire l'alias quand plus personne ne l'inclut.

Usage :
    python nk_rename_files.py apply <racine_arbre> [--table file_table.tsv]
        [--module NKCore] [--dry-run]
    python nk_rename_files.py check <racine_arbre> [--table ...] [--module ...]

Table (`file_table.tsv`, tabulations, une ligne d'en-tête) :
    module  old_path  new_path  alias  scope  note
  - old_path, new_path : chemins depuis la racine de l'arbre, avec des `/` ;
  - alias : `garder` pour laisser un en-tête de renvoi à l'ancien chemin, sinon vide ;
  - scope : dossier où les formes courtes non uniques sont permises (souvent le module).

Code de sortie : 0 si tout est fait (apply) ou si plus rien ne cite les anciens chemins
(check), 1 sinon.
"""

import argparse
import os
import re
import subprocess
import sys
from collections import namedtuple

_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))

# Fichiers lus pour y chercher les mentions : le code, les constructions, les scripts,
# les documents. Les autres (images, binaires) ne citent pas de chemins à corriger.
_TEXT_EXTENSIONS = (
    ".h", ".hpp", ".hxx", ".inl", ".c", ".cc", ".cpp", ".cxx", ".m", ".mm",
    ".jenga", ".py", ".md", ".txt", ".sh", ".bat", ".ps1", ".json", ".cmake",
)

# Fichiers qui gardent volontairement les anciens noms (les tables elles-mêmes).
_EXEMPT = ("Tools/EnglishNaming/file_table.tsv", "Tools/EnglishNaming/rename_table.tsv")

FileRow = namedtuple("FileRow", "module old_path new_path alias scope note")


def load_table(path, module_filter=None):
    """
    @brief Lit la table des noms de fichiers.
    @param path          Chemin du fichier TSV.
    @param module_filter Si donné, ne garde que les lignes de ce module.
    @return Liste de FileRow.
    """
    rows = []
    with open(path, "r", encoding="utf-8") as handle:
        header = handle.readline()
        if not header.startswith("module"):
            raise ValueError("table sans ligne d'en-tête : " + path)

        for number, line in enumerate(handle, start=2):
            line = line.rstrip("\r\n")
            if not line.strip() or line.startswith("#"):
                continue

            fields = line.split("\t")
            while len(fields) < 6:
                fields.append("")
            row = FileRow(*[field.strip() for field in fields[:6]])

            if not row.old_path or not row.new_path:
                raise ValueError(f"ligne {number} : old_path et new_path sont obligatoires")
            if row.alias not in ("", "garder"):
                raise ValueError(f"ligne {number} : alias vaut « garder » ou rien")
            if row.alias and not row.old_path.endswith((".h", ".hpp", ".inl")):
                raise ValueError(f"ligne {number} : un alias ne se garde que pour un en-tête")

            if module_filter and row.module != module_filter:
                continue
            rows.append(row)
    return rows


def tracked_files(root):
    """
    @brief Fichiers suivis par git dans l'arbre et dans ses sous-modules, chemins avec des `/`.

    `git ls-files` à la racine ne donne d'un sous-module que son dossier : chaque dépôt
    présent sous la racine est donc interrogé à son tour. `Labo/Prive` n'est jamais lu.

    @param root Racine de l'arbre.
    @return Liste des chemins relatifs à la racine.
    """
    output = subprocess.run(["git", "-C", root, "ls-files", "-s", "-z"], capture_output=True, check=True).stdout
    names = []
    seen = set()
    for entry in output.decode("utf-8", "surrogateescape").split("\0"):
        if not entry:
            continue
        info, name = entry.split("\t", 1)
        if name in seen:  # conflit de fusion : une ligne par étage
            continue
        seen.add(name)
        if not info.startswith("160000"):
            names.append(name)
            continue
        inner = os.path.join(root, name)
        if name.startswith("Labo/Prive") or not os.path.exists(os.path.join(inner, ".git")):
            continue
        names.extend(name + "/" + child for child in tracked_files(inner))
    return names


def repository_of(root, path):
    """
    @brief Dépôt (racine ou sous-module) qui possède un fichier, présent ou à créer.
    @param root Racine de l'arbre.
    @param path Chemin depuis la racine, avec des `/`.
    @return Couple (dossier du dépôt depuis la racine, vide pour la racine ; chemin dans ce dépôt).
    """
    parts = path.split("/")
    for k in range(len(parts) - 1, 0, -1):
        prefix = "/".join(parts[:k])
        if os.path.exists(os.path.join(root, prefix, ".git")):
            return prefix, "/".join(parts[k:])
    return "", path


def suffixes(path):
    """
    @brief Suffixes d'un chemin, du plus long au plus court (`a/b/c`, `b/c`, `c`).
    @param path Chemin avec des `/`.
    @return Liste des suffixes.
    """
    parts = path.split("/")
    return ["/".join(parts[k:]) for k in range(len(parts))]


def build_replacements(rows, files):
    """
    @brief Paires (ancien suffixe, nouveau suffixe, portée) employables, plus longues d'abord.
    @param rows  Lignes de la table.
    @param files Fichiers suivis de l'arbre (avant renommage).
    @return Liste de (old, new, scope) ; scope vaut None si le suffixe est unique dans l'arbre.

    Un suffixe est unique s'il ne termine aucun autre fichier suivi. Un suffixe non unique
    n'est gardé que si la ligne donne une portée : il ne sera remplacé que sous ce dossier.
    """
    replacements = []
    for row in rows:
        old_parts, new_parts = suffixes(row.old_path), suffixes(row.new_path)
        depth = min(len(old_parts), len(new_parts))

        for k in range(depth):
            old_suffix = old_parts[len(old_parts) - depth + k]
            new_suffix = new_parts[len(new_parts) - depth + k]
            if old_suffix == new_suffix:
                continue

            others = [name for name in files if name != row.old_path
                      and (name == old_suffix or name.endswith("/" + old_suffix))]
            if not others:
                replacements.append((old_suffix, new_suffix, None))
            elif row.scope:
                replacements.append((old_suffix, new_suffix, row.scope.rstrip("/") + "/"))

    replacements.sort(key=lambda item: len(item[0]), reverse=True)
    return replacements


def bounded(text):
    """
    @brief Expression qui trouve `text` en début de chemin, entre deux bornes (ni lettre, ni
           chiffre, ni `_` ; jamais après `.` ni `->`).
    @param text Suffixe de chemin.
    @return Expression compilée.
    """
    return re.compile(r"(?<![A-Za-z0-9_.])(?<!->)" + re.escape(text) + r"(?![A-Za-z0-9_])")


# Langages où `a.h` peut être un accès à un membre.
_CODE_EXTENSIONS = (".h", ".hpp", ".hxx", ".inl", ".c", ".cc", ".cpp", ".cxx", ".m", ".mm", ".jenga", ".py")


def is_mention(name, match):
    """
    @brief Dit si une occurrence trouvée par `bounded` désigne bien un fichier.

    Un chemin avec un dossier, ou un fichier qui n'est pas du code : toujours. Un nom seul
    dans du code : seulement dans une directive, une chaîne ou un commentaire de la ligne
    (`h = ia.h;` reste un accès à un membre).

    @param name  Fichier où l'occurrence a été trouvée.
    @param match Occurrence.
    @return Vrai s'il faut la traiter comme une mention.
    """
    if "/" in match.group(0) or not name.endswith(_CODE_EXTENSIONS):
        return True
    text = match.string
    line = text[text.rfind("\n", 0, match.start()) + 1:match.start()]
    if "//" in line or "/*" in line or line.lstrip().startswith(("#", "*")) or line.count('"') % 2:
        return True
    return name.endswith((".py", ".jenga")) and ("#" in line or line.count("'") % 2 == 1)


def rewrite_mentions(root, files, replacements, dry_run):
    """
    @brief Remplace les anciens suffixes dans les fichiers texte suivis.
    @param root         Racine de l'arbre.
    @param files        Fichiers suivis (après renommage).
    @param replacements Paires de build_replacements.
    @param dry_run      Si vrai, compte sans écrire.
    @return Dictionnaire fichier -> nombre de remplacements.
    """
    patterns = [(bounded(old), new, scope, old.split("/")[-1].encode("utf-8")) for old, new, scope in replacements]
    counts = {}

    for name in files:
        if not name.endswith(_TEXT_EXTENSIONS) or name in _EXEMPT:
            continue
        path = os.path.join(root, name)
        if not os.path.isfile(path):
            continue

        with open(path, "rb") as handle:
            data = handle.read()
        active = [p for p in patterns if p[3] in data and (p[2] is None or name.startswith(p[2]))]
        if not active:
            continue

        # surrogateescape : un fichier qui n'est pas en UTF-8 garde ses octets tels quels.
        text = data.decode("utf-8", "surrogateescape")
        total = 0
        for pattern, new, _, _ in active:
            found = []

            def replace(match, new=new, found=found):
                if not is_mention(name, match):
                    return match.group(0)
                found.append(match)
                return new

            text = pattern.sub(replace, text)
            total += len(found)

        if total:
            counts[name] = total
            if not dry_run:
                with open(path, "wb") as handle:
                    handle.write(text.encode("utf-8", "surrogateescape"))
    return counts


def include_path(new_path):
    """
    @brief Chemin d'inclusion d'un en-tête : ce qui suit le dernier `src/` (sinon le nom seul).
    @param new_path Nouveau chemin depuis la racine.
    @return Chemin à écrire dans `#include "..."`.
    """
    marker = new_path.rfind("/src/")
    return new_path[marker + 5:] if marker >= 0 else new_path.split("/")[-1]


def write_alias(root, row):
    """
    @brief Écrit l'en-tête de renvoi à l'ancien chemin.
    @param root Racine de l'arbre.
    @param row  Ligne de la table (alias à `garder`).
    """
    target = include_path(row.new_path)
    lines = [
        "// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen",
        f"// Ancien nom de {target}, gardé le temps de la transition vers les noms anglais",
        "// (Tools/EnglishNaming/file_table.tsv). Inclure le nouveau nom ; ce renvoi sera retiré",
        "// quand plus aucun fichier ne l'inclura.",
        "",
        "#pragma once",
        "",
        f'#include "{target}"',
        "",
    ]
    with open(os.path.join(root, row.old_path), "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines))


def command_apply(options):
    """
    @brief Déplace les fichiers de la table (git mv) et corrige les mentions de leurs chemins.
    @param options Arguments de la ligne de commande.
    @return Code de sortie.
    """
    root = os.path.abspath(options.root)
    rows = load_table(options.table, options.module)
    files = tracked_files(root)
    tracked = set(files)

    # Tout vérifier avant de toucher à quoi que ce soit.
    pending = []
    for row in rows:
        old_exists = row.old_path in tracked and os.path.isfile(os.path.join(root, row.old_path))
        new_exists = os.path.exists(os.path.join(root, row.new_path))
        if new_exists and (not old_exists or row.alias):
            print(f"déjà fait : {row.new_path}")
            continue
        if not old_exists:
            print(f"ERREUR : {row.old_path} n'existe pas (ou n'est pas suivi)")
            return 1
        if new_exists:
            print(f"ERREUR : {row.new_path} existe déjà")
            return 1
        if repository_of(root, row.old_path)[0] != repository_of(root, row.new_path)[0]:
            print(f"ERREUR : {row.old_path} et {row.new_path} ne sont pas dans le même dépôt")
            return 1
        pending.append(row)

    replacements = build_replacements(rows, files)

    for row in pending:
        print(f"{'(essai) ' if options.dry_run else ''}git mv {row.old_path} -> {row.new_path}")
        if not options.dry_run:
            # (25/12/2026) Un dossier renommé (Noge : Monde -> World) : git mv ne crée pas le dossier d'arrivée.
            os.makedirs(os.path.dirname(os.path.join(root, row.new_path)) or root, exist_ok=True)
            repository, old_inner = repository_of(root, row.old_path)
            new_inner = repository_of(root, row.new_path)[1]
            subprocess.run(["git", "-C", os.path.join(root, repository), "mv", old_inner, new_inner], check=True)

    after = tracked_files(root) if not options.dry_run else files
    counts = rewrite_mentions(root, after, replacements, options.dry_run)

    for row in pending:
        if row.alias and not options.dry_run:
            write_alias(root, row)
            repository, old_inner = repository_of(root, row.old_path)
            subprocess.run(["git", "-C", os.path.join(root, repository), "add", "--", old_inner], check=True)
            print(f"alias gardé : {row.old_path}")

    for name in sorted(counts):
        print(f"  {counts[name]:4d}  {name}")
    print(f"{len(pending)} fichier(s) déplacé(s), {sum(counts.values())} mention(s) dans {len(counts)} fichier(s)")
    return 0


def command_check(options):
    """
    @brief Vérifie que les nouveaux fichiers existent et que plus rien ne cite les anciens chemins.
    @param options Arguments de la ligne de commande.
    @return Code de sortie (0 si propre).
    """
    root = os.path.abspath(options.root)
    rows = load_table(options.table, options.module)
    files = tracked_files(root)
    problems = 0

    for row in rows:
        if not os.path.isfile(os.path.join(root, row.new_path)):
            print(f"manque : {row.new_path}")
            problems += 1
        if os.path.exists(os.path.join(root, row.old_path)) and not row.alias:
            print(f"encore là : {row.old_path}")
            problems += 1

    # Les formes uniques de l'ancien chemin ne doivent plus apparaître nulle part (sauf
    # dans les alias eux-mêmes et dans les tables). Les anciens fichiers ne comptent plus.
    old_paths = {row.old_path for row in rows}
    alias_paths = {row.old_path for row in rows if row.alias}
    remaining = [name for name in files if name not in old_paths] + [row.new_path for row in rows]
    replacements = build_replacements(rows, remaining)
    patterns = [(bounded(old), scope, old.split("/")[-1].encode("utf-8"), old) for old, _, scope in replacements]

    for name in files:
        if not name.endswith(_TEXT_EXTENSIONS) or name in _EXEMPT or name in alias_paths:
            continue
        path = os.path.join(root, name)
        if not os.path.isfile(path):
            continue
        with open(path, "rb") as handle:
            data = handle.read()
        for pattern, scope, quick, old in patterns:
            if quick in data and (scope is None or name.startswith(scope)):
                for match in pattern.finditer(data.decode("utf-8", "surrogateescape")):
                    if not is_mention(name, match):
                        continue
                    print(f"cite encore {old} : {name}")
                    problems += 1
                    break

    print(f"{problems} problème(s)")
    return 0 if problems == 0 else 1


def main():
    """
    @brief Point d'entrée : sous-commandes apply et check.
    @return Code de sortie.
    """
    parser = argparse.ArgumentParser(description="Renommage rejouable des noms de fichiers.")
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("apply", "check"):
        command = commands.add_parser(name)
        command.add_argument("root", help="racine de l'arbre")
        command.add_argument("--table", default=os.path.join(_TOOL_DIR, "file_table.tsv"))
        command.add_argument("--module", default=None, help="ne traiter que ce module")
        if name == "apply":
            command.add_argument("--dry-run", action="store_true")

    options = parser.parse_args()
    return command_apply(options) if options.command == "apply" else command_check(options)


if __name__ == "__main__":
    sys.exit(main())
