# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Renommage REJOUABLE des noms du code, d'après la table de correspondance.

Pourquoi un outil plutôt qu'une fusion : le renommage se fait dans un arbre à part
(branche `documentation-anglais`) pendant que d'autres travaux continuent sur main.
Au moment du rattachement, on ne fusionne pas les renommages : on REJOUE cet outil
sur le code du jour, avec la même table. Les nouveaux usages écrits entre-temps sont
renommés comme les anciens.

Comment il décide : le compilateur (libclang) analyse chaque fichier qui contient un
ancien nom, avec les réglages de la vraie construction. Pour chaque jeton portant
l'ancien nom, on demande au compilateur à quelle déclaration il renvoie ; on ne
renomme que si cette déclaration est celle de la table (même nom qualifié, même genre).
Un `Lire` d'une autre classe, homonyme, n'est pas touché.

Ce que le compilateur ne peut pas trancher (code d'une autre plateforme écarté par
`#if`, corps de macro, fichier hors de la base de compilation) :
  - si l'ancien nom est DISTINCTIF (un seul sens dans toute la table, au moins
    6 caractères), il est renommé comme texte, et compté à part dans le rapport ;
  - sinon il est seulement signalé, pour une décision humaine.

Usage :
    python nk_rename.py apply <racine_arbre> [--table rename_table.tsv]
        [--module NKCore] [--db compile_commands.json] [--db-root racine]
        [--dry-run] [--jobs 4] [--report rapport.tsv]
    python nk_rename.py check <racine_arbre> [--table ...] [--module ...]

