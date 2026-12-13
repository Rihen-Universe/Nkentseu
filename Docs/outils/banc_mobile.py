# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""banc_mobile : aucune page du site ne doit être plus LARGE qu'un écran de téléphone (360 px).

Rodolf a vu le site sur son téléphone (370 px) : la page se faisait glisser de côté. Ce banc ouvre des pages
représentatives dans Chrome sans tête, dans un cadre de 360 x 800 px, et mesure document.documentElement.scrollWidth
(la largeur réelle du document). Elle doit être inférieure ou égale à 360. Masquer le défaut par overflow-x:hidden sur
body ne passe pas : le banc mesure aussi la largeur de chaque élément visible (aucun ne doit dépasser, hors d'une boîte
qui défile par elle-même).

  py -3 -X utf8 Docs/outils/banc_mobile.py --site <dossier du site> [--contre-epreuve]

--contre-epreuve : le CSS servi est celui SANS le bloc « MOBILE » (entre les deux marques du thème) : le banc doit
alors devenir ROUGE ; s'il reste vert, il ne prouve rien.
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
    # (13/12/2026) le manuel de NKCode : accueil de l'application, tableaux de touches, tableau de fichiers, image
    "fr/nkcode/dev/index.html",
    "fr/nkcode/dev/manuel/installer/index.html",
    "fr/nkcode/dev/manuel/editer/index.html",
    "fr/nkcode/dev/manuel/reglages-et-raccourcis/index.html",
    "en/nkcode/dev/manuel/mettre-a-jour/index.html",
]
MARQUE_DEBUT = "/* MOBILE-DEBUT"
MARQUE_FIN = "/* MOBILE-FIN"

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


def servir(dossier, contre):
    css = CSS.read_text(encoding="utf-8")
    if contre:
        css = css_sans_mobile(css)

    class H(http.server.SimpleHTTPRequestHandler):
        def do_GET(self):
            if self.path.split("?")[0].endswith("/assets/site.css"):
                data = css.encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/css; charset=utf-8")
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--site", required=True)
    ap.add_argument("--contre-epreuve", action="store_true")
    a = ap.parse_args()
    r = mesurer(a.site, a.contre_epreuve)
    if r is None:
        return 2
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
        return 2
    if a.contre_epreuve:
        print("contre-épreuve : " + ("ROUGE comme attendu" if mauvais else "VERT : le banc ne prouve rien"))
        return 0 if mauvais else 1
    print("banc_mobile : " + ("VERT" if not mauvais else f"{mauvais} page(s) trop larges"))
    return 0 if not mauvais else 1


if __name__ == "__main__":
    sys.exit(main())
