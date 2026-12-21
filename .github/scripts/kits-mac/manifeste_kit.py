# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# manifeste_kit.py — Le manifeste.json d'une archive de kit macOS, sur le modèle des kits 1.1.0 publiés sur
# Rihen-Universe/Nkentseu-Kits (id, genre, nom, version, date, moteur, modules, fichiers[] ; chaque fichier :
# systeme, architecture, liaison, variante, configurations, nom, taille, sha256, exige). La description et les
# nouveautés de la publication restent celles du manifeste de la version (Windows) : ce fichier-ci donne
# l'entrée `fichiers` à y ajouter, et les modules réellement présents dans l'archive (lus dans lib/).
#
#   python3 manifeste_kit.py <archive.zip> <Kit> <version> <arm64|x86_64> <commit du moteur> <manifeste.json>
# Code 0 : écrit ; 1 : archive sans bibliothèque macOS (rien n'est écrit).
# =============================================================================
import datetime
import hashlib
import json
import os
import re
import sys
import zipfile

EXIGE = {
    "arm64": ("macOS 12 ou plus récent, Mac à puce Apple (M1, M2...)", "macOS 12 or newer, Apple silicon Mac (M1, M2...)"),
    "x86_64": ("macOS 12 ou plus récent, Mac à processeur Intel", "macOS 12 or newer, Intel Mac"),
}
OUTILS = ("; outils en ligne de commande de Xcode (xcode-select --install), Python 3 et Jenga 2.12.1 ou plus ; "
          "essayé sur les machines macOS de GitHub, pas encore sur un vrai Mac",
          "; Xcode command line tools (xcode-select --install), Python 3 and Jenga 2.12.1 or newer; "
          "tested on GitHub's macOS machines, not yet on a real Mac")
VR = (" ; la VR tourne en simulateur, sans casque", "; VR runs in the simulator, without a headset")


def main():
    if len(sys.argv) != 7:
        print("usage : manifeste_kit.py <archive.zip> <Kit> <version> <arm64|x86_64> <commit> <manifeste.json>")
        return 1
    archive, kit, version, arch, moteur, sortie = sys.argv[1:]
    modules, configurations = set(), set()
    motif = re.compile(r"^%s/lib/(Debug|Release)-macOS[^/]*/(?:lib)?([A-Za-z0-9_]+)\.a$" % re.escape(kit))
    with zipfile.ZipFile(archive) as z:
        for nom in z.namelist():
            m = motif.match(nom)
            if m:
                configurations.add(m.group(1).lower())
                modules.add(m.group(2))
    if not modules:
        print("ECHEC : aucune bibliotheque macOS (%s/lib/<config>-macOS*/*.a) dans %s" % (kit, archive))
        return 1
    with open(archive, "rb") as f:
        empreinte = hashlib.sha256(f.read()).hexdigest()
    fr, en = EXIGE[arch]
    fr, en = fr + OUTILS[0], en + OUTILS[1]
    if "NKXR" in modules:
        fr, en = fr + VR[0], en + VR[1]
    manifeste = {
        "id": kit.lower(),
        "genre": "bibliotheque",
        "nom": kit,
        "version": version,
        "date": datetime.datetime.now(datetime.timezone.utc).date().isoformat(),
        "moteur": moteur,
        "modules": sorted(modules),
        "fichiers": [{
            "systeme": "macos",
            "architecture": arch,
            "liaison": "statique",
            "variante": {"id": "appleclang-libcxx", "fr": "Compilateur d'Apple (Xcode, libc++)",
                         "en": "Apple's compiler (Xcode, libc++)"},
            "configurations": sorted(configurations),
            "nom": os.path.basename(archive),
            "taille": os.path.getsize(archive),
            "sha256": empreinte,
            "exige": {"fr": fr, "en": en},
        }],
    }
    with open(sortie, "w", encoding="utf-8", newline="\n") as f:
        json.dump(manifeste, f, ensure_ascii=False, indent=1)
        f.write("\n")
    print("%s : %d modules, %s, %d octets, sha256 %s" % (os.path.basename(archive), len(modules),
                                                         "+".join(sorted(configurations)), os.path.getsize(archive), empreinte))
    return 0


if __name__ == "__main__":
    sys.exit(main())
