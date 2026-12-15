# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""Les planches du banc des textures : chaque vue porte son étiquette, en grandes lettres.

  py -3 planche.py ia <dossier> <jeu> <sortie.png> [numéros...]   demandes d'une IA : AVANT, APRÈS, APRÈS éclairé
  py -3 planche.py modeles <dossier> <sortie.png> clé...          bibliothèque : tuile 3 x 3 et boule éclairée
  py -3 planche.py compare <dossier> <sortie.png> clé=référence.png...   RÉFÉRENCE / APRÈS 3 x 3 / APRÈS éclairé
"""
import glob
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROUGE, VERT, BLEU, GRIS = (190, 40, 40), (25, 130, 60), (30, 80, 180), (70, 70, 74)


def police(t):
    for f in ("C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/arialbd.ttf"):
        if os.path.exists(f):
            return ImageFont.truetype(f, t)
    return ImageFont.load_default()


def vue(chemin, cote, etiquette, couleur):
    im = Image.new("RGB", (cote, cote + 44), couleur)
    ImageDraw.Draw(im).text((12, 5), etiquette, font=police(26), fill="white")
    im.paste(Image.open(chemin).convert("RGB").resize((cote, cote), Image.LANCZOS), (0, 44))
    return im


def grille(lignes, sortie, marge=14):
    """lignes : [(titre, [vues])]"""
    l = max(sum(v.width + marge for v in vs) for _, vs in lignes) + marge
    h = sum(max(v.height for v in vs) + 58 for _, vs in lignes) + marge
    p = Image.new("RGB", (l, h), (238, 238, 236))
    d, y = ImageDraw.Draw(p), marge
    for titre, vs in lignes:
        d.text((marge, y), titre, font=police(28), fill=(25, 25, 28))
        x = marge
        for v in vs:
            p.paste(v, (x, y + 42))
            x += v.width + marge
        y += max(v.height for v in vs) + 58
    p.save(sortie)
    print(sortie, p.size)


def main():
    mode, dossier = sys.argv[1], sys.argv[2]
    if mode == "ia":
        jeu, sortie, quels = sys.argv[3], sys.argv[4], [int(n) for n in sys.argv[5:]]
        lignes = []
        for j in sorted(glob.glob(os.path.join(dossier, jeu + "*_journal.txt"))):
            base = j[: -len("journal.txt")]
            n = int(os.path.basename(base)[len(jeu):].rstrip("_"))
            if quels and n not in quels:
                continue
            t = open(j, encoding="utf-8").read()
            v = t[t.index("── VERDICT") + 11:].split("\n")[0]
            lignes.append((("%d. %s   [%s]" % (n, t.split("\n")[0][10:], v[:7].strip())),
                           [vue(base + "avant.png", 380, "AVANT", ROUGE), vue(base + "apres.png", 380, "APRÈS", VERT),
                            vue(base + "apres_boule.png", 380, "APRÈS, éclairé", VERT)]))
        grille(lignes, sortie)
    elif mode == "modeles":
        grille([(c, [vue(os.path.join(dossier, c + "_3x3.png"), 460, "TUILE 3 x 3", GRIS),
                     vue(os.path.join(dossier, c + "_boule.png"), 460, "ÉCLAIRÉ", GRIS)]) for c in sys.argv[4:]], sys.argv[3])
    else:
        lignes = []
        for a in sys.argv[4:]:
            c, ref = a.split("=", 1)
            lignes.append((c, [vue(ref, 900, "RÉFÉRENCE", BLEU), vue(os.path.join(dossier, c + "_3x3.png"), 900, "APRÈS, tuile 3 x 3", VERT),
                               vue(os.path.join(dossier, c + "_boule.png"), 900, "APRÈS, éclairé", VERT)]))
        grille(lignes, sys.argv[3])


main()
