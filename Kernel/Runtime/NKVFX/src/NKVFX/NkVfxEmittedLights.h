/**
 * @file NkVfxEmittedLights.h
 * @brief Les lumières émises en 3D : des centaines de braises deviennent quelques lumières ponctuelles.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkvfx-lumieres-emises.md
 * @ingroup NKVFX
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKVFX_NKVFXEMITTEDLIGHTS_H__
#define __NKENTSEU_NKVFX_NKVFXEMITTEDLIGHTS_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		/**
		 * @struct NkVfxEmission3D
		 * @brief Une braise 3D qui émet : sa position (y vers le HAUT) et son énergie (couleur linéaire x intensité x
		 *        alpha).
		 */
		struct NkVfxEmission3D {
				float32 x = 0.f; ///< position ; y vers le haut
				float32 y = 0.f; ///< hauteur de la braise (vers le haut)
				float32 z = 0.f; ///< profondeur de la braise
				float32 r = 0.f; ///< énergie par canal ; une braise d'énergie nulle n'est pas retenue
				float32 g = 0.f; ///< énergie verte
				float32 b = 0.f; ///< énergie bleue
		};

		/**
		 * @struct NkVfxLight3D
		 * @brief Une lumière ponctuelle tirée d'un groupe de braises.
		 */
		struct NkVfxLight3D {
				float32 x = 0.f; ///< barycentre de l'énergie sur le plan
				float32 y = 0.f; ///< hauteur moyenne pondérée des braises de l'appel
				float32 z = 0.f; ///< profondeur du barycentre
				float32 r = 0.f; ///< somme des énergies
				float32 g = 0.f; ///< somme des énergies vertes
				float32 b = 0.f; ///< somme des énergies bleues
				uint32 count = 0u; ///< braises du groupe (fusions comprises)
		};

		/**
		 * @struct NkVfxLightStats3D
		 * @brief Le compte d'un appel : rien ne disparaît sans être compté.
		 */
		struct NkVfxLightStats3D {
				uint32 embers = 0u;		///< braises retenues par le noyau (énergie > 0)
				uint32 rejected = 0u;	///< braises au-delà de NK_VFX_EMBERS_3D_MAX (non lues)
				uint32 lights = 0u;		///< lumières rendues
				uint32 merged = 0u;		///< groupes écartés par le plafond, versés dans le plus proche gardé
				uint32 overflowed = 0u; ///< braises tombées hors du travail du noyau (trop de cellules)
		};

		/** @brief Les braises lues en un appel (le tampon de conversion tient sur la pile). */
		constexpr uint32 NK_VFX_EMBERS_3D_MAX = 1024u;
		/** @brief Les lumières rendues en un appel (le travail du noyau en suit 64 cellules). */
		constexpr uint32 NK_VFX_LIGHTS_3D_MAX = 64u;

		/**
		 * @fn NkVfxLightsFromEmbers
		 * @brief Regroupe des braises par cellules carrées sur le plan (x, z) ; chaque groupe devient une lumière.
		 * @param embers Les braises ; nul : aucune lumière.
		 * @param n Leur nombre ; au-delà de NK_VFX_EMBERS_3D_MAX, le reste est compté dans `rejected`, non lu.
		 * @param cell Le côté d'une cellule, dans l'unité des positions.
		 * @param output Reçoit les lumières, rangées par cellule (z puis x) ; nul : aucune lumière.
		 * @param max La capacité de `output`, bornée à NK_VFX_LIGHTS_3D_MAX.
		 * @param stats Reçoit le compte de l'appel, s'il est fourni.
		 * @return Le nombre de lumières écrites.
		 * @note L'énergie est conservée quand le plafond mord ; toutes les lumières prennent la hauteur moyenne des
		 *       braises, pondérée par leur énergie.
		 */
		uint32 NkVfxLightsFromEmbers(const NkVfxEmission3D *embers, uint32 n, float32 cell, NkVfxLight3D *output,
									 uint32 max, NkVfxLightStats3D *stats = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFX_NKVFXEMITTEDLIGHTS_H__
