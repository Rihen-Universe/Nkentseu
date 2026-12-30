// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKSOFTWAREDEVICE_H__
#define __NKENTSEU_NKRHI_NKSOFTWAREDEVICE_H__
/**
 * @file NkSoftwareDevice.h
 * @brief Dorsal logiciel du RHI : tout le rendu se fait sur le CPU (rastérisation, profondeur, nuanceurs en
 *        fonctions C++ ou en bytecode NkSL), et l'image est présentée par la fenêtre native.
 * @ingroup RHIModule
 * @note Exemple compilé : Docs/exemples/Runtime/NKRHI/premier_rendu_logiciel.cpp
 */
// =============================================================================
// NkRHI_Device_SW.h : Backend Software Rasterizer (CPU)
// Rasterisation CPU complète : triangle setup, interpolation barycentrique,
// z-buffer, pixel shaders émulés via NkFunction, MSAA optionnel.
// =============================================================================
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKRHI/Core/NkDescs.h"

#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKMath/NKMath.h"

#include "NkSWPixel.h"
#include "Trace/NkSWRayTrace.h"	  // v4 Phase 4 : type swtrace::Tri pour la collecte BPR
#include "NKSL/VM/NkSLByteCode.h" // v5 Phase A : NkSLByteProgram (VM NkSL software)

#include <memory>
#include <cmath>
#include <cstring>
#include <thread>
#include <algorithm>

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(NKENTSEU_WINDOWING_XLIB)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#elif defined(NKENTSEU_WINDOWING_XCB)
#include <xcb/xcb.h>
#include <xcb/xcb_image.h>
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
#include <wayland-client.h>
#include <sys/mman.h>
#include <unistd.h>
#elif defined(NKENTSEU_PLATFORM_ANDROID)
#include <android/native_window.h>
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
// HarmonyOS : présentation via OHNativeWindow (identique à ANativeWindow côté ABI)
// Le XComponent héberge la surface native : OH_NativeXComponent fournit le handle.
// Format RGBA8888 : pas de swap de canaux (NK_SW_PIXEL_BGRA = 0).
#include <native_window/external_window.h> // OHNativeWindow
// Note : l'include exact dépend de la version du NDK OHOS.
// Si external_window.h n'est pas disponible, utiliser le handle vide et
// implémenter la présentation via un callback ArkTS (NkHarmonyBridge.presentFrame).
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

namespace nkentseu {

	class NkSoftwareCommandBuffer;

	// =============================================================================
	// Types internes
	// =============================================================================
	/**
	 * @typedef NkSWVec4
	 * @brief Vecteur à quatre composantes du dorsal logiciel (math::NkVec4).
	 */
	using NkSWVec4 = math::NkVec4;
	/**
	 * @typedef NkSWVec3
	 * @brief Vecteur à trois composantes du dorsal logiciel (math::NkVec3).
	 */
	using NkSWVec3 = math::NkVec3;
	/**
	 * @typedef NkSWVec2
	 * @brief Vecteur à deux composantes du dorsal logiciel (math::NkVec2).
	 */
	using NkSWVec2 = math::NkVec2;
	/**
	 * @typedef NkSWColor
	 * @brief Couleur RGBA en flottants du dorsal logiciel (math::NkVec4).
	 */
	using NkSWColor = math::NkVec4;

	// =============================================================================
	/**
	 * @struct NkSWBuffer
	 * @brief Tampon du dorsal logiciel : ses octets en mémoire du CPU, sa description, son état de projection.
	 */
	struct NkSWBuffer {
			NkVector<uint8> data; ///< les octets du tampon
			NkBufferDesc desc; ///< description donnée à la création
			bool mapped = false; ///< vrai pendant que le tampon est projeté
	};

	/**
	 * @struct NkSWSampler
	 * @brief Échantillonneur du dorsal logiciel : sa description.
	 */
	struct NkSWSampler {
			NkSamplerDesc desc; ///< description donnée à la création
			/**
			 * @fn Sample
			 * @brief Échantillonne une image.
			 * @param pixels Octets de l'image.
			 * @param width  Largeur en pixels.
			 * @param height Hauteur en pixels.
			 * @param bpp    Octets par pixel.
			 * @param u      Coordonnée horizontale normalisée.
			 * @param v      Coordonnée verticale normalisée.
			 * @return La couleur.
			 * @note Déclarée mais sans corps dans NKRHI : un appel ne se lie pas.
			 */
			NkSWColor Sample(const NkVector<uint8> &pixels, uint32 width, uint32 height, uint32 bpp, float32 u,
							 float32 v) const;
	};

	/**
	 * @struct NkSWTexture
	 * @brief Texture du dorsal logiciel : un tableau d'octets par niveau de mip, sa description, son échantillonneur.
	 */
	struct NkSWTexture {
			NkVector<NkVector<uint8>> mips; ///< mip[0] = niveau 0
			NkTextureDesc desc; ///< description donnée à la création
			bool isRenderTarget = false; ///< vrai : la texture sert de cible de rendu
			NkSWSampler defaultSampler; ///< échantillonneur utilisé quand aucun n'est lié

			/**
			 * @fn Width
			 * @brief Largeur d'un niveau de mip.
			 * @param mip Niveau.
			 * @return width >> mip, au moins 1.
			 */
			uint32 Width(uint32 mip = 0) const {
				return math::NkMax(1u, desc.width >> mip);
			}

			/**
			 * @fn Height
			 * @brief Hauteur d'un niveau de mip.
			 * @param mip Niveau.
			 * @return height >> mip, au moins 1.
			 */
			uint32 Height(uint32 mip = 0) const {
				return math::NkMax(1u, desc.height >> mip);
			}

			/**
			 * @fn Bpp
			 * @brief Octets par pixel du format.
			 * @return NkFormatBytesPerPixel(desc.format).
			 */
			uint32 Bpp() const {
				return NkFormatBytesPerPixel(desc.format);
			}

			/**
			 * @fn Sample
			 * @brief Échantillonne la texture.
			 * @param u   Coordonnée horizontale normalisée.
			 * @param v   Coordonnée verticale normalisée.
			 * @param mip Niveau.
			 * @return La couleur.
			 */
			NkSWColor Sample(float32 u, float32 v, uint32 mip = 0) const;
			/**
			 * @fn Read
			 * @brief Lit un pixel (coordonnées ramenées dans l'image).
			 * @param x   Colonne.
			 * @param y   Ligne.
			 * @param mip Niveau.
			 * @return La couleur ; noire et transparente si le niveau manque.
			 */
			NkSWColor Read(uint32 x, uint32 y, uint32 mip = 0) const;
			/**
			 * @fn Write
			 * @brief Écrit un pixel.
			 * @param x   Colonne.
			 * @param y   Ligne.
			 * @param c   Couleur.
			 * @param mip Niveau.
			 */
			void Write(uint32 x, uint32 y, const NkSWColor &c, uint32 mip = 0);
	};

	/**
	 * @struct NkSWShader
	 * @brief Nuanceur du dorsal logiciel : fonctions de sommets, de fragments et de calcul, drapeaux du rastériseur,
	 *        et programmes bytecode NkSL possédés (libérés par DestroyShader).
	 */
	struct NkSWShader {
			NkVertexShaderSoftware vertFn; ///< fonction de sommets
			NkPixelShaderSoftware fragFn; ///< fonction de fragments
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
			/// @brief v4 Phase 5 : passe plein-écran générée (gl_VertexID, pipeline stride 0). Le vertFn
			/// synthétise le triangle depuis l'index et TOLÈRE vdata==nullptr. Sans ce flag, un
			/// pipeline stride-0 n'active PAS le chemin vertexless (évite un deref null dans les
			/// vertFn 3D qui lisent vdata+idx*stride).
			bool genVertsFromID = false;
			/// @brief Le fragment calcule SA PROPRE profondeur (ex. grille sol : depth du point d'intersection).
			/// Le rasterizer reporte alors le depth-test APRÈS le fragFn, avec swraster::tl_fragDepth.
			bool fragDepth = false;
			/// @brief Le vertFn dépend de l'index d'instance (gl_InstanceID via SwCurInstance) : ex. shadow
			/// instancié qui indexe l'InstanceUBO. ExecuteDraw*Fast RE-GÉNÈRE alors les sommets par
			/// instance (au lieu de les calculer une fois et réutiliser). false => draw non instancié.
			bool usesInstancing = false;
			NkComputeShaderSoftware computeFn; ///< fonction de calcul
			/// @brief v5 Phase A (VM NkSL) : programmes bytecode (heap, adresse stable), libérés au DestroyShader.
			NkSLByteProgram *vmVert = nullptr;
			NkSLByteProgram *vmFrag = nullptr; ///< programme de fragments pour la machine virtuelle ; nullptr : aucun
			NkSLByteProgram *vmCompute = nullptr; ///< programme de calcul pour la machine virtuelle ; nullptr : aucun
	};

