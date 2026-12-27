#!/usr/bin/env bash
# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
# =============================================================================
# Banc de NKPlan.exe (la fenêtre), par sa sonde : aucune fenêtre visible (NK_FENETRE_CACHEE=1), la vraie souris
# n'entre pas (NK_SONDE=1), le dorsal logiciel par défaut (la carte graphique n'est pas prise).
# Usage, depuis la racine Nkentseu : bash Applications/NKPlan/banc/banc_nkplan_app.sh <dossier_de_sortie> [dorsal]
#
# Chaque passe ouvre une COPIE de l'exemple livré (un plan INVENTÉ), posée dans son dossier : Ctrl+S n'écrit jamais
# dans exemples/.
#   1. normale : l'aller-retour du .nkplan redonne les mêmes octets ; les trois réglages (acrotère, hauteur du
#      niveau, côté de la rue) passent ; le plan du niveau, le plan de masse et le volume CHANGENT (empreintes du
#      dessin), les volumes de la maquette aussi ; le plan changé, enregistré puis relu, est le même ;
#      (24/12) LA SOURIS : par les gestes de NK_EVENEMENTS (rejoués dans le processus), le mur x = 14 m du
#      rez-de-chaussée est saisi, glissé et relâché un mètre à l'ouest : le séjour rétrécit, la chambre et l'escalier
#      grandissent, les deux portes posées sur ce mur le suivent, le plan et le volume changent ; puis Ctrl+S enregistre
#      le fichier ouvert, qui relu est le document à l'écran ; 7 captures ;
#   2. contre-épreuve NK_PLAN_APP_MUTATION=reglage_debranche : les portes des réglages ne font rien, le plan et le
#      volume doivent rester IDENTIQUES (et la vérification de la passe 1 doit rougir) ;
#   3. contre-épreuve NK_PLAN_MUTATION=forme_ecrivain_oublie (l'écrivain du cœur oublie les formes) : l'aller-retour
#      et la relecture doivent rougir ;
#   4. (24/12) contre-épreuve NK_PLAN_APP_MUTATION=souris_debranchee : la porte du mur glissé ne fait rien, les
#      pièces restent où elles étaient et la vérification doit rougir ;
#   5. (24/12) contre-épreuve NK_PLAN_APP_MUTATION=enregistrer_debranche : Ctrl+S n'écrit rien, le fichier relu
#      n'est pas le document à l'écran et la vérification doit rougir ;
#   6. (24/12) contre-épreuve NK_PLAN_APP_MUTATION=annuler_debranche : Ctrl+Z ne fait rien, le mur reste glissé et
#      la vérification doit rougir (la passe normale exige le retour du mur à x = 14 m) ;
#   7. (24/12) contre-épreuve NK_PLAN_APP_MUTATION=hauteur_brute : la hauteur des vues prise sans la découpe (le
#      défaut du premier banc : vues d'un million de pixels, plan hors de l'écran) ; « VUES dedans=0 », doit rougir.
#   (24/12, lot 2) la passe normale exige aussi : les règles des pièces vérifiées dès l'ouverture ; le niveau
#      « Jardin » choisi au panneau par la souris de la sonde, le local glissé tout entier (-0,50 m en x, +1 m en y)
#      avec sa porte vers le dehors ; au rez-de-chaussée, l'outil Fenêtre puis un clic sur le mur est de l'escalier
#      (une fenêtre de 1,20 m), l'outil Porte puis un clic sur le mur nord de la chambre (une porte chambre-escalier),
#      l'outil Gomme et un clic sur la nouvelle fenêtre (retirée) ; chaque ligne du panneau visée tient dans sa découpe ;
#      12 captures.
#   8. contre-épreuve NK_PLAN_APP_MUTATION=piece_debranchee : la porte de la pièce glissée ne fait rien, doit rougir ;
#   9. contre-épreuve NK_PLAN_APP_MUTATION=outil_debranche : poser et retirer ne font rien, doit rougir ;
#  10. contre-épreuve NK_PLAN_MUTATION=trou_boite_unique (la règle d'avant : UNE boîte pour tout le niveau) : les
#      règles sont « à revoir » dès l'ouverture, doit rougir.
#   (26/12, lot 7) la passe normale copie aussi un niveau (au-dessus, dans un bâtiment neuf, sur un autre bâtiment) ;
#      contre-épreuves duplication_debranchee, niveaux_non_decales, copie_sans_hauteurs, translation_incomplete.
#   (26/12, lot 8) puis, sur une copie vierge de l'exemple, trace une fenêtre et une porte sur la face d'un mur du volume ;
#      contre-épreuves trace_mur_debranche, cotes_trace_absentes.
#   (27/12, lot 9) puis, sur l'Étage, une fenêtre tracée sur le volume et une posée au clic sur le plan se calent sur l'axe
#      d'une fenêtre du rez-de-chaussée (la fenêtre en colonne) ; contre-épreuve colonne_debranchee.
#   (27/12, lot 10) puis la vue de face d'un mur (ouverte du plan, du volume, du panneau) : fenêtres et porte tracées à plat,
#      les mêmes refus, la colonne, pareil dans le plan et le volume ; contre-épreuves elevation_debranchee,
#      cotes_elevation_absentes, elevation_miroir (et trace_mur_debranche, colonne_debranchee y rougissent aussi).
# Sortie : une ligne par passe, puis « BANC VERT » ou « BANC ROUGE » (code 0 ou 1).
# =============================================================================
set -u
SORTIE=${1:?dossier de sortie}
DORSAL=${2:-software}
EXE=./Build/Bin/Release-Windows/NKPlan/NKPlan.exe
EXEMPLE=Applications/NKPlan/exemples/maison_exemple.nkplan
# (24/12) Une PAUSE des fenêtres demandée par le coordinateur (Rodolf se sert de la vraie souris : une fenêtre
# de banc, même cachée, prendrait le premier plan) : tant que le fichier NK_PLAN_BANC_PAUSE existe (par défaut
# ../Tests/agents_14-10/pause_fenetres_nkplan, le dossier des agents), rien ne part.
NK_PLAN_BANC_PAUSE=${NK_PLAN_BANC_PAUSE:-../Tests/agents_14-10/pause_fenetres_nkplan}
if [ -e "$NK_PLAN_BANC_PAUSE" ]; then
	echo "BANC EN PAUSE : $NK_PLAN_BANC_PAUSE existe, aucune fenetre lancee"
	exit 2
fi
[ -x "$EXE" ] || { echo "BANC ROUGE : $EXE absent (construire NKPlanApp)"; exit 1; }
[ -s "$EXEMPLE" ] || { echo "BANC ROUGE : $EXEMPLE absent"; exit 1; }

