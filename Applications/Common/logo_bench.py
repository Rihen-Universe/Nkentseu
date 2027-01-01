# -*- coding: utf-8 -*-
"""
@file logo_bench.py
@brief Le banc du logo de NKUIDesign, NKScena, NKPlan, TAIM et NKAgency (01/01/2027).
@details Pour un outil : (f) les fichiers de Resources/logo sont ceux de la livraison, empreinte égale ; (i) l'icône
         de l'exe porte les images livrées (16, 20, 24, 32, 48 px) ; (c) l'application, lancée fenêtre cachée,
         charge l'image livrée (journal, empreinte) et la PEINT (la capture contient ses pixels). La
         contre-épreuve (--contre) pose NK_LOGO_MUTATION=ancien et juge l'icône de l'ancien exe : tout doit rougir.

    py -I Applications/Common/logo_bench.py <outil> <exe> <livraison> <sortie> [--contre=<ancien.exe>]
        outil : nkuidesign, nkscena, nkplan, taim, nkagency. Depuis la racine du dépôt.

         Aucune bibliothèque hors de Python et Pillow.
@author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
@copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
"""
import hashlib
import importlib.util
import io
import os
import re
import shutil
import struct
import subprocess
import sys

from PIL import Image

ROOT = os.getcwd()
FOLDERS = {
    "nkuidesign": "Applications/NKUIDesign/Resources/logo",
    "nkscena": "Applications/NKScena/Resources/logo",
    "nkplan": "Applications/NKPlan/Resources/logo",
    "taim": "Kernel/AI/Applications/TAIM/Resources/logo",
    "nkagency": "Applications/NKAgency/Resources/logo",
}
failures = []


def Verdict(name, ok, measure):
    print("[banc-logo] %s : %s (%s)" % (name, "VERT" if ok else "ROUGE", measure))
    if not ok:
        failures.append(name)


