#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
"""
Le témoin de la descente de charges de NKPlan (28/12/2026).

Un calcul INDÉPENDANT du C++ (NkPlanStructure, NkPlanLoads), écrit d'après la seule note de conception, sans lire
ni appeler le code du module. Il sert de « calcul à la main » pour le banc : les charges des semelles d'un bâtiment
d'un fichier .nkplan, en fractions exactes, arrondies au newton à la fin.

Ce qui diffère exprès du C++ :
  - les noeuds viennent du degré des points d'un découpage en petits segments (le C++ croise des lignes fusionnées) ;
  - les charges d'un bord viennent des primitives fermées du trapèze (le C++ intègre des morceaux linéaires) ;
  - la charge d'une semelle est une somme par point sur tous les plans (le C++ descend poteau par poteau) ;
  - tout est en fractions exactes (le C++ est en double précision).

Usage : python structure_witness.py <plan.nkplan> <batiment>
Sortie : une ligne « SEMELLE x <x> y <y> G <newtons> Q <newtons> » par semelle, puis « TOTAL G <n> Q <n> ».
Le témoin refuse (code 2) un bâtiment qui emploie ce qu'il ne sait pas : sans_mur, muret, plein, logements.
"""

import re
import sys
from fractions import Fraction

DEFAULT_OPEN_TYPES = ["porche", "loggia", "terrasse", "vide", "escalier_ext", "cuisine_ext"]

# Les réglages par défaut : (valeur écrite, facteur vers le SI). kN et mètres dans le plan, N et m ici.
DEFAULT_SETTINGS = {
    "beton_poids": ("25", 1000),
    "maconnerie_poids": ("13.5", 1000),
    "enduit_poids": ("0.54", 1000),
    "dalle_ep": ("0.15", 1),
    "sol_revetement": ("1", 1000),
    "cloisons_reparties": ("0", 1000),
    "toiture_revetement": ("1.5", 1000),
    "charpente_poids": ("1", 1000),
    "volee_poids": ("6", 1000),
    "poutre_largeur": ("0.2", 1),
    "poutre_elancement": ("10", 1),
    "poteau_cote": ("0.2", 1),
    "dalle_alpha": ("0.4", 1),
}

# Les charges d'exploitation par défaut, en kN/m2 (famille NF P 06-001, à confirmer par l'ingénieur).
DEFAULT_LIVE_LOADS = {
    "escalier": "2.5", "escalier_ext": "2.5", "balcon": "3.5", "garage": "2.5", "parking": "2.5",
    "commerce": "5", "boutique": "5", "toiture": "1", "charpente": "1",
}
DWELLING_TYPES = ["sejour", "chambre", "cuisine", "cuisine_ext", "eau", "wc", "dressing", "bureau", "magasin", "circ",
                  "tech", "studio", "gaine", "terrasse", "loggia", "porche"]


def refuse(reason):
    """Le témoin ne devine pas : il s'arrête sur ce qu'il ne couvre pas."""
    print("TEMOIN REFUSE : " + reason)
    sys.exit(2)


def read_plan(path, wanted):
    """Lit ce qu'il faut du plan : épaisseurs, types ouverts, règles, et les niveaux du bâtiment voulu."""
    plan = {"ext": Fraction("0.2"), "int": Fraction("0.12"), "open": list(DEFAULT_OPEN_TYPES), "rules": {}, "levels": []}
    inside = False
    level = None
    with open(path, encoding="utf-8-sig") as handle:
        for raw in handle:
            # les mots d'une ligne ; un texte entre guillemets est un seul mot (une apostrophe n'est pas un guillemet)
            words = [w.strip('"') for w in re.findall(r'"[^"]*"|\S+', raw)]
            if not words:
                continue
            head = words[0]
            if head == "murs":
                plan["ext"] = Fraction(words[words.index("ext") + 1])
                plan["int"] = Fraction(words[words.index("int") + 1])
            elif head == "ouverts":
                plan["open"] = words[1:]
            elif head == "regle":
                plan["rules"][words[1]] = Fraction(words[2])
            elif head == "batiment":
                inside = words[1] == wanted
                level = None
            elif not inside:
                continue
            elif head == "niveau":
                level = {"id": words[1], "z": Fraction(words[words.index("z") + 1]),
                         "h": Fraction(words[words.index("h") + 1]), "rooms": [], "roofs": []}
                plan["levels"].append(level)
            elif head == "piece":
                if "logement" in words:
                    refuse("logements (piece " + words[1] + ")")
                rects = []
                for i, word in enumerate(words):
                    if word == "rect":
                        x0, y0, x1, y1 = (Fraction(v) for v in words[i + 1:i + 5])
                        rects.append((x0, y0, x1, y1))
                level["rooms"].append({"id": words[1], "type": words[2], "rects": rects})
            elif head in ("sans_mur", "muret", "plein", "hauteur_mur"):
                refuse(head)
            elif head == "forme" and words[2] == "toit" and words[3] in ("deux_pans", "quatre_pans"):
                level["roofs"].append(tuple(Fraction(v) for v in words[4:8]))
    if not plan["levels"]:
        refuse("bâtiment absent : " + wanted)
    plan["levels"].sort(key=lambda item: item["z"])
    return plan


