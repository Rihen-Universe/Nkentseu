# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# graphe_sans_cycle.py (NKVFXCore, lot 2 de Tests/agents_14-10/PLAN_vfx.md, vfx-2, 10/12/2026)
# =============================================================================
# LE BANC DU GRAPHE. Il lit le VRAI registre (config/modules.jenga, _REGISTRY), pas une copie, et vérifie :
#   G1 aucun cycle dans tout le registre ;
#   G2 NKVFXCore ne tire rien de graphique ni d'hôte : sa fermeture ne contient ni NKRenderer, ni NKRHI, ni NKCanvas,
#      ni NKGui, ni NKECS, ni Unkeny, ni NKVFX ;
#   G3 Unkeny tire NKVFXCore et JAMAIS NKRenderer (NKCanvas et NKRenderer sont exclusifs) ;
#   G4 NKVFX tire NKVFXCore et NKRenderer ;
#   G5 NÉGATIF dans le même script : le même détecteur, sur une copie du registre où NKVFXCore tirerait NKVFX, TROUVE le
#      cycle (un détecteur qui ne peut rien trouver ne prouve rien).
# Lancer depuis la racine Nkentseu\ : python Kernel/Runtime/NKVFXCore/tests/graphe_sans_cycle.py ; code 0 = tout vert.
# =============================================================================
import copy
import os
import sys
import types


class _Bouchon:
    """Tient lieu de tout ce que Jenga fournit : modules.jenga n'en appelle rien en le lisant (seul ProjectKind est lu)."""

    def __getattr__(self, nom):
        return _Bouchon()

    def __call__(self, *a, **k):
        return _Bouchon()


def LireRegistre(racine):
    for nom in ("Jenga", "jengaconfig"):
        m = types.ModuleType(nom)
        m.ProjectKind = _Bouchon()
        m.__all__ = ["ProjectKind"]
        sys.modules[nom] = m
    chemin = os.path.join(racine, "config", "modules.jenga")
    with open(chemin, encoding="utf-8") as f:
        source = f.read()
    espace = {"__name__": "modules_jenga_lu_par_le_banc"}
    exec(compile(source, chemin, "exec"), espace)
    return espace["_REGISTRY"]


def Cycle(registre):
    """Rend un cycle (liste de noms) ou None. Parcours en profondeur, trois couleurs."""
    couleur = {}
    pile = []

    def Visiter(n):
        couleur[n] = 1
        pile.append(n)
        for d in registre.get(n, {}).get("deps", []):
            if couleur.get(d, 0) == 1:
                return pile[pile.index(d):] + [d]
            if couleur.get(d, 0) == 0 and d in registre:
                c = Visiter(d)
                if c:
                    return c
        pile.pop()
        couleur[n] = 2
        return None

    for n in registre:
        if couleur.get(n, 0) == 0:
            c = Visiter(n)
            if c:
                return c
    return None


def Fermeture(registre, n):
    vu = set()
    a_voir = [n]
    while a_voir:
        x = a_voir.pop()
        for d in registre.get(x, {}).get("deps", []):
            if d not in vu:
                vu.add(d)
                a_voir.append(d)
    return vu


def main():
    racine = sys.argv[1] if len(sys.argv) > 1 else os.getcwd()
    reg = LireRegistre(racine)
    echecs = 0

    def Temoin(ok, quoi, detail=""):
        nonlocal echecs
        print("  [%s] %s %s" % (" OK " if ok else "ECHEC", quoi, detail))
        echecs += 0 if ok else 1

    c = Cycle(reg)
    Temoin(c is None, "G1 aucun cycle dans le registre", "" if c is None else " -> ".join(c))
    present = "NKVFXCore" in reg
    Temoin(present, "G2a NKVFXCore est dans le registre")
    interdits = {"NKRenderer", "NKRHI", "NKCanvas", "NKGui", "NKECS", "Unkeny", "NKVFX"}
    fc = Fermeture(reg, "NKVFXCore") if present else set()
    Temoin(present and not (fc & interdits), "G2b NKVFXCore ne tire rien de graphique ni d'hote", str(sorted(fc & interdits)))
    fu = Fermeture(reg, "Unkeny")
    Temoin("NKVFXCore" in fu and "NKRenderer" not in fu, "G3 Unkeny tire NKVFXCore et jamais NKRenderer")
    fv = Fermeture(reg, "NKVFX")
    Temoin("NKVFXCore" in fv and "NKRenderer" in fv, "G4 NKVFX tire NKVFXCore et NKRenderer")
    faux = copy.deepcopy(reg)
    if "NKVFXCore" in faux:
        faux["NKVFXCore"]["deps"] = list(faux["NKVFXCore"]["deps"]) + ["NKVFX"]
    Temoin(present and Cycle(faux) is not None, "G5 negatif : NKVFXCore -> NKVFX est vu comme un cycle")
    print("GRAPHE VFX : %d ECHEC" % echecs)
    return 1 if echecs else 0


if __name__ == "__main__":
    sys.exit(main())
