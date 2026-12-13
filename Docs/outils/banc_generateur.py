# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# -*- coding: utf-8 -*-
"""
Le banc du générateur : ce que le site AFFICHE suit ce que le code et les .jenga DISENT, et les règles « aucun
exemple ne ment » tiennent. Chaque cas reconstruit le site dans un dossier temporaire à partir d'une copie MUTÉE
des données (api.json, graphe.json, exemples.json, pages) et regarde la sortie.

  1. hiérarchie : une classe dérivée ajoutée apparaît sous sa base (texte et diagramme) ; retirée, elle disparaît ;
  2. dépendances : une dépendance ajoutée dans graphe.json apparaît sur la page du module (texte et diagramme) ;
  3. couches : un module de Foundation qui dépendrait de System fait apparaître l'alerte « À REVOIR » ;
  4. jauge : un @brief retiré fait baisser la couverture affichée ;
  5. manuel : [[un nom qui n'existe pas]] est une erreur de construction ;
  6. manuel : un bloc ```cpp sans fichier derrière est une erreur ; « ```cpp fragment » passe ;
  7. version : un exemple qui emploie un nom absent de l'étiquette publiée est une erreur ;
  8. exemples (jenga docs exemples) : un attendu changé rend l'exemple rouge ; une source plus récente que son
     exécutable (construction ratée ou pas relancée) aussi ; l'original est vert ;
  9. arbre de gauche (13/12/2026) : une classe ajoutée a son entrée dans arbre.js de sa version (retirée, elle
     disparaît) ; une page « versions: dev » n'est que dans l'arbre de dev ;
 10. descriptions écrites à part (Docs/reference, 13/12/2026) : le texte d'un membre s'affiche sur la page de sa classe
     (dev seulement, jamais dans l'étiquette publiée) et compte ce membre comme décrit ; un texte pour un membre qui
     n'existe pas est une erreur ; une page écrite qui cite la classe en code apparaît dans ses « Tutoriels ».

Usage (depuis la racine Nkentseu) :
  py -3 -I Docs/outils/banc_generateur.py --construction <dossier> [--jenga <arbre Jenga pour jenga docs exemples>]
Code 0 si tous les cas se comportent comme attendu.
"""

import argparse
import copy
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ICI = Path(__file__).resolve().parent
DOCS = ICI.parent
RACINE = DOCS.parent
GEN = ICI / "generer_site.py"
MOD = "NKPlatform"
PAGE_MOD = "fr/nkentseu/0.1/reference/foundation/nkplatform/index.html"
ACCUEIL = "fr/nkentseu/0.1/index.html"


def generer(tmp: Path, cons: dict, docs: Path) -> tuple:
    """Écrit la construction mutée, lance le générateur, rend (code, sortie texte, dossier du site)."""
    c = tmp / "construction"
    if c.exists():
        shutil.rmtree(c)
    for v, cle in (("0.1", "api"), ("dev", "api_main"), ("main", "api_main")):
        (c / "api" / v / MOD).mkdir(parents=True)
        (c / "api" / v / MOD / "api.json").write_text(json.dumps(cons[cle], ensure_ascii=False), encoding="utf-8")
    # les autres modules documentés (NKCore...) sont recopiés tels quels : le banc ne mute que MOD
    for (v, autre), api in cons.get("autres", {}).items():
        (c / "api" / v / autre).mkdir(parents=True, exist_ok=True)
        (c / "api" / v / autre / "api.json").write_text(json.dumps(api, ensure_ascii=False), encoding="utf-8")
    (c / "graphe.json").write_text(json.dumps(cons["graphe"], ensure_ascii=False), encoding="utf-8")
    (c / "exemples.json").write_text(json.dumps(cons["exemples"], ensure_ascii=False), encoding="utf-8")
    site = tmp / "site"
    r = subprocess.run([sys.executable, "-I", str(GEN), "--construction", str(c), "--sortie", str(site), "--docs", str(docs)],
                       capture_output=True, text=True, encoding="utf-8", errors="replace")
    return r.returncode, r.stdout + r.stderr, site


def lire(site: Path, rel: str) -> str:
    p = site / rel
    return p.read_text(encoding="utf-8") if p.exists() else ""