Table (`rename_table.tsv`, tabulations, une ligne d'en-tête) :
    module  kind  old_name  new_name  scope  note
  - old_name : nom qualifié tel que l'écrit `nk_survey.py`
               (ex. `nkentseu::NkEnv::Lire`, `nkentseu::NkFoo::Bar()::taille`) ;
  - new_name : le nouveau nom COURT (dernier composant seulement) ;
  - kind     : class, struct, enum, enumerator, function, method, field, variable,
               local, parameter, typedef, macro, token ;
  - scope    : chemin (fichier ou dossier, relatif à la racine) où chercher ; vide = tout
               l'arbre. Obligatoire pour `local`, `parameter` et `token` ;
  - kind `token` : old_name est le jeton seul ; il est remplacé partout dans scope,
               sans consulter le compilateur (arguments de macros de bancs, par exemple).
"""

import argparse
import bisect
import hashlib
import multiprocessing
import os
import pickle
import re
import sys

_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _TOOL_DIR)

from nk_compile_db import CompileDatabase, is_private, normalize_path  # noqa: E402


# Dossiers jamais parcourus : sorties de construction, tiers, historique git.
_EXCLUDED_DIRS = {".git", "Build", "Externals", "node_modules", "__pycache__", ".vs"}

_SOURCE_EXTENSIONS = (".h", ".hpp", ".inl", ".cpp", ".cc", ".cxx", ".c", ".mm", ".m")

# Genres que le compilateur sait résoudre ; `token` se traite comme du texte.
_COMPILER_KINDS = {
    "class", "struct", "union", "enum", "enumerator", "function", "method", "field",
    "variable", "local", "parameter", "typedef", "macro", "namespace",
}

# Genres compatibles : un `class` de la table accepte un curseur `struct` (même chose
# en C++) et un modèle de classe.
_COMPATIBLE_KINDS = {
    "class": {"class", "struct"},
    "struct": {"class", "struct"},
}


class RenameRow:
    """
    @brief Une ligne de la table de correspondance.
    """

    def __init__(self, module, kind, old_name, new_name, scope, note):
        self.module = module
        self.kind = kind
        self.old_name = old_name
        self.new_name = new_name
        self.scope = scope
        self.note = note

        # Le dernier composant du nom qualifié, sans les `()` des fonctions.
        self.old_short = old_name.split("::")[-1].replace("()", "")

        # La portée en chemin absolu normalisé, posée par command_apply (vide : tout l'arbre).
        self.scope_key = ""

    def covers(self, file_key):
        """
        @brief Vrai si la portée de la ligne contient ce fichier.

        (24/12, refonte) La portée ne servait qu'à trouver les fichiers candidats : une ligne d'aide
        anonyme (`(anonymous)::Ecart`, portée un fichier de NKAnima) renommait aussi l'homonyme EXACT d'un autre
        fichier devenu candidat par une autre ligne (NkRenduDessineProbe, NkTexGrapheBanc...), et deux lignes de
        même nom qualifié dans deux fichiers prenaient toutes les deux le nouveau nom de la première.

        @param file_key Chemin normalisé (normalize_path) du fichier où le nom est écrit.
        @return Booléen.
        """
        if not self.scope_key:
            return True
        return file_key == self.scope_key or file_key.startswith(self.scope_key + "/")

    def accepts_kind(self, kind):
        """
        @brief Vrai si un curseur de ce genre peut être la déclaration de la ligne.
        @param kind Genre du curseur (vocabulaire de nk_clang.kind_name).
        @return Booléen.
        """
        return kind in _COMPATIBLE_KINDS.get(self.kind, {self.kind})


def load_table(path, module_filter=None):
    """
    @brief Lit la table de correspondance.
    @param path          Chemin du fichier TSV.
    @param module_filter Si donné, ne garde que les lignes de ce module.
    @return Liste de RenameRow.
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
            module, kind, old_name, new_name, scope, note = fields[:6]

            if module_filter and module != module_filter:
                continue

            if kind in ("local", "parameter", "token") and not scope:
                raise ValueError(f"ligne {number} : le genre {kind} exige une portée (scope)")

            rows.append(RenameRow(module, kind, old_name, new_name, scope, note))
    return rows


def distinctive_names(rows):
    """
    @brief Anciens noms courts qui n'ont qu'un sens dans la table et assez longs.

    Un nom distinctif peut être renommé comme texte là où le compilateur ne voit pas
    (code d'une autre plateforme, corps de macro, commentaire).

    @param rows Lignes de la table.
    @return Dictionnaire ancien nom court -> nouveau nom court.
    """
    meanings = {}
    for row in rows:
        meanings.setdefault(row.old_short, set()).add(row.new_name)

    result = {}
    for old_short, new_names in meanings.items():
        # Un mot simple en minuscules (`valeur`, `nouveau`) se lit aussi dans les
        # commentaires en français : il n'est jamais traité comme texte. Seul un nom
        # composé (`LectureAnsi`, `nk_temoin`) est assez reconnaissable.
        # (25/12) Un mot tout en majuscules sans souligné (`POSITION`, `TEXCOORD`, `RGBA32`) n'est pas non plus
        # reconnaissable : sémantique HLSL, sigle de la prose. Il ne passait pour du code que par ses majuscules ;
        # seule la casse MÊLÉE (une minuscule et une majuscule après la première lettre) le prouve désormais.
        # Avant : looks_like_code = "_" in old_short or any(char.isupper() for char in old_short[1:])
        mixed_case = any(char.islower() for char in old_short) and any(char.isupper() for char in old_short[1:])
        looks_like_code = "_" in old_short or mixed_case
        if len(new_names) == 1 and len(old_short) >= 6 and looks_like_code:
            result[old_short] = next(iter(new_names))
    return result


def iter_source_files(root, scope):
    """
    @brief Fichiers C++ d'une portée.
    @param root  Racine de l'arbre.
    @param scope Fichier ou dossier relatif à la racine ; vide = toute la racine.
    @return Générateur de chemins absolus.
    """
    start = os.path.join(root, scope) if scope else root
    if is_private(start):
        return
    if os.path.isfile(start):
        yield start
        return

    for current, dirs, files in os.walk(start):
        dirs[:] = [name for name in dirs
                   if name not in _EXCLUDED_DIRS and not is_private(os.path.join(current, name))]
        for name in files:
            if name.lower().endswith(_SOURCE_EXTENSIONS):
                yield os.path.join(current, name)


# Commentaires, chaînes et caractères du C++ : ce qu'il faut ignorer pour chercher un nom dans le CODE.
_NON_CODE_PATTERN = re.compile(
    rb'//[^\n]*'                              # commentaire de ligne
    rb'|/\*.*?\*/'                            # commentaire de bloc
    rb'|R"([^(\s]{0,16})\(.*?\)\1"'          # chaîne brute R"delim( ... )delim"
    rb'|"(?:\\.|[^"\\\n])*"'                  # chaîne
    rb"|'(?:\\.|[^'\\\n])*'",                 # caractère
    re.DOTALL,
)


def strip_non_code(content):
    """
    @brief Retire commentaires, chaînes et caractères d'un source C++ (en octets).

    Sert au tri des candidats : `compte` ou `Sortie` sont aussi des mots des
    commentaires en français, et chaque fichier candidat coûte une analyse complète.

    @param content Octets du fichier.
    @return Octets du code seul (les parties retirées deviennent un espace).
    """
    return _NON_CODE_PATTERN.sub(b" ", content)


# (24/12) Alias de type trouvés dans l'arbre : `using NkShaderStage = NkSLStage;` (NKRHI) fait de
# NkShaderStage::NK_VERTEX la même valeur que NkSLStage::NK_VERTEX. Rempli par find_candidates.
_TYPE_ALIASES = {}


def find_candidates(root, rows, distinctive=None, comment_candidates=None):
    """
    @brief Associe à chaque fichier les lignes de la table dont il contient l'ancien nom
           DANS SON CODE (commentaires et chaînes ignorés).
    @param root               Racine de l'arbre.
    @param rows               Lignes de la table.
    @param distinctive        Noms distinctifs (ancien -> nouveau), ou None.
    @param comment_candidates Si donné, ensemble rempli avec les fichiers qui ne citent un nom
                              distinctif QUE dans leurs commentaires (à mettre à jour sans
                              compilateur).
    @return Dictionnaire chemin -> liste de RenameRow.
    """
    rows_by_scope = {}
    for row in rows:
        rows_by_scope.setdefault(row.scope, []).append(row)

    distinctive_pattern = None
    if distinctive:
        names = sorted(distinctive, key=len, reverse=True)
        distinctive_pattern = re.compile(rb"\b(" + b"|".join(re.escape(n.encode()) for n in names) + rb")\b")

    candidates = {}
    owners = sorted({part.replace("()", "") for row in rows for part in row.old_name.split("::")[:-1]
                     if part and not part.startswith("(")}, key=len, reverse=True)
    alias_pattern = None
    if owners:
        alternatives = b"|".join(re.escape(owner.encode()) for owner in owners)
        alias_pattern = re.compile(
            rb"\busing\s+(\w+)\s*=\s*(?:typename\s+)?(?:[\w:]*::)?(" + alternatives + rb")\s*;"
            rb"|\btypedef\s+(?:enum\s+|struct\s+|class\s+)?(?:[\w:]*::)?(" + alternatives + rb")\s+(\w+)\s*;")
    seen_for_aliases = set()
    for scope, scope_rows in rows_by_scope.items():
        names = sorted({row.old_short for row in scope_rows}, key=len, reverse=True)
        pattern = re.compile(rb"\b(" + b"|".join(re.escape(n.encode()) for n in names) + rb")\b")
        # (24/12) Un commentaire ne reçoit que les noms distinctifs des lignes de SA portée.
        if distinctive:
            scope_distinctive = sorted((n for n in names if n in distinctive), key=len, reverse=True)
            distinctive_pattern = re.compile(
                rb"\b(" + b"|".join(re.escape(n.encode()) for n in scope_distinctive) + rb")\b") \
                if scope_distinctive else None
        for path in iter_source_files(root, scope):
            try:
                with open(path, "rb") as handle:
                    content = handle.read()
            except OSError:
                continue

            if alias_pattern is not None and path not in seen_for_aliases \
                    and (b"using" in content or b"typedef" in content):
                seen_for_aliases.add(path)
                for match in alias_pattern.finditer(strip_non_code(content)):
                    alias, target = (match.group(1), match.group(2)) if match.group(1) else (match.group(4), match.group(3))
                    if alias != target:
                        _TYPE_ALIASES.setdefault(target.decode(), set()).add(alias.decode())
            # Tri rapide sur le texte brut, puis sur le code seul.
            if not pattern.search(content):
                continue
            code = strip_non_code(content)
            found = set(match.group(1).decode() for match in pattern.finditer(code))
            if not found:
                if comment_candidates is not None and distinctive_pattern is not None \
                        and distinctive_pattern.search(content):
                    comment_candidates.add(path)
                continue

            for row in scope_rows:
                if row.old_short in found:
                    candidates.setdefault(path, []).append(row)
    return candidates


# ---------------------------------------------------------------------------
# Travail d'un fichier (exécuté dans un processus de la réserve)
# ---------------------------------------------------------------------------

def _class_bases(class_cursor, nk_clang, depth=0):
    """
    @brief Noms qualifiés de toutes les classes de base (récursif).
    @param class_cursor Curseur de la classe.
    @param nk_clang     Module nk_clang (importé dans le processus de travail).
    @param depth        Profondeur courante (garde-fou contre les cycles).
    @return Ensemble de noms qualifiés.
    """
    import clang.cindex as cindex

    bases = set()
    if depth > 16:
        return bases
    for child in class_cursor.get_children():
        if child.kind != cindex.CursorKind.CXX_BASE_SPECIFIER:
            continue
        base = child.referenced
        if base is None:
            continue
        definition = base.get_definition() or base
        bases.add(nk_clang.qualified_name(definition))
        bases |= _class_bases(definition, nk_clang, depth + 1)
    return bases


def _match_row(cursor, rows_by_short, nk_clang, file_key=None):
    """
    @brief Cherche la ligne de la table qui désigne la déclaration d'un curseur.

    Le constructeur et le destructeur suivent leur classe. Une méthode virtuelle qui
    redéfinit une méthode de la table (dans une classe dérivée) la suit aussi, sinon
    le renommage casserait la redéfinition en silence.

    @param cursor        Curseur déclaration (déjà résolu par `referenced`).
    @param rows_by_short Dictionnaire ancien nom court -> lignes.
    @param nk_clang      Module nk_clang.
    @param file_key      Fichier (normalisé) où le nom est écrit : seules les lignes dont la portée le
                         contient sont retenues ; None, aucune restriction (choix entre surcharges).
    @return La ligne trouvée, ou None.
    """
    import clang.cindex as cindex

    if cursor.kind in nk_clang.CLASS_NAMED_KINDS:
        cursor = cursor.semantic_parent

    # (26/12/2026) Un appel à arguments de modèle explicites (`c.Prendre<int64>()`) désigne la SPÉCIALISATION, une
    # méthode, alors que la table donne au modèle le genre de son curseur FUNCTION_TEMPLATE (« function ») : la
    # déclaration se renommait, pas ses appels (36 dans NKTrain). On remonte au modèle. Banc : banc_nk_rename_modele.py.
    template = cursor.specialized_template
    if template is not None and template.kind == cindex.CursorKind.FUNCTION_TEMPLATE:
        cursor = template

    spelling = cursor.spelling
    if cursor.kind == cindex.CursorKind.DESTRUCTOR:
        spelling = spelling.lstrip("~")

    candidates = rows_by_short.get(spelling)
    if candidates and file_key is not None:
        candidates = [row for row in candidates if row.covers(file_key)]
    if not candidates:
        return None

    kind = nk_clang.kind_name(cursor)
    qualified = nk_clang.qualified_name(cursor)
    for row in candidates:
        if row.accepts_kind(kind) and row.old_name == qualified:
            return row

    # Méthode virtuelle redéfinie dans une classe dérivée.
    if kind == "method" and cursor.is_virtual_method():
        bases = _class_bases(cursor.semantic_parent, nk_clang)
        for row in candidates:
            if row.kind != "method":
                continue
            owner = row.old_name.rsplit("::", 1)[0]
            if owner in bases:
                return row
    return None


def _overloaded_targets(cursor):
    """
    @brief Déclarations candidates d'une référence à un ensemble de surcharges.

    Dans un modèle, un appel `Lire(x)` dont l'argument dépend d'un paramètre ne choisit
    pas encore sa surcharge : libclang donne la liste des candidates.

    @param cursor Curseur OVERLOADED_DECL_REF.
    @return Liste de curseurs déclarations.
    """
    import clang.cindex as cindex

    count = cindex.conf.lib.clang_getNumOverloadedDecls(cursor)
    targets = []
    for index in range(count):
        target = cindex.conf.lib.clang_getOverloadedDecl(cursor, index)
        # Appel direct à la bibliothèque : le curseur rendu ne connaît pas son unité de
        # traduction, dont cindex a besoin pour en tirer d'autres curseurs (parent...).
        target._tu = cursor._tu
        targets.append(target)
    return targets


def _doc_param_offsets(content, function_offset, old_short):
    """
    @brief Décalages des `@param <ancien>` du bloc de documentation collé à une fonction (25/12).

    Le bloc est celui qui précède le début de la déclaration, séparé d'elle par des blancs seulement : un
    commentaire `/** ... */` (ou `/*! ... */`), ou des lignes `///` consécutives. `@param[in] ancien` compte aussi.

    @param content         Contenu du fichier, en octets.
    @param function_offset Décalage du début de la déclaration de la fonction.
    @param old_short       Ancien nom du paramètre.
    @return Liste des décalages de l'ancien nom dans ce bloc (vide s'il n'y a pas de bloc).
    """
    end = function_offset
    while end > 0 and content[end - 1:end] in (b" ", b"\t", b"\r", b"\n"):
        end -= 1
    start = -1
    if content[max(0, end - 2):end] == b"*/":
        opening = content.rfind(b"/*", 0, end - 2)
        if opening >= 0 and content[opening:opening + 3] in (b"/**", b"/*!"):
            start = opening
    else:
        # Lignes `///` consécutives, en remontant.
        cursor = end
        while True:
            line_start = content.rfind(b"\n", 0, cursor) + 1
            if not content[line_start:cursor].lstrip(b" \t").startswith(b"///"):
                break
            start = line_start
            if line_start == 0:
                break
            cursor = line_start - 1
            if cursor > 0 and content[cursor - 1:cursor] == b"\r":
                cursor -= 1
    if start < 0:
        return []
    pattern = re.compile(rb"@param(?:\[[^\]\n]*\])?[ \t]+(" + re.escape(old_short.encode("utf-8")) + rb")(?![A-Za-z0-9_])")
    return [start + match.start(1) for match in pattern.finditer(content[start:end])]


def _name_offset(content, offset, old_short):
    """
    @brief Décalage exact du nom à partir de la position donnée par le compilateur.

    La position d'un destructeur désigne le `~` : le nom suit, éventuellement après
    des espaces.

    @param content   Octets du fichier.
    @param offset    Position donnée par le compilateur.
    @param old_short Nom attendu.
    @return Décalage du nom, ou -1 si le nom n'est pas à cet endroit.
    """
    name = old_short.encode("utf-8")
    if content[offset:offset + len(name)] == name:
        return offset

    if content[offset:offset + 1] == b"~":
        cursor = offset + 1
        while content[cursor:cursor + 1] in (b" ", b"\t"):
            cursor += 1
        if content[cursor:cursor + len(name)] == name:
            return cursor
    return -1


# ---------------------------------------------------------------------------
# (28/12) Élagage du parcours et cache des analyses : les résultats ne changent pas
# ---------------------------------------------------------------------------

# Une définition de macro avec ses lignes continuées : nom, puis paramètres et corps.
_MACRO_WITH_BODY = re.compile(rb"^[ \t]*#[ \t]*define[ \t]+(\w+)((?:[^\n]*\\\r?\n)*[^\n]*)", re.MULTILINE)


def build_hit_pattern(paths, rows):
    """
    @brief Expression des mots sans lesquels une déclaration ne peut rien donner au renommage.

    Ce sont les anciens noms, et les macros dont le corps (directement ou par une autre
    macro) en écrit un : leur appel produit le nom sans l'écrire.

    @param paths Fichiers candidats (un fichier qui écrit un ancien nom en est forcément un).
    @param rows  Lignes de la table.
    @return Expression compilée sur des octets.
    """
    words = {row.old_short.encode() for row in rows if row.kind in _COMPILER_KINDS}
    if os.environ.get("NK_RENAME_PRUNE") != "strict":  # « strict » : contre-épreuve du banc
        bodies = []
        for path in paths:
            with open(path, "rb") as handle:
                content = handle.read()
            if b"#" in content:
                bodies.extend((m.group(1), set(re.findall(rb"\w+", m.group(2))))
                              for m in _MACRO_WITH_BODY.finditer(content))
        grown = True
        while grown:
            grown = False
            for name, body in bodies:
                if name not in words and not words.isdisjoint(body):
                    words.add(name)
                    grown = True
    if not words:
        return None
    return re.compile(rb"\b(?:" + b"|".join(re.escape(w) for w in sorted(words, key=len, reverse=True)) + rb")\b")


def _walk_hits(cursor, pattern, read_content, hits, nk_clang, cindex):
    """
    @brief Parcours en profondeur comme `walk_preorder`, sans descendre dans un espace de
           noms, un type ou une fonction dont le texte n'écrit aucun mot cherché.
    @return Générateur de curseurs.
    """
    extent = cursor.extent
    start, end = extent.start, extent.end
    if start.file is not None and end.file is not None and start.file.name == end.file.name \
            and end.offset > start.offset:
        key = normalize_path(start.file.name)
        if key not in hits:
            try:
                hits[key] = [match.start() for match in pattern.finditer(read_content(key))]
            except OSError:
                hits[key] = None
        offsets = hits[key]
        if offsets is not None:
            index = bisect.bisect_left(offsets, start.offset - 1)
            if index >= len(offsets) or offsets[index] > end.offset:
                return
    yield cursor
    deeper = cursor.kind in (cindex.CursorKind.NAMESPACE, cindex.CursorKind.CLASS_DECL,
                             cindex.CursorKind.STRUCT_DECL, cindex.CursorKind.CLASS_TEMPLATE,
                             cindex.CursorKind.LINKAGE_SPEC)
    for child in cursor.get_children():
        if deeper:
            yield from _walk_hits(child, pattern, read_content, hits, nk_clang, cindex)
        else:
            yield from child.walk_preorder()


_SHARED = {}
_HASHES = {}


def _init_worker(rows, candidate_keys, pattern, cache):
    """
    @brief Donne à un processus de la réserve ce qui est commun à tous les travaux (une seule fois).
    """
    _SHARED.update(rows=rows, keys=candidate_keys, pattern=pattern, cache=cache)
    if cache:
        digest = hashlib.sha1()
        with open(os.path.abspath(__file__), "rb") as handle:
            digest.update(handle.read())
        for row in rows:
            digest.update(repr((row.kind, row.old_name, row.new_name, row.scope)).encode("utf-8"))
        _SHARED["digest"] = digest.hexdigest()


def _file_hash(path):
    """
    @brief Empreinte du contenu d'un fichier (mémorisée), vide s'il a disparu.
    """
    if path not in _HASHES:
        try:
            with open(path, "rb") as handle:
                _HASHES[path] = hashlib.sha1(handle.read()).hexdigest()
        except OSError:
            _HASHES[path] = ""
    return _HASHES[path]


def _run_job(job):
    """
    @brief Un travail de la réserve : le résultat vient du cache si RIEN de ce qu'il a lu n'a changé.

    Sont comparés : l'outil, la table, les arguments, le contenu du fichier et de chaque fichier
    inclus, et la part de ces fichiers qui est candidate. Une analyse en erreur n'est pas gardée.

    @param job Tuple (chemin, arguments, est_en_tete).
    @return Résultat de _process_file.
    """
    path, arguments, is_header = job
    keys, cache = _SHARED["keys"], _SHARED["cache"]
    entry_path = ""
    if cache:
        name = hashlib.sha1(repr((_SHARED["digest"], normalize_path(path), arguments, is_header)).encode()).hexdigest()
        entry_path = os.path.join(cache, name + ".pickle")
        try:
            with open(entry_path, "rb") as handle:
                deps, inside, result = pickle.load(handle)
            if all(_file_hash(dep) == value for dep, value in deps.items()) \
                    and inside == sorted(dep for dep in deps if dep in keys):
                result["cached"] = True
                return result
        except (OSError, EOFError, ValueError, pickle.UnpicklingError):
            pass

    result = _process_file((path, arguments, is_header, _SHARED["rows"], keys))
    included = result.pop("includes", None)
    if entry_path and included is not None:
        deps = {dep: _file_hash(dep) for dep in {normalize_path(path)} | included}
        with open(entry_path, "wb") as handle:
            pickle.dump((deps, sorted(dep for dep in deps if dep in keys), result), handle)
    return result


def _process_file(job):
    """
    @brief Analyse un fichier candidat et calcule les remplacements qu'il permet.

    Le compilateur analyse le fichier ; on parcourt son arbre syntaxique et, pour chaque
    référence ou déclaration qui porte un ancien nom, on prend la position d'ÉCRITURE
    du nom (celle du texte, même dans un argument de macro). Les remplacements peuvent
    donc toucher un en-tête inclus, si cet en-tête est lui aussi candidat.

    @param job Tuple (chemin, arguments ou None, est_en_tete, lignes, chemins candidats).
    @return Dictionnaire :
            - "edits"   : {(fichier normalisé, décalage): (ancien, nouveau)} ;
            - "covered" : ensemble de (fichier normalisé, décalage) résolus par le
                          compilateur (renommés ou homonymes laissés) ;
            - "homonyms": anciens noms que le compilateur a vus désigner AUTRE CHOSE qu'une
                          ligne de la table (une autre énumération, une macro) ;
            - "error"   : première erreur d'analyse, ou "".
    """
    path, arguments, is_header, rows, candidate_keys = job

    import clang.cindex as cindex
    import nk_clang

    rows_by_short = {}
    for row in rows:
        if row.kind in _COMPILER_KINDS:
            rows_by_short.setdefault(row.old_short, []).append(row)

    result = {"edits": {}, "covered": set(), "homonyms": set(), "error": ""}
    if arguments is None or not rows_by_short:
        return result

    # (25/12) Un fichier que libclang ne sait pas charger (preview.c, du HLSL à la racine) levait
    # TranslationUnitLoadError : l'exception remontait du pool et TOUT le renommage était perdu, rien
    # n'était écrit. Elle reste désormais à ce fichier : il est signalé (parse_error) et ne reçoit que le
    # repli texte, les autres fichiers sont renommés.
    # Avant : unit, errors = nk_clang.parse(path, arguments, header=is_header)
    try:
        unit, errors = nk_clang.parse(path, arguments, header=is_header)
    except nk_clang.cindex.TranslationUnitLoadError as error:
        result["error"] = f"TranslationUnitLoadError : {error}"
        return result
    if errors:
        result["error"] = errors[0]

    if _SHARED.get("cache"):
        result["includes"] = {normalize_path(inclusion.include.name) for inclusion in unit.get_includes()}

    contents = {}
    hits = {}
    pattern = _SHARED.get("pattern")

    def read_content(file_key):
        if file_key not in contents:
            with open(file_key, "rb") as handle:
                contents[file_key] = handle.read()
        return contents[file_key]

    def record(cursor, target):
        spelling = target.spelling.lstrip("~")
        if spelling not in rows_by_short:
            return

        file_key, offset = nk_clang.spelling_location(cursor.location)
        if file_key not in candidate_keys:
            return

        offset = _name_offset(read_content(file_key), offset, spelling)
        if offset < 0:
            return

        result["covered"].add((file_key, offset))
        row = _match_row(target, rows_by_short, nk_clang, file_key)
        if row is not None:
            result["edits"][(file_key, offset)] = (spelling, row.new_name)
            # (25/12) La déclaration d'un paramètre renommé : son `@param <ancien>` dans le bloc de documentation de
            # SA fonction suit (un nom court comme `chemin` n'est pas distinctif, le passage des commentaires le
            # laissait : 119 lignes reprises à la main dans NKGui, 4 dans NKVFX).
            if cursor == target and target.kind == cindex.CursorKind.PARM_DECL:
                function = target.semantic_parent
                if function is not None and function.kind.is_declaration():
                    function_file, function_offset = nk_clang.spelling_location(function.extent.start)
                    if function_file == file_key:
                        for comment_offset in _doc_param_offsets(read_content(file_key), function_offset, spelling):
                            result["edits"][(file_key, comment_offset)] = (spelling, row.new_name)
        elif _match_row(target, rows_by_short, nk_clang) is None:
            # (24/12) Un homonyme hors table : ce nom ne se renomme plus comme texte.
            result["homonyms"].add(spelling)

    for top in unit.cursor.get_children():
        top_file = nk_clang.location_file(top)
        if top_file not in candidate_keys:
            continue

        walk = top.walk_preorder() if pattern is None else \
            _walk_hits(top, pattern, read_content, hits, nk_clang, cindex)
        for cursor in walk:
            kind = cursor.kind

            if kind == cindex.CursorKind.OVERLOADED_DECL_REF:
                if cursor.spelling in rows_by_short:
                    targets = _overloaded_targets(cursor)
                    matched = [t for t in targets if _match_row(t, rows_by_short, nk_clang) is not None]
                    # Toutes les candidates doivent être de la table, sinon on ne tranche pas.
                    if targets and len(matched) == len(targets):
                        record(cursor, matched[0])
                continue

            if kind == cindex.CursorKind.MACRO_DEFINITION:
                record(cursor, cursor)
                continue

            target = cursor.referenced
            if target is None:
                if kind.is_declaration():
                    target = cursor
                else:
                    continue

            if target.kind.is_declaration() or target.kind == cindex.CursorKind.MACRO_DEFINITION:
                record(cursor, target)

    return result


# Qualificatif écrit juste avant un nom dans un commentaire (`NkGraphicsApi::` ou `NkGraphicsApi :: `).
_COMMENT_QUALIFIER = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)\s*::\s*$")


