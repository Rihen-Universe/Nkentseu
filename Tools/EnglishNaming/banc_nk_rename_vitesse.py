# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de l'accélération de nk_rename.py : l'élagage du parcours et le cache ne changent RIEN.

Sur un petit arbre, le même renommage est rejoué sans élagage (NK_RENAME_PRUNE=0, la référence), avec
élagage, avec un cache vide puis plein : rapports et fichiers doivent être identiques à l'octet.
Contre-épreuve : un élagage trop strict (NK_RENAME_PRUNE=strict, qui oublie les noms écrits dans les
macros des en-têtes inclus) DOIT donner un résultat différent.

Usage : python banc_nk_rename_vitesse.py [--tool chemin/nk_rename.py]
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

FILES = {
    "a/NkMacroBoite.h": (
        "#pragma once\n"
        "#define LIRE_BOITE(x) (x).ancienneValeur\n"
        "#define RELIRE_BOITE(x) LIRE_BOITE(x)\n"
    ),
    "a/NkBoite.h": (
        "#pragma once\n"
        "#include \"a/NkMacroBoite.h\"\n"
        "namespace nkentseu {\n"
        "    struct NkBoite { int ancienneValeur; };\n"
        "    inline int Sans(int a) { return a + 1; }\n"
        "    struct NkAutre { int Rien() const { return 0; } void Avec(NkBoite& b) { b.ancienneValeur = 2; } };\n"
        "}\n"
    ),
    "a/use.cpp": (
        "#include \"a/NkBoite.h\"\n"
        "namespace nkentseu {\n"
        "int Lire(NkBoite b) { return RELIRE_BOITE(b); }\n"
        "int Rien(int ancien) { return Sans(ancien); }\n"
        "int Direct(NkBoite b) { return b.ancienneValeur; }\n"
        "}\n"
    ),
}

TABLE = (
    "module\tkind\told_name\tnew_name\tscope\tnote\n"
    "NKBoite\tfield\tnkentseu::NkBoite::ancienneValeur\tfreshValue\t\t\n"
)


def run(tool, work, label, prune=None, cache=None):
    """
    @brief Renomme une copie neuve de l'arbre et rend (code, rapport, contenus, sortie).
    """
    root = os.path.join(work, "arbre")
    shutil.rmtree(root, ignore_errors=True)
    for relative, text in FILES.items():
        path = os.path.join(root, relative)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)
    unit = os.path.join(root, "a", "use.cpp").replace("\\", "/")
    db_path = os.path.join(work, "compile_commands.json")
    with open(db_path, "w", encoding="utf-8") as handle:
        json.dump([{"directory": root.replace("\\", "/"), "file": unit,
                    "arguments": ["clang++", "-std=c++17", "-I" + root.replace("\\", "/"), "-c", unit]}], handle)
    table_path = os.path.join(work, "table.tsv")
    with open(table_path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(TABLE)
    report = os.path.join(work, label + ".tsv")
    command = [sys.executable, tool, "apply", root, "--table", table_path, "--all-modules",
               "--db", db_path, "--db-root", root, "--jobs", "2", "--report", report]
    if cache:
        command += ["--cache", cache]
    environment = dict(os.environ)
    environment.pop("NK_RENAME_PRUNE", None)
    if prune is not None:
        environment["NK_RENAME_PRUNE"] = prune
    done = subprocess.run(command, capture_output=True, text=True, encoding="utf-8", errors="replace",
                          env=environment)
    text = ""
    if os.path.exists(report):
        with open(report, "rb") as handle:
            text = handle.read()
    contents = {}
    for relative in FILES:
        with open(os.path.join(root, relative), "rb") as handle:
            contents[relative] = handle.read()
    return done.returncode, text, contents, done.stdout + done.stderr


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_rename.py"))
    options = parser.parse_args()

    work = tempfile.mkdtemp(prefix="banc_vitesse_")
    faults = 0
    checks = 0

    def check(condition, label):
        nonlocal faults, checks
        checks += 1
        if not condition:
            faults += 1
            print("FAUTE : " + label)

    try:
        cache = os.path.join(work, "cache")
        reference = run(options.tool, work, "reference", prune="0")
        check(reference[0] == 0, "la référence échoue\n" + reference[3][-1200:])
        check(b"freshValue" in reference[2]["a/use.cpp"], "la référence ne renomme pas")
        for label, arguments in (("elague", {}), ("cache_vide", {"cache": cache}), ("cache_plein", {"cache": cache})):
            got = run(options.tool, work, label, **arguments)
            check(got[:3] == reference[:3], label + " : résultat différent de la référence\n" + got[3][-600:])
            if label == "cache_plein":
                check("analyse(s) reprise(s)" in got[3] and "cache : 0 " not in got[3],
                      "le cache plein ne reprend rien\n" + got[3][-600:])
        strict = run(options.tool, work, "strict", prune="strict")
        check(strict[1:3] != reference[1:3], "contre-épreuve : l'élagage trop strict donne le même résultat")
        # Un en-tête inclus modifié doit invalider le cache.
        saved = FILES["a/NkMacroBoite.h"]
        FILES["a/NkMacroBoite.h"] = saved + "// modifié\n"
        changed = run(options.tool, work, "cache_modifie", cache=cache)
        FILES["a/NkMacroBoite.h"] = saved
        check("cache : 0 " in changed[3], "un en-tête modifié n'invalide pas le cache\n" + changed[3][-600:])
    finally:
        shutil.rmtree(work, ignore_errors=True)

    print(f"banc nk_rename_vitesse : {checks} contrôles, {faults} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