	/**
	 * @struct NkSWPipeline
	 * @brief Pipeline du dorsal logiciel : nuanceur, profondeur, mélange, faces écartées, topologie, pas des sommets.
	 */
	struct NkSWPipeline {
			uint64 shaderId = 0; ///< identifiant du nuanceur
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
			bool depthTest = true; ///< vrai : test de profondeur actif
			bool depthWrite = true; ///< vrai : écriture de la profondeur active
			bool blendEnable = false; ///< vrai : mélange actif
			NkCompareOp depthOp = NkCompareOp::NK_CompareOp_Less; ///< comparaison du test de profondeur
			NkCullMode cullMode = NkCullMode::NK_CullMode_Back; ///< faces éliminées
			NkFrontFace frontFace = NkFrontFace::NK_FrontFace_CCW; ///< sens des faces avant
			NkBlendFactor srcColor = NkBlendFactor::NK_BlendFactor_Src_Alpha; ///< facteur de la couleur source
			/// @brief facteur de la couleur de destination
			NkBlendFactor dstColor = NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha;
			/// @brief sorte de primitive
			NkPrimitiveTopology topology = NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List;
			uint32 vertexStride = 0; ///< octets d'un sommet à l'autre
	};

	/**
	 * @struct NkSWRenderPass
	 * @brief Passe de rendu du dorsal logiciel : sa description (lue pour le choix effacer ou garder).
	 */
	struct NkSWRenderPass {
			NkRenderPassDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkSWFramebuffer
	 * @brief Framebuffer du dorsal logiciel : la texture de couleur, celle de profondeur, et la taille.
	 */
	struct NkSWFramebuffer {
			uint64 colorId = 0; ///< identifiant de la texture de couleur
			uint64 depthId = 0; ///< identifiant de la texture de profondeur ; 0 : aucune
			uint32 w = 0, h = 0; ///< taille, en pixels
	};

	/**
	 * @struct NkSWDescSetLayout
	 * @brief Disposition de jeu de descripteurs du dorsal logiciel : sa description.
	 */
	struct NkSWDescSetLayout {
			NkDescriptorSetLayoutDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkSWDescSet
	 * @brief Jeu de descripteurs du dorsal logiciel : la liste de ses liaisons.
	 */
	struct NkSWDescSet {
			/**
			 * @struct Binding
			 * @brief Une liaison : emplacement, sorte, et identifiants du tampon, de la texture, de l'échantillonneur.
			 */
			struct Binding {
					uint32 slot = 0; ///< numéro de la liaison
					NkDescriptorType type{}; ///< sorte de descripteur
					uint64 bufId = 0; ///< identifiant du tampon lié ; 0 : aucun
					uint64 texId = 0; ///< identifiant de la texture liée ; 0 : aucune
					uint64 sampId = 0; ///< identifiant de l'échantillonneur lié ; 0 : aucun
			};

			NkVector<Binding> bindings; ///< les liaisons écrites dans le jeu
	};

	/**
	 * @struct NkSWFence
	 * @brief Barrière du dorsal logiciel : signalée dès la soumission, le rendu étant synchrone.
	 */
	struct NkSWFence {
			bool signaled = false; ///< vrai une fois la barrière signalée
	};

	// =============================================================================
	// Batch de textures pour le fragment shader (jusqu'à 8 textures)
	// =============================================================================
	/// @brief Nombre maximal de textures liées à un dessin.
	static constexpr uint32 kMaxTextures = 8;
	/// @brief Nombre maximal de tampons d'uniformes liés à un dessin.
	static constexpr uint32 kMaxUBOs = 8;

	/**
	 * @struct NkSWTextureBatch
	 * @brief Jusqu'à kMaxTextures textures passées au nuanceur de fragments.
	 */
	struct NkSWTextureBatch {
			const NkSWTexture *tex[kMaxTextures] = {}; ///< les textures liées, par emplacement
			uint32 count = 0; ///< nombre de textures liées

			/**
			 * @fn operator[]
			 * @brief Une texture du lot.
			 * @param i Indice.
			 * @return La texture, ou nullptr si i >= count.
			 */
			const NkSWTexture *operator[](uint32 i) const {
				return i < count ? tex[i] : nullptr;
			}
	};

	/**
	 * @struct NkSWUniformBatch
	 * @brief Jusqu'à kMaxUBOs tampons uniformes (adresse et taille) passés aux nuanceurs.
	 */
	struct NkSWUniformBatch {
			const void *ubo[kMaxUBOs] = {}; ///< les tampons d'uniformes liés, par emplacement
			uint32 sizes[kMaxUBOs] = {}; ///< taille de chaque tampon, en octets
			uint32 count = 0; ///< nombre de tampons liés

			/**
			 * @fn operator[]
			 * @brief Un tampon uniforme du lot.
			 * @param i Indice.
			 * @return Son adresse, ou nullptr si i >= count.
			 */
			const void *operator[](uint32 i) const {
				return i < count ? ubo[i] : nullptr;
			}
	};

	// =============================================================================
	// Rastériseur interne
	// =============================================================================
	/**
	 * @struct NkSWRasterState
	 * @brief État d'un tracé du rastériseur : cibles, pipeline, nuanceur, données de sommets et d'uniformes.
	 */
	struct NkSWRasterState {
			NkSWTexture *colorTarget = nullptr; ///< cible de couleur
			NkSWTexture *depthTarget = nullptr; ///< cible de profondeur ; nullptr : aucune
			NkSWPipeline *pipeline = nullptr; ///< pipeline courant
			NkSWShader *shader = nullptr; ///< nuanceur courant
			const void *uniformData = nullptr; ///< données d'uniformes passées au nuanceur
			const void *texSampler = nullptr; ///< texture ou lot de textures passé au nuanceur
			const void *vertexData = nullptr; ///< sommets du dessin
			uint32 vertexStride = 0; ///< octets d'un sommet à l'autre
			bool wireframe = false; ///< vrai : dessin en fil de fer
	};

	/**
	 * @struct NkSWRasterizer
	 * @brief Rastériseur du dorsal logiciel, à deux usages : tracer des sommets transformés avec l'état d'un pipeline
	 *        (SetState puis Draw*), ou dessiner des primitives 2D en couleurs dans sa propre image RGBA8 (pixels,
	 *        depth, découpe).
	 */
	struct NkSWRasterizer {
			/**
			 * @fn SetState
			 * @brief Fixe l'état des tracés suivants.
			 * @param state État (cibles, pipeline, nuanceur, données).
			 */
			void SetState(const NkSWRasterState &state) {
				mState = state;
			}

			/**
			 * @fn DrawTriangles
			 * @brief Trace une liste de triangles (trois sommets par triangle) avec l'état courant.
			 * @param vertices Sommets.
			 * @param count    Nombre de sommets.
			 */
			void DrawTriangles(const NkVertexSoftware *vertices, uint32 count);
			/**
			 * @fn DrawTriangle
			 * @brief Trace un triangle avec l'état courant.
			 * @param v0 Premier sommet.
			 * @param v1 Deuxième sommet.
			 * @param v2 Troisième sommet.
			 */
			void DrawTriangle(const NkVertexSoftware &v0, const NkVertexSoftware &v1, const NkVertexSoftware &v2);
			/**
			 * @fn DrawLine
			 * @brief Trace un segment avec l'état courant.
			 * @param v0 Première extrémité.
			 * @param v1 Seconde extrémité.
			 */
			void DrawLine(const NkVertexSoftware &v0, const NkVertexSoftware &v1);
			/**
			 * @fn DrawPoint
			 * @brief Trace un point avec l'état courant.
			 * @param v0 Le sommet.
			 */
			void DrawPoint(const NkVertexSoftware &v0);

			/**
			 * @typedef Vertex
			 * @brief Position d'un sommet 2D : x et y en pixels, z en profondeur.
			 */
			using Vertex = math::NkVec3;
			/**
			 * @typedef Color
			 * @brief Couleur d'un sommet 2D (math::NkColor).
			 */
			using Color = math::NkColor;

			/**
			 * @struct VertexColor
			 * @brief Sommet 2D coloré.
			 */
			struct VertexColor {
					Vertex position; ///< position du sommet
					Color color; ///< couleur du sommet

					/** @brief Sommet à l'origine, couleur par défaut. */
					VertexColor() : position(), color() {
					}

					/**
					 * @brief Sommet à partir d'une position et d'une couleur.
					 * @param inPosition Position.
					 * @param inColor    Couleur.
					 */
					VertexColor(const Vertex &inPosition, const Color &inColor) : position(inPosition), color(inColor) {
					}

