# -*- coding: utf-8 -*-
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
import os as _os
OUT = _os.path.normpath(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '..'))

FOND='#121212'; CORPS='#212121'; CTRL='#2B2B2B'; SECT='#262626'
FILET='#33333C'; TXT='#C8CCD4'; TXT2='#8A8A8A'; TXT3='#6A6A6A'
ORANGE='#F79A28'; PETROLE='#0A555F'; ROUGE='#E4443C'
FAM={'exec':'#F79A28','nombre':'#17B2EB','geom':'#C0EB81','texte':'#F2559B',
     'appar':'#D9B6A3','ref':'#81EBEB','quel':'#9AA3AD'}
CAT={'surface':'#2a6b6b','texture':'#8a6b2a','outil':'#4a6b8a','entree':'#0A555F',
     'flot':'#8a5a2a','variable':'#6b4a8a','sortie':'#F79A28','erreur':'#8a3a30'}
# == LA CONVENTION DES PRISES ET DU FILET D EXECUTION ================================
# Toutes ces valeurs viennent d'UNE mesure : le noeud de reference de Rodolf
# dans editeur_nodal.sketch, ramene a l'echelle d'etude des planches
# (2,1 x l'echelle 1 de l'editeur, soit 0,3474 x le dessin de Rodolf).
#
#   ce que Rodolf dessine        ce qu'on trace ici
#   en-tete            126,64    21   (echelle 1 -- PAS exagere)
#   prise de donnee    17,27 x 63,32  ->  6 x 22
#   prise d'execution  44,43 x 51,83  ->  15,5 x 18
#   filet d'execution  11,00          ->  3,8
#
# ⚠️ CES TROIS-LA ETAIENT FAUSSES ICI, et les six planches qui passent par
# ce fichier les contredisaient donc toutes. La planche 01 avait ete corrigee
# seule le 23/08, avec ses propres symboles : la REFERENCE contredisait les
# six autres. Une etude qui se contredit ne permet pas de decider, et decider
# est la seule chose pour laquelle ces planches existent.
PW, PH = 6, 22          # prise de DONNEE : ratio 1:3,67, moitie de l en-tete
PXW, PXH = 15.5, 18     # prise d'EXECUTION : PAS la moitie -- 0,409
PXD = 3.7               # ... dont 3,7 DEHORS ; les 11,8 restants sont DEDANS
FILET_EXEC = 3.8        # filet d'execution sous l en-tete (2,5 avant)
# ⚠️ FILET (sans suffixe, ligne 6) est une COULEUR -- le bord du noeud.
# Nommer celui-ci FILET tout court l ecrasait : chaque noeud recevait
# stroke="3.8", et p02/p05 qui font stroke=FILET aussi. Le SVG serait
# sorti VALIDE, avec des bords invisibles. Deux sens pour un nom, dans un
# fichier ou l un est une couleur et l autre une epaisseur.

def head(w,h,titre,sous):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" '
      'font-family="Segoe UI, Inter, sans-serif">\n<defs>\n'
                        '<linearGradient id="rampe" x1="0" x2="1"><stop offset="0%%" stop-color="#0A555F"/>'
      '<stop offset="45%%" stop-color="#3aa0a8"/><stop offset="75%%" stop-color="#F79A28"/>'
      '<stop offset="100%%" stop-color="#ffe9c2"/></linearGradient>\n'
      '<linearGradient id="ciel" x1="0" y1="0" x2="0" y2="1"><stop offset="0%%" stop-color="#2b4a7a"/>'
      '<stop offset="55%%" stop-color="#d99a5a"/><stop offset="100%%" stop-color="#141414"/></linearGradient>\n'
      '<radialGradient id="sphere" cx="0.35" cy="0.30" r="0.75">'
      '<stop offset="0%%" stop-color="#e8d8c0"/><stop offset="55%%" stop-color="#b07a4a"/>'
      '<stop offset="100%%" stop-color="#2a1a12"/></radialGradient>\n'
                  '</defs>\n'
      '<rect width="%d" height="%d" fill="'+FOND+'"/>\n')%(w,h,w,h,w,h) \
      + tt(34,40,titre,'#E8E8EE',21,'600') + tt(34,62,sous,TXT2,12.5)

