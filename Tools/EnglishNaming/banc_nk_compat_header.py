# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_compat_header.py et de l'en-tête qu'il écrit (Kernel/Foundation/NKCore/src/NKCore/NkLegacyNames.h).

Contrôles, sans compilateur :
  1. l'en-tête suivi est celui que l'outil produit aujourd'hui (pas de modification à la main, tables à jour) ;
  2. les anciens noms des exemples des kits 1.x y sont, vers le bon nouveau nom ;
  3. chaque nom couvert est préfixé (Nk, NK_, NKENTSEU_, nk), et chaque ligne #define a sa ligne « deprecated » ;
  4. aucun nom couvert n'est encore un mot du code de l'arbre (hors commentaires et chaînes) ;
  5. aucune source suivie n'inclut l'en-tête : il est réservé aux projets d'utilisateurs ;
  6. l'en-tête du noyau ne reprend aucun nom propre aux tables d'un module à part (Noge, Unkeny) ;
  7. chaque morceau de LegacyNames/ est inclus par l'en-tête et tient en 1 500 lignes ;
  8. (30/12/2026) chaque fichier produit commence par le bloc Doxygen (@file, @author, @copyright), sans « // AUTEUR » ;
  9. (30/12/2026) une chaîne de renommages (A -> B d'un lot, B -> C d'un autre) donne A -> C, message compris, A reste
     dans le morceau de son module, et une boucle entre deux tables ne fait pas tourner l'outil sans fin (tables
     factices, écrites par le banc) ; une chaîne qui finit sur un nom ambigu écarte l'ancien nom.
