/**
 * @file NkGuiMountHooks.inl
 * @brief Le monteur, ce que l'hôte fournit : la vue et les crochets du montage.
 * @note Morceau de NkGuiMonteur.h (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// =====================================================================
		//  LE CROCHET D'EXECUTION -- et pourquoi il est ici et pas ailleurs
		// =====================================================================
		/**
		 * @brief Ce que le monteur laisse faire a qui veut EXECUTER le document.
		 *
		 * Le monteur monte l'ETAT AU REPOS, c'est ce que son en-tete promet et
		 * c'est ce qu'il continuera de faire seul. Mais quatre choses du format
		 * ne peuvent se faire qu'au moment PRECIS ou un widget se dessine :
		 *
		 *   - desactiver le widget (`enabled = false`) AVANT qu'il ne peigne,
		 *     parce que `BeginDisabled` est une pile et qu'elle se pose autour ;
		 *   - savoir QUEL widget du document NKGui est en train de peindre, pour
		 *     que le crochet de style (`ctx.styleFn`) puisse choisir la couleur
		 *     que le FICHIER declare pour l'etat courant ;
		 *   - pousser la donnee liee (`bind`) dans la valeur editee juste avant,
		 *     et relire ce que l'utilisateur en a fait juste apres ;
		 *   - peindre par-dessus ce que le widget ne sait pas peindre (l'anneau
		 *     de focus d'un champ de saisie : `InputText` n'a pas de crochet).
		 *
		 * ⚠️ C'EST UN CROCHET, PAS UNE SECONDE PORTE. Le monteur reste le seul a
		 *    monter ; ce qui suit ne fait que l'encadrer. `Monter` garde sa
		 *    signature a quatre arguments -- les 162 criteres de `NKGuiMonteTest`
		 *    l'appellent encore comme avant et restent la mesure de
		 *    non-regression.
		 *
		 * ⚠️ `Apres` EST APPELE MEME QUAND LE WIDGET SORT TOT. Les conteneurs
		 *    (`Window`, `VBox`, `HBox`, `Group`) quittent `MountBlock` par un
		 *    `return` au milieu du `switch`. Un appariement ecrit a la main
		 *    aurait donc laisse une pile `BeginDisabled` ouverte sur le premier
		 *    conteneur desactive rencontre -- et la faute ne se serait vue que
		 *    beaucoup plus loin, sur un widget qui n'a rien demande. L'appariement
		 *    passe par un objet de pile (`Garde`), pas par de la discipline.
		 */
		/**
		 * @struct NkGuiView
		 * @brief LE CADRAGE D'UNE TOILE : ou elle regarde, et de combien elle grossit.
		 *
		 * ⚠️ `zoom` EST UN FACTEUR, PAS UN POURCENTAGE, et il ne vaut JAMAIS ZERO.
		 *    Un zoom nul rendrait la transformation non inversible : l'ecran ne se
		 *    reconvertirait plus en monde, et tout clic tomberait a l'infini. Le
		 *    monteur le borne, et l'application qui le pose devrait en faire autant.
		 */
		struct NkGuiView {
				NkVec2 center{0.f, 0.f}; ///< le point du MONDE au centre de la zone
				float32 zoom = 1.f;		 ///< pixels par unite de monde

				/**
				 * @fn ToScreen
				 * @brief Monde -> ecran, dans la zone `r`.
				 * @param world Le point, en coordonnées du monde.
				 * @param r La zone de la vue, en pixels.
				 * @return Le point, en pixels d'écran.
				 */
				NkVec2 ToScreen(const NkVec2 &world, const NkRect &r) const noexcept {
					return NkVec2(r.x + r.w * 0.5f + (world.x - center.x) * zoom,
								  r.y + r.h * 0.5f + (world.y - center.y) * zoom);
				}

				/**
				 * @fn ToWorld
				 * @brief Ecran -> monde. L'inverse EXACT de `ToScreen` : les deux vivent
				 * cote a cote pour que personne n'en reecrive une seule des deux.
				 * @param screen Le point, en pixels d'écran.
				 * @param r La zone de la vue, en pixels.
				 * @return Le point, en coordonnées du monde.
				 */
				NkVec2 ToWorld(const NkVec2 &screen, const NkRect &r) const noexcept {
					const float32 z = (zoom > 0.0001f) ? zoom : 0.0001f;
					return NkVec2(center.x + (screen.x - r.x - r.w * 0.5f) / z,
								  center.y + (screen.y - r.y - r.h * 0.5f) / z);
				}
		};

		/**
		 * @struct NkGuiMountHooks
		 * @brief Les crochets de l'hôte pendant le montage : avant et après chaque widget, zones hôtes, toiles,
		 * ancrages, menus, courbes.
		 * @note Chaque crochet a un défaut qui ne fait rien : l'hôte ne redéfinit que ce qu'il sert.
		 */
		struct NkGuiMountHooks {
				virtual ~NkGuiMountHooks() = default;

				/**
				 * @fn Before
				 * @brief Avant que le widget ne dessine. `e` peut etre nul (role sans etat).
				 * @param ctx Le contexte NKGui.
				 * @param w Le bloc du widget.
				 * @param role Le nom du rôle.
				 * @param e L'état du widget ; nul pour un rôle sans état.
				 */
				virtual void Before(NkGuiContext &ctx, const NkArchive &w, NkStringView role,
									NkGuiMountState::Entry *e) noexcept {
					(void)ctx;
					(void)w;
					(void)role;
					(void)e;
				}

				/**
				 * @fn After
				 * @brief Apres, quelle que soit la porte de sortie.
				 * @param ctx Le contexte NKGui.
				 * @param w Le bloc du widget.
				 * @param role Le nom du rôle.
				 * @param e L'état du widget ; nul pour un rôle sans état.
				 */
				virtual void After(NkGuiContext &ctx, const NkArchive &w, NkStringView role,
								   NkGuiMountState::Entry *e) noexcept {
					(void)ctx;
					(void)w;
					(void)role;
					(void)e;
				}

				/**
				 * @fn FillHost
				 * @brief LA ZONE HOTE : l'hote peint `zone`, et rend VRAI s'il l'a fait.
				 *
				 * ⚠️ LE DEFAUT EST `false`, ET C'EST VOULU. Un hote qui ne connait pas ce
				 *    nom ne doit pas repondre oui : le monteur peindra alors son marqueur
				 *    et comptera la zone comme non remplie. Repondre vrai sans peindre
				 *    ferait disparaitre la zone en silence -- exactement ce que ce role
				 *    existe pour empecher.
				 * @param ctx Le contexte NKGui.
				 * @param name Le nom de la zone.
				 * @param zone Le rectangle de la zone, en pixels.
				 * @return Vrai si l'hôte a peint la zone ; faux par défaut (la zone est hachurée).
				 */
				virtual bool FillHost(NkGuiContext &ctx, const char *name, const NkRect &zone) noexcept {
					(void)ctx;
					(void)name;
					(void)zone;
					return false;
				}

				/**
				 * @fn FillCanvas
				 * @brief LA TOILE : comme `FillHost`, mais la VUE vient avec.
				 *
				 * Le format tient le cadrage (deplacement et echelle), la grille et les
				 * gestes qui les changent ; l'application dessine son contenu EN
				 * COORDONNEES MONDE et repond aux evenements par la table d'ecouteurs.
				 *
				 * 🔴 POURQUOI LE FORMAT TIENT LA VUE ET PAS L'APPLICATION. Quatre
				 *    surfaces de la famille veulent exactement le meme cadrage : la toile
				 *    Design, la toile des comportements, la frise d'animation et le
				 *    graphe des inclusions. Laisser chacune l'ecrire donnerait quatre
				 *    implementations du zoom au curseur -- dont trois finiraient par
				 *    zoomer au centre, ce qui ne se remarque que quand on l'a longtemps
				 *    utilise ailleurs.
				 *
				 * ⚠️ ET LE FORMAT NE VA PAS PLUS LOIN. Il ne sait pas ce qu'il y a dans
				 *    la toile, donc il ne fait AUCUN picking : c'est l'ecouteur qui
				 *    recoit le clic, en coordonnees locales, et qui sait seul quel objet
				 *    est dessous. La frontiere est la, et elle est nette.
				 *
				 * ⚠️ LE DEFAUT RETOMBE SUR `FillHost`, ET PAS SUR `false`. Une
				 *    application ecrite avant ce role continue donc de remplir sa toile ;
				 *    seule la vue lui manque. Rendre `false` par defaut aurait fait
				 *    disparaitre le contenu de toutes les toiles existantes le jour de
				 *    la mise a jour.
				 * @param ctx Le contexte NKGui.
				 * @param name Le nom de la toile.
				 * @param zone Le rectangle, en pixels.
				 * @param view La vue (centre, zoom).
				 * @return Par défaut, le résultat de FillHost.
				 */
				virtual bool FillCanvas(NkGuiContext &ctx, const char *name, const NkRect &zone,
										const NkGuiView &view) noexcept {
					(void)view;
					return FillHost(ctx, name, zone);
				}

				/**
				 * @fn AnchoredZone
				 * @brief L'ANCRAGE : l'hote fournit-il un panneau portant CE NOM ?
				 *
				 * ⚠️ LE NOM EST L'IDENTIFIANT DU PANNEAU, jamais son libelle affiche. Et le
				 *    defaut est `false` : un hote qui ne connait pas ce nom ne doit pas
				 *    repondre oui. Le monteur peindra alors le marqueur et comptera la zone
				 *    -- une zone que personne ne fournit ne se fait pas passer pour un fond.
				 * @param name Le nom du panneau.
				 * @param zone Le rectangle proposé, en pixels.
				 * @return Vrai si l'hôte fournit ce panneau ; faux par défaut.
				 */
				virtual bool AnchoredZone(const char *name, const NkRect &zone) noexcept {
					(void)name;
					(void)zone;
					return false;
				}

				/**
				 * @fn ContextMenuOpen
				 * @brief L'OUVERTURE D'UN MENU CONTEXTUEL : l'hote doit-il ouvrir le menu
				 * nomme `nom` a cette image, et OU ? Rend vrai et remplit `posOut`.
				 *
				 * ⚠️ C'EST L'OUTIL QUE LE REFUS DE `ContextMenu` RECLAMAIT, ET IL EST
				 *    CHEZ L'HOTE POUR UNE RAISON. Le monteur monte l'etat au REPOS : il
				 *    n'a pas de clic droit a offrir, et il ne DOIT pas en inventer un.
				 *    C'est l'application qui sait quel clic droit, sur quoi, ouvre quel
				 *    menu — un monteur qui ouvrirait « le menu du widget survole » aurait
				 *    decide a sa place, et le document n'aurait plus aucun moyen de dire
				 *    autre chose.
				 *
				 * ⚠️ ET LE DEFAUT EST `false`, COMME POUR `AnchoredZone`. Un hote qui ne
				 *    connait pas ce nom laisse le menu FERME, et le monteur le compte
				 *    dans `contextMenusWithoutHost`. Repondre vrai sans position ferait
				 *    surgir un menu au coin de l'ecran : un role qui « marche » a un
				 *    endroit que personne n'a demande.
				 * @param name Le nom du menu.
				 * @param posOut Reçoit la position d'ouverture, en pixels.
				 * @return Vrai si le menu doit s'ouvrir ; faux par défaut.
				 */
				virtual bool ContextMenuOpen(const char *name, NkVec2 &posOut) noexcept {
					(void)name;
					(void)posOut;
					return false;
				}

				/// Combien de points une courbe peut porter. Fixe : ce noyau est
				/// zero-STL, et une courbe de reglage en compte quelques-uns.
				static const uint32 kCurvePointsMax = 64u;

				/**
				 * @fn BoundCurve
				 * @brief LA COURBE LIEE : l'hote rend ses points dans `points` (x dans [0,1],
				 * y dans les bornes que le document declare) et le compte dans `nOut`.
				 * Rend faux = « je ne connais pas ce `bind` ».
				 *
				 * ⚠️ LES POINTS SONT A L'HOTE, ET CE N'EST PAS UN DETAIL D'ARCHITECTURE.
				 *    Une courbe est une DONNEE : un fichier d'interface qui la porterait
				 *    la figerait, et l'etat du monteur ne sait tenir qu'un `float32` par
				 *    cle. Le format dit la FORME (hauteur, bornes, etiquettes), jamais le
				 *    contenu — meme partage que pour une zone `Host`.
				 * @param bind Le chemin lié.
				 * @param points Reçoit les points.
				 * @param maxPoints Capacité de `points`.
				 * @param nOut Reçoit le nombre de points.
				 * @return Vrai si l'hôte sert cette courbe ; faux par défaut.
				 */
				virtual bool BoundCurve(const char *bind, NkVec2 *points, uint32 maxPoints, uint32 &nOut) noexcept {
					(void)bind;
					(void)points;
					(void)maxPoints;
					(void)nOut;
					return false;
				}

				/**
				 * @fn ModifiedCurve
				 * @brief L'utilisateur a deplace un point : l'hote recoit la courbe ENTIERE.
				 *
				 * ⚠️ LA COURBE ENTIERE, PAS « LE POINT i A CHANGE ». Un indice n'est pas
				 *    un nom : si l'hote reordonne ses points entre deux images, un indice
				 *    envoye designe un autre point que celui qu'on a tire. Ce depot a
				 *    paye cette lecon deux fois le meme jour sur des index sans noms.
				 * @param bind Le chemin lié.
				 * @param points Les points de la courbe entière.
				 * @param n Le nombre de points.
				 */
				virtual void ModifiedCurve(const char *bind, const NkVec2 *points, uint32 n) noexcept {
					(void)bind;
					(void)points;
					(void)n;
				}
		};

