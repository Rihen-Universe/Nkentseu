// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKTAAVERSION_H__
#define __NKENTSEU_NKRENDERER_NKTAAVERSION_H__
/**
 * @file NkTAAVersion.h
 * @brief La version de l'anticrénelage temporel (TAA), lue en un seul endroit par les deux sites qui en
 *        dépendent (format de l'historique, chemin du nuanceur).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkTAAVersion.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (17/11/2026, temps-reel-realiste) LA VERSION DU TAA, lue a UN seul endroit et par les deux sites qui en
// dependent : NkRendererImpl.cpp (le FORMAT de l'historique et de la sortie : RGBA16F en v2, RGBA8 en v1) et
// NkPostProcessStack.cpp (le CHEMIN du nuanceur, p2.z de pp_taa.frag.nksl). Les deux doivent changer ENSEMBLE :
// un nuanceur v2 sur un historique 8 bits, ou l'inverse, serait un troisieme etat que personne n'a mesure.
//   NK_TAA_V1=1 : le TAA d'avant le 17/11 (historique 8 bits, borne min/max RVB, historique bilineaire, ciel
//                 sans historique) -- la CONTRE-EPREUVE du banc du TAA (Sandbox, demo BancTAA), dans le meme
//                 binaire. Absente : le TAA v2.
// -----------------------------------------------------------------------------

#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {

		/// vrai : TAA v2 (historique RGBA16F, boite de variance YCoCg, Catmull-Rom) ; faux : NK_TAA_V1=1
		inline bool NkTAAVersion2() {
			static int32 sV2 = -1;
			if (sV2 < 0) {
				const char *v = env::GetEnvVar("NK_TAA_V1");
				sV2 = (v && v[0] == '1') ? 0 : 1;
			}
			return sV2 == 1;
		}

		/// (18/11/2026) vrai : sous OpenGL, la cible des vecteurs de mouvement est rasterisee
		/// COMME Geometry (pragma « @gl-flip-y » de motion.vert.nksl), donc rangee comme la profondeur ; le TAA et la
		/// sonde d'affichage la lisent par le meme retournement que la profondeur. faux : NK_MOTION_GL_FLIP=0, la
		/// contre-epreuve (NkRender3D::FlushMotionVectors rend la passe a son orientation d'avant, lue comme avant).
		/// Sans effet hors OpenGL.
		inline bool NkMotionLikeGeometryGL() {
			static int32 sOui = -1;
			if (sOui < 0) {
				const char *v = env::GetEnvVar("NK_MOTION_GL_FLIP");
				sOui = (v && v[0] == '0') ? 0 : 1;
			}
			return sOui == 1;
		}

		/// (25/11/2026) un reel positif lu sans la bibliotheque standard (« 0.67 » ou « 0,67 ») ;
		/// -1 si le texte n'en est pas un
		inline float32 NkUpscaleReadReal(const char *v) {
			if (!v || !v[0])
				return -1.f;
			float32 r = 0.f, pas = 0.f;
			bool chiffre = false;
			for (const char *c = v; *c; ++c) {
				if (*c >= '0' && *c <= '9') {
					chiffre = true;
					if (pas > 0.f) {
						r += pas * (float32)(*c - '0');
						pas *= 0.1f;
					} else
						r = r * 10.f + (float32)(*c - '0');
				} else if ((*c == '.' || *c == ',') && pas == 0.f)
					pas = 0.1f;
				else
					return -1.f;
			}
			return chiffre ? r : -1.f;
		}

		/// (25/11/2026) E1, L'AGRANDISSEMENT TEMPOREL (plan du rendu § 14.5, nuanceur PP_TAAU) :
		/// NK_AGRANDIR=<e> (0,25 <= e < 1, ex. 0,6667 : 1920x1080 affiches, 1280x720 calcules) rend la scene a e fois
		/// la taille affichee et la reconstruit a la taille affichee dans la passe du TAA (v2 seul). Absente, hors
		/// bornes, ou sous NK_TAA_V1=1 : 0, et RIEN ne change (chaque image identique au bit, critere_e1.txt, I).
		inline float32 NkUpscaleScale() {
			static float32 sE = -2.f;
			if (sE < -1.5f) {
				sE = NkUpscaleReadReal(env::GetEnvVar("NK_AGRANDIR"));
				if (sE < 0.25f || sE >= 0.999f || !NkTAAVersion2())
					sE = 0.f;
			}
			return sE;
		}

		/// la taille calculee d'un cote affiche (au moins 1)
		inline uint32 NkUpscaleSize(uint32 affiche, float32 e) {
			const uint32 t = (uint32)((float32)affiche * e + 0.5f);
			return t > 0u ? t : 1u;
		}

		/// NK_AGRANDIR_SANS_REJET=1 : E1 sans le rejet par le voisinage (la contre-epreuve du fantome, critere F)
		inline bool NkUpscaleNoRejection() {
			static int32 s = -1;
			if (s < 0) {
				const char *v = env::GetEnvVar("NK_AGRANDIR_SANS_REJET");
				s = (v && v[0] == '1') ? 1 : 0;
			}
			return s == 1;
		}

		/// NK_AGRANDIR_NOYAU=<k> : le noyau de reconstruction exp(-k d^2), d en pixels affiches (0 = le defaut du
		/// nuanceur, 2,29) ; NK_AGRANDIR_PHASES=<n> : le nombre de phases de la gigue (defaut : 8 / e^2 arrondi, 18 a
		/// 2/3)
		inline float32 NkUpscaleKernel() {
			static float32 s = -2.f;
			if (s < -1.5f) {
				s = NkUpscaleReadReal(env::GetEnvVar("NK_AGRANDIR_NOYAU"));
				if (s < 0.f)
					s = 0.f;
			}
			return s;
		}

		/// NK_AGRANDIR_NETTETE=<f> (0 a 1) : la nettete de sortie de E1 (PP_Nettete, a la presentation, jamais dans
		/// l'historique) ; 0 = la presentation d'avant (le Blit). Absente : kNkUpscaleDefaultSharpness.
		/// (25/11, 17 h 20, MESURE maison, D2 « zone de detail » rapportee a l'etire : 0 -> 0,58 / 0,70 / 0,67 ; 0,5 ->
		/// 0,51 / 0,64 / 0,61 ; 1 -> 0,53 / 0,66 / 0,65, trop : elle depasse le natif) : 0,5. Avant : 0 (gardee ici).
		constexpr float32 kNkUpscaleDefaultSharpness = 0.5f;

		inline float32 NkAgrandirNettete() {
			static float32 s = -2.f;
			if (s < -1.5f) {
				s = NkUpscaleReadReal(env::GetEnvVar("NK_AGRANDIR_NETTETE"));
				if (s < 0.f)
					s = kNkUpscaleDefaultSharpness;
				if (s > 1.f)
					s = 1.f;
			}
			return s;
		}

		inline uint32 NkAgrandirPhases(float32 e) {
			const float32 lu = NkUpscaleReadReal(env::GetEnvVar("NK_AGRANDIR_PHASES"));
			if (lu >= 1.f)
				return (uint32)(lu + 0.5f);
			if (e <= 0.f)
				return 8u;
			const uint32 n = (uint32)(8.f / (e * e) + 0.5f);
			return n < 8u ? 8u : (n > 64u ? 64u : n);
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKTAAVERSION_H__
