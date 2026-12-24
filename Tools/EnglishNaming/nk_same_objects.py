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

Pour un commit de RENOMMAGE, les noms des symboles changent ; `--renames table.tsv`
compare alors les objets différents au nom près (voir nk_coff.py) : mêmes octets de code
et de données, mêmes relocalisations, même cible pour chaque appel une fois les anciens
noms traduits par la table.

Limite du mode renommage : une macro qui écrit son expression en texte (`ASSERT_TRUE(x)`
garde la chaîne "x", `TEST_CASE(a, b)` garde "b") change les chaînes, donc les adresses
des données et les octets du code qui les visent : l'unité est dite « différente » alors
que seul le texte d'un message a changé (vu sur NKPlatform/tests/test_env.cpp le 24/12).
Le banc de l'unité tranche alors : il doit donner les mêmes résultats avant et après.

(24/12, décision du coordinateur) L'arbre n'est JAMAIS écrit. La référence se compile à
travers une surcouche de fichiers de clang (`-ivfsoverlay`) : chaque source modifiée y est
lue dans sa version de référence, copiée dans un dossier temporaire, sous le même nom
(`use-external-names: false`, donc __FILE__ et les inclusions relatives ne bougent pas).
Avant, les sources de l'arbre étaient remplacées le temps de compiler puis remises : une
édition faite pendant ce temps se perdait, et un fichier verrouillé un instant restait dans
sa version de référence (deux agents l'ont vu). Banc : banc_nk_same_objects.py.

Usage :
    python nk_same_objects.py <racine_arbre> <dossier> [<dossier> ...]
        [--ref HEAD] [--db compile_commands.json] [--db-root racine] [--jobs 4]
        [--renames rename_table.tsv]

Code de sortie : 0 si tous les objets sont identiques, 1 sinon.
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _TOOL_DIR)

import nk_clang  # noqa: E402  (passe aussi le processus en priorité basse)
import nk_coff  # noqa: E402
from nk_compile_db import CompileDatabase  # noqa: E402
from nk_rename import load_table  # noqa: E402

_SOURCE_EXTENSIONS = (".h", ".hpp", ".hh", ".hxx", ".inl", ".c", ".cc", ".cpp", ".cxx", ".m", ".mm")


def _copy_with_retry(source, destination, attempts=20):
    """
    @brief Copie un fichier, en réessayant si un autre programme le tient ouvert.
    @param source      Fichier à copier.
    @param destination Fichier à écrire.
    @param attempts    Nombre d'essais (un quart de seconde entre deux).
    @return Vrai si la copie a réussi et que le contenu est vérifié.
    """
    for _ in range(attempts):
        try:
            shutil.copyfile(source, destination)
            with open(source, "rb") as a, open(destination, "rb") as b:
                if a.read() == b.read():
                    return True
        except OSError:
            pass
        time.sleep(0.25)
    return False


def changed_files(root, ref):
    """
    @brief Fichiers suivis qui diffèrent entre la référence et l'arbre de travail.
    @param root Racine du dépôt.
    @param ref  Commit de référence.
    @return Liste de chemins relatifs (barres obliques).
    """
    # --no-renames : un fichier renommé compte sous ses deux noms ; l'ancien est remis le
    # temps de compiler la référence, le nouveau est vidé puis rendu (absent de la référence).
    result = subprocess.run(["git", "-C", root, "diff", "--name-only", "--no-renames", ref, "--"],
                            capture_output=True, text=True, check=True)
    return [line for line in result.stdout.splitlines() if line.strip()]


