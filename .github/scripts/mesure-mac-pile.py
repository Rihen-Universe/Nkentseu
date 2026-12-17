# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# mesure-mac-pile.py (17/12/2026) : lit la sortie de « sample <pid> » (macOS) et dit OU le fil principal d'une
# application passe son temps : attendre les événements (normal), attendre la carte graphique, calculer dans notre
# code, dormir sur un verrou. Pourquoi : Unkeny est « très lent » sur un Mac et le curseur y tourne (17/12, Rodolf) ;
# le curseur qui tourne veut dire que le fil principal ne lit plus les événements depuis plus de 2 s.
#
# ⚠️ CE QUI SORT : l'artefact d'un dépôt public est public. Les éditeurs d'Unkeny sont PRIVÉS : un nom de fonction
# ne sort que s'il est fait de mots qui figurent DÉJÀ dans les fichiers suivis du superprojet public (git ls-files ;
# les sous-modules n'y sont que des pointeurs). Sinon il devient « [privé] ». Les chemins, les adresses, les numéros
# de ligne et la section « Binary Images » ne sortent jamais.
#
# Usage : python3 mesure-mac-pile.py <fichier.sample> <racine du superprojet> <nom du binaire>
# =============================================================================
import os
import re
import subprocess
import sys

EXTS = ('.h', '.hpp', '.inl', '.c', '.cpp', '.cc', '.m', '.mm')
MOT = re.compile(r'[A-Za-z_][A-Za-z_0-9]*')
LIGNE = re.compile(r'^(?P<pre>[ +!:|]*)(?P<n>\d+)\s+(?P<reste>.*)$')
CADRE = re.compile(r'^(?P<sym>.*?)\s+\(in (?P<bin>[^)]+)\)')
GPU = re.compile(r'Metal|MTL|CAMetal|IOGPU|IOAccel|AGX|GLEngine|OpenGL|CGLFlush|CGLSet|glFinish|glFlush|nextDrawable|'
                 r'presentDrawable|MoltenVK|vkQueue|vkAcquire|vkWait|ParavirtualizedGraphics|AppleParavirt')
ATTENTE = re.compile(r'mach_msg|__psynch|semaphore_wait|__semwait|nanosleep|usleep|__ulock_wait|kevent|__select|poll$')


def mots_publics(racine):
    sortie = subprocess.run(['git', '-C', racine, 'ls-files', '-z'], capture_output=True, check=True).stdout
    mots = set()
    for chemin in sortie.split(b'\0'):
        if not chemin:
            continue
        c = chemin.decode('utf-8', 'replace')
        if not c.endswith(EXTS):
            continue
        p = os.path.join(racine, c)
        if not os.path.isfile(p):
            continue  # un sous-module (pointeur) ou un fichier absent
        try:
            with open(p, 'r', encoding='utf-8', errors='replace') as f:
                mots.update(MOT.findall(f.read()))
        except OSError:
            pass
    return mots


def systeme(binaire):
    # Un binaire du système porte un nom de bibliothèque connue ; le nôtre est donné sur la ligne de commande.
    return binaire.endswith('.dylib') or binaire in ('AppKit', 'Foundation', 'CoreFoundation', 'HIToolbox', 'Metal',
                                                     'QuartzCore', 'CoreGraphics', 'SkyLight', 'dyld', 'IOKit',
                                                     'libdispatch.dylib', 'OpenGL', 'GLEngine', 'CoreVideo',
                                                     'IOGPU', 'IOSurface', 'AGXMetalG13X', 'MetalTools') \
        or binaire.startswith(('AGX', 'AppleParavirt', 'libGL', 'GPU'))


def nettoyer(sym, binaire, nous, publics):
    sym = re.sub(r'\s*\+\s*\d+\s*$', '', sym.strip())
    if binaire == nous or not systeme(binaire):
        if binaire != nous and binaire not in ('???',):
            # une bibliothèque qui n'est ni du système ni la nôtre (MoltenVK, une .dylib à nous) : son nom suffit
            pass
        mots = MOT.findall(sym)
        if mots and not all(m in publics for m in mots):
            return '[prive]'
    return sym


def lire(fichier):
    with open(fichier, 'r', encoding='utf-8', errors='replace') as f:
        return f.read().splitlines()


def arbre_principal(lignes):
    """Rend la liste (profondeur, n, sym, bin) du fil principal, dans l'ordre du « Call graph »."""
    dans, fil, noeuds, base = False, False, [], None
    for l in lignes:
        if l.startswith('Call graph:'):
            dans = True
            continue
        if not dans:
            continue
        if l.startswith('Total number in stack') or l.startswith('Sort by top of stack') or l.startswith('Binary Images'):
            break
        m = LIGNE.match(l)
        if not m:
            continue
        pre, n, reste = m.group('pre'), int(m.group('n')), m.group('reste')
        if reste.startswith('Thread_'):
            if fil:
                break  # le fil principal est fini
            fil = ('main-thread' in reste) or base is None
            base = len(pre)
            if fil:
                noeuds.append((0, n, 'FIL PRINCIPAL', ''))
            continue
        if not fil:
            continue
        c = CADRE.match(reste)
        sym, binaire = (c.group('sym'), c.group('bin')) if c else (reste.split('  ')[0], '???')
        noeuds.append((len(pre) - base, n, sym, binaire))
    return noeuds


