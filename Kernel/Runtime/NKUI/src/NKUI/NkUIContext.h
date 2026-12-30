/**
 * @file NkUIContext.h
 * @brief Contexte global NkUI : état de l'interface par frame.
 * @details @Design
 *          NkUIContext est l'objet central de NkUI. Contrairement à ImGui
 *          qui utilise un singleton global statique, NkUIContext est explicite
 *          et peut exister en plusieurs instances simultanées (utile pour les
 *          rendus offline en parallèle ou les contextes multi-fenêtres).
 *
 *          Contenu :
 *            - Hot ID  : widget sous le curseur (hover)
 *            - Active ID : widget en interaction (clic maintenu, drag, édition)
 *            - Focus ID : widget actif au clavier (tab order)
 *            - DrawList : la liste de dessin courante (une par fenêtre)
 *            - État des fenêtres et du docking
 *            - Thème courant
 *            - Pile de layouts
 *            - Pile de styles
 *            - Animations en cours
 *
 *          Cycle de vie par frame :
 *            ctx.BeginFrame(input, dt);
 *              // ... appels widgets ...
 *            ctx.EndFrame();
 *            renderer.Submit(ctx);
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUICONTEXT_H__
#define __NKENTSEU_NKUI_NKUICONTEXT_H__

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
		 * @fn NkHash
		 * @brief Empreinte FNV-1a sur 32 bits d'une chaîne : c'est ainsi qu'un libellé devient un NkUIID.
		 * @param str La chaîne, terminée par un zéro (non nulle).
		 * @param seed Graine du calcul (2166136261 par défaut ; NkUIContext::GetID y met la pile d'identifiants).
		 * @return L'empreinte, jamais 0 (un résultat nul devient 1, car 0 vaut NKUI_ID_NONE).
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
		 * @fn NkHashInt
		 * @brief Empreinte FNV-1a sur 32 bits d'un entier (ses quatre octets).
		 * @param v L'entier.
		 * @param seed Graine du calcul.
		 * @return L'empreinte, jamais 0.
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
		 * @fn NkHashPtr
		 * @brief Empreinte FNV-1a d'une adresse (ses 32 bits de poids faible).
		 * @param p L'adresse.
		 * @param seed Graine du calcul.
		 * @return L'empreinte, jamais 0.
		 */
		NKUI_INLINE NkUIID NkHashPtr(const void *p, NkUIID seed = 2166136261u) noexcept {
			return NkHashInt(static_cast<int32>(reinterpret_cast<usize>(p) & 0xFFFFFFFF), seed);
		}

		// ============================================================
		// Animation state machine
		// ============================================================

		// Structure d'une animation en cours
		/**
		 * @struct NkUIAnim
		 * @brief Une animation interne du contexte : identifiant du widget, valeur courante et cible (de 0 à 1),
		 *        vitesse de rapprochement par seconde.
		 */
		struct NkUIAnim {
				NkUIID id = 0;		  ///< Identifiant du widget animé
				float32 value = 0.f;  ///< Valeur courante [0,1]
				float32 target = 0.f; ///< Valeur cible [0,1]
				float32 speed = 8.f;  ///< Vitesse de transition (unités/seconde)
		};

		// Fonctions d'interpolation (easing)
		/**
		 * @fn NkEaseOut
		 * @brief Courbe quadratique en sortie : arrivée lente.
		 * @param t L'avancement, de 0 à 1.
		 * @return 1 - (1 - t)².
		 */
		NKUI_INLINE float32 NkEaseOut(float32 t) noexcept {
			return 1.f - (1.f - t) * (1.f - t);
		}

		/**
		 * @fn NkEaseInOut
		 * @brief Courbe quadratique en entrée et en sortie.
		 * @param t L'avancement, de 0 à 1.
		 * @return 2 t² avant la moitié, 1 - (2 - 2 t)² / 2 après.
		 */
		NKUI_INLINE float32 NkEaseInOut(float32 t) noexcept {
			return t < 0.5f ? 2 * t * t : 1 - (-2 * t + 2) * (-2 * t + 2) * 0.5f;
		}

		// ============================================================
		// ShapeOverride : callback pour dessiner un widget librement
		// ============================================================

		// Contexte passé au callback de surcharge de dessin
		/**
		 * @struct NkUIShapeOverrideCtx
		 * @brief Ce que reçoit une fonction qui redessine un widget à sa façon : liste de dessin, rectangle, état,
		 *        thème, userData, libellé (ou nullptr) et valeur de 0 à 1 (curseurs).
		 */
		struct NkUIShapeOverrideCtx {
				NkUIDrawList *dl;		///< Liste de dessin cible
				NkRect rect;			///< Rectangle du widget
				NkUIWidgetState state;	///< État du widget (hover, actif, etc.)
				const NkUITheme *theme; ///< Thème actuel
				const void *userData;	///< Données utilisateur associées
				const char *label;		///< Libellé (peut être nullptr)
				float32 value;			///< Valeur normalisée [0,1] pour les sliders
		};

		// Type du callback de surcharge de dessin
		/**
		 * @typedef NkUIShapeOverrideFn
		 * @brief Fonction qui remplace le dessin d'une famille de widgets ; elle reçoit un NkUIShapeOverrideCtx.
		 */
		using NkUIShapeOverrideFn = void (*)(NkUIShapeOverrideCtx &);

		// ============================================================
		// StyleVar push/pop
		// ============================================================

		// Énumération des variables de style modifiables
		/**
		 * @enum NkStyleVar
		 * @brief Les réglages du thème qu'on peut changer le temps de quelques widgets (PushStyleVar, PushStyleColor,
		 *        PopStyle) : espacement, marges, rayon, bordure, opacité, couleurs du bouton et du texte.
		 */
		enum class NkStyleVar : uint8 {
			NK_StyleVar_Item_Spacing, ///< espacement entre deux éléments
			NK_StyleVar_Padding_X, ///< marge intérieure horizontale
			NK_StyleVar_Padding_Y, ///< marge intérieure verticale
			NK_StyleVar_Corner_Radius, ///< rayon des coins
			NK_StyleVar_Border_Width, ///< épaisseur de la bordure
			NK_StyleVar_Alpha, ///< opacité générale
			NK_StyleVar_Button_Bg, ///< couleur de fond des boutons
			NK_StyleVar_Button_Text, ///< couleur du texte des boutons
			NK_StyleVar_Text_Color, ///< couleur du texte
			NK_StyleVar_Count ///< nombre de réglages (pas un réglage)
		};

		// Entrée de la pile de style
		/**
		 * @struct NkStyleVarEntry
		 * @brief Une entrée de la pile de style : le réglage changé et sa valeur d'avant.
		 */
		struct NkStyleVarEntry {
				NkStyleVar var{}; ///< Variable modifiée

				// Union nommée avec ctor explicite : certains clang (NDK OHOS/Harmony)
				// suppriment le ctor par defaut d'une union a initialiseur de membre
				// quand un membre (NkColor) a un ctor non trivial -> ctor explicite portable.
				/**
				 * @union NkStyleVarValue
				 * @brief La valeur d'avant d'un réglage : un nombre ou une couleur.
				 */
				union NkStyleVarValue {
						float32 f; ///< la valeur quand le réglage est un nombre
						NkColor col; ///< la valeur quand le réglage est une couleur

						/**
						 * @brief Met la valeur au nombre 0 ; écrit à la main, car certains compilateurs suppriment
						 *        celui d'une union qui contient une NkColor.
						 */
						NkStyleVarValue() : f(0.f) {
						}
				} prev; // Valeur précédente
		};

		// Curseur souris suggéré par NKUI (consommé par l'adaptateur plateforme)
		/**
		 * @enum NkUIMouseCursor
		 * @brief Le curseur de souris que NKUI suggère à la plateforme : flèche, saisie de texte, main, ou
		 *        redimensionnement dans l'une des quatre directions.
		 */
		enum class NkUIMouseCursor : uint8 {
			NK_UIMouseCursor_Arrow = 0, ///< flèche ordinaire
			NK_UIMouseCursor_Text_Input, ///< barre de saisie de texte
			NK_UIMouseCursor_Hand, ///< main (élément cliquable)
			NK_UIMouseCursor_Resize_Ns, ///< redimensionnement vertical
			NK_UIMouseCursor_Resize_We, ///< redimensionnement horizontal
			NK_UIMouseCursor_Resize_Nwse, ///< redimensionnement en diagonale, du nord-ouest au sud-est
			NK_UIMouseCursor_Resize_Nesw ///< redimensionnement en diagonale, du nord-est au sud-ouest
		};

		// ============================================================
		// NkUIContext : Contexte principal
		// ============================================================

		/**
		 * @struct NkUIContext
		 * @brief Le contexte de NKUI : entrées de l'image, thème, couches de dessin (fond, fenêtres, surgissants,
		 *        dessus), piles d'identifiants et de style, animations, curseur de mise en page et widget survolé,
		 *        actif ou focalisé. Un par interface ; tous les widgets le reçoivent.
		 */
		struct NKUI_API NkUIContext {
				// ── IDs ──────────────────────────────────────────────────────────────
				NkUIID hotId = NKUI_ID_NONE;		   ///< Widget survolé
				NkUIID activeId = NKUI_ID_NONE;		   ///< Widget actif (clic/drag)
				NkUIID focusId = NKUI_ID_NONE;		   ///< Widget focus clavier
				NkUIID lastId = NKUI_ID_NONE;		   ///< Dernier widget créé
				NkUIID currentWindowId = NKUI_ID_NONE; ///< Fenêtre en cours de construction

				NkUIFontManager fontManager; ///< Gestionnaire de polices (partagé)

				// ── Entrées ───────────────────────────────────────────────────────────
				NkUIInputState input;			   ///< État des entrées (souris, clavier)
				float32 time = 0.f;				   ///< Temps écoulé depuis le début (secondes)
				float32 dt = 0.016f;			   ///< Temps depuis la dernière frame
				uint64 frameNum = 0;			   ///< Numéro de frame
				bool wheelConsumed = false;		   ///< Roue de défilement vertical consommée ?
				bool wheelHConsumed = false;	   ///< Roue horizontale consommée ?
				bool mouseClickConsumed[5] = {};   ///< Clics consommés par un widget
				bool mouseReleaseConsumed[5] = {}; ///< Relâchements consommés
				/// @brief curseur demandé pour la souris
				NkUIMouseCursor mouseCursor = NkUIMouseCursor::NK_UIMouseCursor_Arrow;

				// ── Thème ────────────────────────────────────────────────────────────
				NkUITheme theme;		   ///< Thème visuel courant
				float32 globalAlpha = 1.f; ///< Alpha global (multiplicatif)

				// ── DrawLists ────────────────────────────────────────────────────────
				/** @brief Couche du fond, dessinée en premier. */
				static constexpr int32 LAYER_BG = 0;
				/** @brief Couche des fenêtres. */
				static constexpr int32 LAYER_WINDOWS = 1;
				/** @brief Couche des surgissants (listes déroulantes, menus). */
				static constexpr int32 LAYER_POPUPS = 2;
				/** @brief Couche du dessus (infobulles), dessinée en dernier. */
				static constexpr int32 LAYER_OVERLAY = 3;
				/** @brief Nombre de couches de dessin du contexte. */
				static constexpr int32 LAYER_COUNT = 4;
				NkUIDrawList layers[LAYER_COUNT]; ///< Une liste par couche
				NkUIDrawList *dl = nullptr;		  ///< Liste courante (pointe vers layers[x])

				// ── Viewport ─────────────────────────────────────────────────────────
				int32 viewW = 1280; ///< Largeur de la zone de dessin
				int32 viewH = 720;	///< Hauteur de la zone de dessin

				// ── Pile d'ID (pour les scopes ##label) ─────────────────────────────
				NkUIID idStack[64]; ///< Pile d'ID
				int32 idDepth = 0;	///< Profondeur de la pile

				// ── Pile de style ────────────────────────────────────────────────────
				NkStyleVarEntry styleStack[128]; ///< Pile des modifications de style
				int32 styleDepth = 0;			 ///< Profondeur de la pile

				// ── Animations ───────────────────────────────────────────────────────
				NkUIAnim anims[512]; ///< Animations en cours
				int32 numAnims = 0;	 ///< Nombre d'animations actives

				// ── Curseur de layout courant ───────────────────────────────────────
				NkVec2 cursor = {};		  ///< Position courante du curseur
				NkVec2 cursorStart = {};  ///< Début de ligne
				float32 lineHeight = 0.f; ///< Hauteur de la ligne courante
				bool sameLine = false;	  ///< Indique si on est sur la même ligne

				// ── Shape overrides ──────────────────────────────────────────────────
				/// @brief fonctions de dessin qui remplacent la forme d'origine, une par genre de widget
				NkUIShapeOverrideFn overrides[static_cast<int32>(NkUIWidgetType::NK_UIWidgetType_Count)] = {};
				/// @brief donnée de l'appelant rendue à chaque fonction de remplacement
				const void *overrideUD[static_cast<int32>(NkUIWidgetType::NK_UIWidgetType_Count)] = {};
				NkUIFont *activeFont = nullptr; ///< Police active

				// ============================================================
				// Cycle de vie
				// ============================================================

				// Initialise le contexte avec la taille du viewport et la configuration des polices
				/**
				 * @fn Init
				 * @brief Prépare le contexte : polices, thème par défaut, quatre couches de dessin ; sans effet s'il
				 *        est déjà prêt.
				 * @param viewportW Largeur de la zone de dessin, en pixels.
				 * @param viewportH Hauteur de la zone de dessin, en pixels.
				 * @param fontConfig Réglages des polices (voir NkUIFontConfig).
				 * @return Vrai si le contexte est prêt ; faux si les polices ou les listes de dessin échouent.
				 */
				bool Init(int32 viewportW = 1280, int32 viewportH = 720,
						  const NkUIFontConfig &fontConfig = {}) noexcept;

				// Détruit le contexte et libère les ressources
				/**
				 * @fn Destroy
				 * @brief Libère les couches de dessin et les polices.
				 */
				void Destroy() noexcept;

				// Appeler au début de chaque frame avec l'état input actuel
				/**
				 * @fn BeginFrame
				 * @brief Ouvre l'image : copie input, remet à zéro les consommations de clics et de molette, vide les
				 *        couches, efface le survol, replace le curseur et avance ses animations.
				 * @param input Les entrées de l'image, copiées.
				 * @param dt_ Durée de l'image en secondes (ajoutée à time).
				 */
				void BeginFrame(const NkUIInputState &input, float32 dt_) noexcept;

				// Appeler à la fin de chaque frame : finalise les DrawLists
				/**
				 * @fn EndFrame
				 * @brief Ferme l'image : sans bouton gauche tenu, plus aucun widget n'est actif.
				 */
				void EndFrame() noexcept;

				// ============================================================
				// Gestion des IDs
				// ============================================================

				/**
				 * @fn GetID
				 * @brief Identifiant d'un libellé dans la portée courante (pile PushID et fenêtre courante).
				 * @param str Le libellé.
				 * @return L'identifiant, jamais NKUI_ID_NONE.
				 */
				NkUIID GetID(const char *str) const noexcept;
				/**
				 * @fn GetID
				 * @brief Identifiant d'un entier dans la portée courante.
				 * @param n L'entier (un indice de boucle, par exemple).
				 * @return L'identifiant.
				 */
				NkUIID GetID(int32 n) const noexcept;
				/**
				 * @fn GetID
				 * @brief Identifiant d'une adresse dans la portée courante.
				 * @param ptr L'adresse.
				 * @return L'identifiant.
				 */
				NkUIID GetID(const void *ptr) const noexcept;
				/**
				 * @fn PushID
				 * @brief Ouvre une portée d'identifiants : deux widgets de même libellé dans deux portées ont des
				 *        identifiants différents.
				 * @param str Le libellé de la portée (64 portées imbriquées au plus ; au-delà, l'appel est ignoré).
				 */
				void PushID(const char *str) noexcept;
				/**
				 * @fn PushID
				 * @brief Ouvre une portée d'identifiants depuis un entier.
				 * @param n L'entier (un indice de boucle, par exemple).
				 */
				void PushID(int32 n) noexcept;
				/**
				 * @fn PopID
				 * @brief Ferme la dernière portée ouverte par PushID.
				 */
				void PopID() noexcept;

				// ============================================================
				// États des widgets
				// ============================================================

				/**
				 * @fn IsHot
				 * @brief Dit si un widget est survolé.
				 * @param id Identifiant du widget.
				 * @return Vrai si c'est hotId.
				 */
				bool IsHot(NkUIID id) const noexcept {
					return hotId == id;
				}

				/**
				 * @fn IsActive
				 * @brief Dit si un widget est actif (cliqué ou glissé).
				 * @param id Identifiant du widget.
				 * @return Vrai si c'est activeId.
				 */
				bool IsActive(NkUIID id) const noexcept {
					return activeId == id;
				}

				/**
				 * @fn IsFocused
				 * @brief Dit si un widget a le focus clavier.
				 * @param id Identifiant du widget.
				 * @return Vrai si c'est focusId.
				 */
				bool IsFocused(NkUIID id) const noexcept {
					return focusId == id;
				}

				/**
				 * @fn SetHot
				 * @brief Marque un widget comme survolé.
				 * @param id Identifiant du widget.
				 */
				void SetHot(NkUIID id) noexcept {
					hotId = id;
				}

				/**
				 * @fn SetActive
				 * @brief Marque un widget comme actif.
				 * @param id Identifiant du widget.
				 */
				void SetActive(NkUIID id) noexcept {
					activeId = id;
				}

				/**
				 * @fn SetFocus
				 * @brief Donne le focus clavier à un widget.
				 * @param id Identifiant du widget.
				 */
				void SetFocus(NkUIID id) noexcept {
					focusId = id;
				}

				/**
				 * @fn ClearHot
				 * @brief Efface le widget survolé.
				 */
				void ClearHot() noexcept {
					hotId = NKUI_ID_NONE;
				}

				/**
				 * @fn ClearActive
				 * @brief Efface le widget actif.
				 */
				void ClearActive() noexcept {
					activeId = NKUI_ID_NONE;
				}

				// ============================================================
				// Tests de survol (hit testing)
				// ============================================================

				/**
				 * @fn IsHovered
				 * @brief Dit si la souris est dans un rectangle.
				 * @param r Le rectangle, en pixels.
				 * @return Vrai si la souris est dedans (bord droit et bas exclus).
				 */
				bool IsHovered(NkRect r) const noexcept {
					return NkRectContains(r, input.mousePos);
				}

				/**
				 * @fn IsHoveredCircle
				 * @brief Dit si la souris est dans un disque.
				 * @param c Centre du disque, en pixels.
				 * @param r Rayon en pixels.
				 * @return Vrai si la souris est dans le disque, bord compris.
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
				 * @fn Animate
				 * @brief Fait tendre une valeur vers une cible, en douceur, d'image en image.
				 * @param id Identifiant de l'animation (512 au plus).
				 * @param target La cible, de 0 à 1.
				 * @param speed Vitesse de rapprochement par seconde.
				 * @return La valeur courante ; la cible tout de suite si les animations du thème sont coupées ou à la
				 *         création.
				 */
				float32 Animate(NkUIID id, float32 target, float32 speed = 8.f) noexcept;
				/**
				 * @fn AnimateToward
				 * @brief Fait tendre une animation vers une cible, comme Animate, sans rendre sa valeur et sans changer
				 *        la vitesse d'une animation qui existe ; une animation inconnue est créée comme par Animate.
				 * @param id Identifiant de l'animation.
				 * @param target La cible, de 0 à 1.
				 */
				void AnimateToward(NkUIID id, float32 target) noexcept;
				/**
				 * @fn StepAnimations
				 * @brief Avance toutes les animations d'un pas de dt (appelée par BeginFrame).
				 */
				void StepAnimations() noexcept;

				// ============================================================
				// Pile de style
				// ============================================================

				/**
				 * @fn PushStyleColor
				 * @brief Change une couleur du thème jusqu'au PopStyle correspondant.
				 * @param var La couleur à changer (NK_StyleVar_Button_Bg, NK_StyleVar_Button_Text ou
				 * NK_StyleVar_Text_Color).
				 * @param col La nouvelle couleur.
				 */
				void PushStyleColor(NkStyleVar var, NkColor col) noexcept;
				/**
				 * @fn PushStyleVar
				 * @brief Change une mesure du thème jusqu'au PopStyle correspondant (128 changements empilés au plus).
				 * @param var La mesure à changer (espacement, marges, rayon, bordure, opacité).
				 * @param val La nouvelle valeur.
				 */
				void PushStyleVar(NkStyleVar var, float32 val) noexcept;
				/**
				 * @fn PopStyle
				 * @brief Rend les valeurs d'avant aux derniers changements de style.
				 * @param count Nombre de changements à défaire.
				 */
				void PopStyle(int32 count = 1) noexcept;

				// ============================================================
				// Shape overrides
				// ============================================================

				/**
				 * @fn SetShapeOverride
				 * @brief Remplace le dessin d'une famille de widgets par une fonction de l'application.
				 * @param type La famille (NK_UIWidgetType_None et NK_UIWidgetType_Count sont ignorés).
				 * @param fn La fonction de dessin, ou nullptr pour revenir au dessin par défaut.
				 * @param ud Donnée passée telle quelle à fn.
				 */
				void SetShapeOverride(NkUIWidgetType type, NkUIShapeOverrideFn fn, const void *ud = nullptr) noexcept;
				/**
				 * @fn ClearShapeOverride
				 * @brief Rend le dessin par défaut à une famille de widgets.
				 * @param type La famille.
				 */
				void ClearShapeOverride(NkUIWidgetType type) noexcept;
				/**
				 * @fn CallShapeOverride
				 * @brief Appelle la fonction de dessin posée pour une famille, s'il y en a une.
				 * @param type La famille.
				 * @param rect Le rectangle du widget.
				 * @param state L'état du widget.
				 * @param label Le libellé, ou nullptr.
				 * @param val La valeur de 0 à 1 (curseurs).
				 * @return Vrai si une fonction a dessiné le widget (le dessin par défaut est alors sauté) ; faux sinon.
				 */
				bool CallShapeOverride(NkUIWidgetType type, NkRect rect, NkUIWidgetState state,
									   const char *label = nullptr, float32 val = 0.f) noexcept;

				// ============================================================
				// Helpers de layout
				// ============================================================

				/**
				 * @fn SetCursor
				 * @brief Place le curseur de mise en page.
				 * @param pos La position, en pixels.
				 */
				void SetCursor(NkVec2 pos) noexcept {
					cursor = pos;
				}

				/**
				 * @fn AdvanceCursor
				 * @brief Avance le curseur après un widget : à droite après SameLine, sinon à la ligne suivante.
				 * @param size La taille du widget placé, en pixels.
				 */
				void AdvanceCursor(NkVec2 size) noexcept;
				/**
				 * @fn SameLine
				 * @brief Place le prochain widget sur la même ligne que le précédent.
				 * @param offsetX Si positif, abscisse depuis le début de la ligne ; sinon le widget suit le précédent.
				 * @param spacing Écart en pixels ; négatif prend l'espacement du thème.
				 */
				void SameLine(float32 offsetX = 0, float32 spacing = -1.f) noexcept;
				/**
				 * @fn NewLine
				 * @brief Passe à la ligne suivante.
				 */
				void NewLine() noexcept;
				/**
				 * @fn Spacing
				 * @brief Ajoute un espace vertical.
				 * @param pixels Hauteur en pixels ; 0 ou négatif prend l'espacement du thème.
				 */
				void Spacing(float32 pixels = -1.f) noexcept;

				/**
				 * @fn GetCursor
				 * @brief Position du curseur de mise en page.
				 * @return La position en pixels.
				 */
				NkVec2 GetCursor() const noexcept {
					return cursor;
				}

				/**
				 * @fn GetCursorStart
				 * @brief Début de la ligne courante.
				 * @return La position en pixels où revient le curseur à chaque ligne.
				 */
				NkVec2 GetCursorStart() const noexcept {
					return cursorStart;
				}

				/**
				 * @fn IsMouseClicked
				 * @brief Dit si un bouton a été cliqué dans l'image et pas encore pris par un widget.
				 * @param button Indice du bouton (0 = gauche).
				 * @return Vrai si le clic est là et libre.
				 */
				bool IsMouseClicked(int32 button = 0) const noexcept {
					return button >= 0 && button < 5 && input.IsMouseClicked(button) && !mouseClickConsumed[button];
				}

				/**
				 * @fn IsMouseReleased
				 * @brief Dit si un bouton a été relâché dans l'image et pas encore pris par un widget.
				 * @param button Indice du bouton (0 = gauche).
				 * @return Vrai si le relâchement est là et libre.
				 */
				bool IsMouseReleased(int32 button = 0) const noexcept {
					return button >= 0 && button < 5 && input.IsMouseReleased(button) && !mouseReleaseConsumed[button];
				}

				/**
				 * @fn ConsumeMouseClick
				 * @brief Prend un clic pour un widget : les widgets suivants ne le voient plus.
				 * @param button Indice du bouton (0 = gauche).
				 * @return Vrai si le clic était libre et vient d'être pris.
				 */
				bool ConsumeMouseClick(int32 button = 0) noexcept {
					if (!IsMouseClicked(button)) {
						return false;
					}
					mouseClickConsumed[button] = true;
					return true;
				}

				/**
				 * @fn ConsumeMouseRelease
				 * @brief Prend un relâchement pour un widget.
				 * @param button Indice du bouton (0 = gauche).
				 * @return Vrai si le relâchement était libre et vient d'être pris.
				 */
				bool ConsumeMouseRelease(int32 button = 0) noexcept {
					if (!IsMouseReleased(button)) {
						return false;
					}
					mouseReleaseConsumed[button] = true;
					return true;
				}

				/**
				 * @fn SetMouseCursor
				 * @brief Suggère un curseur de souris pour l'image.
				 * @param cursor_ Le curseur.
				 */
				void SetMouseCursor(NkUIMouseCursor cursor_) noexcept {
					mouseCursor = cursor_;
				}

				/**
				 * @fn GetMouseCursor
				 * @brief Le curseur de souris suggéré.
				 * @return Le curseur à montrer par la plateforme.
				 */
				NkUIMouseCursor GetMouseCursor() const noexcept {
					return mouseCursor;
				}

				/**
				 * @fn SetActiveFont
				 * @brief Choisit la police des widgets.
				 * @param font La police, non possédée par le contexte ; nullptr : aucune police choisie.
				 */
				void SetActiveFont(NkUIFont *font) noexcept {
					activeFont = font;
				}

				/**
				 * @fn GetActiveFont
				 * @brief La police choisie par SetActiveFont.
				 * @return La police, ou nullptr.
				 */
				NkUIFont *GetActiveFont() const noexcept {
					return activeFont;
				}

				// ============================================================
				// Thème
				// ============================================================

				/**
				 * @fn SetTheme
				 * @brief Remplace le thème.
				 * @param t Le thème, copié.
				 */
				void SetTheme(const NkUITheme &t) noexcept {
					theme = t;
				}

				/**
				 * @fn GetTheme
				 * @brief Le thème courant.
				 * @return Une référence au thème du contexte.
				 */
				const NkUITheme &GetTheme() const noexcept {
					return theme;
				}

				/**
				 * @fn LoadThemeJSON
				 * @brief Lit un thème JSON dans un fichier et l'applique.
				 * @param path Chemin du fichier.
				 * @return Vrai si le fichier est lu et compris ; faux s'il manque ou est vide.
				 */
				bool LoadThemeJSON(const char *path) noexcept;
				/**
				 * @fn ParseThemeJSON
				 * @brief Applique un thème JSON en mémoire (lecture des clés connues ; les autres sont ignorées).
				 * @param json Le texte JSON.
				 * @param len Sa longueur en octets.
				 * @return Vrai si le texte contient un objet JSON ; faux sinon.
				 */
				bool ParseThemeJSON(const char *json, usize len) noexcept;
				/**
				 * @fn SaveThemeJSON
				 * @brief Écrit le thème courant en JSON (nom, mode sombre, animations, couleurs, mesures) ; un échec
				 *        d'ouverture est muet.
				 * @param path Chemin du fichier, écrasé s'il existe.
				 */
				void SaveThemeJSON(const char *path) const noexcept;

				// ============================================================
				// Accès aux couleurs/métriques (avec prise en compte de la pile de style)
				// ============================================================

				/**
				 * @fn GetColor
				 * @brief La couleur du thème pour un widget dans un état.
				 * @param type La famille du widget.
				 * @param state Son état (désactivé, actif, survolé...).
				 * @return La couleur à employer.
				 */
				NkColor GetColor(NkUIWidgetType type, NkUIWidgetState state) const noexcept;

				/**
				 * @fn GetCornerRadius
				 * @brief Rayon des coins du thème.
				 * @return theme.metrics.cornerRadius, en pixels.
				 */
				float32 GetCornerRadius() const noexcept {
					return theme.metrics.cornerRadius;
				}

				/**
				 * @fn GetItemHeight
				 * @brief Hauteur d'un widget du thème.
				 * @return theme.metrics.itemHeight, en pixels.
				 */
				float32 GetItemHeight() const noexcept {
					return theme.metrics.itemHeight;
				}

				/**
				 * @fn GetPaddingX
				 * @brief Marge intérieure horizontale du thème.
				 * @return theme.metrics.paddingX, en pixels.
				 */
				float32 GetPaddingX() const noexcept {
					return theme.metrics.paddingX;
				}

				/**
				 * @fn GetPaddingY
				 * @brief Marge intérieure verticale du thème.
				 * @return theme.metrics.paddingY, en pixels.
				 */
				float32 GetPaddingY() const noexcept {
					return theme.metrics.paddingY;
				}

				/// @brief Pointeur vers le WindowManager actif (défini par NkUIWindow::Begin)
				NkUIWindowManager *wm = nullptr;

			private:
				bool mInitialized = false; // Indique si le contexte a été initialisé
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUICONTEXT_H__