def Hash(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()


def IconReader():
    # la lecture de la ressource d'icône du PE, celle du banc de Nogee
    spec = importlib.util.spec_from_file_location("judge", os.path.join(ROOT, "Applications/Nogee/tools/logo_judge.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.ExeIcons


def JudgeFiles(tool, delivery):
    source = os.path.join(delivery, tool)
    target = os.path.join(ROOT, FOLDERS[tool])
    names = sorted(os.listdir(source))
    bad = [n for n in names
           if not os.path.isfile(os.path.join(target, n)) or Hash(os.path.join(target, n)) != Hash(os.path.join(source, n))]
    Verdict("f fichiers", not bad, "%d fichiers, differents ou absents : %s" % (len(names), bad[:3]))


def JudgeIcon(tool, exe, delivery):
    try:
        icons, groups = IconReader()(exe)
    except Exception as error:  # pas de ressource du tout
        Verdict("i icone", False, "pas d'icone lisible : %s" % type(error).__name__)
        return
    found = {}
    for data in icons.values():
        if data[:8] == b"\x89PNG\r\n\x1a\n":
            image = Image.open(io.BytesIO(data)).convert("RGBA")
        else:
            width = struct.unpack_from("<i", data, 4)[0]
            bits = struct.unpack_from("<H", data, 14)[0]
            head = struct.pack("<HHHBBBBHHII", 0, 1, 1, width % 256, width % 256, 0, 0, 1, bits, len(data), 22)
            image = Image.open(io.BytesIO(head + data)).convert("RGBA")
        found[image.width] = image
    measures = []
    ok = True
    for side in (16, 20, 24, 32, 48):
        reference = Image.open(os.path.join(delivery, tool, "%s_icon_%d.png" % (tool, side))).convert("RGBA")
        if side not in found:
            ok = False
            measures.append("%d absent" % side)
            continue
        gap = max(abs(a - b) for p, q in zip(found[side].get_flattened_data(), reference.get_flattened_data())
                  if q[3] > 8 for a, b in zip(p, q))
        measures.append("%d:%d" % (side, gap))
        ok = ok and gap <= 2
    Verdict("i icone", ok, "ecart maximal par taille " + " ".join(measures))


def Search(capture, mark, box):
    """Le meilleur écart moyen entre les pixels opaques de la marque et la capture, dans la zone `box`."""
    image = Image.open(capture).convert("RGB")
    pixels = image.load()
    opaque = [(x, y, mark.getpixel((x, y))[:3]) for y in range(mark.height) for x in range(mark.width)
              if mark.getpixel((x, y))[3] == 255]
    step = max(1, len(opaque) // 160)
    sample = opaque[::step]
    best = (1e9, 0, 0)
    for oy in range(box[1], min(box[3], image.height - mark.height)):
        for ox in range(box[0], min(box[2], image.width - mark.width)):
            total = 0
            limit = best[0] * 3 * len(sample)
            for x, y, colour in sample:
                got = pixels[ox + x, oy + y]
                total += abs(got[0] - colour[0]) + abs(got[1] - colour[1]) + abs(got[2] - colour[2])
                if total >= limit:
                    break
            else:
                best = (total / (3.0 * len(sample)), ox, oy)
    return best


def Run(exe, arguments, extra, work, mutation, limit):
    home = os.path.join(work, "maison")
    for part in ("AppData/Roaming", "AppData/Local"):
        os.makedirs(os.path.join(home, part), exist_ok=True)
    env = dict(os.environ)
    env.pop("NK_LOGO_MUTATION", None)
    env.update({"NK_FENETRE_CACHEE": "1", "NK_SONDE": "1", "NK_SONDE_HORS_ECRAN": "1", "USERPROFILE": home,
                "HOME": home, "APPDATA": os.path.join(home, "AppData/Roaming"),
                "LOCALAPPDATA": os.path.join(home, "AppData/Local"), "NK_LOG_DOSSIER": os.path.join(work, "journal")})
    env.update(extra)
    if mutation:
        env["NK_LOGO_MUTATION"] = "ancien"
    journal = env["NK_LOG_DOSSIER"]
    before = set(os.listdir(journal)) if os.path.isdir(journal) else set()

    def Journal():
        """Les lignes des journaux écrits par ce lancement."""
        if not os.path.isdir(journal):
            return ""
        new = sorted(f for f in os.listdir(journal) if f not in before and f.startswith("app_"))
        return "".join(open(os.path.join(journal, f), encoding="utf-8", errors="replace").read() for f in new)

    try:
        result = subprocess.run([exe] + arguments, cwd=ROOT, env=env, capture_output=True, timeout=limit)
        return (result.stdout + result.stderr).decode("utf-8", "replace") + Journal(), str(result.returncode)
    except subprocess.TimeoutExpired as expired:
        return ((expired.stdout or b"") + (expired.stderr or b"")).decode("utf-8", "replace") + Journal(), "delai depasse"


def Scenes(tool, out):
    """Les vues : nom, arguments, environnement, capture attendue (None : le lanceur, que les applications ne
    photographient pas ; on n'y juge que le chargement), zone de la marque."""
    corner = (0, 0, 60, 50)
    if tool == "nkuidesign":
        themes = {"dark": "Sombre", "light": "Clair"}
        views = [(name, ["--theme=" + themes[name], "--capture=" + os.path.join(out, name + ".png")], {},
                  os.path.join(out, name + ".png"), (0, 0, 40, 40)) for name in ("dark", "light")]
        return views + [("launcher", [], {}, None, None)]
    if tool == "nkscena":
        views = [(name, ["--capture=" + os.path.join(out, name + ".png")] + more, {},
                  os.path.join(out, name + ".png"), (0, 0, 40, 40))
                 for name, more in (("dark", []), ("light", ["--theme=clair"]))]
        return views + [("launcher", ["--lanceur"], {}, None, None)]
    if tool == "nkplan":
        plan = os.path.join(out, "plan.nkplan")
        shutil.copyfile(os.path.join(ROOT, "Applications/NKPlan/exemples/maison_exemple.nkplan"), plan)
        env = {"NK_PLAN_DISPO_SONDE": out, "NK_PLAN_REGLAGES": os.path.join(out, "reglages.cfg"),
               "NK_PLAN_DISPO_PHOTOS": "40:dark", "NK_PLAN_DISPO_FIN": "50"}
        return [("dark", [plan, "--backend=software"], env, os.path.join(out, "dark.bmp"), corner)]
    if tool == "nkagency":  # un seul thème, sombre ; registre jetable, aucun modèle joignable
        folder = os.path.join(out, "nkagency")
        for part in ("banc", "registre"):
            os.makedirs(os.path.join(folder, part), exist_ok=True)
        env = {"NK_AGENCY_BANC": os.path.join(folder, "banc"), "NK_AGENCY_REGISTRE": os.path.join(folder, "registre"),
               "NK_AGENCY_REGLAGES": os.path.join(folder, "reglages.cfg"), "NK_AGENCY_VUE": "bureau",
               "NK_AGENCY_DISPOSITION": "b", "NK_AGENCY_PROJET": "sans", "NK_AGENCY_BANC_CAPTURES": "2",
               "NK_AGENCY_BANC_PERIODE": "60000", "NK_AGENCY_BANC_DUREE": "25",
               "NK_AGENCY_IA_ADRESSE": "http://127.0.0.1:9", "NK_AGENCY_IA_MODELE": "ilyana",
               "NK_SANS_NAVIGATEUR": "1", "NKMISSION_AGENT": "", "CLAUDECODE": "", "AI_AGENT": "",
               "NK_AGENCY_CAPTURE": os.path.join(folder, "dark.bmp"), "NK_AGENCY_CAPTURE_IMAGE": "40"}
        return [("dark", ["--backend=software"], env, os.path.join(folder, "dark.bmp"), corner)]
    scenes = []
    for layout in ("A", "B"):
        folder = os.path.join(out, "taim_" + layout)
        for part in ("banc", "projets", "demarrage"):
            os.makedirs(os.path.join(folder, part), exist_ok=True)
        env = {"NK_TAIM_BANC": os.path.join(folder, "banc"), "NK_TAIM_PROJETS": os.path.join(folder, "projets"),
               "NK_TAIM_DEMARRAGE": os.path.join(folder, "demarrage"),
               "NK_TAIM_REGLAGES": os.path.join(folder, "reglages.txt"), "NK_TAIM_BANC_DISPOSITION": layout,
               "NK_TAIM_BANC_ECRANS": "e1"}
        scenes.append((layout, ["--backend=software"], env, os.path.join(folder, "banc"), corner))
    return scenes


def Main():
    tool, exe, delivery, out = sys.argv[1], os.path.abspath(sys.argv[2]), sys.argv[3], os.path.abspath(sys.argv[4])
    former = None
    for argument in sys.argv[5:]:
        if argument.startswith("--contre="):
            former = argument[len("--contre="):]
    os.makedirs(out, exist_ok=True)
    JudgeFiles(tool, delivery)
    JudgeIcon(tool, former or exe, delivery)
    for name, arguments, extra, capture, box in Scenes(tool, out):
        log, code = Run(exe, arguments, extra, out, former is not None, 25 if capture is None else 100)
        open(os.path.join(out, name + ".log"), "w", encoding="utf-8").write(log)
        if capture is not None and os.path.isdir(capture):  # TAIM : la première photo de l'écran demandé
            shots = sorted(f for f in os.listdir(capture) if f.endswith(".bmp"))
            capture = os.path.join(capture, shots[-1]) if shots else capture
        if capture is not None and not os.path.isfile(capture):
            Verdict("c %s capture" % name, False, "pas de capture, code %s" % code)
            continue
        if capture is not None:
            Image.open(capture).convert("RGB").save(os.path.join(out, "vue_%s.png" % name))
        loads = re.findall(r"\[logo\] %s charge (.+?) cote=(\d+) place=(\d+)" % tool, log)
        if loads:
            path, side, _ = loads[-1]
            path = path if os.path.isabs(path) else os.path.join(ROOT, path)
            reference = os.path.join(delivery, tool, os.path.basename(path))
            same = os.path.isfile(path) and Hash(path) == Hash(reference) and "Resources/logo" in path.replace("\\", "/")
            Verdict("c %s charge" % name, same, "%s, cote %s, empreinte %s" % (os.path.basename(path), side,
                                                                            Hash(path)[:12]))
        else:
            Verdict("c %s charge" % name, False, "aucune ligne de chargement, code %s" % code)
        if capture is None:
            continue
        side = int(loads[-1][1]) if loads else {"nkuidesign": 40, "nkscena": 40, "nkplan": 24, "taim": 24, "nkagency": 24}[tool]
        mark = Image.open(os.path.join(delivery, tool, "%s_icon_%d.png" % (tool, side))).convert("RGBA")
        gap, x, y = Search(capture, mark, box)
        Verdict("c %s peint" % name, gap <= 10.0, "cote %d en (%d, %d), ecart moyen %.1f sur 255" % (side, x, y, gap))
    print("[banc-logo] VERDICT %s : %s (%d rouges)" % (tool, "ROUGE" if failures else "VERT", len(failures)))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(Main())
