#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXLOOK_H__
#define __NKENTSEU_NKGRAPH_NKTEXLOOK_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexLook.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// REGARDER UNE MATIERE (16/12/2026). Un modele qui lit les images recoit l'apercu ; un modele qui ne
// les lit pas recoit ce qu'on y voit, en mots et en nombres : les couleurs dominantes, clair ou
// sombre, la taille du motif, le relief, la surface, la couture, et ce qui a change.
//
// Des mesures sur les quatre cartes, au processeur : ni reseau, ni fenetre, ni carte graphique.

#include "NKTexture/NkTexGraph.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @struct NkTexDominant
		 * @brief Une couleur dominante d'une matiere, et la part de la tuile qu'elle couvre.
		 * @ingroup NKTexture
		 */
		struct NkTexDominant {
				float32 lin[3] = {0.f, 0.f, 0.f}; ///< la couleur, lineaire
				float32 part = 0.f;				  ///< 0..1
		};

		/**
		 * @struct NkTexMeasures
		 * @brief Ce qu'on voit d'une matiere, en nombres : couleurs, clarte, surface, relief, motif, couture.
		 * @ingroup NKTexture
		 */
		struct NkTexMeasures {
				NkVector<NkTexDominant> colors; ///< de la plus etendue a la moins etendue, quatre au plus
				float32 brightness = 0.f;		///< 0 noir, 100 blanc (la clarte percue)
				float32 contrast = 0.f;			///< l'ecart type de la clarte
				float32 roughness = 0.f, roughnessDiff = 0.f,
						metal = 0.f; ///< moyenne et ecart de la rugosite, metal moyen
				float32 slope = 0.f; ///< l'inclinaison moyenne du relief (0 : plat)
				int32 patternsX = 0,
					  patternsY = 0; ///< les repetitions du motif dans la tuile ; 0 : pas de pas regulier
				float32 grain = 0.f; ///< sinon, la taille des taches, en part de la tuile
				float32 seam =
					0.f; ///< l'ecart de raccord de la couleur (NkTexSeam) : au-dela de 2, une couture se voit
				float32 average[3] = {0.f, 0.f, 0.f}; ///< la couleur moyenne, lineaire
		};

		/**
		 * @fn NkTexColorName
		 * @brief Le nom francais de la couleur la plus proche : « brun clair », « bleu nuit ».
		 * @param lin La couleur, lineaire.
		 * @return Son nom.
		 * @ingroup NKTexture
		 */
		NkString NkTexColorName(const float32 lin[3]);

		/**
		 * @fn NkTexMeasure
		 * @brief Mesure les quatre cartes d'une matiere, au processeur.
		 * @param c Les cartes calculees.
		 * @param out Recoit les mesures.
		 * @ingroup NKTexture
		 */
		void NkTexMeasure(const NkTexMaps &c, NkTexMeasures &out);
		/**
		 * @fn NkTexTellMeasures
		 * @brief Les mesures en phrases courtes. Les nombres sont ceux que les commandes prennent.
		 * @param m Les mesures.
		 * @param out Recoit le texte.
		 * @ingroup NKTexture
		 */
		void NkTexTellMeasures(const NkTexMeasures &m, NkString &out);
		/**
		 * @fn NkTexTellChange
		 * @brief Ce qui separe deux etats d'une matiere, en phrases courtes.
		 * @param before Les cartes d'avant.
		 * @param ma Leurs mesures.
		 * @param after Les cartes de maintenant.
		 * @param mp Leurs mesures.
		 * @param out Recoit le texte.
		 * @return La part des pixels qui ont visiblement change (0..1).
		 * @ingroup NKTexture
		 */
		float32 NkTexTellChange(const NkTexMaps &before, const NkTexMeasures &ma, const NkTexMaps &after,
								const NkTexMeasures &mp, NkString &out);

		/**
		 * @fn NkTexSheet
		 * @brief L'image qu'on montre a un modele : la tuile a plat, puis la matiere sur une boule.
		 * @param c Les cartes de maintenant.
		 * @param before Les cartes d'avant, ou nul ; avec elles, deux rangees : avant en haut, maintenant en bas.
		 * @param side Le cote d'une vignette, en pixels.
		 * @param out Recoit l'image, couleurs deja en sRGB.
		 * @return Faux si une vignette n'a pas pu etre calculee.
		 * @ingroup NKTexture
		 */
		bool NkTexSheet(const NkTexMaps &c, const NkTexMaps *before, int32 side, NkTexImage &out);
		/**
		 * @fn NkTexPngBase64
		 * @brief Une image (valeurs deja en sRGB) en PNG, ecrite en base64 : ce que les services prennent.
		 * @param im L'image.
		 * @param out Recoit le texte base64 (vide en cas d'echec).
		 * @return Faux si l'image n'est pas valide ou si l'encodage echoue.
		 * @ingroup NKTexture
		 */
		bool NkTexPngBase64(const NkTexImage &im, NkString &out);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXLOOK_H__
