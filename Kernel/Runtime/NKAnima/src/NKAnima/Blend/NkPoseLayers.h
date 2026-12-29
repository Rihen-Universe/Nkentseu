#pragma once

#ifndef __NKENTSEU_NKANIMA_NKPOSELAYERS_H__
#define __NKENTSEU_NKANIMA_NKPOSELAYERS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Blend/NkPoseLayers.h — LA PILE DE COUCHES DE POSES FABRIQUEES (13/10/2026).
//
// D'OU VIENT CE FICHIER. Les couches de NkAnimController (NkAnimMix.h) melangent des
// CLIPS, pilotes par des machines a etats. Le patient virtuel de PV3DE, lui, fabrique
// ses gestes : une image d'un mouvement de l'artiste qu'il echantillonne lui-meme,
// un poing, une tete tournee. Ce sont des POSES, pas des clips, et le controleur ne
// les prend pas. Cette pile les prend.
//
// LA REGLE. Une BASE, puis des couches, dans l'ordre :
//   - REMPLACEMENT : la pose en cours va vers celle de la couche, a son poids, os par
//     os (NkBlendPose). Une couche posee APRES l'emporte sur les precedentes : l'ordre
//     EST la priorite ;
//   - ADDITIF : l'ecart de la couche s'ajoute a la pose en cours, a son poids
//     (NkApplyAdditive ; l'ecart se fabrique par NkMakeAdditive).
// Chaque couche a un poids par os facultatif (un masque : « le bras droit seul »).
// A poids 0 une couche ne touche a rien, au bit pres.
//
// CE QUE LA PILE NE FAIT PAS : elle ne resout rien (ni IK, ni equilibre). Un geste
// dont le poids deplace une CIBLE (une main qui va vers une zone) n'est pas un
// melange de poses : le melanger ici ferait aller la main en arc dans l'espace des
// articulations au lieu d'aller droit. L'hote garde ces gestes-la.
// =============================================================================

/**
 * @file NkPoseLayers.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La pile de couches de pose : des couches de remplacement ou additives, pondérées par couche et par os,
 *        posées sur une pose de base.
 * @ingroup NKAnima
 */

#include "NKAnima/Blend/NkAnimMix.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le mode d'une couche : elle remplace la pose en dessous (NK_PoseLayerMode_Override) ou s'y ajoute
		 *        (NK_PoseLayerMode_Additive).
		 * @ingroup NKAnima
		 */
		enum class NkPoseLayerMode : uint8 { NK_PoseLayerMode_Override = 0, NK_PoseLayerMode_Additive };

		/**
		 * @brief UNE COUCHE : une pose fabriquee par l'hote, son poids, un poids par os.
		 */
		struct NkPoseLayer {
				NkString name;
				NkPoseLayerMode mode = NkPoseLayerMode::NK_PoseLayerMode_Override;
				float32 weight = 1.f;		   ///< 0 : la couche ne touche a rien
				NkAnimPose pose;			   ///< REMPLACEMENT : la pose visee ; ADDITIF : l'ecart a ajouter
				NkVector<float32> boneWeights; ///< un poids par os (vide : tous a 1)
		};

		/**
		 * @brief LA PILE. Les couches sont evaluees dans l'ordre ou elles ont ete ajoutees.
		 */
		class NkPoseLayerStack {
			public:
				/**
				 * @brief Retire toutes les couches.
				 */
				void Clear() {
					mLayers.Clear();
				}

				/**
				 * @brief Ajoute une couche au-dessus des autres ; la référence rendue se remplit sur place.
				 * @param name Le nom de la couche.
				 * @param mode Remplacement (par défaut) ou additif.
				 * @param weight Le poids de la couche, de 0 (elle ne touche à rien) à 1.
				 * @return La couche ajoutée ; la référence reste valide jusqu'au prochain Add ou Clear.
				 */
				NkPoseLayer &Add(const char *name, NkPoseLayerMode mode = NkPoseLayerMode::NK_PoseLayerMode_Override,
								 float32 weight = 1.f);

				/**
				 * @brief Le nombre de couches.
				 * @return Le nombre de couches.
				 */
				[[nodiscard]] uint32 Count() const {
					return (uint32)mLayers.Size();
				}

				/**
				 * @brief La couche `i`, de la plus basse (0) à la plus haute.
				 * @param i L'indice de la couche, inférieur à Count().
				 * @return La couche, modifiable.
				 */
				[[nodiscard]] NkPoseLayer &Layer(uint32 i) {
					return mLayers[i];
				}

				/**
				 * @brief La couche `i`, de la plus basse (0) à la plus haute.
				 * @param i L'indice de la couche, inférieur à Count().
				 * @return La couche, en lecture.
				 */
				[[nodiscard]] const NkPoseLayer &Layer(uint32 i) const {
					return mLayers[i];
				}

				/**
				 * @brief Évalue la pile : `out` reçoit la base, puis chaque couche de bas en haut.
				 * @param base La pose de base.
				 * @param out La pose finale ; peut être la même pose que `base`.
				 */
				void Evaluate(const NkAnimPose &base, NkAnimPose &out) const;

				/**
				 * @brief Qui tient cet os : la part finale de chaque couche de remplacement sur l'os `bone`, et celle
				 * de la base, dont la somme vaut 1. La part d'une couche de remplacement est ce qu'il reste d'elle
				 * après les remplacements posés au-dessus ; une couche additive reçoit son poids sur cet os, sans rien
				 * retirer aux autres.
				 * @param bone L'indice de l'os.
				 * @param parts Reçoit une part par couche, dans l'ordre des couches.
				 * @param basePart Reçoit la part de la base.
				 */
				void Contributions(uint32 bone, NkVector<float32> &parts, float32 &basePart) const;

			private:
				NkVector<NkPoseLayer> mLayers;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKPOSELAYERS_H__
