# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_compat_header.py et de l'en-tête qu'il écrit (Kernel/Foundation/NKCore/src/NKCore/NkLegacyNames.h).

Contrôles, sans compilateur :
  1. l'en-tête suivi est celui que l'outil produit aujourd'hui (pas de modification à la main, tables à jour) ;
  2. les anciens noms des exemples des kits 1.x y sont, vers le bon nouveau nom ;
  3. chaque nom couvert est préfixé (Nk, NK_, NKENTSEU_, nk), et chaque ligne #define a sa ligne « deprecated » ;
  4. aucun nom couvert n'est encore un mot du code de l'arbre (hors commentaires et chaînes) ;
  5. aucune source suivie n'inclut l'en-tête : il est réservé aux projets d'utilisateurs ;
  6. l'en-tête du noyau ne reprend aucun nom propre aux tables d'un module à part (Noge, Unkeny).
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
}


def charger(chemin):
    spec = importlib.util.spec_from_file_location("nk_compat_header", chemin)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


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
        produit = open(sortie, encoding="utf-8").read() if os.path.isfile(sortie) else ""
    suivi_chemin = os.path.join(racine, outil.SORTIE)
    suivi = open(suivi_chemin, encoding="utf-8").read() if os.path.isfile(suivi_chemin) else ""

    controles += 1
    if r.returncode != 0 or not produit or produit != suivi:
        fautes.append("1. l'en-tête suivi n'est pas celui que l'outil produit")

    defines = dict(re.findall(r"^#define (\S+) (\S+)$", produit, re.M))
    deprecies = set(re.findall(r"^#pragma clang deprecated\((\S+), ", produit, re.M))
    for ancien, nouveau in ATTENDUS.items():
        controles += 1
        if defines.get(ancien) != nouveau:
            fautes.append(f"2. {ancien} -> {defines.get(ancien)} (attendu {nouveau})")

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
    inclus = [f for f in inclus if not f.endswith("NkLegacyNames.h")]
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
