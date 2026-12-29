# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
@file nk_migrate.py
@brief Migre un projet d'utilisateur écrit pour un kit 1.x (anciens noms) vers les noms anglais de la refonte.
@author TEUGUIA TADJUIDJE Rodolf Séderis

Le projet garde son code ; seuls les noms du moteur qu'il emploie changent (types, fonctions, champs, valeurs
d'énumération, macros) et ses `#include` des fichiers renommés. C'est nk_rename.py, appliqué au dossier du projet :
le compilateur analyse chaque source du projet avec les en-têtes de l'ANCIEN kit (ceux pour lesquels le projet a été
écrit), donc chaque nom est résolu vers sa vraie déclaration, et un homonyme du projet n'est jamais touché.

Usage :
    python nk_migrate.py <dossier du projet> --ancien-kit <dossier> [--ancien-kit <dossier>...] [--essai]
                         [--rapport rapport.tsv] [--define NOM=VALEUR...]

  --ancien-kit : dossier d'un kit 1.x (son `include/` est pris s'il existe) ou dossier d'en-têtes ; répétable.
  --essai      : migre une copie temporaire du projet et affiche les différences ligne à ligne ; aucun fichier du
                 projet n'est modifié.

La table : toutes les tables de la refonte (rename_table*.tsv, tables/rename_*.tsv), réunies en une seule et
réécrites dans l'ANCIEN vocabulaire : une valeur d'énumération dont le type a aussi été renommé est cherchée sous
l'ancien nom du type, celui que les en-têtes du kit 1.x déclarent. Les lignes propres à nos fichiers (variables
locales, paramètres, jetons) ne servent pas à un projet et sont écartées ; les portées de nos dossiers aussi.
"""

import argparse
import difflib
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

_TOOL_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, _TOOL_DIR)

from nk_rename_files import include_path  # noqa: E402
from nk_compile_db import is_private  # noqa: E402

# Genres qui désignent un nom que le code d'un utilisateur peut employer.
_GENRES_PUBLICS = {"class", "struct", "union", "enum", "enumerator", "function", "method", "field", "variable",
                   "typedef", "macro", "namespace"}
# Genres qui ouvrent une portée (leur nouveau nom qualifié préfixe d'autres lignes).
_GENRES_PORTEE = {"class", "struct", "union", "enum", "namespace", "typedef"}
_SOURCES = (".cpp", ".cc", ".cxx", ".c", ".mm")
_TEXTES = (".h", ".hpp", ".inl", ".cpp", ".cc", ".cxx", ".c", ".mm", ".m")
_EXCLUS = {".git", "Build", "build", "Kits", "Externals", "node_modules", "__pycache__", ".vs"}


def tables_de_la_refonte():
    """
    @brief Liste les tables de renommage des noms, puis celles des valeurs d'énumération.
    @return Liste de chemins, les tables de noms d'abord.
    """
    noms = [os.path.join(_TOOL_DIR, "rename_table.tsv")]
    noms += sorted(glob.glob(os.path.join(_TOOL_DIR, "rename_table_*.tsv")))
    tables = sorted(glob.glob(os.path.join(_TOOL_DIR, "tables", "rename_*.tsv")))
    noms += [t for t in tables if "_enum" not in os.path.basename(t)]
    noms += [t for t in tables if "_enum" in os.path.basename(t)]
    return [t for t in noms if os.path.isfile(t)]


def lire_lignes(chemins):
    """
    @brief Lit les lignes publiques de toutes les tables.
    @param chemins Tables à lire, dans l'ordre.
    @return Liste de tuples (genre, ancien nom qualifié, nouveau nom court, table d'origine).
    """
    lignes = []
    for chemin in chemins:
        with open(chemin, encoding="utf-8") as f:
            for numero, ligne in enumerate(f):
                champs = ligne.rstrip("\r\n").split("\t")
                if numero == 0 or len(champs) < 4 or ligne.startswith("#"):
                    continue
                genre, ancien, neuf = champs[1], champs[2], champs[3]
                if genre in _GENRES_PUBLICS and ancien and neuf:
                    lignes.append((genre, ancien, neuf, os.path.basename(chemin)))
    return lignes


def parent(nom):
    """
    @brief La portée d'un nom qualifié (tout sauf le dernier composant, hors parenthèses).
    @param nom Nom qualifié (`nkentseu::NkFoo::Bar`).
    @return La portée (`nkentseu::NkFoo`), ou une chaîne vide.
    """
    profondeur, coupe = 0, -1
    for i, c in enumerate(nom):
        if c in "(<":
            profondeur += 1
        elif c in ")>":
            profondeur -= 1
        elif profondeur == 0 and nom.startswith("::", i):
            coupe = i
    return nom[:coupe] if coupe >= 0 else ""


def vers_ancien_vocabulaire(lignes):
    """
    @brief Réécrit chaque ancien nom qualifié avec les ANCIENS noms de ses portées.

    Une table écrite après une autre cite les portées sous leur nom neuf (la table des valeurs de NKRHI écrit
    `nkentseu::NkGPUFormat::NK_R8_UNORM` après le renommage des types) ; les en-têtes d'un kit 1.x, eux, ne
    connaissent que les anciens noms de ces portées.

    @param lignes Lignes lues (genre, ancien, neuf, table).
    @return (lignes réécrites, nombre de noms réécrits).
    """
    neuf_vers_ancien = {}
    for genre, ancien, neuf, _table in lignes:
        if genre in _GENRES_PORTEE:
            p = parent(ancien)
            neuf_vers_ancien[(p + "::" if p else "") + neuf] = ancien
    reecrits = 0
    resultat = []
    for genre, ancien, neuf, table in lignes:
        nom = ancien
        for _ in range(8):  # point fixe : une portée renommée plusieurs fois
            p = parent(nom)
            prefixe = p
            change = False
            while prefixe:
                if prefixe in neuf_vers_ancien and neuf_vers_ancien[prefixe] != prefixe:
                    nom = neuf_vers_ancien[prefixe] + nom[len(prefixe):]
                    change = True
                    break
                prefixe = parent(prefixe)
            if not change:
                break
        if nom != ancien:
            reecrits += 1
        resultat.append((genre, nom, neuf, table))
    return resultat, reecrits


def identifiants_du_kit(kits):
    """
    @brief Les identifiants de l'ancien kit, PAR PORTÉE (pour la garde de composer_les_chaines).

    Pour chaque nom court de portée (classe, structure, énumération, espace) : les identifiants des fichiers qui la
    déclarent. Une garde globale bloquait trop : NK_WATER existe ailleurs dans l'ancien kit, pas dans NkPresetP2D.

    @param kits Dossiers d'en-têtes de l'ancien kit.
    @return Dictionnaire nom court de portée -> ensemble d'identifiants.
    """
    par_portee = {}
    for kit in kits:
        for dossier, sous, fichiers in os.walk(kit):
            sous[:] = [s for s in sous if s not in _EXCLUS and not is_private(os.path.join(dossier, s))]
            for nom in fichiers:
                if nom.endswith((".h", ".hpp", ".inl")):
                    try:
                        with open(os.path.join(dossier, nom), encoding="utf-8", errors="replace") as f:
                            texte = f.read()
                    except OSError:
                        continue
                    ids = set(re.findall(r"[A-Za-z_][A-Za-z0-9_]*", texte))
                    for portee in re.findall(r"\b(?:class|struct|union|enum|namespace)\s+(?:class\s+)?([A-Za-z_]\w*)",
                                             texte):
                        par_portee.setdefault(portee, set()).update(ids)
    return par_portee


def composer_les_chaines(lignes, anciens_identifiants=None):
    """
    @brief Mène chaque ancien nom jusqu'à son nom FINAL quand il a été renommé en deux temps.

    Une valeur d'énumération renommée par la table d'un module puis par la table des valeurs (NkPresetP2D::NK_EAU
    devient NK_WATER dans rename_NKPhysics.tsv, puis NK_WATER devient NK_PresetP2D_Water dans
    rename_NKPhysics_enum.tsv) : le kit 1.x écrit NK_EAU, le nouveau kit ne connaît que NK_PresetP2D_Water ; poser
    NK_WATER, le nom intermédiaire, laissait un projet qui ne compile plus (26/12/2026, UKBlob dans Labo).

    Une chaîne n'est suivie que si le nom intermédiaire N'EXISTE PAS dans l'ancien kit : sinon c'est un autre nom,
    déjà là, qui a été renommé à son tour (Foo::Add -> Append pour libérer Add, et Foo::Ajouter -> Add) ; composer
    ferait de Ajouter un Append.

    @param lignes Lignes dans l'ancien vocabulaire (genre, ancien qualifié, neuf court, table).
    @param anciens_identifiants Identifiants de l'ancien kit par portée (identifiants_du_kit ; None : aucune garde).
    @return (lignes, nombre de lignes dont le nouveau nom a été composé).
    """
    suivant = {}
    for genre, ancien, neuf, _table in lignes:
        suivant.setdefault((genre, ancien), neuf)
    composees = 0
    resultat = []
    for genre, ancien, neuf, table in lignes:
        p = parent(ancien)
        final, vus = neuf, {neuf}
        for _ in range(8):  # point fixe, sans boucle
            if anciens_identifiants is not None:
                portee = parent(ancien).split("::")[-1] if parent(ancien) else ""
                if final in anciens_identifiants.get(portee, set()):
                    break
            cle = (genre, (p + "::" if p else "") + final)
            prochain = suivant.get(cle)
            if prochain is None or prochain in vus:
                break
            vus.add(prochain)
            final = prochain
        if final != neuf:
            composees += 1
        resultat.append((genre, ancien, final, table))
    return resultat, composees


def table_reunie(lignes, sortie):
    """
    @brief Écrit la table unique du projet (sans portée), sans doublon ; signale les contradictions.
    @param lignes Lignes dans l'ancien vocabulaire.
    @param sortie Chemin de la table écrite.
    @return Nombre de lignes écrites.
    """
    vues = {}
    contradictions = 0
    for genre, ancien, neuf, table in lignes:
        cle = (genre, ancien)
        if cle in vues:
            if vues[cle][0] != neuf:
                contradictions += 1
                print(f"contradiction écartée : {ancien} -> {vues[cle][0]} ({vues[cle][1]}) ou {neuf} ({table})")
            continue
        vues[cle] = (neuf, table)
    with open(sortie, "w", encoding="utf-8", newline="\n") as f:
        f.write("module\tkind\told_name\tnew_name\tscope\tnote\n")
        for (genre, ancien), (neuf, table) in vues.items():
            f.write(f"MIGRATION\t{genre}\t{ancien}\t{neuf}\t\t{table}\n")
    if contradictions:
        print(f"{contradictions} contradiction(s) : la première ligne lue est gardée")
    return len(vues)


def fichiers_du_projet(projet, extensions):
    """
    @brief Liste les fichiers du projet (hors Kits/, Build/, .git...).
    @param projet Dossier du projet.
    @param extensions Extensions retenues.
    @return Liste triée de chemins absolus.
    """
    trouves = []
    for dossier, sous, fichiers in os.walk(projet):
        sous[:] = [s for s in sous if s not in _EXCLUS and not is_private(os.path.join(dossier, s))]
        trouves += [os.path.join(dossier, f) for f in fichiers if f.endswith(extensions)]
    return sorted(trouves)


def base_de_compilation(projet, kits, defines, sortie):
    """
    @brief Écrit la base de compilation du projet : chaque source, avec les en-têtes de l'ancien kit.
    @param projet Dossier du projet.
    @param kits Dossiers d'en-têtes de l'ancien kit.
    @param defines Macros à définir (NOM ou NOM=VALEUR).
    @param sortie Chemin du compile_commands.json écrit.
    @return Nombre d'unités.
    """
    import json

    inclusions = []
    for dossier, sous, _fichiers in os.walk(projet):
        sous[:] = [s for s in sous if s not in _EXCLUS and not is_private(os.path.join(dossier, s))]
        if os.path.basename(dossier) in ("src", "include"):
            inclusions.append(dossier)
    inclusions = [projet] + inclusions + kits
    entrees = []
    for source in fichiers_du_projet(projet, _SOURCES):
        arguments = ["clang++", "-c", "-std=c++17", "-x", "c++"]
        arguments += ["-I" + d for d in inclusions] + ["-D" + d for d in defines] + [source]
        entrees.append({"directory": projet, "file": source, "arguments": arguments})
    with open(sortie, "w", encoding="utf-8") as f:
        json.dump(entrees, f, indent=1)
    return len(entrees)


def renommages_de_fichiers():
    """
    @brief Les chemins d'inclusion renommés (tables de noms de fichiers de la refonte).
    @return Dictionnaire ancien chemin d'inclusion -> nouveau.
    """
    tables = [os.path.join(_TOOL_DIR, "file_table.tsv")]
    tables += sorted(glob.glob(os.path.join(_TOOL_DIR, "tables", "files_*.tsv")))
    correspondances = {}
    for table in tables:
        if not os.path.isfile(table):
            continue
        with open(table, encoding="utf-8") as f:
            for numero, ligne in enumerate(f):
                champs = ligne.rstrip("\r\n").split("\t")
                if numero == 0 or len(champs) < 3 or not champs[1] or ligne.startswith("#"):
                    continue
                if champs[1].endswith((".h", ".hpp", ".inl")):
                    correspondances[include_path(champs[1])] = include_path(champs[2])
    return correspondances


def migrer_inclusions(projet):
    """
    @brief Remplace dans les `#include` du projet les chemins des en-têtes renommés.
    @param projet Dossier du projet (ou sa copie, en mode essai).
    @return Nombre de lignes changées.
    """
    correspondances = renommages_de_fichiers()
    motif = re.compile(rb'^(\s*#\s*include\s*["<])([^">]+)([">])', re.M)
    total = 0
    for chemin in fichiers_du_projet(projet, _TEXTES):
        with open(chemin, "rb") as f:
            contenu = f.read()

        def remplacer(m):
            nonlocal total
            ancien = m.group(2).decode("utf-8", "replace")
            if ancien in correspondances:
                total += 1
                return m.group(1) + correspondances[ancien].encode("utf-8") + m.group(3)
            return m.group(0)

        neuf = motif.sub(remplacer, contenu)
        if neuf != contenu:
            with open(chemin, "wb") as f:
                f.write(neuf)
    return total


def migrer_sur_place(projet, kits, options, table, temporaire):
    """
    @brief Migre les sources d'un dossier de projet, en écrivant dans ce dossier.
    @param projet Dossier à migrer : le projet lui-même, ou sa copie temporaire en mode essai.
    @param kits Dossiers d'en-têtes de l'ancien kit.
    @param options Options de la ligne de commande (define, jobs, rapport).
    @param table Table de migration réunie.
    @param temporaire Dossier de travail (la base de compilation y est écrite).
    @return Code de sortie : 0 si nk_rename a réussi sur chaque dossier.
    """
    base = os.path.join(temporaire, "compile_commands.json")
    unites = base_de_compilation(projet, kits, options.define, base)
    print(f"{unites} unité(s) de compilation")

    # nk_rename parcourt tout ce qui est sous sa racine : on lui donne chaque dossier du projet SAUF Kits/ (le kit
    # posé dans le projet ne doit jamais être réécrit), Build/ et les autres exclus. Une source posée à la racine même
    # du projet n'est pas traitée : elle est signalée.
    a_la_racine = [f for f in os.listdir(projet) if f.endswith(_TEXTES)]
    if a_la_racine:
        print(f"ATTENTION : sources à la racine du projet, non migrées : {', '.join(a_la_racine)}")
    code = 0
    for sous in sorted(os.listdir(projet)):
        racine = os.path.join(projet, sous)
        if not os.path.isdir(racine) or sous in _EXCLUS:
            continue
        commande = [sys.executable, os.path.join(_TOOL_DIR, "nk_rename.py"), "apply", racine, "--all-modules",
                    "--table", table, "--db", base, "--db-root", racine, "--jobs", str(options.jobs)]
        if options.rapport:
            commande += ["--report", os.path.abspath(options.rapport) + (f".{sous}" if sous != "src" else "")]
        print(f"dossier {sous} :")
        code = subprocess.call(commande) or code
    print(f"inclusions renommées : {migrer_inclusions(projet)}")
    return code


def montrer_differences(projet, copie):
    """
    @brief Affiche, fichier par fichier, ce que la migration de la copie a changé par rapport au projet.
    @param projet Dossier du projet, jamais modifié.
    @param copie Copie migrée du projet.
    @return Nombre de fichiers qui changeraient.
    """
    changes = 0
    for chemin in fichiers_du_projet(copie, _TEXTES):
        relatif = os.path.relpath(chemin, copie)
        with open(os.path.join(projet, relatif), encoding="utf-8", errors="replace", newline="") as f:
            avant = f.read().splitlines(keepends=True)
        with open(chemin, encoding="utf-8", errors="replace", newline="") as f:
            apres = f.read().splitlines(keepends=True)
        if avant == apres:
            continue
        changes += 1
        relatif = relatif.replace(os.sep, "/")
        sys.stdout.writelines(l.rstrip("\r\n") + "\n" for l in difflib.unified_diff(
            avant, apres, fromfile=f"avant/{relatif}", tofile=f"après/{relatif}", n=0))
    return changes


def main():
    analyseur = argparse.ArgumentParser(description="Migre un projet d'un kit 1.x vers les noms de la refonte.")
    analyseur.add_argument("projet", help="dossier du projet de l'utilisateur")
    analyseur.add_argument("--ancien-kit", action="append", required=True,
                           help="dossier du kit 1.x (son include/) ou d'en-têtes aux anciens noms ; répétable")
    analyseur.add_argument("--essai", action="store_true", help="montre sans écrire")
    analyseur.add_argument("--rapport", default=None, help="rapport de nk_rename (tsv)")
    analyseur.add_argument("--define", action="append", default=[], help="macro NOM ou NOM=VALEUR ; répétable")
    analyseur.add_argument("--jobs", type=int, default=4)
    options = analyseur.parse_args()
    # Nos lignes et celles de nk_rename (processus enfant) sortent dans l'ordre où elles sont écrites.
    sys.stdout.reconfigure(line_buffering=True)

    projet = os.path.abspath(options.projet)
    kits = []
    for kit in options.ancien_kit:
        kit = os.path.abspath(kit)
        kits.append(os.path.join(kit, "include") if os.path.isdir(os.path.join(kit, "include")) else kit)

    lignes = lire_lignes(tables_de_la_refonte())
    lignes, reecrits = vers_ancien_vocabulaire(lignes)
    lignes, composees = composer_les_chaines(lignes, identifiants_du_kit(kits))
    if composees:
        print(f"{composees} renommage(s) en deux temps composé(s) jusqu'au nom final")
    temporaire = tempfile.mkdtemp(prefix="nk_migrate_")
    table = os.path.join(temporaire, "table_migration.tsv")
    nombre = table_reunie(lignes, table)
    print(f"table réunie : {nombre} noms ({reecrits} cités dans l'ancien vocabulaire)")

    try:
        if not options.essai:
            code = migrer_sur_place(projet, kits, options, table, temporaire)
            print("projet migré")
            return code

        # Essai : la migration se fait pour de vrai sur une COPIE du projet (sans Kits/, Build/...), puis l'outil
        # montre les différences ligne à ligne. Le projet lui-même n'est jamais ouvert en écriture.
        copie = os.path.join(temporaire, "projet")
        shutil.copytree(projet, copie, ignore=shutil.ignore_patterns(*_EXCLUS))
        code = migrer_sur_place(copie, kits, options, table, temporaire)
        changes = montrer_differences(projet, copie)
        print(f"ESSAI : {changes} fichier(s) changeraient ; rien n'a été écrit dans {projet}")
        return code
    finally:
        shutil.rmtree(temporaire, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