					/**
					 * @brief Sommet à partir de ses composantes.
					 * @param x Abscisse en pixels.
					 * @param y Ordonnée en pixels.
					 * @param z Profondeur.
					 * @param r Rouge.
					 * @param g Vert.
					 * @param b Bleu.
					 * @param a Alpha.
					 */
					VertexColor(float32 x, float32 y, float32 z, uint8 r, uint8 g, uint8 b, uint8 a = 255u)
						: position(x, y, z), color(r, g, b, a) {
					}
			};

			NkVector<uint8> pixels; ///< pixels de la cible
			NkVector<float32> depth; ///< profondeur par pixel
			uint32 width = 0; ///< largeur, en pixels
			uint32 height = 0; ///< hauteur, en pixels
			uint32 stride = 0; ///< octets par rangée
			uint32 clipMinX = 0; ///< borne du rectangle de découpage, en pixels
			uint32 clipMinY = 0; ///< borne du rectangle de découpage, en pixels
			uint32 clipMaxX = 0; ///< borne du rectangle de découpage, en pixels
			uint32 clipMaxY = 0; ///< borne du rectangle de découpage, en pixels
			bool depthEnabled = true; ///< vrai : test de profondeur actif

			/**
			 * @fn Resize
			 * @brief Donne à l'image une nouvelle taille (RGBA8, effacée en noir transparent), remet la découpe
			 *        à toute l'image et la profondeur à 1 si elle est active.
			 * @param w Largeur en pixels.
			 * @param h Hauteur en pixels.
			 */
			void Resize(uint32 w, uint32 h) {
				width = w;
				height = h;
				stride = w * 4u;

				const usize pixelCount = static_cast<usize>(stride) * static_cast<usize>(h);
				pixels.Assign(static_cast<uint8>(0), static_cast<NkVector<uint8>::SizeType>(pixelCount));

				ResetClipRect();
				if (depthEnabled) {
					const usize depthCount = static_cast<usize>(w) * static_cast<usize>(h);
					depth.Assign(1.0f, static_cast<NkVector<float32>::SizeType>(depthCount));
				} else {
					depth.Clear();
				}
			}

			/**
			 * @fn Clear
			 * @brief Remplit toute l'image d'une couleur et remet la profondeur à 1.
			 * @param r Rouge.
			 * @param g Vert.
			 * @param b Bleu.
			 * @param a Alpha.
			 */
			void Clear(uint8 r = 0, uint8 g = 0, uint8 b = 0, uint8 a = 255) {
				for (uint32 y = 0; y < height; ++y) {
					nkentseu::sw_detail::ClearRow(RowPtr(y), width, r, g, b, a);
				}
				if (depthEnabled)
					ClearDepth(1.0f);
			}

			/**
			 * @fn ClearDepth
			 * @brief Remet chaque profondeur à une valeur ; sans effet si la profondeur est coupée.
			 * @param clearValue Valeur.
			 */
			void ClearDepth(float32 clearValue = 1.0f) {
				if (!depthEnabled)
					return;

				const usize depthCount = static_cast<usize>(width) * static_cast<usize>(height);
				if (depth.Size() != depthCount) {
					depth.Assign(clearValue, static_cast<NkVector<float32>::SizeType>(depthCount));
					return;
				}

				for (usize i = 0; i < depth.Size(); ++i) {
					depth[i] = clearValue;
				}
			}

			/**
			 * @fn EnableDepthBuffer
			 * @brief Active la profondeur (tableau recréé à la taille de l'image) ou la coupe (tableau vidé).
			 * @param enabled    Vrai pour l'activer.
			 * @param clearValue Valeur de départ.
			 */
			void EnableDepthBuffer(bool enabled = true, float32 clearValue = 1.0f) {
				depthEnabled = enabled;
				if (!enabled) {
					depth.Clear();
					return;
				}

				const usize depthCount = static_cast<usize>(width) * static_cast<usize>(height);
				depth.Assign(clearValue, static_cast<NkVector<float32>::SizeType>(depthCount));
			}

			/**
			 * @fn HasDepthBuffer
			 * @brief Dit si une profondeur utilisable existe.
			 * @return Vrai si elle est active et a la taille de l'image.
			 */
			bool HasDepthBuffer() const {
				return depthEnabled && !depth.Empty() &&
					   depth.Size() == static_cast<usize>(width) * static_cast<usize>(height);
			}

			/**
			 * @fn RowPtr
			 * @brief Début d'une ligne de pixels, sans contrôle de borne.
			 * @param y Ligne.
			 * @return Le pointeur vers son premier octet.
			 */
			uint8 *RowPtr(uint32 y) {
				return pixels.Data() + y * stride;
			}

			/**
			 * @fn RowPtr
			 * @brief Début d'une ligne de pixels, en lecture, sans contrôle de borne.
			 * @param y Ligne.
			 * @return Le pointeur vers son premier octet.
			 */
			const uint8 *RowPtr(uint32 y) const {
				return pixels.Data() + y * stride;
			}

			/**
			 * @fn SetPixel
			 * @brief Écrit un pixel sans mélange ni profondeur ; ignoré hors de l'image.
			 * @param x Colonne.
			 * @param y Ligne.
			 * @param r Rouge.
			 * @param g Vert.
			 * @param b Bleu.
			 * @param a Alpha.
			 */
			void SetPixel(uint32 x, uint32 y, uint8 r, uint8 g, uint8 b, uint8 a = 255) {
				if (x >= width || y >= height)
					return;
				PutPixelUnchecked(x, y, r, g, b, a, false);
			}

			/**
			 * @fn DrawPoint
			 * @brief Dessine un point 2D, avec découpe, test de profondeur et mélange.
			 * @param x     Colonne.
			 * @param y     Ligne.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param z     Profondeur.
			 * @param blend Vrai pour mélanger selon l'alpha.
			 */
			void DrawPoint(int32 x, int32 y, uint8 r, uint8 g, uint8 b, uint8 a = 255, float32 z = 0.0f,
						   bool blend = true) {
				if (!IsInsideRasterBounds(x, y) || !IsInsideClip(x, y))
					return;

				const uint32 px = static_cast<uint32>(x);
				const uint32 py = static_cast<uint32>(y);
				if (!DepthPass(px, py, z))
					return;
				PutPixelUnchecked(px, py, r, g, b, a, blend);
			}

			/**
			 * @fn DrawLine
			 * @brief Dessine un segment 2D (Bresenham), la profondeur interpolée d'un bout à l'autre.
			 * @param x0    Colonne de départ.
			 * @param y0    Ligne de départ.
			 * @param x1    Colonne d'arrivée.
			 * @param y1    Ligne d'arrivée.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param z0    Profondeur au départ.
			 * @param z1    Profondeur à l'arrivée.
			 * @param blend Vrai pour mélanger selon l'alpha.
			 */
			void DrawLine(int32 x0, int32 y0, int32 x1, int32 y1, uint8 r, uint8 g, uint8 b, uint8 a = 255,
						  float32 z0 = 0.0f, float32 z1 = 0.0f, bool blend = true) {
				int32 dx = AbsInt(x1 - x0);
				int32 sx = (x0 < x1) ? 1 : -1;
				int32 dy = -AbsInt(y1 - y0);
				int32 sy = (y0 < y1) ? 1 : -1;
				int32 err = dx + dy;
				int32 step = 0;
				const int32 steps = MaxInt(dx, -dy);

				for (;;) {
					const float32 t = (steps > 0) ? static_cast<float32>(step) / static_cast<float32>(steps) : 0.0f;
					DrawPoint(x0, y0, r, g, b, a, z0 + (z1 - z0) * t, blend);
					if (x0 == x1 && y0 == y1)
						break;
					const int32 e2 = err * 2;
					if (e2 >= dy) {
						err += dy;
						x0 += sx;
					}
					if (e2 <= dx) {
						err += dx;
						y0 += sy;
					}
					++step;
				}
			}

			/**
			 * @fn DrawRect
			 * @brief Dessine le contour d'un rectangle.
			 * @param x     Colonne du coin.
			 * @param y     Ligne du coin.
			 * @param w     Largeur (rien si <= 0).
			 * @param h     Hauteur (rien si <= 0).
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param z     Profondeur.
			 * @param blend Vrai pour mélanger selon l'alpha.
			 */
			void DrawRect(int32 x, int32 y, int32 w, int32 h, uint8 r, uint8 g, uint8 b, uint8 a = 255,
						  float32 z = 0.0f, bool blend = true) {
				if (w <= 0 || h <= 0)
					return;

				const int32 x1 = x + w - 1;
				const int32 y1 = y + h - 1;
				DrawLine(x, y, x1, y, r, g, b, a, z, z, blend);
				DrawLine(x1, y, x1, y1, r, g, b, a, z, z, blend);
				DrawLine(x1, y1, x, y1, r, g, b, a, z, z, blend);
				DrawLine(x, y1, x, y, r, g, b, a, z, z, blend);
			}

