// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkProgressiveView.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (25/12/2026, lot 3 de FUSION_CRAFT_MODELEUR.md) La vue progressive au traceur, remontée de NkRealisticRender.cpp
// (NkRealisteVueTick, étapes 2 à 4, et VueEcrirePng) sans rien y changer : mêmes bornes du lot, même accumulation, même
// fin d'image, mêmes journaux. Voir NkProgressiveView.h.
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/Realiste/NkProgressiveView.h"
#include "NKRenderer/Tools/PathTracer/NkTracerGPU.h"
#include "NKImage/Core/NkImage.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"

namespace nkentseu {
	namespace renderer {

		void NkRrViewWorkSize(uint32 vw, uint32 vh, int32 &L, int32 &H) {
			L = (int32)vw;
			H = (int32)vh;
			if (L > kNkRrViewMaxWidth) {
				H = (int32)((float32)H * (float32)kNkRrViewMaxWidth / (float32)L + 0.5f);
				L = kNkRrViewMaxWidth;
			}
		}

		bool NkRrViewRestartIfMoved(NkRrProgressiveView &v, int32 L, int32 H, const float32 sig[7]) {
			bool bouge = v.L != L || v.H != H;
			for (int32 k = 0; k < 7 && !bouge; ++k) {
				const float32 d = sig[k] - v.sig[k];
				bouge = d > 1e-5f || d < -1e-5f;
			}
			if (!bouge)
				return false;
			const usize n = (usize)L * (usize)H;
			for (int32 k = 0; k < 7; ++k)
				v.sig[k] = sig[k];
			if (v.spp > 0 && !(v.L != L || v.H != H))
				NkPrintfOutput("[vue-realiste] la camera bouge apres %d ech./pixel (lot %d, %.0f ms) : on repart\n",
							   (int)v.spp, (int)v.parLot, v.msLot);
			v.L = L;
			v.H = H;
			v.sommes.Resize(n * 16u);
			for (usize i = 0; i < n * 16u; ++i)
				v.sommes[i] = 0.f;
			v.spp = 0;
			v.parLot = 1;
			v.finie = false;
			v.written8 = false;
			++v.departs;
			v.t0 = NkChrono::Now();
			return true;
		}

