# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""banc_mobile : aucune page du site ne doit être plus LARGE qu'un écran de téléphone (360 px).

Rodolf a vu le site sur son téléphone (370 px) : la page se faisait glisser de côté. Ce banc ouvre des pages
représentatives dans Chrome sans tête, dans un cadre de 360 x 800 px, et mesure document.documentElement.scrollWidth
(la largeur réelle du document). Elle doit être inférieure ou égale à 360. Masquer le défaut par overflow-x:hidden sur
body ne passe pas : le banc mesure aussi la largeur de chaque élément visible (aucun ne doit dépasser, hors d'une boîte
qui défile par elle-même).

  py -3 -X utf8 Docs/outils/banc_mobile.py --site <dossier du site> [--contre-epreuve]

(13/12/2026) L'arbre de gauche, sur les pages qui le portent : le script l'a construit (data-construit), la page
courante y est en surbrillance dans une branche ouverte ; sur téléphone l'arbre est caché, le bouton du menu est
visible, et la case du tiroir cochée l'ouvre DANS l'écran sans élargir la page. Hors contre-épreuve, une page est aussi
ouverte en file:// (sans serveur) : l'arbre doit s'y construire.

--contre-epreuve : trois variantes servies, chacune doit rendre le banc ROUGE (sinon il ne prouve rien) : le CSS SANS
le bloc « MOBILE » ; le CSS sans le bloc « ARBRE » (le tiroir) ; site.js sans le bloc « ARBRE » (le constructeur).
Aucune fenêtre visible, aucun son, réseau sur 127.0.0.1 seulement, profil Chrome jetable.
"""
import argparse
import functools
import http.server
import json
import re
import shutil
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

LARGEUR = 360
RACINE = Path(__file__).resolve().parent.parent
CSS = RACINE / "theme" / "site.css"
CHROME = [r"C:\Program Files\Google\Chrome\Application\chrome.exe",
          r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"]
# Des pages représentatives : accueil, version, manuel, référence d'un module, page de classe, exemples, anglais.
PAGES = [
    "fr/index.html",
    "fr/nkentseu/0.1/index.html",
    "fr/nkentseu/dev/index.html",
    "fr/nkentseu/dev/manuel/foundation/nkmemory/index.html",
    "fr/nkentseu/dev/reference/foundation/nkmemory/index.html",
    "fr/nkentseu/dev/reference/foundation/nkmemory/nkallocator-h/index.html",
    "fr/nkentseu/dev/guides/exemples-nkmemory/index.html",
    "fr/nkentseu/0.1/manuel/foundation/nkplatform/index.html",
    "en/nkentseu/dev/manuel/foundation/nkmemory/index.html",
    # (13/12/2026) l'arbre complet : un index d'espace (sections) et une page de classe (branche profonde)
    "fr/nkentseu/dev/manuel/index.html",
    "fr/nkentseu/dev/reference/foundation/nkcontainers/nkentseu-nkvector/index.html",
    # (13/12/2026) le manuel de NKCode : accueil de l'application, tableaux de touches, tableau de fichiers, image
    "fr/nkcode/dev/index.html",
    "fr/nkcode/dev/manuel/installer/index.html",
    "fr/nkcode/dev/manuel/editer/index.html",
    "fr/nkcode/dev/manuel/reglages-et-raccourcis/index.html",
    "en/nkcode/dev/manuel/mettre-a-jour/index.html",
]
MARQUE_DEBUT = "/* MOBILE-DEBUT"
MARQUE_FIN = "/* MOBILE-FIN"
JS = RACINE / "theme" / "site.js"

HARNAIS = """<!doctype html><meta charset="utf-8"><title>mesure</title><body><pre id="res">attente</pre>
<script>
const pages = %s, L = %d, res = [];
function suite(i) {
  if (i >= pages.length) { document.getElementById('res').textContent = JSON.stringify(res); return; }
  const f = document.createElement('iframe');
  f.style.cssText = 'width:' + L + 'px;height:800px;border:0;position:absolute;left:0;top:0';
  f.src = '/' + pages[i];
  f.onload = () => setTimeout(() => {
    const d = f.contentDocument, e = d.documentElement, bad = [];
    for (const n of d.body.querySelectorAll('*')) {
      const r = n.getBoundingClientRect();
      if (r.width === 0 || r.right <= L + 0.5) continue;
      // un élément dans une boîte qui défile par elle-même ne compte pas
      let p = n.parentElement, dedans = false;
      while (p && p !== d.body) { const o = f.contentWindow.getComputedStyle(p).overflowX; if (o === 'auto' || o === 'scroll') { dedans = true; break; } p = p.parentElement; }
      if (!dedans && f.contentWindow.getComputedStyle(n).position !== 'fixed') bad.push(n.tagName.toLowerCase() + '.' + (n.className || '') + ' ' + Math.round(r.right));
    }
    // le raccourci clavier « Ctrl K » du bouton de recherche n a pas de sens sur téléphone : caché (sinon un « C » coupé)
    const kb = d.querySelector('.entete .btn-recherche .kbds');
    if (kb && f.contentWindow.getComputedStyle(kb).display !== 'none') bad.push('raccourci Ctrl K visible dans entete');
    // (13/12/2026) l'arbre de gauche et son tiroir
    const nav = d.querySelector('nav[data-arbre-site]'), w = f.contentWindow;
    if (nav) {
      const act = nav.querySelector('a[aria-current="page"]');
      if (nav.getAttribute('data-construit') !== '1') bad.push('arbre non construit par le script');
      if (!act) bad.push('arbre : page courante absente');
      else if (act.closest('details:not([open])')) bad.push('arbre : branche courante fermee');
      const btn = d.querySelector('.btn-tiroir');
      if (!btn || w.getComputedStyle(btn).display === 'none') bad.push('tiroir : bouton du menu invisible');
      if (w.getComputedStyle(nav).display !== 'none') bad.push('tiroir : arbre visible avant ouverture');
      const c = d.getElementById('nk-tiroir');
      if (!c) bad.push('tiroir : case absente');
      else {
        c.checked = true;
        const r = nav.getBoundingClientRect();
        if (w.getComputedStyle(nav).display === 'none' || r.width < 200) bad.push('tiroir : ne s ouvre pas');
        else if (r.left < -0.5 || r.right > L + 0.5) bad.push('tiroir : deborde ' + Math.round(r.right));
        if (e.scrollWidth > L) bad.push('tiroir : la page s elargit ' + e.scrollWidth);
        c.checked = false;
      }
    }
    if (e.scrollWidth > L && bad.length === 0) {   // diagnostic : qui élargit ? (tout élément dont la boîte de défilement dépasse)
      for (const n of d.querySelectorAll('*')) { if (n.scrollWidth > L && n.clientWidth <= L) bad.push('défile:' + n.tagName.toLowerCase() + '.' + (n.className || '') + ' ' + n.scrollWidth); }
      for (const n of d.body.querySelectorAll('*')) { const r = n.getBoundingClientRect(); if (r.right > L + 0.5 && r.width > 0) bad.push('hors:' + n.tagName.toLowerCase() + '.' + (n.className || '') + ' ' + Math.round(r.right) + ' ' + f.contentWindow.getComputedStyle(n).position); }
    }
    res.push({page: pages[i], scrollWidth: e.scrollWidth, bodyScroll: d.body.scrollWidth, bad: bad.slice(0, 6), nbad: bad.length});
    f.remove(); suite(i + 1);
  }, 400);
  document.body.appendChild(f);
}
suite(0);
</script>"""


def css_sans_mobile(texte):
    a = texte.find(MARQUE_DEBUT)
    b = texte.find(MARQUE_FIN)
    if a < 0 or b < 0:
        return texte
    fin = texte.find("*/", b) + 2
    return texte[:a] + texte[fin:]


def sans_bloc(texte, debut, fin):
    """Le texte sans le bloc entre la marque `debut` et la fin de la ligne de la marque `fin`."""
    a = texte.find(debut)
    b = texte.find(fin)
    if a < 0 or b < 0:
        return texte
    return texte[:a] + texte[texte.find("\n", b) + 1:]


def servir(dossier, contre):
    """`contre` : None (le thème tel quel), "mobile", "tiroir" (CSS sans le bloc ARBRE) ou "script" (site.js sans le
    bloc ARBRE)."""
    css = CSS.read_text(encoding="utf-8")
    js = JS.read_text(encoding="utf-8")
    if contre == "mobile":
        css = css_sans_mobile(css)
    elif contre == "tiroir":
        css = sans_bloc(css, "/* ARBRE-DEBUT", "/* ARBRE-FIN")
    elif contre == "script":
        js = sans_bloc(js, "// ARBRE-DEBUT", "// ARBRE-FIN")
    fichiers = {"/assets/site.css": (css, "text/css"), "/assets/site.js": (js, "text/javascript")}

    class H(http.server.SimpleHTTPRequestHandler):
        def do_GET(self):
            cle = next((k for k in fichiers if self.path.split("?")[0].endswith(k)), None)
            if cle:
                texte, genre = fichiers[cle]
                data = texte.encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", genre + "; charset=utf-8")
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)
                return
            super().do_GET()

        def log_message(self, *a):
            pass

    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(H, directory=str(dossier)))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv


def mesurer(site, contre):
    chrome = next((c for c in CHROME if Path(c).exists()), None)
    if not chrome:
        print("Chrome introuvable")
        return None
    site = Path(site)
    pages = [p for p in PAGES if (site / p).exists()]
    manquantes = [p for p in PAGES if p not in pages]
    srv = servir(site, contre)
    (site / "__mesure.html").write_text(HARNAIS % (json.dumps(pages), LARGEUR), encoding="utf-8")
    profil = tempfile.mkdtemp(prefix="banc_mobile_")
    try:
        url = f"http://127.0.0.1:{srv.server_address[1]}/__mesure.html"
        sortie = subprocess.run([chrome, "--headless=new", "--disable-gpu", "--mute-audio", "--no-first-run",
                                 f"--user-data-dir={profil}", "--virtual-time-budget=60000", "--dump-dom", url],
                                capture_output=True, text=True, encoding="utf-8", timeout=180).stdout
    finally:
        srv.shutdown()
        (site / "__mesure.html").unlink(missing_ok=True)
        shutil.rmtree(profil, ignore_errors=True)
    m = re.search(r'<pre id="res">(.*?)</pre>', sortie, re.S)
    if not m or m.group(1).strip() == "attente":
        print("mesure illisible")
        return None
    import html
    return json.loads(html.unescape(m.group(1))), manquantes


def fichier_construit(site, chrome):
    """(13/12/2026) La même page ouverte en file:// (sans serveur, comme un site téléchargé) : l'arbre se construit-il ?"""
    page = Path(site).resolve() / "fr/nkentseu/dev/manuel/foundation/nkcore/index.html"
    if not page.exists():
        return None
    profil = tempfile.mkdtemp(prefix="banc_mobile_f_")
    try:
        sortie = subprocess.run([chrome, "--headless=new", "--disable-gpu", "--mute-audio", "--no-first-run",
                                 f"--user-data-dir={profil}", "--virtual-time-budget=10000", "--dump-dom", page.as_uri()],
                                capture_output=True, text=True, encoding="utf-8", timeout=120).stdout
    finally:
        shutil.rmtree(profil, ignore_errors=True)
    return 'data-construit="1"' in sortie and 'aria-current="page"' in sortie