			/**
			 * @fn FillRect
			 * @brief Remplit un rectangle, limité à la découpe.
			 * @param x     Colonne du coin.
			 * @param y     Ligne du coin.
			 * @param w     Largeur.
			 * @param h     Hauteur.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param z     Profondeur, inutilisée (aucun test de profondeur ici).
			 * @param blend Vrai pour mélanger quand a < 255.
			 */
			void FillRect(int32 x, int32 y, int32 w, int32 h, uint8 r, uint8 g, uint8 b, uint8 a = 255,
						  float32 z = 0.0f, bool blend = true) {
				if (w <= 0 || h <= 0 || width == 0 || height == 0)
					return;
				int32 x0 = MaxInt(x, static_cast<int32>(clipMinX));
				int32 y0 = MaxInt(y, static_cast<int32>(clipMinY));
				int32 x1 = MinInt(x + w, static_cast<int32>(clipMaxX));
				int32 y1 = MinInt(y + h, static_cast<int32>(clipMaxY));
				if (x0 >= x1 || y0 >= y1)
					return;
				for (int32 py = y0; py < y1; ++py) {
					uint8 *row = RowPtr(static_cast<uint32>(py));
					if (!blend || a == 255u)
						nkentseu::sw_detail::FillSpanOpaque(row, x0, x1, r, g, b);
					else
						nkentseu::sw_detail::BlendSpanAlpha(row, x0, x1, r, g, b, a);
				}
			}

			/**
			 * @fn DrawTriangle
			 * @brief Dessine le contour d'un triangle 2D (trois segments).
			 * @param v0    Premier sommet.
			 * @param v1    Deuxième sommet.
			 * @param v2    Troisième sommet.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param blend Vrai pour mélanger selon l'alpha.
			 */
			void DrawTriangle(const Vertex &v0, const Vertex &v1, const Vertex &v2, uint8 r, uint8 g, uint8 b,
							  uint8 a = 255, bool blend = true) {
				DrawLine(RoundToInt(v0.x), RoundToInt(v0.y), RoundToInt(v1.x), RoundToInt(v1.y), r, g, b, a, v0.z, v1.z,
						 blend);
				DrawLine(RoundToInt(v1.x), RoundToInt(v1.y), RoundToInt(v2.x), RoundToInt(v2.y), r, g, b, a, v1.z, v2.z,
						 blend);
				DrawLine(RoundToInt(v2.x), RoundToInt(v2.y), RoundToInt(v0.x), RoundToInt(v0.y), r, g, b, a, v2.z, v0.z,
						 blend);
			}

			/**
			 * @fn DrawTriangle
			 * @brief Dessine le contour d'un triangle 2D donné par coordonnées entières.
			 * @param x0    Colonne du premier sommet.
			 * @param y0    Ligne du premier sommet.
			 * @param x1    Colonne du deuxième sommet.
			 * @param y1    Ligne du deuxième sommet.
			 * @param x2    Colonne du troisième sommet.
			 * @param y2    Ligne du troisième sommet.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param z0    Profondeur du premier sommet.
			 * @param z1    Profondeur du deuxième sommet.
			 * @param z2    Profondeur du troisième sommet.
			 * @param blend Vrai pour mélanger selon l'alpha.
			 */
			void DrawTriangle(int32 x0, int32 y0, int32 x1, int32 y1, int32 x2, int32 y2, uint8 r, uint8 g, uint8 b,
							  uint8 a = 255, float32 z0 = 0.0f, float32 z1 = 0.0f, float32 z2 = 0.0f,
							  bool blend = true) {
				DrawTriangle(Vertex{static_cast<float32>(x0), static_cast<float32>(y0), z0},
							 Vertex{static_cast<float32>(x1), static_cast<float32>(y1), z1},
							 Vertex{static_cast<float32>(x2), static_cast<float32>(y2), z2}, r, g, b, a, blend);
			}

			/**
			 * @fn FillTriangle
			 * @brief Remplit un triangle 2D d'une couleur unie (avec profondeur interpolée).
			 * @param v0    Premier sommet.
			 * @param v1    Deuxième sommet.
			 * @param v2    Troisième sommet.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param blend Vrai pour mélanger quand l'alpha < 255.
			 */
			void FillTriangle(const Vertex &v0, const Vertex &v1, const Vertex &v2, uint8 r, uint8 g, uint8 b,
							  uint8 a = 255, bool blend = true) {
				const Color c(r, g, b, a);
				FillTriangleInterpolated(v0, c, v1, c, v2, c, blend);
			}

			/**
			 * @fn FillTriangle
			 * @brief Remplit un triangle 2D donné par coordonnées entières, d'une couleur unie.
			 * @param x0    Colonne du premier sommet.
			 * @param y0    Ligne du premier sommet.
			 * @param x1    Colonne du deuxième sommet.
			 * @param y1    Ligne du deuxième sommet.
			 * @param x2    Colonne du troisième sommet.
			 * @param y2    Ligne du troisième sommet.
			 * @param r     Rouge.
			 * @param g     Vert.
			 * @param b     Bleu.
			 * @param a     Alpha.
			 * @param z0    Profondeur du premier sommet.
			 * @param z1    Profondeur du deuxième sommet.
			 * @param z2    Profondeur du troisième sommet.
			 * @param blend Vrai pour mélanger quand l'alpha < 255.
			 */
			void FillTriangle(int32 x0, int32 y0, int32 x1, int32 y1, int32 x2, int32 y2, uint8 r, uint8 g, uint8 b,
							  uint8 a = 255, float32 z0 = 0.0f, float32 z1 = 0.0f, float32 z2 = 0.0f,
							  bool blend = true) {
				FillTriangle(Vertex{static_cast<float32>(x0), static_cast<float32>(y0), z0},
							 Vertex{static_cast<float32>(x1), static_cast<float32>(y1), z1},
							 Vertex{static_cast<float32>(x2), static_cast<float32>(y2), z2}, r, g, b, a, blend);
			}

			/**
			 * @fn FillTriangleInterpolated
			 * @brief Remplit un triangle 2D en interpolant la couleur de ses sommets.
			 * @param v0    Premier sommet coloré.
			 * @param v1    Deuxième sommet coloré.
			 * @param v2    Troisième sommet coloré.
			 * @param blend Vrai pour mélanger quand l'alpha < 255.
			 */
			void FillTriangleInterpolated(const VertexColor &v0, const VertexColor &v1, const VertexColor &v2,
										  bool blend = true) {
				FillTriangleInterpolated(v0.position, v0.color, v1.position, v1.color, v2.position, v2.color, blend);
			}

			/**
			 * @fn FillTriangleInterpolated
			 * @brief Remplit un triangle 2D (fonctions d'arête, centres de pixels, les deux sens), couleur et
			 * profondeur interpolées ; un triangle plat est dessiné en contour.
			 * @param v0    Premier sommet.
			 * @param c0    Sa couleur.
			 * @param v1    Deuxième sommet.
			 * @param c1    Sa couleur.
			 * @param v2    Troisième sommet.
			 * @param c2    Sa couleur.
			 * @param blend Vrai pour mélanger quand l'alpha < 255.
			 */
			void FillTriangleInterpolated(const Vertex &v0, const Color &c0, const Vertex &v1, const Color &c1,
										  const Vertex &v2, const Color &c2, bool blend = true) {
				if (width == 0 || height == 0)
					return;

				const float32 area = EdgeFunction(v0, v1, v2.x, v2.y);
				if (math::NkIsNearlyZero(area)) {
					DrawTriangle(v0, v1, v2, ColorToByte(c0.r), ColorToByte(c0.g), ColorToByte(c0.b), ColorToByte(c0.a),
								 blend);
					return;
				}

				int32 minX = FloorToInt(MinFloat(v0.x, MinFloat(v1.x, v2.x)));
				int32 minY = FloorToInt(MinFloat(v0.y, MinFloat(v1.y, v2.y)));
				int32 maxX = CeilToInt(MaxFloat(v0.x, MaxFloat(v1.x, v2.x)));
				int32 maxY = CeilToInt(MaxFloat(v0.y, MaxFloat(v1.y, v2.y)));

				minX = MaxInt(minX, static_cast<int32>(clipMinX));
				minY = MaxInt(minY, static_cast<int32>(clipMinY));
				maxX = MinInt(maxX, static_cast<int32>(clipMaxX) - 1);
				maxY = MinInt(maxY, static_cast<int32>(clipMaxY) - 1);
				if (minX > maxX || minY > maxY)
					return;

				const bool ccw = (area > 0.0f);
				const float32 invArea = 1.0f / area;

				for (int32 y = minY; y <= maxY; ++y) {
					const float32 py = static_cast<float32>(y) + 0.5f;
					for (int32 x = minX; x <= maxX; ++x) {
						const float32 px = static_cast<float32>(x) + 0.5f;
						const float32 w0 = EdgeFunction(v1, v2, px, py);
						const float32 w1 = EdgeFunction(v2, v0, px, py);
						const float32 w2 = EdgeFunction(v0, v1, px, py);

						if (ccw) {
							if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
								continue;
						} else {
							if (w0 > 0.0f || w1 > 0.0f || w2 > 0.0f)
								continue;
						}

						const float32 b0 = w0 * invArea;
						const float32 b1 = w1 * invArea;
						const float32 b2 = w2 * invArea;
						const float32 z = b0 * v0.z + b1 * v1.z + b2 * v2.z;

						const uint32 ux = static_cast<uint32>(x);
						const uint32 uy = static_cast<uint32>(y);
						if (!DepthPass(ux, uy, z))
							continue;

						const uint8 outR =
							ToByte(b0 * ColorTo255(c0.r) + b1 * ColorTo255(c1.r) + b2 * ColorTo255(c2.r));
						const uint8 outG =
							ToByte(b0 * ColorTo255(c0.g) + b1 * ColorTo255(c1.g) + b2 * ColorTo255(c2.g));
						const uint8 outB =
							ToByte(b0 * ColorTo255(c0.b) + b1 * ColorTo255(c1.b) + b2 * ColorTo255(c2.b));
						const uint8 outA =
							ToByte(b0 * ColorTo255(c0.a) + b1 * ColorTo255(c1.a) + b2 * ColorTo255(c2.a));
						uint8 *p = RowPtr(uy) + ux * 4u;
						if (blend && outA < 255u) {
							nkentseu::sw_detail::BlendPixel(p, outR, outG, outB, outA);
						} else {
							nkentseu::sw_detail::StorePixel(p, outR, outG, outB, outA);
						}
					}
				}
			}

