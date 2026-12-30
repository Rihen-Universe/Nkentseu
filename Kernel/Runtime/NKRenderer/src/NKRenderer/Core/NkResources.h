/**
 * @file NkResources.h
 * @brief Les ressources RHI partagées par les sous-systèmes : textures et échantillonneurs par défaut, dispositions
 *        standard des jeux de descripteurs.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Helpers RHI centralises pour eviter la duplication entre sous-systemes
 *          (Render2D, Render3D, Materials, Shadow, PostProcess...).
 *
 *          Couvre :
 *            1. Default textures (1x1 white/black/normal/magenta-fallback)
 *               -> rappel : ces textures sont aussi exposees par NkTextureLibrary
 *                  (GetWhite1x1 etc.). NkResources stocke les handles RHI bruts ;
 *                  NkTextureLibrary les wrappe en NkTexHandle.
 *
 *            2. Default samplers (Linear/Nearest x Repeat/Clamp/Border, Anisotropic16,
 *               Shadow comparaison-sampler)
 *
 *            3. Standard descriptor-set layouts par convention UE5/UPBGE :
 *                 - Frame (set 0) : camera + lights + IBL + shadow atlas
 *                 - Object (set 1) : modele + bones + per-instance
 *                 - Material (set 2) : PBR params + 5 textures (albedo, normal, ORM, emissive, AO)
 *                 - PostProcess (set 3) : sampler 2D unique + push constants
 *
 *            4. Buffer factories : CreateUBO / CreateSSBO / CreateVertexDynamic / etc.
 *
 *          La ressource centrale est cree une seule fois au demarrage du renderer ;
 *          tous les sous-systemes la consomment en lecture (jamais en mutation).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRESOURCES_H__
#define __NKENTSEU_NKRENDERER_NKRESOURCES_H__
#include "NkRendererTypes.h"
#include "NkRendererResult.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Core/NkDescs.h"
#include "NKRHI/Core/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		// =====================================================================
		// Convention sets (numerotation UE-style)
		// =====================================================================
		/// @brief Les jeux de liaisons communs à tous les shaders.
		enum NkDescSetIndex : uint32 {
			NK_DescSetIndex_Frame = 0,		 ///< camera, lights, IBL, shadow
			NK_DescSetIndex_Object = 1,		 ///< model, bones, instance data
			NK_DescSetIndex_Material = 2,	 ///< PBR params + textures
			NK_DescSetIndex_Postprocess = 3, ///< input image + sampler
		};

		/// @brief Bindings dans le set Frame (set=0)
		enum NkFrameBinding : uint32 {
			NK_FrameBinding_Camera_UBO = 0, ///< Bloc de la caméra.
			NK_FrameBinding_Lights_UBO = 1, ///< Bloc des lampes.
			NK_FrameBinding_Lights_SSBO = 2, ///< forward+ light-list
			NK_FrameBinding_Clusters_SSBO = 3, ///< Tampon des amas de lampes.
			NK_FrameBinding_Shadow_Atlas = 4, ///< Atlas des ombres.
			NK_FrameBinding_IBL_Irradiance = 5, ///< Irradiance de l'environnement.
			NK_FrameBinding_IBL_Specular = 6, ///< Reflet préfiltré de l'environnement.
			NK_FrameBinding_BRDF_LUT = 7, ///< Table de réflectance.
		};

		/// @brief Bindings dans le set Object (set=1)
		enum NkObjectBinding : uint32 {
			NK_ObjectBinding_Object_UBO = 0, ///< Bloc de l'objet.
			NK_ObjectBinding_Bones_SSBO = 1, ///< Tampon des os.
			NK_ObjectBinding_Instance_SSBO = 2, ///< Tampon des instances.
		};

		/// @brief Bindings dans le set Material (set=2)
		enum NkMaterialBinding : uint32 {
			NK_MaterialBinding_PBR_Params = 0, ///< UBO
			NK_MaterialBinding_Tex_Albedo = 1, ///< Texture de couleur.
			NK_MaterialBinding_Tex_Normal = 2, ///< Carte de normales.
			NK_MaterialBinding_Tex_Orm = 3, ///< O=AO, R=Roughness, M=Metallic
			NK_MaterialBinding_Tex_Emissive = 4, ///< Texture d'émission.
			NK_MaterialBinding_Tex_AO = 5, ///< AO separe (override de l'ORM si fourni)
		};

		/// @brief Bindings dans le set PostProcess (set=3)
		enum NkPostProcessBinding : uint32 {
			NK_PostProcessBinding_PP_Input = 0, ///< image d'entree du passe plein ecran
		};

		// =====================================================================
		// LA TABLE DES BINDINGS STANDARD : set + binding, DANS UNE DECLARATION
		// =====================================================================
		/// @brief POURQUOI CETTE TABLE EXISTE (2026-08-22)
		///
		/// Jusqu'ici, l'appartenance d'un binding a un set ne vivait QUE dans un
		/// commentaire (« Bindings dans le set Frame (set=0) ») et dans un nom de
		/// membre (mFrameLayout). AUCUNE DECLARATION NE LA PORTAIT.
		///
		/// Consequence mesuree : un meme numero de binding existe dans plusieurs
		/// sets a la fois : sans son set, un numero ne veut rien dire. Aucun outil
		/// ne pouvait donc confronter ce que le C++ LIE a ce que les shaders
		/// ECHANTILLONNENT (layout(set=S, binding=N)) : il aurait fallu DEVINER
		/// l'appariement enum -> set. Un detecteur qui devine fabrique des faux
		/// positifs, et un detecteur qui fabrique des faux positifs se desactive.
		///
		/// Un commentaire ne peut pas se tromper : il peut seulement etre faux sans
		/// que rien ne le dise. Cette table, elle, est LUE par le code
		/// CreateStandardLayouts() la parcourt. Si elle ment, les layouts mentent
		/// avec elle, et ca se voit.
		///
		/// AJOUTER UN BINDING = AJOUTER UNE LIGNE ICI. Un NK_BIND_* declare dans un
		/// enum ci-dessus mais absent de cette table est signale par
		/// ./verif_capacites.sh (detecteur D3). Ce controle est une RELATION
		/// (« tout enum est dans la table »), jamais un compte fige : la table est
		/// censee grandir, et un nombre en dur serait une dette a echeance.
		/// ATTENTION AU NOM QUI EXISTE DEUX FOIS. Deux types NkShaderStage sont
		/// visibles depuis cet en-tete :
		///   nkentseu::NkShaderStage           (= NkSLStage, celui du RHI, qui
		///                                       porte NK_SLStage_All_Graphics)
		///   nkentseu::renderer::NkShaderStage (NkShaderBackend.h, un enum a lui)
		/// Non qualifie, le SECOND gagne dans tout .cpp qui inclut les deux : et
		/// l'erreur ne sort pas ici, elle sort chez l'includeur. Mesure du 22/08 :
		/// NkResources.cpp compilait, NkRender3D.cpp non. Tout est qualifie.
		struct NkStandardBinding {
				NkDescSetIndex set; ///< Jeu de liaisons.
				uint32 binding; ///< Numéro de la liaison.
				NkDescriptorType type; ///< Genre du descripteur.
				::nkentseu::NkShaderStage stages; ///< QUALIFIE : voir la note ci-dessous
				const char *name;				  ///< le nom de la constante, pour les outils et les journaux
		};

		static constexpr NkStandardBinding kStandardBindings[] = { ///< La table des liaisons standard.
			// --- set 0 : Frame ---
			{NK_DescSetIndex_Frame, NK_FrameBinding_Camera_UBO, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, "NK_BIND_CAMERA_UBO"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_Lights_UBO, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_Fragment, "NK_BIND_LIGHTS_UBO"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_Lights_SSBO, NkDescriptorType::NK_DescriptorType_Storage_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_Fragment, "NK_BIND_LIGHTS_SSBO"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_Clusters_SSBO, NkDescriptorType::NK_DescriptorType_Storage_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_Fragment, "NK_BIND_CLUSTERS_SSBO"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_Shadow_Atlas,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_SHADOW_ATLAS"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_IBL_Irradiance,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_IBL_IRRADIANCE"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_IBL_Specular,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_IBL_SPECULAR"},
			{NK_DescSetIndex_Frame, NK_FrameBinding_BRDF_LUT,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_BRDF_LUT"},
			// --- set 1 : Object ---
			{NK_DescSetIndex_Object, NK_ObjectBinding_Object_UBO, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, "NK_BIND_OBJECT_UBO"},
			{NK_DescSetIndex_Object, NK_ObjectBinding_Bones_SSBO, NkDescriptorType::NK_DescriptorType_Storage_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_Vertex, "NK_BIND_BONES_SSBO"},
			{NK_DescSetIndex_Object, NK_ObjectBinding_Instance_SSBO, NkDescriptorType::NK_DescriptorType_Storage_Buffer,
			 ::nkentseu::NkShaderStage::NK_SLStage_Vertex, "NK_BIND_INSTANCE_SSBO"},
			// --- set 2 : Material ---
			{NK_DescSetIndex_Material, NK_MaterialBinding_PBR_Params,
			 NkDescriptorType::NK_DescriptorType_Uniform_Buffer, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_PBR_PARAMS"},
			{NK_DescSetIndex_Material, NK_MaterialBinding_Tex_Albedo,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_TEX_ALBEDO"},
			{NK_DescSetIndex_Material, NK_MaterialBinding_Tex_Normal,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_TEX_NORMAL"},
			{NK_DescSetIndex_Material, NK_MaterialBinding_Tex_Orm,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_TEX_ORM"},
			{NK_DescSetIndex_Material, NK_MaterialBinding_Tex_Emissive,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_TEX_EMISSIVE"},
			{NK_DescSetIndex_Material, NK_MaterialBinding_Tex_AO,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_TEX_AO"},
			// --- set 3 : PostProcess ---
			{NK_DescSetIndex_Postprocess, NK_PostProcessBinding_PP_Input,
			 NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_Fragment,
			 "NK_BIND_PP_INPUT"},
		};

		static constexpr uint32 kStandardBindingCount = ///< Nombre de liaisons standard.
			(uint32)(sizeof(kStandardBindings) / sizeof(kStandardBindings[0]));

		// =====================================================================
		// NkResources
		// =====================================================================
		/// @brief Les ressources communes du moteur : textures de repli, échantillonneurs et dispositions.
		class NkResources {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkResources() = default;
				/// @brief Libère les ressources.
				~NkResources();

				/// @brief Pas de copie.
				NkResources(const NkResources &) = delete;
				/// @brief Pas d'affectation.
				NkResources &operator=(const NkResources &) = delete;

				/// @brief Crée les ressources.
				/// @param device Périphérique.
				/// @return Le succès, ou l'erreur.
				NkRResult Init(NkIDevice *device);
				/// @brief Détruit les ressources.
				void Shutdown();

				/// @brief Dit si les ressources sont créées.
				/// @return Vrai si oui.
				bool IsReady() const noexcept {
					return mReady;
				}

				// ── Default textures (1x1) ────────────────────────────────────
				/// @brief Utiles comme fallback quand un slot de material est vide.
				NkTextureHandle GetWhiteTex() const noexcept {
					return mTexWhite;
				}

				/// @brief La texture noire.
				/// @return La poignée.
				NkTextureHandle GetBlackTex() const noexcept {
					return mTexBlack;
				}

				/// @brief La carte de normales neutre.
				/// @return La poignée.
				NkTextureHandle GetNormalTex() const noexcept {
					return mTexNormal;
				} // (0.5, 0.5, 1, 1)

				/// @brief La texture magenta d'erreur.
				/// @return La poignée.
				NkTextureHandle GetMagentaTex() const noexcept {
					return mTexMagenta;
				} // missing-tex marker

				/// @brief La texture grise.
				/// @return La poignée.
				NkTextureHandle GetGrayTex() const noexcept {
					return mTexGray;
				} // (0.5, 0.5, 0.5, 1)

				// ── Default samplers ──────────────────────────────────────────
				/// @brief L'échantillonneur linéaire répété.
				/// @return La poignée.
				NkSamplerHandle GetSamplerLinearRepeat() const noexcept {
					return mSamLinearRepeat;
				}

				/// @brief L'échantillonneur linéaire borné.
				/// @return La poignée.
				NkSamplerHandle GetSamplerLinearClamp() const noexcept {
					return mSamLinearClamp;
				}

				/// @brief L'échantillonneur linéaire à bordure.
				/// @return La poignée.
				NkSamplerHandle GetSamplerLinearBorder() const noexcept {
					return mSamLinearBorder;
				}

				/// @brief L'échantillonneur au plus proche répété.
				/// @return La poignée.
				NkSamplerHandle GetSamplerNearestRepeat() const noexcept {
					return mSamNearestRepeat;
				}

				/// @brief L'échantillonneur au plus proche borné.
				/// @return La poignée.
				NkSamplerHandle GetSamplerNearestClamp() const noexcept {
					return mSamNearestClamp;
				}

				/// @brief L'échantillonneur anisotrope 16.
				/// @return La poignée.
				NkSamplerHandle GetSamplerAnisotropic16() const noexcept {
					return mSamAniso16;
				}

				/// @brief L'échantillonneur des ombres.
				/// @return La poignée.
				NkSamplerHandle GetSamplerShadow() const noexcept {
					return mSamShadow;
				} // PCF compare-sampler

				/// @brief L'échantillonneur des cartes cubiques.
				/// @return La poignée.
				NkSamplerHandle GetSamplerCubemap() const noexcept {
					return mSamCubemap;
				} // tri-linear, clamp

				// ── Standard descriptor set layouts ───────────────────────────
				/// @brief La disposition du jeu de l'image.
				/// @return La poignée.
				NkDescSetHandle GetFrameLayout() const noexcept {
					return mFrameLayout;
				}

				/// @brief La disposition du jeu de l'objet.
				/// @return La poignée.
				NkDescSetHandle GetObjectLayout() const noexcept {
					return mObjectLayout;
				}

				/// @brief La disposition du jeu du matériau.
				/// @return La poignée.
				NkDescSetHandle GetMaterialLayout() const noexcept {
					return mMaterialLayout;
				}

				/// @brief La disposition du jeu des post-traitements.
				/// @return La poignée.
				NkDescSetHandle GetPostProcessLayout() const noexcept {
					return mPostProcessLayout;
				}

				// ── Buffer factories ──────────────────────────────────────────
				/// @brief Tous renvoient NkBufferHandle::Null si echec.
				NkBufferHandle CreateUBO(uint64 sizeBytes, const char *debugName = nullptr);
				/// @brief Crée un tampon de stockage.
				/// @param sizeBytes Taille en octets.
				/// @param debugName Nom de mise au point.
				/// @return Le tampon.
				NkBufferHandle CreateSSBO(uint64 sizeBytes, const char *debugName = nullptr);
				/// @brief Crée un tampon de sommets modifiable.
				/// @param sizeBytes Taille en octets.
				/// @param debugName Nom de mise au point.
				/// @return Le tampon.
				NkBufferHandle CreateVertexDynamic(uint64 sizeBytes, const char *debugName = nullptr);
				/// @brief Crée un tampon d'indices.
				/// @param data Les indices.
				/// @param count Nombre d'indices.
				/// @param debugName Nom de mise au point.
				/// @return Le tampon.
				NkBufferHandle CreateIndexBuffer(const uint32 *data, uint32 count, const char *debugName = nullptr);
				/// @brief Crée un tampon intermédiaire de transfert.
				/// @param sizeBytes Taille en octets.
				/// @param debugName Nom de mise au point.
				/// @return Le tampon.
				NkBufferHandle CreateStagingBuffer(uint64 sizeBytes, const char *debugName = nullptr);

			private:
				NkIDevice *mDevice = nullptr;
				bool mReady = false;

				NkTextureHandle mTexWhite, mTexBlack, mTexNormal, mTexMagenta, mTexGray;

				NkSamplerHandle mSamLinearRepeat, mSamLinearClamp, mSamLinearBorder;
				NkSamplerHandle mSamNearestRepeat, mSamNearestClamp;
				NkSamplerHandle mSamAniso16, mSamShadow, mSamCubemap;

				NkDescSetHandle mFrameLayout, mObjectLayout, mMaterialLayout, mPostProcessLayout;

				bool CreateDefaultTextures();
				bool CreateDefaultSamplers();
				bool CreateStandardLayouts();
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRESOURCES_H__
