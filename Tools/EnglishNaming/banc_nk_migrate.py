# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
@file banc_nk_migrate.py
@brief Banc de nk_migrate.py : un projet écrit pour un kit 1.x (anciens noms) compile après migration, pas avant.
@author TEUGUIA TADJUIDJE Rodolf Séderis

Un petit projet est écrit dans un dossier temporaire, avec deux jeux d'en-têtes : « ancien » (les noms du kit 1.x,
posé dans le projet sous Kits/, comme le livre le kit) et « nouveau » (les noms de la refonte). Les noms viennent des
vraies tables de la refonte : NkLightType::NK_DIRECTIONAL, NK_SS_TEXT (NKRenderer), NkRythmeEpauleClavicule et
l'en-tête renommé NKAnima/Rig/NkRythmeEpaule.h (NKAnima), et un renommage en deux temps (NkPresetP2D::NK_EAU ->
NK_WATER -> NK_PresetP2D_Water, NKPhysics, 26/12/2026). Le source du projet a des fins de ligne CRLF et un
homonyme à lui (mon::NK_DIRECTIONAL). Sont attendus :
- --essai : code 0, les différences affichées, AUCUN octet du projet changé ;
- contre-épreuve : le projet NON migré ne compile pas contre les en-têtes nouveaux ;
- migration : les noms et l'inclusion renommés, l'homonyme du projet intact, les CRLF gardés, Kits/ intact, et le
  projet compile (clang++ -fsyntax-only) contre les en-têtes nouveaux.

Usage : python banc_nk_migrate.py [--tool chemin/nk_migrate.py] [--clang clang++]
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

ANCIEN = {
    "NKRenderer/NkLight.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    namespace renderer {\n"
        "        enum class NkLightType { NK_DIRECTIONAL };\n"
        "        enum NkSubsystemFlags : unsigned { NK_SS_TEXT = 1u };\n"
        "    }\n"
        "}\n"
    ),
    "NKAnima/Rig/NkRythmeEpaule.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    namespace anim {\n"
        "        inline float NkRythmeEpauleClavicule(float eRepos, float eVise) { return eRepos + eVise; }\n"
        "    }\n"
        "}\n"
    ),
    # (26/12/2026) Un renommage en DEUX TEMPS : NK_EAU -> NK_WATER (rename_NKPhysics.tsv) -> NK_PresetP2D_Water
    # (rename_NKPhysics_enum.tsv) ; le nom intermédiaire n'existe dans aucun kit.
    "NKPhysics/NkParticules2DFabrique.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    namespace physics {\n"
        "        enum class NkPresetP2D : unsigned char { NK_EAU };\n"
        "    }\n"
        "}\n"
    ),
}

NOUVEAU = {
    "NKRenderer/NkLight.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    namespace renderer {\n"
        "        enum class NkLightType { NK_LightType_Directional };\n"
        "        enum NkSubsystemFlags : unsigned { NK_SubsystemFlags_Text = 1u };\n"
        "    }\n"
        "}\n"
    ),
    "NKAnima/Rig/NkShoulderRhythm.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    namespace anim {\n"
        "        inline float NkShoulderClavicleRhythm(float elevationRest, float elevationTarget) {\n"
        "            return elevationRest + elevationTarget;\n"
        "        }\n"
        "    }\n"
        "}\n"
    ),
    "NKPhysics/NkParticles2DFactory.h": (
        "#pragma once\n"
        "namespace nkentseu {\n"
        "    namespace physics {\n"
        "        enum class NkPresetP2D : unsigned char { NK_PresetP2D_Water };\n"
        "    }\n"
        "}\n"
    ),
}

