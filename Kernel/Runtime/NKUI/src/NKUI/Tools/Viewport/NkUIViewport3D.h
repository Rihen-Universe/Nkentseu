/**
 * @file NkUIViewport3D.h
 * @brief Viewport 3D complet en mode immédiat : barre d'outils, vue 3D avec grille et gizmo, liste des objets,
 *        détails et barre d'état.
 * @ingroup NKUI
 * @note Les zones et les commandes au clavier et à la souris, et l'ancien commentaire :
 *       Docs/site/fr/nkentseu/manuel/runtime/nkui-viewport-3d.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIVIEWPORT3D_H__
#define __NKENTSEU_NKUI_NKUIVIEWPORT3D_H__

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/Tools/Gizmo/NkUIGizmo.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {

		// =====================================================================
		//  Types de projection caméra
		// =====================================================================

		/**
		 * @enum NkVP3DCameraMode
		 * @brief Le mode de la caméra du viewport : perspective, ou l'une des six vues orthographiques (face, dos,
		 *        gauche, droite, dessus, dessous).
		 */
		enum class NkVP3DCameraMode : uint8 {
			NK_VP3DCameraMode_Perspective = 0, ///< vue en perspective
			NK_VP3DCameraMode_Ortho_Front, ///< vue orthographique de face
			NK_VP3DCameraMode_Ortho_Back, ///< vue orthographique de dos
			NK_VP3DCameraMode_Ortho_Left, ///< vue orthographique de gauche
			NK_VP3DCameraMode_Ortho_Right, ///< vue orthographique de droite
			NK_VP3DCameraMode_Ortho_Top, ///< vue orthographique de dessus
			NK_VP3DCameraMode_Ortho_Bottom, ///< vue orthographique de dessous
		};

		// =====================================================================
		//  Type de shading/rendu wireframe
		// =====================================================================

		/**
		 * @enum NkVP3DShadingMode
		 * @brief Le mode d'affichage des objets : fil de fer, plein éclairé, ou plein sans éclairage.
		 */
		enum class NkVP3DShadingMode : uint8 {
			NK_VP3DShadingMode_Wireframe = 0, ///< fil de fer
			NK_VP3DShadingMode_Solid, ///< faces pleines
			NK_VP3DShadingMode_Unlit, ///< faces sans éclairage
		};

		// =====================================================================
		//  Type d'objet dans la scène
		// =====================================================================

		/**
		 * @enum NkVP3DObjectShape
		 * @brief La forme d'un objet de la scène de démonstration : primitives (cube, sphère, cylindre, plan, cône,
		 *        tore), lumières, caméra ou objet vide.
		 */
		enum class NkVP3DObjectShape : uint8 {
			NK_VP3DObjectShape_Cube = 0, ///< cube
			NK_VP3DObjectShape_Sphere, ///< sphère
			NK_VP3DObjectShape_Cylinder, ///< cylindre
			NK_VP3DObjectShape_Plane, ///< plan
			NK_VP3DObjectShape_Cone, ///< cône
			NK_VP3DObjectShape_Torus, ///< tore
			NK_VP3DObjectShape_Light_Point, ///< lampe ponctuelle
			NK_VP3DObjectShape_Light_Dir, ///< lampe directionnelle
			NK_VP3DObjectShape_Camera, ///< caméra
			NK_VP3DObjectShape_Empty, ///< objet vide (repère seul)
		};

		// =====================================================================
		//  Objet 3D de la scène
		// =====================================================================

		/**
		 * @struct NkVP3DObject
		 * @brief Un objet de la scène : nom (63 caractères au plus), forme, transformation, état de son gizmo,
		 *        couleurs, visibilité, verrou, sélection, et la transformation d'avant pour l'annulation.
		 */
		struct NkVP3DObject {
				char name[64] = {}; ///< nom de l'objet
				NkVP3DObjectShape shape = NkVP3DObjectShape::NK_VP3DObjectShape_Cube; ///< forme dessinée
				NkUIGizmoTransform transform = {}; ///< position, rotation et échelle
				NkUIGizmoState gizmoState = {}; ///< état du gizmo de cet objet
				NkColor color = {180, 180, 180, 255}; ///< couleur des faces
				NkColor wireColor = {200, 200, 200, 255}; ///< couleur du fil de fer
				bool visible = true; ///< l'objet est dessiné
				bool locked = false; ///< l'objet est verrouillé
				bool selected = false; ///< l'objet est sélectionné

				/// @brief Pour la restauration undo
				NkUIGizmoTransform prevTransform = {};
		};

		// =====================================================================
		//  Caméra de la scène
		// =====================================================================

		/**
		 * @struct NkVP3DCamera
		 * @brief La caméra en orbite : lacet et tangage en degrés, distance au pivot, pivot, champ de vision en degrés,
		 *        zoom orthographique, mode.
		 */
		struct NkVP3DCamera {
				float32 yaw = 35.f; ///< lacet, en degrés
				float32 pitch = 25.f; ///< tangage, en degrés
				float32 distance = 10.f; ///< distance du pivot (orbite)
				float32 pivotX = 0.f; ///< abscisse du pivot
				float32 pivotY = 0.f; ///< ordonnée du pivot
				float32 pivotZ = 0.f; ///< cote du pivot
				float32 fovDeg = 60.f; ///< champ de vision, en degrés
				float32 orthoZoom = 1.f; ///< zoom en mode orthographique
				/// @brief perspective ou vue orthographique
				NkVP3DCameraMode mode = NkVP3DCameraMode::NK_VP3DCameraMode_Perspective;
		};

		// =====================================================================
		//  Configuration du viewport
		// =====================================================================

		/**
		 * @struct NkVP3DConfig
		 * @brief Les réglages du viewport : tailles des panneaux en pixels, grille, surcouches affichées, sensibilités
		 *        de navigation, couleurs, pas d'aimantation (translation, rotation en degrés, échelle).
		 */
		struct NkVP3DConfig {
				// Dimensions panneaux
				float32 outlinerW = 220.f; ///< largeur panneau droit
				float32 toolbarH = 34.f;   ///< hauteur toolbar
				float32 statusBarH = 22.f; ///< hauteur barre de statut

				/// @brief Grille
				NkUIGridConfig grid = {};

				// Overlays
				bool showStats = true;			 ///< FPS, draw calls, etc.
				bool showOrientationCube = true; ///< cube d'orientation (coin sup-droit)
				bool showCameraInfo = true;		 ///< info caméra en overlay
				bool showMiniAxes = true;		 ///< mini axes XYZ en bas-gauche
				bool showSelectionInfo = true;	 ///< info sélection en overlay
				bool showGrid = true; ///< montre la grille

				/// @brief Navigation
				float32 orbitSensitivity = 0.5f;
				float32 panSensitivity = 0.014f; ///< sensibilité du déplacement latéral
				float32 zoomSensitivity = 1.2f; ///< sensibilité du zoom
				float32 focusPaddingFactor = 2.5f; ///< marge autour de l'objet cadré

				/// @brief Apparence
				NkColor bgColor = {25, 25, 28, 255};
				NkColor bgGradTop = {20, 22, 30, 255}; ///< haut du dégradé de fond
				NkColor bgGradBot = {14, 16, 22, 255}; ///< bas du dégradé de fond
				NkColor selectionColor = {255, 140, 0, 200}; ///< orange de sélection
				NkColor accentColor = {0, 122, 204, 255};	 ///< bleu d'accent

				/// @brief Snap
				float32 snapTranslate = 0.25f;
				float32 snapRotate = 15.f; ///< pas d'aimantation en rotation, en degrés
				float32 snapScale = 0.1f; ///< pas d'aimantation en échelle
		};

		// =====================================================================
		//  État runtime du viewport
		// =====================================================================

		/**
		 * @struct NkVP3DState
		 * @brief L'état du viewport d'une image à l'autre : objets (MAX_OBJECTS, 64, au plus), sélection, caméra,
		 *        navigation, gizmo, annulation à un niveau, images par seconde, animation de cadrage. Il appartient
		 *        à l'appelant.
		 */
		struct NkVP3DState {
				/** @brief Nombre maximal d'objets de la scène. */
				static constexpr int32 MAX_OBJECTS = 64;

				/// @brief Objets de la scène
				NkVP3DObject objects[MAX_OBJECTS] = {};
				int32 numObjects = 0; ///< nombre d'objets de la scène

				/// @brief Sélection multi
				int32 selectedIdx[MAX_OBJECTS] = {};
				int32 numSelected = 0; ///< nombre d'objets sélectionnés

				/// @brief Caméra
				NkVP3DCamera camera = {};

				/// @brief Navigation en cours
				bool orbiting = false;
				bool panning = false; ///< déplacement latéral en cours
				NkVec2 navStart = {}; ///< point de départ de la navigation

				/// @brief Mode gizmo
				NkUIGizmoConfig gizmoCfg = {};

				/// @brief UI state
				bool snapEnabled = false;
				/// @brief mode d'affichage des faces
				NkVP3DShadingMode shadingMode = NkVP3DShadingMode::NK_VP3DShadingMode_Wireframe;

				/// @brief Undo (1 niveau)
				bool hasUndo = false;
				int32 undoIdx = -1; ///< indice de l'objet à restaurer ; -1 : aucun
				NkUIGizmoTransform undoTransform = {}; ///< transformation d'avant, pour l'annulation

				/// @brief Overlays
				float32 fps = 0.f;
				float32 fpsAccum = 0.f; ///< temps cumulé pour le compte des images
				int32 fpsFrames = 0; ///< images comptées depuis le dernier calcul

				/// @brief Hover pour l'outliner
				int32 outlinerHovered = -1;

				/// @brief Pour l'animation focus
				bool focusAnimating = false;
				float32 focusT = 0.f; ///< avancement de l'animation de cadrage
				NkVP3DCamera focusFrom = {}; ///< caméra au départ de l'animation
				NkVP3DCamera focusTo = {}; ///< caméra à l'arrivée de l'animation
		};

		// =====================================================================
		//  Résultat du viewport (événements)
		// =====================================================================

		/**
		 * @enum NkVP3DEvent
		 * @brief L'événement rendu par NkUIViewport3D::Draw : rien, objet sélectionné, désélectionné, transformé,
		 *        supprimé, ou caméra déplacée.
		 */
		enum class NkVP3DEvent : uint8 {
			NK_VP3DEvent_None = 0, ///< rien ne s'est passé
			NK_VP3DEvent_Object_Selected, ///< un objet a été sélectionné
			NK_VP3DEvent_Object_Deselected, ///< un objet a été désélectionné
			NK_VP3DEvent_Object_Transformed, ///< un objet a été transformé
			NK_VP3DEvent_Object_Deleted, ///< un objet a été supprimé
			NK_VP3DEvent_Camera_Moved, ///< la caméra a bougé
		};

		/**
		 * @struct NkVP3DResult
		 * @brief Ce que rend NkUIViewport3D::Draw : l'événement de l'image, l'indice de l'objet concerné (-1 sinon) et
		 *        sa nouvelle transformation.
		 */
		struct NkVP3DResult {
				NkVP3DEvent event = NkVP3DEvent::NK_VP3DEvent_None; ///< événement de l'image
				int32 objIdx = -1; ///< indice de l'objet concerné ; -1 : aucun
				NkUIGizmoTransform newTransform = {}; ///< transformation après la manipulation
		};

		// =====================================================================
		//  NkUIViewport3D : le widget complet
		// =====================================================================

		/**
		 * @struct NkUIViewport3D
		 * @brief Le viewport 3D complet en mode immédiat : barre d'outils, vue 3D avec grille et gizmo, liste des
		 *        objets, panneau de détails et barre d'état. Ses fonctions sont statiques ; l'état vit dans
		 *        NkVP3DState.
		 */
		struct NKUI_API NkUIViewport3D {
				/**
				 * @fn Draw
				 * @brief Dessine le viewport complet dans rect.
				 * @param ctx Le contexte de l'image (entrées, identifiants actifs).
				 * @param dl La liste de dessin où peindre.
				 * @param font La police des textes.
				 * @param id Identifiant du widget (stable d'une image à l'autre).
				 * @param rect Le rectangle occupé, en pixels.
				 * @param cfg Les réglages (lus, et changés par la barre d'outils).
				 * @param state L'état de la scène, mis à jour par la navigation, la sélection et le gizmo.
				 * @param dt Durée de l'image en secondes (animations, images par seconde).
				 * @return L'événement de la vue 3D pendant cette image, ou NK_VP3DEvent_None.
				 */
				static NkVP3DResult Draw(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id, NkRect rect,
										 NkVP3DConfig &cfg, NkVP3DState &state, float32 dt) noexcept;

				/**
				 * @fn AddObject
				 * @brief Ajoute un objet à la scène.
				 * @param state L'état qui reçoit l'objet.
				 * @param name Nom de l'objet, copié (63 caractères au plus).
				 * @param shape La forme de l'objet.
				 * @param color Couleur de l'objet, et de son fil de fer.
				 * @return L'indice du nouvel objet (position à l'origine, échelle 1), ou -1 si les MAX_OBJECTS objets
				 *         sont pris.
				 */
				static int32 AddObject(NkVP3DState &state, const char *name, NkVP3DObjectShape shape,
									   NkColor color = {180, 180, 180, 255}) noexcept;

				/**
				 * @fn FocusSelected
				 * @brief Cadre la caméra sur le centre des objets sélectionnés ; sans sélection, elle revient sur
				 *        l'origine, à 10 unités.
				 * @param state L'état dont la caméra est déplacée.
				 * @param cfg Les réglages (focusPaddingFactor règle la distance).
				 */
				static void FocusSelected(NkVP3DState &state, const NkVP3DConfig &cfg) noexcept;

				/**
				 * @fn SetupDemoScene
				 * @brief Initialise l'état avec des objets de démonstration.
				 * @param state L'état à remettre à zéro puis à remplir (caméra par défaut et quelques objets).
				 */
				static void SetupDemoScene(NkVP3DState &state) noexcept;

			private:
				// Sous-zones
				struct Layout {
						NkRect toolbar;
						NkRect viewport3D;
						NkRect outliner;
						NkRect details;
						NkRect statusBar;
				};

				static Layout ComputeLayout(NkRect r, const NkVP3DConfig &cfg) noexcept;

				// Projection
				struct ProjectCtx {
						NkVec2 center;
						float32 scale;
						float32 camZ;
						float32 yawR;
						float32 pitchR;
						bool isPerspective;
						float32 orthoZoom;
						bool ProjectDir = true;
						NkVP3DCameraMode cameraMode;
				};

				static ProjectCtx MakeProjectCtx(const NkVP3DCamera &cam, NkRect viewport) noexcept;
				static NkVec2 Project(const ProjectCtx &pc, float32 wx, float32 wy, float32 wz) noexcept;
				static NkVec2 ProjectDir(const ProjectCtx &pc, float32 dx, float32 dy, float32 dz) noexcept;

				// Rendu des sous-zones
				static void DrawToolbar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect r, NkVP3DConfig &cfg,
										NkVP3DState &state) noexcept;

				static NkVP3DResult DrawViewport(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
												 NkRect r, NkVP3DConfig &cfg, NkVP3DState &state, float32 dt) noexcept;

				static void DrawOutliner(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect r,
										 NkVP3DConfig &cfg, NkVP3DState &state) noexcept;

				static void DrawDetails(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect r, NkVP3DConfig &cfg,
										NkVP3DState &state) noexcept;

				static void DrawStatusBar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect r,
										  const NkVP3DConfig &cfg, const NkVP3DState &state) noexcept;

				// Overlays dans le viewport
				static void DrawGrid(NkUIDrawList &dl, NkRect r, const NkVP3DConfig &cfg, const NkVP3DState &state,
									 const ProjectCtx &pc) noexcept;

				static void DrawObjects(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect r, NkVP3DConfig &cfg,
										NkVP3DState &state, const ProjectCtx &pc, bool leftClick,
										NkVP3DResult &result) noexcept;

				static void DrawObjectShape(NkUIDrawList &dl, NkRect viewport, const NkVP3DObject &obj,
											const ProjectCtx &pc, bool selected, bool hovered, const NkVP3DConfig &cfg,
											NkVP3DShadingMode shading) noexcept;

				static void DrawGizmo(NkUIContext &ctx, NkUIDrawList &dl, NkRect r, NkVP3DConfig &cfg,
									  NkVP3DState &state, const ProjectCtx &pc, NkVP3DResult &result) noexcept;

				static void DrawOrientationCube(NkUIDrawList &dl, NkUIFont &font, NkRect viewport,
												const NkVP3DCamera &cam) noexcept;

				static void DrawMiniAxes(NkUIDrawList &dl, NkRect viewport, const ProjectCtx &pc) noexcept;

				static void DrawStats(NkUIDrawList &dl, NkUIFont &font, NkRect viewport,
									  const NkVP3DState &state) noexcept;

				static void DrawNavigationHelp(NkUIDrawList &dl, NkUIFont &font, NkRect viewport) noexcept;

				static void DrawSelectionOverlay(NkUIDrawList &dl, NkUIFont &font, NkRect viewport,
												 const NkVP3DState &state, const ProjectCtx &pc) noexcept;

				// Navigation caméra
				static void HandleNavigation(NkUIContext &ctx, NkRect r, NkVP3DConfig &cfg, NkVP3DState &state,
											 bool gizmoActive, float32 dt) noexcept;

				static void HandleKeyboardShortcuts(NkUIContext &ctx, NkVP3DConfig &cfg, NkVP3DState &state,
													NkRect viewport) noexcept;

				// Helpers objets
				static const char *ShapeName(NkVP3DObjectShape s) noexcept;
				static void DrawShapeIcon(NkUIDrawList &dl, NkRect r, NkVP3DObjectShape s, NkColor col) noexcept;

				// Helpers dessin 3D
				static void DrawCube(NkUIDrawList &dl, NkRect clip, const ProjectCtx &pc, float32 px, float32 py,
									 float32 pz, float32 sx, float32 sy, float32 sz, NkColor col, float32 lw) noexcept;

				static void DrawSphere(NkUIDrawList &dl, NkRect clip, const ProjectCtx &pc, float32 px, float32 py,
									   float32 pz, float32 r, NkColor col, float32 lw) noexcept;

				static void DrawCylinder(NkUIDrawList &dl, NkRect clip, const ProjectCtx &pc, float32 px, float32 py,
										 float32 pz, float32 rx, float32 ry, NkColor col, float32 lw) noexcept;

				static void DrawCone(NkUIDrawList &dl, NkRect clip, const ProjectCtx &pc, float32 px, float32 py,
									 float32 pz, float32 r, float32 h, NkColor col, float32 lw) noexcept;

				static void DrawPlane(NkUIDrawList &dl, NkRect clip, const ProjectCtx &pc, float32 px, float32 py,
									  float32 pz, float32 sx, float32 sz, NkColor col, float32 lw) noexcept;

				static void DrawLightIcon(NkUIDrawList &dl, const ProjectCtx &pc, float32 px, float32 py, float32 pz,
										  NkVP3DObjectShape type, NkColor col) noexcept;

				static void DrawCameraIcon(NkUIDrawList &dl, const ProjectCtx &pc, float32 px, float32 py, float32 pz,
										   NkColor col) noexcept;

				static void DrawEmptyIcon(NkUIDrawList &dl, const ProjectCtx &pc, float32 px, float32 py, float32 pz,
										  NkColor col) noexcept;

				// Picking 2D
				static float32 PickObject(const NkVP3DObject &obj, const ProjectCtx &pc, NkVec2 mousePos) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIVIEWPORT3D_H__
