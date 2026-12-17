#!/usr/bin/env python3
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# choisir-iphone.py : LE PLUS PETIT ET LE PLUS GRAND iPhone que cette machine sait simuler (16/12/2026, nkora-ios-2).
#
#   xcrun simctl list -j | python3 choisir-iphone.py <petit|grand>
#   python3 choisir-iphone.py <petit|grand> liste.json
#   python3 choisir-iphone.py --essai
#
# Une ligne par candidat, du préféré au dernier recours : type, système, « LARGEURxHAUTEUR@ÉCHELLE » (tabulations).
# Code 1 et une phrase sur la sortie d'erreur quand il n'y en a aucun.
#
# POURQUOI : le premier essai demandait une liste FIXE de téléphones, dans le DERNIER système de la liste. Sur la machine
# « xcode-27 », ce dernier système était « iOS-27-2-iPhone19-4 » : fait pour UN SEUL modèle, il refusait tous les autres
# (« aucun type »), alors que l'iPhone SE et les Pro Max étaient bien là, avec l'autre iOS 27.2.
# Ici : le système le plus récent qui connaît AU MOINS DEUX TAILLES d'écran, puis les téléphones que CE système accepte,
# rangés par leur vraie taille en pixels (profile.plist du type). À taille égale : le modèle le plus récent.
# =============================================================================
import json
import os
import plistlib
import sys


def version(texte):
    return [int(n) if n.isdigit() else 0 for n in str(texte or "0").split(".")]


def modele(texte):
    """« iPhone14,6 » -> (14, 6) ; (0, 0) si le type ne le dit pas."""
    chiffres = str(texte or "").replace("iPhone", "").split(",")
    return tuple(int(c) if c.isdigit() else 0 for c in (chiffres + ["0", "0"])[:2])


def ecran(type_):
    """(largeur, hauteur, échelle) en pixels, lus dans le profil du type ; None s'il n'est pas lisible."""
    chemin = os.path.join(type_.get("bundlePath", ""), "Contents", "Resources", "profile.plist")
    try:
        with open(chemin, "rb") as f:
            p = plistlib.load(f)
        l, h = int(p["mainScreenWidth"]), int(p["mainScreenHeight"])
        return (l, h, float(p.get("mainScreenScale", 0))) if l > 0 and h > 0 else None
    except (OSError, KeyError, ValueError, TypeError, plistlib.InvalidFileException):
        return None


def ecran_estime(type_):
    """(17/12/2026, nkora-ios-3) REPLI quand le profil du type n'est pas lisible : une taille déduite du NOM du modèle.
    Le poste « xcode-27 » du 16/12 listait bien ses systèmes iOS 27 (simctl list runtimes) et pourtant l'essai disait
    « aucun iPhone simulable » : seule la lecture du profil pouvait tout écarter. Mieux vaut un téléphone de taille
    estimée (le bilan des textes lit la VRAIE taille dans le journal de l'application) qu'aucun téléphone."""
    nom = type_.get("identifier", "").split(".")[-1].lower()
    if "ipad" in nom or "iphone" not in nom:
        return None
    if "-se" in nom or "mini" in nom or "iphone-8" in nom or "iphone-7" in nom:
        return (750, 1334, 2.0)
    if "max" in nom or "plus" in nom:
        return (1320, 2868, 3.0)
    return (1179, 2556, 3.0)


def iphones(systeme, types):
    """Les iPhone que ce système accepte, avec leur écran. Sans la liste du système : par versions minimale et maximale."""
    permis = systeme.get("supportedDeviceTypes")
    if permis is None:
        v = version(systeme.get("version"))
        permis = [t for t in types.values()
                  if version(t.get("minRuntimeVersionString")) <= v
                  and (not t.get("maxRuntimeVersionString") or v <= version(t.get("maxRuntimeVersionString")))]
    rendu = []
    for t in permis:
        t = {**types.get(t.get("identifier", ""), {}), **t}
        if t.get("productFamily", "") == "iPhone" or ".iPhone-" in t.get("identifier", ""):
            taille = ecran(t) or ecran_estime(t)
            if taille:
                rendu.append((taille, modele(t.get("modelIdentifier")), t["identifier"]))
    return rendu