def propres(noeuds):
    """Ajoute à chaque noeud son temps PROPRE (n moins la somme de ses enfants directs) et la liste de ses ancêtres."""
    # Une seule passe : la pile garde les indices des ancêtres ; chaque noeud ajoute son compte à son parent direct.
    enfants = [0] * len(noeuds)
    ancetres_de = []
    pile = []
    for i, (prof, n, sym, binaire) in enumerate(noeuds):
        while pile and noeuds[pile[-1]][0] >= prof:
            pile.pop()
        if pile:
            enfants[pile[-1]] += n
        ancetres_de.append([(noeuds[k][2], noeuds[k][3]) for k in pile])
        pile.append(i)
    return [(prof, n, max(0, n - enfants[i]), sym, binaire, ancetres_de[i])
            for i, (prof, n, sym, binaire) in enumerate(noeuds)]


def categorie(sym, binaire, ancetres, nous):
    # (17/12, run 50086998948) Toute l'application tournait SOUS un nextEventMatchingMask (celui de [NSApp run]) :
    # « attendre les evenements » n'est vrai que si AUCUN cadre de notre code ne se trouve sous le DERNIER d'entre eux.
    noms = [a[0] for a in ancetres]
    chemin = ' '.join(noms + [sym])
    dernier_evt = max([i for i, a in enumerate(noms) if 'nextEventMatchingMask' in a] or [-1])
    dernier_nous = max([i for i, a in enumerate(ancetres) if a[1] == nous] or [-1])
    if 'NkChrono::Sleep' in chemin:
        return 'dormir entre deux images (cadence plafonnee)'
    if dernier_evt > dernier_nous and ATTENTE.search(sym):
        return 'attendre les evenements (normal, l\'application est libre)'
    if GPU.search(chemin) or GPU.search(binaire):
        return 'carte graphique, presentation de l\'image'
    if ATTENTE.search(sym):
        return 'attendre un verrou ou dormir (hors evenements)'
    if binaire == nous:
        return 'calcul dans notre code'
    return 'systeme, autre'


def main():
    if len(sys.argv) != 4:
        print('usage : mesure-mac-pile.py <fichier.sample> <racine> <binaire>')
        return 2
    fichier, racine, nous = sys.argv[1:4]
    publics = mots_publics(racine)
    noeuds = arbre_principal(lire(fichier))
    if not noeuds:
        print('aucun fil principal lisible dans', os.path.basename(fichier))
        return 1
    total = noeuds[0][1]
    pr = propres(noeuds)
    cats, nos = {}, {}
    for prof, n, propre, sym, binaire, anc in pr[1:]:
        if propre <= 0:
            continue
        k = categorie(sym, binaire, anc, nous)
        cats[k] = cats.get(k, 0) + propre
        if binaire == nous:
            s = nettoyer(sym, binaire, nous, publics)
            nos[s] = nos.get(s, 0) + propre
    print('fil principal : %d echantillons' % total)
    # (17/12) Le dorsal VU dans la pile (les journaux de la version Release n'en disent rien) : noms publics de NKRenderer.
    vus = {}
    for l in lire(fichier):
        for d in re.findall(r'Nk(Metal|OpenGL|Vulkan|Software)[A-Za-z0-9]*Renderer', l):
            vus[d] = vus.get(d, 0) + 1
    print('dorsal vu dans la pile : %s' % (', '.join('%s (%d lignes)' % kv for kv in sorted(vus.items())) or 'aucun'))
    print('== ou passe le temps (temps propre) ==')
    for k, v in sorted(cats.items(), key=lambda x: -x[1]):
        print('%6.1f %%  %s' % (100.0 * v / max(1, total), k))
    print('== notre code, temps propre le plus long ==')
    for k, v in sorted(nos.items(), key=lambda x: -x[1])[:15]:
        print('%6.1f %%  %s' % (100.0 * v / max(1, total), k))
    print('== l\'arbre du fil principal (branches de 2 % ou plus, profondeur 60 au plus) ==')
    for prof, n, propre, sym, binaire, anc in pr[1:]:
        if n * 50 < total or prof > 60:
            continue
        b = binaire if (binaire != nous and systeme(binaire)) else ('nous' if binaire == nous else '[autre]')
        print('%s%5.1f %%  %s  (%s)' % (' ' * min(prof, 60), 100.0 * n / total, nettoyer(sym, binaire, nous, publics), b))
    return 0


if __name__ == '__main__':
    sys.exit(main())
