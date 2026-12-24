# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_author.py : un module factice, chaque cas avec son contenu attendu.

Les cas : les variantes du nom (Rihen seul, « Rodolf / Rihen », Sederis sans accent, Équipe
NkEntseu, nkentseu), la suite de ligne gardée (licence), le fichier sans auteur (fins de ligne
CRLF, BOM, `#!` et encodage en Python), le code tiers (par son dossier, par sa licence, par
son auteur), le fichier en latin-1 (refusé, rend 1), et le mot « Hauteur » qui n'est pas une
étiquette. (24/12) Le bloc @file reçoit @author (/**, ///, /** @file sur la ligne ouvrante, CRLF), un
@author déjà là est corrigé sans doublon, et un @author dans un bloc n'évite plus la ligne // AUTEUR. Puis un second passage qui ne doit rien changer.

Usage : banc_nk_author.py [--tool chemin/nk_author.py]   (rend 0 si tout passe)
Contre-épreuve : une copie mutée de l'outil, passée par --tool, doit faire échouer le banc.
"""

import argparse
import os
import subprocess
import sys
import tempfile

FULL = "TEUGUIA TADJUIDJE Rodolf Séderis — Rihen"
OWN = "TEUGUIA TADJUIDJE Rodolf Séderis"

# chemin relatif -> (contenu de départ en octets, contenu attendu en octets)
CASES = {
    "mod/external/lib.h": (b"// Auteur : Rihen\nint e;\n", b"// Auteur : Rihen\nint e;\n"),
    "mod/stb_like.h": (b"/* stb_like - public domain\n   This is free and unencumbered software */\nint s;\n",
                       b"/* stb_like - public domain\n   This is free and unencumbered software */\nint s;\n"),
    "mod/foreign.h": (b"// Author: Jane Doe\nint b;\n", b"// Author: Jane Doe\nint b;\n"),
    "mod/latin1.cpp": (b"// Auteur : Rihen, \xe9t\xe9\nint l;\n", b"// Auteur : Rihen, \xe9t\xe9\nint l;\n"),
    "mod/rihen.h": (b"// Auteur : Rihen\n#pragma once\n", f"// Auteur : {FULL}\n#pragma once\n".encode()),
    "mod/slash.cpp": (b"// AUTEUR: TEUGUIA TADJUIDJE Rodolf / Rihen\r\nint a;\r\n",
                      f"// AUTEUR: {FULL}\r\nint a;\r\n".encode()),
    "mod/sederis.h": (b"/**\n * @Author  TEUGUIA TADJUIDJE Rodolf Sederis\n */\nint c;\n",
                      f"// AUTEUR : {FULL}\n/**\n * @Author  TEUGUIA TADJUIDJE Rodolf Séderis\n */\nint c;\n".encode()),
    "mod/sans_sederis.h": (b"// Auteur : TEUGUIA TADJUIDJE Rodolf\nint d;\n",
                           "// Auteur : TEUGUIA TADJUIDJE Rodolf Séderis\nint d;\n".encode()),
    "mod/licence.h": ("// AUTEUR : Rihen — LICENCE : usage régi par le fichier LICENSE\nint f;\n".encode(),
                      f"// AUTEUR : {FULL} — LICENCE : usage régi par le fichier LICENSE\nint f;\n".encode()),
    "mod/equipe.cpp": ("// Auteur : Équipe NkEntseu\nint g;\n".encode(), f"// Auteur : {FULL}\nint g;\n".encode()),
    "mod/nkentseu.h": (b"/**\n * @author nkentseu\n */\nint h;\n",
                       f"// AUTEUR : {FULL}\n/**\n * @author {FULL}\n */\nint h;\n".encode()),
    # (24/12, « oui » de Rodolf) Le bloc @file porte @author, juste après @file, aligné, une seule fois.
    "mod/fichier.h": (b"/**\n * @file    fichier.h\n * @brief   Un fichier.\n */\n#pragma once\n",
                      f"// AUTEUR : {FULL}\n/**\n * @file    fichier.h\n * @author  {OWN}\n * @brief   Un fichier.\n"
                      f" */\n#pragma once\n".encode()),
    "mod/fichier_rihen.h": (f"// AUTEUR : {FULL}\n/**\n * @file r.h\n * @brief X.\n * @author Rihen\n */\n".encode(),
                            f"// AUTEUR : {FULL}\n/**\n * @file r.h\n * @brief X.\n * @author {FULL}\n */\n".encode()),
    "mod/triple.h": (b"/// @file triple.h\n/// @brief Y.\nint t;\n",
                     f"// AUTEUR : {FULL}\n/// @file triple.h\n/// @author {OWN}\n/// @brief Y.\nint t;\n".encode()),
    "mod/ouvrant.h": (b"/** @file ouvrant.h\n * @brief Z.\n */\n",
                      f"// AUTEUR : {FULL}\n/** @file ouvrant.h\n * @author {OWN}\n * @brief Z.\n */\n".encode()),
    "mod/fichier_crlf.cpp": (b"/**\r\n * @File x.cpp\r\n */\r\nint q;\r\n",
                             f"// AUTEUR : {FULL}\r\n/**\r\n * @File x.cpp\r\n * @author {OWN}\r\n */\r\nint q;\r\n".encode()),
    "mod/tiers_fichier.h": (b"/**\n * @file tiers.h\n * Copyright (c) 2020 Someone. All rights reserved.\n */\nint z;\n",
                            b"/**\n * @file tiers.h\n * Copyright (c) 2020 Someone. All rights reserved.\n */\nint z;\n"),
    "mod/bon.h": (f"// AUTEUR : {FULL}\nint i;\n".encode(), f"// AUTEUR : {FULL}\nint i;\n".encode()),
    "mod/sans.cpp": (b"#include <x>\r\nint j;\r\n", f"// AUTEUR : {FULL}\r\n#include <x>\r\nint j;\r\n".encode()),
    "mod/bom.h": ("﻿#pragma once\n".encode(), f"﻿// AUTEUR : {FULL}\n#pragma once\n".encode()),
    "mod/script.py": (b"#!/usr/bin/env python\n# -*- coding: utf-8 -*-\nprint(1)\n",
                      f"#!/usr/bin/env python\n# -*- coding: utf-8 -*-\n# AUTEUR : {FULL}\nprint(1)\n".encode()),
    "mod/mod.jenga": (b"import Jenga\n", f"# AUTEUR : {FULL}\nimport Jenga\n".encode()),
    "mod/hauteur.cpp": (b"// Hauteur de ligne\nint Auteur = 0;\n",
                        f"// AUTEUR : {FULL}\n// Hauteur de ligne\nint Auteur = 0;\n".encode()),
    "mod/donnees.json": (b"{\"Auteur\": \"Rihen\"}\n", b"{\"Auteur\": \"Rihen\"}\n"),
}


