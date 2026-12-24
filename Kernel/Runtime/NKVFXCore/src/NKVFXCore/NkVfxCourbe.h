// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxCurve.h
// =============================================================================
// Description :
//   LES COURBES DANS LE TEMPS d'un effet (11/12/2026, vfx-7, lot 2 de Tests/agents_14-10/PLAN_vfx.md, section 3) :
//   la taille, la vitesse et la rotation d'une particule sur sa vie, et son DÉGRADÉ (couleur et alpha). Des CLÉS
//   (instant, valeur) et une INTERPOLATION ; une seule famille de courbes, portée par NKVFXCore lui-même : celle de
//   NkAnima n'est pas tirée (NKVFXCore ne dépend de rien de graphique ni d'animation, voir NKVFXCore.jenga).
//   - L'instant `t` est l'âge RELATIF de la particule, de 0 (naissance) à 1 (mort).
//   - Trois interpolations : PALIER (la valeur de la clé de gauche, jusqu'à la suivante), LINÉAIRE, LISSE (smoothstep
//     entre deux clés : tangentes nulles aux clés, aucun dépassement, la courbe reste entre ses deux clés).
//   - Avant la première clé : sa valeur ; après la dernière : la sienne. Une clé est atteinte AU BIT près (l'instant
//     d'une clé ouvre son segment, où la valeur part de la clé elle-même).
//
// Caractéristiques :
//   - DÉTERMINISTE, SANS ALLOCATION, SANS HÔTE : des tableaux de taille fixe, NKCore seulement.
//   - Une courbe VALIDE a 1 à NK_VFX_KEYS_MAX clés, d'instants dans [0, 1], strictement croissants. Le format refuse
//     une courbe invalide (lecture et écriture, voir NkVfxFormat.h) ; l'évaluation d'une courbe sans clé rend 0.
//
// Banc : tests/test_courbe.cpp (NKVFXCore_Tests, critères C1 à C6).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXCURVE_H__
#define __NKENTSEU_NKVFXCORE_NKVFXCURVE_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace vfx {

		/// Les clés d'une courbe ou d'un dégradé (huit suffisent à une taille qui gonfle puis retombe, à un feu qui
		/// passe du blanc au rouge puis au noir).
		constexpr uint32 NK_VFX_KEYS_MAX = 8u;

		enum class NkVfxInterpolation : uint8 { NK_VfxInterpolation_Step = 0, NK_VfxInterpolation_Linear = 1, NK_VfxInterpolation_Smooth = 2 };

		struct NkVfxKey {
				float32 t = 0.f; ///< [0, 1] l'âge relatif
				float32 v = 0.f;
		};

		/// Une courbe de valeurs réelles sur la vie.
		struct NkVfxCurve {
				bool present = false; ///< le module est actif (une ligne dans le texte)
				NkVfxInterpolation mode = NkVfxInterpolation::NK_VfxInterpolation_Linear;
				uint32 count = 0u;
				NkVfxKey keys[NK_VFX_KEYS_MAX];
		};

		struct NkVfxColorKey {
				float32 t = 0.f;
				uint32 color = 0u; ///< RGBA (0xRRGGBBAA)
		};

		/// Un dégradé de couleurs RGBA sur la vie (l'alpha en est une composante comme les autres).
		struct NkVfxGradient {
				bool present = false;
				NkVfxInterpolation mode = NkVfxInterpolation::NK_VfxInterpolation_Linear;
				uint32 count = 0u;
				NkVfxColorKey keys[NK_VFX_KEYS_MAX];
		};

		/// Vrai si la courbe a 1 à NK_VFX_KEYS_MAX clés d'instants dans [0, 1], strictement croissants (un NaN n'y
		/// est jamais), et un mode connu.
		bool NkVfxCurveValid(const NkVfxCurve &c) noexcept;
		bool NkVfxGradientValid(const NkVfxGradient &d) noexcept;

		/// La valeur de la courbe à l'âge relatif `t` (hors de [0, 1] ou NaN : la clé du bord ; sans clé : 0).
		float32 NkVfxEvaluate(const NkVfxCurve &c, float32 t) noexcept;

		/// La couleur du dégradé à l'âge relatif `t` : chaque composante interpolée, arrondie au plus proche (sans
		/// clé : 0, noir transparent).
		uint32 NkVfxEvaluate(const NkVfxGradient &d, float32 t) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXCURVE_H__
