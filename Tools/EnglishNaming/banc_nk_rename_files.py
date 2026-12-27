# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_rename_files.py : les fichiers des SOUS-MODULES se renomment aussi (27/12).

Trois dépôts sont créés dans un dossier temporaire : une racine et deux sous-modules (Kit et
App). Sont attendus :
- l'essai annonce les déplacements et n'écrit rien, dans aucun dépôt ;
- un fichier d'un sous-module est déplacé par git dans SON dépôt (renommage à l'index), l'alias
  gardé y est aussi ajouté ; un fichier de la racine est déplacé comme avant ;
- les mentions suivent dans la racine et dans les autres sous-modules ;
- un nom court présent dans deux dépôts n'est remplacé que sous sa forme longue ;
- un déplacement d'un dépôt vers un autre est refusé sans rien toucher ;
- un accès à un membre (`ui.ia.h`, `p->ia.h`, `ia.h` nu) n'est pas pris pour le fichier `ia.h`,
  alors que l'inclusion et le commentaire qui le citent suivent ;
- `check` rend 0 après l'application, 1 si une ancienne mention revient.

Usage : python banc_nk_rename_files.py [--tool chemin/nk_rename_files.py]
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import os
import shutil
import stat
import subprocess
import sys
import tempfile

HEADER = "module\told_path\tnew_path\talias\tscope\tnote\n"
ROOT_FILES = {
    "Core/NkRacine.h": "#pragma once\n",
    "Core/user.cpp": '#include "NkRacine.h"\n#include "Kit/NkBarre.h"\n#include "Kit/NkVieux.h"\n',
}
KIT_FILES = {
    "src/Kit/NkBarre.h": "#pragma once\n",
    "src/Kit/NkVieux.h": "#pragma once\n",
    "src/Kit/NkDouble.h": "#pragma once\n",
    "src/Kit/ia.h": "#pragma once\n",
    "src/Kit/use.cpp": '#include "Kit/NkDouble.h"\n',
}
MEMBERS = "float a = ui.ia.h, b = p->ia.h;\nfloat c = ia.h;\n"
APP_FILES = {
    "ui.cpp": '#include "ia.h" // voir ia.h\n' + MEMBERS,
    "main.cpp": '#include "Kit/NkBarre.h"\n// voir NkBarre.h\n',
    "local/NkDouble.h": "#pragma once\n",
    "local/use.cpp": '#include "NkDouble.h"\n',
}
ROWS = (
    "M\tEngine/Kit/src/Kit/NkBarre.h\tEngine/Kit/src/Kit/NkBar.h\t\t\t\n"
    "M\tEngine/Kit/src/Kit/NkVieux.h\tEngine/Kit/src/Kit/NkOld.h\tgarder\t\t\n"
    "M\tEngine/Kit/src/Kit/NkDouble.h\tEngine/Kit/src/Kit/NkTwice.h\t\t\t\n"
    "M\tEngine/Kit/src/Kit/ia.h\tEngine/Kit/src/Kit/ai.h\t\t\t\n"
    "M\tCore/NkRacine.h\tCore/NkRoot.h\t\t\t\n"
)

failures = []


def expect(condition, label):
    print(("ok    " if condition else "ÉCHEC ") + label)
    if not condition:
        failures.append(label)


def git(folder, *args):
    command = ["git", "-C", folder, "-c", "user.name=banc", "-c", "user.email=banc@localhost",
               "-c", "protocol.file.allow=always", "-c", "core.autocrlf=false"] + list(args)
    return subprocess.run(command, capture_output=True, check=True).stdout.decode("utf-8", "replace")


def write(folder, files):
    for name, text in files.items():
        path = os.path.join(folder, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)


def repository(folder, files):
    os.makedirs(folder, exist_ok=True)
    git(folder, "init", "-q")
    write(folder, files)
    git(folder, "add", "-A")
    git(folder, "commit", "-q", "-m", "depart")


def read(path):
    if not os.path.isfile(path):
        return ""
    with open(path, "r", encoding="utf-8") as handle:
        return handle.read()


