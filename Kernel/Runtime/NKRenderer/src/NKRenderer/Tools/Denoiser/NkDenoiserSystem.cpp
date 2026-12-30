// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkDenoiserSystem.cpp  — NKRenderer v4.0
// =============================================================================
#include "NkDenoiserSystem.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Tools/Denoiser/NkPontOIDN.h" // (24/11/2026, oidn) le pont, interne

namespace nkentseu {
	namespace renderer {

		NkDenoiserSystem::~NkDenoiserSystem() {
			Shutdown();
		}

		// (24/11/2026, oidn) une image en memoire : le pont OIDN (NkPontOIDN.cpp) ; le chemin des textures
		// (Denoise, plus bas) reste celui d'avant -- InitOIDN rend toujours faux tant que la relecture d'une texture
		// de la carte n'est pas branchee : le backend OIDN de ce chemin n'est pas annonce disponible a tort.
		bool NkDenoiserSystem::DebruiterImage(const NkDenoiseImage &img, NkDenoiseSummary *summary) {
			return oidnbridge::Debruiter(img, summary);
		}

		bool NkDenoiserSystem::OIDNAvailable(const char **reason) {
			return oidnbridge::Charger(reason);
		}

		void NkDenoiserSystem::ReleaseOIDN() {
			oidnbridge::Release();
		}

		bool NkDenoiserSystem::Init(NkIDevice *device, NkDenoiserBackend preferredBackend,
									const NkDenoiserConfig &cfg) {
			mDevice = device;
			mCfg = cfg;
			mCfg.backend = preferredBackend;

			mActiveBackend = SelectBackend(preferredBackend);
			switch (mActiveBackend) {
				case NkDenoiserBackend::NK_DenoiserBackend_OIDN:
					mSupported = InitOIDN();
					break;
				case NkDenoiserBackend::NK_DenoiserBackend_NRD:
					mSupported = InitNRD();
					break;
				case NkDenoiserBackend::NK_DenoiserBackend_Spatial:
				case NkDenoiserBackend::NK_DenoiserBackend_TAA:
				default:
					mSupported = InitSpatial();
					break;
			}

			mBackendName = (mActiveBackend == NkDenoiserBackend::NK_DenoiserBackend_OIDN)	   ? "OIDN"
						   : (mActiveBackend == NkDenoiserBackend::NK_DenoiserBackend_NRD)	   ? "NRD"
						   : (mActiveBackend == NkDenoiserBackend::NK_DenoiserBackend_Spatial) ? "Spatial"
																							   : "TAA";

			mReady = mSupported;
			return mReady;
		}

		void NkDenoiserSystem::Shutdown() {
			if (!mReady)
				return;
			mHistoryValid = false;
			mReady = false;
		}

		void NkDenoiserSystem::Denoise(NkICommandBuffer *cmd, const NkDenoiseRequest &req) {
			if (!mReady || !req.colorIn.IsValid() || !req.colorOut.IsValid())
				return;

			switch (mActiveBackend) {
				case NkDenoiserBackend::NK_DenoiserBackend_OIDN:
				case NkDenoiserBackend::NK_DenoiserBackend_NRD:
				case NkDenoiserBackend::NK_DenoiserBackend_Spatial:
					RunSpatialFilter(cmd, req);
					break;
				case NkDenoiserBackend::NK_DenoiserBackend_TAA:
					RunTemporalAccum(cmd, req);
					break;
				default:
					RunSpatialFilter(cmd, req);
					break;
			}

			if (mCfg.temporal && mActiveBackend != NkDenoiserBackend::NK_DenoiserBackend_TAA)
				RunTemporalAccum(cmd, req);

			if (req.resetHistory)
				ResetHistory();
		}

		void NkDenoiserSystem::DenoiseFast(NkICommandBuffer *cmd, NkTexHandle colorIn, NkTexHandle colorOut,
										   bool resetHistory) {
			NkDenoiseRequest req;
			req.colorIn = colorIn;
			req.colorOut = colorOut;
			req.resetHistory = resetHistory;
			Denoise(cmd, req);
		}

		void NkDenoiserSystem::ResetHistory() {
			mHistoryValid = false;
			mHistoryIdx = 0;
		}

		void NkDenoiserSystem::SetConfig(const NkDenoiserConfig &cfg) {
			mCfg = cfg;
		}

		bool NkDenoiserSystem::SupportsBackend(NkDenoiserBackend b) const {
			// Spatial and TAA always available; OIDN/NRD depend on device
			return b == NkDenoiserBackend::NK_DenoiserBackend_Spatial || b == NkDenoiserBackend::NK_DenoiserBackend_TAA;
		}

		// ── Private ──────────────────────────────────────────────────────────────

		NkDenoiserBackend NkDenoiserSystem::SelectBackend(NkDenoiserBackend preferred) {
			if (preferred == NkDenoiserBackend::NK_DenoiserBackend_Auto) {
				// TODO: query device for NRD/OIDN support
				return NkDenoiserBackend::NK_DenoiserBackend_Spatial;
			}
			if (SupportsBackend(preferred))
				return preferred;
			return NkDenoiserBackend::NK_DenoiserBackend_Spatial;
		}

		bool NkDenoiserSystem::InitOIDN() {
			// OIDN requires linking against OpenImageDenoise library
			// Return false until library is linked
			return false;
		}

		bool NkDenoiserSystem::InitNRD() {
			// NRD requires Vulkan/DX12 and the NRD SDK
			return false;
		}

		bool NkDenoiserSystem::InitSpatial() {
			// Bilateral / TAA filter — always available
			return true;
		}

		void NkDenoiserSystem::RunSpatialFilter(NkICommandBuffer * /*cmd*/, const NkDenoiseRequest & /*req*/) {
			// Dispatch a fullscreen bilateral filter compute shader
			// Reads req.colorIn, writes req.colorOut
			// Stub: pass-through for now
		}

		void NkDenoiserSystem::RunTemporalAccum(NkICommandBuffer * /*cmd*/, const NkDenoiseRequest &req) {
			if (!mHistoryValid || req.resetHistory) {
				mHistoryValid = true;
				mHistoryIdx = 0;
				return;
			}
			// Reproject and blend current + history[mHistoryIdx]
			// alpha = mCfg.blendFactor
			mHistoryIdx = (mHistoryIdx + 1) % 2;
		}

	} // namespace renderer
} // namespace nkentseu
