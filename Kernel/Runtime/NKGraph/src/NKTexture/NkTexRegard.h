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

		struct NkTexDominante {
				float32 lin[3] = {0.f, 0.f, 0.f};
				float32 part = 0.f; ///< 0..1
		};

		struct NkTexMesures {
				NkVector<NkTexDominante> couleurs; ///< de la plus etendue a la moins etendue, quatre au plus
				float32 clarte = 0.f;			   ///< 0 noir, 100 blanc (la clarte percue)
				float32 contraste = 0.f;		   ///< l'ecart type de la clarte
				float32 rugosite = 0.f, rugositeEcart = 0.f, metal = 0.f;
				float32 pente = 0.f; ///< l'inclinaison moyenne du relief (0 : plat)
				int32 motifsX = 0, motifsY = 0; ///< les repetitions du motif dans la tuile ; 0 : pas de pas regulier
				float32 grain = 0.f;			///< sinon, la taille des taches, en part de la tuile
				float32 raccord = 0.f;
				float32 moyen[3] = {0.f, 0.f, 0.f}; ///< la couleur moyenne, lineaire
		};

		/// Le nom francais de la couleur la plus proche : « brun clair », « bleu nuit ».
		NkString NkTexNomCouleur(const float32 lin[3]);

		void NkTexMesurer(const NkTexCartes &c, NkTexMesures &out);
		/// Les mesures en phrases courtes. Les nombres sont ceux que les commandes prennent.
		void NkTexDireMesures(const NkTexMesures &m, NkString &out);
		/// Ce qui separe deux etats, en phrases courtes. Rend la part des pixels qui ont visiblement change (0..1).
		float32 NkTexDireChangement(const NkTexCartes &avant, const NkTexMesures &ma, const NkTexCartes &apres, const NkTexMesures &mp, NkString &out);

		/// L'image qu'on montre a un modele : la tuile a plat, puis la matiere sur une boule. Avec `avant`, deux rangees :
		/// avant en haut, maintenant en bas. Couleurs deja en sRGB.
		bool NkTexPlanche(const NkTexCartes &c, const NkTexCartes *avant, int32 cote, NkTexImage &out);
		/// Une image (valeurs deja en sRGB) en PNG, ecrite en base64 : ce que les services prennent.
		bool NkTexPngBase64(const NkTexImage &im, NkString &out);

	} // namespace textures
} // namespace nkentseu