			/**
			 * @fn SetClipRect
			 * @brief Limite le dessin à un rectangle (ramené dans l'image ; vide si hors de l'image).
			 * @param x Colonne du coin.
			 * @param y Ligne du coin.
			 * @param w Largeur.
			 * @param h Hauteur.
			 */
			void SetClipRect(int32 x, int32 y, int32 w, int32 h) {
				if (w <= 0 || h <= 0 || width == 0 || height == 0) {
					clipMinX = clipMinY = clipMaxX = clipMaxY = 0;
					return;
				}

				const int32 x0 = MaxInt(0, x);
				const int32 y0 = MaxInt(0, y);
				const int32 x1 = MinInt(static_cast<int32>(width), x + w);
				const int32 y1 = MinInt(static_cast<int32>(height), y + h);
				if (x0 >= x1 || y0 >= y1) {
					clipMinX = clipMinY = clipMaxX = clipMaxY = 0;
					return;
				}

				clipMinX = static_cast<uint32>(x0);
				clipMinY = static_cast<uint32>(y0);
				clipMaxX = static_cast<uint32>(x1);
				clipMaxY = static_cast<uint32>(y1);
			}

			/**
			 * @fn ResetClipRect
			 * @brief Rend toute l'image à la découpe.
			 */
			void ResetClipRect() {
				clipMinX = 0;
				clipMinY = 0;
				clipMaxX = width;
				clipMaxY = height;
			}

			/**
			 * @fn Swap
			 * @brief Échange l'image, la profondeur, la taille et la découpe avec un autre rastériseur.
			 * @param other L'autre rastériseur.
			 */
			void Swap(NkSWRasterizer &other) {
				pixels.Swap(other.pixels);
				depth.Swap(other.depth);
				SwapValue(width, other.width);
				SwapValue(height, other.height);
				SwapValue(stride, other.stride);
				SwapValue(clipMinX, other.clipMinX);
				SwapValue(clipMinY, other.clipMinY);
				SwapValue(clipMaxX, other.clipMaxX);
				SwapValue(clipMaxY, other.clipMaxY);
				SwapValue(depthEnabled, other.depthEnabled);
			}

			/**
			 * @fn IsValid
			 * @brief Dit si l'image existe.
			 * @return Vrai si la taille est non nulle et les pixels alloués.
			 */
			bool IsValid() const {
				return width > 0 && height > 0 && !pixels.Empty();
			}

		private:
			NkVertexSoftware ClipToNDC(const NkVertexSoftware &vertex) const;
			NkVertexSoftware NDCToScreen(const NkVertexSoftware &vertex, float32 width, float32 height) const;
			NkVertexSoftware Interpolate(const NkVertexSoftware &a, const NkVertexSoftware &b, float32 t) const;
			NkVertexSoftware BaryInterp(const NkVertexSoftware &v0, const NkVertexSoftware &v1,
										const NkVertexSoftware &v2, float32 l0, float32 l1, float32 l2) const;
			bool DepthTest(uint32 x, uint32 y, float32 z);
			NkSWColor BlendColor(const NkSWColor &src, const NkSWColor &dst) const;
			float32 ApplyBlendFactor(NkBlendFactor factor, float32 src, float32 dst, float32 srcAlpha,
									 float32 dstAlpha) const;

			NkSWRasterState mState;

			static int32 AbsInt(int32 v) {
				return math::NkAbs(v);
			}

			static int32 MinInt(int32 a, int32 b) {
				return math::NkMin<int32>(a, b);
			}

			static int32 MaxInt(int32 a, int32 b) {
				return math::NkMax<int32>(a, b);
			}

			static float32 MinFloat(float32 a, float32 b) {
				return math::NkMin<float32>(a, b);
			}

			static float32 MaxFloat(float32 a, float32 b) {
				return math::NkMax<float32>(a, b);
			}

			static int32 FloorToInt(float32 v) {
				return static_cast<int32>(math::NkFloor(v));
			}

			static int32 CeilToInt(float32 v) {
				return static_cast<int32>(math::NkCeil(v));
			}

			static int32 RoundToInt(float32 v) {
				return static_cast<int32>(math::NkRound(v));
			}

			static uint8 ToByte(float32 v) {
				const float32 clamped = math::NkClamp<float32>(v, 0.0f, 255.0f);
				return static_cast<uint8>(RoundToInt(clamped));
			}

			static float32 ColorTo255(float32 c) {
				// L'ancien Color range ses canaux normalisés dans [0..1]. On reste compatible si [0..255] est passé.
				if (c >= 0.0f && c <= 1.0f) {
					return c * 255.0f;
				}
				return c;
			}

			static uint8 ColorToByte(float32 c) {
				return ToByte(ColorTo255(c));
			}

			template <typename T> static void SwapValue(T &a, T &b) {
				T tmp = a;
				a = b;
				b = tmp;
			}

			static float32 EdgeFunction(const Vertex &a, const Vertex &b, float32 px, float32 py) {
				return (px - a.x) * (b.y - a.y) - (py - a.y) * (b.x - a.x);
			}

			bool IsInsideRasterBounds(int32 x, int32 y) const {
				return x >= 0 && y >= 0 && x < static_cast<int32>(width) && y < static_cast<int32>(height);
			}

			bool IsInsideClip(int32 x, int32 y) const {
				return x >= static_cast<int32>(clipMinX) && y >= static_cast<int32>(clipMinY) &&
					   x < static_cast<int32>(clipMaxX) && y < static_cast<int32>(clipMaxY);
			}

			bool DepthPass(uint32 x, uint32 y, float32 z) {
				if (!depthEnabled)
					return true;
				if (depth.Empty())
					return true;

				const usize index = static_cast<usize>(y) * static_cast<usize>(width) + static_cast<usize>(x);
				if (index >= depth.Size())
					return true;
				if (z > depth[index])
					return false;
				depth[index] = z;
				return true;
			}

			void PutPixelUnchecked(uint32 x, uint32 y, uint8 r, uint8 g, uint8 b, uint8 a, bool blend) {
				uint8 *p = RowPtr(y) + x * 4u;
				if (!blend || a == 255u) {
					nkentseu::sw_detail::StorePixel(p, r, g, b, a);
					return;
				}
				if (a == 0u)
					return;
				nkentseu::sw_detail::BlendPixel(p, r, g, b, a);
			}
	};

