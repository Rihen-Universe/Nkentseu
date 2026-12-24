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

		/** @brief Propriete d'un noeud : ses prises d'image ouvertes, « joint 0 0.1; phase 0 1 ». */
		static const char *const NK_TP_PRISES = "prises";
		/** @brief Propriete d'un noeud : ses reglages montres dans ceux de la matiere, « colonnes Colonnes du mur; joint Joint ». */
		static const char *const NK_TP_EXPOSES = "exposes";

		/**
		 * @brief Le groupe d'un reglage dans le panneau : forme, hasard, couleur, nombre.
		 * @ingroup NKTexture
		 */
		enum class NkTexFamille : uint8 { NK_FORME = 0, NK_HASARD, NK_COULEUR, NK_NOMBRE };
		/**
		 * @brief Le groupe d'un reglage, tire de son genre et de son nom.
		 * @param r Le reglage du catalogue.
		 * @return NK_COULEUR (couleur, rampe, saturation...), NK_HASARD (graine, desordre, usure, « _alea »...),
		 *         sinon NK_FORME.
		 * @ingroup NKTexture
		 */
		NkTexFamille NkTexFamilleDe(const NkTexReglage &r);
		/**
		 * @brief Le nom affiche d'un groupe de reglages.
		 * @param f Le groupe.
		 * @return Une chaine constante.
		 * @ingroup NKTexture
		 */
		const char *NkTexFamilleNom(NkTexFamille f);
		/**
		 * @brief L'unite d'un reglage : « ° », « mm », « tuile » (une fraction de la tuile), ou rien.
		 * @param r Le reglage.
		 * @return Une chaine constante, vide s'il n'a pas d'unite.
		 * @ingroup NKTexture
		 */
		const char *NkTexUnite(const NkTexReglage &r);
		/**
		 * @brief Une cle telle qu'on la LIT (« echelle_x » : « échelle x »), accents compris.
		 * @param cle La cle du reglage.
		 * @return Le texte a afficher.
		 * @ingroup NKTexture
		 */
		NkString NkTexAffiche(const char *cle);
		/**
		 * @brief Dit si un reglage est un nombre, donc s'il peut recevoir une image.
		 * @param r Le reglage.
		 * @return Vrai pour un reel ou un entier qui n'appartient pas a un calque.
		 * @ingroup NKTexture
		 */
		bool NkTexEstNombre(const NkTexReglage &r);
		/**
		 * @brief Les reglages qu'on montre SUR le noeud, au plus trois : les premiers du catalogue.
		 * @param n La nature du noeud.
		 * @param out Recoit les rangs de ces reglages dans `n.reglages`.
		 * @return Leur nombre (0 a 3) ; les textes et les reglages de calque ne comptent pas.
		 * @ingroup NKTexture
		 */
		uint32 NkTexPrincipaux(const NkTexNature &n, uint32 out[3]);
		/**
		 * @brief Le nombre de reglages qu'une personne voit (ceux d'un calque appartiennent a la pile).
		 * @param n La nature du noeud.
		 * @return Le nombre de reglages hors calque.
		 * @ingroup NKTexture
		 */
		uint32 NkTexReglagesVus(const NkTexNature &n);

		/**
		 * @brief Le pas d'un nombre : ce qu'un cran du curseur change, et l'arrondi de ce qu'on tire.
		 * @param r Le reglage.
		 * @return Le pas.
		 * @ingroup NKTexture
		 */
		float32 NkTexPas(const NkTexReglage &r);
		/**
		 * @brief Tient une valeur dans les bornes du reglage, et l'arrondit.
		 * @param r Le reglage.
		 * @param v La valeur.
		 * @param pas L'arrondi (0 : sans arrondi).
		 * @return La valeur bornee et arrondie.
		 * @ingroup NKTexture
		 */
		float32 NkTexBorner(const NkTexReglage &r, float32 v, float32 pas = 0.f);

		// ── LA PLACE D'UN NOEUD SUR LA TOILE (unites du graphe) : l'ecran le dessine, le moteur le range ──
		constexpr float32 NK_TEX_NOEUD_LARGE = 190.f;	///< la largeur d'un noeud qui porte ses reglages
		constexpr float32 NK_TEX_NOEUD_ENTETE = 28.f, NK_TEX_NOEUD_RANGEE = 22.f; ///< la hauteur de l'entete, et d'une rangee de prise
		/**
		 * @brief La vignette et ses marges : moyenne (au depart), petite, grande.
		 * @note Rodolf (16/12/2026) : « les vignetes donnent de bonne information mais trop petit pour etre bien vue ».
		 *       L'ecran la dessine, le moteur ecarte les noeuds d'autant.
		 */
		constexpr float32 NK_TEX_NOEUD_IMAGES[3] = {148.f, 104.f, NK_TEX_NOEUD_LARGE};
		/**
		 * @brief Le cote de la vignette des noeuds, choisi pour tout le programme.
		 * @return Le cote, en unites du graphe.
		 * @ingroup NKTexture
		 */
		float32 NkTexImageNoeud();
		/**
		 * @brief Choisit le cote de la vignette des noeuds, pour tout le programme.
		 * @param cote Le cote, en unites du graphe (une des valeurs de NK_TEX_NOEUD_IMAGES).
		 * @ingroup NKTexture
		 */
		void NkTexPoserImageNoeud(float32 cote);
		constexpr float32 NK_TEX_NOEUD_REGLAGE = 25.f;	///< un reglage sur le noeud
		constexpr float32 NK_TEX_NOEUD_SUITE = 19.f;	///< « plus de reglages »
		/**
		 * @brief La hauteur du bloc d'un noeud : sa vignette, et ses reglages.
		 * @param n La nature du noeud.
		 * @param montres Faux : la vignette seule.
		 * @param tous Vrai : tous les reglages visibles ; faux : les principaux.
		 * @return La hauteur, en unites du graphe.
		 * @ingroup NKTexture
		 */
		float32 NkTexHauteurBloc(const NkTexNature &n, bool montres, bool tous);
		/**
		 * @brief La hauteur de tout le noeud, ses reglages principaux montres.
		 * @param n La nature du noeud.
		 * @return La hauteur, en unites du graphe.
		 * @ingroup NKTexture
		 */
		float32 NkTexHauteurNoeud(const NkTexNature &n);

		/**
		 * @brief Une prise d'image ouverte sur un reglage : le noir de l'image vaut `noir`, son blanc vaut `blanc`.
		 * @ingroup NKTexture
		 */
		struct NkTexPriseImage {
				NkString reglage; ///< la cle du reglage qui recoit l'image
				float32 noir = 0.f, blanc = 1.f; ///< les valeurs du noir et du blanc de l'image
		};
		/**
		 * @brief Lit les prises d'image ouvertes d'un noeud (sa propriete NK_TP_PRISES).
		 * @param g Le graphe.
		 * @param n Le noeud.
		 * @param out Recoit les prises.
		 * @ingroup NKTexture
		 */
		void NkTexLirePrises(const graph::NkNodeGraph &g, graph::NkNodeId n, NkVector<NkTexPriseImage> &out);
		/**
		 * @brief Ecrit des prises d'image dans le texte de la propriete NK_TP_PRISES.
		 * @param p Les prises.
		 * @return Le texte, « joint 0 0.1; phase 0 1 ».
		 * @ingroup NKTexture
		 */
		NkString NkTexEcrirePrises(const NkVector<NkTexPriseImage> &p);
		/**
		 * @brief La plage proposee a l'ouverture d'une prise : un gris moyen garde a peu pres la valeur d'avant.
		 * @param r Le reglage.
		 * @param valeur Sa valeur actuelle.
		 * @param noir Recoit la valeur du noir.
		 * @param blanc Recoit la valeur du blanc.
		 * @ingroup NKTexture
		 */
		void NkTexPlageImage(const NkTexReglage &r, float32 valeur, float32 &noir, float32 &blanc);

		/**
		 * @brief Un reglage de noeud montre dans ceux de la matiere, sous un nom choisi.
		 * @ingroup NKTexture
		 */
		struct NkTexExpose {
				graph::NkNodeId noeud = graph::NK_NODE_INVALID; ///< le noeud qui porte le reglage
				NkString reglage, nom; ///< la cle du reglage, et le nom montre
		};
		/**
		 * @brief Les reglages de la matiere, dans l'ordre des noeuds.
		 * @param g Le graphe.
		 * @param out Recoit les reglages exposes.
		 * @ingroup NKTexture
		 */
		void NkTexLireExposes(const graph::NkNodeGraph &g, NkVector<NkTexExpose> &out);

		/**
		 * @brief CONTRE-EPREUVE des bancs : une image branchee sur un reglage n'est pas lue.
		 * @param actif Vrai pour casser volontairement, faux pour le comportement normal.
		 * @ingroup NKTexture
		 */
		void NkTexMutationPrises(bool actif);
		/**
		 * @brief Dit si la contre-epreuve NkTexMutationPrises est active.
		 * @return Vrai si les prises d'image sont volontairement sourdes.
		 * @ingroup NKTexture
		 */
		bool NkTexPrisesSourdes();

	} // namespace textures
} // namespace nkentseu
