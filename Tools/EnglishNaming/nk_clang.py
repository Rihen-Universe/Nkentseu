# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Accès au compilateur (libclang) pour les outils de nommage.

Rôle : analyser un fichier C++ avec les mêmes réglages que la construction, et
donner, pour un curseur de l'arbre syntaxique, son nom qualifié et son genre
(classe, méthode, variable locale...) dans le vocabulaire de la table de
correspondance.

libclang vient de MSYS2 (`C:/msys64/ucrt64/bin/libclang.dll`) avec ses liaisons
Python (`clang.cindex`) : l'outil se lance avec `C:/msys64/ucrt64/bin/python`.
"""

import os

import clang.cindex as cindex

from nk_compile_db import is_private, normalize_path


# Genre d'un curseur, dans le vocabulaire de la table (colonne `kind`).
_KIND_NAMES = {
    cindex.CursorKind.CLASS_DECL: "class",
    cindex.CursorKind.CLASS_TEMPLATE: "class",
    cindex.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION: "class",
    cindex.CursorKind.STRUCT_DECL: "struct",
    cindex.CursorKind.UNION_DECL: "union",
    cindex.CursorKind.ENUM_DECL: "enum",
    cindex.CursorKind.ENUM_CONSTANT_DECL: "enumerator",
    cindex.CursorKind.FUNCTION_DECL: "function",
    cindex.CursorKind.FUNCTION_TEMPLATE: "function",
    cindex.CursorKind.CXX_METHOD: "method",
    cindex.CursorKind.FIELD_DECL: "field",
    cindex.CursorKind.VAR_DECL: "variable",
    cindex.CursorKind.PARM_DECL: "parameter",
    cindex.CursorKind.TYPEDEF_DECL: "typedef",
    cindex.CursorKind.TYPE_ALIAS_DECL: "typedef",
    cindex.CursorKind.TYPE_ALIAS_TEMPLATE_DECL: "typedef",
    cindex.CursorKind.NAMESPACE: "namespace",
    cindex.CursorKind.MACRO_DEFINITION: "macro",
    cindex.CursorKind.TEMPLATE_TYPE_PARAMETER: "template_parameter",
    cindex.CursorKind.TEMPLATE_NON_TYPE_PARAMETER: "template_parameter",
}

# Curseurs qui portent le nom de leur classe (constructeur, destructeur) : ils suivent
# le renommage de la classe et ne figurent pas eux-mêmes dans la table.
CLASS_NAMED_KINDS = {
    cindex.CursorKind.CONSTRUCTOR,
    cindex.CursorKind.DESTRUCTOR,
}

# Options d'analyse : garder les macros (pour les voir) et ne pas s'arrêter aux erreurs.
PARSE_OPTIONS = (
    cindex.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD
    | cindex.TranslationUnit.PARSE_INCOMPLETE
)

_index = None


def lower_own_priority():
    """
    @brief Passe le processus courant en priorité basse (Windows : IDLE).

    Les analyses durent longtemps et la machine sert à d'autres travaux (entraînement,
    constructions) : l'outil ne doit prendre que le temps processeur libre.
    """
    if os.name != "nt":
        return
    import ctypes

    idle_priority_class = 0x00000040
    kernel32 = ctypes.windll.kernel32
    kernel32.SetPriorityClass(kernel32.GetCurrentProcess(), idle_priority_class)


lower_own_priority()


_resource_dir = None


def resource_dir():
    """
    @brief Dossier des en-têtes internes du compilateur (`clang -print-resource-dir`).
    @return Chemin du dossier, demandé une fois au pilote clang puis gardé.
    """
    global _resource_dir
    if _resource_dir is None:
        import subprocess

        result = subprocess.run(["clang", "-print-resource-dir"], capture_output=True, text=True)
        _resource_dir = result.stdout.strip()
    return _resource_dir


def module_cursors(unit, directory):
    """
    @brief Parcourt les curseurs d'une unité situés dans les fichiers d'un dossier.

    Les en-têtes du système (windows.h...) ne sont pas descendus : le parcours ne
    s'enfonce que sous les curseurs de premier niveau dont le fichier est dans le
    dossier. C'est ce qui rend l'outil rapide.

    @param unit      Unité de traduction.
    @param directory Dossier dont on veut les curseurs.
    @return Générateur de curseurs (parcours préfixe).
    """
    for top in unit.cursor.get_children():
        file_key = location_file(top)
        if not file_key or not is_under(file_key, directory):
            continue
        for cursor in top.walk_preorder():
            yield cursor


def get_index():
    """
    @brief Index libclang partagé par tout le processus (créé au premier appel).
    @return Instance de cindex.Index.
    """
    global _index
    if _index is None:
        _index = cindex.Index.create()
    return _index


def parse(file_path, arguments, header=False):
    """
    @brief Analyse un fichier C++ et rend son unité de traduction.
    @param file_path Chemin du fichier.
    @param arguments Arguments de compilation (sans compilateur ni fichier).
    @param header    Vrai pour un en-tête analysé seul : on force le C++.
    @return Tuple (unité de traduction, liste des diagnostics d'erreur en texte).
    """
    final_arguments = list(arguments)
    if header:
        final_arguments = ["-x", "c++-header"] + final_arguments

    # libclang ne connaît pas seul le dossier de ses en-têtes internes (mm_malloc.h,
    # x86intrin.h...) : on le lui donne, comme le pilote clang le fait.
    final_arguments += ["-resource-dir", resource_dir()]

    # Les avertissements ne nous servent pas ici : seules les erreurs comptent.
    final_arguments.append("-w")

    unit = get_index().parse(file_path, args=final_arguments, options=PARSE_OPTIONS)
    errors = []
    for diagnostic in unit.diagnostics:
        if diagnostic.severity >= cindex.Diagnostic.Error:
            errors.append(str(diagnostic))
    return unit, errors


def kind_name(cursor):
    """
    @brief Genre d'un curseur dans le vocabulaire de la table.
    @param cursor Curseur libclang.
    @return "class", "method", "field"... ; une variable locale donne "local".
            None si le curseur n'est pas une déclaration nommable.
    """
    name = _KIND_NAMES.get(cursor.kind)
    if name == "variable":
        parent = cursor.semantic_parent
        if parent is not None and parent.kind in (
            cindex.CursorKind.FUNCTION_DECL,
            cindex.CursorKind.CXX_METHOD,
            cindex.CursorKind.CONSTRUCTOR,
            cindex.CursorKind.DESTRUCTOR,
            cindex.CursorKind.FUNCTION_TEMPLATE,
            cindex.CursorKind.LAMBDA_EXPR,
        ):
            return "local"
    return name


def qualified_name(cursor):
    """
    @brief Nom qualifié d'une déclaration : `nkentseu::NkFoo::Bar`.

    Les fonctions apparaissent dans la chaîne avec `()` pour distinguer une variable
    locale (`nkentseu::NkFoo::Bar()::size`) d'un membre. Les espaces de noms anonymes
    s'écrivent `(anonymous)`.

    @param cursor Curseur de déclaration.
    @return Chaîne qualifiée.
    """
    parts = []
    current = cursor
    while current is not None and current.kind != cindex.CursorKind.TRANSLATION_UNIT:
        # Un bloc `extern "C" { }` n'est pas une portée de nom : on le saute.
        if current.kind == cindex.CursorKind.LINKAGE_SPEC:
            current = current.semantic_parent
            continue

        spelling = current.spelling or "(anonymous)"

        # « (lambda at D:/.../f.cpp:12:5) » porte un chemin et une ligne qui changent
        # d'un arbre à l'autre : le nom qualifié doit rester rejouable.
        if spelling.startswith("(") and " at " in spelling:
            spelling = spelling.split(" at ", 1)[0] + ")"

        if current is not cursor and current.kind in (
            cindex.CursorKind.FUNCTION_DECL,
            cindex.CursorKind.CXX_METHOD,
            cindex.CursorKind.CONSTRUCTOR,
            cindex.CursorKind.DESTRUCTOR,
            cindex.CursorKind.FUNCTION_TEMPLATE,
        ):
            spelling += "()"
        parts.append(spelling)
        current = current.semantic_parent
    return "::".join(reversed(parts))


_spelling_function = None


def spelling_location(location):
    """
    @brief Position d'ÉCRITURE d'un emplacement : là où le texte se trouve vraiment.

    Pour un nom passé en argument d'une macro (`ASSERT_TRUE(Egal(a, b))`), la position
    ordinaire (d'expansion) est celle de la macro ; la position d'écriture est celle de
    `Egal` dans le fichier. C'est elle qu'il faut modifier.

    @param location SourceLocation libclang.
    @return Tuple (fichier normalisé ou "", décalage en octets).
    """
    global _spelling_function
    import ctypes

    if _spelling_function is None:
        function = cindex.conf.lib.clang_getSpellingLocation
        function.argtypes = [
            cindex.SourceLocation,
            ctypes.POINTER(cindex.c_object_p),
            ctypes.POINTER(ctypes.c_uint),
            ctypes.POINTER(ctypes.c_uint),
            ctypes.POINTER(ctypes.c_uint),
        ]
        function.restype = None
        _spelling_function = function

    file_handle = cindex.c_object_p()
    line = ctypes.c_uint()
    column = ctypes.c_uint()
    offset = ctypes.c_uint()
    _spelling_function(location, ctypes.byref(file_handle), ctypes.byref(line),
                       ctypes.byref(column), ctypes.byref(offset))
    if not file_handle:
        return "", 0

    return normalize_path(cindex.File(file_handle).name), int(offset.value)


def location_file(cursor_or_token):
    """
    @brief Fichier (normalisé) où se trouve un curseur ou un jeton.
    @param cursor_or_token Curseur ou jeton libclang.
    @return Chemin normalisé, ou "" s'il n'a pas de fichier (intégré au compilateur).
    """
    location = cursor_or_token.location
    if location.file is None:
        return ""
    return normalize_path(location.file.name)


def is_under(path_normalized, directory):
    """
    @brief Vrai si un chemin normalisé est sous un dossier.
    @param path_normalized Chemin déjà passé par normalize_path.
    @param directory       Dossier (chemin quelconque).
    @return Booléen.
    """
    return path_normalized.startswith(normalize_path(directory) + "/")


def source_files(directory):
    """
    @brief Liste les fichiers C++ d'un dossier (récursif).
    @param directory Dossier racine.
    @return Liste triée de chemins (.h, .hpp, .inl, .cpp, .cc, .cxx).
    """
    extensions = (".h", ".hpp", ".inl", ".cpp", ".cc", ".cxx")
    found = []
    for root, dirs, files in os.walk(directory):
        dirs[:] = [name for name in dirs if not is_private(os.path.join(root, name))]
        if is_private(root):
            continue
        for name in files:
            if name.lower().endswith(extensions):
                found.append(os.path.join(root, name))
    return sorted(found)
