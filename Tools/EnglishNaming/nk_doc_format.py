# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Le format de la documentation d'un module (règle de Rodolf du 25/11, rappelée le 24/12) :
contrôle, puis squelettes à compléter.

Règle : au-dessus de chaque symbole public d'un en-tête, un bloc Javadoc
`/** @brief ... @param <nom> ... @return ... */`. Chaque paramètre nommé a son `@param`, avec
son nom exact. Chaque fonction qui rend une valeur a son `@return`. Les `///` en texte libre
ne suffisent pas. Les explications longues vont dans `Docs/`, et les exemples dans des
fichiers compilés.

Usage (Python de MSYS2) :
    python nk_doc_format.py check <racine> <dossier_module> [--report <tsv>]
        [--db ...] [--db-root ...] [--header-include <dossier>]
    python nk_doc_format.py skeleton <racine> <dossier_module> [--only <fichier relatif>] [--dry-run]

`check` rend 0 si tout est conforme, 1 sinon. Il sert de garde à la fusion. Les en-têtes sans
bloc de fichier (`@file` ou `@brief` en tête) sont comptés sans faire échouer.
`skeleton` réécrit les blocs fautifs au format :
  - `///` devient `/** */` ;
  - `@brief` est posé sur la première phrase ;
  - chaque `@param` ou `@return` qui manque est ajouté avec le texte `À ÉCRIRE`.
