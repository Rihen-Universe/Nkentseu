/**
 * @file NkTextureAsset.h
 * @brief L'actif de texture .nkasset : des métadonnées légères qui renvoient à un fichier image sur le disque.
 * @details NKRenderer Phase H
 *
 *          Asset-based texture loading. Le .nkasset contient des METADATA legeres
 *          (chemin source, format cible, mips, srgb, sampler config) et REFERENCE un
 *          fichier image standard (PNG/JPEG/HDR/EXR) sur disque via sourceFilePath.
 *
 *          Avantages vs payload embedded :
 *            - Asset .nkasset reste petit (~200 bytes au lieu de 1+ MB).
 *            - Le PNG source reste editable directement (pas besoin de re-importer).
 *            - Hot-reload trivial : NkFileWatcher sur le PNG -> reload texture.
 *            - L'utilisateur peut remplacer le PNG sans toucher l'asset.
 *
 *          Format binaire .nkasset Texture2D :
 *            Header(40B) + NkAssetMetadata + Payload(NkTextureAsset serialise)
 *
 *          Type asset : NkAssetType::NK_AssetType_Texture_2D (deja declare).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKTEXTUREASSET_H__
#define __NKENTSEU_NKRENDERER_NKTEXTUREASSET_H__
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKSerialization/NkISerializable.h"
#include "NKSerialization/Asset/NkAssetMetadata.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"
#include "NKRHI/Core/NkTypes.h" // NkGPUFormat

#ifdef GetObject
#undef GetObject
#endif

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Payload .nkasset pour une texture 2D
		 */
		struct NkTextureAsset : public NkISerializable {
				/// @brief Source : chemin disque relatif au CWD (typique Resources/...)
				/// Le loader read ce fichier via NkImage::Load() qui auto-detecte.
				NkString sourceFilePath;

				/// @brief Format GPU cible. NK_GPUFormat_RGBA8_Unorm pour albedo/normal/orm classiques,
				/// NK_GPUFormat_RGBA16_Float pour HDR/specular/emission, NK_BC* compressé pour
				/// optimisation (compression a faire lors de l'import si supporte).
				NkGPUFormat targetFormat = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;

				/// @brief Generation auto des mipmaps (recommande pour samplers minLOD).
				bool generateMips = true;

				/// @brief Espace colorimetrique sRGB : true pour albedo, false pour normal/data.
				bool sRGB = true;

				/// @brief Sampler par defaut : LinearRepeat / Aniso16 / Clamp.
				/// 0=Linear, 1=Nearest, 2=Anisotropic16, 3=ClampLinear
				int32 samplerPreset = 0;

				/// @brief Mode alpha : 0=Opaque, 1=AlphaBlend, 2=AlphaTest (cutoff)
				int32 alphaMode = 0;
				float32 alphaCutoff = 0.5f; ///< si alphaMode == 2

				/// @brief Le nom du type de ressource.
				/// @return Le nom, texte statique.
				[[nodiscard]] const char *GetTypeName() const noexcept override {
					return "NkTextureAsset";
				}

				/// @brief Écrit la ressource dans une archive.
				/// @param ar L'archive.
				/// @return Faux en cas d'échec.
				[[nodiscard]] nk_bool Serialize(NkArchive &ar) const override {
					ar.SetString("sourceFilePath", sourceFilePath.View());
					ar.SetUInt32("targetFormat", static_cast<nk_uint32>(targetFormat));
					ar.SetBool("generateMips", generateMips);
					ar.SetBool("sRGB", sRGB);
					ar.SetInt32("samplerPreset", samplerPreset);
					ar.SetInt32("alphaMode", alphaMode);
					ar.SetFloat32("alphaCutoff", alphaCutoff);
					return true;
				}

				/// @brief Relit la ressource d'une archive.
				/// @param ar L'archive.
				/// @return Faux si l'archive est invalide.
				[[nodiscard]] nk_bool Deserialize(const NkArchive &ar) override {
					(void)ar.GetString("sourceFilePath", sourceFilePath);
					nk_uint32 fmt = 0;
					(void)ar.GetUInt32("targetFormat", fmt);
					targetFormat = static_cast<NkGPUFormat>(fmt);
					(void)ar.GetBool("generateMips", generateMips);
					(void)ar.GetBool("sRGB", sRGB);
					(void)ar.GetInt32("samplerPreset", samplerPreset);
					(void)ar.GetInt32("alphaMode", alphaMode);
					(void)ar.GetFloat32("alphaCutoff", alphaCutoff);
					return true;
				}
		};

		/**
		 * @brief Helpers Save / Load .nkasset Texture2D
		 *
		 * Approche minimaliste sans creer un sous-systeme dedie : free functions
		 * qui orchestrent NkAssetIO + NkTextureLibrary. Une integration plus
		 * poussee (cache ref-counted comme NkMaterialLibrary, hot-reload native
		 * events) viendra en Phase H v1.
		 */
		class NkTextureAssetIO {
			public:
				/// @brief Save un NkTextureAsset comme .nkasset. AssetId derive du
				/// chemin logique pour stabilite cross-session.
				static bool Save(const NkTextureAsset &asset, const NkString &outDiskPath,
								 const NkString &logicalPath, // ex "/Textures/Wood"
								 NkAssetId *outId = nullptr) noexcept;

				/// @brief Load un .nkasset Texture2D : lit metadata + payload, parse
				/// NkTextureAsset, charge l'image via NkTextureLibrary::Load
				/// (chemin source). Retourne le NkTexHandle. Echec -> {}.
				static NkTexHandle Load(const NkString &diskPath, NkTextureLibrary *texLib) noexcept;

				/// @brief Variante : load par AssetId via NkAssetRegistry.
				static NkTexHandle LoadById(const NkAssetId &id, NkTextureLibrary *texLib) noexcept;

				// ── ACTIF CUIT ───────────────────────────────────────────────
				/// @brief Ecrit un `.nktex` dont le payload est une texture DEJA CUITE
				/// (pixels au format du GPU, mipmaps precalculees) : le produit du
				/// four. `sourceFilePath` n'est garde que pour proposer une
				/// recuisson si l'original change ; le chargement ne le lit pas.
				static bool SaveBaked(const nk_uint8 *payload, nk_size payloadSize, const NkString &outDiskPath,
									  const NkString &logicalPath, const NkString &sourceFilePath = NkString(),
									  NkAssetId *outId = nullptr) noexcept;

				/// @brief Charge un actif CUIT et le televerse SANS AUCUN DECODAGE.
				/// Rend un handle nul si le fichier n'existe pas ou si son payload
				/// n'est pas une texture cuite : c'est a l'appelant de retomber sur
				/// le codec (`Load` le fait, et le DIT une fois).
				static NkTexHandle LoadBaked(const NkString &diskPath, NkTextureLibrary *texLib,
											 const NkLoadOptions *opts = nullptr) noexcept;

				/// @brief Combien de fois le message de repli a ete EMIS depuis le debut du
				/// processus. Il doit valoir 1 quel que soit le nombre de textures
				/// non cuites : « dit une fois » n'est verifiable que si le compte
				/// est lisible : un message dans un journal ne prouve rien a un banc.
				[[nodiscard]] static nk_uint32 ReportedFallbackCount() noexcept;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKTEXTUREASSET_H__