# (24/12) Les gestes : appui sur le bord est du séjour (x = 14 m), glisser à -0,5 m puis -1 m, relâcher ; Ctrl+S.
GESTES="22:d:@sejour.est;24:m:@sejour.est-0.5;26:m:@sejour.est-1;28:u:@sejour.est-1;34:k:ctrl+s;40:k:ctrl+z"
# (24/12, lot 2) Puis : le niveau Jardin au panneau, le local glissé ; le rez-de-chaussée ; Fenêtre, clic ; Porte,
# clic ; Gomme, survol, clic. Chaque appui suit un DÉPLACEMENT de la souris une ou deux images plus tôt, comme une
# main : NKGui ne donne le clic qu'au panneau survolé à l'image PRÉCÉDENTE (hoveredWindowId) ; un appui « téléporté »
# sur une ligne du panneau était perdu (banc 6 : niveau et outil jamais choisis).
# (26/12) Depuis qu'« Enregistrer sous... » a sa ligne, « Jardin » tombe sous le bas du panneau (y = 875, visible=0
# au banc 16) : comme une main, la molette fait d'abord défiler le panneau (3 crans vers le bas, sur la liste des outils).
GESTES="$GESTES;41:m:@outil.piece;42:w:@outil.piece:-3"
GESTES="$GESTES;44:m:@niveau.1.0;46:d:@niveau.1.0;48:u:@niveau.1.0;50:m:@loc.centre;52:d:@loc.centre"
GESTES="$GESTES;54:m:@loc.centre/x-0.25/y+0.5;56:m:@loc.centre/x-0.5/y+1;58:u:@loc.centre/x-0.5/y+1"
GESTES="$GESTES;60:m:@niveau.0.0;62:d:@niveau.0.0;64:u:@niveau.0.0;65:m:@outil.fenetre;66:d:@outil.fenetre;68:u:@outil.fenetre"
GESTES="$GESTES;69:m:@esc.est;70:d:@esc.est;72:u:@esc.est;73:m:@outil.porte;74:d:@outil.porte;76:u:@outil.porte"
GESTES="$GESTES;77:m:@ch.nord;78:d:@ch.nord;80:u:@ch.nord;81:m:@outil.gomme;82:d:@outil.gomme;84:u:@outil.gomme"
GESTES="$GESTES;85:m:@esc.est;88:d:@esc.est;90:u:@esc.est"
# (25/12, lot 3) Puis : Sélection, le rangement lâché 1 m au sud sur le séjour (refusé) ; Gomme, survol puis clic dans
# le rangement (retiré) ; Pièce, un rectangle tracé de (9 ; 17) à (6 ; 15) m (ajouté).
GESTES="$GESTES;93:m:@outil.selection;94:d:@outil.selection;96:u:@outil.selection;97:m:@rang.centre;98:d:@rang.centre"
GESTES="$GESTES;100:m:@rang.centre/y-0.5;102:m:@rang.centre/y-1;104:u:@rang.centre/y-1"
# Le clic de gomme sur le rangement est nommé depuis le séjour : un point nommé d'après la pièce retirée ne se résout
# plus à l'image du relâchement, le pas est sauté et le bouton reste enfoncé (banc 10 : le clic suivant au panneau
# était perdu). Avant : 114:d:@rang.centre;116:u:@rang.centre
GESTES="$GESTES;107:m:@outil.gomme;108:d:@outil.gomme;110:u:@outil.gomme;111:m:@rang.centre"
GESTES="$GESTES;114:d:@sejour.centre/x-1/y+4.5;116:u:@sejour.centre/x-1/y+4.5"
GESTES="$GESTES;119:m:@outil.piece;120:d:@outil.piece;122:u:@outil.piece;123:m:@ter0.centre/x-6/y+1;124:d:@ter0.centre/x-6/y+1"
GESTES="$GESTES;126:m:@ter0.centre/x-7.5/y+0;128:m:@ter0.centre/x-9/y-1;130:u:@ter0.centre/x-9/y-1"
# (25/12, lot 3) Le fantôme : Fenêtre, la souris sur le mur ouest de la pièce ajoutée (admis), puis sur le mur séjour |
# chambre (refusé : intérieur), sans clic.
GESTES="$GESTES;133:m:@outil.fenetre;134:d:@outil.fenetre;136:u:@outil.fenetre;137:m:@p1.ouest;140:m:@ch.ouest"
# (26/12) La poignée du volume : saisie, montée d'un demi-mètre le long de sa verticale à l'écran, relâchée ; Ctrl+Z ;
# puis un glisser AILLEURS dans le volume (un coin vide), qui doit tourner la caméra sans toucher la hauteur.
GESTES="$GESTES;150:m:@volume.poignee;152:d:@volume.poignee;154:m:@volume.poignee/h+0.25;156:m:@volume.poignee/h+0.5"
GESTES="$GESTES;158:m:@volume.poignee/h+0.5;160:u:@volume.poignee/h+0.5;166:k:ctrl+z"
GESTES="$GESTES;172:m:@volume.coin;174:d:@volume.coin;176:m:@volume.coin/x+40;178:m:@volume.coin/x+80;180:u:@volume.coin/x+80"
# (26/12) Le pousser-tirer : l'outil au panneau ; un mur du volume tiré d'un demi-mètre le long de sa normale, Ctrl+Z ;
# le même mur, « 1,25 » tapé pendant le geste puis Entrée, Ctrl+Z ; le bord d'une ouverture tiré d'un quart de mètre.
GESTES="$GESTES;186:m:@outil.pousser;187:d:@outil.pousser;189:u:@outil.pousser"
GESTES="$GESTES;192:m:@volume.face.mur;194:d:@volume.face.mur;196:m:@volume.face.mur/n+0.25;198:m:@volume.face.mur/n+0.5"
GESTES="$GESTES;200:u:@volume.face.mur/n+0.5;206:k:ctrl+z"
GESTES="$GESTES;212:m:@volume.face.mur;214:d:@volume.face.mur;216:m:@volume.face.mur/n+0.1;218:t:1,25;224:k:enter"
GESTES="$GESTES;226:u:@volume.face.mur/n+0.1;232:k:ctrl+z"
GESTES="$GESTES;238:m:@volume.face.ouverture;240:d:@volume.face.ouverture;242:m:@volume.face.ouverture/n+0.25"
GESTES="$GESTES;244:u:@volume.face.ouverture/n+0.25"
# (26/12, lot 2) L'accrochage du tracé (outil Pièce) : à 0,11 m du coin sud-ouest du séjour (60000,80000), le premier
# coin accroche à l'extrémité ; le second, à 0,10 m du point de grille (35000,45000), à la grille ; puis un rectangle qui
# part à 0,08 m du milieu du bord sud du séjour (100000,80000) et finit presque à 45° : un carré (78500,58500) ; enfin un
# point loin de tout (28000,37000 environ) : le pas de la souris, sans accrochage. Le séjour vaut 60000,80000 -
# 140000,150000. Chaque point visé est choisi pour que le simple arrondi au pas de la souris (5 ou 10 cm) NE donne PAS le
# point accroché (banc 25 : visés à 3-7 cm, l'arrondi au pas tombait déjà sur le coin, la grille et le carré, et la
# contre-épreuve « accrochage_debranche » laissait passer le carré).
GESTES="$GESTES;262:m:@outil.piece;263:d:@outil.piece;265:u:@outil.piece;268:m:@sejour.centre/x-4.08/y-3.58"
GESTES="$GESTES;272:d:@sejour.centre/x-4.08/y-3.58;274:m:@sejour.centre/x-5.5/y-5;276:m:@sejour.centre/x-6.43/y-6.93"
GESTES="$GESTES;280:u:@sejour.centre/x-6.43/y-6.93;286:m:@sejour.centre/x+0.03/y-3.57;288:d:@sejour.centre/x+0.03/y-3.57"
GESTES="$GESTES;290:m:@sejour.centre/x-1/y-4.5;292:m:@sejour.centre/x-2.17/y-5.615;296:u:@sejour.centre/x-2.17/y-5.615"
GESTES="$GESTES;302:m:@sejour.centre/x-7.18/y-7.82"
# (26/12, lot 3) Les lignes de guidage : survol à 0,06 m de la ligne du mur est de p1 (x = 90000) et à 0,07 m de celle du
# bas de p2 (y = 45000) : les deux guides, le point (90000,45000) ; appui, puis second coin à 0,07 m de la ligne du mur
# est du séjour (x = 140000), loin de toute ligne en y : un seul guide ; la pièce tracée de x = 90000 à 140000. Puis
# Sélection : le mur ouest de p3 (x = 78500) glissé jusqu'à 0,07 m de la ligne de p1 (x = 90000) : il s'y cale, +1,15 m.
GESTES="$GESTES;306:m:@sejour.centre/x-0.94/y-6.93;310:d:@sejour.centre/x-0.94/y-6.93;312:m:@sejour.centre/x+2/y-7.5"
GESTES="$GESTES;314:m:@sejour.centre/x+4.07/y-8.47;318:u:@sejour.centre/x+4.07/y-8.47"
GESTES="$GESTES;324:m:@outil.selection;325:d:@outil.selection;327:u:@outil.selection;330:m:@p3.ouest;332:d:@p3.ouest"
GESTES="$GESTES;334:m:@p3.ouest+0.5;336:m:@p3.ouest+1.08;338:u:@p3.ouest+1.08"
# (26/12, lot 4) La longueur tapée et Maj, sur la place libre au sud. « 3,20 », Entrée, « 2,50 », Entrée ; « 1,80 », Tab,
# « 1,20 » puis relâcher ; Maj fige la largeur (première bougée) pendant qu'on règle la profondeur ; le mur ouest de p3
# tiré, « 1,15 » tapé, Entrée. La molette à zéro cran (401) porte le Maj tenu jusqu'à l'application : l'appui de touche
# rejoué ne porte pas ses modificateurs.
GESTES="$GESTES;352:m:@outil.piece;353:d:@outil.piece;355:u:@outil.piece"
GESTES="$GESTES;358:m:@sejour.centre/x-4/y-12;360:d:@sejour.centre/x-4/y-12;362:m:@sejour.centre/x-2/y-13"
GESTES="$GESTES;364:t:3,20;366:k:enter;368:t:2,50;372:k:enter;374:u:@sejour.centre/x-2/y-13"
GESTES="$GESTES;378:m:@sejour.centre/x+1/y-12;380:d:@sejour.centre/x+1/y-12;382:m:@sejour.centre/x+3/y-13"
GESTES="$GESTES;384:t:1,80;386:k:tab;388:t:1,20;390:u:@sejour.centre/x+3/y-13"
GESTES="$GESTES;393:m:@sejour.centre/x+5/y-12;394:d:@sejour.centre/x+5/y-12;396:m:@sejour.centre/x+7.2/y-12.6"
GESTES="$GESTES;400:h:shift;401:w:@sejour.centre/x+7.2/y-12.6:0;402:m:@sejour.centre/x+9/y-14.5;406:u:@sejour.centre/x+9/y-14.5;408:l:shift"
GESTES="$GESTES;412:m:@outil.selection;413:d:@outil.selection;415:u:@outil.selection;418:m:@p3.ouest;420:d:@p3.ouest"
GESTES="$GESTES;422:m:@p3.ouest-0.3;424:t:1,15;428:k:enter;430:u:@p3.ouest"
# (26/12, lot 5) Deux pièces tracées entre les deux premières du lot 4 (au nord et au sud du vide qui les sépare de la
# troisième) ferment une zone : le double-clic la remplit (464), et ne fait rien en plein air (470). Puis le mur est de la
# troisième : cliqué, « 1,20 » tapé, Entrée, Ctrl+Z ; recliqué, le bouton « Doubler le mur » (1 m) ; un mur intérieur refuse.
GESTES="$GESTES;442:m:@outil.piece;443:d:@outil.piece;445:u:@outil.piece"
GESTES="$GESTES;447:m:@sejour.centre/x+2.95/y-11.9;448:d:@sejour.centre/x+2.95/y-11.9;450:m:@sejour.centre/x+5/y-10.5;452:u:@sejour.centre/x+5/y-10.5"
GESTES="$GESTES;455:m:@sejour.centre/x+2.95/y-13.3;456:d:@sejour.centre/x+2.95/y-13.3;458:m:@sejour.centre/x+5/y-14.5;460:u:@sejour.centre/x+5/y-14.5"
GESTES="$GESTES;464:2:@sejour.centre/x+3.9/y-12.6;470:2:@sejour.centre/x+7.5/y-10"
GESTES="$GESTES;474:m:@outil.selection;475:d:@outil.selection;477:u:@outil.selection"
GESTES="$GESTES;480:m:@sejour.centre/x+7.2/y-13.2;482:d:@sejour.centre/x+7.2/y-13.2;484:u:@sejour.centre/x+7.2/y-13.2;488:t:1,20;492:k:enter;498:k:ctrl+z"
GESTES="$GESTES;506:m:@sejour.centre/x+7.2/y-13.2;508:d:@sejour.centre/x+7.2/y-13.2;510:u:@sejour.centre/x+7.2/y-13.2"
GESTES="$GESTES;513:m:@mur.doubler;514:d:@mur.doubler;516:u:@mur.doubler"
GESTES="$GESTES;524:m:@sejour.centre/x+2.8/y-12.6;526:d:@sejour.centre/x+2.8/y-12.6;528:u:@sejour.centre/x+2.8/y-12.6;532:t:1,00;534:k:enter"
# (26/12, lot 6) Le mur est de la bande posée au bouton, cliqué : « Muret (1,00 m) » (562), Ctrl+Z, le muret de nouveau ;
# son haut tiré d'un demi-mètre avec Pousser-tirer (600) ; recliqué, « Hauteur du niveau » rend le mur à l'usage (618).
GESTES="$GESTES;546:m:@sejour.centre/x+8.2/y-13.2;548:d:@sejour.centre/x+8.2/y-13.2;550:u:@sejour.centre/x+8.2/y-13.2"
GESTES="$GESTES;556:m:@mur.muret;558:d:@mur.muret;560:u:@mur.muret;566:k:ctrl+z"
GESTES="$GESTES;568:m:@sejour.centre/x+8.2/y-13.2;569:d:@sejour.centre/x+8.2/y-13.2;571:u:@sejour.centre/x+8.2/y-13.2"
GESTES="$GESTES;573:m:@mur.muret;574:d:@mur.muret;576:u:@mur.muret"
GESTES="$GESTES;580:m:@outil.pousser;581:d:@outil.pousser;583:u:@outil.pousser"
GESTES="$GESTES;588:m:@volume.face.hautmur;590:d:@volume.face.hautmur;592:m:@volume.face.hautmur/n+0.25;594:m:@volume.face.hautmur/n+0.5;596:u:@volume.face.hautmur/n+0.5"
GESTES="$GESTES;603:m:@outil.selection;604:d:@outil.selection;606:u:@outil.selection"
GESTES="$GESTES;608:m:@sejour.centre/x+8.2/y-13.2;609:d:@sejour.centre/x+8.2/y-13.2;610:u:@sejour.centre/x+8.2/y-13.2"
GESTES="$GESTES;612:m:@mur.usage;613:d:@mur.usage;615:u:@mur.usage"
# (26/12, lot 7) LA COPIE D'UN NIVEAU : le muret remis (622-625) ; la Gomme choisie (626-629 : le mur n'est plus choisi, ses
# lignes quittent le panneau) ; le rez-de-chaussée copié au-dessus (632-635) ; la terrasse retirée de la copie seule
# (647-652) ; deux Ctrl+Z (658, 662) ; le rez choisi, copié dans un bâtiment neuf (668-679) ; le Jardin choisi, copié sur
# la maison (688-699).
GESTES="$GESTES;622:m:@mur.muret;623:d:@mur.muret;625:u:@mur.muret;626:m:@outil.gomme;627:d:@outil.gomme;629:u:@outil.gomme"
GESTES="$GESTES;632:m:@niveau.copier;633:d:@niveau.copier;635:u:@niveau.copier"
# le clic de gomme sur la terrasse est nommé depuis le séjour (une pièce retirée ne se résout plus au relâchement, le pas
# serait sauté et le bouton resterait enfoncé : essai 7b, le clic suivant au panneau perdu). Avant : 647:m:@ter0.centre...
GESTES="$GESTES;647:m:@sejour.centre/x+5/y+4.5;650:d:@sejour.centre/x+5/y+4.5;652:u:@sejour.centre/x+5/y+4.5"
GESTES="$GESTES;658:k:ctrl+z;662:k:ctrl+z;668:m:@niveau.0.0;669:d:@niveau.0.0;671:u:@niveau.0.0"
GESTES="$GESTES;676:m:@niveau.neuf;677:d:@niveau.neuf;679:u:@niveau.neuf;688:m:@niveau.1.0;689:d:@niveau.1.0;691:u:@niveau.1.0"
# les boutons « Sur » tombent sous le bas du panneau (y = 943 à l'essai 7b) : la molette le fait défiler (6 crans ; avec 3,
# le bouton restait à y = 867, visible=0, quand le message du bâtiment neuf prend quatre lignes : banc 7)
GESTES="$GESTES;692:w:@niveau.1.0:-6;696:m:@niveau.sur.0;697:d:@niveau.sur.0;699:u:@niveau.sur.0"
# (26/12, lot 8) L'OUVERTURE TRACÉE SUR LA FACE D'UN MUR. La sonde rouvre une copie vierge de l'exemple (714 : vierge.nkplan)
# et place la caméra face au mur ouest du séjour ; le panneau remonte (716), l'outil Fenêtre est choisi (718-721). Sur le
# volume : la souris sur le mur (726), une fenêtre tracée de (12,80 ; 0,90) à (14,20 ; 2,10) (732-742) ; l'outil Porte, une
# porte tracée sur le rangement de 15,50 à 16,40 (754-764) ; l'outil Fenêtre, une fenêtre tracée sur celle du séjour (refus,
# 776-782), un clic sans glisser (788-792) ; Ctrl+Z (798). « @volume.mur.v.60000/u<m>/z<m> » : le point du mur x = 6 m, à u
# mètres le long de y et z mètres au-dessus du sol, sur la face tournée vers la caméra.
GESTES="$GESTES;716:w:@niveau.copier:6;718:m:@outil.fenetre;719:d:@outil.fenetre;721:u:@outil.fenetre"
GESTES="$GESTES;726:m:@volume.mur.v.60000/u12.8/z0.9;732:d:@volume.mur.v.60000/u12.8/z0.9;734:m:@volume.mur.v.60000/u13.5/z1.5"
GESTES="$GESTES;736:m:@volume.mur.v.60000/u14.2/z2.1;742:u:@volume.mur.v.60000/u14.2/z2.1"
GESTES="$GESTES;748:m:@outil.porte;749:d:@outil.porte;751:u:@outil.porte"
GESTES="$GESTES;754:m:@volume.mur.v.60000/u15.5/z0.5;756:d:@volume.mur.v.60000/u15.5/z0.5;758:m:@volume.mur.v.60000/u16.4/z1.5"
GESTES="$GESTES;764:u:@volume.mur.v.60000/u16.4/z1.5;770:m:@outil.fenetre;771:d:@outil.fenetre;773:u:@outil.fenetre"
GESTES="$GESTES;776:m:@volume.mur.v.60000/u10/z1;778:d:@volume.mur.v.60000/u10/z1;780:m:@volume.mur.v.60000/u11.2/z2;782:u:@volume.mur.v.60000/u11.2/z2"
GESTES="$GESTES;788:m:@volume.mur.v.60000/u9/z1;790:d:@volume.mur.v.60000/u9/z1;792:u:@volume.mur.v.60000/u9/z1;798:k:ctrl+z"
# (27/12, lot 9) LA FENÊTRE EN COLONNE. Le calage vu par la sonde sur le rez (810) ; l'Étage choisi au panneau (812-815) ; sur
# le volume, une fenêtre tracée sur le mur ouest du bureau de 12,95 à 14,25 (820-836) : elle se cale sur l'axe de celle du
# rez (13,50) ; sur le plan, le mur sud du bureau visé à x = 7,62 (844) puis cliqué (850-852) : la fenêtre se cale sur
# celle du séjour du rez (7,50).
GESTES="$GESTES;812:m:@niveau.0.1;813:d:@niveau.0.1;815:u:@niveau.0.1"
GESTES="$GESTES;820:m:@volume.mur.v.60000/u12.95/z0.9;826:d:@volume.mur.v.60000/u12.95/z0.9;828:m:@volume.mur.v.60000/u13.6/z1.5"
GESTES="$GESTES;830:m:@volume.mur.v.60000/u14.25/z2.2;836:u:@volume.mur.v.60000/u14.25/z2.2"
GESTES="$GESTES;844:m:@bur.centre/x-2.38/y-3.5;850:d:@bur.centre/x-2.38/y-3.5;852:u:@bur.centre/x-2.38/y-3.5"
# (27/12, lot 10) L'ÉLÉVATION D'UN MUR. Sélection (864-867) ; double-clic sur le mur est de l'Étage dans le plan (870-872) : sa
# vue de face s'ouvre au-dessus du volume. Fenêtre (878-881) ; sur l'élévation : la souris à u 12,80 z 0,90 (884), une fenêtre
# tracée jusqu'à 14,20 ; 2,10 (890-900) ; une sur la fenêtre de la chambre 2 (refus, 906-916) ; une plus haute que le plafond
# (refus, 922-932) ; une abandonnée par Échap (938-946) ; un clic sans glisser (952-956). Le Rez au panneau (962-965) : la vue
# suit la ligne ; une fenêtre tracée de 12,95 à 14,25 se cale sur celle posée à l'Étage (972-984) ; Porte (990-993), une porte
# tracée de 10,80 à 11,70 (996-1008) ; Ctrl+Z (1014). Sélection (1020-1023), double-clic sur la face ouest du séjour dans le
# VOLUME (1026-1028) ; Fenêtre (1034-1037), un clic sur le PLAN, mur ouest du rangement (1040-1046). Le bouton Fermer de la vue
# (1052-1055) ; Sélection (1060-1063), un clic sur le mur sud du séjour (1066-1070), le bouton « Vue de face » du panneau (1074-1077).
GESTES="$GESTES;864:m:@outil.selection;865:d:@outil.selection;867:u:@outil.selection;870:m:@pal.est;872:2:@pal.est"
GESTES="$GESTES;878:m:@outil.fenetre;879:d:@outil.fenetre;881:u:@outil.fenetre;884:m:@elevation.u12.8/z0.9"
GESTES="$GESTES;890:d:@elevation.u12.8/z0.9;892:m:@elevation.u13.5/z1.5;894:m:@elevation.u14.2/z2.1;900:u:@elevation.u14.2/z2.1"
GESTES="$GESTES;906:m:@elevation.u9.8/z1;908:d:@elevation.u9.8/z1;910:m:@elevation.u11/z2;916:u:@elevation.u11/z2"
GESTES="$GESTES;922:m:@elevation.u8.3/z1.5;924:d:@elevation.u8.3/z1.5;926:m:@elevation.u9.2/z2.9;932:u:@elevation.u9.2/z2.9"
GESTES="$GESTES;938:m:@elevation.u8.3/z1;940:d:@elevation.u8.3/z1;942:m:@elevation.u9.2/z2;944:k:esc;946:u:@elevation.u9.2/z2"
GESTES="$GESTES;952:m:@elevation.u8.6/z1.2;954:d:@elevation.u8.6/z1.2;956:u:@elevation.u8.6/z1.2"
GESTES="$GESTES;962:m:@niveau.0.0;963:d:@niveau.0.0;965:u:@niveau.0.0"
GESTES="$GESTES;972:m:@elevation.u12.95/z0.9;974:d:@elevation.u12.95/z0.9;976:m:@elevation.u13.6/z1.5;978:m:@elevation.u14.25/z2.2;984:u:@elevation.u14.25/z2.2"
GESTES="$GESTES;990:m:@outil.porte;991:d:@outil.porte;993:u:@outil.porte"
GESTES="$GESTES;996:m:@elevation.u10.8/z0.3;998:d:@elevation.u10.8/z0.3;1000:m:@elevation.u11.2/z1;1002:m:@elevation.u11.7/z1.5;1008:u:@elevation.u11.7/z1.5"
GESTES="$GESTES;1014:k:ctrl+z;1020:m:@outil.selection;1021:d:@outil.selection;1023:u:@outil.selection"
GESTES="$GESTES;1026:m:@volume.mur.v.60000/u14/z2.6;1028:2:@volume.mur.v.60000/u14/z2.6"
GESTES="$GESTES;1034:m:@outil.fenetre;1035:d:@outil.fenetre;1037:u:@outil.fenetre;1040:m:@rang.ouest;1044:d:@rang.ouest;1046:u:@rang.ouest"
GESTES="$GESTES;1052:m:@elevation.fermer;1053:d:@elevation.fermer;1055:u:@elevation.fermer"
GESTES="$GESTES;1060:m:@outil.selection;1061:d:@outil.selection;1063:u:@outil.selection"
GESTES="$GESTES;1066:m:@sejour.centre/x+2/y-3.5;1068:d:@sejour.centre/x+2/y-3.5;1070:u:@sejour.centre/x+2/y-3.5;1074:m:@mur.elevation;1075:d:@mur.elevation;1077:u:@mur.elevation"
# Ce que la pièce glissée et les outils doivent donner (unités de 0,1 mm).
PIECE_AVANT="^PIECE_AVANT niveau=1.0 loc=350000,180000,390000,220000 porte_loc=v,350000,200000,9000 gar=280000,180000,340000,220000 cadrage=1"
PIECE_APRES="^PIECE_APRES loc=345000,190000,385000,230000 porte_loc=v,345000,210000,9000 gar=280000,180000,340000,220000 modifie=1 plan=change volume=change"
OUTILS_AVANT="^OUTILS_AVANT niveau=0.0 outil=2 fenetres_esc=aucune portes_ch_esc=aucune portes=4 fenetres=3"
FENETRE_POSEE="^FENETRE_POSEE fenetres_esc=v,180000,135000,12000 portes=4 fenetres=4"
PORTE_POSEE="^PORTE_POSEE outil=1 portes_ch_esc=h,120000,160000,9000 portes=5 fenetres=4"
GOMME="^GOMME outil=3 fenetres_esc=aucune portes_ch_esc=h,120000,160000,9000 portes=5 fenetres=3 annulations=7"
# (25/12, lot 3) Le refus, la pièce retirée, la pièce ajoutée.
REFUS="^REFUS outil=0 rang=60000,150000,120000,170000 sejour=60000,80000,140000,150000 annulations=7 message=Refusé : « Rangement » chevaucherait « Séjour »."
PIECE_RETIREE="^PIECE_RETIREE rang=absente portes_sejour_rang=aucune pieces=4 portes=4 fenetres=3 annulations=8 message=« Rangement » retirée (1 porte, 0 fenêtre avec elle)."
PENDANT_TRACE="^PENDANT_TRACE outil=4 tenu=1 de=90000,170000 a=60000,150000$"
PIECE_AJOUTEE="^PIECE_AJOUTEE p1=60000,150000,90000,170000 pieces=5 annulations=9 modifie=1 message=« Pièce 1 » ajoutée (3,00 m × 2,00 m)."
FANTOME_ADMIS="^FANTOME_ADMIS outil=2 fantome=1 admis=1 sens=v pos=60000 le=160000 raison=$"
FANTOME_REFUSE="^FANTOME_REFUSE outil=2 fantome=1 admis=0 sens=v pos=140000 le=100000 raison=Refusé : une fenêtre se pose sur un mur extérieur (une pièce de chaque côté ici)."
# Ce que le mur glissé doit donner (unités de 0,1 mm), et ce qu'il y avait avant.
AVANT_SOURIS="^SOURIS_AVANT sejour=60000,80000,140000,150000 ch=140000,80000,180000,120000 esc=140000,120000,180000,150000 ouvertures_x14=2 ouvertures_x13=0 cadrage=1"
APRES_SOURIS="^SOURIS_APRES sejour=60000,80000,130000,150000 ch=130000,80000,180000,120000 esc=130000,120000,180000,150000 ouvertures_x14=0 ouvertures_x13=2 modifie=1 plan=change volume=change"
ENREGISTRE="^ENREGISTRE_CLAVIER identique modifie=0 relu_sejour=60000,80000,130000,150000 fichier=plan.nkplan"
# Ctrl+Z : le mur revient ; restent les trois réglages à annuler.
ANNULE="^ANNULE sejour=60000,80000,140000,150000 ch=140000,80000,180000,120000 ouvertures_x14=2 modifie=1 reste=3"

