// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkMipmaps.h — niveaux reduits (mipmaps) d'une texture RGBA8, calcules sur le processeur
//
// POURQUOI
//   Un sprite dessine bien plus petit que sa texture (550 px par metre, 90 a l'ecran) crenelle et scintille des
//   que la camera ou le personnage bouge : le filtre bilineaire ne lit que quatre texels, tous les autres sont
//   ignores. Des niveaux reduits, choisis par le rapport d'echelle, resolvent cela pour TOUS les dorsaux.
//
// UNE SEULE FONCTION POUR TOUS LES DORSAUX
//   NkBuildMipChain calcule les niveaux UNE fois, au chargement, sur le processeur : DirectX 11, DirectX 12, Vulkan,
//   OpenGL, Metal et le dorsal logiciel recoivent les MEMES octets (aucun glGenerateMipmap ni GenerateMips, dont le
//   resultat depend du pilote).
//
// LA MOYENNE
//   - alpha PREMULTIPLIE : un pixel presque transparent pese moins que son voisin opaque (sinon liseré sombre ou
//     clair autour des silhouettes detourees) ; le niveau est ensuite DE-premultiplie pour rester en RGBA droit,
//     comme le niveau 0 que les shaders attendent ;
//   - dans l'espace des octets, SANS conversion gamma : NKCanvas melange en UNORM (jamais de format sRGB), la
//     moyenne est donc celle de ce que l'ecran additionne ;
//   - taille quelconque (non puissance de deux) : niveau suivant = max(1, d / 2), chaque pixel couvre la zone
//     exacte de la source qu'il recouvre (poids de recouvrement), sans pixel perdu sur une taille impaire.
// =============================================================================

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Nombre de niveaux d'une image w x h (niveau 0 compris) : 1 + floor(log2(max(w, h))).
		 * @param w À ÉCRIRE
		 * @param h À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		uint32 NkMipLevelCount(uint32 w, uint32 h);

		/**
		 * @brief Taille du niveau `niveau` : max(1, d >> niveau).
		 * @param w À ÉCRIRE
		 * @param h À ÉCRIRE
		 * @param niveau À ÉCRIRE
		 * @param lw À ÉCRIRE
		 * @param lh À ÉCRIRE
		 */
		void NkMipLevelSize(uint32 w, uint32 h, uint32 niveau, uint32 &lw, uint32 &lh);

		/**
		 * @brief Les niveaux 1..n-1 d'une image, contigus (le niveau 0 reste celui de l'appelant).
		 */
		struct NkMipChain {
				NkVector<uint8> pixels; ///< niveaux 1..n-1, RGBA8 jointifs, dans l'ordre
				uint32 levels = 1;		///< niveau 0 compris
				uint32 width = 0;		///< taille du niveau 0
				uint32 height = 0;

				/**
				 * @brief Octets du niveau `niveau` ; `base` = les pixels du niveau 0.
				 * @param base À ÉCRIRE
				 * @param niveau À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				const uint8 *Level(const uint8 *base, uint32 niveau) const;
				/**
				 * @brief Octets des niveaux 1..n-1 (le niveau 0 n'est pas compte).
				 * @return À ÉCRIRE
				 */
				usize ByteSize() const {
					return pixels.Size();
				}
		};

		/**
		 * @brief Calcule les niveaux de `rgba` (w x h, RGBA8 jointif, droit). `premultiplie` = false : moyenne naive des
		 * quatre canaux (contre-epreuve des bancs : le liseré reapparait). Rend false si rien a faire (w ou h = 0).
		 * @param rgba À ÉCRIRE
		 * @param w À ÉCRIRE
		 * @param h À ÉCRIRE
		 * @param out À ÉCRIRE
		 * @param premultiplie À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		bool NkBuildMipChain(const uint8 *rgba, uint32 w, uint32 h, NkMipChain &out, bool premultiplie = true);

		/**
		 * @brief CONTRE-EPREUVES DES BANCS SEULEMENT (jamais posee par un jeu) : 0 = aucune ; 1 = chaque niveau est pris au
		 * niveau 0 (un texel sur 2^n, aucune moyenne) ; 2 = le niveau 1 est decale d'un pixel ; 3 = moyenne naive
		 * (alpha non premultiplie). Le banc doit alors ROUGIR : sinon il ne mesure rien.
		 * @param mode À ÉCRIRE
		 */
		void NkMipmapsMutationBanc(int32 mode);

		/**
		 * @brief Un identifiant d'image (televersee par NkGuiCanvasBackend::UploadImageRGBA) veut-il ses niveaux ? Le
		 * moteur de jeu pose le reglage avant de televerser ; absent = false (le comportement d'avant).
		 * @param texId À ÉCRIRE
		 * @param actif À ÉCRIRE
		 */
		void NkMipmapsPoserImage(uint32 texId, bool actif);
		/**
		 * @brief À ÉCRIRE
		 * @param texId À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		bool NkMipmapsImageDemandee(uint32 texId);

	} // namespace renderer
} // namespace nkentseu