def _scan_tokens(path, rows, distinctive, qualified=None):
    """
    @brief Lit les jetons d'un fichier (lexer seul, sans analyse) : les identifiants
           qui portent un ancien nom, et les remplacements dans les commentaires.
    @param path        Chemin du fichier.
    @param rows        Lignes de la table qui concernent ce fichier.
    @param distinctive Noms remplacés dans les commentaires (ancien -> nouveau).
    @param qualified   Formes qualifiées remplacées dans les commentaires même si le nom seul
                       ne l'est pas : {(propriétaire, ancien): nouveau} (`NkFontId::Default`).
    @return Tuple (identifiants [(décalage, nom, ligne)], remplacements de commentaires
            {décalage: (ancien, nouveau)}).
    """
    import clang.cindex as cindex

    names = {row.old_short for row in rows}
    unit = cindex.TranslationUnit.from_source(
        path, args=["-x", "c++", "-nostdinc", "-w"],
        options=cindex.TranslationUnit.PARSE_INCOMPLETE | cindex.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES,
    )
    source_file = unit.get_file(path)
    extent = cindex.SourceRange.from_locations(
        cindex.SourceLocation.from_offset(unit, source_file, 0),
        cindex.SourceLocation.from_offset(unit, source_file, os.path.getsize(path)),
    )

    identifiers = []
    comment_edits = {}
    # (24/12) Dans un commentaire, `Autre::NOM` parle d'un autre type (NkGraphicsApi::NK_VULKAN de NKPlatform
    # pour une ligne NkGraphicsAPI de NKCore) : le nom seul n'y est pas remplacé, comme dans le code.
    owners = {}
    for row in rows:
        owners.setdefault(row.old_short, set()).update(part.replace("()", "") for part in row.old_name.split("::")[:-1])
    for known in owners.values():
        known |= {alias for owner in list(known) for alias in _TYPE_ALIASES.get(owner, ())}
    for token in unit.get_tokens(extent=extent):
        spelling = token.spelling
        start = token.extent.start.offset

        if token.kind == cindex.TokenKind.COMMENT:
            for old_short, new_short in distinctive.items():
                if old_short not in spelling:
                    continue
                for match in re.finditer(r"\b" + re.escape(old_short) + r"\b", spelling):
                    qualifier = _COMMENT_QUALIFIER.search(spelling[:match.start()])
                    if qualifier and qualifier.group(1) not in owners.get(old_short, ()):
                        continue
                    byte_start = start + len(spelling[:match.start()].encode("utf-8"))
                    comment_edits[byte_start] = (old_short, new_short)
            for (owner, old_short), new_short in (qualified or {}).items():
                if old_short not in spelling:
                    continue
                pattern = r"\b" + re.escape(owner) + r"::(" + re.escape(old_short) + r")\b"
                for match in re.finditer(pattern, spelling):
                    byte_start = start + len(spelling[:match.start(1)].encode("utf-8"))
                    comment_edits[byte_start] = (old_short, new_short)
            continue

        if token.kind == cindex.TokenKind.IDENTIFIER and spelling in names:
            identifiers.append((start, spelling, token.location.line))
    return identifiers, comment_edits


_MEMBER_KINDS = {"field", "method"}
_OWNED_KINDS = {"field", "method", "enumerator"}
_IDENTIFIER_BEFORE_SCOPE = re.compile(rb"([A-Za-z_][A-Za-z0-9_]*)\s*::\s*$")

_content_cache = {}


def _context_fallback(path, offset, spelling, file_rows, root):
    """
    @brief Décide d'un jeton que le compilateur n'a pas vu (code écarté par `#if`), d'après
           ce qui le précède dans le texte.

    - précédé de `Proprietaire::` : seules les lignes dont la déclaration appartient à
      `Proprietaire` comptent (une énumération qualifiée, un membre statique) ; la
      qualification suffit comme preuve, même pour une ligne sans portée ;
    - précédé de `.` ou `->` : seuls les champs et méthodes comptent, et seulement ceux
      dont la ligne a une portée explicite qui couvre ce fichier ;
    - sinon : seuls les noms non membres (local, paramètre, variable, fonction...) dont la
      ligne a une portée explicite qui couvre ce fichier.
    Le jeton n'est renommé que si toutes les lignes retenues donnent le même nouveau nom.

    @param path      Fichier.
    @param offset    Décalage du jeton, en octets.
    @param spelling  Ancien nom.
    @param file_rows Lignes de la table dont la portée couvre ce fichier.
    @param root      Racine de l'arbre (pour savoir si une portée est explicite).
    @return Le nouveau nom, ou None si le contexte ne tranche pas.
    """
    if path not in _content_cache:
        with open(path, "rb") as handle:
            _content_cache[path] = handle.read()
    before = _content_cache[path][max(0, offset - 200):offset].rstrip()

    owner_match = _IDENTIFIER_BEFORE_SCOPE.search(before)
    retained = []
    for row in file_rows:
        if row.old_short != spelling or row.kind == "token":
            continue

        owner = row.old_name.rsplit("::", 1)[0].split("::")[-1].replace("()", "") if "::" in row.old_name else ""
        if owner_match is not None:
            if row.kind in _OWNED_KINDS and owner == owner_match.group(1).decode():
                retained.append(row)
            continue

        if not row.scope:
            continue
        if before.endswith(b".") or before.endswith(b"->"):
            if row.kind in _MEMBER_KINDS:
                retained.append(row)
        elif row.kind not in _OWNED_KINDS or row.kind == "enumerator":
            retained.append(row)

    new_names = {row.new_name for row in retained}
    if len(new_names) == 1:
        return next(iter(new_names))
    return None


