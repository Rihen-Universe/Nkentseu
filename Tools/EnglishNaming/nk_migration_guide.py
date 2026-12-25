# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
nk_migration_guide.py : le GUIDE DE MIGRATION des noms (ancien nom -> nouveau nom), en français et en anglais,
tiré des tables de renommage de Tools/EnglishNaming (décision de Rodolf du 25/12/2026, avant la fusion dans main).

Le guide ne s'écrit pas à la main : il se régénère depuis les tables, qui sont la seule source.
- Entrées : `rename_table*.tsv` et `tables/rename_*.tsv` (noms), `file_table.tsv` et `tables/files_*.tsv` (fichiers).
- Sorties : `Docs/site/<fr|en>/nkentseu/guides/migration-noms-anglais.md` (le sommaire) et
  `Docs/site/<fr|en>/nkentseu/guides/migration/<module>.md` (une page par module).

Ce qui entre dans le guide : les noms qu'un projet d'utilisateur peut écrire (types, fonctions, méthodes, champs,
variables, alias, macros, valeurs d'énumération, espaces de noms) et les en-têtes renommés. Ce qui n'y entre pas :
les variables locales, les paramètres, les jetons de banc, les noms d'un espace anonyme ou d'un seul fichier .cpp.

Un nom renommé en plusieurs passes (NK_IVEC2 -> NK_SLBaseType_Ivec_2 -> NK_SLBaseType_Ivec2) n'apparaît qu'une fois,
de son nom d'origine à son nom final ; une valeur d'énumération dont le type a changé de nom est donnée avec l'ancien
type à gauche et le nouveau à droite.

Usage :
    python nk_migration_guide.py [--tables <dossier EnglishNaming>] [--docs <dossier Docs>] [--check]
--check n'écrit rien et rend 1 si une page du guide n'est plus celle que donnent les tables (garde de fusion).
Banc : banc_nk_migration_guide.py (contre-épreuve : une ligne retirée d'une table disparaît du guide).
"""
import argparse
import glob
import os
import re
import sys

ICI = os.path.dirname(os.path.abspath(__file__))

# Genres gardés, dans l'ordre d'affichage, avec leur nom dans chaque langue.
GENRES = {
    "namespace": ("espace de noms", "namespace"),
    "class": ("classe", "class"),
    "struct": ("structure", "struct"),
    "union": ("union", "union"),
    "enum": ("énumération", "enum"),
    "typedef": ("alias de type", "type alias"),
    "enumerator": ("valeur d'énumération", "enum value"),
    "function": ("fonction", "function"),
    "method": ("méthode", "method"),
    "field": ("champ", "field"),
    "variable": ("variable", "variable"),
    "macro": ("macro", "macro"),
}
ORDRE_GENRE = {g: i for i, g in enumerate(GENRES)}
TYPES = ("namespace", "class", "struct", "union", "enum", "typedef")

# Rang d'une table dans les passes d'un module : les noms d'abord, les valeurs d'énumération ensuite.
_PASSES = [("", 0), ("_2", 1), ("_3", 2), ("_nk", 3), ("_enum", 10), ("_enum_2", 11), ("_enum2", 11),
           ("_enum_sigles", 12)]

TEXTES = {
    "fr": {
        "titre": "Passer aux noms anglais : le guide de migration",
        "resume": "Chaque ancien nom de Nkentseu et son nouveau nom, module par module, tirés des tables de renommage.",
        "cles": "migration renommage anciens noms nouveaux noms anglais énumérations en-têtes",
        "intro": [
            "Le code de Nkentseu est passé aux noms anglais : les types et les fonctions gardent le préfixe `Nk`, et "
            "chaque valeur d'énumération s'écrit `NK_<Type>_<Mots>` (par exemple `NkSLStage::NK_SLStage_Vertex`).",
            "Ce guide donne, module par module, chaque ancien nom que ton projet peut écrire et son nouveau nom. Il "
            "est produit par `Tools/EnglishNaming/nk_migration_guide.py` à partir des tables de renommage "
            "(`Tools/EnglishNaming/tables/`) : il ne s'écrit pas à la main, il est donc toujours d'accord avec le code.",
            "Pour migrer ton projet, remplace chaque ancien nom par le nouveau. Cherche une valeur d'énumération avec "
            "son type devant (`NkSLStage::NK_VERTEX`) : le même mot court peut exister dans plusieurs énumérations. "
            "Un en-tête renommé change ta ligne `#include`.",
        ],
        "modules": "Les modules",
        "colonnes_module": "| Module | Noms | En-têtes |",
        "noms": "Les noms",
        "colonnes": "| Ancien nom | Nouveau nom | Genre |",
        "entetes": "Les en-têtes renommés",
        "colonnes_entetes": "| Ancien chemin | Nouveau chemin |",
        "titre_module": "Migration de {m} : anciens et nouveaux noms",
        "resume_module": "Les anciens noms de {m} et leurs noms anglais, tirés des tables de renommage.",
        "retour": "Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).",
        "rien": "Aucun nom de ce module ne change.",
    },
    "en": {
        "titre": "Moving to the English names: the migration guide",
        "resume": "Every former Nkentseu name and its new name, module by module, taken from the renaming tables.",
        "cles": "migration renaming former names new names english enumerations headers",
        "intro": [
            "Nkentseu's code now uses English names: types and functions keep the `Nk` prefix, and every enum value "
            "is written `NK_<Type>_<Words>` (for example `NkSLStage::NK_SLStage_Vertex`).",
            "This guide lists, module by module, every former name your project may use and its new name. It is "
            "generated by `Tools/EnglishNaming/nk_migration_guide.py` from the renaming tables "
            "(`Tools/EnglishNaming/tables/`): it is never written by hand, so it always agrees with the code.",
            "To migrate your project, replace each former name with the new one. Look up an enum value with its type "
            "in front (`NkSLStage::NK_VERTEX`): the same short word can exist in several enumerations. A renamed "
            "header changes your `#include` line.",
        ],
        "modules": "The modules",
        "colonnes_module": "| Module | Names | Headers |",
        "noms": "The names",
        "colonnes": "| Former name | New name | Kind |",
        "entetes": "The renamed headers",
        "colonnes_entetes": "| Former path | New path |",
        "titre_module": "Migrating {m}: former and new names",
        "resume_module": "The former names of {m} and their English names, taken from the renaming tables.",
        "retour": "The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).",
        "rien": "No name of this module changes.",
    },
}


def rang_table(chemin):
    """
    @brief Rang d'une table de noms : la table commune d'abord, puis par module dans l'ordre des passes.
    @param chemin Chemin de la table.
    @return Tuple de tri (groupe, module, passe, nom).
    """
    nom = os.path.splitext(os.path.basename(chemin))[0]
    if nom.startswith("rename_table"):
        return (0, "", 0, nom)
    m = re.match(r"rename_(NK[A-Za-z0-9]+?)((?:_[A-Za-z0-9]+)*)$", nom)
    if not m:
        return (2, nom, 0, nom)
    passe = dict(_PASSES).get(m.group(2), 5)
    return (1, m.group(1), passe, nom)


def lire_tsv(chemin):
    """
    @brief Lit une table TSV (en-tête, lignes « # » de commentaire sautées).
    @param chemin Chemin de la table.
    @return Liste de listes de colonnes.
    """
    lignes = []
    with open(chemin, encoding="utf-8") as f:
        for i, brut in enumerate(f):
            brut = brut.rstrip("\r\n")
            if i == 0 or not brut or brut.startswith("#"):
                continue
            lignes.append(brut.split("\t"))
    return lignes


def interne(genre, ancien, portee):
    """
    @brief Dit si une ligne est interne au code (invisible d'un projet d'utilisateur).
    @param genre  Genre de la ligne.
    @param ancien Ancien nom qualifié.
    @param portee Colonne portée (vide, ou le fichier qui limite le renommage).
    @return true si la ligne ne va pas dans le guide.
    """
    if genre not in GENRES:
        return True
    if "(anonymous" in ancien or "()::" in ancien or "(unnamed" in ancien:
        return True
    return portee.lower().endswith((".cpp", ".cc", ".cxx", ".c", ".mm"))


def court(q):
    """
    @brief Nom affiché : le nom qualifié sans l'espace `nkentseu::` de tête.
    @param q Nom qualifié.
    @return Nom affiché.
    """
    return q[len("nkentseu::"):] if q.startswith("nkentseu::") else q


def calculer(dossier):
    """
    @brief Lit toutes les tables et calcule, par module, les noms (origine -> final) et les en-têtes renommés.
    @param dossier Dossier Tools/EnglishNaming.
    @return Tuple (noms, fichiers) : noms[module] = liste de (genre, ancien, nouveau) ; fichiers[module] = liste de
            (ancien chemin, nouveau chemin).
    """
    tables = glob.glob(os.path.join(dossier, "rename_table*.tsv")) + \
        glob.glob(os.path.join(dossier, "tables", "rename_*.tsv"))
    lignes = []
    for chemin in sorted(tables, key=rang_table):
        for c in lire_tsv(chemin):
            if len(c) < 4 or not c[2] or not c[3]:
                continue
            lignes.append((c[0], c[1], c[2], c[3], c[4] if len(c) > 4 else ""))

    # Les types renommés : leur ancien nom qualifié -> nouveau nom court, et l'inverse en noms qualifiés.
    type_court = {}
    for module, genre, ancien, nouveau, portee in lignes:
        if genre in TYPES:
            type_court[ancien] = nouveau

    def qualifier(q):
        # Chaque préfixe renommé prend son nouveau nom (NkFooFr::Lire -> NkFoo::Lire).
        parts = q.split("::")
        sortie = []
        for i in range(len(parts)):
            prefixe = "::".join(parts[:i + 1])
            sortie.append(type_court.get(prefixe, parts[i]))
        return "::".join(sortie)

    type_origine = {}
    for ancien in type_court:
        type_origine[qualifier(ancien)] = ancien

    def origine(q):
        # Le nom qu'avait vraiment le symbole : un type déjà renommé par une passe d'avant reprend son ancien nom.
        parts = q.split("::")
        for i in range(len(parts) - 1, 0, -1):
            prefixe = "::".join(parts[:i])
            if prefixe in type_origine:
                return type_origine[prefixe] + "::" + "::".join(parts[i:])
        return q

    # Une ligne par ancien nom ; la passe suivante d'un même symbole se suit par son nom produit.
    suite = {}
    for idx, (module, genre, ancien, nouveau, portee) in enumerate(lignes):
        suite.setdefault((genre, ancien), idx)
    produits = set()
    for module, genre, ancien, nouveau, portee in lignes:
        parent = ancien.rsplit("::", 1)[0] if "::" in ancien else ""
        produit = (parent + "::" if parent else "") + nouveau
        produits.add((genre, produit))
        produits.add((genre, qualifier(produit)))

    noms = {}
    for module, genre, ancien, nouveau, portee in lignes:
        if interne(genre, ancien, portee):
            continue
        if (genre, ancien) in produits:
            continue  # étape intermédiaire d'un renommage en plusieurs passes : suivie depuis son origine
        parent = ancien.rsplit("::", 1)[0] if "::" in ancien else ""
        final = (parent + "::" if parent else "") + nouveau
        vus = {final}
        while (genre, final) in suite or (genre, qualifier(final)) in suite:
            # Une passe suivante écrit le symbole avec l'ancien ou le nouveau nom de son type.
            s = lignes[suite[(genre, final)] if (genre, final) in suite else suite[(genre, qualifier(final))]]
            p = s[2].rsplit("::", 1)[0] if "::" in s[2] else ""
            final = (p + "::" if p else "") + s[3]
            if final in vus:
                break
            vus.add(final)
        avant = court(origine(ancien))
        apres = court(qualifier(final))
        if avant != apres:
            noms.setdefault(module, set()).add((genre, avant, apres))

    fichiers = {}
    tables_f = [os.path.join(dossier, "file_table.tsv")] + sorted(glob.glob(os.path.join(dossier, "tables", "files_*.tsv")))
    for chemin in tables_f:
        if not os.path.isfile(chemin):
            continue
        for c in lire_tsv(chemin):
            if len(c) < 3 or not c[1] or not c[2]:
                continue
            if c[1].lower().endswith((".h", ".hpp", ".inl")) and "/tests/" not in c[1]:
                fichiers.setdefault(c[0], set()).add((c[1], c[2]))

    noms = {m: sorted(v, key=lambda e: (ORDRE_GENRE[e[0]], e[1].lower(), e[1], e[2])) for m, v in noms.items()}
    fichiers = {m: sorted(v) for m, v in fichiers.items()}
    return noms, fichiers


def cellule(texte):
    """
    @brief Un nom dans une cellule de tableau Markdown (la barre `|` d'un opérateur est protégée).
    @param texte Nom.
    @return Texte de la cellule.
    """
    return "`" + texte.replace("|", "\\|") + "`"


def page_module(langue, module, noms, fichiers):
    """
    @brief La page d'un module dans une langue.
    @param langue   « fr » ou « en ».
    @param module   Nom du module.
    @param noms     Liste de (genre, ancien, nouveau).
    @param fichiers Liste de (ancien chemin, nouveau chemin).
    @return Texte Markdown.
    """
    t = TEXTES[langue]
    l = ["---", "titre: " + t["titre_module"].format(m=module), "resume: " + t["resume_module"].format(m=module),
         "ordre: 91", "versions: dev", "cles: " + t["cles"] + " " + module.lower(), "---",
         "<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->",
         "<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->", "",
         t["retour"], ""]
    if noms:
        l += ["## " + t["noms"], "", t["colonnes"], "|---|---|---|"]
        i = 0 if langue == "fr" else 1
        l += [f"| {cellule(a)} | {cellule(n)} | {GENRES[g][i]} |" for g, a, n in noms]
        l.append("")
    if fichiers:
        l += ["## " + t["entetes"], "", t["colonnes_entetes"], "|---|---|"]
        l += [f"| {cellule(a)} | {cellule(n)} |" for a, n in fichiers]
        l.append("")
    if not noms and not fichiers:
        l += [t["rien"], ""]
    return "\n".join(l)


def page_sommaire(langue, noms, fichiers):
    """
    @brief Le sommaire du guide dans une langue.
    @param langue   « fr » ou « en ».
    @param noms     Noms par module.
    @param fichiers En-têtes par module.
    @return Texte Markdown.
    """
    t = TEXTES[langue]
    l = ["---", "titre: " + t["titre"], "resume: " + t["resume"], "ordre: 90", "versions: dev", "cles: " + t["cles"],
         "---", "<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->",
         "<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->", ""]
    for paragraphe in t["intro"]:
        l += [paragraphe, ""]
    l += ["## " + t["modules"], "", t["colonnes_module"], "|---|---|---|"]
    for module in sorted(set(noms) | set(fichiers), key=str.lower):
        l.append(f"| [{module}](@/guides/migration/{module.lower()}) | {len(noms.get(module, []))} | "
                 f"{len(fichiers.get(module, []))} |")
    l.append("")
    return "\n".join(l)


def pages(dossier):
    """
    @brief Toutes les pages du guide.
    @param dossier Dossier Tools/EnglishNaming.
    @return Dictionnaire chemin relatif à Docs -> texte.
    """
    noms, fichiers = calculer(dossier)
    sortie = {}
    for langue in ("fr", "en"):
        base = f"site/{langue}/nkentseu/guides"
        sortie[f"{base}/migration-noms-anglais.md"] = page_sommaire(langue, noms, fichiers)
        for module in set(noms) | set(fichiers):
            sortie[f"{base}/migration/{module.lower()}.md"] = page_module(
                langue, module, noms.get(module, []), fichiers.get(module, []))
    return sortie


def principal():
    """
    @brief Écrit le guide, ou le contrôle avec --check.
    @return Code de sortie : 0, ou 1 si --check trouve une page périmée.
    """
    parser = argparse.ArgumentParser(description="Guide de migration des noms, tiré des tables.")
    parser.add_argument("--tables", default=ICI, help="dossier Tools/EnglishNaming")
    parser.add_argument("--docs", default=os.path.join(ICI, "..", "..", "Docs"), help="dossier Docs")
    parser.add_argument("--check", action="store_true", help="n'écrit rien ; rend 1 si une page est périmée")
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    attendues = pages(options.tables)
    perimees = []
    for rel, texte in sorted(attendues.items()):
        chemin = os.path.join(options.docs, rel)
        actuel = None
        if os.path.isfile(chemin):
            with open(chemin, encoding="utf-8", newline="") as f:
                actuel = f.read()
        # (25/12/2026) Une copie extraite sous Windows peut avoir des fins de ligne CRLF (git, core.autocrlf) : la
        # comparer telle quelle (ancien test : « if actuel == texte: ») déclarait périmées toutes les pages d'un arbre
        # sain. Seul le texte compte.
        if actuel is not None and actuel.replace("\r\n", "\n") == texte:
            continue
        perimees.append(rel)
        if not options.check:
            os.makedirs(os.path.dirname(chemin), exist_ok=True)
            with open(chemin, "w", encoding="utf-8", newline="\n") as f:
                f.write(texte)
    # Une page de module dont le module n'a plus aucun nom dans les tables est signalée (jamais effacée).
    for langue in ("fr", "en"):
        for chemin in glob.glob(os.path.join(options.docs, "site", langue, "nkentseu", "guides", "migration", "*.md")):
            rel = os.path.relpath(chemin, options.docs).replace("\\", "/")
            if rel not in attendues:
                print("page sans table (à retirer à la main) : " + rel)
                perimees.append(rel)
    total = sum(1 for rel in attendues if "/migration/" in rel) // 2
    if options.check:
        print(f"guide de migration : {len(attendues)} pages attendues ({total} modules), {len(perimees)} périmée(s)")
        return 1 if perimees else 0
    print(f"guide de migration : {len(attendues)} pages ({total} modules), {len(perimees)} écrite(s)")
    return 0


if __name__ == "__main__":
    sys.exit(principal())