def run(tool, root, check):
    """
    @brief Lance l'outil sur le module factice.
    @param tool  Chemin de nk_author.py.
    @param root  Racine du module factice.
    @param check true pour le mode --check.
    @return Tuple (code de sortie, sortie).
    """
    command = [sys.executable, tool, root, "--path", "mod"] + (["--check"] if check else [])
    # (24/12) La sortie de l'outil est lue en UTF-8 : il doit l'écrire ainsi, quelle que soit la console.
    done = subprocess.run(command, capture_output=True, env=dict(os.environ, PYTHONIOENCODING="utf-8"))
    return done.returncode, done.stdout.decode("utf-8", "replace")


def main():
    parser = argparse.ArgumentParser(description="Banc de nk_author.py")
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_author.py"))
    options = parser.parse_args()

    faults = []
    with tempfile.TemporaryDirectory() as root:
        for relative, (start, _expected) in CASES.items():
            path = os.path.join(root, relative)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as handle:
                handle.write(start)

        def contents():
            result = {}
            for relative in CASES:
                with open(os.path.join(root, relative), "rb") as handle:
                    result[relative] = handle.read()
            return result

        code, output = run(options.tool, root, check=True)
        if code != 1:
            faults.append(f"--check : code {code}, attendu 1")
        if contents() != {relative: start for relative, (start, _e) in CASES.items()}:
            faults.append("--check a écrit")

        code, output = run(options.tool, root, check=False)
        if code != 1:
            faults.append(f"passage : code {code}, attendu 1 (le fichier en latin-1 est refusé)")
        if "refusé (pas en UTF-8 valide) : mod/latin1.cpp" not in output:
            faults.append("le refus du fichier en latin-1 n'est pas annoncé")
        after = contents()
        for relative, (_start, expected) in CASES.items():
            if after[relative] != expected:
                faults.append(f"{relative} : {after[relative]!r} au lieu de {expected!r}")

        code, output = run(options.tool, root, check=False)
        if contents() != after:
            faults.append("le second passage a changé des fichiers")

    for fault in faults:
        print("ÉCHEC", fault)
    print(f"banc nk_author : {len(CASES)} cas, {len(faults)} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
