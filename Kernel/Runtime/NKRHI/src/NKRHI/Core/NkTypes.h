/**
 * @file NkTypes.h
 * @brief Types fondamentaux du RHI : poignées opaques, formats, drapeaux, états et codes de résultat.
 * @ingroup RHIModule
 *
 *          Ce fichier est l'unique source de vérité de ces types pour tout le RHI. Il ne dépend d'aucune API native
 *          (pas de VkFormat ni de DXGI_FORMAT) : chaque dorsal traduit ces valeurs vers les siennes.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKTYPES_H__
#define __NKENTSEU_NKRHI_NKTYPES_H__
#include "NKCore/NkTypes.h"
#include "NKMath/NkRectangle.h"
#include "NKMath/NkColor.h"
#include "NKSL/Core/NkSLTypes.h" // enum NkSLStage (possédé par NKSL) -> NkShaderStage
#include <cstddef>

namespace nkentseu {

	// =============================================================================
	// Handle opaque : identifiant GPU (64-bit, 0 = invalide)
	// Chaque ressource GPU est identifiée par un NkRhiHandle<Tag> typé.
	// =============================================================================
	/**
	 * @struct NkRhiHandle
	 * @brief Poignée opaque et typée d'une ressource GPU : un identifiant de 64 bits, 0 voulant dire « aucune ».
	 * @tparam Tag Type vide qui distingue les sortes de ressources (un tampon ne se passe pas pour une texture).
	 * @ingroup RHIModule
	 */
	template <typename Tag> struct NkRhiHandle {
			uint64 id = 0; ///< identifiant ; 0 : aucune ressource

			/**
			 * @fn IsValid
			 * @brief Dit si la poignée désigne une ressource.
			 * @return Vrai si l'identifiant n'est pas nul.
			 */
			bool IsValid() const {
				return id != 0;
			}

			/**
			 * @fn operator==
			 * @brief Compare deux poignées de même sorte.
			 * @param o Autre poignée.
			 * @return Vrai si les deux identifiants sont égaux.
			 */
			bool operator==(const NkRhiHandle &o) const {
				return id == o.id;
			}

			/**
			 * @fn operator!=
			 * @brief Compare deux poignées de même sorte.
			 * @param o Autre poignée.
			 * @return Vrai si les deux identifiants diffèrent.
			 */
			bool operator!=(const NkRhiHandle &o) const {
				return id != o.id;
			}

			/**
			 * @fn Null
			 * @brief Fabrique la poignée nulle.
			 * @return Une poignée d'identifiant 0, invalide.
			 */
			static NkRhiHandle Null() {
				return {0};
			}
	};

	// Tags pour les handles
	/**
	 * @struct NkTagBuffer
	 * @brief Étiquette des poignées de tampon (NkBufferHandle).
	 */
	struct NkTagBuffer {};

	/**
	 * @struct NkTagTexture
	 * @brief Étiquette des poignées de texture (NkTextureHandle).
	 */
	struct NkTagTexture {};

	/**
	 * @struct NkTagSampler
	 * @brief Étiquette des poignées d'échantillonneur (NkSamplerHandle).
	 */
	struct NkTagSampler {};

	/**
	 * @struct NkTagShader
	 * @brief Étiquette des poignées de nuanceur (NkShaderHandle).
	 */
	struct NkTagShader {};

	/**
	 * @struct NkTagPipeline
	 * @brief Étiquette des poignées de pipeline (NkPipelineHandle).
	 */
	struct NkTagPipeline {};

	/**
	 * @struct NkTagRenderPass
	 * @brief Étiquette des poignées de passe de rendu (NkRenderPassHandle).
	 */
	struct NkTagRenderPass {};

	/**
	 * @struct NkTagFramebuffer
	 * @brief Étiquette des poignées de framebuffer (NkFramebufferHandle).
	 */
	struct NkTagFramebuffer {};

	/**
	 * @struct NkTagFence
	 * @brief Étiquette des poignées de barrière CPU-GPU (NkFenceHandle).
	 */
	struct NkTagFence {};

	/**
	 * @struct NkTagSemaphore
	 * @brief Étiquette des poignées de sémaphore GPU-GPU (NkSemaphoreHandle).
	 */
	struct NkTagSemaphore {};

	/**
	 * @struct NkTagDescSet
	 * @brief Étiquette des poignées de jeu de descripteurs (NkDescSetHandle).
	 */
	struct NkTagDescSet {};

	/**
	 * @struct NkTagBindlessHeap
	 * @brief Étiquette des poignées de tas sans liaison, dit « bindless » (NkBindlessHeapHandle).
	 */
	struct NkTagBindlessHeap {};

	// (13/11/2026, plan RTX etape 1) une structure d'acceleration du lancer de rayons materiel (BLAS ou TLAS)
	/**
	 * @struct NkTagAccelStruct
	 * @brief Étiquette des poignées de structure d'accélération du lancer de rayons, BLAS ou TLAS
	 * (NkAccelStructHandle).
	 */
	struct NkTagAccelStruct {};

	/**
	 * @typedef NkBufferHandle
	 * @brief Poignée d'un tampon GPU.
	 */
	using NkBufferHandle = NkRhiHandle<NkTagBuffer>;
	/**
	 * @typedef NkTextureHandle
	 * @brief Poignée d'une texture GPU.
	 */
	using NkTextureHandle = NkRhiHandle<NkTagTexture>;
	/**
	 * @typedef NkSamplerHandle
	 * @brief Poignée d'un échantillonneur.
	 */
	using NkSamplerHandle = NkRhiHandle<NkTagSampler>;
	/**
	 * @typedef NkShaderHandle
	 * @brief Poignée d'un nuanceur compilé (toutes ses étapes).
	 */
	using NkShaderHandle = NkRhiHandle<NkTagShader>;
	/**
	 * @typedef NkPipelineHandle
	 * @brief Poignée d'un pipeline graphique ou de calcul.
	 */
	using NkPipelineHandle = NkRhiHandle<NkTagPipeline>;
	/**
	 * @typedef NkRenderPassHandle
	 * @brief Poignée d'une passe de rendu.
	 */
	using NkRenderPassHandle = NkRhiHandle<NkTagRenderPass>;
	/**
	 * @typedef NkFramebufferHandle
	 * @brief Poignée d'un framebuffer (les cibles d'une passe).
	 */
	using NkFramebufferHandle = NkRhiHandle<NkTagFramebuffer>;
	/**
	 * @typedef NkFenceHandle
	 * @brief Poignée d'une barrière que le CPU attend.
	 */
	using NkFenceHandle = NkRhiHandle<NkTagFence>;
	/**
	 * @typedef NkDescSetHandle
	 * @brief Poignée d'un jeu de descripteurs.
	 */
	using NkDescSetHandle = NkRhiHandle<NkTagDescSet>;
	/**
	 * @typedef NkSemaphoreHandle
	 * @brief Poignée d'un sémaphore entre files GPU.
	 */
	using NkSemaphoreHandle = NkRhiHandle<NkTagSemaphore>;
	/**
	 * @typedef NkBindlessHeapHandle
	 * @brief Poignée d'un tas de descripteurs sans liaison.
	 */
	using NkBindlessHeapHandle = NkRhiHandle<NkTagBindlessHeap>;
	/**
	 * @typedef NkAccelStructHandle
	 * @brief Poignée d'une structure d'accélération du lancer de rayons (BLAS ou TLAS).
	 */
	using NkAccelStructHandle = NkRhiHandle<NkTagAccelStruct>;

	// =============================================================================
	// Formats pixel / vertex
	// =============================================================================
	/**
	 * @enum NkGPUFormat
	 * @brief Format d'un texel ou d'un attribut de sommet, commun à tous les dorsaux.
	 * @note NK_GPUFormat_Count n'est pas un format : il compte les valeurs.
	 */
	enum class NkGPUFormat : uint32 {
		NK_GPUFormat_Undefined = 0, ///< aucun format

		/// @brief ── Couleur 8 bits par canal ──
		NK_GPUFormat_R8_Unorm,
		NK_GPUFormat_R8_Snorm, ///< un canal de 8 bits, entier normalisé signé
		NK_GPUFormat_R8_Uint, ///< un canal de 8 bits, entier non signé
		NK_GPUFormat_R8_Sint, ///< un canal de 8 bits, entier signé
		NK_GPUFormat_RG8_Unorm, ///< deux canaux de 8 bits, entier normalisé non signé
		NK_GPUFormat_RG8_Snorm, ///< deux canaux de 8 bits, entier normalisé signé
		NK_GPUFormat_RGBA8_Unorm, ///< quatre canaux de 8 bits, entier normalisé non signé
		NK_GPUFormat_RGB8_Unorm, ///< trois canaux de 8 bits, entier normalisé non signé
		NK_GPUFormat_RGBA8_Snorm, ///< quatre canaux de 8 bits, entier normalisé signé
		NK_GPUFormat_RGBA8_Uint, ///< quatre canaux de 8 bits, entier non signé
		NK_GPUFormat_RGBA8_Sint, ///< quatre canaux de 8 bits, entier signé
		NK_GPUFormat_RGBA8_SRGB, ///< quatre canaux de 8 bits, entier normalisé non signé, codé en sRGB
		NK_GPUFormat_BGRA8_Unorm, ///< quatre canaux, bleu d'abord de 8 bits, entier normalisé non signé
		NK_GPUFormat_BGRA8_SRGB, ///< quatre canaux, bleu d'abord de 8 bits, entier normalisé non signé, codé en sRGB

		/// @brief ── Couleur 16 bits ──
		NK_GPUFormat_R16_Float,
		NK_GPUFormat_RG16_Float, ///< deux canaux de 16 bits, flottant
		NK_GPUFormat_RGBA16_Float, ///< quatre canaux de 16 bits, flottant
		NK_GPUFormat_R16_Uint, ///< un canal de 16 bits, entier non signé
		NK_GPUFormat_R16_Sint, ///< un canal de 16 bits, entier signé
		NK_GPUFormat_RG16_Uint, ///< deux canaux de 16 bits, entier non signé
		NK_GPUFormat_RGBA16_Uint, ///< quatre canaux de 16 bits, entier non signé

		/// @brief ── Couleur 32 bits ──
		NK_GPUFormat_R32_Float,
		NK_GPUFormat_RG32_Float, ///< deux canaux de 32 bits, flottant
		NK_GPUFormat_RGB32_Float, ///< trois canaux de 32 bits, flottant
		NK_GPUFormat_RGBA32_Float, ///< quatre canaux de 32 bits, flottant
		NK_GPUFormat_R32_Uint, ///< un canal de 32 bits, entier non signé
		NK_GPUFormat_RG32_Uint, ///< deux canaux de 32 bits, entier non signé
		NK_GPUFormat_RGB32_Uint, ///< trois canaux de 32 bits, entier non signé
		NK_GPUFormat_RGBA32_Uint, ///< quatre canaux de 32 bits, entier non signé
		NK_GPUFormat_R32_Sint, ///< un canal de 32 bits, entier signé
		NK_GPUFormat_RG32_Sint, ///< deux canaux de 32 bits, entier signé
		NK_GPUFormat_RGBA32_Sint, ///< quatre canaux de 32 bits, entier signé

		// ── Formats vertex spéciaux ──
		NK_GPUFormat_R8G8B8A8_Unorm_Packed, ///< vertex color compact
		NK_GPUFormat_A2B10G10R10_Unorm,		///< normal packed
		NK_GPUFormat_R11G11B10_Float,		///< HDR color compact

		/// @brief ── Depth / Stencil ──
		NK_GPUFormat_D16_Unorm,
		NK_GPUFormat_D24_Unorm_S8_Uint, ///< profondeur 24 bits normalisée et pochoir 8 bits
		NK_GPUFormat_D32_Float, ///< profondeur 32 bits flottante
		NK_GPUFormat_D32_Float_S8_Uint, ///< profondeur 32 bits flottante et pochoir 8 bits

		/// @brief ── Formats compressés (textures) ──
		NK_GPUFormat_BC1_RGB_Unorm,
		NK_GPUFormat_BC1_RGB_SRGB, ///< compression BC1, trois canaux, codée en sRGB
		NK_GPUFormat_BC3_Unorm, ///< compression BC3, quatre canaux
		NK_GPUFormat_BC3_SRGB, ///< compression BC3, quatre canaux, codée en sRGB
		NK_GPUFormat_BC5_Unorm, ///< compression BC5, deux canaux non signés
		NK_GPUFormat_BC5_Snorm, ///< compression BC5, deux canaux signés
		NK_GPUFormat_BC7_Unorm, ///< compression BC7, quatre canaux
		NK_GPUFormat_BC7_SRGB, ///< compression BC7, quatre canaux, codée en sRGB
		NK_GPUFormat_ETC2_RGB_Unorm, ///< compression ETC2, trois canaux
		NK_GPUFormat_ETC2_RGBA_Unorm, ///< mobile
		NK_GPUFormat_ASTC_4_X4_Unorm, ///< compression ASTC par blocs de 4 x 4
		NK_GPUFormat_ASTC_4_X4_SRGB, ///< mobile

		NK_GPUFormat_Count ///< nombre de formats
	};

	// Utilitaires format
	/**
	 * @fn NkFormatIsDepth
	 * @brief Dit si le format est un format de profondeur (avec ou sans gabarit).
	 * @param f Format à tester.
	 * @return Vrai pour D16, D24S8, D32 et D32S8.
	 */
	inline bool NkFormatIsDepth(NkGPUFormat f) {
		return f == NkGPUFormat::NK_GPUFormat_D16_Unorm || f == NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint ||
			   f == NkGPUFormat::NK_GPUFormat_D32_Float || f == NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint;
	}

	/**
	 * @fn NkFormatHasStencil
	 * @brief Dit si le format de profondeur porte aussi un gabarit (stencil).
	 * @param f Format à tester.
	 * @return Vrai pour D24S8 et D32S8.
	 */
	inline bool NkFormatHasStencil(NkGPUFormat f) {
		return f == NkGPUFormat::NK_GPUFormat_D24_Unorm_S8_Uint || f == NkGPUFormat::NK_GPUFormat_D32_Float_S8_Uint;
	}

	/**
	 * @fn NkFormatIsSrgb
	 * @brief Dit si le format stocke ses couleurs en espace sRGB.
	 * @param f Format à tester.
	 * @return Vrai pour les variantes _SRGB (RGBA8, BGRA8, BC1, BC3, BC7, ASTC 4x4) et pour ETC2 RGB.
	 * @note ETC2_RGB_UNORM est compté comme sRGB par approximation, bien que son nom dise UNORM.
	 */
	inline bool NkFormatIsSrgb(NkGPUFormat f) {
		return f == NkGPUFormat::NK_GPUFormat_RGBA8_SRGB || f == NkGPUFormat::NK_GPUFormat_BGRA8_SRGB ||
			   f == NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB || f == NkGPUFormat::NK_GPUFormat_BC3_SRGB ||
			   f == NkGPUFormat::NK_GPUFormat_BC7_SRGB || f == NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB ||
			   f == NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm; // approximation
	}

	// =============================================================================
	// ARITHMETIQUE DES FORMATS : blocs compris
	//
	// 🔴 LE DEFAUT QUE CES FONCTIONS REPARENT, mesure le 2026-09-05.
	// `NkFormatBytesPerPixel` rendait 0 pour BC1, BC3, BC5, BC7, ETC2 et ASTC
	// ils tombaient dans son `default`. Or les quatre dorsaux s'en servaient pour
	// calculer le pas de ligne : `rowPitch = width * NkFormatBytesPerPixel(fmt)`
	// (NkVulkanDevice.cpp:1317 et ses freres). Un BC7 donnait donc
	// `rowPitch = 0`, puis `imgSz = 0` : un televersement de zero octet, sans
	// erreur. Trois capacites (`textureCompressionBC/ETC2/ASTC`) etaient
	// annoncees `true` et personne ne les lisait : declare, pas livre.
	//
	// ⚠️ ET VOICI POURQUOI `NkFormatBytesPerPixel` REND ENCORE 0 SUR CES FORMATS,
	// DELIBEREMENT : **un octet-par-pixel ne peut pas exister pour un format par
	// blocs.** BC1 code 16 pixels dans 8 octets : ça fait un demi-octet par
	// pixel, qui n'est pas representable en entier. Lui faire rendre 1 « pour
	// arrondir » recreerait le meme defaut en pire (une taille trop grande, donc
	// une lecture hors des donnees). La fonction REFUSE, et les deux fonctions
	// ci-dessous sont celles que les dorsaux doivent appeler :
	//
	//     NkFormatRowPitch(f, w)      octets d'UNE RANGEE (de blocs si bloc)
	//     NkFormatImageSize(f, w, h)  octets de l'image entiere
	//
	// Les deux traitent les formats lineaires ET les formats par blocs. Un
	// appelant qui multiplie encore par `NkFormatBytesPerPixel` se trahit sur un
	// format compresse en rendant 0 : bruyamment, puisque plus rien n'est
	// televerse.
	// =============================================================================

	/**
	 * @fn NkFormatIsBlockCompressed
	 * @brief Dit si le format est compressé par blocs (BC, ETC2, ASTC).
	 * @param f Format à tester.
	 * @return Vrai pour BC1, BC3, BC5, BC7, ETC2 et ASTC 4x4.
	 */
	inline bool NkFormatIsBlockCompressed(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
			case NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm:
			case NkGPUFormat::NK_GPUFormat_ETC2_RGBA_Unorm:
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_Unorm:
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB:
				return true;
			default:
				return false;
		}
	}

	// Dimensions du bloc. Tous les formats ci-dessus sont en 4x4 ; la fonction
	// existe quand meme parce qu'ASTC a d'autres tailles (5x5, 8x8...) et que le
	// jour ou on les ajoutera, c'est ICI que ça se passera, pas dans un dorsal.
	/**
	 * @fn NkFormatBlockDim
	 * @brief Donne la taille en pixels d'un bloc du format.
	 * @param f  Format.
	 * @param bw Reçoit la largeur du bloc : 4 pour un format par blocs, 1 sinon.
	 * @param bh Reçoit la hauteur du bloc : 4 pour un format par blocs, 1 sinon.
	 */
	inline void NkFormatBlockDim(NkGPUFormat f, uint32 &bw, uint32 &bh) {
		if (NkFormatIsBlockCompressed(f)) {
			bw = 4u;
			bh = 4u;
		} else {
			bw = 1u;
			bh = 1u;
		}
	}

	// Octets d'UN bloc. Pour un format lineaire, c'est l'octet-par-pixel.
	/**
	 * @fn NkFormatBytesPerBlock
	 * @brief Donne le nombre d'octets d'un bloc d'un format compressé.
	 * @param f Format.
	 * @return 8 pour BC1 et ETC2 RGB, 16 pour les autres formats par blocs, 0 pour un format linéaire.
	 */
	inline uint32 NkFormatBytesPerBlock(NkGPUFormat f) {
		switch (f) {
			// 8 octets pour 16 pixels
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB:
			case NkGPUFormat::NK_GPUFormat_ETC2_RGB_Unorm:
				return 8u;
			// 16 octets pour 16 pixels
			case NkGPUFormat::NK_GPUFormat_BC3_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC3_SRGB:
			case NkGPUFormat::NK_GPUFormat_BC5_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC5_Snorm:
			case NkGPUFormat::NK_GPUFormat_BC7_Unorm:
			case NkGPUFormat::NK_GPUFormat_BC7_SRGB:
			case NkGPUFormat::NK_GPUFormat_ETC2_RGBA_Unorm:
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_Unorm:
			case NkGPUFormat::NK_GPUFormat_ASTC_4_X4_SRGB:
				return 16u;
			default:
				return 0u; // rempli plus bas par l'octet-par-pixel
		}
	}

	/**
	 * @fn NkFormatBytesPerPixel
	 * @brief Donne le nombre d'octets d'un pixel d'un format linéaire (déclaration anticipée, définie plus bas).
	 * @param f Format.
	 * @return Octets par pixel, ou 0 pour un format par blocs ou un format que la table ne connaît pas.
	 */
	inline uint32 NkFormatBytesPerPixel(NkGPUFormat f);

	// Pas de ligne : octets d'une rangee de pixels, ou d'une rangee de BLOCS.
	// C'est la fonction que les dorsaux doivent appeler.
	/**
	 * @fn NkFormatRowPitch
	 * @brief Donne le pas d'une rangée : les octets d'une rangée de pixels, ou d'une rangée de blocs.
	 * @param f     Format.
	 * @param width Largeur en pixels.
	 * @return Octets d'une rangée ; la largeur s'arrondit au bloc supérieur pour un format par blocs.
	 * @note C'est la fonction que les dorsaux appellent, plutôt que largeur * NkFormatBytesPerPixel.
	 */
	inline uint32 NkFormatRowPitch(NkGPUFormat f, uint32 width) {
		if (NkFormatIsBlockCompressed(f)) {
			uint32 bw = 4u, bh = 4u;
			NkFormatBlockDim(f, bw, bh);
			const uint32 blocksX = (width + bw - 1u) / bw; // arrondi AU BLOC SUPERIEUR
			return blocksX * NkFormatBytesPerBlock(f);
		}
		return width * NkFormatBytesPerPixel(f);
	}

	// Taille totale d'un niveau. Pour un format par blocs, la HAUTEUR aussi
	// s'arrondit au bloc superieur : une texture 6x6 en BC1 occupe 2x2 blocs,
	// pas 2x1,5.
	/**
	 * @fn NkFormatImageSize
	 * @brief Donne la taille en octets d'un niveau de texture.
	 * @param f      Format.
	 * @param width  Largeur en pixels.
	 * @param height Hauteur en pixels.
	 * @return Octets du niveau ; pour un format par blocs, largeur et hauteur s'arrondissent au bloc supérieur
	 *         (une image 6x6 en BC1 occupe 2x2 blocs).
	 */
	inline uint64 NkFormatImageSize(NkGPUFormat f, uint32 width, uint32 height) {
		if (NkFormatIsBlockCompressed(f)) {
			uint32 bw = 4u, bh = 4u;
			NkFormatBlockDim(f, bw, bh);
			const uint64 blocksX = (width + bw - 1u) / bw;
			const uint64 blocksY = (height + bh - 1u) / bh;
			return blocksX * blocksY * NkFormatBytesPerBlock(f);
		}
		return uint64(NkFormatRowPitch(f, width)) * uint64(height);
	}

	// Nombre de RANGEES a copier pour un niveau : des rangees de blocs quand le
	// format est compresse. Un dorsal qui boucle sur `height` au lieu de ça
	// ecrirait quatre fois trop.
	/**
	 * @fn NkFormatRowCount
	 * @brief Donne le nombre de rangées à copier pour un niveau.
	 * @param f      Format.
	 * @param height Hauteur en pixels.
	 * @return La hauteur pour un format linéaire ; le nombre de rangées de blocs (arrondi au-dessus) sinon.
	 */
	inline uint32 NkFormatRowCount(NkGPUFormat f, uint32 height) {
		if (NkFormatIsBlockCompressed(f)) {
			uint32 bw = 4u, bh = 4u;
			NkFormatBlockDim(f, bw, bh);
			return (height + bh - 1u) / bh;
		}
		return height;
	}

	/// @brief ⚠️ REND 0 POUR TOUT FORMAT PAR BLOCS, ET C'EST VOULU : voir le pave
	/// ci-dessus. Utiliser `NkFormatRowPitch` / `NkFormatImageSize`.
	inline uint32 NkFormatBytesPerPixel(NkGPUFormat f) {
		switch (f) {
			case NkGPUFormat::NK_GPUFormat_R8_Unorm:
				return 1;
			case NkGPUFormat::NK_GPUFormat_RG8_Unorm:
				return 2;
			case NkGPUFormat::NK_GPUFormat_RGBA8_Unorm:
			case NkGPUFormat::NK_GPUFormat_BGRA8_Unorm:
			case NkGPUFormat::NK_GPUFormat_RGBA8_SRGB:
			case NkGPUFormat::NK_GPUFormat_R32_Float:
			case NkGPUFormat::NK_GPUFormat_D32_Float:
				return 4;
			case NkGPUFormat::NK_GPUFormat_RG16_Float:
				return 4;
			case NkGPUFormat::NK_GPUFormat_RGBA16_Float:
				return 8;
			case NkGPUFormat::NK_GPUFormat_RG32_Float:
				return 8;
			case NkGPUFormat::NK_GPUFormat_RGBA32_Float:
				return 16;
			case NkGPUFormat::NK_GPUFormat_RGB32_Float:
				return 12;
			default:
				return 0;
		}
	}

	// =============================================================================
	// Vertex format pour VertexAttribute
	// Défini par l'utilisateur via NkGPUFormat : le RHI ne préjuge pas de la structure
	// des vertices. Utiliser NkGPUFormat pour décrire chaque attribut.
	// =============================================================================
	/**
	 * @typedef NkVertexFormat
	 * @brief Format d'un attribut de sommet : le même type que NkGPUFormat.
	 */
	using NkVertexFormat = NkGPUFormat;

	/**
	 * @fn NkVertexFormatSize
	 * @brief Donne la taille en octets d'un attribut de sommet.
	 * @param f Format de l'attribut.
	 * @return Le résultat de NkFormatBytesPerPixel(f).
	 * @note Rend 0 pour les formats que NkFormatBytesPerPixel ne connaît pas (entiers, SNORM, R16...).
	 */
	inline uint32 NkVertexFormatSize(NkVertexFormat f) {
		return NkFormatBytesPerPixel(f);
	}

	// =============================================================================
	// Index format
	// =============================================================================
	/**
	 * @enum NkIndexFormat
	 * @brief Largeur des indices d'un tampon d'indices : 16 ou 32 bits.
	 */
	enum class NkIndexFormat : uint32 { NK_IndexFormat_Uint16, NK_IndexFormat_Uint32 };

	// =============================================================================
	// Usage des ressources (buffers, textures)
	// =============================================================================
	/**
	 * @enum NkResourceUsage
	 * @brief Qui lit et qui écrit une ressource (GPU seul, CPU vers GPU, GPU vers CPU, ou fixée à la création).
	 */
	enum class NkResourceUsage : uint32 {
		NK_ResourceUsage_Default = 0,	///< GPU read/write, pas d'accès CPU direct
		NK_ResourceUsage_Upload = 1,	///< CPU write → GPU read (staging, uniforms dynamiques)
		NK_ResourceUsage_Readback = 2,	///< GPU write → CPU read (screenshots, readbacks)
		NK_ResourceUsage_Immutable = 3, ///< Init une fois, jamais modifié (géométrie statique)
	};

	// =============================================================================
	// Flags de bind (utilisation de la ressource dans le pipeline)
	// =============================================================================
	/**
	 * @enum NkBindFlags
	 * @brief Drapeaux combinables : les usages d'une ressource dans le pipeline (sommets, uniformes, cible...).
	 */
	enum class NkBindFlags : uint32 {
		NK_BindFlags_None = 0, ///< aucun usage
		NK_BindFlags_Vertex_Buffer = 1 << 0, ///< tampon de sommets
		NK_BindFlags_Index_Buffer = 1 << 1, ///< tampon d'indices
		NK_BindFlags_Uniform_Buffer = 1 << 2,	///< Constant Buffer
		NK_BindFlags_Storage_Buffer = 1 << 3,	///< SSBO / UAV Buffer
		NK_BindFlags_Shader_Resource = 1 << 4,	///< Texture SRV / Buffer SRV
		NK_BindFlags_Unordered_Access = 1 << 5, ///< UAV / Storage Image
		NK_BindFlags_Render_Target = 1 << 6, ///< cible de couleur
		NK_BindFlags_Depth_Stencil = 1 << 7, ///< cible de profondeur et de pochoir
		NK_BindFlags_Indirect_Args = 1 << 8, ///< Draw/Dispatch indirect
		NK_BindFlags_Transfer_Src = 1 << 9, ///< source d'une copie
		NK_BindFlags_Transfer_Dst = 1 << 10, ///< destination d'une copie
	};

	/**
	 * @fn operator|
	 * @brief Réunit deux jeux de drapeaux.
	 * @param a Premier jeu.
	 * @param b Second jeu.
	 * @return Le OU bit à bit des deux.
	 */
	inline NkBindFlags operator|(NkBindFlags a, NkBindFlags b) {
		return (NkBindFlags)((uint32)a | (uint32)b);
	}

	/**
	 * @fn operator&
	 * @brief Garde les drapeaux communs à deux jeux.
	 * @param a Premier jeu.
	 * @param b Second jeu.
	 * @return Le ET bit à bit des deux.
	 */
	inline NkBindFlags operator&(NkBindFlags a, NkBindFlags b) {
		return (NkBindFlags)((uint32)a & (uint32)b);
	}

	/**
	 * @fn operator~
	 * @brief Inverse un jeu de drapeaux (pour en retirer avec &).
	 * @param a Jeu à inverser.
	 * @return Le complément bit à bit.
	 */
	inline NkBindFlags operator~(NkBindFlags a) {
		return (NkBindFlags)(~(uint32)a);
	}

	// inline operator bool(NkBindFlags f) {
	//     return ((uint32)f) != 0;
	// }

	/**
	 * @fn NkHasFlag
	 * @brief Dit si un jeu de drapeaux contient au moins un des drapeaux demandés.
	 * @param flags Jeu à examiner.
	 * @param bit   Drapeau (ou drapeaux) cherché.
	 * @return Vrai si flags & bit n'est pas nul.
	 */
	inline bool NkHasFlag(NkBindFlags flags, NkBindFlags bit) {
		return ((uint32)flags & (uint32)bit) != 0;
	}

	// =============================================================================
	// Type de buffer
	// =============================================================================
	/**
	 * @enum NkBufferType
	 * @brief Rôle principal d'un tampon : sommets, indices, uniformes, stockage, arguments indirects ou transit.
	 */
	enum class NkBufferType : uint32 {
		NK_BufferType_Vertex, ///< tampon de sommets
		NK_BufferType_Index, ///< tampon d'indices
		NK_BufferType_Uniform, ///< tampon d'uniformes
		NK_BufferType_Storage, ///< tampon de stockage
		NK_BufferType_Indirect, ///< arguments d'un dessin ou d'un calcul indirect
		NK_BufferType_Staging ///< tampon de transit entre le processeur et la carte
	};

	// =============================================================================
	// Type de texture
	// =============================================================================
	/**
	 * @enum NkTextureType
	 * @brief Forme d'une texture : 1D, 2D, 3D, cube, tableau 2D ou tableau de cubes.
	 */
	enum class NkTextureType : uint32 {
		NK_TextureType_Tex_1D, ///< texture à une dimension
		NK_TextureType_Tex_2D, ///< texture à deux dimensions
		NK_TextureType_Tex_3D, ///< texture à trois dimensions
		NK_TextureType_Cube, ///< texture cube (six faces)
		NK_TextureType_Tex_2D_Array, ///< tableau de textures à deux dimensions
		NK_TextureType_Cube_Array ///< tableau de textures cubes
	};

	// =============================================================================
	// Sample count (MSAA)
	// =============================================================================
	/**
	 * @enum NkSampleCount
	 * @brief Nombre d'échantillons par pixel (multi-échantillonnage, MSAA) ; la valeur est le nombre lui-même.
	 */
	enum class NkSampleCount : uint32 {
		NK_SampleCount_S1 = 1, ///< 1 échantillon par pixel
		NK_SampleCount_S2 = 2, ///< 2 échantillons par pixel
		NK_SampleCount_S4 = 4, ///< 4 échantillons par pixel
		NK_SampleCount_S8 = 8, ///< 8 échantillons par pixel
		NK_SampleCount_S16 = 16, ///< 16 échantillons par pixel
		NK_SampleCount_S32 = 32, ///< 32 échantillons par pixel
		NK_SampleCount_S64 = 64 ///< 64 échantillons par pixel
	};

	// =============================================================================
	// Shader stage
	// =============================================================================

	// NkShaderStage = nom historique RHI de l'étage de shader. L'enum unique est
	// NkSLStage (possédé par NKSL, NkSLShaderStage.h) ; on en porte le nom ici.
	// Les opérateurs |, &, ~ et NkSLStageToString viennent de NkSLShaderStage.h.
	/**
	 * @typedef NkShaderStage
	 * @brief Étapes de nuanceur (sommets, fragments, calcul...) : le nom historique du RHI pour NkSLStage de NKSL.
	 */
	using NkShaderStage = NkSLStage;

	// =============================================================================
	// Push Constant Range
	// =============================================================================
	/**
	 * @struct NkPushConstantRange
	 * @brief Plage de constantes poussées : les étapes qui la voient, son décalage et sa taille en octets.
	 */
	struct NkPushConstantRange {
			NkShaderStage stages = NkShaderStage::NK_SLStage_All_Graphics; ///< étages qui lisent la plage
			uint32 offset = 0; ///< décalage de la plage, en octets
			uint32 size = 0; ///< taille de la plage, en octets
	};

	// =============================================================================
	// Topology primitive
	// =============================================================================
	/**
	 * @enum NkPrimitiveTopology
	 * @brief Manière d'assembler les sommets en primitives (triangles, lignes, points, patchs de tessellation).
	 */
	enum class NkPrimitiveTopology : uint32 {
		NK_PrimitiveTopology_Triangle_List, ///< triangles indépendants
		NK_PrimitiveTopology_Triangle_Strip, ///< bande de triangles
		NK_PrimitiveTopology_Triangle_Fan, ///< éventail de triangles
		NK_PrimitiveTopology_Line_List, ///< segments indépendants
		NK_PrimitiveTopology_Line_Strip, ///< ligne brisée
		NK_PrimitiveTopology_Point_List, ///< points
		NK_PrimitiveTopology_Patch_List ///< carreaux de tessellation
	};

	// =============================================================================
	// Fill / Cull mode
	// =============================================================================
	/**
	 * @enum NkFillMode
	 * @brief Remplissage des polygones : plein, fil de fer ou points.
	 */
	enum class NkFillMode : uint32 { NK_FillMode_Solid, NK_FillMode_Wireframe, NK_FillMode_Point };
	/**
	 * @enum NkCullMode
	 * @brief Faces écartées avant la rastérisation : aucune, avant ou arrière.
	 */
	enum class NkCullMode : uint32 { NK_CullMode_None, NK_CullMode_Front, NK_CullMode_Back };
	/**
	 * @enum NkFrontFace
	 * @brief Sens d'enroulement qui désigne la face avant : antihoraire (CCW) ou horaire (CW).
	 */
	enum class NkFrontFace : uint32 { NK_FrontFace_CCW, NK_FrontFace_CW };

	// =============================================================================
	// Depth / Stencil ops
	// =============================================================================
	/**
	 * @enum NkCompareOp
	 * @brief Comparaison des tests de profondeur, de gabarit et des échantillonneurs de comparaison.
	 */
	enum class NkCompareOp : uint32 {
		NK_CompareOp_Never, ///< ne passe jamais
		NK_CompareOp_Less, ///< passe si la valeur est plus petite
		NK_CompareOp_Equal, ///< passe si la valeur est égale
		NK_CompareOp_Less_Equal, ///< passe si la valeur est plus petite ou égale
		NK_CompareOp_Greater, ///< passe si la valeur est plus grande
		NK_CompareOp_Not_Equal, ///< passe si la valeur est différente
		NK_CompareOp_Greater_Equal, ///< passe si la valeur est plus grande ou égale
		NK_CompareOp_Always ///< passe toujours
	};

	/**
	 * @enum NkStencilOp
	 * @brief Action sur la valeur de gabarit après un test (garder, zéro, remplacer, incrémenter...).
	 */
	enum class NkStencilOp : uint32 {
		NK_StencilOp_Keep, ///< garde la valeur
		NK_StencilOp_Zero, ///< met zéro
		NK_StencilOp_Replace, ///< met la valeur de référence
		NK_StencilOp_Incr_Clamp, ///< ajoute un, borné au maximum
		NK_StencilOp_Decr_Clamp, ///< retire un, borné à zéro
		NK_StencilOp_Invert, ///< inverse les bits
		NK_StencilOp_Incr_Wrap, ///< ajoute un, avec retour à zéro
		NK_StencilOp_Decr_Wrap ///< retire un, avec retour au maximum
	};

	// =============================================================================
	// Blend
	// =============================================================================
	/**
	 * @enum NkBlendFactor
	 * @brief Facteur qui multiplie la source ou la destination dans le mélange des couleurs.
	 */
	enum class NkBlendFactor : uint32 {
		NK_BlendFactor_Zero, ///< zéro
		NK_BlendFactor_One, ///< un
		NK_BlendFactor_Src_Color, ///< la couleur source
		NK_BlendFactor_One_Minus_Src_Color, ///< un moins la couleur source
		NK_BlendFactor_Dst_Color, ///< la couleur de destination
		NK_BlendFactor_One_Minus_Dst_Color, ///< un moins la couleur de destination
		NK_BlendFactor_Src_Alpha, ///< l'alpha source
		NK_BlendFactor_One_Minus_Src_Alpha, ///< un moins l'alpha source
		NK_BlendFactor_Dst_Alpha, ///< l'alpha de destination
		NK_BlendFactor_One_Minus_Dst_Alpha, ///< un moins l'alpha de destination
		NK_BlendFactor_Constant_Color, ///< la couleur constante du mélange
		NK_BlendFactor_One_Minus_Constant_Color, ///< un moins la couleur constante du mélange
		NK_BlendFactor_Src_Alpha_Saturate ///< le plus petit de l'alpha source et de un moins l'alpha de destination
	};

	/**
	 * @enum NkBlendOp
	 * @brief Opération qui combine source et destination pondérées : somme, différences, minimum ou maximum.
	 */
	enum class NkBlendOp : uint32 {
		NK_BlendOp_Add, ///< source plus destination
		NK_BlendOp_Sub, ///< source moins destination
		NK_BlendOp_Rev_Sub, ///< destination moins source
		NK_BlendOp_Min, ///< le plus petit des deux
		NK_BlendOp_Max ///< le plus grand des deux
	};

	// =============================================================================
	// Filter / Address mode (samplers)
	// =============================================================================
	/**
	 * @enum NkFilter
	 * @brief Filtrage d'un échantillonneur à l'agrandissement et à la réduction : plus proche, linéaire ou cubique.
	 */
	enum class NkFilter : uint32 { NK_Filter_Nearest, NK_Filter_Linear, NK_Filter_Cubic };

	/**
	 * @enum NkMipFilter
	 * @brief Filtrage entre niveaux de mip : aucun (niveau 0 seul), plus proche ou linéaire.
	 */
	enum class NkMipFilter : uint32 { NK_MipFilter_None, NK_MipFilter_Nearest, NK_MipFilter_Linear };

	/**
	 * @enum NkAddressMode
	 * @brief Traitement des coordonnées de texture hors de [0, 1] : répéter, miroir, coller au bord ou à la bordure.
	 */
	enum class NkAddressMode : uint32 {
		NK_AddressMode_Repeat, ///< la texture se répète
		NK_AddressMode_Mirrored_Repeat, ///< la texture se répète en miroir
		NK_AddressMode_Clamp_To_Edge, ///< le bord se prolonge
		NK_AddressMode_Clamp_To_Border, ///< la couleur de bordure au-delà du bord
		NK_AddressMode_Mirror_Clamp_To_Edge ///< un miroir, puis le bord se prolonge
	};

	/**
	 * @enum NkBorderColor
	 * @brief Couleur lue hors de la texture en mode NK_AddressMode_Clamp_To_Border : noir transparent, noir ou blanc
	 * opaques.
	 */
	enum class NkBorderColor : uint32 {
		NK_BorderColor_Transparent_Black, ///< noir transparent
		NK_BorderColor_Opaque_Black, ///< noir opaque
		NK_BorderColor_Opaque_White ///< blanc opaque
	};

	// =============================================================================
	// Attachment load / store
	// =============================================================================
	/**
	 * @enum NkLoadOp
	 * @brief Contenu d'une attache au début d'une passe : conservé, effacé, ou indifférent.
	 */
	enum class NkLoadOp : uint32 { NK_LoadOp_Load, NK_LoadOp_Clear, NK_LoadOp_Dont_Care };
	/**
	 * @enum NkStoreOp
	 * @brief Sort d'une attache à la fin d'une passe : écrite, indifférente, ou résolue (multi-échantillonnage).
	 */
	enum class NkStoreOp : uint32 { NK_StoreOp_Store, NK_StoreOp_Dont_Care, NK_StoreOp_Resolve };

	// =============================================================================
	// Pipeline stage (pour les barrières)
	// =============================================================================
	/**
	 * @enum NkPipelineStage
	 * @brief Étapes du pipeline, combinables, qui bornent une barrière (ce qui doit finir, ce qui doit attendre).
	 */
	enum class NkPipelineStage : uint32 {
		NK_PipelineStage_None = 0, ///< aucun étage
		NK_PipelineStage_Top_Of_Pipe = 1 << 0, ///< le début du pipeline
		NK_PipelineStage_Vertex_Input = 1 << 1, ///< la lecture des sommets
		NK_PipelineStage_Vertex_Shader = 1 << 2, ///< le nuanceur de sommets
		NK_PipelineStage_Fragment_Shader = 1 << 3, ///< le nuanceur de fragments
		NK_PipelineStage_Early_Fragment = 1 << 4, ///< les tests de profondeur avant le nuanceur de fragments
		NK_PipelineStage_Late_Fragment = 1 << 5, ///< les tests de profondeur après le nuanceur de fragments
		NK_PipelineStage_Color_Attachment = 1 << 6, ///< l'écriture des cibles de couleur
		NK_PipelineStage_Compute_Shader = 1 << 7, ///< le nuanceur de calcul
		NK_PipelineStage_Transfer = 1 << 8, ///< les copies
		NK_PipelineStage_Bottom_Of_Pipe = 1 << 9, ///< la fin du pipeline
		NK_PipelineStage_All_Graphics = 1 << 10, ///< tous les étages graphiques
		NK_PipelineStage_All_Commands = 1 << 11 ///< toutes les commandes
	};

	/**
	 * @fn operator|
	 * @brief Réunit deux jeux d'étapes du pipeline.
	 * @param a Premier jeu.
	 * @param b Second jeu.
	 * @return Le OU bit à bit des deux.
	 */
	inline NkPipelineStage operator|(NkPipelineStage a, NkPipelineStage b) {
		return (NkPipelineStage)((uint32)a | (uint32)b);
	}

	// =============================================================================
	// Resource state (état courant d'une ressource)
	// =============================================================================
	/**
	 * @enum NkResourceState
	 * @brief État d'utilisation courant d'une ressource, qu'une barrière fait passer d'un usage à l'autre.
	 */
	enum class NkResourceState : uint32 {
		NK_ResourceState_Undefined, ///< contenu indéfini
		NK_ResourceState_Common, ///< état commun, sans usage particulier
		NK_ResourceState_Vertex_Buffer, ///< lue comme tampon de sommets
		NK_ResourceState_Index_Buffer, ///< lue comme tampon d'indices
		NK_ResourceState_Uniform_Buffer, ///< lue comme tampon d'uniformes
		NK_ResourceState_Shader_Read, ///< lue par un nuanceur
		NK_ResourceState_Shader_Write, ///< écrite par un nuanceur
		NK_ResourceState_Render_Target, ///< cible de couleur
		NK_ResourceState_Depth_Read, ///< profondeur en lecture seule
		NK_ResourceState_Depth_Write, ///< profondeur en écriture
		NK_ResourceState_Present, ///< prête à être présentée
		NK_ResourceState_Transfer_Src, ///< source d'une copie
		NK_ResourceState_Transfer_Dst, ///< destination d'une copie
		NK_ResourceState_Unordered_Access, ///< accès en lecture et en écriture sans ordre
		NK_ResourceState_Indirect_Arg ///< arguments d'un dessin ou d'un calcul indirect
	};

	// =============================================================================
	// Queue type : pour le multi-queue submit
	// =============================================================================
	/**
	 * @enum NkQueueType
	 * @brief File de soumission : graphique (principale), calcul asynchrone, copie, ou présentation.
	 */
	enum class NkQueueType : uint32 {
		NK_QueueType_Graphics = 0, ///< graphics + compute + copy (queue principale)
		NK_QueueType_Compute = 1,  ///< compute + copy (async compute queue)
		NK_QueueType_Transfer = 2, ///< copy uniquement (DMA engine dédié)
		NK_QueueType_Present = 3   ///< présentation (peut être identique à NK_QueueType_Graphics)
	};

	// =============================================================================
	// Viewport et scissor
	// =============================================================================
	/**
	 * @struct NkViewport
	 * @brief Zone de l'image où la rastérisation projette la scène : origine, taille et plage de profondeur.
	 * @note flipY vaut vrai par défaut : sous Vulkan, l'axe Y est retourné pour suivre la convention d'OpenGL ;
	 *       une passe d'ombre le met à faux.
	 */
	struct NkViewport {
			float32 x = 0, y = 0; ///< coin de la zone, en pixels
			float32 width = 0, height = 0; ///< taille de la zone, en pixels
			float32 minDepth = 0.f, maxDepth = 1.f; ///< plage de profondeur
			bool flipY = true; ///< Vulkan : inverse Y pour passer en convention OpenGL. Mettre false pour shadow pass.

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkViewport() = default;

			/// @brief Construit une zone d'affichage.
			/// @param x Abscisse du coin, en pixels.
			/// @param y Ordonnée du coin, en pixels.
			/// @param w Largeur, en pixels.
			/// @param h Hauteur, en pixels.
			/// @param minD Profondeur minimale.
			/// @param maxD Profondeur maximale.
			/// @param flipY Voir le champ flipY.
			NkViewport(float32 x, float32 y, float32 w, float32 h, float32 minD = 0.f, float32 maxD = 1.f,
					   bool flipY = true)
				: x(x), y(y), width(w), height(h), minDepth(minD), maxDepth(maxD), flipY(flipY) {
			}
	};

	/**
	 * @typedef NkRect2D
	 * @brief Rectangle entier en pixels (math::NkIntRect).
	 */
	using NkRect2D = math::NkIntRect;

	/**
	 * @typedef NkScissor
	 * @brief Rectangle de découpe : les pixels hors de lui ne sont pas écrits.
	 */
	using NkScissor = NkRect2D;

	// =============================================================================
	// Clear values
	// =============================================================================
	/**
	 * @typedef NkClearColor
	 * @brief Couleur d'effacement, en flottants (math::NkColorF).
	 */
	using NkClearColor = math::NkColorF;

	/**
	 * @struct NkClearDepth
	 * @brief Valeurs d'effacement d'une attache de profondeur : profondeur (1 par défaut) et gabarit (0).
	 */
	struct NkClearDepth {
			float32 depth = 1.f; ///< profondeur d'effacement
			uint32 stencil = 0; ///< pochoir d'effacement
	};

	/**
	 * @union NkClearValue
	 * @brief Valeur d'effacement d'une attache : une couleur ou une profondeur-gabarit ; noir opaque par défaut.
	 */
	union NkClearValue {
			NkClearColor color; ///< couleur d'effacement
			NkClearDepth depthStencil; ///< profondeur et pochoir d'effacement

			/// @brief Construit une valeur d'effacement : noir opaque, profondeur 1, pochoir 0.
			NkClearValue() : color{0, 0, 0, 1} {
			}
	};

	// =============================================================================
	// Résultat d'opération RHI
	// =============================================================================
	/**
	 * @enum NkRHIResult
	 * @brief Résultat d'une opération du RHI : NK_OK ou la cause de l'échec.
	 */
	enum class NkRHIResult : uint32 {
		NK_RHIResult_OK = 0, ///< réussite
		NK_RHIResult_Out_Of_Memory, ///< mémoire épuisée
		NK_RHIResult_Device_Lost, ///< device perdu
		NK_RHIResult_Invalid_Param, ///< paramètre invalide
		NK_RHIResult_Not_Supported, ///< non pris en charge par ce dorsal
		NK_RHIResult_Already_Exists, ///< existe déjà
		NK_RHIResult_Timeout, ///< délai dépassé
		NK_RHIResult_Unknown, ///< erreur inconnue
	};

	/**
	 * @fn NkSucceeded
	 * @brief Dit si une opération a réussi.
	 * @param r Résultat à tester.
	 * @return Vrai pour NK_OK seulement.
	 */
	inline bool NkSucceeded(NkRHIResult r) {
		return r == NkRHIResult::NK_RHIResult_OK;
	}

	/**
	 * @fn NkRHIResultName
	 * @brief Donne le nom lisible d'un résultat, pour les journaux.
	 * @param r Résultat.
	 * @return Une chaîne constante (« Ok », « OutOfMemory »...).
	 * @note NK_RHIResult_Already_Exists et NK_RHIResult_Timeout rendent « Unknown » : la table ne les nomme pas.
	 */
	inline const char *NkRHIResultName(NkRHIResult r) {
		switch (r) {
			case NkRHIResult::NK_RHIResult_OK:
				return "Ok";
			case NkRHIResult::NK_RHIResult_Out_Of_Memory:
				return "OutOfMemory";
			case NkRHIResult::NK_RHIResult_Device_Lost:
				return "DeviceLost";
			case NkRHIResult::NK_RHIResult_Invalid_Param:
				return "InvalidParam";
			case NkRHIResult::NK_RHIResult_Not_Supported:
				return "NotSupported";
			default:
				return "Unknown";
		}
	}

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKTYPES_H__
