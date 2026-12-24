# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_rename.py : le repli « texte » ne renomme pas les homonymes (24/12).

Un petit arbre est écrit dans un dossier temporaire, avec sa base de compilation ; la table
renomme les valeurs de NkLogLevel et de NkPatternToken. Le compilateur voit `use.cpp` ; le
code sous `#if defined(NK_PLATFORM_ABSENTE)` ne se voit que comme texte. Sont attendus :
- les valeurs de la table renommées, compilées ou non, qualifiées ou non ;
- intacts : l'homonyme d'une autre énumération (NkStreamType::NK_ERROR, vu ou non, et dans
  un commentaire), un `#if defined(NK_DEBUG_LEVEL)`, la macro NK_LITERAL et ses appels,
  une valeur qualifiée par un type inconnu (NkShaderStage::NK_PATTERN_END), un nom de police
  dans la prose d'un commentaire (ProggyClean.ttf), remplacé seulement sous sa forme qualifiée ;
  dans un commentaire, une valeur qualifiée par un autre type (NkGraphicsApi::NK_VULKAN_X, casse voisine).
- renommée : une valeur qualifiée par un ALIAS du type (NkJeton::NK_PATTERN_END), code non compilé et commentaire.
- sans --module, nk_rename refuse de tourner (code 2).

Usage : python banc_nk_rename.py [--tool chemin/nk_rename.py]
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

FILES = {
    "a/NkLog.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    enum class NkLogLevel { NK_ERROR, NK_DEBUG_LEVEL };\n"
        "    enum class NkPatternToken { NK_LITERAL, NK_PATTERN_END };\n"
        "    enum class NkEmbeddedFontId { ProggyClean, Roboto };\n"
        "    // Police par défaut : Resources/Fonts/ProggyClean.ttf, voir NkEmbeddedFontId::ProggyClean.\n"
        "    // NK_PATTERN_END termine le motif.\n"
        "}\n"
    ),
    "b/NkStream.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    // NK_ERROR : l'erreur du flux, pas celle du journal.\n"
        "    enum NkStreamType { NK_OUTPUT, NK_ERROR };\n"
        "#if defined(NK_PLATFORM_ABSENTE)\n"
        "    inline NkStreamType FluxParDefaut() { return NK_ERROR; }\n"
        "#endif\n"
        "}\n"
    ),
    "c/NkMacros.h": (
        "#pragma once\n"
        "#if defined(NK_PLATFORM_ABSENTE)\n"
        "#define NK_LITERAL(CharT, str) str\n"
        "#endif\n"
    ),
    # (24/12, vague 1) Les balises qui nomment le symbole : un nom distinctif (NkChose) est mis à jour dans
    # `@class`, un mot simple (Remplir) ne l'est PAS dans `@fn` : les balises se posent APRÈS le renommage.
    "d/NkTags.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    /**\n"
        "     * @class NkChose\n"
        "     * @brief Une chose.\n"
        "     */\n"
        "    class NkChose {\n"
        "    public:\n"
        "        /**\n"
        "         * @fn Remplir\n"
        "         * @brief Remplit.\n"
        "         */\n"
        "        void Remplir() {}\n"
        "    };\n"
        "}\n"
    ),
    "d/tags.cpp": (
        "#include \"d/NkTags.h\"\n"
        "void Tags() { nkentseu::NkChose chose; chose.Remplir(); }\n"
    ),
    # (24/12) Un nom aussi écrit dans une chaîne (variable d'environnement) : ses commentaires ne bougent pas.
    "e/NkEnv.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    enum class NkGpuKind { NK_GPU_ENV, NK_CPU_ENV };\n"
        "    // Choisir le dorsal : NK_GPU_ENV=vulkan dans l'environnement.\n"
        "    inline const char* NomVariable() { return \"NK_GPU_ENV\"; }\n"
        "}\n"
    ),
    # (24/12) Un commentaire qui qualifie le nom par un AUTRE type (casse voisine : NkGraphicsApi de NKPlatform
    # contre NkGraphicsAPI de NKCore) parle de l'autre énumération : il ne bouge pas.
    "f/NkGfx.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    enum class NkGraphicsAPI { NK_VULKAN_X, NK_METAL_X };\n"
        "    // Autre énumération : NkGraphicsApi::NK_VULKAN_X ne bouge pas.\n"
        "    // NK_VULKAN_X seul, nkentseu::NkGraphicsAPI::NK_METAL_X et NkGraphicsAPI :: NK_METAL_X bougent.\n"
        "}\n"
    ),
    # (24/12) Un alias du type (`using NkJeton = NkPatternToken;`, comme NkShaderStage pour NkSLStage) : ses
    # valeurs qualifiées sont les mêmes, renommées même là où le compilateur ne voit rien.
    "g/NkAlias.h": (
        "#pragma once\n"
        "#include \"a/NkLog.h\"\n"
        "namespace nkentseu {\n"
        "    using NkJeton = NkPatternToken;\n"
        "#if defined(NK_ALIAS_ABSENT)\n"
        "    inline NkJeton Fin() { return NkJeton::NK_PATTERN_END; }\n"
        "#endif\n"
        "    // Voir NkJeton::NK_PATTERN_END.\n"
        "}\n"
    ),
    "a/use.cpp": (
        "#include \"a/NkLog.h\"\n"
        "#include \"b/NkStream.h\"\n"
        "namespace nkentseu {\n"
        "int Use() {\n"
        "    NkLogLevel level = NkLogLevel::NK_ERROR;\n"
        "    NkStreamType stream = NkStreamType::NK_ERROR;\n"
        "#if defined(NK_PLATFORM_ABSENTE)\n"
        "    NkLogLevel autreNiveau = NkLogLevel::NK_ERROR;\n"
        "    NkStreamType autreFlux = NkStreamType::NK_ERROR;\n"
        "    NkPatternToken jeton = NkPatternToken::NK_PATTERN_END;\n"
        "    auto fin = NK_PATTERN_END;\n"
        "    auto etage = NkShaderStage::NK_PATTERN_END;\n"
        "    auto brut = NK_LITERAL(char, \"x\");\n"
        "#endif\n"
        "#if defined(NK_DEBUG_LEVEL)\n"
        "    level = NkLogLevel::NK_DEBUG_LEVEL;\n"
        "#endif\n"
        "    return static_cast<int>(level) + static_cast<int>(stream);\n"
        "}\n"
        "}\n"
    ),
}

