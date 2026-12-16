#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexReglages.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES REGLAGES D'UN NOEUD, VUS PAR QUELQU'UN (16/12/2026). Rodolf : « sur les noeud actuelle je ne vois pas
// comment modifier leurs proprieter ».
//   - leur groupe, leur unite, leur nom lisible : des donnees, les memes pour l'ecran et pour l'assistant ;
//   - LA PRISE D'IMAGE : un nombre peut venir d'une image. Le noir de l'image vaut `noir`, son blanc vaut `blanc`.
//     L'entree s'ajoute au noeud APRES ses sorties : le rang des anciennes prises ne bouge pas ;
//   - LE REGLAGE DE LA MATIERE : un reglage choisi pour se regler sans ouvrir son noeud.

#include "NKTexture/NkTexGraphe.h"

namespace nkentseu {
	namespace textures {

		/// Les prises d'image ouvertes d'un noeud : « joint 0 0.1; phase 0 1 ».
		static const char *const NK_TP_PRISES = "prises";
		/// Ses reglages montres dans ceux de la matiere : « colonnes Colonnes du mur; joint Joint ».
		static const char *const NK_TP_EXPOSES = "exposes";

		enum class NkTexFamille : uint8 { NK_FORME = 0, NK_HASARD, NK_COULEUR, NK_NOMBRE };
		NkTexFamille NkTexFamilleDe(const NkTexReglage &r);
		const char *NkTexFamilleNom(NkTexFamille f);
		/// « ° », « mm », « tuile » (une fraction de la tuile), ou rien.
		const char *NkTexUnite(const NkTexReglage &r);
		/// Une cle telle qu'on la LIT (« echelle_x » : « échelle x »), accents compris.
		NkString NkTexAffiche(const char *cle);
		/// Un nombre, donc un reglage qui peut recevoir une image.
		bool NkTexEstNombre(const NkTexReglage &r);
		/// Les reglages qu'on montre SUR le noeud, au plus trois : les premiers du catalogue.
		uint32 NkTexPrincipaux(const NkTexNature &n, uint32 out[3]);
		/// Les reglages qu'une personne voit (ceux d'un calque appartiennent a la pile).
		uint32 NkTexReglagesVus(const NkTexNature &n);

		struct NkTexPriseImage {
				NkString reglage;
				float32 noir = 0.f, blanc = 1.f;
		};
		void NkTexLirePrises(const graph::NkNodeGraph &g, graph::NkNodeId n, NkVector<NkTexPriseImage> &out);
		NkString NkTexEcrirePrises(const NkVector<NkTexPriseImage> &p);
		/// La plage proposee a l'ouverture : un gris moyen garde a peu pres la valeur d'avant.
		void NkTexPlageImage(const NkTexReglage &r, float32 valeur, float32 &noir, float32 &blanc);

		struct NkTexExpose {
				graph::NkNodeId noeud = graph::NK_NODE_INVALID;
				NkString reglage, nom;
		};
		/// Les reglages de la matiere, dans l'ordre des noeuds.
		void NkTexLireExposes(const graph::NkNodeGraph &g, NkVector<NkTexExpose> &out);

		/// CONTRE-EPREUVE des bancs : vrai, une image branchee sur un reglage n'est pas lue.
		void NkTexMutationPrises(bool actif);
		bool NkTexPrisesSourdes();

	} // namespace textures
} // namespace nkentseu