# (24/12) Directives où un nom n'est jamais une valeur de la table : le préprocesseur ne voit
# ni les énumérations ni les variables (`#if defined(NK_DEBUG)` est une option de construction).
_DIRECTIVE_WITHOUT_CODE = re.compile(
    rb"^\s*#\s*(if|ifdef|ifndef|elif|elifdef|elifndef|undef|include|include_next|import|pragma|error|warning|line)\b")
_DEFINE_NAME = re.compile(rb"^\s*#\s*define\s*$")                # le nom de la macro elle-même
_DEFINE_PARAMETERS = re.compile(rb"^\s*#\s*define\s+\w+\([^)]*$")  # ses paramètres
_MACRO_DEFINITION = re.compile(rb"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_][A-Za-z0-9_]*)", re.MULTILINE)


def _logical_line_head(content, offset):
    """
    @brief Le début de la ligne logique (suites `\\` comprises) jusqu'au jeton.
    @param content Contenu du fichier, en octets.
    @param offset  Décalage du jeton.
    @return Les octets de la ligne logique avant le jeton.
    """
    start = content.rfind(b"\n", 0, offset) + 1
    while start > 0:
        previous_end = start - 1                          # le \n de la ligne précédente
        previous = content[:previous_end].rstrip(b"\r")
        if not previous.endswith(b"\\"):
            break
        start = content.rfind(b"\n", 0, previous_end) + 1
    return content[start:offset]