def setting(plan, key):
    """Un réglage, en unités SI."""
    written, factor = DEFAULT_SETTINGS[key]
    return plan["rules"].get(key, Fraction(written)) * factor


def live_load(plan, usage):
    """La charge d'exploitation d'un usage, en N/m2."""
    key = "charge_" + usage
    if key in plan["rules"]:
        return plan["rules"][key] * 1000
    if usage in DEFAULT_LIVE_LOADS:
        return Fraction(DEFAULT_LIVE_LOADS[usage]) * 1000
    return Fraction("1.5") * 1000


def center_inside(cell, rect):
    cx = (cell[0] + cell[2]) / 2
    cy = (cell[1] + cell[3]) / 2
    return rect[0] < cx < rect[2] and rect[1] < cy < rect[3]


def subtract(rect, cutters):
    """Le reste d'un rectangle : des bandes le long de x, collées d'une rangée à l'autre si même étendue."""
    xs = sorted({rect[0], rect[2]} | {v for c in cutters for v in (c[0], c[2]) if rect[0] < v < rect[2]})
    ys = sorted({rect[1], rect[3]} | {v for c in cutters for v in (c[1], c[3]) if rect[1] < v < rect[3]})
    pieces = []
    for j in range(len(ys) - 1):
        runs = []
        for i in range(len(xs) - 1):
            cell = (xs[i], ys[j], xs[i + 1], ys[j + 1])
            if any(center_inside(cell, c) for c in cutters):
                continue
            if runs and runs[-1][2] == cell[0]:
                runs[-1] = (runs[-1][0], cell[1], cell[2], cell[3])
            else:
                runs.append(cell)
        for run in runs:
            for p, piece in enumerate(pieces):
                if piece[0] == run[0] and piece[2] == run[2] and piece[3] == run[1]:
                    pieces[p] = (piece[0], piece[1], piece[2], run[3])
                    break
            else:
                pieces.append(run)
    return pieces


def overlap(u, v):
    width = min(u[2], v[2]) - max(u[0], v[0])
    height = min(u[3], v[3]) - max(u[1], v[1])
    return width * height if width > 0 and height > 0 else Fraction(0)


def panels_of_plane(plan, k):
    """Les panneaux du plan k : (rectangle, G en N/m2, Q en N/m2)."""
    levels = plan["levels"]
    below = levels[k - 1]
    above = levels[k] if k < len(levels) else None
    concrete = setting(plan, "beton_poids")
    slab = setting(plan, "dalle_ep")
    found = []
    cutters = []
    if above is not None:
        for room in above["rooms"]:
            for rect in room["rects"]:
                cutters.append(rect)
                if room["type"] != "vide":
                    dead = concrete * slab + setting(plan, "sol_revetement") + setting(plan, "cloisons_reparties")
                    found.append([rect, dead, live_load(plan, room["type"])])
    for room in below["rooms"]:
        if room["type"] in plan["open"] and room["type"] != "vide":
            continue
        for rect in room["rects"]:
            for piece in subtract(rect, cutters):
                if any(center_inside(piece, roof) for roof in below["roofs"]):
                    found.append([piece, setting(plan, "charpente_poids"), live_load(plan, "charpente")])
                else:
                    found.append([piece, concrete * slab + setting(plan, "toiture_revetement"), live_load(plan, "toiture")])
    # la volée : son poids sur la surface de cage recouverte, étalé sur le panneau
    for panel in found:
        rect = panel[0]
        area = (rect[2] - rect[0]) * (rect[3] - rect[1])
        covered = sum((overlap(rect, r) for room in below["rooms"] if room["type"] == "escalier" for r in room["rects"]), Fraction(0))
        panel[1] += covered * setting(plan, "volee_poids") / area
    return found


