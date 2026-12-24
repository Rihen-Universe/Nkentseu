# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# critere_image.py — Le jugement d'une capture des essais du workflow build-kits-mac. Python seul (aucun
# module à installer) : lit le BMP (24 ou 32 bits) et le PNG (8 bits, RVB ou RVBA, non entrelacé) ; tout autre
# format est REFUSÉ en le disant (jamais un vert par défaut).
#
#   python3 critere_image.py rouge   <image> <nom>   le cube rouge du projet 3D depuis zéro : au moins 1 % de
#                                                    pixels rouges (r >= 90, r >= 1,8 g, r >= 1,8 b), au moins
#                                                    8 couleurs, et moins de 60 % de rouge (pas une image pleine) ;
#   python3 critere_image.py rouge-plat <image> <nom> le même cube peint par le rendu logiciel (faces unies) :
#                                                    voir RougePlat ; un aplat rouge uni le manque ;
#   python3 critere_image.py stereo  <image> <nom>   le projet VR depuis zéro (deux yeux côte à côte) : le cube
#                                                    orange dans CHAQUE moitié (>= 40 pixels), et l'œil gauche le
#                                                    voit plus à DROITE que l'œil droit d'au moins 1 pixel (l'écart
#                                                    entre les yeux) ; NK_XR_SIM_IPD=0 doit faire échouer ce critère ;
#   python3 critere_image.py magenta <image> <nom>   le projet Canvas depuis zéro : au moins 5 % de pixels à moins
#                                                    de 40 (somme des écarts) du magenta (230, 40, 200) ;
#   python3 critere_image.py scene   <image> <nom>   l'exemple MonProjetR3D : au moins 5 % de pixels différents
#                                                    du coin haut gauche et au moins 8 couleurs.
# Code 0 : critère tenu ; 1 : critère manqué ; 2 : image illisible.
# =============================================================================
import struct
import sys
import zlib


def LireBmp(d):
    debut = struct.unpack_from("<I", d, 10)[0]
    largeur, hauteur = struct.unpack_from("<ii", d, 18)
    bits = struct.unpack_from("<H", d, 28)[0]
    compression = struct.unpack_from("<I", d, 30)[0]
    if bits not in (24, 32) or compression not in (0, 3):
        raise ValueError("BMP %d bits, compression %d : non lu" % (bits, compression))
    n = bits // 8
    pas = (largeur * n + 3) & ~3
    bas_en_haut = hauteur > 0
    hauteur = abs(hauteur)
    lignes = []
    for y in range(hauteur):
        ligne_fichier = (hauteur - 1 - y) if bas_en_haut else y
        b = debut + ligne_fichier * pas
        lignes.append([(d[b + x * n + 2], d[b + x * n + 1], d[b + x * n]) for x in range(largeur)])
    return largeur, hauteur, lignes


def Paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def LirePng(d):
    pos, idat, entete = 8, b"", None
    while pos < len(d):
        longueur = struct.unpack_from(">I", d, pos)[0]
        genre = d[pos + 4:pos + 8]
        donnees = d[pos + 8:pos + 8 + longueur]
        if genre == b"IHDR":
            entete = struct.unpack(">IIBBBBB", donnees)
        elif genre == b"IDAT":
            idat += donnees
        pos += 12 + longueur
    if entete is None:
        raise ValueError("PNG sans IHDR")
    largeur, hauteur, profondeur, type_couleur, _, _, entrelace = entete
    if profondeur != 8 or type_couleur not in (2, 6) or entrelace != 0:
        raise ValueError("PNG profondeur %d, type %d, entrelacement %d : non lu" % (profondeur, type_couleur, entrelace))
    n = 3 if type_couleur == 2 else 4
    brut = zlib.decompress(idat)
    pas = largeur * n
    precedente = bytearray(pas)
    lignes, i = [], 0
    for _ in range(hauteur):
        filtre = brut[i]
        ligne = bytearray(brut[i + 1:i + 1 + pas])
        i += 1 + pas
        for x in range(pas):
            gauche = ligne[x - n] if x >= n else 0
            haut = precedente[x]
            haut_gauche = precedente[x - n] if x >= n else 0
            if filtre == 1:
                ligne[x] = (ligne[x] + gauche) & 0xFF
            elif filtre == 2:
                ligne[x] = (ligne[x] + haut) & 0xFF
            elif filtre == 3:
                ligne[x] = (ligne[x] + ((gauche + haut) >> 1)) & 0xFF
            elif filtre == 4:
                ligne[x] = (ligne[x] + Paeth(gauche, haut, haut_gauche)) & 0xFF
            elif filtre != 0:
                raise ValueError("PNG : filtre %d inconnu" % filtre)
        lignes.append([(ligne[x * n], ligne[x * n + 1], ligne[x * n + 2]) for x in range(largeur)])
        precedente = ligne
    return largeur, hauteur, lignes


def Lire(chemin):
    with open(chemin, "rb") as f:
        d = f.read()
    if d[:2] == b"BM":
        return LireBmp(d)
    if d[:8] == b"\x89PNG\r\n\x1a\n":
        return LirePng(d)
    raise ValueError("ni BMP ni PNG")