def choisir(liste, sens):
    types = {t.get("identifier", ""): t for t in liste.get("devicetypes", [])}
    systemes = []
    for s in liste.get("runtimes", []):
        if s.get("isAvailable") and s.get("identifier", "").split(".")[-1].startswith("iOS-"):
            i = iphones(s, types)
            if i:
                systemes.append((len({t[0] for t in i}) >= 2, version(s.get("version")), len(i), s["identifier"], i))
    if not systemes:
        return []
    systemes.sort(key=lambda s: s[:3])
    _, _, _, nom, i = systemes[-1]
    signe = 1 if sens == "petit" else -1
    # À taille égale, le plus récent : le modèle se range toujours du plus neuf au plus vieux.
    i.sort(key=lambda t: (signe * t[0][0] * t[0][1], tuple(-n for n in t[1]), t[2]))
    return [(t[2], nom, "%dx%d@%g" % t[0]) for t in i]


def essai():
    """Le banc : la liste de la machine « xcode-27 » du 16/12/2026, refaite ici avec ses pièges."""
    import tempfile
    rouge = 0
    with tempfile.TemporaryDirectory() as d:
        def type_(nom, mod, l, h, e):
            b = os.path.join(d, nom + ".simdevicetype")
            os.makedirs(os.path.join(b, "Contents", "Resources"))
            with open(os.path.join(b, "Contents", "Resources", "profile.plist"), "wb") as f:
                plistlib.dump({"mainScreenWidth": l, "mainScreenHeight": h, "mainScreenScale": e}, f)
            return {"identifier": "com.apple.CoreSimulator.SimDeviceType." + nom, "bundlePath": b,
                    "productFamily": "iPad" if "iPad" in nom else "iPhone", "modelIdentifier": mod}
        se1 = type_("iPhone-SE", "iPhone8,4", 640, 1136, 2)
        se2 = type_("iPhone-SE--2nd-generation-", "iPhone12,8", 750, 1334, 2)
        se3 = type_("iPhone-SE-3rd-generation", "iPhone14,6", 750, 1334, 2)
        max_ = type_("iPhone-17-Pro-Max", "iPhone18,2", 1320, 2868, 3)
        neuf = type_("iPhone-Neuf", "iPhone19,4", 1400, 2000, 3)
        ipad = type_("iPad-Pro", "iPad16,6", 2064, 2752, 2)
        sans = {"identifier": "com.apple.CoreSimulator.SimDeviceType.iPhone-Sans-Profil", "bundlePath": d + "/rien"}
        types = [se1, se2, se3, max_, neuf, ipad, sans]

        def systeme(nom, v, permis, la=True):
            return {"identifier": "com.apple.CoreSimulator.SimRuntime." + nom, "version": v, "isAvailable": la,
                    "supportedDeviceTypes": [{k: t[k] for k in ("identifier", "bundlePath")} for t in permis]}
        courant = [se2, se3, max_, ipad, sans]
        machine27 = {"devicetypes": types, "runtimes": [
            systeme("iOS-27-0", "27.0", courant), systeme("iOS-27-2", "27.2", courant),
            systeme("iOS-27-2-iPhone19-4", "27.2", [neuf]), systeme("tvOS-27-2", "27.2", [ipad])]}

        def juger(quoi, vu, attendu):
            nonlocal rouge
            rouge += vu != attendu
            print("[%s] %s : %s%s" % ("VERT" if vu == attendu else "ROUGE", quoi, vu,
                                      "" if vu == attendu else " (attendu %s)" % (attendu,)))

        def premier(liste, sens):
            c = choisir(liste, sens)
            return (c[0][0].split(".")[-1], c[0][1].split(".")[-1], c[0][2]) if c else None
        juger("petit, machine xcode-27", premier(machine27, "petit"), ("iPhone-SE-3rd-generation", "iOS-27-2", "750x1334@2"))
        juger("grand, machine xcode-27", premier(machine27, "grand"), ("iPhone-17-Pro-Max", "iOS-27-2", "1320x2868@3"))
        machine27["runtimes"].append(systeme("iOS-27-3-iPhone19-4", "27.3", [neuf]))
        juger("un système plus récent d'un seul modèle", premier(machine27, "petit"),
              ("iPhone-SE-3rd-generation", "iOS-27-2", "750x1334@2"))
        machine27["runtimes"].append(systeme("iOS-28-0", "28.0", courant, la=False))
        juger("un système plus récent mais absent", premier(machine27, "grand")[1], "iOS-27-2")
        juger("un seul modèle en tout", premier({"devicetypes": types, "runtimes": [
            systeme("iOS-27-2-iPhone19-4", "27.2", [neuf])]}, "petit"), ("iPhone-Neuf", "iOS-27-2-iPhone19-4", "1400x2000@3"))
        juger("aucun système", premier({"devicetypes": types, "runtimes": []}, "petit"), None)
        # Un Xcode dont la liste ne dit pas ce que chaque système accepte : les versions des types décident.
        vieux = [{**se1, "minRuntimeVersionString": "9.3.0", "maxRuntimeVersionString": "15.255.255"},
                 {**se3, "minRuntimeVersionString": "15.4.0", "maxRuntimeVersionString": ""},
                 {**max_, "minRuntimeVersionString": "26.0.0", "maxRuntimeVersionString": ""}]
        r = {"identifier": "com.apple.CoreSimulator.SimRuntime.iOS-26-5", "version": "26.5", "isAvailable": True}
        juger("sans liste du système", premier({"devicetypes": vieux, "runtimes": [r]}, "petit")[0], "iPhone-SE-3rd-generation")
        # (nkora-ios-3) des types dont AUCUN profil n'est lisible : avant, aucun candidat ; maintenant, par le nom.
        aveugle = [{k: v for k, v in t.items() if k != "bundlePath"} | {"bundlePath": d + "/absent"} for t in (se3, max_)]
        r2 = {"identifier": "com.apple.CoreSimulator.SimRuntime.iOS-27-2", "version": "27.2", "isAvailable": True,
              "supportedDeviceTypes": aveugle}
        l2 = {"devicetypes": aveugle, "runtimes": [r2]}
        juger("profils illisibles, petit (repli par le nom)", premier(l2, "petit"), ("iPhone-SE-3rd-generation", "iOS-27-2", "750x1334@2"))
        juger("profils illisibles, grand (repli par le nom)", premier(l2, "grand"), ("iPhone-17-Pro-Max", "iOS-27-2", "1320x2868@3"))
    return 1 if rouge else 0


def principal():
    if len(sys.argv) == 2 and sys.argv[1] == "--essai":
        return essai()
    if len(sys.argv) < 2 or sys.argv[1] not in ("petit", "grand"):
        print("usage : choisir-iphone.py <petit|grand> [liste.json], ou --essai", file=sys.stderr)
        return 2
    if len(sys.argv) > 2:
        with open(sys.argv[2], encoding="utf-8") as f:
            liste = json.load(f)
    else:
        liste = json.load(sys.stdin)
    candidats = choisir(liste, sys.argv[1])
    for c in candidats:
        print("\t".join(c))
    if not candidats:
        # (nkora-ios-3) la raison CHIFFRÉE : le 16/12 la phrase seule ne permettait pas de savoir laquelle des trois.
        ios = [s for s in liste.get("runtimes", []) if s.get("identifier", "").split(".")[-1].startswith("iOS-")]
        dispo = [s for s in ios if s.get("isAvailable")]
        print("aucun iPhone simulable : %d systèmes iOS, %d disponibles (%s), %d types ; pas de système iOS installé, "
              "ou aucun iPhone accepté" % (len(ios), len(dispo), ",".join(s.get("version", "?") for s in dispo),
                                           len(liste.get("devicetypes", []))), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(principal())
