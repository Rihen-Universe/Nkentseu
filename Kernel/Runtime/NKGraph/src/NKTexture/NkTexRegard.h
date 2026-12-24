#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexRegard.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// REGARDER UNE MATIERE (16/12/2026). Un modele qui lit les images recoit l'apercu ; un modele qui ne
// les lit pas recoit ce qu'on y voit, en mots et en nombres : les couleurs dominantes, clair ou
// sombre, la taille du motif, le relief, la surface, la couture, et ce qui a change.
//
// Des mesures sur les quatre cartes, au processeur : ni reseau, ni fenetre, ni carte graphique.

#include "NKTexture/NkTexGraphe.h"

namespace nkentseu {
	namespace textures {

		/**
		 * @brief Une couleur dominante d'une matiere, et la part de la tuile qu'elle couvre.
		 * @ingroup NKTexture
		 */
		struct NkTexDominante {
				float32 lin[3] = {0.f, 0.f, 0.f}; ///< la couleur, lineaire
				float32 part = 0.f; ///< 0..1
		};

		/**
		 * @brief Ce qu'on voit d'une matiere, en nombres : couleurs, clarte, surface, relief, motif, couture.
		 * @ingroup NKTexture
		 */
		struct NkTexMesures {
				NkVector<NkTexDominante> couleurs; ///< de la plus etendue a la moins etendue, quatre au plus
				float32 clarte = 0.f;			   ///< 0 noir, 100 blanc (la clarte percue)
				float32 contraste = 0.f;		   ///< l'ecart type de la clarte
				float32 rugosite = 0.f, rugositeEcart = 0.f, metal = 0.f; ///< moyenne et ecart de la rugosite, metal moyen
				float32 pente = 0.f; ///< l'inclinaison moyenne du relief (0 : plat)
				int32 motifsX = 0, motifsY = 0; ///< les repetitions du motif dans la tuile ; 0 : pas de pas regulier
				float32 grain = 0.f;			///< sinon, la taille des taches, en part de la tuile
				float32 raccord = 0.f; ///< l'ecart de raccord de la couleur (NkTexRaccord) : au-dela de 2, une couture se voit
				float32 moyen[3] = {0.f, 0.f, 0.f}; ///< la couleur moyenne, lineaire
		};

		/**
		 * @brief Le nom francais de la couleur la plus proche : « brun clair », « bleu nuit ».
		 * @param lin La couleur, lineaire.
		 * @return Son nom.
		 * @ingroup NKTexture
		 */
		NkString NkTexNomCouleur(const float32 lin[3]);

		/**
		 * @brief Mesure les quatre cartes d'une matiere, au processeur.
		 * @param c Les cartes calculees.
		 * @param out Recoit les mesures.
		 * @ingroup NKTexture
		 */
		void NkTexMesurer(const NkTexCartes &c, NkTexMesures &out);
		/**
		 * @brief Les mesures en phrases courtes. Les nombres sont ceux que les commandes prennent.
		 * @param m Les mesures.
		 * @param out Recoit le texte.
		 * @ingroup NKTexture
		 */
		void NkTexDireMesures(const NkTexMesures &m, NkString &out);
		/**
		 * @brief Ce qui separe deux etats d'une matiere, en phrases courtes.
		 * @param before Les cartes d'avant.
		 * @param ma Leurs mesures.
		 * @param after Les cartes de maintenant.
		 * @param mp Leurs mesures.
		 * @param out Recoit le texte.
		 * @return La part des pixels qui ont visiblement change (0..1).
		 * @ingroup NKTexture
		 */
		float32 NkTexDireChangement(const NkTexCartes &avant, const NkTexMesures &ma, const NkTexCartes &apres, const NkTexMesures &mp, NkString &out);

		/**
		 * @brief L'image qu'on montre a un modele : la tuile a plat, puis la matiere sur une boule.
		 * @param c Les cartes de maintenant.
		 * @param before Les cartes d'avant, ou nul ; avec elles, deux rangees : avant en haut, maintenant en bas.
		 * @param side Le cote d'une vignette, en pixels.
		 * @param out Recoit l'image, couleurs deja en sRGB.
		 * @return Faux si une vignette n'a pas pu etre calculee.
		 * @ingroup NKTexture
		 */
		bool NkTexPlanche(const NkTexCartes &c, const NkTexCartes *avant, int32 cote, NkTexImage &out);
		/**
		 * @brief Une image (valeurs deja en sRGB) en PNG, ecrite en base64 : ce que les services prennent.
		 * @param im L'image.
		 * @param out Recoit le texte base64 (vide en cas d'echec).
		 * @return Faux si l'image n'est pas valide ou si l'encodage echoue.
		 * @ingroup NKTexture
		 */
		bool NkTexPngBase64(const NkTexImage &im, NkString &out);

	} // namespace textures
} // namespace nkentseu
