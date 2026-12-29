# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
L'auteur, partout (règle de Rodolf du 24/12/2026 : « met partout comme auteur TEUGUIA TADJUIDJE
Rodolf Sederis le e de sederis cest avec accent »).

Pour chaque fichier maison d'un module (C, C++, en-têtes, Python, jenga, scripts) :
  - une ligne d'auteur qui porte une variante (« Rihen » seul, « TEUGUIA TADJUIDJE Rodolf / Rihen »,
    « Équipe NkEntseu », « nkentseu », « Sederis » sans accent, « TEUGUIA TADJUIDJE Rodolf » sans
    Séderis) reçoit le nom complet ; sa forme reste (`// AUTEUR :`, `@Author`, `Auteur :`), et la
    suite de la ligne aussi (la licence, par exemple) ;
  - un fichier sans ligne d'auteur reçoit en première ligne
    `// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen` (`#` en Python, jenga, shell), après
    le BOM, la ligne `#!` et la déclaration d'encodage s'il y en a.

(24/12, « oui » de Rodolf) Chaque bloc de documentation qui porte `@file` porte aussi, juste après
`@file`, `@author TEUGUIA TADJUIDJE Rodolf Séderis` (une seule fois ; un `@author` déjà là est corrigé,
pas doublé), pour que le nom paraisse dans la doc générée. C'est EN PLUS de la ligne `// AUTEUR :` en
tête : un `@author` dans un bloc ne tient plus lieu de ligne d'auteur.
Jamais dans le code tiers : un fichier sous sdk/, external/, vendor/, third_party/ (et voisins),
ou dont l'en-tête porte une licence étrangère sans le nom de Rihen, ou dont la ligne d'auteur
nomme quelqu'un d'autre, reste tel quel. Un fichier qui n'est pas en UTF-8 valide est refusé :
il n'est pas touché, et l'outil rend 1.

Seuls les commentaires changent : nk_same_objects doit rendre des objets identiques.

Usage :
    nk_author.py <racine> --module NKCore [--check]
    nk_author.py <racine> --path Kernel/System/NKTime [--check]
