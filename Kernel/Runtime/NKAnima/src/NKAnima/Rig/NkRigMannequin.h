#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRIGMANNEQUIN_H__
#define __NKENTSEU_NKANIMA_NKRIGMANNEQUIN_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Rig/ — le rig 3D : armature editable (tete/queue/roulis), rig automatique, document du rig.
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/Rig/NkRigMannequin.h
// DESCRIPTION: des MANNEQUINS DE TEST, fabriques par le calcul : un maillage
//   SANS squelette, ferme et d'un seul tenant, sur lequel le rig automatique
//   et les poids automatiques s'eprouvent (bancs, captures, premier essai dans
//   NkAnimaEditor).
//
//   Un mannequin d'atelier, pas un personnage : des volumes lisses (capsules et
//   ellipsoides fondus), une tete en oeuf SANS visage -- aucun trait, donc aucun
//   trait « ethnique ». La surface est extraite d'une fonction de distance
//   (« surface nets ») : un seul maillage etanche, ce qu'aucune union de
//   primitives separees ne donnerait.
// -----------------------------------------------------------------------------

/**
 * @file NkRigMannequin.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Des mannequins de test fabriqués par le calcul : un maillage sans squelette, fermé et d'un seul tenant, pour
 *        éprouver le rig et les poids automatiques.
 * @ingroup NKAnima
 */

#include "NKAnima/Skin/NkSkinMesh.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le genre de mannequin : humanoïde en T, humanoïde en A, ou quadrupède.
		 * @ingroup NKAnima
		 */
		enum class NkMannequinKind : uint8 {
			NK_MannequinKind_Humanoid_T = 0, ///< debout, bras a l'horizontale (pose en T), 1,75 de haut
			NK_MannequinKind_Humanoid_A,	 ///< debout, bras a 40 deg sous l'horizontale (pose en A)
			NK_MannequinKind_Quadruped,		 ///< un quadrupede (chien d'atelier), tete vers +Z
			NK_MannequinKind_Count
		};

		/**
		 * @brief Fabrique un mannequin : positions, triangles, normales et topologie, extraits d'une fonction de
		 * distance.
		 * @param kind Le genre de mannequin.
		 * @param out Le maillage rempli (son contenu précédent est remplacé).
		 * @param resolution Le nombre de cellules sur la hauteur : 64 à 160 conseillé, ramené entre 32 et 220.
		 * @return true si le maillage a des triangles ; false si l'extraction n'en a donné aucun.
		 * @ingroup NKAnima
		 */
		bool NkMakeMannequin(NkMannequinKind kind, NkSkinMesh &out, uint32 resolution = 96);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRIGMANNEQUIN_H__
