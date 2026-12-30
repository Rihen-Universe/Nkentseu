// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKDENOISERSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKDENOISERSYSTEM_H__
/**
 * @file NkDenoiserSystem.h
 * @brief Le débruitage des sorties de rendu (lancer de rayons, path tracing, occlusion stochastique), avec plusieurs
 *        dorsaux au choix.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkDenoiserSystem.h  — NKRenderer v4.0  (Tools/Denoiser/)
//
// Débruitage de sorties de rendu (RT, path-tracing, AO stochastique).
//
// Backends disponibles :
//   NK_DenoiserBackend_OIDN    : Intel Open Image Denoise (CPU/GPU, offline/interactive)
//   NK_DenoiserBackend_NRD     : NVIDIA RealTime Denoising (ReLAX / ReBLUR — Vulkan/DX12)
//   NK_DenoiserBackend_Spatial : filtre bilatéral spatial (fallback universel)
//   NK_DenoiserBackend_TAA     : accumulation temporelle uniquement (très léger)
//
// Les signaux d'entrée optionnels (albedo + normal) améliorent grandement
// la qualité sur OIDN (mode « beauty » vs « beauty+aux »).
//
// Usage :
//   sys.Init(device, NkDenoiserBackend::NK_DenoiserBackend_OIDN, cfg);
//   // par frame
//   sys.Denoise(cmd, {
//       .colorIn  = rtOutput,
//       .albedoIn = gbufAlbedo,  // optionnel
//       .normalIn = gbufNormal,  // optionnel
//       .depthIn  = gbufDepth,   // optionnel (reprojection temporelle)
//       .motionIn = velocity,    // optionnel (TAA)
//       .colorOut = denoisedRT,
//   });
// =============================================================================
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// Backend de débruitage
		// =========================================================================
		enum class NkDenoiserBackend : uint8 {
			NK_DenoiserBackend_OIDN = 0,	// Intel OIDN
			NK_DenoiserBackend_NRD = 1,		// NVIDIA NRD (ReLAX / ReBLUR)
			NK_DenoiserBackend_Spatial = 2, // Bilatéral CPU/GPU (universel)
			NK_DenoiserBackend_TAA = 3,		// Accumulation temporelle seule
			NK_DenoiserBackend_Auto = 4,	// Sélection automatique selon le device
		};

		// =========================================================================
		// Mode NRD (si backend = NK_DenoiserBackend_NRD)
		// =========================================================================
		enum class NkNRDMode : uint8 {
			NK_NRDMode_Reblur = 0, // Diffuse + Specular — path-tracing stochastique
			NK_NRDMode_Relax = 1,  // Spécialisé pour lumières directes/indirectes
			NK_NRDMode_Sigma = 2,  // Ombres
		};

		// =========================================================================
		// Configuration
		// =========================================================================
		struct NkDenoiserConfig {
				NkDenoiserBackend backend = NkDenoiserBackend::NK_DenoiserBackend_Auto;
				NkNRDMode nrdMode = NkNRDMode::NK_NRDMode_Reblur;
				bool temporal = true;		  // accumulation temporelle
				uint32 historyFrames = 8;	  // frames à accumuler (TAA/NRD)
				float32 spatialRadius = 1.5f; // rayon filtre bilatéral
				uint32 spatialPasses = 3;
				float32 blendFactor = 0.1f; // 0=full history, 1=no history
				bool hdr = true;			// entrée en HDR
				bool useAlbedo = true;		// guide albedo (qualité++)
				bool useNormal = true;		// guide normal (qualité++)
				bool useMotion = true;		// reprojection motion
		};

		// =========================================================================
		// Descripteur d'un appel Denoise()
		// =========================================================================
		struct NkDenoiseRequest {
				NkTexHandle colorIn;  // image bruitée (HDR RGBA16F)
				NkTexHandle albedoIn; // G-buffer albedo (optionnel)
				NkTexHandle normalIn; // G-buffer normal (optionnel)
				NkTexHandle depthIn;  // G-buffer depth  (optionnel, pour reprojection)
				NkTexHandle motionIn; // motion vectors  (optionnel, pour TAA)
				NkTexHandle colorOut; // résultat débruité (doit être alloué)
				float32 exposure = 1.f;
				bool resetHistory = false; // forcer reset (cut camera)
		};

		// =========================================================================
		// (24/11/2026, oidn) LE DEBRUITAGE D'UNE IMAGE EN MEMOIRE : celui du TRACEUR DE CHEMINS (NkTraceurChemins,
		// NkTcSettings.debruiteur = 3). Intel Open Image Denoise (Apache 2.0) derriere un PONT (NkPontOIDN.cpp,
		// chargement dynamique : aucun en-tete ni aucune bibliotheque OIDN a la construction) ; le reste du moteur ne
		// voit que ces deux structures. Emprunt inscrit dans Tests/agents_14-10/EMPRUNTS_A_REMPLACER.md : le notre
		// (un petit reseau entraine sur nos rendus, execute par NKInfer) prendra la place du pont.
		// =========================================================================
		struct NkDenoiseImage {
				const float32 *color =
					nullptr; ///< L x H x 3 flottants LINEAIRES (radiance HDR si `hdr`), de haut en bas
				const float32 *albedo = nullptr; ///< optionnel : L x H x 3 dans [0, 1] (premier impact non speculaire)
				const float32 *normal = nullptr; ///< optionnel, EXIGE l'albedo (regle d'OIDN) : L x H x 3 dans [-1, 1]
				float32 *output = nullptr;		 ///< L x H x 3 ; peut etre `couleur`
				int32 width = 0, height = 0;
				bool hdr = true;
				/// les auxiliaires sont DEBRUITES d'abord (un filtre a part pour l'albedo, un pour la normale), puis
				/// annonces propres au filtre de la couleur (cleanAux) : la voie conseillee par Intel pour le rendu
				/// final
				bool prefiltrerAux = false;
				bool auxPropres = false; ///< les auxiliaires sont deja sans bruit (cleanAux sans prefiltre)
				float32 scale = 0.f;	 ///< inputScale d'OIDN (1 = 100 cd/m2) ; <= 0 : calculee par OIDN
				int32 qualite = 0;		 ///< 0 : celle d'OIDN (haute) ; 4 rapide, 5 equilibree, 6 haute
		};

		struct NkDenoiseSummary {
				bool done = false;	   ///< faux : `sortie` n'a PAS ete ecrite (raison dans `raison`)
				int32 version = 0;	   ///< celle de la bibliotheque chargee (20501 = 2.5.1)
				char device[16] = {0}; ///< "cpu", "cuda", "sycl", "hip", "metal"
				float64 msPreparation =
					0.0; ///< peripherique, filtres, tampons (0 quand rien n'a change d'un appel a l'autre)
				float64 msFilter = 0.0; ///< copies, filtres des auxiliaires, filtre de la couleur
				char reason[256] = {
					0}; ///< pourquoi rien n'a ete fait ; ou, si fait, un repli (ex. carte refusee -> cpu)
		};

		// =========================================================================
		// NkDenoiserSystem
		// =========================================================================
		class NkDenoiserSystem {
			public:
				NkDenoiserSystem() = default;
				~NkDenoiserSystem();

				// ── (24/11/2026, oidn) Une image en memoire, par OIDN ────────────────
				/// Debruite `img` (filtre « RT » d'OIDN) ; vrai si `img.sortie` est ecrite. Faux, sans rien ecrire, si
				/// la bibliotheque est absente ou refuse (la raison dans `bilan`) : l'appelant le DIT, jamais de faux
				/// signal. Le peripherique : NK_OIDN_PERIPH = cpu (defaut) | cuda | sycl | hip | auto ; une carte
				/// refusee retombe sur le processeur. Les bibliotheques : NK_OIDN_DOSSIER, sinon <dossier de
				/// l'exe>/oidn, sinon celui de l'exe. Peripherique, filtres et tampons sont GARDES d'un appel a l'autre
				/// (meme taille, memes entrees).
				static bool DebruiterImage(const NkDenoiseImage &img, NkDenoiseSummary *summary = nullptr);
				/// Vrai si OIDN se charge (sans creer de peripherique) ; `raison` sinon.
				static bool OIDNAvailable(const char **reason = nullptr);
				/// Libere le peripherique, les filtres et les tampons gardes (la bibliotheque reste chargee).
				static void ReleaseOIDN();

				// ── Cycle de vie ──────────────────────────────────────────────────────
				bool Init(NkIDevice *device,
						  NkDenoiserBackend preferredBackend = NkDenoiserBackend::NK_DenoiserBackend_Auto,
						  const NkDenoiserConfig &cfg = {});
				void Shutdown();

				// ── Débruitage ────────────────────────────────────────────────────────
				// Tous les handles doivent être valides (sauf ceux marqués optionnels).
				// Exécuté sur le command buffer fourni (compute ou transfer).
				void Denoise(NkICommandBuffer *cmd, const NkDenoiseRequest &req);

				// Version rapide sans auxiliaires (color uniquement)
				void DenoiseFast(NkICommandBuffer *cmd, NkTexHandle colorIn, NkTexHandle colorOut,
								 bool resetHistory = false);

				// Invalide l'historique temporel (après cut de caméra)
				void ResetHistory();

				// ── Config ────────────────────────────────────────────────────────────
				void SetConfig(const NkDenoiserConfig &cfg);

				const NkDenoiserConfig &GetConfig() const {
					return mCfg;
				}

				// ── Capacités ─────────────────────────────────────────────────────────
				bool IsSupported() const {
					return mSupported;
				}

				NkDenoiserBackend GetActiveBackend() const {
					return mActiveBackend;
				}

				const NkString &GetBackendName() const {
					return mBackendName;
				}

				bool SupportsBackend(NkDenoiserBackend b) const;

			private:
				NkIDevice *mDevice = nullptr;
				NkDenoiserConfig mCfg;
				NkDenoiserBackend mActiveBackend = NkDenoiserBackend::NK_DenoiserBackend_Spatial;
				NkString mBackendName;
				bool mSupported = false;
				bool mReady = false;

				// Historique temporel (ping-pong)
				NkTexHandle mHistoryBuf[2];
				uint32 mHistoryIdx = 0;
				bool mHistoryValid = false;

				NkDenoiserBackend SelectBackend(NkDenoiserBackend preferred);
				bool InitOIDN();
				bool InitNRD();
				bool InitSpatial();
				void RunSpatialFilter(NkICommandBuffer *cmd, const NkDenoiseRequest &req);
				void RunTemporalAccum(NkICommandBuffer *cmd, const NkDenoiseRequest &req);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKDENOISERSYSTEM_H__