MAIN = (
    "#include \"NKRenderer/NkLight.h\"\n"
    "#include \"NKAnima/Rig/NkRythmeEpaule.h\"\n"
    "#include \"NKPhysics/NkParticules2DFabrique.h\"\n"
    "\n"
    "namespace mon {\n"
    "    enum Etat { NK_DIRECTIONAL = 7 };\n"
    "}\n"
    "\n"
    "int main() {\n"
    "    nkentseu::renderer::NkLightType type = nkentseu::renderer::NkLightType::NK_DIRECTIONAL;\n"
    "    unsigned drapeaux = nkentseu::renderer::NK_SS_TEXT;\n"
    "    float rythme = nkentseu::anim::NkRythmeEpauleClavicule(1.0f, 2.0f);\n"
    "    int etat = mon::NK_DIRECTIONAL;\n"
    "    int eau = static_cast<int>(nkentseu::physics::NkPresetP2D::NK_EAU);\n"
    "    return static_cast<int>(type) + static_cast<int>(drapeaux) + static_cast<int>(rythme) + etat + eau;\n"
    "}\n"
).replace("\n", "\r\n")


def ecrire(racine, fichiers):
    """
    @brief Écrit un jeu de fichiers sous une racine.
    @param racine Dossier de destination.
    @param fichiers Dictionnaire chemin relatif -> contenu.
    """
    for relatif, contenu in fichiers.items():
        chemin = os.path.join(racine, relatif)
        os.makedirs(os.path.dirname(chemin), exist_ok=True)
        with open(chemin, "w", encoding="utf-8", newline="") as f:
            f.write(contenu)


def instantane(racine):
    """
    @brief Les octets de chaque fichier d'un dossier.
    @param racine Dossier lu.
    @return Dictionnaire chemin relatif -> octets.
    """
    vu = {}
    for dossier, _, fichiers in os.walk(racine):
        for nom in fichiers:
            chemin = os.path.join(dossier, nom)
            with open(chemin, "rb") as f:
                vu[os.path.relpath(chemin, racine)] = f.read()
    return vu


