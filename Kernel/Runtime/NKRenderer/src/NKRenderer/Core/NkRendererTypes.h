/**
 * @file NkRendererTypes.h
 * @brief Les types de base du renderer : poignées de haut niveau au-dessus du RHI, disposition des sommets et
 *        énumérations communes.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Types fondamentaux du module renderer.
 *
 *          Conventions :
 *            - namespace nkentseu::renderer  (pas nkentseu:: directement)
 *            - handles RHI (NKRHI)  : nkentseu::NkBufferHandle, NkTextureHandle, ...
 *            - handles renderer     : nkentseu::renderer::NkTexHandle, NkMeshHandle, ...
 *              -> Wrappers haut-niveau au-dessus du RHI : ajoutent reference-counting,
 *                 nommage, cycle de vie unifie (la TextureLibrary mappe NkTexHandle
 *                 vers NkTextureHandle interne).
 *
 *          Layout vertex :
 *            - NkVertex2D / NkVertex3D / NkVertexSkinned / NkVertexParticle / NkVertexDebug
 *            - tous packs dans des structs POD avec offsets stables (pas d'union)
 *
 *          Layout GPU (UBO/SSBO) :
 *            - structs alignes 16 octets (std140 / std430 / DX12-compatible)
 *            - prefixe "NkXxxGPU" pour les structs miroirs GPU
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERERTYPES_H__
#define __NKENTSEU_NKRENDERER_NKRENDERERTYPES_H__
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include <cmath> // logf / powf : conversion kelvins -> RVB des lumieres
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {

		using namespace math;

		// =====================================================================
		// SECTION A : Handles renderer (haut niveau)
		// =====================================================================
		/// @brief Poignée typée sur une ressource du moteur : un identifiant que le type distingue.
		template <typename Tag> struct NkRenderHandle {
				uint64 id = 0; ///< Identifiant, zéro pour « aucune ressource ».

				/// @brief Dit si la poignée désigne une ressource.
				/// @return Vrai si l'identifiant n'est pas nul.
				constexpr bool IsValid() const noexcept {
					return id != 0;
				}

				/// @brief Compare deux poignées.
				/// @param o L'autre poignée.
				/// @return Vrai si elles désignent la même ressource.
				constexpr bool operator==(const NkRenderHandle &o) const noexcept {
					return id == o.id;
				}

				/// @brief Compare deux poignées.
				/// @param o L'autre poignée.
				/// @return Vrai si elles désignent des ressources différentes.
				constexpr bool operator!=(const NkRenderHandle &o) const noexcept {
					return id != o.id;
				}

				/// @brief La poignée vide.
				/// @return Une poignée qui ne désigne rien.
				static constexpr NkRenderHandle Null() noexcept {
					return {0};
				}
		};

		/// @brief Étiquette des poignées de texture.
		struct NkTagRTexture {};

		/// @brief Étiquette des poignées de maillage.
		struct NkTagRMesh {};

		/// @brief Étiquette des poignées de shader.
		struct NkTagRShader {};

		/// @brief Étiquette des poignées de matériau.
		struct NkTagRMaterial {};

		/// @brief Étiquette des poignées d'instance de matériau.
		struct NkTagRMatInst {};

		/// @brief Étiquette des poignées de police.
		struct NkTagRFont {};

		/// @brief Étiquette des poignées de cible de rendu.
		struct NkTagRTarget {};

		struct NkTagREnvMap {}; ///< env cubemap (HDR -> radiance)

		struct NkTagRIBL {}; ///< jeu prefiltre (irradiance + specular + BRDF)

		/// @brief Étiquette des poignées de squelette.
		struct NkTagRSkeleton {};

		/// @brief Étiquette des poignées de clip d'animation.
		struct NkTagRAnimClip {};

		/// @brief Poignée de texture.
		using NkTexHandle = NkRenderHandle<NkTagRTexture>;
		/// @brief Poignée de maillage.
		using NkMeshHandle = NkRenderHandle<NkTagRMesh>;
		/// @brief Poignée de shader.
		using NkShaderHandle = NkRenderHandle<NkTagRShader>;
		/// @brief Poignée de matériau.
		using NkMatHandle = NkRenderHandle<NkTagRMaterial>;
		/// @brief Poignée d'instance de matériau.
		using NkMatInstHandle = NkRenderHandle<NkTagRMatInst>;
		/// @brief Poignée de police.
		using NkFontHandle = NkRenderHandle<NkTagRFont>;
		/// @brief Poignée de cible de rendu.
		using NkTargetHandle = NkRenderHandle<NkTagRTarget>;
		/// @brief Poignée de carte d'environnement.
		using NkEnvMapHandle = NkRenderHandle<NkTagREnvMap>;
		/// @brief Poignée d'éclairage par image.
		using NkIBLHandle = NkRenderHandle<NkTagRIBL>;
		/// @brief Poignée de squelette.
		using NkSkeletonHandle = NkRenderHandle<NkTagRSkeleton>;
		/// @brief Poignée de clip d'animation.
		using NkAnimClipHandle = NkRenderHandle<NkTagRAnimClip>;

		// =====================================================================
		// SECTION B : Blend / Render queue
		// =====================================================================
		/// @brief Façon de mélanger un objet avec ce qui est déjà dessiné.
		enum class NkBlendMode : uint8 {
			NK_BlendMode_Opaque = 0, ///< Sans mélange : l'objet cache ce qui est derrière.
			NK_BlendMode_Alpha = 1,	   ///< src.a * src + (1-src.a) * dst
			NK_BlendMode_Additive = 2, ///< src + dst
			NK_BlendMode_Multiply = 3, ///< src * dst
			NK_BlendMode_Premult = 4,  ///< src + (1-src.a) * dst
			NK_BlendMode_Screen = 5,   ///< 1 - (1-src) * (1-dst)
		};

		/// @brief Render queue : controle le tri et l'ordre de submission.
		/// Utilise par Render3D (tri opaque/transparent), Materials (template),
		/// Culling (filtrage), VFX (overlay).
		enum class NkRenderQueue : uint8 {
			NK_RenderQueue_Background = 0,	  ///< ciel et environnement (premier)
			NK_RenderQueue_Opaque = 100,	  ///< opaques physiques (de l'avant vers l'arrière)
			NK_RenderQueue_Alpha_Test = 150,  ///< découpe par alpha, feuillage
			NK_RenderQueue_Transparent = 200, ///< verre et particules (de l'arrière vers l'avant)
			NK_RenderQueue_Overlay = 250,	  ///< interface et mise au point (dernier)
		};

		/// @brief ViewMode : debug renderer (consomme par NkRender3D & overlay).
		enum class NkViewMode : uint8 {
			NK_ViewMode_Solid = 0, ///< Rendu plein habituel.
			NK_ViewMode_Wireframe, ///< Fil de fer.
			NK_ViewMode_Normals, ///< Normales en couleurs.
			NK_ViewMode_UV, ///< Coordonnées de texture en couleurs.
			NK_ViewMode_Depth, ///< Profondeur.
			NK_ViewMode_AO, ///< Occlusion ambiante seule.
			NK_ViewMode_Unlit, ///< Couleur sans éclairage.
		};

		// =====================================================================
		// SECTION C : Vertex layouts
		// =====================================================================
		/// @brief Sommet 2D.
		struct NkVertex2D {
				NkVec2f pos; ///< Position.
				NkVec2f uv; ///< Coordonnées de texture.
				uint32 color; ///< RGBA8 packed
		};

		static_assert(sizeof(NkVertex2D) == 20, "NkVertex2D layout");

		/// @brief Sommet 3D.
		struct NkVertex3D {
				NkVec3f pos; ///< Position.
				NkVec3f normal; ///< Normale.
				NkVec3f tangent; ///< .w (signe bitangent) en vec4 si besoin
				NkVec2f uv; ///< Coordonnées de texture.
				NkVec2f uv2; ///< Second jeu de coordonnées de texture.
				uint32 color; ///< Couleur, sur 32 bits.
		};

		/// @brief Skinning GPU : 4 influences par vertex. Les indices de bones sont
		/// stockes en float32 (et non uint8) pour rester PORTABLE sur tous les
		/// backends : le format vertex entier x4 (RGBA8_UINT / RGBA16_UINT /
		/// RGBA32_UINT) n'est pas mappe par DX11 (et partiellement ailleurs),
		/// alors que RGBA32_FLOAT l'est partout. Le shader skin lit aBoneIdx en
		/// vec4 et indexe bones[int(aBoneIdx.x + 0.5)]. Stride = 56 + 16 + 16 = 88.
		struct NkVertexSkinned : NkVertex3D {
				float32 boneIdx[4] = {0.f, 0.f, 0.f, 0.f}; ///< Indices des quatre os qui déforment le sommet.
				float32 boneWeight[4] = {1.f, 0.f, 0.f, 0.f}; ///< Poids des quatre os.
		};

		/// @brief Sommet des tracés de mise au point.
		struct NkVertexDebug {
				NkVec3f pos; ///< Position.
				uint32 color; ///< Couleur.
		};

		/// @brief Sommet de particule.
		struct NkVertexParticle {
				NkVec3f pos; ///< Position.
				NkVec2f uv; ///< Coordonnées de texture.
				uint32 color; ///< Couleur.
				float32 size; ///< Taille de la particule.
				float32 rotation; ///< Rotation, en radians.
		};

		/// @brief Enregistrement PAR PARTICULE (2026-09-04) : le quad est expanse sur le GPU
		/// par instanciation (le coin vient d'un tampon statique de six sommets), le
		/// CPU n'ecrit plus six NkVertexParticle de 32 o mais UN enregistrement de 24 o.
		/// Ordre des champs = ordre des attributs du binding par instance de
		/// NkVFXSystem (POSITION 0, TEXCOORD1 12, COLOR 16, TEXCOORD2 20).
		struct NkParticleInstance {
				NkVec3f pos;	  ///< 0  : centre monde
				float32 size;	  ///< 12 : cote du billboard (m)
				uint32 color;	  ///< 16 : RGBA8
				float32 rotation; ///< 20 : radians
		};

		static_assert(sizeof(NkParticleInstance) == 24, "NkParticleInstance : 24 octets, le layout du VFX en depend");

		// =====================================================================
		// SECTION D : Geometrie (AABB, sphere, plan, frustum)
		// =====================================================================
		/// @brief Boîte englobante alignée sur les axes, vide par défaut.
		struct NkAABB {
				NkVec3f min = {1e30f, 1e30f, 1e30f}; ///< Coin minimal.
				NkVec3f max = {-1e30f, -1e30f, -1e30f}; ///< Coin maximal.

				/// @brief Le centre de la boîte.
				/// @return Le point milieu.
				constexpr NkVec3f Center() const noexcept {
					return {(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f, (min.z + max.z) * 0.5f};
				}

				/// @brief Les demi-dimensions de la boîte.
				/// @return La moitié de la taille sur chaque axe.
				constexpr NkVec3f Extents() const noexcept {
					return {(max.x - min.x) * 0.5f, (max.y - min.y) * 0.5f, (max.z - min.z) * 0.5f};
				}

				/// @brief Les dimensions de la boîte.
				/// @return La taille sur chaque axe.
				constexpr NkVec3f Size() const noexcept {
					return {(max.x - min.x), (max.y - min.y), (max.z - min.z)};
				}

				/// @brief Agrandit la boîte pour contenir un point.
				/// @param p Le point.
				void Expand(NkVec3f p) noexcept {
					if (p.x < min.x)
						min.x = p.x;
					if (p.y < min.y)
						min.y = p.y;
					if (p.z < min.z)
						min.z = p.z;
					if (p.x > max.x)
						max.x = p.x;
					if (p.y > max.y)
						max.y = p.y;
					if (p.z > max.z)
						max.z = p.z;
				}

				/// @brief Agrandit la boîte pour contenir une autre.
				/// @param o L'autre boîte.
				void Merge(const NkAABB &o) noexcept {
					Expand(o.min);
					Expand(o.max);
				}

				/// @brief Dit si un point est dans la boîte.
				/// @param p Le point.
				/// @return Vrai s'il est dedans.
				bool Contains(NkVec3f p) const noexcept {
					return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y && p.z >= min.z && p.z <= max.z;
				}

				/// @brief Transforme l'AABB par une matrice 4x4 et recalcule un AABB englobant.
				/// Utile pour culling apres world-matrix.
				NkAABB Transformed(const NkMat4f &m) const noexcept {
					NkAABB out = NkAABB::Empty();
					NkVec3f c = Center();
					NkVec3f e = Extents();
					// 8 coins -> on prend min/max apres transform
					for (int i = 0; i < 8; i++) {
						NkVec3f corner = {c.x + ((i & 1) ? e.x : -e.x), c.y + ((i & 2) ? e.y : -e.y),
										  c.z + ((i & 4) ? e.z : -e.z)};
						NkVec4f t = m * NkVec4f{corner.x, corner.y, corner.z, 1.f};
						out.Expand({t.x, t.y, t.z});
					}
					return out;
				}

				/// @brief La boîte vide.
				/// @return Une boîte que tout point agrandit.
				static constexpr NkAABB Empty() noexcept {
					return {{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
				}

				/// @brief La boîte unité.
				/// @return Un cube de côté un.
				static constexpr NkAABB Unit() noexcept {
					return {{-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}};
				}
		};

		/// @brief Sphère.
		struct NkSphere {
				NkVec3f center = {0, 0, 0}; ///< Centre.
				float32 radius = 0.f; ///< Rayon.
		};

		/// @brief Plan.
		struct NkPlane {
				NkVec3f normal = {0, 1, 0}; ///< Normale du plan.
				float32 d = 0.f; ///< d = -dot(normal, pointOnPlane)

				/// @brief Distance signee du point au plan
				constexpr float32 Distance(NkVec3f p) const noexcept {
					return normal.x * p.x + normal.y * p.y + normal.z * p.z + d;
				}

				/// @brief Normalise le plan (a appliquer apres extraction depuis viewProj)
				void Normalize() noexcept {
					float32 inv = 1.f / sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
					normal.x *= inv;
					normal.y *= inv;
					normal.z *= inv;
					d *= inv;
				}
		};

		/**
		 * @brief 6 plans (left, right, bottom, top, near, far)
		 *
		 * Plan = NkVec4f { normal.xyz, d }, point inside iff dot(n,p)+d >= 0.
		 * Layout NkVec4f par plan = compatible upload UBO/SSBO direct (shader culling).
		 */
		struct NkFrustum {
				NkVec4f planes[6]; ///< Les six plans du champ de vue.

				/// @brief Extraction Gribb-Hartmann depuis matrice viewProj.
				static inline NkFrustum FromViewProj(const NkMat4f &m) noexcept {
					NkFrustum f;
					f.planes[0] = {m[0][3] + m[0][0], m[1][3] + m[1][0], m[2][3] + m[2][0], m[3][3] + m[3][0]}; // L
					f.planes[1] = {m[0][3] - m[0][0], m[1][3] - m[1][0], m[2][3] - m[2][0], m[3][3] - m[3][0]}; // R
					f.planes[2] = {m[0][3] + m[0][1], m[1][3] + m[1][1], m[2][3] + m[2][1], m[3][3] + m[3][1]}; // B
					f.planes[3] = {m[0][3] - m[0][1], m[1][3] - m[1][1], m[2][3] - m[2][1], m[3][3] - m[3][1]}; // T
					f.planes[4] = {m[0][3] + m[0][2], m[1][3] + m[1][2], m[2][3] + m[2][2], m[3][3] + m[3][2]}; // N
					f.planes[5] = {m[0][3] - m[0][2], m[1][3] - m[1][2], m[2][3] - m[2][2], m[3][3] - m[3][2]}; // F
					for (int i = 0; i < 6; ++i) {
						float32 len = sqrtf(f.planes[i].x * f.planes[i].x + f.planes[i].y * f.planes[i].y +
											f.planes[i].z * f.planes[i].z);
						if (len > 1e-7f) {
							f.planes[i].x /= len;
							f.planes[i].y /= len;
							f.planes[i].z /= len;
							f.planes[i].w /= len;
						}
					}
					return f;
				}

				/// @brief Test AABB (avec p-vertex, evite faux negatifs)
				inline bool TestAABB(const NkAABB &b) const noexcept {
					for (int i = 0; i < 6; ++i) {
						const NkVec4f &p = planes[i];
						NkVec3f pv = {p.x >= 0.f ? b.max.x : b.min.x, p.y >= 0.f ? b.max.y : b.min.y,
									  p.z >= 0.f ? b.max.z : b.min.z};
						if (p.x * pv.x + p.y * pv.y + p.z * pv.z + p.w < 0.f)
							return false;
					}
					return true;
				}

				/// @brief Teste une sphère contre le champ de vue.
				/// @param c Centre.
				/// @param r Rayon.
				/// @return Faux si la sphère est entièrement dehors.
				inline bool TestSphere(NkVec3f c, float32 r) const noexcept {
					for (int i = 0; i < 6; ++i) {
						const NkVec4f &p = planes[i];
						if (p.x * c.x + p.y * c.y + p.z * c.z + p.w < -r)
							return false;
					}
					return true;
				}

				/// @brief Teste un point contre le champ de vue.
				/// @param pt Le point.
				/// @return Vrai s'il est dedans.
				inline bool TestPoint(NkVec3f pt) const noexcept {
					for (int i = 0; i < 6; ++i) {
						const NkVec4f &p = planes[i];
						if (p.x * pt.x + p.y * pt.y + p.z * pt.z + p.w < 0.f)
							return false;
					}
					return true;
				}
		};

		// =====================================================================
		// SECTION E : Lumieres (CPU-side)
		// =====================================================================
		/// @brief Type de lampe.
		enum class NkLightType : uint8 {
			NK_LightType_Directional = 0, ///< Lampe directionnelle, comme le soleil.
			NK_LightType_Point = 1, ///< Lampe ponctuelle.
			NK_LightType_Spot = 2, ///< Projecteur en cône.
			NK_LightType_Area = 3, ///< Lampe surfacique rectangulaire.
		};

		/// @brief La description d'une lampe, côté processeur.
		struct NkLightDesc {
				NkLightType type = NkLightType::NK_LightType_Directional; ///< Type de la lampe.
				NkVec3f direction = {0, -1, 0}; ///< Direction d'émission.
				NkVec3f position = {0, 0, 0}; ///< Position.
				NkVec3f color = {1, 1, 1}; ///< Couleur.
				float32 intensity = 1.f; ///< Intensité.
				float32 range = 10.f; ///< Portée.
				float32 innerAngle = 25.f; ///< degres (cone interieur : full bright)
				float32 outerAngle = 35.f; ///< degres (cone exterieur : fade to 0)
				float32 areaWidth = 1.f; ///< Largeur du panneau d'une lampe surfacique.
				float32 areaHeight = 1.f; ///< Hauteur du panneau d'une lampe surfacique.
				// ── Loi d'attenuation (2026-08-09, decision de Rihen) ─────────
				/// @brief 0 = HERITEE : (1 - d/portee)^2. Non physique, changer la
				///       portee change la luminosite PARTOUT : mais c'est ce que
				///       toutes les scenes existantes ont regle a l'oeil.
				///   1 = PHYSIQUE : 1/d^2 fenetre (UE/Blender). La luminosite a
				///       une distance donnee ne depend PAS de la portee ; la
				///       portee ne fait que couper. C'est ce qui rend une unite
				///       d'intensite utilisable et comparable a Blender.
				/// Au choix PAR LUMIERE, comme Unreal. DEFAUT = PHYSIQUE depuis le
				/// 10 aout (decision de Rihen) : c'est la loi correcte, l'heritee
				/// ne reste que pour relire les scenes reglees a l'oeil avant elle.
				/// 2 = LUMINAIRE : un emissif dans la grille seulement. Les trois : NkLightLaw.h, lu par l'image et le
				///   rebond.
				int32 attenuationMode = 1;
				// ── TAILLE DE LA SOURCE (14/10/2026, etude RENDU T31) ─────────
				// Le reflet d'une lampe sur une surface lisse a la largeur de la
				// lampe : sans taille, le lobe GGX exact d'un miroir tend vers un
				// point infini. Le nuanceur elargit le lobe de alpha'^2 = alpha^2
				// + (tan/2)^2, tan = rayon angulaire de la source (NkBRDF.glsli) ;
				// pour un miroir, le centre du reflet vaut alors F x la radiance
				// de l'ampoule. Aucun effet sur le diffus.
				//   sourceRadius     : rayon de l'emetteur en metres (ponctuelle,
				//                      projecteur). 0,05 m = une ampoule.
				//   sunAngularRadius : rayon angulaire en RADIANS (directionnelle).
				//                      0,00465 = le soleil vu de la Terre (0,27 deg).
				// La surfacique n'en a pas besoin : son panneau a deja ses
				// dimensions (areaWidth, areaHeight).
				float32 sourceRadius = 0.05f; ///< Rayon physique de la source, qui adoucit les ombres.
				/// @brief Rayon angulaire du soleil, en radians, pour une directionnelle.
				float32 sunAngularRadius = 0.00465f;
				// ── Profondeur d'ombre LINEAIRE (omni, option : 2026-08-10) ───
				/// @brief false = profondeur projetee des 6 faces (historique). true =
				/// l'atlas recoit dist(fragment,lumiere)/portee (LearnOpenGL
				/// « point shadows ») : biais constant sur toute la portee, plus
				/// d'artefacts dependant de la non-linearite projective. Transport
				/// vers le shader par le SIGNE de lightPosOrDir.w (w<0 = lineaire,
				/// |w| = portee) : aucun changement de layout UBO.
				bool pointShadowLinear = false;
				// ── Temperature de couleur et exposition (2026-08) ────────────
				/// @brief Deux reglages qu'attend tout eclairagiste, et qui manquaient :
				///   temperatureK : blanc de reference en kelvins (1000..12000).
				///                  0 = DESACTIVE, la couleur est prise telle quelle.
				///   exposure     : diaphragme en STOPS -- chaque unite double ou
				///                  divise l'energie. 0 = neutre.
				/// Ils s'appliquent A LA COULEUR au moment de la soumission (cote
				/// CPU) : aucun shader, aucun UBO et aucune taille de structure GPU
				/// ne changent, donc rien de ce qui existe ne peut casser. Les
				/// valeurs par defaut sont exactement l'ancien comportement.
				float32 temperatureK = 0.f;
				float32 exposure = 0.f; ///< Correction d'exposition propre à la lampe.
				/// @brief Phase E.6 : cookie texture (gobo), projection 2D dans le repere
				/// local de la lumiere. Surtout utile pour spotlights : motif fenetre,
				/// faisceau anime, lampe-torche pattern. Index dans l'atlas cookies 3D
				/// de NkRender3D (8 slots max). -1 = pas de cookie.
				int32 cookieIdx = -1;
				bool castShadow = true; ///< Vrai si la lampe projette des ombres.
				/// @brief NkVSM v1 (2026-05-23) : si false, le shadow de cette light est
				/// RE-RENDERE chaque frame (default, safe). Si true, l'engine cache
				/// le shadow tile entre frames tant que la light + ses casters ne
				/// bougent pas (gain perf important pour scenes statiques).
				/// Note : ne pas activer si des casters dans le frustum de la light
				/// bougent : leurs ombres seraient figees a leur ancienne position.
				/// Le runtime detecte les changements de pos/dir/range cote light
				/// automatiquement, mais pas les changements de transform objet.
				bool shadowStatic = false;
		};

		/// @brief COULEUR EFFECTIVE d'une lumiere : sa couleur, teintee par sa temperature
		/// puis pesee par son exposition. Une seule fonction pour que tous les
		/// chemins de rendu obtiennent le meme resultat, et un calcul CPU pour ne
		/// toucher ni les shaders ni les structures GPU.
		///
		/// La conversion kelvins -> RVB suit l'approximation de Tanner Helland
		/// (planckienne, bonne de 1000 a 12000 K) ; l'exposition est un facteur
		/// 2^stops, comme un diaphragme.
		inline NkVec3f NkLightEffectiveColor(const NkLightDesc &d) {
			NkVec3f c = d.color;
			if (d.temperatureK > 0.f) {
				float32 k = d.temperatureK;
				k = k < 1000.f ? 1000.f : (k > 40000.f ? 40000.f : k);
				const float32 t = k / 100.f;
				float32 r, g, b;
				if (t <= 66.f) {
					r = 255.f;
					g = 99.4708025861f * logf(t) - 161.1195681661f;
					b = (t <= 19.f) ? 0.f : (138.5177312231f * logf(t - 10.f) - 305.0447927307f);
				} else {
					r = 329.698727446f * powf(t - 60.f, -0.1332047592f);
					g = 288.1221695283f * powf(t - 60.f, -0.0755148492f);
					b = 255.f;
				}
				auto sat = [](float32 v) {
					// Borne entre 0 et 255.
					return v < 0.f ? 0.f : (v > 255.f ? 255.f : v);
				};
				c.x *= sat(r) / 255.f;
				c.y *= sat(g) / 255.f;
				c.z *= sat(b) / 255.f;
			}
			if (d.exposure != 0.f) {
				const float32 f = powf(2.f, d.exposure);
				c.x *= f;
				c.y *= f;
				c.z *= f;
			}
			return c;
		}

		// ── Shadow caster 2D (Phase E.5) ─────────────────────────────────────
		/// @brief Occluder qui bloque la lumiere. Pour la simplicite on ne supporte que
		/// des cercles : suffisant pour la plupart des sprites et formes
		/// organiques, et le test ray-circle est compact dans le shader.
		/// Pour des polygones, l'utilisateur peut approximer avec plusieurs
		/// cercles (type debris) ou attendre une variante AABB plus tard.
		struct NkShadowCaster2D {
				NkVec2f position = {0, 0}; ///< Position du disque qui projette une ombre.
				float32 radius = 30.f; ///< Rayon du disque.
		};

		/// @brief AABB caster 2D (Phase E.7) : pour les murs/plateformes/coffres
		/// typiques d'un jeu de plateforme. min < max en coords world.
		struct NkShadowCasterAABB2D {
				NkVec2f min = {0, 0}; ///< Coin minimal du rectangle qui projette une ombre.
				NkVec2f max = {0, 0}; ///< Coin maximal du rectangle.
		};

		// ── Light 2D (Phase E) ───────────────────────────────────────────────
		/// @brief Light point en 2D : position en pixels (ou unites screen space selon
		/// l'ortho courante de Render2D), falloff radial. radius est la distance
		/// ou la contribution tombe a 0 (smoothstep depuis 0 a radius).
		/// cookieIdx : index dans l'atlas de cookies du Render2D (slot 0..7).
		///   -1 = pas de cookie (light radiale uniforme classique).
		/// angleDeg / coneInner / coneOuter : direction + cone (degres), utile
		///   pour faire des spotlights 2D rotables. coneOuter=360 = light point.
		struct NkLight2DDesc {
				NkVec2f position = {0, 0}; ///< Position de la lampe 2D.
				NkVec3f color = {1, 1, 1}; ///< Couleur.
				float32 intensity = 1.f; ///< Intensité.
				float32 radius = 200.f; ///< Rayon d'influence.
				float32 angleDeg = 0.f;	   ///< direction (cookie + cone)
				float32 coneInner = 360.f; ///< 360 = omnidirectionnel
				float32 coneOuter = 360.f; ///< Ouverture extérieure du cône, en degrés.
				int32 cookieIdx = -1; ///< -1 = pas de cookie
				/// @brief Layer mask : la light n'affecte que les shapes dont le mask
				/// commun (light.mask & shape.mask) est non-zero. -1 = toutes layers.
				/// Permet de separer foreground/background, world/HUD, etc.
				int32 layerMask = -1;
				bool enabled = true;	///< false = light skippee (cf SetLights2D)
				bool castShadow = true; ///< si false : light traverse les occluders
		};

		// =====================================================================
		// SECTION F : Layout GPU des lumieres (Forward+ clustered)
		// =====================================================================
		/// @brief std140-aligne, 96 octets par light.
		struct NkLightGPU {
				NkVec4f position;  ///< .xyz = pos, .w = type (cast en uint dans le shader)
				NkVec4f direction; ///< .xyz = dir,  .w = range
				NkVec4f color;	   ///< .rgb = color * intensity, .a = inverse-square attenuation flag
				NkVec4f cone;	   ///< .x = cosInner, .y = cosOuter, .z = areaW, .w = areaH
				NkVec4f shadow;	   ///< .x = shadowMapIndex (-1 si none), .yzw = reserved
				NkMat4f shadowVP;  ///< matrice light-space (pour shadow sampling)
		};

		/// @brief Structure de cluster (Forward+) : un cluster = sub-frustum
		struct NkClusterAABB {
				NkVec4f minBounds; ///< .xyz = min view-space, .w = padding
				NkVec4f maxBounds; ///< Coin maximal du volume, en espace de vue.
		};

		/// @brief Tableau de lights par cluster (compute fillera ce buffer)
		struct NkClusterLightList {
				uint32 count; ///< Nombre de lampes retenues dans l'amas.
				uint32 indices[256]; ///< doit matcher cluster.maxLightsPerCluster
		};

		// =====================================================================
		// SECTION G : Camera GPU layout (UBO)
		// =====================================================================
		/// @brief std140-aligne, 256 octets. A jour 1 fois par frame, set=0 binding=0.
		struct NkCameraUBO {
				NkMat4f view; ///< Matrice de vue.
				NkMat4f proj; ///< Matrice de projection.
				NkMat4f viewProj; ///< Produit projection par vue.
				NkMat4f invView; ///< Inverse de la vue.
				NkMat4f invProj; ///< Inverse de la projection.
				NkMat4f invViewProj; ///< Inverse du produit projection par vue.
				NkVec4f position;		  ///< .xyz = world pos, .w = time
				NkVec4f viewport;		  ///< .xy = w,h ; .zw = invW, invH
				NkVec4f depthParams;	  ///< .x = near, .y = far, .z = nearLin, .w = farLin
				NkVec4f frustumPlanes[6]; ///< pour culling shader-side
		};

		// =====================================================================
		// SECTION H : Camera CPU descriptors
		// =====================================================================
		/// @brief La description d'une caméra 3D.
		struct NkCamera3DData {
				NkVec3f position = {0, 0, 5}; ///< Position de l'œil.
				NkVec3f target = {0, 0, 0}; ///< Point visé.
				NkVec3f up = {0, 1, 0}; ///< Direction du haut.
				float32 fovY = 65.f; ///< degres
				float32 aspect = 16.f / 9.f; ///< Rapport largeur sur hauteur.
				float32 nearPlane = 0.1f; ///< Plan proche.
				float32 farPlane = 1000.f; ///< Plan lointain.
				bool ortho = false; ///< Vrai pour une projection orthographique.
				float32 orthoSize = 10.f; ///< Demi-hauteur de la vue orthographique.

				// ─── Frustum DÉCENTRÉ (XR) : coordination NKXR, 2026-08-10 ────
				/// @brief Un œil de casque ne regarde pas au centre de son image :
				/// OpenXR fournit quatre demi-angles SIGNÉS (left/down négatifs,
				/// en RADIANS). useFovAsym=true les substitue à fovY+aspect pour
				/// la projection ; la vue (position/target/up) ne change pas.
				/// Des CHAMPS et non une matrice injectée : NkSceneContext copie
				/// la caméra par valeur, seules des données membres survivent
				/// et near/far restent lisibles par les passes qui en dépendent.
				bool useFovAsym = false;
				float32 fovLeft = 0.f; ///< Angle gauche du champ asymétrique, en radians.
				float32 fovRight = 0.f; ///< Angle droit.
				float32 fovUp = 0.f; ///< Angle haut.
				float32 fovDown = 0.f; ///< Angle bas.
		};

		/// @brief La description d'une caméra 2D.
		struct NkCamera2DData {
				NkVec2f center = {0, 0}; ///< Point au centre de la vue.
				float32 zoom = 1.f; ///< Facteur de zoom.
				float32 rotation = 0.f; ///< degres
				uint32 width = 1280; ///< Largeur de la vue, en pixels.
				uint32 height = 720; ///< Hauteur de la vue, en pixels.
		};

		// =====================================================================
		// SECTION I : Draw calls (3D)
		// =====================================================================
		/// @brief Un tracé 3D : un maillage, son matériau et sa pose.
		struct NkDrawCall3D {
				NkMeshHandle mesh; ///< Le maillage.
				NkMatInstHandle material; ///< L'instance de matériau.
				NkMat4f transform = NkMat4f::Identity(); ///< Matrice du modèle au monde.
				NkVec3f tint = {1, 1, 1}; ///< Teinte appliquée.
				float32 alpha = 1.f; ///< Opacité.
				/// @brief PBR override per-drawcall (utilises tant que NkMaterialSystem n'est
				/// pas wire). Permet de controler les sphere/cube/etc sans creer un
				/// material asset. A terme : multiplies par les channels ORM du material.
				float32 metallic = 0.f;
				float32 roughness = 0.5f; ///< Rugosité imposée pour ce tracé.
				float32 aoStrength = 1.f; ///< Force de l'occlusion ambiante.
				// Physique de surface (2026-08-09) : le shader PBR calculait DEJA le
				// vernis et la diffusion (uObj.clearcoat / uObj.subsurface) mais rien
				// ne les alimentait par drawcall : seul un vrai NkMaterialInstance le
				// pouvait, et les materiaux de projet du modeleur passent par ICI.
				float32 clearcoat = 0.f;	  ///< vernis : intensite de la couche
				float32 clearcoatRough = 0.f; ///< rugosite du vernis
				float32 subsurface = 0.f;	  ///< diffusion sous la surface (wrap)
				/// @brief La couleur de diffusion MULTIPLIE la contribution : a zero, le
				/// reglage serait muet : blanc par defaut, l'appelant peut la teinter
				/// (typiquement avec l'albedo).
				NkVec3f subsurfaceColor = {1.f, 1.f, 1.f};
				// MOUILLAGE (2026-09-06) : meme motif que clearcoat le 09/08 : la
				// formule existait deja cote CPU (`math::NkApplyWetness`, dans
				// NKMath/NkWetnessMap.h) et RIEN ne l'alimentait par drawcall, donc
				// rien ne la rendait. Reference : Sebastien Lagarde, « Water drop 3b
				// Physically based wet surfaces » (2013). L'effet entier tient en :
				//   albedo   x= 1 - 0.8 * (wetness * wetPorosity)
				//   rugosite x= 1 - 0.4 * (wetness * wetPorosity)
				//   F0        -> glisse vers 0.0206 (eau, n = 1.33), selon
				//                wetness * waterLayer
				// DEFAUTS : la surface est SECHE, et a sec la formule est l'IDENTITE
				// EXACTE : un drawcall qui ignore ces champs rend exactement l'image
				// d'avant. C'est le sens d'erreur choisi.
				float32 wetness = 0.f;	   ///< [0,1] saturation de la surface
				float32 wetPorosity = 1.f; ///< [0,1] 0 = verre poli, 1 = sable/beton
				// Hors Lagarde, et il le dit lui-meme : il juge le changement d'indice
				// de refraction « pas assez visible en jeu » et ne pose pas de F0
				// d'eau. Ce champ est donc a 0 par defaut (Lagarde pur) ; le monter
				// ajoute une pellicule d'eau franche (flaque, ruissellement).
				float32 waterLayer = 0.f; ///< [0,1]
				// ── LE MICRO-RELIEF TUILE (09/11/2026) ───────────────────────
				/// @brief La carte de DETAIL du materiau (binding 31, NK_MATBIND_DETAIL) :
				/// repetitions par unite d'UV et force (0 = AUCUN effet, le nuanceur ne
				/// la lit pas : le rendu est celui d'avant, au pixel pres). Portes par
				/// uObj.wetParams.z et .w, deux places reservees du bloc objet.
				float32 detailTiling = 0.f;
				float32 detailStrength = 0.f; ///< Force de la texture de détail, nulle sans détail.
				// ── LA POSE DE L'IMAGE PRECEDENTE (17/09/2026) ────────────────
				/// @brief Elle sert AUX VECTEURS DE MOUVEMENT, et elle vient de l'appelant
				/// parce que le moteur ne peut PAS la deduire : un NkDrawCall3D n'a
				/// aucune identite stable (pas d'objectId ; `sortKey` vaut
				/// material*1000 + meshHash et n'est pas unique par instance), donc
				/// memoriser une pose « precedente » cote moteur reviendrait a
				/// l'attribuer au hasard entre deux instances du meme maillage.
				///
				/// DEFAUT = NON FOURNIE, et alors l'objet est traite comme STATIQUE :
				/// son vecteur ne porte que le mouvement de la CAMERA. C'est EXACT
				/// pour la geometrie statique -- le cas dominant -- et c'est ce qui
				/// permet a la passe d'exister sans rien exiger des applications.
				/// Un appelant qui anime un objet la renseigne et gagne la
				/// correspondance temporelle sur cet objet.
				///
				/// ⚠️ Ne PAS la remplir d'office avec `transform` : ce serait
				/// indiscernable de « fournie et egale », et le moteur ne saurait
				/// plus distinguer qui est statique PAR CHOIX de qui l'est PAR OUBLI.
				/// Le booleen porte cette information, la matrice ne le peut pas.
				NkMat4f prevTransform = NkMat4f::Identity();
				bool hasPrevTransform = false; ///< Vrai si la pose précédente est fournie.
				NkAABB aabb; ///< world-space, pour culling
				bool castShadow = true; ///< Vrai si l'objet projette des ombres.
				bool receiveShadow = true; ///< Vrai si l'objet reçoit des ombres.
				bool visible = true; ///< Vrai si l'objet est dessiné.
				uint32 subMeshIdx = 0xFFFFFFFFu; ///< -1 = all submeshes
				uint32 sortKey = 0;				 ///< material*1000 + meshHash
				int32 lightLayerMask = -1;		 ///< -1 = lit by all lights

				/// @brief Phase M.8 : Multi-material par sous-mesh (style Blender material
				/// slots / glTF primitives). Si non-vide, le renderer itere sur les
				/// sous-meshes du mesh et bind materialSlots[submesh.material.id]
				/// (ou materialSlots[i] selon convention NkSubMesh::material).
				/// Le champ `material` ci-dessus reste utilise comme fallback global
				/// (single-material) si `materialSlots` est vide ou pour les
				/// submeshes sans slot assigne.
				NkVector<NkMatInstHandle> materialSlots;
		};

		/// @brief Un tracé répété : un maillage dessiné en de nombreuses poses.
		struct NkDrawCallInstanced {
				NkMeshHandle mesh; ///< Le maillage.
				NkMatInstHandle material; ///< L'instance de matériau.
				NkVector<NkMat4f> transforms; ///< Une matrice par copie.
				NkVector<NkVec3f> tints; ///< Une teinte par copie.
				NkAABB aabb; ///< Boîte englobante de l'ensemble.
		};

		/// @brief Grille infinie style Blender (plan y=0). Intérieur gris d'opacité réglable
		/// (cellColor.w : 0 = voir à travers, 1 = opaque) avec lignes toujours visibles
		/// (lineColor.w), axes X rouge / Z bleu sur le plan, fondu radial avec la distance.
		struct NkInfiniteGridParams {
				NkVec4f lineColor = {0.45f, 0.45f, 0.45f, 1.0f}; ///< gris lignes + alpha
				NkVec4f cellColor = {0.13f, 0.13f, 0.14f, 0.0f}; ///< gris intérieur ; .w = opacité
				NkVec4f axisXColor = {1.0f, 0.0f, 0.0f, 1.0f};	 ///< axe X rouge
				NkVec4f axisZColor = {0.0f, 0.0f, 1.0f, 1.0f};	 ///< axe Z bleu
				float32 cellSize = 1.0f;						 ///< taille d'une cellule (unités monde)
				float32 majorEvery = 10.0f;						 ///< ligne majeure toutes les N cellules
				float32 extent = 250.0f;						 ///< demi-taille du quad (suit la caméra)
				float32 fadeEnd = 120.0f;						 ///< distance de disparition (fondu)
				float32 planeY = 0.0f;							 ///< hauteur du plan (léger epsilon au-dessus d'un
																 // sol coplanaire pour éviter le z-fighting)
				// Toggles indépendants (activer/désactiver à chaud) :
				bool showMinor = true; ///< lignes INTERNES (sous-grille + grille fine)
				bool showMajor = true; ///< lignes MAJEURES (décade)
				bool showAxes = true;  ///< axes X (rouge) / Z (bleu) sur le plan
		};

		/// @brief (16/10/2026, peau du patient) LES COUCHES CLINIQUES DE LA PEAU, de 0 (absente)
		/// a 1 (franche). Elles ne teignent que la PEAU : le nuanceur Skin les applique
		/// aux texels que le materiau declare peau (subsurface > 0) et dont la couleur
		/// est celle d'une peau, plus fort dans la zone « muqueuse » de l'atlas
		/// (NkSkinZones::mucosa, les levres) ; l'ictere jaunit aussi la sclere
		/// (NkSkinZones::eye). A zero, l'image est celle d'avant, au texel pres.
		/// Ce qu'elles veulent dire (et pas comment on les pilote) : voir
		/// Tests/agents_14-10/RENDU_PATIENT_16-10.md, « Les couches de la peau ».
		struct NkSkinLayers {
				float32 cyanosis = 0.f; ///< sang desature : bleu-violet (levres d'abord)
				float32 pallor = 0.f;	///< moins de sang : le rouge s'en va, la peau grisonne
				float32 erythema = 0.f; ///< plus de sang en surface : rougeur (fievre, effort)
				float32 sweat = 0.f;	///< une pellicule d'eau : plus lisse, un peu plus sombre
				float32 jaundice = 0.f; ///< bilirubine : jaune (la sclere d'abord, puis la peau)
		};

		/// @brief Un tracé de maillage déformé par des os.
		struct NkDrawCallSkinned {
				NkMeshHandle mesh; ///< Le maillage.
				NkMatInstHandle material; ///< L'instance de matériau.
				NkMat4f transform = NkMat4f::Identity(); ///< Matrice du modèle au monde.
				NkVector<NkMat4f> boneMatrices; ///< Matrices des os.
				NkVec3f tint = {1, 1, 1}; ///< Teinte appliquée.
				float32 alpha = 1.f; ///< Opacité.
				NkAABB aabb; ///< Boîte englobante.
				bool castShadow = true; ///< Vrai si l'objet projette des ombres.
				/// @brief (16/10/2026) Les couches cliniques de la peau (voir NkSkinLayers).
				NkSkinLayers skin;

				/// @brief Phase M.8 (skinne) : Multi-material par sous-mesh, calque sur
				/// NkDrawCall3D::materialSlots. Si non-vide, FlushSkinned itere sur
				/// les sous-meshes du mesh et bind materialSlots[i] (un materiau par
				/// primitive glTF). Le champ `material` ci-dessus reste le fallback
				/// global (mono-draw) quand materialSlots est vide ou un slot invalide.
				NkVector<NkMatInstHandle> materialSlots;
		};

		/// @brief Indirect draw command (GPU-driven) : match GL_DRAW_ELEMENTS_INDIRECT_COMMAND
		struct NkDrawIndirectCmd {
				uint32 indexCount; ///< Nombre d'indices du tracé.
				uint32 instanceCount; ///< Nombre d'instances.
				uint32 firstIndex; ///< Premier indice.
				int32 baseVertex; ///< Décalage ajouté aux indices.
				uint32 baseInstance; ///< Première instance.
		};

		// =====================================================================
		// SECTION J : Stats par frame
		// =====================================================================
		/// @brief Les compteurs d'une image.
		struct NkRendererStats {
				uint32 drawCalls = 0; ///< Appels de dessin.
				uint32 triangles = 0; ///< Triangles.
				uint32 vertices = 0; ///< Sommets.
				uint32 textureBinds = 0; ///< Liaisons de textures.
				uint32 shaderSwitches = 0; ///< Changements de shader.
				uint32 pipelineSwitches = 0; ///< Changements de pipeline.
				uint32 batchCount = 0; ///< Lots envoyés.
				uint32 culled = 0;		 ///< mesh culled by frustum
				uint32 lightsActive = 0; ///< lights affecting visible geometry
				uint32 shadowCasters = 0; ///< Objets qui projettent des ombres.
				float32 gpuTimeMs = 0.f; ///< Temps de la carte graphique, en millisecondes.
				bool gpuTimeValid = ///< Vrai dès qu'une requête de temps a répondu.
					false; // faux tant qu'aucune requete GPU n'a repondu : le HUD dit « -- », pas 0.00 (2026-09-04)
				float32 gpuVfxMs = 0.f; ///< la seule passe VFX, entre ses deux marqueurs (chrono 1)
				bool gpuVfxValid = false; ///< Vrai dès que la passe des effets a été mesurée.
				float32 cpuTimeMs = 0.f; ///< Temps du processeur, en millisecondes.
				float32 cullTimeMs = 0.f; ///< Temps d'élimination des objets hors champ, en millisecondes.
				float32 shadowTimeMs = 0.f; ///< Temps des ombres, en millisecondes.
				float32 geomTimeMs = 0.f; ///< Temps de la géométrie, en millisecondes.
				float32 postTimeMs = 0.f; ///< Temps des post-traitements, en millisecondes.

				/// @brief Remet tous les compteurs à zéro.
				void Reset() noexcept {
					*this = {};
				}
		};

		// (NkSceneContext est defini dans Core/NkCamera.h car il contient
		//  un NkCamera3D par valeur : il aurait introduit une dependance
		//  circulaire en etant ici. NkCamera.h est sa "place canonique"
		//  cote types-de-rendu-haut-niveau.)

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERERTYPES_H__