def _text_refusal(path, offset, spelling, file_rows):
    """
    @brief Dit pourquoi un jeton que le compilateur n'a pas vu ne peut PAS être renommé
           comme texte (24/12, défaut vu pendant la refonte, NKMath).

    - dans une directive sans code (`#if defined(X)`, `#ifdef`, `#undef`, `#include`...),
      ou comme nom ou paramètre d'un `#define` : ce n'est pas une valeur de la table ;
    - qualifié par `Autre::` alors qu'aucune ligne de ce nom n'a `Autre` dans son nom
      qualifié : c'est l'homonyme d'une autre énumération ou d'une autre classe
      (`NkShaderStage::NK_VERTEX` pour une ligne `NkSLStage::NK_VERTEX`).

    @param path      Fichier.
    @param offset    Décalage du jeton, en octets.
    @param spelling  Ancien nom.
    @param file_rows Lignes de la table dont la portée couvre ce fichier.
    @return La raison du refus, ou None si le texte peut être renommé.
    """
    if path not in _content_cache:
        with open(path, "rb") as handle:
            _content_cache[path] = handle.read()
    content = _content_cache[path]

    head = _logical_line_head(content, offset)
    directive = _DIRECTIVE_WITHOUT_CODE.match(head)
    if directive is not None:
        return "directive #" + directive.group(1).decode()
    if _DEFINE_NAME.match(head):
        return "nom de macro"
    if _DEFINE_PARAMETERS.match(head):
        return "paramètre de macro"

    owner_match = _IDENTIFIER_BEFORE_SCOPE.search(content[max(0, offset - 200):offset].rstrip())
    if owner_match is not None:
        qualifier = owner_match.group(1).decode()
        owners = set()
        for row in file_rows:
            if row.old_short == spelling and row.kind != "token":
                owners.update(part.replace("()", "") for part in row.old_name.split("::")[:-1])
        owners |= {alias for owner in list(owners) for alias in _TYPE_ALIASES.get(owner, ())}
        if qualifier not in owners:
            return "qualifié par " + qualifier
    return None