def room_at(level, x, y):
    for room in level["rooms"]:
        for rect in room["rects"]:
            if rect[0] < x < rect[2] and rect[1] < y < rect[3]:
                return room
    return None


def walls_of_level(plan, level):
    """Les murs d'un niveau : (orientation, ligne, début, fin, charge en N/m)."""
    xs = sorted({v for room in level["rooms"] for r in room["rects"] for v in (r[0], r[2])})
    ys = sorted({v for room in level["rooms"] for r in room["rects"] for v in (r[1], r[3])})
    probe = Fraction(1, 100)
    found = []
    for orientation, lines, stops in (("V", xs, ys), ("H", ys, xs)):
        for line in lines:
            for i in range(len(stops) - 1):
                middle = (stops[i] + stops[i + 1]) / 2
                if orientation == "V":
                    a = room_at(level, line - probe, middle)
                    b = room_at(level, line + probe, middle)
                else:
                    a = room_at(level, middle, line - probe)
                    b = room_at(level, middle, line + probe)
                if a is b:
                    continue
                open_a = a is None or a["type"] in plan["open"]
                open_b = b is None or b["type"] in plan["open"]
                void = (a is not None and a["type"] == "vide") or (b is not None and b["type"] == "vide")
                if open_a and open_b and not void:
                    continue
                thickness = plan["ext"] if (open_a or open_b) else plan["int"]
                per_meter = (setting(plan, "maconnerie_poids") * thickness + setting(plan, "enduit_poids")) * level["h"]
                found.append((orientation, line, stops[i], stops[i + 1], per_meter))
    return found


def cumulative(t, length, ramp, peak):
    """Les primitives fermées de la charge d'un bord : la force et le moment (par rapport au début) de 0 à t."""
    if ramp == 0:
        return peak * t, peak * t * t / 2
    total = peak * (length - ramp)
    if t <= ramp:
        return peak * t * t / (2 * ramp), peak * t ** 3 / (3 * ramp)
    if t <= length - ramp:
        return peak * ramp / 2 + peak * (t - ramp), peak * ramp * ramp / 3 + peak * (t * t - ramp * ramp) / 2
    s = length - t
    return total - peak * s * s / (2 * ramp), total * length / 2 - peak / ramp * (length * s * s / 2 - s ** 3 / 3)


def edge_loads(panel, alpha_limit):
    """Les quatre bords chargés d'un panneau : (orientation, ligne, début, fin, rampe, sommet G, sommet Q)."""
    rect, dead, live = panel
    width = rect[2] - rect[0]
    height = rect[3] - rect[1]
    short = min(width, height)
    two_way = short / max(width, height) >= alpha_limit
    ramp = short / 2 if two_way else Fraction(0)
    edges = []
    if two_way or width > height:
        edges.append(("H", rect[1], rect[0], rect[2]))
        edges.append(("H", rect[3], rect[0], rect[2]))
    if two_way or width <= height:
        edges.append(("V", rect[0], rect[1], rect[3]))
        edges.append(("V", rect[2], rect[1], rect[3]))
    return [(o, line, a, b, ramp, dead * short / 2, live * short / 2) for (o, line, a, b) in edges]


def point_of(orientation, line, along):
    return (line, along) if orientation == "V" else (along, line)


