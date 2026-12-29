// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKBATCHRENDERER2D_H__
#define __NKENTSEU_NKCANVAS_NKBATCHRENDERER2D_H__
/**
 * @file NkBatchRenderer2D.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le regroupement des dessins 2D en lots, commun aux backends.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkBatchRenderer2D.h — Shared vertex batching system for all 2D backends
//
// Architecture:
//   • Accumulates NkVertex2D + indices in CPU-side arrays.
//   • Groups draws by (texture, blendMode) to minimize GPU state changes.
//   • When the batch is full or a state change is forced, calls FlushBatch()
//     which is implemented by each backend via a virtual method.
//
// Each backend (OpenGL, Vulkan, DX11, DX12, Software) extends this class and
// implements UploadBatch() + SubmitBatch() + BeginBatch() + EndBatch().
// =============================================================================
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		class NkTexture;

		// ── A single draw group (one GPU draw call) ──────────────────────────────
		/**
		 * @struct NkBatchGroup
		 * @brief Un groupe de dessin (un appel GPU) : la texture et le mode de mélange partagés, et la plage d'indices
		 *        qu'il couvre.
		 * @ingroup CanvasModule
		 */
		struct NkBatchGroup {
				const NkTexture *texture = nullptr;
				NkBlendMode blendMode = NkBlendMode::NK_BlendMode_Alpha;
				uint32 indexStart = 0;
				uint32 indexCount = 0;
		};

		// =========================================================================
		/**
		 * @class NkBatchRenderer2D
		 * @brief La base commune des moteurs 2D (OpenGL, Vulkan, DirectX 11 et 12, Metal, logiciel) : elle accumule
		 *        sommets et indices sur le processeur, les groupe par texture et mode de mélange, et passe les lots au
		 *        backend (SubmitBatches) à la fin de la trame (End) et à chaque changement d'état (mélange, découpe,
		 *        projection). Elle applique aussi les politiques de redimensionnement de la vue.
		 * @ingroup CanvasModule
		 */
		class NkBatchRenderer2D : public NkIRenderer2D {
			public:
				// Maximum vertices / indices before an automatic flush.
				// 262144 (~5 Mo GPU) : une UI dense (IDE plein écran : arbre + onglets +
				// icônes) dépasse 65536 sommets ENTRE DEUX CLIPS — la draw-list NkGui
				// arrive alors en UNE commande plus grosse que l'ancien buffer, et
				// l'upload écrivait HORS du buffer GPU (crash memcpy). Les 3 backends
				// (DX11/DX12/GL) créent leurs buffers avec ces constantes.
				static constexpr uint32 kMaxVertices = 262144;
				static constexpr uint32 kMaxIndices = kMaxVertices * 6 / 4;

				NkBatchRenderer2D();
				~NkBatchRenderer2D() override = default;

				// ── NkIRenderer2D ─────────────────────────────────────────────────────
				bool Begin() override;
				void End() override;
				void Flush() override;

				bool IsInFrame() const override {
					return mInFrame;
				}

				void SetView(const NkView2D &view) override;

				NkView2D GetView() const override {
					return mCurrentView;
				}

				NkView2D GetDefaultView() const override {
					return mDefaultView;
				}

				/**
				 * Revient a la vue par defaut ET rend la main au suivi automatique.
				 */
				void ResetView() override;

				bool IsViewCustom() const override {
					return mViewIsCustom;
				}

				/**
				 * @fn ReferenceCenter
				 * @brief Centre du rectangle de reference des politiques d'ajustement.
				 * @return Le centre du rectangle de conception (mDesignSize / 2), en unités de la vue.
				 */
				NkVec2f ReferenceCenter() const noexcept;

				/**
				 * @fn SetViewInternal
				 * @brief Pose la vue SANS la marquer custom. Reserve a la machinerie interne
				 * (NkRenderTexture installe la vue de sa cible offscreen le temps d'un
				 * rendu, puis restaure) : marquer custom ici, ce serait confisquer le
				 * suivi automatique de la fenetre a la premiere texture de rendu.
				 * @param view La vue à installer ; elle reste non « custom ».
				 */
				void SetViewInternal(const NkView2D &view);

				void SetViewport(const NkRect2i &vp) override {
					mViewport = vp;
				}

				NkRect2i GetViewport() const override {
					return mViewport;
				}

				void SetResizePolicy(NkResizePolicy policy, NkVec2f designSize = NkVec2f{0.f, 0.f}) override;

				NkResizePolicy GetResizePolicy() const override {
					return mResizePolicy;
				}

				NkVec2f GetDesignSize() const override {
					return mDesignSize;
				}

				// Resize : applique la politique courante (cf. NkResizePolicy).
				void OnResize(uint32 width, uint32 height) noexcept override;

				// ── Clip / Scissor (pile, en pixels, origine haut-gauche) ──────────────
				// SetClip empile et intersecte avec le clip courant ; PopClip depile ;
				// ResetClip vide la pile. Chaque changement Flush() le batch en cours
				// (la geometrie deja accumulee garde l'ancien clip). Le scissor GPU est
				// applique par les backends via ApplyScissor(), appele depuis Flush().
				void SetClip(const NkRect2i &rect) override;
				void PopClip() override;
				void ResetClip() override;

				bool HasClip() const override {
					return mHasClip;
				}

				NkRect2i GetClip() const override {
					return mClipRect;
				}

				void SetBlendMode(NkBlendMode mode) override;

				NkBlendMode GetBlendMode() const override {
					return mBlendMode;
				}

				// Drawables
				void Draw(const NkSprite &sprite) override;
				void Draw(const NkText &text) override;

				// Primitives
				void DrawPoint(NkVec2f pos, const NkColor2D &col, float32 size) override;
				void DrawLine(NkVec2f a, NkVec2f b, const NkColor2D &col, float32 thick) override;
				void DrawRect(NkRect2f r, const NkColor2D &col, float32 outline, const NkColor2D &oc) override;
				void DrawFilledRect(NkRect2f r, const NkColor2D &col) override;
				void DrawCircle(NkVec2f c, float32 radius, const NkColor2D &col, uint32 segs, float32 outline,
								const NkColor2D &oc) override;
				void DrawFilledCircle(NkVec2f c, float32 radius, const NkColor2D &col, uint32 segs) override;
				void DrawTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &col, float32 outline,
								  const NkColor2D &oc) override;
				void DrawFilledTriangle(NkVec2f a, NkVec2f b, NkVec2f c, const NkColor2D &col) override;
				void DrawVertices(const NkVertex2D *verts, uint32 vCount, const uint32 *idx, uint32 iCount,
								  const NkTexture *tex) override;

				// Stats
				NkRenderStats2D GetStats() const override {
					return mStats;
				}

				void ResetStats() override {
					mStats = {};
				}

				// Coordinate conversion
				NkVec2f MapPixelToCoords(NkVec2i pixel) const override;
				NkVec2i MapCoordsToPixel(NkVec2f point) const override;

			protected:
				// ── Backend-specific hooks ────────────────────────────────────────────
				// Called once at the start of a frame to set up GPU state.
				virtual void BeginBackend() {
				}

				// Called after all batches are submitted. End render pass, present, etc.
				virtual void EndBackend() {
				}

				// Upload mVertices / mIndices to a GPU buffer and issue a draw call.
				// 'groups' lists the draw groups (one per texture/blend change).
				virtual void SubmitBatches(const NkBatchGroup *groups, uint32 groupCount, const NkVertex2D *vertices,
										   uint32 vertexCount, const uint32 *indices, uint32 indexCount) = 0;
				// Builds and uploads the orthographic projection from the current view.
				virtual void UploadProjection(const float32 proj[16]) = 0;

				// Applique (ou retire) le scissor GPU. Appele par Flush() juste avant
				// SubmitBatches, donc tout le batch courant partage ce clip. rect en
				// pixels, origine haut-gauche de la surface. enabled=false => scissor
				// desactive (rendu plein). Defaut no-op : un backend sans override rend
				// tout (le clip est ignore mais ne casse rien).
				virtual void ApplyScissor(bool enabled, const NkRect2i &rect) {
					(void)enabled;
					(void)rect;
				}

				// ── Batch state ───────────────────────────────────────────────────────
				NkVector<NkVertex2D> mVertices;
				NkVector<uint32> mIndices;
				NkVector<NkBatchGroup> mGroups;

				NkView2D mCurrentView;
				NkView2D mDefaultView;
				NkRect2i mViewport;
				/**
				 * Vraie des qu'une vue a ete posee par SetView, fausse apres ResetView.
				 * Remplace l'ancienne comparaison en egalite flottante exacte.
				 */
				bool mViewIsCustom = false;
				NkResizePolicy mResizePolicy = NkResizePolicy::NK_ResizePolicy_Follow_Window;
				/**
				 * Resolution de reference des politiques d'ajustement. A zero tant
				 * qu'aucune politique d'ajustement n'a ete demandee.
				 */
				NkVec2f mDesignSize{0.f, 0.f};
				NkBlendMode mBlendMode = NkBlendMode::NK_BlendMode_Alpha;
				NkRenderStats2D mStats;
				bool mInFrame = false;

				// ── Clip / Scissor state ───────────────────────────────────────────────
				NkVector<NkRect2i> mClipStack; ///< pile de rects deja intersectes
				NkRect2i mClipRect{};		   ///< clip courant (sommet de pile)
				bool mHasClip = false;		   ///< true si un clip est actif

			private:
				// Ensure the current texture/blend group is open; close old one if changed.
				void EnsureGroup(const NkTexture *tex, NkBlendMode blend);
				void PushQuad(NkVec2f tl, NkVec2f tr, NkVec2f br, NkVec2f bl, NkVec2f uvTL, NkVec2f uvBR,
							  const NkColor2D &color, const NkTexture *texture);

				const NkTexture *mCurrentTexture = nullptr;

				// Scratch for circle/polygon generation
				NkVector<NkVec2f> mScratchPoly;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKBATCHRENDERER2D_H__
