# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""Banc : aucun outil de renommage ne parcourt Labo/Prive.

Un arbre factice porte un fichier privé (canari) et un fichier public ; chaque parcours des outils doit rendre le
public et jamais le privé. Usage : banc_nk_private_dir.py [--tool <dossier des outils>] ; rend 1 au premier échec.
"""
import argparse, io, json, os, shutil, subprocess, sys, tempfile

parser = argparse.ArgumentParser()
parser.add_argument("--tool", default=os.path.dirname(os.path.abspath(__file__)))
options = parser.parse_args()
sys.path.insert(0, os.path.abspath(options.tool))
sys.dont_write_bytecode = True

import nk_author, nk_compile_db, nk_enum_values, nk_migrate, nk_rename

try:
    import nk_clang
except Exception:  # pas de libclang : le parcours de nk_clang n'est pas jugé
    nk_clang = None

racine = tempfile.mkdtemp(prefix="nk_banc_")
failures = 0


def write(relative, text):
    path = os.path.join(racine, relative)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)
    return path


def judge(name, paths):
    """Le parcours doit voir le public, jamais le privé."""
    global failures
    normal = [str(p).replace("\\", "/").lower() for p in paths]
    seen_private = any("/labo/prive/" in p or "canari_prive" in p for p in normal)
    seen_public = any("public" in p for p in normal)
    good = seen_public and not seen_private
    failures += 0 if good else 1
    print("%s %s (public vu : %s, privé vu : %s)" % ("OK " if good else "ROUGE", name, seen_public, seen_private))


public = write("Labo/Public/src/public.cpp", 'int publicValeur = 0; const char *s = "public_chaine";\n')
private = write("Labo/Prive/src/secret.cpp", 'int ancienNom = 0; const char *s = "canari_prive";\n')
write("Labo/Public/Public.jenga", "")
write("Labo/Prive/Prive.jenga", "")
table = write("table.tsv", "module\tkind\told_name\tnew_name\tscope\tnote\nPublic\ttoken\tancienNom\tnewName\tLabo\t\n")
write("Labo/Public/src/autre.cpp", "int ancienNom = 1;\n")

judge("nk_rename.iter_source_files", nk_rename.iter_source_files(racine, ""))
judge("nk_rename.iter_source_files (portée Labo)", nk_rename.iter_source_files(racine, "Labo"))
judge("nk_rename.find_candidates",
      list(map(str, nk_rename.find_candidates(racine, nk_rename.load_table(table)))) + [public])
if nk_clang is not None:
    judge("nk_clang.source_files", nk_clang.source_files(racine))

base = os.path.join(racine, "compile_commands.json")
with open(base, "w", encoding="utf-8") as handle:
    json.dump([{"directory": racine, "file": f, "arguments": ["clang", "-c", f]} for f in (public, private)], handle)
judge("base de compilation (files_under)", nk_compile_db.CompileDatabase(base, racine, racine).files_under(racine))

judge("nk_enum_values.literal_names",
      nk_enum_values.literal_names(racine))
judge("nk_migrate.fichiers_du_projet", nk_migrate.fichiers_du_projet(racine, (".cpp",)))
judge("nk_author.tracked_files", nk_author.tracked_files(racine, racine))

# De bout en bout : « check » ne doit rien citer du dossier privé.
run = subprocess.run([sys.executable, os.path.join(options.tool, "nk_rename.py"), "check", racine, "--table", table],
                     capture_output=True, encoding="utf-8", errors="replace",
                     env=dict(os.environ, PYTHONDONTWRITEBYTECODE="1", PYTHONIOENCODING="utf-8"))
out = run.stdout + run.stderr
good = "autre.cpp" in out and "secret.cpp" not in out
failures += 0 if good else 1
print("%s nk_rename.py check (public cité : %s, privé cité : %s)"
      % ("OK " if good else "ROUGE", "autre.cpp" in out, "secret.cpp" in out))

shutil.rmtree(racine, ignore_errors=True)
print("banc_nk_private_dir : %s (%d échec(s))" % ("vert" if failures == 0 else "ROUGE", failures))
sys.exit(1 if failures else 0)