def plane_reactions(plan, k):
    """Les réactions des poutres d'un plan sur ses noeuds : {point: [G, Q]}, et le poids total appliqué."""
    levels = plan["levels"]
    count = len(levels)
    loads = []  # (orientation, ligne, début, fin, rampe, sommet G, sommet Q)
    if k >= 1:
        for panel in panels_of_plane(plan, k):
            loads.extend(edge_loads(panel, setting(plan, "dalle_alpha")))
    carried = []  # les lignes qui portent une poutre même sans charge de dalle : tous les bords de panneaux
    if k >= 1:
        for rect, _dead, _live in panels_of_plane(plan, k):
            carried.append(("V", rect[0], rect[1], rect[3]))
            carried.append(("V", rect[2], rect[1], rect[3]))
            carried.append(("H", rect[1], rect[0], rect[2]))
            carried.append(("H", rect[3], rect[0], rect[2]))
    if k < count:
        for orientation, line, a, b, per_meter in walls_of_level(plan, levels[k]):
            loads.append((orientation, line, a, b, Fraction(0), per_meter, Fraction(0)))
            carried.append((orientation, line, a, b))

    # le découpage en petits segments : chaque ligne coupée à toutes les coordonnées du plan
    xs = sorted({point_of(o, line, v)[0] for (o, line, a, b) in carried for v in (a, b)})
    ys = sorted({point_of(o, line, v)[1] for (o, line, a, b) in carried for v in (a, b)})
    atoms = set()
    for orientation, line, a, b in carried:
        stops = [v for v in (ys if orientation == "V" else xs) if a <= v <= b]
        for i in range(len(stops) - 1):
            atoms.add((orientation, line, stops[i], stops[i + 1]))

    # un noeud : un point où il n'y a pas exactement deux petits segments alignés
    arms = {}
    for orientation, line, a, b in atoms:
        arms.setdefault(point_of(orientation, line, a), set()).add(orientation + "+")
        arms.setdefault(point_of(orientation, line, b), set()).add(orientation + "-")
    nodes = {p for p, found in arms.items() if found not in ({"V+", "V-"}, {"H+", "H-"})}

    # les travées : des chaînes de petits segments entre deux noeuds
    beams = []
    for orientation, line, a, b in sorted(atoms):
        if point_of(orientation, line, a) not in nodes:
            continue
        end = b
        while point_of(orientation, line, end) not in nodes:
            end = next(b2 for (o2, l2, a2, b2) in atoms if o2 == orientation and l2 == line and a2 == end)
        beams.append((orientation, line, a, end))

    concrete = setting(plan, "beton_poids")
    slab = setting(plan, "dalle_ep")
    reactions = {p: [Fraction(0), Fraction(0)] for p in nodes}
    applied = [Fraction(0), Fraction(0)]
    for orientation, line, a, b in beams:
        span = b - a
        force = [Fraction(0), Fraction(0)]
        moment = [Fraction(0), Fraction(0)]
        for o2, l2, e0, e1, ramp, peak_g, peak_q in loads:
            if o2 != orientation or l2 != line:
                continue
            s0 = max(a, e0)
            s1 = min(b, e1)
            if s1 <= s0:
                continue
            for i, peak in enumerate((peak_g, peak_q)):
                f0, m0 = cumulative(s0 - e0, e1 - e0, ramp, peak)
                f1, m1 = cumulative(s1 - e0, e1 - e0, ramp, peak)
                force[i] += f1 - f0
                moment[i] += (m1 - m0) - (f1 - f0) * (a - e0)
        # le poids propre : la hauteur = portée / élancement, aux 5 cm du dessus, 0,20 m au moins
        steps = span / setting(plan, "poutre_elancement") / Fraction(1, 20)
        whole = steps.numerator // steps.denominator + (0 if steps.denominator == 1 else 1)
        depth = max(Fraction(whole, 20), Fraction(1, 5))
        drop = depth if k == 0 else max(depth - slab, Fraction(0))
        self_weight = concrete * setting(plan, "poutre_largeur") * drop * span
        force[0] += self_weight
        moment[0] += self_weight * span / 2
        for i in range(2):
            at_end = moment[i] / span
            reactions[point_of(orientation, line, b)][i] += at_end
            reactions[point_of(orientation, line, a)][i] += force[i] - at_end
            applied[i] += force[i]
    return reactions, applied


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    plan = read_plan(sys.argv[1], sys.argv[2])
    levels = plan["levels"]
    count = len(levels)
    concrete = setting(plan, "beton_poids")
    side = setting(plan, "poteau_cote")
    footings = {}
    highest = {}
    total = [Fraction(0), Fraction(0)]
    for k in range(count + 1):
        reactions, applied = plane_reactions(plan, k)
        for i in range(2):
            total[i] += applied[i]
        for point, pair in reactions.items():
            entry = footings.setdefault(point, [Fraction(0), Fraction(0)])
            entry[0] += pair[0]
            entry[1] += pair[1]
            highest[point] = k
    # les poteaux : sous chaque point, un poteau dans chaque niveau en dessous de son noeud le plus haut
    for point, top in highest.items():
        for j in range(top):
            weight = concrete * side * side * levels[j]["h"]
            footings[point][0] += weight
            total[0] += weight
    for point in sorted(footings):
        dead, live = footings[point]
        print("SEMELLE x %s y %s G %d Q %d" % (float(point[0]), float(point[1]), round(dead), round(live)))
    print("TOTAL G %d Q %d" % (round(total[0]), round(total[1])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