`check` refuse `À ÉCRIRE` : le texte s'écrit à la main, relu contre le code. Un symbole sans
aucun commentaire reçoit un bloc entier `À ÉCRIRE`.
"""

import argparse
import os
import re
import sys

import clang.cindex as cindex

import nk_clang
import nk_survey
from nk_compile_db import CompileDatabase, normalize_path


PLACEHOLDER = "À ÉCRIRE"

_FUNCTION_KINDS = (cindex.CursorKind.FUNCTION_DECL, cindex.CursorKind.CXX_METHOD,
                   cindex.CursorKind.CONSTRUCTOR, cindex.CursorKind.DESTRUCTOR,
                   cindex.CursorKind.FUNCTION_TEMPLATE, cindex.CursorKind.CONVERSION_FUNCTION)
_NO_RETURN_KINDS = (cindex.CursorKind.CONSTRUCTOR, cindex.CursorKind.DESTRUCTOR)

_PARAM_PATTERN = re.compile(r"[@\\]param(?:\[[a-z, ]*\])?\s+([A-Za-z_][A-Za-z0-9_]*)")
_RETURN_PATTERN = re.compile(r"[@\\](?:returns?|retval)\b")
_BRIEF_PATTERN = re.compile(r"[@\\]brief\b")
_FILE_PATTERN = re.compile(r"[@\\](?:file|brief)\b", re.IGNORECASE)

_LINES = {}


def file_lines(path):
    """
    @brief Lignes d'un fichier (sans fin de ligne), lues une fois.
    @param path Chemin du fichier.
    @return Liste de chaînes.
    """
    if path not in _LINES:
        with open(path, encoding="utf-8", errors="replace", newline="") as handle:
            _LINES[path] = handle.read().split("\n")
    return _LINES[path]


def comment_above(lines, first_line):
    """
    @brief Trouve le commentaire de documentation qui précède une déclaration.

    Les lignes vides et les directives du préprocesseur entre les deux sont sautées, comme
    le fait Doxygen.

    @param lines      Lignes du fichier.
    @param first_line Première ligne de la déclaration (base 1).
    @return Tuple (style, début, fin) en base 0, style "javadoc" ou "triple" ; None s'il n'y en a pas.
    """
    index = first_line - 2
    while index >= 0 and (not lines[index].strip() or lines[index].strip().startswith("#")):
        index -= 1
    if index < 0:
        return None

    text = lines[index].rstrip("\r").strip()
    if text.startswith(("///", "//!")) and not text.startswith(("///<", "//!<")):
        end = index
        while index - 1 >= 0 and lines[index - 1].strip().startswith(("///", "//!")):
            index -= 1
        return ("triple", index, end)

    if text.endswith("*/"):
        end = index
        while index >= 0 and "/*" not in lines[index]:
            index -= 1
        if index >= 0 and ("/**" in lines[index] or "/*!" in lines[index]) and "/**<" not in lines[index]:
            return ("javadoc", index, end)
    return None


def parameter_names(cursor):
    """
    @brief Noms des paramètres d'une fonction, dans l'ordre ; les paramètres sans nom sont omis.
    @param cursor Curseur de la fonction.
    @return Liste de noms.
    """
    return [child.spelling for child in cursor.get_children()
            if child.kind == cindex.CursorKind.PARM_DECL and child.spelling]


def returns_value(cursor):
    """
    @brief Vrai si la fonction rend une valeur (il lui faut alors un `@return`).
    @param cursor Curseur de la fonction.
    @return Booléen ; faux aussi quand le type rendu est inconnu.
    """
    if cursor.kind in _NO_RETURN_KINDS:
        return False
    result = cursor.result_type
    if result.kind == cindex.TypeKind.INVALID:
        result = cursor.type.get_result()
    return result.kind not in (cindex.TypeKind.INVALID, cindex.TypeKind.VOID)


# (24/12, règle de Rodolf) Chaque bloc nomme son symbole : `@class`, `@struct`, `@union`, `@enum`,
# `@fn <nom>`, `@typedef`, `@def`, `@var`. Jenga docs api lit ces balises comme une annonce, sans
# toucher au résumé ni à l'empreinte des traductions.
_NAME_TAG = re.compile(r"[@\\](class|struct|union|enum|fn|typedef|def|var)\b[ \t]*([^\r\n]*)")


def record_keyword(cursor):
    """
    @brief Le mot clé d'un type composé tel qu'il est écrit (`struct` d'un gabarit de structure).
    @param cursor Curseur du type.
    @return "class", "struct", "union" ou None.
    """
    for token in cursor.get_tokens():
        if token.spelling in ("class", "struct", "union"):
            return token.spelling
        if token.spelling == cursor.spelling:
            break
    return None


def _is_anonymous(cursor):
    """
    @brief Dit si une déclaration est anonyme (structure, union ou énumération sans nom).
    @param cursor Curseur de la déclaration.
    @return true si libclang l'épelle « (anonymous ... at ...) » ou « (unnamed ... at ...) ».
    @note On lit l'épellation et non cursor.is_anonymous() : selon la version de libclang, celle-ci dit aussi
          anonyme une `typedef struct { } NkFoo;` dont l'épellation est NkFoo, qui garde sa balise `@struct NkFoo`.
    """
    spelling = cursor.spelling or ""
    return spelling.startswith("(anonymous ") or spelling.startswith("(unnamed ")


def expected_name_tag(cursor):
    """
    @brief La balise qui nomme une déclaration, et le nom qu'elle porte.
    @param cursor Curseur de la déclaration.
    @return Tuple (balise sans @, nom), ou None pour un genre sans balise.
    """
    if cursor.kind in _FUNCTION_KINDS:
        return "fn", cursor.spelling
    kind = nk_clang.kind_name(cursor)
    # (25/12/2026) Un symbole ANONYME (`union { ... };` dans une structure, `enum { ... }`) n'a pas de nom à écrire :
    # libclang l'épelle « (anonymous union at C:/.../Fichier.h:232:4) ». Avant, names posait cette épellation (un
    # chemin absolu dans le code) et check --names la refusait toujours (« @union faux », NKSL 311/313). Son bloc
    # garde son @brief ; aucune balise de nom n'est posée ni exigée.
    if _is_anonymous(cursor):
        return None
    if kind in ("class", "struct", "union"):
        return record_keyword(cursor) or kind, cursor.spelling
    tags = {"enum": "enum", "typedef": "typedef", "macro": "def", "variable": "var"}
    if kind in tags:
        return tags[kind], cursor.spelling
    return None


def _tag_names(tag, argument, name):
    """
    @brief Dit si l'argument d'une balise désigne bien le nom attendu.
    @param tag      Balise (fn, class...).
    @param argument Texte qui suit la balise sur sa ligne.
    @param name     Nom de la déclaration.
    @return true si la balise nomme la déclaration.
    """
    argument = re.sub(r"\s*\*/\s*$", "", argument).strip()
    if tag == "fn":
        # `@fn Clear`, `@fn void Clear()`, `@fn NkVec::Clear(int)` ; `operator==` et `~NkFoo` aussi.
        return re.search(r"(?:^|[\s:*&])" + re.escape(name) + r"\s*(?:\(|$)", argument) is not None
    first = argument.split()[0] if argument.split() else ""
    return re.sub(r"<.*$", "", first).split("::")[-1] == name


def name_tag_fault(cursor, text):
    """
    @brief La faute de la balise qui nomme le symbole, s'il y en a une.
    @param cursor Curseur de la déclaration.
    @param text   Texte du bloc de documentation.
    @return "sans @<balise>", "@<balise> faux : <texte>", ou None.
    """
    expected = expected_name_tag(cursor)
    if expected is None:
        return None
    tag, name = expected
    family = {"class", "struct"} if tag in ("class", "struct") else {tag}
    found = [(found_tag, argument) for found_tag, argument in _NAME_TAG.findall(text) if found_tag in family]
    if not found:
        return "sans @" + tag
    if any(_tag_names(tag, argument, name) for _found_tag, argument in found):
        return None
    return f"@{found[0][0]} faux : {found[0][1].strip()}"


def inspect(cursor, lines, require_names=False):
    """
    @brief Les fautes de format d'une déclaration publique.
    @param cursor Curseur de la déclaration.
    @param lines  Lignes de son fichier.
    @param require_names Vrai pour exiger aussi la balise qui nomme le symbole (`@fn <nom>`...).
    @return Tuple (liste de fautes, bloc trouvé ou None, paramètres manquants, @return manquant).
    """
    # Une fonction `= default` n'a rien à décrire de plus que son @brief.
    defaulted = cursor.kind in (cindex.CursorKind.CXX_METHOD, cindex.CursorKind.CONSTRUCTOR) and cursor.is_default_method()
    block = comment_above(lines, cursor.extent.start.line)
    if block is None:
        end_index = cursor.extent.end.line - 1
        tail = lines[end_index][cursor.extent.end.column - 1:] if 0 <= end_index < len(lines) else ""
        # Une ligne courte en fin de déclaration (`///< Copie (par défaut)`) suffit à un alias de
        # type et à une fonction `= default`.
        if defaulted or cursor.kind in (cindex.CursorKind.TYPEDEF_DECL, cindex.CursorKind.TYPE_ALIAS_DECL):
            if "///<" in tail or "/**<" in tail or "//!<" in tail:
                return [], None, [], False
        is_function = cursor.kind in _FUNCTION_KINDS and not defaulted
        return ["absente"], None, parameter_names(cursor) if is_function else [], \
            is_function and returns_value(cursor)

    style, start, end = block
    text = "\n".join(lines[start:end + 1])
    faults = []
    if style == "triple":
        faults.append("style ///")
    if not _BRIEF_PATTERN.search(text):
        faults.append("sans @brief")
    if PLACEHOLDER in text:
        faults.append("texte à écrire")

    missing = []
    missing_return = False
    if cursor.kind in _FUNCTION_KINDS and not defaulted:
        documented = set(_PARAM_PATTERN.findall(text))
        names = parameter_names(cursor)
        missing = [name for name in names if name not in documented]
        for name in missing:
            faults.append("@param manquant : " + name)
        for name in sorted(documented - set(names)):
            faults.append("@param inconnu : " + name)
        if returns_value(cursor) and not _RETURN_PATTERN.search(text):
            missing_return = True
            faults.append("@return manquant")
    if require_names:
        fault = name_tag_fault(cursor, text)
        if fault is not None:
            faults.append(fault)
    return faults, block, missing, missing_return


def collect(options):
    """
    @brief Analyse le module et rend ses déclarations publiques, une fois chacune.
    @param options Options de la ligne de commande.
    @return Tuple (dictionnaire (fichier, ligne) -> curseur, liste des analyses en erreur).
    """
    tree_root = os.path.abspath(options.tree_root)
    module_dir = os.path.join(tree_root, options.module_dir)
    db_path = options.db or os.path.join(tree_root, "Build", "compile_commands.json")
    database = CompileDatabase(db_path, options.db_root or tree_root, tree_root)

    found = {}
    failures = []
    visited = set()

    def harvest(unit):
        for cursor in nk_clang.module_cursors(unit, module_dir):
            file_key = nk_clang.location_file(cursor)
            if not file_key or not nk_clang.is_under(file_key, module_dir):
                continue
            visited.add(file_key)
            # (24/12) Les tests (entrées écrites à la main, fichiers générés par `jenga reflet`)
            # ne sont pas l'interface publique : comme pour les blocs de fichier.
            if "/tests/" in file_key.replace("\\", "/").lower() or out_of_build(file_key):
                continue
            kind = nk_clang.kind_name(cursor)
            if kind is None or not cursor.spelling or not nk_survey.is_public_api(cursor, kind):
                continue
            # Un type se documente à sa DÉFINITION, même si une déclaration anticipée (`class
            # NkVehicle;`, `class NkVehicle *` dans un autre en-tête) le précède ; la déclaration
            # anticipée elle-même ne se documente pas.
            if kind in ("class", "struct", "union", "enum"):
                if not cursor.is_definition():
                    continue
                found.setdefault((cursor.location.file.name, cursor.location.line), cursor)
                continue
            # Une définition hors de la classe reprend la documentation de sa déclaration.
            canonical = cursor.canonical
            if canonical is not None and canonical.location.file is not None and (
                    canonical.location.line != cursor.location.line
                    or normalize_path(canonical.location.file.name) != normalize_path(cursor.location.file.name)):
                continue
            found.setdefault((cursor.location.file.name, cursor.location.line), cursor)

    for source in database.files_under(module_dir):
        if not os.path.exists(source):
            continue  # renommé depuis l'écriture de la base (table des fichiers)
        try:
            unit, errors = nk_clang.parse(source, database.arguments_for(source))
        except cindex.TranslationUnitLoadError:
            failures.append((source, ["analyse impossible"]))
            continue
        if errors:
            failures.append((source, errors[:1]))
        harvest(unit)

    for header in nk_clang.source_files(module_dir):
        if normalize_path(header) in visited or header.lower().endswith((".cpp", ".cc", ".cxx")):
            continue
        if out_of_build(header):
            continue
        arguments = database.arguments_near(header)
        if arguments is None:
            failures.append((header, ["aucun réglage de compilation proche"]))
            continue
        arguments = list(arguments) + ["-I" + os.path.join(tree_root, extra) for extra in options.header_include]
        try:
            unit, errors = nk_clang.parse(header, arguments, header=True)
        except cindex.TranslationUnitLoadError:
            failures.append((header, ["analyse impossible"]))
            continue
        if errors:
            failures.append((header, errors[:1]))
        harvest(unit)
    return found, failures


# Dossiers rangés exprès hors construction (voir le LISEZMOI du module) : aucun réglage de
# compilation ne les analyse, et ils ne font pas partie de l'interface publique.
_OUT_OF_BUILD_DIRS = ("/hors_service/", "/third_party/", "/thirdparty/", "/third-party/", "/3rdparty/", "/vendor/")


def out_of_build(path):
    """
    @brief Dit si un fichier vit dans un dossier rangé hors construction.
    @param path Chemin du fichier.
    @return true si le chemin passe par un dossier de _OUT_OF_BUILD_DIRS.
    """
    normalized = path.replace("\\", "/").lower()
    return any(part in normalized for part in _OUT_OF_BUILD_DIRS) or generated_third_party(path)


# (24/12, arbitrage du coordinateur) En-têtes produits par un générateur tiers : ni écrits ni
# documentés chez nous (xdg-shell et xdg-decoration de wayland-scanner, dans NKWindow).
_GENERATED_MARKS = re.compile(r"Generated by wayland-scanner")
_generated_cache = {}


def generated_third_party(path):
    """
    @brief Dit si un fichier a été produit par un générateur tiers (marque dans ses 30 premières lignes).
    @param path Chemin du fichier.
    @return true pour un fichier généré par un outil tiers.
    """
    key = path.replace("\\", "/").lower()
    if key not in _generated_cache:
        try:
            with open(path, "r", encoding="utf-8", errors="replace") as handle:
                head = "".join(handle.readline() for _ in range(30))
        except OSError:
            head = ""
        _generated_cache[key] = bool(_GENERATED_MARKS.search(head))
    return _generated_cache[key]


def headers_without_file_block(module_dir):
    """
    @brief Les en-têtes du module sans bloc de fichier (`@file` ou `@brief` dans les 40 premières lignes).
    @param module_dir Dossier du module.
    @return Liste de chemins.
    """
    result = []
    for path in nk_clang.source_files(module_dir):
        normalized = path.replace("\\", "/")
        if "/pch/" in normalized or "/tests/" in normalized or out_of_build(path):
            continue
        if path.lower().endswith((".h", ".hpp", ".inl")):
            head = "\n".join(file_lines(path)[:40])
            if not _FILE_PATTERN.search(head):
                result.append(path)
    return result


def javadoc_lines(indent, body, missing, missing_return):
    """
    @brief Construit un bloc Javadoc à partir du texte d'un commentaire.
    @param indent         Indentation du bloc.
    @param body           Lignes de texte du commentaire, sans leurs marques.
    @param missing        Paramètres à ajouter.
    @param missing_return Vrai s'il faut ajouter `@return`.
    @return Lignes du bloc.
    """
    while body and not body[0].strip():
        body.pop(0)
    while body and not body[-1].strip():
        body.pop()
    if not body:
        body = ["@brief " + PLACEHOLDER]
    elif not any(_BRIEF_PATTERN.search(line) for line in body):
        body[0] = "@brief " + body[0].lstrip()
    out = [indent + "/**"]
    for line in body:
        out.append(indent + (" * " + line if line.strip() else " *"))
    for name in missing:
        out.append(indent + " * @param " + name + " " + PLACEHOLDER)
    if missing_return:
        out.append(indent + " * @return " + PLACEHOLDER)
    out.append(indent + " */")
    return out


def strip_marks(lines, style):
    """
    @brief Le texte d'un commentaire, sans `///`, `/**`, `*/` ni les `*` de début de ligne.
    @param lines Lignes du commentaire.
    @param style "triple" ou "javadoc".
    @return Lignes de texte.
    """
    body = []
    for raw in lines:
        line = raw.rstrip("\r").strip()
        if style == "triple":
            line = re.sub(r"^//[/!]\s?", "", line)
        else:
            line = re.sub(r"^/\*[*!]\s?", "", line)
            line = re.sub(r"\s*\*/$", "", line)
            line = re.sub(r"^\*\s?", "", line)
        body.append(line.rstrip())
    return body


def insert_name_tags(options, tree_root, found):
    """
    @brief Passe « names » : pose dans chaque bloc Javadoc la balise qui nomme son symbole
           (`@class NkVector`, `@fn Clear`...), en première ligne du bloc.

    Un bloc ouvert par `/**` seul reçoit une ligne de plus ; un bloc d'une ligne ou dont la
    première ligne porte déjà du texte est réécrit sur plusieurs lignes. Une balise qui nomme
    autre chose n'est pas corrigée : elle est signalée, à reprendre à la main.

    @param options   Options de la ligne de commande (--only, --dry-run).
    @param tree_root Racine de l'arbre.
    @param found     Déclarations publiques : (fichier, ligne) -> curseur.
    @return 0.
    """
    by_file = {}
    wrong = []
    for (path, line), cursor in sorted(found.items()):
        lines = file_lines(path)
        block = comment_above(lines, cursor.extent.start.line)
        if block is None or block[0] != "javadoc":
            continue
        text = "\n".join(lines[block[1]:block[2] + 1])
        fault = name_tag_fault(cursor, text)
        if fault is None:
            continue
        relative = os.path.relpath(path, tree_root).replace("\\", "/")
        if not fault.startswith("sans @"):
            wrong.append(f"{relative}:{line}\t{nk_clang.qualified_name(cursor)}\t{fault}")
            continue
        tag, name = expected_name_tag(cursor)
        by_file.setdefault(path, {})[(block[1], block[2])] = f"@{tag} {name}"

    changed = 0
    for path, blocks in by_file.items():
        relative = os.path.relpath(path, tree_root).replace("\\", "/")
        if options.only and relative != options.only.replace("\\", "/"):
            continue
        lines = list(file_lines(path))
        crlf = any(line.endswith("\r") for line in lines)
        eol = "\r" if crlf else ""
        # De bas en haut, pour que les numéros de ligne des blocs plus hauts restent justes.
        for (start, end), tag_line in sorted(blocks.items(), key=lambda item: -item[0][0]):
            indent = re.match(r"\s*", lines[start]).group(0)
            opening = lines[start].rstrip("\r").strip()
            if opening in ("/**", "/*!") and end > start:
                lines[start + 1:start + 1] = [indent + " * " + tag_line + eol]
            else:
                body = strip_marks(lines[start:end + 1], "javadoc")
                new = javadoc_lines(indent, [tag_line] + body, [], False)
                lines[start:end + 1] = [text + eol for text in new]
            changed += 1
        if not options.dry_run:
            with open(path, "w", encoding="utf-8", newline="") as handle:
                handle.write("\n".join(lines))
    for row in wrong:
        print("  À REPRENDRE " + row)
    print(f"{changed} balise(s) {'à poser' if options.dry_run else 'posées'} ; {len(wrong)} balise(s) qui nomment "
          f"autre chose, à reprendre à la main ; puis check --names.")
    return 0


def main():
    parser = argparse.ArgumentParser(description="Format de la documentation d'un module.")
    parser.add_argument("mode", choices=("check", "skeleton", "names"))
    parser.add_argument("tree_root")
    parser.add_argument("module_dir")
    parser.add_argument("--db", default=None)
    parser.add_argument("--db-root", default=None)
    parser.add_argument("--header-include", action="append", default=[])
    parser.add_argument("--report", default=None, help="check : liste des fautes (tsv)")
    parser.add_argument("--only", default=None, help="skeleton : un seul fichier (relatif à la racine)")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--names", action="store_true",
                        help="check : exiger aussi la balise qui nomme le symbole (@class, @fn <nom>...)")
    options = parser.parse_args()

    tree_root = os.path.abspath(options.tree_root)
    found, failures = collect(options)

    if options.mode == "names":
        return insert_name_tags(options, tree_root, found)

    by_file = {}
    faulty = 0
    counts = {}
    rows = []
    for (path, line), cursor in sorted(found.items()):
        lines = file_lines(path)
        faults, block, missing, missing_return = inspect(cursor, lines, options.names)
        if not faults:
            continue
        faulty += 1
        for fault in faults:
            key = fault.split(" : ")[0]
            counts[key] = counts.get(key, 0) + 1
        relative = os.path.relpath(path, tree_root).replace("\\", "/")
        rows.append(f"{relative}:{line}\t{nk_clang.qualified_name(cursor)}\t{' ; '.join(faults)}")
        by_file.setdefault(path, []).append((cursor, block, missing, missing_return))

    module_dir = os.path.join(tree_root, options.module_dir)
    no_file_block = headers_without_file_block(module_dir)

    if options.mode == "check":
        if options.report:
            with open(options.report, "w", encoding="utf-8") as handle:
                handle.write("location\tqualified_name\tfaults\n")
                handle.write("\n".join(rows) + ("\n" if rows else ""))
                for path in no_file_block:
                    handle.write(os.path.relpath(path, tree_root).replace("\\", "/") + ":1\t(fichier)\tsans @file\n")
        detail = ", ".join(f"{key} {value}" for key, value in sorted(counts.items(), key=lambda kv: -kv[1]))
        print(f"{os.path.basename(os.path.normpath(module_dir))} : {len(found) - faulty}/{len(found)} déclarations "
              f"publiques au format ; en-têtes sans bloc de fichier : {len(no_file_block)} ; "
              f"analyses en erreur : {len(failures)}" + (f" ; fautes : {detail}" if detail else ""))
        for source, errors in failures[:5]:
            print(f"  ERREUR {source} : {errors[0]}")
        # Le bloc de fichier est signalé sans bloquer : le modèle (NKPlatform) ne l'a pas partout.
        return 0 if faulty == 0 and not failures else 1

    # skeleton : de bas en haut dans chaque fichier, pour que les numéros de ligne restent justes.
    changed = 0
    for path, items in by_file.items():
        relative = os.path.relpath(path, tree_root).replace("\\", "/")
        if options.only and relative != options.only.replace("\\", "/"):
            continue
        lines = list(file_lines(path))
        crlf = any(line.endswith("\r") for line in lines)
        done = set()
        for cursor, block, missing, missing_return in sorted(items, key=lambda item: -item[0].extent.start.line):
            if block is None:
                first = cursor.extent.start.line - 1
                indent = re.match(r"\s*", lines[first]).group(0)
                new = javadoc_lines(indent, [], missing, missing_return)
                lines[first:first] = [text + ("\r" if crlf else "") for text in new]
                changed += 1
                continue
            style, start, end = block
            if (start, end) in done:
                continue
            done.add((start, end))
            indent = re.match(r"\s*", lines[start]).group(0)
            body = strip_marks(lines[start:end + 1], style)
            new = javadoc_lines(indent, body, missing, missing_return)
            if [text.rstrip("\r") for text in lines[start:end + 1]] != new:
                lines[start:end + 1] = [text + ("\r" if crlf else "") for text in new]
                changed += 1
        if not options.dry_run:
            with open(path, "w", encoding="utf-8", newline="") as handle:
                handle.write("\n".join(lines))
    print(f"{changed} bloc(s) {'à réécrire' if options.dry_run else 'réécrits'} ; "
          f"complète chaque « {PLACEHOLDER} » à la main, relu contre le code, puis lance check.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