def macro_names(paths):
    """
    @brief Les noms définis par `#define` dans des fichiers.
    @param paths Chemins des fichiers.
    @return Ensemble des noms de macros.
    """
    names = set()
    for path in paths:
        if path not in _content_cache:
            with open(path, "rb") as handle:
                _content_cache[path] = handle.read()
        names.update(match.group(1).decode() for match in _MACRO_DEFINITION.finditer(_content_cache[path]))
    return names


def names_in_strings(paths, names):
    """
    @brief Les noms écrits dans une chaîne de caractères (`"NK_GPU"`, `"NK_GPU=vulkan"`) d'un des fichiers.
    @param paths Chemins des fichiers.
    @param names Noms à chercher.
    @return Ensemble des noms trouvés dans une chaîne.
    """
    found = set()
    if not names:
        return found
    pattern = re.compile(rb'"(' + b"|".join(re.escape(n.encode()) for n in sorted(names, key=len, reverse=True))
                         + rb')(?:"|=)')
    for path in paths:
        if path not in _content_cache:
            with open(path, "rb") as handle:
                _content_cache[path] = handle.read()
        found.update(match.group(1).decode() for match in pattern.finditer(_content_cache[path]))
    return found


def apply_edits(path, edits):
    """
    @brief Écrit les remplacements dans un fichier, en octets (encodage et fins de
           ligne inchangés).
    @param path  Chemin du fichier.
    @param edits Liste triée de (début, ancien, nouveau).
    """
    with open(path, "rb") as handle:
        content = handle.read()

    pieces = []
    cursor = 0
    for start, old, new in edits:
        old_bytes = old.encode("utf-8")
        end = start + len(old_bytes)
        if content[start:end] != old_bytes:
            raise RuntimeError(f"{path} : octet {start}, attendu {old!r}, lu {content[start:end]!r}")
        if start < cursor:
            raise RuntimeError(f"{path} : remplacements qui se chevauchent à l'octet {start}")
        pieces.append(content[cursor:start])
        pieces.append(new.encode("utf-8"))
        cursor = end
    pieces.append(content[cursor:])

    with open(path, "wb") as handle:
        handle.write(b"".join(pieces))


def command_apply(options):
    root = os.path.abspath(options.root)
    rows = load_table(options.table, options.module)
    if not rows:
        print("table vide pour ce filtre : rien à faire")
        return 0
    for row in rows:
        row.scope_key = normalize_path(os.path.join(root, row.scope)) if row.scope else ""

    # (24/12) Noms qui ne se renomment jamais comme texte : homonymes vus par le compilateur,
    # macros définies dans un fichier candidat (sauf si la table renomme la macro elle-même).
    blocked = set()

    def distinctive_for(file_key):
        """Les noms distinctifs des seules lignes dont la portée contient ce fichier (24/12)."""
        names = {row.old_short for row in rows if row.covers(file_key)}
        return {old: new for old, new in distinctive.items() if old in names and old not in blocked}

    # (24/12) Commentaires : une valeur d'énumération écrite comme un mot (`ProggyClean`, nom de
    # police dans la prose) ne s'y remplace pas seule ; seulement en majuscules soulignées
    # (`NK_KEY_ESCAPE`) ou qualifiée par son type (`NkEmbeddedFontId::ProggyClean`).
    enumerator_only = {}
    for row in rows:
        enumerator_only[row.old_short] = enumerator_only.get(row.old_short, True) and row.kind == "enumerator"

    # (24/12) Un nom écrit aussi dans une chaîne (`getenv("NK_GPU")`, `"NK_KEY_PRESSED"`) a une seconde vie de
    # texte : un commentaire qui le cite parle peut-être de la variable d'environnement ou du format écrit.
    string_names = set()

    def comment_names(names_here):
        return {old: new for old, new in names_here.items()
                if not (enumerator_only.get(old) and "_" not in old) and old not in string_names}

    def qualified_for(file_key):
        result = {}
        for row in rows:
            parts = row.old_name.split("::")
            if row.kind == "enumerator" and len(parts) >= 2 and row.covers(file_key):
                result[(parts[-2], row.old_short)] = row.new_name
                for alias in _TYPE_ALIASES.get(parts[-2], ()):
                    result[(alias, row.old_short)] = row.new_name
        return result

    db_path = options.db or os.path.join(root, "Build", "compile_commands.json")
    database = CompileDatabase(db_path, options.db_root or root, root)
    if getattr(options, "file_table", None):
        from nk_rename_files import load_table as load_file_table
        moved = database.apply_file_renames(load_file_table(options.file_table))
        print(f"table des fichiers : {moved} unité(s) suivie(s) sous leur nouveau nom")
    distinctive = distinctive_names(rows)
    comment_only = set()
    candidates = find_candidates(root, rows, distinctive, comment_only)
    candidate_keys = {normalize_path(path): path for path in candidates}

    # 1. Le compilateur : un travail par fichier candidat.
    jobs = []
    for path, file_rows in sorted(candidates.items()):
        arguments = database.arguments_for(path)
        is_header = False
        if arguments is None:
            arguments = database.arguments_near(path)
            is_header = path.lower().endswith((".h", ".hpp", ".inl"))
        # Toutes les lignes de la même portée : un fichier peut renommer dans ses en-têtes.
        jobs.append((path, arguments, is_header))

    print(f"{len(rows)} lignes, {len(jobs)} fichiers candidats", flush=True)

    cache = getattr(options, "cache", None)
    if cache:
        cache = os.path.abspath(cache)
        os.makedirs(cache, exist_ok=True)
    pattern = None if os.environ.get("NK_RENAME_PRUNE") == "0" else build_hit_pattern(candidates, rows)
    shared = (rows, set(candidate_keys), pattern, cache)

    if options.jobs > 1 and len(jobs) > 1:
        with multiprocessing.Pool(options.jobs, initializer=_init_worker, initargs=shared) as pool:
            results = pool.map(_run_job, jobs, chunksize=1)
    else:
        _init_worker(*shared)
        results = [_run_job(job) for job in jobs]
    if cache:
        print(f"cache : {sum(1 for r in results if r.get('cached'))} analyse(s) reprise(s) sur {len(results)}")

    edits = {}
    covered = set()
    conflicts = []
    report_lines = []
    for job, result in zip(jobs, results):
        covered |= result["covered"]
        for key, value in result["edits"].items():
            if key in edits and edits[key] != value:
                conflicts.append((key, edits[key], value))
            edits[key] = value
        if result["error"]:
            relative = os.path.relpath(job[0], root).replace("\\", "/")
            report_lines.append(f"parse_error\t{relative}\t{result['error']}\t")

    macro_rows = {row.old_short for row in rows if row.kind == "macro"}
    homonyms = set().union(*(result["homonyms"] for result in results)) if results else set()
    blocked |= (homonyms | macro_names(candidates)) - macro_rows
    string_names |= names_in_strings(candidates, set(distinctive))
    for name in sorted(string_names):
        report_lines.append(f"string_name\t\t{name}\tcité dans une chaîne : commentaires non touchés")
    for name in sorted(blocked & set(distinctive)):
        report_lines.append(f"not_distinctive\t\t{name}\thomonyme ou macro")

    # 2. Les jetons que le compilateur n'a pas vus, et les commentaires.
    totals = {"compiler": len(edits), "text": 0, "comment": 0}
    unresolved = 0
    refused = 0
    for file_key, path in sorted(candidate_keys.items()):
        relative = os.path.relpath(path, root).replace("\\", "/")
        # (24/12) Jetons et noms distinctifs : ceux des lignes de la portée de CE fichier seulement.
        token_rows = {row.old_short: row for row in candidates[path] if row.kind == "token"}
        distinctive_here = distinctive_for(file_key)
        identifiers, comment_edits = _scan_tokens(path, candidates[path], comment_names(distinctive_here),
                                                  qualified_for(file_key))

        for offset, spelling, line in identifiers:
            if (file_key, offset) in covered:
                continue
            if spelling in token_rows:
                edits[(file_key, offset)] = (spelling, token_rows[spelling].new_name)
                totals["text"] += 1
                report_lines.append(f"token\t{relative}:{line}\t{spelling}\t{token_rows[spelling].new_name}")
            elif (refusal := _text_refusal(path, offset, spelling, candidates[path])) is not None:
                unresolved += 1
                refused += 1
                report_lines.append(f"refused\t{relative}:{line}\t{spelling}\t{refusal}")
            elif spelling in distinctive_here:
                edits[(file_key, offset)] = (spelling, distinctive_here[spelling])
                totals["text"] += 1
                report_lines.append(f"text\t{relative}:{line}\t{spelling}\t{distinctive_here[spelling]}")
            else:
                new_name = _context_fallback(path, offset, spelling, candidates[path], root)
                if new_name is not None:
                    edits[(file_key, offset)] = (spelling, new_name)
                    totals["text"] += 1
                    report_lines.append(f"context\t{relative}:{line}\t{spelling}\t{new_name}")
                else:
                    unresolved += 1
                    report_lines.append(f"unresolved\t{relative}:{line}\t{spelling}\t")

        for offset, (old, new) in comment_edits.items():
            edits[(file_key, offset)] = (old, new)
            totals["comment"] += 1

    # 3. Les fichiers qui ne citent un nom distinctif que dans leurs commentaires.
    for path in sorted(comment_only):
        file_key = normalize_path(path)
        candidate_keys[file_key] = path
        _identifiers, comment_edits = _scan_tokens(path, [], comment_names(distinctive_for(file_key)),
                                                   qualified_for(file_key))
        for offset, (old, new) in comment_edits.items():
            edits[(file_key, offset)] = (old, new)
            totals["comment"] += 1

    for key, first, second in conflicts:
        report_lines.append(f"conflict\t{key[0]}@{key[1]}\t{first}\t{second}")

    print(f"remplacements : compilateur {totals['compiler']}, texte {totals['text']}, "
          f"commentaires {totals['comment']} ; non résolus {unresolved} (dont refusés {refused}) ; "
          f"non distinctifs {len(blocked & set(distinctive))} ; conflits {len(conflicts)}"
          + (" (essai, rien écrit)" if options.dry_run else ""))

    if options.report:
        with open(options.report, "w", encoding="utf-8") as handle:
            handle.write("mode\tlocation\told\tnew\n")
            handle.write("\n".join(report_lines) + "\n")

    if conflicts:
        print("conflits : rien n'est écrit")
        return 1

    if not options.dry_run:
        by_file = {}
        for (file_key, offset), (old, new) in edits.items():
            by_file.setdefault(file_key, []).append((offset, old, new))
        for file_key, file_edits in by_file.items():
            apply_edits(candidate_keys.get(file_key, file_key), sorted(file_edits))
    return 0



