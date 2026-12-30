# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Les valeurs d'énumération d'un module, à la convention (CONVENTIONS_CODE.md § 5.1, décision de
Rodolf du 04/10/2026, rappelée le 24/12) : `NK_` + le nom du type SANS `Nk` + les mots de la
valeur en Upper_Snake_Case, même dans une `enum class`. Les sigles gardent leur écriture
(OpenGL, DX11, IK, UI, GPU).

    NkSocketDir::Input              -> NK_SocketDir_Input
    NkKeyType::LeftShift            -> NK_KeyType_Left_Shift
    NkEncodingType::NK_ASCII        -> NK_EncodingType_ASCII
    NkKeyType::Value0               -> NK_KeyType_Value_0
    NkFormat::NK_FORMAT_RGBA8_UNORM -> NK_Format_RGBA8_Unorm

Les constantes sont lues par le compilateur (libclang), comme nk_survey. L'outil écrit une table
au format de nk_rename (`tables/rename_<M>_enum.tsv`), qu'on applique en second passage :
    nk_rename.py apply <racine> --table Tools/EnglishNaming/tables/rename_<M>_enum.tsv ...

Une ligne porte une note quand il faut relire : nom écrit dans une chaîne du module (réflexion,
sérialisation, .nkgui : la lecture doit accepter aussi l'ancien nom), préfixe commun retiré.
Une valeur dont la proposition entre en collision n'a pas de ligne : elle est signalée.

`--check` rend 0 seulement si toutes les valeurs du module suivent la règle.

Usage :
    nk_enum_values.py <racine> --module NKEvent [--check] [--db ... --db-root ...]
"""

import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from nk_compile_db import is_private  # noqa: E402

# Les sigles, dans leur écriture usuelle. Une écriture en capitales seules se retrouve par sa
# forme en majuscules ; une écriture mêlée (OpenGL, iOS) se reconnaît aussi dans un nom en
# PascalCase.
ACRONYMS = (
    "OpenGL", "OpenGLES", "GLES", "GL", "DX", "D3D", "WebGPU", "WebGL", "SPIRV", "HLSL", "GLSL", "MSL", "NKSL", "WGSL",
    "EGL", "GLX", "WGL", "CGL", "X11", "XCB", "Win32", "UWP", "OpenXR", "VR", "AR", "MR", "XR", "VSync",
    "IK", "FK", "UI", "HUD", "GPU", "CPU", "RAM", "VRAM", "SIMD", "SSE", "AVX", "NEON", "ARM", "API", "SDK", "ABI",
    "RGB", "RGBA", "BGR", "BGRA", "ARGB", "ABGR", "HDR", "LDR", "SDR", "HSV", "HSL", "YUV", "SRGB", "PBR", "IBL",
    "BRDF", "MSAA", "FXAA", "TAA", "SMAA", "SSAO", "SSR", "LOD", "AABB", "OBB", "BVH", "SDF", "UV", "FFT",
    "ASCII", "UTF", "ID", "UUID", "GUID", "URL", "URI", "HTTP", "HTTPS", "TCP", "UDP", "IP", "IPv4", "IPv6", "DNS",
    "TLS", "SSL", "JSON", "XML", "YAML", "CSV", "HTML", "CSS", "SQL", "PNG", "JPEG", "JPG", "BMP", "TGA", "GIF",
    "WebP", "SVG", "PDF", "TTF", "OTF", "WAV", "MP", "OGG", "FLAC", "PCM", "ADPCM", "MIDI", "OBJ", "FBX", "glTF",
    "GLB", "USD", "STL", "PLY", "BC", "ETC", "ASTC", "DXT", "PVRTC", "IO", "OS", "iOS", "macOS", "tvOS", "watchOS",
    "visionOS", "POSIX", "WASM", "JS", "AI", "NPC", "FPS", "DPI", "PPI", "RTL", "LTR", "CRLF", "LF", "CR", "EOF",
    "OK", "ECS", "FSM", "TTS", "ASR", "LLM", "RNG", "CRC", "MD5", "SHA", "ZIP", "GZIP", "LZ4", "ZSTD", "MSVC",
    "GCC", "LLVM", "MinGW", "NaN", "USB", "HID", "BLE", "NFC", "GPS", "IMU", "OCR", "LSB", "MSB", "CPP",
    "GUI", "GLFW", "SDL", "TBN", "RHI", "LB", "RB", "LT", "RT", "LX", "LY", "RX", "RY", "DPad", "OEM", "SPH", "PCF", "PCSS", "CSM", "VSM", "ESM", "LUT", "HZB", "GI", "DDGI",
    # Rendu (NKRenderer, 25/12/2026) : effets, occlusion ambiante, tampons uniformes et de stockage, post-traitement,
    # débruiteurs OIDN et NRD, IK par CCD et IK du corps entier.
    "VFX", "AO", "UBO", "SSBO", "PP", "OIDN", "NRD", "CCD", "FBIK",
    # Formats d'image et compressions EXR (NKImage).
    "PPM", "PGM", "PBM", "QOI", "ICO", "EXR", "CDATA", "PI", "RLE", "ZIPS", "PIZ", "PXR", "DWAA", "DWAB",
    # Écritures figées qui ne sont pas des sigles : l'os B-Bone de Blender (NKAnima), la police
    # DejaVu ; CFF, le format des contours de police (NKFont).
    "BBone", "DejaVu", "CFF",
    # Marque écrite d'un bloc, comme OpenGL et OpenXR (NkProviderKind de NKConverse).
    "OpenAI",
    # (24/12) Multiéchantillonné, des nuanceurs (sampler2DMS, subpassInputMS ; NKSL).
    "MS",
    # Ordre des octets : petit et grand boutiste (UTF16_LE, UTF32_BE ; NKContainers).
    "LE", "BE",
    # Codecs, conteneurs et normes audio et vidéo (NKMedia, 24/12) : HEVC, MJPEG, MPEG(-2 ES), AVI, MOV,
    # FLV, IVF, OGV, TS (MPEG-TS), WebM ; SID (trame de silence AMR) ; SMPTE (matrice 240M).
    "HEVC", "MJPEG", "MPEG", "ES", "AVI", "MOV", "FLV", "IVF", "OGV", "TS", "WebM", "SID", "SMPTE",
    # Tailles d'image nommées et formats de photo (NKCamera, 24/12, refonte) : QVGA, VGA, HD, FHD,
    # HEIF, TIFF.
    "QVGA", "VGA", "HD", "FHD", "HEIF", "TIFF",
    # Sens d'enroulement d'une face, horaire et antihoraire (NkFrontFace de NKRHI, 25/12, refonte) ; plans et axes
    # d'un gizmo (GizmoAxis de NKRHI), et nœuds Separate XYZ et Combine XYZ des matériaux.
    "CW", "CCW", "XY", "XZ", "YZ", "XYZ",
)

# Mots que suit un nombre collé, comme un nom de type : Vec2, Mat4, Int32 (pas Vec_2).
_DIGIT_WORDS = {"Vec", "Mat", "Quat", "Int", "Uint", "Float", "Double", "Half", "Byte", "Char", "Bool", "Short",
                "Long",
                # (24/12) Types et fonctions des nuanceurs (NKSL) : ivec2, uvec3, dvec4, bvec2, dmat3, exp2, log2.
                "Ivec", "Uvec", "Dvec", "Bvec", "Dmat", "Exp", "Log",
                # (30/12/2026) Canal d'un format de pixels : Gray8, comme RGBA8 (NK_ImagePixelFormat_Gray8,
                # NK_ArImageFormat_Gray8 ; règle des chiffres collés décidée pour Gray_8).
                "Gray",
                # (30/12/2026) Le nombre de lobes fait le nom du filtre : Lanczos3 (CONVENTIONS_CODE.md § 5.1).
                "Lanczos"}
# Matrices non carrées : mat2x3, dmat4x2 s'écrivent Mat2x3, Dmat4x2 (pas Mat2_X3).
_MATRIX_WORDS = {"Mat", "Dmat"}
# Vecteurs et matrices : leur taille ne se sépare jamais d'eux, même écrite après un « _ ».
_VECTOR_WORDS = {"Vec", "Ivec", "Uvec", "Dvec", "Bvec", "Mat", "Dmat", "Quat",
                 "Gray",     # (30/12/2026) la taille du canal gris non plus : Gray_8 -> Gray8
                 "Lanczos"}  # (30/12/2026) ni le nombre de lobes du filtre : Lanczos_3 -> Lanczos3
# Comparaisons : après Op ou Cmp, LT, LE, GT, GE, EQ, NE sont des mots (Op_Le, Op_Ge), pas les sigles
# des gâchettes de manette (LT) ou de l'ordre des octets (LE).
_COMPARISONS = {"LT", "LE", "GT", "GE", "EQ", "NE"}
_COMPARISON_LEADS = {"Op", "Cmp"}
_BY_UPPER = {name.upper(): name for name in ACRONYMS}
_MIXED = sorted((name for name in ACRONYMS if name != name.upper()), key=len, reverse=True)

_PASCAL_TOKEN = re.compile(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|[0-9]+")
_SHORT_CODES = re.compile(r"^(?:[A-Z]{1,2}[0-9]+)+$")  # R8G8B8A8, F1, BC7, DX11, D3D12


def _raw_tokens(part):
    """
    @brief Découpe un morceau sans `_` en jetons bruts (sigles mêlés, mots, capitales, chiffres).
    @param part Morceau du nom.
    @return Liste de jetons.
    """
    if _SHORT_CODES.match(part):
        return [part]
    tokens = []
    index = 0
    while index < len(part):
        for name in _MIXED:
            end = index + len(name)
            if part.startswith(name, index) and (end == len(part) or not part[end].islower()):
                tokens.append(name)
                index = end
                break
        else:
            match = _PASCAL_TOKEN.match(part, index)
            if match is None:
                tokens.append(part[index])
                index += 1
            else:
                tokens.append(match.group())
                index = match.end()
    return tokens


# Mots collés des noms de touches et de manettes, en capitales : leur découpe ne se devine pas.
_GLUED = {"CAPSLOCK": ["Caps", "Lock"], "NUMLOCK": ["Num", "Lock"], "SCROLLLOCK": ["Scroll", "Lock"],
          "PAGEUP": ["Page", "Up"], "PAGEDOWN": ["Page", "Down"], "PRINTSCREEN": ["Print", "Screen"],
          "NUMPAD": ["Numpad"], "BACKSPACE": ["Backspace"],
          "B44A": ["B44A"]}  # compression EXR : un sigle collé, pas B44 puis A
for _side, _word_side in (("L", "Left"), ("R", "Right")):
    for _key in ("SHIFT", "CTRL", "CONTROL", "ALT", "SUPER", "WIN", "META", "GUI", "BRACKET", "STICK", "PAREN",
                 "BRACE", "CMD", "COMMAND", "OPTION", "TRIGGER", "BUMPER", "THUMB"):
        _GLUED[_side + _key] = [_word_side, _key[0] + _key[1:].lower()]


def _is_acronym(token):
    """
    @brief Dit si un jeton (sans ses chiffres de fin) est un sigle connu.
    @param token Jeton.
    @return true si c'est un sigle.
    """
    return token.rstrip("0123456789").upper() in _BY_UPPER


def _word(token):
    """
    @brief L'écriture d'un mot dans une valeur : le sigle dans son écriture, sinon une majuscule.
    @param token Jeton (lettres, éventuellement suivies de chiffres).
    @return Le mot écrit.
    """
    if _SHORT_CODES.match(token):
        return token
    letters = token.rstrip("0123456789")
    digits = token[len(letters):]
    # (28/12) « Arm » écrit avec une majuscule est le bras, pas le processeur ARM (qui s'écrit en capitales).
    if letters == "Arm":
        return token
    if letters.upper() in _BY_UPPER:
        return _BY_UPPER[letters.upper()] + digits
    if not letters:
        return token
    return letters[0].upper() + letters[1:].lower() + digits


# (24/12) Dossiers qui ne sont pas à nous ou pas construits : rangés hors service, code tiers (third_party/ de
# NKWindow : WebView2). Leurs énumérations ne suivent pas notre convention.
_NOT_OURS_NAMES = ("hors_service", "third_party", "thirdparty", "third-party", "3rdparty", "vendor")


def not_ours(path):
    """
    @brief Dit si un fichier vit dans un dossier hors service ou de code tiers.
    @param path Chemin du fichier.
    @return true pour un fichier à ne pas juger.
    """
    parts = path.replace("\\", "/").lower().split("/")
    return any(name in parts for name in _NOT_OURS_NAMES)


def words(name):
    """
    @brief Les mots d'un nom de valeur, quelle que soit sa forme (PascalCase, UPPER_SNAKE, mêlée).
    @param name Le nom, sans le préfixe NK_<Type>_.
    @return Liste de mots écrits selon la règle (Left, Shift, OpenGL, F1, 0, 2D...).
    """
    result = []
    for part in name.split("_"):
        if not part:
            continue
        # (24/12) Un vecteur ou une matrice coupé par « _ » se recolle : Ivec_2 -> Ivec2, Mat2_X3 -> Mat2x3
        # (sans quoi la sortie d'avant, Ivec_2 et Mat2_X3, passait encore pour conforme).
        if result and part.isdigit() and result[-1] in _VECTOR_WORDS:
            result[-1] += part
            continue
        if result and re.fullmatch(r"[Xx][0-9]+", part) and result[-1][-1:].isdigit() \
                and result[-1].rstrip("0123456789").capitalize() in _MATRIX_WORDS and "x" not in result[-1]:
            result[-1] += "x" + part[1:]
            continue
        if part.upper() == part and part.upper() in _GLUED:
            result.extend(_GLUED[part.upper()])
            continue
        tokens = _raw_tokens(part)
        merged = []
        index = 0
        while index < len(tokens):
            token = tokens[index]
            if token in ("X", "x") and merged and merged[-1][-1:].isdigit() \
                    and merged[-1].rstrip("0123456789").capitalize() in _MATRIX_WORDS \
                    and index + 1 < len(tokens) and tokens[index + 1].isdigit():
                merged[-1] = merged[-1] + "x" + tokens[index + 1]   # Mat2x3
                index += 2
                continue
            if token.isdigit():
                following = tokens[index + 1] if index + 1 < len(tokens) else ""
                previous = merged[-1] if merged else ""
                if previous and (len(previous) == 1 or _is_acronym(previous) or previous.capitalize() in _DIGIT_WORDS) \
                        and not previous[-1].isdigit():
                    merged[-1] = previous + token  # F1, UTF8, DX11, RGBA8, Vec2
                elif following == "D":
                    merged.append(token + "D")      # 2D, 3D
                    index += 1
                elif following[:1] == "D" and following[1:].isupper() and following[1:] in _BY_UPPER:
                    merged.append(token + "D")      # 2DMS : 2D puis MS
                    tokens[index + 1] = following[1:]
                else:
                    merged.append(token)            # Value_0
            else:
                merged.append(token)
            index += 1
        result.extend(_word(token) if not token[0].isdigit() else token for token in merged)
    for position in range(1, len(result)):
        if result[position].upper() in _COMPARISONS and result[position - 1] in _COMPARISON_LEADS:
            result[position] = result[position].capitalize()   # Op_Le, Cmp_Ne
    return result


def type_without_nk(type_name):
    """
    @brief Le nom du type sans son préfixe Nk.
    @param type_name Nom du type (NkKeyType).
    @return Le nom sans Nk (KeyType), ou le nom tel quel s'il n'en a pas.
    """
    if type_name.startswith("Nk") and len(type_name) > 2 and type_name[2].isupper():
        return type_name[2:]
    return type_name


def is_conform(value, type_name):
    """
    @brief Dit si une valeur suit la règle : NK_<Type sans Nk>_<Mots en Upper_Snake>.
    @param value     Nom de la valeur.
    @param type_name Nom du type énuméré.
    @return true si la valeur s'écrit exactement comme la règle la produit.
    """
    prefix = "NK_" + type_without_nk(type_name) + "_"
    if not value.startswith(prefix) or len(value) == len(prefix):
        return False
    rest = value[len(prefix):]
    return "_".join(words(rest)) == rest


def _strip_type(tokens, type_words):
    """
    @brief Retire en tête les mots du type (KEY_TYPE_ devant LEFT_SHIFT), sans tout retirer.
    @param tokens     Mots de la valeur.
    @param type_words Mots du type.
    @return Tuple (mots restants, true si retirés).
    """
    size = len(type_words)
    if size and len(tokens) > size and [t.upper() for t in tokens[:size]] == [t.upper() for t in type_words]:
        return tokens[size:], True
    return tokens, False


def propose(type_name, values):
    """
    @brief Propose le nouveau nom de chaque valeur d'une énumération.
    @param type_name Nom du type énuméré.
    @param values    Noms actuels des valeurs, dans l'ordre.
    @return Dictionnaire ancien -> (nouveau, note) ; nouveau vaut None en cas de collision.
    """
    short = type_without_nk(type_name)
    prefix = "NK_" + short + "_"
    type_words = words(short)
    staged = {}
    all_nk = True
    by_type = set()
    for value in values:
        if is_conform(value, type_name):
            staged[value] = None
            continue
        rest = value
        if rest.startswith(prefix):
            rest = rest[len(prefix):]
        elif rest.startswith(type_name) and len(rest) > len(type_name):
            rest = rest[len(type_name):].lstrip("_")
        elif rest.startswith(("NK_", "Nk_")):
            rest = rest[3:]
        else:
            all_nk = False
            if re.match(r"^[ke][A-Z]", rest):
                rest = rest[1:]  # kLeft, eLeft
        tokens, stripped = _strip_type(words(rest), type_words)
        if stripped:
            by_type.add(value)
        staged[value] = tokens

    note_common = ""
    # Le préfixe commun (MB_ de NK_MB_LEFT) se cherche parmi les valeurs qui n'ont pas déjà perdu
    # le nom du type (NK_MOUSE_BUTTON_MAX), et ne se retire que d'elles.
    lists = [tokens for value, tokens in staged.items() if tokens is not None and value not in by_type]
    if all_nk and len(lists) >= 2:
        common = 0
        while all(len(tokens) > common + 1 for tokens in lists) and \
                len({tokens[common].upper() for tokens in lists}) == 1:
            common += 1
        # (25/12/2026) Un préfixe que porte aussi une valeur DÉJÀ conforme ne se retire pas : elle ne sera pas
        # renommée, et le retirer des seules valeurs fautives casserait l'énumération en deux (seconde passe sur NKSL :
        # NK_SLOp_Op_Mov devenait NK_SLOp_MOV à côté de NK_SLOp_Op_Add ; NK_ShaderAnnotationKind_Type_Ivec_2,
        # NK_ShaderAnnotationKind_Ivec2 à côté de NK_ShaderAnnotationKind_Type_Vec2). Une valeur conforme qui ne le
        # porte pas (NK_MouseButton_Max à côté de NK_MB_LEFT) laisse le retrait se faire, comme avant.
        head = [t.upper() for t in lists[0][:common]]
        for value, tokens in staged.items():
            if common and tokens is None and value.startswith(prefix):
                if [t.upper() for t in words(value[len(prefix):])[:common]] == head:
                    common = 0
        if common:
            note_common = "préfixe commun retiré : " + "_".join(lists[0][:common])
            for value, tokens in staged.items():
                if tokens is not None and value not in by_type:
                    staged[value] = tokens[common:]

    result = {}
    taken = {value for value, tokens in staged.items() if tokens is None}
    proposals = {}
    for value, tokens in staged.items():
        if tokens is None:
            continue
        proposals[value] = prefix + "_".join(tokens)
    counts = {}
    for name in proposals.values():
        counts[name] = counts.get(name, 0) + 1
    for value, name in proposals.items():
        if counts[name] > 1 or name in taken:
            result[value] = (None, "collision : " + name)
        else:
            result[value] = (name, note_common)
    return result


# Noms génériques d'une énumération enveloppée dans une structure du même sens.
_WRAPPED_NAMES = {"Value", "Values", "Enum", "Type", "Kind", "E", "Code"}


def collect_enums(options, module_dir):
    """
    @brief Lit par le compilateur les énumérations définies dans le dossier du module.
    @param options    Options de la ligne de commande (db, db_root, header_include).
    @param module_dir Dossier du module.
    @return Tuple (liste de (fichier, nom qualifié du type, nom du type, [(valeur, nom qualifié)]),
            nombre d'énumérations anonymes, liste des analyses en erreur).
    """
    import clang.cindex as cindex
    import nk_clang
    from nk_compile_db import CompileDatabase, normalize_path

    tree_root = os.path.abspath(options.tree_root)
    db_path = options.db or os.path.join(tree_root, "Build", "compile_commands.json")
    database = CompileDatabase(db_path, options.db_root or tree_root, tree_root)

    enums = {}
    anonymous = set()
    failures = []
    visited = set()

    def harvest(unit):
        for cursor in nk_clang.module_cursors(unit, module_dir):
            file_key = nk_clang.location_file(cursor)
            if not file_key or not nk_clang.is_under(file_key, module_dir):
                continue
            visited.add(file_key)
            if cursor.kind != cindex.CursorKind.ENUM_DECL or not cursor.is_definition():
                continue
            if not_ours(file_key):
                continue
            key = (normalize_path(file_key), cursor.location.line, cursor.location.column)
            name = cursor.spelling
            if not name or name.startswith("(") or "unnamed" in name:
                anonymous.add(key)
                continue
            if key in enums:
                continue
            # Une énumération enveloppée (struct NkEventType { enum Value {...}; }) s'écrit
            # NkEventType::NK_...: le type que lit l'utilisateur est la structure.
            parent = cursor.semantic_parent
            if name in _WRAPPED_NAMES and parent is not None and parent.kind in (
                    cindex.CursorKind.STRUCT_DECL, cindex.CursorKind.CLASS_DECL) and parent.spelling:
                name = parent.spelling
            values = [(child.spelling, nk_clang.qualified_name(child)) for child in cursor.get_children()
                      if child.kind == cindex.CursorKind.ENUM_CONSTANT_DECL]
            enums[key] = (file_key, nk_clang.qualified_name(cursor), name, values)

    for source in database.files_under(module_dir):
        if not os.path.exists(source):
            continue
        try:
            unit, errors = nk_clang.parse(source, database.arguments_for(source))
        except cindex.TranslationUnitLoadError:
            failures.append((source, ["analyse impossible"]))
            continue
        if errors:
            failures.append((source, errors[:1]))
        harvest(unit)

    for header in nk_clang.source_files(module_dir):
        if normalize_path(header) in visited or header.lower().endswith((".cpp", ".cc", ".cxx", ".c")):
            continue
        if not_ours(header):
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
    return sorted(enums.values(), key=lambda item: (item[0], item[1])), len(anonymous), failures


def module_directory(root, module):
    """
    @brief Le dossier d'un module : celui qui porte son projet .jenga (jusqu'à trois niveaux).
    @param root   Racine de l'arbre.
    @param module Nom du module (NKEvent) ou chemin relatif.
    @return Chemin absolu du dossier.
    """
    if "/" in module or "\\" in module:
        return os.path.join(root, module)
    found = []
    for current, dirs, _files in os.walk(root):
        depth = os.path.relpath(current, root).count(os.sep)
        dirs[:] = [name for name in dirs if not is_private(os.path.join(current, name))]
        dirs[:] = [name for name in dirs if name not in ("Build", "Docs", "node_modules") and not name.startswith(".")]
        if module in dirs:
            path = os.path.join(current, module)
            if any(name.endswith(".jenga") for name in os.listdir(path)):
                found.append(path)
        if depth >= 2:
            dirs[:] = []
    if len(found) != 1:
        raise SystemExit(f"module {module} : {len(found)} dossier(s) avec un projet .jenga {found}")
    return found[0]


def literal_names(module_dir):
    """
    @brief Les chaînes littérales du module, pour repérer un nom de valeur écrit dans un fichier.
    @param module_dir Dossier du module.
    @return Ensemble des contenus de chaînes "..." trouvés dans le code.
    """
    found = set()
    pattern = re.compile(r'"([A-Za-z_][A-Za-z0-9_]*)"')
    for current, dirs, files in os.walk(module_dir):
        dirs[:] = [name for name in dirs
                   if name.lower() not in _NOT_OURS_NAMES and not is_private(os.path.join(current, name))]
        if is_private(current):
            continue
        for name in files:
            if name.lower().endswith((".h", ".hpp", ".inl", ".cpp", ".cc", ".c", ".mm")):
                with open(os.path.join(current, name), encoding="utf-8", errors="replace") as handle:
                    found.update(pattern.findall(handle.read()))
    return found


def main():
    parser = argparse.ArgumentParser(description="Valeurs d'énumération à la convention NK_<Type>_<Mots>.")
    parser.add_argument("tree_root")
    parser.add_argument("--module", required=True, help="nom du module (NKEvent) ou chemin relatif")
    parser.add_argument("--check", action="store_true", help="rend 0 seulement si tout est conforme ; n'écrit rien")
    parser.add_argument("--out", default=None, help="table écrite (défaut : tables/rename_<M>_enum.tsv)")
    parser.add_argument("--db", default=None)
    parser.add_argument("--db-root", default=None)
    parser.add_argument("--header-include", action="append", default=[])
    options = parser.parse_args()

    root = os.path.abspath(options.tree_root)
    module_dir = module_directory(root, options.module)
    module = os.path.basename(module_dir.rstrip("/\\"))
    enums, anonymous, failures = collect_enums(options, module_dir)
    literals = literal_names(module_dir)

    total = conform = 0
    faults = []
    rows = []
    collisions = []
    for file_key, qualified_type, type_name, values in enums:
        names = [value for value, _qualified in values]
        proposals = propose(type_name, names)
        relative = os.path.relpath(file_key, root).replace("\\", "/")
        scope = relative if ("(anonymous)" in qualified_type or relative.lower().endswith((".cpp", ".cc", ".c"))) else ""
        for value, qualified in values:
            total += 1
            if is_conform(value, type_name):
                conform += 1
                continue
            faults.append(f"{relative} : {qualified_type}::{value}")
            new_name, note = proposals[value]
            if new_name is None:
                collisions.append(f"{qualified} ({note})")
                continue
            notes = [note] if note else []
            if value in literals:
                notes.append("nom écrit dans une chaîne du module : la lecture garde l'ancien nom")
            rows.append((module, "enumerator", qualified, new_name, scope, " ; ".join(notes)))

    if not options.check:
        out = options.out or os.path.join(root, "Tools", "EnglishNaming", "tables", f"rename_{module}_enum.tsv")
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, "w", encoding="utf-8", newline="\n") as handle:
            handle.write("module\tkind\told_name\tnew_name\tscope\tnote\n")
            for row in rows:
                handle.write("\t".join(row) + "\n")
        # (24/12) Une table écrite sur un autre disque que la racine n'a pas de chemin relatif.
        shown = os.path.relpath(out, root) if os.path.splitdrive(os.path.abspath(out))[0].lower() == \
            os.path.splitdrive(os.path.abspath(root))[0].lower() else os.path.abspath(out)
        print(f"table : {shown} ({len(rows)} ligne(s))")
    else:
        for fault in faults[:20]:
            print("non conforme :", fault)
        if len(faults) > 20:
            print(f"... et {len(faults) - 20} autre(s)")
    for collision in collisions:
        print("collision (pas de ligne) :", collision)
    for source, errors in failures[:5]:
        print("analyse en erreur :", source, errors[0] if errors else "")
    print(f"{module} : {conform}/{total} valeurs conformes ; énumérations {len(enums)}, anonymes {anonymous} ; "
          f"collisions {len(collisions)} ; analyses en erreur {len(failures)}")
    if options.check:
        return 0 if conform == total and not failures else 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