La preuve par le compilateur (un projet aux anciens noms compile avec l'en-tête seul, et échoue sans lui) se fait à
part, avec la base de compilation : voir le message du commit qui ajoute l'outil.

Usage : banc_nk_compat_header.py [--tool chemin/nk_compat_header.py] [--root .]   (rend 0 si tout passe)
Contre-épreuve : une copie mutée de l'outil, passée par --tool, doit faire échouer le banc.
"""

import argparse
import glob
import importlib.util
import os
import re
import subprocess
import sys
import tempfile

ATTENDUS = {
    "NK_SS_RENDER2D": "NK_SubsystemFlags_Render_2D",
    "NK_SS_TEXT": "NK_SubsystemFlags_Text",
    "NK_SS_OVERLAY": "NK_SubsystemFlags_Overlay",
    "NK_SS_OFFSCREEN": "NK_SubsystemFlags_Offscreen",
    "NK_DIRECTIONAL": "NK_LightType_Directional",
    "NK_XR_SPACE_STAGE": "NK_XrSpaceType_Stage",
    "NK_XR_STATE_READY": "NK_XrSessionState_Ready",
    "NK_XR_EVENT_STATE_CHANGED": "NK_XrEventType_State_Changed",
    # (30/12/2026) Une chaîne réelle : NK_AR_GRAY8 -> NK_ArImageFormat_Gray_8 (lot des valeurs) -> NK_ArImageFormat_Gray8.
    "NK_AR_GRAY8": "NK_ArImageFormat_Gray8",
    "NK_ArImageFormat_Gray_8": "NK_ArImageFormat_Gray8",
}
AUTEUR_ATTENDU = "TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech"

# (30/12/2026) Tables factices du contrôle 9 : une chaîne sur deux modules, et une boucle entre deux tables.
# (30/12/2026) Et une chaîne qui finit sur un nom ambigu (NK_CORDE -> NK_ROPE -> deux noms, dans NKPhysics) : l'ancien
# nom n'a pas de dernier nom, il est écarté comme ambigu.
TABLE_A = ("BancA\tenum_value\tbanc::E::NK_BANC_CHAINE_ANCIEN\tNK_BancChaine_Milieu_8\t\t\n"
           "BancA\tenum_value\tbanc::E::NK_BANC_BOUCLE_DEUX\tNK_BANC_BOUCLE_UN\t\t\n"
           "BancA\tenum_value\tbanc::E::NK_BANC_FIN_ANCIEN\tNK_BANC_FIN_MILIEU\t\t\n")
TABLE_B = ("BancB\tenum_value\tbanc::E::NK_BancChaine_Milieu_8\tNK_BancChaine_Milieu8\t\t\n"
           "BancB\tenum_value\tbanc::E::NK_BANC_BOUCLE_UN\tNK_BANC_BOUCLE_DEUX\t\t\n"
           "BancB\tenum_value\tbanc::E::NK_BANC_FIN_MILIEU\tNK_BancFin_Un\t\t\n"
           "BancB\tenum_value\tbanc::F::NK_BANC_FIN_MILIEU\tNK_BancFin_Deux\t\t\n")


def charger(chemin):
    spec = importlib.util.spec_from_file_location("nk_compat_header", chemin)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def lire_ensemble(chemin, dossier):
    """Rend (l'en-tête d'ensemble, {nom: texte} de ses morceaux)."""
    lire = lambda c: open(c, encoding="utf-8").read() if os.path.isfile(c) else ""
    parent = os.path.join(os.path.dirname(chemin), dossier)
    noms = sorted(os.listdir(parent)) if os.path.isdir(parent) else []
    return lire(chemin), {n: lire(os.path.join(parent, n)) for n in noms}


def main():
    ici = os.path.dirname(os.path.abspath(__file__))
    p = argparse.ArgumentParser()
    p.add_argument("--tool", default=os.path.join(ici, "nk_compat_header.py"))
    p.add_argument("--root", default=os.path.abspath(os.path.join(ici, "..", "..")))
    a = p.parse_args()
    outil = charger(a.tool)
    racine = os.path.abspath(a.root)
    fautes = []
    controles = 0

    with tempfile.TemporaryDirectory() as tmp:
        sortie = os.path.join(tmp, "NkLegacyNames.h")
        r = subprocess.run([sys.executable, a.tool, "--root", racine, "--out", sortie], capture_output=True)
        produit, morceaux = lire_ensemble(sortie, outil.DOSSIER_MORCEAUX)
    suivi_chemin = os.path.join(racine, outil.SORTIE)
    suivi, morceaux_suivis = lire_ensemble(suivi_chemin, outil.DOSSIER_MORCEAUX)

    controles += 1
    if r.returncode != 0 or not produit or produit != suivi or morceaux != morceaux_suivis:
        fautes.append("1. l'en-tête suivi n'est pas celui que l'outil produit")

    reunion = "\n".join(morceaux[n] for n in sorted(morceaux))
    # Les gardes (#define sans valeur) ne sont pas des noms couverts : le motif demande une valeur sur la ligne.
    defines = dict(re.findall(r"^#define (\S+) (\S+)$", reunion, re.M))
    deprecies = set(re.findall(r"^#pragma clang deprecated\((\S+), ", reunion, re.M))
    for nom, texte in morceaux.items():
        controles += 1
        if f'#include "{outil.DOSSIER_MORCEAUX}/{nom}"' not in produit:
            fautes.append(f"7. morceau non inclus : {nom}")
        elif len(texte.splitlines()) > outil.LIGNES_MAXIMALES:
            fautes.append(f"7. morceau de plus de {outil.LIGNES_MAXIMALES} lignes : {nom}")
    for ancien, nouveau in ATTENDUS.items():
        controles += 1
        if defines.get(ancien) != nouveau:
            fautes.append(f"2. {ancien} -> {defines.get(ancien)} (attendu {nouveau})")

    for nom, texte in [("NkLegacyNames.h", produit)] + sorted(morceaux.items()):
        controles += 1
        tete = texte.split("*/", 1)[0]
        if not texte.startswith("/**\n") or "// AUTEUR" in texte or f" * @file {nom}\n" not in tete \
                or f" * @author {AUTEUR_ATTENDU}\n" not in tete or " * @copyright (c) " not in tete:
            fautes.append(f"8. en-tête qui n'est pas le bloc Doxygen : {nom}")

    with tempfile.TemporaryDirectory() as tmp:
        tables_factices = []
        for nom, contenu in (("rename_BancA.tsv", TABLE_A), ("rename_BancB.tsv", TABLE_B)):
            tables_factices.append(os.path.join(tmp, nom))
            with open(tables_factices[-1], "w", encoding="utf-8", newline="\n") as f:
                f.write(contenu)
        textes, retenus, ambigus_9 = outil.construire(racine, tables_factices)
        textes_module, _, _ = outil.construire(racine, tables_factices, "BancA", "")
    morceau_a = textes.get(f"{outil.DOSSIER_MORCEAUX}/NkLegacyNamesBancA.h", "")
    attendus_9 = [
        (retenus.get("NK_BANC_CHAINE_ANCIEN") == "NK_BancChaine_Milieu8", "A -> C au bout de la chaîne"),
        (retenus.get("NK_BancChaine_Milieu_8") == "NK_BancChaine_Milieu8", "B -> C garde son nom"),
        ('deprecated(NK_BANC_CHAINE_ANCIEN, "ancien nom, remplacé par NK_BancChaine_Milieu8")' in morceau_a,
         "le message de A nomme C, dans le morceau du module de A"),
        (retenus.get("NK_BANC_BOUCLE_UN") == "NK_BANC_BOUCLE_DEUX", "une boucle rend le nom direct"),
        ("NK_BANC_FIN_ANCIEN" not in retenus and "NK_BANC_FIN_ANCIEN" in ambigus_9,
         "une chaîne qui finit sur un nom ambigu écarte l'ancien nom (ambigu)"),
        (next(iter(textes_module.values()), "").startswith("/**\n"), "l'en-tête d'un module à part est le bloc Doxygen"),
    ]
    for juste, quoi in attendus_9:
        controles += 1
        if not juste:
            fautes.append(f"9. {quoi}")

    for ancien in defines:
        controles += 1
        if not ancien.startswith(outil.PREFIXES):
            fautes.append(f"3. nom sans préfixe : {ancien}")
        elif ancien not in deprecies:
            fautes.append(f"3. {ancien} n'est pas marqué obsolète")

    controles += 1
    employes = outil.noms_employes(racine, set(defines))
    if employes:
        fautes.append(f"4. {len(employes)} noms couverts encore employés, ex. {sorted(employes)[:3]}")

    controles += 1
    inclus = subprocess.run(["git", "-C", racine, "grep", "-l", "NkLegacyNames.h", "--", "*.h", "*.hpp", "*.cpp",
                             "*.inl", "*.mm"], capture_output=True).stdout.decode("utf-8", "replace").split()
    inclus = [f for f in inclus if not f.endswith("NkLegacyNames.h") and f"/{outil.DOSSIER_MORCEAUX}/" not in f]
    if inclus:
        fautes.append(f"5. sources qui l'incluent : {inclus[:3]}")

    controles += 1
    tables = glob.glob(os.path.join(racine, "Tools", "EnglishNaming", "tables", "rename_*.tsv"))
    tables += glob.glob(os.path.join(racine, "Tools", "EnglishNaming", "rename_table*.tsv"))
    a_part = [f for f in tables if re.match(r"rename_(Noge|Unkeny)[._]", os.path.basename(f))]
    propres = set(outil.lire_tables(a_part)) - set(outil.lire_tables([f for f in tables if f not in a_part]))
    repris = sorted(propres & set(defines))
    if repris:
        fautes.append(f"6. {len(repris)} noms de modules à part dans l'en-tête du noyau, ex. {repris[:3]}")

    for f in fautes:
        print("FAUTE", f)
    print(f"banc nk_compat_header : {controles} contrôles, {len(fautes)} faute(s) ({len(defines)} noms couverts)")
    return 1 if fautes else 0


if __name__ == "__main__":
    sys.exit(main())
