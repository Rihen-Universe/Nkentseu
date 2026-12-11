// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxLumieresEmises.h
// =============================================================================
// Description :
//   LES LUMIÈRES ÉMISES EN 3D (10/12/2026, vfx-4). Le premier usage de NKVFXCore par NKVFX : des centaines de braises
//   d'une scène 3D ne peuvent pas être des centaines de lumières du renderer. On les REGROUPE sur le plan horizontal
//   (x, z) par le noyau sans hôte (vfx::NkVfxRegrouperEmissions, le même calcul que le dessin léger 2D) : un groupe
//   devient UNE lumière ponctuelle, au barycentre de l'énergie de ses braises sur le plan, de la somme de leur énergie.
//   L'énergie est CONSERVÉE quand le plafond de lumières mord (le noyau verse un groupe écarté dans le plus proche).
//
// Caractéristiques :
//   - LA HAUTEUR : toutes les lumières d'un appel prennent la hauteur moyenne des braises, pondérée par leur énergie
//     (un appel = un émetteur, un feu : ses braises sont à peu près au même niveau). La hauteur PAR GROUPE viendra avec
//     la 3D du noyau (lot 5 de Tests/agents_14-10/PLAN_vfx.md) : ce n'est pas un oubli, c'est nommé ici.
//   - Cet en-tête n'inclut RIEN de NKVFXCore : un consommateur qui liste ses chemins d'inclusion à la main (Noge.jenga)
//     n'a rien à changer ; seul le .cpp appelle le noyau, et l'édition de liens suit le registre.
//   - Déterministe, sans allocation : au plus NK_VFX_BRAISES_3D_MAX braises lues par appel (le reste est COMPTÉ, jamais
//     perdu en silence), au plus NK_VFX_LUMIERES_3D_MAX lumières rendues.
//
// Banc : tests/test_lumieres_emises.cpp (NKVFX_Tests, critères L1 à L4 ; contre-épreuves NK_WS_MUTATION=
//   vfx-lumieres-axes et vfx-lumieres-hauteur).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFX_NKVFXLUMIERESEMISES_H__
#define __NKENTSEU_NKVFX_NKVFXLUMIERESEMISES_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		/// Une braise 3D qui émet : sa position (y vers le HAUT) et son énergie (couleur linéaire x intensité x alpha).
		struct NkVfxEmission3D {
				float32 x = 0.f;
				float32 y = 0.f;
				float32 z = 0.f;
				float32 r = 0.f;
				float32 g = 0.f;
				float32 b = 0.f;
		};

		/// Une lumière ponctuelle tirée d'un groupe de braises.
		struct NkVfxLumiere3D {
				float32 x = 0.f; ///< barycentre de l'énergie sur le plan
				float32 y = 0.f; ///< hauteur moyenne pondérée des braises de l'appel
				float32 z = 0.f;
				float32 r = 0.f; ///< somme des énergies
				float32 g = 0.f;
				float32 b = 0.f;
				uint32 nb = 0u;	 ///< braises du groupe (fusions comprises)
		};

		/// Le compte d'un appel : rien ne disparaît sans être compté.
		struct NkVfxBilanLumieres3D {
				uint32 braises = 0u;	///< braises retenues par le noyau (énergie > 0)
				uint32 refusees = 0u;	///< braises au-delà de NK_VFX_BRAISES_3D_MAX (non lues)
				uint32 lumieres = 0u;	///< lumières rendues
				uint32 fusionnees = 0u; ///< groupes écartés par le plafond, versés dans le plus proche gardé
				uint32 debordees = 0u;	///< braises tombées hors du travail du noyau (trop de cellules)
		};

		/// Les braises lues en un appel (le tampon de conversion tient sur la pile).
		constexpr uint32 NK_VFX_BRAISES_3D_MAX = 1024u;
		/// Les lumières rendues en un appel (le travail du noyau en suit 64 cellules).
		constexpr uint32 NK_VFX_LUMIERES_3D_MAX = 64u;

		/// Regroupe `n` braises par cellules carrées de `cellule` sur le plan (x, z) et écrit au plus `max` lumières dans
		/// `sortie` (rangées par cellule : z puis x). Rend le nombre de lumières.
		uint32 NkVfxLumieresDesBraises(const NkVfxEmission3D *braises, uint32 n, float32 cellule, NkVfxLumiere3D *sortie,
									   uint32 max, NkVfxBilanLumieres3D *bilan = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFX_NKVFXLUMIERESEMISES_H__
