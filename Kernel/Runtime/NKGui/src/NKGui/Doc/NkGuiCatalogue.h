// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUICATALOGUE_H__
#define __NKENTSEU_NKGUI_NKGUICATALOGUE_H__
// -----------------------------------------------------------------------------
// @File    NkGuiCatalogue.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiCatalogue.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le catalogue des composants `.nkgui` : famille, catégorie, héritage, propriétés reconnues.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-catalogue-commandes.md
 * @ingroup NKGui
 */

#include "NKContainers/String/NkString.h"
#include "NKGui/Doc/NkGuiMonteur.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @enum NkGuiFamily
		 * @brief La FAMILLE d'un composant — le premier niveau demandé par Rodolf.
		 *
		 * ⚠️ `Greffon` EXISTE POUR CE QUI ARRIVE DU DEHORS SANS SE RANGER. Un
		 *    greffon peut choisir une famille existante (son bouton va chez les
		 *    Widgets, c'est sa place) ou la sienne. Forcer les cinq familles du
		 *    format aurait interdit une catégorie neuve — exactement ce que
		 *    Rodolf demande de permettre.
		 */
		enum class NkGuiFamily : uint8 {
			NK_GuiFamily_Window = 0, ///< ce qui porte une surface : Window, Panel, DockSpace…
			NK_GuiFamily_Container,	 ///< ce qui range d'autres composants : VBox, HBox, Grid…
			NK_GuiFamily_Widget,	 ///< ce qui se voit et s'actionne : Button, Slider…
			NK_GuiFamily_Menu,		 ///< la famille des menus, qui a ses propres règles
			NK_GuiFamily_Special,	 ///< ni l'un ni l'autre : Host, Canvas…
			NK_GuiFamily_Plugin,	 ///< une famille apportée : son nom vit dans `familyName`
			NK_GuiFamily_Count
		};

		/**
		 * @fn NkGuiFamilyName
		 * @brief Le nom affiché d'une famille de composants (« Fenêtres »...).
		 * @param f La famille.
		 * @return Son nom, une chaîne statique.
		 */
		inline const char *NkGuiFamilyName(NkGuiFamily f) noexcept {
			switch (f) {
				case NkGuiFamily::NK_GuiFamily_Window:
					return "Fenêtres";
				case NkGuiFamily::NK_GuiFamily_Container:
					return "Conteneurs";
				case NkGuiFamily::NK_GuiFamily_Widget:
					return "Widgets";
				case NkGuiFamily::NK_GuiFamily_Menu:
					return "Menus";
				case NkGuiFamily::NK_GuiFamily_Plugin:
					return "Greffons";
				default:
					return "Spéciaux";
			}
		}

		/**
		 * @struct NkGuiRoleInfo
		 * @brief Une entrée du catalogue.
		 *
		 * ⚠️ `extrait` EST DU `.nkgui` VALIDE, PAS UNE ILLUSTRATION. Il part tel
		 *    quel dans le presse-papiers : un extrait approximatif ferait écrire
		 *    un document que le lecteur refuse, et l'utilisateur accuserait le
		 *    format.
		 */
		struct NkGuiRoleInfo {
				NkString name;		 ///< le mot écrit dans le document
				NkString category;	 ///< la sous-catégorie (Boutons, Saisie…)
				NkString resume;	 ///< une phrase, pas un paragraphe
				NkString extract;	 ///< à coller dans un `.nkgui`
				NkString inherited;	 ///< le composant dont il hérite (vide = aucun)
				NkString origin;	 ///< « système » ou le nom du greffon
				NkString familyName; ///< rempli quand `famille == Greffon`
				NkGuiFamily family = NkGuiFamily::NK_GuiFamily_Widget;
				bool builtin = true; ///< true = rôle du format ; false = apporté

				/**
				 * @fn Family
				 * @brief Le nom de famille À AFFICHER, quelle que soit la provenance.
				 * @return Le nom propre au greffon s'il en a un, sinon le nom de la famille.
				 */
				const char *Family() const noexcept {
					if (family == NkGuiFamily::NK_GuiFamily_Plugin && familyName.Size() > 0u)
						return familyName.CStr();
					return NkGuiFamilyName(family);
				}
		};

		// =====================================================================
		//  LE REGISTRE
		// =====================================================================
		/**
		 * @class NkGuiCatalogRegistry
		 * @brief Le catalogue des composants (rôles du format et apports des greffons) : nom, famille, extrait,
		 * héritage, provenance.
		 */
		class NkGuiCatalogRegistry {
			public:
				/**
				 * @fn Size
				 * @brief Nombre d'entrées du catalogue.
				 * @return Le nombre d'entrées.
				 */
				uint32 Size() const noexcept {
					return (uint32)mEntries.Size();
				}

				/**
				 * @fn At
				 * @brief Une entrée par indice.
				 * @param i L'indice, de 0 à Taille() - 1.
				 * @return L'entrée, ou nul hors des bornes.
				 */
				const NkGuiRoleInfo *At(uint32 i) const noexcept {
					return i < (uint32)mEntries.Size() ? &mEntries[i] : nullptr;
				}

				/**
				 * @fn Find
				 * @brief Une entrée par nom.
				 * @param name Le nom du composant ; nul ou vide : nul.
				 * @return L'entrée, ou nul si le nom est inconnu.
				 */
				const NkGuiRoleInfo *Find(const char *name) const noexcept {
					if (!name || !*name)
						return nullptr;
					for (uint32 i = 0; i < (uint32)mEntries.Size(); ++i)
						if (mEntries[i].name.Compare(NkString(name)) == 0)
							return &mEntries[i];
					return nullptr;
				}

				/**
				 * @fn Add
				 * @brief Ajoute une entrée. Rend faux — et n'ajoute RIEN — si :
				 *   · le nom est vide ou déjà pris (un doublon rendrait le clic
				 *     ambigu et l'extrait imprévisible) ;
				 *   · `herite` désigne un composant que le catalogue ne connaît
				 *     pas (un héritage d'un parent absent est une promesse vide).
				 *
				 * ⚠️ IL REFUSE PLUTÔT QUE D'ÉCRASER. Un greffon qui redéfinirait
				 *    `Button` changerait l'extrait de TOUT le monde sans que
				 *    personne ne l'ait demandé. Qu'il choisisse un autre nom.
				 * @param e L'entrée, copiée.
				 * @return Faux si rien n'est ajouté (nom vide ou déjà pris, `herite` inconnu).
				 */
				bool Add(const NkGuiRoleInfo &e) noexcept {
					if (e.name.Size() == 0u)
						return false;
					if (Find(e.name.CStr()))
						return false;
					if (e.inherited.Size() > 0u && !Find(e.inherited.CStr()))
						return false;
					mEntries.PushBack(e);
					return true;
				}

				/**
				 * @fn RemoveOrigin
				 * @brief Retire tout ce qu'un greffon a apporté — à appeler quand il se
				 * décharge. ⚠️ SANS ÇA, UN GREFFON DÉCHARGÉ RESTE AU CATALOGUE :
				 *    on cliquerait un composant que plus rien ne sait monter.
				 * @param origin Le nom du greffon ; nul ou vide : rien n'est retiré.
				 * @return Le nombre d'entrées retirées.
				 */
				uint32 RemoveOrigin(const char *origin) noexcept {
					if (!origin || !*origin)
						return 0u;
					NkVector<NkGuiRoleInfo> guard;
					uint32 removed = 0u;
					for (uint32 i = 0; i < (uint32)mEntries.Size(); ++i) {
						if (mEntries[i].origin.Compare(NkString(origin)) == 0) {
							++removed;
							continue;
						}
						guard.PushBack(mEntries[i]);
					}
					mEntries = guard;
					return removed;
				}

				/**
				 * @fn Clear
				 * @brief Retire toutes les entrées.
				 */
				void Clear() noexcept {
					mEntries.Clear();
				}

			private:
				NkVector<NkGuiRoleInfo> mEntries;
		};

		namespace detail {

			inline NkGuiRoleInfo NkGCatEntry(const char *name, NkGuiFamily fam, const char *category,
											 const char *resume, const char *extract) noexcept {
				NkGuiRoleInfo e;
				e.name = NkString(name);
				e.family = fam;
				e.category = NkString(category);
				e.resume = NkString(resume);
				e.extract = NkString(extract);
				e.origin = NkString("système");
				e.builtin = true;
				return e;
			}

			/// Les 54 rôles du format, dans l'ordre où le panneau les montre.
			/// ⚠️ L'ORDRE EST LE GROUPEMENT : le panneau pose un titre quand la
			///    famille ou la catégorie change. Trier ailleurs donnerait un
			///    second ordre à tenir d'accord avec celui-ci.
			inline void NkGCatFillBuiltins(NkGuiCatalogRegistry &r) noexcept {
				using F = NkGuiFamily;
				auto A = [&](const char *n, F f, const char *c, const char *s, const char *x) {
					(void)r.Add(NkGCatEntry(n, f, c, s, x));
				};
				// ── FENÊTRES ────────────────────────────────────────────────
				A("Window", F::NK_GuiFamily_Window, "Surfaces", "Une fenêtre : le seul rôle qui honore pos/size.",
				  "Window \"fenetre\" { pos = \"0 0\", size = \"400 300\" }");
				A("Panel", F::NK_GuiFamily_Window, "Surfaces", "Un panneau titré, ancrable dans le dock.",
				  "Panel \"panneau\" { title = \"Mon panneau\" }");
				A("DockSpace", F::NK_GuiFamily_Window, "Surfaces", "La zone où les panneaux s'ancrent.",
				  "DockSpace \"dock\" {}");
				A("Overlay", F::NK_GuiFamily_Window, "Surfaces", "Une couche par-dessus, sans place réservée.",
				  "Overlay \"surimpression\" {}");
				// ── CONTENEURS ──────────────────────────────────────────────
				A("VBox", F::NK_GuiFamily_Container, "Boîtes", "Empile ses enfants du haut vers le bas.",
				  "VBox \"colonne\" { gap = 6 }");
				A("HBox", F::NK_GuiFamily_Container, "Boîtes", "Aligne ses enfants de gauche à droite.",
				  "HBox \"ligne\" { gap = 6 }");
				A("Flow", F::NK_GuiFamily_Container, "Boîtes", "Comme HBox, mais revient à la ligne.",
				  "Flow \"flux\" { gap = 6 }");
				A("Grid", F::NK_GuiFamily_Container, "Boîtes", "Une grille à N colonnes.",
				  "Grid \"grille\" { columns = 3, gap = 6 }");
				A("Stack", F::NK_GuiFamily_Container, "Boîtes", "Superpose ses enfants au même endroit.",
				  "Stack \"pile\" {}");
				A("Group", F::NK_GuiFamily_Container, "Groupes", "Un cadre titré autour d'un groupe.",
				  "Group \"groupe\" { label = \"Réglages\" }");
				A("Expander", F::NK_GuiFamily_Container, "Groupes", "Une section qui se replie.",
				  "Expander \"section\" { label = \"Avancé\" }");
				A("Splitter", F::NK_GuiFamily_Container, "Groupes", "Deux zones et une poignée entre elles.",
				  "Splitter \"separateur\" {}");
				A("Scroll", F::NK_GuiFamily_Container, "Groupes", "Une zone qui défile quand ça déborde.",
				  "Scroll \"defilement\" {}");
				A("Center", F::NK_GuiFamily_Container, "Cadrage", "Centre son enfant dans la place reçue.",
				  "Center \"centre\" {}");
				A("Padding", F::NK_GuiFamily_Container, "Cadrage", "Une marge intérieure autour de l'enfant.",
				  "Padding \"marge\" { pad = 8 }");
				A("Aspect", F::NK_GuiFamily_Container, "Cadrage", "Tient un rapport largeur/hauteur.",
				  "Aspect \"rapport\" { ratio = 1.777 }");
				A("TabBar", F::NK_GuiFamily_Container, "Onglets",
				  "Une barre d'onglets. `orientation` la met en colonne.",
				  "TabBar \"onglets\" { tabs = [\"Un\", \"Deux\"], orientation = \"verticale\" }");
				A("Table", F::NK_GuiFamily_Container, "Listes", "Un tableau à colonnes.",
				  "Table \"tableau\" { columns = 3 }");
				A("ListBox", F::NK_GuiFamily_Container, "Listes", "Une liste d'éléments sélectionnables.",
				  "ListBox \"liste\" {}");
				A("Item", F::NK_GuiFamily_Container, "Listes", "Une ligne de liste.",
				  "Item \"ligne\" { label = \"Élément\" }");
				A("TreeItem", F::NK_GuiFamily_Container, "Listes", "Un nœud d'arbre, qui peut en contenir.",
				  "TreeItem \"noeud\" { label = \"Dossier\" }");
				// ── WIDGETS ─────────────────────────────────────────────────
				A("Text", F::NK_GuiFamily_Widget, "Texte", "Du texte. Accepte `@t:clé` pour la traduction.",
				  "Text \"titre\" { text = \"Bonjour\" }");
				A("Badge", F::NK_GuiFamily_Widget, "Texte", "Une pastille de texte courte.",
				  "Badge \"etat\" { label = \"neuf\" }");
				A("Button", F::NK_GuiFamily_Widget, "Boutons", "Un bouton. Son identifiant NOMME l'action.",
				  "Button \"mon.action\" { label = \"Valider\" }");
				A("RepeatButton", F::NK_GuiFamily_Widget, "Boutons", "Un bouton qui se répète si on le tient.",
				  "RepeatButton \"incr\" { label = \"+\" }");
				A("ImageButton", F::NK_GuiFamily_Widget, "Boutons", "Un bouton dont le visage est une image.",
				  "ImageButton \"img\" { image = \"icone.png\" }");
				A("ToggleButton", F::NK_GuiFamily_Widget, "Boutons", "Un bouton qui reste enfoncé.",
				  "ToggleButton \"gras\" { label = \"G\" }");
				A("SplitButton", F::NK_GuiFamily_Widget, "Boutons", "Une action, plus un chevron de variantes.",
				  "SplitButton \"exporter\" { label = \"Exporter\" }");
				A("Checkbox", F::NK_GuiFamily_Widget, "Choix", "Une case à cocher.",
				  "Checkbox \"visible\" { label = \"Visible\", checked = true }");
				A("Switch", F::NK_GuiFamily_Widget, "Choix", "Un interrupteur : la même chose, en plus lisible.",
				  "Switch \"actif\" { label = \"Actif\" }");
				A("RadioGroup", F::NK_GuiFamily_Widget, "Choix", "Un choix exclusif parmi N.",
				  "RadioGroup \"mode\" { options = [\"Un\", \"Deux\"] }");
				A("Dropdown", F::NK_GuiFamily_Widget, "Choix", "Une liste déroulante.",
				  "Dropdown \"choix\" { options = [\"A\", \"B\"] }");
				A("TextField", F::NK_GuiFamily_Widget, "Saisie", "Un champ de texte.",
				  "TextField \"nom\" { placeholder = \"Nom…\" }");
				A("NumberField", F::NK_GuiFamily_Widget, "Saisie", "Un champ numérique.",
				  "NumberField \"largeur\" { value = 100 }");
				A("TokenField", F::NK_GuiFamily_Widget, "Saisie", "Des étiquettes qu'on ajoute et retire.",
				  "TokenField \"mots\" {}");
				A("TimecodeField", F::NK_GuiFamily_Widget, "Saisie", "Un temps, en heures:minutes:images.",
				  "TimecodeField \"temps\" {}");
				A("VectorField", F::NK_GuiFamily_Widget, "Saisie", "Deux à quatre nombres d'un coup.",
				  "VectorField \"position\" { size = 2 }");
				A("ColorField", F::NK_GuiFamily_Widget, "Saisie", "Une couleur et son sélecteur.",
				  "ColorField \"fond\" { value = \"#2196F3\" }");
				A("Slider", F::NK_GuiFamily_Widget, "Réglages", "Une valeur entre deux bornes.",
				  "Slider \"opacite\" { min = 0, max = 1, value = 1 }");
				A("Drag", F::NK_GuiFamily_Widget, "Réglages", "Une valeur qu'on tire à la souris.",
				  "Drag \"vitesse\" { value = 1 }");
				A("CurveField", F::NK_GuiFamily_Widget, "Réglages", "Une courbe éditable.", "CurveField \"courbe\" {}");
				A("KeyDiamond", F::NK_GuiFamily_Widget, "Réglages", "Le losange d'une clé d'animation.",
				  "KeyDiamond \"cle\" {}");
				A("Progress", F::NK_GuiFamily_Widget, "Retour", "Une barre de progression.",
				  "Progress \"avancement\" { value = 0.5 }");
				A("Image", F::NK_GuiFamily_Widget, "Retour", "Une image, chargée par l'hôte.",
				  "Image \"visuel\" { image = \"photo.png\" }");
				A("Chart", F::NK_GuiFamily_Widget, "Retour", "Un graphique simple.", "Chart \"courbes\" {}");
				A("Tile", F::NK_GuiFamily_Widget, "Retour", "Une tuile cliquable : image et légende.",
				  "Tile \"tuile\" { label = \"Modèle\" }");
				A("Separator", F::NK_GuiFamily_Widget, "Mise en page", "Un trait. Il suit l'AXE de son conteneur.",
				  "Separator \"sep\" {}");
				A("Spacer", F::NK_GuiFamily_Widget, "Mise en page", "Un vide. Sans `size`, il prend le reste.",
				  "Spacer \"vide\" { size = 12 }");
				// ── MENUS ───────────────────────────────────────────────────
				A("MenuBar", F::NK_GuiFamily_Menu, "Menus", "La bande des menus. Porte `maxMenus`.",
				  "MenuBar \"barre\" { maxMenus = 9 }");
				A("Menu", F::NK_GuiFamily_Menu, "Menus", "Un menu déroulant, imbricable.",
				  "Menu \"fichier\" { label = \"Fichier\" }");
				A("MenuItem", F::NK_GuiFamily_Menu, "Menus", "Une entrée. Son identifiant NOMME l'action.",
				  "MenuItem \"mon.action\" { label = \"Ouvrir\", shortcut = \"Ctrl+O\" }");
				A("ContextMenu", F::NK_GuiFamily_Menu, "Menus", "Le menu du clic droit ; l'hôte l'ouvre.",
				  "ContextMenu \"menu.scene\" {}");
				// ── SPÉCIAUX ────────────────────────────────────────────────
				A("Host", F::NK_GuiFamily_Special, "Hôte", "Un trou que l'application peint elle-même.",
				  "Host \"ma.zone\" { hint: \"ce que l'hôte y met\" }");
				A("Canvas", F::NK_GuiFamily_Special, "Hôte", "Une surface que le C++ dessine et écoute.",
				  "Canvas \"toile\" {}");
			}

		} // namespace detail

		/**
		 * @fn NkGuiGlobalCatalog
		 * @brief LE registre du programme. Rempli des rôles du format au premier appel ;
		 * les greffons s'y ajoutent ensuite.
		 *
		 * ⚠️ UN SEUL REGISTRE, ET C'EST LE POINT : un greffon qui s'enregistrerait
		 *    dans une copie n'apparaîtrait nulle part.
		 * @return Le registre statique du programme.
		 */
		inline NkGuiCatalogRegistry &NkGuiGlobalCatalog() noexcept {
			static NkGuiCatalogRegistry s_reg;
			static bool s_filled = false;
			if (!s_filled) {
				s_filled = true;
				detail::NkGCatFillBuiltins(s_reg);
			}
			return s_reg;
		}

		/**
		 * @fn NkGuiCatalogAddPlugin
		 * @brief Enregistre un composant apporté par un greffon.
		 * `herite` peut être nul ; s'il est donné, le parent DOIT exister.
		 * @param name Le nom du composant.
		 * @param family La famille à afficher ; vide : « Greffons ».
		 * @param category La catégorie ; nulle : « Divers ».
		 * @param resume Le résumé d'une ligne.
		 * @param extract L'extrait .nkgui inséré au clic.
		 * @param inherited Le composant parent ; doit être au catalogue.
		 * @param origin Le nom du greffon, pour NkGuiCatalogRegistry::RemoveOrigin.
		 * @return Le résultat de NkGuiCatalogRegistry::Ajouter.
		 */
		inline bool NkGuiCatalogAddPlugin(const char *name, const char *family, const char *category,
										  const char *resume, const char *extract, const char *inherited,
										  const char *origin) noexcept {
			NkGuiRoleInfo e;
			e.name = NkString(name ? name : "");
			e.category = NkString(category ? category : "Divers");
			e.resume = NkString(resume ? resume : "");
			e.extract = NkString(extract ? extract : "");
			e.inherited = NkString(inherited ? inherited : "");
			e.origin = NkString(origin && *origin ? origin : "greffon");
			e.builtin = false;
			// La famille : un nom connu s'y range, tout autre nom CRÉE la sienne.
			// ⚠️ C'est la demande exacte de Rodolf — « ajouter leurs propres
			//    catégories et sous-catégories ». Forcer les cinq familles du
			//    format aurait interdit la sienne.
			const char *f = family ? family : "";
			if (NkGWordEqual(NkStringView(f), "Fenêtres") || NkGWordEqual(NkStringView(f), "Fenetres"))
				e.family = NkGuiFamily::NK_GuiFamily_Window;
			else if (NkGWordEqual(NkStringView(f), "Conteneurs"))
				e.family = NkGuiFamily::NK_GuiFamily_Container;
			else if (NkGWordEqual(NkStringView(f), "Widgets"))
				e.family = NkGuiFamily::NK_GuiFamily_Widget;
			else if (NkGWordEqual(NkStringView(f), "Menus"))
				e.family = NkGuiFamily::NK_GuiFamily_Menu;
			else if (NkGWordEqual(NkStringView(f), "Spéciaux") || NkGWordEqual(NkStringView(f), "Speciaux"))
				e.family = NkGuiFamily::NK_GuiFamily_Special;
			else {
				e.family = NkGuiFamily::NK_GuiFamily_Plugin;
				e.familyName = NkString(f[0] ? f : "Greffons");
			}
			return NkGuiGlobalCatalog().Add(e);
		}

		/**
		 * @struct NkGuiCatalogReport
		 * @brief Ce qu'une vérification du catalogue a trouvé.
		 */
		struct NkGuiCatalogReport {
				uint32 entries = 0;
				uint32 builtin = 0;
				uint32 brought = 0;
				uint32 unknownNames = 0;	   ///< INTÉGRÉ, mais le monteur ne le résout pas
				uint32 rolesWithoutEntry = 0;  ///< rôle du format absent du catalogue
				uint32 orphanInheritances = 0; ///< `herite` vers un parent absent
				NkString firstUnknownName;
				NkString firstRoleWithoutEntry;
		};

		/**
		 * @fn NkGuiCatalogCheck
		 * @brief 🔴 DANS LES DEUX SENS, ET LE SECOND EST CELUI QU'ON OUBLIE.
		 * @param rap Le rapport, complété des comptes et des premiers noms en défaut.
		 * @return Vrai sans nom inconnu du monteur, sans rôle du format absent du catalogue ni héritage orphelin.
		 * @note Vérifie dans les deux sens : chaque entrée intégrée doit être montable, et chaque rôle du format doit
		 *       avoir son entrée.
		 */
		inline bool NkGuiCatalogCheck(NkGuiCatalogReport &rap) noexcept {
			NkGuiCatalogRegistry &reg = NkGuiGlobalCatalog();
			rap.entries = reg.Size();
			for (uint32 i = 0; i < rap.entries; ++i) {
				const NkGuiRoleInfo *e = reg.At(i);
				if (!e)
					continue;
				if (e->builtin) {
					++rap.builtin;
					// ⚠️ SEULES LES ENTRÉES INTÉGRÉES DOIVENT SE RÉSOUDRE : un
					//    composant de greffon est un `component` du document, pas
					//    un rôle du monteur. L'exiger les refuserait toutes.
					if (NkGuiRoleFromName(NkStringView(e->name.CStr())) == NkGuiRole::NK_GuiRole_Unknown) {
						++rap.unknownNames;
						if (rap.firstUnknownName.Size() == 0u)
							rap.firstUnknownName = e->name;
					}
				} else {
					++rap.brought;
				}
				if (e->inherited.Size() > 0u && !reg.Find(e->inherited.CStr()))
					++rap.orphanInheritances;
			}
			static const char *const kNames[] = {
				"Window",	   "Panel",		   "VBox",		  "HBox",		   "Group",		   "Text",
				"Button",	   "RepeatButton", "Checkbox",	  "Slider",		   "TextField",	   "Dropdown",
				"Progress",	   "Separator",	   "Spacer",	  "Image",		   "Chart",		   "TabBar",
				"Expander",	   "Splitter",	   "ListBox",	  "Item",		   "TreeItem",	   "DockSpace",
				"Host",		   "Canvas",	   "Scroll",	  "MenuBar",	   "Menu",		   "MenuItem",
				"Flow",		   "Grid",		   "NumberField", "Drag",		   "ColorField",   "Switch",
				"RadioGroup",  "ImageButton",  "Stack",		  "Table",		   "ToggleButton", "Badge",
				"Tile",		   "KeyDiamond",   "SplitButton", "TimecodeField", "VectorField",  "TokenField",
				"ContextMenu", "CurveField",   "Center",	  "Padding",	   "Aspect",	   "Overlay"};
			for (uint32 r = 0; r < (uint32)(sizeof(kNames) / sizeof(kNames[0])); ++r) {
				if (reg.Find(kNames[r]))
					continue;
				++rap.rolesWithoutEntry;
				if (rap.firstRoleWithoutEntry.Size() == 0u)
					rap.firstRoleWithoutEntry = NkString(kNames[r]);
			}
			return rap.unknownNames == 0u && rap.rolesWithoutEntry == 0u && rap.orphanInheritances == 0u;
		}

	} // namespace nkgui
} // namespace nkentseu

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#endif // __NKENTSEU_NKGUI_NKGUICATALOGUE_H__
