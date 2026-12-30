/**
 * @file NkTextureLibrary.h
 * @brief La bibliothèque de textures du renderer : chargement par NKImage, cache par chemin avec compte de
 *        références, mipmaps, cubemaps, HDR et cibles de rendu.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Bibliotheque de textures du renderer :
 *            - Chargement via NKImage (PNG/JPEG/BMP/TGA/HDR/QOI/GIF/WebP/SVG)
 *            - Cache par chemin avec ref-count
 *            - Generation de mipmaps via NkImage::Resize (LANCZOS3)
 *            - Cubemap : 6 fichiers separes ou SVG/cross layout
 *            - HDR : NK_ImagePixelFormat_RGB96_F decode -> upload vers RGBA16_FLOAT GPU
 *            - Render targets (color + depth)
 *            - Default textures (delegues vers NkResources)
 *            - Backend custom optionnel via NkImageLoaderFn
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKTEXTURELIBRARY_H__
#define __NKENTSEU_NKRENDERER_NKTEXTURELIBRARY_H__
#include "NkRendererTypes.h"
#include "NkRendererResult.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/String/NkString.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"
#include "NKImage/Core/NkTextureOven.h"

namespace nkentseu {
	namespace renderer {

		class NkResources; // forward : fournit les samplers par defaut

		// =====================================================================
		// Backend custom (optionnel : remplace NKImage)
		// =====================================================================
		/// @brief Les pixels d'une image chargée.
		struct NkImageData {
				uint8 *pixels = nullptr; ///< LDR uint8 RGBA
				uint32 width = 0; ///< Largeur.
				uint32 height = 0; ///< Hauteur.
				uint32 channels = 4; ///< sortie attendue : 4 (RGBA)
				bool isHDR = false; ///< Vrai pour une image à large plage lumineuse.
				float32 *hdrPixels = nullptr; ///< si isHDR : RGBA float32
		};

		/// @brief Fonction de chargement d'image fournie par l'application.
		using NkImageLoaderFn = bool (*)(const char *path, NkImageData *out, void *user);
		/// @brief Fonction qui libère une image chargée.
		using NkImageFreeFn = void (*)(NkImageData *data, void *user);

		// =====================================================================
		// Options de chargement
		// =====================================================================
		/// @brief Les options de chargement d'une texture.
		struct NkLoadOptions {
				bool srgb = true;			///< input file en sRGB ? (PBR : albedo=true, normal=false)
				bool genMipmaps = true;		///< generer chaine de mips via Lanczos3
				bool useAnisotropic = true; ///< utilise le sampler Aniso16 (sinon Linear)
				bool useClampEdge = false;	///< sinon REPEAT
				const char *debugName = nullptr; ///< Nom de mise au point.

				// ── COMPRESSION PAR BLOCS, sur DEMANDE ────────────────────────
				// `NK_TexFormatCode_Unknown` (defaut) = pixels bruts. Le moteur ne
				// compresse JAMAIS de lui-meme : BC1 est avec perte et sans
				// alpha, l'appliquer d'office abimerait les cartes de normales et
				// mangerait l'alpha. C'est a l'appelant de le demander, carte par
				// carte. Le code voyage jusqu'a l'empreinte du cache : deux
				// compressions differentes sont deux actifs differents.
				// `NK_TexFormatCode_Auto` : le four regarde l'image et decide (BC1 sauf
				// alpha utile, normales et HDR). C'est le DEFAUT depuis le
				// 2026-09-05 : avec « aucune » le format d'actif ne gagnait rien,
				// mesure a l'appui. `NK_TexFormatCode_Unknown` = brut, explicitement.
				uint32 compression = 0xFFFFFFFFu; ///< NK_TexFormatCode_Auto
		};

		// =====================================================================
		// Description de creation manuelle
		// =====================================================================
		/// @brief La description d'une texture à créer.
		struct NkTextureCreateDesc {
				const void *pixels = nullptr; ///< Les pixels, nul pour une texture vide.
				uint32 width = 0; ///< Largeur.
				uint32 height = 0; ///< Hauteur.
				uint32 depth = 1; ///< Profondeur.
				uint32 mipLevels = 1; ///< 1 = pas de mip
				bool srgb = false; ///< Vrai pour des couleurs en sRGB.
				bool genMips = false; ///< Vrai pour créer les niveaux réduits.
				bool isHDR = false; ///< Vrai pour des flottants à large plage.
				bool isCubemap = false; ///< Vrai pour une carte cubique.
				NkGPUFormat format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm; ///< Format des pixels.
				const char *debugName = nullptr; ///< Nom de mise au point.
		};

		// =====================================================================
		// NkTextureLibrary
		// =====================================================================
		/// @brief La bibliothèque des textures : chargement, création et libération.
		class NkTextureLibrary {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkTextureLibrary() = default;
				/// @brief Libère les textures.
				~NkTextureLibrary();

				/// @brief Pas de copie.
				NkTextureLibrary(const NkTextureLibrary &) = delete;
				/// @brief Pas d'affectation.
				NkTextureLibrary &operator=(const NkTextureLibrary &) = delete;

				/// @brief Init prend NkResources en parametre pour samplers par defaut + textures fallback.
				/// resources peut etre nullptr (mode degrade : la lib creera ses propres samplers).
				NkRResult Init(NkIDevice *device, NkResources *resources = nullptr);
				/// @brief Détruit toutes les textures.
				void Shutdown();

				// ── Backend custom ────────────────────────────────────────────
				/// @brief Remplace le chargeur d'images.
				/// @param load Fonction de chargement.
				/// @param free Fonction de libération.
				/// @param user Donnée passée aux fonctions.
				void SetCustomLoader(NkImageLoaderFn load, NkImageFreeFn free, void *user);

				// ── Chargement ────────────────────────────────────────────────
				/// @brief Charge une texture.
				/// @param path Chemin.
				/// @param opts Options.
				/// @return La poignée.
				NkTexHandle Load(const NkString &path, const NkLoadOptions &opts = {});
				/// @brief Charge une image à large plage lumineuse.
				/// @param path Chemin.
				/// @param opts Options.
				/// @return La poignée.
				NkTexHandle LoadHDR(const NkString &path, const NkLoadOptions &opts = {});

				/// @brief 6 faces : ordre Vulkan/DX12/GL = +X, -X, +Y, -Y, +Z, -Z
				NkTexHandle LoadCubemap(const NkString paths[6], const NkLoadOptions &opts = {});

				// ── Creation manuelle ─────────────────────────────────────────
				/// @brief Crée une texture.
				/// @param desc Description.
				/// @return La poignée.
				NkTexHandle Create(const NkTextureCreateDesc &desc);

				// ── Actif DEJA CUIT : televersement SANS AUCUN DECODAGE ───────
				/// @brief `vue` decrit un payload `.nktex` deja en memoire : les pixels y
				/// sont dans la disposition que le GPU accepte et les mipmaps sont
				/// deja calculees. Chaque niveau est ecrit tel quel : ni codec, ni
				/// `GenerateMipmaps`.
				///
				/// ⚠️ On ne passe PAS les pixels par `NkTextureDesc::initialData` :
				/// quand `mipLevels > 1`, `CreateTexture` genere lui-meme la chaine
				/// sur le GPU (`vkCmdBlitImage` cote Vulkan) : ce serait refaire le
				/// travail que l'actif porte deja, puis l'ecraser. La texture est
				/// donc creee VIDE et chaque niveau televerse par
				/// `WriteTextureRegion`, l'entree du RHI prevue pour ça et que
				/// personne n'utilisait encore pour un mip.
				NkTexHandle CreateFromBaked(const NkTexView &view, const NkLoadOptions &opts = {});

				/// @brief Traduction du code de format STABLE du fichier vers le format
				/// GPU. Rend NK_UNDEFINED si le format n'est pas televersable : ce
				/// qui est le cas de TOUS les formats par blocs aujourd'hui.
				static NkGPUFormat GpuFormatFromCode(uint32 code);

				/// @brief La SEULE traduction des options de chargement vers les reglages de
				/// cuisson. Elle est publique pour qu'un banc puisse la comparer aux
				/// defauts du four : ces quatre champs entrent dans l'empreinte du
				/// cache, et un desaccord rendrait toute pre-cuisson introuvable sans
				/// qu'aucune erreur ne sorte.
				[[nodiscard]] static NkTexOvenSettings SettingsFromOptions(const NkLoadOptions &opts) noexcept {
					NkTexOvenSettings r;
					r.sRGB = opts.srgb;
					r.generateMips = opts.genMipmaps;
					r.addressMode = opts.useClampEdge ? nk_uint32(NK_TexAddressMode_Clamp) : nk_uint32(NK_TexAddressMode_Repeat);
					r.filterMode = opts.useAnisotropic ? nk_uint32(NK_TexFilterMode_Aniso) : nk_uint32(NK_TexFilterMode_Linear);
					r.compression = opts.compression;
					return r;
				}

				// ── Render targets ────────────────────────────────────────────
				/// @brief Crée une cible de rendu.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @param format Format.
				/// @param depth Profondeur.
				/// @param readable Vrai si les shaders la lisent.
				/// @param name Nom.
				/// @return La poignée.
				NkTexHandle CreateRenderTarget(uint32 w, uint32 h, NkGPUFormat format, bool depth = false,
											   bool readable = true, const NkString &name = "");

				// ── Update runtime ────────────────────────────────────────────
				/// @brief Remplace le contenu d'une texture.
				/// @param h Texture.
				/// @param data Pixels.
				/// @param rowPitch Octets par ligne.
				/// @param mipLevel Niveau réduit.
				/// @param layer Couche.
				/// @return Faux en cas d'échec.
				bool Update(NkTexHandle h, const void *data, uint32 rowPitch = 0, uint32 mipLevel = 0,
							uint32 layer = 0);

				// ── Lifecycle ─────────────────────────────────────────────────
				/// @brief Libère une texture et remet la poignée à vide.
				/// @param h Poignée.
				void Release(NkTexHandle &h);
				/// @brief Libère toutes les textures.
				void ReleaseAll();

				// ── Acces RHI ────────────────────────────────────────────────
				/// @brief La texture de la carte graphique.
				/// @param h Poignée.
				/// @return La texture.
				NkTextureHandle GetRHIHandle(NkTexHandle h) const;
				/// @brief L'échantillonneur d'une texture.
				/// @param h Poignée.
				/// @return L'échantillonneur.
				NkSamplerHandle GetRHISampler(NkTexHandle h) const;
				/// @brief Dit si une texture a des niveaux réduits.
				/// @param h Poignée.
				/// @return Vrai si oui.
				bool HasMipmaps(NkTexHandle h) const;

				/// @brief ── Built-ins (delegue NkResources si dispo, fallback sinon) ─
				NkTexHandle GetWhite1x1() const {
					return mWhite;
				}

				/// @brief La texture noire d'un pixel.
				/// @return La poignée.
				NkTexHandle GetBlack1x1() const {
					return mBlack;
				}

				/// @brief La carte de normales neutre d'un pixel.
				/// @return La poignée.
				NkTexHandle GetNormal1x1() const {
					return mNormal;
				}

				/// @brief La texture d'erreur.
				/// @return La poignée.
				NkTexHandle GetError() const {
					return mError;
				}

				/// @brief La table de réflectance, calculée à la demande.
				/// @return La poignée.
				NkTexHandle GetBRDFLUT(); // calcule a la demande, cache

				// ── Stats ────────────────────────────────────────────────────
				/// @brief Le nombre de textures.
				/// @return Le compte.
				uint32 GetTextureCount() const {
					return (uint32)mTextures.Size();
				}

				/// @brief La mémoire vidéo estimée.
				/// @return Les octets.
				uint64 GetEstimatedVRAMBytes() const {
					return mTotalBytes;
				}

			private:
				struct TexEntry {
						NkTextureHandle rhi;
						NkSamplerHandle sampler; // peut etre l'un des samplers de NkResources
						NkString path;
						uint32 width = 0;
						uint32 height = 0;
						uint32 mipLevels = 1;
						uint32 refCount = 0;
						bool isRT = false;
						bool isCube = false;
						bool ownsTexture = true;  // si false, la texture appartient a un autre layer
												  // (NkResources) : ne pas la detruire au release
						bool ownsSampler = false; // si true, on detruit le sampler au release
						uint64 bytes = 0;
				};

				NkIDevice *mDevice = nullptr;
				NkResources *mResources = nullptr;
				NkHashMap<uint64, TexEntry> mTextures;
				NkHashMap<NkString, NkTexHandle> mPathCache;
				uint64 mNextId = 1;
				uint64 mTotalBytes = 0;

				NkImageLoaderFn mCustomLoad = nullptr;
				NkImageFreeFn mCustomFree = nullptr;
				void *mCustomUser = nullptr;

				NkTexHandle mWhite, mBlack, mNormal, mError, mBRDFLUT;

				NkTexHandle AllocHandle();
				// `format` sert a compter la VRAM : un format par blocs n'occupe pas
				// quatre octets par pixel, et l'annoncer fausserait le seul chiffre
				// qui dit si la compression a servi. NK_UNDEFINED = « suppose du
				// RGBA8 », pour les appelants qui n'en ont pas (render targets).
				NkTexHandle WrapRHI(NkTextureHandle rhi, NkSamplerHandle sampler, uint32 w, uint32 h, uint32 mips,
									const NkString &dbgName, bool ownsSampler, bool ownsTexture = true,
									NkGPUFormat format = NkGPUFormat::NK_GPUFormat_Undefined);

				bool LoadWithNKImage(const NkString &path, NkImageData &out);

				// Cuit les pixels DEJA decodes et les ecrit dans le cache d'actifs.
				// Appelee sur un manque de cache, jamais sur une touche.
				void BakeIntoCache(const NkString &source, const NkString &bakedPath, const NkImageData &img,
								   const NkTexOvenSettings &settings);
				void FreeImageData(NkImageData &data);
				NkSamplerHandle PickSampler(const NkLoadOptions &opts) const;

				NkTexHandle UploadColorTexture(const uint8 *rgba, uint32 w, uint32 h, bool srgb, bool genMips,
											   NkSamplerHandle sampler, const char *debugName);
				NkTexHandle UploadHDRTexture(const float32 *rgbaF, uint32 w, uint32 h, NkSamplerHandle sampler,
											 const char *debugName);
				NkTexHandle UploadCubemap(const uint8 *faces[6], uint32 w, uint32 h, bool srgb, NkSamplerHandle sampler,
										  const char *debugName);

				NkTexHandle CreateBRDFLUT();
				static uint64 EstimateBytes(uint32 w, uint32 h, uint32 mips, uint32 bytesPerPixel, uint32 layers = 1);

				// Compte la VRAM d'une chaine de mips en tenant compte des BLOCS.
				// C'est `NkFormatImageSize` qui tranche, la meme fonction que les
				// dorsaux utilisent pour televerser : un seul calcul, donc pas
				// d'ecart possible entre ce qu'on envoie et ce qu'on compte.
				static uint64 StringBytes(NkGPUFormat format, uint32 w, uint32 h, uint32 mips, uint32 layers = 1);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKTEXTURELIBRARY_H__