def compile_contre(clang, source, en_tetes):
    """
    @brief Analyse complète d'une source contre un dossier d'en-têtes.
    @param clang Compilateur.
    @param source Fichier à analyser.
    @param en_tetes Dossier d'en-têtes.
    @return Code de sortie du compilateur (0 = la source compile).
    """
    return subprocess.call([clang, "-fsyntax-only", "-std=c++17", "-x", "c++", "-I", en_tetes, source],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def fautes_des_chaines(outil):
    """
    @brief (26/12/2026) La garde des renommages en deux temps, sur des lignes écrites ici.

    Composée : A -> B puis B -> C, B absent de la portée dans l'ancien kit : A doit aller jusqu'à C.
    Gardée : X -> Y puis Y -> Z, mais Y existe DÉJÀ dans la portée (un autre nom, renommé à son tour) : X reste Y.
    @param outil Chemin de nk_migrate.py.
    @return Liste des fautes.
    """
    import importlib.util
    spec = importlib.util.spec_from_file_location("nk_migrate_sous_banc", outil)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    if not hasattr(module, "composer_les_chaines"):
        return ["chaînes : nk_migrate.py ne compose pas les renommages en deux temps"]
    lignes = [("enumerator", "n::E::NK_A", "NK_B", "t1"), ("enumerator", "n::E::NK_B", "NK_C", "t2"),
              ("method", "n::F::Ajouter", "Add", "t1"), ("method", "n::F::Add", "Append", "t2")]
    resultat, _ = module.composer_les_chaines(lignes, {"E": {"E", "NK_A"}, "F": {"F", "Ajouter", "Add"}})
    finaux = {(g, a): n for g, a, n, _t in resultat}
    fautes = []
    if finaux.get(("enumerator", "n::E::NK_A")) != "NK_C":
        fautes.append(f"chaînes : NK_A devrait aller jusqu'à NK_C, pas {finaux.get(('enumerator', 'n::E::NK_A'))}")
    if finaux.get(("method", "n::F::Ajouter")) != "Add":
        fautes.append(f"chaînes : Ajouter devrait rester Add (Add existait), pas {finaux.get(('method', 'n::F::Ajouter'))}")
    return fautes


def main():
    analyseur = argparse.ArgumentParser(description="Banc de nk_migrate.py")
    analyseur.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                          "nk_migrate.py"))
    analyseur.add_argument("--clang", default="clang++")
    options = analyseur.parse_args()

    fautes = []
    temporaire = tempfile.mkdtemp(prefix="banc_nk_migrate_")
    try:
        projet = os.path.join(temporaire, "MonProjet")
        kit = os.path.join(projet, "Kits", "R3D")
        nouveau = os.path.join(temporaire, "nouveau")
        ecrire(os.path.join(kit, "include"), ANCIEN)
        ecrire(nouveau, NOUVEAU)
        ecrire(projet, {"src/main.cpp": MAIN})
        source = os.path.join(projet, "src", "main.cpp")
        commande = [sys.executable, options.tool, projet, "--ancien-kit", kit, "--jobs", "1"]

        # Le projet est bien écrit pour l'ancien kit : il compile contre lui.
        if compile_contre(options.clang, source, os.path.join(kit, "include")) != 0:
            fautes.append("le projet de départ ne compile pas contre l'ancien kit (banc mal posé)")

        # 1. Essai : rien d'écrit, les différences affichées.
        avant = instantane(projet)
        essai = subprocess.run(commande + ["--essai"], capture_output=True, text=True, encoding="utf-8",
                               errors="replace")
        if essai.returncode != 0:
            fautes.append(f"--essai : code {essai.returncode}")
        if instantane(projet) != avant:
            fautes.append("--essai a écrit dans le projet")
        for attendu in ("+    unsigned drapeaux = nkentseu::renderer::NK_SubsystemFlags_Text;",
                        "+#include \"NKAnima/Rig/NkShoulderRhythm.h\""):
            if attendu not in essai.stdout:
                fautes.append(f"--essai n'affiche pas : {attendu}")

        # 2. Contre-épreuve : sans migration, le projet ne compile pas contre les noms de la refonte.
        if compile_contre(options.clang, source, nouveau) == 0:
            fautes.append("contre-épreuve : le projet NON migré compile contre les en-têtes nouveaux")

        # 3. Migration.
        kit_avant = instantane(kit)
        reel =subprocess.run(commande, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if reel.returncode != 0:
            fautes.append(f"migration : code {reel.returncode}")
        with open(source, "rb") as f:
            migre = f.read().decode("utf-8")
        for attendu in ("NkLightType::NK_LightType_Directional;", "nkentseu::renderer::NK_SubsystemFlags_Text;",
                        "nkentseu::anim::NkShoulderClavicleRhythm(1.0f", "#include \"NKAnima/Rig/NkShoulderRhythm.h\"",
                        "int etat = mon::NK_DIRECTIONAL;", "enum Etat { NK_DIRECTIONAL = 7 };"):
            if attendu not in migre:
                fautes.append(f"migration : absent du projet migré : {attendu}")
        if migre.count("\r\n") != MAIN.count("\r\n") or "\n" in migre.replace("\r\n", ""):
            fautes.append("migration : fins de ligne CRLF non gardées")
        if instantane(kit) != kit_avant:
            fautes.append("migration : Kits/ a été réécrit")
        if compile_contre(options.clang, source, nouveau) != 0:
            fautes.append("migration : le projet migré ne compile pas contre les en-têtes nouveaux")
    finally:
        shutil.rmtree(temporaire, ignore_errors=True)
    fautes += fautes_des_chaines(options.tool)

    for faute in fautes:
        print("FAUTE :", faute)
    print(f"banc nk_migrate : {'conforme' if not fautes else str(len(fautes)) + ' faute(s)'}")
    return 1 if fautes else 0


if __name__ == "__main__":
    sys.exit(main())