def command_check(options):
    root = os.path.abspath(options.root)
    rows = load_table(options.table, options.module)
    candidates = find_candidates(root, rows)
    remaining = {}
    for path, file_rows in candidates.items():
        for row in file_rows:
            if row.kind in ("local", "parameter"):
                continue
            remaining.setdefault(row.old_short, []).append(os.path.relpath(path, root))
    for old_short, paths in sorted(remaining.items()):
        print(f"{old_short} : {len(paths)} fichier(s), ex. {paths[0]}")
    print(f"{len(remaining)} ancien(s) nom(s) encore présents (texte, homonymes compris)")
    return 0


def main():
    parser = argparse.ArgumentParser(description="Renommage rejouable d'après la table.")
    sub = parser.add_subparsers(dest="command", required=True)

    for name in ("apply", "check"):
        command = sub.add_parser(name)
        command.add_argument("root", help="racine de l'arbre à renommer")
        command.add_argument("--table", default=os.path.join(_TOOL_DIR, "rename_table.tsv"))
        command.add_argument("--module", default=None, help="ne traiter que ce module")
        if name == "apply":
            command.add_argument("--db", default=None)
            command.add_argument("--db-root", default=None)
            command.add_argument("--dry-run", action="store_true")
            command.add_argument("--jobs", type=int, default=4)
            command.add_argument("--report", default=None)
            command.add_argument("--cache", default=None,
                                 help="dossier de cache des analyses : un essai puis l'application, sans réanalyser")
            # (25/12) Une base écrite avant un renommage de fichiers cite les anciens noms : sans cette table,
            # les fichiers renommés n'avaient pas d'arguments de compilation et ne passaient qu'au repli texte.
            command.add_argument("--file-table", default=None,
                                 help="table des noms de fichiers (nk_rename_files.py) : suit les unités renommées")
            command.add_argument("--all-modules", action="store_true",
                                 help="toutes les lignes de la table, sans --module (rejeu du chef de la refonte)")

    options = parser.parse_args()
    if options.command == "apply":
        # (24/12, décision du coordinateur) Un renommage se fait module par module : sans
        # --module, l'outil refuse, sauf demande explicite (--all-modules, rejeu des tables).
        if not options.module and not options.all_modules:
            print("nk_rename apply : --module <Module> est obligatoire (ou --all-modules pour un rejeu)")
            return 2
        return command_apply(options)
    return command_check(options)


if __name__ == "__main__":
    sys.exit(main())
