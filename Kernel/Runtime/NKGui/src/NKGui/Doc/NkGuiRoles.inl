/**
 * @file NkGuiRoles.inl
 * @brief Le monteur, les rôles : l'énumération NkGuiRole, la lecture d'un rôle par son nom et les mots
 *        d'apparence.
 * @note Morceau de NkGuiBuilder.h (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu::nkgui ;
 *       il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// =====================================================================
		//  LES ROLES -- le vocabulaire du document 7, celui que le corpus emploie
		// =====================================================================
		/**
		 * @enum NkGuiRole
		 * @brief Les rôles de widget du format .nkgui (Window, Panel, VBox, Button...), le vocabulaire que le monteur
		 * sait monter.
		 */
		enum class NkGuiRole : uint8 {
			NK_GuiRole_Unknown = 0,
			NK_GuiRole_Window,
			NK_GuiRole_Panel,
			NK_GuiRole_V_Box,
			NK_GuiRole_H_Box,
			NK_GuiRole_Group,
			NK_GuiRole_Text,
			NK_GuiRole_Button,
			NK_GuiRole_Repeat_Button,
			NK_GuiRole_Checkbox,
			NK_GuiRole_Slider,
			NK_GuiRole_Text_Field,
			NK_GuiRole_Dropdown,
			NK_GuiRole_Progress,
			NK_GuiRole_Separator,
			NK_GuiRole_Spacer,
			NK_GuiRole_Image,
			NK_GuiRole_Chart,
			NK_GuiRole_Tab_Bar,
			NK_GuiRole_Expander,
			NK_GuiRole_Splitter,
			NK_GuiRole_List_Box,
			NK_GuiRole_Item,
			NK_GuiRole_Tree_Item,
			NK_GuiRole_Dock_Space,
			// 🔴 `Callback` ETAIT ICI, ET C'ETAIT UN HOMONYME. Le mot appartient deja DEUX
			//    FOIS au format : `callback` est l'une des huit sections, et
			//    `Callback "alerte"(...)` est un APPEL DE COMPORTEMENT -- la grammaire
			//    l'ecrit (`NkGuiInteraction.h:66`) et le corpus l'emploie ainsi
			//    (`valides/05_animation_comportement.nkgui:29`, qui valide a 0 erreur).
			//    Le role de widget du meme nom n'etait dans AUCUN document et le
			//    validateur le refusait (`E-ROLE-INCONNU`, mesure) : du code que seul un
			//    document invalide pouvait atteindre. On ne le legalise pas, on le retire.
			/// LA ZONE QUE L'APPLICATION REMPLIT -- viseur 3D, toile, editeur de texte.
			/// Le document dit OU et QUOI ; l'hote garde QUAND et COMMENT.
			NK_GuiRole_Host,
			/// LA TOILE (27/09). Une zone hote QUI PORTE SON CADRAGE : le format tient
			/// le deplacement, l'echelle et la grille ; l'application dessine son
			/// contenu en coordonnees MONDE et repond aux evenements par la table
			/// d'ecouteurs.
			///
			/// ⚠️ CE N'EST PAS UN `Host` AVEC DES OPTIONS. Un `Host` rend un rectangle
			///    et s'arrete la ; une `Canvas` possede un etat qui SURVIT d'une image
			///    a l'autre (ou elle regarde, de combien elle grossit) et des gestes qui
			///    le changent. C'est cet etat qui justifie un role a part -- sans lui,
			///    chaque application reecrirait son zoom au curseur, et trois sur quatre
			///    zoomeraient au centre.
			NK_GuiRole_Canvas,
			/// LA ZONE DEFILANTE. Elle etait au vocabulaire du VALIDATEUR
			/// (`NkGuiValidate.h`, `axis` et `always`) et absente d'ici : un document
			/// que le format accepte perdait tout son contenu au montage.
			NK_GuiRole_Scroll,
			// =================================================================
			//  LES MENUS (2026-09-26) -- LE FORMAT LES PORTAIT, LE MONTEUR NON
			// =================================================================
			//  Mesure du 25/09, par LANCEMENT et non par lecture : un document
			//  `MenuBar > Menu > MenuItem` validait a **0 erreur** et montait
			//  **0 widget pour 4 roles inconnus** (`NKGuiMonteTest --monter=`). Le
			//  format etait donc PLUS RICHE que le monteur -- l'inverse exact de la
			//  note « le monteur est plus permissif que le format ».
			//
			//  ⚠️ ET RIEN N'A ETE ECRIT POUR EUX ICI. NKGui avait deja `BeginMenuBar`,
			//     `BeginMenu` et `MenuItem` (`NkGuiWidgets.h`, l. 494-511), et la
			//     coquille s'en servait. Il manquait le FIL, comme partout ailleurs
			//     dans ce chantier. `MenuItem` du format porte `label`/`shortcut`/
			//     `checked` ; `MenuItem` de NKGui prend `label, shortcut, enabled,
			//     checked` : les deux vocabulaires coincident sans qu'on invente un mot.
			NK_GuiRole_Menu_Bar,
			NK_GuiRole_Menu,
			NK_GuiRole_Menu_Item,
			// =================================================================
			//  DEUX CONTENEURS DE PLUS (2026-09-26), ET DEUX SEULEMENT
			// =================================================================
			//  Sur les douze roles que le format acceptait sans que le monteur les
			//  monte, ce sont les DEUX SEULS dont le schema du format et la
			//  signature de NKGui coincident sans rien inventer :
			//    `Flow { gap }`           -> `BeginFlow(ctx, gap)`
			//    `Grid { columns, gap }`  -> `BeginGrid(ctx, columns, gap)`
			//
			//  ⚠️ ET LE COMPTE N'EST PAS CELUI QU'ON ESPERAIT. NKGui a bien une
			//     fonction pour presque tous les autres, mais AUCUNE ne correspond
			//     exactement :
			//      - `Switch`, `RadioGroup` : AUCUNE fonction dans NKGui. Du neuf.
			//      - `Stack` : `BeginStack(ctx, width, height)` EXIGE une taille que
			//        le schema (`anchor` seul) ne porte pas -- il faudrait l'inventer.
			//      - `Row`/`Column` : AMBIGUS. Leur schema est identique a celui de
			//        `HBox`/`VBox` (donc des synonymes), mais NKGui a AUSSI un
			//        `BeginRow`/`BeginColumn` a poids de flex, qui est autre chose.
			//        Trancher serait decider a la place de Rodolf.
			//      - `ColorField` : `ColorEdit4` existe, mais `bind` passe par un
			//        modele qui ne stocke QU'UN `float32` -- une couleur n'y tient pas.
			//      - `NumberField`, `Drag`, `ImageButton`, `Table` : plausibles, mais
			//        chacun a un attribut sans equivalent (`dir`, `valueType`, les
			//        references d'image, les colonnes nommees). Recenses, pas montes.
			//
			//  Le detail, role par role, est dans
			//  `echanges/interface-document.reponses.md`.
			NK_GuiRole_Flow,
			NK_GuiRole_Grid,
			// ── LES HUIT DU 27/09 ────────────────────────────────────────
			//  Au schema du format depuis toujours, montes seulement
			//  maintenant. Le `switch` de `MountBlock` porte, pour chacun, la
			//  limite qui lui reste et l'attribut qu'il COMPTE au lieu de
			//  l'inventer. Voir la note de refus ci-dessus : elle avait raison
			//  sur les faits, la reponse a change.
			NK_GuiRole_Number_Field,
			NK_GuiRole_Drag,
			NK_GuiRole_Color_Field,
			NK_GuiRole_Switch,
			NK_GuiRole_Radio_Group,
			NK_GuiRole_Image_Button,
			NK_GuiRole_Stack,
			NK_GuiRole_Table,
			// ── LES HUIT ROLES PROPOSES, ENTRES LE MEME JOUR ─────────────
			//  Decrits par les deux specifications d'interface (NkAnimaEditor
			//  doc 09 §1, NKUIDesign doc 21 §1), chacune donnant pour chacun
			//  ce qu'il fallait ecrire « EN ATTENDANT ». Ils cessent d'etre en
			//  attendant : leur schema entre au format le meme jour, dans le
			//  meme lot, parce qu'un role au schema que le monteur ignore fait
			//  REFUSER le document entier.
			NK_GuiRole_Toggle_Button,
			NK_GuiRole_Badge,
			NK_GuiRole_Tile,
			NK_GuiRole_Key_Diamond,
			NK_GuiRole_Split_Button,
			NK_GuiRole_Timecode_Field,
			NK_GuiRole_Vector_Field,
			NK_GuiRole_Token_Field,
			// ── `ContextMenu` : LE REFUS EST LEVE (27/09), ET PAR L'OUTIL QU'IL
			//    RECLAMAIT LUI-MEME ─────────────────────────────────────────────
			// L'ancienne note disait : « NKGui a bien `BeginPopupMenu`, mais il ne rend
			// vrai que si quelqu'un a appele `ctx.OpenPopupAt(...)` AU CLIC DROIT -- et
			// ce monteur monte l'etat au REPOS : il n'a aucun clic droit a offrir. [...]
			// CE QU'IL FAUDRAIT POUR LE LEVER : un crochet d'ouverture cote hote, de la
			// meme forme que `RemplirHote` -- l'hote dit "ce clic droit ouvre le menu
			// nomme X". C'est une conception, pas un detail. »
			//
			// Le crochet existe : `NkGuiMountHooks::ContextMenuOpen`. Rodolf, 27/09 :
			// « il faut les definir, rien ne doit manquer, donc met les outils qu'il faut
			// pour les atteindre ». C'est l'outil.
			//
			// ⚠️ ET LE RAISONNEMENT DE L'ANCIENNE NOTE RESTE VRAI POUR LE CAS FERME. Un
			//    role invisible par construction serait pire qu'un role refuse : il se
			//    compterait parmi les montes et personne n'irait chercher pourquoi rien
			//    n'apparait. Le `case` compte donc SEPAREMENT ce qui s'est ouvert
			//    (`openContextMenus`) et ce qui est reste ferme faute de crochet
			//    (`contextMenusWithoutHost`) : le second est le chiffre qui dit « ce
			//    document declare un menu que personne n'ouvrira jamais ».
			NK_GuiRole_Context_Menu,
			// ── P7 — `CurveField` : la courbe EDITABLE (27/09) ────────────────
			// Doc 09 §P7 : « la vitesse le long d'une trajectoire, la part de physique
			// dans le temps, l'intensite d'un vent — une courbe editable EN PLACE dans
			// une ligne de Details. `Chart` n'est pas editable. »
			//
			// ⚠️ LES POINTS APPARTIENNENT A L'HOTE, PAS AU DOCUMENT. Une courbe est une
			//    DONNEE : un fichier d'interface qui la porterait la figerait, et
			//    `NkGuiMountState::Entree` ne sait tenir qu'un `float32`. La porte est
			//    donc `NkGuiMountHooks::BoundCurve` / `ModifiedCurve`, de la meme forme
			//    que `FillHost` et `AnchoredZone` : le document dit OU, COMMENT HAUT et
			//    ENTRE QUELLES BORNES, l'application dit QUOI et recoit les changements.
			NK_GuiRole_Curve_Field,
			// ── QUATRE CONTENEURS DE PLUS (27/09) ─────────────────────────────
			// Rodolf : « je pense qu'il y a encore plein de conteneurs qu'on peut
			// ajouter, donc integre-les. »
			//
			// ⚠️ ET `Wrap` ET `Columns` N'EN SONT PAS, PARCE QU'ILS EXISTENT DEJA SOUS
			//    UN AUTRE NOM. `Flow` est une `HBox` AVEC retour a la ligne (c'est sa
			//    seule difference, et NKGui porte `BeginFlow`) ; `Grid` prend son nombre
			//    de colonnes. Les ajouter aurait donne deux noms pour un meme agencement
			//    — et le jour ou l'un gagne un reglage, les documents se partagent en
			//    deux familles qui ne se relisent plus.
			//
			// Les quatre ci-dessous ne se composent PAS a la main dans le format : il
			// n'existe aucune facon d'ecrire « centre ceci », « rentre ceci de 12 px »,
			// « garde ce rapport » ni « peins ceci par-dessus » avec les roles existants.
			NK_GuiRole_Center,	///< centre ses enfants dans son rectangle
			NK_GuiRole_Padding, ///< rentre son contenu d'une marge
			NK_GuiRole_Aspect,	///< impose un rapport largeur/hauteur
			NK_GuiRole_Overlay	///< peint ses enfants PAR-DESSUS le reste
		};

		/**
		 * @fn NkGuiFormatCurveKey
		 * @brief La cle d'interaction d'un point de courbe : `<base>#<i>`.
		 *
		 * ⚠️ ELLE EST ECRITE A LA MAIN, SANS `snprintf`. Ce noyau est zero-libc — il a
		 *    son propre formateur (`NkFormat`, snprintf maison depuis le 20/09) et
		 *    ce fichier n'en depend pas. Deux chiffres suffisent : la table de points
		 *    plafonne a 64.
		 *
		 * ⚠️ ET LA BASE EST LE `bind`, PAS L'INDICE SEUL. Deux courbes dans le meme
		 *    document donneraient sinon les memes identifiants a leurs points, et
		 *    tirer le troisieme point de l'une bougerait celui de l'autre — un defaut
		 *    qui ne se voit qu'a deux courbes, c'est-a-dire jamais pendant l'ecriture.
		 * @param out Le tampon qui reçoit la clé, terminée par zéro.
		 * @param size Capacité du tampon, en octets ; 0 : rien n'est écrit.
		 * @param base La clé de la courbe.
		 * @param i L'indice du point.
		 */
		inline void NkGuiFormatCurveKey(char *out, uint32 size, const char *base, uint32 i) noexcept {
			if (!out || size == 0u)
				return;
			uint32 k = 0u;
			if (base)
				for (; base[k] != '\0' && k + 5u < size; ++k)
					out[k] = base[k];
			if (k + 4u < size) {
				out[k++] = '#';
				if (i >= 10u)
					out[k++] = (char)('0' + (char)((i / 10u) % 10u));
				out[k++] = (char)('0' + (char)(i % 10u));
			}
			out[k] = '\0';
		}

		/**
		 * @fn NkGWordEqual
		 * @brief Comparaison de noms sans <cstring> (le depot est zero-STL).
		 * @param v Le nom lu.
		 * @param reads Le littéral attendu, terminé par zéro.
		 * @return Vrai si les deux sont identiques, octet pour octet.
		 */
		inline bool NkGWordEqual(NkStringView v, const char *reads) noexcept {
			uint32 i = 0;
			for (; i < (uint32)v.Size(); ++i) {
				if (reads[i] == '\0' || v.Data()[i] != reads[i])
					return false;
			}
			return reads[i] == '\0';
		}

		/**
		 * @fn NkGuiRoleFromName
		 * @brief Lit un nom de rôle écrit dans un document.
		 * @param n Le nom.
		 * @return Le rôle reconnu, ou NkGuiRole::NK_GuiRole_Unknown.
		 */
		inline NkGuiRole NkGuiRoleFromName(NkStringView n) noexcept {
			if (NkGWordEqual(n, "Window"))
				return NkGuiRole::NK_GuiRole_Window;
			if (NkGWordEqual(n, "Panel"))
				return NkGuiRole::NK_GuiRole_Panel;
			if (NkGWordEqual(n, "VBox"))
				return NkGuiRole::NK_GuiRole_V_Box;
			if (NkGWordEqual(n, "HBox"))
				return NkGuiRole::NK_GuiRole_H_Box;
			if (NkGWordEqual(n, "Group"))
				return NkGuiRole::NK_GuiRole_Group;
			if (NkGWordEqual(n, "Text"))
				return NkGuiRole::NK_GuiRole_Text;
			if (NkGWordEqual(n, "Button"))
				return NkGuiRole::NK_GuiRole_Button;
			if (NkGWordEqual(n, "RepeatButton"))
				return NkGuiRole::NK_GuiRole_Repeat_Button;
			if (NkGWordEqual(n, "Checkbox"))
				return NkGuiRole::NK_GuiRole_Checkbox;
			if (NkGWordEqual(n, "Slider"))
				return NkGuiRole::NK_GuiRole_Slider;
			if (NkGWordEqual(n, "TextField"))
				return NkGuiRole::NK_GuiRole_Text_Field;
			if (NkGWordEqual(n, "Dropdown"))
				return NkGuiRole::NK_GuiRole_Dropdown;
			if (NkGWordEqual(n, "Progress"))
				return NkGuiRole::NK_GuiRole_Progress;
			if (NkGWordEqual(n, "NumberField"))
				return NkGuiRole::NK_GuiRole_Number_Field;
			if (NkGWordEqual(n, "Drag"))
				return NkGuiRole::NK_GuiRole_Drag;
			if (NkGWordEqual(n, "ColorField"))
				return NkGuiRole::NK_GuiRole_Color_Field;
			if (NkGWordEqual(n, "Switch"))
				return NkGuiRole::NK_GuiRole_Switch;
			if (NkGWordEqual(n, "RadioGroup"))
				return NkGuiRole::NK_GuiRole_Radio_Group;
			if (NkGWordEqual(n, "ImageButton"))
				return NkGuiRole::NK_GuiRole_Image_Button;
			if (NkGWordEqual(n, "Stack"))
				return NkGuiRole::NK_GuiRole_Stack;
			if (NkGWordEqual(n, "Table"))
				return NkGuiRole::NK_GuiRole_Table;
			if (NkGWordEqual(n, "ToggleButton"))
				return NkGuiRole::NK_GuiRole_Toggle_Button;
			if (NkGWordEqual(n, "Badge"))
				return NkGuiRole::NK_GuiRole_Badge;
			if (NkGWordEqual(n, "Tile"))
				return NkGuiRole::NK_GuiRole_Tile;
			if (NkGWordEqual(n, "KeyDiamond"))
				return NkGuiRole::NK_GuiRole_Key_Diamond;
			if (NkGWordEqual(n, "SplitButton"))
				return NkGuiRole::NK_GuiRole_Split_Button;
			if (NkGWordEqual(n, "TimecodeField"))
				return NkGuiRole::NK_GuiRole_Timecode_Field;
			if (NkGWordEqual(n, "VectorField"))
				return NkGuiRole::NK_GuiRole_Vector_Field;
			if (NkGWordEqual(n, "TokenField"))
				return NkGuiRole::NK_GuiRole_Token_Field;
			if (NkGWordEqual(n, "ContextMenu"))
				return NkGuiRole::NK_GuiRole_Context_Menu;
			if (NkGWordEqual(n, "CurveField"))
				return NkGuiRole::NK_GuiRole_Curve_Field;
			if (NkGWordEqual(n, "Center"))
				return NkGuiRole::NK_GuiRole_Center;
			if (NkGWordEqual(n, "Padding"))
				return NkGuiRole::NK_GuiRole_Padding;
			if (NkGWordEqual(n, "Aspect"))
				return NkGuiRole::NK_GuiRole_Aspect;
			if (NkGWordEqual(n, "Overlay"))
				return NkGuiRole::NK_GuiRole_Overlay;
			if (NkGWordEqual(n, "Separator"))
				return NkGuiRole::NK_GuiRole_Separator;
			if (NkGWordEqual(n, "Spacer"))
				return NkGuiRole::NK_GuiRole_Spacer;
			if (NkGWordEqual(n, "Image"))
				return NkGuiRole::NK_GuiRole_Image;
			if (NkGWordEqual(n, "Chart"))
				return NkGuiRole::NK_GuiRole_Chart;
			if (NkGWordEqual(n, "TabBar"))
				return NkGuiRole::NK_GuiRole_Tab_Bar;
			if (NkGWordEqual(n, "Expander"))
				return NkGuiRole::NK_GuiRole_Expander;
			if (NkGWordEqual(n, "Splitter"))
				return NkGuiRole::NK_GuiRole_Splitter;
			if (NkGWordEqual(n, "ListBox"))
				return NkGuiRole::NK_GuiRole_List_Box;
			if (NkGWordEqual(n, "Item"))
				return NkGuiRole::NK_GuiRole_Item;
			if (NkGWordEqual(n, "TreeItem"))
				return NkGuiRole::NK_GuiRole_Tree_Item;
			if (NkGWordEqual(n, "DockSpace"))
				return NkGuiRole::NK_GuiRole_Dock_Space;
			if (NkGWordEqual(n, "Host"))
				return NkGuiRole::NK_GuiRole_Host;
			if (NkGWordEqual(n, "Canvas"))
				return NkGuiRole::NK_GuiRole_Canvas;
			if (NkGWordEqual(n, "Scroll"))
				return NkGuiRole::NK_GuiRole_Scroll;
			if (NkGWordEqual(n, "MenuBar"))
				return NkGuiRole::NK_GuiRole_Menu_Bar;
			if (NkGWordEqual(n, "Menu"))
				return NkGuiRole::NK_GuiRole_Menu;
			if (NkGWordEqual(n, "MenuItem"))
				return NkGuiRole::NK_GuiRole_Menu_Item;
			if (NkGWordEqual(n, "Flow"))
				return NkGuiRole::NK_GuiRole_Flow;
			if (NkGWordEqual(n, "Grid"))
				return NkGuiRole::NK_GuiRole_Grid;
			// =================================================================
			//  `Row` ET `Column` SONT DES SYNONYMES (2026-09-26, tranche par Rodolf)
			// =================================================================
			//  Leur schema est DEJA identique a celui de `HBox`/`VBox` (`pBox` :
			//  `gap`, `align`, `justify`). Et les quatre references disent la meme
			//  chose : le poids de flex est un attribut de l'ENFANT, jamais un type
			//  de conteneur de plus --
			//    Qt       `QHBoxLayout`      -> `addWidget(w, stretch)`
			//    JavaFX   `HBox`             -> `HBox.setHgrow(...)`
			//    CSS      `flex-direction`   -> `flex-grow`
			//    Android  `LinearLayout`     -> `layout_weight`
			//  Aucun des quatre n'a DEUX conteneurs horizontaux. En garder deux
			//  obligerait l'auteur a choisir AVANT de savoir s'il voudra un poids.
			//
			//  🔴 ET ON NE PASSE PAS PAR `BeginRow`, PARCE QUE LA CONDITION POSEE
			//     EST REFUTEE. On avait ecrit : « si `BeginRow` a poids nul se comporte
			//     EXACTEMENT comme `BeginHBox`, on emploie `BeginRow` partout ». Mesure
			//     dans `NkGuiContext::NextItemRect` -- ce sont DEUX flux distincts (1 et
			//     5), et ils different sur trois points :
			//
			//       | quand aucune taille n'est donnee | HBox (flux 1) | Row (flux 5) |
			//       | largeur par defaut               |   **120 px**  |  **60 px**   |
			//       | hauteur de l'enfant              | la SIENNE     | ECRASEE par  |
			//       |                                  |               | `flexCross`  |
			//       | `curLineH` suivi                 |     oui       |     non      |
			//
			//     `BeginRow` force donc la hauteur de CHAQUE enfant a `ItemHeight()` et
			//     replie les largeurs inconnues sur 60 px au lieu de 120. Ce n'est pas
			//     « presque pareil » : c'est une autre mise en page. *Un nom de fonction
			//     qui ressemble n'est pas un equivalent.*
			//
			//  ⚠️ LE POIDS DE FLEX RESTE DONC A FAIRE, et c'est dit plutot que
			//     bricole : il demandera un attribut d'ENFANT que le format ne porte pas
			//     encore, et le chemin `BeginRow`/`BeginColumn` de NKGui l'attend deja.
			//     C'est un lot a part, pas un effet de bord de ce renommage.
			if (NkGWordEqual(n, "Row"))
				return NkGuiRole::NK_GuiRole_H_Box;
			if (NkGWordEqual(n, "Column"))
				return NkGuiRole::NK_GuiRole_V_Box;
			// `ContextMenu` n'est PAS traduit : voir le refus motive dans l'enumeration.
			return NkGuiRole::NK_GuiRole_Unknown;
		}

		/**
		 * @fn NkGIsAppearance
		 * @brief Vrai pour les blocs du vocabulaire d'APPARENCE (document 9 §3), qui ne
		 * sont pas des widgets : les compter comme tels fausserait tout releve.
		 * @param n Le nom du bloc.
		 * @return Vrai pour `appearance`, `fill`, `stroke`, `shadow`, `font`, `text` et `layout`.
		 */
		inline bool NkGIsAppearance(NkStringView n) noexcept {
			return NkGWordEqual(n, "appearance") || NkGWordEqual(n, "fill") || NkGWordEqual(n, "stroke") ||
				   NkGWordEqual(n, "shadow") || NkGWordEqual(n, "font") || NkGWordEqual(n, "text") ||
				   NkGWordEqual(n, "layout");
		}

