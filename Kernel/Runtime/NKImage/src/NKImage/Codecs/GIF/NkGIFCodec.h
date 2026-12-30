/**
 * @file NkGIFCodec.h
 * @brief Codec GIF production-ready : GIF87a/GIF89a complet.
 * @support Lecture  : GIF87a + GIF89a, LZW variable, GCT + LCT, interlacement,
 *                      transparence (Graphic Control Extension), MULTI-FRAME avec
 *                      delays + disposal methods 0-3 + loop count NETSCAPE2.0.
 *          Écriture : GIF89a, LZW variable (2-12 bits), quantification médiane coupure,
 *                      palette 256 couleurs, transparence alpha, Graphic Control Extension.
 * @animation Pour decoder TOUTES les frames d'un GIF anime :
 *                NkGIFAnimation* anim = NkGIFCodec::DecodeAnimation(data, size);
 *                if (anim) {
 *                    for (uint32 i = 0; i < anim->frameCount; ++i) {
 *                        const NkImage& frame = anim->frames[i].image;   // RGBA32 composite
 *                        uint32 delayMs = anim->frames[i].delayMs;       // duree avant la suivante
 *                        ...
 *                    }
 *                    NkGIFCodec::FreeAnimation(anim);
 *                }
 *
 *            L'image d'une frame est une NkImage PAR VALEUR possedee par la frame : elle
 *            vit aussi longtemps que l'animation et disparait avec FreeAnimation. Pour la
 *            garder au-dela, la DEPLACER (traits::NkMove) ou la cloner (frame.image.Copy()).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKGIFCODEC_H__
#define __NKENTSEU_NKIMAGE_NKGIFCODEC_H__
#include "NKImage/Core/NkImage.h"
#include <cstdio>
#include <cstddef>

namespace nkentseu {

	/**
	 * @struct NkGIFFrame
	 * @brief Une frame composite d'une animation GIF. L'image est deja composee
	 * (avec les frames precedentes selon les disposal methods) -- le caller
	 * peut l'afficher tel quel sans gerer le blending.
	 *
	 * La frame POSSEDE son image (NkImage par valeur) : elle se libere avec la
	 * frame. NkGIFFrame est donc NON COPIABLE mais DEPLACABLE, exactement comme
	 * NkImage. Ne pas la copier : la deplacer (nkentseu::traits::NkMove).
	 */
	struct NkGIFFrame {
			NkImage image;		///< Frame RGBA32, taille canvas global (possedee)
			uint32 delayMs = 0; ///< Duree d'affichage avant frame suivante
			uint16 left = 0;	///< Position originale (info, deja composee)
			uint16 top = 0; ///< Position originale, ordonnée (info, déjà composée)
			uint8 disposal = 0; ///< 0=undef,1=keep,2=clear,3=restore (info)
	};

	/**
	 * @struct NkGIFAnimation
	 * @brief Resultat de DecodeAnimation : liste des frames + metadonnees globales.
	 * Allouer/liberer EXCLUSIVEMENT via NkGIFCodec::FreeAnimation : le tableau
	 * `frames` est de la memoire brute dont les NkGIFFrame sont construites et
	 * detruites a la main (placement new / destructeur explicite).
	 */
	struct NkGIFAnimation {
			uint32 width = 0;			  ///< Largeur du canvas global (logical screen)
			uint32 height = 0;			  ///< Hauteur du canvas global
			uint32 frameCount = 0;		  ///< Nombre de frames effectivement decodees
			NkGIFFrame *frames = nullptr; ///< Array de frameCount entries (libere par FreeAnimation)
			uint16 loopCount = 0;		  ///< 0 = infini, sinon nb de boucles (NETSCAPE2.0)
	};

	/**
	 * @class NkGIFCodec
	 * @brief Codec GIF : décodage d'une image ou d'une animation entière, encodage d'une image.
	 *
	 * Fonctions statiques sans état partagé : plusieurs fils peuvent les appeler en même temps.
	 */
	class NKENTSEU_IMAGE_API NkGIFCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Décode la PREMIÈRE frame d'un GIF en RGBA32. Backward-compat.
			 * Pour les GIF animés, utiliser DecodeAnimation() qui retourne toutes
			 * les frames + leurs delays.
			 * @param data Contenu complet du fichier GIF, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'image PAR VALEUR ; en cas d'échec elle est INVALIDE (IsValid()==false), jamais nullptr.
			 */
			static NkImage Decode(const uint8 *data, usize size) noexcept;

			/**
			 * @fn DecodeAnimation
			 * @brief Décode TOUTES les frames d'un GIF animé (multi-frame).
			 * @param data Contenu complet du fichier GIF, lu pendant l'appel seulement.
			 * @param size Taille de `data` en octets.
			 * @return L'animation allouée, à rendre par FreeAnimation() (et SEULEMENT par elle) ; nullptr si le fichier
			 *         est illisible.
			 */
			static NkGIFAnimation *DecodeAnimation(const uint8 *data, usize size) noexcept;

			/**
			 * @fn FreeAnimation
			 * @brief Libère une NkGIFAnimation (détruit ses frames : donc leurs images, et sa struct).
			 * @param anim Animation rendue par DecodeAnimation() ; nullptr est accepté. Inutilisable après l'appel.
			 */
			static void FreeAnimation(NkGIFAnimation *anim) noexcept;

			/**
			 * @fn Encode
			 * @brief Encode en GIF89a avec quantification médiane coupure 256 couleurs.
			 * Gère la transparence (canal alpha → entrée palette dédiée).
			 * @param img Image à encoder.
			 * @param out Reçoit le tampon alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du tampon en octets.
			 * @return true si l'encodage a réussi.
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;

			/**
			 * @fn Save
			 * @brief Encode l'image en GIF (voir Encode()) et l'écrit dans un fichier .gif.
			 * @param img Image à écrire.
			 * @param path Chemin du fichier de sortie (remplacé s'il existe).
			 * @return true si l'encodage et l'écriture ont réussi.
			 */
			static bool Save(const NkImage &img, const char *path) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKGIFCODEC_H__
