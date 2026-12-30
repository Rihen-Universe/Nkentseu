/**
 * @file NkDescs.h
 * @brief Descripteurs de création de toutes les ressources du RHI (tampons, textures, pipelines, passes...).
 * @ingroup RHIModule
 *
 *          Règle : chaque ressource se crée à partir d'une structure *Desc passée au périphérique. Après la création, la
 *          ressource n'est plus connue que par sa poignée opaque NkRhiHandle<>. Les fonctions statiques des descripteurs
 *          remplissent les cas courants.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKDESCS_H__
#define __NKENTSEU_NKRHI_NKDESCS_H__
#include "NKRHI/Core/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Functional/NkFunctional.h"
#include "NKMemory/NkAllocator.h"

#include <cstring>

namespace nkentseu {

	class NkICommandBuffer; // forward déclaration pour NkSubmitInfo

	// =============================================================================
	// Buffer
	// =============================================================================
	/**
	 * @struct NkBufferDesc
	 * @brief Description d'un tampon GPU : taille, rôle, usage, drapeaux de liaison et données initiales.
	 */
	struct NkBufferDesc {
			uint64 sizeBytes = 0; ///< taille du tampon, en octets
			NkBufferType type = NkBufferType::NK_BufferType_Vertex; ///< sorte de tampon
			/// @brief fréquence de mise à jour et côté de la mémoire
			NkResourceUsage usage = NkResourceUsage::NK_ResourceUsage_Default;
			NkBindFlags bindFlags = NkBindFlags::NK_BindFlags_None; ///< usages permis
			const void *initialData = nullptr; ///< nullptr = non initialisé
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun

			// Helpers statiques
			/**
			 * @fn Vertex
			 * @brief Tampon de sommets immuable, rempli à la création.
			 * @param sz   Taille en octets.
			 * @param data Données initiales (nullptr : non initialisé).
			 * @return La description (usage NK_ResourceUsage_Immutable, liaison NK_BindFlags_Vertex_Buffer).
			 */
			static NkBufferDesc Vertex(uint64 sz, const void *data = nullptr) {
				return {sz, NkBufferType::NK_BufferType_Vertex, NkResourceUsage::NK_ResourceUsage_Immutable,
						NkBindFlags::NK_BindFlags_Vertex_Buffer, data};
			}

			/**
			 * @fn VertexDynamic
			 * @brief Tampon de sommets que le CPU réécrit (usage NK_ResourceUsage_Upload).
			 * @param sz Taille en octets.
			 * @return La description.
			 */
			static NkBufferDesc VertexDynamic(uint64 sz) {
				return {sz, NkBufferType::NK_BufferType_Vertex, NkResourceUsage::NK_ResourceUsage_Upload,
						NkBindFlags::NK_BindFlags_Vertex_Buffer};
			}

			/**
			 * @fn Index
			 * @brief Tampon d'indices immuable, rempli à la création.
			 * @param sz   Taille en octets.
			 * @param data Données initiales (nullptr : non initialisé).
			 * @return La description (usage NK_ResourceUsage_Immutable, liaison NK_BindFlags_Index_Buffer).
			 */
			static NkBufferDesc Index(uint64 sz, const void *data = nullptr) {
				return {sz, NkBufferType::NK_BufferType_Index, NkResourceUsage::NK_ResourceUsage_Immutable,
						NkBindFlags::NK_BindFlags_Index_Buffer, data};
			}

			/**
			 * @fn IndexDynamic
			 * @brief Tampon d'indices que le CPU réécrit (usage NK_ResourceUsage_Upload).
			 * @param sz Taille en octets.
			 * @return La description.
			 */
			static NkBufferDesc IndexDynamic(uint64 sz) {
				return {sz, NkBufferType::NK_BufferType_Index, NkResourceUsage::NK_ResourceUsage_Upload,
						NkBindFlags::NK_BindFlags_Index_Buffer};
			}

			/**
			 * @fn Uniform
			 * @brief Tampon d'uniformes (constantes) que le CPU réécrit (usage NK_ResourceUsage_Upload).
			 * @param sz Taille en octets.
			 * @return La description (liaison NK_UNIFORM_BUFFER).
			 */
			static NkBufferDesc Uniform(uint64 sz) {
				return {sz, NkBufferType::NK_BufferType_Uniform, NkResourceUsage::NK_ResourceUsage_Upload,
						NkBindFlags::NK_BindFlags_Uniform_Buffer};
			}

			/**
			 * @fn Storage
			 * @brief Tampon de stockage, lu et écrit par les nuanceurs (SSBO ou UAV).
			 * @param sz      Taille en octets.
			 * @param cpuRead Vrai pour que le CPU puisse relire le tampon (usage NK_ResourceUsage_Readback au lieu de
			 * NK_ResourceUsage_Default).
			 * @return La description (liaisons NK_BindFlags_Storage_Buffer et NK_BindFlags_Unordered_Access).
			 */
			static NkBufferDesc Storage(uint64 sz, bool cpuRead = false) {
				NkResourceUsage usage =
					cpuRead ? NkResourceUsage::NK_ResourceUsage_Readback : NkResourceUsage::NK_ResourceUsage_Default;
				return {sz, NkBufferType::NK_BufferType_Storage, usage,
						NkBindFlags::NK_BindFlags_Storage_Buffer | NkBindFlags::NK_BindFlags_Unordered_Access};
			}

			/**
			 * @fn Staging
			 * @brief Tampon de transit que le CPU remplit avant une copie vers le GPU.
			 * @param sz Taille en octets.
			 * @return La description (type NK_BufferType_Staging, usage NK_ResourceUsage_Upload, sans liaison).
			 */
			static NkBufferDesc Staging(uint64 sz) {
				return {sz, NkBufferType::NK_BufferType_Staging, NkResourceUsage::NK_ResourceUsage_Upload,
						NkBindFlags::NK_BindFlags_None};
			}
	};

	// =============================================================================
	// Texture
	// =============================================================================
	/**
	 * @struct NkTextureDesc
	 * @brief Description d'une texture : forme, format, dimensions, niveaux, échantillons, usages et données du mip 0.
	 * @note mipLevels = 0 demande toute la chaîne de mips ; rowPitch = 0 laisse le RHI calculer le pas.
	 */
	struct NkTextureDesc {
			NkTextureType type = NkTextureType::NK_TextureType_Tex_2D; ///< sorte de texture
			NkGPUFormat format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm; ///< format des texels
			uint32 width = 1; ///< largeur, en texels
			uint32 height = 1; ///< hauteur, en texels
			uint32 depth = 1;		///< 1 pour Tex1D/Tex2D/Cube
			uint32 arrayLayers = 1; ///< 6 pour Cubemap
			uint32 mipLevels = 1;	///< 0 = génère toute la chaîne
			NkSampleCount samples = NkSampleCount::NK_SampleCount_S1; ///< échantillons par pixel
			NkBindFlags bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource; ///< usages permis
			/// @brief fréquence de mise à jour et côté de la mémoire
			NkResourceUsage usage = NkResourceUsage::NK_ResourceUsage_Default;
			const void *initialData = nullptr; ///< données du mip 0, layer 0
			uint32 rowPitch = 0;			   ///< 0 = auto calculé
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
			/// @brief Valeur de clear OPTIMISÉE (D3D12 #820) : la couleur/depth réellement utilisée
			/// pour clear ce RT. Si elle matche, le clear est rapide et SANS warning. Pour les
			/// render targets : color ; pour depth : depthStencil. Défaut (0,0,0,1)/(1,0).
			NkClearColor optClearColor = {0.f, 0.f, 0.f, 1.f};
			/// @brief profondeur d'effacement optimisée d'une cible de profondeur (voir optClearColor)
			float optClearDepth = 1.f;

			// ── Helpers ──
			/**
			 * @fn Tex2D
			 * @brief Texture 2D échantillonnable.
			 * @param w    Largeur en pixels.
			 * @param h    Hauteur en pixels.
			 * @param fmt  Format (RGBA8 sRGB par défaut).
			 * @param mips Nombre de niveaux de mip (0 : toute la chaîne).
			 * @return La description.
			 */
			static NkTextureDesc Tex2D(uint32 w, uint32 h, NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB,
									   uint32 mips = 1) {
				return {NkTextureType::NK_TextureType_Tex_2D, fmt, w, h, 1, 1, mips};
			}

			/**
			 * @fn RenderTarget
			 * @brief Cible de rendu couleur, échantillonnable ensuite.
			 * @param w    Largeur en pixels.
			 * @param h    Hauteur en pixels.
			 * @param fmt  Format (RGBA8 sRGB par défaut).
			 * @param msaa Nombre d'échantillons par pixel.
			 * @return La description (un seul mip, liaisons NK_BindFlags_Render_Target et
			 * NK_BindFlags_Shader_Resource).
			 */
			static NkTextureDesc RenderTarget(uint32 w, uint32 h,
											  NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB,
											  NkSampleCount msaa = NkSampleCount::NK_SampleCount_S1) {
				NkTextureDesc d;
				d.type = NkTextureType::NK_TextureType_Tex_2D;
				d.format = fmt;
				d.width = w;
				d.height = h;
				d.mipLevels = 1;
				d.samples = msaa;
				d.bindFlags = NkBindFlags::NK_BindFlags_Render_Target | NkBindFlags::NK_BindFlags_Shader_Resource;
				return d;
			}

			/**
			 * @fn DepthStencil
			 * @brief Cible de profondeur (et de gabarit selon le format), échantillonnable ensuite.
			 * @param w    Largeur en pixels.
			 * @param h    Hauteur en pixels.
			 * @param fmt  Format de profondeur (D32 par défaut).
			 * @param msaa Nombre d'échantillons par pixel.
			 * @return La description (un seul mip, liaisons NK_BindFlags_Depth_Stencil et
			 * NK_BindFlags_Shader_Resource).
			 */
			static NkTextureDesc DepthStencil(uint32 w, uint32 h, NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_D32_Float,
											  NkSampleCount msaa = NkSampleCount::NK_SampleCount_S1) {
				NkTextureDesc d;
				d.type = NkTextureType::NK_TextureType_Tex_2D;
				d.format = fmt;
				d.width = w;
				d.height = h;
				d.mipLevels = 1;
				d.samples = msaa;
				d.bindFlags = NkBindFlags::NK_BindFlags_Depth_Stencil | NkBindFlags::NK_BindFlags_Shader_Resource;
				return d;
			}

			/**
			 * @fn Cubemap
			 * @brief Texture cube (six faces carrées), échantillonnable.
			 * @param sz   Côté d'une face en pixels.
			 * @param fmt  Format (RGBA16 flottant par défaut).
			 * @param mips Nombre de niveaux de mip (0 par défaut : toute la chaîne).
			 * @return La description (6 couches).
			 */
			static NkTextureDesc Cubemap(uint32 sz, NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_RGBA16_Float,
										 uint32 mips = 0) {
				return {
					NkTextureType::NK_TextureType_Cube,		  fmt, sz, sz, 1, 6, mips, NkSampleCount::NK_SampleCount_S1,
					NkBindFlags::NK_BindFlags_Shader_Resource};
			}

			/**
			 * @fn Tex3D
			 * @brief Texture 3D (volume), échantillonnable et inscriptible par les nuanceurs.
			 * @param w   Largeur en pixels.
			 * @param h   Hauteur en pixels.
			 * @param d2  Profondeur en pixels.
			 * @param fmt Format (R32 flottant par défaut).
			 * @return La description (un seul mip, liaisons NK_BindFlags_Shader_Resource et
			 * NK_BindFlags_Unordered_Access).
			 */
			static NkTextureDesc Tex3D(uint32 w, uint32 h, uint32 d2,
									   NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_R32_Float) {
				return {NkTextureType::NK_TextureType_Tex_3D,
						fmt,
						w,
						h,
						d2,
						1,
						1,
						NkSampleCount::NK_SampleCount_S1,
						NkBindFlags::NK_BindFlags_Shader_Resource | NkBindFlags::NK_BindFlags_Unordered_Access};
			}
	};

	// =============================================================================
	// Sampler
	// =============================================================================
	/**
	 * @struct NkSamplerDesc
	 * @brief Description d'un échantillonneur : filtres, adressage, plage de LOD, anisotropie et comparaison.
	 */
	struct NkSamplerDesc {
			NkFilter magFilter = NkFilter::NK_Filter_Linear; ///< filtre d'agrandissement
			NkFilter minFilter = NkFilter::NK_Filter_Linear; ///< filtre de réduction
			NkMipFilter mipFilter = NkMipFilter::NK_MipFilter_Linear; ///< filtre entre deux niveaux de détail
			NkAddressMode addressU = NkAddressMode::NK_AddressMode_Repeat; ///< adressage hors de [0 ; 1], en U
			NkAddressMode addressV = NkAddressMode::NK_AddressMode_Repeat; ///< adressage hors de [0 ; 1], en V
			NkAddressMode addressW = NkAddressMode::NK_AddressMode_Repeat; ///< adressage hors de [0 ; 1], en W
			float32 mipLodBias = 0.f; ///< biais ajouté au niveau de détail
			float32 minLod = -1000.f; ///< niveau de détail minimal
			float32 maxLod = 1000.f; ///< niveau de détail maximal
			float32 maxAnisotropy = 1.f; ///< 1 = off, 16 = max
			bool compareEnable = false; ///< vrai : l'échantillonneur compare (ombres)
			NkCompareOp compareOp = NkCompareOp::NK_CompareOp_Less_Equal; ///< comparaison utilisée si compareEnable
			/// @brief couleur de bordure, pour l'adressage Clamp_To_Border
			NkBorderColor borderColor = NkBorderColor::NK_BorderColor_Transparent_Black;

			// Presets
			/**
			 * @fn Linear
			 * @brief Échantillonneur par défaut : filtrage linéaire partout, adressage répété.
			 * @return La description.
			 */
			static NkSamplerDesc Linear() {
				return {};
			}

			/**
			 * @fn Nearest
			 * @brief Échantillonneur au plus proche (texels nets, mips au plus proche), adressage répété.
			 * @return La description.
			 */
			static NkSamplerDesc Nearest() {
				NkSamplerDesc d;
				d.magFilter = NkFilter::NK_Filter_Nearest;
				d.minFilter = NkFilter::NK_Filter_Nearest;
				d.mipFilter = NkMipFilter::NK_MipFilter_Nearest;
				return d;
			}

			/**
			 * @fn Anisotropic
			 * @brief Échantillonneur linéaire avec filtrage anisotrope.
			 * @param n Anisotropie maximale (1 : désactivée, 16 : le plus haut).
			 * @return La description.
			 */
			static NkSamplerDesc Anisotropic(float32 n = 16.f) {
				NkSamplerDesc d;
				d.maxAnisotropy = n;
				return d;
			}

			/**
			 * @fn Shadow
			 * @brief Échantillonneur de comparaison pour les cartes d'ombre (moins ou égal, collé au bord).
			 * @return La description.
			 */
			static NkSamplerDesc Shadow() {
				NkSamplerDesc d;
				d.addressU = d.addressV = d.addressW = NkAddressMode::NK_AddressMode_Clamp_To_Edge;
				d.compareEnable = true;
				d.compareOp = NkCompareOp::NK_CompareOp_Less_Equal;
				d.borderColor = NkBorderColor::NK_BorderColor_Opaque_White;
				return d;
			}

			/**
			 * @fn Clamp
			 * @brief Échantillonneur linéaire dont les coordonnées collent au bord sur les trois axes.
			 * @return La description.
			 */
			static NkSamplerDesc Clamp() {
				NkSamplerDesc d;
				d.addressU = d.addressV = d.addressW = NkAddressMode::NK_AddressMode_Clamp_To_Edge;
				return d;
			}
	};

	// =============================================================================
	// Vertex layout
	// =============================================================================
	/**
	 * @struct NkVertexAttribute
	 * @brief Un attribut de sommet : son emplacement dans le nuanceur, son flux, son format et son décalage.
	 */
	struct NkVertexAttribute {
			uint32 location = 0; ///< slot dans le shader
			uint32 binding = 0;	 ///< quel vertex buffer stream
			NkVertexFormat format = NkGPUFormat::NK_GPUFormat_RGB32_Float; ///< format de l'attribut
			uint32 offset = 0;					///< offset dans le stride
			const char *semanticName = nullptr; ///< pour DX11 (POSITION, NORMAL, etc.)
			uint32 semanticIdx = 0; ///< indice de la sémantique (TEXCOORD0, TEXCOORD1...)
	};

	/**
	 * @struct NkVertexBinding
	 * @brief Un flux de sommets : son numéro, son pas en octets, et s'il avance par sommet ou par instance.
	 */
	struct NkVertexBinding {
			uint32 binding = 0; ///< numéro du flux de sommets
			uint32 stride = 0; ///< octets d'un sommet à l'autre
			bool perInstance = false; ///< false=per-vertex, true=per-instance
	};

	/**
	 * @struct NkVertexLayout
	 * @brief Disposition des sommets : la liste des attributs et celle des flux.
	 */
	struct NkVertexLayout {
			NkVector<NkVertexAttribute> attributes; ///< les attributs
			NkVector<NkVertexBinding> bindings; ///< les flux de sommets

			// Builder fluide
			/**
			 * @fn AddAttribute
			 * @brief Ajoute un attribut de sommet.
			 * @param loc    Emplacement (location) dans le nuanceur.
			 * @param bind   Numéro du flux qui le porte.
			 * @param fmt    Format de l'attribut.
			 * @param off    Décalage en octets dans le sommet.
			 * @param sem    Nom de sémantique pour DirectX (POSITION, NORMAL...) ; nullptr sinon.
			 * @param semIdx Indice de sémantique.
			 * @return La disposition elle-même, pour enchaîner les appels.
			 */
			NkVertexLayout &AddAttribute(uint32 loc, uint32 bind, NkVertexFormat fmt, uint32 off,
										 const char *sem = nullptr, uint32 semIdx = 0) {
				attributes.PushBack({loc, bind, fmt, off, sem, semIdx});
				return *this;
			}

			/**
			 * @fn AddBinding
			 * @brief Ajoute un flux de sommets.
			 * @param bind      Numéro du flux.
			 * @param stride    Pas en octets entre deux éléments.
			 * @param instanced Vrai pour avancer par instance plutôt que par sommet.
			 * @return La disposition elle-même, pour enchaîner les appels.
			 */
			NkVertexLayout &AddBinding(uint32 bind, uint32 stride, bool instanced = false) {
				bindings.PushBack({bind, stride, instanced});
				return *this;
			}
	};

	// =====================================================================
	// ================== For Software rendering ===========================
	// =====================================================================
	/**
	 * @struct NkVertexSoftware
	 * @brief Sommet du rendu logiciel : position, normale, UV, couleur, et jusqu'à 16 flottants d'attributs libres.
	 * @note Les accesseurs ignorent en silence un attribut qui dépasserait les 16 cases.
	 */
	struct NkVertexSoftware {
			math::NkVec4 position = {0, 0, 0, 1}; ///< position, en coordonnées homogènes
			math::NkVec3 normal = {0, 0, 1}; ///< normale
			math::NkVec2 uv = {0, 0}; ///< coordonnées de texture
			math::NkVec4 color = {1, 1, 1, 1}; ///< couleur

			float32 clipZ = 0.f; ///< z dans l'espace de découpage
			float32 clipW = 1.f; ///< w dans l'espace de découpage
			float32 attrs[16] = {}; ///< attributs libres interpolés
			uint32 attrCount = 0; ///< nombre d'attributs libres utilisés

			/**
			 * @fn SetAttrVec3
			 * @brief Écrit trois flottants dans les attributs libres et agrandit attrCount si besoin.
			 * @param base Indice de la première case (0 à 13).
			 * @param x    Première composante.
			 * @param y    Deuxième composante.
			 * @param z    Troisième composante.
			 */
			void SetAttrVec3(uint32 base, float32 x, float32 y, float32 z) {
				if (base + 2 < 16) {
					attrs[base] = x;
					attrs[base + 1] = y;
					attrs[base + 2] = z;
					attrCount = math::NkMax(attrCount, base + 3);
				}
			}

			/**
			 * @fn SetAttrVec4
			 * @brief Écrit quatre flottants dans les attributs libres et agrandit attrCount si besoin.
			 * @param base Indice de la première case (0 à 12).
			 * @param x    Première composante.
			 * @param y    Deuxième composante.
			 * @param z    Troisième composante.
			 * @param w    Quatrième composante.
			 */
			void SetAttrVec4(uint32 base, float32 x, float32 y, float32 z, float32 w) {
				if (base + 3 < 16) {
					attrs[base] = x;
					attrs[base + 1] = y;
					attrs[base + 2] = z;
					attrs[base + 3] = w;
					attrCount = math::NkMax(attrCount, base + 4);
				}
			}

			/**
			 * @fn GetAttrVec3
			 * @brief Lit trois flottants des attributs libres.
			 * @param base Indice de la première case.
			 * @return Le vecteur lu, ou un vecteur nul si la plage dépasse les 16 cases.
			 */
			math::NkVec3 GetAttrVec3(uint32 base) const {
				return (base + 2 < 16) ? math::NkVec3{attrs[base], attrs[base + 1], attrs[base + 2]} : math::NkVec3{};
			}

			/**
			 * @fn GetAttrVec4
			 * @brief Lit quatre flottants des attributs libres.
			 * @param base Indice de la première case.
			 * @return Le vecteur lu, ou un vecteur nul si la plage dépasse les 16 cases.
			 */
			math::NkVec4 GetAttrVec4(uint32 base) const {
				return (base + 3 < 16) ? math::NkVec4{attrs[base], attrs[base + 1], attrs[base + 2], attrs[base + 3]}
									   : math::NkVec4{};
			}
	};

	// Signature des shaders logiciels
	/**
	 * @typedef NkVertexShaderSoftware
	 * @brief Nuanceur de sommets logiciel : reçoit les données et l'indice d'un sommet, rend le sommet transformé.
	 */
	using NkVertexShaderSoftware =
		NkFunction<NkVertexSoftware(const void *vertexData, uint32 vertexIndex, const void *uniformData)>;

	/**
	 * @typedef NkPixelShaderSoftware
	 * @brief Nuanceur de pixels logiciel : reçoit le sommet interpolé, rend la couleur RGBA du pixel.
	 */
	using NkPixelShaderSoftware = NkFunction<math::NkVec4f(const NkVertexSoftware &interpolated,
														   const void *uniformData, const void *texSampler)>;

	/**
	 * @typedef NkComputeShaderSoftware
	 * @brief Nuanceur de calcul logiciel : reçoit le nombre de groupes sur X, Y et Z et les uniformes.
	 */
	using NkComputeShaderSoftware =
		NkFunction<void(uint32 groupCountX, uint32 groupCountY, uint32 groupCountZ, const void *uniformData)>;

	// =============================================================================
	// Rasterizer state
	// =============================================================================
	/**
	 * @struct NkRasterizerDesc
	 * @brief État de rastérisation : remplissage, faces écartées, sens de la face avant, biais de profondeur.
	 */
	struct NkRasterizerDesc {
			NkFillMode fillMode = NkFillMode::NK_FillMode_Solid; ///< remplissage des triangles
			NkCullMode cullMode = NkCullMode::NK_CullMode_Back; ///< faces éliminées
			NkFrontFace frontFace = NkFrontFace::NK_FrontFace_CCW; ///< sens des faces avant
			bool depthClip = true; ///< vrai : découpage en profondeur actif
			bool scissorTest = false; ///< vrai : test de ciseaux actif
			bool multisampleEnable = false; ///< vrai : anticrénelage par échantillons actif
			bool antialiasedLine = false; ///< vrai : lignes anticrénelées
			float32 depthBiasConst = 0.f; ///< biais de profondeur constant
			float32 depthBiasSlope = 0.f; ///< biais de profondeur selon la pente
			float32 depthBiasClamp = 0.f; ///< borne du biais de profondeur

			/**
			 * @fn Default
			 * @brief État par défaut : plein, faces arrière écartées, face avant antihoraire.
			 * @return La description.
			 */
			static NkRasterizerDesc Default() {
				return {};
			}

			/**
			 * @fn NoCull
			 * @brief Comme Default, mais aucune face n'est écartée.
			 * @return La description.
			 */
			static NkRasterizerDesc NoCull() {
				NkRasterizerDesc d;
				d.cullMode = NkCullMode::NK_CullMode_None;
				return d;
			}

			/**
			 * @fn Wireframe
			 * @brief Comme Default, mais en fil de fer.
			 * @return La description.
			 */
			static NkRasterizerDesc Wireframe() {
				NkRasterizerDesc d;
				d.fillMode = NkFillMode::NK_FillMode_Wireframe;
				return d;
			}

			/**
			 * @fn ShadowMap
			 * @brief État d'une passe d'ombre : biais de profondeur (constant 1,25, pente 1,75) et faces AVANT
			 * écartées.
			 * @return La description.
			 */
			static NkRasterizerDesc ShadowMap() {
				NkRasterizerDesc d;
				d.depthBiasConst = 1.25f;
				d.depthBiasSlope = 1.75f;
				d.depthBiasClamp = 0.0f;
				d.cullMode = NkCullMode::NK_CullMode_Front;
				return d;
			}
	};

	// =============================================================================
	// Depth / Stencil state
	// =============================================================================
	/**
	 * @struct NkStencilOpState
	 * @brief Test de gabarit d'une face : actions sur échec, échec de profondeur et succès, comparaison, masques.
	 */
	struct NkStencilOpState {
			NkStencilOp failOp = NkStencilOp::NK_StencilOp_Keep; ///< opération si le test de pochoir échoue
			/// @brief opération si le pochoir passe et la profondeur échoue
			NkStencilOp depthFailOp = NkStencilOp::NK_StencilOp_Keep;
			NkStencilOp passOp = NkStencilOp::NK_StencilOp_Keep; ///< opération si les deux tests passent
			NkCompareOp compareOp = NkCompareOp::NK_CompareOp_Always; ///< comparaison du test de pochoir
			uint32 compareMask = 0xFF; ///< masque appliqué avant la comparaison
			uint32 writeMask = 0xFF; ///< masque des bits écrits
			uint32 reference = 0; ///< valeur de référence
	};

	/**
	 * @struct NkDepthStencilDesc
	 * @brief État de profondeur et de gabarit : test, écriture, comparaison, et gabarit des faces avant et arrière.
	 */
	struct NkDepthStencilDesc {
			bool depthTestEnable = true; ///< vrai : test de profondeur actif
			bool depthWriteEnable = true; ///< vrai : écriture de la profondeur active
			NkCompareOp depthCompareOp = NkCompareOp::NK_CompareOp_Less; ///< comparaison du test de profondeur
			bool stencilEnable = false; ///< vrai : test de pochoir actif
			NkStencilOpState front, back; ///< réglages du pochoir pour les faces avant et arrière

			/**
			 * @fn Default
			 * @brief État par défaut : test et écriture de profondeur, comparaison « plus petit », sans gabarit.
			 * @return La description.
			 */
			static NkDepthStencilDesc Default() {
				return {};
			}

			/**
			 * @fn NoDepth
			 * @brief Ni test ni écriture de profondeur.
			 * @return La description.
			 */
			static NkDepthStencilDesc NoDepth() {
				NkDepthStencilDesc d;
				d.depthTestEnable = false;
				d.depthWriteEnable = false;
				return d;
			}

			/**
			 * @fn ReadOnly
			 * @brief Test de profondeur sans écriture (objets transparents, par exemple).
			 * @return La description.
			 */
			static NkDepthStencilDesc ReadOnly() {
				NkDepthStencilDesc d;
				d.depthWriteEnable = false;
				return d;
			}

			/**
			 * @fn DepthEqual
			 * @brief Test « égal » sans écriture : la passe qui suit une pré-passe de profondeur.
			 * @return La description.
			 */
			static NkDepthStencilDesc DepthEqual() {
				NkDepthStencilDesc d;
				d.depthCompareOp = NkCompareOp::NK_CompareOp_Equal;
				d.depthWriteEnable = false;
				return d;
			}

			/**
			 * @fn ReverseZ
			 * @brief Profondeur inversée : comparaison « plus grand », avec écriture.
			 * @return La description.
			 * @note Le framebuffer doit alors s'effacer à une profondeur de 0, pas de 1.
			 */
			static NkDepthStencilDesc ReverseZ() {
				NkDepthStencilDesc d;
				d.depthCompareOp = NkCompareOp::NK_CompareOp_Greater;
				return d;
			}
	};

	// =============================================================================
	// Blend state (par attachment)
	// =============================================================================
	/**
	 * @struct NkBlendAttachment
	 * @brief Mélange d'une attache couleur : activation, facteurs et opérations de la couleur et de l'alpha, masque.
	 */
	struct NkBlendAttachment {
			bool blendEnable = false; ///< vrai : mélange actif pour cette cible
			NkBlendFactor srcColor = NkBlendFactor::NK_BlendFactor_One; ///< facteur de la couleur source
			NkBlendFactor dstColor = NkBlendFactor::NK_BlendFactor_Zero; ///< facteur de la couleur de destination
			NkBlendOp colorOp = NkBlendOp::NK_BlendOp_Add; ///< opération sur la couleur
			NkBlendFactor srcAlpha = NkBlendFactor::NK_BlendFactor_One; ///< facteur de l'alpha source
			NkBlendFactor dstAlpha = NkBlendFactor::NK_BlendFactor_Zero; ///< facteur de l'alpha de destination
			NkBlendOp alphaOp = NkBlendOp::NK_BlendOp_Add; ///< opération sur l'alpha
			uint8 colorWriteMask = 0xF; ///< RGBA

			/**
			 * @fn Opaque
			 * @brief Sans mélange : la source remplace la destination.
			 * @return La description.
			 */
			static NkBlendAttachment Opaque() {
				return {};
			}

			/**
			 * @fn Alpha
			 * @brief Transparence classique : couleur = src * alpha + dst * (1 - alpha).
			 * @return La description.
			 */
			static NkBlendAttachment Alpha() {
				NkBlendAttachment b;
				b.blendEnable = true;
				b.srcColor = NkBlendFactor::NK_BlendFactor_Src_Alpha;
				b.dstColor = NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha;
				b.srcAlpha = NkBlendFactor::NK_BlendFactor_One;
				b.dstAlpha = NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha;
				return b;
			}

			/**
			 * @fn PreMultAlpha
			 * @brief Transparence à alpha prémultiplié : couleur = src + dst * (1 - alpha).
			 * @return La description.
			 */
			static NkBlendAttachment PreMultAlpha() {
				NkBlendAttachment b;
				b.blendEnable = true;
				b.srcColor = NkBlendFactor::NK_BlendFactor_One;
				b.dstColor = NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha;
				b.srcAlpha = NkBlendFactor::NK_BlendFactor_One;
				b.dstAlpha = NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha;
				return b;
			}

			/**
			 * @fn Additive
			 * @brief Mélange additif : couleur = src + dst (lueurs, particules).
			 * @return La description.
			 */
			static NkBlendAttachment Additive() {
				NkBlendAttachment b;
				b.blendEnable = true;
				b.srcColor = b.srcAlpha = NkBlendFactor::NK_BlendFactor_One;
				b.dstColor = b.dstAlpha = NkBlendFactor::NK_BlendFactor_One;
				return b;
			}
	};

	/**
	 * @struct NkBlendDesc
	 * @brief État de mélange du pipeline : un mélange par attache couleur, alpha-to-coverage, constantes de mélange.
	 * @note Le constructeur pose une attache opaque : les fabriques ne règlent que la première attache.
	 */
	struct NkBlendDesc {
			NkVector<NkBlendAttachment> attachments; ///< un réglage par cible de couleur
			bool alphaToCoverage = false; ///< vrai : l'alpha pilote la couverture des échantillons
			float32 blendConstants[4] = {0, 0, 0, 0}; ///< couleur constante du mélange

			/// @brief Construit un mélange avec une cible de couleur aux réglages par défaut.
			NkBlendDesc() {
				attachments.PushBack(NkBlendAttachment::Opaque());
			}

			/**
			 * @fn Opaque
			 * @brief Une attache opaque.
			 * @return La description.
			 */
			static NkBlendDesc Opaque() {
				return NkBlendDesc{};
			}

			/**
			 * @fn Alpha
			 * @brief Une attache en transparence classique (NkBlendAttachment::Alpha).
			 * @return La description.
			 */
			static NkBlendDesc Alpha() {
				NkBlendDesc d;
				d.attachments[0] = NkBlendAttachment::Alpha();
				return d;
			}

			/**
			 * @fn Additive
			 * @brief Une attache en mélange additif (NkBlendAttachment::Additive).
			 * @return La description.
			 */
			static NkBlendDesc Additive() {
				NkBlendDesc d;
				d.attachments[0] = NkBlendAttachment::Additive();
				return d;
			}
	};

	// =============================================================================
	// Shader source / bytecode
	// =============================================================================
	/**
	 * @struct NkShaderStageDesc
	 * @brief Une étape d'un nuanceur : son étape, et sa source ou son binaire pour chaque dorsal.
	 * @note Chaque dorsal lit le champ qui le concerne : GLSL pour OpenGL, HLSL ou DXIL pour DirectX, SPIR-V pour
	 *       Vulkan, MSL ou IR Metal pour Metal, fonctions CPU pour le rendu logiciel.
	 */
	struct NkShaderStageDesc {
			NkShaderStage stage = NkShaderStage::NK_SLStage_Vertex; ///< étage du nuanceur
			const char *glslSource = nullptr; ///< GLSL pour OpenGL
			const char *hlslSource = nullptr; ///< HLSL pour DX11/DX12
			const char *mslSource = nullptr;  ///< MSL pour Metal
			const char *swSource = nullptr;	  ///< SW pour CPP

			NkVector<uint8> spirvBinary; ///< code SPIR-V

			const void *dxilData = nullptr; ///< DXIL bytecode précompilé
			uint64 dxilSize = 0; ///< taille du code DXIL, en octets

			const void *metalIRData = nullptr; ///< Metal IR précompilé
			uint64 metalIRSize = 0; ///< taille du code intermédiaire Metal, en octets

			/// @brief Backend Software : fonctions CPU (opaques, castées dans NkSoftwareDevice)
			const void *cpuFn =
				nullptr; // NkSWVertexShader* / NkPixelShaderSoftware* / NkSWComputeShader* (software rasterizer)

			// SkSL blob binaire (.nsksl)
			NkVertexShaderSoftware swVertFn = nullptr; ///< shader software vertex (déjà compilé)
			NkPixelShaderSoftware swFragFn = nullptr;  ///< shader software fragment
			bool hasSwFn = false; ///< vrai si une fonction du rendu logiciel est fournie

			/// @brief nom du point d'entrée
			const char *entryPoint = "main"; // "VSMain"/"PSMain" pour HLSL
	};

	/**
	 * @struct NkShaderDesc
	 * @brief Description d'un nuanceur : la liste de ses étapes et un nom de débogage.
	 */
	struct NkShaderDesc {
			NkVector<NkShaderStageDesc> stages; ///< les étages
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun

			/**
			 * @fn AddStage
			 * @brief Ajoute une étape déjà remplie.
			 * @param s Étape à copier dans la liste.
			 * @return La description elle-même, pour enchaîner les appels.
			 */
			NkShaderDesc &AddStage(const NkShaderStageDesc &s) {
				stages.PushBack(s);
				return *this;
			}

			/**
			 * @fn AddGLSL
			 * @brief Ajoute une étape en source GLSL (dorsal OpenGL).
			 * @param stage Étape (sommets, fragments...).
			 * @param src   Source GLSL, gardée par pointeur : elle doit vivre jusqu'à la création.
			 * @param entry Nom de la fonction d'entrée.
			 * @return La description elle-même.
			 */
			NkShaderDesc &AddGLSL(NkShaderStage stage, const char *src, const char *entry = "main") {
				NkShaderStageDesc s{};
				s.stage = stage;
				s.glslSource = src;
				s.entryPoint = entry;
				return AddStage(s);
			}

			/**
			 * @fn AddHLSL
			 * @brief Ajoute une étape en source HLSL (dorsaux DirectX 11 et 12).
			 * @param stage Étape.
			 * @param src   Source HLSL, gardée par pointeur.
			 * @param entry Nom de la fonction d'entrée (par exemple « VSMain »).
			 * @return La description elle-même.
			 */
			NkShaderDesc &AddHLSL(NkShaderStage stage, const char *src, const char *entry = "main") {
				NkShaderStageDesc s{};
				s.stage = stage;
				s.hlslSource = src;
				s.entryPoint = entry;
				return AddStage(s);
			}

			/**
			 * @fn AddMSL
			 * @brief Ajoute une étape en source MSL (dorsal Metal).
			 * @param stage Étape.
			 * @param src   Source MSL, gardée par pointeur.
			 * @param entry Nom de la fonction d'entrée.
			 * @return La description elle-même.
			 */
			NkShaderDesc &AddMSL(NkShaderStage stage, const char *src, const char *entry = "main") {
				NkShaderStageDesc s{};
				s.stage = stage;
				s.mslSource = src;
				s.entryPoint = entry;
				return AddStage(s);
			}

			/**
			 * @fn AddSPIRV
			 * @brief Ajoute une étape en binaire SPIR-V (dorsal Vulkan) ; les octets sont copiés.
			 * @param stage Étape.
			 * @param data  Début du binaire.
			 * @param sz    Taille du binaire en octets.
			 * @return La description elle-même.
			 */
			NkShaderDesc &AddSPIRV(NkShaderStage stage, const void *data, uint64 sz) {
				NkShaderStageDesc s{};
				s.stage = stage;
				s.spirvBinary.Resize((uint32)sz);
				memcpy(s.spirvBinary.Data(), data, (size_t)sz);
				return AddStage(s);
			}

			/**
			 * @fn AddSW
			 * @brief Ajoute une étape en source pour le dorsal logiciel.
			 * @param stage Étape.
			 * @param src   Source, gardée par pointeur.
			 * @return La description elle-même.
			 */
			NkShaderDesc &AddSW(NkShaderStage stage, const char *src) {
				NkShaderStageDesc s{};
				s.stage = stage;
				s.swSource = src;
				return AddStage(s);
			}

			/**
			 * @fn AddSWFn
			 * @brief Ajoute une étape logicielle par un pointeur opaque vers sa fonction CPU.
			 * @param stage Étape.
			 * @param data  Pointeur vers la fonction (NkVertexShaderSoftware, NkPixelShaderSoftware...).
			 * @return La description elle-même.
			 * @note Le dorsal logiciel LIBÈRE ce pointeur dans CreateShader (NkGetDefaultAllocator().Delete) : il
			 *       doit venir de NkGetDefaultAllocator().New.
			 */
			NkShaderDesc &AddSWFn(NkShaderStage stage, const void *data) {
				NkShaderStageDesc s{};
				s.stage = stage;
				s.cpuFn = data;
				return AddStage(s);
			}

			/**
			 * @fn AddSWVertex
			 * @brief Ajoute une étape de sommets logicielle à partir d'une fonction ; une copie est allouée sur le tas.
			 * @param fn Fonction du nuanceur de sommets.
			 * @return La description elle-même.
			 * @note L'étape est ajoutée DEUX fois (PushBack puis AddStage), avec le même pointeur alloué ; le dorsal
			 *       logiciel libère ce pointeur pour chaque étape dans CreateShader, donc DEUX fois (défaut connu).
			 */
			NkShaderDesc &AddSWVertex(const NkVertexShaderSoftware &fn) {
				NkShaderStageDesc s;
				s.stage = NkShaderStage::NK_SLStage_Vertex;
				s.cpuFn = nkentseu::memory::NkGetDefaultAllocator().New<NkVertexShaderSoftware>(
					fn); // libéré dans CreateShader
				stages.PushBack(s);
				return AddStage(s);
			}

			/**
			 * @fn AddSWFragment
			 * @brief Ajoute une étape de fragments logicielle à partir d'une fonction ; une copie est allouée sur le
			 * tas.
			 * @param fn Fonction du nuanceur de pixels.
			 * @return La description elle-même.
			 * @note Comme AddSWVertex, l'étape est ajoutée deux fois avec le même pointeur.
			 */
			NkShaderDesc &AddSWFragment(const NkPixelShaderSoftware &fn) {
				NkShaderStageDesc s;
				s.stage = NkShaderStage::NK_SLStage_Fragment;
				s.cpuFn = nkentseu::memory::NkGetDefaultAllocator().New<NkPixelShaderSoftware>(fn);
				stages.PushBack(s);
				return AddStage(s);
			}

			/**
			 * @fn AddSWCompute
			 * @brief Ajoute une étape de calcul logicielle à partir d'une fonction ; une copie est allouée sur le tas.
			 * @param fn Fonction du nuanceur de calcul.
			 * @return La description elle-même.
			 * @note Comme AddSWVertex, l'étape est ajoutée deux fois avec le même pointeur.
			 */
			NkShaderDesc &AddSWCompute(const NkComputeShaderSoftware &fn) {
				NkShaderStageDesc s;
				s.stage = NkShaderStage::NK_SLStage_Compute;
				s.cpuFn = nkentseu::memory::NkGetDefaultAllocator().New<NkComputeShaderSoftware>(fn);
				stages.PushBack(s);
				return AddStage(s);
			}

			// ── SkSL Software Shaders ─────────────────────────────────────────────────

			// Option A : depuis un fichier .nsksl pré-compilé (pipeline d'assets)
			// bool AddSWSkSLFile(const char* nsklPath, uint32 stride = 20);

			// // Option B : depuis un blob binaire en mémoire (assets embarqués / chargés)
			// bool AddSWSkSL(const uint8* data, usize size, uint32 stride = 20);

			// // Option C : depuis source SkSL inline (dev / prototypage)
			// bool AddSWSkSLSource(const char* skslText, uint32 stride = 20);
	};

	// =============================================================================
	// Render Pass (attachments color + depth + resolve MSAA)
	// =============================================================================
	/**
	 * @struct NkAttachmentDesc
	 * @brief Une attache d'une passe de rendu : format, échantillons, chargement, stockage et valeur d'effacement.
	 */
	struct NkAttachmentDesc {
			NkGPUFormat format = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB; ///< format de la cible
			NkSampleCount samples = NkSampleCount::NK_SampleCount_S1; ///< échantillons par pixel
			NkLoadOp loadOp = NkLoadOp::NK_LoadOp_Clear; ///< opération au début de la passe
			NkStoreOp storeOp = NkStoreOp::NK_StoreOp_Store; ///< opération à la fin de la passe
			NkLoadOp stencilLoad = NkLoadOp::NK_LoadOp_Dont_Care; ///< opération sur le pochoir au début de la passe
			NkStoreOp stencilStore = NkStoreOp::NK_StoreOp_Dont_Care; ///< opération sur le pochoir à la fin de la passe
			NkClearValue clearValue; ///< valeur d'effacement, si loadOp efface

			/**
			 * @fn Color
			 * @brief Attache couleur.
			 * @param fmt  Format (RGBA8 sRGB par défaut).
			 * @param load Chargement au début de la passe (effacement par défaut, en noir opaque).
			 * @return La description.
			 */
			static NkAttachmentDesc Color(NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB,
										  NkLoadOp load = NkLoadOp::NK_LoadOp_Clear) {
				NkAttachmentDesc a;
				a.format = fmt;
				a.loadOp = load;
				return a;
			}

			/**
			 * @fn Depth
			 * @brief Attache de profondeur, effacée à 1 (gabarit à 0).
			 * @param fmt Format de profondeur (D32 par défaut).
			 * @return La description.
			 */
			static NkAttachmentDesc Depth(NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_D32_Float) {
				NkAttachmentDesc a;
				a.format = fmt;
				a.clearValue.depthStencil = {1.f, 0};
				return a;
			}

			/**
			 * @fn ColorLoad
			 * @brief Attache couleur dont le contenu précédent est conservé (NK_LoadOp_Load).
			 * @param fmt Format (RGBA8 sRGB par défaut).
			 * @return La description.
			 */
			static NkAttachmentDesc ColorLoad(NkGPUFormat fmt = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB) {
				return Color(fmt, NkLoadOp::NK_LoadOp_Load);
			}
	};

	/**
	 * @struct NkRenderPassDesc
	 * @brief Description d'une passe de rendu : attaches couleur, profondeur facultative, résolution MSAA facultative.
	 * @note finalForPresent sert à la DERNIÈRE passe qui écrit dans la chaîne d'échange : sous Vulkan, l'image finit
	 *       alors prête à présenter, sinon vkQueuePresentKHR la refuse.
	 */
	struct NkRenderPassDesc {
			NkVector<NkAttachmentDesc> colorAttachments; ///< les cibles de couleur
			bool hasDepth = false; ///< vrai si la passe a une cible de profondeur
			NkAttachmentDesc depthAttachment; ///< la cible de profondeur
			bool hasResolve = false; ///< MSAA resolve
			NkAttachmentDesc resolveAttachment; ///< la cible de résolution de l'anticrénelage
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
			/// @brief Vulkan : si true, le finalLayout du color[0] sera VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
			/// au lieu de COLOR_ATTACHMENT_OPTIMAL. A utiliser pour le DERNIER pass de la
			/// frame qui ecrit dans le swapchain (sinon vkQueuePresentKHR rejette
			/// l'image, VUID-VkPresentInfoKHR-pImageIndices-01430).
			bool finalForPresent = false;

			/**
			 * @fn AddColor
			 * @brief Ajoute une attache couleur à la fin de la liste.
			 * @param a Attache.
			 * @return La description elle-même, pour enchaîner les appels.
			 */
			NkRenderPassDesc &AddColor(NkAttachmentDesc a) {
				colorAttachments.PushBack(a);
				return *this;
			}

			/**
			 * @fn SetDepth
			 * @brief Pose l'attache de profondeur (et met hasDepth à vrai).
			 * @param a Attache.
			 * @return La description elle-même.
			 */
			NkRenderPassDesc &SetDepth(NkAttachmentDesc a) {
				hasDepth = true;
				depthAttachment = a;
				return *this;
			}

			/**
			 * @fn SetResolve
			 * @brief Pose l'attache de résolution du multi-échantillonnage (et met hasResolve à vrai).
			 * @param a Attache.
			 * @return La description elle-même.
			 */
			NkRenderPassDesc &SetResolve(NkAttachmentDesc a) {
				hasResolve = true;
				resolveAttachment = a;
				return *this;
			}

			// Presets
			/**
			 * @fn Forward
			 * @brief Passe directe : une attache couleur et une de profondeur, toutes deux effacées.
			 * @param color Format de la couleur.
			 * @param depth Format de la profondeur.
			 * @param msaa  Nombre d'échantillons des deux attaches.
			 * @return La description.
			 */
			static NkRenderPassDesc Forward(NkGPUFormat color = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB,
											NkGPUFormat depth = NkGPUFormat::NK_GPUFormat_D32_Float,
											NkSampleCount msaa = NkSampleCount::NK_SampleCount_S1) {
				NkRenderPassDesc rp;
				NkAttachmentDesc c;
				c.format = color;
				c.samples = msaa;
				rp.AddColor(c);
				NkAttachmentDesc d;
				d.format = depth;
				d.samples = msaa;
				rp.SetDepth(d);
				return rp;
			}

			/**
			 * @fn ShadowMap
			 * @brief Passe d'ombre : une seule attache de profondeur, sans couleur.
			 * @param depth Format de la profondeur.
			 * @return La description.
			 */
			static NkRenderPassDesc ShadowMap(NkGPUFormat depth = NkGPUFormat::NK_GPUFormat_D32_Float) {
				NkRenderPassDesc rp;
				rp.SetDepth(NkAttachmentDesc::Depth(depth));
				return rp;
			}

			/**
			 * @fn GBuffer
			 * @brief Passe de G-buffer du rendu différé : albédo (RGBA8 sRGB), normale (RGBA16F), ORM (RGBA8),
			 *        émission (RGBA16F), et une profondeur D32.
			 * @return La description.
			 */
			static NkRenderPassDesc GBuffer() {
				// Albedo, Normal, ORMa (Occlusion/Roughness/Metal/alpha), Emission
				NkRenderPassDesc rp;
				rp.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_RGBA8_SRGB))	   // albedo
					.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_RGBA16_Float)) // normal
					.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_RGBA8_Unorm))  // ORM
					.AddColor(NkAttachmentDesc::Color(NkGPUFormat::NK_GPUFormat_RGBA16_Float)) // emission
					.SetDepth(NkAttachmentDesc::Depth());
				return rp;
			}
	};

	// =============================================================================
	// Framebuffer (lie un RenderPass à des textures concrètes)
	// =============================================================================
	/**
	 * @struct NkFramebufferDesc
	 * @brief Description d'un framebuffer : la passe qu'il sert et les textures réelles de ses attaches.
	 */
	struct NkFramebufferDesc {
			NkRenderPassHandle renderPass; ///< passe de rendu compatible
			NkVector<NkTextureHandle> colorAttachments; ///< textures des cibles de couleur
			NkTextureHandle depthAttachment; ///< texture de la cible de profondeur
			NkVector<NkTextureHandle> resolveAttachments; ///< textures de résolution de l'anticrénelage
			uint32 width = 0; ///< largeur, en pixels
			uint32 height = 0; ///< hauteur, en pixels
			uint32 layers = 1; ///< nombre de couches
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
	};

	// =============================================================================
	// Graphics Pipeline
	// =============================================================================
	/**
	 * @struct NkGraphicsPipelineDesc
	 * @brief Description d'un pipeline graphique : nuanceur, sommets, topologie, états fixes, passe cible.
	 * @note Les constantes poussées et les dispositions de jeux de descripteurs se déclarent ici : Vulkan et
	 *       DirectX 12 en ont besoin pour bâtir la disposition du pipeline.
	 */
	struct NkGraphicsPipelineDesc {
			NkShaderHandle shader; ///< nuanceur du pipeline
			NkVertexLayout vertexLayout; ///< disposition des sommets
			/// @brief sorte de primitive
			NkPrimitiveTopology topology = NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List;
			NkRasterizerDesc rasterizer; ///< réglages de la rastérisation
			NkDepthStencilDesc depthStencil; ///< réglages de la profondeur et du pochoir
			NkBlendDesc blend; ///< réglages du mélange
			NkSampleCount samples = NkSampleCount::NK_SampleCount_S1; ///< échantillons par pixel
			NkRenderPassHandle renderPass; ///< passe de rendu compatible
			uint32 subpass = 0; ///< sous-passe visée
			uint32 patchControlPoints = 3; ///< points de contrôle par carreau (tessellation)

			/// @brief Push constants : déclarés ici pour que le pipeline layout soit correct
			/// (obligatoire sur Vulkan/DX12 pour que les push constants soient valides)
			NkVector<NkPushConstantRange> pushConstants;

			/// @brief Descriptor set layouts à inclure dans le pipeline layout (obligatoire sur Vulkan)
			NkVector<NkDescSetHandle> descriptorSetLayouts;

			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun

			/**
			 * @fn AddPushConstant
			 * @brief Déclare une plage de constantes poussées.
			 * @param stages Étapes qui la lisent.
			 * @param offset Décalage en octets.
			 * @param size   Taille en octets.
			 * @return La description elle-même, pour enchaîner les appels.
			 */
			NkGraphicsPipelineDesc &AddPushConstant(NkShaderStage stages, uint32 offset, uint32 size) {
				pushConstants.PushBack({stages, offset, size});
				return *this;
			}
	};

	// =============================================================================
	// Compute Pipeline
	// =============================================================================
	/**
	 * @struct NkComputePipelineDesc
	 * @brief Description d'un pipeline de calcul : nuanceur, constantes poussées et dispositions de descripteurs.
	 */
	struct NkComputePipelineDesc {
			NkShaderHandle shader; ///< nuanceur de calcul

			/// @brief Push constants déclarés dans ce pipeline (identique à NkGraphicsPipelineDesc).
			/// Obligatoire sur Vulkan (pipeline layout) ; ignoré sur GL/DX où c'est implicite.
			NkVector<NkPushConstantRange> pushConstants;

			/// @brief Descriptor set layouts déclarés dans ce pipeline layout.
			NkVector<NkDescSetHandle> descriptorSetLayouts;

			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun

			/**
			 * @fn AddPushConstant
			 * @brief Déclare une plage de constantes poussées (exigée par Vulkan, implicite sous OpenGL et DirectX).
			 * @param stages Étapes qui la lisent.
			 * @param offset Décalage en octets.
			 * @param size   Taille en octets.
			 * @return La description elle-même, pour enchaîner les appels.
			 */
			NkComputePipelineDesc &AddPushConstant(NkShaderStage stages, uint32 offset, uint32 size) {
				pushConstants.PushBack({stages, offset, size});
				return *this;
			}
	};

	// =============================================================================
	// Compute Pass
	// Délimite une région de travail compute dans un command buffer.
	// Analogue à NkRenderPassDesc pour les passes graphics :
	//   - scoping debug (RenderDoc, PIX, Xcode)
	//   - timestamps GPU optionnels
	//   - hint pour les backends qui pré-allouent
	// =============================================================================
	/**
	 * @struct NkComputePassDesc
	 * @brief Description d'une passe de calcul : nom de débogage, horodatage GPU facultatif, nombre de dispatchs prévu.
	 */
	struct NkComputePassDesc {
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
			bool enableTimestamp = false; ///< mesure du temps GPU de la passe
			uint32 hintDispatchCount = 0; ///< nb de dispatches prévus (hint seulement)
	};

	// =============================================================================
	// Descriptor binding (uniform buffer, texture, sampler, storage)
	// =============================================================================
	/**
	 * @enum NkDescriptorType
	 * @brief Sorte de ressource qu'un descripteur relie à un nuanceur (uniformes, stockage, texture,
	 * échantillonneur...).
	 * @note NK_DescriptorType_Acceleration_Structure (une TLAS lue par rayQuery) n'est prise en charge que par Vulkan
	 * avec le lancer de rayons activé.
	 */
	enum class NkDescriptorType : uint32 {
		NK_DescriptorType_Uniform_Buffer, ///< tampon d'uniformes
		NK_DescriptorType_Uniform_Buffer_Dynamic, ///< tampon d'uniformes à décalage dynamique
		NK_DescriptorType_Storage_Buffer, ///< tampon de stockage
		NK_DescriptorType_Storage_Buffer_Dynamic, ///< tampon de stockage à décalage dynamique
		NK_DescriptorType_Sampled_Texture,		  ///< texture + sampler séparés
		NK_DescriptorType_Storage_Texture,		  ///< image load/store
		NK_DescriptorType_Combined_Image_Sampler, ///< texture + sampler combinés (GL style)
		NK_DescriptorType_Sampler, ///< échantillonneur seul
		NK_DescriptorType_Input_Attachment, ///< subpass input (Vulkan)
		/// @brief (13/11/2026, plan RTX etape 1) une TLAS lue par rayQuery (Vulkan avec NkVulkanDesc.rayTracing ;
		///        ailleurs :
		/// non pris en charge). AJOUTE EN FIN : les valeurs d'avant ne bougent pas.
		NK_DescriptorType_Acceleration_Structure,
	};

	/**
	 * @struct NkDescriptorBinding
	 * @brief Une liaison d'une disposition de descripteurs : numéro, sorte, taille du tableau et étapes qui la voient.
	 */
	struct NkDescriptorBinding {
			uint32 binding = 0; ///< numéro de la liaison
			NkDescriptorType type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer; ///< sorte de descripteur
			uint32 count = 1; ///< array size
			NkShaderStage stages = NkShaderStage::NK_SLStage_All_Graphics; ///< étages qui lisent la liaison
	};

	/**
	 * @struct NkDescriptorSetLayoutDesc
	 * @brief Disposition d'un jeu de descripteurs : la liste de ses liaisons, et s'il est sans liaison (bindless).
	 */
	struct NkDescriptorSetLayoutDesc {
			NkVector<NkDescriptorBinding> bindings; ///< les liaisons
			bool isBindless = false; ///< vrai : tableau de descripteurs sans borne fixe
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun

			/**
			 * @fn Add
			 * @brief Ajoute une liaison.
			 * @param binding Numéro de la liaison.
			 * @param type    Sorte de ressource.
			 * @param stages  Étapes qui la voient.
			 * @param count   Taille du tableau (1 pour une ressource seule).
			 * @return La disposition elle-même, pour enchaîner les appels.
			 */
			NkDescriptorSetLayoutDesc &Add(uint32 binding, NkDescriptorType type,
										   NkShaderStage stages = NkShaderStage::NK_SLStage_All_Graphics,
										   uint32 count = 1) {
				bindings.PushBack({binding, type, count, stages});
				return *this;
			}

			// Binding d'un tableau de N ressources : pour bindless descriptor indexing
			/**
			 * @fn AddBindless
			 * @brief Ajoute un tableau de ressources indexé dans le nuanceur, et marque la disposition sans liaison.
			 * @param binding  Numéro de la liaison.
			 * @param type     Sorte de ressource.
			 * @param stages   Étapes qui la voient.
			 * @param maxCount Taille maximale du tableau.
			 * @return La disposition elle-même.
			 */
			NkDescriptorSetLayoutDesc &AddBindless(uint32 binding, NkDescriptorType type, NkShaderStage stages,
												   uint32 maxCount) {
				isBindless = true;
				return Add(binding, type, stages, maxCount);
			}

			/**
			 * @fn TotalBindingCount
			 * @brief Compte les liaisons déclarées.
			 * @return Le nombre de liaisons (un tableau compte pour une).
			 */
			uint32 TotalBindingCount() const {
				return (uint32)bindings.Size();
			}
	};

	// =============================================================================
	// Write descriptor (mise à jour d'un descriptor set)
	// =============================================================================
	/**
	 * @struct NkDescriptorWrite
	 * @brief Une écriture dans un jeu de descripteurs : quelle liaison reçoit quel tampon, texture ou structure.
	 */
	struct NkDescriptorWrite {
			NkDescSetHandle set; ///< jeu de descripteurs écrit
			uint32 binding = 0; ///< numéro de la liaison
			uint32 arrayElem = 0; ///< élément du tableau de la liaison
			NkDescriptorType type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer; ///< sorte de descripteur
			/// @brief Buffer
			NkBufferHandle buffer;
			uint64 bufferOffset = 0; ///< décalage dans le tampon, en octets
			uint64 bufferRange = 0; ///< étendue liée, en octets
			/// @brief Texture + Sampler
			NkTextureHandle texture;
			NkSamplerHandle sampler; ///< échantillonneur lié
			/// @brief Layout attendu pour la texture
			NkResourceState textureLayout = NkResourceState::NK_ResourceState_Shader_Read;
			/// @brief (13/11/2026, plan RTX etape 1) la structure d'acceleration (type
			/// NK_DescriptorType_Acceleration_Structure)
			NkAccelStructHandle accelStruct;
	};

	// =============================================================================
	// (13/11/2026, plan RTX etape 1) LES STRUCTURES D'ACCELERATION du lancer de rayons materiel
	// =============================================================================
	// BLAS : des triangles. Le dispositif COPIE les positions et les indices depuis la memoire centrale (le traceur
	// a deja sa geometrie au processeur) ; rien n'est garde apres la construction.
	/**
	 * @struct NkBlasDesc
	 * @brief Description d'une BLAS (structure d'accélération de triangles) : positions et indices en mémoire centrale.
	 * @note Le périphérique copie les données ; rien n'est gardé après la construction.
	 */
	struct NkBlasDesc {
			const float32 *positions = nullptr; ///< x, y, z (float32) par sommet, au pas `strideBytes`
			uint32 vertexCount = 0; ///< nombre de sommets
			uint32 strideBytes = 12; ///< octets d'un sommet à l'autre
			const uint32 *indices = nullptr; ///< trois par triangle
			uint32 indexCount = 0; ///< nombre d'indices
			bool opaque = true; ///< sans nuanceur d'impact quelconque (any-hit) : le cas du traceur
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
	};

	// une instance de BLAS dans une TLAS : la transformation 3 x 4 PAR LIGNES (rotation | translation), comme
	// VkTransformMatrixKHR et D3D12_RAYTRACING_INSTANCE_DESC
	/**
	 * @struct NkTlasInstance
	 * @brief Une instance de BLAS dans une TLAS : transformation 3 x 4 par lignes, identifiant, masque et BLAS.
	 */
	struct NkTlasInstance {
			/// @brief matrice 3 x 4 de l'instance, ligne après ligne ; l'identité par défaut
			float32 transform[12] = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f};
			uint32 instanceId =
				0; ///< 24 bits : gl_InstanceCustomIndexEXT / rayQueryGetIntersectionInstanceCustomIndexEXT
			uint8 mask = 0xFF; ///< masque de visibilité de l'instance
			NkAccelStructHandle blas; ///< structure de bas niveau instanciée
	};

	/**
	 * @struct NkTlasDesc
	 * @brief Description d'une TLAS (structure d'accélération de haut niveau) : son tableau d'instances.
	 */
	struct NkTlasDesc {
			const NkTlasInstance *instances = nullptr; ///< les instances
			uint32 instanceCount = 0; ///< nombre d'instances
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
	};

	// =============================================================================
	// Barrier de ressource (transition d'état)
	// =============================================================================
	/**
	 * @struct NkBufferBarrier
	 * @brief Barrière sur un tampon : son état avant et après, et les étapes qui bornent la transition.
	 */
	struct NkBufferBarrier {
			NkBufferHandle buffer; ///< tampon concerné
			NkResourceState stateBefore = NkResourceState::NK_ResourceState_Common; ///< état avant la transition
			NkResourceState stateAfter = NkResourceState::NK_ResourceState_Shader_Read; ///< état après la transition
			/// @brief étages qui finissent avant la transition
			NkPipelineStage srcStage = NkPipelineStage::NK_PipelineStage_All_Commands;
			/// @brief étages qui attendent la transition
			NkPipelineStage dstStage = NkPipelineStage::NK_PipelineStage_All_Commands;
	};

	/**
	 * @struct NkTextureBarrier
	 * @brief Barrière sur une texture : états, étapes, et plage de mips et de couches (toutes par défaut).
	 */
	struct NkTextureBarrier {
			NkTextureHandle texture; ///< texture concernée
			NkResourceState stateBefore = NkResourceState::NK_ResourceState_Common; ///< état avant la transition
			NkResourceState stateAfter = NkResourceState::NK_ResourceState_Shader_Read; ///< état après la transition
			/// @brief étages qui finissent avant la transition
			NkPipelineStage srcStage = NkPipelineStage::NK_PipelineStage_All_Commands;
			/// @brief étages qui attendent la transition
			NkPipelineStage dstStage = NkPipelineStage::NK_PipelineStage_All_Commands;
			uint32 baseMip = 0; ///< premier niveau de détail
			uint32 mipCount = UINT32_MAX; ///< nombre de niveaux ; UINT32_MAX : tous
			uint32 baseLayer = 0; ///< première couche
			uint32 layerCount = UINT32_MAX; ///< nombre de couches ; UINT32_MAX : toutes
	};

	// =============================================================================
	// Copy region (buffer ↔ buffer, buffer ↔ texture, texture ↔ texture)
	// =============================================================================
	/**
	 * @struct NkBufferCopyRegion
	 * @brief Région d'une copie de tampon à tampon : décalages source et destination, taille en octets.
	 */
	struct NkBufferCopyRegion {
			/// @brief décalages de la source et de la destination, et taille, en octets
			uint64 srcOffset = 0, dstOffset = 0, size = 0;
	};

	/**
	 * @struct NkBufferTextureCopyRegion
	 * @brief Région d'une copie entre tampon et texture : décalage et pas du tampon, mip, couche et boîte de texels.
	 * @note bufferRowPitch = 0 veut dire des rangées serrées ; width et height n'ont pas de valeur par défaut.
	 */
	struct NkBufferTextureCopyRegion {
			uint64 bufferOffset = 0; ///< décalage dans le tampon, en octets
			uint32 bufferRowPitch = 0; ///< 0 = tight packed
			uint32 mipLevel = 0, arrayLayer = 0; ///< niveau de détail et couche de la texture
			uint32 x = 0, y = 0, z = 0; ///< coin de la région dans la texture
			uint32 width, height, depth = 1; ///< taille de la région
	};

	/**
	 * @struct NkTextureCopyRegion
	 * @brief Région d'une copie de texture à texture : mips, couches, origines et taille de la boîte.
	 */
	struct NkTextureCopyRegion {
			uint32 srcMip = 0, srcLayer = 0; ///< niveau de détail et couche de la source
			uint32 dstMip = 0, dstLayer = 0; ///< niveau de détail et couche de la destination
			uint32 srcX = 0, srcY = 0, srcZ = 0; ///< coin de la région dans la source
			uint32 dstX = 0, dstY = 0, dstZ = 0; ///< coin de la région dans la destination
			uint32 width, height, depth = 1; ///< taille de la région
	};

	// =============================================================================
	// Draw / Dispatch indirect args (layout mémoire GPU)
	// =============================================================================
	/**
	 * @struct NkDrawIndirectArgs
	 * @brief Arguments d'un dessin indirect, tels que le GPU les lit dans un tampon.
	 */
	struct NkDrawIndirectArgs {
			uint32 vertexCount = 0, instanceCount = 1; ///< nombre de sommets et d'instances
			uint32 firstVertex = 0, firstInstance = 0; ///< premier sommet et première instance
	};

	/**
	 * @struct NkDrawIndexedIndirectArgs
	 * @brief Arguments d'un dessin indexé indirect, tels que le GPU les lit dans un tampon.
	 */
	struct NkDrawIndexedIndirectArgs {
			uint32 indexCount = 0, instanceCount = 1; ///< nombre d'indices et d'instances
			uint32 firstIndex = 0; ///< premier indice
			int32 vertexOffset = 0; ///< valeur ajoutée à chaque indice
			uint32 firstInstance = 0; ///< première instance
	};

	/**
	 * @struct NkDispatchIndirectArgs
	 * @brief Arguments d'un dispatch indirect : nombre de groupes sur X, Y et Z.
	 */
	struct NkDispatchIndirectArgs {
			uint32 groupsX = 1, groupsY = 1, groupsZ = 1; ///< nombre de groupes sur chaque axe
	};

	// =============================================================================
	// Swapchain
	// =============================================================================
	/**
	 * @struct NkSwapchainDesc
	 * @brief Description d'une chaîne d'échange : taille, formats, échantillons, nombre d'images, vsync, HDR.
	 * @note NkISwapchain.h définit aussi une NkSwapchainDesc : les deux en-têtes ne s'incluent pas ensemble.
	 */
	struct NkSwapchainDesc {
			uint32 width = 0; ///< 0 = taille de la fenêtre
			uint32 height = 0; ///< hauteur, en pixels
			NkGPUFormat colorFormat = NkGPUFormat::NK_GPUFormat_BGRA8_Unorm; ///< format de la couleur
			NkGPUFormat depthFormat = NkGPUFormat::NK_GPUFormat_D32_Float; ///< format de la profondeur
			NkSampleCount samples = NkSampleCount::NK_SampleCount_S1; ///< échantillons par pixel
			uint32 imageCount = 3; ///< 2=double, 3=triple buffering
			bool vsync = true; ///< vrai : présentation synchronisée avec l'écran
			bool hdr = false; ///< HDR si disponible
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
	};

	// =============================================================================
	// Bindless descriptor heap
	// =============================================================================
	/**
	 * @struct NkBindlessHeapDesc
	 * @brief Capacités d'un tas sans liaison : nombre maximal de textures, tampons et échantillonneurs.
	 */
	struct NkBindlessHeapDesc {
			uint32 maxSampledTextures = 65536; ///< nombre maximal de textures échantillonnées
			uint32 maxStorageTextures = 16384; ///< nombre maximal de textures de stockage
			uint32 maxUniformBuffers = 16384; ///< nombre maximal de tampons d'uniformes
			uint32 maxStorageBuffers = 16384; ///< nombre maximal de tampons de stockage
			uint32 maxSamplers = 2048; ///< nombre maximal d'échantillonneurs
			const char *debugName = nullptr; ///< nom pour le débogage ; nullptr : aucun
	};

	// =============================================================================
	// Submit info : soumission avec semaphores (GPU-GPU sync sans CPU)
	// =============================================================================
	/**
	 * @struct NkSubmitInfo
	 * @brief Soumission de tampons de commandes : sémaphores attendus et signalés, et barrière signalée à la fin.
	 * @note waitStages compte un élément par sémaphore attendu.
	 */
	struct NkSubmitInfo {
			NkICommandBuffer *const *commandBuffers = nullptr; ///< tampons de commandes à soumettre
			uint32 commandBufferCount = 0; ///< nombre de tampons de commandes
			const NkSemaphoreHandle *waitSemaphores = nullptr; ///< sémaphores à attendre avant l'exécution
			const NkPipelineStage *waitStages = nullptr; ///< un par waitSemaphore
			uint32 waitSemaphoreCount = 0; ///< nombre de sémaphores à attendre
			const NkSemaphoreHandle *signalSemaphores = nullptr; ///< sémaphores signalés à la fin
			uint32 signalSemaphoreCount = 0; ///< nombre de sémaphores signalés
			NkFenceHandle fence; ///< signalé quand le GPU a fini
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKDESCS_H__
