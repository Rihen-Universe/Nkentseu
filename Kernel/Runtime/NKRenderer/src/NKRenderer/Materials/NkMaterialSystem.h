/**
 * @file NkMaterialSystem.h
 * @brief Le système des matériaux : modèles et instances, catalogue PBR, NPR, débogage et matériaux sur mesure.
 * @details NKRenderer v4.0  (Materials/)
 *          Template + instance, catalogue PBR/NPR/Debug/Custom.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMATERIALSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKMATERIALSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Associative/NkHashMap.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// Type de matériau
		// =========================================================================
		/// @brief Le genre d'un matériau, qui choisit son shader et ses paramètres.
		enum class NkMaterialType : uint16 {
			/// @brief Réaliste
			NK_MaterialType_PBR_Metallic = 0,
			NK_MaterialType_PBR_Specular, ///< Matériau physique, flux spéculaire.
			NK_MaterialType_Archiviz, ///< Visualisation d'architecture.
			NK_MaterialType_Skin, ///< Peau.
			NK_MaterialType_Hair, ///< Cheveux.
			NK_MaterialType_Glass, ///< Verre.
			NK_MaterialType_Cloth, ///< Tissu.
			NK_MaterialType_Car_Paint, ///< Peinture de carrosserie.
			NK_MaterialType_Foliage, ///< Feuillage.
			NK_MaterialType_Water, ///< Eau.
			NK_MaterialType_Terrain, ///< Terrain.
			NK_MaterialType_Emissive, ///< Surface qui émet de la lumière.
			NK_MaterialType_Volume, ///< Volume.
			NK_MaterialType_Refl_Floor, ///< sol réfléchissant planaire (screen-space RT lookup)
			/// @brief Stylisé / NPR
			NK_MaterialType_Toon = 20,
			NK_MaterialType_Toon_Ink, ///< Dessin encré.
			NK_MaterialType_Anime, ///< Style d'animation japonaise.
			NK_MaterialType_Watercolor, ///< Aquarelle.
			NK_MaterialType_Sketch, ///< Croquis au crayon.
			NK_MaterialType_Pixel_Art, ///< Pixels apparents.
			NK_MaterialType_Flat, ///< Aplat sans éclairage.
			NK_MaterialType_Upbge_Eevee, ///< Matériau du rendu temps réel à la manière d'un moteur de modélisation.
			/// @brief Debug
			NK_MaterialType_Unlit = 60,
			NK_MaterialType_Debug_Normals, ///< Affiche les normales.
			NK_MaterialType_Debug_UV, ///< Affiche les coordonnées de texture.
			NK_MaterialType_Wireframe_Mat, ///< Fil de fer.
			NK_MaterialType_Debug_Depth, ///< Affiche la profondeur.
			NK_MaterialType_Debug_AO, ///< Affiche l'occlusion ambiante.
			/// @brief M.1 Material Layering : N couches PBR superposees avec masques.
			/// v0 = 2 layers (base + top), masque via vertex color.R.
			/// v1 = 8 layers (PBR simplifie : albedo+metallic+roughness) avec
			///      sources de masque variees (vColor.rgba, vUV.xy, constant,
			///      layer.albedo.a). Voir NkLayeredV1Params.
			NK_MaterialType_Layered = 80,
			NK_MaterialType_Layered_V1 = 81, ///< Matériau à huit couches.
			/// @brief Custom
			NK_MaterialType_Custom = 100,
			/// @brief Phase E : Materials 2D, meme NkMaterialSystem, vertex layout
			/// different (Vert2D : pos+uv+color+flags). Templates utilises par
			/// NkRender2D::DrawSpriteMat. Pas de CamUBO/ObjectUBO 3D ; au lieu :
			/// push constant ortho matrix + set=2 material UBO + set=0 tex.
			NK_MaterialType_Sprite_2D = 120,
			NK_MaterialType_Glow_2D = 121, ///< Lueur 2D.
		};

		/// @brief Helper : type 2D ou 3D ? Determine quel vertex layout / pipeline
		/// layout utiliser dans NkMaterialSystem::CompilePipeline.
		inline bool NkMaterialIsType2D(NkMaterialType t) {
			return (uint16)t >= 120 && (uint16)t < 200;
		}

		// (NkRenderQueue defini dans Core/NkRendererTypes.h)

		/// @brief Faces écartées à l'affichage.
		enum class NkCullMode : uint8 { NK_CullMode_Back = 0, NK_CullMode_Front, NK_CullMode_None };
		/// @brief Remplissage plein ou en fil de fer.
		enum class NkFillMode : uint8 { NK_FillMode_Solid = 0, NK_FillMode_Wireframe };

		// =========================================================================
		// Paramètres GPU (std140)
		// =========================================================================
		// ⚠ CETTE STRUCTURE EST PLEINE : 96 OCTETS, ET LE 96 CASCADE.
		// Mesure du 2026-08-27. Ce n'est pas une contrainte arbitraire, et le
		// prochain qui voudra ajouter un parametre de surface la rencontrera :
		//   - le padding est DEJA consomme : `reflFloorFaceMode` occupe l'ancien
		//     `_pad[0]`, precisement pour ne pas casser le layout std140 ;
		//   - la taille est REPRISE ailleurs : NkLayeredParams vaut 2 x 96 + 16
		//     = 208, et NkLayeredV1Params 336. Passer a 112 les change tous les
		//     deux, donc change aussi les shaders Layered ;
		//   - six shaders NkSL declarent ce bloc (PBR, Glass, CarPaint, Cloth,
		//     Emissive, Foliage) et doivent bouger EN MEME TEMPS, sous peine de
		//     lire des champs decales -- une erreur qui ne se voit pas a la
		//     compilation, seulement a l'ecran, et pas toujours.
		//
		// CE QUE CA A DEJA COUTE : il n'y avait pas de place pour un drapeau
		// disant « ce champ vient du materiau, pas de l'objet ». C'est pour cela
		// que le passage de uObj a uMat se fait en DEUX etapes invisibles
		// (l'application alimente l'instance, puis le shader la lit) au lieu d'un
		// arbitrage explicite.
		//
		// ⚠ ET LA TENTATION A EVITER : reutiliser un champ existant pour un
		// second sens. `clearcoat` le fait deja -- vernis en PBR, INDICE DE
		// REFRACTION en Verre, et son SIGNE porte une coche d'activation. Ce
		// detournement a cache pendant des mois un indice fige a 1,5, parce que
		// personne ne remplissait le champ et que 1,5 est du verre a vitre.
		// Un champ qui porte deux sens ne se voit jamais dans un test : il se voit
		// dans un rendu, des mois plus tard, chez quelqu'un qui ne saura pas quoi
		// en dire.
		/// @brief Les paramètres d'un matériau physique, tels que le shader les lit.
		struct alignas(16) NkPBRParams {
				NkVec4f albedo = {1, 1, 1, 1}; ///< Couleur de base.
				NkVec4f emissive = {0, 0, 0, 0}; ///< Couleur émise.
				float32 metallic = 0.f; ///< Métallicité.
				float32 roughness = 0.5f; ///< Rugosité.
				float32 ao = 1.f; ///< Occlusion ambiante.
				float32 emissiveStrength = 0.f; ///< Force de l'émission.
				float32 normalStrength = 1.f; ///< Force de la carte de normales.
				float32 clearcoat = 0.f; ///< Force du vernis.
				float32 clearcoatRough = 0.f; ///< Rugosité du vernis.
				float32 subsurface = 0.f; ///< Force de la diffusion sous la surface.
				NkVec4f subsurfaceColor = {1.f, 0.5f, 0.3f, 1.f}; ///< Couleur de la diffusion sous la surface.
				float32 anisotropy = 0.f; ///< Anisotropie.
				float32 sheen = 0.f; ///< Force du reflet rasant des tissus.
				/// @brief Champ specifique au sol miroir (NkPlanarReflectionSystem) :
				///   0.0 = NK_PlanarFaceMode_Front_Only (face arriere = discard)
				///   1.0 = NK_PlanarFaceMode_Back_Only  (face avant   = discard)
				///   2.0 = BOTH       (les deux faces avec leur RT respectif)
				/// Reutilise _pad[0] pour eviter de casser le layout std140 du UBO PBR
				/// (96 bytes total). Ignore par les autres shaders PBR/Toon/Anime.
				float32 reflFloorFaceMode = 0.f;
				/// @brief Modele de reflexion du sol miroir (shader ReflFloor) :
				///   -1        = FRESNEL PHYSIQUE (reflet ~4% de face -> 100% rasant,
				///               style UE5 ; le litBase garde le complement d'energie)
				///   [0..1]    = STYLISE (miroir ~90% a tout angle) avec INTENSITE DU
				///               VOILE litBase : 1 = voile plein (look historique),
				///               0 = reflet pur sans voile gris.
				/// Defaut 1.0 = comportement d'origine. Ignore par les autres shaders.
				float32 reflBlend = 1.f;
		};

		/// @brief M.1 v0 : 2 layers PBR superposes avec masque vertex-color.
		/// Layout std140 doit matcher EXACTEMENT le UBO LayeredUBO du shader
		/// layered.frag.vk.glsl (set=2 binding=8). Taille = 2 x 96 + 16 = 208 B.
		struct alignas(16) NkLayeredParams {
				NkPBRParams base; ///< layer 0 (mask=0)
				NkPBRParams top;  ///< layer 1 (mask=1)
				/// @brief Source du masque dans vColor : 0=R, 1=G, 2=B, 3=A.
				/// Roadmap v1 : 4=texture (necessitera un slot tMask supplementaire).
				int32 maskSource = 0;
				int32 _pad[3] = {}; ///< Bourrage d'alignement.
		};

		/// @brief M.1 v1 : 8 layers PBR-simplifies (albedo+metallic+roughness) avec
		/// masks parametriques. Sources de masque possibles (NkLayerMaskSource) :
		///   0=vColor.r 1=.g 2=.b 3=.a 4=vUV.x 5=vUV.y 6=constant 7=layer.albedo.a
		/// Layout std140 doit matcher LayeredV1UBO du shader layeredv1.frag.vk.glsl.
		struct alignas(16) NkPBRLayer {
				NkVec4f albedo = {1.f, 1.f, 1.f, 1.f}; ///< A : usage masque interne
				float32 metallic = 0.f; ///< Métallicité de la couche.
				float32 roughness = 0.5f; ///< Rugosité de la couche.
				float32 _pad0 = 0.f; ///< Bourrage d'alignement.
				float32 _pad1 = 0.f; ///< Bourrage d'alignement.
		}; // 32 bytes

		/// @brief D'où vient le masque qui mélange deux couches.
		enum NkLayerMaskSource : int32 {
			NK_LayerMaskSource_Vcolor_R = 0, ///< Rouge de la couleur des sommets.
			NK_LayerMaskSource_Vcolor_G = 1, ///< Vert de la couleur des sommets.
			NK_LayerMaskSource_Vcolor_B = 2, ///< Bleu de la couleur des sommets.
			NK_LayerMaskSource_Vcolor_A = 3, ///< Alpha de la couleur des sommets.
			NK_LayerMaskSource_UV_X = 4, ///< Première coordonnée de texture.
			NK_LayerMaskSource_UV_Y = 5, ///< Seconde coordonnée de texture.
			NK_LayerMaskSource_Constant = 6, ///< Valeur constante.
			NK_LayerMaskSource_Layer_Alpha = 7, ///< Alpha de la couche.
			// ── MASQUE PAR TEXTURE (2026-08-22) ──────────────────────────────
			/// @brief C'est le cas le PLUS COURANT chez Blender, et il manquait : les
			/// huit sources ci-dessus sont toutes procedurales ou par sommet.
			/// La carte se pose par `SetLayerV1MaskMap(t)` (alias de
			/// SetTexture("mask", t)) et se lit au binding 9 du set materiau.
			///
			/// Quatre canaux = quatre masques dans UNE seule texture : c'est
			/// ainsi qu'on empile huit couches sans huit chargements. Une couche
			/// designe son canal, pas sa texture.
			///
			/// ⚠️ Sans carte posee, le repli est le BLANC 1x1 : donc un masque a
			/// 1.0, donc la couche RECOUVRE tout. Ce n'est pas le neutre qu'on
			/// attendrait, et c'est voulu : le repli d'un slot MULTIPLIE est le
			/// blanc partout ailleurs dans ce fichier, et une couche qu'on a
			/// explicitement reglee sur « masque par texture » sans fournir de
			/// texture est une erreur d'auteur : mieux vaut qu'elle se VOIE.
			NK_LayerMaskSource_Tex_R = 8,
			NK_LayerMaskSource_Tex_G = 9, ///< Vert de la texture de masque.
			NK_LayerMaskSource_Tex_B = 10, ///< Bleu de la texture de masque.
			NK_LayerMaskSource_Tex_A = 11, ///< Alpha de la texture de masque.
		};

		/// @brief Total : 8*32 + 4*16 + 16 = 336 bytes. Bien sous 16 KiB UBO limit.
		struct alignas(16) NkLayeredV1Params {
				NkPBRLayer layers[8]; ///< Les huit couches.
				// Packed en ivec4/vec4 pour respecter std140 (arrays scalaires
				// gaspilleraient 12 bytes par element).
				int32 maskSources0[4] = {0, 0, 0, 0};	  ///< layers 0..3 (0 ignore)
				int32 maskSources1[4] = {0, 0, 0, 0};	  ///< layers 4..7
				float32 maskConstants0[4] = {0, 0, 0, 0}; ///< si source==CONSTANT
				float32 maskConstants1[4] = {0, 0, 0, 0}; ///< Constantes des masques.
				int32 numLayers = 1; ///< Nombre de couches employées.
				int32 _pad[3] = {}; ///< Bourrage d'alignement.
		};

		/// @brief Les paramètres d'un matériau de dessin animé, tels que le shader les lit.
		struct alignas(16) NkToonParams {
				NkVec4f albedoColor = {1.f, 1.f, 1.f, 1.f}; ///< couleur de base (SetAlbedo)
				NkVec4f shadowColor = {0.2f, 0.1f, 0.3f, 1.f}; ///< Couleur des ombres.
				float32 shadowThreshold = 0.3f; ///< Seuil entre lumière et ombre.
				float32 shadowSmooth = 0.05f; ///< Adoucissement de ce seuil.
				float32 outlineWidth = 2.f; ///< Épaisseur du contour.
				float32 rimIntensity = 0.5f; ///< Force de la lumière de bord.
				NkVec4f outlineColor = {0, 0, 0, 1}; ///< Couleur du contour.
				NkVec4f rimColor = {1, 1, 1, 1}; ///< Couleur de la lumière de bord.
				float32 specHardness = 32.f; ///< Dureté du reflet.
				float32 metallic = 0.f;		  ///< teinte spéculaire : 0=blanc, 1=albedo (effet métal cel)
				float32 matcapStrength = 0.f; ///< 0=aucun, 1=full matcap (binding=4)
				/// @brief Nombre de TONS de la rampe cel (14/10/2026) : 0 a 2 = deux tons
				/// (ombre / lumiere, l'ancien comportement exact) ; n > 2 = une ombre
				/// et n-1 paliers de lumiere entre shadowThreshold et N.L = 1, chacun
				/// adouci par shadowSmooth. Occupe l'ancien bourrage : la taille du
				/// bloc (et son pas std140) ne change pas.
				float32 bands = 0.f;
				// ── RENDU DESSINE (07/12/2026) ─────────────────
				// Membres AJOUTES EN QUEUE : les blocs ToonUBO de toonink.frag et
				// anime.frag (plus courts) en restent un prefixe exact, et un
				// materiau qui ne touche a rien les garde a zero = rendu d'avant.
				// dessin.x = nombre de bandes de la PALETTE (0 = rampe d'avant ;
				//            1..8 = aplats francs, voir palette[]) ;
				// dessin.y = SEUIL DE DECOUPE alpha (0 = aucune ; 0,5 = glTF MASK),
				//            lu par toon.frag ET par la passe DessinMasque ;
				// dessin.z = largeur du trait d'ENCRE en pixels (0 = pas d'encre) ;
				// dessin.w = largeur des traits INTERIEURS en pixels (0 = aucun).
				NkVec4f drawing = {0.f, 0.f, 0.f, 0.f}; ///< Réglages du dessin.
				/// @brief rgb = couleur de l'encre (lineaire), a = options (07/12/2026,
				/// rendu dessine) : 1 = rien, 2 = COULEURS EXACTES (SetExactColors).
				NkVec4f ink = {0.f, 0.f, 0.f, 1.f};
				/// @brief Bande k : rgb = couleur (lineaire), a = seuil de LUMIERE RECUE
				/// (0..1, croissant). La couleur d'un point est celle du plus haut
				/// seuil <= lumiere recue, calculee a chaque image depuis les
				/// lumieres de la scene (rien n'est cuit).
				NkVec4f palette[8] = {};
				// ── LUMIERE INDIRECTE DES APLATS (26/12/2026) : palette seulement ──
				// AJOUTE EN QUEUE, comme le rendu dessine : les blocs plus courts
				// (toonink, anime, dessinmasque) en restent un prefixe exact, et un
				// materiau qui ne l'appelle pas le garde a zero = rendu d'avant, au bit.
				// indirect.x = mode : 0 = aucun (le calcul d'avant, rien n'est lu) ;
				//              1 = AVANT les bandes (la lumiere recue + l'indirect,
				//                  puis le meme choix de bande : tout reste en aplats) ;
				//              2 = APRES les bandes (bande x couleur recue + indirect x
				//                  albedo : un fond doux sous les bandes, qui restent).
				// indirect.y = gain sur l'eclairement des sondes cuites (1 = tel quel,
				//              dans l'unite de l'intensite des lumieres de la scene) ;
				// indirect.z = niveau CONSTANT (blanc, en part de la lumiere recue)
				//              employe quand aucune sonde n'est liee ;
				// indirect.w = reserve (0).
				NkVec4f indirect = {0.f, 0.f, 0.f, 0.f}; ///< Réglages de la lumière indirecte.
		};

		// ═════════════════════════════════════════════════════════════════════
		//  LES GARDES DE TAILLE DES BLOCS UNIFORMES
		// ═════════════════════════════════════════════════════════════════════
		//
		// ⚠️ CE QU ELLES FONT, ET SURTOUT CE QU ELLES NE FONT PAS.
		//
		// Elles ne verifient PAS que la disposition est juste. Un bloc peut avoir
		// la bonne taille et ranger ses membres au mauvais endroit -- c est
		// exactement la faute mesuree le 22/08/2026 sur le bloc engendre par le
		// graphe de materiaux, ou `std140` placait un `vec3` a 16 pendant que HLSL
		// le placait a 4, pour une taille identique des deux cotes.
		//
		// Ce qu elles rendent IMPOSSIBLE, c est la derive SILENCIEUSE : ajouter,
		// retirer ou retyper un membre casse la COMPILATION. Il faut alors un
		// geste conscient pour remettre le nombre a jour, et ce geste est
		// l occasion de se demander si le shader d en face a bouge aussi.
		//
		// C est pour cela qu elles valent mieux qu un banc : elles cassent la
		// CONSTRUCTION, pas un controle qu il faut penser a lancer. La discipline
		// manuelle de ce fichier -- aucun membre `NkVec3f`, les vecteurs en
		// `NkVec4f`, les reels par groupes de quatre -- a tenu jusqu ici PARCE
		// QU ELLE ETAIT TENUE, pas parce qu elle etait garantie. Un `NkVec3f`
		// ajoute un jour de fatigue passerait sans un mot, et le pixel resterait
		// plausible.
		//
		// 📌 La vraie regle -- « tout membre vectoriel a un multiple de 16 »,
		// verifiee par la REFLEXION plutot que par une liste de nombres -- est
		// concue dans le ROADMAP de NKRenderer. Une liste se perime, une regle
		// non. Ceci est la parade du jour, pas la parade definitive.
		//
		// Chaque nombre ci-dessous est aussi ecrit dans un commentaire de la
		// structure correspondante. Ce n est PAS une redondance : le commentaire
		// explique, l assertion contraint. Un commentaire seul ment des la
		// premiere modification.
		static_assert(sizeof(NkPBRParams) == 96, "NkPBRParams a change de taille : le UBO du shader PBR doit suivre");
		static_assert(sizeof(NkPBRLayer) == 32, "NkPBRLayer a change de taille : layeredv1.frag doit suivre");
		static_assert(sizeof(NkLayeredParams) == 208, "NkLayeredParams a change de taille : layered.frag doit suivre");
		static_assert(sizeof(NkLayeredV1Params) == 336,
					  "NkLayeredV1Params a change de taille : layeredv1.frag doit suivre");
		// (07/12/2026) 96 -> 256 : + dessin, encre, palette[8] (toon.frag
		// et dessinmasque.frag suivent). Ancienne garde : sizeof(NkToonParams) == 96.
		// (26/12/2026) 256 -> 272 : + indirect (toon.frag suit ; les autres blocs Toon en restent un prefixe).
		// Garde d'avant : static_assert(sizeof(NkToonParams) == 256, ...).
		static_assert(sizeof(NkToonParams) == 272, "NkToonParams a change de taille : toon.frag doit suivre");

		// =========================================================================
		// Descripteur template
		// =========================================================================
		/// @brief La description d'un modèle de matériau : genre, états de rendu et shaders.
		struct NkMaterialTemplateDesc {
				NkMaterialType type = NkMaterialType::NK_MaterialType_PBR_Metallic; ///< Genre du matériau.
				NkRenderQueue queue = NkRenderQueue::NK_RenderQueue_Opaque; ///< File de rendu.
				NkBlendMode blendMode = NkBlendMode::NK_BlendMode_Opaque; ///< Mode de mélange.
				NkCullMode cullMode = NkCullMode::NK_CullMode_Back; ///< Faces écartées.
				NkFillMode fillMode = NkFillMode::NK_FillMode_Solid; ///< Remplissage.
				bool depthWrite = true; ///< Vrai pour écrire la profondeur.
				bool depthTest = true; ///< Vrai pour tester la profondeur.
				bool doubleSided = false; ///< Vrai pour afficher les deux faces.
				NkString name; ///< Nom du modèle.
				/// @brief Custom shaders (si type == NK_CUSTOM)
				NkString vertSrcGL, fragSrcGL;
				/// @brief Sources des shaders de sommets et de fragments pour la première interface.
				NkString vertSrcVK, fragSrcVK;
				NkString vertSrcDX11, fragSrcDX11; ///< Sources pour la deuxième.
				NkString vertSrcDX12, fragSrcDX12; ///< Sources pour la troisième.
				NkString vertSrcMSL, fragSrcMSL; ///< Sources pour la quatrième.
				NkString nkslSource; ///< Source NkSL commune.
		};

		// =========================================================================
		// M.4 Hierarchical Instances : bitfields des champs overridés
		// =========================================================================
		/// @brief Quand un enfant override un champ, le bit correspondant est set dans
		/// mPBROverrideMask / mToonOverrideMask. Les setters parents propagent
		/// alors uniquement aux enfants dont le bit n'est PAS set (live link).
		/// Pour les params nommés (SetFloat/SetVec/SetTexture), on utilise un
		/// mOverrideParamNames (linear scan, set petit).
		enum NkPBROverrideBit : uint32 {
			NK_PBROverrideBit_Albedo = 1u << 0, ///< La couleur de base est surchargée.
			NK_PBROverrideBit_Emissive = 1u << 1, ///< L'émission est surchargée.
			NK_PBROverrideBit_Metallic = 1u << 2, ///< La métallicité est surchargée.
			NK_PBROverrideBit_Roughness = 1u << 3, ///< La rugosité est surchargée.
			NK_PBROverrideBit_AO = 1u << 4, ///< L'occlusion ambiante est surchargée.
			NK_PBROverrideBit_Normal_Str = 1u << 5, ///< La force des normales est surchargée.
			NK_PBROverrideBit_Clearcoat = 1u << 6, ///< Le vernis est surchargé.
			NK_PBROverrideBit_Subsurface = 1u << 7, ///< La diffusion sous la surface est surchargée.
			NK_PBROverrideBit_Anisotropy = 1u << 8, ///< L'anisotropie est surchargée.
			NK_PBROverrideBit_Sheen = 1u << 9, ///< Le reflet rasant est surchargé.
			NK_PBROverrideBit_Refl_Floor = 1u << 10, ///< Le reflet au sol est surchargé.
		};

		/// @brief Les valeurs de dessin animé surchargées par une instance.
		enum NkToonOverrideBit : uint32 {
			NK_ToonOverrideBit_Albedo = 1u << 0, ///< La couleur de base.
			NK_ToonOverrideBit_Shadow_Th = 1u << 1, ///< Le seuil d'ombre.
			NK_ToonOverrideBit_Shadow_Smooth = 1u << 2, ///< L'adoucissement de l'ombre.
			NK_ToonOverrideBit_Shadow_Color = 1u << 3, ///< La couleur d'ombre.
			NK_ToonOverrideBit_Outline = 1u << 4, ///< Le contour.
			NK_ToonOverrideBit_Rim = 1u << 5, ///< La lumière de bord.
			NK_ToonOverrideBit_Spec = 1u << 6, ///< Le reflet.
			NK_ToonOverrideBit_Matcap = 1u << 7, ///< La capture de matière.
			NK_ToonOverrideBit_Bands = 1u << 8, ///< Les bandes de couleur.
			/// @brief (07/12/2026) palette, encre et decoupe : un seul bit,
			/// ils se reglent ensemble (le « rendu dessine » d'un materiau).
			NK_ToonOverrideBit_Dessin = 1u << 9,
			/// @brief (26/12/2026) la lumiere indirecte des aplats (SetToonIndirect).
			NK_ToonOverrideBit_Indirect = 1u << 10,
		};

		// =========================================================================
		// NkMaterialInstance
		// =========================================================================
		class NkMaterialSystem;

		// (16/10/2026, peau du patient) LES ZONES D'UN ATLAS DE PEAU. Une ellipse dans
		// l'espace UV de la texture du materiau : (centre u, centre v, demi-axe u,
		// demi-axe v) ; un demi-axe <= 0 : la zone n'existe pas (le defaut). C'est une
		// propriete de l'ATLAS (ou la texture range les levres et l'oeil), donc du
		// materiau, pas du personnage ni de son etat. Lue par le nuanceur Skin
		// (NkRender3D::FlushSkinned la copie dans le bloc objet du sous-maillage) :
		//   mucosa : les levres -- la ou la cyanose et la paleur se voient d'abord ;
		//   eye    : l'ile de l'oeil -- cornee humide (reflet net), sclere (ictere).
		// Pas dans le UBO PBR (plein a 96 octets), comme mReceiveShadow.
		// skinByColor : l'atlas MELE la peau et autre chose (le corps Rocketbox porte
		// les mains ET les vetements, la tete les cheveux peints) ; la peau s'y
		// reconnait alors a sa couleur, texel par texel. Faux (defaut) : tout le
		// materiau est peau, comme avant.
		// skinRefR, skinRefG : (16/10, 12 h 50) LA COULEUR DE CETTE PEAU-LA, en chromaticite
		// (r, v) de la racine de la couleur lineaire (l'espace du test du nuanceur). Nulles :
		// le test large (toutes les peaux). Posees : seuls les texels proches de CETTE peau
		// (rayon 0,05) le sont -- le t-shirt orange du garcon Rocketbox (0,55 ; 0,27) passait
		// le test large, sa peau est a (0,48 ; 0,29).
		/// @brief Les zones d'une peau qui ne se rendent pas comme le reste.
		struct NkSkinZones {
				NkVec4f mucosa = {0.f, 0.f, 0.f, 0.f}; ///< Couleur et force des muqueuses.
				NkVec4f eye = {0.f, 0.f, 0.f, 0.f}; ///< Couleur et force des yeux.
				bool skinByColor = false; ///< Vrai pour reconnaître la peau par sa couleur.
				float32 skinRefR = 0.f; ///< Rouge de la couleur de peau de référence.
				float32 skinRefG = 0.f; ///< Vert de la couleur de peau de référence.
		};

		/// @brief Le nombre d'épaisseurs de la table d'une peau.
		constexpr uint32 kNkSkinTransmissionSamples = 48u;

		/// @brief (01/01/2027) CE QU'UNE PEAU LAISSE PASSER, selon l'épaisseur du corps : la table que lit la passe de la peau
		///        (Shaders/SkinTransmission). Une matière qui la porte est dessinée une seconde fois, en addition.
		/// @details Rangement std140 du bloc SkinUBO de skintransmission.frag.nksl : l'un ne change pas sans l'autre.
		///          Le corps derrière chaque sommet, son épaisseur et la face où la lumière entre, voyage dans
		///          NkVertex3D::uv2.y (NkPackSkinExit) ; 0 : non mesuré, rien ne traverse.
		struct alignas(16) NkSkinTransmission {
				float32 minMm = 0.25f; ///< Épaisseur du premier échantillon (millimètres).
				float32 maxMm = 40.f; ///< Épaisseur du dernier ; les échantillons suivent une progression géométrique.
				float32 strength = 1.f; ///< Facteur de la lumière qui traverse ; 1 : la valeur physique.
				float32 normalStrength = 1.f; ///< Force de la carte de normales, recopiée de la matière à l'envoi.
				NkVec4f width = {0.40f, 0.20f, 0.12f, 0.f}; ///< Largeur du Lambert élargi, par canal ; 0 : un Lambert.
				NkVec4f transmitted[kNkSkinTransmissionSamples] = {}; ///< Couleur transmise (sRGB linéaire).
				NkVec4f reflected[kNkSkinTransmissionSamples] = {}; ///< Couleur renvoyée, rapportée à un corps épais.
		};

		/// @brief Range le corps derrière un sommet dans un seul réel (NkVertex3D::uv2.y), un entier de 24 bits exact.
		/// @details NkSkinUnpackExit (Include/NkSkinTransmission.glsli) le relit au sommet, avant l'interpolation.
		/// @param thicknessMm L'épaisseur, en millimètres, rangée de 0,25 à 40 à 2 % près ; 0 ou moins : non mesurée.
		/// @param exit La normale moyenne de la face opposée ; sa longueur, de 0 à 1, dit si ces normales s'accordent.
		/// @return La valeur à poser dans uv2.y.
		float32 NkPackSkinExit(float32 thicknessMm, const NkVec3f &exit);

		/// @brief Le nombre d'azimuts et d'anneaux où les paupières d'un œil sont décrites.
		constexpr uint32 kNkEyeLidAngles = 32u;
		constexpr uint32 kNkEyeSkyRings = 8u;

		/// @brief (01/01/2027) UN ŒIL : ce que lit la passe de l'œil (Shaders/EyeSurface). Une matière qui le porte est
		///        dessinée une seconde fois, et cette fois remplace la couleur du PBR.
		/// @details Rangement std140 du bloc EyeUBO de eyesurface.frag.nksl : l'un ne change pas sans l'autre. Les longueurs
		///          sont dans l'espace de l'objet, puis en millimètres de l'œil (`gaze.w` passe des unes aux autres).
		struct alignas(16) NkEyeSurface {
				NkVec4f center = {0.f, 0.f, 0.f, 1.f}; ///< .xyz le centre du globe ; .w son rayon en millimètres de l'œil.
				NkVec4f gaze = {0.f, 0.f, 1.f, 1000.f}; ///< .xyz l'axe du regard ; .w millimètres de l'œil par unité d'objet.
				NkVec4f up = {0.f, 1.f, 0.f, 5.85f}; ///< .xyz le haut, normal au regard ; .w le rayon de l'iris (mm).
				NkVec4f cornea = {7.77f, -0.18f, 3.66f, 1.336f}; ///< Rayon, conique, hauteur de l'apex sur l'iris (mm), indice.
				NkVec4f relief = {0.f, 1.f, 1.f, 1.f}; ///< Hauteur basse et étendue (mm) ; ambiance sous la cornée ; côté du nez.
				NkVec4f film = {0.021f, 0.10f, 0.45f, 0.f}; ///< Reflet de face ; rayon d'une lampe (m) ; ligne de larmes (mm).
				NkVec4f lidColor = {0.3f, 0.15f, 0.1f, 0.f}; ///< .xyz la couleur de la peau des paupières (linéaire).
				NkVec4f lids[kNkEyeLidAngles] = {}; ///< .x l'angle du bord de la paupière ; .y, .z sa hauteur à 1 et 3 mm (mm).
				NkVec4f sky[kNkEyeLidAngles * kNkEyeSkyRings] = {}; ///< .x la part de ciel visible, du centre au bord.
		};

		/// @brief (01/01/2027) DES POILS : ce que lit la passe des poils (Shaders/HairStrands). Une matière qui la porte ne passe
		///        plus par le PBR : chaque poil est un ruban tourné vers la caméra, jamais plus mince qu'un pixel, dont
		///        l'opacité compense la largeur ajoutée.
		/// @details Rangement std140 du bloc HairUBO des nuanceurs hairstrands : l'un ne change pas sans l'autre. Le maillage
		///          porte le poil ainsi : `tangent` son sens, `normal` celle de la peau sous lui, `uv.x` le bord (0 ou 1),
		///          `uv.y` la place de la racine (0) à la pointe (1), `uv2.x` le demi-diamètre en unités de l'objet,
		///          `color` une part de la teinte. La file transparente seule les dessine : l'opacité du matériau est sous 1.
		struct alignas(16) NkHairStrands {
				NkVec4f tint = {0.02f, 0.012f, 0.008f, 1.f}; ///< .xyz la couleur (linéaire) ; .w facteur du diamètre.
				NkVec4f shine = {0.24f, 0.05f, 1.f, 0.046f}; ///< Largeur du reflet, son décalage (rad), sa force, reflet de face.
				NkVec4f cover = {0.5f, 0.35f, 0.f, 0.f}; ///< .x demi-largeur minimale (pixels) ; .y ombre des poils à la racine.
		};

		/// @brief Une instance d'un modèle de matériau, avec ses propres valeurs.
		class NkMaterialInstance {
			public:
				/// @brief Donne à la matière la table de sa peau, ou la retire.
				/// @param table La table, recopiée ; nul : plus de passe de la peau, le dessin d'avant au bit près.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetSkinTransmission(const NkSkinTransmission *table);

				/// @brief La matière porte-t-elle une table de peau ?
				/// @return Vrai si la passe de la peau la dessine.
				bool HasSkinTransmission() const {
					return mHasSkin;
				}

				/// @brief Fait de la matière un œil, ou le retire.
				/// @param eye L'œil, recopié ; nul : plus de passe de l'œil, le dessin d'avant au bit près.
				/// @param iris La carte de l'iris : couleur en sRGB, hauteur dans l'alpha.
				/// @param light La table de la lumière sous la cornée, en flottants.
				/// @param sclera La carte du blanc de l'œil : couleur en sRGB, relief dans l'alpha.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetEyeSurface(const NkEyeSurface *eye, NkTexHandle iris, NkTexHandle light, NkTexHandle sclera);
				/// @brief Fait de la matière des poils, ou les retire.
				/// @param hair Les poils, recopiés ; nul : plus de passe des poils, le dessin d'avant au bit près.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetHairStrands(const NkHairStrands *hair);

				/// @brief (16/10/2026) Les zones de l'atlas de peau (voir NkSkinZones).
				NkMaterialInstance *SetSkinZones(const NkSkinZones &z) {
					mSkinZones = z;
					return this;
				}

				/// @brief Les zones de peau de l'instance.
				/// @return Les zones.
				const NkSkinZones &GetSkinZones() const {
					return mSkinZones;
				}

				/// @brief La poignée de l'instance.
				/// @return La poignée.
				NkMatInstHandle GetHandle() const {
					return mHandle;
				}

				/// @brief Fixe la couleur de base.
				/// @param c Couleur.
				/// @param a Opacité.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetAlbedo(NkVec3f c, float32 a = 1.f);
				/// @brief Fixe la carte de couleur.
				/// @param t Texture.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetAlbedoMap(NkTexHandle t);
				/// @brief Fixe la carte de normales.
				/// @param t Texture.
				/// @param str Force.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetNormalMap(NkTexHandle t, float32 str = 1.f);
				/// @brief Fixe la carte d'occlusion, rugosité et métal.
				/// @param t Texture.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetORMMap(NkTexHandle t);
				/// @brief Fixe la métallicité.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetMetallic(float32 v);
				/// @brief Fixe la rugosité.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetRoughness(float32 v);
				/// @brief Fixe l'émission.
				/// @param c Couleur.
				/// @param str Force.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetEmissive(NkVec3f c, float32 str = 1.f);
				/// @brief Fixe la carte d'émission.
				/// @param t Texture.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetEmissiveMap(NkTexHandle t);
				/// @brief Fixe la carte d'occlusion ambiante.
				/// @param t Texture.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetAOMap(NkTexHandle t);
				/// @brief Fixe la diffusion sous la surface.
				/// @param v Force.
				/// @param color Couleur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetSubsurface(float32 v, NkVec3f color);
				/// @brief Fixe le vernis.
				/// @param v Force.
				/// @param rough Rugosité.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetClearcoat(float32 v, float32 rough);
				/// @brief Fixe l'anisotropie.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetAnisotropy(float32 v);
				/// @brief Fixe le reflet rasant.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetSheen(float32 v);
				/// @brief Fixe le seuil d'ombre du dessin animé.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetToonThreshold(float32 v);
				/// @brief Fixe l'adoucissement de l'ombre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetToonSmooth(float32 v);
				/// @brief Fixe la couleur d'ombre.
				/// @param c Couleur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetToonShadowColor(NkVec3f c);
				/// @brief Fixe le contour.
				/// @param w Épaisseur.
				/// @param color Couleur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetOutline(float32 w, NkVec3f color);
				/// @brief Fixe la lumière de bord.
				/// @param intensity Force.
				/// @param color Couleur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetRim(float32 intensity, NkVec3f color);
				/// @brief Fixe la dureté du reflet.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetSpecHardness(float32 v);
				/// @brief Fixe la carte de capture de matière.
				/// @param t Texture.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetMatcapMap(NkTexHandle t);
				/// @brief Fixe la force de la capture de matière.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetMatcapStrength(float32 v);
				/// @brief Contour par COQUE INVERSEE, pour tout materiau (PBR, peau, tissu,
				/// Toon) : largeur en unites du contour toon, couleur du trait.
				/// w <= 0 retire la coque.
				NkMaterialInstance *SetHullOutline(float32 w, NkVec3f c);
				/// @brief (06/12/2026) L'EAU EN DEUX PASSES : une instance d'un gabarit en file
				/// TRANSPARENTE (le Verre) est dessinee par EauTransmission (fusion multiplicative : fond x teinte^2 x
				/// 0,96 x (1 - F)) puis EauSurface (additive : F x ciel + soleil), au lieu du melange alpha du Verre.
				/// Faux (le defaut) : le dessin d'avant, au bit (les deux pipelines ne sont meme pas compiles).
				NkMaterialInstance *SetWaterTwoPasses(bool b);
				/// @brief Rampe cel a n tons (Toon) : 2 = ombre/lumiere ; 3 a 5 = paliers.
				NkMaterialInstance *SetToonBands(float32 n);
				/// @brief ── RENDU DESSINE (07/12/2026) : Toon seulement ──
				/// Palette d'aplats : n bandes (seuil de lumiere recue croissant,
				/// couleur LINEAIRE). n = 0 retire la palette (rampe d'avant).
				NkMaterialInstance *SetToonPalette(const float32 *seuils, const NkVec3f *colors, uint32 n);
				/// @brief Trait d'ENCRE d'ecran (passes DessinMasque + DessinEncre) : largeur
				/// du contour en pixels, couleur lineaire, largeur des traits
				/// interieurs en pixels (0 = aucun). widthPx <= 0 retire l'encre.
				NkMaterialInstance *SetInk(float32 widthPx, NkVec3f color, float32 innerPx = 0.f);
				/// @brief Decoupe alpha (feuilles en plaques) : texel d'albedo d'alpha < seuil
				/// ecarte, dans le rendu ET dans le masque d'encre. 0 = aucune.
				NkMaterialInstance *SetAlphaCutout(float32 threshold);
				/// @brief (07/12/2026) COULEURS EXACTES (Toon a palette) : les aplats de ce materiau sortent
				/// tels quels a l'ecran meme dans une scene realiste (ni courbe, ni exposition, ni halo, ni SSAO :
				/// pp_tonemap reconnait ses pixels a l'alpha HDR + 1). Sans palette, sans effet. encre.a = 2.
				NkMaterialInstance *SetExactColors(bool enabled);
				/// @brief (26/12/2026) LUMIERE INDIRECTE DES APLATS (Toon a palette ; sans palette, sans effet) :
				/// mode 0 = aucune (le defaut, le rendu d'avant au bit), 1 = AVANT les bandes (elle s'ajoute a
				/// la lumiere recue avant le choix de la bande), 2 = APRES les bandes (indirect x albedo ajoute
				/// sous les bandes). L'indirect est l'eclairement des sondes cuites x `gainSondes` quand des
				/// sondes sont liees (NkRender3D::SetSondes), sinon `constantLevel` (blanc, en part de la
				/// lumiere recue). Mode hors de 0..2 : ramene a 0.
				NkMaterialInstance *SetToonIndirect(int32 mode, float32 gainSondes, float32 constantLevel);
				/// @brief Fixe un paramètre nommé de type nombre.
				/// @param n Nom du paramètre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetFloat(const NkString &n, float32 v);
				/// @brief Fixe un paramètre nommé de type vecteur à deux composantes.
				/// @param n Nom du paramètre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetVec2(const NkString &n, NkVec2f v);
				/// @brief Fixe un paramètre nommé de type vecteur à trois composantes.
				/// @param n Nom du paramètre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetVec3(const NkString &n, NkVec3f v);
				/// @brief Fixe un paramètre nommé de type vecteur à quatre composantes.
				/// @param n Nom du paramètre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetVec4(const NkString &n, NkVec4f v);
				/// @brief Fixe un paramètre nommé de type couleur.
				/// @param n Nom du paramètre.
				/// @param c Couleur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetColor(const NkString &n, NkVec4f c);
				/// @brief Fixe un paramètre nommé de type entier.
				/// @param n Nom du paramètre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetInt(const NkString &n, int32 v);
				/// @brief Fixe un paramètre nommé de type booléen.
				/// @param n Nom du paramètre.
				/// @param v Valeur.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetBool(const NkString &n, bool v);
				/// @brief Fixe un paramètre nommé de type texture.
				/// @param n Nom du paramètre.
				/// @param t Texture.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetTexture(const NkString &n, NkTexHandle t);

				/// @brief Sol miroir : mode d'affichage des faces (0=FrontOnly, 1=BackOnly,
				/// 2=Both). Lu par le shader ReflFloor via uFloor.reflFloorFaceMode.
				NkMaterialInstance *SetReflFloorFaceMode(int32 mode);

				/// @brief Sol miroir : modele de reflexion (cf. NkPBRParams::reflBlend).
				///   -1 = Fresnel physique ; [0..1] = stylise avec intensite du
				///   voile litBase (1 = look historique, 0 = reflet pur).
				NkMaterialInstance *SetReflFloorBlend(float32 blend);

				/// @brief M.1 v0 : Layered material setters
				NkMaterialInstance *SetLayerBase(const NkPBRParams &p);
				/// @brief Fixe la couche supérieure d'un matériau en couches.
				/// @param p Paramètres de la couche.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetLayerTop(const NkPBRParams &p);
				/// @brief Choisit d'où vient le masque des couches.
				/// @param src Source du masque.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetLayerMaskSource(int32 src); // 0=R 1=G 2=B 3=A
				/// @brief Fixe les paramètres du matériau à deux couches.
				/// @param l Paramètres.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetLayered(const NkLayeredParams &l);

				/// @brief M.1 v1 : Layered N=8 setters
				NkMaterialInstance *SetLayeredV1(const NkLayeredV1Params &l);
				/// @brief Fixe une des huit couches.
				/// @param idx Rang de la couche.
				/// @param layer Paramètres.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetLayerV1(int32 idx, const NkPBRLayer &layer);
				/// @brief Fixe le masque d'une des huit couches.
				/// @param idx Rang de la couche.
				/// @param src Source du masque.
				/// @param k Valeur constante.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetLayerV1Mask(int32 idx, NkLayerMaskSource src, float32 k = 0.f);
				/// @brief Carte de masque partagee par toutes les couches qui choisissent
				/// une source NK_LAYER_MASK_TEX_*. Un seul slot, quatre canaux.
				NkMaterialInstance *SetLayerV1MaskMap(NkTexHandle t);
				/// @brief Fixe le nombre de couches employées.
				/// @param n Nombre.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *SetLayerV1Count(int32 n);

				/// @brief Le modèle dont vient l'instance.
				/// @return La poignée du modèle.
				NkMatHandle GetTemplate() const {
					return mTemplate;
				}

				/// @brief La file de rendu de l'instance.
				/// @return La file.
				NkRenderQueue GetQueue() const;

				/// @brief Dit si des valeurs n'ont pas encore été envoyées à la carte.
				/// @return Vrai si oui.
				bool IsDirty() const {
					return mDirty;
				}

				/// @brief Note que les valeurs ont été envoyées.
				void MarkClean() {
					mDirty = false;
				}

				/// @brief Le jeu de liaisons de l'instance.
				/// @return La poignée.
				NkDescSetHandle GetDescSet() const {
					return mDescSet;
				}

				/// @brief Les paramètres physiques.
				/// @return Les paramètres.
				const NkPBRParams &GetPBR() const {
					return mPBR;
				}

				/// @brief Les paramètres de dessin animé.
				/// @return Les paramètres.
				const NkToonParams &GetToon() const {
					return mToon;
				}

				/// @brief Les paramètres à deux couches.
				/// @return Les paramètres.
				const NkLayeredParams &GetLayered() const {
					return mLayered;
				}

				/// @brief Les paramètres à huit couches.
				/// @return Les paramètres.
				const NkLayeredV1Params &GetLayeredV1() const {
					return mLayeredV1;
				}

				// ── M.4 Hierarchical Instances ───────────────────────────────────
				/// @brief L'instance parente.
				/// @return L'instance, ou nul.
				NkMaterialInstance *GetParent() const {
					return mParent;
				}

				/// @brief Le nombre d'instances filles.
				/// @return Le compte.
				uint32 GetChildCount() const {
					return (uint32)mChildren.Size();
				}

				/// @brief Retire l'override sur un champ PBR/Toon (re-link au parent pour
				/// ce champ). No-op si pas de parent ou si bit non set.
				NkMaterialInstance *ResetPBROverride(NkPBROverrideBit bit);
				/// @brief Annule une surcharge de dessin animé et reprend la valeur d'origine.
				/// @param bit La valeur concernée.
				/// @return L'instance, pour chaîner les réglages.
				NkMaterialInstance *ResetToonOverride(NkToonOverrideBit bit);
				/// @brief Retire l'override sur un param nomme (Float/Vec/Tex/etc.). Le param
				/// est synchronise depuis le parent au prochain BindInstance.
				NkMaterialInstance *ResetNamedOverride(const NkString &name);

			private:
				friend class NkMaterialSystem;
				friend class NkMaterial; // setters/getters shadow override + autres
				friend class NkRender3D; // lit mReceiveShadow/mShadowBiasMul

				// M.4 : propage un changement d'un champ PBR aux enfants non-overrides
				// (recursivement). Le bit indique quel champ a change ; les enfants
				// qui n'ont PAS marque ce bit comme override resyncent leur valeur
				// depuis ce parent.
				void PropagatePBRField(uint32 bit);
				void PropagateToonField(uint32 bit);
				// Resync TOUT le mLayered (les Layered sont consideres en bloc).
				void PropagateLayered();
				// Resync un param nomme aux enfants non-overrides (par nom).
				void PropagateNamedParam(const NkString &name);
				// Helper : check si un param nomme est dans la liste d'overrides
				bool IsNamedOverridden(const NkString &name) const;
				void AddNamedOverride(const NkString &name);
				// Helpers unifies appeles par les setters : set local + marque
				// override si on est un enfant + propage aux enfants.
				void MarkPBRChanged(uint32 bit);
				void MarkToonChanged(uint32 bit);
				void MarkLayeredChanged();
				void MarkNamedChanged(const NkString &name);
				// Helper interne : copie un param nomme du parent vers ce param
				// (utilise pour syncFromParent).
				void CopyNamedFromParent(const NkString &name);
				// Helper : dedup + assign d'un Param non-tex par (name, kind)
				struct Param;
				bool DedupNamedParam(const Param &src);

				NkMatInstHandle mHandle;
				NkMatHandle mTemplate;
				NkDescSetHandle mDescSet;
				NkBufferHandle mUBO;
				bool mDirty = true;
				NkPBRParams mPBR;
				// (01/01/2027) LA PASSE DE LA PEAU : sa table, son tampon et son jeu de liaisons. Le tampon et le jeu ne
				// naissent qu'avec la première table ; ceux du PBR ne changent jamais.
				bool mHasSkin = false;
				bool mSkinDirty = false;
				NkSkinTransmission mSkin;
				NkBufferHandle mSkinUBO;
				NkDescSetHandle mSkinDescSet;
				// (01/01/2027) LA PASSE DE L'ŒIL : même principe, un tampon et un jeu à elle.
				bool mHasEye = false;
				bool mEyeDirty = false;
				NkEyeSurface mEye;
				NkTexHandle mEyeTextures[3]; // iris, lumière, blanc
				NkBufferHandle mEyeUBO;
				NkDescSetHandle mEyeDescSet;
				// (01/01/2027) LA PASSE DES POILS, pareillement ; aucune texture à elle.
				bool mHasHair = false;
				bool mHairDirty = false;
				NkHairStrands mHair;
				NkBufferHandle mHairUBO;
				NkDescSetHandle mHairDescSet;
				NkToonParams mToon;
				// COQUE DEMANDEE (14/10/2026) : SetHullOutline() appele sur CETTE
				// instance. La coque inversee (FlushToonOutline) ne se trace que
				// sur cette demande explicite, pour tout materiau : le defaut
				// NkToonParams::outlineWidth (2) et les SetOutline existants
				// (NKCraft, NkMaterialLibrary) ne l'arment pas.
				bool mOutlineRequested = false;
				// (06/12/2026) SetWaterTwoPasses : l'eau dessinee en deux passes (NkRender3D)
				bool mWaterTwoPasses = false;
				NkLayeredParams mLayered;	  // M.1 v0 : utilise si type == NK_MaterialType_Layered
				NkLayeredV1Params mLayeredV1; // M.1 v1 : utilise si type == NK_MaterialType_Layered_V1
				// NkVSM v1 (2026-05-23) : overrides shadow per-material.
				// Lus par NkRender3D pour propager dans ObjBlock.shadowOverrides.
				// Pas dans le UBO PBR (qui est plein std140 96B) pour eviter
				// un refactor cross-shader. Public via friend class NkMaterial
				// qui expose les setters/getters.
				bool mReceiveShadow = true;
				bool mCastShadowAlphaTest = false;
				NkSkinZones mSkinZones; // (16/10/2026) voir NkSkinZones
				// OMBRE D'UN OBJET TRANSPARENT (12 aout, demande de Rihen : « on
				// peut construire tout ca comme option de l'opacite ») :
				//   0 = PLEINE : l'ombre ignore l'opacite (etat historique)
				//   1 = PROPORTIONNELLE : tramage dans la passe d'ombre, la densite
				//                         suit l'opacite : un objet a 0.35 ne bloque
				//                         que 35 % de la lumiere (« Hashed » de
				//                         Blender, dither d'Unity). Le filtrage PCF
				//                         lisse le bruit, aucun tampon en plus.
				//   2 = AUCUNE : l'objet ne projette rien.
				// La 4e voie, l'ombre COLOREE (un verre rouge tache le sol en
				// rouge), demande un tampon d'ombre en couleur : chantier a part.
				uint32 mTransShadowMode = 1;
				float32 mShadowBiasMul = 1.0f;
				// RECEPTEUR D'OMBRE (shadow catcher, 2026-08-05) : la surface ne
				// se peint PAS, elle ne rend que l'OMBRE qu'elle recoit, en
				// COUVERTURE. C'est ce qui permet de detourer un objet sur fond
				// transparent sans qu'il paraisse flotter -- couper le sol
				// emporterait son ombre, puisqu'elle est projetee dessus.
				// Sort la couleur d'ombre avec alpha = 1 - eclairement relatif.
				// Passe au shader par ObjBlock.shadowOverrides.y.
				bool mShadowCatcher = false;

				// 2026-05-24 : Triplanar projection (style UE5 World Aligned
				// Texture). tileSize en metres reels (converti en units via
				// metersPerUnit dans le shader). 0 = disabled, UV classique
				// depuis le mesh est utilise (compat). Lu par NkRender3D pour
				// propager dans ObjBlock.triplanarParams.
				float32 mTriplanarTileSize = 0.0f;
				// Echelle du PARALLAX (0 = coupe). Voyage dans la reserve
				// triplanarParams.w de l'ObjBlock : aucun layout UBO ne change.
				// La carte de hauteur, elle, passe par SetTexture("height", t).
				float32 mParallaxScale = 0.0f;

				struct Param {
						Param() : name(), kind(Kind::NK_Param_F), f(0.f), tex() {
						}

						NkString name;
						enum class Kind : uint8 {
							NK_Param_F,
							NK_Param_V2,
							NK_Param_V3,
							NK_Param_V4,
							NK_Param_I,
							NK_Param_B,
							NK_Param_Tex
						} kind = Kind::NK_Param_F;

						union {
								float32 f;
								math::NkVec2f v2;
								math::NkVec3f v3;
								math::NkVec4f v4;
								int32 i;
								bool b;
						};

						NkTexHandle tex;
				};

				NkVector<Param> mParams;

				// M.4 Hierarchical Instances
				NkMaterialInstance *mParent = nullptr;
				NkVector<NkMaterialInstance *> mChildren;
				uint32 mPBROverrideMask = 0;
				uint32 mToonOverrideMask = 0;
				bool mLayeredOverridden = false;
				NkVector<NkString> mOverrideParamNames;
		};

		// =========================================================================
		// NkMaterialSystem
		// =========================================================================
		/// @brief Le système des matériaux : modèles, instances et leurs ressources sur la carte.
		class NkMaterialSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkMaterialSystem() = default;
				/// @brief Libère le système.
				~NkMaterialSystem();

				/// @brief Initialise le système.
				/// @param device Périphérique.
				/// @param texLib Bibliothèque de textures.
				/// @param shaderLib Bibliothèque de shaders.
				/// @param api Interface graphique.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkTextureLibrary *texLib, NkShaderLibrary *shaderLib, NkGraphicsApi api);
				/// @brief Détruit les instances, les modèles et leurs ressources.
				void Shutdown();

				/// @brief Enregistre un modèle de matériau.
				/// @param desc Description.
				/// @return La poignée du modèle.
				NkMatHandle RegisterTemplate(const NkMaterialTemplateDesc &desc);
				/// @brief Cherche un modèle par son nom.
				/// @param name Nom.
				/// @return La poignée, vide s'il n'existe pas.
				NkMatHandle FindTemplate(const NkString &name) const;

				/// @brief Crée une instance d'un modèle.
				/// @param tmpl Modèle.
				/// @return L'instance, ou nul.
				NkMaterialInstance *CreateInstance(NkMatHandle tmpl);
				/// @brief M.4 Hierarchical Instances : cree un enfant heritant du parent.
				/// L'enfant utilise le meme template + descSet/UBO independants, et
				/// copie les params initiaux du parent. Tout setter sur l'enfant
				/// marque l'override sur le champ touche ; tout setter sur le parent
				/// propage aux enfants dont le champ n'est PAS overridé.
				NkMaterialInstance *CreateChildInstance(NkMaterialInstance *parent);
				/// @brief Détruit une instance et remet le pointeur à nul.
				/// @param inst L'instance.
				void DestroyInstance(NkMaterialInstance *&inst);

				/// @brief Fournit les layouts partagés de NkRender3D (set 0 + set 1 + vertex layout).
				/// Doit être appelé après Init de NkRender3D, avant tout BindInstance.
				/// Le renderPass peut être mis à jour plus tard via UpdateRenderPass()
				/// (nécessaire sur Vulkan quand le RP change au resize).
				void SetSharedContext(NkDescSetHandle globalLayout, NkDescSetHandle objectLayout,
									  const NkVertexLayout &vertexLayout, NkRenderPassHandle rp = {});
				/// @brief Change la passe de rendu des pipelines.
				/// @param rp La passe.
				void UpdateRenderPass(NkRenderPassHandle rp);

				/// @brief (20/11/2026) la passe Geometry porte une SECONDE cible (les reflets dans l'ecran,
				/// NK_SSR=1) : les pipelines opaques des gabarits PBR et archviz la declarent ecrite
				/// (NkRender3D::SetSsrMrt). A poser avant la premiere compilation ; faux : les pipelines d'avant.
				void SetSsrMrt(bool active) {
					mSsrMrt = active;
				}

				/**
				 * @brief (02/12/2026) Oublie les pipelines de tous les gabarits (et leurs variantes filaires),
				 * et le nuanceur des gabarits qui le designent par un indice (« PBR ») : tout se recompile
				 * paresseusement au prochain GetPipeline, avec la variante et la passe du moment (les reflets allumes
				 * en cours de route).
				 * @note Les nuanceurs donnes explicitement (gabarit sur mesure, sources en ligne) sont gardes.
				 * L'appelant attend la fin du GPU avant (les pipelines sont detruits tout de suite).
				 */
				void ResetPipelines();

				/// @brief (28/11/2026) LA COUVERTURE ALPHA DU FEUILLAGE : les pipelines des gabarits
				///        NK_MaterialType_Foliage
				/// prennent alphaToCoverage (le bord d'une feuille couvre une part des echantillons d'une passe
				/// multi-echantillonnee ; le nuanceur doit sortir sa couverture en alpha : la variante FoliageNogeA2C).
				/// A poser avant la premiere compilation ; faux : les pipelines d'avant (NKCraft, le film, PV3DE).
				void SetFoliageCoverage(bool active) {
					mFoliageCoverage = active;
				}

				/// @brief Bind avant draw (met à jour descset si dirty, utilise mTexLib interne).
				/// Set materiau SEUL (descripteurs a jour, AUCUN pipeline) : pour la
				/// passe transparente qui impose son pipeline blende (11 aout).
				bool BindInstanceSetOnly(NkICommandBuffer *cmd, NkMaterialInstance *inst);
				/// @brief Le gabarit de cette instance est-il en file TRANSPARENTE ?
				/// Si oui, son pipeline porte deja la fusion alpha : le rendu
				/// des transparents doit le binder au lieu du PBR_Blend generique
				/// (sans quoi un materiau Verre etait dessine par le shader PBR).
				bool InstanceWantsOwnBlend(NkMaterialInstance *inst);
				/// @brief (06/12/2026) L'EAU EN DEUX PASSES (NkMaterialInstance::SetWaterTwoPasses) :
				/// vrai si l'instance la demande ET que son gabarit porte sa propre fusion (file transparente).
				bool InstanceWaterTwoPasses(NkMaterialInstance *inst);
				/// @brief Binde le pipeline de la passe `passe` de l'eau (0 : EauTransmission, 1 : EauSurface ;
				///        compiles a
				/// la premiere demande, gardes par gabarit) et le jeu 2 de l'instance. Faux si le pipeline manque :
				/// l'appelant dessine alors comme avant.
				bool BindWaterPass(NkICommandBuffer *cmd, NkMaterialInstance *inst, int32 passe);
				/// @brief (01/01/2027) LA PASSE DE LA PEAU : lie son pipeline (addition, profondeur « inférieur ou égal » non
				///        écrite) et le jeu 2 de l'instance. L'appelant redessine ensuite le même maillage.
				/// @param cmd Liste de commandes.
				/// @param inst L'instance.
				/// @return Faux sans table de peau, en fil de fer, ou si le pipeline manque : rien à dessiner de plus.
				bool BindSkinPass(NkICommandBuffer *cmd, NkMaterialInstance *inst);
				/// @brief (01/01/2027) LA PASSE DE L'ŒIL : comme BindSkinPass, mais la couleur REMPLACE celle du PBR.
				/// @param cmd Liste de commandes.
				/// @param inst L'instance.
				/// @return Faux si la matière n'est pas un œil, en fil de fer, ou si le pipeline manque.
				bool BindEyePass(NkICommandBuffer *cmd, NkMaterialInstance *inst);
				/// @brief (01/01/2027) LA PASSE DES POILS : elle remplace le dessin de la file transparente.
				/// @param cmd Liste de commandes.
				/// @param inst L'instance.
				/// @return Faux si la matière n'est pas des poils, en fil de fer, ou si le pipeline manque.
				bool BindHairPass(NkICommandBuffer *cmd, NkMaterialInstance *inst);
				/// @brief CONTOUR TOON : renvoie la largeur (0 = pas de contour) et sa
				/// couleur. Filtre sur le TYPE : le defaut de NkToonParams est 2,
				/// donc lire le champ sans verifier le gabarit entourerait TOUS
				/// les objets, PBR compris.
				float32 InstanceOutlineWidth(NkMaterialInstance *inst);
				/// @brief La couleur de contour d'une instance.
				/// @param inst L'instance.
				/// @return La couleur.
				NkVec3f InstanceOutlineColor(NkMaterialInstance *inst);
				/// @brief (07/12/2026) Largeur du trait d'ENCRE d'ecran (px) d'une
				/// instance du gabarit Toon (SetInk) ; 0 pour tout autre gabarit : le masque
				/// d'encre lie le jeu 2 du Toon (ToonUBO, tAlbedo), il n'accepte que lui.
				float32 InstanceInkPx(NkMaterialInstance *inst);
				/// @brief Lie le pipeline et les ressources d'une instance.
				/// @param cmd Liste de commandes.
				/// @param inst L'instance.
				/// @return Faux si elle ne peut pas être liée.
				bool BindInstance(NkICommandBuffer *cmd, NkMaterialInstance *inst);

				/// @brief Upload UBO + textures de l'instance SI dirty, SANS binder le
				/// pipeline materiau. Pour les chemins qui bindent GetDescSet()
				/// directement (passe G-buffer du deferred, ombre alpha-testee).
				void UpdateInstanceDescriptors(NkMaterialInstance *inst);

				/// @brief Mode d'affichage WIREFRAME : quand actif, BindInstance binde une variante
				/// fil-de-fer (lazy) de chaque template au lieu du pipeline plein.
				void SetWireframe(bool e) {
					mWireframe = e;
				}

				/// @brief Dit si le rendu en fil de fer est forcé.
				/// @return Vrai s'il l'est.
				bool IsWireframe() const {
					return mWireframe;
				}

				/// @brief Accès instance depuis handle (draw call)
				NkMaterialInstance *GetInstance(NkMatInstHandle h) const;

				/// @brief Accès pipeline du template (lazy compile).
				/// currentRP : render pass courant (pour Vulkan RP compat).
				NkPipelineHandle GetPipeline(NkMatHandle tmpl, NkRenderPassHandle currentRP = {});

				/// @brief Compile les shaders en attente.
				void FlushCompilations();

				/// @brief Accès interne utilisé par NkMaterial
				const NkString *GetTemplateName(NkMatHandle h) const;
				/// @brief Le genre d'un modèle.
				/// @param h Modèle.
				/// @return Le genre.
				NkMaterialType GetTemplateType(NkMatHandle h) const;

				/// @brief Templates built-in
				NkMatHandle DefaultPBR() const {
					return mTmplPBR;
				}

				/// @brief Le modèle de dessin animé fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultToon() const {
					return mTmplToon;
				}

				/// @brief Le modèle de dessin encré fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultToonInk() const {
					return mTmplToonInk;
				}

				/// @brief Le modèle émissif fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultEmissive() const {
					return mTmplEmissive;
				}

				/// @brief Le modèle sans éclairage fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultUnlit() const {
					return mTmplUnlit;
				}

				/// @brief Le modèle en fil de fer fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultWireframe() const {
					return mTmplWire;
				}

				/// @brief Le modèle à huit couches fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultLayeredV1() const {
					return mTmplLayeredV1;
				}

				/// @brief Le modèle de peau fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultSkin() const {
					return mTmplSkin;
				}

				/// @brief Le modèle de cheveux fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultHair() const {
					return mTmplHair;
				}

				/// @brief Le modèle d'animation japonaise fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultAnime() const {
					return mTmplAnime;
				}

				/// @brief Le modèle d'architecture fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultArchviz() const {
					return mTmplArchviz;
				}

				/// @brief Famille realiste : gabarits ajoutes le 11 aout (leurs shaders
				/// existaient, le registre les ignorait).
				NkMatHandle DefaultGlass() const {
					return mTmplGlass;
				}

				/// @brief Le modèle de tissu fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultCloth() const {
					return mTmplCloth;
				}

				/// @brief Le modèle de peinture de carrosserie fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultCarPaint() const {
					return mTmplCarPaint;
				}

				/// @brief Le modèle de feuillage fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultFoliage() const {
					return mTmplFoliage;
				}

				/// @brief Le modèle de sol réfléchissant fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultReflFloor() const {
					return mTmplReflFloor;
				}

				/// @brief Le modèle à deux couches fourni.
				/// @return Sa poignée.
				NkMatHandle DefaultLayered() const {
					return mTmplLayered;
				} // M.1

				/// @brief Phase G : NkMaterialLibrary (sous-systeme integre).
				/// Charge / cache / hot-reload des materiaux .nkasset.
				/// Initialise par NkRendererImpl apres NkMaterialSystem::Init.
				class NkMaterialLibrary *GetLibrary() const {
					return mLibrary;
				}

				/// @brief Branche la bibliothèque de matériaux.
				/// @param lib La bibliothèque.
				void SetLibrary(class NkMaterialLibrary *lib) {
					mLibrary = lib;
				}

				/// @brief Layout du descriptor set per-instance materiau (set=2). Expose
				/// pour que les pipelines crees hors NkMaterialSystem (PBR canonical
				/// dans NkRender3D notamment) puissent le declarer dans leur
				/// descriptorSetLayouts[2] : sinon le shader sample des set=2 non
				/// declares -> validation errors + comportement non defini.
				NkDescSetHandle GetInstanceLayout() const {
					return mInstDescLayout;
				}

			private:
				struct TemplateEntry {
						NkMaterialTemplateDesc desc;
						NkPipelineHandle pipeline;
						NkPipelineHandle pipelineWire; // variante wireframe (lazy, mode d'affichage)
						// (06/12/2026) les deux passes de l'eau (BindWaterPass), a la demande
						NkPipelineHandle waterPipeline[2];
						bool waterTried[2] = {false, false}; // une compilation ratee ne se retente pas a chaque image
						::nkentseu::NkShaderHandle shaderHandle; // RHI shader handle
						bool compiled = false;
				};

				NkIDevice *mDevice = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkShaderLibrary *mShaderLib = nullptr;
				NkGraphicsApi mApi = NkGraphicsApi::NK_GraphicsApi_Vulkan;
				NkHashMap<uint64, TemplateEntry> mTemplates;
				NkVector<NkMaterialInstance *> mInstances;
				NkHashMap<uint64, NkMaterialInstance *> mInstanceMap;
				uint64 mNextId = 1;
				uint64 mNextInstId = 1;
				NkDescSetHandle mInstDescLayout;
				NkSamplerHandle mLinearSampler;
				// Contexte partagé fourni par NkRender3D (layouts set 0/1, RP).
				// Le vertex layout NkVertex3D est reconstruit directement dans
				// CompilePipeline() pour eviter la copie d'un NkVector dont
				// l'allocateur n'est pas initialise dans le membre par defaut.
				NkDescSetHandle mSharedGlobalLayout;
				NkDescSetHandle mSharedObjectLayout;
				NkRenderPassHandle mCurrentRP;
				bool mSsrMrt = false;		   // SetSsrMrt
				bool mFoliageCoverage = false; // SetFoliageCoverage
				// (01/01/2027) la passe de la peau : un seul pipeline pour toutes les matières, compilé à la première demande
				NkPipelineHandle mSkinPipeline;
				bool mSkinTried = false; // une compilation ratée ne se retente pas à chaque image
				NkPipelineHandle mEyePipeline; // (01/01/2027) la passe de l'œil, pareillement
				bool mEyeTried = false;
				NkPipelineHandle mHairPipeline; // (01/01/2027) la passe des poils
				bool mHairTried = false;

				NkMatHandle mTmplPBR, mTmplToon, mTmplUnlit, mTmplWire;
				NkMatHandle mTmplToonInk, mTmplEmissive; // oublies du registre (11 aout)
				NkMatHandle mTmplSkin, mTmplHair, mTmplAnime, mTmplArchviz;
				NkMatHandle mTmplGlass, mTmplCloth, mTmplCarPaint, mTmplFoliage;
				NkMatHandle mTmplReflFloor;
				NkMatHandle mTmplLayered;	// M.1 v0
				NkMatHandle mTmplLayeredV1; // M.1 v1 (N=8 layers)

				// Pipelines orphelins par UpdateRenderPass : detruits au Shutdown.
				// Cf. UpdateRenderPass : DestroyPipeline immediat invalide les
				// cmd buffers en cours de recording.
				NkVector<NkPipelineHandle> mPendingDestroy;

				// Phase G : sous-systeme NkMaterialLibrary (pointe non-owning).
				// Cree et detruit par NkRendererImpl.
				class NkMaterialLibrary *mLibrary = nullptr;

				void RegisterBuiltins();
				// waterPass : -1 le pipeline du gabarit (au bit, le chemin d'avant) ; 0 / 1 : la
				// passe de l'eau (son nuanceur EauTransmission / EauSurface, sa fusion, sa profondeur)
				NkPipelineHandle CompilePipeline(TemplateEntry &t, bool forceWireframe = false, int32 waterPass = -1);
				bool mWireframe = false;

				/// @brief Compile le pipeline d'une passe dessinée par-dessus le PBR (la peau, l'œil, les poils).
				/// @param shader Le nom du nuanceur.
				/// @param background Ce qui reste du dessin d'avant : tout (la couleur s'ajoute), rien (elle remplace), ou ce que
				///        l'alpha laisse (la couleur sort déjà multipliée par lui).
				/// @return Le pipeline, invalide si le nuanceur manque.
				NkPipelineHandle CompileOverlayPipeline(const char *shader, NkBlendFactor background);
				/// @brief Envoie les poils d'une instance au jeu de leur passe, s'ils ont changé.
				/// @param inst L'instance.
				/// @return Faux si le tampon ou le jeu n'a pas pu être créé.
				bool UpdateHairDescriptors(NkMaterialInstance *inst);
				/// @brief Envoie l'œil d'une instance et ses textures au jeu de sa passe, s'ils ont changé.
				/// @param inst L'instance.
				/// @return Faux si le tampon ou le jeu n'a pas pu être créé.
				bool UpdateEyeDescriptors(NkMaterialInstance *inst);
				/// @brief Envoie la table et les textures d'une instance au jeu de la passe de la peau, si elles ont changé.
				/// @param inst L'instance.
				/// @return Faux si le tampon ou le jeu n'a pas pu être créé.
				bool UpdateSkinDescriptors(NkMaterialInstance *inst);
				/// @brief Rend les tampons et les jeux des passes de la peau et de l'œil d'une instance.
				/// @param inst L'instance.
				void ReleaseSkin(NkMaterialInstance *inst);
				/// @brief Rend les pipelines des passes de la peau et de l'œil ; ils se recompilent à la demande.
				void ReleaseOverlayPipelines();
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMATERIALSYSTEM_H__