def Couleurs(lignes):
    vues = set()
    for y, ligne in enumerate(lignes):
        for x, p in enumerate(ligne):
            if (x + y) % 7 == 0:
                vues.add(p)
    return len(vues)


def Rouge(l, h, lignes, nom):
    rouges = sum(1 for ligne in lignes for (r, g, b) in ligne if r >= 90 and r >= 1.8 * g and r >= 1.8 * b)
    pc, nc = 100.0 * rouges / (l * h), Couleurs(lignes)
    print("%s : image %dx%d, %.2f %% de pixels rouges, %d couleurs" % (nom, l, h, pc, nc))
    return 1.0 <= pc < 60.0 and nc >= 8


# Le rendu logiciel de NKRHI (NK_GFX_BACKEND=software) peint des faces UNIES, sans lissage des bords ni ombres :
# le cube rouge y fait 2 ou 3 couleurs, l'image entière 7 (run 51668091451, Ubuntu 22.04 et 24.04 au pixel près),
# et le seuil de 8 couleurs du critère rouge, fait pour le rendu lissé, ne se tient pas. Ce critère juge le cube
# autrement : des pixels rougeâtres (r >= 120, r - max(g, b) >= 60) entre 1 % et 60 % de l'image, en au moins DEUX
# teintes qui couvrent chacune 0,5 % de l'image (deux faces éclairées différemment : le cube a du relief, ce n'est
# pas un aplat), et au moins 4 couleurs (le cube, le sol, le fond). Un rectangle rouge uni le manque.
def RougePlat(l, h, lignes, nom):
    teintes = {}
    for ligne in lignes:
        for p in ligne:
            r, g, b = p
            if r >= 120 and r - max(g, b) >= 60:
                teintes[p] = teintes.get(p, 0) + 1
    n = sum(teintes.values())
    faces = sum(1 for k in teintes.values() if 100.0 * k / (l * h) >= 0.5)
    pc, nc = 100.0 * n / (l * h), Couleurs(lignes)
    print("%s : image %dx%d, %.2f %% de pixels rougeatres en %d teintes dont %d de 0,5 %% au moins, %d couleurs"
          % (nom, l, h, pc, len(teintes), faces, nc))
    return 1.0 <= pc < 60.0 and faces >= 2 and nc >= 4


def EstOrange(p):
    r, g, b = p
    return abs(r - 242) + abs(g - 153) + abs(b - 51) <= 30


def Stereo(l, h, lignes, nom):
    moitie = l // 2
    centres = []
    for oeil in (0, 1):
        n, somme = 0, 0
        for ligne in lignes:
            for x in range(oeil * moitie, (oeil + 1) * moitie):
                if EstOrange(ligne[x]):
                    n += 1
                    somme += x - oeil * moitie
        centres.append((n, (somme / n) if n else -1.0))
    (ng, cg), (nd, cd) = centres
    ecart = cg - cd
    print("%s : image %dx%d ; cube orange : oeil gauche %d pixels (centre x %.2f), oeil droit %d pixels (centre x %.2f) ;"
          " ecart %.2f pixels (attendu >= 1, oeil gauche plus a droite)" % (nom, l, h, ng, cg, nd, cd, ecart))
    return ng >= 40 and nd >= 40 and ecart >= 1.0


def Magenta(l, h, lignes, nom):
    n = sum(1 for ligne in lignes for (r, g, b) in ligne if abs(r - 230) + abs(g - 40) + abs(b - 200) <= 40)
    pc, nc = 100.0 * n / (l * h), Couleurs(lignes)
    print("%s : image %dx%d, %.2f %% de pixels magenta, %d couleurs" % (nom, l, h, pc, nc))
    return pc >= 5.0


def Scene(l, h, lignes, nom):
    fond = lignes[0][0]
    diff = sum(1 for ligne in lignes for p in ligne if p != fond)
    pc, nc = 100.0 * diff / (l * h), Couleurs(lignes)
    print("%s : image %dx%d, %.1f %% de pixels differents du coin, %d couleurs" % (nom, l, h, pc, nc))
    return pc >= 5.0 and nc >= 8


CRITERES = {"rouge": Rouge, "rouge-plat": RougePlat, "stereo": Stereo, "magenta": Magenta, "scene": Scene}


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in CRITERES:
        print("usage : critere_image.py {%s} <image> <nom>" % "|".join(sorted(CRITERES)))
        return 2
    try:
        l, h, lignes = Lire(sys.argv[2])
    except (OSError, ValueError, struct.error, zlib.error) as e:
        print("%s : image illisible (%s) : %s" % (sys.argv[3], sys.argv[2], e))
        return 2
    if l == 0 or h == 0:
        print("%s : image vide" % sys.argv[3])
        return 2
    tenu = CRITERES[sys.argv[1]](l, h, lignes, sys.argv[3])
    print("%s : critere %s %s" % (sys.argv[3], sys.argv[1], "TENU" if tenu else "MANQUE"))
    return 0 if tenu else 1


if __name__ == "__main__":
    sys.exit(main())