def passe(site, contre):
    """Une passe du banc ; rend le nombre de pages rouges (None si la mesure est impossible)."""
    r = mesurer(site, contre)
    if r is None:
        return None
    res, manquantes = r
    mauvais = 0
    for x in res:
        ok = x["scrollWidth"] <= LARGEUR and x["nbad"] == 0
        mauvais += 0 if ok else 1
        print(("OK    " if ok else "ROUGE ") + f"{x['page']}  scrollWidth={x['scrollWidth']}  éléments qui dépassent={x['nbad']} {x['bad'][:3] if not ok else ''}")
    for p in manquantes:
        print("(page absente du site, ignorée) " + p)
    if not res:
        print("aucune page mesurée")
        return None
    return mauvais


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--site", required=True)
    ap.add_argument("--contre-epreuve", action="store_true")
    a = ap.parse_args()
    if a.contre_epreuve:
        ratees = 0
        for variante in ("mobile", "tiroir", "script"):
            print(f"--- contre-épreuve « {variante} »")
            m = passe(a.site, variante)
            if m is None:
                return 2
            print(f"contre-épreuve {variante} : " + ("ROUGE comme attendu" if m else "VERT : le banc ne prouve rien"))
            ratees += 0 if m else 1
        print("contre-épreuves : " + ("TOUTES ROUGISSENT" if not ratees else f"{ratees} RATÉE(S)"))
        return 0 if not ratees else 1
    mauvais = passe(a.site, None)
    if mauvais is None:
        return 2
    chrome = next((c for c in CHROME if Path(c).exists()), None)
    fc = fichier_construit(a.site, chrome)
    if fc is not None:
        print(("OK    " if fc else "ROUGE ") + "file:// : l'arbre se construit sans serveur")
        mauvais += 0 if fc else 1
    print("banc_mobile : " + ("VERT" if not mauvais else f"{mauvais} page(s) en défaut"))
    return 0 if not mauvais else 1


if __name__ == "__main__":
    sys.exit(main())
