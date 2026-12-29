#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""Banc de la PROJECTION de NkExplique contre le rendu réel de l'atelier de NKCraft (24/12/2026).

Les étiquettes d'une vidéo explicative sont reliées à un point de la scène 3D : NkExplique projette ce point avec la
caméra qu'il a écrite dans la liste de l'atelier. Si son calcul (focale, angle vertical, proportions de l'image, sens
des axes) diffère de celui du moteur, les traits pointent à côté. Ce banc le mesure SUR LE RENDU :
    une scène centrée (un socle sombre et un petit cube rouge en un point connu), deux formats (540x960 et 960x540),
    deux clés de caméra par format ; l'atelier rend les images ; pour quatre images, le centre des pixels rouges du
    rendu est comparé au pixel que donne `NkExplique --projeter`.
Critère : écart <= 3 px partout. Contre-épreuve dans le même binaire : NK_EXPLIQUE_MUTATION=projection-sans-aspect
(l'image traitée comme carrée) doit faire rougir le critère. Le banc rend 0 si la référence est verte ET la
contre-épreuve rouge.

    py -3.14 -I Tools/NkExplique/tools/banc_projection.py --nkcraft <NKCraft.exe> --explique <NkExplique.exe>
        --travail <dossier>
A lancer depuis la racine de Nkentseu.
"""
import argparse
import os
import subprocess
import sys

sys.path.insert(0, os.path.join(os.getcwd(), "Applications", "NKCraft", "tools"))
from banc_atelier import lire_png  # noqa: E402  (le lecteur de PNG du banc de l'atelier, sans Pillow)

SCENE = """# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# banc de projection : centré, posé au sol ; le cube rouge est en (0,30 ; 0,70 ; -0,20)
scene banc_projection
partie socle forme cube taille 1.00 0.10 1.00 centre 0.00 0.05 0.00 couleur 0.10 0.10 0.11
partie mat forme cube taille 0.04 0.60 0.04 centre 0.30 0.37 -0.20 couleur 0.10 0.10 0.11
partie cible forme cube taille 0.08 0.08 0.08 centre 0.30 0.70 -0.20 couleur 1.00 0.00 0.00
"""
POINT = (0.30, 0.70, -0.20)
GABARIT = """# banc de projection de NkExplique
format vertical 540 960 10
format horizontal 960 540 10
sortie banc_projection.mp4
atelier_fond 0.01 0.01 0.01
atelier_sol aucun
plan un 1 scene scene.nkscene
vertical: camera 0 2.2 1.6 2.6 0 0.5 0 focale 35
vertical: camera 1 -1.8 2.1 2.4 0.1 0.6 0 focale 50
horizontal: camera 0 2.4 1.2 1.9 0 0.5 0 focale 30
horizontal: camera 1 0.6 2.4 2.6 -0.2 0.4 0.1 focale 45
"""
IMAGES = (0, 7)


def centre_rouge(chemin):
    w, h, c, lignes = lire_png(chemin)
    sx = sy = n = 0
    for y in range(h):
        l = lignes[y]
        for x in range(w):
            r, g, b = l[x * c], l[x * c + 1], l[x * c + 2]
            # (24/12) la teinte, pas la clarté : la face du cube à l'ombre (r ~ 60) comptait pour rien avec « r > 90 »
            # et tirait le centre vers les faces éclairées (4,4 px d'écart à l'image 7 du format vertical)
            # if r > 90 and r > g + 50 and r > b + 50:
            if r > 30 and r > g + 25 and r > b + 25:
                sx += x + 0.5
                sy += y + 0.5
                n += 1
    return (sx / n, sy / n, n) if n else None


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--nkcraft", required=True)
    a.add_argument("--explique", required=True)
    a.add_argument("--travail", required=True)
    o = a.parse_args()
    # CreateProcess ne résout pas un chemin relatif à barres obliques : on le rend absolu
    o.nkcraft = os.path.abspath(o.nkcraft)
    o.explique = os.path.abspath(o.explique)
    os.makedirs(o.travail, exist_ok=True)
    with open(os.path.join(o.travail, "scene.nkscene"), "w", encoding="utf-8") as f:
        f.write(SCENE)
    gab = os.path.join(o.travail, "banc.nkexplique")
    with open(gab, "w", encoding="utf-8") as f:
        f.write(GABARIT)
    mesures = []  # (format, image, centre rendu, projection référence, projection mutée)
    for fmt in ("vertical", "horizontal"):
        t = os.path.join(o.travail, fmt)
        subprocess.run([o.explique, "--preparer", gab, t, "--format=" + fmt], check=True, stdout=subprocess.DEVNULL)
        env = dict(os.environ)
        for ligne in open(os.path.join(t, "atelier.env"), encoding="utf-8"):
            if ligne.startswith("export "):
                k, v = ligne[7:].strip().split("=", 1)
                env[k] = v
        env.update({"NK_FENETRE_CACHEE": "1", "NK_SONDE": "1", "NK_SONDE_HORS_ECRAN": "1",
                    "NK_ATELIER": os.path.join(t, "atelier.txt"), "NK_ATELIER_RENDUS": os.path.join(t, "sortie_atelier")})
        env.pop("NK_EXPLIQUE_MUTATION", None)
        with open(os.path.join(t, "journal_atelier.txt"), "w", encoding="utf-8", errors="replace") as out:
            subprocess.run([o.nkcraft], env=env, stdout=out, stderr=subprocess.STDOUT, timeout=600)
        for i in IMAGES:
            png = os.path.join(t, "rendus", "s1_f%05d.png" % i)
            cr = centre_rouge(png) if os.path.isfile(png) else None
            proj = []
            for mut in ("", "projection-sans-aspect"):
                e = dict(os.environ)
                e["NK_EXPLIQUE_MUTATION"] = mut
                if not mut:
                    e.pop("NK_EXPLIQUE_MUTATION")
                r = subprocess.run([o.explique, "--projeter", gab, str(i), *("%g" % v for v in POINT), "--format=" + fmt],
                                   env=e, capture_output=True, text=True)
                xy = None
                for ligne in r.stdout.splitlines():
                    if ligne.startswith("PROJECTION "):
                        xy = tuple(float(v) for v in ligne.split()[1:3])
                proj.append(xy)
            mesures.append((fmt, i, cr, proj[0], proj[1]))

    def ecart(cr, p):
        return 1e9 if cr is None or p is None else ((cr[0] - p[0]) ** 2 + (cr[1] - p[1]) ** 2) ** 0.5

    ref = all(ecart(cr, p) <= 3.0 for _, _, cr, p, _ in mesures)
    mute = all(ecart(cr, q) <= 3.0 for _, _, cr, _, q in mesures)
    for fmt, i, cr, p, q in mesures:
        print("  %s image %d : rendu %s ; projection %s (ecart %.2f px) ; mutee %s (ecart %.2f px)" % (
            fmt, i, "aucun pixel rouge" if cr is None else "(%.1f, %.1f) sur %d px" % cr, p, ecart(cr, p), q, ecart(cr, q)))
    print("%s reference : ecart <= 3 px partout" % ("VERT " if ref else "ROUGE"))
    print("%s contre-epreuve projection-sans-aspect : %s" % ("VERT " if not mute else "ROUGE",
                                                             "elle s'ecarte (attendu)" if not mute else "elle passe : le banc ne prouve rien"))
    bilan = ref and not mute
    print("BILAN : %s" % ("VERT" if bilan else "ROUGE"))
    return 0 if bilan else 1


if __name__ == "__main__":
    sys.exit(main())
