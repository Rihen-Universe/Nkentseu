# -*- coding: utf-8 -*-
"""modeles_essai.py : les petits modèles de l'atelier que les bancs des vignettes fabriquent, pour tous nos éditeurs.

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
"""
import json
import struct

FACES = (((1, 0, 0), (0, 1, 0), (0, 0, 1)), ((-1, 0, 0), (0, 0, 1), (0, 1, 0)), ((0, 1, 0), (0, 0, 1), (1, 0, 0)),
         ((0, -1, 0), (1, 0, 0), (0, 0, 1)), ((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (0, 1, 0), (1, 0, 0)))


def box():
    """Les 24 sommets (position, normale, image) et les 36 indices, antihoraires, d'une boîte de 2 x 1 x 1."""
    vertices, indices = [], []
    for n, a, b in FACES:
        first = len(vertices)
        for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            at = [(n[k] + a[k] * u + b[k] * v) / 2 for k in range(3)]
            vertices.append(((at[0] * 2, at[1], at[2]), n, ((u + 1) / 2, (v + 1) / 2)))
        indices += [first, first + 1, first + 2, first, first + 2, first + 3]
    return vertices, indices


def workshop(content, name, with_geometry=True, material="Bleue.nkmat"):
    """Un modèle de l'atelier : un .nkmesh qui décrit, un .nkgeo qui porte les sommets."""
    vec = lambda x, y, z: {"x": x, "y": y, "z": z}
    node = {"nature": 2, "sousType": 0, "nom": name, "parent": -1, "position": vec(4, 2, 0), "rotation": vec(0, 30, 0), "echelle": vec(1, 1, 1),
            "masque": False, "horsRendu": False, "materiau": material, "geometriePropre": True}
    with open(content + name + ".nkmesh", "w", encoding="utf-8") as f:
        json.dump({"application": "atelier", "nature": "model", "format": 2, "nom": name, "noeuds": [node]}, f)
    if with_geometry:
        vertices, indices = box()
        with open(content + name + ".nkgeo", "wb") as f:
            f.write(b"NKGEO1\0\0" + struct.pack("<2I", 2, 1) + struct.pack("<5I", 0, len(vertices), 56, len(indices), 0))
            for at, n, uv in vertices:
                f.write(struct.pack("<13fI", *at, *n, 0, 0, 0, *uv, *uv, 0xFFFFFFFF))
            f.write(struct.pack("<%dI" % len(indices), *indices))
