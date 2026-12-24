// -----------------------------------------------------------------------------
// @File    NkUIContext.h
// @Brief   Contexte global NkUI — état de l'interface par frame.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// @Design
//  NkUIContext est l'objet central de NkUI. Contrairement à ImGui
//  qui utilise un singleton global statique, NkUIContext est explicite
//  et peut exister en plusieurs instances simultanées (utile pour les
//  rendus offline en parallèle ou les contextes multi-fenêtres).
//
//  Contenu :
//    - Hot ID  : widget sous le curseur (hover)
//    - Active ID : widget en interaction (clic maintenu, drag, édition)
//    - Focus ID : widget actif au clavier (tab order)
//    - DrawList : la liste de dessin courante (une par fenêtre)
//    - État des fenêtres et du docking
//    - Thème courant
//    - Pile de layouts
//    - Pile de styles
//    - Animations en cours
//
//  Cycle de vie par frame :
//    ctx.BeginFrame(input, dt);
//      // ... appels widgets ...
//    ctx.EndFrame();
//    renderer.Submit(ctx);
// -----------------------------------------------------------------------------

#pragma once

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Central immediate-mode context state declaration.
 * Main data: IDs, focus/hot/active, layers, style stack, frame state.
 * Change this file when: You modify global UI state lifecycle or context APIs.
 */

