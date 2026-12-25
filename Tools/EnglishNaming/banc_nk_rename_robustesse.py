# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_rename.py : trois défauts relevés le 25/12 (outil de migration, NKRHI).

1. Un fichier que libclang ne sait pas charger (TranslationUnitLoadError ; ici une unité dont la base
   donne `-x langage-inconnu`, comme preview.c, du HLSL à la racine) ne doit pas faire perdre tout le
   renommage : l'outil rend 0, les autres fichiers sont renommés, le fichier est signalé (parse_error).
2. Un mot tout en majuscules sans souligné (`POSITION`, `RGBA32`) n'est pas distinctif : le repli texte
   ne le renomme pas. Restent distinctifs : un nom à souligné (`NK_ERREUR_X`) ou à casse mêlée (`LectureAnsi`).
3. `--file-table` : une unité renommée depuis l'écriture de la base y figure sous son ANCIEN nom ; avec la
   table des fichiers, elle reprend ses propres arguments (ici `-DNK_VUE=1`), et le code sous `#if` est
   renommé par le compilateur. Sans la table, l'unité prend les arguments d'une voisine, sans la définition.
4. `@param <ancien>` suit le renommage d'un paramètre dans le bloc de documentation de SA fonction (`/** */` ou
   lignes `///`), `@param[in]` compris ; le même mot ailleurs (prose, bloc d'une autre fonction hors table) reste.

Usage : python banc_nk_rename_robustesse.py [--tool chemin/nk_rename.py]
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
import types


def run_tool(tool, root, table, db, extra):
    return subprocess.run([sys.executable, tool, "apply", root, "--table", table, "--module", "NKBanc",
                           "--db", db, "--db-root", root] + extra,
                          capture_output=True, text=True, encoding="utf-8", errors="replace")


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def read(path):
    with open(path, "r", encoding="utf-8") as handle:
        return handle.read()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_rename.py"))
    options = parser.parse_args()
    tool = os.path.abspath(options.tool)
    checks = 0
    faults = 0

    def verdict(ok, message):
        nonlocal checks, faults
        checks += 1
        if not ok:
            faults += 1
            print("FAUTE : " + message)

    # 2. Les noms distinctifs, par la fonction elle-même (l'outil est chargé comme module).
    sys.path.insert(0, os.path.dirname(tool))
    spec = importlib.util.spec_from_file_location("nk_rename_banc", tool)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    rows = [types.SimpleNamespace(old_short=old, new_name=new) for old, new in (
        ("POSITION", "NK_Semantic_Position"), ("RGBA32", "NK_Format_RGBA32"),
        ("NK_ERREUR_X", "NK_Error_X"), ("LectureAnsi", "AnsiRead"))]
    distinctive = module.distinctive_names(rows)
    verdict("POSITION" not in distinctive, "POSITION (majuscules sans souligné) passe pour distinctif")
    verdict("RGBA32" not in distinctive, "RGBA32 (majuscules et chiffres) passe pour distinctif")
    verdict(distinctive.get("NK_ERREUR_X") == "NK_Error_X", "NK_ERREUR_X n'est plus distinctif")
    verdict(distinctive.get("LectureAnsi") == "AnsiRead", "LectureAnsi n'est plus distinctif")

    work = tempfile.mkdtemp(prefix="banc_nk_rename_rob_")
    try:
        root = os.path.join(work, "arbre")
        slash = lambda path: path.replace("\\", "/")
        table = os.path.join(work, "table.tsv")
        write(table, "module\tkind\told_name\tnew_name\tscope\tnote\n"
                     "NKBanc\tfield\tNkBancS::valeur\tvalue\t\t\n")

        # 1. Une unité illisible pour libclang à côté d'une unité saine ; pool à deux.
        write(os.path.join(root, "s", "NkBancS.h"), "#pragma once\nstruct NkBancS { int valeur; };\n")
        write(os.path.join(root, "s", "bon.cpp"),
              "#include \"NkBancS.h\"\nint Bon(NkBancS s) { return s.valeur; }\n")
        write(os.path.join(root, "s", "illisible.cpp"),
              "#include \"NkBancS.h\"\nint Illisible(NkBancS s) { return s.valeur; }\n")
        base = ["clang++", "-std=c++17", "-I" + slash(os.path.join(root, "s"))]
        db = os.path.join(work, "db1.json")
        with open(db, "w", encoding="utf-8") as handle:
            json.dump([{"directory": slash(root), "file": slash(os.path.join(root, "s", "bon.cpp")),
                        "arguments": base + ["-c", slash(os.path.join(root, "s", "bon.cpp"))]},
                       {"directory": slash(root), "file": slash(os.path.join(root, "s", "illisible.cpp")),
                        "arguments": base + ["-x", "langage-inconnu", "-c",
                                             slash(os.path.join(root, "s", "illisible.cpp"))]}], handle)
        report = os.path.join(work, "rapport1.tsv")
        run = run_tool(tool, root, table, db, ["--jobs", "2", "--report", report])
        verdict(run.returncode == 0, f"unité illisible : l'outil rend {run.returncode}\n{run.stderr[-600:]}")
        verdict("return s.value;" in read(os.path.join(root, "s", "bon.cpp")),
                "unité illisible : l'unité saine n'est pas renommée")
        verdict("int value;" in read(os.path.join(root, "s", "NkBancS.h")),
                "unité illisible : la déclaration n'est pas renommée")
        verdict(os.path.isfile(report) and "parse_error\ts/illisible.cpp\tTranslationUnitLoadError" in read(report),
                "unité illisible : non signalée (parse_error) dans le rapport")

        # 3. La table des fichiers : la base cite old/Ancien.cpp, l'arbre a new/Nouveau.cpp.
        root3 = os.path.join(work, "arbre3")
        write(os.path.join(root3, "inc", "NkBancS.h"), "#pragma once\nstruct NkBancS { int valeur; };\n")
        write(os.path.join(root3, "a", "voisine.cpp"), "int Voisine() { return 0; }\n")
        write(os.path.join(root3, "new", "Nouveau.cpp"),
              "#include \"NkBancS.h\"\n#if defined(NK_VUE)\nint Vue(NkBancS s) { return s.valeur; }\n#endif\n")
        inc = "-I" + slash(os.path.join(root3, "inc"))
        db3 = os.path.join(work, "db3.json")
        with open(db3, "w", encoding="utf-8") as handle:
            json.dump([{"directory": slash(root3), "file": slash(os.path.join(root3, "a", "voisine.cpp")),
                        "arguments": ["clang++", "-std=c++17", inc, "-c",
                                      slash(os.path.join(root3, "a", "voisine.cpp"))]},
                       {"directory": slash(root3), "file": slash(os.path.join(root3, "old", "Ancien.cpp")),
                        "arguments": ["clang++", "-std=c++17", inc, "-DNK_VUE=1", "-c",
                                      slash(os.path.join(root3, "old", "Ancien.cpp"))]}], handle)
        files = os.path.join(work, "fichiers.tsv")
        write(files, "module\told_path\tnew_path\tnote\t\t\nNKBanc\told/Ancien.cpp\tnew/Nouveau.cpp\t\t\t\n")
        # Sans la table d'abord, en essai : le code sous #if reste hors de vue (témoin du montage).
        run = run_tool(tool, root3, table, db3, ["--jobs", "1", "--dry-run"])
        verdict(run.returncode == 0, f"sans table des fichiers : l'outil rend {run.returncode}\n{run.stderr[-600:]}")
        run = run_tool(tool, root3, table, db3, ["--jobs", "1", "--file-table", files])
        verdict(run.returncode == 0, f"--file-table : l'outil rend {run.returncode}\n{run.stdout[-400:]}{run.stderr[-600:]}")
        verdict("return s.value;" in read(os.path.join(root3, "new", "Nouveau.cpp")),
                "--file-table : le code sous #if de l'unité renommée n'est pas renommé")

        # 4. `@param <ancien>` suit le renommage d'un paramètre, dans le bloc de SA fonction seulement.
        root4 = os.path.join(work, "arbre4")
        header4 = ("#pragma once\n"
                   "/**\n"
                   " * @brief Ouvre un fichier ; le chemin est lu tel quel.\n"
                   " * @param chemin Le chemin du fichier.\n"
                   " * @param[in] mode Le mode d'ouverture.\n"
                   " */\n"
                   "bool Ouvrir(const char *chemin, int mode);\n"
                   "/// @param chemin Le chemin, dans une autre fonction (hors table).\n"
                   "bool Autre(const char *chemin);\n"
                   "/// @brief Ferme.\n"
                   "/// @param chemin Le chemin à fermer.\n"
                   "bool Fermer(const char *chemin);\n")
        write(os.path.join(root4, "p", "NkP.h"), header4)
        write(os.path.join(root4, "p", "use.cpp"),
              "#include \"NkP.h\"\nbool Ouvrir(const char *chemin, int mode) { return chemin && mode; }\n"
              "bool Autre(const char *chemin) { return chemin; }\nbool Fermer(const char *chemin) { return chemin; }\n")
        db4 = os.path.join(work, "db4.json")
        with open(db4, "w", encoding="utf-8") as handle:
            json.dump([{"directory": slash(root4), "file": slash(os.path.join(root4, "p", "use.cpp")),
                        "arguments": ["clang++", "-std=c++17", "-I" + slash(os.path.join(root4, "p")), "-c",
                                      slash(os.path.join(root4, "p", "use.cpp"))]}], handle)
        table4 = os.path.join(work, "table4.tsv")
        write(table4, "module\tkind\told_name\tnew_name\tscope\tnote\n"
                      "NKBanc\tparameter\tOuvrir()::chemin\tpath\tp/NkP.h\t\n"
                      "NKBanc\tparameter\tOuvrir()::mode\topenMode\tp/NkP.h\t\n"
                      "NKBanc\tparameter\tFermer()::chemin\tpath\tp/NkP.h\t\n")
        run = run_tool(tool, root4, table4, db4, ["--jobs", "1"])
        verdict(run.returncode == 0, f"@param : l'outil rend {run.returncode}\n{run.stdout[-400:]}{run.stderr[-600:]}")
        got = read(os.path.join(root4, "p", "NkP.h")).split("\n")
        expected = header4.split("\n")
        expected[3] = " * @param path Le chemin du fichier."
        expected[4] = " * @param[in] openMode Le mode d'ouverture."
        expected[6] = "bool Ouvrir(const char *path, int openMode);"
        expected[10] = "/// @param path Le chemin à fermer."
        expected[11] = "bool Fermer(const char *path);"
        for number, line in enumerate(expected):
            actual = got[number] if number < len(got) else "(absente)"
            verdict(actual == line, f"@param, NkP.h:{number + 1}\n  attendu : {line}\n  obtenu  : {actual}")
    finally:
        shutil.rmtree(work, ignore_errors=True)

    print(f"banc nk_rename (robustesse) : {checks} contrôles, {faults} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
