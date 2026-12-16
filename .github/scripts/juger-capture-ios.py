#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""juger-capture-ios.py <image.png> : une capture du simulateur montre-t-elle quelque chose, et sur tout l'écran ?

(16/12/2026, nkora-ios-1) Rien que la bibliothèque standard : la machine de GitHub n'a pas Pillow.
Rend 0 si l'image a au moins 8 teintes ; 1 si elle est unie (un écran noir ne passe pas pour une ouverture), ou si
elle est enfermée entre deux bandes noires de plus de 6 % chacune (l'affichage des vieux téléphones : Info.plist sans
UILaunchScreen). L'image se regarde quand même : ce script écarte le pire, il ne dit pas que c'est beau.
"""
import struct
import sys
import zlib


def lire(chemin):
    """Les lignes d'un PNG (8 ou 16 bits, RVB ou RVBA, non entrelacé) : largeur, hauteur, octets par pixel, lignes."""
    d = open(chemin, "rb").read()
    if d[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("pas un PNG")
    i, idat, entete = 8, [], None
    while i < len(d):
        n, genre = struct.unpack(">I4s", d[i:i + 8])
        corps = d[i + 8:i + 8 + n]
        if genre == b"IHDR":
            entete = struct.unpack(">IIBBBBB", corps)
        elif genre == b"IDAT":
            idat.append(corps)
        i += 12 + n
    l, h, bits, couleur, _, _, entrelace = entete
    if couleur not in (2, 6) or bits not in (8, 16) or entrelace:
        raise ValueError(f"format non lu (couleur {couleur}, {bits} bits)")
    pas = (3 if couleur == 2 else 4) * (bits // 8)
    brut, taille = zlib.decompress(b"".join(idat)), l * pas
    avant, lignes = bytearray(taille), []
    for y in range(h):
        o = y * (taille + 1)
        filtre, ligne = brut[o], bytearray(brut[o + 1:o + 1 + taille])
        if filtre == 1:
            for x in range(pas, taille):
                ligne[x] = (ligne[x] + ligne[x - pas]) & 255
        elif filtre == 2:
            for x in range(taille):
                ligne[x] = (ligne[x] + avant[x]) & 255
        elif filtre == 3:
            for x in range(taille):
                ligne[x] = (ligne[x] + (((ligne[x - pas] if x >= pas else 0) + avant[x]) >> 1)) & 255
        elif filtre == 4:
            for x in range(taille):
                a, b = (ligne[x - pas] if x >= pas else 0), avant[x]
                c = avant[x - pas] if x >= pas else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                ligne[x] = (ligne[x] + (a if pa <= pb and pa <= pc else (b if pb <= pc else c))) & 255
        lignes.append(ligne)
        avant = ligne
    return l, h, pas, bits // 8, lignes


def main():
    try:
        l, h, pas, octets, lignes = lire(sys.argv[1])
    except Exception as e:  # noqa: BLE001 -- une capture absente ou illisible est une capture rouge
        print(f"capture illisible : {e}")
        return 1
    teintes, noires = set(), []
    for ligne in lignes:
        pixels = [(ligne[x], ligne[x + octets], ligne[x + 2 * octets]) for x in range(0, l * pas, pas * 7)]
        noires.append(all(max(p) < 8 for p in pixels))
        teintes.update((r >> 3, v >> 3, b >> 3) for r, v, b in pixels)
    haut = next((y for y in range(h) if not noires[y]), h)
    bas = next((y for y in range(h) if not noires[h - 1 - y]), h)
    texte = f"{l} x {h}, {len(teintes)} teintes, bandes noires {100 * haut // h} % et {100 * bas // h} %"
    if len(teintes) < 8:
        print("IMAGE UNIE : " + texte)
        return 1
    if haut > 0.06 * h and bas > 0.06 * h:
        print("BANDES NOIRES : " + texte)
        return 1
    print(texte)
    return 0


if __name__ == "__main__":
    sys.exit(main())