# Ce que la passe normale exige. Écrit « OK » ou « ROUGE <raisons> ».
verifier() {
	local d=$1 j=$1/journal.txt r=""
	[ -s "$j" ] || { echo "ROUGE pas_de_journal"; return; }
	grep -q "^ALLER_RETOUR identique" "$j" || r="$r aller_retour"
	grep -q "^REGLAGES acrotere=1 hauteur_niveau=1 cote_rue=1" "$j" || r="$r reglages"
	grep -q "^RELU identique" "$j" || r="$r relu"
	for v in plan_niveau plan_masse volume volume_boites volume_acroteres; do
		grep -Eq "^VERDICT.*(^| )$v=change( |$)" "$j" || r="$r $v"
	done
	# (24/12) les deux vues tiennent dans la fenêtre, et chaque point visé tombe dans la vue du plan (le premier
	# banc les avait d'un million de pixels de haut, le plan dessiné à y = 500 000, hors de l'écran)
	grep -q "^VUES .* dedans=1" "$j" || r="$r vues_hors_fenetre"
	# (25/12, lot 3) en Origine, le panneau Réglages est ancré à gauche : la vue du plan commence après lui (x = 330 au
	# banc 13). Ancré avant le premier tour de la coquille, il passait en onglet à côté des vues (banc 14 : x = 10, et
	# les lignes du panneau cachées sous l'onglet « Plan et volume »)
	px=$(sed -n 's/^VUES plan=\([0-9]*\),.*/\1/p' "$j" | head -1)
	[ -n "$px" ] && [ "$px" -ge 200 ] || r="$r reglages_a_gauche"
	# (26/12) sur la capture avant_niveau (mesure_capture.py) : rien ne déborde à droite des boutons du fichier, entre
	# la limite du contenu et le bord du panneau Réglages (« Enregistrer sous... » y était coupé), et l'étiquette de
	# la Tour ne tombe pas sur son escalier tournant (sa flèche couvrait « Tour »)
	m=$(${PYTHON:-python} Applications/NKPlan/banc/mesure_capture.py "$d/avant_niveau.bmp" "$j" 2>&1)
	echo "$m" > "$d/mesure_capture.txt"
	echo "$m" | grep -q '^DEBORD 0 ' || r="$r boutons_coupes"
	nt=$(echo "$m" | sed -n 's/^ESCALIER_SOUS Tour \([0-9]*\) .*/\1/p' | head -1)
	[ -n "$nt" ] && [ "$nt" -le 2 ] || r="$r tour_sur_escalier"
	[ "$(grep -c '^POINT .* dans_vue=1' "$j")" -ge 4 ] && ! grep -q '^POINT .* dans_vue=0' "$j" || r="$r points_hors_vue"
	grep -q "$AVANT_SOURIS" "$j" || r="$r souris_avant"
	grep -q "^PENDANT_SOURIS tenu=1 delta=-10000$" "$j" || r="$r souris_pendant"
	grep -q "$APRES_SOURIS" "$j" || r="$r souris_apres"
	grep -q "$ENREGISTRE" "$j" || r="$r enregistre_clavier"
	grep -q "$ANNULE" "$j" || r="$r annule"
	# (24/12, lot 2) les règles à l'ouverture, la pièce entière, les outils
	grep -q "^REGLES_OUVERTURE ok=1" "$j" || r="$r regles_ouverture"
	[ "$(grep -c '^CIBLE .* visible=1' "$j")" -ge 8 ] && ! grep -q '^CIBLE .* visible=0' "$j" || r="$r cibles_panneau"
	grep -q "$PIECE_AVANT" "$j" || r="$r piece_avant"
	grep -q "^PENDANT_PIECE tenu=1 dx=-5000 dy=10000$" "$j" || r="$r piece_pendant"
	grep -q "$PIECE_APRES" "$j" || r="$r piece_apres"
	grep -q "$OUTILS_AVANT" "$j" || r="$r outils_avant"
	grep -q "$FENETRE_POSEE" "$j" || r="$r fenetre_posee"
	grep -q "$PORTE_POSEE" "$j" || r="$r porte_posee"
	grep -q "^GOMME_SURVOL trouve=1 porte=0" "$j" || r="$r gomme_survol"
	grep -q "$GOMME" "$j" || r="$r gomme"
	# (25/12, lot 3) le refus d'une pièce lâchée sur une autre, la pièce retirée à la gomme, la pièce tracée
	grep -q "^PENDANT_REFUS tenu=1 dx=0 dy=-10000$" "$j" || r="$r refus_pendant"
	grep -qF "${REFUS#^}" "$j" || r="$r refus"
	grep -q "^GOMME_PIECE_SURVOL outil=3 piece=rang ouverture=0$" "$j" || r="$r gomme_piece_survol"
	grep -qF "${PIECE_RETIREE#^}" "$j" || r="$r piece_retiree"
	grep -q "$PENDANT_TRACE" "$j" || r="$r pendant_trace"
	grep -qF "${PIECE_AJOUTEE#^}" "$j" || r="$r piece_ajoutee"
	grep -q "$FANTOME_ADMIS" "$j" || r="$r fantome_admis"
	# (25/12, lot 3) juste après une pose, souris immobile : pas de fantôme (audit du design sur le banc 12 : « Refusé »
	# rouge écrit sur la porte qu'on venait de poser)
	grep -q "^FANTOME_APRES_POSE quoi=fenetre fantome=0 admis=0 raison=$" "$j" || r="$r fantome_apres_fenetre"
	grep -q "^FANTOME_APRES_POSE quoi=porte fantome=0 admis=0 raison=$" "$j" || r="$r fantome_apres_porte"
	grep -qF "${FANTOME_REFUSE#^}" "$j" || r="$r fantome_refuse"
	# (26/12) LA POIGNÉE DU VOLUME : visible avant ; tenue un demi-mètre plus haut, le changement vaut EXACTEMENT 0,50 m
	# (5000 unités : le pas de 5 cm, au gain du geste d'au moins 37 px par mètre, absorbe le pixel tronqué) et le
	# document n'a pas bougé ; relâchée, la hauteur a changé de 0,50 m avec UNE annulation de plus ; Ctrl+Z rend la
	# hauteur d'avant ; un glisser ailleurs tourne et ne touche rien. (Banc 20 : 6,8 px par mètre de loin, 0,45 m ; le
	# critère d'alors, « 0,40 à 0,60 m », laissait passer ce pas inatteignable.)
	grep -q "^POIGNEE_AVANT valide=1 " "$j" || r="$r poignee_visible"
	local h0 dp dd
	h0=$(sed -n 's/^POIGNEE_AVANT .* h=\([0-9]*\) .*/\1/p' "$j" | head -1)
	dp=$(sed -n 's/^POIGNEE_PENDANT tenu=1 delta=\([-0-9]*\) h=\([0-9]*\) .*/\1 \2/p' "$j" | head -1)
	[ -n "$h0" ] && [ -n "$dp" ] && [ "${dp#* }" = "$h0" ] && [ "${dp% *}" = "5000" ] || r="$r poignee_pendant"
	dd=$(sed -n 's/^POIGNEE_APRES tenu=0 h=[0-9]* delta=\([-0-9]*\) annulations=1 modifie=1$/\1/p' "$j" | head -1)
	[ "$dd" = "5000" ] || r="$r poignee_appliquee"
	grep -q "^POIGNEE_ANNULEE h=[0-9]* revenue=1$" "$j" || r="$r poignee_annulee"
	grep -q "^TOURNE lacet_change=1 tenu=0 h=${h0:-x}$" "$j" || r="$r volume_tourne"
	# (26/12) LE POUSSER-TIRER : l'outil choisi, un mur et une ouverture visibles ; le mur tenu d'un demi-mètre sans rien
	# changer, puis déplacé par sa porte (son message : 0,50 m), une annulation ; Ctrl+Z rend le plan ; « 1,25 » tapé
	# donne 1,25 m exactement ; le bord d'une ouverture tiré d'un quart de mètre change sa largeur d'autant ; le sol du
	# rez-de-chaussée ne descend pas sous le terrain, il monte de 0,50 m (le niveau rapetisse d'autant) ; la hauteur d'une
	# porte est fixe ; le plafond prend 1,25 m exactement.
	grep -q "^POUSSE_FACES outil=5 mur=1 .* ouverture=1 " "$j" || r="$r pousse_faces"
	grep -Eq "^POUSSE_PENDANT tenu=1 genre=1 signe=-?1 delta=5000 annulations=0$" "$j" || r="$r pousse_pendant"
	grep -Eq "^POUSSE_MUR tenu=0 annulations=1 plan=change message=Mur déplacé de [+-]0,50 m" "$j" || r="$r pousse_mur"
	[ "$(grep -c '^POUSSE_ANNULE annulations=0 plan=identique ' "$j")" = "2" ] || r="$r pousse_annule"
	grep -Eq "^POUSSE_SAISIE tenu=0 annulations=1 message=Mur déplacé de [+-]1,25 m" "$j" || r="$r pousse_saisie"
	local la lb
	la=$(sed -n 's/^POUSSE_OUVERTURE trouvee=1 porte=[01] avant=\([0-9]*\) apres=\([0-9]*\) annulations=1 .*/\1/p' "$j" | head -1)
	lb=$(sed -n 's/^POUSSE_OUVERTURE trouvee=1 porte=[01] avant=\([0-9]*\) apres=\([0-9]*\) annulations=1 .*/\2/p' "$j" | head -1)
	[ -n "$la" ] && [ -n "$lb" ] && { [ $((lb - la)) = 2500 ] || [ $((la - lb)) = 2500 ]; } || r="$r pousse_ouverture"
	grep -q "^POUSSE_SOL descend=0 monte=1 dz=5000 dh=-5000 porte_haute=0 plafond=1 dplafond=12500 refus=Refusé : le sol ne descend pas sous le terrain. | Refusé : la hauteur d'une porte est fixe (2,10 m).$" "$j" || r="$r pousse_sol"
	# (26/12, lot 2) L'ACCROCHAGE : extrémité au survol (genre 1), grille pour le second coin (3), la pièce aux mesures
	# EXACTES ; milieu pour le premier coin du second rectangle, 45° pour le second (4) : un carré exact ; loin de tout,
	# aucun accrochage (0) et un point hors de la grille de 0,50 m (le pas de la souris).
	grep -q "^ACCROCHE image=270 outil=4 genre=1 x=60000 y=80000 trace=0 " "$j" || r="$r accroche_extremite"
	grep -q "^ACCROCHE image=278 outil=4 genre=3 x=35000 y=45000 trace=1 de=60000,80000$" "$j" || r="$r accroche_grille"
	grep -q "^PIECE_TRACEE image=283 pieces=[0-9]* rect=35000,45000,60000,80000 " "$j" || r="$r trace_accroche"
	grep -q "^ACCROCHE image=294 outil=4 genre=4 x=78500 y=58500 trace=1 de=100000,80000$" "$j" || r="$r accroche_milieu_45"
	grep -q "^PIECE_TRACEE image=299 pieces=[0-9]* rect=78500,58500,100000,80000 " "$j" || r="$r trace_carre"
	local ax ay
	ax=$(sed -n 's/^ACCROCHE image=304 outil=4 genre=0 x=\([0-9]*\) y=\([0-9]*\) trace=0 .*/\1/p' "$j" | head -1)
	ay=$(sed -n 's/^ACCROCHE image=304 outil=4 genre=0 x=\([0-9]*\) y=\([0-9]*\) trace=0 .*/\2/p' "$j" | head -1)
	[ -n "$ax" ] && [ -n "$ay" ] && { [ $((ax % 5000)) != 0 ] || [ $((ay % 5000)) != 0 ]; } || r="$r sans_accroche"
	# (26/12, lot 3) LES LIGNES DE GUIDAGE : au survol, deux guides (x de p1, y de p2) et le point EXACT à leur croisement ;
	# le second coin sur le seul guide x du séjour ; la pièce tracée de x = 90000 à 140000 ; le mur de p3 glissé se cale
	# sur la ligne parallèle de p1 : +1,15 m exactement.
	grep -q "^ACCROCHE image=308 outil=4 genre=5 x=90000 y=45000 trace=0 " "$j" && grep -q "^GUIDES image=308 gx=1 x=90000 gy=1 y=45000$" "$j" || r="$r guides_survol"
	grep -q "^ACCROCHE image=316 outil=4 genre=5 x=140000 y=[0-9]* trace=1 de=90000,45000$" "$j" && grep -q "^GUIDES image=316 gx=1 x=140000 gy=0 " "$j" || r="$r guide_trace"
	grep -q "^PIECE_TRACEE image=321 pieces=[0-9]* rect=90000,[0-9]*,140000,45000 " "$j" || r="$r trace_guidee"
	grep -q "^GUIDE_MUR tenu=1 guide=1 pos=90000 delta=11500$" "$j" || r="$r guide_mur"
	grep -q "^MUR_GUIDE message=Mur déplacé de +1,15 m" "$j" || r="$r mur_guide"
	# (26/12, lot 4) LA LONGUEUR TAPÉE : la cote tenue et la pièce aux mesures EXACTES (Entrée, puis Tab et relâchement) ;
	# Maj : la largeur ne bouge plus, la profondeur suit ; le mur tiré de 1,15 m exactement.
	grep -q "^TRACE_TENUE image=370 tenu=1 champ=1 l=32000 p=-25000$" "$j" || r="$r trace_tape"
	grep -q "^PIECE_TAPEE image=376 pieces=[0-9]* l=32000 p=25000 coin=1$" "$j" || r="$r piece_tapee"
	grep -q "^PIECE_TAPEE image=392 pieces=[0-9]* l=18000 p=12000 coin=1$" "$j" || r="$r piece_tab"
	local ml mp nl np fl
	ml=$(sed -n 's/^TRACE_TENUE image=398 tenu=1 champ=0 l=\([0-9]*\) p=-\([0-9]*\)$/\1/p' "$j")
	mp=$(sed -n 's/^TRACE_TENUE image=398 tenu=1 champ=0 l=\([0-9]*\) p=-\([0-9]*\)$/\2/p' "$j")
	nl=$(sed -n 's/^TRACE_TENUE image=404 tenu=1 champ=0 l=\([0-9]*\) p=-\([0-9]*\)$/\1/p' "$j")
	np=$(sed -n 's/^TRACE_TENUE image=404 tenu=1 champ=0 l=\([0-9]*\) p=-\([0-9]*\)$/\2/p' "$j")
	fl=$(sed -n 's/^PIECE_TAPEE image=410 pieces=[0-9]* l=\([0-9]*\) .*/\1/p' "$j")
	[ -n "$ml" ] && [ -n "$nl" ] && [ "$nl" = "$ml" ] && [ "$fl" = "$ml" ] && [ $((np - mp)) -gt 10000 ] || r="$r trace_maj"
	grep -q "^MUR_TAPE_PENDANT tenu=1 delta=-11500$" "$j" || r="$r mur_tape_pendant"
	grep -q "^MUR_TAPE tenu=0 message=Mur déplacé de -1,15 m" "$j" || r="$r mur_tape"
	# (26/12, lot 5) LA ZONE FERMÉE ET LE MUR DOUBLÉ : le double-clic pose la pièce aux mesures du vide (et rien en plein
	# air) ; le mur cliqué puis « 1,20 » donne une bande de 1,20 m sur toute sa longueur, Ctrl+Z la retire ; le bouton en
	# pose une de 1 m ; le mur entre deux pièces refuse ; l'étiquette du curseur ne mord plus sur une cote.
	local p0
	p0=$(sed -n 's/^LOT5 image=463 pieces=\([0-9]*\) .*/\1/p' "$j")
	p0=${p0:-0}
	grep -q "^LOT5 image=468 pieces=$((p0 + 1)) l=22000 p=12000 " "$j" || r="$r vide_rempli"
	grep -q "^LOT5 image=472 pieces=$((p0 + 1)) .*message=Aucune zone fermée" "$j" || r="$r vide_ouvert"
	grep -q "^MUR_CHOISI image=490 choisi=1 long=25000$" "$j" || r="$r mur_choisi"
	grep -q "^LOT5 image=496 pieces=$((p0 + 2)) l=12000 p=25000 message=Mur doublé à 1,20 m" "$j" || r="$r mur_double"
	grep -q "^LOT5 image=502 pieces=$((p0 + 1)) " "$j" || r="$r mur_double_annule"
	grep -q "^LOT5 image=520 pieces=$((p0 + 2)) l=10000 p=25000 message=Mur doublé à 1,00 m" "$j" || r="$r mur_bouton"
	grep -q "^LOT5 image=536 pieces=$((p0 + 2)) .*message=Refusé : pas de place à 1,00 m" "$j" || r="$r mur_interieur"
	grep -q "^CURSEUR nombre=[1-9] chevauche=0$" "$j" || r="$r etiquette_cote"
	# (26/12, lot 6) LA HAUTEUR D'UN MUR : le muret au bouton (le plan passe à « nkplan 4 »), Ctrl+Z (plus rien d'écrit),
	# son haut tiré d'un demi-mètre, puis la hauteur du niveau. Le plan d'avant, sans hauteur, s'est relu et réécrit à
	# l'octet au début de la course (aller_retour).
	grep -q "^HAUTEUR_MUR image=562 nombre=1 h=10000 long=25000 v4=1 " "$j" || r="$r mur_muret"
	grep -q "^HAUTEUR_MUR image=570 nombre=0 h=0 long=0 v4=0 " "$j" || r="$r mur_annule"
	grep -q "^HAUTEUR_MUR image=600 nombre=1 h=15000 long=25000 v4=1 " "$j" || r="$r mur_tire"
	grep -q "^HAUTEUR_MUR image=618 nombre=0 .*message=Le mur reprend la hauteur du niveau." "$j" || r="$r mur_usage"
	# (26/12, lot 7) LA COPIE D'UN NIVEAU : le rez (3,50 m, un muret) copié au-dessus : même texte, id libre, sol à 3,50 m,
	# l'étage et le belvédère montés de 3,50 m ; la terrasse retirée de la copie seule ; deux Ctrl+Z rendent le document
	# d'avant au texte près ; le rez copié dans un bâtiment neuf, 3 m à l'est de tout (+38 m), chaque coordonnée vérifiée ; le
	# Jardin copié sur la maison, au-dessus du belvédère (9,10 m), son coin calé ; le plan relu est le même.
	grep -q "^COPIE_AVANT vue=0.0 niveaux=3 hm=1 annulations=26$" "$j" || r="$r copie_avant"
	grep -q "^COPIE_DESSUS vue=0.1 niveaux=4 id=rdc_2 z=35000 h=35000 hm=1 egal=1 dessus=70000,98000 ids_uniques=1 annulations=27 " "$j" || r="$r copie_dessus"
	grep -q "^COPIE_MODIFIEE vue=0.1 source_egale=1 copie_ter0=absente source_ter0=120000,150000,180000,170000 " "$j" || r="$r copie_modifiee"
	grep -q "^COPIE_ANNULEE niveaux=3 egal_avant=1 annulations=26$" "$j" || r="$r copie_annulee"
	grep -q "^COPIE_DECALAGE vue=0.0 dx=380000 dy=0 panneau=380000,0$" "$j" || r="$r copie_decalage"
	grep -q "^COPIE_NEUF batiments=3 id=maison_2 niveaux=1 niv=rdc_2 z=0 faute=aucune vue=2.0 ids_uniques=1 .*Il sort du terrain" "$j" || r="$r copie_neuf"
	grep -q "^COPIE_SUR_AVANT vue=1.0 ok=1 dx=149000 dy=39000$" "$j" || r="$r copie_sur_avant"
	grep -q "^COPIE_SUR niveaux=4 id=jar_2 z=91000 faute=aucune coin=1 vue=0.3 " "$j" || r="$r copie_sur"
	grep -q "^RELU_COPIES identique batiments=3 version=4 $" "$j" || r="$r relu_copies"
	# (26/12, lot 8) L'OUVERTURE TRACÉE SUR UN MUR (copie vierge de l'exemple, rez-de-chaussée de 3 m) : le point visé au pas
	# de 5 cm ; la fenêtre tracée aux mesures exactes, ses 5 cotes en direct (bout bas 4,80, bout haut 2,80, sol 0,90, largeur
	# 1,40, hauteur 1,20) ; la porte (4 cotes, 2,10 m de haut) entre le rangement et le dehors ; une fenêtre qui mord, un clic
	# sans glisser : rien ; Ctrl+Z retire la porte seule ; les refus de la règle ; le plan relu est le même, en version 3.
	grep -q "^VIERGE ok=1 vue=0.0 batiments=2 annulations=0$" "$j" || r="$r vierge"
	grep -q "^OUTIL image=724 outil=2$" "$j" || r="$r outil_fenetre"
	grep -q "^SURVOL_MUR vise=1 sens=v pos=60000 de=80000 a=170000 u=128000 z=9000$" "$j" || r="$r survol_mur"
	grep -q "^TRACE_FENETRE tenu=1 u0=128000 z0=9000 u1=142000 z1=21000 cotes=5 valeurs=48000,28000,9000,14000,12000$" "$j" || r="$r trace_fenetre"
	grep -q "^FENETRE_TRACEE tenu=0 fenetres=1 annulations=1 derniere=sejour,v,60000,135000,14000,9000,12000 message=Fenêtre de 1,40 m × 1,20 m posée sur « Séjour » (allège 0,90 m).$" "$j" ||
		r="$r fenetre_tracee"
	grep -q "^TRACE_PORTE tenu=1 u0=155000 z0=5000 u1=164000 z1=15000 cotes=4 valeurs=75000,6000,0,9000,21000$" "$j" || r="$r trace_porte"
	grep -q "^PORTE_TRACEE tenu=0 portes=1 annulations=1 derniere=rang,dehors,v,60000,159500,9000 message=Porte de 0,90 m posée entre « Rangement » et le dehors (hauteur 2,10 m).$" "$j" ||
		r="$r porte_tracee"
	grep -q "^OUTIL image=774 outil=2$" "$j" || r="$r outil_fenetre2"
	grep -q "^REFUS_TRACE tenu=0 portes=0 fenetres=0 annulations=0 message=Refusé : la fenêtre mordrait sur une autre porte ou fenêtre de ce mur.$" "$j" || r="$r refus_trace"
	grep -q "^PETIT_TRACE tenu=0 portes=0 fenetres=0 annulations=0 message=Tracé trop petit : rien n'est posé" "$j" || r="$r petit_trace"
	grep -q "^ANNULE_TRACE portes=4 fenetres=4 annulations=1$" "$j" || r="$r annule_trace"
	grep -q "^REGLES_TRACE interieur=0 hors_niveau=0 etroite=0 large=0 hors_mur=0 inchange=1 raisons=Refusé : une fenêtre se pose sur un mur extérieur (une pièce de chaque côté ici). | Refusé : la fenêtre sortirait du niveau (allège, hauteur). | Refusé : une ouverture fait de 0,40 m à 4 m de large. | Refusé : une ouverture fait de 0,40 m à 4 m de large. | Refusé : aucun bord de pièce ici ne porte une porte de 0,90 m entière.$" "$j" ||
		r="$r regles_trace"
	grep -q "^RELU_TRACE identique version=3 ligne_fenetre=1 $" "$j" || r="$r relu_trace"
	# (27/12, lot 9) LA FENÊTRE EN COLONNE : le calage (sur l'Étage vu du rez : 10,15 -> 10 ; 10,30 et la ligne h 8,40 : rien ;
	# v 6 à 11,60 -> 11,50) ; sur l'Étage, la fenêtre tracée se cale sur 13,50 (pointillé, cotes du rectangle calé : 4,85 ; 2,85 ;
	# 0,90 ; 1,30 ; 1,30) et se pose ainsi ; le fantôme du plan se cale sur 7,50 (pointillé), le clic pose là ; relu, version 3.
	grep -q "^COLONNE_DESSUS vue=0.0 h10.15=100000,1,r1 h10.30=103000,0 v11.60=115000,1,r1 ligne8.40=101000,0$" "$j" || r="$r colonne_dessus"
	grep -q "^ETAGE vue=0.1 outil=2$" "$j" || r="$r etage"
	grep -q "^COLONNE_TRACE tenu=1 calee=1 ref=rdc centre=135000 pointilles=[1-9][0-9]* cotes=5 valeurs=48500,28500,9000,13000,13000$" "$j" || r="$r colonne_trace"
	grep -q "^FENETRE_COLONNE tenu=0 fenetres=1 annulations=1 derniere=bur,v,60000,135000,13000,9000,13000 message=Fenêtre de 1,30 m × 1,30 m posée sur « Bureau » (allège 0,90 m).$" "$j" ||
		r="$r fenetre_colonne"
	grep -q "^COLONNE_PLAN fantome=1 mur=h,80000 le=75000 admis=1 colonne=1 ref=rdc pointilles=[1-9][0-9]*$" "$j" || r="$r colonne_plan"
	grep -q "^FENETRE_PLAN fenetres=1 annulations=1 derniere=bur,h,80000,75000,12000 message=Fenêtre posée sur « Bureau ».$" "$j" || r="$r fenetre_plan"
	grep -q "^RELU_COLONNE identique version=3 lignes=2 $" "$j" || r="$r relu_colonne"
	# (27/12, lot 10) L'ÉLÉVATION D'UN MUR : ouverte du plan (mur est de l'Étage, vu de l'est, à l'échelle, la fenêtre de la
	# chambre 2 et l'axe de celle du rez) ; le tracé à plat (pas de 5 cm, 5 cotes), la pose, PAREIL dans le plan et le volume ;
	# les refus (mord, plafond, Échap, clic) ; la vue suit le rez, la fenêtre s'y cale en colonne ; la porte (4 cotes) ; Ctrl+Z ;
	# ouverte du volume (mur ouest du séjour, vu de l'ouest, la fenêtre tracée sur le volume au lot 8 y est, le sens de l'écran
	# celui du volume) ; la fenêtre posée au plan y apparaît ; Fermer ; le bouton du panneau ; relu, version 3.
	grep -q "^ELEV_OUVERTE ouverte=1 par=plan mur=v,180000,80000,170000 cote=1 droite=1 vue=0.1 longueur=90000 hauteur=28000 ouvertures=1 liste=f:100000,12000,9000,13000 reperes=1 echelle=1 trait_plan=1 dans_vue=1$" "$j" ||
		r="$r elev_ouverte"
	grep -q "^ELEV_SURVOL vise=1 u=128000 z=9000 outil=2$" "$j" || r="$r elev_survol"
	grep -q "^ELEV_TRACE tenu=1 admis=1 calee=0 ref=aucun centre=-1 pointilles=0 cotes=5 valeurs=48000,28000,9000,14000,12000 raison=$" "$j" || r="$r elev_trace"
	grep -q "^ELEV_POSEE tenu=0 fenetres=1 annulations=1 derniere=pal,v,180000,135000,14000,9000,12000 message=Fenêtre de 1,40 m × 1,20 m posée sur « Palier » (allège 0,90 m).$" "$j" ||
		r="$r elev_posee"
	grep -q "^ELEV_PAREIL plan=1 volume=1 vitrage=128500,141500,9500,20500 plan_change=1 volume_change=1 elevation=2$" "$j" || r="$r elev_pareil"
	grep -q "^ELEV_REFUS_PENDANT tenu=1 admis=0 calee=0 ref=aucun centre=-1 pointilles=0 cotes=5 valeurs=18000,60000,10000,12000,10000 raison=Refusé : la fenêtre mordrait sur une autre porte ou fenêtre de ce mur.$" "$j" &&
		grep -q "^ELEV_REFUS tenu=0 portes=0 fenetres=0 annulations=0 message=Refusé : la fenêtre mordrait sur une autre porte ou fenêtre de ce mur.$" "$j" || r="$r elev_refus"
	grep -q "^ELEV_HORS_PENDANT tenu=1 admis=0 calee=0 ref=aucun centre=-1 pointilles=0 cotes=5 valeurs=3000,78000,15000,9000,14000 raison=Refusé : la fenêtre sortirait du niveau (allège, hauteur).$" "$j" &&
		grep -q "^ELEV_HORS tenu=0 portes=0 fenetres=0 annulations=0 message=Refusé : la fenêtre sortirait du niveau (allège, hauteur).$" "$j" || r="$r elev_hors"
	grep -q "^ELEV_ECHAP tenu=0 portes=0 fenetres=0 annulations=0 message=Tracé abandonné.$" "$j" || r="$r elev_echap"
	grep -q "^ELEV_PETIT tenu=0 portes=0 fenetres=0 annulations=0 message=Tracé trop petit : rien n'est posé" "$j" || r="$r elev_petit"
	grep -q "^ELEV_SUIT ouverte=1 par=plan mur=v,180000,80000,170000 cote=1 droite=1 vue=0.0 longueur=90000 hauteur=30000 ouvertures=1 liste=f:100000,12000,9000,13000 reperes=2$" "$j" ||
		r="$r elev_suit"
	grep -q "^ELEV_COLONNE tenu=1 admis=1 calee=1 ref=r1 centre=135000 pointilles=[1-9][0-9]* cotes=5 valeurs=48500,28500,9000,13000,13000 raison=$" "$j" || r="$r elev_colonne"
	grep -q "^ELEV_FENETRE_COLONNE tenu=0 fenetres=1 annulations=1 derniere=esc,v,180000,135000,13000,9000,13000 message=Fenêtre de 1,30 m × 1,30 m posée sur « Escalier » (allège 0,90 m).$" "$j" &&
		grep -q "^ELEV_PAREIL_REZ plan=1 volume=1 vitrage=129000,141000,9500,21500 plan_change=1 volume_change=1 elevation=2$" "$j" || r="$r elev_fenetre_colonne"
	grep -q "^ELEV_TRACE_PORTE tenu=1 admis=1 calee=0 ref=aucun centre=-1 pointilles=0 cotes=4 valeurs=28000,53000,0,9000,21000 raison=$" "$j" &&
		grep -q "^ELEV_PORTE portes=1 annulations=1 derniere=ch,dehors,v,180000,112500,9000 message=Porte de 0,90 m posée entre « Chambre » et le dehors (hauteur 2,10 m).$" "$j" || r="$r elev_porte"
	grep -q "^ELEV_ANNULE portes=4 fenetres=5 elevation=2$" "$j" || r="$r elev_annule"
	grep -q "^ELEV_VOLUME ouverte=1 par=volume mur=v,60000,80000,170000 cote=-1 droite=-1 vue=0.0 longueur=90000 hauteur=30000 ouvertures=2 liste=f:115000,16000,9000,13000;f:135000,14000,9000,12000 reperes=2$" "$j" ||
		r="$r elev_volume"
	grep -q "^ELEV_SENS elevation=-1 volume=-1$" "$j" || r="$r elev_sens"
	grep -q "^ELEV_INVERSE ouvertures=3 derniere=f:160000,12000,9000,13000 message=Fenêtre posée sur « Rangement ».$" "$j" || r="$r elev_inverse"
	grep -q "^ELEV_FERMEE ouverte=0 volume_plein=1 message=Vue de face fermée.$" "$j" || r="$r elev_fermee"
	grep -q "^ELEV_PANNEAU choisi=1 ouverte=1 par=panneau mur=h,80000,60000,180000 cote=-1 droite=1 vue=0.0 longueur=120000 hauteur=30000 ouvertures=2 liste=p:100000,10000,0,21000;f:75000,16000,9000,13000 reperes=2$" "$j" ||
		r="$r elev_panneau"
	grep -q "^RELU_ELEVATION identique version=3 lignes=3 $" "$j" || r="$r elev_relu"
	# avant le 25/12 (lot 3) : la liste s'arrêtait à apres_gomme ; avant le lot 7 : à muret ; avant le lot 8 : à neuf ; avant le lot 9 : à trace_mur ;
	# avant le lot 10 : à colonne_2d
	for f in avant_niveau avant_masse apres_masse apres_niveau pendant_souris apres_souris pendant_piece apres_piece apres_outils gomme_survol apres_gomme \
		pendant_refus gomme_piece_survol apres_retrait pendant_trace apres_ajout fantome_admis fantome_refuse poignee pousse accroche guides saisie doubler muret \
		copie neuf survol_mur trace_mur colonne_3d colonne_2d elevation elevation_trace elevation_colonne elevation_volume elevation_inverse; do
		[ -s "$d/$f.bmp" ] || r="$r $f.bmp"
	done
	grep -q "^FIN" "$j" || r="$r fin"
	# (25/12, lot 3) aucun geste sauté : un pas dont le point ne se résout plus est perdu sans que rien d'autre rougisse
	! grep -q "est saute" "$d/console.txt" || r="$r geste_saute"
	[ -z "$r" ] && echo "OK" || echo "ROUGE$r"
}