# == CE QUE LUNACY SAIT LIRE ==============================================
# Rodolf importe ces SVG DIRECTEMENT dans Lunacy : le SVG est le livrable.
# Lunacy lit mal deux choses, et on ne les debogue pas -- on les EVITE :
#   - les FILTRES (feDropShadow, feTurbulence) ;
#   - les REMPLISSAGES A MOTIF (<pattern>), souvent importes VIDES.
#
# ⚠️ Les deux ne se traitent pas pareil, et c est tout le raisonnement :
#   - l OMBRE PORTEE ne porte AUCUNE decision. Personne ne tranchera quoi que
#     ce soit sur une ombre -> on la RETIRE. Le filet de 1 px du corps suffit
#     a detacher un noeud du fond, et il est deja specifie (§ 1).
#   - LES MOTIFS, eux, PORTENT une decision : ils distinguent l inconnu (la
#     hachure) de la transparence (le damier) du procedural (le bruit). On
#     garde donc le SENS et on change le MOYEN : des formes explicites, que
#     Lunacy sait lire, au lieu d un <pattern> qu il vide.
#
# 📌 La grille de fond est le seul motif qu on ne remplace PAS par des formes :
# 6 640 cercles par planche la rendraient inutilisable a l edition. Elle etait
# de la DECORATION sur les huit planches -- le fond devient plat, et la regle
# « la grille est faite de POINTS, pas de lignes » se montre la ou elle se
# decide : un specimen explicite, borne, sur la planche 07.


def pointilles(x, y, w, h, pas=22, r=1, coul='#2b2b33'):
    """La grille du canevas, en points EXPLICITES -- pas un <pattern>."""
    o = []
    i = x + 1.5
    while i < x + w:
        j = y + 1.5
        while j < y + h:
            o.append('<circle cx="%s" cy="%s" r="%s" fill="%s"/>' % (i, j, r, coul))
            j += pas
        i += pas
    return groupe(''.join(o), 'grille')


