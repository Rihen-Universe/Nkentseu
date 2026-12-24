# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Vérification de compilation rapide : `clang -fsyntax-only` sur les unités d'un dossier.

Rôle : prouver qu'un renommage ou un ajout de documentation n'a rien cassé, sans
construire (pas d'objet, pas d'édition de liens), avec les réglages exacts de la base
de compilation. Compte les erreurs ET les avertissements : la règle du projet est
zéro avertissement.

Usage :
    python nk_syntax_check.py <racine_arbre> <dossier> [<dossier> ...]
        [--db compile_commands.json] [--db-root racine] [--jobs 4] [--log journal.txt]
        [--file-table file_table.tsv]

`--file-table` : les unités renommées par nk_rename_files.py sont cherchées sous leur
nouveau nom (la base, écrite avant, porte encore l'ancien).

Code de sortie : 0 si aucune erreur ni avertissement, 1 sinon.
"""

import argparse
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _TOOL_DIR)

import nk_clang  # noqa: E402  (passe aussi le processus en priorité basse)
from nk_compile_db import CompileDatabase  # noqa: E402


def check_file(job):
    """
    @brief Compile un fichier en analyse seule.
    @param job Tuple (chemin, arguments, dossier de travail).
    @return Tuple (chemin, nombre d'erreurs, nombre d'avertissements, sortie du compilateur).
    """
    path, arguments, directory = job
    command = ["clang", "-fsyntax-only"] + arguments + [path]
    result = subprocess.run(command, capture_output=True, text=True, cwd=directory,
                            encoding="utf-8", errors="replace")
    output = result.stderr
    errors = output.count(": error:") + output.count(": fatal error:")
    warnings = output.count(": warning:")
    if result.returncode != 0 and errors == 0:
        errors = 1
    return path, errors, warnings, output


def main():
    parser = argparse.ArgumentParser(description="clang -fsyntax-only sur des dossiers.")
    parser.add_argument("root")
    parser.add_argument("dirs", nargs="+", help="dossiers relatifs à la racine")
    parser.add_argument("--db", default=None)
    parser.add_argument("--db-root", default=None)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--log", default=None, help="journal complet des diagnostics")
    parser.add_argument("--file-table", default=None, help="table des noms de fichiers (nk_rename_files.py)")
    options = parser.parse_args()

    root = os.path.abspath(options.root)
    db_path = options.db or os.path.join(root, "Build", "compile_commands.json")
    database = CompileDatabase(db_path, options.db_root or root, root)
    if options.file_table:
        from nk_rename_files import load_table as load_file_table
        database.apply_file_renames(load_file_table(options.file_table))

    jobs = []
    for directory in options.dirs:
        for path in database.files_under(os.path.join(root, directory)):
            entry = database.entries_by_file[nk_clang.normalize_path(path)]
            jobs.append((path, entry["arguments"], entry["directory"]))

    with ThreadPoolExecutor(max_workers=options.jobs) as pool:
        results = list(pool.map(check_file, jobs))

    total_errors = sum(r[1] for r in results)
    total_warnings = sum(r[2] for r in results)

    if options.log:
        with open(options.log, "w", encoding="utf-8") as handle:
            for path, errors, warnings, output in results:
                if errors or warnings:
                    handle.write(f"=== {path} : {errors} erreur(s), {warnings} avertissement(s)\n{output}\n")

    for path, errors, warnings, _output in results:
        if errors or warnings:
            print(f"  {os.path.relpath(path, root)} : {errors} erreur(s), {warnings} avertissement(s)")
    print(f"{len(jobs)} unités, {total_errors} erreur(s), {total_warnings} avertissement(s)")
    return 0 if total_errors == 0 and total_warnings == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
