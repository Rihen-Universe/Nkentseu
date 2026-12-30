/**
 * @file NkGuiContext.h
 * @brief Le contexte NKGui : l'état d'une instance (identifiants, thème, entrées, listes de dessin, disposition,
 *        fenêtres, popups, docks).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUICONTEXT_H__
#define __NKENTSEU_NKGUI_NKGUICONTEXT_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKGui/Core/NkGuiInput.h"
#include "NKGui/Core/NkGuiDrawList.h"
#include "NKGui/Core/NkGuiIntrospect.h"
#include <cstdlib> // getenv : la mutation de banc de la garde des sentinelles

namespace nkentseu {
	namespace nkgui {

		struct NkGuiFont; // police par défaut (Core/NkGuiFont.h)

		// Version du framework (séparée de la version moteur).
		/**
		 * @struct NkGuiVersion
		 * @brief Version de NKGui, distincte de celle du moteur.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiVersion {
				static constexpr int32 Major = 0; ///< Numéro majeur de la version du module.
				static constexpr int32 Minor = 1; ///< Numéro mineur de la version du module.
				static constexpr int32 Patch = 0; ///< Numéro de correctif de la version du module.
				/**
				 * @fn String
				 * @brief La version en texte, « majeur.mineur.correctif ».
				 * @return Une chaîne statique.
				 */
				static const char *String() noexcept; // "0.1.0"
		};

		// Thème minimal (Phase 2). Étendu en Phase 8.
		/**
		 * @struct NkGuiTheme
		 * @brief Le thème de NKGui : couleurs et grandeurs (arrondis, marges) lues par tous les widgets.
		 * @note Chaque champ est aussi un jeton nommé, lisible et modifiable par NkGuiThemeColor et NkGuiThemeScalar.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiTheme {
				NkColor bgPrimary = {26, 29, 36, 255}; ///< Couleur de fond principale.
				NkColor panel = {38, 42, 52, 255}; ///< Couleur de fond des panneaux.
				NkColor header = {46, 51, 63, 255}; ///< Couleur des en-têtes et barres de titre.
				NkColor button = {58, 64, 80, 255}; ///< Couleur d'un bouton au repos.
				NkColor buttonHover = {78, 92, 120, 255}; ///< Couleur d'un bouton survolé.
				NkColor buttonActive = {96, 150, 230, 255}; ///< Couleur d'un bouton enfoncé.
				NkColor border = {86, 94, 112, 255}; ///< Couleur des bordures.
				NkColor text = {230, 232, 240, 255}; ///< Couleur du texte.
				NkColor textDisabled = {120, 124, 134, 255}; ///< texte grisé (désactivé)
				NkColor selection = {64, 110, 200, 235};	 ///< fond d'élément sélectionné
				NkColor accent = {96, 165, 250, 255}; ///< Couleur d'accent (sélection, mise en avant).
				NkColor track = {30, 34, 43, 255}; ///< fond de slider
				// Onglets de dock : distincts du fond de la barre (personnalisables).
				NkColor tabBar = {22, 25, 31, 255};	   ///< fond de la BARRE d'onglets
				NkColor tab = {40, 45, 56, 255};	   ///< onglet inactif (≠ barre)
				NkColor tabHover = {58, 64, 80, 255};  ///< onglet survolé
				NkColor tabActive = {52, 58, 72, 255}; ///< onglet actif
				// ── Jetons AJOUTES le 2026-08-18 ────────────────────────────────
				// Chacun comble un role que les applications ecrivaient EN DUR faute
				// de jeton (mesure : 426 couleurs en dur chez les consommateurs NKGui,
				// 56,6 % de couverture seulement). Le nombre entre crochets est le
				// nombre d'occurrences en dur qui motivait l'ajout.
				NkColor onAccent = {255, 255, 255, 255};  ///< [48, 6 apps] texte/icone POSE sur accent ou selection
				NkColor card = {44, 49, 60, 255};		  ///< [15] fond de carte/vignette (≠ panel)
				NkColor rowHover = {52, 58, 70, 255};	  ///< [10] survol d'une ligne de liste/arbre
				NkColor textMuted = {130, 138, 148, 255}; ///< [4] texte secondaire (chemin, legende)
				NkColor separator = {60, 66, 74, 255};	  ///< [9] filet de separation
				NkColor scrollbar = {80, 88, 98, 255};	  ///< [4] pouce de barre de defilement
				NkColor scrollbarHover = {120, 130, 142, 255}; ///< survol du pouce
				NkColor scrim = {0, 0, 0, 160};				   ///< [33] voile sous une modale
				NkColor shadow = {0, 0, 0, 90};				   ///< ombre portee
				NkColor success = {106, 190, 120, 255};		   ///< etat : reussite
				NkColor warning = {224, 176, 90, 255};		   ///< etat : avertissement
				NkColor danger = {232, 106, 106, 255};		   ///< [12] etat : erreur/suppression
				NkColor info = {88, 166, 255, 255};			   ///< [7] etat : information

				float32 rounding = 5.f; ///< Rayon des coins arrondis, en pixels.
				float32 roundingSmall = 4.f;   ///< cases a cocher, pastilles
				float32 roundingLarge = 12.f;  ///< cartes, panneaux flottants
				float32 borderThickness = 1.f; ///< epaisseur par defaut d'un contour
				float32 framePadX = 10.f;	   ///< padding horizontal interne d'un widget
				float32 framePadY = 6.f;	   ///< padding vertical interne d'un widget

				// ── Convention d'onglet ACTIF (ajout 2026-08-31, OPT-IN) ─────────
				/// @brief Faux (defaut) : actif = `panel` sur barre `tabBar`, l'historique,
				/// et NKCode ne bouge pas d'un octet. Vrai : actif = `bgPrimary` sur
				/// barre `panel` (convention V2 des maquettes Banani de NkUIDesign :
				/// l'onglet actif rejoint le FOND de la zone document). En FIN de
				/// struct, apres les champs enumeres par NkGuiThemeTokens : les
				/// offsets de la table ne bougent pas.
				bool tabActiveIsWindowBg = false;
		};

		// ── DESCRIPTION DES JETONS (pour un futur NKUIEditor) ──────────────────
		// Regle du depot : un composant doit pouvoir etre DECRIT, pas seulement
		// appele : sinon aucun editeur ne peut le composer ni le sauver. Premier
		// etage de cette description : le theme s'ENUMERE. Un editeur (ou un
		// serialiseur, ou un selecteur de theme) parcourt la table sans connaitre
		// un seul nom de champ a la compilation.
		/**
		 * @enum NkGuiTokenType
		 * @brief Type d'un jeton du thème : couleur (NkColor) ou grandeur (float32).
		 */
		enum class NkGuiTokenType : uint8 {
			NK_GuiTokenType_Color = 0, ///< NkColor
			NK_GuiTokenType_Scalar	   ///< float32
		};

		/**
		 * @struct NkGuiTokenDesc
		 * @brief Description d'un jeton du thème : nom stable, groupe, type et place dans NkGuiTheme.
		 */
		struct NkGuiTokenDesc {
				const char *name;  ///< nom stable du jeton ("accent", "rounding"…)
				const char *group; ///< regroupement pour l'interface ("surface", "texte", "etat", "geometrie")
				NkGuiTokenType type = NkGuiTokenType::NK_GuiTokenType_Color; ///< Genre du jeton de thème.
				uint16 offset = 0; ///< decalage dans NkGuiTheme (offsetof)
		};

		/**
		 * @fn NkGuiThemeTokens
		 * @brief Table complete des jetons. `count` recoit le nombre d'entrees.
		 * La table est statique et vit aussi longtemps que le programme.
		 * @param count Reçoit le nombre d'entrées ; nul accepté.
		 * @return La table des jetons, statique.
		 */
		NKENTSEU_NKGUI_API const NkGuiTokenDesc *NkGuiThemeTokens(int32 *count) noexcept;
		/**
		 * @fn NkGuiThemeColor
		 * @brief Acces par NOM. Renvoie nullptr si le nom est inconnu ou du mauvais type.
		 * @param theme Le thème.
		 * @param name Le nom du jeton (« accent »...).
		 * @return Un pointeur vers la couleur dans `theme`, ou nul si le nom est inconnu ou n'est pas une couleur.
		 */
		NKENTSEU_NKGUI_API NkColor *NkGuiThemeColor(NkGuiTheme &theme, const char *name) noexcept;
		/**
		 * @fn NkGuiThemeScalar
		 * @brief Accès à une grandeur du thème par son nom.
		 * @param theme Le thème.
		 * @param name Le nom du jeton (« rounding »...).
		 * @return Un pointeur vers la grandeur dans `theme`, ou nul si le nom est inconnu ou n'est pas une grandeur.
		 */
		NKENTSEU_NKGUI_API float32 *NkGuiThemeScalar(NkGuiTheme &theme, const char *name) noexcept;

		// Theme de COLORATION SYNTAXIQUE (langages) : partage avec l'editeur de code.
		// Defauts type VS Code Dark+. Modifiable via Preferences > Langages.
		/**
		 * @struct NkGuiSyntax
		 * @brief Couleurs de la coloration syntaxique, partagées avec l'éditeur de code.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiSyntax {
				NkColor text = {212, 212, 212, 255}; ///< Couleur du texte ordinaire.
				NkColor keyword = {86, 156, 214, 255}; ///< Couleur des mots-clés.
				NkColor type = {78, 201, 176, 255}; ///< Couleur des noms de type.
				NkColor string = {206, 145, 120, 255}; ///< Couleur des chaînes de caractères.
				NkColor comment = {106, 153, 85, 255}; ///< Couleur des commentaires.
				NkColor number = {181, 206, 168, 255}; ///< Couleur des nombres.
				NkColor preproc = {197, 134, 192, 255}; ///< Couleur des directives du préprocesseur.
				NkColor heading = {78, 201, 176, 255};	 ///< titres Markdown
				NkColor mdcode = {206, 145, 120, 255};	 ///< code Markdown
				NkColor function = {225, 205, 120, 255}; ///< appels / définitions de fonction (jaune franc)
				NkColor constant = {79, 193, 255, 255};	 ///< MAJUSCULES / true / false / null / None…
				NkColor oper = {200, 200, 200, 255};	 ///< opérateurs + - * / = < > & | etc.
		};

		// État de mise en page (curseur immédiat). Chaque widget « auto » prend son
		// rect via NextItemRect, qui avance le curseur (nouvelle ligne par défaut ;
		// SameLine() replace à droite de l'item précédent).
		/**
		 * @struct NkGuiLayout
		 * @brief Mise en page immédiate : la région de contenu et le curseur qui place chaque widget
		 * (NkGuiContext::NextItemRect).
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiLayout {
				NkRect region = {0.f, 0.f, 0.f, 0.f}; ///< Zone offerte au placement des widgets.
				NkVec2 cursor = {0.f, 0.f}; ///< Position du prochain widget.
				float32 lineStartX = 0.f; ///< Abscisse de début de ligne.
				float32 curLineH = 0.f; ///< Hauteur de la ligne courante.
				NkRect prevItem = {0.f, 0.f, 0.f, 0.f}; ///< Rectangle du dernier widget placé.
				float32 maxX = 0.f; ///< extrémité droite du contenu (scroll horizontal)
				float32 maxY = 0.f; ///< extrémité basse du contenu (taille des conteneurs)
				float32 padding = 10.f; ///< Marge intérieure de la zone, en pixels.
				float32 itemSpacingX = 8.f; ///< Espacement horizontal entre widgets.
				float32 itemSpacingY = 6.f; ///< Espacement vertical entre widgets.
				// ── Flux de mise en page (conteneurs) ──
				int32 flow = 0;			///< 0=vertical (défaut) · 1=horizontal (HBox) · 2=grille · 3=pile (Stack)
				int32 gridCols = 0;		///< Grid : nombre de colonnes
				int32 gridIdx = 0;		///< Grid : colonne courante
				float32 gridColW = 0.f; ///< Grid : largeur d'une colonne
				float32 stackW = 0.f;	///< Stack : largeur de la boîte
				float32 stackH = 0.f;	///< Stack : hauteur de la boîte
				int32 stackAnchor = 0;	///< Stack : 0=HG 1=HC 2=HD 3=CG 4=C 5=CD 6=BG 7=BC 8=BD
				// ── Flex (rangée/colonne à poids) : cellules pré-calculées, distribution single-pass ──
				float32 flexSlots[12] = {}; ///< tailles px des cellules (axe principal), calculées au Begin
				int32 flexCount = 0;		///< nombre de cellules
				int32 flexIdx = 0;			///< cellule courante
				float32 flexCross = 0.f;	///< taille axe transverse (hauteur de rangée / largeur de colonne)
		};

		// État de défilement persistant d'une zone (par id) : offset {x,y} + présence
		// des barres la frame précédente (pour réserver les gouttières sans osciller).
		/**
		 * @struct NkGuiScrollState
		 * @brief État de défilement persistant d'une zone, par id : décalage, bornes et barres de l'image précédente.
		 */
		struct NkGuiScrollState {
				float32 x = 0.f, y = 0.f; ///< Décalage de défilement horizontal et vertical.
				float32 maxX = 0.f, maxY = 0.f; ///< bornes de la frame précédente (anti-overscroll)
				/// @brief Vrai pour chaque barre de défilement affichée (verticale, horizontale).
				bool barV = false, barH = false;
		};

		// Frame de zone défilable empilée (BeginChild/BeginPanel). Permet l'imbrication
		// (panneau scrollable contenant une ListBox, etc.).
		/**
		 * @struct NkGuiChildFrame
		 * @brief Une zone défilable empilée (BeginChild, BeginPanel), pour l'imbrication.
		 */
		struct NkGuiChildFrame {
				NkGuiId id = NKGUI_ID_NONE; ///< Identifiant de la zone enfant.
				NkRect area = {0.f, 0.f, 0.f, 0.f}; ///< zone de contenu (panel: sous l'en-tête)
				float32 contentTop = 0.f; ///< Ordonnée du haut du contenu.
				float32 contentLeft = 0.f; ///< Abscisse du bord gauche du contenu.
				float32 scrollX = 0.f; ///< Défilement horizontal appliqué.
				float32 scrollY = 0.f; ///< Défilement vertical appliqué.
				bool horizontal = false; ///< Vrai si le défilement horizontal est permis.
				/// @brief Cadre défilable SANS barre visible (NkGuiWindowFlags::NK_GuiWindowFlags_No_Scrollbar) :
				/// molette et bornage restent, seuls piste/flèches/pouce ne se
				/// dessinent pas : pour un panneau qui porte ses propres ascenseurs
				/// et où la grande barre externe faisait doublon (NkUIDesign, 01/09).
				bool noBar = false;
				/// @brief Hauteur de la BANDE FIXE en cours de peinture (0 = aucune).
				/// Posée par `NkGuiFixedBandStart`, consommée par sa fin : c'est
				/// ce qui permet à la fin de savoir de combien rétrécir la zone
				/// défilable sans que l'appelant redonne le chiffre : un chiffre
				/// redonné est un chiffre qui peut différer du premier.
				float32 highBand = 0.f;
				/// @brief La marge que la disposition avait posée d'elle-même avant le
				/// premier élément, retenue à l'ouverture de la bande et remise
				/// à sa fermeture.
				///
				/// ⚠️ ON LA RETIENT, ON NE L'ÉCRIT PAS. Une première version
				///    remettait le curseur sur `contentTop` tout court : la
				///    première ligne se collait au bas de l'en-tête, alors que
				///    sans bande elle respirait de 10 px. Coder ce 10 ici en
				///    aurait fait une seconde vérité, fausse le jour où la
				///    disposition change de marge.
				float32 bandMargin = 0.f;
				NkGuiLayout savedLayout; ///< Placement du parent, repris à la fermeture de la zone.
		};

		/// @brief Largeurs de colonnes redimensionnées par l'utilisateur (px ; 0 = non touché
		/// → largeur de TableSetupColumn). Persistant par table.
		static constexpr int32 NkGuiTableMaxCols = 16;

		/**
		 * @struct NkGuiTableW
		 * @brief Largeurs de colonnes d'une table redimensionnées par l'utilisateur, et son tri, persistants par
		 * table.
		 */
		struct NkGuiTableW {
				float32 w[NkGuiTableMaxCols] = {}; ///< largeurs de colonnes (resize interne)
				float32 total = 0.f;			   ///< largeur globale override (0 = auto-remplir) : ResizableOuter
				int32 sortCol = -1;				   ///< colonne triée (-1 = aucune) : Sortable
				bool sortAsc = true;			   ///< sens du tri
		};

		/**
		 * @struct NkGuiMenuStyle
		 * @brief (02/10) LE STYLE DE MENU QU'UN HOTE PEUT DECLARER : NKCode, menu ≡ de la
		 * Synthese (maquette D, variante 2) : entrees de 30 px, colonne d'icones,
		 * survol doux, et les SOUS-MENUS poses DANS une colonne du panneau au lieu de
		 * surgir a cote.
		 * ⚠️ INACTIF PAR DEFAUT, et c'est la condition : `actif == false` laisse le
		 *    dessin historique de TOUS les menus de TOUTES les applications au pixel
		 *    pres. L'hote l'arme autour de son dessin, puis le desarme.
		 */
		struct NkGuiMenuStyle {
				bool active = false; ///< Vrai si ce style de menu est en vigueur.
				/// @brief Le niveau de popup du panneau de l'hote : le style vaut a ce niveau et
				/// au-dessus ; ses sous-menus sont au niveau suivant.
				int32 level = 0;
				float32 height = 30.f;		 ///< hauteur d'une entree
				float32 radius = 7.f;		 ///< arrondi du survol
				float32 indent = 10.f;		 ///< retrait de l'icone (ou du libelle) dans l'entree
				float32 icon = 15.f;		 ///< cote de l'icone ; 0 = pas de colonne d'icones
				float32 gap = 10.f;			 ///< entre l'icone et le libelle
				float32 separator = 11.f;	 ///< hauteur d'un separateur (trait au milieu)
				NkColor hover{0, 0, 0, 0};	 ///< fond d'une entree survolee / sous-menu ouvert
				NkColor text{0, 0, 0, 0};	 ///< libelle (le survol ne le change pas)
				NkColor greyed{0, 0, 0, 0};	 ///< libelle d'une entree sans backend
				NkColor muted{0, 0, 0, 0}; ///< raccourcis, chevrons, titre de colonne
				NkColor tint{0, 0, 0, 0};	 ///< teinte des icones
				NkColor line{0, 0, 0, 0};	 ///< separateurs
				/// @brief L'icone d'une entree, d'apres son libelle (0 = pas d'icone, la place
				/// reste : les libelles restent alignes, comme dans la maquette).
				/// `teinte` arrive a `teinte` du style : une icone COLOREE (pastille) la
				/// remet a blanc pour garder ses couleurs.
				uint32 (*iconOf)(void *user, const char *label, const char *end, NkColor *tint) = nullptr;
				void *iconUser = nullptr; ///< Pointeur libre rendu à la fonction qui dessine l'icône.
				/// @brief LA COLONNE DES SOUS-MENUS : un sous-menu ouvert depuis le niveau
				/// `niveau` se pose DANS ce rectangle (sans cadre propre), son titre en
				/// capitales en tete. w <= 0 : le sous-menu surgit a cote, comme avant.
				NkRect column{0.f, 0.f, 0.f, 0.f};
				float32 columnTitle = 30.f; ///< hauteur du titre de la colonne
				/// @brief Pose par BeginMenu juste avant d'ouvrir le popup de la colonne, lu (et
				/// remis a faux) par le popup : fond sans cadre, trait a gauche.
				bool currentColumn = false;
				/// @brief (05/10) LE CADRE des popups du style (menus deroulants, sous-menus qui
				/// surgissent, combos) : rayon > 0 = l'ombre, le fond et le contour
				/// ci-dessous, arrondis ; 0 = le cadre d'avant (theme.panel, theme.border).
				float32 frameRadius = 0.f;
				NkColor background{0, 0, 0, 0}; ///< alpha 0 = theme.panel
				NkColor contour{0, 0, 0, 0};	///< alpha 0 = theme.border
				NkColor shadow{0, 0, 0, 0};		///< alpha 0 = pas d'ombre
		};

		/**
		 * @struct NkGuiContext
		 * @brief Contexte principal. Explicite (multi-instance) ; un « contexte courant »
		 *         permet l'API immédiate terse (nkgui::Button(...) sans passer ctx).
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiContext {
				int32 viewW = 0; ///< Largeur de la vue, en pixels.
				int32 viewH = 0; ///< Hauteur de la vue, en pixels.
				float32 scale = 1.f; ///< facteur d'échelle UI (DPI/HiDPI) : voir SetUiScale/Scaled
				NkGuiTheme theme; ///< Thème en vigueur.
				NkGuiSyntax syntax; ///< couleurs de coloration syntaxique (langages)
				NkGuiInput input; ///< Entrées de l'image courante.
				// ── ENTREE REELLE D'UNE MODALE DESSINEE DEPUIS UN PANNEAU (2026-09-24) ──
				// Quand une modale a reserve la saisie (NkGuiInput::ReserverSaisie), l'hote
				// (NkEditorShell) vide `input` pendant le passage des PANNEAUX pour qu'aucun
				// ne reagisse sous le dialogue. Mais une modale dessinee DEPUIS un panneau
				// (la confirmation de fermeture d'onglet de NKCode) se trouvait privee de
				// ses propres clics : boutons visibles, aucun ne repondait (Rodolf,
				// 2026-09-24). L'hote depose ici l'entree reelle le temps de ce passage ;
				// les modales (NkModalDraw, NkModalFrameDraw) la lisent, les panneaux non.
				// Hors de ce passage : `inputModalValid` est faux et tout lit `input`.
				NkGuiInput inputModal; ///< Copie des entrées gardée pour la couche modale.
				bool inputModalValid = false; ///< Vrai si la copie modale des entrées est à jour.

				/**
				 * @fn InputModal
				 * @brief L'entree que doit lire une MODALE : la reelle si l'hote l'a deposee.
				 * @return L'entrée réelle (`inputModal`) quand l'hôte l'a mise de côté pour la modale, sinon
				 *         `input`.
				 */
				NkGuiInput &InputModal() noexcept {
					return inputModalValid ? inputModal : input;
				}

				NkGuiDrawList dl;		 ///< couche principale (rendue en 1er)
				NkGuiDrawList dlOverlay; ///< couche popups/overlay (rendue PAR-DESSUS)
				/// @brief (09/11) LA COUCHE DES DECORATIONS DE PANNEAUX : au-dessus des fenetres (elle est fusionnee
				///        dans `dl`
				/// APRES elles, a EndFrame), SOUS tout l'overlay (menus, menus contextuels, palettes, modales,
				/// infobulle). Un contour ou des coins arrondis poses sur les panneaux (les ilots de NKCode) s'y
				/// peignent. Peints dans `dlOverlay`, ils passaient par-dessus les menus ouverts (Rodolf, 09/11 : « on
				/// peut voir les traits en arriere non lies au menu ») : l'overlay est peint dans l'ordre ou le code
				/// passe, et la barre de menus passe en premier.
				NkGuiDrawList dlOverPanels;
				NkGuiLayout layout; ///< Placement courant.

				// ── PLACEMENT EXPLICITE (2026-08-18) ──────────────────────────────
				/// @brief Mesure : sur 114 fonctions declarees dans NkGuiWidgets.h, **12
				/// acceptent un NkRect et 102 se placent elles-memes** via
				/// NextItemRect. Une interface pilotee par rectangles (NKCraft)
				/// ne pouvait donc appeler que 12 d'entre elles : pas par
				/// indiscipline, faute de moyen. Ces deux champs sont ce moyen : un
				/// rectangle POSE pour le PROCHAIN widget seulement, consomme par
				/// NextItemRect. Voir SetNextItemRect.
				NkRect nextItemRect = {0.f, 0.f, 0.f, 0.f};
				bool nextItemRectSet = false; ///< Vrai si le rectangle du prochain widget est imposé.
				NkGuiFont *font = nullptr;	   ///< police d'interface par défaut (posée par l'app)
				NkGuiFont *codeFont = nullptr; ///< police monospace pour le code/terminal (optionnelle ; sinon = font)

				// PILE de popups ouverts (chaîne menu → sous-menu → sous-sous-menu…).
				// `curPopupLevel` = niveau en cours de DESSIN (-1 = couche principale) ;
				// la liste active est l'overlay dès qu'on dessine un popup.
				static constexpr int32 PopupMax = 8; ///< Nombre maximal de fenêtres surgissantes empilées.
				NkGuiId popupStack[PopupMax] = {}; ///< id du popup à chaque niveau
				NkRect popupRects[PopupMax] = {};  ///< zone de chaque niveau
				NkGuiLayout popupSaved[PopupMax];  ///< layout sauvegardé par niveau
				int32 popupDepth = 0;			   ///< nb de popups ouverts
				/// @brief Nombre de dialogues MODAUX deja dessines dans la frame courante.
				/// Sert a n'assombrir le fond QU'UNE FOIS : une modale ouverte
				/// au-dessus d'une autre doit laisser voir celle du dessous, pas
				/// l'enfouir sous un second voile (regle de Rihen, 13 aout 2026).
				/// Remis a zero au debut de chaque frame, comme les draw-lists.
				int32 modalDepth = 0;
				int32 curPopupLevel = -1; ///< niveau dessiné (-1 = principale)
				/// @brief (09/11) LES POPUPS AU PREMIER PLAN. Un popup se peint dans `dlOverlay` au moment ou son code
				///        passe :
				/// un menu de la barre, au DEBUT de l'image. Tout ce que l'image peignait ensuite dans l'overlay (les
				/// ilots de NKCode, les surcouches de panneau, les sous-fenetres d'extension, le bord de la fenetre)
				/// passait donc PAR-DESSUS le menu ouvert. BeginPopupLevel et EndPopup (niveau 0) notent ici l'etendue,
				/// dans les index de `dlOverlay`, de chaque popup peint ; EndFrame la deplace a la FIN de l'overlay,
				/// avant l'infobulle (seule a rester au-dessus). Le popup garde tout ce qui a ete peint pendant lui
				/// (sous-menus, surlignages). Une image ou une modale est peinte (`modalDepth`) garde l'ordre du code :
				/// la modale reste le dessus.
				static constexpr int32 PopupPlanMax = 4;
				uint32 popupPlanStart[PopupPlanMax] = {}; ///< index de `dlOverlay` ou commence chaque popup de l'image
				uint32 popupPlanEnd[PopupPlanMax] = {};	  ///< et ou il finit
				int32 popupPlanN = 0;					  ///< popups notes cette image
				bool popupPlanOpen = false;				  ///< un popup de niveau 0 est en train de se peindre
				bool popupsInForeground = true; ///< false : l'ordre d'avant le 09/11 (contre-epreuve des bancs)
				int32 comboNav = 0;				///< item surligné au clavier dans un combo ouvert
				bool comboEnter = false;		///< Entrée pressée dans le combo (consommé par l'appelant)
				/// @brief Hook : actions de panneau dessinées sur la BARRE D'ONGLETS du dock (à
				/// droite). Appelé par DockRenderNode après les onglets, avec le rect de
				/// la barre + la fenêtre active. Permet "+ / combo" sur la ligne d'onglets.
				void *dockHeaderUser = nullptr;
				/// @brief Rappel appelé pour dessiner l'en-tête d'un panneau ancré.
				void (*dockHeaderFn)(NkGuiContext &, const NkRect &, NkGuiId, void *) = nullptr;
				NkVec2 popupPos = {0.f, 0.f};			   ///< ancrage (menu contextuel)
				NkRect popupAnchor = {0.f, 0.f, 0.f, 0.f}; ///< zone déclencheur (ne ferme pas)

				// ── ROUTEUR D'OCCLUSION UNIFIÉ (surfaces flottantes « maison ») ─────
				/// @brief PROBLÈME DE FOND résolu ici : les overlays applicatifs (modals, palettes,
				/// popovers, peek…) faisaient des hit-tests BRUTS (rect + mouseClicked) qui
				/// ignoraient ce qui est dessiné AU-DESSUS d'eux → traversées de clics,
				/// boutons inertes, consommations manuelles fragiles dupliquées partout.
				/// PRINCIPE : chaque surface flottante déclare son rect + sa couche CHAQUE
				/// frame (PushOcclusion) pendant son dessin ; tous les hit-tests passent par
				/// InputHits/ClickIn qui refusent un point recouvert par une couche PLUS
				/// HAUTE que celle en cours de dessin (curInputLayer). Comme hotIdPrev, la
				/// liste lue est celle de la FRAME PRÉCÉDENTE (stable pour toute la frame,
				/// indépendante de l'ordre de dessin des panneaux). Couches conseillées :
				/// 0 fond/panneaux · 50 menus/palettes/popovers · 100 modals · 200 debug.
				static constexpr int32 OcclMax = 16;
				NkRect occlRects[OcclMax] = {}; ///< frame PRÉCÉDENTE (lecture, stable)
				/// @brief Couche d'entrée de chaque rectangle occultant de l'image précédente.
				int32 occlLayers[OcclMax] = {};
				int32 occlCount = 0; ///< Nombre de rectangles occultants de l'image précédente.
				NkRect occlRectsNew[OcclMax] = {}; ///< frame COURANTE (écriture)
				/// @brief Couche d'entrée de chaque rectangle occultant de l'image courante.
				int32 occlLayersNew[OcclMax] = {};
				int32 occlCountNew = 0; ///< Nombre de rectangles occultants de l'image courante.
				int32 curInputLayer = 0; ///< couche de la surface en cours de dessin

				// Déclare une surface flottante pour CETTE frame (lue à la suivante).
				/**
				 * @fn PushOcclusion
				 * @brief Déclare une surface flottante pour cette image ; elle masque les couches inférieures à
				 * l'image suivante.
				 * @param r Le rectangle de la surface, en pixels.
				 * @param layer Sa couche d'entrée.
				 * @note Au-delà de OcclMax surfaces par image, la déclaration est ignorée.
				 */
				void PushOcclusion(const NkRect &r, int32 layer) noexcept {
					if (occlCountNew < OcclMax) {
						occlRectsNew[occlCountNew] = r;
						occlLayersNew[occlCountNew] = layer;
						++occlCountNew;
					}
				}

				// Le point est-il ATTEIGNABLE par la surface de couche `curInputLayer` ?
				// (refusé si un rect d'une couche STRICTEMENT supérieure le recouvre)
				/**
				 * @fn PointReachable
				 * @brief Indique si un point est atteignable par la surface de la couche d'entrée courante
				 * (`curInputLayer`).
				 * @param p Le point, en pixels.
				 * @return Faux si une surface d'une couche strictement supérieure le recouvre.
				 */
				bool PointReachable(const NkVec2 &p) const noexcept {
					for (int32 i = 0; i < occlCount; ++i)
						if (occlLayers[i] > curInputLayer && NkGuiRectContains(occlRects[i], p))
							return false;
					return true;
				}

				// Hit-test UNIFIÉ : souris dans `r` ET non recouverte par une couche
				// supérieure. À utiliser PARTOUT à la place de NkGuiRectContains(mousePos).
				/**
				 * @fn InputHits
				 * @brief Test de survol unifié : la souris est dans `r` et n'est pas recouverte par une couche
				 * supérieure.
				 * @param r Le rectangle, en pixels.
				 * @return Vrai si la souris atteint `r`.
				 * @note À utiliser partout à la place de NkGuiRectContains(input.mousePos).
				 */
				bool InputHits(const NkRect &r) const noexcept {
					return NkGuiRectContains(r, input.mousePos) && PointReachable(input.mousePos);
				}

				// Clic gauche UNIFIÉ dans `r` (occlusion respectée).
				/**
				 * @fn ClickIn
				 * @brief Clic gauche unifié dans `r`, occlusion respectée.
				 * @param r Le rectangle, en pixels.
				 * @return Vrai si le bouton gauche vient d'être cliqué et que la souris atteint `r`.
				 */
				bool ClickIn(const NkRect &r) const noexcept {
					return input.mouseClicked[0] && InputHits(r);
				}

				// RAII : fixe la couche d'input pendant le dessin d'une surface flottante.
				/**
				 * @struct NkInputLayerScope
				 * @brief Fixe la couche d'entrée pendant le dessin d'une surface flottante, et la rétablit à la
				 * sortie de portée.
				 */
				struct NkInputLayerScope {
						NkGuiContext *c; ///< Contexte dont la couche d'entrée est changée.
						int32 saved; ///< Couche d'entrée à rétablir.

						/// @brief Passe sur une couche d'entrée pour la durée de la portée.
						/// @param ctx Le contexte NKGui.
						/// @param layer La couche d'entrée à activer.
						NkInputLayerScope(NkGuiContext &ctx, int32 layer) : c(&ctx), saved(ctx.curInputLayer) {
							ctx.curInputLayer = layer;
						}

						/// @brief Rétablit la couche d'entrée précédente.
						~NkInputLayerScope() {
							c->curInputLayer = saved;
						}
				};

				// ── LE FOCUS DE PANNEAU (2026-10-10) : STRICTEMENT ADDITIF ─────────
				//  Rodolf : « on doit implementer ce systeme de focus de panneau, c'est
				//  important ». NKGui savait quel widget est survole (`hotId`) et lequel
				//  est en interaction (`activeId`), pas QUEL PANNEAU A LE CLAVIER : chaque
				//  application le devinait au survol. Defaut mesure dans le tableau blanc
				//  de NKCode : la souris posee sur le tableau, un J tape dans le chat
				//  faisait une union, un Suppr effacait les formes choisies.
				//
				//  LE CONTRAT, en trois gestes :
				//   1. le panneau se DECLARE a chaque image, autour de son dessin :
				//      `PanelStart(id, rect)` ... `PanelEnd()` (ou `NkPanelScope`) ;
				//   2. un clic (gauche, droit ou milieu) qui l'ATTEINT lui donne le focus ;
				//      un clic ailleurs le retire. « Atteindre » est la regle des widgets
				//      (ItemHoverable) : pas sous une surface d'une couche superieure
				//      (PushOcclusion), pas sous un popup plus profond, pas sous une autre
				//      fenetre. Entre plusieurs panneaux atteints, le DERNIER declare
				//      gagne -- il est peint par-dessus, comme `hotId`.
				//   3. une seule question : `KeyboardPanel(id)`.
				//  LES SURCOUCHES NE DEPLACENT PAS LE FOCUS : un clic dans un popup ouvert
				//  (ou son ancre), sur une surface d'une couche > 0, sous une modale
				//  (`modalDepth`, `appModal`, `ReserveInput` de l'image d'avant), dans la
				//  barre de menus ou dans la barre de titre de l'hote (`titleBarH`) ne donne
				//  ni ne retire rien. Lu au DEBUT de l'image, comme `hotIdPrev` et
				//  l'occultation : le menu qui se referme sur ce clic compte encore.
				//  Le focus se RESOUT en fin d'image (EndFrame) : pendant l'image du clic,
				//  la reponse est celle d'avant -- independante de l'ordre de dessin.
				//  ⚠️ Un panneau qui ne se declare pas ne prend jamais le focus, et un clic
				//     chez lui le RETIRE aux autres : l'oubli echoue FERME (le clavier ne va
				//     a personne), jamais ouvert (le clavier n'arrive pas au mauvais).
				//  Temoin : Applications/NKGuiInteractTest (CasePanelFocus.h), une mutation
				//  par regle : NK_FOCUS_MUTATION=collant|garde|popup|surcouche|frappe|proprietaire.
				NkGuiId panelFocus = NKGUI_ID_NONE; ///< le panneau qui a le clavier (persistant ; NONE = aucun)
				static constexpr int32 PanelStackMax = 8; ///< Profondeur maximale de la pile des panneaux.
				NkGuiId panelStack[PanelStackMax] = {};		 ///< panneaux en cours de dessin (imbriques)
				NkGuiId panelFieldStart[PanelStackMax] = {}; ///< `inputId` a l'ouverture de chacun
				int32 panelDepth = 0; ///< Profondeur courante de la pile des panneaux.
				NkGuiId panelClaimed = NKGUI_ID_NONE; ///< le panneau atteint par le clic de CETTE image
				bool panelClick = false;			  ///< un clic (bouton 0, 1 ou 2) a eu lieu a cette image
				bool panelNeutralClick = false;		  ///< ... sur une surcouche : il ne deplace pas le focus
				/// @brief Le champ texte focalise (`inputId`) dont on connait le panneau, et ce
				/// panneau : celui dans lequel `inputId` a CHANGE (le plus interieur). Un
				/// focus pose hors de tout panneau laisse le proprietaire inconnu : le
				/// champ compte alors comme « ailleurs » pour tous.
				NkGuiId fieldPanelId = NKGUI_ID_NONE;
				NkGuiId fieldPanel = NKGUI_ID_NONE; ///< Panneau qui détient le champ de saisie actif.
				/// @brief LES CHAMPS EN FRAPPE DECLARES (`NoteTyped`), par panneau : ceux dont le
				/// focus ne passe pas par `inputId` (le champ d'overlay du kit, dont
				/// l'application tient le focus). Image PRECEDENTE (lue) et image COURANTE
				/// (ecrite) : un champ dessine APRES le panneau qui interroge compte aussi.
				static constexpr int32 TypedMax = 4;
				NkGuiId typedPanels[TypedMax] = {}; ///< image precedente (NONE = hors panneau)
				int32 typedCount = 0; ///< Nombre de champs de saisie vus à l'image précédente.
				NkGuiId typedPanelsNew[TypedMax] = {}; ///< image courante
				int32 typedCountNew = 0; ///< Nombre de champs de saisie vus à l'image courante.

				/**
				 * @fn PanelStart
				 * @brief Ouvre la declaration d'un panneau pour CETTE image (a refermer par
				 * `PanelEnd`). `r` : la zone ou un clic lui donne le focus.
				 * @param id L'id du panneau.
				 * @param r La zone où un clic lui donne le focus, en pixels.
				 */
				void PanelStart(NkGuiId id, const NkRect &r) noexcept;
				/**
				 * @fn PanelEnd
				 * @brief Referme la déclaration du panneau ouvert par NkGuiContext::PanelStart.
				 */
				void PanelEnd() noexcept;

				/**
				 * @fn CurrentPanel
				 * @brief Le panneau en cours de dessin (NONE hors de tout panneau).
				 * @return L'id du panneau en cours de dessin, ou NKGUI_ID_NONE.
				 */
				NkGuiId CurrentPanel() const noexcept {
					const int32 n = panelDepth < PanelStackMax ? panelDepth : PanelStackMax;
					return n > 0 ? panelStack[n - 1] : NKGUI_ID_NONE;
				}

				/**
				 * @fn FocusedPanel
				 * @brief Le panneau `id` a-t-il le focus (sans juger la frappe ni les menus) ?
				 * @param id L'id du panneau.
				 * @return Vrai si `id` n'est pas NKGUI_ID_NONE et a le focus.
				 */
				bool FocusedPanel(NkGuiId id) const noexcept {
					return id != NKGUI_ID_NONE && panelFocus == id;
				}

				/**
				 * @fn NoteTyped
				 * @brief Un champ texte declare qu'il est EN FRAPPE a cette image, dans le
				 * panneau en cours de dessin. Pour un champ dont le focus ne passe pas
				 * par `inputId` (ceux de NKGui n'ont rien a faire).
				 */
				void NoteTyped() noexcept;
				/**
				 * @fn TypedTextOutside
				 * @brief Un texte est-il en frappe AILLEURS que dans le panneau `id` ?
				 * @param id L'id du panneau.
				 * @return Vrai si un champ texte est en frappe dans un autre panneau.
				 */
				bool TypedTextOutside(NkGuiId id) const noexcept;
				/**
				 * @fn KeyboardPanel
				 * @brief LA QUESTION : le panneau `id` a-t-il le clavier ? Oui s'il a le focus,
				 * qu'aucun menu de NKGui n'est ouvert, qu'aucune modale n'a reserve la
				 * saisie, et qu'aucun champ texte n'est en frappe ailleurs que chez lui.
				 * Un texte en frappe DANS le panneau reste son affaire : lui seul sait
				 * quelles touches vont a son champ.
				 * @param id L'id du panneau.
				 * @return Vrai si le panneau a le clavier.
				 */
				bool KeyboardPanel(NkGuiId id) const noexcept;

				/**
				 * @struct NkPanelScope
				 * @brief RAII : `PanelStart` a la construction, `PanelEnd` a la destruction.
				 */
				struct NkPanelScope {
						NkGuiContext *c; ///< Contexte sur lequel le panneau est ouvert.

						/// @brief Ouvre un panneau pour la durée de la portée.
						/// @param ctx Le contexte NKGui.
						/// @param id L'identifiant du panneau.
						/// @param r Le rectangle du panneau.
						NkPanelScope(NkGuiContext &ctx, NkGuiId id, const NkRect &r) : c(&ctx) {
							ctx.PanelStart(id, r);
						}

						/// @brief Ferme le panneau.
						~NkPanelScope() {
							c->PanelEnd();
						}

						/// @brief Copie interdite : la portée ferme son panneau une seule fois.
						NkPanelScope(const NkPanelScope &) = delete;
						/// @brief Affectation interdite, pour la même raison.
						NkPanelScope &operator=(const NkPanelScope &) = delete;
				};

				// ── Fenêtres flottantes (Begin/End) ───────────────────────────────
				/// @brief Chaque fenêtre dessine dans SA draw-list (pool `winDL`), fusionnées dans
				/// `dl` triées par z-order à EndFrame → recouvrement correct + passage devant.
				static constexpr int32 WinMax = 32;
				NkGuiDrawList winDL[WinMax];			 ///< pool de draw-lists (1 par fenêtre/frame)
				int32 winMeta[WinMax] = {};				 ///< index meta de la fenêtre frame k
				int32 winZ[WinMax] = {};				 ///< z-order de la fenêtre frame k (tri)
				int32 winCount = 0;						 ///< fenêtres soumises cette frame
				int32 curWindow = -1;					 ///< fenêtre courante (= index pool), -1 = aucune
				NkGuiId curWindowId = NKGUI_ID_NONE;	 ///< id de la fenêtre courante
				NkGuiLayout winSavedLayout;				 ///< layout sauvegardé hors-fenêtre
				NkVector<NkGuiWindowMeta> windowMeta;	 ///< état persistant par fenêtre
				NkGuiId hoveredWindowId = NKGUI_ID_NONE; ///< fenêtre au-dessus sous le curseur (frame préc.)
				int32 windowZTop = 0;					 ///< compteur de z-order (passage devant)
				NkVec2 winDragOff = {0.f, 0.f};			 ///< offset souris→origine pendant le déplacement
				bool curWindowDocked = false;			 ///< la fenêtre courante est-elle ancrée ?
				/// @brief SetNextWindowPos/Size : appliqués à la CRÉATION de la prochaine fenêtre (FirstUseEver).
				bool hasNextPos = false;
				bool hasNextSize = false; ///< Vrai si la taille de la prochaine fenêtre est imposée.
				NkVec2 nextPos = {0.f, 0.f}; ///< Position demandée pour la prochaine fenêtre.
				NkVec2 nextSize = {0.f, 0.f}; ///< Taille demandée pour la prochaine fenêtre.

				// ── Docking (arbre de nœuds) ───────────────────────────────────────
				NkVector<NkGuiDockNode> dockNodes; ///< Noeuds de l'arbre d'ancrage.
				int32 dockRoot = -1; ///< racine de l'arbre (-1 = pas de dockspace)
				NkGuiId dockSpaceId = NKGUI_ID_NONE; ///< Identifiant de l'espace d'ancrage.
				NkRect dockSpaceRect = {0.f, 0.f, 0.f, 0.f}; ///< Rectangle de l'espace d'ancrage.
				NkGuiId movingWindowId = NKGUI_ID_NONE; ///< fenêtre flottante dont le titre est draggé (→ dock)
				bool windowDockingEnabled =
					false; ///< OPT-IN : droper une fenêtre sur une AUTRE flottante → hôte d'onglets (#3)
				int32 dockTargetNode = -1;	   ///< feuille visée pendant le drag
				int32 dockTargetZone = -1;	   ///< 0 centre, 1 G, 2 D, 3 H, 4 B
				bool dockTabAddButton = false; ///< l'app active le bouton « + » sur les barres d'onglets
				bool dockHideSingleTab =
					false; ///< masque la barre d'onglets d'un nœud à 1 seul panneau (façon VSCode/IDE)
				// ── (2026-10-01) LES ÎLOTS : STRICTEMENT ADDITIF ───────────────────
				// L'apparence « Synthèse » de NKCode pose ses panneaux en îlots
				// détachés sur un fond : il lui faut un ÉCART entre deux feuilles,
				// la COULEUR de cet écart et un séparateur invisible au repos. Les
				// défauts rendent l'historique au pixel près (4 px, fond
				// `theme.bgPrimary`, trait visible) : aucun autre hôte ne bouge.
				float32 dockGap = 4.f;				   ///< écart entre deux feuilles du dock (px)
				NkColor dockBackground = {0, 0, 0, 0}; ///< fond des écarts ; alpha 0 = `theme.bgPrimary`
				bool dockSeparatorVisible = true;	   ///< trait du séparateur au repos (survol : toujours)
				bool menuBarBottomLine = true; ///< (05/10) le trait sous la barre de menus (faux : les îlots de NKCode)
				/// @brief Rayon des coins des îlots (px écran) ; 0 = pas d'îlots (l'historique).
				/// Les barres de défilement du kit s'en servent pour se COLLER au bord de
				/// l'îlot et s'arrêter où le coin commence (NkEditorScrollbar.h).
				float32 dockIslandRadius = 0.f;

				/// @brief Modale applicative : l'app (ex. NKCode) leve ce flag tant qu'un dialogue
				/// modal (creation de projet, proprietes...) est ouvert. Le shell masque
				/// alors l'input du corps (panneaux) au profit de l'overlay.
				/// ⚠️ (R17, 14/09) DECLARATION PAR IMAGE : NkEditorShell le remet a faux en
				///    debut d'image et lit aussi la declaration de l'image precedente. A
				///    reposer a CHAQUE image tant que le dialogue est ouvert. L'ancien contrat
				///    (« mis a true a l'ouverture, false a la fermeture -- le shell ne le reset
				///    pas ») a laisse trois sources de NKUIDesign masquer le corps pour toujours.
				///    NKGui lui-meme ne lit pas ce drapeau -- (10/10) SAUF le focus de panneau :
				///    BeginFrame lit la declaration de l'image d'avant, et un clic sous une
				///    modale declaree ne deplace pas le focus (voir « LE FOCUS DE PANNEAU »).
				bool appModal = false;

				/// @brief Ecran plein cadre applicatif : quand leve, le shell remplace le corps
				/// (barre d'outils + panneaux) par l'ecran de demarrage de l'app (launcher).
				/// App-gere (true tant que le launcher remplace l'editeur).
				bool appFullScreen = false;

				/// @brief Hauteur REELLE de la barre de titre (posee par le shell chaque frame) :
				/// l'ecran de demarrage doit commencer en dessous, sinon il la recouvre.
				float32 titleBarH = 0.f;

				/// @brief Presse-papiers : cable par l'app (la fenetre OS). Decouple de NKWindow
				/// via void* + NkString. Les widgets appellent GetClipboard/SetClipboard.
				void *clipboardUser = nullptr;
				/// @brief Rappel de l'application qui lit le presse-papiers.
				void (*clipboardGetFn)(void *, NkString &) = nullptr;
				/// @brief Rappel de l'application qui écrit le presse-papiers.
				void (*clipboardSetFn)(void *, const char *) = nullptr;

				/// @brief (Q9) L'IMAGE du presse-papiers (un bitmap copie), fournie par l'hote :
				/// RGBA 8 bits, ligne par ligne, du haut vers le bas. Faux = pas
				/// d'image, ou plateforme qui ne sait pas la lire (`motif` le dit).
				bool (*clipboardImageFn)(void *, NkVector<uint8> &rgba, int32 &w, int32 &h,
										 NkString &pattern) = nullptr;

				/**
				 * @fn GetClipboardImage
				 * @brief Lit l'image du presse-papiers par le rappel de l'hôte : RGBA 8 bits, rangée par rangée, du
				 * haut vers le bas.
				 * @param rgba Reçoit les pixels.
				 * @param w Reçoit la largeur, en pixels.
				 * @param h Reçoit la hauteur, en pixels.
				 * @param pattern Reçoit la raison d'un échec.
				 * @return Faux s'il n'y a pas d'image, si la plateforme ne sait pas la lire ou si l'application ne
				 *         relie pas ce rappel.
				 */
				bool GetClipboardImage(NkVector<uint8> &rgba, int32 &w, int32 &h, NkString &pattern) const {
					if (!clipboardImageFn) {
						pattern = NkString("l'application ne relie pas le presse-papiers image");
						return false;
					}
					return clipboardImageFn(clipboardUser, rgba, w, h, pattern);
				}

				/// @brief (05/11) LES FICHIERS du presse-papiers (copies dans l'Explorateur de Windows ou dans NKCode)
				///        et le
				/// glisser vers l'exterieur, fournis par l'hote. UN SEUL presse-papiers : poser du texte remplace les
				/// fichiers, et inversement.
				bool (*clipboardFilesGetFn)(void *, NkVector<NkString> &paths, bool &cut) = nullptr;
				/// @brief Rappel qui place des fichiers dans le presse-papiers, en copie ou en coupe.
				bool (*clipboardFilesSetFn)(void *, const NkVector<NkString> &paths, bool cut) = nullptr;
				/// @brief Rappel qui lance un glisser de fichiers et rend l'effet obtenu.
				bool (*fileDragFn)(void *, const NkVector<NkString> &paths, bool allowMove, int32 &effect) = nullptr;

				/**
				 * @fn GetClipboardFiles
				 * @brief Lit les fichiers du presse-papiers par le rappel de l'hôte.
				 * @param paths Reçoit les chemins (vidé d'abord).
				 * @param cut Reçoit vrai si les fichiers ont été coupés, faux s'ils ont été copiés.
				 * @return Faux s'il n'y a pas de fichiers ou si l'application ne relie pas ce rappel.
				 */
				bool GetClipboardFiles(NkVector<NkString> &paths, bool &cut) const {
					paths.Clear();
					cut = false;
					return clipboardFilesGetFn ? clipboardFilesGetFn(clipboardUser, paths, cut) : false;
				}

				/**
				 * @fn SetClipboardFiles
				 * @brief Pose des fichiers dans le presse-papiers par le rappel de l'hôte ; ils remplacent le texte.
				 * @param paths Les chemins.
				 * @param cut Vrai pour couper, faux pour copier.
				 * @return Faux si l'hôte refuse ou si l'application ne relie pas ce rappel.
				 */
				bool SetClipboardFiles(const NkVector<NkString> &paths, bool cut) {
					return clipboardFilesSetFn ? clipboardFilesSetFn(clipboardUser, paths, cut) : false;
				}

				/**
				 * @fn BeginFileDrag
				 * @brief Commence un glisser de fichiers vers l'extérieur de l'application, par le rappel de l'hôte.
				 * @param paths Les chemins glissés.
				 * @param allowMove Vrai pour permettre un déplacement, pas seulement une copie.
				 * @param effect Reçoit l'effet obtenu, rendu par l'hôte ; 0 sans rappel.
				 * @return Faux si l'hôte refuse ou si l'application ne relie pas ce rappel.
				 */
				bool BeginFileDrag(const NkVector<NkString> &paths, bool allowMove, int32 &effect) {
					effect = 0;
					return fileDragFn ? fileDragFn(clipboardUser, paths, allowMove, effect) : false;
				}

				/**
				 * @fn GetClipboard
				 * @brief Le TEXTE du presse-papiers ; s'il n'y a que des FICHIERS (copies dans l'Explorateur), leurs
				 * chemins, un par ligne -- comme les autres applications les collent. `enLine` : sur UNE ligne, separes
				 * par des espaces, entre guillemets si besoin (un terminal ne doit pas executer une commande par
				 * fichier).
				 * @param enLine Vrai : les chemins de fichiers sur une seule ligne, séparés par des espaces, entre
				 *        guillemets si besoin.
				 * @return Le texte, vide si rien n'est lisible.
				 */
				NkString GetClipboard(bool enLine = false) const {
					NkString s;
					if (clipboardGetFn)
						clipboardGetFn(clipboardUser, s);
					if (s.Empty() && clipboardFilesGetFn) {
						NkVector<NkString> f;
						bool cut = false;
						if (clipboardFilesGetFn(clipboardUser, f, cut))
							for (usize i = 0; i < f.Size(); ++i) {
								if (i)
									s += enLine ? " " : "\n";
								const bool blanks = enLine && f[i].Contains(" ");
								if (blanks)
									s += "\"";
								s += f[i];
								if (blanks)
									s += "\"";
							}
					}
					return s;
				}

				/**
				 * @fn SetClipboard
				 * @brief Pose un texte dans le presse-papiers par le rappel de l'hôte ; sans rappel, rien ne se
				 * passe.
				 * @param t Le texte UTF-8.
				 */
				void SetClipboard(const char *t) {
					if (clipboardSetFn)
						clipboardSetFn(clipboardUser, t);
				}

				int32 dockTabAddNode = -1; ///< feuille où « + » a été cliqué (lu par l'app après DockSpace)
				NkGuiId dockTabCloseWin = NKGUI_ID_NONE; ///< (08/11) fenetre dont la CROIX d'onglet a ete cliquee (lue,
														 ///< puis remise a NONE, par l'app)
				NkGuiId dockOverflowPopup = NKGUI_ID_NONE; ///< popup « onglets cachés » ouvert (overflow)
				int32 dockOverflowNode = -1;			   ///< feuille dont l'overflow est ouvert
				NkVec2 dockOverflowPos = {0.f, 0.f}; ///< Position demandée pour le menu de débordement d'un ancrage.

				/**
				 * @fn DL
				 * @brief La liste de dessin où peint le widget courant : la surimpression pour un popup ou une couche
				 * forcée, sinon celle de la fenêtre courante, sinon la liste principale.
				 * @return Une référence vers la liste, possédée par le contexte.
				 */
				NkGuiDrawList &DL() noexcept {
					if (curPopupLevel >= 0 || overlayDepth > 0)
						return dlOverlay; // popup / couche overlay forcée
					return curWindow >= 0 ? winDL[curWindow] : dl;
				}

				/// @brief Menus : barre horizontale (curseur x) + auto-dimensionnement des popups
				/// de menu (largeur/hauteur mesurées une frame, appliquées la suivante).
				NkRect menuBarRect = {0.f, 0.f, 0.f, 0.f};
				float32 menuBarX = 0.f; ///< Abscisse du prochain titre dans la barre de menus.
				NkVector<NkGuiId> menuKeys; ///< id → taille mesurée
				NkVector<NkVec2> menuSizes; ///< Tailles des menus ouverts.
				/// @brief Mesure du menu en cours, PAR NIVEAU (sous-menus imbriqués).
				NkGuiId menuMeasureId[PopupMax] = {};
				float32 menuMeasureW[PopupMax] = {}; ///< Largeur mesurée du contenu de chaque menu empilé.
				float32 menuMeasureH[PopupMax] = {}; ///< Hauteur mesurée du contenu de chaque menu empilé.

				// ── LE DÉPASSEMENT DE LA BARRE DE MENUS (2026-09-28) ─────────────
				//  Rodolf : « si le menu est touffu à partir d'un niveau ou nombre
				//  de menus on devrait avoir un bouton "…" ».
				//
				//  🔴 CE QUI MANQUAIT N'ÉTAIT PAS LE BOUTON, C'ÉTAIT LA LIMITE.
				//     `BeginMenu` avançait `menuBarX` sans JAMAIS le comparer à
				//     quoi que ce soit : une barre de dix menus écrivait donc par
				//     dessus tout ce qui occupait le centre de la bande : c'est
				//     exactement le chevauchement avec le titre du document.
				//     Un bouton « … » posé sans cette limite n'aurait rien réglé :
				//     il n'aurait eu aucun moment où se déclencher.
				//
				//  ⚠️ `menuBarLimit` N'EST PAS `menuBarRect.x + menuBarRect.w`, et
				//     la différence est le tout : l'hôte pose la bande sur TOUTE la
				//     largeur (elle peint le fond), mais ne cède aux TITRES que ce
				//     qui précède le titre centré. Deux nombres, deux rôles.
				//  ⚠️ DEUX RÈGLES, PARCE QUE RODOLF EN A NOMMÉ DEUX : « si le menu
				//     est touffu à partir d'un NIVEAU **ou** d'un NOMBRE de menus ».
				//     La largeur seule ne suffit pas : sur un grand écran, quinze
				//     menus tiennent et restent illisibles. `menuBarMaxTitles` est
				//     la seconde règle, et elle se DÉCLARE (document ou API).
				float32 menuBarLimit = 0.f;				   ///< x maximal cédé aux titres
				bool menuBarOpen = false;				   ///< entre Begin/EndMenuBar
				int32 menuBarMaxTitles = -1;			   ///< -1 = pas de plafond de nombre
				int32 menuBarPlacedTitles = 0;			   ///< titres réellement posés dans la bande
				NkGuiId menuBarOverflowId = NKGUI_ID_NONE; ///< id du titre « … »
				bool menuBarOverflows = false;			   ///< un menu au moins est tombé dedans
				bool menuBarOverflowOpen = false;		   ///< le puits « … » est déroulé cette image
				int32 menuBarOverflowCount = 0;			   ///< combien de menus y sont tombés
				/// @brief (17/12/2026, W2) LES LARGEURS DES TITRES DE LA BANDE, telles que `BeginMenu` les pose (texte
				///        + 20),
				/// TOUS les titres declares, ceux verses dans le « … » compris. Remises a zero par `BeginMenuBar`, donc
				/// lisibles de `EndMenuBar` au `BeginMenuBar` suivant : l'hote les recopie, et les donne a sa barre
				/// (NkBarreFenetre) a l'image SUIVANTE. C'est ainsi qu'il decide AVANT le premier titre s'il en tient
				/// moins de deux (le menu unique « ☰ ») sans que la bande saute d'une image a l'autre.
				static constexpr int32 kMenuBarMaxWidths = 32;
				float32 menuBarWidths[kMenuBarMaxWidths] = {}; ///< Largeurs retenues des titres de la barre de menus.
				int32 menuBarTitleCount = 0; ///< titres declares cette image (au plus kMenuBarMaxWidths notes)
				/// @brief (02/10) Le style de menu de l'hote (NKCode : le menu ≡ de la Synthese).
				/// Inactif par defaut : rien ne change ailleurs.
				NkGuiMenuStyle menuStyle;
				/// @brief (02/10) Le rectangle de la DERNIERE entree de menu posee (grisee ou non) :
				/// l'hote y accroche l'info-bulle qui dit POURQUOI une entree est grisee.
				NkRect menuLastItem{0.f, 0.f, 0.f, 0.f};

				// IDs d'interaction
				NkGuiId hotId = NKGUI_ID_NONE;	   ///< widget survolé (greedy : dernier soumis = au-dessus)
				NkGuiId hotIdPrev = NKGUI_ID_NONE; ///< hotId de la frame précédente (résout le z-ordre)
				NkGuiId activeId = NKGUI_ID_NONE;  ///< widget en interaction (persistant)
				/// @brief LA DERNIERE POSITION DE SOURIS VALIDE, gardee pendant qu'un widget tient le
				/// pointeur. Cf. la regle « une sentinelle n'est pas une position », BeginFrame.
				NkVec2 mouseValid{0.f, 0.f};
				NkGuiInteract interact = NkGuiInteract::NK_GuiInteract_None; ///< Interaction en cours à la souris.
				bool lastItemHovered = false; ///< le DERNIER widget interactif est-il survolé ? (tooltips)

				// ── Glisser-deposer (2026-08-17) : l'etat vit ICI, l'application
				// DECLARE (meme style que l'occultation par couches). Poses par
				// ButtonBehavior ; consommes par BeginDragSource/BeginDropTarget
				// (NkGuiWidgets.h).
				NkGuiId lastItemId = NKGUI_ID_NONE;		 ///< dernier widget interactif soumis
				NkRect lastItemRect{0.f, 0.f, 0.f, 0.f}; ///< son rect (cible de drop)
				/// @brief 256 : un chemin relatif d'asset doit tenir ENTIER dans la charge
				/// une charge tronquee livrerait un mensonge (les chemins du Content
				/// Browser depassent couramment 64 octets).
				static constexpr int32 DragPayloadMax = 256;
				NkGuiId dragCandidateId = NKGUI_ID_NONE; ///< presse, pas encore glisse
				NkVec2 dragCandidatePos{0.f, 0.f};		 ///< position souris a l'armement
				bool dragActive = false;				 ///< un glisser est en cours
				bool dragEndPending = false;			 ///< relache : nettoyage au prochain NewFrame
				bool dragDelivered = false;				 ///< livre (une seule livraison)
				NkGuiId dragSourceId = NKGUI_ID_NONE; ///< Identifiant du widget source du glisser.
				char dragType[32] = {}; ///< type declare par la source
				unsigned char dragPayload[DragPayloadMax] = {}; ///< Charge transportée par le glisser.
				int32 dragPayloadSize = 0; ///< Taille en octets de la charge transportée.
				char dragGhost[64] = {}; ///< libelle du fantome (dessine par la bibliotheque)

				/// @brief Pile d'ID (scoping)
				NkGuiId idStack[32] = {};
				int32 idDepth = 0; ///< Profondeur de la pile des identifiants.

				/// @brief Pile « désactivé » (BeginDisabled/EndDisabled) : non-interactif + grisé.
				bool disabledStack[16] = {};
				int32 disabledDepth = 0; ///< Nombre de blocs désactivés imbriqués.

				// Temps + état de SAISIE (champ focalisé, caret, défilement).
				float32 time = 0.f;				 ///< temps accumulé (blink du caret)
				NkGuiId inputId = NKGUI_ID_NONE; ///< champ texte focalisé (0 = aucun)
				int32 inputCaret = 0;			 ///< position caret (octets) du champ focalisé
				int32 inputAnchor = -1;			 ///< ancre de SELECTION (octets, -1 = pas de sélection)
				bool inputDrag = false;			 ///< glissement souris en cours (étend la sélection)
				float32 inputScroll = 0.f;		 ///< défilement horizontal du champ focalisé
				bool inputClickConsumed = false; ///< un champ a-t-il pris le clic cette frame ?
				/// @brief (29/09) La ZONE DE SAISIE du champ focalise, en pixels : la ou
				/// l'IME doit ouvrir sa composition et sa liste de candidats. Posee
				/// par le champ a chaque image ou il a le focus, remise a faux par
				/// BeginFrame. L'application la transmet a
				/// NkWindow::SetTextInputArea ; NKGui ne connait pas la fenetre.
				bool imeZoneValid = false;
				NkRect imeZone = {0.f, 0.f, 0.f, 0.f}; ///< Zone signalée à la méthode de saisie du système.

				/// @brief Renommage inline (F2 / double-clic sur un item) : id de l'item édité
				/// + sauvegarde du libellé pour annuler (Échap).
				NkGuiId renameId = NKGUI_ID_NONE;
				char renameBackup[128] = {}; ///< Texte d'avant le renommage, rétabli en cas d'annulation.

				/// @brief Champ numérique (DragFloat/DragInt) en édition TEXTE (double-clic) :
				/// id du champ + tampon + dernière abscisse souris pour le cliquer-glisser.
				NkGuiId dragEditId = NKGUI_ID_NONE;
				char dragBuf[48] = {}; ///< Tampon de saisie d'une valeur réglée par glisser.
				float32 dragLastX = 0.f; ///< Abscisse de la souris au dernier pas du glisser.
				float32 dragLastY = 0.f; ///< Ordonnée de la souris au dernier pas du glisser.

				/// @brief Curseur souhaité cette frame (posé par les widgets, ex. DragFloat → ↔).
				/// L'app le mappe vers NkWindow::SetCursor (OPTIONNEL). Reset chaque frame.
				NkGuiCursor wantCursor = NkGuiCursor::NK_GuiCursor_Arrow;
				/// @brief (Q8, 21/09) L'INFOBULLE RETENUE, peinte par `EndFrame` au SOMMET de
				/// l'overlay : aucun panneau, menu ou tiroir peint apres elle ne la
				/// recouvre plus.
				bool tooltipRectSet = false;
				NkRect tooltipRect = {0.f, 0.f, 0.f, 0.f}; ///< Rectangle du survol qui porte l'infobulle.
				/// @brief Ligne de base du texte et marge horizontale de l'infobulle.
				float32 tooltipBase = 0.f, tooltipPadX = 0.f;
				char tooltipText[256] = {0}; ///< Texte de l'infobulle.

				/// @brief Stockage PERSISTANT (entre frames) : arbres ouverts + onglet
				/// sélectionné par barre d'onglets.
				NkVector<NkGuiId> openNodes;
				NkVector<NkGuiId> tabBarKeys; ///< Identifiants des barres d'onglets connues.
				NkVector<int32> tabBarSel; ///< Onglet choisi de chaque barre, au même indice que `tabBarKeys`.

				/// @brief Liste sélectionnable (multi-select + focus clavier). Stockage par liste.
				NkVector<NkGuiId> selKeys;
				NkVector<int32> selFocusStore; ///< Élément focalisé mémorisé pour chaque liste à sélection.
				NkVector<int32> selAnchorStore; ///< Ancre de la sélection étendue mémorisée pour chaque liste.
				NkGuiId curSelList = NKGUI_ID_NONE; ///< liste en cours (entre Begin/End)
				bool *selMask = nullptr;			///< masque de sélection (appartient à l'app)
				int32 selCount = 0; ///< Nombre d'éléments de la liste à sélection courante.
				bool selMulti = false; ///< Vrai si la liste courante permet plusieurs choix.
				int32 selIdx = 0;					   ///< index de l'item courant
				int32 selFocus = -1;				   ///< item focalisé (clavier)
				int32 selAnchor = -1;				   ///< ancre (Shift+plage)
				NkGuiId activeSelList = NKGUI_ID_NONE; ///< liste ayant le focus clavier

				// Zones défilables (BeginChild/ListBox/BeginPanel) : état {x,y,barV,barH}
				// persistant par id + PILE de frames (imbrication supportée).
				NkVector<NkGuiId> scrollKeys; ///< Identifiants des zones défilantes connues.
				/// @brief État de défilement de chaque zone, au même indice que `scrollKeys`.
				NkVector<NkGuiScrollState> scrollVals;
				static constexpr int32 ChildMax = 8; ///< Profondeur maximale des zones enfants.
				NkGuiChildFrame childStack[ChildMax]; ///< Pile des zones enfants ouvertes.
				int32 childDepth = 0; ///< Nombre de zones enfants ouvertes.

				/// @brief Pile de CONTENEURS de layout (VBox/HBox/Grid/Stack/Group) : sauvegarde du
				/// layout parent + origine, pour restaurer et avancer le parent du bloc consommé.
				static constexpr int32 ContainerMax = 32;
				NkGuiLayout containerSaved[ContainerMax]; ///< Placements sauvegardés des conteneurs ouverts.
				NkVec2 containerStart[ContainerMax] = {}; ///< Position de départ de chaque conteneur ouvert.
				int32 containerDepth = 0; ///< Nombre de conteneurs ouverts.
				/// @brief Couche overlay forcée (PushOverlay/PopOverlay → dessin AU-DESSUS du contenu).
				int32 overlayDepth = 0;
				/// @brief Modificateur déclenchant le scroll HORIZONTAL via la molette verticale.
				/// CONFIGURABLE par l'app (`ctx.hscrollMod = NkGuiKeyMod::NK_GuiKeyMod_Ctrl;`). Défaut =
				/// Maj (convention navigateurs/éditeurs). None = molette = horizontal direct.
				NkGuiKeyMod hscrollMod = NkGuiKeyMod::NK_GuiKeyMod_Shift;

				// ── Table (BeginTable/EndTable) ───────────────────────────────────
				/// @brief Une seule table active à la fois (pas d'imbrication v1). La table vit
				/// dans le LAYOUT courant → scrolle naturellement dans un panneau/child.
				NkGuiId tblId = NKGUI_ID_NONE;
				uint32 tblFlags = 0; ///< Options du tableau courant.
				int32 tblCols = 0;		 ///< nb de colonnes
				int32 tblSetup = 0;		 ///< colonnes définies via TableSetupColumn
				int32 tblCurCol = -1;	 ///< colonne courante (cellule)
				int32 tblRowIdx = -1;	 ///< index de ligne (zébrures)
				float32 tblX = 0.f;		 ///< x gauche de la table
				float32 tblWidth = 0.f;	 ///< largeur totale EFFECTIVE (auto ou override)
				float32 tblAvailW = 0.f; ///< largeur auto dispo (ContentWidth au BeginTable) = max override
				float32 tblY = 0.f;		 ///< y haut de la ligne courante (écran)
				float32 tblRowH = 0.f;	 ///< hauteur de ligne
				int32 tblSortCol = -1;	 ///< colonne triée courante (Sortable)
				bool tblSortAsc = true; ///< Vrai si le tri du tableau est croissant.
				bool tblCellClip = false;					   ///< un clip de cellule est-il actif ?
				bool tblXComputed = false;					   ///< bornes de colonnes calculées cette frame ?
				float32 tblSetupW[NkGuiTableMaxCols] = {};	   ///< largeur demandée (px ; <=0 = étirable)
				float32 tblUserW[NkGuiTableMaxCols] = {};	   ///< largeur après resize (0 = non touché)
				float32 tblColX[NkGuiTableMaxCols + 1] = {};   ///< bornes x résolues
				const char *tblColLbl[NkGuiTableMaxCols] = {}; ///< libellés d'en-tête
				NkGuiLayout tblSavedLayout;					   ///< layout externe sauvegardé
				NkVector<NkGuiId> tblKeys;					   ///< largeurs persistantes par table (resize)
				NkVector<NkGuiTableW> tblWidths; ///< Largeurs mémorisées des colonnes de tableau.

				/// @brief Color picker : HSV mémorisé par id (préserve la teinte quand S ou V → 0,
				/// sinon la teinte « saute » au noir/blanc). (h[0,360], s[0,100], v[0,100], a[0,1]).
				NkVector<NkGuiId> pickerKeys;
				NkVector<NkVec4> pickerHSV; ///< Teinte, saturation et valeur mémorisées des sélecteurs de couleur.

				// Hook de style (override de dessin par widget). Si `styleFn` est défini et
				// renvoie true pour un élément, l'app l'a dessiné → NKGui saute le défaut.
				/**
				 * @typedef NkGuiStyleFn
				 * @brief Crochet de style : reçoit le contexte, l'élément et la donnée de l'application ; vrai s'il a
				 * dessiné l'élément lui-même.
				 */
				using NkGuiStyleFn = bool (*)(NkGuiContext &, const NkGuiStyleItem &, void *);
				NkGuiStyleFn styleFn = nullptr; ///< Fonction de style de l'application, ou nul.
				void *styleUser = nullptr; ///< Pointeur libre rendu à la fonction de style.

				// ── INTROSPECTION : ce que cette trame a dessiné ──────────────────
				/// @brief Silencieuse par défaut (`actif = false`) : sans activation, les
				/// widgets se contentent d'un test de booléen et rien n'est écrit.
				/// Le relevé est un ENREGISTREMENT de trame, pas un état persistant
				/// NKGui ne retient aucun arbre de contrôles (mesure du 2026-08-28).
				/// Vidé au BeginFrame, lisible après EndFrame.
				/// Critère d'acceptation : Kernel/Runtime/NKGui/INTROSPECTION.md
				NkGuiIntrospect introspect;

				// Rafale (repeat) : défauts globaux, surchargeables par bouton.
				float32 repeatDelay = 0.25f; ///< délai initial avant rafale (s)
				float32 repeatRate = 0.05f;	 ///< intervalle entre rafales (s)

				// ── Cycle de vie ──────────────────────────────────────────────────
				/**
				 * @fn Init
				 * @brief Prépare le contexte pour une vue de la taille donnée ; NK_GUI_INTROSPECT allume
				 * l'introspection (« 0 » l'éteint).
				 * @param width Largeur de la vue, en pixels.
				 * @param height Hauteur de la vue, en pixels.
				 * @return Toujours vrai.
				 */
				bool Init(int32 width, int32 height) noexcept;
				/**
				 * @fn Shutdown
				 * @brief Vide la liste de dessin principale et retire ce contexte de l'API immédiate s'il y était le
				 * courant.
				 */
				void Shutdown() noexcept;

				// ── Cycle de frame ────────────────────────────────────────────────
				// BeginFrame : APRÈS que l'app ait posé l'input brut (events). Calcule
				// les transitions, réinitialise hotId + la draw list.
				/**
				 * @fn BeginFrame
				 * @brief Ouvre l'image : transitions d'entrée, survol remis à zéro, listes de dessin vidées.
				 * @param dt Durée de l'image précédente, en secondes.
				 * @note À appeler APRÈS que l'application a posé l'entrée brute de ses événements.
				 */
				void BeginFrame(float32 dt) noexcept;
				/**
				 * @fn EndFrame
				 * @brief Ferme l'image : popups au premier plan, infobulle, puis fusion des listes de dessin des
				 * fenêtres dans l'ordre d'empilement.
				 */
				void EndFrame() noexcept;

				// ── Pile d'ID ─────────────────────────────────────────────────────
				/**
				 * @fn PushId
				 * @brief Empile une portée d'id dérivée d'une chaîne.
				 * @param s La chaîne, hachée avec la graine du sommet de la pile.
				 */
				void PushId(const char *s) noexcept;
				/**
				 * @fn PushId
				 * @brief Empile une portée d'id dérivée d'un pointeur.
				 * @param p Le pointeur ; seule son adresse compte.
				 */
				void PushId(const void *p) noexcept;
				/**
				 * @fn PopId
				 * @brief Dépile la dernière portée d'id.
				 */
				void PopId() noexcept;
				/**
				 * @fn GetId
				 * @brief Calcule l'id d'un widget dans la portée courante.
				 * @param s Le nom du widget.
				 * @return Le hachage de `s` avec la graine du sommet de la pile.
				 */
				NkGuiId GetId(const char *s) const noexcept; ///< hash + graine = top de pile

				// ── Layout (curseur immédiat) ─────────────────────────────────────
				/**
				 * @fn BeginLayout
				 * @brief Pose la région de contenu et place le curseur à son coin haut gauche, marge de mise en page
				 * comprise.
				 * @param region La région, en pixels.
				 */
				void BeginLayout(const NkRect &region) noexcept; ///< région de contenu + curseur
				// Pose le rectangle du PROCHAIN widget auto-place. Vaut pour UN
				// seul appel : le widget suivant le consomme, et le comportement
				// automatique reprend aussitot. Additif : sans appel, les 102
				// fonctions se placent exactement comme avant.
				//
				// Le curseur de mise en page NE BOUGE PAS : l'appelant qui pose un
				// rectangle place lui-meme, un curseur qui avancerait derriere lui
				// n'aurait pas de sens. En revanche l'etendue du contenu
				// (maxX/maxY) et `prevItem` sont mis a jour, pour que les
				// conteneurs defilables se dimensionnent juste et que SameLine
				// reste coherent.
				/**
				 * @fn SetNextItemRect
				 * @brief Pose le rectangle du prochain widget placé automatiquement, pour un seul appel ; le curseur
				 * ne bouge pas.
				 * @param r Le rectangle, en pixels.
				 * @note L'étendue du contenu et l'élément précédent sont mis à jour, pour les zones défilables et
				 *       SameLine.
				 */
				void SetNextItemRect(const NkRect &r) noexcept;
				/**
				 * @fn NextItemRect
				 * @brief Rend le rectangle du prochain widget et avance le curseur (à la ligne, sauf après SameLine).
				 * @param w Largeur voulue, en pixels ; 0 ou moins : toute la largeur restante.
				 * @param h Hauteur voulue, en pixels.
				 * @return Le rectangle du widget.
				 */
				NkRect NextItemRect(float32 w, float32 h) noexcept; ///< w<=0 = remplir la largeur
				/**
				 * @fn SameLine
				 * @brief Place le widget suivant à droite du précédent, sur la même ligne.
				 * @param spacingX Écart horizontal, en pixels ; négatif : l'écart du thème.
				 */
				void SameLine(float32 spacingX = -1.f) noexcept; ///< item suivant à droite du précédent
				/**
				 * @fn Spacing
				 * @brief Ajoute un saut vertical au curseur.
				 * @param px Hauteur du saut, en pixels ; négatif : l'écart vertical du thème.
				 */
				void Spacing(float32 px = -1.f) noexcept; ///< saut vertical
				/**
				 * @fn ContentWidth
				 * @brief Largeur restante à droite du curseur.
				 * @return La largeur, en pixels.
				 */
				float32 ContentWidth() const noexcept; ///< largeur restante au curseur
				/**
				 * @fn AvailHeight
				 * @brief Hauteur restante sous le curseur, dans la région.
				 * @return La hauteur, en pixels, au moins 1.
				 */
				float32 AvailHeight() const noexcept; ///< hauteur restante sous le curseur (région)
				/**
				 * @fn ItemHeight
				 * @brief Hauteur standard d'un widget : l'interligne de la police plus deux marges verticales du
				 * thème.
				 * @return La hauteur, en pixels (16 + marges sans police).
				 */
				float32 ItemHeight() const noexcept; ///< hauteur standard d'un widget

				// ═══════════════════════════════════════════════════════════════
				//  UNE SENTINELLE N'EST PAS UNE POSITION -- la regle, ecrite UNE FOIS
				// ═══════════════════════════════════════════════════════════════
				//  Le depot emploie des positions SENTINELLES pour dire « nulle part » :
				//  la coquille repousse la souris a (-100000, -100000) quand elle masque
				//  l'entree des panneaux, les sondes de capture a (-10000, -10000).
				//  Une sentinelle rapportee a une zone donne une fraction absurde, bornee
				//  au minimum : mesure le 17/09, un separateur tire a 398 px puis relache
				//  pendant que la souris etait « nulle part » voyait sa colonne tomber a
				//  98 px. **La colonne s'effondre, et rien ne le dit.**
				//
				//  ⚠️ LA REGLE EST ECRITE ICI, ET NULLE PART AILLEURS : tout geste qui
				//     derive une valeur de la position ABSOLUE appelle `PositionGesture()`
				//     au lieu de lire `input.mousePos`. Quinze gardes ecrites quinze fois
				//     auraient quinze occasions d'etre oubliees.
				//
				//  ⚠️ ET LA REGLE NE PEUT PAS VIVRE DANS `BeginFrame` : l'application pose
				//     son entree APRES (le tick de la coquille, les injecteurs des sondes),
				//     et la coquille masque en plein milieu de l'image. Une garde posee
				//     trop tot juge la position de l'image precedente. Mesure : la premiere
				//     version, placee dans `BeginFrame`, ne mordait jamais -- et sa mutation
				//     rendait le MEME resultat, ce qui l'a trahie.
				//
				//  La borne n'est pas un nombre invente : une fenetre entiere de marge de
				//  chaque cote. Une souris qui sort VRAIMENT de la fenetre reste valide --
				//  le geste la suit jusqu'au bord, ce qu'un utilisateur attend.
				/**
				 * @fn MouseSentinel
				 * @brief Indique si une position est une sentinelle (« nulle part ») et non une vraie position de
				 * souris.
				 * @param p La position, en pixels.
				 * @return Vrai si elle sort de plus d'une fenêtre entière de marge ; faux sans fenêtre mesurable.
				 */
				bool MouseSentinel(const NkVec2 &p) const noexcept {
					const float32 W = (float32)viewW, H = (float32)viewH;
					if (W <= 0.f || H <= 0.f)
						return false; // sans fenetre mesurable, on ne juge pas
					return p.x < -W || p.x > W * 2.f || p.y < -H || p.y > H * 2.f;
				}

				/**
				 * @fn PositionGesture
				 * @brief La position a employer PENDANT un geste. Rend la derniere position
				 * valide quand la courante est une sentinelle.
				 * @return La position courante, ou la dernière position valide si la courante est une sentinelle.
				 */
				NkVec2 PositionGesture() noexcept {
					static const bool kWithoutGuard = []() {
						const char *v = getenv("NK_SOURIS_MUTATION"); // =libre : garde retiree
						return v && v[0] == 'l';
					}();
					if (kWithoutGuard || !MouseSentinel(input.mousePos)) {
						mouseValid = input.mousePos;
						return input.mousePos;
					}
					return mouseValid;
				}

				/**
				 * @fn S
				 * @brief Convertit des pixels logiques en pixels d'écran (échelle DPI).
				 * @param px La grandeur, en pixels logiques.
				 * @return La grandeur multipliée par `scale`.
				 */
				float32 S(float32 px) const noexcept {
					return px * scale;
				} ///< px logiques → px écran (DPI)

				/**
				 * @fn Indent
				 * @brief Décale le début de ligne du curseur (arbres).
				 * @param w Le décalage, en pixels ; négatif pour revenir.
				 */
				void Indent(float32 w) noexcept; ///< décale le début de ligne (arbres)

				// ── Stockage (arbres / onglets) ───────────────────────────────────
				/**
				 * @fn IsNodeOpen
				 * @brief Indique si un nœud d'arbre est ouvert.
				 * @param id L'id du nœud.
				 * @return Vrai s'il a été ouvert par NkGuiContext::SetNodeOpen.
				 */
				bool IsNodeOpen(NkGuiId id) const noexcept;
				/**
				 * @fn SetNodeOpen
				 * @brief Ouvre ou ferme un nœud d'arbre, de façon persistante.
				 * @param id L'id du nœud.
				 * @param open Vrai pour l'ouvrir.
				 */
				void SetNodeOpen(NkGuiId id, bool open) noexcept;
				/**
				 * @fn GetTabIndex
				 * @brief L'onglet choisi d'une barre d'onglets.
				 * @param bar L'id de la barre.
				 * @return L'indice de l'onglet, ou -1 s'il n'a jamais été défini.
				 */
				int32 GetTabIndex(NkGuiId bar) const noexcept; ///< -1 si jamais défini
				/**
				 * @fn SetTabIndex
				 * @brief Choisit l'onglet d'une barre d'onglets, de façon persistante.
				 * @param bar L'id de la barre.
				 * @param idx L'indice de l'onglet.
				 */
				void SetTabIndex(NkGuiId bar, int32 idx) noexcept;

				// ── Liste sélectionnable (multi-select + clavier) ─────────────────
				// `mask`/`count` = sélection appartenant à l'app. Gère la navigation
				// clavier (Haut/Bas, Entrée) si la liste a le focus.
				/**
				 * @fn BeginSelectList
				 * @brief Ouvre une liste sélectionnable dont la sélection appartient à l'application ; gère Haut, Bas
				 * et Entrée si la liste a le focus.
				 * @param id Le nom de la liste.
				 * @param mask La sélection, un booléen par élément, tenue par l'application.
				 * @param count Le nombre d'éléments.
				 * @param flags Les options (sélection multiple).
				 */
				void BeginSelectList(const char *id, bool *mask, int32 count, NkGuiSelectFlags flags) noexcept;
				/**
				 * @fn ApplySelectClick
				 * @brief Applique le clic d'un élément à la sélection (simple, Ctrl, Maj).
				 * @param idx L'indice de l'élément cliqué.
				 */
				void ApplySelectClick(int32 idx) noexcept; ///< appliqué au clic d'un item (single/ctrl/shift)
				/**
				 * @fn EndSelectList
				 * @brief Ferme la liste ouverte par NkGuiContext::BeginSelectList.
				 */
				void EndSelectList() noexcept;

				// ── Désactivation contextuelle (empilable) ────────────────────────
				/**
				 * @fn BeginDisabled
				 * @brief Ouvre une portée désactivée (empilable) : les widgets y sont grisés et ne réagissent pas.
				 * @param disabled Vrai pour désactiver ; faux : la portée garde l'état de la portée englobante.
				 */
				void BeginDisabled(bool disabled = true) noexcept;
				/**
				 * @fn EndDisabled
				 * @brief Ferme la portée ouverte par NkGuiContext::BeginDisabled.
				 */
				void EndDisabled() noexcept;

				/**
				 * @fn IsDisabled
				 * @brief Indique si la portée courante est désactivée.
				 * @return Vrai si le sommet de la pile de désactivation l'est.
				 */
				bool IsDisabled() const noexcept {
					return disabledDepth > 0 && disabledStack[disabledDepth - 1];
				}

				// ── Popups / overlay (pile) ───────────────────────────────────────
				// Ouvre un popup de PREMIER niveau (combo, menu, menu contextuel) :
				// réinitialise la chaîne. `OpenPopupAt` mémorise en plus une ancre.
				/**
				 * @fn OpenPopup
				 * @brief Ouvre un popup de premier niveau (combo, menu, menu contextuel) et ferme les autres.
				 * @param id L'id du popup.
				 */
				void OpenPopup(NkGuiId id) noexcept {
					popupStack[0] = id;
					popupDepth = 1;
				}

				/**
				 * @fn OpenPopupAt
				 * @brief Ouvre un popup de premier niveau ancré à une position.
				 * @param id L'id du popup.
				 * @param pos L'ancre, en pixels.
				 */
				void OpenPopupAt(NkGuiId id, NkVec2 pos) noexcept {
					OpenPopup(id);
					popupPos = pos;
				}

				/**
				 * @fn ClosePopup
				 * @brief Ferme tous les popups.
				 */
				void ClosePopup() noexcept {
					popupDepth = 0;
				}

				// Ouvre/retient un popup au niveau `level` (sous-menu) en coupant les
				// niveaux plus profonds (un seul sous-menu ouvert par niveau).
				/**
				 * @fn OpenPopupLevel
				 * @brief Ouvre ou garde un popup au niveau donné (sous-menu) et ferme les niveaux plus profonds.
				 * @param id L'id du popup.
				 * @param level Le niveau, de 0 à PopupMax - 1 ; hors bornes : ignoré.
				 */
				void OpenPopupLevel(NkGuiId id, int32 level) noexcept {
					if (level < 0 || level >= PopupMax)
						return;
					popupStack[level] = id;
					popupDepth = level + 1;
				}

				/**
				 * @fn IsPopupOpen
				 * @brief Indique si un popup est ouvert, à un niveau quelconque.
				 * @param id L'id du popup.
				 * @return Vrai s'il est dans la pile des popups.
				 */
				bool IsPopupOpen(NkGuiId id) const noexcept {
					for (int32 i = 0; i < popupDepth; ++i)
						if (popupStack[i] == id)
							return true;
					return false;
				}

				// ── Requêtes d'interaction ────────────────────────────────────────
				/**
				 * @fn IsHovered
				 * @brief Indique si la souris survole un rectangle.
				 * @param r Le rectangle, en pixels.
				 * @return Vrai si la souris est dedans et qu'aucun widget n'est actif (un widget actif capture le
				 *         pointeur).
				 */
				bool IsHovered(const NkRect &r) const noexcept;

				// Le dernier widget interactif soumis est-il survolé ? (pour SetTooltip).
				/**
				 * @fn IsItemHovered
				 * @brief Indique si le dernier widget interactif soumis est survolé (pour SetTooltip).
				 * @return Vrai s'il l'est.
				 */
				bool IsItemHovered() const noexcept {
					return lastItemHovered;
				}

				// ⭐ Survol respectant le z-ordre (overlap). Marque hotId de façon
				// « gourmande » (le DERNIER widget soumis sous le pointeur = celui au
				// -dessus gagne) et ne retourne true QUE pour le front-most (via
				// hotIdPrev) → un widget masqué par un autre au-dessus ne capture pas.
				// À appeler par CHAQUE widget interactif avant de réagir.
				/**
				 * @fn ItemHoverable
				 * @brief Survol qui respecte l'empilement : seul le widget du dessus sous le pointeur répond.
				 * @param r Le rectangle du widget, en pixels.
				 * @param id L'id du widget.
				 * @return Vrai si ce widget est le plus en avant sous le pointeur (résolu avec une image de retard).
				 * @note À appeler par chaque widget interactif avant de réagir.
				 */
				bool ItemHoverable(const NkRect &r, NkGuiId id) noexcept;

				// Comportement bouton générique (hot/active/click). Met à jour hotId/
				// activeId/interact. Sans Repeat : retourne true au relâchement dans le
				// rect (sémantique « clic »). Avec Repeat : true à l'appui PUIS en rafale
				// tant que maintenu (délai/cadence = override >=0, sinon défauts du ctx).
				/**
				 * @fn ButtonBehavior
				 * @brief Comportement de bouton générique : met à jour le survol, l'activation et le mode
				 * d'interaction.
				 * @param id L'id du bouton.
				 * @param r Son rectangle, en pixels.
				 * @param flags Les options ; avec Repeat, vrai à l'appui puis en rafale tant qu'il est maintenu.
				 * @param repeatDelayOverride Délai avant la rafale, en secondes ; négatif : `repeatDelay` du
				 *        contexte.
				 * @param repeatRateOverride Intervalle de la rafale, en secondes ; négatif : `repeatRate` du
				 *        contexte.
				 * @param outHovered Reçoit vrai si le bouton est survolé ; nul accepté.
				 * @param outHeld Reçoit vrai si le bouton est tenu ; nul accepté.
				 * @return Sans Repeat : vrai au relâchement dans le rectangle (un clic). Avec Repeat : vrai à l'appui
				 *         et à chaque rafale.
				 */
				bool ButtonBehavior(NkGuiId id, const NkRect &r,
									NkGuiButtonFlags flags = NkGuiButtonFlags::NK_GuiButtonFlags_None,
									float32 repeatDelayOverride = -1.f, float32 repeatRateOverride = -1.f,
									bool *outHovered = nullptr, bool *outHeld = nullptr) noexcept;
		};

		// ── Contexte courant (pour l'API immédiate) ───────────────────────────
		/**
		 * @fn SetCurrentContext
		 * @brief Choisit le contexte de l'API immédiate (fonctions libres des widgets).
		 * @param ctx Le contexte ; nul accepté.
		 */
		NKENTSEU_NKGUI_API void SetCurrentContext(NkGuiContext *ctx) noexcept;
		/**
		 * @fn GetCurrentContext
		 * @brief Le contexte de l'API immédiate.
		 * @return Le contexte posé par SetCurrentContext, ou nul.
		 */
		NKENTSEU_NKGUI_API NkGuiContext *GetCurrentContext() noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUICONTEXT_H__