def damier(x, y, w, h, cel=8, a='#3a3a3a', b='#565656'):
    """Le damier de TRANSPARENCE, en carres explicites.

    On pose l aplat sombre puis SEULEMENT les cases claires : moitie moins de
    formes pour le meme dessin. Les cases de bord sont rognees a la main --
    un clipPath serait un second element que Lunacy lit mal.
    """
    o = ['<rect x="%s" y="%s" width="%s" height="%s" fill="%s"/>' % (x, y, w, h, a)]
    for i in range(int(w // cel) + 1):
        for j in range(int(h // cel) + 1):
            if (i + j) % 2:
                continue
            cx, cy = x + i * cel, y + j * cel
            cw, ch = min(cel, x + w - cx), min(cel, y + h - cy)
            if cw <= 0 or ch <= 0:
                continue
            o.append('<rect x="%s" y="%s" width="%s" height="%s" fill="%s"/>'
                     % (cx, cy, cw, ch, b))
    return groupe(''.join(o), 'damier')


def hachures(x, y, w, h, pas=8, coul='#3A3A44', ep=3.4, op=0.55, fond='#2A2A30'):
    """La hachure de l INCONNU, en traits obliques explicites.

    Les segments sont rognes ANALYTIQUEMENT sur le rectangle (une diagonale a
    45 degres verifie px + py = c), donc SANS clipPath : un clipPath aurait
    ete le second element que Lunacy lit mal, apres le motif qu il remplace.
    """
    o = []
    if fond:
        o.append('<rect x="%s" y="%s" width="%s" height="%s" fill="%s"/>'
                 % (x, y, w, h, fond))
    c = x + y
    while c <= x + w + y + h:
        x1 = max(x, c - (y + h))
        x2 = min(x + w, c - y)
        if x2 > x1:
            o.append('<line x1="%s" y1="%s" x2="%s" y2="%s" stroke="%s" '
                     'stroke-width="%s" opacity="%s"/>'
                     % (round(x1, 2), round(c - x1, 2), round(x2, 2),
                        round(c - x2, 2), coul, ep, op))
        c += pas
    return groupe(''.join(o), 'hachures')


def grain(x, y, w, h, cel=10, teinte=None):
    """Le bruit PROCEDURAL, en cellules explicites au lieu de feTurbulence.

    Le tirage est DETERMINISTE (une fonction du couple d indices) : deux
    executions donnent le meme dessin. Un tirage aleatoire ferait bouger un
    PNG a chaque regeneration sans qu aucune decision ait change, et le
    garde-fou d empreinte hurlerait pour rien.
    """
    o = ['<rect x="%s" y="%s" width="%s" height="%s" fill="#111"/>' % (x, y, w, h)]
    for i in range(int(w // cel) + 1):
        for j in range(int(h // cel) + 1):
            v = ((i * 73856093) ^ (j * 19349663)) >> 4
            g = 40 + (v % 140)
            cx, cy = x + i * cel, y + j * cel
            cw, ch = min(cel, x + w - cx), min(cel, y + h - cy)
            if cw <= 0 or ch <= 0:
                continue
            o.append('<rect x="%s" y="%s" width="%s" height="%s" fill="#%02x%02x%02x"/>'
                     % (cx, cy, cw, ch, g, g, g))
    if teinte:
        o.append('<rect x="%s" y="%s" width="%s" height="%s" fill="%s" opacity="0.30"/>'
                 % (x, y, w, h, teinte))
    return groupe(''.join(o), 'grain')


def esc(s):
    return s.replace('&','&amp;').replace('<','&lt;').replace('>','&gt;')

def tt(x,y,s,fill=TXT,size=11.5,w=None,anchor=None,op=None):
    a=' text-anchor="%s"'%anchor if anchor else ''
    b=' font-weight="%s"'%w if w else ''
    o=' opacity="%s"'%op if op else ''
    return '<text x="%s" y="%s" fill="%s" font-size="%s"%s%s%s>%s</text>\n'%(x,y,fill,size,b,a,o,esc(s))

def titre_bloc(x,y,s):
    # p02 n'a pas de lab() : c'est SON ouverture de panneau.
    return panneau(s) + tt(x,y,s,ORANGE,13,'600')

def prise(x,y,coul,plein=True,exec_=False,forme='simple',sortie=False):
    """x est TOUJOURS le bord du noeud, jamais le centre de la prise.

    C'est la seule ancre qui rende un decalage visible a la lecture : on ecrit
    la coordonnee qu'on connait, pas « le bord moins la moitie de la largeur »,
    qu on recalcule faux. La v3 de la planche 01 a paye exactement ca.

    ⚠️ LES DEUX FAMILLES NE SE POSENT PAS PAREIL, et c est VOULU (§ 3.1) :
      - DONNEE    : entierement DEHORS, collee au bord ;
      - EXECUTION : a CHEVAL -- 3,7 dehors, 11,8 dedans, parce que « les
        prises d instruction doivent bien se marier au noeud ».
    Ce fichier posait les DEUX a cheval sur PW/2 : la donnee etait donc fausse
    partout, et le dehors/dedans de l execution ne voulait rien dire.
    """
    px,py=(x if sortie else x-PW),y-PH/2.0
    if exec_:
        # dehors = a gauche pour une entree, a droite pour une sortie ;
        # la pointe regarde vers la droite dans les deux cas.
        xe = x - (PXW - PXD) if sortie else x - PXD
        ye = y - PXH/2.0
        d='M%s %sh%sl%s %sl%s %sh%sz'%(xe,ye,PXW*0.58,PXW*0.42,PXH/2.0,-PXW*0.42,PXH/2.0,-PXW*0.58)
        f=coul if plein else 'none'
        return '<path d="%s" fill="%s" stroke="%s" stroke-width="1.6"/>\n'%(d,f,coul)
    f=coul if plein else CORPS
    s=''
    if forme=='simple':
        s='<rect x="%s" y="%s" width="%s" height="%s" rx="2" fill="%s" stroke="%s" stroke-width="1.6"/>\n'%(px,py,PW,PH,f,coul)
    elif forme=='tableau':
        seg=(PH-4)/3.0
        for i in range(3):
            s+='<rect x="%s" y="%s" width="%s" height="%s" rx="1.5" fill="%s" stroke="%s" stroke-width="1.3"/>\n'%(px,py+i*(seg+2),PW,seg,f,coul)
    elif forme=='dico':
        seg=(PH-4)/3.0; hw=(PW-1.6)/2.0
        for i in range(3):
            yy=py+i*(seg+2)
            s+='<rect x="%s" y="%s" width="%s" height="%s" rx="1" fill="%s" stroke="%s" stroke-width="1.2"/>\n'%(px,yy,hw,seg,f,coul)
            s+='<rect x="%s" y="%s" width="%s" height="%s" rx="1" fill="%s" stroke="%s" stroke-width="1.2"/>\n'%(px+hw+1.6,yy,hw,seg,f,coul)
    elif forme=='relais':
        # centre sur le bord, expres : un relais n a ni dedans ni dehors
        s='<rect x="%s" y="%s" width="%s" height="%s" rx="2" fill="%s" stroke="%s" stroke-width="1.6"/>\n'%(x-8,y-8,16,16,f,coul)
    elif forme=='tiret':
        s='<rect x="%s" y="%s" width="%s" height="%s" rx="2" fill="none" stroke="%s" stroke-width="1.6" stroke-dasharray="3 2.5"/>\n'%(px,py,PW,PH,coul)
    return s

def pastille(x,y,coul,glyphe):
    return ('<rect x="%s" y="%s" width="30" height="15" rx="2" fill="%s" opacity="0.22"/>\n'%(x,y-7.5,coul)
            + tt(x+15,y+4,glyphe,coul,8.5,'600','middle'))

def noeud(x,y,w,rows,titre,sous=None,cat='#4a6b8a',exec_=False,apercu=0,
          selection=None,erreur=None,corps=CORPS,opacite=1.0,inconnu=False,hachure=False,
          etat=None,aide=True,marque=True,filet=None,tete_clair=False,arrondi_debut=False):
    eh=21 if not sous else 30
    hh=eh+4+apercu+len(rows)*24+(18 if etat else 0)+8
    s='<g id="%s" opacity="%s">\n'%(_id('noeud', slug(titre)), opacite)
    s+='<rect x="%s" y="%s" width="%s" height="%s" fill="%s" stroke="%s" stroke-width="%s"/>\n'%(
        x,y,w,hh,corps,erreur or FILET,1.5 if erreur else 1)
    tete='#2A2A30' if inconnu else cat
    r0=12 if arrondi_debut else 5
    s+='<path d="M%s %sa%s %s 0 0 1 %s -%s h%s a5 5 0 0 1 5 5 v%s H%s z" fill="%s"/>\n'%(
        x,y+r0,r0,r0,r0,r0,w-r0-5,eh-5,x,tete)
    if inconnu:
        s+=hachures(x+1,y+1,w-2,eh-2,pas=6,fond=None,op=0.5)
    if tete_clair:
        s+='<path d="M%s %sa%s %s 0 0 1 %s -%s h%s a5 5 0 0 1 5 5 v%s H%s z" fill="#FFFFFF" opacity="0.15"/>\n'%(
            x,y+r0,r0,r0,r0,r0,w-r0-5,eh-5,x)
    if marque: s+=tt(x+8,y+(15 if not sous else 14),'\u25bc','#F3E9DA',8)
    s+=tt(x+20,y+(15 if not sous else 14),titre,'#EEF2F6',12.5,'600')
    if sous: s+=tt(x+20,y+26,sous,'#EEF2F6',9.5,None,None,0.6)
    if aide: s+=tt(x+w-10,y+(15 if not sous else 14),'?','#9FB4C8',12,None,'end')
    fil = filet if filet else ('#5A5A64' if inconnu else (ORANGE if exec_ else PETROLE))
    if filet=='pointille':
        s+='<rect x="%s" y="%s" width="%s" height="%s" fill="%s" mask="none" opacity="1"/>\n'%(x,y+eh,w,FILET_EXEC,'#2A2A2A')
        s+='<path d="M%s %sH%s" stroke="%s" stroke-width="%s" stroke-dasharray="6 4"/>\n'%(x,y+eh+FILET_EXEC/2.0,x+w,ORANGE,FILET_EXEC)
    else:
        s+='<rect x="%s" y="%s" width="%s" height="%s" fill="%s"/>\n'%(x,y+eh,w,FILET_EXEC,fil)
    if hachure:
        s+=hachures(x+1,y+eh+3,w-2,hh-eh-4,fond=None)
    cy=y+eh+6
    if apercu:
        s+=damier(x+8,cy,w-16,apercu-6)
        s+='<rect x="%s" y="%s" width="%s" height="%s" fill="url(#ciel)" opacity="0.92"/>\n'%(x+8,cy,w-16,apercu-6)
        cy+=apercu
    for r in rows:
        yc=cy+12
        if r.get('section'):
            s+='<rect x="%s" y="%s" width="%s" height="20" fill="%s"/>\n'%(x+1,cy+2,w-2,SECT)
            s+=tt(x+10,yc+4,('\u25be ' if r.get('ouvert') else '\u25b8 ')+r['section'],TXT,11)
            cy+=24; continue
        if r.get('ajout'):
            s+='<rect x="%s" y="%s" width="%s" height="18" rx="2" fill="%s"/>\n'%(x+8,cy+3,w-16,CTRL)
            s+=tt(x+w/2.0,yc+4,r['ajout'],TXT3,10.5,None,'middle'); cy+=24; continue
        if r.get('note') is not None:
            s+=tt(x+10,yc+4,r['note'],r.get('coul',TXT3),r.get('size',10)); cy+=24; continue
        lx=x+12
        if r.get('coul') and not r.get('sortie'):
            s+=prise(x,yc,r['coul'],r.get('plein',False),r.get('exec'),r.get('forme','simple'))
            if r.get('glyphe'): s+=pastille(x+8,yc,r['coul'],r['glyphe']); lx=x+44
        if r.get('sub'): lx+=16
        if r.get('sortie'):
            s+=prise(x+w,yc,r['coul'],r.get('plein',False),r.get('exec'),r.get('forme','simple'),sortie=True)
            gx=x+w-14
            if r.get('glyphe'): s+=pastille(x+w-42,yc,r['coul'],r['glyphe']); gx=x+w-50
            s+=tt(gx,yc+4,r['lab'],ORANGE if r.get('plein') else TXT,11.5,None,'end')
        else:
            col=ORANGE if r.get('plein') else (TXT3 if r.get('sub') else TXT)
            s+=tt(lx,yc+4,r['lab'],col,11.5)
            if r.get('branchee'): s+=tt(x+w-10,yc+4,'branch\u00e9e',TXT3,10,None,'end')
            elif r.get('ctrl')=='case':
                s+='<rect x="%s" y="%s" width="12" height="12" rx="2" fill="none" stroke="%s" stroke-width="1.5"/>\n'%(x+w-24,yc-6,TXT2)
            elif r.get('ctrl')=='nuancier':
                s+=damier(x+w-48,yc-7,36,14,cel=4)
                s+='<rect x="%s" y="%s" width="36" height="14" fill="%s" stroke="#5a5a64"/>\n'%(x+w-48,yc-7,r.get('val','#7ec8e8'))
            elif r.get('ctrl')=='liste':
                s+='<rect x="%s" y="%s" width="112" height="17" rx="2" fill="%s"/>\n'%(x+w-124,yc-8,CTRL)
                s+=tt(x+w-118,yc+4,r.get('val',''),TXT,10.5)+tt(x+w-18,yc+4,'\u25be',TXT2,9)
            elif r.get('ctrl')=='lecture':
                s+=tt(x+w-12,yc+4,r.get('val',''),TXT3,10.5,None,'end')
            elif r.get('val') is not None:
                s+='<rect x="%s" y="%s" width="92" height="17" rx="2" fill="%s"/>\n'%(x+w-104,yc-8,CTRL)
                s+=tt(x+w-16,yc+4,r['val'],TXT,10.5,None,'end')
        cy+=24
    if etat: s+=tt(x+10,cy+11,etat[0],etat[1] if len(etat)>1 else TXT3,10)
    if selection:
        s+='<rect x="%s" y="%s" width="%s" height="%s" fill="none" stroke="%s" stroke-width="1.8"/>\n'%(x-1.5,y-1.5,w+3,hh+3,selection)
    s+='</g>\n'
    return s,hh

def sphere(x,y,w,h):
    """Une sphere rendue posee sur le damier -- VU sur images (4).

    Elle vivait dans p05.py ; p03 en a eu besoin le 23/08 pour l apercu du
    Principled. La RECOPIER l aurait fait diverger : c est exactement le motif
    que ce depot a paye quatre fois en une nuit. Un seul exemplaire, partage.
    """
    cx,cy = x+w/2.0, y+h/2.0
    r = min(w,h)/2.0-4
    o  = damier(x,y,w,h)
    o += '<ellipse cx="%s" cy="%s" rx="%s" ry="%s" fill="#000" opacity="0.35"/>\n'%(cx,y+h-6,r*0.8,4)
    o += '<circle cx="%s" cy="%s" r="%s" fill="url(#sphere)"/>\n'%(cx,cy,r)
    o += '<circle cx="%s" cy="%s" r="%s" fill="#fff" opacity="0.55"/>\n'%(cx-r*0.32,cy-r*0.36,r*0.13)
    return groupe(o, 'apercu_sphere')


def bruit(x,y,w,h,teinte=None):
    """L apercu d un noeud PROCEDURAL : le motif reellement engendre.

    feTurbulence, et pas un degrade : un degrade MENTIRAIT sur ce qu un bruit
    produit. Et l apercu sert justement a regler echelle / detail / octaves --
    trois nombres dont aucun ne se lit. C est le cas ou la vignette sert le plus.
    """
    o  = '<rect x="%s" y="%s" width="%s" height="%s" fill="#111"/>\n'%(x,y,w,h)
    o += grain(x,y,w,h)
    if teinte:
        o += '<rect x="%s" y="%s" width="%s" height="%s" fill="%s" opacity="0.30"/>\n'%(x,y,w,h,teinte)
    return o


def fil(x1,y1,x2,y2,coul,ep=2,style='simple'):
    # Un fil est UN objet pour l'oeil ; les styles 'tableau' et 'dico' en
    # tracent DEUX traits. Sans groupe, Lunacy montrerait deux calques pour
    # un seul fil, et deplacer l'un sans l'autre serait trop facile.
    return groupe(_fil(x1,y1,x2,y2,coul,ep,style), 'fil')


def _fil(x1,y1,x2,y2,coul,ep=2,style='simple'):
    dx=max(40,abs(x2-x1)*0.45)
    d='M%s %sC%s %s %s %s %s %s'%(x1,y1,x1+dx,y1,x2-dx,y2,x2,y2)
    if style=='simple': return '<path d="%s" fill="none" stroke="%s" stroke-width="%s"/>\n'%(d,coul,ep)
    if style=='pointille': return '<path d="%s" fill="none" stroke="%s" stroke-width="%s" stroke-dasharray="5 4"/>\n'%(d,coul,ep)
    if style=='tableau':
        return ('<path d="%s" fill="none" stroke="%s" stroke-width="1.4" transform="translate(0,-1.7)"/>\n'%(d,coul)
               +'<path d="%s" fill="none" stroke="%s" stroke-width="1.4" transform="translate(0,1.7)"/>\n'%(d,coul))
    if style=='dico':
        return ('<path d="%s" fill="none" stroke="%s" stroke-width="1.4" transform="translate(0,-1.7)"/>\n'%(d,coul)
               +'<path d="%s" fill="none" stroke="%s" stroke-width="1.4" stroke-dasharray="3 3" transform="translate(0,1.7)"/>\n'%(d,coul))
    return ''

def cartouche(x,y,w,lignes,titre=None):
    h=17*len(lignes)+(28 if titre else 14)+8
    s='<rect x="%s" y="%s" width="%s" height="%s" rx="4" fill="#1A1A1A" stroke="#2E2E36"/>\n'%(x,y,w,h)
    cy=y+(24 if titre else 22)
    if titre: s+=tt(x+14,cy,titre,ORANGE,12,'600'); cy+=23
    for l in lignes:
        s+=tt(x+14,cy,l,TXT2,10.5); cy+=17
    return groupe(s, 'cartouche', titre or ''),h

POLICE = 'Segoe UI, Inter, sans-serif'


def poser_police(contenu):
    """Pose font-family sur CHAQUE <text> qui n'en a pas.

    p01 ecrit son SVG lui-meme (garde-fou d'empreinte) et ne passe pas par
    ecrire() : il appelle donc cette fonction directement. Sans ca, la
    planche 01 -- la seule qui compte 191 <text> ecrits a la main -- etait
    la SEULE a rester sans police. Mesure : 0 sur 192 apres le premier
    passage, alors que les sept autres etaient a 100 %.
    """
    import re as _re
    return _re.sub(r'<text (?![^>]*font-family)',
                   '<text font-family="%s" ' % POLICE, contenu)


# == LE RANGEMENT POUR LUNACY ============================================
# Rodolf : « ca devrait etre facile de definir des groupes et sous-groupes
# reutilisables, c est comme ca que fonctionne Lunacy. » Un <g> du SVG devient
# un GROUPE a l import, et son id devient le NOM du calque.
#
# 3 318 objets a plat sont ingerables ; les memes dans douze groupes nommes se
# manipulent tres bien, et Rodolf peut REPLIER ce qu il ne travaille pas. C est
# du rangement, pas de la suppression : le rendu ne change pas d un pixel, et
# c est precisement ce qui le PROUVE (voir le commit).
#
# Deux niveaux, et pas un de plus :
#   1. UN GROUPE PAR PANNEAU  -- pose par panneau(), assemble par structurer() ;
#   2. UN GROUPE PAR OBJET COMPOSE -- noeud, fil, cartouche, damier, hachures,
#      grain, pointilles, sphere. Ce sont eux qui portent les centaines de
#      formes ; un damier de 281 rectangles devient UNE ligne repliable.
# Les prises et les pastilles ne sont PAS groupees : trois formes chacune, et
# elles vivent deja dans le groupe de leur noeud.

_COMPTEURS = {}


def _id(prefixe, nom=''):
    """Un identifiant UNIQUE et lisible. Unique parce que deux calques du meme
    nom dans Lunacy sont deux calques qu on ne sait plus distinguer."""
    _COMPTEURS[prefixe] = _COMPTEURS.get(prefixe, 0) + 1
    base = prefixe + ('_' + nom if nom else '')
    return '%s_%02d' % (base, _COMPTEURS[prefixe])


def slug(s):
    """Le libelle affiche -> un nom de calque sobre. Les accents sont RETIRES
    (pas remplaces par un point d interrogation) : un id SVG doit rester
    ascii pour survivre a l import."""
    import unicodedata as _u, re as _re
    s = _u.normalize('NFKD', s)
    s = u''.join(c for c in s if not _u.combining(c))
    s = _re.sub(r'[^A-Za-z0-9]+', '_', s).strip('_').lower()
    return s[:44]


def groupe(contenu, prefixe, nom=''):
    """Enveloppe un objet compose dans un <g> nomme."""
    return '<g id="%s">\n%s</g>\n' % (_id(prefixe, slug(nom) if nom else ''),
                                        contenu)


# Le marqueur de panneau. Il ne DESSINE rien : structurer() le remplace par
# l ouverture d un <g>, et ferme le precedent. On ne peut pas ouvrir le <g>
# directement dans lab(), parce que personne ne sait ou le FERMER -- un panneau
# se termine quand le suivant commence, pas a un appel explicite.
MARQUE = '<!--PANNEAU:%s-->'


def panneau(nom):
    return (MARQUE % slug(nom)) + '\n'


def structurer(contenu):
    """Transforme les marqueurs de panneau en <g> imbriques.

    Ce qui precede le PREMIER marqueur (l en-tete du SVG, les defs, le fond et
    le titre de planche) reste a la racine : ce n est pas un panneau.
    """
    import re as _re
    morceaux = _re.split(r'<!--PANNEAU:([a-z0-9_]*)-->', contenu)
    if len(morceaux) == 1:
        return contenu
    out = [morceaux[0]]
    for i in range(1, len(morceaux), 2):
        nom, corps = morceaux[i], morceaux[i + 1]
        out.append('<g id="panneau_%s">\n%s</g>\n' % (nom, corps))
    return ''.join(out)


def ecrire(nom,contenu):
    # ATTENTION : c est ELLE qui ecrit le </svg> final. Un script de planche qui
    # l ajoute aussi produit un SVG mal forme -- arrive le 23/08 sur p07.
    import io
    # Les demi-caracteres (paires de substitution) ecrits en deux moities dans les
    # scripts de planche sont RECOMBINES ici, pas jetes : les jeter faisait
    # disparaitre les marqueurs (rond rouge des points NON TRANCHES) sans que rien
    # ne le signale -- le fichier sortait valide, juste amute.
    contenu=contenu.encode('utf-16','surrogatepass').decode('utf-16','replace')
    contenu=u''.join(ch for ch in contenu if not (0xD800<=ord(ch)<=0xDFFF))
    # LA POLICE EST POSEE SUR CHAQUE <text>, PAS SEULEMENT SUR LA RACINE.
    # Un navigateur fait HERITER font-family depuis <svg> ; Lunacy, ou Rodolf
    # importe ces SVG directement, ne le fait pas de facon fiable et retombe
    # sur sa police par defaut -- ce qui change la largeur de CHAQUE texte et
    # decale tout ce qui a ete cale au pixel. Le SVG etant le livrable, on ne
    # peut pas dependre de l'heritage.
    # Le geste est ici, en UN endroit, plutot que sur les ~450 appels a tt()
    # et les 191 <text> ecrits a la main dans p01.
    # PREUVE : les huit PNG doivent rester IDENTIQUES a l'octet apres ce
    # changement -- le navigateur resolvait deja la meme police par heritage.
    # Si un PNG bouge, c'est que la police posee n'est pas celle qui servait.
    contenu=poser_police(contenu)
    contenu=structurer(contenu)
    with io.open(OUT+'/'+nom,'w',encoding='utf-8') as f:
        f.write(contenu+'</svg>\n')
    print('ecrit', nom)


def rendre(nom, w, h, mini=80000):
    """Rend le SVG en PNG, et REFUSE les deux pieges qui produisaient un
    fichier valide et faux.

    1. L'URL est construite ABSOLUE et prefixee file:/// . Passe en chemin
       relatif, Edge prend l'argument pour un NOM D'HOTE, echoue en DNS et
       capture SA PROPRE PAGE D'ERREUR : le PNG sort a la bonne taille.
    2. Le poids du PNG est verifie. C'etait le SEUL indice du piege n°1 :
       ~40 Ko pour une page d'erreur, ~200 Ko pour une vraie planche. Un
       controle de taille minimale coute une ligne ; ne pas l'avoir a coute
       une planche rendue trois fois avant qu'on regarde.

    Ne remplace PAS le coup d'oeil : un PNG de bon poids peut dessiner une
    regle a l'envers. Voir la regle en tete du LISEZMOI.
    """

    # PIEGE 3 -- MESURE le 23/08, et il a produit un PNG PARFAITEMENT CONFORME :
    # bon poids, bonnes dimensions, et pourtant le rendu d une PAGE D ERREUR du
    # navigateur (« Extra content at the end of the document »). Un </svg> en
    # double suffit. Les deux controles precedents ne pouvaient pas le voir : la
    # page d erreur du navigateur fait exactement la taille demandee.
    # => valider le XML AVANT d appeler le navigateur. Ne jamais rendre ce qu on
    #    n a pas valide.
    import xml.etree.ElementTree as _E
    _svg = OUT + '/' + nom + '.svg'
    try:
        _E.parse(_svg)
    except Exception as _ex:
        # ET ON SUPPRIME LE PNG PRECEDENT. Le laisser serait pire que de ne rien
        # controler : il est VALIDE, PLAUSIBLE et PERIME -- on regarderait une
        # image d hier en croyant voir le travail d aujourd hui. C est la meme
        # regle que pour le PNG tronque : un controle qui echoue ne laisse
        # aucun artefact derriere lui, meme un artefact qu il n a pas produit.
        _png = OUT + '/' + nom + '.png'
        _vieux = _os.path.exists(_png)
        if _vieux:
            _os.remove(_png)
        raise SystemExit('SVG MAL FORME, rien n a ete rendu%s : %s.svg -- %s'
                         % (' (PNG perime supprime)' if _vieux else '', nom, _ex))

    import os, subprocess
    svg = os.path.join(OUT, nom + '.svg')
    png = os.path.join(OUT, nom + '.png')
    if not os.path.isfile(svg):
        raise IOError('SVG absent : ' + svg)
    url = 'file:///' + os.path.abspath(svg).replace(chr(92), '/')
    exe = r'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'
    subprocess.run([exe, '--headless=new', '--disable-gpu',
                    '--screenshot=' + png,
                    '--window-size=%d,%d' % (w, h),
                    '--allow-file-access-from-files', url],
                   check=False, capture_output=True)
    if not os.path.isfile(png):
        raise IOError('aucun PNG produit : ' + png)
    taille = os.path.getsize(png)
    if taille < mini:
        raise IOError(
            'PNG SUSPECT : %d octets (< %d). Edge a probablement capture sa '
            'page d erreur au lieu de la planche. Verifier l URL.' % (taille, mini))
    # 3. Les DIMENSIONS du PNG sont comparees au viewBox du SVG. Piege
    #    rencontre le 22/08 : le cartouche d une planche a grandi, le SVG est
    #    passe a 1735 de haut, et la fenetre de capture valait toujours 1580 --
    #    le bas etait coupe NET, sans erreur, avec un poids parfaitement
    #    plausible. Une valeur de fenetre figee dans une note ne protege de
    #    rien ; seule une comparaison le fait.
    import re, struct, io
    tete = io.open(svg, encoding='utf-8').read(400)
    vb = re.search(r'viewBox="0 0 (\d+) (\d+)"', tete)
    if vb:
        attendu = (int(vb.group(1)), int(vb.group(2)))
        d = open(png, 'rb').read(33)
        reel = struct.unpack('>II', d[16:24])
        if reel != attendu:
            # On SUPPRIME le PNG faux avant de lever. Sinon le controle detecte
            # -- et laisse quand meme sur le disque un fichier tronque qui a
            # l air normal. Mesure le 23/08 : un test du garde-fou lui-meme
            # avait laisse planche_04_etats.png a 1780x1100 pendant une heure.
            # Un controle qui echoue ne doit pas laisser d artefact derriere lui.
            os.remove(png)
            raise IOError(
                'PNG TRONQUE (et supprime) : %dx%d rendu pour un viewBox de '
                '%dx%d. Passer --window-size=%d,%d.'
                % (reel[0], reel[1], attendu[0], attendu[1], attendu[0], attendu[1]))
        print('rendu %s.png (%d octets, %dx%d = viewBox)'
              % (nom, taille, reel[0], reel[1]))
    else:
        print('rendu %s.png (%d octets, viewBox illisible)' % (nom, taille))
    return png
