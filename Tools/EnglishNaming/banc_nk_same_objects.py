# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_same_objects.py : l'arbre comparé n'est JAMAIS écrit (24/12, décision du coordinateur).

Avant, la référence se compilait en remplaçant les sources de l'arbre puis en les remettant : une
édition faite pendant ce temps se perdait, et un fichier verrouillé un instant restait dans sa
version de référence. Un petit dépôt git est écrit dans un dossier temporaire, avec sa base de
compilation ; `inc/a.h` (inchangé) inclut `b.h` entre guillemets. Les fichiers modifiés sont mis en
LECTURE SEULE pendant chaque passage : un outil qui écrit l'arbre échoue. Sont attendus :
- un commentaire ajouté dans `inc/b.h` et dans l'unité : 1 unité identique, code 0 ;
- une constante changée dans `inc/b.h`, atteint par une inclusion relative depuis un en-tête
  inchangé : 1 unité différente, code 1 (la référence voit bien l'ancienne version) ;
- après chaque passage : mêmes octets, même date de modification, et `git status` ne montre que
  les deux fichiers modifiés (aucun fichier laissé dans l'arbre).

Usage : python banc_nk_same_objects.py [--tool chemin/nk_same_objects.py]
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile

FILES = {
    "inc/a.h": "#pragma once\n#include \"b.h\"\ninline int A() { return B() + 1; }\n",
    "inc/b.h": "#pragma once\ninline int B() { return 2; }\n",
    "src/u.cpp": "#include \"inc/a.h\"\nconst char* Nom() { return __FILE__; }\nint F() { return A(); }\n",
}

DOC_ONLY = {
    "inc/b.h": "#pragma once\n/** @brief Rend deux. */\ninline int B() { return 2; }\n",
    "src/u.cpp": "// Une unité de banc.\n#include \"inc/a.h\"\nconst char* Nom() { return __FILE__; }\n"
                 "int F() { return A(); }\n",
}

CODE_CHANGE = {
    "inc/b.h": "#pragma once\n/** @brief Rend trois. */\ninline int B() { return 3; }\n",
}


def git(root, *arguments):
    return subprocess.run(["git", "-C", root, "-c", "user.name=LeTeguis", "-c", "user.email=teuguiasederis@gmail.com",
                           *arguments], capture_output=True, text=True, check=True).stdout


def snapshot(root, relatives):
    result = {}
    for relative in relatives:
        path = os.path.join(root, relative)
        with open(path, "rb") as handle:
            result[relative] = (handle.read(), os.stat(path).st_mtime_ns)
    return result


def write(root, files, read_only):
    for relative, text in files.items():
        path = os.path.join(root, relative)
        if os.path.exists(path):
            os.chmod(path, stat.S_IREAD | stat.S_IWRITE)
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)
        if read_only:
            os.chmod(path, stat.S_IREAD)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_same_objects.py"))
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    work = tempfile.mkdtemp(prefix="banc_same_objects_")
    state = {"faults": 0, "checks": 0}

    def expect(condition, message):
        state["checks"] += 1
        if not condition:
            state["faults"] += 1
            print("FAUTE : " + message)

    root = os.path.join(work, "arbre")
    try:
        for relative in FILES:
            os.makedirs(os.path.dirname(os.path.join(root, relative)), exist_ok=True)
        write(root, FILES, read_only=False)
        git(root, "init", "-q")
        git(root, "add", ".")
        git(root, "commit", "-q", "-m", "référence")

        unit = os.path.join(root, "src", "u.cpp").replace("\\", "/")
        db_path = os.path.join(work, "compile_commands.json")
        with open(db_path, "w", encoding="utf-8") as handle:
            json.dump([{"directory": root.replace("\\", "/"), "file": unit,
                        "arguments": ["clang++", "-std=c++17", "-O1", "-I" + root.replace("\\", "/"), "-c", unit]}],
                      handle)

        def run_tool():
            result = subprocess.run([sys.executable, options.tool, root, "src", "--db", db_path, "--db-root", root,
                                     "--jobs", "1"],
                                    capture_output=True, text=True, encoding="utf-8", errors="replace",
                                    env=dict(os.environ, PYTHONIOENCODING="utf-8"))
            return result.returncode, (result.stdout + result.stderr).strip()

        for label, files, wanted_code, wanted_text in (
                ("commentaires seuls", DOC_ONLY, 0, "1 identiques"),
                ("constante changée", CODE_CHANGE, 1, "1 différentes")):
            write(root, files, read_only=True)
            changed = sorted(set(DOC_ONLY) | set(files))
            before = snapshot(root, changed)
            code, out = run_tool()
            expect(code == wanted_code and wanted_text in out,
                   f"{label} : attendu code {wanted_code} et « {wanted_text} », lu {code} : {out[-400:]}")
            expect(snapshot(root, changed) == before, f"{label} : un fichier de l'arbre a été réécrit")
            status = sorted(line[3:] for line in git(root, "status", "--porcelain").splitlines())
            expect(status == changed, f"{label} : l'arbre a changé (git status : {status})")
    finally:
        for folder, _dirs, names in os.walk(work):
            for name in names:
                os.chmod(os.path.join(folder, name), stat.S_IREAD | stat.S_IWRITE)
        shutil.rmtree(work, ignore_errors=True)

    print(f"banc nk_same_objects : {state['checks']} contrôles, {state['faults']} faute(s)")
    return 1 if state["faults"] else 0


if __name__ == "__main__":
    sys.exit(main())