	/**
	 * @struct NkSoftwareContextData
	 * @brief Ressources natives de présentation du dorsal logiciel, propres à chaque plateforme (section DIB sous
	 *        Windows, XImage sous X11, tampon partagé sous Wayland, fenêtre native sous Android et HarmonyOS...).
	 */
	struct NkSoftwareContextData {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			void *hwnd = nullptr;	   ///< HWND
			void *hdc = nullptr;	   ///< HDC
			void *dibBitmap = nullptr; ///< HBITMAP DIBSection
			void *dibDC = nullptr;	   ///< HDC mémoire
			void *dibBits = nullptr;   ///< Pointeur pixels DIB
#elif defined(NKENTSEU_WINDOWING_XLIB)
			void *display = nullptr; ///< connexion au serveur X (Xlib), opaque ici
			unsigned long window = 0; ///< identifiant de la fenêtre X
			void *gc = nullptr;		 ///< GC
			void *ximage = nullptr;	 ///< XImage
			void *shmInfo = nullptr; ///< XShmSegmentInfo*
			bool useSHM = false; ///< vrai : l'image passe par la mémoire partagée
			int shmid = -1; ///< identifiant du segment de mémoire partagée ; -1 : aucun
#elif defined(NKENTSEU_WINDOWING_XCB)
			void *connection = nullptr; ///< connexion au serveur X (XCB), opaque ici
			unsigned long window = 0; ///< identifiant de la fenêtre X
			uint32 gc = 0; ///< xcb_gcontext_t
#elif defined(NKENTSEU_WINDOWING_WAYLAND)
			void *wlDisplay = nullptr; ///< connexion au compositeur Wayland, opaque ici
			void *wlSurface = nullptr; ///< surface Wayland de la fenêtre
			void *wlBuffer = nullptr; ///< tampon Wayland présenté
			void *shmPixels = nullptr; ///< pixels du tampon partagé, projetés en mémoire
			bool waylandConfigured = false; ///< vrai une fois la surface configurée
			uint32 shmStride = 0; ///< octets par rangée du tampon partagé
			uint64 shmSize = 0; ///< taille du tampon partagé, en octets
#elif defined(NKENTSEU_PLATFORM_ANDROID)
			void *nativeWindow = nullptr; ///< fenêtre native, opaque ici

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
			// HarmonyOS : le backend software présente via OHNativeWindow
			// ou via un callback ArkTS (NkHarmonyBridge.presentFrame) si le NDK
			// ne fournit pas d'accès direct à la mémoire de la surface.
			//
			// Stratégie recommandée :
			//   1. Méthode directe  : OH_NativeWindow_NativeWindowRequestBuffer → lock pixels
			//   2. Méthode bridge   : copier pixels dans un ArrayBuffer JS via N-API,
			//      ArkTS les dessine dans le XComponent via ImageBitmap.
			//   3. Méthode EGL      : créer un EGL context + glTexImage2D + blit quad.
			//      (préférable si le hardware supporte OpenGL ES 3.2)
			//
			// Pour Nkentseu, le backend Software sur HarmonyOS est un fallback.
			// Le backend Vulkan ou OpenGL ES est préférable en production.
			void *ohNativeWindow = nullptr; ///< OHNativeWindow* (handle XComponent)
			void *eglDisplay = nullptr;		///< EGLDisplay (optionnel, pour blit EGL)
			void *eglSurface = nullptr;		///< EGLSurface
			void *eglContext = nullptr;		///< EGLContext
			/// @brief Callback de présentation ArkTS (bridge) : utilisé si EGL non dispo
			/// Signature : void(*)(const uint8* pixels, uint32 w, uint32 h)
			void *presentCallback = nullptr;
#elif defined(NKENTSEU_PLATFORM_MACOS)
			void *nsView = nullptr; ///< vue native, opaque ici
			void *cgContext = nullptr; ///< contexte de dessin natif, opaque ici
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			const char *canvasId = "#canvas"; ///< sélecteur du canevas
#endif
			uint32 width = 0; ///< largeur de la surface, en pixels
			uint32 height = 0; ///< hauteur de la surface, en pixels
	};

	// =============================================================================
	// NkSoftwareDevice
	// =============================================================================
	/**
	 * @class NkSoftwareDevice
	 * @brief Périphérique logiciel : implante NkIDevice sur le CPU. Les commandes enregistrées sont rejouées à la
	 *        soumission, de façon synchrone ; l'image est copiée vers la fenêtre native à la présentation.
	 * @ingroup RHIModule
	 * @note Fonctionne sans fenêtre (taille par défaut 512 x 512 si aucune n'est donnée). Variables d'environnement
	 *       lues à Initialize : NK_SW_SSAA (1 à 4), NK_SW_RT, NK_SW_RT_SCALE, NK_SW_NOMT.
	 */
	class NkSoftwareDevice final : public NkIDevice {
		public:
			/** @brief Périphérique non initialisé. */
			NkSoftwareDevice() = default;
			/// @brief Détruit le device (dorsal logiciel).
			~NkSoftwareDevice() override;

			/// @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::Initialize
			bool Initialize(const NkDeviceInitInfo &init) override;
			/// @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::Shutdown
			void Shutdown() override;

			/// @brief Dit si le périphérique est initialisé et utilisable (dorsal logiciel).
			/// @copydetails NkIDevice::IsValid
			bool IsValid() const override {
				return mIsValid;
			}

			/// @brief Donne l'API graphique du dorsal (dorsal logiciel).
			/// @copydetails NkIDevice::GetApi
			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_Software;
			}

			/// @brief Donne les capacités du périphérique (dorsal logiciel).
			/// @copydetails NkIDevice::GetCaps
			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			/// @brief Crée un tampon GPU (dorsal logiciel).
			/// @copydetails NkIDevice::CreateBuffer
			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			/// @brief Détruit un tampon (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyBuffer
			void DestroyBuffer(NkBufferHandle &h) override;
			/// @brief Copie des octets du CPU dans un tampon et attend la fin de la copie (dorsal logiciel).
			/// @copydetails NkIDevice::WriteBuffer
			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre (dorsal logiciel).
			/// @copydetails NkIDevice::WriteBufferAsync
			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU (dorsal logiciel).
			/// @copydetails NkIDevice::ReadBuffer
			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override;
			/// @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture) (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::MapBuffer
			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override;
			/// @brief Termine la projection ouverte par MapBuffer (dorsal logiciel).
			/// @copydetails NkIDevice::UnmapBuffer
			void UnmapBuffer(NkBufferHandle) override;

			/// @brief Crée une texture (dorsal logiciel).
			/// @copydetails NkIDevice::CreateTexture
			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			/// @brief Détruit une texture (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyTexture
			void DestroyTexture(NkTextureHandle &h) override;
			/// @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::WriteTexture
			bool WriteTexture(NkTextureHandle, const void *, uint32) override;
			/// @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::WriteTextureRegion
			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override;
			/// @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::GenerateMipmaps
			bool GenerateMipmaps(NkTextureHandle, NkFilter) override;

			/// @brief Crée un échantillonneur (dorsal logiciel).
			/// @copydetails NkIDevice::CreateSampler
			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			/// @brief Détruit un échantillonneur (dorsal logiciel).
			/// @copydetails NkIDevice::DestroySampler
			void DestroySampler(NkSamplerHandle &h) override;

			/// @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne)
			///        (dorsal logiciel).
			/// @copydetails NkIDevice::CreateShader
			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			/// @brief Détruit un nuanceur (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyShader
			void DestroyShader(NkShaderHandle &h) override;

			/// @brief Crée un pipeline graphique (dorsal logiciel).
			/// @copydetails NkIDevice::CreateGraphicsPipeline
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			/// @brief Crée un pipeline de calcul (dorsal logiciel).
			/// @copydetails NkIDevice::CreateComputePipeline
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			/// @brief Détruit un pipeline, graphique ou de calcul (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyPipeline
			void DestroyPipeline(NkPipelineHandle &h) override;

			/// @brief Crée une passe de rendu (dorsal logiciel).
			/// @copydetails NkIDevice::CreateRenderPass
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			/// @brief Détruit une passe de rendu (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyRenderPass
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			/// @brief Crée un framebuffer qui relie une passe à des textures réelles (dorsal logiciel).
			/// @copydetails NkIDevice::CreateFramebuffer
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			/// @brief Détruit un framebuffer (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyFramebuffer
			void DestroyFramebuffer(NkFramebufferHandle &h) override;

			/// @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale) (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::GetSwapchainFramebuffer
			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return mSwapchainFB;
			}

			/// @brief Donne la passe de rendu de la chaîne d'échange (dorsal logiciel).
			/// @copydetails NkIDevice::GetSwapchainRenderPass
			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			/// @brief Donne le format couleur de la chaîne d'échange (dorsal logiciel).
			/// @copydetails NkIDevice::GetSwapchainFormat
			NkGPUFormat GetSwapchainFormat() const override {
				return NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
			}

			/// @brief Donne le format de profondeur de la chaîne d'échange (dorsal logiciel).
			/// @copydetails NkIDevice::GetSwapchainDepthFormat
			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			/// @brief Donne la largeur de la chaîne d'échange (dorsal logiciel).
			/// @copydetails NkIDevice::GetSwapchainWidth
			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			/// @brief Donne la hauteur de la chaîne d'échange (dorsal logiciel).
			/// @copydetails NkIDevice::GetSwapchainHeight
			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			/// @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux (dorsal logiciel).
			/// @copydetails NkIDevice::CreateDescriptorSetLayout
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			/// @brief Détruit une disposition de jeu de descripteurs (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyDescriptorSetLayout
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			/// @brief Alloue un jeu de descripteurs d'après une disposition (dorsal logiciel).
			/// @copydetails NkIDevice::AllocateDescriptorSet
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			/// @brief Libère un jeu de descripteurs (dorsal logiciel).
			/// @copydetails NkIDevice::FreeDescriptorSet
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			/// @brief Écrit des ressources dans des jeux de descripteurs (dorsal logiciel).
			/// @copydetails NkIDevice::UpdateDescriptorSets
			void UpdateDescriptorSets(const NkDescriptorWrite *w, uint32 n) override;

