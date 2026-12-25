# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# manifeste_kit.py : Le manifeste.json d'une archive de kit Linux x86_64, sur le modèle des kits 1.1.0 publiés sur
# Rihen-Universe/Nkentseu-Kits et des kits macOS 1.2.0 (.github/scripts/kits-mac/manifeste_kit.py) : id, genre, nom,
# version, date, moteur, modules, fichiers[] ; chaque fichier : systeme, architecture, liaison, variante,
# configurations, nom, taille, sha256, exige. Les modules sont ceux réellement présents dans l'archive (lus dans
# lib/<config>-Linux*/), jamais ceux qu'on a demandés.
#
#   python3 manifeste_kit.py <archive.zip> <Kit> <version> <variante> <commit du moteur> <glibc> <manifeste.json>
#     variante : clang<N>-libstdcxx-statique (le compilateur qui a construit les archives, la bibliothèque C++)
#     glibc    : la version de la glibc de la machine de fabrication (le minimum exigé chez l'apprenant)
# Code 0 : écrit ; 1 : archive sans bibliothèque Linux, ou variante illisible (rien n'est écrit).
# =============================================================================
import datetime
import hashlib
import json
import os
import re
import sys
import zipfile

OUTILS = ("; clang (ou gcc), Python 3, Jenga 2.12.1 ou plus, et les paquets de développement X11, OpenGL et ALSA "
          "(la ligne « sudo apt install » du LISEZMOI) ; essayé sur les machines Ubuntu 22.04 et 24.04 de GitHub",
          "; clang (or gcc), Python 3, Jenga 2.12.1 or newer, and the X11, OpenGL and ALSA development packages "
          "(the « sudo apt install » line of the LISEZMOI); tested on GitHub's Ubuntu 22.04 and 24.04 machines")
VR = (" ; la VR tourne en simulateur, sans casque", "; VR runs in the simulator, without a headset")


def main():
    if len(sys.argv) != 8:
        print("usage : manifeste_kit.py <archive.zip> <Kit> <version> <variante> <commit> <glibc> <manifeste.json>")
        return 1
    archive, kit, version, variante, moteur, glibc, sortie = sys.argv[1:]
    m = re.match(r"^clang(\d+)-libstdcxx-statique$", variante)
    if not m:
        print("ECHEC : variante illisible « %s » (attendu : clang<N>-libstdcxx-statique)" % variante)
        return 1
    modules, configurations = set(), set()
    motif = re.compile(r"^%s/lib/(Debug|Release)-Linux[^/]*/(?:lib)?([A-Za-z0-9_]+)\.a$" % re.escape(kit))
    with zipfile.ZipFile(archive) as z:
        for nom in z.namelist():
            t = motif.match(nom)
            if t:
                configurations.add(t.group(1).lower())
                modules.add(t.group(2))
    if not modules:
        print("ECHEC : aucune bibliotheque Linux (%s/lib/<config>-Linux*/*.a) dans %s" % (kit, archive))
        return 1
    with open(archive, "rb") as f:
        empreinte = hashlib.sha256(f.read()).hexdigest()
    fr = "Linux x86_64 (64 bits), glibc %s ou plus récente (Ubuntu 22.04, Debian 12 ou plus récents)" % glibc
    en = "Linux x86_64 (64-bit), glibc %s or newer (Ubuntu 22.04, Debian 12 or newer)" % glibc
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
            "systeme": "linux",
            "architecture": "x86_64",
            "liaison": "statique",
            "variante": {"id": variante.replace("-statique", ""),
                         "fr": "clang %s, libstdc++ (la bibliothèque C++ du système)" % m.group(1),
                         "en": "clang %s, libstdc++ (the system C++ library)" % m.group(1)},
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