def write_overlay(root, ref, changed, overlay_dir):
    """
    @brief Écrit la surcouche de clang qui montre les sources modifiées dans leur version de référence.

    Chaque fichier est copié sous `overlay_dir/<chemin relatif>` (vide s'il n'existe pas dans la
    référence, comme un fichier ajouté depuis) ; l'arbre lui-même n'est jamais écrit.

    @param root        Racine du dépôt.
    @param ref         Commit de référence.
    @param changed     Chemins relatifs des sources modifiées.
    @param overlay_dir Dossier temporaire de la surcouche.
    @return Chemin du fichier de surcouche (JSON, que clang lit comme du YAML).
    """
    root_slash = root.replace("\\", "/")
    entries = []
    for relative in changed:
        content = subprocess.run(["git", "-C", root, "show", f"{ref}:{relative}"],
                                 capture_output=True, check=False).stdout
        copy = os.path.join(overlay_dir, "ref", relative)
        os.makedirs(os.path.dirname(copy), exist_ok=True)
        with open(copy, "wb") as handle:
            handle.write(content)
        entries.append({"type": "file", "name": root_slash + "/" + relative,
                        "external-contents": copy.replace("\\", "/")})
    path = os.path.join(overlay_dir, "surcouche.yaml")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump({"version": 0, "case-sensitive": "false", "use-external-names": False, "roots": entries},
                  handle)
    return path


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
        # Un 4e élément, s'il est là, est le fichier à compiler (l'ancien nom d'une unité
        # renommée, pour la référence) ; le résultat reste rangé sous le chemin de l'unité.
        path, arguments, directory = job[:3]
        source = job[3] if len(job) > 3 else path
        extra = list(job[4]) if len(job) > 4 else []
        # -g et ses variantes retirées : les numéros de ligne ne doivent pas compter.
        cleaned = [a for a in arguments if not a.startswith("-g")]
        name = path.replace(":", "").replace("\\", "_").replace("/", "_") + "." + tag + ".o"
        output = os.path.join(output_dir, name)
        result = subprocess.run(["clang", "-c", "-g0"] + cleaned + extra + [source, "-o", output],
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
    parser.add_argument("--renames", default=None,
                        help="table de renommage : compare au nom près les objets différents")
    parser.add_argument("--file-table", default=None,
                        help="table des noms de fichiers : une unité renommée est comparée à son ancien nom")
    options = parser.parse_args()

    translate = None
    if options.renames:
        # Seuls les genres qui apparaissent dans les noms de symboles comptent. Une variable
        # locale STATIQUE y figure (`_ZZ...E4etat`, et sa garde `_ZGVZ...`) : les locales sont
        # traduites aussi. Sans risque de faux « identique » : un homonyme non renommé, traduit
        # à tort côté référence, ne retrouve pas son nom côté travail et reste « différent ».
        renames = {}
        for row in load_table(options.renames):
            # (24/12) Une valeur d'énumération n'entre jamais dans un nom de symbole : la traduire
            # renommait à tort une homonyme (NkWorld::Destroy pour NkDeferredOp::Destroy, NKECS).
            if row.kind not in ("parameter", "token", "enumerator"):
                renames[row.old_short] = row.new_name.split("::")[-1]
        translate = nk_coff.make_translator(renames)

    root = os.path.abspath(options.root)
    db_path = options.db or os.path.join(root, "Build", "compile_commands.json")
    database = CompileDatabase(db_path, options.db_root or root, root)
    if options.file_table:
        from nk_rename_files import load_table as load_file_table
        database.apply_file_renames(load_file_table(options.file_table))

    # Une unité renommée (table des noms de fichiers) se compile sous son nouveau nom pour
    # la version de travail, sous l'ancien pour la référence (l'ancien fichier est remis le
    # temps de compiler, comme toute source modifiée).
    # Une unité renommée AVANT la référence n'a plus son ancien nom dans la référence : on la
    # compile alors sous son nouveau nom des deux côtés (sinon « fichier absent », à tort).
    listed = subprocess.run(["git", "-C", root, "ls-tree", "-r", "--name-only", options.ref],
                            capture_output=True, text=True, encoding="utf-8", check=True).stdout
    in_reference = {line.strip().lower() for line in listed.splitlines() if line.strip()}

    def reference_source(path, entry):
        old = entry.get("reference_file")
        if not old:
            return path
        relative = os.path.relpath(old, root).replace("\\", "/").lower()
        return old if relative in in_reference else path

    jobs = []
    reference_jobs = []
    for directory in options.dirs:
        for path in database.files_under(os.path.join(root, directory)):
            entry = database.entries_by_file[nk_clang.normalize_path(path)]
            jobs.append((path, entry["arguments"], entry["directory"]))
            reference_jobs.append((path, entry["arguments"], entry["directory"],
                                   reference_source(path, entry)))

    # Seules les sources C et C++ comptent pour la compilation ; les outils, la table et
    # les textes ne sont jamais échangés (un script en cours d'usage peut être verrouillé).
    changed = [relative for relative in changed_files(root, options.ref)
               if relative.lower().endswith(_SOURCE_EXTENSIONS)]
    if not changed:
        print("aucune source modifiée par rapport à " + options.ref)
        return 0

    output_dir = tempfile.mkdtemp(prefix="nk_same_objects_")
    overlay_dir = tempfile.mkdtemp(prefix="nk_same_objects_ref_")
    try:
        # 1. La version de travail.
        work = compile_objects(jobs, output_dir, "work", options.jobs)

        # 2. La version de référence, à travers la surcouche : l'arbre n'est jamais écrit. Une unité
        #    renommée dont l'ancien nom n'existe plus sur le disque se compile depuis sa copie, ses
        #    inclusions entre guillemets cherchées aussi dans son ancien dossier, __FILE__ ramené à l'arbre.
        overlay = write_overlay(root, options.ref, changed, overlay_dir)
        overlay_root = os.path.join(overlay_dir, "ref").replace("\\", "/")
        overlaid = []
        for path, arguments, directory, source in reference_jobs:
            extra = ["-ivfsoverlay", overlay]
            if not os.path.exists(source):
                relative = os.path.relpath(source, root).replace("\\", "/")
                extra += ["-iquote", os.path.dirname(source),
                          "-fmacro-prefix-map=" + overlay_root + "=" + root.replace("\\", "/")]
                source = os.path.join(overlay_root, relative)
            overlaid.append((path, arguments, directory, source, extra))
        reference = compile_objects(overlaid, output_dir, "ref", options.jobs)

        identical = 0
        same_but_names = 0
        different = []
        failed = []
        for path, _arguments, _directory in jobs:
            work_object, work_error = work[path]
            ref_object, ref_error = reference[path]
            if work_object is None or ref_object is None:
                failed.append((path, work_error or ref_error))
                continue
            with open(work_object, "rb") as a, open(ref_object, "rb") as b:
                work_data = a.read()
                ref_data = b.read()
            if work_data == ref_data:
                identical += 1
                continue
            if translate is not None:
                problems = nk_coff.compare(ref_data, work_data, translate)
                if not problems:
                    same_but_names += 1
                    continue
                different.append((path, problems))
            else:
                different.append((path, []))

        for path, problems in different:
            print("  différent : " + os.path.relpath(path, root))
            for problem in problems[:5]:
                print("      " + problem)
        for path, error in failed:
            print("  échec de compilation : " + os.path.relpath(path, root) + " : " + error.strip()[-200:])
        names_note = f", {same_but_names} identiques au nom près" if translate is not None else ""
        print(f"{len(jobs)} unités : {identical} identiques{names_note}, {len(different)} différentes, "
              f"{len(failed)} en échec (référence {options.ref}, {len(changed)} source(s) modifiée(s))")
        return 0 if not different and not failed else 1
    finally:
        shutil.rmtree(output_dir, ignore_errors=True)
        shutil.rmtree(overlay_dir, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
