// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxPreview.h
// =============================================================================
// Description :
//   L'APERÇU D'UN EFFET .nkvfx (11/12/2026, vfx-6). Rodolf (11/12) : « il aura sa propre carte dans les moteur? », « je
//   parlais de sa carte dans le content browser ». La carte d'un effet dans le navigateur de contenu montre l'effet
//   LUI-MÊME, pas une icône générique : ce fichier calcule ce qu'elle peint, sans hôte ni dessin.
//   - L'INSTANTANÉ : les particules d'un système à un instant de leur régime établi, en FORME CLOSE (aucune simulation
//     pas à pas, aucun état) : chaque particule a un âge réparti sur sa vie, une position tirée de la zone, une vitesse
//     tirée de la direction et de la dispersion, puis le mouvement exact sous gravité et frein ; la taille et la couleur
//     suivent la vie (début, milieu, fin). Assez pour reconnaître un feu d'une fumée ou d'une pluie sur 64 px.
//   - LE RÉSUMÉ : ce que l'effet contient, en clair (« 2 émetteurs · traînée, lumière »), pour la bulle de la carte et
//     l'annonce du double-clic.
//   - L'EFFET NEUF : ce que « Nouvel effet » écrit (un émetteur d'étincelles qui montent), valide et lisible.
//
// Caractéristiques :
//   - DÉTERMINISTE : même système, mêmes octets en sortie (le tirage vient des graines du système et de l'émetteur).
//   - SANS ALLOCATION : la sortie est fournie par l'appelant ; rien n'est gardé d'un appel à l'autre.
//   - Repère : y vers le HAUT (celui des scènes 2D d'Unkeny) ; `gravite` > 0 tire vers le BAS (-y), négative elle fait
//     monter (la fumée) ; `frein` en 1/s (la vitesse décroît en exp(-frein·t)).
//
// Banc : tests/test_preview.cpp (NKVFXCore_Tests, critères A1 à A5).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__
#define __NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__

#include "NKCore/NkTypes.h"
#include "NKVFXCore/NkVfxFormat.h"

namespace nkentseu {
	namespace vfx {

		/// Le nombre de points d'un instantané quand l'appelant n'en veut pas moins (une vignette de carte).
		constexpr uint32 NK_VFX_PREVIEW_POINTS = 192u;

		/// Une particule de l'instantané, dans le repère de l'effet (y vers le haut).
		struct NkVfxPreviewPoint {
				float32 x = 0.f;
				float32 y = 0.f;
				float32 radius = 0.f;   ///< la moitié de la taille de la particule à son âge
				uint32 color = 0u;   ///< RGBA (0xRRGGBBAA) à son âge
				uint8 emitter = 0u;   ///< l'indice de son émetteur
				uint8 shape = 0u;	   ///< NkVfxShape de son émetteur
				bool additive = false;  ///< mélange additif (une lueur), sinon alpha
		};

		/// La boîte qui contient tous les points, rayons compris (vide : x0 > x1).
		struct NkVfxPreviewBox {
				float32 x0 = 1.f;
				float32 y0 = 1.f;
				float32 x1 = 0.f;
				float32 y1 = 0.f;
		};

		/// L'instantané de `s` : au plus `max` points dans `sortie`, répartis entre les émetteurs selon leur régime
		/// (débit x vie moyenne, borné par leur plafond), dans l'ordre des émetteurs. `boite` (facultative) reçoit leur
		/// boîte. Rend le nombre de points écrits (0 : aucun émetteur, ou `max` nul).
		uint32 NkVfxSnapshot(const NkVfxSystem &s, NkVfxPreviewPoint *output, uint32 max,
							   NkVfxPreviewBox *box = nullptr) noexcept;

		/// Ce qu'un effet contient.
		struct NkVfxSummary {
				uint32 emitters = 0u;
				uint32 trails = 0u;	 ///< émetteurs dont la traînée est présente
				uint32 lights = 0u;	 ///< émetteurs dont la lumière émise est présente
				uint32 distortions = 0u; ///< émetteurs dont la distorsion est présente
				uint32 cap = 0u;
				NkVfxDimension dimension = NkVfxDimension::NK_2D;
		};
		NkVfxSummary NkVfxSummarize(const NkVfxSystem &s) noexcept;

		/// Le résumé en clair dans `tampon` (UTF-8, zéro final compris dans `capacite`) : « 1 émetteur », « 3 émetteurs
		/// · traînée, lumière, distorsion », « aucun émetteur ». Les modules sont ceux d'AU MOINS un émetteur, dans cet
		/// ordre. Rend la longueur écrite (0 : le texte ne tient pas, le tampon reçoit une chaîne vide).
		uint32 NkVfxDescribe(const NkVfxSystem &s, char *buffer, uint32 capacity) noexcept;

		/// L'effet NEUF : un émetteur « etincelles » (des étincelles orangées qui montent et s'éteignent), le reste aux
		/// valeurs par défaut du format.
		void NkVfxNewEffect(NkVfxSystem &output) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXPREVIEW_H__
