/**
 * @file NkUIWindow.h
 * @brief Fenêtres flottantes NkUI : titre, resize, move, scroll, z-order.
 * @details Déclaration des fenêtres flottantes NkUI : titre, redimensionnement,
 *          déplacement, défilement, ordre Z.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIWINDOW_H__
#define __NKENTSEU_NKUI_NKUIWINDOW_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Window manager data model and window API declarations.
 * Main data: Window state, z-order, move/resize flags and contracts.
 * Change this file when: Window interaction model or API shape changes.
 */

#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {
		// ============================================================
		// Énumération des drapeaux de fenêtre
		// ============================================================

		/**
		 * @enum NkUIWindowFlags
		 * @brief Les options d'une fenêtre, en drapeaux combinables par operator| : sans barre de titre, sans
		 *        redimensionnement, fixe, sans barre ni molette de défilement, non repliable, sans bouton de fermeture,
		 *        sans fond, toujours devant, modale, taille automatique, enfant, sans onglet, sous-arrimage permis,
		 *        jamais arrimée.
		 */
		enum class NkUIWindowFlags : uint32 {
			NK_UIWindowFlags_None = 0, ///< aucune option
			NK_UIWindowFlags_No_Title_Bar = 1 << 0, ///< sans barre de titre
			NK_UIWindowFlags_No_Resize = 1 << 1, ///< taille non modifiable
			NK_UIWindowFlags_No_Move = 1 << 2, ///< fenêtre non déplaçable
			NK_UIWindowFlags_No_Scrollbar = 1 << 3, ///< sans barre de défilement
			NK_UIWindowFlags_No_Scroll_With_Mouse = 1 << 4, ///< la molette ne fait pas défiler
			NK_UIWindowFlags_No_Collapse = 1 << 5, ///< non réductible
			NK_UIWindowFlags_No_Close = 1 << 6, ///< sans bouton de fermeture
			NK_UIWindowFlags_No_Background = 1 << 7, ///< sans fond
			NK_UIWindowFlags_No_Bring_To_Front_On_Focus = 1 << 8, ///< ne passe pas devant quand elle prend le focus
			NK_UIWindowFlags_Always_On_Top = 1 << 9, ///< toujours au-dessus
			NK_UIWindowFlags_Modal = 1 << 10, ///< fenêtre modale
			NK_UIWindowFlags_Auto_Size = 1 << 11, ///< taille ajustée au contenu
			NK_UIWindowFlags_Child_Window = 1 << 12, ///< fenêtre enfant
			NK_UIWindowFlags_No_Tabs = 1 << 13,			 ///< Interdit l'ajout de cette fenêtre en onglet
			NK_UIWindowFlags_Allow_Dock_Child = 1 << 14, ///< Cette fenêtre peut contenir un sous‑dock
			NK_UIWindowFlags_No_Dock = 1 << 15,			 ///< Cette fenêtre ne peut pas être ancrée
		};

		// Opérateur OU binaire pour NkUIWindowFlags
		/**
		 * @fn operator|
		 * @brief Réunit deux ensembles d'options.
		 * @param a Premier ensemble.
		 * @param b Second ensemble.
		 * @return Les options de a et de b.
		 */
		NKUI_INLINE NkUIWindowFlags operator|(NkUIWindowFlags a, NkUIWindowFlags b) noexcept {
			return static_cast<NkUIWindowFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		// Vérifie si un drapeau est présent dans un ensemble
		/**
		 * @fn HasFlag
		 * @brief Dit si un ensemble d'options en contient une.
		 * @param flags L'ensemble à tester.
		 * @param f L'option (ou les options) cherchée.
		 * @return Vrai si au moins un bit de f est présent dans flags.
		 */
		NKUI_INLINE bool HasFlag(NkUIWindowFlags flags, NkUIWindowFlags f) noexcept {
			return (static_cast<uint32>(flags) & static_cast<uint32>(f)) != 0;
		}

		// ============================================================
		// État d'une fenêtre
		// ============================================================

		/**
		 * @struct NkUIWindowState
		 * @brief L'état d'une fenêtre d'une image à l'autre : nom (63 caractères), identifiant, position, taille et
		 *        bornes en pixels, taille du contenu, défilement, ordre d'empilement, options, ouverte, repliée,
		 *        arrimée et son nœud, racine d'un sous-arrimage, onglet actif.
		 */
		struct NKUI_API NkUIWindowState {
				char name[64] = {};			   ///< Nom de la fenêtre
				NkUIID id = 0;				   ///< Identifiant unique
				NkVec2 pos = {100, 100};	   ///< Position (coin supérieur gauche)
				NkVec2 size = {400, 300};	   ///< Taille (largeur, hauteur)
				NkVec2 minSize = {100, 60};	   ///< Taille minimale
				NkVec2 maxSize = {9999, 9999}; ///< Taille maximale
				NkVec2 contentSize = {};	   ///< Taille de la zone de contenu
				float32 scrollX = 0;		   ///< Défilement horizontal
				float32 scrollY = 0;		   ///< Défilement vertical
				int32 zOrder = 0;			   ///< Ordre Z (plus grand = plus haut)
				NkUIWindowFlags flags = NkUIWindowFlags::NK_UIWindowFlags_None; ///< options de la fenêtre
				bool isOpen = true;		  ///< Fenêtre ouverte ?
				bool isCollapsed = false; ///< Réduite ?
				bool isDocked = false;	  ///< Ancrée ?
				NkUIID dockNodeId = 0;	  ///< Identifiant du nœud d'ancrage
				int32 childDockRoot = -1; ///< Index du nœud racine du dock enfant (-1 = aucun)
				bool isActiveTab = false; ///< la fenêtre est l'onglet actif
		};

		// ============================================================
		// Gestionnaire des fenêtres
		// ============================================================

		/**
		 * @struct NkUIWindowManager
		 * @brief Le gestionnaire des fenêtres : leurs états (MAX_WINDOWS au plus), l'ordre d'empilement, le survol, le
		 *        déplacement et le redimensionnement.
		 */
		struct NKUI_API NkUIWindowManager {
				/** @brief Nombre maximal de fenêtres. */
				static constexpr int32 MAX_WINDOWS = 64; // Nombre maximum de fenêtres

				NkUIWindowState windows[MAX_WINDOWS] = {}; ///< Tableau des états
				int32 numWindows = 0;					   ///< Nombre de fenêtres actives
				NkUIID zOrder[MAX_WINDOWS] = {};		   ///< Ordre Z (tableau d'ID)
				int32 numZOrder = 0;					   ///< Nombre d'entrées dans zOrder
				NkUIID activeId = NKUI_ID_NONE;			   ///< ID de la fenêtre active
				NkUIID hoveredId = NKUI_ID_NONE;		   ///< ID de la fenêtre survolée
				NkUIID movingId = NKUI_ID_NONE;			   ///< ID de la fenêtre en déplacement
				NkUIID resizingId = NKUI_ID_NONE;		   ///< ID de la fenêtre en redimensionnement
				NkVec2 moveOffset = {};					   ///< Décalage souris par rapport au coin pendant le déplacement
				NkVec2 resizeStartMouse = {};			   ///< Position souris au début du redimensionnement
				NkVec2 resizeStartPos = {};				   ///< Position fenêtre au début du redimensionnement
				NkVec2 resizeStartSize = {};			   ///< Taille fenêtre au début du redimensionnement
				uint8 resizeEdge = 0;					   ///< Bord redimensionné (0=aucun, 1=...)

				/**
				 * @fn Init
				 * @brief Vide la liste des fenêtres et remet à zéro saisie, survol, déplacement et redimensionnement.
				 */
				void Init() noexcept; // Initialise le gestionnaire
				/**
				 * @fn Destroy
				 * @brief Sans effet : le gestionnaire n'alloue rien.
				 */
				void Destroy() noexcept; // Libère les ressources

				// Trouve ou crée une fenêtre
				/**
				 * @fn FindOrCreate
				 * @brief Rend la fenêtre de ce nom, ou la crée.
				 * @param name Nom de la fenêtre ; son empreinte est son identifiant, il est copié (63 caractères au
				 *             plus).
				 * @param pos Position à la création, en pixels (ignorée si la fenêtre existe).
				 * @param size Taille à la création, en pixels (ignorée si la fenêtre existe).
				 * @param flags Options à la création.
				 * @return L'état de la fenêtre (adresse stable), ou nullptr si les MAX_WINDOWS (64) fenêtres sont
				 *         prises.
				 */
				NkUIWindowState *FindOrCreate(const char *name, NkVec2 pos, NkVec2 size,
											  NkUIWindowFlags flags = NkUIWindowFlags::NK_UIWindowFlags_None) noexcept;

				/**
				 * @fn Find
				 * @brief Cherche une fenêtre par son identifiant.
				 * @param id L'identifiant (empreinte du nom).
				 * @return L'état de la fenêtre, ou nullptr.
				 */
				NkUIWindowState *Find(NkUIID id) noexcept; // Trouve par ID
				/**
				 * @fn Find
				 * @brief Cherche une fenêtre par son nom.
				 * @param name Le nom.
				 * @return L'état de la fenêtre, ou nullptr.
				 */
				NkUIWindowState *Find(const char *name) noexcept; // Trouve par nom

				/**
				 * @fn BringToFront
				 * @brief Met une fenêtre devant toutes les autres (sans effet sur une fenêtre arrimée).
				 * @param id Identifiant de la fenêtre.
				 */
				void BringToFront(NkUIID id) noexcept; // Amène la fenêtre au premier plan
				/**
				 * @fn SortZOrder
				 * @brief Trie zOrder par ordre d'empilement croissant (la dernière est devant).
				 */
				void SortZOrder() noexcept; // Trie l'ordre Z (plus grand = devant)

				// Teste quelle fenêtre est sous le curseur
				/**
				 * @fn HitTest
				 * @brief La fenêtre ouverte et non arrimée la plus en avant sous un point.
				 * @param pos Le point, en pixels.
				 * @param titleBarHeight Hauteur de la barre de titre : seule zone sensible d'une fenêtre repliée.
				 * @return L'état de la fenêtre touchée, ou nullptr.
				 */
				NkUIWindowState *HitTest(NkVec2 pos, float32 titleBarHeight) noexcept;

				/**
				 * @fn BeginFrame
				 * @brief Ouvre l'image des fenêtres : trie l'empilement et applique le déplacement ou le
				 *        redimensionnement en cours d'après la souris.
				 * @param ctx Le contexte de l'image (souris, taille de la vue).
				 */
				void BeginFrame(NkUIContext &ctx) noexcept; // Début de frame (réinitialise hovered, etc.)
				/**
				 * @fn EndFrame
				 * @brief Ferme l'image des fenêtres : renumérote l'ordre d'empilement de 0 à n - 1.
				 * @param ctx Le contexte de l'image.
				 */
				void EndFrame(NkUIContext &ctx) noexcept; // Fin de frame
		};

		// ============================================================
		// API d'une fenêtre (Begin/End)
		// ============================================================

		/**
		 * @struct NkUIWindow
		 * @brief Les fenêtres en mode immédiat : Begin ouvre une fenêtre (barre de titre, déplacement,
		 *        redimensionnement, défilement), le contenu se remplit par les widgets, End la ferme. Fonctions
		 *        statiques ; huit fenêtres imbriquées au plus.
		 */
		struct NKUI_API NkUIWindow {
				// ── API principale ────────────────────────────────────────────────────────
				// Démarre une fenêtre (retourne true si le contenu doit être dessiné)
				/**
				 * @fn Begin
				 * @brief Ouvre une fenêtre et prépare sa zone de contenu.
				 * @param ctx Le contexte de l'image.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param dl La liste de dessin.
				 * @param font La police du titre.
				 * @param ls La pile des mises en page (une région qui défile y est empilée).
				 * @param name Nom de la fenêtre, qui sert d'identifiant.
				 * @param pOpen Drapeau d'ouverture tenu par l'appelant, ou nullptr ; le bouton de fermeture le passe
				 *              à faux.
				 * @param flags Options, prises à la création de la fenêtre.
				 * @return Vrai si le contenu est à remplir : le remplir puis appeler End. Faux si la fenêtre est
				 *         fermée, repliée, ou au-delà de huit fenêtres imbriquées : ne PAS appeler End (il fermerait la
				 *         fenêtre parente).
				 */
				static bool Begin(NkUIContext &ctx, NkUIWindowManager &wm, NkUIDrawList &dl, NkUIFont &font,
								  NkUILayoutStack &ls, const char *name, bool *pOpen = nullptr,
								  NkUIWindowFlags flags = NkUIWindowFlags::NK_UIWindowFlags_None) noexcept;

				// Termine la fenêtre courante
				/**
				 * @fn End
				 * @brief Ferme la fenêtre ouverte par un Begin qui a rendu vrai : mesure son contenu, dessine sa barre
				 *        de défilement, dépile la mise en page.
				 * @param ctx Le contexte de l'image.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param dl La liste de dessin.
				 * @param ls La pile des mises en page.
				 */
				static void End(NkUIContext &ctx, NkUIWindowManager &wm, NkUIDrawList &dl,
								NkUILayoutStack &ls) noexcept;

				// ── Helpers ───────────────────────────────────────────────────────────────
				/**
				 * @fn SetNextWindowPos
				 * @brief Impose la position de la prochaine fenêtre ouverte par Begin (une seule fois).
				 * @param pos La position, en pixels.
				 */
				static void SetNextWindowPos(NkVec2 pos) noexcept; // Position pour la prochaine fenêtre
				/**
				 * @fn SetNextWindowSize
				 * @brief Impose la taille de la prochaine fenêtre ouverte par Begin (une seule fois).
				 * @param size La taille, en pixels.
				 */
				static void SetNextWindowSize(NkVec2 size) noexcept; // Taille pour la prochaine fenêtre

				/**
				 * @fn GetWindowPos
				 * @brief Position d'une fenêtre.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre.
				 * @return Sa position en pixels, ou (0, 0) si elle n'existe pas.
				 */
				static NkVec2 GetWindowPos(NkUIWindowManager &wm, const char *name) noexcept;
				/**
				 * @fn GetWindowSize
				 * @brief Taille d'une fenêtre.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre.
				 * @return Sa taille en pixels, ou (0, 0) si elle n'existe pas.
				 */
				static NkVec2 GetWindowSize(NkUIWindowManager &wm, const char *name) noexcept;
				/**
				 * @fn IsWindowFocused
				 * @brief Dit si une fenêtre a le focus.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre.
				 * @return Vrai si c'est la fenêtre active.
				 */
				static bool IsWindowFocused(NkUIWindowManager &wm, const char *name) noexcept;
				/**
				 * @fn IsWindowHovered
				 * @brief Dit si la souris est sur une fenêtre.
				 * @param ctx Le contexte de l'image (souris).
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre.
				 * @return Vrai si la souris est dans son rectangle (même cachée par une autre fenêtre).
				 */
				static bool IsWindowHovered(NkUIContext &ctx, NkUIWindowManager &wm, const char *name) noexcept;
				/**
				 * @fn SetWindowPos
				 * @brief Déplace une fenêtre.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre ; inconnue, l'appel est ignoré.
				 * @param pos La nouvelle position, en pixels.
				 */
				static void SetWindowPos(NkUIWindowManager &wm, const char *name, NkVec2 pos) noexcept;
				/**
				 * @fn SetWindowSize
				 * @brief Redimensionne une fenêtre.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre ; inconnue, l'appel est ignoré.
				 * @param size La nouvelle taille, en pixels.
				 */
				static void SetWindowSize(NkUIWindowManager &wm, const char *name, NkVec2 size) noexcept;
				/**
				 * @fn SetWindowCollapsed
				 * @brief Replie ou déplie une fenêtre.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre ; inconnue, l'appel est ignoré.
				 * @param collapsed Vrai pour la replier.
				 */
				static void SetWindowCollapsed(NkUIWindowManager &wm, const char *name, bool collapsed) noexcept;
				/**
				 * @fn CloseWindow
				 * @brief Ferme une fenêtre (isOpen passe à faux).
				 * @param wm Le gestionnaire des fenêtres.
				 * @param name Nom de la fenêtre ; inconnue, l'appel est ignoré.
				 */
				static void CloseWindow(NkUIWindowManager &wm, const char *name) noexcept;

				// ── Rendu ─────────────────────────────────────────────────────────────────
				// Affiche toutes les fenêtres (utilisé si on ne gère pas Begin/End)
				/**
				 * @fn RenderAll
				 * @brief Dessine le voile d'une fenêtre modale ouverte ; les fenêtres elles-mêmes sont dessinées par
				 *        Begin et End.
				 * @param ctx Le contexte de l'image.
				 * @param wm Le gestionnaire des fenêtres.
				 * @param dl La liste de dessin du voile.
				 * @param font La police.
				 */
				static void RenderAll(NkUIContext &ctx, NkUIWindowManager &wm, NkUIDrawList &dl,
									  NkUIFont &font) noexcept;

			private:
				// État courant (pile) pour gérer les fenêtres imbriquées
				struct Current {
						NkUIWindowState *ws;   // Fenêtre courante
						NkUIWindowManager *wm; // Gestionnaire associé
						NkVec2 startCursor;	   // Curseur au début de la fenêtre
						NkVec2 reserved;	   // Réservé pour alignement
						NkUIDrawList *savedDL; // Sauvegarde du draw list courant
						int32 savedLSDepth;	   // Profondeur de layout stack sauvegardée
						NkUILayoutStack *ls;   // Pointeur vers la pile de layout
						NkUIID savedWindowId;  // Ancien ID de fenêtre
				};

				static Current mStack[8]; // Pile d'états
				static int32 mDepth;	  // Profondeur de pile
				static NkVec2 mNextPos;	  // Position forcée pour la prochaine fenêtre
				static NkVec2 mNextSize;  // Taille forcée pour la prochaine fenêtre
				static bool mHasNextPos;  // true si mNextPos est valide
				static bool mHasNextSize; // true si mNextSize est valide

				static void DrawShadow(NkUIDrawList &dl, const NkUIWindowState &ws, bool focused) noexcept;
				static void DrawTitleBar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font,
										 NkUIWindowState &ws) noexcept;
				static void HandleResize(NkUIContext &ctx, NkUIDrawList &dl, NkUIWindowState &ws) noexcept;
				static void DrawResizeBorders(NkUIDrawList &dl, const NkUIContext &ctx,
											  const NkUIWindowState &ws) noexcept;
		};

		// Remarque : le pointeur vers le gestionnaire de fenêtres est passé explicitement
		// aux fonctions Begin/End. Il n'est pas stocké dans NkUIContext pour rester
		// non-intrusif.
	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIWINDOW_H__
