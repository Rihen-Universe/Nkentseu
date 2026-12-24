# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc d'équivalence : prouve qu'un changement de documentation ou de mise en forme ne
change PAS le code produit.

Principe : chaque unité de traduction d'un dossier est compilée en objet deux fois,
avec les fichiers modifiés dans leur version de référence (un commit git), puis dans
leur version de travail. Les objets doivent être identiques octet pour octet (sans
informations de débogage, qui portent les numéros de ligne).

Limite connue : une macro qui embarque `__LINE__` (assertions, journaux) change l'objet
quand des lignes sont ajoutées au-dessus d'elle, sans changer le comportement. Le banc
le signale (« différent ») ; on vérifie alors à la main que seule la ligne a bougé.

Usage :
    python nk_same_objects.py <racine_arbre> <dossier> [<dossier> ...]
        [--ref HEAD] [--db compile_commands.json] [--db-root racine] [--jobs 4]

Code de sortie : 0 si tous les objets sont identiques, 1 sinon.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _TOOL_DIR)

import nk_clang  # noqa: E402  (passe aussi le processus en priorité basse)
from nk_compile_db import CompileDatabase  # noqa: E402


def changed_files(root, ref):
    """
    @brief Fichiers suivis qui diffèrent entre la référence et l'arbre de travail.
    @param root Racine du dépôt.
    @param ref  Commit de référence.
    @return Liste de chemins relatifs (barres obliques).
    """
    result = subprocess.run(["git", "-C", root, "diff", "--name-only", ref, "--"],
                            capture_output=True, text=True, check=True)
    return [line for line in result.stdout.splitlines() if line.strip()]


def compile_objects(jobs, output_dir, tag, workers):
    """
    @brief Compile chaque unité en objet, sans informations de débogage.
    @param jobs       Liste de (chemin, arguments, dossier de travail).
    @param output_dir Dossier des objets.
    @param tag        Suffixe des objets ("ref" ou "work").
    @param workers    Nombre de compilations en parallèle.
    @return Dictionnaire chemin -> (chemin de l'objet ou None, message d'erreur).
    """
    def build(job):
        path, arguments, directory = job
        # -g et ses variantes retirées : les numéros de ligne ne doivent pas compter.
        cleaned = [a for a in arguments if not a.startswith("-g")]
        name = path.replace(":", "").replace("\\", "_").replace("/", "_") + "." + tag + ".o"
        output = os.path.join(output_dir, name)
        result = subprocess.run(["clang", "-c", "-g0"] + cleaned + [path, "-o", output],
                                capture_output=True, text=True, cwd=directory,
                                encoding="utf-8", errors="replace")
        if result.returncode != 0:
            return path, (None, result.stderr[-400:])
        return path, (output, "")

    with ThreadPoolExecutor(max_workers=workers) as pool:
        return dict(pool.map(build, jobs))


def main():
    parser = argparse.ArgumentParser(description="Objets identiques avant et après un changement.")
    parser.add_argument("root")
    parser.add_argument("dirs", nargs="+")
    parser.add_argument("--ref", default="HEAD")
    parser.add_argument("--db", default=None)
    parser.add_argument("--db-root", default=None)
    parser.add_argument("--jobs", type=int, default=4)
    options = parser.parse_args()

    root = os.path.abspath(options.root)
    db_path = options.db or os.path.join(root, "Build", "compile_commands.json")
    database = CompileDatabase(db_path, options.db_root or root, root)

    jobs = []
    for directory in options.dirs:
        for path in database.files_under(os.path.join(root, directory)):
            entry = database.entries_by_file[nk_clang.normalize_path(path)]
            jobs.append((path, entry["arguments"], entry["directory"]))

    changed = changed_files(root, options.ref)
    if not changed:
        print("aucun fichier modifié par rapport à " + options.ref)
        return 0

    output_dir = tempfile.mkdtemp(prefix="nk_same_objects_")
    backup_dir = tempfile.mkdtemp(prefix="nk_same_objects_backup_")
    try:
        # 1. La version de travail.
        work = compile_objects(jobs, output_dir, "work", options.jobs)

        # 2. La version de référence : les fichiers modifiés sont remplacés le temps de compiler.
        for relative in changed:
            source = os.path.join(root, relative)
            if os.path.exists(source):
                saved = os.path.join(backup_dir, relative.replace("/", "_"))
                shutil.copy2(source, saved)
            content = subprocess.run(["git", "-C", root, "show", f"{options.ref}:{relative}"],
                                     capture_output=True, check=False).stdout
            with open(source, "wb") as handle:
                handle.write(content)
        try:
            reference = compile_objects(jobs, output_dir, "ref", options.jobs)
        finally:
            # 3. Les fichiers de travail reviennent, quoi qu'il arrive.
            for relative in changed:
                saved = os.path.join(backup_dir, relative.replace("/", "_"))
                source = os.path.join(root, relative)
                if os.path.exists(saved):
                    shutil.copy2(saved, source)

        identical = 0
        different = []
        failed = []
        for path, _arguments, _directory in jobs:
            work_object, work_error = work[path]
            ref_object, ref_error = reference[path]
            if work_object is None or ref_object is None:
                failed.append((path, work_error or ref_error))
                continue
            with open(work_object, "rb") as a, open(ref_object, "rb") as b:
                if a.read() == b.read():
                    identical += 1
                else:
                    different.append(path)

        for path in different:
            print("  différent : " + os.path.relpath(path, root))
        for path, error in failed:
            print("  échec de compilation : " + os.path.relpath(path, root) + " : " + error.strip()[-200:])
        print(f"{len(jobs)} unités : {identical} identiques, {len(different)} différentes, "
              f"{len(failed)} en échec (référence {options.ref}, {len(changed)} fichier(s) modifié(s))")
        return 0 if not different and not failed else 1
    finally:
        shutil.rmtree(output_dir, ignore_errors=True)
        shutil.rmtree(backup_dir, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
