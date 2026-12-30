/**
 * @file NkPixolSculptSystem.h
 * @brief La façade du sculpt en espace écran : le canevas, l'état du tracé et deux passes de calcul dans
 *        NkRenderGraph (brosse puis résolution).
 * @details NKRenderer v5.0  (Tools/PixolSculpt/)
 *
 *          Sous-systeme facade du sculpt en espace-ecran ("pixol"). Possede le canvas
 *          pixol, l'etat de trace, les pipelines compute. Il s'enregistre dans le
 *          NkRenderGraph (deux passes NK_COMPUTE : Brush puis Resolve) et expose une API
 *          de trace a l'application / a l'editeur.
 *
 *          Pattern calque sur NkDeferredPass : Init() -> RegisterToRenderGraph(), puis
 *          le graph orchestre l'ordre et insere les barriers automatiquement.
 *
 *          ⚠️ SQUELETTE : a implementer / tester plus tard. Voir DESIGN.md pour le flux
 *             par frame et le diff d'integration dans NkRendererImpl.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPIXOLSCULPTSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKPIXOLSCULPTSYSTEM_H__
#include "NKMemory/NkUniquePtr.h"
#include "NKRHI/Core/NkTypes.h"
#include "NKRHI/Core/NkComputeContext.h"
#include "NKRenderer/Tools/PixolSculpt/NkPixolBuffer.h"
#include "NKRenderer/Tools/PixolSculpt/NkSculptPipelines.h"
#include "NKRenderer/Tools/PixolSculpt/NkSculptStroke.h"
#include "NKRenderer/Tools/PixolSculpt/NkSculptTypes.h"

namespace nkentseu {

	class NkIDevice;		// NKRHI
	class NkICommandBuffer; // NKRHI

	namespace renderer {

		class NkRenderGraph;	// Core/NkRenderGraph.h
		class NkTextureLibrary; // Core/NkTextureLibrary.h
		class NkShaderLibrary;	// Shader/NkShaderLibrary.h

		/// @brief Le système de sculpture par pixol : tampon, brosse, tracés et calcul.
		class NkPixolSculptSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkPixolSculptSystem() noexcept = default;
				/// @brief Détruit le système.
				~NkPixolSculptSystem() noexcept;

				/// @brief Crée les ressources.
				/// @param device Le périphérique.
				/// @param graph Le graphe de rendu.
				/// @param texLib Les textures.
				/// @param shaderLib Les shaders.
				/// @param width Largeur.
				/// @param height Hauteur.
				/// @param cfg La configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkRenderGraph *graph, NkTextureLibrary *texLib, NkShaderLibrary *shaderLib,
						  uint32 width, uint32 height, const NkPixolSculptConfig &cfg = {}) noexcept;
				/// @brief Libère les ressources.
				void Shutdown() noexcept;
				/// @brief Change la taille de la toile.
				/// @param width Largeur.
				/// @param height Hauteur.
				/// @return Faux en cas d'échec.
				bool Resize(uint32 width, uint32 height) noexcept;

				/// @brief Dit si le système est prêt.
				/// @return Vrai après une initialisation réussie.
				[[nodiscard]] bool IsValid() const noexcept {
					return mReady;
				}

				/// @brief Enregistre les passes compute (Brush + Resolve) dans le graph.
				/// A appeler dans BuildDefaultRenderGraph(), AVANT la passe de
				/// lighting deferred qui consommera le G-buffer resolu.
				void RegisterToRenderGraph() noexcept;

				// ── API de trace (appelee par l'app / l'outil d'edition) ─────
				/// @brief Choisit la brosse.
				/// @param brush La brosse.
				void SetBrush(const NkPixolBrush &brush) noexcept;

				/// @brief La brosse courante.
				/// @return La brosse.
				[[nodiscard]] const NkPixolBrush &GetBrush() const noexcept {
					return mBrush;
				}

				/// @brief Commence un tracé.
				/// @param screenPos Position à l'écran.
				/// @param pressure Pression du stylet.
				void BeginStroke(const NkVec2f &screenPos, float32 pressure = 1.f) noexcept;
				/// @brief Ajoute un échantillon au tracé.
				/// @param screenPos Position à l'écran.
				/// @param pressure Pression du stylet.
				void AddStrokeSample(const NkVec2f &screenPos, float32 pressure = 1.f) noexcept;
				/// @brief Termine le tracé.
				void EndStroke() noexcept;
				/// @brief Efface la toile.
				void ClearCanvas() noexcept;

				/// @brief Le tampon de sculpture.
				/// @return La référence au tampon.
				[[nodiscard]] NkPixolBuffer &PixolBuffer() noexcept {
					return mPixol;
				}

				/// @brief Les mesures de la dernière image.
				/// @return Les statistiques.
				[[nodiscard]] const NkSculptStats &Stats() const noexcept {
					return mStats;
				}

			private:
				// Callbacks enregistres dans le graph (executes au moment du
				// NkRenderGraph::Execute). C'est ici que se fait le compute.
				void RecordBrushPass(NkICommandBuffer *cmd) noexcept;
				void RecordResolvePass(NkICommandBuffer *cmd) noexcept;

				NkIDevice *mDevice = nullptr;
				NkRenderGraph *mGraph = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkShaderLibrary *mShaders = nullptr;

				NkPixolSculptConfig mCfg;
				uint32 mWidth = 0, mHeight = 0;
				bool mReady = false;

				// mCompute declare AVANT mPipelines (proprietaire du cache de
				// pipelines) -> detruit APRES (ordre inverse de declaration).
				NkComputeContext mCompute;
				NkPixolBuffer mPixol;
				NkSculptStroke mStroke;
				NkSculptPipelines mPipelines;
				NkPixolBrush mBrush;
				NkSculptStats mStats;

				// SSBO contenant les NkPixolBrushGPU des dabs en attente (mode
				// batch) : alternative aux push constants si beaucoup de dabs.
				NkBufferHandle mDabBuffer;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPIXOLSCULPTSYSTEM_H__
