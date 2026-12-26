# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Inventaire des noms déclarés dans un module, pour préparer la table de correspondance.

Usage (depuis n'importe où, avec le Python de MSYS2) :
    python nk_survey.py <racine_arbre> <dossier_module> <dossier_sortie>
        [--db <compile_commands.json>] [--db-root <racine_qui_a_ecrit_la_base>]

Produit dans <dossier_sortie> :
  - `<module>_declarations.tsv` : nom qualifié, genre, fichier:ligne, une ligne par
    déclaration du module ;
  - `<module>_words.tsv` : chaque mot rencontré dans les noms (découpage en casse
    chameau et sur `_`), son nombre d'apparitions, des exemples, et la marque `FR`
    s'il figure dans `french_words.txt`.

Le découpage en mots sert à repérer d'un coup d'œil les noms français : la liste des
mots d'un module est cent fois plus courte que la liste de ses noms.
"""

import argparse
import os
import re
import sys

import clang.cindex as cindex

import nk_clang
from nk_compile_db import CompileDatabase, normalize_path


_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))

# Coupe un nom en mots : `NkFileReader` -> Nk, File, Reader ; `GPUBuffer` -> GPU, Buffer.
_WORD_PATTERN = re.compile(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|[0-9]+")


def load_french_words():
    """
    @brief Lit la liste des mots français connus (un par ligne, `#` pour commenter).
    @return Ensemble de mots en minuscules.
    """
    path = os.path.join(_TOOL_DIR, "french_words.txt")
    words = set()
    if not os.path.exists(path):
        return words
    with open(path, "r", encoding="utf-8") as handle:
        for line in handle:
            word = line.split("#", 1)[0].strip().lower()
            if word:
                words.add(word)
    return words


def split_words(identifier):
    """
    @brief Découpe un identifiant en mots en minuscules.

    Les préfixes de convention ne sont pas des mots : `m` d'un membre (`mSize`),
    `Nk`/`NK` du projet.

    @param identifier Nom tel qu'il est écrit dans le code.
    @return Liste de mots en minuscules.
    """
    if len(identifier) > 1 and identifier[0] == "m" and identifier[1].isupper():
        identifier = identifier[1:]

    words = []
    for chunk in identifier.split("_"):
        for word in _WORD_PATTERN.findall(chunk):
            lowered = word.lower()
            if lowered in ("nk", "nkentseu"):
                continue
            words.append(lowered)
    return words


# Genres dont la documentation est attendue quand ils sont publics dans un en-tête.
_DOCUMENTED_KINDS = {"class", "struct", "union", "enum", "function", "method", "typedef"}

# Lignes d'un fichier source, lues une fois (voir _documented_across_directives).
_FILE_LINES = {}


def _is_template_specialization(cursor):
    """
    @brief Vrai si le curseur est une spécialisation, partielle ou complète, d'un modèle de classe.
    @param cursor Curseur (ou None).
    @return Booléen. Une spécialisation complète se reconnaît à son nom affiché, qui porte
            les arguments du modèle (`NkIsIntegralBase<int>`).
    """
    if cursor is None:
        return False
    if cursor.kind == cindex.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION:
        return True
    return (cursor.kind in (cindex.CursorKind.STRUCT_DECL, cindex.CursorKind.CLASS_DECL,
                            cindex.CursorKind.UNION_DECL)
            and "<" in (cursor.displayname or ""))


def _file_lines(path):
    """
    @brief Lignes d'un fichier source, lues une fois et gardées.
    @param path Chemin du fichier.
    @return Liste des lignes (vide si le fichier est illisible).
    """
    if path not in _FILE_LINES:
        try:
            with open(path, encoding="utf-8", errors="replace") as handle:
                _FILE_LINES[path] = handle.read().splitlines()
        except OSError:
            _FILE_LINES[path] = []
    return _FILE_LINES[path]


def _starts_with_friend(cursor):
    """
    @brief Vrai si la ligne de la déclaration porte le mot `friend` avant son nom.
    @param cursor Curseur d'une classe ou d'une structure.
    @return Booléen.
    """
    lines = _file_lines(cursor.location.file.name)
    index = cursor.location.line - 1
    if not 0 <= index < len(lines):
        return False
    before_name = lines[index][:max(cursor.location.column - 1, 0)]
    return re.search(r"\bfriend\b", before_name) is not None


def _documented_across_directives(cursor):
    """
    @brief Vrai si un commentaire de documentation suit la déclaration sur sa dernière ligne
           (`///<`), ou la précède, séparé d'elle seulement par des lignes vides ou des
           directives du préprocesseur.

    libclang n'attache pas un commentaire séparé par `#if` / `#else` (cas des types qui
    changent selon la plateforme : la doc est écrite une fois, au-dessus du `#if`).
    Doxygen, qui évalue le préprocesseur, l'attache.

    @param cursor Curseur de la déclaration.
    @return Booléen.
    """
    lines = _file_lines(cursor.location.file.name)

    # Commentaire de fin de ligne (`using u8 = nk_uint8; ///< ...`) : Doxygen l'attache à la
    # déclaration qu'il suit ; libclang seulement pour les champs et les énumérateurs.
    end_index = cursor.extent.end.line - 1
    if 0 <= end_index < len(lines):
        tail = lines[end_index][cursor.extent.end.column - 1:]
        if "///<" in tail or "//!<" in tail or "/**<" in tail:
            return True

    index = cursor.extent.start.line - 2  # la ligne au-dessus de la déclaration (base 0)
    crossed_directive = False
    while index >= 0:
        text = lines[index].strip()
        if not text:
            index -= 1
            continue
        if text.startswith("#"):
            crossed_directive = True
            index -= 1
            continue
        break
    if index < 0 or not crossed_directive:
        return False

    text = lines[index].strip()
    if text.startswith(("///", "//!")):
        return True
    if text.endswith("*/"):
        # Remonter jusqu'au début du bloc : il doit s'ouvrir par /** ou /*!.
        while index >= 0 and "/*" not in lines[index]:
            index -= 1
        return index >= 0 and ("/**" in lines[index] or "/*!" in lines[index])
    return False


def is_public_api(cursor, kind):
    """
    @brief Vrai si une déclaration fait partie de l'interface publique du module.

    Publique : déclarée dans un en-tête, pas privée ni protégée, hors des espaces de
    noms de détail (`detail`, `*_detail`, `internal`, anonyme) et hors des corps de
    fonctions.

    @param cursor Curseur de la déclaration.
    @param kind   Son genre (vocabulaire de nk_clang.kind_name).
    @return Booléen.
    """
    if kind not in _DOCUMENTED_KINDS:
        return False

    if not cursor.location.file.name.lower().endswith((".h", ".hpp", ".inl")):
        return False

    if cursor.access_specifier in (cindex.AccessSpecifier.PRIVATE, cindex.AccessSpecifier.PROTECTED):
        return False

    # Une spécialisation de modèle (`template <> struct NkIsPointer<T *>`) et ses membres
    # suivent la documentation du modèle principal : on ne les compte pas à part.
    if _is_template_specialization(cursor) or _is_template_specialization(cursor.semantic_parent):
        return False

    # Une redéfinition (`override` ou `final`) hérite de la documentation de la méthode de base,
    # comme le fait Doxygen : seule la méthode de base doit être documentée.
    if cursor.kind in (cindex.CursorKind.CXX_METHOD, cindex.CursorKind.DESTRUCTOR) and any(
            child.kind in (cindex.CursorKind.CXX_OVERRIDE_ATTR, cindex.CursorKind.CXX_FINAL_ATTR)
            for child in cursor.get_children()):
        return False

    # Une méthode supprimée (`= delete`) ne s'appelle pas : ce n'est pas de l'interface
    # (le commentaire ordinaire qui la précède dit déjà pourquoi elle est interdite).
    if cursor.kind in (cindex.CursorKind.CXX_METHOD, cindex.CursorKind.CONSTRUCTOR) and cursor.is_deleted_method():
        return False

    # Une déclaration d'amitié (`friend class NkWeakPtr<T>;`) n'est pas un type de plus.
    if kind in ("class", "struct") and _starts_with_friend(cursor):
        return False

    # Une déclaration anticipée (`class NkConditionVariable;`) : Doxygen documente la définition,
    # qui est comptée à part ; la déclaration seule n'est pas un type de plus.
    if cursor.kind in (cindex.CursorKind.CLASS_DECL, cindex.CursorKind.STRUCT_DECL,
                       cindex.CursorKind.UNION_DECL, cindex.CursorKind.CLASS_TEMPLATE) \
            and not cursor.is_definition():
        return False

    parent = cursor.semantic_parent
    while parent is not None and parent.kind != cindex.CursorKind.TRANSLATION_UNIT:
        name = parent.spelling.lower()
        if parent.kind == cindex.CursorKind.NAMESPACE and (
                not name or name == "detail" or name.endswith("_detail") or name == "internal"):
            return False
        if parent.kind in (cindex.CursorKind.FUNCTION_DECL, cindex.CursorKind.CXX_METHOD,
                           cindex.CursorKind.FUNCTION_TEMPLATE, cindex.CursorKind.CONSTRUCTOR,
                           cindex.CursorKind.DESTRUCTOR):
            return False
        parent = parent.semantic_parent
    return True


def collect_declarations(unit, module_dir, seen, documentation):
    """
    @brief Parcourt une unité de traduction et garde les déclarations du module.
    @param unit          Unité de traduction libclang.
    @param module_dir    Dossier du module : seules ses déclarations sont gardées.
    @param seen          Dictionnaire (nom qualifié, genre, fichier, ligne) -> nom, rempli ici.
    @param documentation Dictionnaire (nom qualifié, fichier, ligne) -> documenté (booléen),
                         rempli ici pour les déclarations de l'interface publique.
    @return Ensemble des fichiers (normalisés) du module visités dans cette unité.
    """
    visited_files = set()
    for cursor in nk_clang.module_cursors(unit, module_dir):
        file_key = nk_clang.location_file(cursor)
        if not file_key or not nk_clang.is_under(file_key, module_dir):
            continue

        visited_files.add(file_key)
        kind = nk_clang.kind_name(cursor)
        if kind is None or not cursor.spelling:
            continue

        # Les macros prédéfinies et les gardes d'inclusion n'intéressent pas la table.
        if kind == "macro" and cursor.spelling.endswith("_INCLUDED"):
            continue

        # Le chemin gardé est celui du compilateur (casse d'origine), pas la clé normalisée.
        key = (nk_clang.qualified_name(cursor), kind, cursor.location.file.name, cursor.location.line)
        seen[key] = cursor.spelling

        # Documentation : libclang n'attache que les commentaires de documentation
        # (`/** */`, `///`, `//!`), c'est-à-dire ceux qu'un outil peut extraire.
        if is_public_api(cursor, kind):
            doc_key = (key[0], key[2], key[3])
            # Attention : libclang rend une chaîne VIDE (pas None) quand il n'y a rien.
            documented = bool(cursor.raw_comment) or _documented_across_directives(cursor)
            documentation[doc_key] = documentation.get(doc_key, False) or documented
    return visited_files


def main():
    parser = argparse.ArgumentParser(description="Inventaire des noms d'un module.")
    parser.add_argument("tree_root", help="racine de l'arbre analysé")
    parser.add_argument("module_dir", help="dossier du module (ex. Kernel/Foundation/NKCore)")
    parser.add_argument("output_dir", help="dossier où écrire les inventaires")
    parser.add_argument("--db", default=None, help="compile_commands.json (défaut : <racine>/Build/)")
    parser.add_argument("--db-root", default=None, help="racine de l'arbre qui a écrit la base")
    # (26/12, phase 2 de Noge) même option que nk_rename.py : une base écrite avant un renommage de fichiers cite les
    # anciens chemins ; sans elle, l'analyse d'un fichier renommé échouait (TranslationUnitLoadError, fichier absent).
    parser.add_argument("--file-table", default=None,
                        help="table des noms de fichiers (nk_rename_files.py) : suit les unités renommées")
    parser.add_argument("--header-include", action="append", default=[],
                        help="dossier d'inclusion en plus pour les en-têtes analysés seuls (pont opt-in, "
                             "ex. NkMathReflect.h qui inclut NKMath) ; répétable")
    options = parser.parse_args()

    tree_root = os.path.abspath(options.tree_root)
    module_dir = os.path.join(tree_root, options.module_dir)
    db_path = options.db or os.path.join(tree_root, "Build", "compile_commands.json")
    db_root = options.db_root or tree_root
    database = CompileDatabase(db_path, db_root, tree_root)
    if options.file_table:
        from nk_rename_files import load_table as load_file_table
        moved = database.apply_file_renames(load_file_table(options.file_table))
        print(f"table des fichiers : {moved} unité(s) suivie(s) sous leur nouveau nom")

    seen = {}
    documentation = {}
    visited = set()
    failures = []

    # 1. Les fichiers .cpp du module, avec leurs vrais réglages.
    for source in database.files_under(module_dir):
        unit, errors = nk_clang.parse(source, database.arguments_for(source))
        if errors:
            failures.append((source, errors[:3]))
        visited |= collect_declarations(unit, module_dir, seen, documentation)

    # 2. Les en-têtes que personne n'inclut dans le module : analysés seuls.
    for header in nk_clang.source_files(module_dir):
        if normalize_path(header) in visited or header.lower().endswith((".cpp", ".cc", ".cxx")):
            continue
        arguments = database.arguments_near(header)
        if arguments is None:
            failures.append((header, ["aucun réglage de compilation proche"]))
            continue
        # Un en-tête opt-in inclut un module que le sien ne déclare pas : ce dossier vient en plus.
        arguments = list(arguments) + ["-I" + os.path.join(tree_root, extra) for extra in options.header_include]
        unit, errors = nk_clang.parse(header, arguments, header=True)
        if errors:
            failures.append((header, errors[:3]))
        visited |= collect_declarations(unit, module_dir, seen, documentation)

    module_name = os.path.basename(os.path.normpath(module_dir))
    os.makedirs(options.output_dir, exist_ok=True)

    # Inventaire des déclarations.
    declarations_path = os.path.join(options.output_dir, module_name + "_declarations.tsv")
    with open(declarations_path, "w", encoding="utf-8") as handle:
        handle.write("qualified_name\tkind\tlocation\n")
        for (qualified, kind, file_name, line) in sorted(seen):
            relative = os.path.relpath(file_name, tree_root).replace("\\", "/")
            handle.write(f"{qualified}\t{kind}\t{relative}:{line}\n")

    # Fréquence des mots.
    french = load_french_words()
    word_counts = {}
    word_examples = {}
    for name in set(seen.values()):
        for word in split_words(name):
            word_counts[word] = word_counts.get(word, 0) + 1
            examples = word_examples.setdefault(word, [])
            if len(examples) < 4:
                examples.append(name)

    words_path = os.path.join(options.output_dir, module_name + "_words.tsv")
    with open(words_path, "w", encoding="utf-8") as handle:
        handle.write("word\tcount\tfrench\texamples\n")
        for word in sorted(word_counts, key=lambda w: (-word_counts[w], w)):
            mark = "FR" if word in french else ""
            handle.write(f"{word}\t{word_counts[word]}\t{mark}\t{' '.join(word_examples[word])}\n")

    # Couverture de documentation de l'interface publique.
    undocumented_path = os.path.join(options.output_dir, module_name + "_undocumented.tsv")
    documented_count = sum(1 for value in documentation.values() if value)
    with open(undocumented_path, "w", encoding="utf-8") as handle:
        handle.write("qualified_name\tlocation\n")
        for (qualified, file_name, line), documented in sorted(documentation.items()):
            if documented:
                continue
            relative = os.path.relpath(file_name, tree_root).replace("\\", "/")
            handle.write(f"{qualified}\t{relative}:{line}\n")

    french_names = sorted({name for name in seen.values() if any(w in french for w in split_words(name))})

    print(f"{module_name} : {len(seen)} déclarations, {len(word_counts)} mots, "
          f"{len(french_names)} noms à mot français connu, "
          f"documentation publique {documented_count}/{len(documentation)}, "
          f"{len(visited)} fichiers visités, {len(failures)} analyses en erreur")
    for source, errors in failures[:10]:
        print(f"  ERREUR {source} : {errors[0]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