# Fichier -> liste de (ligne attendue après le renommage) ; les autres lignes sont inchangées.
EXPECTED = {
    "a/NkLog.h": {
        3: "    enum class NkLogLevel { NK_LogLevel_Error, NK_LogLevel_Debug_Level };",
        4: "    enum class NkPatternToken { NK_PatternToken_Literal, NK_PatternToken_End };",
        5: "    enum class NkEmbeddedFontId { NK_EmbeddedFontId_Proggy_Clean, NK_EmbeddedFontId_Roboto };",
        6: "    // Police par défaut : Resources/Fonts/ProggyClean.ttf, voir NkEmbeddedFontId::NK_EmbeddedFontId_Proggy_Clean.",
        7: "    // NK_PatternToken_End termine le motif.",
    },
    "b/NkStream.h": {},
    "c/NkMacros.h": {},
    "d/NkTags.h": {
        4: "     * @class NkThing",
        7: "    class NkThing {",
        10: "         * @fn Remplir",  # NON mis à jour : mot simple (voir plus haut)
        13: "        void Fill() {}",
    },
    "e/NkEnv.h": {
        3: "    enum class NkGpuKind { NK_GpuKind_GPU_Env, NK_CPU_ENV };",
    },
    "f/NkGfx.h": {
        3: "    enum class NkGraphicsAPI { NK_GraphicsAPI_Vulkan_X, NK_GraphicsAPI_Metal_X };",
        5: "    // NK_GraphicsAPI_Vulkan_X seul, nkentseu::NkGraphicsAPI::NK_GraphicsAPI_Metal_X et "
           "NkGraphicsAPI :: NK_GraphicsAPI_Metal_X bougent.",
    },
    "g/NkAlias.h": {
        6: "    inline NkJeton Fin() { return NkJeton::NK_PatternToken_End; }",
        8: "    // Voir NkJeton::NK_PatternToken_End.",
    },
    "d/tags.cpp": {
        2: "void Tags() { nkentseu::NkThing chose; chose.Fill(); }",
    },
    "a/use.cpp": {
        5: "    NkLogLevel level = NkLogLevel::NK_LogLevel_Error;",
        8: "    NkLogLevel autreNiveau = NkLogLevel::NK_LogLevel_Error;",
        10: "    NkPatternToken jeton = NkPatternToken::NK_PatternToken_End;",
        11: "    auto fin = NK_PatternToken_End;",
        16: "    level = NkLogLevel::NK_LogLevel_Debug_Level;",
    },
}

