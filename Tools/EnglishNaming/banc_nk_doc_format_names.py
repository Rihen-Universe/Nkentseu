# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de la passe « names » de nk_doc_format.py (règle de Rodolf du 24/12 : chaque bloc nomme son
symbole, @class, @struct, @enum, @fn <nom>, @typedef).

Un petit module est écrit dans un dossier temporaire, avec sa base de compilation. Sont attendus :
- `check` (sans --names) : 8/8 au format, les balises ne sont pas encore exigées (le constructeur
  n'est pas compté, comme dans nk_survey) ;
- `check --names` : 5 déclarations en faute (4 balises absentes, 1 `@fn` qui nomme autre chose) ;
- `names` : 4 balises posées, la fausse signalée et laissée ; un bloc d'une ligne réécrit ;
- `check --names` ensuite : 7/8, seule la balise fausse reste ; `names` relancé ne pose rien.
- (25/12) une union ANONYME documentée (`union { ... };` dans NkThing) : aucune balise de nom n'est posée ni
  exigée, jamais l'épellation de libclang « (anonymous union at <chemin absolu>) » (NKSL : 311/313 avant).
- (24/12) un en-tête de code tiers (`Mod/third_party/`, puis `Mod/ThirdParty/`), inclus et non documenté,
  n'est jamais compté ni touché : sans ce saut, NKWindow (WebView2) gardait 1522 fautes.

Usage : python banc_nk_doc_format_names.py [--tool chemin/nk_doc_format.py]
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

HEADER = """#pragma once
/**
 * @file Api.h
 * @brief Banc de la passe names.
 */
namespace nkentseu {
    /**
     * @brief Une chose.
     */
    class NkThing {
    public:
        /** @brief Construit une chose vide. */
        NkThing();
        /**
         * @brief Vide la chose.
         */
        void Clear();
        /**
         * @fn Remplir
         * @brief Remplit la chose.
         * @param count Combien d'éléments.
         */
        void Fill(int count);
        /**
         * @brief La valeur, entière ou réelle.
         */
        union {
            int asInt;
            float asFloat;
        };
    };

    /**
     * @struct NkPair
     * @brief Une paire.
     */
    template <typename T>
    struct NkPair {
        T first;  ///< Le premier.
        T second; ///< Le second.
    };

    /** @brief Un genre. */
    enum class NkKind { NK_Kind_A };

    /**
     * @brief Une taille.
     */
    using NkSize = unsigned long long;

    /**
     * @fn Compute
     * @brief Calcule.
     * @return Le résultat.
     */
    int Compute();
}
"""

SOURCE = """#include "Api.h"
#include "../third_party/Tiers.h"
namespace nkentseu {
    NkThing::NkThing() {}
    void NkThing::Clear() {}
    void NkThing::Fill(int count) { (void)count; }
    int Compute() { return 1; }
}
"""

# Code tiers : non documenté, il ne doit jamais entrer dans les comptes ni être réécrit.
THIRD_PARTY = """#pragma once
struct TiersChose { int a; };
class TiersClasse { public: void Faire(); };
enum TiersGenre { TIERS_A };
int TiersCalcul();
"""
THIRD_PARTY_UPPER = """#pragma once
struct AutreChose { int b; };
int AutreCalcul();
"""

# Morceaux attendus après la passe names (texte exact, indentation comprise).
EXPECTED_AFTER = [
    "    /**\n     * @class NkThing\n     * @brief Une chose.\n     */",
    "        /**\n         * @fn Clear\n         * @brief Vide la chose.",
    "         * @fn Remplir\n         * @brief Remplit la chose.",
    "    /**\n     * @enum NkKind\n     * @brief Un genre.\n     */",
    "    /**\n     * @typedef NkSize\n     * @brief Une taille.",
]


def run(tool, mode, root, db_path, *extra):
    result = subprocess.run([sys.executable, tool, mode, root, "Mod", "--db", db_path, "--db-root", root, *extra],
                            capture_output=True, text=True, encoding="utf-8", errors="replace",
                            env=dict(os.environ, PYTHONIOENCODING="utf-8"))
    return result.returncode, result.stdout + result.stderr


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_doc_format.py"))
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    work = tempfile.mkdtemp(prefix="banc_names_")
    state = {"faults": 0, "checks": 0}

    def expect(condition, message):
        state["checks"] += 1
        if not condition:
            state["faults"] += 1
            print("FAUTE : " + message)

    try:
        root = os.path.join(work, "arbre")
        include = os.path.join(root, "Mod", "include")
        os.makedirs(include)
        os.makedirs(os.path.join(root, "Mod", "src"))
        with open(os.path.join(include, "Api.h"), "w", encoding="utf-8", newline="\n") as handle:
            handle.write(HEADER)
        source = os.path.join(root, "Mod", "src", "Api.cpp").replace("\\", "/")
        with open(source, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(SOURCE)
        tiers = {}
        for folder, name, text in (("third_party", "Tiers.h", THIRD_PARTY), ("ThirdParty", "Autre.h", THIRD_PARTY_UPPER)):
            os.makedirs(os.path.join(root, "Mod", folder))
            path = os.path.join(root, "Mod", folder, name)
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(text)
            tiers[path] = text
        db_path = os.path.join(work, "compile_commands.json")
        with open(db_path, "w", encoding="utf-8") as handle:
            json.dump([{"directory": root.replace("\\", "/"), "file": source,
                        "arguments": ["clang++", "-std=c++17", "-I" + include.replace("\\", "/"), "-c", source]}],
                      handle)

        code, out = run(options.tool, "check", root, db_path)
        expect(code == 0 and "8/8" in out, f"check sans --names : attendu 8/8 et code 0, lu {code} : {out.strip()[-300:]}")
        expect("en-têtes sans bloc de fichier : 0" in out,
               f"check : un en-tête tiers (ThirdParty, non inclus) est jugé sans bloc de fichier : {out.strip()[-300:]}")

        code, out = run(options.tool, "check", root, db_path, "--names")
        expect(code == 1 and "3/8" in out, f"check --names avant : attendu 3/8 et code 1, lu {code} : {out.strip()[-300:]}")
        expect("@union" not in out, f"check --names avant : l'union anonyme est jugée : {out.strip()[-300:]}")

        code, out = run(options.tool, "names", root, db_path)
        expect("4 balise(s) posées" in out and "1 balise(s) qui nomment autre chose" in out,
               f"names : attendu 4 posées et 1 à reprendre, lu : {out.strip()[-300:]}")
        expect("@fn faux : Remplir" in out, "names : la balise fausse (@fn Remplir) n'est pas signalée")

        with open(os.path.join(include, "Api.h"), encoding="utf-8") as handle:
            after = handle.read()
        for snippet in EXPECTED_AFTER:
            expect(snippet in after, "texte attendu absent après names :\n" + snippet)
        expect("        /** @brief Construit une chose vide. */\n" in after, "le bloc du constructeur a changé")
        expect(after.count("@struct NkPair") == 1 and after.count("@fn Compute") == 1,
               "une balise déjà juste a été dupliquée")
        expect("anonymous" not in after and "unnamed" not in after and "@union" not in after,
               "names a posé une balise sur l'union anonyme (épellation de libclang, chemin absolu)")
        expect("         * @brief La valeur, entière ou réelle.\n         */\n        union {" in after,
               "le bloc de l'union anonyme a changé")

        code, out = run(options.tool, "check", root, db_path, "--names")
        expect(code == 1 and "7/8" in out and "@fn faux 1" in out,
               f"check --names après : attendu 7/8 (la balise fausse), lu {code} : {out.strip()[-300:]}")

        for path, text in tiers.items():
            with open(path, encoding="utf-8") as handle:
                expect(handle.read() == text, "le code tiers a été réécrit : " + os.path.basename(path))

        code, out = run(options.tool, "names", root, db_path)
        expect("0 balise(s) posées" in out, f"names relancé : attendu 0 balise (idempotent), lu : {out.strip()[-300:]}")
    finally:
        shutil.rmtree(work, ignore_errors=True)

    print(f"banc nk_doc_format names : {state['checks']} contrôles, {state['faults']} faute(s)")
    return 1 if state["faults"] else 0


if __name__ == "__main__":
    sys.exit(main())