			/// @brief Crée un tampon de commandes (dorsal logiciel).
			/// @copydetails NkIDevice::CreateCommandBuffer
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			/// @brief Détruit un tampon de commandes (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyCommandBuffer
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			/// @brief Soumet des tampons de commandes à la file graphique (dorsal logiciel).
			/// @copydetails NkIDevice::Submit
			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			/// @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant)
			///        (dorsal logiciel).
			/// @copydetails NkIDevice::SubmitAndPresent
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			/// @brief Crée une barrière que le CPU peut attendre (dorsal logiciel).
			/// @copydetails NkIDevice::CreateFence
			NkFenceHandle CreateFence(bool signaled) override;
			/// @brief Détruit une barrière (dorsal logiciel).
			/// @copydetails NkIDevice::DestroyFence
			void DestroyFence(NkFenceHandle &h) override;
			/// @brief Attend qu'une barrière soit signalée (dorsal logiciel).
			/// @copydetails NkIDevice::WaitFence
			bool WaitFence(NkFenceHandle f, uint64 to) override;
			/// @brief Dit, sans attendre, si une barrière est signalée (dorsal logiciel).
			/// @copydetails NkIDevice::IsFenceSignaled
			bool IsFenceSignaled(NkFenceHandle f) override;
			/// @brief Remet une barrière à l'état non signalé (dorsal logiciel).
			/// @copydetails NkIDevice::ResetFence
			void ResetFence(NkFenceHandle f) override;

			/// @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			///        rechargements (dorsal logiciel).
			/// @copydetails NkIDevice::WaitIdle
			void WaitIdle() override {
			}

			/// @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de
			///        la chaîne d'échange (dorsal logiciel).
			/// @copydetails NkIDevice::BeginFrame
			bool BeginFrame(NkFrameContext &frame) override;
			/// @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant (dorsal logiciel).
			/// @copydetails NkIDevice::EndFrame
			void EndFrame(NkFrameContext &frame) override;

			/// @brief Donne l'indice de l'image courante dans l'anneau des images en vol (dorsal logiciel).
			/// @copydetails NkIDevice::GetFrameIndex
			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			/// @brief Donne le nombre d'images que le CPU peut préparer d'avance (dorsal logiciel).
			/// @copydetails NkIDevice::GetMaxFramesInFlight
			uint32 GetMaxFramesInFlight() const override {
				return 1;
			}

			/// @brief Donne le numéro global de l'image courante (dorsal logiciel).
			/// @copydetails NkIDevice::GetFrameNumber
			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			/// @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre (dorsal logiciel).
			/// @copydetails NkIDevice::OnResize
			void OnResize(uint32 w, uint32 h) override;

			/// @brief Donne l'objet natif du périphérique (VkDevice, ID3D12Device*...), pour l'interopérabilité (dorsal
			///        logiciel).
			/// @copydetails NkIDevice::GetNativeDevice
			void *GetNativeDevice() const override {
				return nullptr;
			}

			/// @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...) (dorsal logiciel).
			/// @copydetails NkIDevice::GetNativeCommandQueue
			void *GetNativeCommandQueue() const override {
				return nullptr;
			}

			// Accès interne
			/**
			 * @fn GetBuf
			 * @brief Tampon interne d'après son identifiant.
			 * @param id Identifiant (handle.id).
			 * @return Le tampon, ou nullptr.
			 */
			NkSWBuffer *GetBuf(uint64 id);
			/**
			 * @fn GetTex
			 * @brief Texture interne d'après son identifiant.
			 * @param id Identifiant.
			 * @return La texture, ou nullptr.
			 */
			NkSWTexture *GetTex(uint64 id);
			/**
			 * @fn GetSamp
			 * @brief Échantillonneur interne d'après son identifiant.
			 * @param id Identifiant.
			 * @return L'échantillonneur, ou nullptr.
			 */
			NkSWSampler *GetSamp(uint64 id);
			/**
			 * @fn GetShader
			 * @brief Nuanceur interne d'après son identifiant.
			 * @param id Identifiant.
			 * @return Le nuanceur, ou nullptr.
			 */
			NkSWShader *GetShader(uint64 id);
			/**
			 * @fn GetPipe
			 * @brief Pipeline interne d'après son identifiant.
			 * @param id Identifiant.
			 * @return Le pipeline, ou nullptr.
			 */
			NkSWPipeline *GetPipe(uint64 id);
			/**
			 * @fn GetDescSet
			 * @brief Jeu de descripteurs interne d'après son identifiant.
			 * @param id Identifiant.
			 * @return Le jeu, ou nullptr.
			 */
			NkSWDescSet *GetDescSet(uint64 id);
			/**
			 * @fn GetFBO
			 * @brief Framebuffer interne d'après son identifiant.
			 * @param id Identifiant.
			 * @return Le framebuffer, ou nullptr.
			 */
			NkSWFramebuffer *GetFBO(uint64 id);
			/**
			 * @fn GetRP
			 * @brief Passe de rendu interne d'après son identifiant (lue pour le choix effacer ou garder).
			 * @param id Identifiant.
			 * @return La passe, ou nullptr.
			 */
			NkSWRenderPass *GetRP(uint64 id); // pour respecter le loadOp (clear vs load)

			/**
			 * @fn Present
			 * @brief Présente l'image : le rappel presentCallback s'il est fourni, sinon copie vers la surface native.
			 */
			void Present();
			/**
			 * @fn BackbufferPixels
			 * @brief Pixels de l'image à présenter, en lecture.
			 * @return L'image résolue si le suréchantillonnage (NK_SW_SSAA) est actif, sinon le niveau 0 de la couleur
			 *         de la chaîne d'échange ; nullptr si elle manque.
			 */
			const uint8 *BackbufferPixels() const;
			/**
			 * @fn BackbufferSize
			 * @brief Taille de l'image à présenter.
			 * @return Un pointeur d'octets (type surprenant pour une taille).
			 * @note Déclarée mais sans corps : un appel ne se lie pas. Utiliser BackbufferWidth et BackbufferHeight.
			 */
			const uint8 *BackbufferSize() const;

			/**
			 * @fn BackbufferWidth
			 * @brief Largeur de l'image du périphérique.
			 * @return La largeur en pixels.
			 */
			uint32 BackbufferWidth() const {
				return mWidth;
			}

			/**
			 * @fn BackbufferHeight
			 * @brief Hauteur de l'image du périphérique.
			 * @return La hauteur en pixels.
			 */
			uint32 BackbufferHeight() const {
				return mHeight;
			}

			/**
			 * @fn SetHarmonyNativeWindow
			 * @brief HarmonyOS : reçoit la fenêtre native du XComponent (appelé à la création de la surface) ;
			 *        sans effet ailleurs.
			 * @param ohNativeWindow Pointeur OHNativeWindow.
			 */
			void SetHarmonyNativeWindow(void *ohNativeWindow);

			/**
			 * @fn SetRtCamera
			 * @brief Lancer de rayons logiciel (NK_SW_RT=1) : donne la caméra qui sert à remonter la géométrie des
			 *        tracés vers le monde.
			 * @param view Matrice de vue.
			 * @param proj Matrice de projection.
			 */
			void SetRtCamera(const math::NkMat4f &view, const math::NkMat4f &proj);

			/**
			 * @fn RtCollecting
			 * @brief Dit si les tracés sont collectés pour le lancer de rayons.
			 * @return Vrai si NK_SW_RT=1 et une caméra est donnée.
			 */
			bool RtCollecting() const {
				return mRtMode && mRtHasCamera;
			}

			/**
			 * @fn RtAddTriangle
			 * @brief Ajoute à la scène du lancer de rayons un triangle donné en coordonnées de découpe, ramené au
			 * monde.
			 * @param a Premier sommet.
			 * @param b Deuxième sommet.
			 * @param c Troisième sommet.
			 */
			void RtAddTriangle(const NkVertexSoftware &a, const NkVertexSoftware &b, const NkVertexSoftware &c);

			/// @brief Multi-descriptor-set : sets courants pendant le replay (NKRenderer bind set 0/1/2).
			static constexpr uint32 kMaxCurSets = 4;