#include "NKUI/NkUITheme.h"
#include "NKUI/NkUIInput.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {
		// Forward declarations (évite les inclusions circulaires)
		struct NkUIWindowManager;
		struct NkUILayoutStack;
		struct NkUIFont;

		// ============================================================
		// Fonctions de hachage (FNV-1a 32 bits)
		// ============================================================

		// Hachage d'une chaîne de caractères
		/**
		 * @brief À ÉCRIRE
		 * @param str À ÉCRIRE
		 * @param seed À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_INLINE NkUIID NkHash(const char *str, NkUIID seed = 2166136261u) noexcept {
			NkUIID h = seed;
			while (*str) {
				h ^= static_cast<uint8>(*str++);
				h *= 16777619u;
			}
			return h ? h : 1u;
		}

		// Hachage d'un entier 32 bits
		/**
		 * @brief À ÉCRIRE
		 * @param v À ÉCRIRE
		 * @param seed À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_INLINE NkUIID NkHashInt(int32 v, NkUIID seed = 2166136261u) noexcept {
			NkUIID h = seed;
			for (int32 i = 0; i < 4; ++i) {
				h ^= static_cast<uint8>(v >> (i * 8));
				h *= 16777619u;
			}
			return h ? h : 1u;
		}

		// Hachage d'un pointeur (utilisation des 32 bits de poids faible)
		/**
		 * @brief À ÉCRIRE
		 * @param p À ÉCRIRE
		 * @param seed À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_INLINE NkUIID NkHashPtr(const void *p, NkUIID seed = 2166136261u) noexcept {
			return NkHashInt(static_cast<int32>(reinterpret_cast<usize>(p) & 0xFFFFFFFF), seed);
		}

		// ============================================================
		// Animation state machine
		// ============================================================

		// Structure d'une animation en cours
		/**
		 * @brief À ÉCRIRE
		 */
		struct NkUIAnim {
				NkUIID id = 0;		  // Identifiant du widget animé
				float32 value = 0.f;  // Valeur courante [0,1]
				float32 target = 0.f; // Valeur cible [0,1]
				float32 speed = 8.f;  // Vitesse de transition (unités/seconde)
		};

		// Fonctions d'interpolation (easing)
		/**
		 * @brief À ÉCRIRE
		 * @param t À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_INLINE float32 NkEaseOut(float32 t) noexcept {
			return 1.f - (1.f - t) * (1.f - t);
		}

		/**
		 * @brief À ÉCRIRE
		 * @param t À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_INLINE float32 NkEaseInOut(float32 t) noexcept {
			return t < 0.5f ? 2 * t * t : 1 - (-2 * t + 2) * (-2 * t + 2) * 0.5f;
		}

		// ============================================================
		// ShapeOverride — callback pour dessiner un widget librement
		// ============================================================

		// Contexte passé au callback de surcharge de dessin
		/**
		 * @brief À ÉCRIRE
		 */
		struct NkUIShapeOverrideCtx {
				NkUIDrawList *dl;		// Liste de dessin cible
				NkRect rect;			// Rectangle du widget
				NkUIWidgetState state;	// État du widget (hover, actif, etc.)
				const NkUITheme *theme; // Thème actuel
				const void *userData;	// Données utilisateur associées
				const char *label;		// Libellé (peut être nullptr)
				float32 value;			// Valeur normalisée [0,1] pour les sliders
		};

		// Type du callback de surcharge de dessin
		/**
		 * @brief À ÉCRIRE
		 */
		using NkUIShapeOverrideFn = void (*)(NkUIShapeOverrideCtx &);

		// ============================================================
		// StyleVar push/pop
		// ============================================================

		// Énumération des variables de style modifiables
		/**
		 * @brief À ÉCRIRE
		 */
		enum class NkStyleVar : uint8 {
			NK_ITEM_SPACING,
			NK_PADDING_X,
			NK_PADDING_Y,
			NK_CORNER_RADIUS,
			NK_BORDER_WIDTH,
			NK_ALPHA,
			NK_BUTTON_BG,
			NK_BUTTON_TEXT,
			NK_TEXT_COLOR,
			NK_COUNT
		};

		// Entrée de la pile de style
		/**
		 * @brief À ÉCRIRE
		 */
		struct NkStyleVarEntry {
				NkStyleVar var{}; // Variable modifiée

				// Union nommée avec ctor explicite : certains clang (NDK OHOS/Harmony)
				// suppriment le ctor par defaut d'une union a initialiseur de membre
				// quand un membre (NkColor) a un ctor non trivial -> ctor explicite portable.
				/**
				 * @brief À ÉCRIRE
				 */
				union NkStyleVarValue {
						float32 f;
						NkColor col;

						NkStyleVarValue() : f(0.f) {
						}
				} prev; // Valeur précédente
		};

		// Curseur souris suggéré par NKUI (consommé par l'adaptateur plateforme)
		/**
		 * @brief À ÉCRIRE
		 */
		enum class NkUIMouseCursor : uint8 {
			NK_ARROW = 0,
			NK_TEXT_INPUT,
			NK_HAND,
			NK_RESIZE_NS,
			NK_RESIZE_WE,
			NK_RESIZE_NWSE,
			NK_RESIZE_NESW
		};

		// ============================================================
		// NkUIContext — Contexte principal
		// ============================================================

		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUIContext {
				// ── IDs ──────────────────────────────────────────────────────────────
				NkUIID hotId = NKUI_ID_NONE;		   // Widget survolé
				NkUIID activeId = NKUI_ID_NONE;		   // Widget actif (clic/drag)
				NkUIID focusId = NKUI_ID_NONE;		   // Widget focus clavier
				NkUIID lastId = NKUI_ID_NONE;		   // Dernier widget créé
				NkUIID currentWindowId = NKUI_ID_NONE; // Fenêtre en cours de construction

				NkUIFontManager fontManager; // Gestionnaire de polices (partagé)

				// ── Entrées ───────────────────────────────────────────────────────────
				NkUIInputState input;			   // État des entrées (souris, clavier)
				float32 time = 0.f;				   // Temps écoulé depuis le début (secondes)
				float32 dt = 0.016f;			   // Temps depuis la dernière frame
				uint64 frameNum = 0;			   // Numéro de frame
				bool wheelConsumed = false;		   // Roue de défilement vertical consommée ?
				bool wheelHConsumed = false;	   // Roue horizontale consommée ?
				bool mouseClickConsumed[5] = {};   // Clics consommés par un widget
				bool mouseReleaseConsumed[5] = {}; // Relâchements consommés
				NkUIMouseCursor mouseCursor = NkUIMouseCursor::NK_ARROW;

				// ── Thème ────────────────────────────────────────────────────────────
				NkUITheme theme;		   // Thème visuel courant
				float32 globalAlpha = 1.f; // Alpha global (multiplicatif)

				// ── DrawLists ────────────────────────────────────────────────────────
				static constexpr int32 LAYER_BG = 0;
				static constexpr int32 LAYER_WINDOWS = 1;
				static constexpr int32 LAYER_POPUPS = 2;
				static constexpr int32 LAYER_OVERLAY = 3;
				static constexpr int32 LAYER_COUNT = 4;
				NkUIDrawList layers[LAYER_COUNT]; // Une liste par couche
				NkUIDrawList *dl = nullptr;		  // Liste courante (pointe vers layers[x])

				// ── Viewport ─────────────────────────────────────────────────────────
				int32 viewW = 1280; // Largeur de la zone de dessin
				int32 viewH = 720;	// Hauteur de la zone de dessin

				// ── Pile d'ID (pour les scopes ##label) ─────────────────────────────
				NkUIID idStack[64]; // Pile d'ID
				int32 idDepth = 0;	// Profondeur de la pile

				// ── Pile de style ────────────────────────────────────────────────────
				NkStyleVarEntry styleStack[128]; // Pile des modifications de style
				int32 styleDepth = 0;			 // Profondeur de la pile

				// ── Animations ───────────────────────────────────────────────────────
				NkUIAnim anims[512]; // Animations en cours
				int32 numAnims = 0;	 // Nombre d'animations actives

				// ── Curseur de layout courant ───────────────────────────────────────
				NkVec2 cursor = {};		  // Position courante du curseur
				NkVec2 cursorStart = {};  // Début de ligne
				float32 lineHeight = 0.f; // Hauteur de la ligne courante
				bool sameLine = false;	  // Indique si on est sur la même ligne

				// ── Shape overrides ──────────────────────────────────────────────────
				NkUIShapeOverrideFn overrides[static_cast<int32>(NkUIWidgetType::NK_COUNT)] = {};
				const void *overrideUD[static_cast<int32>(NkUIWidgetType::NK_COUNT)] = {};
				NkUIFont *activeFont = nullptr; // Police active

				// ============================================================
				// Cycle de vie
				// ============================================================

				// Initialise le contexte avec la taille du viewport et la configuration des polices
				/**
				 * @brief À ÉCRIRE
				 * @param viewportW À ÉCRIRE
				 * @param viewportH À ÉCRIRE
				 * @param fontConfig À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Init(int32 viewportW = 1280, int32 viewportH = 720,
						  const NkUIFontConfig &fontConfig = {}) noexcept;

				// Détruit le contexte et libère les ressources
				/**
				 * @brief À ÉCRIRE
				 */
				void Destroy() noexcept;

				// Appeler au début de chaque frame avec l'état input actuel
				/**
				 * @brief À ÉCRIRE
				 * @param input À ÉCRIRE
				 * @param dt_ À ÉCRIRE
				 */
				void BeginFrame(const NkUIInputState &input, float32 dt_) noexcept;

				// Appeler à la fin de chaque frame — finalise les DrawLists
				/**
				 * @brief À ÉCRIRE
				 */
				void EndFrame() noexcept;

				// ============================================================
				// Gestion des IDs
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param str À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkUIID GetID(const char *str) const noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param n À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkUIID GetID(int32 n) const noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ptr À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkUIID GetID(const void *ptr) const noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param str À ÉCRIRE
				 */
				void PushID(const char *str) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param n À ÉCRIRE
				 */
				void PushID(int32 n) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void PopID() noexcept;

				// ============================================================
				// États des widgets
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsHot(NkUIID id) const noexcept {
					return hotId == id;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsActive(NkUIID id) const noexcept {
					return activeId == id;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsFocused(NkUIID id) const noexcept {
					return focusId == id;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 */
				void SetHot(NkUIID id) noexcept {
					hotId = id;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 */
				void SetActive(NkUIID id) noexcept {
					activeId = id;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 */
				void SetFocus(NkUIID id) noexcept {
					focusId = id;
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void ClearHot() noexcept {
					hotId = NKUI_ID_NONE;
				}

				/**
				 * @brief À ÉCRIRE
				 */
				void ClearActive() noexcept {
					activeId = NKUI_ID_NONE;
				}

				// ============================================================
				// Tests de survol (hit testing)
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsHovered(NkRect r) const noexcept {
					return NkRectContains(r, input.mousePos);
				}

				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsHoveredCircle(NkVec2 c, float32 r) const noexcept {
					const float32 dx = input.mousePos.x - c.x;
					const float32 dy = input.mousePos.y - c.y;
					return dx * dx + dy * dy <= r * r;
				}

				// ============================================================
				// Animations
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param target À ÉCRIRE
				 * @param speed À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				float32 Animate(NkUIID id, float32 target, float32 speed = 8.f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param target À ÉCRIRE
				 */
				void AnimateToward(NkUIID id, float32 target) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void StepAnimations() noexcept;

				// ============================================================
				// Pile de style
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param var À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void PushStyleColor(NkStyleVar var, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param var À ÉCRIRE
				 * @param val À ÉCRIRE
				 */
				void PushStyleVar(NkStyleVar var, float32 val) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param count À ÉCRIRE
				 */
				void PopStyle(int32 count = 1) noexcept;

				// ============================================================
				// Shape overrides
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param type À ÉCRIRE
				 * @param fn À ÉCRIRE
				 * @param ud À ÉCRIRE
				 */
				void SetShapeOverride(NkUIWidgetType type, NkUIShapeOverrideFn fn, const void *ud = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param type À ÉCRIRE
				 */
				void ClearShapeOverride(NkUIWidgetType type) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param type À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param state À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param val À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool CallShapeOverride(NkUIWidgetType type, NkRect rect, NkUIWidgetState state,
									   const char *label = nullptr, float32 val = 0.f) noexcept;

				// ============================================================
				// Helpers de layout
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param pos À ÉCRIRE
				 */
				void SetCursor(NkVec2 pos) noexcept {
					cursor = pos;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param size À ÉCRIRE
				 */
				void AdvanceCursor(NkVec2 size) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param offsetX À ÉCRIRE
				 * @param spacing À ÉCRIRE
				 */
				void SameLine(float32 offsetX = 0, float32 spacing = -1.f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void NewLine() noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param pixels À ÉCRIRE
				 */
				void Spacing(float32 pixels = -1.f) noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkVec2 GetCursor() const noexcept {
					return cursor;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkVec2 GetCursorStart() const noexcept {
					return cursorStart;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param button À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsMouseClicked(int32 button = 0) const noexcept {
					return button >= 0 && button < 5 && input.IsMouseClicked(button) && !mouseClickConsumed[button];
				}

				/**
				 * @brief À ÉCRIRE
				 * @param button À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsMouseReleased(int32 button = 0) const noexcept {
					return button >= 0 && button < 5 && input.IsMouseReleased(button) && !mouseReleaseConsumed[button];
				}

				/**
				 * @brief À ÉCRIRE
				 * @param button À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool ConsumeMouseClick(int32 button = 0) noexcept {
					if (!IsMouseClicked(button)) {
						return false;
					}
					mouseClickConsumed[button] = true;
					return true;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param button À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool ConsumeMouseRelease(int32 button = 0) noexcept {
					if (!IsMouseReleased(button)) {
						return false;
					}
					mouseReleaseConsumed[button] = true;
					return true;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param cursor_ À ÉCRIRE
				 */
				void SetMouseCursor(NkUIMouseCursor cursor_) noexcept {
					mouseCursor = cursor_;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkUIMouseCursor GetMouseCursor() const noexcept {
					return mouseCursor;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param font À ÉCRIRE
				 */
				void SetActiveFont(NkUIFont *font) noexcept {
					activeFont = font;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkUIFont *GetActiveFont() const noexcept {
					return activeFont;
				}

				// ============================================================
				// Thème
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param t À ÉCRIRE
				 */
				void SetTheme(const NkUITheme &t) noexcept {
					theme = t;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				const NkUITheme &GetTheme() const noexcept {
					return theme;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param path À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool LoadThemeJSON(const char *path) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param json À ÉCRIRE
				 * @param len À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool ParseThemeJSON(const char *json, usize len) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param path À ÉCRIRE
				 */
				void SaveThemeJSON(const char *path) const noexcept;

				// ============================================================
				// Accès aux couleurs/métriques (avec prise en compte de la pile de style)
				// ============================================================

				/**
				 * @brief À ÉCRIRE
				 * @param type À ÉCRIRE
				 * @param state À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkColor GetColor(NkUIWidgetType type, NkUIWidgetState state) const noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				float32 GetCornerRadius() const noexcept {
					return theme.metrics.cornerRadius;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				float32 GetItemHeight() const noexcept {
					return theme.metrics.itemHeight;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				float32 GetPaddingX() const noexcept {
					return theme.metrics.paddingX;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				float32 GetPaddingY() const noexcept {
					return theme.metrics.paddingY;
				}

				// Pointeur vers le WindowManager actif (défini par NkUIWindow::Begin)
				NkUIWindowManager *wm = nullptr;

			private:
				bool mInitialized = false; // Indique si le contexte a été initialisé
		};

	} // namespace nkui
} // namespace nkentseu