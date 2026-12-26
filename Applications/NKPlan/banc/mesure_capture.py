# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# mesure_capture.py <capture.bmp> <journal.txt> : deux mesures sur une capture de NKPlan (bibliothèque standard seule).
#   DEBORD n : les pixels dessinés, sur les lignes des boutons du fichier (de « Ouvrir... » à « Enregistrer sous... »),
#              entre la limite du contenu et le bord du panneau Réglages (ligne BOUTONS_FICHIER du journal). Un bouton
#              coupé par le bord y laisse son cadre et ses lettres ; un panneau sain n'y dessine rien : n = 0.
#   ESCALIER_SOUS <nom> n deplacee=d : pour chaque étiquette de pièce (lignes ETIQUETTE), les pixels exactement gris
#              de l'escalier coupé (120, 120, 120 : les marches et le noyau peints en aplat) dans le bloc du texte.
#              Les lettres, lissées, ne tombent presque jamais sur ce gris exact : n vaut 0 ou presque.
# =============================================================================
import struct
import sys


def lire_bmp(chemin):
    d = open(chemin, "rb").read()
    off = struct.unpack_from("<I", d, 10)[0]
    w, h = struct.unpack_from("<ii", d, 18)
    bpp = struct.unpack_from("<H", d, 28)[0] // 8
    haut_en_bas = h < 0
    h = abs(h)
    pas = (w * bpp + 3) & ~3

    def px(x, y):
        if x < 0 or y < 0 or x >= w or y >= h:
            return None
        base = off + (y if haut_en_bas else h - 1 - y) * pas + x * bpp
        return (d[base + 2], d[base + 1], d[base])

    return w, h, px


def main():
    w, h, px = lire_bmp(sys.argv[1])
    lignes = open(sys.argv[2], encoding="utf-8", errors="replace").read().splitlines()
    for l in lignes:
        if l.startswith("BOUTONS_FICHIER "):
            v = dict(c.split("=", 1) for c in l.split()[1:])
            haut, bas = int(float(v["haut"])), int(float(v["bas"]))
            contenu, bord = int(float(v["contenu"])), int(float(v["bord"]))
            fond = px(contenu + 2, haut - 3)
            n = 0
            for y in range(haut, bas + 1):
                for x in range(contenu + 1, bord - 1):
                    if px(x, y) != fond:
                        n += 1
            print("DEBORD %d colonnes=%d-%d lignes=%d-%d" % (n, contenu + 1, bord - 2, haut, bas))
    for l in lignes:
        if l.startswith("ETIQUETTE "):
            t = l.split(" ", 6)
            x0, y0, x1, y1 = (int(float(t[k])) for k in range(1, 5))
            deplacee = t[5].split("=", 1)[1]
            nom = t[6].split("=", 1)[1] if len(t) > 6 else ""
            n = 0
            for y in range(y0, y1 + 1):
                for x in range(x0, x1 + 1):
                    if px(x, y) == (120, 120, 120):
                        n += 1
            print("ESCALIER_SOUS %s %d deplacee=%s" % (nom, n, deplacee))


main()
