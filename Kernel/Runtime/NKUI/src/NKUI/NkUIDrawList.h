#pragma once

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Draw command stream and primitive emission contract.
 * Main data: Vertices, indices, draw commands, clip stack definitions.
 * Change this file when: Renderer command model or primitive format changes.
 */
/**
 * @File    NkUIDrawList.h
 * @Brief   Liste de commandes de dessin — le cœur du rendu NkUI.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 *
 * @Design
 *  NkUIDrawList est une liste de commandes de dessin qui peuvent être
 *  envoyées à n'importe quel backend (CPU NkImage, OpenGL, Vulkan, DX11).
 *  Inspiré de ImDrawList mais avec :
 *    - Support des paths SVG
 *    - Gradients linéaires et radiaux
 *    - Clip rects empilés
 *    - Textures/Images
 *    - Primitives texte
 *    - Coins arrondis par coin individuellement
 *
 *  Mémoire : buffer circulaire fixe dans une NkMemArena.
 *  Pas de malloc/free — tout est réinitialisé à chaque frame.
 *
 *  Architecture :
 *    DrawCmd  : une commande (type + données)
 *    DrawList : tableau de DrawCmd + vertex/index buffers
 *    La sérialisation pour le GPU est faite par le backend.
 */
#include "NKUI/NkUIExport.h"

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		//  Vertex — structure minimale pour le GPU
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		struct NkUIVertex {
				NkVec2 pos;
				NkVec2 uv;	// [0,1] — (0,0) = couleur solide (pas de texture)
				uint32 col; // RGBA packed
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  Commandes de dessin
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		enum class NkUIDrawCmdType : uint8 {
			NK_TRIANGLES,	  // liste de triangles (vertex + index)
			NK_TEXTURED_TRIS, // triangles avec texture
			NK_CLIP_RECT,	  // push/pop clip rect
			NK_SET_FONT,	  // change de police
		};

		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUIDrawCmd {
				NkUIDrawCmdType type = NkUIDrawCmdType::NK_TRIANGLES;
				uint32 idxOffset = 0;
				uint32 idxCount = 0;
				uint32 texId = 0; // handle texture (atlas font ou image)
				NkRect clipRect = {};
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUIDrawList
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUIDrawList {
				// Buffers de géométrie
				NkUIVertex *vtx = nullptr;
				uint32 *idx = nullptr;
				uint32 vtxCount = 0;
				uint32 idxCount = 0;
				uint32 vtxCap = 0;
				uint32 idxCap = 0;

				// Commandes
				NkUIDrawCmd *cmds = nullptr;
				uint32 cmdCount = 0;
				uint32 cmdCap = 0;

				// Pile de clip rects (max 32)
				NkRect clipStack[32] = {};
				int32 clipDepth = 0;

				// Rects opaques déjà dessinés (pour l'occlusion — reset par Reset())
				NkRect opaqueRects[64] = {};
				int32 opaqueCount = 0;

				// Style courant
				NkColor fillColor = NkColor::White;
				NkColor strokeColor = NkColor::Black;
				float32 strokeWidth = 1.f;
				float32 cornerRadius = 4.f;
				uint32 fontId = 0;

				// ── Initialisation / Reset ────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param maxVtx À ÉCRIRE
				 * @param maxIdx À ÉCRIRE
				 * @param maxCmds À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Init(uint32 maxVtx = 65536, uint32 maxIdx = 196608, uint32 maxCmds = 512) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void Destroy() noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void Reset() noexcept; // chaque début de frame

				// ── Clip rect ─────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param intersect À ÉCRIRE
				 */
				void PushClipRect(NkRect r, bool intersect = true) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void PopClipRect() noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkRect GetClipRect() const noexcept {
					return clipDepth > 0 ? clipStack[clipDepth - 1] : NkRect{0, 0, 1e9f, 1e9f};
				}

				// ── Primitives basse couche ───────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddTriangle(NkVec2 a, NkVec2 b, NkVec2 c, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddTriangleFilled(NkVec2 a, NkVec2 b, NkVec2 c, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param a À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 */
				void AddLine(NkVec2 a, NkVec2 b, NkColor col, float32 thickness = 1.f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param pts À ÉCRIRE
				 * @param n À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param closed À ÉCRIRE
				 */
				void AddPolyline(const NkVec2 *pts, int32 n, NkColor col, float32 thickness = 1.f,
								 bool closed = false) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param pts À ÉCRIRE
				 * @param n À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddConvexPolyFilled(const NkVec2 *pts, int32 n, NkColor col) noexcept;

				// ── Rectangles ────────────────────────────────────────────────────────────
				// rx[0]=TL, rx[1]=TR, rx[2]=BR, rx[3]=BL — 0=carré
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param rx À ÉCRIRE
				 * @param ry À ÉCRIRE
				 */
				void AddRect(NkRect r, NkColor col, float32 thickness = 1.f, float32 rx = 0, float32 ry = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param rx À ÉCRIRE
				 * @param ry À ÉCRIRE
				 */
				void AddRectFilled(NkRect r, NkColor col, float32 rx = 0, float32 ry = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param colTL À ÉCRIRE
				 * @param colTR À ÉCRIRE
				 * @param colBR À ÉCRIRE
				 * @param colBL À ÉCRIRE
				 */
				void AddRectFilledMultiColor(NkRect r, NkColor colTL, NkColor colTR, NkColor colBR,
											 NkColor colBL) noexcept;
				// Coins individuels : masque = TL|TR|BR|BL (bits 0-3)
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param cornerMask À ÉCRIRE
				 */
				void AddRectFilledCorners(NkRect r, NkColor col, float32 radius, uint8 cornerMask = 0xF) noexcept;

				// ── Cercles / Ellipses ────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddCircle(NkVec2 c, float32 r, NkColor col, float32 thickness = 1.f, int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddCircleFilled(NkVec2 c, float32 r, NkColor col, int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param rx À ÉCRIRE
				 * @param ry À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddEllipseFilled(NkVec2 c, float32 rx, float32 ry, NkColor col, int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param rx À ÉCRIRE
				 * @param ry À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddEllipse(NkVec2 center, float32 rx, float32 ry, NkColor col, float32 thickness = 1.f,
								int32 segs = 0) noexcept;

				// ── Arcs ──────────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param a0 À ÉCRIRE
				 * @param a1 À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddArc(NkVec2 c, float32 r, float32 a0, float32 a1, NkColor col, float32 thickness = 1.f,
							int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param a0 À ÉCRIRE
				 * @param a1 À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddArcFilled(NkVec2 c, float32 r, float32 a0, float32 a1, NkColor col, int32 segs = 0) noexcept;

				// ── Bezier ────────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param p0 À ÉCRIRE
				 * @param p1 À ÉCRIRE
				 * @param p2 À ÉCRIRE
				 * @param p3 À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddBezierCubic(NkVec2 p0, NkVec2 p1, NkVec2 p2, NkVec2 p3, NkColor col, float32 thickness = 1.f,
									int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param p0 À ÉCRIRE
				 * @param p1 À ÉCRIRE
				 * @param p2 À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void AddBezierQuadratic(NkVec2 p0, NkVec2 p1, NkVec2 p2, NkColor col, float32 thickness = 1.f,
										int32 segs = 0) noexcept;

				// ── Texte ─────────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param pos À ÉCRIRE
				 * @param text À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @param fontId À ÉCRIRE
				 */
				void AddText(NkVec2 pos, const char *text, NkColor col, float32 size = 0.f, uint32 fontId = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param bounds À ÉCRIRE
				 * @param text À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @param fontId À ÉCRIRE
				 */
				void AddTextWrapped(NkRect bounds, const char *text, NkColor col, float32 size = 0.f,
									uint32 fontId = 0) noexcept;

				// ── Images / Textures ─────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param texId À ÉCRIRE
				 * @param dst À ÉCRIRE
				 * @param uvMin À ÉCRIRE
				 * @param uvMax À ÉCRIRE
				 * @param tint À ÉCRIRE
				 */
				void AddImage(uint32 texId, NkRect dst, NkVec2 uvMin = {0, 0}, NkVec2 uvMax = {1, 1},
							  NkColor tint = NkColor::White) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param texId À ÉCRIRE
				 * @param dst À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param tint À ÉCRIRE
				 */
				void AddImageRounded(uint32 texId, NkRect dst, float32 radius, NkColor tint = NkColor::White) noexcept;

				// ── Path builder (SVG-like) ───────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 */
				void PathClear() noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param p À ÉCRIRE
				 */
				void PathMoveTo(NkVec2 p) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param p À ÉCRIRE
				 */
				void PathLineTo(NkVec2 p) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param c À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param a0 À ÉCRIRE
				 * @param a1 À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void PathArcTo(NkVec2 c, float32 r, float32 a0, float32 a1, int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param p1 À ÉCRIRE
				 * @param p2 À ÉCRIRE
				 * @param p3 À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void PathBezierCubicTo(NkVec2 p1, NkVec2 p2, NkVec2 p3, int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param p1 À ÉCRIRE
				 * @param p2 À ÉCRIRE
				 * @param segs À ÉCRIRE
				 */
				void PathBezierQuadTo(NkVec2 p1, NkVec2 p2, int32 segs = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param rx À ÉCRIRE
				 */
				void PathRect(NkRect r, float32 rx = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void PathFill(NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param thickness À ÉCRIRE
				 * @param closed À ÉCRIRE
				 */
				void PathStroke(NkColor col, float32 thickness = 1.f, bool closed = true) noexcept;

				// ── Widget helpers composites (utilisés par NkUIWidgets) ─────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param radius À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param offset À ÉCRIRE
				 */
				void AddShadow(NkRect r, float32 radius, NkColor col, NkVec2 offset = {2, 2}) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param pos À ÉCRIRE
				 * @param sz À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddCheckMark(NkVec2 pos, float32 sz, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param sz À ÉCRIRE
				 * @param dir À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddArrow(NkVec2 center, float32 sz, int32 dir, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param pos À ÉCRIRE
				 * @param sz À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddResizeGrip(NkVec2 pos, float32 sz, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param vertical À ÉCRIRE
				 */
				void AddScrollbarThumb(NkRect r, NkColor col, bool vertical) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param center À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param angle À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				void AddSpinner(NkVec2 center, float32 r, float32 angle, NkColor col) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param hue À ÉCRIRE
				 * @param sat À ÉCRIRE
				 * @param val À ÉCRIRE
				 */
				void AddColorWheel(NkRect r, float32 hue, float32 sat, float32 val) noexcept;

			private:
				// Path buffer
				NkVec2 pathPts[4096];
				int32 pathCount = 0;

				// Helpers internes
				void ReserveVtx(uint32 n) noexcept;
				void ReserveIdx(uint32 n) noexcept;
				void PushCmd(NkUIDrawCmdType type) noexcept;
				void EnsureCmd() noexcept;
				uint32 VtxWrite(NkVec2 pos, NkVec2 uv, NkColor col) noexcept;
				void IdxWrite(uint32 a, uint32 b, uint32 c) noexcept;

				// Culling helpers
				bool IsOccluded(NkRect r) const noexcept;
				void TrackOpaque(NkRect r, NkColor col) noexcept;

				static int32 CalcCircleSegs(float32 r) noexcept {
					const int32 s = static_cast<int32>(8.f * r / 4.f) + 8;
					return s < 8 ? 8 : s > 128 ? 128 : s;
				}
		};
	} // namespace nkui
} // namespace nkentseu
