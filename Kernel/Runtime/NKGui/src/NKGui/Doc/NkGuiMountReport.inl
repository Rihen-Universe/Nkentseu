/**
 * @file NkGuiMountReport.inl
 * @brief Le monteur, ce qu'il rend et ce qu'il garde : l'élément monté, le compte rendu du montage et l'état
 *        gardé d'une image à l'autre.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// =====================================================================
		//  CE QUE LE MONTAGE A PRODUIT -- de quoi mesurer sans regarder l'ecran
		// =====================================================================
		/**
		 * @struct NkGuiMountItem
		 * @brief Un widget monte, avec le rectangle qu'il a REELLEMENT pris.
		 */
		struct NkGuiMountItem {
				NkString id;   ///< l'identifiant du fichier (`"colonne"`)
				NkString role; ///< le mot qui ouvre le bloc (`"VBox"`)
				NkRect rect;   ///< ce que le layout lui a donne
				uint32 depth = 0;
				bool container = false;
				/// L'axe du conteneur QUI LE PORTE. Deux widgets d'une `HBox`
				/// partagent leur `y` : sans cette information, tout releve
				/// d'empilement vertical les compte comme un chevauchement.
				bool horizontalAxis = false;
				/// ⚠️ CE WIDGET SORT-IL DE LA REGION DE SON CONTENEUR ? Un COMPTE ne dit
				///    pas QUI : le premier releve a rendu 4 debordements sur la sonde du
				///    `Spacer` et 3 sur le temoin SANS `Spacer`. Sans le nom, on aurait
				///    attribue les quatre au `Spacer`.
				bool overflows = false;
				/// ⚠️ LA VALEUR REELLEMENT MONTEE, et elle existe parce qu'un
				///    releve de POSITIONS ne suffit pas. Le curseur de
				///    `01_panneau_reglages` a affiche 0.00 pour un fichier qui
				///    ecrit `min = 0.5` : la poignee, elle, etait au MEME pixel
				///    dans les deux cas (`SliderFloat` borne `tt` a [0,1], donc
				///    0.0 et 0.5 tombent tous deux a l'extremite gauche).
				///    **Un critere en pixels seul n'aurait pas pu rougir.**
				float32 value = 0.f;
				bool aValue = false;
				/// Vrai si un champ de saisie est VIDE -- donc si ce qu'on voit
				/// dedans est une invite, et non une saisie.
				bool emptyField = false;
		};

		/**
		 * @struct NkGuiMountReport
		 * @brief Le releve d'un montage. Tout y est compte et nomme : un banc qui n'a
		 * monte aucun widget doit annoncer autre chose qu'un banc qui les a tous
		 * montes.
		 */
		struct NkGuiMountReport {
				uint32 sections = 0;		///< sections de premier niveau lues
				uint32 widgets = 0;			///< blocs de role widget rencontres
				uint32 mounted = 0;			///< ceux qui ont appele une fonction NKGui
				uint32 behaviors = 0;		///< blocs de section `behavior`
				uint32 animations = 0;		///< blocs de section `animation`
				uint32 unknownRoles = 0;	///< hors vocabulaire du document 7
				uint32 readAppearances = 0; ///< blocs `appearance` rencontres
				/// ⚠️ CE QUE L'APPARENCE AU REPOS A REELLEMENT PEINT (2026-09-17). Le
				///    monteur la COMPTAIT sans jamais l'appliquer : une demande de vert
				///    pur rendait 0 pixel vert sur 700 000 lus. Deux compteurs, pas un :
				///    « lue » ne dit pas « honoree ».
				uint32 paintedAppearances = 0;
				/// ⚠️ ET CELLES QU'ON NE SAIT PAS PEINDRE -- un `fill` sur un role sans
				///    surface (`Group`, `Spacer`, `Text`...), ou une propriete que ce
				///    monteur ne rend pas (`radius`, `shadow`, `font`, `stroke`). Un repli
				///    MUET ferait passer un document a moitie honore pour un document
				///    honore : celui-ci se compte.
				uint32 unpaintedAppearances = 0;
				// ── LE DEBORDEMENT (2026-09-17) ──────────────────────────────
				/// ⚠️ PERSONNE NE REGARDAIT SI UN WIDGET SORT DE SA REGION. Le montage
				///    restait VERT pendant que l'image montrait un bouton a cheval sur le
				///    bord du panneau (mesure du 17/09 : un `Spacer` sans taille vaut 120 px
				///    en dur dans un flux horizontal, et pousse son voisin dehors). C'est la
				///    famille du texte coupe : *la mesure qui manquait*, pas le pixel.
				uint32 overflows = 0;
				/// ⚠️ UN `Spacer` SANS `size` VEUT DIRE « PRENDS LA PLACE QUI RESTE », et
				///    ce monteur ne sait pas l'honorer : pousser le voisin jusqu'au bord
				///    demanderait de connaitre SA largeur avant de le monter, donc deux
				///    passes. Il ne lui invente plus 120 px pour autant. Compte, et nomme.
				uint32 flexibleSpaces = 0;
				uint32 unappliedStates = 0; ///< `appearance(Hover)` et consorts
				// ── LES COULEURS QUE LE DOCUMENT DEMANDE (2026-09-26) ────────
				/// 🔴 POURQUOI CE RELEVE EXISTE. `paintedAppearances` et
				///    `unpaintedAppearances` comptent des APPELS, pas des PIXELS. Le
				///    26/09, `unpaintedAppearances` est tombe de 17 a 0 pendant que le
				///    compteur de contenu de la sonde ne bougeait pas d'un pixel : rien,
				///    dans le rapport, ne permettait de dire si une couleur DEMANDEE
				///    s'etait posee quelque part. *Un compteur vert n'est pas un rendu
				///    juste.*
				///
				/// ⚠️ CE N'EST PAS UN VERDICT, C'EST UNE LISTE. Le monteur ne sait pas
				///    lire l'image ; il dit seulement QUELLE couleur le document reclame
				///    et COMBIEN de fois. Celui qui rasterise compte ensuite ces
				///    couleurs-la dans les pixels. Les deux moities vivent dans deux
				///    binaires differents, et c'est ce qui donne sa valeur a l'accord.
				///
				/// ⚠️ ET LA CAPACITE EST FINIE, DONC LE DEBORDEMENT SE COMPTE. Une table
				///    pleine qui laisse tomber la 33e couleur EN SILENCE ferait declarer
				///    « toutes les couleurs sont peintes » a un relevé incomplet.
				static const uint32 kColorsMax = 48u;
				uint32 distinctColors = 0;				  ///< entrees remplies
				uint32 requestedColor[kColorsMax] = {};	  ///< RGBA empaquetee (R<<24…)
				uint32 colorOccurrences[kColorsMax] = {}; ///< combien de widgets la reclament
				uint32 overflowedColors = 0;			  ///< au-dela de la capacite
				/// ⚠️ UNE COULEUR TRANSLUCIDE NE SE RETROUVE PAS TELLE QUELLE DANS
				///    L'IMAGE : elle se melange a ce qui est dessous, et la chercher au
				///    pixel pres rendrait zero pour un rendu PARFAITEMENT juste. Elle est
				///    donc ECARTEE du releve -- et COMPTEE ici, pour que « ecartee » ne
				///    veuille jamais dire « oubliee ».
				uint32 translucentColors = 0;

				/**
				 * @fn NoteRequestedColor
				 * @brief Enregistre une couleur reclamee par un `fill`. Idempotent par couleur :
				 * c'est le COMPTE d'occurrences qui monte, pas la liste.
				 * @param r Composante rouge.
				 * @param v Composante verte.
				 * @param b Composante bleue.
				 */
				void NoteRequestedColor(uint8 r, uint8 v, uint8 b) {
					const uint32 key = ((uint32)r << 16) | ((uint32)v << 8) | (uint32)b;
					for (uint32 i = 0; i < distinctColors; ++i)
						if (requestedColor[i] == key) {
							++colorOccurrences[i];
							return;
						}
					if (distinctColors >= kColorsMax) {
						++overflowedColors;
						return;
					}
					requestedColor[distinctColors] = key;
					colorOccurrences[distinctColors] = 1u;
					++distinctColors;
				}

				// ── LE PLACEMENT PAR WIDGET (2026-09-14) ─────────────────────
				// `pos` est l'interrupteur : un widget qui l'ecrit est POSE.
				uint32 placedWidgets = 0;		 ///< widgets qui ecrivent `pos`
				uint32 honoredPlacements = 0; ///< ceux dont le rectangle monte EST celui-la
				/// ⚠️ UN RECTANGLE POSE MAIS NON CONSOMME. `SetNextItemRect` ne vaut
				///    que pour le PROCHAIN widget auto-place ; un role qui ne passe
				///    pas par `NextItemRect` le laisserait ARME pour le suivant. On
				///    le desarme et on le COMPTE, plutot que de contaminer le voisin.
				uint32 unconsumedSets = 0;
				/// Les FEUILLES qui ecrivent `pos` -- le seul denominateur qui ait un
				/// sens face a `posesHonores`. Un conteneur pose son rectangle dans son
				/// propre `case` et n'atteint jamais la comparaison.
				uint32 leafSets = 0;

				/// Le PREMIER placement qui ne rend pas le rectangle demande, avec
				/// ses chiffres. Un compteur seul ne dit pas si le defaut est dans
				/// le placement ou dans le controle ; ces deux rectangles, si.
				bool hasMismatchSet = false;
				NkString mismatchId;
				NkRect mismatchRequested = {0.f, 0.f, 0.f, 0.f};
				NkRect mismatchMounted = {0.f, 0.f, 0.f, 0.f};
				// ── LA ZONE HOTE (2026-09-17) ────────────────────────────────
				/// Les `Host` rencontres : une zone se compte, remplie ou non.
				uint32 hosts = 0;
				/// ⚠️ CELLES QUE PERSONNE N'A REMPLIES. Ce compteur est la raison d'etre
				///    du marqueur : une zone vide qui ne se compte pas se fait prendre
				///    pour un fond, et le document a l'air monte alors qu'il manque sa
				///    partie la plus importante.
				uint32 unfilledHosts = 0;
				/// Les listes qui NOMMENT une source (`bind`) et que personne n'a remplie.
				/// Meme raison que `unfilledHosts` : un arbre vide se fait prendre pour un
				/// arbre sans elements, et le document a l'air monte alors qu'il manque sa moitie.
				uint32 unfilledLists = 0;
				// ── LES MENUS (2026-09-26) ───────────────────────────────────
				/// Les `MenuBar` montees. Zero alors que le document en ecrit une =
				/// la bande n'a pas pris (region degeneree, ou `BeginMenuBar` refuse).
				uint32 menuBars = 0;
				/// Les `Menu` (titres) rencontres, ouverts ou non.
				uint32 menus = 0;
				/// ⚠️ CEUX QUI ETAIENT OUVERTS, et ce compteur existe parce que le
				///    contenu d'un menu FERME ne se monte pas -- c'est correct, mais
				///    sans ce chiffre un document dont aucun menu n'est deroule serait
				///    indiscernable d'un document dont les menus sont vides.
				uint32 openMenus = 0;
				/// Les `MenuItem` reellement soumis (donc dans un menu ouvert).
				uint32 elementsMenu = 0;
				/// ⚠️ UN `MenuItem` HORS D'UN MENU. NKGui ne sait pas le dessiner
				///    ailleurs que dans une chaine de menus ; le document peut
				///    l'ecrire n'importe ou. On le compte au lieu de le poser dans le
				///    flux, ou il aurait l'air d'un bouton qui n'en est pas un.
				uint32 menuElementsOutsideMenu = 0;
				/// ⚠️ LES ATTRIBUTS QUE LE FORMAT ECRIT ET QUE CE MONTEUR NE REND PAS.
				///    Aujourd'hui : le `sizes` d'une `Grid` (NKGui ne prend que le NOMBRE
				///    de colonnes). Un tel attribut ne fait pas REFUSER le document -- il
				///    le fait rendre AUTREMENT que demande, ce qui est le silence le plus
				///    couteux des deux. Il se compte donc, comme `unappliedStates`.
				uint32 unhonoredAttributes = 0;
				/// Les ZONES d'ancrage declarees par le document.
				uint32 zones = 0;
				/// ⚠️ CELLES QUE L'APPLICATION NE FOURNIT PAS. C'est le troisieme pire
				///    resultat du format -- un document dont les noms de zone ne
				///    correspondent a rien -- et il ne doit jamais etre silencieux.
				uint32 zonesWithoutPanel = 0;
				uint32 modals = 0; ///< `Window { modal = true }` rencontres
				/// Les drapeaux d'INTERACTION (`NoMove`, `NoResize`, `NoClose`,
				/// `NoScrollbar`) : ce monteur monte l'etat AU REPOS, il n'a aucune
				/// interaction a empecher. Comptes, jamais fait semblant.
				uint32 unappliedFlags = 0;
				/// Combien d'images ont VU une fenetre se deplacer sous le geste. Ce
				/// n'est pas « combien de fenetres sont deplacables » : c'est le
				/// GESTE, et il vaut zero tant que personne ne traîne rien.
				uint32 movedWindows = 0;
				// ── L'INFOBULLE ET LE RACCOURCI (2026-09-27) ─────────────────
				/// ⚠️ DEUX COMPTEURS, PAS UN, et ils ne disent pas la meme chose.
				///    `shownShortcuts` compte les widgets qui DECLARENT un
				///    `shortcut` : il ne depend pas de la souris, donc un document
				///    se juge sans elle. `tooltipsSet` compte les infobulles
				///    REELLEMENT posees, ce qui exige un survol -- il vaut zero sur
				///    un montage au repos, et c'est normal.
				///
				///    Les confondre aurait fait croire qu'aucune infobulle n'existe
				///    dans un document qui en porte cent.
				uint32 shownShortcuts = 0;
				uint32 tooltipsSet = 0;
				/// Les widgets que `visible = false` — ou un `hide` — a retires du
				/// montage. ⚠️ Compte, parce qu'un document dont la moitie disparait
				/// doit pouvoir se LIRE dans le releve : sans ce chiffre, un `hide`
				/// de trop ressemble a un document plus pauvre.
				uint32 invisible = 0;
				/// Les `icon` demandes, et ceux que le jeu d'icones n'a pas su
				/// rendre. ⚠️ Le second n'est pas « pas d'icone » : c'est « une
				/// icone a ete demandee et le glyphe manque » -- le jeu distingue
				/// deja `Glyph` de `Fallback`, et un carre muet est exactement le
				/// defaut que ce compteur existe pour rendre visible.
				uint32 requestedIcons = 0;
				uint32 missingIcons = 0;
				/// LES IMAGES (27/09). Meme forme que les icones, et pour la meme
				/// raison : une image demandee qui ne se peint pas doit se COMPTER.
				/// ⚠️ `unresolvedImages` INCREMENTE AUSSI `unhonoredAttributes`, et
				///    ce n'est pas un double comptage : le premier dit « cette image
				///    manque », le second « ce document a demande quelque chose qui
				///    n'est pas arrive ». Les bancs qui surveillent le second depuis
				///    des mois continuent donc de voir la perte -- retirer
				///    l'increment aurait rendu MUET un defaut qu'ils attrapaient.
				///    Le detail des causes (fichier absent, hote pas pret,
				///    televersement echoue) vit dans `NkGuiImagesSnapshot()`.
				uint32 paintedImages = 0;
				uint32 unresolvedImages = 0;
				/// LES EVENEMENTS EXPOSES (27/09) : combien de widgets ont remis au
				/// moins un evenement a un ecouteur, pendant cette image.
				/// ⚠️ CE N'EST PAS LE NOMBRE D'EVENEMENTS. Un widget qui recoit un
				///    deplacement, un appui et une molette dans la meme image compte
				///    UNE fois. Le detail par evenement vit dans la table elle-meme
				///    (`servis`, `traites`, `noRecipient`) -- deux compteurs pour
				///    deux questions, et les melanger rendrait les deux illisibles.
				uint32 exposedEvents = 0;
				/// LES TOILES (27/09). `unfilledCanvases` a la meme fonction que
				/// `unfilledHosts` : une toile que personne ne peint se SIGNALE.
				/// ⚠️ `zoomedCanvases` ET `movedCanvases` NE SONT PAS DE LA
				///    STATISTIQUE : ce sont les deux seuls chiffres qui disent que les
				///    GESTES ont eu un effet. Sans eux, une toile qui s'affiche mais ne
				///    bouge plus aurait exactement le meme releve qu'une toile saine.
				uint32 canvases = 0;
				uint32 unfilledCanvases = 0;
				uint32 zoomedCanvases = 0;
				uint32 movedCanvases = 0;
				/// LES CONTENEURS ET LEUR TAILLE, EN FLUX (27/09).
				/// ⚠️ DEUX CHIFFRES PARCE QU'IL Y A DEUX SITUATIONS, ET UNE SEULE EST
				///    UN DEFAUT. `containersFlowSize` compte ceux qui DECLARENT
				///    `size` et decoupent desormais leur rectangle dans le flux --
				///    avant le 27/09 ce `size` n'etait lu par personne et deux `Panel`
				///    freres se repeignaient l'un l'autre, exactement.
				///    `containersWithoutSize` compte ceux qui ne disent NI `size` NI
				///    `sizeRel` : ils prennent « tout ce qui reste », ce qui est juste
				///    pour le dernier et ambigu des qu'il a un frere. Les additionner
				///    aurait rendu le defaut invisible dans le total.
				uint32 containersFlowSize = 0;
				uint32 containersWithoutSize = 0;
				/// Un conteneur qui DECLARE `size` et dont la brique ne sait pas
				/// prendre de rectangle. Aujourd'hui : `Table`, parce que
				/// `BeginTable` tient sa propre mise en page de colonnes.
				///
				/// ⚠️ IL EXISTE POUR NE PAS REFAIRE LE DEFAUT QU'ON VIENT DE
				///    CORRIGER. `size` ignore en silence, c'est exactement ce que
				///    `Window`/`Panel` faisaient jusqu'au 27/09 : le document
				///    demandait une taille, personne ne la lisait, et rien ne le
				///    disait. Ici la taille n'est pas honoree non plus — mais elle
				///    est COMPTEE, donc le document peut savoir qu'il demande
				///    quelque chose que l'outil ne tient pas.
				uint32 unhonoredSizes = 0;
				/// P10 : les zones d'un `DockSpace` placees par la section `layout` du
				/// document (`dock "outils" left 0.16`).
				///
				/// 🔴 IL EXISTE PARCE QUE `layout` N'ETAIT LU PAR PERSONNE. Le lecteur
				///    `NkGuiReadLayouts` etait ecrit, valide et compte depuis le
				///    27/09 au matin — et son SEUL appelant etait un banc. Le monteur ne
				///    l'appelait jamais. Ce chiffre est ce qui separe « la section est
				///    analysee » de « la section AGIT » : un lecteur prouve par un banc ne
				///    prouve pas que le produit s'en sert.
				uint32 dockedZones = 0;
				/// Les menus contextuels que l'hote a OUVERTS, et ceux qui restent
				/// fermes faute de crochet.
				///
				/// ⚠️ DEUX CHIFFRES, ET C'EST LE REFUS D'ORIGINE QUI LES EXIGE. Il disait
				///    qu'un role invisible par construction serait pire qu'un role
				///    refuse, « parce qu'il se compterait parmi les montes et que
				///    personne n'irait chercher pourquoi rien n'apparait ». Un seul total
				///    aurait fait exactement cela : `contextMenusWithoutHost` est le
				///    chiffre qui dit « ce document declare un menu que personne
				///    n'ouvrira jamais ».
				uint32 openContextMenus = 0;
				uint32 contextMenusWithoutHost = 0;
				/// P7 : les `CurveField` rencontres, ceux que l'hote n'a pas servis, et
				/// les points qu'un geste a REELLEMENT deplaces.
				///
				/// ⚠️ LE TROISIEME EST LE SEUL QUI PROUVE L'EDITION. `courbes` monte pour
				///    une courbe seulement DESSINEE, et c'est precisement ce que le
				///    document 09 §P7 refuse (« `Chart` n'est pas editable »). Un banc qui
				///    ne compterait que les deux premiers serait vert sur un champ de
				///    courbe qu'on ne peut pas toucher.
				uint32 curves = 0;
				uint32 curvesWithoutHost = 0;
				uint32 movedCurvePoints = 0;
				/// P27 : les widgets qu'une cible a ECARTES, et les noms de cible que le
				/// lecteur n'a pas reconnus.
				///
				/// 🔴 LE PREMIER DOIT FIGURER DANS LE VERDICT DES SONDES, A COTE DE
				///    `invisibles`. Un document qui ecrirait `platform = Mobile` partout
				///    donne, sur un PC, une fenetre PARFAITEMENT VIDE — et aucun message
				///    d'erreur, parce que rien n'est invalide. C'est le pire des silences :
				///    un document juste qui n'affiche rien. Sans ce chiffre, « mon
				///    interface a disparu » se cherche a la main.
				///
				/// ⚠️ ET LES DEUX SONT SEPARES PARCE QU'ILS ONT DEUX REMEDES. Un ecart
				///    voulu se corrige en changeant de cible d'apercu ; une cible inconnue
				///    se corrige dans le DOCUMENT, c'est une faute de frappe.
				uint32 discardedByPlatform = 0;
				uint32 unknownTargets = 0;
				/// Le montage par RACINE NOMMEE : celles qu'on a trouvees, et celles
				/// qu'on a demandees en vain — avec le DERNIER nom demande.
				///
				/// 🔴 LE NOM EST GARDE, ET C'EST LE POINT. Un appelant qui ignore le
				///    retour de `Monter(ctx, doc, "barre", ...)` monterait une region
				///    VIDE, sans aucune erreur, et chercherait a la main pourquoi sa
				///    barre a disparu. Une faute de frappe dans un nom de racine est la
				///    faute la plus probable de ce mecanisme ; un compteur sans le nom
				///    dirait qu'il manque quelque chose sans dire quoi.
				uint32 mountedRoots = 0;
				uint32 missingRoots = 0;
				NkString lastMissingRoot;
				/// Les quatre conteneurs du 27/09. `surimpressions` compte les
				/// `Overlay` ouverts ; `centrages` les `Center` qui ont VRAIMENT
				/// centre, et `impossibleCenterings` les enfants qui ne declarent pas
				/// leur taille.
				///
				/// 🔴 LES DEUX DERNIERS SONT SEPARES PARCE QU'UN `Center` PEUT
				///    PARFAITEMENT NE RIEN CENTRER. Une interface immediate ne connait
				///    la taille d'un enfant qu'APRES l'avoir monte ; ce role centre
				///    donc ce que le document DECLARE. Un enfant sans `size` n'est pas
				///    centre — et si ces deux chiffres n'en faisaient qu'un, un
				///    document entier pourrait etre colle en haut a gauche pendant
				///    qu'un compteur dirait « centre ».
				uint32 overlays = 0;
				uint32 centerings = 0;
				uint32 impossibleCenterings = 0;
				// ── LA SECTION `geometry` (document 2 §1 et §3) ───────────────
				uint32 shapes = 0;			///< blocs `shape` rencontres
				uint32 paintedShapes = 0;	///< celles dont la nature sait se peindre
				uint32 unpaintedShapes = 0; ///< `path`, `frame`, `image` sans texture
				NkVector<NkGuiMountItem> items;
				NkVector<NkString> sectionNames;
		};

		// =====================================================================
		//  L'ETAT -- il vit HORS du document, parce que le document DECRIT
		// =====================================================================
		/**
		 * @class NkGuiMountState
		 * @brief Les valeurs que les widgets editent (case cochee, valeur de
		 *        curseur, tampon de saisie), rangees par cle stable.
		 *
		 * ⚠️ DEUX PASSES, ET CE N'EST PAS UN CONFORT. `Checkbox` prend un `bool &`,
		 *    `SliderFloat` un `float32 &`. Si le magasin grandissait PENDANT le
		 *    montage, `NkVector` se reallouerait et ces references pointeraient
		 *    dans de la memoire liberee -- un defaut qui ne se voit pas tout de
		 *    suite et qui se voit tres mal ensuite. `Preparer()` recense donc
		 *    toutes les cles AVANT que la moindre reference ne soit prise, et le
		 *    montage n'ajoute plus rien. Pas de plafond, pas de capacite devinee.
		 */
		class NkGuiMountState {
			public:
				/**
				 * @struct Entry
				 * @brief L'état persistant d'un widget monté, par sa clé : booléen, nombre, texte et indices.
				 */
				struct Entry {
						NkString key;
						bool b = false;
						float32 f = 0.f;
						char text[256] = {0};
						/// Le deplacement acquis par un geste, en pixels, relatif a la
						/// position que le DOCUMENT donne. Une fenetre traînee vit ici :
						/// le fichier reste la position de depart, jamais la courante.
						NkVec2 move{0.f, 0.f};
						/// Vrai une fois la valeur initiale posee depuis le document.
						/// Sans lui, chaque trame ecraserait ce que l'utilisateur a
						/// change -- un champ que le document reinitialise sans cesse
						/// n'est pas editable.
						bool initialized = false;
						// ── CE QU'UN COMPORTEMENT PEUT CHANGER (27/09) ───────
						/// `show` / `hide` / `toggle` / `enable` / `disable` ecrivent
						/// ICI, et le monteur les lit a la place du document.
						///
						/// ⚠️ DEUX DRAPEAUX ET UN « QUELQU'UN L'A-T-IL DIT ? ». Sans
						///    `namedVisibility`, on ne distinguerait pas « le document
						///    dit visible » de « personne n'a rien dit » : la valeur
						///    du document serait ecrasee des la premiere image par un
						///    defaut, et `visible = false` ecrit dans le fichier
						///    n'aurait plus aucun effet.
						bool visible = true;
						bool namedVisibility = false;
						bool active = true;
						bool namedActivity = false;
						/// La raison d'un `disable x because "..."`, lue au survol.
						/// ⚠️ Un element grise SANS raison est ce que la famille
						///    interdit (doc 3 §14quater) : ce champ existe pour que la
						///    raison VOYAGE jusqu'a l'infobulle.
						char reason[128] = {0};
						// ── CE QU'UN COMPORTEMENT PEUT CHANGER AUSSI (Rodolf, 27/09) ──
						/// L'ICONE et l'IMAGE posees par `set x.icon = ...` et
						/// `set x.image = ...`.
						///
						/// Pourquoi elles existent : un chevron d'accordeon qui passe de
						/// `>` a `v` est une ICONE dans la plupart des interfaces, et
						/// `set` ne savait poser que `text`, `value`, `checked`,
						/// `visible`, `enabled`. Un document devait donc ecrire DEUX
						/// widgets et les `show`/`hide` l'un apres l'autre : deux
						/// identifiants, deux entrees d'etat, et deux fois le risque
						/// d'en oublier un.
						///
						/// ⚠️ LEUR DRAPEAU « QUELQU'UN L'A-T-IL DIT ? », POUR LA MEME
						///    RAISON QUE `namedVisibility` juste au-dessus. Une chaine
						///    vide est une valeur LEGITIME (« retire l'icone ») : sans
						///    le drapeau on ne la distinguerait pas de « personne n'a
						///    rien dit », et l'icone ecrite dans le document serait
						///    effacee des la premiere image.
						char icon[128] = {0};
						bool namedIcon = false;
						char image[256] = {0};
						bool namedImage = false;
				};

				// ── P10 : LES DISPOSITIONS D'AMARRAGE DU DOCUMENT ────────────────
				// 🔴 ELLES ETAIENT LUES PAR PERSONNE — SAUF UN BANC. `NkGuiReadLayouts`
				//    existait depuis le 27/09 au matin et son SEUL appelant etait
				//    `NKGuiMonteTest` : le monteur ne l'appelait jamais, donc un document
				//    qui ecrivait `dock "outils" left 0.16` etait analyse, valide,
				//    compte... et ignore. *Un banc qui prouve son propre lecteur ne prouve
				//    pas que le produit s'en sert* — c'est la forme exacte de « declarer
				//    n'est pas livrer », et je l'avais annoncee comme livree.
				//
				// ⚠️ ELLES VIVENT DANS L'ETAT, PAS DANS LE RAPPORT. Le rapport dit ce
				//    qu'un montage a FAIT ; ceci est une ENTREE du montage, lue une fois
				//    par `Preparer`. Les mettre dans le rapport aurait fait d'un compte
				//    rendu une source de verite, et l'ordre des deux aurait fini par
				//    compter sans que rien ne le dise.
				NkVector<NkGuiLayoutRule> layouts;
				NkGuiLayoutsReport layoutReport;

				/**
				 * @fn ActiveLayout
				 * @brief La disposition a appliquer : celle que le document nomme `defaut`, ou
				 * la premiere s'il n'y en a pas. Rend nul quand le document n'en a aucune
				 * — et alors `DockSpace` garde son partage par fractions, inchange.
				 * ⚠️ P27 : LA CIBLE PASSE AVANT LE NOM, ET L'ORDRE EST LE POINT. Un
				 *    document qui porte `layout "defaut"` ET `layout "defaut"
				 *    { platform = Mobile }` doit rendre le SECOND sur un telephone,
				 *    alors que les deux portent le meme nom. Chercher d'abord « celle
				 *    qui s'appelle defaut » aurait rendu la premiere ecrite, c'est-a-dire
				 *    la version bureau, et le design mobile n'aurait jamais servi — un
				 *    document juste dont une moitie ne s'affiche nulle part.
				 *
				 * ⚠️ ET LE REPLI EST EXPLICITE, EN QUATRE TEMPS : (1) ma cible et le nom
				 *    `defaut`, (2) ma cible, quel que soit son nom, (3) `Toutes` et
				 *    `defaut`, (4) la premiere. Sans le temps (3), une cible sans
				 *    disposition propre n'aurait rien — alors que le document en a une
				 *    qui vaut partout.
				 * @return La disposition active, possédée par l'état, ou nul si le document n'en déclare aucune.
				 */
				const NkGuiLayoutRule *ActiveLayout() const noexcept {
					if (layouts.Size() == 0u)
						return nullptr;
					const NkGuiTarget here = NkGuiCurrentTarget();
					const uint32 n = (uint32)layouts.Size();
					for (uint32 i = 0; i < n; ++i)
						if (layouts[i].target == here && NkGWordEqual(NkStringView(layouts[i].name.CStr()), "defaut"))
							return &layouts[i];
					for (uint32 i = 0; i < n; ++i)
						if (layouts[i].target == here)
							return &layouts[i];
					for (uint32 i = 0; i < n; ++i)
						if (layouts[i].target == NkGuiTarget::NK_GuiTarget_All &&
							NkGWordEqual(NkStringView(layouts[i].name.CStr()), "defaut"))
							return &layouts[i];
					for (uint32 i = 0; i < n; ++i)
						if (layouts[i].target == NkGuiTarget::NK_GuiTarget_All)
							return &layouts[i];
					return &layouts[0];
				}

				/**
				 * @fn Docking
				 * @brief Le cote demande pour un panneau, dans la disposition active. Rend faux
				 * quand ce panneau n'y figure pas : « pas d'amarrage ecrit » et « amarre
				 * au centre » sont deux choses, et les confondre ferait disparaitre les
				 * zones que le document n'a pas nommees.
				 * ⚠️ ELLE PREND UN `const char *`, PAS UNE VUE, ET C'EST `NkGWordEqual` QUI
				 *    LE DICTE : sa signature est (vue, litteral). Comparer deux vues
				 *    aurait demande une SECONDE fonction de comparaison dans ce fichier,
				 *    c'est-a-dire deux facons de dire « meme nom ».
				 * @param panel Le nom du panneau.
				 * @param sideOut Reçoit le côté demandé.
				 * @param fractionOut Reçoit la fraction de la région, de 0 à 1.
				 * @return Faux sans disposition active, sans nom, ou si le panneau n'y est pas amarré.
				 */
				bool Docking(const char *panel, NkGuiSide &sideOut, float32 &fractionOut) const noexcept {
					const NkGuiLayoutRule *d = ActiveLayout();
					if (!d || !panel)
						return false;
					for (uint32 i = 0; i < (uint32)d->dockings.Size(); ++i) {
						if (!NkGWordEqual(NkStringView(d->dockings[i].panel.CStr()), panel))
							continue;
						sideOut = d->dockings[i].side;
						fractionOut = d->dockings[i].fraction;
						return true;
					}
					return false;
				}

				/**
				 * @fn Declare
				 * @brief Recense une cle (phase 1). Sans effet si elle existe deja.
				 * @param key La clé d'état.
				 */
				void Declare(NkStringView key) noexcept {
					if (Find(key) >= 0)
						return;
					Entry e;
					e.key = NkString(key);
					mE.PushBack(e);
				}

				/**
				 * @fn Get
				 * @brief Rend l'entree (phase 2). Jamais nulle APRES Declarer ; nulle sinon,
				 * et l'appelant doit le traiter plutot que de le supposer.
				 * @param key La clé d'état.
				 * @return L'entrée, possédée par l'état, ou nul si la clé n'a pas été déclarée.
				 */
				Entry *Get(NkStringView key) noexcept {
					const int32 i = Find(key);
					return i < 0 ? nullptr : &mE[(uint32)i];
				}

				/**
				 * @fn A
				 * @brief L'entree de rang `i`, ou nullptr hors bornes.
				 * ⚠️ AJOUTE LE 26/09 POUR `Changed`. NKGui ne dit jamais « cette
				 *    valeur vient de changer » : elle dit ce qu'elle vaut.
				 *    L'evenement se DEDUIT donc d'une comparaison avec l'image
				 *    precedente, et comparer demande de PARCOURIR. `Taille()`
				 *    existait sans rien pour lire ce qu'elle compte.
				 * @param i Le rang.
				 * @return L'entrée, ou nul hors des bornes.
				 */
				const Entry *A(uint32 i) const noexcept {
					return (i < (uint32)mE.Size()) ? &mE[i] : nullptr;
				}

				/**
				 * @fn Size
				 * @brief Nombre de clés d'état recensées.
				 * @return Le nombre d'entrées.
				 */
				uint32 Size() const noexcept {
					return (uint32)mE.Size();
				}

			private:
				int32 Find(NkStringView key) const noexcept {
					for (uint32 i = 0; i < (uint32)mE.Size(); ++i) {
						if (mE[i].key.Compare(NkString(key)) == 0)
							return (int32)i;
					}
					return -1;
				}

				NkVector<Entry> mE;
		};

