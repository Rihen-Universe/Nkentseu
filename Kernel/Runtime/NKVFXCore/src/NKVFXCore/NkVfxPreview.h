// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxPreview.h : ce que peint la carte d'un effet .nkvfx dans le navigateur de contenu (instantané, résumé, effet
// neuf).

/**
 * @file NkVfxPreview.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'aperçu d'un effet sans hôte ni dessin : un instantané de ses particules, son résumé en clair, l'effet neuf.
 * @defgroup VfxPreview Aperçu d'un effet
 * @ingroup NKVFXCore
 *
 * L'instantané est calculé en forme close (aucune simulation pas à pas, aucun état gardé) : assez pour reconnaître
 * un feu d'une fumée ou d'une pluie sur 64 px. Déterministe (même système, mêmes octets), sans allocation (la sortie
 * vient de l'appelant). Repère : y vers le haut ; `gravity` > 0 tire vers le bas, `drag` en 1/s.
 *
 * @note Le détail (le régime établi, la répartition entre émetteurs, le mouvement sous gravité et frein) :
 *       Docs/reference/fr/NKVFXCore/NkVfxPreviewPoint.md. Banc : tests/test_preview.cpp (critères A1 à A5).
 */

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__
#define __NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxFormat.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// L'instantané
		// ---------------------------------------------------------------------

		/**
		 * @brief Le nombre de points d'un instantané quand l'appelant n'en veut pas moins (une vignette de carte).
		 * @ingroup VfxPreview
		 */
		constexpr uint32 NK_VFX_PREVIEW_POINTS = 192u;

		/**
		 * @struct NkVfxPreviewPoint
		 * @brief Une particule de l'instantané, dans le repère de l'effet (y vers le haut).
		 * @ingroup VfxPreview
		 */
		struct NkVfxPreviewPoint {
				float32 x = 0.f;	   ///< la position horizontale
				float32 y = 0.f;	   ///< la position verticale (vers le haut)
				float32 radius = 0.f;  ///< la moitié de la taille de la particule à son âge
				uint32 color = 0u;	   ///< RGBA (0xRRGGBBAA) à son âge
				uint8 emitter = 0u;	   ///< l'indice de son émetteur
				uint8 shape = 0u;	   ///< NkVfxShape de son émetteur
				bool additive = false; ///< mélange additif (une lueur), sinon alpha
		};

		/**
		 * @struct NkVfxPreviewBox
		 * @brief La boîte qui contient tous les points, rayons compris.
		 * @note Vide quand x0 > x1 (c'est la valeur par défaut).
		 * @ingroup VfxPreview
		 */
		struct NkVfxPreviewBox {
				float32 x0 = 1.f; ///< le bord gauche
				float32 y0 = 1.f; ///< le bord bas
				float32 x1 = 0.f; ///< le bord droit
				float32 y1 = 0.f; ///< le bord haut
		};

		/**
		 * @fn NkVfxSnapshot
		 * @brief Calcule l'instantané d'un effet à un instant de son régime établi.
		 * @param s Le système à montrer.
		 * @param output Reçoit les points, dans l'ordre des émetteurs.
		 * @param max Le plus de points à écrire dans `output`.
		 * @param box Facultative : reçoit la boîte des points (vide si aucun point).
		 * @return Le nombre de points écrits ; 0 si `output` est nul, si `max` est nul ou si aucun émetteur n'émet.
		 * @note Les points se répartissent entre émetteurs selon leur régime (débit x vie moyenne, borné par leur
		 *       plafond) ; un émetteur qui émet a toujours au moins un point.
		 * @ingroup VfxPreview
		 */
		uint32 NkVfxSnapshot(const NkVfxSystem &s, NkVfxPreviewPoint *output, uint32 max,
							 NkVfxPreviewBox *box = nullptr) noexcept;

		// ---------------------------------------------------------------------
		// Le résumé
		// ---------------------------------------------------------------------

		/**
		 * @struct NkVfxSummary
		 * @brief Ce qu'un effet contient : ses émetteurs et ses modules présents.
		 * @ingroup VfxPreview
		 */
		struct NkVfxSummary {
				uint32 emitters = 0u;	 ///< le nombre d'émetteurs (borné par NK_VFX_EMITTERS_MAX)
				uint32 trails = 0u;		 ///< émetteurs dont la traînée est présente
				uint32 lights = 0u;		 ///< émetteurs dont la lumière émise est présente
				uint32 distortions = 0u; ///< émetteurs dont la distorsion est présente
				uint32 cap = 0u;		 ///< le plafond de particules du système
				NkVfxDimension dimension = NkVfxDimension::NK_VfxDimension_2D; ///< la dimension du système
		};

		/**
		 * @fn NkVfxSummarize
		 * @brief Compte les émetteurs d'un effet et ses modules présents.
		 * @param s Le système à résumer.
		 * @return Le résumé de `s`.
		 * @ingroup VfxPreview
		 */
		NkVfxSummary NkVfxSummarize(const NkVfxSystem &s) noexcept;

		/**
		 * @fn NkVfxDescribe
		 * @brief Écrit le résumé en clair : « 1 émetteur », « 3 émetteurs · traînée, lumière, distorsion », « aucun
		 * émetteur ».
		 * @param s Le système à décrire.
		 * @param buffer Reçoit le texte UTF-8 terminé par un zéro.
		 * @param capacity La taille de `buffer`, zéro final compris.
		 * @return La longueur écrite ; 0 si `buffer` est nul ou si le texte ne tient pas (le tampon reçoit alors une
		 *         chaîne vide).
		 * @note Un module est cité s'il est présent dans AU MOINS un émetteur, dans l'ordre traînée, lumière,
		 * distorsion.
		 * @ingroup VfxPreview
		 */
		uint32 NkVfxDescribe(const NkVfxSystem &s, char *buffer, uint32 capacity) noexcept;

		// ---------------------------------------------------------------------
		// L'effet neuf
		// ---------------------------------------------------------------------

		/**
		 * @fn NkVfxNewEffect
		 * @brief Remplit l'effet que « Nouvel effet » écrit : un émetteur « etincelles » d'étincelles orangées qui
		 * montent.
		 * @param output Reçoit l'effet ; le reste garde les valeurs par défaut du format.
		 * @ingroup VfxPreview
		 */
		void NkVfxNewEffect(NkVfxSystem &output) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__