"""

import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from nk_compile_db import is_private  # noqa: E402

OWN_NAME = "TEUGUIA TADJUIDJE Rodolf Séderis"
FULL_NAME = OWN_NAME + " — Rihen"

_C_EXTENSIONS = (".h", ".hh", ".hpp", ".hxx", ".inl", ".ipp", ".c", ".cc", ".cpp", ".cxx", ".m", ".mm")
_HASH_EXTENSIONS = (".py", ".jenga", ".sh", ".ps1")

# Dossiers de code tiers : leurs auteurs restent.
_THIRD_PARTY_DIRS = {"sdk", "sdks", "external", "externals", "extern", "vendor", "vendors",
                     "third_party", "thirdparty", "third-party", "3rdparty"}
_SKIPPED_DIRS = {".git", "Build", "node_modules", "__pycache__", ".vs"}

# Signes d'une licence étrangère dans l'en-tête d'un fichier.
_FOREIGN_MARKS = ("spdx-license-identifier", "permission is hereby granted", "licensed under the apache",
                  "this software is provided 'as-is'", "this software is provided \"as-is\"",
                  "this is free and unencumbered software", "gnu general public license",
                  "gnu lesser general public license", "copyright (c)", "copyright ©", "all rights reserved",
                  "public domain")
_OWN_MARKS = ("teuguia", "rihen")

# Nombre de lignes du début de fichier où l'on cherche la ligne d'auteur et les licences.
_HEAD_LINES = 80

# Une ligne d'auteur : marque de commentaire (facultative dans un bloc), étiquette, séparateur, nom.
_AUTHOR_LINE = re.compile(
    r"^(?P<lead>[ \t]*(?P<mark>(?://+|#+|\*+|/\*+!?)[ \t]*)?)"
    r"(?P<label>@[Aa]uthor|AUTEUR|Auteur|AUTHOR|Author)\b"
    r"(?P<sep>[ \t]*:[ \t]*|[ \t]+)(?P<name>\S.*?)[ \t]*$")

_OWN_VARIANT = re.compile(r"(?:Rihen|[ÉE]quipe[ \t]+Nk[Ee]ntseu|Nk[Ee]ntseu(?:[ \t]+Team)?)\b", re.IGNORECASE)


def normalize_name(name):
    """
    @brief Le nom d'une ligne d'auteur, ramené au nom complet de Rihen.
    @param name Le texte après l'étiquette (nom, puis éventuellement la licence).
    @return Le texte normalisé, ou None si la ligne nomme quelqu'un d'autre.
    """
    text = re.sub(r"TEUGUIA[ \t]+TADJUIDJE[ \t]+Rodolf[ \t]+S[eéE]deris", OWN_NAME, name, flags=re.IGNORECASE)
    text = re.sub(r"TEUGUIA[ \t]+TADJUIDJE[ \t]+Rodolf[ \t]*/[ \t]*Rihen", FULL_NAME, text)
    text = re.sub(r"TEUGUIA[ \t]+TADJUIDJE[ \t]+Rodolf(?![ \t]+Séderis)", OWN_NAME, text)
    if "TEUGUIA" in text:
        return text
    match = _OWN_VARIANT.match(text)
    if match is None:
        return None
    return FULL_NAME + text[match.end():]


def comment_prefix(path):
    """
    @brief La marque de commentaire d'une ligne pour un fichier.
    @param path Chemin du fichier.
    @return "//" pour le C et le C++, "#" pour Python, jenga et les scripts, None sinon.
    """
    lower = path.lower()
    if lower.endswith(_C_EXTENSIONS):
        return "//"
    if lower.endswith(_HASH_EXTENSIONS):
        return "#"
    return None


def is_third_party_path(relative):
    """
    @brief Dit si un chemin passe par un dossier de code tiers.
    @param relative Chemin relatif à la racine.
    @return true si l'un de ses dossiers est un dossier de code tiers.
    """
    parts = relative.replace("\\", "/").split("/")[:-1]
    return any(part.lower() in _THIRD_PARTY_DIRS for part in parts)


def is_foreign_header(lines):
    """
    @brief Dit si l'en-tête d'un fichier porte une licence étrangère sans le nom de Rihen.
    @param lines Les premières lignes du fichier.
    @return true si une licence étrangère s'y lit et que ni « TEUGUIA » ni « Rihen » n'y figure.
    """
    head = "\n".join(lines).lower()
    if not any(mark in head for mark in _FOREIGN_MARKS):
        return False
    return not any(mark in head for mark in _OWN_MARKS)


# Une ligne de bloc qui porte @file (ou \\file), et la balise d'auteur d'un bloc.
_FILE_TAG = re.compile(r"^(?P<lead>[ \t]*(?:/\*\*|/\*!|\*|///|//!)?[ \t]*)[@\\][Ff]ile\b(?P<gap>[ \t]*)")
_AUTHOR_TAG = re.compile(r"[@\\][Aa]uthor\b")


def file_block_tag(lines):
    """
    @brief Où poser la balise @author du bloc @file, s'il en manque une.
    @param lines Les lignes du fichier (fins de ligne comprises), sans le BOM.
    @return Tuple (indice de la ligne à insérer, texte sans fin de ligne), ou None si le fichier n'a pas
            de bloc @file, si ce bloc a déjà sa balise, ou si le bloc tient sur une ligne.
    """
    for index, line in enumerate(lines[:_HEAD_LINES]):
        raw = line.rstrip("\r\n")
        match = _FILE_TAG.match(raw)
        if match is None:
            continue
        if "*/" in raw[match.end():]:
            return None  # bloc d'une ligne (/** @file x */) : pas de place pour une balise
        if raw.lstrip().startswith(("///", "//!")):
            start = index
            while start > 0 and lines[start - 1].lstrip().startswith(("///", "//!")):
                start -= 1
            end = index
            while end + 1 < len(lines) and lines[end + 1].lstrip().startswith(("///", "//!")):
                end += 1
        else:
            start = index
            while start > 0 and "/*" not in lines[start]:
                start -= 1
            end = index
            while end < len(lines) - 1 and "*/" not in lines[end]:
                end += 1
        if any(_AUTHOR_TAG.search(lines[position]) for position in range(start, end + 1)):
            return None
        lead = match.group("lead")
        opening = lead.strip()
        if opening in ("/**", "/*!"):
            lead = lead.replace(opening, " *", 1)  # /** @file x : la balise va sur une ligne « * »
        width = len("@file") + len(match.group("gap"))
        return index + 1, f"{lead}@author{' ' * max(1, width - len('@author'))}{OWN_NAME}"
    return None


def process(text, prefix):
    """
    @brief Calcule le nouveau contenu d'un fichier maison.
    @param text   Contenu décodé (UTF-8), fins de ligne comprises.
    @param prefix Marque de commentaire du fichier ("//" ou "#").
    @return Tuple (nouveau texte, état) ; état vaut "bon", "normalisé", "complété" ou "tiers".
    """
    bom = "﻿" if text.startswith("﻿") else ""
    body = text[len(bom):]
    lines = body.splitlines(keepends=True)
    head = [line.rstrip("\r\n") for line in lines[:_HEAD_LINES]]

    if is_foreign_header(head):
        return text, "tiers"

    changed = False
    found = False
    head_line = False
    for index, line in enumerate(head):
        match = _AUTHOR_LINE.match(line)
        if match is None:
            continue
        label = match.group("label")
        if not label.startswith("@") and ":" not in match.group("sep"):
            continue
        name = match.group("name")
        if not match.group("mark") and not any(mark in name.lower() for mark in _OWN_MARKS + ("nkentseu",)):
            continue  # hors commentaire, et rien de Rihen : ce n'est pas une ligne d'auteur
        found = True
        mark = (match.group("mark") or "").strip()
        if not label.startswith("@") or mark in ("//", "#"):
            head_line = True  # une ligne d'auteur à part (pas une balise d'un bloc de documentation)
        normalized = normalize_name(name)
        if normalized is None:
            return text, "tiers"  # l'auteur est quelqu'un d'autre
        if normalized != name:
            ending = lines[index][len(line):]
            start = match.start("name")
            lines[index] = line[:start] + normalized + line[match.end("name"):] + ending
            changed = True

    eol = "\r\n" if "\r\n" in body[:4096] else "\n"
    completed = False
    if prefix == "//":
        tag = file_block_tag(lines)
        if tag is not None:
            lines[tag[0]:tag[0]] = [tag[1] + eol]
            completed = True

    if found and head_line:
        if completed:
            return bom + "".join(lines), "complété"
        return (bom + "".join(lines), "normalisé") if changed else (text, "bon")

    # Aucune ligne d'auteur à part : la ligne neuve, en tête (après #! et l'encodage en Python).
    position = 0
    if prefix == "#":
        while position < min(2, len(lines)) and (
                lines[position].startswith("#!") or re.search(r"coding[:=]", lines[position])):
            position += 1
    lines[position:position] = [f"{prefix} AUTEUR : {FULL_NAME}{eol}"]
    return bom + "".join(lines), "complété"


def module_directories(root, module):
    """
    @brief Trouve les dossiers d'un module par son nom (jusqu'à trois niveaux sous la racine) :
           le sien, celui qui porte un projet .jenga, et ses exemples sous Docs/exemples/.
    @param root   Racine de l'arbre.
    @param module Nom du module (NKCore) ou chemin relatif (Kernel/Foundation/NKCore).
    @return Liste de chemins absolus (le dossier du module d'abord).
    """
    if "/" in module or "\\" in module:
        return [os.path.join(root, module)]
    found = []
    for current, dirs, _files in os.walk(root):
        depth = os.path.relpath(current, root).count(os.sep)
        dirs[:] = [name for name in dirs if not is_private(os.path.join(current, name))]
        dirs[:] = [name for name in dirs if name not in _SKIPPED_DIRS and not name.startswith(".")]
        if module in dirs:
            found.append(os.path.join(current, module))
        if depth >= 2:
            dirs[:] = []
    owners = [path for path in found
              if any(name.endswith(".jenga") for name in os.listdir(path))]
    examples = [path for path in found if "/docs/exemples/" in path.replace("\\", "/").lower()]
    if len(owners) != 1:
        raise SystemExit(f"module {module} : {len(owners)} dossier(s) avec un projet .jenga {owners}")
    return owners + [path for path in examples if path not in owners]


def tracked_files(root, directory):
    """
    @brief Les fichiers suivis par git d'un dossier (ou tous ses fichiers hors git).
    @param root      Racine de l'arbre.
    @param directory Dossier du module.
    @return Liste de chemins relatifs à la racine.
    """
    relative = os.path.relpath(directory, root).replace("\\", "/")
    try:
        output = subprocess.run(["git", "-C", root, "ls-files", "-z", "--", relative],
                                capture_output=True, check=True).stdout
        files = [name for name in output.decode("utf-8").split("\0") if name and not is_private(name)]
        if files:
            return files
    except (OSError, subprocess.CalledProcessError):
        pass
    result = []
    for current, dirs, names in os.walk(directory):
        dirs[:] = [name for name in dirs
                   if name not in _SKIPPED_DIRS and not is_private(os.path.join(current, name))]
        if is_private(current):
            continue
        for name in names:
            result.append(os.path.relpath(os.path.join(current, name), root).replace("\\", "/"))
    return result


def main():
    parser = argparse.ArgumentParser(description="L'auteur, partout : TEUGUIA TADJUIDJE Rodolf Séderis.")
    parser.add_argument("tree_root")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--module", help="nom du module (NKCore) ou chemin relatif")
    group.add_argument("--path", help="dossier relatif à la racine")
    parser.add_argument("--check", action="store_true", help="ne rien écrire ; rend 1 s'il reste à faire")
    options = parser.parse_args()

    root = os.path.abspath(options.tree_root)
    directories = module_directories(root, options.module) if options.module else [os.path.join(root, options.path)]
    counts = {"bon": 0, "normalisé": 0, "complété": 0, "tiers": 0, "refusé": 0}
    to_do = []
    files = sorted({relative for directory in directories for relative in tracked_files(root, directory)})
    for relative in files:
        prefix = comment_prefix(relative)
        if prefix is None:
            continue
        if is_third_party_path(relative):
            counts["tiers"] += 1
            continue
        path = os.path.join(root, relative)
        with open(path, "rb") as handle:
            raw = handle.read()
        if not raw.strip():
            continue  # fichier vide : rien à signer
        try:
            text = raw.decode("utf-8")
        except UnicodeDecodeError:
            counts["refusé"] += 1
            print(f"refusé (pas en UTF-8 valide) : {relative}")
            continue
        new_text, state = process(text, prefix)
        counts[state] += 1
        if new_text != text:
            to_do.append((relative, state))
            if not options.check:
                with open(path, "wb") as handle:
                    handle.write(new_text.encode("utf-8"))

    for relative, state in to_do:
        print(f"{state} : {relative}")
    name = options.module or options.path
    verb = "à faire" if options.check else "faits"
    print(f"{name} : {len(to_do)} fichier(s) {verb} ; bons {counts['bon']}, normalisés {counts['normalisé']}, "
          f"complétés {counts['complété']}, tiers {counts['tiers']}, refusés {counts['refusé']}")
    if counts["refusé"] or (options.check and to_do):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