TABLE = (
    "module\tkind\told_name\tnew_name\tscope\tnote\n"
    "NKLog\tenumerator\tnkentseu::NkLogLevel::NK_ERROR\tNK_LogLevel_Error\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkLogLevel::NK_DEBUG_LEVEL\tNK_LogLevel_Debug_Level\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkPatternToken::NK_LITERAL\tNK_PatternToken_Literal\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkPatternToken::NK_PATTERN_END\tNK_PatternToken_End\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkEmbeddedFontId::ProggyClean\tNK_EmbeddedFontId_Proggy_Clean\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkEmbeddedFontId::Roboto\tNK_EmbeddedFontId_Roboto\t\t\n"
    "NKLog\tclass\tnkentseu::NkChose\tNkThing\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkGpuKind::NK_GPU_ENV\tNK_GpuKind_GPU_Env\t\t\n"
    "NKLog\tmethod\tnkentseu::NkChose::Remplir\tFill\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkGraphicsAPI::NK_VULKAN_X\tNK_GraphicsAPI_Vulkan_X\t\t\n"
    "NKLog\tenumerator\tnkentseu::NkGraphicsAPI::NK_METAL_X\tNK_GraphicsAPI_Metal_X\t\t\n"
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_rename.py"))
    options = parser.parse_args()

    work = tempfile.mkdtemp(prefix="banc_nk_rename_")
    faults = 0
    checks = 0
    try:
        root = os.path.join(work, "arbre")
        for relative, text in FILES.items():
            path = os.path.join(root, relative)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(text)

        source = os.path.join(root, "a", "use.cpp").replace("\\", "/")
        tags = os.path.join(root, "d", "tags.cpp").replace("\\", "/")
        database = [{"directory": root.replace("\\", "/"), "file": unit,
                     "arguments": ["clang++", "-std=c++17", "-I" + root.replace("\\", "/"), "-c", unit]}
                    for unit in (source, tags)]
        db_path = os.path.join(work, "compile_commands.json")
        with open(db_path, "w", encoding="utf-8") as handle:
            json.dump(database, handle)
        table_path = os.path.join(work, "table.tsv")
        with open(table_path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(TABLE)

        # Sans --module : refus (code 2) ; --dry-run pour qu'un outil qui ne refuse pas n'écrive rien.
        refusal = subprocess.run([sys.executable, options.tool, "apply", root, "--table", table_path,
                                  "--db", db_path, "--db-root", root, "--jobs", "1", "--dry-run"],
                                 capture_output=True, text=True, encoding="utf-8", errors="replace")
        checks += 1
        if refusal.returncode != 2:
            faults += 1
            print(f"FAUTE : sans --module, nk_rename rend {refusal.returncode} (attendu 2, refus)")

        run = subprocess.run([sys.executable, options.tool, "apply", root, "--table", table_path, "--module", "NKLog",
                              "--db", db_path, "--db-root", root, "--jobs", "1",
                              "--report", os.path.join(work, "rapport.tsv")],
                             capture_output=True, text=True, encoding="utf-8", errors="replace")
        checks += 1
        if run.returncode != 0:
            faults += 1
            print(f"FAUTE : nk_rename rend {run.returncode}\n{run.stdout[-800:]}\n{run.stderr[-800:]}")

        for relative, text in FILES.items():
            with open(os.path.join(root, relative), "r", encoding="utf-8") as handle:
                got = handle.read().split("\n")
            original = text.split("\n")
            for number, line in enumerate(original, start=1):
                expected = EXPECTED[relative].get(number, line)
                checks += 1
                actual = got[number - 1] if number - 1 < len(got) else "(absente)"
                if actual != expected:
                    faults += 1
                    print(f"FAUTE {relative}:{number}\n  attendu : {expected}\n  obtenu  : {actual}")
    finally:
        shutil.rmtree(work, ignore_errors=True)

    print(f"banc nk_rename : {checks} contrôles, {faults} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