def writable(function, path, _):
    os.chmod(path, stat.S_IWRITE)
    function(path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_rename_files.py"))
    tool = os.path.abspath(parser.parse_args().tool)

    base = tempfile.mkdtemp(prefix="nk_files_")
    try:
        repository(os.path.join(base, "src_kit"), KIT_FILES)
        repository(os.path.join(base, "src_app"), APP_FILES)
        root = os.path.join(base, "root")
        repository(root, ROOT_FILES)
        git(root, "submodule", "add", "-q", os.path.join(base, "src_kit"), "Engine/Kit")
        git(root, "submodule", "add", "-q", os.path.join(base, "src_app"), "Apps/App")
        git(root, "commit", "-q", "-m", "sous-modules")
        kit, app = os.path.join(root, "Engine", "Kit"), os.path.join(root, "Apps", "App")
        table = os.path.join(base, "table.tsv")
        write(base, {"table.tsv": HEADER + ROWS,
                     "cross.tsv": HEADER + "M\tEngine/Kit/src/Kit/use.cpp\tCore/use.cpp\t\t\t\n"})

        def run(*args, which=table):
            return subprocess.run([sys.executable, "-B", tool, args[0], root, "--table", which] + list(args[1:]),
                                  capture_output=True)

        def statuses():
            return [git(folder, "status", "--porcelain") for folder in (root, kit, app)]

        refused = run("apply", which=os.path.join(base, "cross.tsv"))
        expect(refused.returncode == 1 and statuses() == ["", "", ""], "déplacement entre dépôts refusé, rien touché")

        dry = run("apply", "--dry-run")
        expect(dry.returncode == 0 and b"NkBar.h" in dry.stdout, "essai : les déplacements sont annoncés")
        expect(statuses() == ["", "", ""], "essai : aucun dépôt n'est écrit")

        done = run("apply")
        expect(done.returncode == 0, "application : code 0")
        in_kit = git(kit, "status", "--porcelain")
        expect("src/Kit/NkBar.h" in in_kit and "src/Kit/NkBarre.h -> " in in_kit, "sous-module : renommage à l'index")
        expect(os.path.isfile(os.path.join(kit, "src/Kit/NkOld.h"))
               and 'include "Kit/NkOld.h"' in read(os.path.join(kit, "src/Kit/NkVieux.h")), "alias gardé dans le sous-module")
        expect(os.path.isfile(os.path.join(root, "Core/NkRoot.h")), "racine : fichier déplacé comme avant")
        user = read(os.path.join(root, "Core/user.cpp"))
        expect('"NkRoot.h"' in user and '"Kit/NkBar.h"' in user and '"Kit/NkOld.h"' in user, "mentions de la racine")
        main_cpp = read(os.path.join(app, "main.cpp"))
        expect('"Kit/NkBar.h"' in main_cpp and "voir NkBar.h" in main_cpp, "mentions d'un autre sous-module")
        expect('"Kit/NkTwice.h"' in read(os.path.join(kit, "src/Kit/use.cpp")), "nom en double : forme longue remplacée")
        expect('"NkDouble.h"' in read(os.path.join(app, "local/use.cpp")), "nom en double : homonyme intact")
        ui = read(os.path.join(app, "ui.cpp"))
        expect(ui.endswith(MEMBERS), "membres `ui.ia.h`, `p->ia.h`, `ia.h` : intacts")
        expect(ui.startswith('#include "ai.h" // voir ai.h'), "inclusion et commentaire de ia.h : suivis")
        expect(run("check").returncode == 0, "check : propre après l'application")
        expect(run("apply").returncode == 0, "rejeu : sans erreur")
        with open(os.path.join(app, "main.cpp"), "a", encoding="utf-8") as handle:
            handle.write('#include "Kit/NkBarre.h"\n')
        expect(run("check").returncode == 1, "check : une ancienne mention dans un sous-module est vue")
    finally:
        shutil.rmtree(base, onerror=writable)

    print(f"{len(failures)} échec(s)")
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