# Une passe : $1 dossier, $2 mutation de l'application, $3 mutation du cœur.
lancer() {
	mkdir -p "$1"
	rm -f "$1/journal.txt" "$1/console.txt" "$1"/*.bmp "$1"/*.nkplan
	cp "$EXEMPLE" "$1/plan.nkplan"
	cp "$EXEMPLE" "$1/vierge.nkplan" # (26/12, lot 8) rouverte par la sonde à l'image 714, intacte
	local w
	w=$(cygpath -m "$1")
	NK_FENETRE_CACHEE=1 NK_SONDE=1 NK_SONDE_HORS_ECRAN=1 NK_PLAN_SONDE="$w" NK_PLAN_APP_MUTATION="$2" NK_PLAN_MUTATION="$3" \
		NK_EVENEMENTS="$GESTES" timeout 300 "$EXE" "$w/plan.nkplan" "--backend=$DORSAL" > "$1/console.txt" 2>&1
	# (25/12, lot 3) 300 s au lieu de 180 : 145 images, et deux passes du banc 11 ont touché 180 s sur la machine chargée
	echo $?
}

vert=1
c=$(lancer "$SORTIE/normale" "" "")
v=$(verifier "$SORTIE/normale")
echo "normale (code $c) : $v"
[ "$v" = "OK" ] || vert=0

c=$(lancer "$SORTIE/reglage_debranche" "reglage_debranche" "")
j="$SORTIE/reglage_debranche/journal.txt"
v=$(verifier "$SORTIE/reglage_debranche")
if grep -q "^VERDICT plan_niveau=identique plan_masse=identique volume=identique volume_boites=identique volume_acroteres=identique" "$j" &&
	grep -q "^REGLAGES acrotere=0 hauteur_niveau=0 cote_rue=0" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve reglage_debranche (code $c) : plan et volume identiques, verification $v (attendu)"
else
	echo "contre-epreuve reglage_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

c=$(lancer "$SORTIE/ecrivain_oublie" "" "forme_ecrivain_oublie")
j="$SORTIE/ecrivain_oublie/journal.txt"
if grep -q "^ALLER_RETOUR different" "$j" && grep -q "^RELU different" "$j"; then
	echo "contre-epreuve forme_ecrivain_oublie (code $c) : aller-retour et relecture rouges (attendu)"
else
	echo "contre-epreuve forme_ecrivain_oublie (code $c) : NE ROUGIT PAS"
	vert=0
fi

# (24/12) la souris débranchée : les pièces n'ont pas bougé, le plan est identique, la vérification rougit
c=$(lancer "$SORTIE/souris_debranchee" "souris_debranchee" "")
j="$SORTIE/souris_debranchee/journal.txt"
v=$(verifier "$SORTIE/souris_debranchee")
if grep -q "^SOURIS_APRES sejour=60000,80000,140000,150000 ch=140000,80000,180000,120000 .* plan=identique volume=identique" "$j" &&
	[ "$v" != "OK" ]; then
	echo "contre-epreuve souris_debranchee (code $c) : pieces immobiles, plan et volume identiques, verification $v (attendu)"
else
	echo "contre-epreuve souris_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (24/12) l'enregistrement débranché : Ctrl+S n'écrit rien, le fichier relu garde le séjour d'avant
c=$(lancer "$SORTIE/enregistrer_debranche" "enregistrer_debranche" "")
j="$SORTIE/enregistrer_debranche/journal.txt"
v=$(verifier "$SORTIE/enregistrer_debranche")
if grep -q "^ENREGISTRE_CLAVIER different modifie=1 relu_sejour=60000,80000,140000,150000" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve enregistrer_debranche (code $c) : fichier inchange, verification $v (attendu)"
else
	echo "contre-epreuve enregistrer_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (24/12) l'annulation débranchée : Ctrl+Z ne fait rien, le séjour garde le mur glissé
c=$(lancer "$SORTIE/annuler_debranche" "annuler_debranche" "")
j="$SORTIE/annuler_debranche/journal.txt"
v=$(verifier "$SORTIE/annuler_debranche")
if grep -q "^ANNULE sejour=60000,80000,130000,150000 .* reste=4" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve annuler_debranche (code $c) : mur toujours glisse, verification $v (attendu)"
else
	echo "contre-epreuve annuler_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (24/12) la hauteur brute (AvailHeight seul, l'erreur du premier banc) : les vues sortent de la fenêtre
c=$(lancer "$SORTIE/hauteur_brute" "hauteur_brute" "")
j="$SORTIE/hauteur_brute/journal.txt"
v=$(verifier "$SORTIE/hauteur_brute")
if grep -q "^VUES .* dedans=0" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve hauteur_brute (code $c) : vues hors de la fenetre, verification $v (attendu)"
else
	echo "contre-epreuve hauteur_brute (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

PIECE_IMMOBILE="^PIECE_APRES loc=350000,180000,390000,220000 porte_loc=v,350000,200000,9000 .* plan=identique volume=identique"
# (24/12, lot 2) la pièce glissée débranchée : le local reste où il était, avec sa porte
c=$(lancer "$SORTIE/piece_debranchee" "piece_debranchee" "")
j="$SORTIE/piece_debranchee/journal.txt"
v=$(verifier "$SORTIE/piece_debranchee")
if grep -q "$PIECE_IMMOBILE" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve piece_debranchee (code $c) : local immobile, verification $v (attendu)"
else
	echo "contre-epreuve piece_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (24/12, lot 2) les outils débranchés : ni fenêtre ni porte posée
c=$(lancer "$SORTIE/outil_debranche" "outil_debranche" "")
j="$SORTIE/outil_debranche/journal.txt"
v=$(verifier "$SORTIE/outil_debranche")
if grep -q "^FENETRE_POSEE fenetres_esc=aucune portes=4 fenetres=3" "$j" && grep -q "^PORTE_POSEE outil=1 portes_ch_esc=aucune portes=4" "$j" &&
	[ "$v" != "OK" ]; then
	echo "contre-epreuve outil_debranche (code $c) : rien de pose, verification $v (attendu)"
else
	echo "contre-epreuve outil_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (24/12, lot 2) la règle du trou d'avant (une seule boîte par niveau) : « à revoir » dès l'ouverture
c=$(lancer "$SORTIE/trou_boite_unique" "" "trou_boite_unique")
j="$SORTIE/trou_boite_unique/journal.txt"
v=$(verifier "$SORTIE/trou_boite_unique")
if grep -q "^REGLES_OUVERTURE ok=0" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve trou_boite_unique (code $c) : regles a revoir des l'ouverture, verification $v (attendu)"
else
	echo "contre-epreuve trou_boite_unique (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (25/12, lot 3) le refus sauté : le rangement lâché sur le séjour est accepté, il descend de 1 m
c=$(lancer "$SORTIE/chevauchement_admis" "chevauchement_admis" "")
j="$SORTIE/chevauchement_admis/journal.txt"
v=$(verifier "$SORTIE/chevauchement_admis")
if grep -q "^REFUS outil=0 rang=60000,140000,120000,160000 " "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve chevauchement_admis (code $c) : rangement pose sur le sejour, verification $v (attendu)"
else
	echo "contre-epreuve chevauchement_admis (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (25/12, lot 3) l'ajout et le retrait débranchés : le rangement reste, aucune pièce p1
c=$(lancer "$SORTIE/pieces_debranchees" "pieces_debranchees" "")
j="$SORTIE/pieces_debranchees/journal.txt"
v=$(verifier "$SORTIE/pieces_debranchees")
if grep -q "^PIECE_RETIREE rang=60000,150000,120000,170000 " "$j" && grep -q "^PIECE_AJOUTEE p1=absente " "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve pieces_debranchees (code $c) : rien retire ni ajoute, verification $v (attendu)"
else
	echo "contre-epreuve pieces_debranchees (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (25/12, lot 3) le fantôme débranché : rien n'est montré sous la souris avant le clic
c=$(lancer "$SORTIE/fantome_debranche" "fantome_debranche" "")
j="$SORTIE/fantome_debranche/journal.txt"
v=$(verifier "$SORTIE/fantome_debranche")
if grep -q "^FANTOME_ADMIS outil=2 fantome=0 " "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve fantome_debranche (code $c) : aucun fantome, verification $v (attendu)"
else
	echo "contre-epreuve fantome_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (25/12, lot 3) le fantôme sans pause (le comportement d'avant) : « Refusé » sur la porte à peine posée
c=$(lancer "$SORTIE/fantome_sans_pause" "fantome_sans_pause" "")
j="$SORTIE/fantome_sans_pause/journal.txt"
v=$(verifier "$SORTIE/fantome_sans_pause")
if grep -q "^FANTOME_APRES_POSE quoi=porte fantome=1 admis=0 raison=Refusé : la porte mordrait" "$j" && [ "$v" != "OK" ]; then
	echo "contre-epreuve fantome_sans_pause (code $c) : refus ecrit sur la porte posee, verification $v (attendu)"
else
	echo "contre-epreuve fantome_sans_pause (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (25/12, lot 3) le panneau des réglages ancré avant le premier tour de la coquille (le défaut du banc 14) : en onglet
c=$(lancer "$SORTIE/reglages_au_depart" "reglages_au_depart" "")
j="$SORTIE/reglages_au_depart/journal.txt"
v=$(verifier "$SORTIE/reglages_au_depart")
if echo "$v" | grep -q " reglages_a_gauche"; then
	echo "contre-epreuve reglages_au_depart (code $c) : reglages en onglet, verification $v (attendu)"
else
	echo "contre-epreuve reglages_au_depart (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12) la poignée du volume débranchée : elle ne se saisit pas, le glisser tourne la caméra, la hauteur ne bouge pas
c=$(lancer "$SORTIE/poignee_debranchee" "poignee_debranchee" "")
v=$(verifier "$SORTIE/poignee_debranchee")
if echo "$v" | grep -q " poignee_pendant"; then
	echo "contre-epreuve poignee_debranchee (code $c) : poignee jamais tenue, verification $v (attendu)"
else
	echo "contre-epreuve poignee_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 5) le mur ne se double pas
c=$(lancer "$SORTIE/doubler_debranche" "doubler_debranche" "")
v=$(verifier "$SORTIE/doubler_debranche")
if echo "$v" | grep -q " mur_double" && echo "$v" | grep -q " mur_bouton"; then
	echo "contre-epreuve doubler_debranche (code $c) : aucun mur parallele, verification $v (attendu)"
else
	echo "contre-epreuve doubler_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 5) le double-clic ne remplit plus rien
c=$(lancer "$SORTIE/double_clic_debranche" "double_clic_debranche" "")
v=$(verifier "$SORTIE/double_clic_debranche")
if echo "$v" | grep -q " vide_rempli"; then
	echo "contre-epreuve double_clic_debranche (code $c) : le vide reste vide, verification $v (attendu)"
else
	echo "contre-epreuve double_clic_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 5) l'étiquette du curseur reste sur la cote
c=$(lancer "$SORTIE/etiquette_sur_cote" "etiquette_sur_cote" "")
v=$(verifier "$SORTIE/etiquette_sur_cote")
if echo "$v" | grep -q " etiquette_cote"; then
	echo "contre-epreuve etiquette_sur_cote (code $c) : etiquette sur la cote, verification $v (attendu)"
else
	echo "contre-epreuve etiquette_sur_cote (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 6) la hauteur d'un mur débranchée : ni muret, ni haut tiré
c=$(lancer "$SORTIE/hauteur_mur_debranchee" "hauteur_mur_debranchee" "")
v=$(verifier "$SORTIE/hauteur_mur_debranchee")
if echo "$v" | grep -q " mur_muret" && echo "$v" | grep -q " mur_tire"; then
	echo "contre-epreuve hauteur_mur_debranchee (code $c) : tous les murs a leur hauteur, verification $v (attendu)"
else
	echo "contre-epreuve hauteur_mur_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 4) la longueur tapée ignorée au tracé et au mur glissé : les mesures restent celles de la souris
c=$(lancer "$SORTIE/saisie_trace_ignoree" "saisie_trace_ignoree" "")
v=$(verifier "$SORTIE/saisie_trace_ignoree")
if echo "$v" | grep -q " trace_tape" && echo "$v" | grep -q " piece_tapee" && echo "$v" | grep -q " mur_tape"; then
	echo "contre-epreuve saisie_trace_ignoree (code $c) : longueurs tapees perdues, verification $v (attendu)"
else
	echo "contre-epreuve saisie_trace_ignoree (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 4) Maj ignorée : la largeur suit la souris
c=$(lancer "$SORTIE/maj_ignoree" "maj_ignoree" "")
v=$(verifier "$SORTIE/maj_ignoree")
if echo "$v" | grep -q " trace_maj"; then
	echo "contre-epreuve maj_ignoree (code $c) : rien n'est fige, verification $v (attendu)"
else
	echo "contre-epreuve maj_ignoree (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 3) les lignes de guidage débranchées : ni calage sur le prolongement d'un mur, ni mur parallèle
c=$(lancer "$SORTIE/guides_debranches" "guides_debranches" "")
v=$(verifier "$SORTIE/guides_debranches")
if echo "$v" | grep -q " guides_survol" && echo "$v" | grep -q " guide_mur"; then
	echo "contre-epreuve guides_debranches (code $c) : aucun guide, verification $v (attendu)"
else
	echo "contre-epreuve guides_debranches (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 2) l'accrochage débranché : les coins restent au pas de la souris, ni extrémité, ni grille, ni carré
c=$(lancer "$SORTIE/accrochage_debranche" "accrochage_debranche" "")
v=$(verifier "$SORTIE/accrochage_debranche")
if echo "$v" | grep -q " accroche_extremite" && echo "$v" | grep -q " trace_accroche" && echo "$v" | grep -q " trace_carre"; then
	echo "contre-epreuve accrochage_debranche (code $c) : rien n'accroche, verification $v (attendu)"
else
	echo "contre-epreuve accrochage_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12) le pousser-tirer débranché : rien ne change, ni le mur, ni l'ouverture, ni le sol
c=$(lancer "$SORTIE/pousser_debranche" "pousser_debranche" "")
v=$(verifier "$SORTIE/pousser_debranche")
if echo "$v" | grep -q " pousse_mur" && echo "$v" | grep -q " pousse_sol"; then
	echo "contre-epreuve pousser_debranche (code $c) : rien ne bouge, verification $v (attendu)"
else
	echo "contre-epreuve pousser_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12) la longueur tapée ignorée : le mur prend le geste (0,10 m), pas les 1,25 m tapés
c=$(lancer "$SORTIE/saisie_ignoree" "saisie_ignoree" "")
v=$(verifier "$SORTIE/saisie_ignoree")
if echo "$v" | grep -q " pousse_saisie"; then
	echo "contre-epreuve saisie_ignoree (code $c) : longueur tapee perdue, verification $v (attendu)"
else
	echo "contre-epreuve saisie_ignoree (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12) la hauteur glissée sans le pas de 5 cm : le changement n'est plus un multiple de 500 unités
c=$(lancer "$SORTIE/poignee_sans_pas" "poignee_sans_pas" "")
v=$(verifier "$SORTIE/poignee_sans_pas")
if echo "$v" | grep -q " poignee_appliquee"; then
	echo "contre-epreuve poignee_sans_pas (code $c) : hauteur hors du pas, verification $v (attendu)"
else
	echo "contre-epreuve poignee_sans_pas (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12) « Enregistrer sous... » toujours sur la ligne d'« Enregistrer » (le défaut du banc 15) : coupé par le bord
c=$(lancer "$SORTIE/sous_coupe" "sous_coupe" "")
v=$(verifier "$SORTIE/sous_coupe")
if echo "$v" | grep -q " boutons_coupes"; then
	echo "contre-epreuve sous_coupe (code $c) : bouton coupe, verification $v (attendu)"
else
	echo "contre-epreuve sous_coupe (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12) l'étiquette au milieu de la pièce même sur son escalier (le défaut du banc 15) : « Tour » sous la flèche
c=$(lancer "$SORTIE/etiquette_sur_escalier" "etiquette_sur_escalier" "")
v=$(verifier "$SORTIE/etiquette_sur_escalier")
if echo "$v" | grep -q " tour_sur_escalier"; then
	echo "contre-epreuve etiquette_sur_escalier (code $c) : Tour sur l'escalier, verification $v (attendu)"
else
	echo "contre-epreuve etiquette_sur_escalier (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 7) LA COPIE D'UN NIVEAU débranchée : aucune copie (au-dessus, bâtiment neuf, sur la maison)
c=$(lancer "$SORTIE/duplication_debranchee" "duplication_debranchee" "")
v=$(verifier "$SORTIE/duplication_debranchee")
# « copie_sur » seul, pas « copie_sur_avant » (en fin de ligne il n'est suivi d'aucune espace : banc 7)
if echo "$v" | grep -q " copie_dessus" && echo "$v" | grep -q " copie_neuf" && echo "$v" | grep -Eq " copie_sur( |$)"; then
	echo "contre-epreuve duplication_debranchee (code $c) : aucune copie, verification $v (attendu)"
else
	echo "contre-epreuve duplication_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 7) les niveaux du dessus ne montent pas : la copie les recouvre (sols à 3,50 et 6,30 m au lieu de 7 et 9,80 m)
c=$(lancer "$SORTIE/niveaux_non_decales" "niveaux_non_decales" "")
v=$(verifier "$SORTIE/niveaux_non_decales")
if echo "$v" | grep -q " copie_dessus"; then
	echo "contre-epreuve niveaux_non_decales (code $c) : niveaux recouverts, verification $v (attendu)"
else
	echo "contre-epreuve niveaux_non_decales (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 7) la copie sans les hauteurs des murs : le muret reste sur la source seule
c=$(lancer "$SORTIE/copie_sans_hauteurs" "copie_sans_hauteurs" "")
v=$(verifier "$SORTIE/copie_sans_hauteurs")
if echo "$v" | grep -q " copie_dessus"; then
	echo "contre-epreuve copie_sans_hauteurs (code $c) : muret perdu, verification $v (attendu)"
else
	echo "contre-epreuve copie_sans_hauteurs (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 7) le décalage oublie les formes (la tour, l'escalier, le kiosque, les toits restent où ils étaient)
c=$(lancer "$SORTIE/translation_incomplete" "translation_incomplete" "")
v=$(verifier "$SORTIE/translation_incomplete")
if echo "$v" | grep -q " copie_neuf" && echo "$v" | grep -Eq " copie_sur( |$)"; then
	echo "contre-epreuve translation_incomplete (code $c) : formes non decalees, verification $v (attendu)"
else
	echo "contre-epreuve translation_incomplete (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 8) l'ouverture tracée débranchée : le relâchement ne pose rien (ni la fenêtre, ni la porte)
c=$(lancer "$SORTIE/trace_mur_debranche" "trace_mur_debranche" "")
v=$(verifier "$SORTIE/trace_mur_debranche")
# (avant le 27/12, lot 10 : sans elev_posee ; la pose de l'élévation passe par la même porte)
if echo "$v" | grep -Eq " fenetre_tracee( |$)" && echo "$v" | grep -Eq " porte_tracee( |$)" && echo "$v" | grep -Eq " elev_posee( |$)"; then
	echo "contre-epreuve trace_mur_debranche (code $c) : rien de pose, verification $v (attendu)"
else
	echo "contre-epreuve trace_mur_debranche (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (26/12, lot 8) les cotes du tracé absentes : aucune cote dessinée pendant le geste (le compteur reste à 0)
c=$(lancer "$SORTIE/cotes_trace_absentes" "cotes_trace_absentes" "")
v=$(verifier "$SORTIE/cotes_trace_absentes")
if echo "$v" | grep -Eq " trace_fenetre( |$)" && echo "$v" | grep -Eq " trace_porte( |$)"; then
	echo "contre-epreuve cotes_trace_absentes (code $c) : aucune cote, verification $v (attendu)"
else
	echo "contre-epreuve cotes_trace_absentes (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (27/12, lot 9) la fenêtre en colonne débranchée : rien ne se cale (13,60 et 7,60 restent, aucun pointillé)
c=$(lancer "$SORTIE/colonne_debranchee" "colonne_debranchee" "")
v=$(verifier "$SORTIE/colonne_debranchee")
# (avant le 27/12, lot 10 : sans elev_colonne)
if echo "$v" | grep -Eq " colonne_dessus( |$)" && echo "$v" | grep -Eq " colonne_trace( |$)" && echo "$v" | grep -Eq " colonne_plan( |$)" &&
	echo "$v" | grep -Eq " elev_colonne( |$)"; then
	echo "contre-epreuve colonne_debranchee (code $c) : rien ne se cale, verification $v (attendu)"
else
	echo "contre-epreuve colonne_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (27/12, lot 10) l'élévation débranchée : aucune vue de face ne s'ouvre (ni du plan, ni du volume, ni du panneau)
c=$(lancer "$SORTIE/elevation_debranchee" "elevation_debranchee" "")
v=$(verifier "$SORTIE/elevation_debranchee")
if echo "$v" | grep -Eq " elev_ouverte( |$)" && echo "$v" | grep -Eq " elev_posee( |$)" && echo "$v" | grep -Eq " elev_volume( |$)"; then
	echo "contre-epreuve elevation_debranchee (code $c) : aucune vue de face, verification $v (attendu)"
else
	echo "contre-epreuve elevation_debranchee (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (27/12, lot 10) les cotes de l'élévation absentes : aucune cote dessinée pendant le tracé à plat
c=$(lancer "$SORTIE/cotes_elevation_absentes" "cotes_elevation_absentes" "")
v=$(verifier "$SORTIE/cotes_elevation_absentes")
if echo "$v" | grep -Eq " elev_trace( |$)" && echo "$v" | grep -Eq " elev_colonne( |$)"; then
	echo "contre-epreuve cotes_elevation_absentes (code $c) : aucune cote, verification $v (attendu)"
else
	echo "contre-epreuve cotes_elevation_absentes (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

# (27/12, lot 10) l'élévation en miroir : le mur vu à l'envers (gauche et droite échangées) ; le sens de l'écran n'est plus
# celui du volume
c=$(lancer "$SORTIE/elevation_miroir" "elevation_miroir" "")
v=$(verifier "$SORTIE/elevation_miroir")
if echo "$v" | grep -Eq " elev_sens( |$)" && echo "$v" | grep -Eq " elev_ouverte( |$)"; then
	echo "contre-epreuve elevation_miroir (code $c) : mur vu a l'envers, verification $v (attendu)"
else
	echo "contre-epreuve elevation_miroir (code $c) : NE ROUGIT PAS ($v)"
	vert=0
fi

[ $vert = 1 ] && { echo "BANC VERT"; exit 0; }
echo "BANC ROUGE"
exit 1
