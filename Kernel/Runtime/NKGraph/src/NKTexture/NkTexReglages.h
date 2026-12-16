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

		/// Le pas d'un nombre : ce qu'un cran du curseur change, et l'arrondi de ce qu'on tire.
		float32 NkTexPas(const NkTexReglage &r);
		/// `v` tenu dans les bornes du reglage, arrondi a `pas` (0 : sans arrondi).
		float32 NkTexBorner(const NkTexReglage &r, float32 v, float32 pas = 0.f);

		// ── LA PLACE D'UN NOEUD SUR LA TOILE (unites du graphe) : l'ecran le dessine, le moteur le range ──
		constexpr float32 NK_TEX_NOEUD_LARGE = 190.f;	///< la largeur d'un noeud qui porte ses reglages
		constexpr float32 NK_TEX_NOEUD_ENTETE = 28.f, NK_TEX_NOEUD_RANGEE = 22.f;
		/// La vignette et ses marges : moyenne (au depart), petite, grande. Rodolf (16/12/2026) : « les vignetes donnent de
		/// bonne information mais trop petit pour etre bien vue ». L'ecran la dessine, le moteur ecarte les noeuds d'autant.
		constexpr float32 NK_TEX_NOEUD_IMAGES[3] = {148.f, 104.f, NK_TEX_NOEUD_LARGE};
		float32 NkTexImageNoeud();
		void NkTexPoserImageNoeud(float32 cote);
		constexpr float32 NK_TEX_NOEUD_REGLAGE = 25.f;	///< un reglage sur le noeud
		constexpr float32 NK_TEX_NOEUD_SUITE = 19.f;	///< « plus de reglages »
		/// Le bloc d'un noeud : sa vignette, et ses reglages (`tous`, les principaux, ou aucun).
		float32 NkTexHauteurBloc(const NkTexNature &n, bool montres, bool tous);
		/// Tout le noeud, ses reglages principaux montres.
		float32 NkTexHauteurNoeud(const NkTexNature &n);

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