def main() -> int:
    # la console Windows est en cp1252 (et -I ignore PYTHONIOENCODING) : les messages sortent en UTF-8
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    ap = argparse.ArgumentParser()
    ap.add_argument("--construction", required=True)
    ap.add_argument("--jenga", default=os.environ.get("JENGA_SRC", ""),
                    help="Arbre Jenga qui contient « jenga docs exemples » (défaut : JENGA_SRC, sinon le Jenga installé)")
    ap.add_argument("--racine", default=str(RACINE),
                    help="Racine Nkentseu où sont construits les exemples (Build/Bin), défaut : celle de ce Docs/ ; utile "
                         "quand le banc tourne sur une copie figée de Docs/ (13/12/2026)")
    a = ap.parse_args()
    src = Path(a.construction)
    base = {
        "api": json.loads((src / "api" / "0.1" / MOD / "api.json").read_text(encoding="utf-8")),
        "api_main": json.loads((src / "api" / "main" / MOD / "api.json").read_text(encoding="utf-8")),
        "graphe": json.loads((src / "graphe.json").read_text(encoding="utf-8")),
        "exemples": json.loads((src / "exemples.json").read_text(encoding="utf-8")),
        "autres": {(v.name, m.name): json.loads((m / "api.json").read_text(encoding="utf-8"))
                   for v in sorted((src / "api").iterdir()) if v.is_dir()
                   # (13/12/2026) un module dont api.json n'est pas encore écrit (jenga docs api en cours chez un autre
                   # agent) ne fait pas partie de la construction : avant, le banc mourait sur FileNotFoundError
                   for m in sorted(v.iterdir()) if m.is_dir() and m.name != MOD and (m / "api.json").is_file()},
    }
    resultats = []

    def cas(nom, ok, detail=""):
        resultats.append(ok)
        print(f"{'OK   ' if ok else 'ÉCHEC'} {nom}{(' : ' + detail) if detail else ''}")

    with tempfile.TemporaryDirectory(prefix="banc_gen_") as t:
        tmp = Path(t)
        docs = tmp / "Docs"
        shutil.copytree(DOCS, docs, ignore=shutil.ignore_patterns("__pycache__"))

        # 0. la référence de départ se construit sans erreur
        code, out, site = generer(tmp, base, docs)
        cas("départ : le site se construit sans erreur", code == 0, out.strip().splitlines()[-1] if out.strip() else "")
        page_mod0 = lire(site, PAGE_MOD)
        accueil0 = lire(site, ACCUEIL)

        # 1. hiérarchie
        typ = next(s for s in base["api"]["symboles"] if s["nature"] == "struct" and not s.get("parent"))
        page_type = "fr/nkentseu/0.1/reference/foundation/nkplatform/" + re.sub(r"[^a-z0-9]+", "-", typ["qualifie"].lower()).strip("-") + "/index.html"
        mut = copy.deepcopy(base)
        derivee = dict(copy.deepcopy(typ), nom="DeriveeDEssai", qualifie=typ["espace"] + "::DeriveeDEssai",
                       id=typ["espace"] + "::DeriveeDEssai", ligne=typ["ligne"] + 1,
                       signature="struct DeriveeDEssai : " + typ["nom"],
                       bases=[{"type": typ["qualifie"], "acces": "public", "virtuelle": False}])
        mut["api"]["symboles"].append(derivee)
        code, out, site = generer(tmp, mut, docs)
        p = lire(site, page_type)
        avec = "DeriveeDEssai" in p and re.search(r"<text[^>]*>DeriveeDEssai</text>", p) is not None
        cas("hiérarchie : une classe dérivée ajoutée apparaît sous sa base (texte et diagramme)", code == 0 and avec)
        # (13/12/2026) l'arbre de gauche de la version suit la référence : la classe neuve y a son entrée
        arbre_01 = "fr/nkentseu/0.1/arbre.js"
        cas("arbre : la classe ajoutée a son entrée dans l'arbre de sa version",
            '"n":"DeriveeDEssai"' in lire(site, arbre_01) and '"n":"DeriveeDEssai"' not in lire(site, "fr/nkentseu/dev/arbre.js"))
        mut["api"]["symboles"].remove(derivee)
        code, out, site = generer(tmp, mut, docs)
        cas("hiérarchie : retirée, elle disparaît de l'arbre", "DeriveeDEssai" not in lire(site, page_type))
        cas("arbre : retirée, son entrée disparaît de l'arbre de gauche", '"n":"DeriveeDEssai"' not in lire(site, arbre_01))

        # 2. dépendances
        mut = copy.deepcopy(base)
        mut["graphe"]["projets"][MOD]["depend_de"] = sorted(set(mut["graphe"]["projets"][MOD]["depend_de"]) | {"NKCore"})
        code, out, site = generer(tmp, mut, docs)
        p = lire(site, PAGE_MOD)
        avant = re.search(r"(Dépend de : )(.*?)\.", page_mod0)
        apres = re.search(r"(Dépend de : )(.*?)\.", p)
        cas("dépendances : une dépendance ajoutée apparaît (texte)",
            avant and "NKCore" not in avant.group(2) and apres and "NKCore" in apres.group(2))
        cas("dépendances : et dans le diagramme (une boîte et une flèche de plus)",
            p.count('class="arete"') == page_mod0.count('class="arete"') + 1)

        # 3. couches
        mut = copy.deepcopy(base)
        mut["graphe"]["projets"]["NKCore"]["depend_de"] = sorted(set(mut["graphe"]["projets"]["NKCore"]["depend_de"]) | {"NKLogger"})
        code, out, site = generer(tmp, mut, docs)
        p = lire(site, ACCUEIL)
        cas("couches : Foundation qui dépend de System déclenche l'alerte « À REVOIR »",
            "À REVOIR" not in accueil0 and "À REVOIR" in p and "Foundation&gt;System" in p)

        # 4. jauge
        mut = copy.deepcopy(base)
        s0 = next(s for s in mut["api"]["symboles"] if (s.get("doc") or {}).get("brief") and s["nature"] != "champ")
        s0["doc"]["brief"] = ""
        code, out, site = generer(tmp, mut, docs)
        n0 = re.search(r"(\d+) / (\d+) \(", page_mod0)
        n1 = re.search(r"(\d+) / (\d+) \(", lire(site, PAGE_MOD))
        cas("jauge : un @brief retiré fait baisser la couverture",
            n0 and n1 and int(n1.group(1)) == int(n0.group(1)) - 1, f"{n0 and n0.group(0)} puis {n1 and n1.group(0)}")

        # 5 et 6. manuel
        page = docs / "site" / "fr" / "nkentseu" / "manuel" / "foundation" / "nkplatform.md"
        texte = page.read_text(encoding="utf-8")
        page.write_text(texte + "\n\nVoir [[NkFonctionQuiNExistePas]].\n", encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("manuel : un nom inexistant est une erreur de construction", code != 0 and "NkFonctionQuiNExistePas" in out)
        page.write_text(texte + "\n\n```cpp\nint x = 0;\n```\n", encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("manuel : un bloc cpp sans fichier est une erreur", code != 0 and "sans fichier" in out)
        page.write_text(texte + "\n\n```cpp fragment\nint x = 0;\n```\n", encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("manuel : un « cpp fragment » passe, marqué non compilé", code == 0 and "fragment, non compilé" in lire(site, "fr/nkentseu/0.1/manuel/foundation/nkplatform/index.html"))
        page.write_text(texte, encoding="utf-8")

        # 7. version
        mut = copy.deepcopy(base)
        ex = next(x for x in mut["exemples"]["exemples"] if x["nom"] == "variables_environnement")
        ex["code"] = ex["code"].replace("env::GetEnvVar(\"PATH\")", "env::GetEnvVar(\"PATH\"); env::SetEnvVar(\"A\", \"B\")")
        code, out, site = generer(tmp, mut, docs)
        cas("version : un exemple qui emploie SetEnvVar (absent de 0.1.0-beta.11) est refusé",
            code != 0 and "SetEnvVar" in out and "absent de la version" in out)

        # 9. versions : « versions: dev » garde une page hors de la version publiée (contre-épreuve : sans la clé, elle y est)
        pv = docs / "site" / "fr" / "nkentseu" / "manuel" / "essai-versions.md"
        corps_v = "---\ntitre: Essai\nresume: Une page d'essai du banc.\nordre: 99\n{CLE}---\nUne page sans exemple.\n"
        chemin_dev = "fr/nkentseu/dev/manuel/essai-versions/index.html"
        chemin_stable = "fr/nkentseu/0.1/manuel/essai-versions/index.html"
        pv.write_text(corps_v.replace("{CLE}", "versions: dev\n"), encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("versions : une page « versions: dev » existe en dev et pas dans la version publiée",
            code == 0 and (site / chemin_dev).exists() and not (site / chemin_stable).exists())
        cas("arbre : la page « versions: dev » est dans l'arbre de dev, pas dans celui de la version publiée",
            '"manuel/essai-versions/index.html"' in lire(site, "fr/nkentseu/dev/arbre.js")
            and '"manuel/essai-versions/index.html"' not in lire(site, "fr/nkentseu/0.1/arbre.js"))
        # le menu des versions de la page de dev ne mène pas à une page absente de la stable (il mène à son accueil)
        cas("versions : le menu d'une page de dev mène à l'accueil de la stable, pas à une page absente",
            'href="../../../0.1/index.html"' in lire(site, chemin_dev)
            and 'href="../../../0.1/manuel/essai-versions/index.html"' not in lire(site, chemin_dev))
        pv.write_text(corps_v.replace("{CLE}", ""), encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("versions : sans la clé « versions », la même page est aussi dans la version publiée",
            code == 0 and (site / chemin_stable).exists())
        cas("arbre : sans la clé, elle est aussi dans l'arbre de la version publiée",
            '"manuel/essai-versions/index.html"' in lire(site, "fr/nkentseu/0.1/arbre.js"))
        pv.unlink()

        # 10. descriptions écrites à part et tutoriels (13/12/2026), sur une classe de MOD qui a des membres
        api_m = base["api_main"]
        cl = next(s for s in api_m["symboles"] if not s.get("parent") and s["nature"] in ("classe", "struct")
                  and any(m.get("parent") == s["id"] and m["nom"] for m in api_m["symboles"]))
        m0 = next(m for m in api_m["symboles"] if m.get("parent") == cl["id"] and m["nom"])
        slug = re.sub(r"[^a-z0-9]+", "-", cl["qualifie"].lower()).strip("-")
        page_cl_dev = f"fr/nkentseu/dev/reference/foundation/nkplatform/{slug}/index.html"
        page_cl_01 = f"fr/nkentseu/0.1/reference/foundation/nkplatform/{slug}/index.html"
        mut = copy.deepcopy(base)
        for m in mut["api_main"]["symboles"]:
            if m["id"] == m0["id"] and m.get("ligne") == m0.get("ligne"):
                m.setdefault("doc", {})["brief"] = ""     # ce membre n'a plus de commentaire : il n'est plus décrit
        dref = docs / "reference" / "fr" / MOD
        dref.mkdir(parents=True, exist_ok=True)
        fref = dref / f"{cl['nom']}.md"
        tuto = docs / "site" / "fr" / "nkentseu" / "manuel" / "essai-tuto.md"
        tuto.write_text(f"---\ntitre: Essai des tutoriels\nresume: Une page d'essai du banc.\nordre: 99\n---\nCette page cite `{cl['nom']}`.\n",
                        encoding="utf-8")

        def decrits(site_):
            c = json.loads(lire(site_, "construction.json") or "{}").get("descriptions", {}).get(f"fr/nkentseu/dev/{MOD}", {})
            return c.get("decrits", -1), c.get("total", -1)
        code, out, site = generer(tmp, mut, docs)
        sans = decrits(site)
        fref.write_text(f"---\nclasse: {cl['nom']}\n---\n# {cl['nom']}\n\n<!-- CommentaireDuBanc -->\n\n## Membres\n\n### `{m0['nom']}`\n\nTexteEcritParLeBanc pour ce membre.\n",
                        encoding="utf-8")
        code, out, site = generer(tmp, mut, docs)
        avec = decrits(site)
        cas("descriptions : le texte écrit à part s'affiche sur la page de la classe (dev)",
            code == 0 and "TexteEcritParLeBanc" in lire(site, page_cl_dev), out.strip().splitlines()[-1] if code else "")
        cas("descriptions : et jamais dans l'étiquette publiée (0.1)", "TexteEcritParLeBanc" not in lire(site, page_cl_01))
        cas("descriptions : le titre « # Classe » du fichier n'est pas rendu (un seul <h1> sur la page)",
            lire(site, page_cl_dev).count("<h1") == 1, str(lire(site, page_cl_dev).count("<h1")))
        cas("descriptions : le commentaire HTML du fichier (l'auteur) n'est pas rendu dans la page",
            "CommentaireDuBanc" not in lire(site, page_cl_dev))
        cas("descriptions : le membre redevient « décrit » (le compte monte de un)", avec[0] == sans[0] + 1 and avec[1] == sans[1],
            f"{sans} -> {avec}")
        cas("tutoriels : la page qui cite la classe en code est dans ses « Tutoriels »",
            "essai-tuto/index.html" in lire(site, page_cl_dev) and 'id="sec-tutoriels"' in lire(site, page_cl_dev))
        fref.write_text(f"---\nclasse: {cl['nom']}\n---\n# AutreNomDuBanc\n\n## Membres\n\n### `MembreQuiNExistePas`\n\nTexte.\n", encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("descriptions : un texte pour un membre qui n'existe pas est une erreur de construction",
            code != 0 and "MembreQuiNExistePas" in out
            and any("MembreQuiNExistePas" in x for x in json.loads(lire(site, "construction.json") or "{}").get("descriptions_orphelines", [])))
        cas("descriptions : un titre « # Nom » qui ne nomme pas le fichier est une erreur", code != 0 and "AutreNomDuBanc" in out)
        fref.unlink()
        tuto.unlink()

        # 7. une application (genre « outil », état « dev ») : NKCode (13/12/2026)
        page_app = "fr/nkcode/dev/manuel/installer/index.html"
        accueil_app = "fr/nkcode/dev/index.html"
        code, out, site = generer(tmp, base, docs)
        cas("application : NKCode (état dev) a son accueil et ses pages, sans référence d'API",
            code == 0 and (site / accueil_app).exists() and (site / page_app).exists()
            and not (site / "fr/nkcode/dev/reference").exists(), out.strip().splitlines()[-1] if code else "")
        cas("application : ses pages portent le bandeau « non publiée »", "bandeau-dev" in lire(site, page_app))
        cas("application : le portail la montre toujours « à venir » (aucun lien vers ses pages)",
            "nkcode/dev" not in lire(site, "fr/index.html"))
        sj = docs / "site" / "site.json"
        orig = sj.read_text(encoding="utf-8")
        sj.write_text(orig.replace('"genre": "outil", "etat": "dev"', '"genre": "outil", "etat": "a_venir"'), encoding="utf-8")
        code, out, site = generer(tmp, base, docs)
        cas("application : repassée « à venir », ses pages disparaissent", code == 0 and not (site / page_app).exists())
        sj.write_text(orig, encoding="utf-8")

        # 8. exemples (jenga docs exemples)
        if a.jenga:
            sys.path.insert(0, a.jenga)
        try:
            from Jenga.Commands import DocsExemples
        except Exception as exc:
            cas("exemples : module DocsExemples importable", False, str(exc))
            DocsExemples = None
        if DocsExemples:
            ex_dir = tmp / "exemples"
            shutil.copytree(DOCS / "exemples", ex_dir, copy_function=shutil.copy2)
            r0 = DocsExemples.Lancer(Path(a.racine), ex_dir, "NkDocEx_", "Debug")
            cas("exemples : l'original est vert", r0["ok"] == r0["total"] and r0["total"] > 0, f"{r0['ok']}/{r0['total']}")
            att = next(ex_dir.rglob("ordre_des_octets.attendu"))
            st = att.stat()
            att.write_text(att.read_text(encoding="utf-8").replace("petit-boutiste", "gros-boutiste"), encoding="utf-8")
            os.utime(att, (st.st_atime, st.st_mtime))
            r1 = DocsExemples.Lancer(Path(a.racine), ex_dir, "NkDocEx_", "Debug")
            x1 = next(x for x in r1["exemples"] if x["nom"] == "ordre_des_octets")
            cas("exemples : un attendu changé rend l'exemple rouge", x1["statut"] != "ok", x1["raison"])
            cpp = next(ex_dir.rglob("variables_environnement.cpp"))
            os.utime(cpp, None)   # la source devient plus récente que son exécutable
            r2 = DocsExemples.Lancer(Path(a.racine), ex_dir, "NkDocEx_", "Debug")
            x2 = next(x for x in r2["exemples"] if x["nom"] == "variables_environnement")
            cas("exemples : une source plus récente que son exécutable est refusée", x2["statut"] != "ok" and "plus ancien" in x2["raison"])

    ok = all(resultats)
    print(f"banc_generateur : {'VERT' if ok else 'ROUGE'} ({sum(resultats)}/{len(resultats)} cas conformes)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
