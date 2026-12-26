# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_coff.make_translator : la traduction des noms de symboles décorés (Itanium) par la table.

Un identifiant décoré s'écrit `<longueur><nom>`. Le défaut corrigé le 26/12/2026 : après un identifiant qui finit
par un chiffre (NkAleaPcg32, NkCasV2, NkIA3), la longueur du nom suivant n'était pas lue ; ce nom ne se traduisait
pas, et nk_same_objects annonçait « différent » des objets identiques au nom près. Sont attendus :
- les noms qui suivent un identifiant fini par un chiffre se traduisent, qu'il soit traduit lui-même ou non ;
- ce qui marchait déjà marche encore : nom simple, nom non décoré, préfixes .refptr. et __imp_, littéral de
  modèle (`Li5E`) suivi d'un nom, nom qui CONTIENT un ancien nom sans l'être (jamais traduit).

Usage : python banc_nk_coff.py [--tool chemin/nk_coff.py]
Contre-épreuve : --tool vers l'ancien nk_coff.py (git show <commit>:Tools/EnglishNaming/nk_coff.py) : rouge.
Code de sortie 0 si tout est conforme, 1 sinon.
"""
import argparse
import importlib.util
import os
import sys

RENAMES = {
    "NkAleaPcg32": "NkRandomPcg32",
    "Uniforme": "Uniform",
    "NkCasV2": "NkCaseV2",
    "DomaineClos": "ClosedDomain",
    "NkIA3": "NkIA3Adapter",
    "Charger": "Load",
    "NkPrintfSortie": "NkPrintfOutput",
}

CASES = (
    # (libellé, nom lu, nom attendu)
    ("après un identifiant traduit qui finit par un chiffre",
     "_ZN8nkentseu11NkAleaPcg328UniformeEv", "_ZN8nkentseu13NkRandomPcg327UniformEv"),
    ("après NkCasV2, le nom suivant",
     "_ZN7NkCasV211DomaineClosEv", "_ZN8NkCaseV212ClosedDomainEv"),
    ("après NkIA3, le nom suivant",
     "_ZN5NkIA37ChargerEPKc", "_ZN12NkIA3Adapter4LoadEPKc"),
    ("après un identifiant NON traduit qui finit par un chiffre",
     "_ZN6NkVec38UniformeEv", "_ZN6NkVec37UniformEv"),
    ("nom simple", "_Z14NkPrintfSortiePKcz", "_Z14NkPrintfOutputPKcz"),
    ("nom non décoré (extern \"C\")", "NkPrintfSortie", "NkPrintfOutput"),
    ("préfixe .refptr. de MinGW", ".refptr._Z14NkPrintfSortiePKcz", ".refptr._Z14NkPrintfOutputPKcz"),
    ("préfixe __imp_", "__imp__Z14NkPrintfSortiePKcz", "__imp__Z14NkPrintfOutputPKcz"),
    ("littéral de modèle puis un nom", "_ZN3BarILi5E8UniformeEE", "_ZN3BarILi5E7UniformEE"),
    ("un nom qui contient un ancien nom sans l'être", "_Z17NkPrintfSortieAbcv", "_Z17NkPrintfSortieAbcv"),
    ("rien à traduire", "_ZN8nkentseu6NkTimeC1Ev", "_ZN8nkentseu6NkTimeC1Ev"),
)


def load(path):
    spec = importlib.util.spec_from_file_location("nk_coff_banc", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_coff.py"))
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    translate = load(options.tool).make_translator(RENAMES)
    faults = 0
    for label, name, wanted in CASES:
        got = translate(name)
        if got != wanted:
            faults += 1
            print(f"FAUTE : {label} : {name} -> {got}, attendu {wanted}")
    print(f"banc nk_coff : {len(CASES)} contrôles, {faults} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
