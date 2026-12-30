/**
 * @file NkProgressiveView.h
 * @brief (25/12/2026) LA VUE QUI S'AFFINE AU TRACEUR, SANS L'APPLICATION
 * @details Le mode « Réaliste » de la vue de l'application 3D (17/11/2026) : tant que la caméra et la scène ne
 *          bougent pas, le traceur sur la carte AJOUTE des échantillons à ceux de la vue ; l'image s'affine ; à la cible
 *          (kNkRrViewTarget échantillons par pixel), le débruiteur passe une fois et le traceur s'arrête. La caméra ou la taille
 *          changent : tout repart de zéro.
 *
 *          Cette partie ne dépend pas de l'application : elle vivait dans NkRealisticRender.cpp (NkRealisteVueTick) et remonte
 *          ici (lot 3 de FUSION_CRAFT_MODELEUR.md) pour servir à toute application qui a une scène préparée par NkTcPrepare et
 *          un dispositif de calcul (Noge, NKScena...). L'application garde ce qui est à elle : sa scène (préparée à l'entrée du
 *          mode et à chaque génération), sa caméra, la taille de sa vue, ses réglages (argile, lucioles).
 *
 *          Le banc (inchangé) : NK_VUE_REALISTE_PNG=<préfixe> dans l'application, qui passe le préfixe ici :
 *          <préfixe>_<départ>_8.png (8 échantillons, brute), _fin.png (finie), _ref.png (la même vue rendue d'un coup à la
 *          cible, débruitée). La contre-épreuve : `mutation` (chaque lot REMPLACE les sommes au lieu de s'y ajouter : l'image ne
 *          s'affine plus).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPROGRESSIVEVIEW_H__
#define __NKENTSEU_NKRENDERER_NKPROGRESSIVEVIEW_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKTime/NkChrono.h"
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"

namespace nkentseu {
	class NkIDevice;

	namespace renderer {

		/// @brief La taille de travail la plus large (la vue est étirée à l'affichage).
		constexpr int32 kNkRrViewMaxWidth = 960;
		/// @brief Les échantillons par pixel avant le débruiteur.
		constexpr int32 kNkRrViewTarget = 256;

		/// @brief L'état de la vue progressive : les sommes du traceur (4 sections de L x H vec4, celles de
		///        NkTcSommesGPU),
		/// ajoutées d'un lot à l'autre, et l'image finie (RGBA 8 bits).
		struct NkRrProgressiveView {
				float32 sig[7] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}; ///< la signature de la caméra du départ
				int32 L = 0, H = 0; ///< Largeur et hauteur de travail.
				NkVector<float32> sommes; ///< Sommes accumulées du traceur.
				NkVector<float32> lot; ///< Tampon du lot courant.
				NkVector<uint8> rgba; ///< Image finie, en RVBA 8 bits.
				/// @brief Échantillons par pixel atteints, graine, taille d'un lot et nombre de départs.
				int32 spp = 0, seed = 1, parLot = 1, departs = 0;
				/// @brief Vrai quand le calcul est fini, quand une image existe, et quand elle a été écrite en 8 bits.
				bool finished = false, image = false, written8 = false;
				NkElapsedTime t0, tImage; ///< Chronomètres du départ et de la dernière image.
				float64 msLot = 0.0; ///< la durée du dernier lot (journal)
		};

		/// @brief La taille de travail d'une vue de vw x vh pixels : au plus kNkRrViewMaxWidth de large, les
		///        proportions
		/// gardées.
		void NkRrViewWorkSize(uint32 vw, uint32 vh, int32 &L, int32 &H);

		/// @brief La caméra (signature `sig`, 7 nombres) ou la taille ont changé : les sommes repartent de zéro (un
		///        nouveau
		/// départ). Rend vrai si un départ a eu lieu.
		bool NkRrViewRestartIfMoved(NkRrProgressiveView &v, int32 L, int32 H, const float32 sig[7]);

		/// @brief UN LOT : `r` porte les réglages de l'application (exposition, argile, lucioles, préparation gardée) ;
		///        le
		/// nombre d'échantillons du lot et sa graine sont posés ici. Le lot est ajouté aux sommes, puis l'image est
		/// finie si c'est l'heure (au plus 4 fois par seconde passé les 16 premiers échantillons ; débruitée à la
		/// cible). `pngPrefix` : le préfixe du banc (nul : aucune image écrite). Rend l'image RGBA (v.L x v.H), ou nul
		/// (rien de neuf, vue finie, ou traceur refusé : alors v.finie est vrai).
		const uint8 *NkRrViewAdvance(NkRrProgressiveView &v, NkIDevice *dev, const NkTcCamera &cam, NkTcSettings r,
									 const char *pngPrefix, bool mutation);

		/// @brief Le mode est quitté : les sommes et l'image tombent. Rend vrai s'il y avait une image.
		bool NkRrViewForget(NkRrProgressiveView &v);

		/// @brief L'image du banc : <prefixe>_<départ>_<suffixe>.png (rien si le préfixe est nul ou vide, ou l'image
		/// incomplète).
		void NkRrViewWritePng(const NkRrProgressiveView &v, const char *prefix, const char *suffixe);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPROGRESSIVEVIEW_H__
