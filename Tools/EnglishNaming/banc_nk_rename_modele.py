# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_rename.py : les APPELS d'une méthode modèle à arguments explicites suivent la déclaration (26/12).

Le défaut : `c.Prendre<int64>()` (NKTrain, struct Curseur d'un espace anonyme) désigne la spécialisation, une
méthode, alors que la table donne au modèle le genre « function » (nk_clang : FUNCTION_TEMPLATE) ; la déclaration
se renommait, pas ses 36 appels. Un petit arbre est écrit dans un dossier temporaire, avec sa base de compilation.
Sont attendus :
- renommés : la méthode modèle de la table, sa déclaration et ses appels (`c.Prendre<long long>()`,
  `c.template Prendre<int>()`), et une fonction modèle libre et son appel explicite (`Lire<int>(3)`) ;
- intacts : la méthode modèle homonyme d'une autre classe (`Autre::Prendre`) et ses appels.

Usage : python banc_nk_rename_modele.py [--tool chemin/nk_rename.py]
Contre-épreuve : --tool vers l'ancien nk_rename.py : les appels de Curseur::Prendre restent (rouge).
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

SOURCE = (
    "namespace nkentseu {\n"
    "    namespace {\n"
    "        struct Curseur {\n"
    "            int reste = 0;\n"
    "            template <typename T> T Prendre() { return (T)reste; }\n"
    "        };\n"
    "        struct Autre {\n"
    "            template <typename T> T Prendre() { return T(); }\n"
    "        };\n"
    "    }\n"
    "    template <typename T> T Lire(int x) { return (T)x; }\n"
    "    long long Utiliser() {\n"
    "        Curseur c;\n"
    "        Autre a;\n"
    "        long long v = c.Prendre<long long>();\n"
    "        v += c.template Prendre<int>();\n"
    "        v += a.Prendre<int>();\n"
    "        v += Lire<int>(3);\n"
    "        return v;\n"
    "    }\n"
    "}\n"
)

EXPECTED = {
    5: "            template <typename T> T Take() { return (T)reste; }",
    11: "    template <typename T> T Read(int x) { return (T)x; }",
    15: "        long long v = c.Take<long long>();",
    16: "        v += c.template Take<int>();",
    18: "        v += Read<int>(3);",
}

TABLE = (
    "module\tkind\told_name\tnew_name\tscope\tnote\n"
    "NKTest\tfunction\tnkentseu::(anonymous)::Curseur::Prendre\tTake\t\t\n"
    "NKTest\tfunction\tnkentseu::Lire\tRead\t\t\n"
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_rename.py"))
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    work = tempfile.mkdtemp(prefix="banc_nk_rename_modele_")
    faults = 0
    checks = 0
    try:
        root = os.path.join(work, "arbre")
        path = os.path.join(root, "m", "curseur.cpp")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(SOURCE)
        unit = path.replace("\\", "/")
        db_path = os.path.join(work, "compile_commands.json")
        with open(db_path, "w", encoding="utf-8") as handle:
            json.dump([{"directory": root.replace("\\", "/"), "file": unit,
                        "arguments": ["clang++", "-std=c++17", "-c", unit]}], handle)
        table_path = os.path.join(work, "table.tsv")
        with open(table_path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(TABLE)

        run = subprocess.run([sys.executable, options.tool, "apply", root, "--table", table_path, "--module", "NKTest",
                              "--db", db_path, "--db-root", root, "--jobs", "1",
                              "--report", os.path.join(work, "rapport.tsv")],
                             capture_output=True, text=True, encoding="utf-8", errors="replace")
        checks += 1
        if run.returncode != 0:
            faults += 1
            print(f"FAUTE : nk_rename rend {run.returncode}\n{run.stdout[-800:]}\n{run.stderr[-800:]}")

        with open(path, "r", encoding="utf-8") as handle:
            got = handle.read().split("\n")
        for number, line in enumerate(SOURCE.split("\n"), start=1):
            expected = EXPECTED.get(number, line)
            checks += 1
            actual = got[number - 1] if number - 1 < len(got) else "(absente)"
            if actual != expected:
                faults += 1
                print(f"FAUTE curseur.cpp:{number}\n  attendu : {expected}\n  obtenu  : {actual}")
    finally:
        shutil.rmtree(work, ignore_errors=True)

    print(f"banc nk_rename (modèles) : {checks} contrôles, {faults} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
