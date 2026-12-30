/**
 * @file NkMaterial.h
 * @brief Le matériau manipulable (NkMaterial) qui réunit modèle et instance derrière des réglages enchaînés.
 * @details NKRenderer v4.0  (Materials/)
 *
 *          API Unreal-style : un seul objet manipulable qui encapsule template + instance.
 *
 *          Usage :
 *            auto* mat = NkMaterial::Create(renderer->GetMaterials(), "PBR");
 *            mat->SetAlbedo({1, 0, 0})->SetRoughness(0.3f)->SetMetallic(0.8f);
 *            mat->SetAlbedoMap(myTex);   // et NON SetTexture("albedo_map", ...)
 *
 *          ATTENTION (07/12/2026, mesure de NkRenduDessineProbe, critere L4) -- POUR LE PBR
 *          EN RASTER, SetAlbedo, SetRoughness et SetMetallic NE CHANGENT RIEN A L'ECRAN :
 *          pbr.frag.nksl lit l'albedo dans uObj.tint (= NkDrawCall3D::tint, multiplie par
 *          la texture « albedo ») et la rugosite, le metal dans NkDrawCall3D::roughness,
 *          ::metallic. Albedo 0,8 et 0,3 poses ici rendaient la meme valeur (0,1113, celle
 *          de l'albedo 1). Ces trois valeurs de l'instance ne servent qu'au traceur de
 *          chemins. Le choix est ecrit dans pbr.frag.nksl (« albedo, metallic et
 *          roughness RESTENT sur uObj ») : NKCraft pose les deux canaux, lire aussi
 *          uMat.albedo mettrait son albedo au carre. Pour le PBR : poser dc.tint,
 *          dc.roughness, dc.metallic. Le toon, lui, lit bien l'albedo de l'instance.
 *          (La ligne « render3D->Submit(mesh, mat, transform) » plus bas n'existe plus :
 *          Submit prend un NkDrawCall3D, dont dc.material = mat->GetInstHandle().)
 *
 *          ATTENTION -- CE COMMENTAIRE ENSEIGNAIT « albedo_map », ET CE CANAL N'EXISTE
 *          PAS. La liaison lit « albedo » (NkMaterialSystem.cpp:620) ; un nom inconnu est
 *          accepte sans un mot, stocke, et jamais lu -- le materiau retombe alors sur le
 *          BLANC 1x1 et rend un objet blanc parfaitement plausible. Mesure du 26/09 :
 *            SetAlbedoMap            -> « une texture est bien posee sur albedo »
 *            SetTexture("albedo_map")-> « REPLI BLANC : rien n'a ete pose sur albedo »
 *          Les canaux LUS sont : albedo, normal, orm, emissive, height, mask, matcap.
 *          Preferer les portes TYPEES (SetAlbedoMap, SetNormalMap, SetORMMap...) : elles
 *          suppriment la chaine, donc la faute.
 *            render3D->Submit(mesh, mat, transform);
 *
 *            NkMaterial::Destroy(mat);
 *
 *          Correspondance Unreal :
 *            NkMaterial                 ≈  UMaterialInstanceDynamic
 *            NkMaterial::Create(sys, t) ≈  UMaterialInstanceDynamic::Create(parent, outer)
 *            SetColor/SetFloat/SetTexture ≈ SetVectorParameterValue / SetScalarParameterValue
 * @note En PBR tramé, SetAlbedo, SetRoughness et SetMetallic ne changent rien à l'écran : voir la note du fichier.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMATERIAL_H__
#define __NKENTSEU_NKRENDERER_NKMATERIAL_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialSystem.h" // NkPBRParams, NkMaterialType, ...
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {

		class NkMaterialSystem;
		class NkMaterialInstance;
		enum class NkMaterialType : uint16;

		// =========================================================================
		// NkMaterial
		// =========================================================================
		class NkMaterial {
			public:
				// ── Création / Destruction ───────────────────────────────────────
				/// @brief type  : NK_MaterialType_PBR_Metallic, NK_MaterialType_Toon, NK_UNLIT, NK_MaterialType_Skin, …
				static NkMaterial *Create(NkMaterialSystem *sys, NkMaterialType type);
				/// @brief name  : nom du template builtin ("Default_PBR", "Default_Toon", …)
				static NkMaterial *Create(NkMaterialSystem *sys, const char *templateName);
				// M.4 Hierarchical Instances : cree un enfant heritant des params
				// du parent. Tout setter sur l'enfant marque ce champ overridé ;
				// tout setter sur le parent propage aux enfants non-overrides.
				// Le parent doit survivre tant qu'il a des enfants.
				static NkMaterial *CreateChild(NkMaterial *parent);
				static void Destroy(NkMaterial *&mat);

				~NkMaterial();

				// ── M.4 : Retrait d'overrides (re-link au parent) ────────────────
				/// @brief Apres ResetParameter, le param suit a nouveau le parent. No-op
				/// si pas de parent ou si pas un override actif.
				NkMaterial *ResetParameter(const char *name); // param nomme
				NkMaterial *ResetPBROverride(NkPBROverrideBit bit);
				NkMaterial *ResetToonOverride(NkToonOverrideBit bit);

				// ── Paramètres nommés (correspondent aux @param du shader) ───────
				/// @brief Ces méthodes correspondent à SetScalarParameterValue (UE) /
				/// SetFloat (Unity) : identifiées par le nom de la variable shader.
				NkMaterial *SetFloat(const char *name, float32 v);
				NkMaterial *SetVec2(const char *name, NkVec2f v);
				NkMaterial *SetVec3(const char *name, NkVec3f v);
				NkMaterial *SetVec4(const char *name, NkVec4f v);
				NkMaterial *SetColor(const char *name, NkVec4f c); // alias SetVec4
				NkMaterial *SetInt(const char *name, int32 v);
				NkMaterial *SetBool(const char *name, bool v);
				NkMaterial *SetTexture(const char *name, NkTexHandle t);

				/// @brief Wrappers inline zero-cost. SetScalarParameterValue prend un float,
				/// SetVectorParameterValue un NkVec4f (RGBA), SetTextureParameterValue
				/// une NkTexHandle. Convention UE5 : "Parameter" reference une variable
				/// declaree dans le shader via @param/@color.
				NkMaterial *SetScalarParameterValue(const char *name, float32 v) {
					return SetFloat(name, v);
				}

				NkMaterial *SetVectorParameterValue(const char *name, NkVec4f c) {
					return SetVec4(name, c);
				}

				NkMaterial *SetTextureParameterValue(const char *name, NkTexHandle t) {
					return SetTexture(name, t);
				}

				NkMaterial *SetStaticSwitchParameterValue(const char *name, bool b) {
					return SetBool(name, b);
				}

				// ── Raccourcis PBR (SetScalarParameterValue UE-style) ────────────
				NkMaterial *SetAlbedo(NkVec3f c, float32 a = 1.f);
				NkMaterial *SetAlbedoMap(NkTexHandle t);
				NkMaterial *SetNormalMap(NkTexHandle t, float32 strength = 1.f);
				NkMaterial *SetORMMap(NkTexHandle t); // AO+Roughness+Metallic
				NkMaterial *SetMetallic(float32 v);
				NkMaterial *SetRoughness(float32 v);
				NkMaterial *SetReflFloorBlend(float32 blend); // sol miroir : -1=Fresnel physique, [0..1]=voile stylise
															  /// @brief (cf. NkPBRParams::reflBlend)
				NkMaterial *SetEmissive(NkVec3f c, float32 strength = 1.f);
				NkMaterial *SetEmissiveMap(NkTexHandle t);
				NkMaterial *SetAOMap(NkTexHandle t);
				NkMaterial *SetSubsurface(float32 v, NkVec3f color = {1.f, 0.5f, 0.3f});
				NkMaterial *SetClearcoat(float32 v, float32 roughness = 0.f);
				NkMaterial *SetAnisotropy(float32 v);
				/// @brief LECTURE DES PARAMETRES DE SURFACE
				/// Dix setters existaient pour ZERO getter. Consequence mesuree : les
				/// applications ne pouvaient pas RELIRE ce qu elles avaient pose, donc
				/// elles doublaient l etat de leur cote -- NKCraft tient sa propre
				/// table nkvpProjMats et la repousse par le draw call a chaque image.
				/// Un etat double finit toujours par diverger, et c est alors le mauvais
				/// qui est lu.
				/// Relais purs vers NkMaterialInstance::GetPBR() : aucune copie, aucun
				/// cache. Sans instance, ils rendent le defaut de NkPBRParams -- la meme
				/// valeur que le GPU recevrait.
				NkVec3f GetAlbedo() const;
				float32 GetAlbedoAlpha() const;
				float32 GetMetallic() const;
				float32 GetRoughness() const;
				float32 GetAO() const;
				NkVec3f GetEmissive() const;
				float32 GetEmissiveStrength() const;
				float32 GetNormalStrength() const;
				float32 GetSubsurface() const;
				NkVec3f GetSubsurfaceColor() const;
				float32 GetClearcoat() const;
				float32 GetClearcoatRoughness() const;
				float32 GetAnisotropy() const;
				float32 GetSheen() const;
				float32 GetReflFloorBlend() const;

				NkMaterial *SetSheen(float32 v);

				// ── Raccourcis Toon / NPR ────────────────────────────────────────
				NkMaterial *SetToonThreshold(float32 v);
				NkMaterial *SetToonSmooth(float32 v);
				NkMaterial *SetToonShadow(NkVec3f color);
				NkMaterial *SetOutline(float32 width, NkVec3f color = {0, 0, 0});
				/// @brief RENDU DESSINE (07/12/2026), Toon seulement : aplats a
				/// palette (seuil de lumiere recue, couleur lineaire), encre d'ecran (px),
				/// decoupe alpha des plaques de feuilles. Cf. NkMaterialInstance.
				NkMaterial *SetToonPalette(const float32 *seuils, const NkVec3f *colors, uint32 n);
				NkMaterial *SetInk(float32 widthPx, NkVec3f color = {0, 0, 0}, float32 innerPx = 0.f);
				NkMaterial *SetAlphaCutout(float32 threshold);
				/// @brief (07/12/2026) aplats de palette exacts a l'ecran, meme en scene realiste.
				NkMaterial *SetExactColors(bool enabled);
				/// @brief (26/12/2026) lumiere indirecte des aplats (Toon a palette) : 0 aucune, 1 avant les bandes,
				/// 2 apres les bandes. Cf. NkMaterialInstance::SetToonIndirect.
				NkMaterial *SetToonIndirect(int32 mode, float32 gainSondes, float32 constantLevel);
				NkMaterial *SetRim(float32 intensity, NkVec3f color = {1, 1, 1});
				NkMaterial *SetSpecHardness(float32 v);
				NkMaterial *SetMatcapMap(NkTexHandle t);
				NkMaterial *SetMatcapStrength(float32 v);

				// ── M.1 v0 : Layered material (2 layers PBR + masque vColor) ───────
				NkMaterial *SetLayerBase(const NkPBRParams &p);
				NkMaterial *SetLayerTop(const NkPBRParams &p);
				NkMaterial *SetLayerMaskSource(int32 src); // 0=R 1=G 2=B 3=A
				/// @brief M.1 v1 : 8 couches simplifiees, masques parametriques (melange
				/// de materiaux du modeleur : etape 1, 11 aout).
				NkMaterial *SetLayerV1(int32 idx, const NkPBRLayer &layer);
				NkMaterial *SetLayerV1Mask(int32 idx, NkLayerMaskSource src, float32 k = 0.f);
				NkMaterial *SetLayerV1Count(int32 n);

				// ── Shadow overrides per-material (NkVSM v1) ──────────────────────
				/// @brief Permet a un materiau de specifier comment il interagit avec
				/// les shadow maps, en surcharge des defaults globaux.
				NkMaterial *SetReceiveShadow(bool b); // false = skip shadow sample
				/// @brief (06/12/2026) l'eau en deux passes (NkMaterialInstance::SetWaterTwoPasses)
				NkMaterial *SetWaterTwoPasses(bool b);
				NkMaterial *SetShadowBiasMul(float32 m);	// multiplicateur shadowBias
				NkMaterial *SetCastShadowAlphaTest(bool b); // V1 reserve : alpha-tested
				bool GetReceiveShadow() const;
				float32 GetShadowBiasMul() const;
				bool GetCastShadowAlphaTest() const;
				/// @brief RECEPTEUR D'OMBRE : la surface ne se peint pas, elle ne rend
				/// que l'OMBRE qu'elle recoit, en couverture. Sert a detourer un
				/// objet sur fond transparent sans qu'il paraisse flotter : on
				/// coupe le sol mais on garde l'ombre portee, qui lui donne du
				/// poids. Le sol garde ses proprietes d'eclairage -- c'est ce
				/// qui rend l'ombre juste plutot que decalquee.
				NkMaterial *SetShadowCatcher(bool b);
				bool GetShadowCatcher() const;

				// ── Triplanar projection (style UE5 World Aligned Texture) ─────────
				/// @brief Quand actif, la texture est projetee selon les 3 plans monde
				/// (XY/YZ/XZ) et blendee par |normal|. Donne des tiles VRAIMENT
				/// carrees independamment du scale/rotation du mesh, et sans
				/// seams sur les coins du cube. tileSizeMeters = taille en metres
				/// reels d'une tile (ex: 1.0 = 1m, 0.5 = 50cm). 0 = disabled,
				/// fallback UV classique du mesh.
				/// Affecte : albedo + ORM (AO/Roughness/Metallic) + normal map
				/// (via UDN blend a la UE5). Pas l'emissive (souvent decoratif).
				/// Cost : 3x sample par texture concernee (acceptable pour PBR).
				NkMaterial *SetTriplanarTileSize(float32 tileSizeMeters);
				float32 GetTriplanarTileSize() const;

				// ── Parallax occlusion (etape 3, 10 aout) ─────────────────────────
				/// @brief La carte de hauteur passe par SetTexture("height", t) ; l'echelle
				/// creuse les UV cote shader (0 = coupe, ~0.02-0.08 utile).
				NkMaterial *SetParallaxScale(float32 scale);
				/// @brief OMBRE D'UN OBJET TRANSPARENT : 0 pleine, 1 proportionnelle
				/// (tramage suivant l'opacite), 2 aucune. Cf. NkMaterialInstance.
				NkMaterial *SetTransShadowMode(uint32 mode);
				uint32 GetTransShadowMode() const;
				float32 GetParallaxScale() const;

				// ── État ──────────────────────────────────────────────────────────
				bool IsValid() const;
				NkRenderQueue GetQueue() const;
				const char *GetName() const;
				NkMaterialType GetType() const;

				/// @brief Handle de l'instance interne : utilisé pour NkDrawCall3D::material.
				NkMatInstHandle GetInstHandle() const;

				// ── Usage interne (NkRender3D/NkRender2D) ────────────────────────
				bool Bind(NkICommandBuffer *cmd, NkTextureLibrary *texLib);

			private:
				NkMaterial() = default;
				NkMaterial(const NkMaterial &) = delete;
				NkMaterial &operator=(const NkMaterial &) = delete;

				NkMaterialSystem *mSystem = nullptr;
				// Relais de lecture : rend les params de l instance, ou le defaut de
				// NkPBRParams si ce materiau n en a pas encore.
				const NkPBRParams &PBRRead() const;
				NkMaterialInstance *mInstance = nullptr;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMATERIAL_H__