			/**
			 * @fn SwSetCurDescSet
			 * @brief Rejeu : lie un jeu de descripteurs à un indice (ignoré au-delà de kMaxCurSets) et change la
			 *        génération des liaisons.
			 * @param i  Indice du jeu.
			 * @param id Identifiant du jeu.
			 */
			void SwSetCurDescSet(uint32 i, uint64 id) {
				if (i < kMaxCurSets) {
					mCurDescSets[i] = id;
					++mBindGen;
				}
			}

			/**
			 * @fn SwCurDescSets
			 * @brief Jeux de descripteurs liés pendant le rejeu.
			 * @return Un tableau de kMaxCurSets identifiants (0 : aucun).
			 */
			const uint64 *SwCurDescSets() const {
				return mCurDescSets;
			}

			/**
			 * @fn SwResetCurDescSets
			 * @brief Rejeu : délie les jeux, vide les constantes poussées, remet la fenêtre d'affichage pleine.
			 */
			void SwResetCurDescSets() {
				for (uint32 i = 0; i < kMaxCurSets; ++i)
					mCurDescSets[i] = 0;
				mCurPush.Clear();
				mCurViewport = NkViewport{};
				mCurViewport.width = 0.f;
				++mBindGen;
			}

			// Génération des bindings : incrémentée à chaque changement de descriptor set. Constante
			// pendant la rasterisation multi-thread d'un draw → sert de clé à un cache thread_local
			// de résolution (set,binding)->ptr (évite d'itérer/balayer les sets PAR PIXEL).
			/**
			 * @fn SwBindGen
			 * @brief Génération des liaisons, qui change à chaque changement de jeu de descripteurs.
			 * @return La génération ; constante pendant la rastérisation d'un tracé.
			 */
			uint64 SwBindGen() const {
				return mBindGen;
			}

			/**
			 * @fn SwSetViewport
			 * @brief Rejeu : fixe la fenêtre d'affichage ; une largeur nulle veut dire toute la cible.
			 * @param v Fenêtre d'affichage.
			 */
			void SwSetViewport(const NkViewport &v) {
				mCurViewport = v;
			}

			/**
			 * @fn SwCurViewport
			 * @brief Fenêtre d'affichage du rejeu.
			 * @return Une référence vers elle.
			 */
			const NkViewport &SwCurViewport() const {
				return mCurViewport;
			}

			/**
			 * @fn SwSetPushConstants
			 * @brief Rejeu : garde une copie des constantes poussées.
			 * @param d Octets (peut être nul).
			 * @param n Nombre d'octets.
			 */
			void SwSetPushConstants(const uint8 *d, uint32 n) {
				mCurPush.Resize(n);
				if (d && n)
					std::memcpy(mCurPush.Data(), d, n);
			}

			/**
			 * @fn SwPushData
			 * @brief Constantes poussées du rejeu.
			 * @return Leurs octets, ou nullptr s'il n'y en a pas.
			 */
			const uint8 *SwPushData() const {
				return mCurPush.Empty() ? nullptr : mCurPush.Data();
			}

			/**
			 * @fn SwGetUBOBytes
			 * @brief Octets du tampon uniforme lié en (set, binding) ; à défaut, au même binding d'un autre jeu lié.
			 * @param set     Indice du jeu.
			 * @param binding Numéro de liaison.
			 * @return Les octets, ou nullptr. Un petit cache par fil, indexé par SwBindGen, évite de chercher à chaque
			 *         pixel.
			 */
			const uint8 *SwGetUBOBytes(uint32 set, uint32 binding);
			/**
			 * @fn SwGetTexAt
			 * @brief Texture liée en (set, binding) ; à défaut, au même binding d'un autre jeu lié.
			 * @param set     Indice du jeu.
			 * @param binding Numéro de liaison.
			 * @return La texture, ou nullptr (même cache par fil que SwGetUBOBytes).
			 */
			const NkSWTexture *SwGetTexAt(uint32 set, uint32 binding);
			/**
			 * @fn SwFindUBOInSet
			 * @brief Octets du tampon uniforme (simple ou dynamique) lié en (set, binding), dans ce seul jeu.
			 * @param set     Indice du jeu.
			 * @param binding Numéro de liaison.
			 * @return Les octets, ou nullptr.
			 */
			const uint8 *SwFindUBOInSet(uint32 set, uint32 binding); // helper : un seul set slot
			/**
			 * @fn SwFindTexInSet
			 * @brief Texture échantillonnée liée en (set, binding), dans ce seul jeu.
			 * @param set     Indice du jeu.
			 * @param binding Numéro de liaison.
			 * @return La texture, ou nullptr.
			 */
			const NkSWTexture *SwFindTexInSet(uint32 set, uint32 binding);

			/**
			 * @fn SwSetCurStride
			 * @brief Rejeu : fixe le pas des sommets.
			 * @param s Pas en octets.
			 */
			void SwSetCurStride(uint32 s) {
				mCurStride = s;
			}

			/**
			 * @fn SwCurStride
			 * @brief Pas des sommets du rejeu.
			 * @return Le pas en octets.
			 */
			uint32 SwCurStride() const {
				return mCurStride;
			}

			/**
			 * @fn SwSetCurInstance
			 * @brief Rejeu : fixe l'indice d'instance courant (gl_InstanceID), lu par les nuanceurs instanciés.
			 * @param i Indice (0 pour un tracé non instancié).
			 */
			void SwSetCurInstance(uint32 i) {
				mCurInstance = i;
			}

			/**
			 * @fn SwCurInstance
			 * @brief Indice d'instance du rejeu.
			 * @return L'indice.
			 */
			uint32 SwCurInstance() const {
				return mCurInstance;
			}

		private:
			void CreateSwapchainObjects();
			void ResolveFramebuffer(); // v4 Phase 2 : downsample SSAA hi-res → mResolveBuf (taille fenêtre)
			void RtRenderInto(uint8 *buf, int w, int h, bool bgra); // v4 Phase 4 : rend la scène BPR

			uint64 NextId() {
				return ++mNextId;
			}

			NkAtomic<uint64> mNextId{0};

			NkUnorderedMap<uint64, NkSWBuffer> mBuffers;
			NkUnorderedMap<uint64, NkSWTexture> mTextures;
			NkUnorderedMap<uint64, NkSWSampler> mSamplers;
			NkUnorderedMap<uint64, NkSWShader> mShaders;
			NkUnorderedMap<uint64, NkSWPipeline> mPipelines;
			NkUnorderedMap<uint64, NkSWRenderPass> mRenderPasses;
			NkUnorderedMap<uint64, NkSWFramebuffer> mFramebuffers;
			NkUnorderedMap<uint64, NkSWDescSetLayout> mDescLayouts;
			NkUnorderedMap<uint64, NkSWDescSet> mDescSets;
			NkUnorderedMap<uint64, NkSWFence> mFences;

			NkFramebufferHandle mSwapchainFB;
			NkRenderPassHandle mSwapchainRP;

			mutable threading::NkMutex mMutex;
			NkDeviceInitInfo mInit{};
			NkDeviceCaps mCaps{};
			bool mIsValid = false;
			uint32 mWidth = 0, mHeight = 0;
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			uint32 mThreadCount = 0;
			bool mUseSse = true;
			// v4 Phase 2 : super-sampling anti-aliasing (opt-in via NK_SW_SSAA=1..4, défaut 1 = off).
			// Le swapchain est rendu à (mWidth*mSSAA)×(mHeight*mSSAA) puis résolu (box downsample)
			// vers mResolveBuf (taille fenêtre) au Present → chemins de présentation inchangés.
			uint32 mSSAA = 1;
			NkVector<uint8> mResolveBuf;
			// v4 Phase 4 : mode ray-tracing BPR live (NK_SW_RT=1), chaque Present ray-trace.
			bool mRtMode = false;
			uint32 mRtScale = 4;	   // rendu RT à 1/scale de la résolution, puis upscale
			NkVector<uint8> mRtLowBuf; // buffer basse résolution du ray-tracer
			// BPR : caméra fournie par l'app + géométrie collectée des draws (en monde).
			bool mRtHasCamera = false;
			math::NkMat4f mRtView, mRtProj, mRtInvVP;
			NkVector<swtrace::NkTri> mRtScene;
			uint64 mCurDescSets[kMaxCurSets]{}; // sets liés courants (replay)
			uint64 mBindGen = 1;				// génération bindings (cache résolution)
			NkViewport mCurViewport{};			// viewport courant (width=0 => plein RT)
			uint32 mCurStride = 0;				// stride vertex du draw courant
			uint32 mCurInstance = 0;			// index d'instance courant (gl_InstanceID)
			NkVector<uint8> mCurPush;			// blob push constants courant (replay)

			NkSoftwareContextData mData;
			bool InitNativePresenter(const NkSurfaceDesc &surf);
			void ShutdownNativePresenter();
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKSOFTWAREDEVICE_H__
