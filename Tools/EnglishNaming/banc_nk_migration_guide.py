# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_migration_guide.py : le guide de migration (ancien nom -> nouveau nom) tiré des tables.

De petites tables sont écrites dans un dossier temporaire (une table commune, un module NKFoo en trois passes, une
table de fichiers), puis le guide est produit dans un faux dossier Docs. Sont attendus :
- une ligne connue de la table dans la page du module, en français et en anglais ;
- un renommage en trois passes donné une seule fois, de l'origine au nom final (l'étape du milieu absente) ;
- une méthode d'un type renommé et une valeur d'une énumération renommée : ancien type à gauche, nouveau à droite ;
- les noms internes absents (locale, paramètre, jeton, nom d'un seul .cpp, espace anonyme) ;
- l'en-tête renommé présent, l'en-tête d'un banc et un .cpp absents ; le sommaire qui compte et relie le module ;
- `--check` à 0 juste après l'écriture, à 1 quand une table change ;
- CONTRE-ÉPREUVE : une ligne retirée de la table disparaît du guide une fois régénéré.

Usage : python banc_nk_migration_guide.py [--tool chemin/nk_migration_guide.py]   (rend 0 si tout passe)
Une copie mutée de l'outil passée par --tool doit faire échouer le banc.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

ENTETE = "module\tkind\told_name\tnew_name\tscope\tnote\n# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen\n"

COMMUNE = ENTETE + "\n".join([
    "NKBar\tfunction\tnkentseu::LireTout\tReadAll\t\tfonction publique",
    "NKBar\tlocal\tnkentseu::LireTout()::compte\tcount\tKernel/Bar/src/Bar.cpp\tlocale",
    "NKBar\ttoken\tTestLecture\tReadTest\tKernel/Bar/tests/test_bar.cpp\tjeton de banc",
]) + "\n"

NOMS = ENTETE + "\n".join([
    "NKFoo\tclass\tnkentseu::NkChoseFr\tNkThing\t\ttype public",
    "NKFoo\tmethod\tnkentseu::NkChoseFr::Lire\tRead\t\tméthode publique",
    "NKFoo\tenum\tnkentseu::NkGenreFr\tNkFooKind\t\ténumération publique",
    "NKFoo\tparameter\tnkentseu::NkChoseFr::Lire()::taille\tsize\tKernel/Foo/src/Foo.h\tparamètre",
    "NKFoo\tfunction\tnkentseu::(anonymous)::Aider\tHelp\tKernel/Foo/src/Foo.cpp\tespace anonyme",
    "NKFoo\tfunction\tnkentseu::Calculer\tCompute\tKernel/Foo/src/Foo.cpp\tfonction d'un seul .cpp",
]) + "\n"

ENUM = ENTETE + "\n".join([
    "NKFoo\tenumerator\tnkentseu::NkFooKind::NK_IVEC2\tNK_FooKind_Ivec_2\t\t",
    "NKFoo\tenumerator\tnkentseu::NkFooKind::NK_PLAIN\tNK_FooKind_Plain\t\t",
]) + "\n"

ENUM2 = ENTETE + "\n".join([
    "NKFoo\tenumerator\tnkentseu::NkFooKind::NK_FooKind_Ivec_2\tNK_FooKind_Ivec2\t\t",
]) + "\n"

FICHIERS = "module\told_path\tnew_path\talias\tscope\tnote\n# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen\n" + \
    "\n".join([
        "NKFoo\tKernel/Foo/src/NKFoo/NkChoseFr.h\tKernel/Foo/src/NKFoo/NkThing.h\t\t\t",
        "NKFoo\tKernel/Foo/src/NKFoo/NkChoseFr.cpp\tKernel/Foo/src/NKFoo/NkThing.cpp\t\t\t",
        "NKFoo\tKernel/Foo/tests/NkBancFr.h\tKernel/Foo/tests/NkTestBench.h\t\t\t",
    ]) + "\n"


def ecrire(chemin, texte):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    with open(chemin, "w", encoding="utf-8", newline="\n") as f:
        f.write(texte)


def lire(chemin):
    if not os.path.isfile(chemin):
        return ""
    with open(chemin, encoding="utf-8") as f:
        return f.read()


def lancer(outil, tables, docs, *extra):
    r = subprocess.run([sys.executable, outil, "--tables", tables, "--docs", docs, *extra], capture_output=True,
                       text=True, encoding="utf-8", errors="replace", env=dict(os.environ, PYTHONIOENCODING="utf-8"))
    return r.returncode, r.stdout + r.stderr


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                       "nk_migration_guide.py"))
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    etat = {"fautes": 0, "controles": 0}

    def attendre(condition, message):
        etat["controles"] += 1
        if not condition:
            etat["fautes"] += 1
            print("FAUTE : " + message)

    travail = tempfile.mkdtemp(prefix="banc_guide_")
    try:
        tables = os.path.join(travail, "EnglishNaming")
        docs = os.path.join(travail, "Docs")
        ecrire(os.path.join(tables, "rename_table.tsv"), COMMUNE)
        ecrire(os.path.join(tables, "tables", "rename_NKFoo.tsv"), NOMS)
        ecrire(os.path.join(tables, "tables", "rename_NKFoo_enum.tsv"), ENUM)
        ecrire(os.path.join(tables, "tables", "rename_NKFoo_enum2.tsv"), ENUM2)
        ecrire(os.path.join(tables, "tables", "files_NKFoo.tsv"), FICHIERS)

        code, sortie = lancer(options.tool, tables, docs)
        attendre(code == 0, f"écriture : code {code} : {sortie.strip()[-300:]}")
        fr = lire(os.path.join(docs, "site", "fr", "nkentseu", "guides", "migration", "nkfoo.md"))
        en = lire(os.path.join(docs, "site", "en", "nkentseu", "guides", "migration", "nkfoo.md"))
        bar = lire(os.path.join(docs, "site", "fr", "nkentseu", "guides", "migration", "nkbar.md"))
        somm = lire(os.path.join(docs, "site", "fr", "nkentseu", "guides", "migration-noms-anglais.md"))

        attendre("| `NkChoseFr` | `NkThing` | classe |" in fr, "ligne connue absente de la page française")
        attendre("| `NkChoseFr` | `NkThing` | class |" in en, "ligne connue absente de la page anglaise")
        attendre("| `LireTout` | `ReadAll` | fonction |" in bar, "ligne de la table commune absente")
        attendre("| `NkGenreFr::NK_IVEC2` | `NkFooKind::NK_FooKind_Ivec2` | valeur d'énumération |" in fr,
                 "renommage en trois passes : origine -> nom final absent")
        attendre("NK_FooKind_Ivec_2`" not in fr, "l'étape du milieu (NK_FooKind_Ivec_2) apparaît dans le guide")
        attendre("| `NkChoseFr::Lire` | `NkThing::Read` | méthode |" in fr,
                 "méthode d'un type renommé : ancien type à gauche, nouveau à droite")
        attendre("| `NkGenreFr::NK_PLAIN` | `NkFooKind::NK_FooKind_Plain` | valeur d'énumération |" in fr,
                 "valeur d'une énumération renommée : l'ancien type n'est pas à gauche")
        for interne in ("compte", "taille", "Aider", "Calculer", "TestLecture"):
            attendre(f"`{interne}" not in fr + bar, f"nom interne dans le guide : {interne}")
        attendre("| `Kernel/Foo/src/NKFoo/NkChoseFr.h` | `Kernel/Foo/src/NKFoo/NkThing.h` |" in fr,
                 "en-tête renommé absent")
        attendre("NkChoseFr.cpp" not in fr and "NkBancFr.h" not in fr, "un .cpp ou un en-tête de banc dans le guide")
        attendre("| [NKFoo](@/guides/migration/nkfoo) | 5 | 1 |" in somm,
                 "le sommaire ne compte pas ou ne relie pas NKFoo (5 noms, 1 en-tête)")

        code, sortie = lancer(options.tool, tables, docs, "--check")
        attendre(code == 0, f"--check juste après l'écriture : code {code} : {sortie.strip()[-300:]}")

        # (25/12/2026) Une page extraite en CRLF (git sous Windows) n'est pas périmée : seul le texte compte.
        page = os.path.join(docs, "site", "fr", "nkentseu", "guides", "migration", "nkfoo.md")
        with open(page, "rb") as f:
            octets = f.read()
        with open(page, "wb") as f:
            f.write(octets.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
        code, sortie = lancer(options.tool, tables, docs, "--check")
        attendre(code == 0, f"--check sur une page en CRLF : attendu 0, lu {code}")
        with open(page, "wb") as f:
            f.write(octets)

        # CONTRE-ÉPREUVE : la ligne de la classe retirée de la table.
        ecrire(os.path.join(tables, "tables", "rename_NKFoo.tsv"),
               NOMS.replace("NKFoo\tclass\tnkentseu::NkChoseFr\tNkThing\t\ttype public\n", ""))
        code, sortie = lancer(options.tool, tables, docs, "--check")
        attendre(code == 1, f"--check après le retrait d'une ligne : attendu 1, lu {code}")
        lancer(options.tool, tables, docs)
        fr = lire(os.path.join(docs, "site", "fr", "nkentseu", "guides", "migration", "nkfoo.md"))
        attendre("| `NkChoseFr` | `NkThing` |" not in fr, "la ligne retirée de la table reste dans le guide")
        attendre("| `NkGenreFr` | `NkFooKind` | énumération |" in fr, "une ligne non retirée a disparu")
    finally:
        shutil.rmtree(travail, ignore_errors=True)

    print(f"banc nk_migration_guide : {etat['controles']} contrôles, {etat['fautes']} faute(s)")
    return 1 if etat["fautes"] else 0


if __name__ == "__main__":
    sys.exit(main())
