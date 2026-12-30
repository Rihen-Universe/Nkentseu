/**
 * @file NkRender2D.h
 * @brief Le rendu 2D : sprites, formes, 9-slice, pile de découpe et regroupement automatique des tracés.
 * @details NKRenderer v4.0  (Tools/Render2D/)
 *          Sprites, shapes, 9-slice, clip stack, batching automatique.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDER2D_H__
#define __NKENTSEU_NKRENDERER_NKRENDER2D_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRHI/Commands/NkICommandBuffer.h"

namespace nkentseu {
	namespace renderer {

		class NkShaderLibrary; // forward : pour wirer les shaders compiles

		/// @brief Le moteur de rendu 2D : images, formes, texte d'interface et éclairage 2D, par lots.
		class NkRender2D {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkRender2D() = default;
				/// @brief Libère le moteur.
				~NkRender2D();

				/// @brief shaderLib peut etre nullptr : dans ce cas les pipelines sont crees
				/// sans programme et le rendu ne produira rien (mode degrade).
				bool Init(NkIDevice *device, NkTextureLibrary *texLib, NkShaderLibrary *shaderLib = nullptr,
						  uint32 maxVerts = 65536);
				/// @brief Détruit les ressources.
				void Shutdown();

				/// @brief Notification de redimensionnement (propage par NkRendererImpl).
				/// Render2D ne possede pas de RT propre : on cache juste la taille
				/// courante pour les futurs Begin() sans arguments.
				void OnResize(uint32 w, uint32 h) {
					mW = w;
					mH = h;
				}

				// ── Frame ──────────────────────────────────────────────────────────────
				/// @brief Begin() pose la projection (coordonnees en pixels, origine en haut a gauche) et le
				/// command buffer. Il est FACULTATIF depuis le 11/12/2026 : NkRenderer::BeginFrame pose
				/// a chaque image la projection par defaut (SetViewSize, taille de la cible) ; Begin()
				/// ne sert plus qu'a une camera 2D (cX, cY, zoom).
				void Begin(NkICommandBuffer *cmd, uint32 w, uint32 h, float32 cX = 0, float32 cY = 0,
						   float32 zoom = 1.f, float32 rotDeg = 0.f);
				/// @brief (11/12/2026) La projection par defaut, en pixels de la cible (w x h),
				/// SANS toucher au command buffer. Avant, un appelant qui dessinait sans Begin() (le cours
				/// « Ma salle », etapes 3 et 5) gardait une projection NULLE : tous les sommets en (0,0,0,0),
				/// rien de dessine, et une fenetre « noire » (seule la couleur d'effacement) sur toutes les API.
				void SetViewSize(uint32 w, uint32 h);
				/// @brief Termine les tracés 2D de l'image.
				void End();
				/// @brief Enregistre les lots en attente.
				/// @param cmd Liste de commandes.
				void FlushPending(NkICommandBuffer *cmd);

				// ── Lighting 2D (Phase E) ──────────────────────────────────────────────
				/// @brief Active/desactive le lit mode pour les draws SUIVANTS. Un drawcall
				/// emis avec mLitMode=true verra son fragment colore par les lumieres
				/// courantes (cf SetLights2D + ambient). Mettre a false pour les UI
				/// overlay et autres elements non-eclaires.
				void SetLit(bool lit) {
					mLitMode = lit;
				}

				/// @brief Dit si l'éclairage 2D est actif.
				/// @return Vrai si oui.
				bool IsLit() const {
					return mLitMode;
				}

				/// @brief E.7b : layer mask pour les SHAPES suivantes. Une light n'affecte
				/// une shape que si (light.layerMask & shape.layerMask) != 0.
				/// Default 0xFF (toutes les layers, light visible). Permet de
				/// separer foreground/background ou world/HUD.
				void SetLayerMask(uint32 mask) {
					mLayerMask = mask & 0xFFu;
				}

				/// @brief Le masque des calques éclairés.
				/// @return Le masque.
				uint32 GetLayerMask() const {
					return mLayerMask;
				}

				/// @brief Upload jusqu'a kMaxLights2D point lights + ambient. Doit etre
				/// appele entre Begin() et End(), avant tout draw lit. Apres c'est
				/// l'UBO bindé a chaque flush qui fournit les valeurs au shader.
				static constexpr uint32 kMaxLights2D = 16;
				static constexpr uint32 kMaxCookies2D = 8; ///< Nombre maximal de gobos 2D.
				static constexpr uint32 kMaxOccluders2D = 32; ///< Nombre maximal de disques qui projettent une ombre.
				static constexpr uint32 kMaxAABBs2D = 32; ///< Nombre maximal de rectangles qui projettent une ombre.
				/// @brief Fixe les lampes 2D de l'image.
				/// @param lights Les lampes.
				/// @param count Leur nombre.
				/// @param ambient Lumière ambiante.
				void SetLights2D(const NkLight2DDesc *lights, uint32 count, NkVec3f ambient = {0.1f, 0.1f, 0.1f});

				/// @brief Bind une texture comme cookie au slot [0..7]. Le `cookieIdx`
				/// dans NkLight2DDesc reference ce slot. Doit etre appele avant
				/// SetLights2D pour que le binding soit visible.
				void SetLightCookie(uint32 slot, NkTexHandle tex);

				/// @brief E.7c : bind une normal map au binding 12. Quand le user dessine
				/// avec mNormalMode=true (cf SetNormalMap), le bit 8 du flags est
				/// mis et le shader sample tnNormal pour faire un fake N.L 3D.
				void SetNormalMap(NkTexHandle tex);

				/// @brief Active ou coupe le mode des cartes de normales.
				/// @param e Vrai pour l'activer.
				void SetNormalMode(bool e) {
					mNormalMode = e;
				}

				/// @brief E.5 : enregistre les casters d'ombre 2D (cercles uniquement
				/// dans cette version, jusqu'a 32 max). Pour chaque fragment LIT,
				/// le shader test si la ligne fragment->light est bloquee par un
				/// de ces cercles -> ombre. Doit etre appele entre Begin/End.
				void SetShadowCasters2D(const NkShadowCaster2D *casters, uint32 count);

				/// @brief E.7 : enregistre des AABB casters d'ombre (32 max). Walls,
				/// plateformes, coffres typiques de platformer. Le shader fait
				/// un ray-AABB slab test en plus du ray-circle.
				void SetShadowCastersAABB2D(const NkShadowCasterAABB2D *aabbs, uint32 count);

				/// @brief E.7d : transform iso optionnel applique aux positions avant le
				/// ray test. Permet d'avoir des ombres correctes en jeux iso 2:1
				/// ou avec sol incline. La matrice est appliquee a fragPos +
				/// lightPos + occluder.pos avant l'intersection. Default identity
				/// (1,0,0,1) = pas de transform.
				///   m00 m01     ex pour iso 2:1 (Y compresse a 50%) :
				///   m10 m11        SetIsoTransform(1, 0, 0, 2);   // undo Y compression
				void SetIsoTransform(float32 m00, float32 m01, float32 m10, float32 m11);

				/// @brief Remet la transformation isométrique à l'identité.
				void SetIsoTransformIdentity() {
					SetIsoTransform(1.f, 0.f, 0.f, 1.f);
				}

				// ── Phase E Materials 2D : Glow sprite ─────────────────────────────────
				/// @brief SetGlowParams() configure la couleur + intensite + power du
				/// halo radial (rim) ajoute en additive sur les DrawSpriteGlow
				/// suivants. Appliques jusqu'au prochain SetGlowParams.
				///   color     : couleur RGB du halo (multiplie par intensity)
				///   intensity : 0..4+ (combien le halo "brille")
				///   power     : 0.5..8 (concentration au bord ; haut = bord fin)
				void SetGlowParams(NkVec3f color, float32 intensity = 1.f, float32 power = 3.f);
				/// @brief Dessine un sprite avec le pipeline Glow2D (halo radial additif).
				/// Integre au batching mais chaque DrawSpriteGlow cree son propre
				/// batch (1 draw) : reserver aux objets clefs comme power-ups /
				/// projectiles / UI accent. Le tint multiplie la texture comme un
				/// DrawSprite standard ; les params viennent du dernier SetGlowParams
				/// (snapshot par sprite : deux glows avec des params differents dans
				/// la meme frame sont corrects).
				void DrawSpriteGlow(NkRectF dst, NkTexHandle tex, NkVec4f tint = {1, 1, 1, 1},
									NkRectF uv = {0, 0, 1, 1});

				// ── Sprites ────────────────────────────────────────────────────────────
				/// @brief Dessine une image.
				/// @param dst Rectangle de destination.
				/// @param tex Texture.
				/// @param tint Teinte.
				/// @param uv Coordonnées de texture.
				void DrawSprite(NkRectF dst, NkTexHandle tex, NkVec4f tint = {1, 1, 1, 1}, NkRectF uv = {0, 0, 1, 1});

				/// @brief DESSINE UNE CIBLE HORS ECRAN, et non une texture ordinaire.
				///
				/// ⚠️ POURQUOI CETTE ENTREE EXISTE. Le contenu d'une cible hors ecran
				/// n'a pas la meme orientation selon le dorsal qui l'a ecrite : sur
				/// OpenGL la premiere rangee stockee est celle du BAS. Les RELECTEURS
				/// appliquent cette convention depuis toujours (NkOffscreenTarget.h,
				/// NkOffscreenStoredIsBottomUp) ; les ECHANTILLONNEURS l'ignoraient.
				/// Mesure absolue, banc d'ombre sous NK_BANC_HORSECRAN, une marque
				/// opaque posee en haut a gauche puis echantillonnee par DrawSprite :
				///     opengl  marque a y=695.5 sur 720   RETOURNEE
				///     dx11    marque a y= 23.5           droite
				///     dx12    marque a y= 23.5           droite
				///
				/// Ce n'est donc pas une compensation neuve : c'est la convention du
				/// relecteur portee a son second consommateur. La regle est lue ICI,
				/// une fois, et l'appelant n'a rien a retenir -- il dit seulement
				/// qu'il dessine une CIBLE, ce que lui seul sait.
				///
				/// ⚠️ NE PAS L'UTILISER pour une texture chargee d'un fichier : elle
				/// est deja haut-bas sur tous les dorsaux, et ceci la retournerait.
				void DrawOffscreen(NkRectF dst, NkTexHandle tex, NkVec4f tint = {1, 1, 1, 1});
				/// @brief Dessine une image tournée.
				/// @param dst Rectangle.
				/// @param tex Texture.
				/// @param angleDeg Angle en degrés.
				/// @param pivot Point de pivot.
				/// @param tint Teinte.
				/// @param uv Coordonnées de texture.
				void DrawSpriteRotated(NkRectF dst, NkTexHandle tex, float32 angleDeg, NkVec2f pivot = {0.5f, 0.5f},
									   NkVec4f tint = {1, 1, 1, 1}, NkRectF uv = {0, 0, 1, 1});
				/// @brief Dessine une image étirable à neuf parties.
				/// @param dst Rectangle.
				/// @param tex Texture.
				/// @param left Marge gauche.
				/// @param top Marge haute.
				/// @param right Marge droite.
				/// @param bottom Marge basse.
				/// @param tint Teinte.
				void DrawNineSlice(NkRectF dst, NkTexHandle tex, float32 left, float32 top, float32 right,
								   float32 bottom, NkVec4f tint = {1, 1, 1, 1});

				// ── Formes ────────────────────────────────────────────────────────────
				/// @brief Remplit un rectangle.
				/// @param r Rectangle.
				/// @param color Couleur.
				void FillRect(NkRectF r, NkVec4f color);
				/// @brief Remplit un rectangle en dégradé horizontal.
				/// @param r Rectangle.
				/// @param left Couleur à gauche.
				/// @param right Couleur à droite.
				void FillRectGradH(NkRectF r, NkVec4f left, NkVec4f right);
				/// @brief Remplit un rectangle en dégradé vertical.
				/// @param r Rectangle.
				/// @param top Couleur en haut.
				/// @param bottom Couleur en bas.
				void FillRectGradV(NkRectF r, NkVec4f top, NkVec4f bottom);
				/// @brief Remplit un rectangle arrondi.
				/// @param r Rectangle.
				/// @param color Couleur.
				/// @param radius Rayon.
				void FillRoundRect(NkRectF r, NkVec4f color, float32 radius);
				/// @brief Remplit un disque.
				/// @param c Centre.
				/// @param radius Rayon.
				/// @param color Couleur.
				/// @param segs Nombre de segments.
				void FillCircle(NkVec2f c, float32 radius, NkVec4f color, uint32 segs = 32);
				/// @brief Remplit un triangle.
				/// @param a Premier sommet.
				/// @param b Deuxième.
				/// @param c Troisième.
				/// @param color Couleur.
				void FillTriangle(NkVec2f a, NkVec2f b, NkVec2f c, NkVec4f color);
				/// @brief Trace le contour d'un rectangle.
				/// @param r Rectangle.
				/// @param color Couleur.
				/// @param thick Épaisseur.
				void DrawRect(NkRectF r, NkVec4f color, float32 thick = 1.f);
				/// @brief Trace le contour d'un rectangle arrondi.
				/// @param r Rectangle.
				/// @param color Couleur.
				/// @param radius Rayon.
				/// @param thick Épaisseur.
				void DrawRoundRect(NkRectF r, NkVec4f color, float32 radius, float32 thick = 1.f);
				/// @brief Trace un cercle.
				/// @param c Centre.
				/// @param radius Rayon.
				/// @param color Couleur.
				/// @param thick Épaisseur.
				/// @param segs Nombre de segments.
				void DrawCircle(NkVec2f c, float32 radius, NkVec4f color, float32 thick = 1.f, uint32 segs = 32);
				/// @brief Trace un segment.
				/// @param a Départ.
				/// @param b Arrivée.
				/// @param color Couleur.
				/// @param thick Épaisseur.
				void DrawLine(NkVec2f a, NkVec2f b, NkVec4f color, float32 thick = 1.f);
				/// @brief Trace un arc.
				/// @param c Centre.
				/// @param r Rayon.
				/// @param a0 Angle de départ.
				/// @param a1 Angle de fin.
				/// @param color Couleur.
				/// @param thick Épaisseur.
				void DrawArc(NkVec2f c, float32 r, float32 a0, float32 a1, NkVec4f color, float32 thick = 1.f);
				/// @brief Trace une ligne brisée.
				/// @param pts Points.
				/// @param n Nombre.
				/// @param color Couleur.
				/// @param thick Épaisseur.
				/// @param closed Vrai pour fermer la ligne.
				void DrawPolyline(const NkVec2f *pts, uint32 n, NkVec4f color, float32 thick = 1.f,
								  bool closed = false);
				/// @brief Trace une courbe de Bézier.
				/// @param p0 Départ.
				/// @param p1 Premier point de contrôle.
				/// @param p2 Second.
				/// @param p3 Arrivée.
				/// @param color Couleur.
				/// @param thick Épaisseur.
				/// @param segs Nombre de segments.
				void DrawBezier(NkVec2f p0, NkVec2f p1, NkVec2f p2, NkVec2f p3, NkVec4f color, float32 thick = 1.f,
								uint32 segs = 32);

				// ── Image générale ────────────────────────────────────────────────────
				/// @brief Dessine une texture.
				/// @param tex Texture.
				/// @param dst Rectangle.
				/// @param tint Teinte.
				void DrawImage(NkTexHandle tex, NkRectF dst, NkVec4f tint = {1, 1, 1, 1});
				/// @brief Dessine une partie de texture.
				/// @param tex Texture.
				/// @param dst Rectangle.
				/// @param src Partie de la texture.
				/// @param tint Teinte.
				void DrawImage(NkTexHandle tex, NkRectF dst, NkRectF src, NkVec4f tint = {1, 1, 1, 1});

				// ── Clip regions ──────────────────────────────────────────────────────
				/// @brief Empile un rectangle de découpe.
				/// @param rect Rectangle.
				void PushClip(NkRectF rect);
				/// @brief Dépile la découpe.
				void PopClip();

				// ── Blend / Layer ─────────────────────────────────────────────────────
				/// @brief Choisit le mélange.
				/// @param mode Mode.
				void SetBlendMode(NkBlendMode mode);
				/// @brief Choisit le calque.
				/// @param layer Calque.
				void SetLayer(uint8 layer);

				// ── Stats ─────────────────────────────────────────────────────────────
				/// @brief Le nombre de lots.
				/// @return Le compte.
				uint32 GetBatchCount() const {
					return mBatchCount;
				}

				/// @brief Le nombre de sommets.
				/// @return Le compte.
				uint32 GetVertexCount() const {
					return mVertCount;
				}

			private:
				struct Vert2D {
						NkVec2f pos;
						NkVec2f uv;
						uint32 color;
						uint32 texIdx;
				};

				struct Batch {
						NkTexHandle tex;
						NkBlendMode blend;
						uint8 layer;
						uint32 vStart;
						uint32 vCount;
						// Phase E Materials 2D : batch glow, rendu avec mPipeGlow +
						// push constant etendu (ortho + glowColor + glowParams,
						// snapshot au moment du draw). Jamais fusionne.
						bool glow = false;
						NkVec4f glowColor{};
						NkVec4f glowParams{};
				};

				NkIDevice *mDevice = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkICommandBuffer *mCmd = nullptr;
				NkVector<Vert2D> mVerts;
				NkVector<Batch> mBatches;
				NkVector<NkRectF> mClipStack;
				NkBufferHandle mVBO, mIBO;
				NkBufferHandle mUBOLights2D;	  // Phase E : lights + ambient
				NkBufferHandle mUBOShadows2D;	  // Phase E.5 : circle shadow casters
				NkBufferHandle mUBOShadowsAABB2D; // Phase E.7a : AABB shadow casters
				NkPipelineHandle mPipeAlpha, mPipeAdd, mPipeOpaque;
				// Phase E Materials 2D : pipeline Glow (integre au batching : un
				// DrawSpriteGlow = un batch dedie rendu avec ce pipeline).
				NkPipelineHandle mPipeGlow;
				NkVec4f mGlowColor = {1.f, 0.5f, 0.1f, 1.f};
				NkVec4f mGlowParams = {3.f, 1.f, 0.f, 0.f}; // x=power
				bool mGlowNext = false;						// arme par DrawSpriteGlow pour le PushQuad suivant
				NkDescSetHandle mTexLayout, mTexSet;
				// Pool de descriptor sets pour l'atlas PER-BATCH (binding 0) : le set
				// unique partage etait ecrase au Submit sur GL (execution differee →
				// derniere ecriture gagne → TOUS les batchs de la frame samplaient la
				// DERNIERE texture bindee, ex. l'atlas de police du HUD au lieu de la
				// texture du sprite) et etait de l'UB sur Vulkan (update d'un set encore
				// en vol). Chaque batch consomme un set frais (curseur monotone, modulo).
				// Les bindings PARTAGES (1=lights, 2..9=cookies, 10/11=shadows,
				// 12=normal map) sont repliques sur TOUT le pool via BindSharedTexture/
				// BindSharedUBO. 256 sets ≈ 85 batchs/frame × 3 frames in flight.
				static constexpr int kTexSetPool = 256;
				NkDescSetHandle mTexSetPool[kTexSetPool];
				int mTexSetCursor = 0;
				void BindSharedTexture(uint32 binding, ::nkentseu::NkTextureHandle rhi, NkSamplerHandle samp);
				void BindSharedUBO(uint32 binding, NkBufferHandle buf);
				NkSamplerHandle mLinearSampler;
				bool mLitMode = false;
				bool mNormalMode = false;
				uint32 mLayerMask = 0xFFu;				// layers actives par defaut
				float32 mIso[4] = {1.f, 0.f, 0.f, 1.f}; // E.7d cache CPU
				NkBlendMode mBlend = NkBlendMode::NK_BlendMode_Alpha;
				uint8 mLayer = 0;
				bool mInFrame = false;
				uint32 mW = 0, mH = 0;
				NkMat4f mOrtho;
				uint32 mBatchCount = 0, mVertCount = 0;
				// Le seul calcul de la projection 2D, partage par Begin() et SetViewSize().
				void ComputeOrtho(uint32 w, uint32 h, float32 cX, float32 cY, float32 zoom);

				uint32 PackColor(NkVec4f c) {
					uint8 r = (uint8)(c.x * 255);
					uint8 g = (uint8)(c.y * 255);
					uint8 b = (uint8)(c.z * 255);
					uint8 a = (uint8)(c.w * 255);
					return ((uint32)a << 24) | ((uint32)b << 16) | ((uint32)g << 8) | r;
				}

				void Flush();
				void PushQuad(NkVec2f tl, NkVec2f tr, NkVec2f br, NkVec2f bl, NkVec2f uvTL, NkVec2f uvTR, NkVec2f uvBR,
							  NkVec2f uvBL, NkVec4f color, NkTexHandle tex);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDER2D_H__
