// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKMIPMAPS_H__
#define __NKENTSEU_NKCANVAS_NKMIPMAPS_H__
/**
 * @file NkMipmaps.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les niveaux réduits (mipmaps) d'une texture RGBA8, calculés sur le processeur.
 * @ingroup CanvasModule
 */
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
		 * @fn NkMipLevelCount
		 * @brief Nombre de niveaux d'une image w x h (niveau 0 compris) : 1 + floor(log2(max(w, h))).
		 * @param w Largeur du niveau 0, en pixels.
		 * @param h Hauteur du niveau 0, en pixels.
		 * @return Le nombre de niveaux, niveau 0 compris ; 1 si les deux tailles sont nulles.
		 */
		uint32 NkMipLevelCount(uint32 w, uint32 h);

		/**
		 * @fn NkMipLevelSize
		 * @brief Taille du niveau `niveau` : max(1, d >> niveau).
		 * @param w Largeur du niveau 0, en pixels.
		 * @param h Hauteur du niveau 0, en pixels.
		 * @param level Le niveau voulu, 0 pour l'image d'origine ; à partir de 32, les tailles valent 1.
		 * @param lw Reçoit la largeur du niveau, au moins 1.
		 * @param lh Reçoit la hauteur du niveau, au moins 1.
		 */
		void NkMipLevelSize(uint32 w, uint32 h, uint32 level, uint32 &lw, uint32 &lh);

		/**
		 * @struct NkMipChain
		 * @brief Les niveaux 1..n-1 d'une image, contigus (le niveau 0 reste celui de l'appelant).
		 * @ingroup CanvasModule
		 */
		struct NkMipChain {
				NkVector<uint8> pixels; ///< niveaux 1..n-1, RGBA8 jointifs, dans l'ordre
				uint32 levels = 1;		///< niveau 0 compris
				uint32 width = 0;		///< taille du niveau 0
				uint32 height = 0;

				/**
				 * @fn Level
				 * @brief Octets du niveau `niveau` ; `base` = les pixels du niveau 0.
				 * @param base Les pixels du niveau 0, gardés par l'appelant.
				 * @param level Le niveau voulu.
				 * @return base pour le niveau 0, l'adresse du niveau dans pixels pour les niveaux 1 à levels - 1,
				 *         nullptr au-delà.
				 */
				const uint8 *Level(const uint8 *base, uint32 level) const;

				/**
				 * @fn ByteSize
				 * @brief Octets des niveaux 1..n-1 (le niveau 0 n'est pas compte).
				 * @return Le nombre d'octets de pixels, niveau 0 non compris.
				 */
				usize ByteSize() const {
					return pixels.Size();
				}
		};

		/**
		 * @fn NkBuildMipChain
		 * @brief Calcule les niveaux de `rgba` (w x h, RGBA8 jointif, droit). `premultiplie` = false : moyenne naive
		 *        des
		 * quatre canaux (contre-epreuve des bancs : le liseré reapparait). Rend false si rien a faire (w ou h = 0).
		 * @param rgba Les pixels du niveau 0, RGBA8 non prémultiplié, w x h, jointifs.
		 * @param w Largeur du niveau 0, en pixels.
		 * @param h Hauteur du niveau 0, en pixels.
		 * @param out Reçoit les niveaux 1 et suivants ; il est vidé d'abord, et width, height et levels y sont posés.
		 * @param premultiplied Vrai (défaut) pour moyenner en alpha prémultiplié ; faux pour la moyenne naïve des
		 *                     quatre canaux, qui sert de contre-épreuve aux bancs.
		 * @return Vrai si la chaîne est calculée (ou si l'image n'a qu'un niveau) ; faux si rgba est nul ou si une
		 *         taille est nulle.
		 */
		bool NkBuildMipChain(const uint8 *rgba, uint32 w, uint32 h, NkMipChain &out, bool premultiplied = true);

		/**
		 * @fn NkMipmapsBenchMutation
		 * @brief CONTRE-EPREUVES DES BANCS SEULEMENT (jamais posee par un jeu) : 0 = aucune ; 1 = chaque niveau est
		 *        pris au
		 * niveau 0 (un texel sur 2^n, aucune moyenne) ; 2 = le niveau 1 est decale d'un pixel ; 3 = moyenne naive
		 * (alpha non premultiplie). Le banc doit alors ROUGIR : sinon il ne mesure rien.
		 * @param mode 0 pour aucune mutation ; 1 chaque niveau pris au niveau 0 sans moyenne ; 2 le niveau 1 décalé
		 *             d'un pixel ; 3 la moyenne naïve. Le réglage est global au processus.
		 */
		void NkMipmapsBenchMutation(int32 mode);

		/**
		 * @fn NkMipmapsSetImage
		 * @brief Un identifiant d'image (televersee par NkGuiCanvasBackend::UploadImageRGBA) veut-il ses niveaux ? Le
		 * moteur de jeu pose le reglage avant de televerser ; absent = false (le comportement d'avant).
		 * @param texId L'identifiant de l'image, celui de NkGuiCanvasBackend::UploadImageRGBA.
		 * @param active Vrai pour lui demander ses niveaux, faux pour ne plus les demander.
		 */
		void NkMipmapsSetImage(uint32 texId, bool active);
		/**
		 * @fn NkMipmapsRequestedImage
		 * @brief Dit si une image a demandé ses niveaux par NkMipmapsSetImage. Le registre est global et sans verrou
		 *        : un seul fil doit s'en servir.
		 * @param texId L'identifiant de l'image.
		 * @return Le dernier réglage posé pour cet identifiant ; faux s'il n'a jamais été posé.
		 */
		bool NkMipmapsRequestedImage(uint32 texId);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKMIPMAPS_H__