		const uint8 *NkRrViewAdvance(NkRrProgressiveView &v, NkIDevice *dev, const NkTcCamera &cam, NkTcSettings r,
									 const char *pngPrefix, bool mutation) {
			if (v.finie)
				return nullptr;
			const usize n = (usize)v.L * (usize)v.H;
			// 3. UN LOT d'echantillons, ajoute aux sommes (sa graine est neuve : de VRAIS echantillons en plus)
			r.spp = v.parLot;
			r.imageSeed = v.seed++;
			int32 done = 0;
			const NkElapsedTime ta = NkChrono::Now();
			if (!NkTcSommesGPU(dev, cam, r, v.lot, &done) || done <= 0 || v.lot.Size() != n * 16u) {
				NkPrintfOutput("[vue-realiste] traceur refuse sur cette carte : la vue reste en temps reel\n");
				v.finie = true;
				return nullptr;
			}
			// le lot double tant qu'un appel reste sous 300 ms (relecture des sommes comprise : 33 Mo a 960 x 540, un
			// cout fixe que le lot amortit) et se divise au-dela de 600 ms ; la camera qui bouge le remet a 1 (la vue
			// reste maniable). (17/11 : bornes 30-120 ms puis 80-250 ms, la relecture seule les depassait, le lot
			// restait a 1 echantillon : 167 ech. en 175 images, la fin n'arrivait pas avant que la camera bouge.)
			const float64 ms = (NkChrono::Now() - ta).ToMilliseconds();
			v.msLot = ms;
			if (ms < 300.0 && v.parLot < 64)
				v.parLot *= 2;
			else if (ms > 600.0 && v.parLot > 1)
				v.parLot /= 2;
			if (mutation) {
				for (usize i = 0; i < n * 16u; ++i)
					v.sommes[i] = v.lot[i]; // le compte avance, l'image ne s'affine pas
			} else {
				for (usize i = 0; i < n * 16u; ++i)
					v.sommes[i] += v.lot[i];
			}
			v.spp += done;
			// 4. L'IMAGE : brute pendant l'accumulation (au plus 4 fois par seconde passe les 16 premiers echantillons
			// : la fin de l'image coute autant que le lot), debruitee a la cible
			const bool end = v.spp >= kNkRrViewTarget;
			if (!end && v.spp >= 16 && v.image && (NkChrono::Now() - v.tImage).ToMilliseconds() < 250.0)
				return nullptr;
			v.tImage = NkChrono::Now();
			r.debruiter = end;
			v.rgba.Resize(n * 4u);
			const int32 sppImage = mutation ? done : v.spp;
			if (!NkTcFinaliserSommesRGBA(cam, r, v.sommes.Data(), sppImage, v.rgba.Data()))
				return nullptr;
			v.image = true;
			if (!v.written8 && v.spp >= 8) {
				v.written8 = true;
				NkRrViewWritePng(v, pngPrefix, "8");
			}
			if (end) {
				v.finie = true;
				NkPrintfOutput(
					"[vue-realiste] FIN : %d ech./pixel en %.1f s (%dx%d, dernier lot %d en %.0f ms), debruitee%s\n",
					(int)v.spp, (NkChrono::Now() - v.t0).ToMilliseconds() / 1000.0, (int)v.L, (int)v.H, (int)v.parLot,
					v.msLot, mutation ? " -- MUTATION (lots remplaces, non ajoutes)" : "");
				NkRrViewWritePng(v, pngPrefix, "fin");
				// le banc : la MEME vue rendue d'un coup par la porte de « Rendre l'image » (256 ech., debruitee) -- la
				// vue accumulee doit la rejoindre
				if (pngPrefix && pngPrefix[0]) {
					char c[600];
					NkSnprintf(c, sizeof(c), "%s_%d_ref.png", pngPrefix, (int)v.departs);
					NkTcSettings rr = r;
					rr.spp = kNkRrViewTarget;
					rr.imageSeed = 0;
					rr.debruiter = true;
					NkTcStats st;
					(void)NkTcRendreGPU(dev, cam, rr, c, &st, false);
				}
				NkFflush(NkStdStream::NK_StdStream_Output);
			}
			return v.rgba.Data();
		}

		bool NkRrViewForget(NkRrProgressiveView &v) {
			const bool avait = v.image;
			v.image = false;
			v.finie = false;
			v.spp = 0;
			v.L = v.H = 0;
			v.sommes.Clear();
			v.lot.Clear();
			v.rgba.Clear();
			return avait;
		}

		void NkRrViewWritePng(const NkRrProgressiveView &v, const char *prefix, const char *suffixe) {
			if (!prefix || !prefix[0] || v.rgba.Size() != (usize)v.L * (usize)v.H * 4u)
				return;
			NkImage im = NkImage::Create((uint32)v.L, (uint32)v.H, 4, 0u);
			if (!im.IsValid())
				return;
			for (int32 y = 0; y < v.H; ++y) {
				uint8 *ln = im.RowPtr(y);
				const uint8 *src = v.rgba.Data() + (usize)y * (usize)v.L * 4u;
				for (int32 k = 0; k < v.L * 4; ++k)
					ln[k] = src[k];
			}
			char c[600];
			NkSnprintf(c, sizeof(c), "%s_%d_%s.png", prefix, (int)v.departs, suffixe);
			const bool ok = im.SavePNG(c);
			NkPrintfOutput("[vue-realiste] image %s : %s\n", ok ? "ecrite" : "REFUSEE", c);
		}

	} // namespace renderer
} // namespace nkentseu
