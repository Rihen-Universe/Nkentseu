/**
 * @file NkRender3DUniforms.cpp
 * @brief NkRender3D : le remplissage des blocs uniformes.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRender3D.h"
#include "../Shadow/NkShadowSystem.h"
#include "../Shadow/NkVirtualShadowMaps.h"
#include "../Environment/NkEnvironmentSystem.h"
#include "../VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Core/NkRendererConfig.h" // NkUnits() pour triplanar
#include "NKRenderer/Core/NkLightLaw.h"		  // ce qu'une lampe envoie : la meme loi que le rebond
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMatcapLibrary.h"
#include "NKFileSystem/NkFile.h" // tables LTC (Resources/NKRenderer/LUT)
#include "NKRenderer/Core/NkRendererResourcePath.h"
#include "NkDepthSort.h"							   // (sim-cabine, 12/11) le tri stable des dessins
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h" // (18/11/2026) NkMotionLikeGeometryGL (NK_MOTION_GL_FLIP)
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h" // (19/11/2026) la gigue des sous-images du mode film
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (23/12/2026) NK_DEFLIGHT_NDCY, sans atof
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h" // les compteurs de la passe miroir, sur la sortie
#include "NKLogger/NkLog.h"
#include <cstring>
#include <algorithm>
#include "NkRender3DInternal.h"

namespace nkentseu {
	namespace renderer {

		void NkRender3D::UploadUBOs(NkICommandBuffer *cmd) {
			(void)cmd;

			// Camera UBO : layout std140 qui matche EXACTEMENT le shader PBR (binding=0).
			// NB : NkCameraUBO (NkRendererTypes.h) a une layout differente (avec invView/
			// invProj separes) ; on ne peut pas l'utiliser directement.
			struct PBRCamUBO {
					NkMat4f view;
					NkMat4f proj;
					NkMat4f viewProj;
					NkMat4f invViewProj;
					NkVec4f camPos; // .xyz = pos, .w = near
					NkVec4f camDir; // .xyz = forward, .w = far
					float32 viewportX, viewportY;
					float32 time, deltaTime;
					// iblStrength : force IBL ambient (offset 304)
					// yFlipNDC : signe a appliquer a vNDC.y dans les shaders qui
					//   reconstruisent un rayon view-space depuis le clip space
					//   (cf. Skybox). En Vulkan, le viewport est rendu Y-flipped
					//   (VkViewport.height < 0) -> top screen = vNDC.y = -1,
					//   formule viewRay.y = vNDC.y * tanHalfY donne le bon "up".
					//   En OpenGL, pas de flip viewport -> top screen = vNDC.y = +1,
					//   donc on doit inverser pour obtenir le meme viewRay.y final.
					//   +1.0 en VK, -1.0 en GL. Les shaders qui n'utilisent pas ce
					//   champ ignorent le slot.
					float32 iblStrength, yFlipNDC, viewMode, matcapId; // viewMode:0=PBR,>0.5=SOLID ; matcapId=preset
					// Phase Planar Reflection : viewProj de la cam miroir, exposée
					// au shader ReflFloor pour calculer reflectionUV via
					// projection explicite. Les shaders qui n'utilisent pas ce
					// champ ignorent simplement les bytes après leur fin de struct.
					NkMat4f mirrorViewProj; // offset 320 (apres 16 bytes de padding)
					// Phase M.2-ish : flag indiquant si la frame courante est rendue
					// dans une passe miroir (NkPlanarReflectionSystem). Les shaders
					// doivent skip le shadow sampling pendant ces passes car
					// vWorldPos est en espace mirror (Y inverse), ce qui fait
					// sample le shadow map a la mauvaise position -> reflets faux.
					// .x = isMirrorPass (0=normal, 1=mirror), .yzw = reserve.
					NkVec4f reflectionFlags; // offset 384
					// Options du viewport (offset 400). .x = 1 si une matcap PERSONNALISEE
					// (texture unique chargee par l'utilisateur) a remplace l'atlas des 30 :
					// le shader doit alors echantillonner la texture ENTIERE au lieu d'une
					// tuile. .yzw reserves. Ajoute EN FIN de struct : les shaders qui
					// declarent un CameraUBO plus court ignorent simplement ces octets.
					NkVec4f viewOpts;
					// COULEUR DE L'AMBIANCE (offset 416), .xyz ; .w reserve. C'est le
					// pendant du « World > Color » de Blender : l'intensite dit
					// COMBIEN la scene recoit de son environnement, la couleur dit
					// DE QUELLE TEINTE. Sans elle l'ambiance est forcement neutre,
					// alors qu'un ciel bleute ou chaud teinte les faces a l'ombre --
					// c'est une part importante de l'aspect d'un rendu.
					// Ajoutee EN FIN de struct : les shaders qui declarent un
					// CameraUBO plus court ignorent simplement ces octets.
					NkVec4f iblColor;
					// BROUILLARD (offsets 432 et 448). Ces reglages vivaient dans
					// le contexte de scene depuis toujours mais AUCUNE passe ne les
					// lisait : les regler n'avait aucun effet. Ils descendent
					// desormais jusqu'au shader, qui les applique en dernier.
					NkVec4f fogColor;  // .xyz couleur, .w densite (loi exponentielle)
					NkVec4f fogParams; // .x actif, .y debut, .z fin, .w 0=lineaire 1=exp
					// ── LE CIEL VISIBLE (offsets 464 a 591) ──────────────────
					// Il vit ICI, en fin de bloc camera, et NON dans un bloc a lui.
					// Deux raisons, toutes deux apprises en essayant :
					//   - DX11 (SM5) n'a que 14 emplacements de constant buffer
					//     (b0..b13) : un bloc de plus au-dela echoue la ou les
					//     autres backends passent (« X4567 »).
					//   - dans le set 0, les numeros bas sont deja pris par des
					//     TEXTURES cote moteur : y poser un bloc uniforme le fait
					//     ecraser en silence, et le ciel sort noir.
					// La fin du bloc camera est le seul endroit sans ces deux
					// ecueils, et c'est le motif deja employe pour iblColor et le
					// brouillard : les shaders qui declarent un CameraUBO plus
					// court ignorent simplement ces octets.
					NkVec4f skyP0;		   // x modele(0 degrade,1 physique,2 cubemap) y turbidite
										   // z puissance du soleil                    w disque (0/1)
					NkVec4f skySunDir;	   // xyz direction de propagation, w vitesse des nuages
					NkVec4f skyTopCol;	   // xyz couleur du zenith,  w nuages actifs (0/1)
					NkVec4f skyHorizonCol; // xyz couleur d'horizon, w couverture
					NkVec4f skyGroundCol;  // xyz couleur du sol,    w densite
					NkVec4f skySunCol;	   // xyz teinte du soleil,  w echelle des nuages
					NkVec4f skyCloudCol;   // xyz couleur des nuages, w reserve
					NkVec4f skyP7;		   // x etoiles, y densite, z nombre de lunes, w libre
					// LUNES : deux vec4 chacune. Un TABLEAU, pas un cas
					// particulier -- une lune de plus ne coute qu'une iteration.
					//   A : xyz direction VERS la lune, w rayon apparent (radians)
					//   B : xyz couleur,                w luminosite
					NkVec4f skyMoonA0, skyMoonB0;
					NkVec4f skyMoonA1, skyMoonB1;
					// PHASES FORCEES (option) : x phase lune 0, y mode lune 0
					// (0 = deduite du soleil, 1 = forcee), z et w idem lune 1.
					NkVec4f skyMoonPhase;
					// x rotation celeste (rad/s), y etoiles filantes par minute,
					// zw libres.
					NkVec4f skyStars2;
					// HOSEK-WILKIE, cuit cote CPU : 9 coefficients A..I (xyz = RGB)
					// puis la radiance. Les 65 Ko de tables ne quittent JAMAIS le
					// CPU : seuls ces dix vec4 descendent.
					// coef[0].w = normalisation d'exposition, radiance.w = fondu
					// crepusculaire (le modele n'est pas defini sous l'horizon).
					NkVec4f skyHosekCoef[9];
					NkVec4f skyHosekRad;
					// ── BROUILLARD AU SOL, ANIME (ajoute EN FIN de struct : les
					// shaders qui declarent un CameraUBO plus court ignorent
					// simplement ces octets).
					//   .x = altitude de base (m)   .y = epaisseur (m ; 0 = pas
					//   de brouillard au sol, comportement d'avant)
					//   .z = force du souffle (0 = nappe lisse)
					//   .w = temps anime, deja multiplie par la vitesse du vent
					NkVec4f fogHeight;
					// ── (09/11/2026) LES BORNES DE LA GRILLE VOXEL ──
					// Ajoutees EN FIN de struct (meme motif que ci-dessus). .xyz = coin
					// min / max en metres ; voxelMax.w = 1 si l'application a pose ses
					// bornes (NkVoxelAOSystem::Reconfigure), 0 sinon : le nuanceur garde
					// alors ses bornes en dur, le chemin d'avant, au pixel pres.
					// voxelMin.w = taille d'un voxel (le pas des cones en depend).
					NkVec4f voxelMin;
					NkVec4f voxelMax;
					// (10/11/2026) LA GRILLE DES SONDES (NkSondes.glsli), EN FIN de struct :
					// probeMin = (premiere sonde, pas), probeMax = (derniere sonde, mode) ; mode 0 :
					// pas de sondes (le chemin d'avant), 2/3/4 : voir NkSondes.glsli. La grille
					// voxel garde voxelMin/voxelMax : les deux vivent ensemble.
					NkVec4f probeMin;
					NkVec4f probeMax;
					// (20/11/2026) LES REFLETS DANS L'ECRAN (Include/NkSsr.glsli ; SetSsr), EN FIN de struct :
					// lus par la seule variante PBRSsr. Sans SetSsr : a zero (ssrParams.x = 0 : le reflet coupe).
					NkMat4f ssrPrevViewProj;
					NkVec4f ssrParams;
					NkVec4f ssrParams2;
					// (08/12/2026) LES DRAPEAUX DE LA GI (Include/NkVoxelAO.glsli, NkVoxelDrapeau), EN FIN de
					// struct : .x = 0 le chemin d'avant (au bit), 1 le plan tangent geometrique des cones
					// (NK_REALISTE_GI_PLAN=1), 2 drapeau sans effet (« K », la contre-epreuve) ; .y (09/12/2026) : les
					// tranches de la carte de lumiere, 0 sans elle ; .zw libres, a zero. Remplace la rustine de -36 (le
					// drapeau dans la partie fractionnaire de voxelMax.w, l'echelle de la grille).
					NkVec4f giFlags;
					// (14/12/2026, rendu-tr-socle, D4) LE PLAN DU MIROIR POUR LE CIEL (offset 1040) : xyz = normale, w
					// = d, dans la passe miroir d'un plan PBR (NkPlanarReflectionSystem, cible PBR) ; 0 ailleurs.
					// skybox.frag le lit pour retourner la direction par CE plan ; il ne retournait que Y (juste pour
					// le sol y = 0, faux pour un mur ou une porte). Lu par skybox.frag seulement ; les autres nuanceurs
					// declarent un bloc plus court. ESSAI RETIRE (mesure) : ce bloc est UN par image, partage par tous
					// les plans et ecrit a l'enregistrement ; le dernier plan (le marbre) donnait sa direction au
					// parquet et a la porte (parquet « pres » +44 %). Le plan vient desormais avec le dessin du ciel
					// (ObjectUBO, variante SkyboxMiroir, DrawSkybox). Ligne d'alors : NkVec4f planMiroir;
					// La pluie (NkRain::Surface ; lue par Include/NkRainSurface.glsli), en fin de struct : zéro au sec.
					NkVec4f rainState;
					NkMat4f rainShelter;
			};

			// L'ALLOCATION ET L'ECRITURE DOIVENT S'ACCORDER. Sans cette
			// verification, agrandir le bloc tronque la fin en silence : c'est
			// exactement ce qui est arrive en y ajoutant le ciel, et seule la
			// couleur de SOL manquait a l'ecran -- un symptome qui ne designait
			// pas sa cause.
			static_assert(sizeof(PBRCamUBO) == kPBRCamUBOSize, "PBRCamUBO a change de taille : ajuster kPBRCamUBOSize");
			PBRCamUBO cb{};
			cb.view = mCtx.camera.GetView();
			cb.proj = mCtx.camera.GetProj();
			cb.viewProj = mCtx.camera.GetViewProj();

			// Correction clip-space Z : la projection NkCamera produit un NDC Z dans
			// [-1, 1] (convention OpenGL). Vulkan ET DirectX 11/12 attendent [0, 1]
			// sans correction, la moitie pres de la camera est silencieusement clippee
			// (Z<0) -> ecran noir (DX12) ou geometrie partiellement clippee + reflets
			// fantomes (DX11, car la proj de REFLEXION corrige deja DX, pas la principale).
			// On compose clipZ01 * proj : z_new = 0.5*z + 0.5*w. NkMat4f column-major,
			// donc m[2][2]=0.5 (m22) et m[3][2]=0.5 (m23, translation Z). Le Y-flip DX est
			// gere par le shader (output._Position.y = -y), donc on ne touche QUE Z ici.
			// OpenGL INCLUS : le backend GL force glClipControl(GL_LOWER_LEFT,
			// GL_ZERO_TO_ONE) (NkOpenglDevice.cpp) -> il attend un NDC Z en [0,1] comme
			// VK/DX, PAS le [-1,1] historique. Sans cette correction, le mapping de
			// profondeur GL est incohérent : la comparaison de profondeur devient
			// non-fiable près de la caméra (ex. la grille au sol, décalée de 2 cm,
			// était rejetée par le sol -> invisible en avant-plan sur GL alors que
			// correcte sur VK). Même famille de bug que les ombres GL.
			const auto _depthApi = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			// Metal aussi (profondeur NDC [0,1]) : il manquait, la moitie proche
			// de la scene aurait ete rognee.
			if (_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12 ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Metal) {
				NkMat4f clipZ01 = NkMat4f::Identity();
				clipZ01[2][2] = 0.5f;
				clipZ01[3][2] = 0.5f;
				cb.proj = clipZ01 * cb.proj;
				cb.viewProj = clipZ01 * cb.viewProj;
			}

			// ── TAA : jitter SUB-PIXEL de la projection ─────────────────────────
			// Suite de Halton (bases 2 et 3), 8 phases : repartition
			// low-discrepancy des positions d'echantillonnage a l'interieur du
			// pixel, bien plus uniforme qu'un tirage aleatoire sur si peu de
			// frames. Le decalage vaut au maximum un demi-pixel, donc invisible
			// frame par frame ; c'est l'accumulation du TAA qui le transforme en
			// super-echantillonnage. APRES la correction clip-Z pour que le jitter
			// s'exprime bien en NDC de la projection finale.
			// La viewProj AVANT jitter : c'est celle sur laquelle l'historique du TAA
			// est reellement stocke, TAA_Store l'ecrivant a la position PIXEL et non
			// sur la grille jittee. Elle sert a composer la reprojection du TAA.
			const NkMat4f viewProjWithoutJitter = cb.viewProj;
			bool appliedJitter = false;
			// (19/11/2026) LE MODE FILM (NkRenderFilm.h) : la gigue de la sous-image k (Halton 2, 3,
			// en pixels) et la lentille : l'oeil deplace de (ox, oy) dans le repere de la camera (spirale de Fibonacci
			// sur le disque de l'ouverture), la projection cisaillee de proj00 ox / F (et proj11 oy / F) pour que le
			// plan a la distance F de mise au point ne bouge pas. Il passe avant le TAA (coupe en mode film).
			float32 filmOx = 0.f, filmOy = 0.f;
			if (NkFilm().active && mW > 0 && mH > 0) {
				const NkRenderFilm &film = NkFilm();
				float32 gx = 0.f, gy = 0.f;
				if (film.gigue)
					NkFilmGigue(film.k, gx, gy);
				float32 sx = 0.f, sy = 0.f;
				if (film.aperture > 0.f && film.miseAuPoint > 0.f) {
					const int32 nf = film.n > 0 ? film.n : 1;
					const int32 kf = film.k < 0 ? 0 : film.k % nf;
					const float32 rl = film.aperture * math::NkSqrt(((float32)kf + 0.5f) / (float32)nf);
					const float32 th = 2.39996322972865f * (float32)kf;
					filmOx = rl * math::NkCos(th);
					filmOy = rl * math::NkSin(th);
					NkMat4f tv = NkMat4f::Identity();
					tv[3][0] = -filmOx;
					tv[3][1] = -filmOy;
					cb.view = tv * cb.view;
					cb.viewProj = cb.proj * cb.view;
					sx = cb.proj[0][0] * filmOx / film.miseAuPoint;
					sy = cb.proj[1][1] * filmOy / film.miseAuPoint;
				}
				NkMat4f jit = NkMat4f::Identity();
				jit[3][0] = gx * 2.f / (float32)mW + sx;
				jit[3][1] = gy * 2.f / (float32)mH + sy;
				cb.proj = jit * cb.proj;
				cb.viewProj = jit * cb.viewProj;
				appliedJitter = true;
				mRenderJitter = jit;
			}
			if (!appliedJitter && mTAAJitter && mW > 0 && mH > 0) {
				// (25/11/2026) E1 : la gigue en pixels CALCULES, sur mTAAPhases phases (8 et mW x mH sans E1)
				const uint32 gw = mRenderW > 0u ? mRenderW : mW;
				const uint32 gh = mRenderH > 0u ? mRenderH : mH;
				const uint32 n = (mTAAJitterIdx % (mTAAPhases > 0u ? mTAAPhases : 8u)) + 1u;
				float32 hx = 0.f;
				float32 hy = 0.f;
				for (uint32 i = n, f = 0; i != 0u; i >>= 1, ++f) {
					float32 w = 1.f;
					for (uint32 k = 0; k <= f; ++k)
						w *= 0.5f;
					hx += w * (float32)(i & 1u);
				}
				for (uint32 i = n, f = 0; i != 0u; i /= 3u, ++f) {
					float32 w = 1.f;
					for (uint32 k = 0; k <= f; ++k)
						w /= 3.f;
					hy += w * (float32)(i % 3u);
				}
				// Halton donne [0,1[ -> recentrer sur [-0.5, +0.5] pixel, puis
				// convertir en NDC : un pixel vaut 2/resolution en NDC.
				const float32 jx = (hx - 0.5f) * 2.f / (float32)gw;
				const float32 jy = (hy - 0.5f) * 2.f / (float32)gh;
				NkMat4f jit = NkMat4f::Identity();
				jit[3][0] = jx; // column-major : [3][*] = colonne de translation
				jit[3][1] = jy;
				cb.proj = jit * cb.proj;
				cb.viewProj = jit * cb.viewProj;
				appliedJitter = true;
				mRenderJitter = jit;
			}
			if (!appliedJitter)
				mRenderJitter = NkMat4f::Identity();

			cb.invViewProj = cb.viewProj.Inverse();
			// Memorise les matrices REELLEMENT utilisees (jitter + clip-Z compris) :
			// le TAA reprojette avec elles, et la reconstruction de position monde
			// du deferred lit une profondeur produite par cette meme projection.
			mRenderViewProj = cb.viewProj;
			mRenderProj = cb.proj; // les reflets dans l'ecran
			mRenderInvViewProj = cb.invViewProj;
			// ── LE MEME COUPLE, SANS LE JITTER (17/09/2026) ──────────────────────
			// C'est avec CELUI-LA que la reprojection du TAA se compose, parce que
			// l'historique est range a la position PIXEL et non sur la grille jittee
			// (cf. GetRenderViewProjNoJitter, et la regle ecrite en tete de
			// `pp_taa.frag.nksl`). Avec le jitter dedans, meme camera immobile, la
			// reprojection valait l'ecart entre deux jitters et l'accumulation ne
			// convergeait jamais.
			// ⚠️ L'inversion, qui coute, n'est refaite QUE si le jitter a bouge la
			// matrice : sans jitter les deux couples sont le meme, et recalculer
			// serait payer une inversion de matrice par image pour rien.
			mRenderViewProjNoJitter = viewProjWithoutJitter;
			mRenderInvViewProjNoJitter = appliedJitter ? viewProjWithoutJitter.Inverse() : cb.invViewProj;
			NkVec3f pos = mCtx.camera.GetPosition();
			NkVec3f fwd = mCtx.camera.GetForward();
			cb.camPos = {pos.x, pos.y, pos.z, mCtx.camera.GetNear()};
			if (filmOx != 0.f || filmOy != 0.f) { // la lentille du mode film : l'oeil de la sous-image
				const NkMat4f &vu = mCtx.camera.GetView();
				cb.camPos.x += vu[0][0] * filmOx + vu[0][1] * filmOy;
				cb.camPos.y += vu[1][0] * filmOx + vu[1][1] * filmOy;
				cb.camPos.z += vu[2][0] * filmOx + vu[2][1] * filmOy;
			}
			cb.camDir = {fwd.x, fwd.y, fwd.z, mCtx.camera.GetFar()};
			// (25/11/2026) E1 : la scene est rendue a la taille calculee (mW x mH sans E1)
			cb.viewportX = (float32)(mRenderW > 0u ? mRenderW : mW);
			cb.viewportY = (float32)(mRenderH > 0u ? mRenderH : mH);
			cb.time = mCtx.time;
			cb.deltaTime = mCtx.deltaTime;
			cb.iblStrength = mIBLStrength;
			// .w = UN ENVIRONNEMENT EST-IL CHARGE ? Sans lui, le shader
			// echantillonnait quand meme les cubemaps d'irradiance et de reflet
			// PAR LA NORMALE : leur contenu par defaut n'etant pas uniforme, trois
			// faces d'un cube ressortaient plus claires que les trois autres, et
			// toujours les memes quelle que soit la vue -- ce que Rihen a
			// constate, alors que Blender donne un aplat parfait sans monde
			// image. A zero, le shader prend une ambiance UNIFORME.
			// Le moteur genere TOUJOURS un ciel procedural de repli : tester la
			// seule validite de la cubemap repondait donc « oui » en permanence,
			// et l'ambiance restait directionnelle. C'est un CHOIX explicite.
			const bool hasEnv = mIBLUseEnv && mEnv && mEnv->GetIrradianceCubemap().IsValid();
			cb.iblColor = {mIBLColor.x, mIBLColor.y, mIBLColor.z, hasEnv ? 1.f : 0.f};
			// (03/12/2026) LES CUBES D'IBL STOCKENT LA VALEUR x ECHELLE (NkSkyParams::echelleStockage, contre
			// l'ecretage 8 bits d'un ciel physique) : la force de l'IBL la divise. Echelle 1 : la force d'avant, au
			// bit. (03/12/2026) ... SAUF LE CUBE DU CIEL (mSkyEnvCube, la part miroir des rugosites < 0,5) : ecrit en
			// flottant sans cette echelle, il sortait 1/echelle fois trop fort (les taches blanches du parquet de la
			// cour). Le nuanceur PBR le ramene par uCam.viewOpts.w (0 : aucune echelle, le chemin d'avant au bit).
			// NK_IBL_MIROIR_MUTATION=1 : le defaut d'avant (la contre-epreuve).
			float32 echMiroir = 0.f;
			if (hasEnv) {
				const float32 echIbl = mEnv->GetStorageScale();
				if (echIbl > 0.f && echIbl != 1.f) {
					cb.iblStrength = mIBLStrength / echIbl;
					static const bool sMiroirMutation = nkentseu::env::GetEnvVar("NK_IBL_MIROIR_MUTATION") != nullptr;
					echMiroir = sMiroirMutation ? 0.f : echIbl;
				}
			}
			cb.fogColor = {mCtx.fogColor.x, mCtx.fogColor.y, mCtx.fogColor.z, mCtx.fogDensity};
			cb.fogParams = {mCtx.fogEnabled ? 1.f : 0.f, mCtx.fogStart, mCtx.fogEnd, mCtx.fogDensity > 0.f ? 1.f : 0.f};
			// Le TEMPS est deja multiplie par la vitesse ici : le shader n'a
			// plus qu'a s'en servir comme d'un decalage, sans connaitre le vent.
			cb.fogHeight = {mCtx.fogHeightBase, mCtx.fogThickness, mCtx.fogWind, mCtx.time * mCtx.fogWindSpeed};
			// (09/11/2026) bornes de la grille voxel : lues par le nuanceur PBR
			// seulement si voxelMax.w = 1 (bornes posees par l'application).
			// (10/11/2026) la grille des sondes (probeMax.w = mode, 0 : eteintes)
			cb.probeMin = mActiveProbes ? mFirstProbe : NkVec4f{0.f, 0.f, 0.f, 1.f};
			cb.probeMax = mActiveProbes ? mProbesLast : NkVec4f{0.f, 0.f, 0.f, 0.f};
			// (20/11/2026) les reflets dans l'ecran (SetSsr) ; coupes : des zeros (ssrParams.x = 0)
			cb.ssrPrevViewProj = mSsrActive ? mSsrPrevViewProj : NkMat4f::Identity();
			cb.ssrParams = mSsrActive ? mSsrParams : NkVec4f{0.f, 0.f, 0.f, 0.f};
			cb.ssrParams2 = mSsrActive ? mSsrParams2 : NkVec4f{0.f, 0.f, 0.f, 0.f};
			// (08/12/2026) les drapeaux de la GI : NK_REALISTE_GI_PLAN (1 : le plan geometrique ; « K » :
			// 2, sans effet) ; sans la variable, des zeros (le chemin d'avant)
			{
				float32 qPlan = 0.f;
				if (const char *vp = env::GetEnvVar("NK_REALISTE_GI_PLAN"))
					if (vp[0] != 0)
						qPlan = (vp[0] == 'K' || vp[0] == 'k') ? 2.f : 1.f;
				// (09/12/2026) .y : les tranches de la carte de lumiere (Include/NkSondes.glsli) ; 0 : aucune
				// .z : le nombre de sondes de reflet (Include/NkSondesReflet.glsli) ; 0 : aucune
				// .w : 1 avec NK_SONDES_REFLET_BRUT, le reflet des sondes sans la borne de la lumiere cuite
				// (contre-epreuve)
				const char *raw = env::GetEnvVar("NK_SONDES_REFLET_BRUT");
				// (09/12/2026) .w + 2 avec NK_DIFFUS_FRESNEL_AVANT=1 : le diffus cuit garde le Fresnel a
				// l'angle de vue (kDi d'avant) au lieu de la loi du traceur (pbr.frag, contre-epreuve)
				const char *kdBefore = env::GetEnvVar("NK_DIFFUS_FRESNEL_AVANT");
				// (09/12/2026) .w + 4 x k avec NK_PBR_TERME=k (1 a 9) : la SONDE DES TERMES du PBR, l'image
				// montre un seul terme de l'eclairage (pbr.frag, la liste a la fin) ; sans la variable : 0, le chemin
				// d'avant
				const char *term = env::GetEnvVar("NK_PBR_TERME");
				// const float32 kTerm = (terme && terme[0] >= '1' && terme[0] <= '9') ? (float32)(terme[0] - '0') :
				// 0.f; (14/12/2026, rendu-tr-socle) deux chiffres : 10 = l'ALPHA de la cible miroir au pixel / 10
				// (pbr.frag, D4)
				float32 kTerm = (term && term[0] >= '1' && term[0] <= '9') ? (float32)(term[0] - '0') : 0.f;
				if (kTerm > 0.f && term[1] >= '0' && term[1] <= '9')
					kTerm = kTerm * 10.f + (float32)(term[1] - '0');
				// cb.giFlags = NkVec4f{qPlan, mActiveProbes ? mProbesCard : 0.f, mActiveProbes ? mSondesReflets :
				// 0.f,
				//						(brut && brut[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f :
				// 0.f)};
				// (28/12/2026) .w + 512 avec NK_CONES_SOUS_SONDES=1 : la CONTRE-EPREUVE du cout des cones
				// de la grille sous les sondes (pbr.frag, sdSeules) : les cones sont traces partout, comme avant le
				// 28/12 (sejour : 26 ms -> 43 ms, image egale). Sans la variable : rien ne change. kTerm < 100 : 4
				// kTerm < 512.
				const char *conesUnder = env::GetEnvVar("NK_CONES_SOUS_SONDES");
				// cb.giFlags = NkVec4f{qPlan, mActiveProbes ? mProbesCard : 0.f, mActiveProbes ? mSondesReflets :
				// 0.f,
				//						(raw && raw[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f :
				// 0.f) + 							4.f * kTerm}; (28/12/2026) avant : sans le bit 512
				// (28/12/2026) .w + 1024 avec NK_ENERGIE_AVANT=1 : la CONTRE-EPREUVE de la conservation de
				// l'energie du PBR (pbr.frag, NkPbrEnergyBefore) : la loi d'avant, au bit. La meme variable que le
				// traceur.
				const char *energyBefore = env::GetEnvVar("NK_ENERGIE_AVANT");
				// cb.giFlags = NkVec4f{qPlan, mActiveProbes ? mProbesCard : 0.f, mActiveProbes ? mSondesReflets :
				// 0.f,
				//						(raw && raw[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f :
				// 0.f) + 							4.f * kTerm + (conesUnder && conesUnder[0] == '1' ? 512.f : 0.f)};
				// (28/12/2026) avant : sans le bit 1024
				// (31/12/2026) .w + 2048, 4096, 8192 : LES ESSAIS DU REFLET DES SONDES DE REFLET (pbr.frag, NkSondesReflet.glsli),
				// pour les cadres de baie trop clairs. NK_REFLET_ESSAI=<somme> : 2048 la borne de la lumiere cuite (sdBorne)
				// appliquee aussi a ce reflet ; 4096 la borne locale des lobes larges ; 8192 la marche dans la profondeur nette
				// (niveau 0 au lieu de 2). Sans la variable : aucun, l'image d'avant.
				float32 reflectionTrials = 0.f;
				if (const char *trials = env::GetEnvVar("NK_REFLET_ESSAI")) {
					int32 mask = 0;
					for (int32 k = 0; trials[k] >= '0' && trials[k] <= '9' && k < 6; ++k)
						mask = mask * 10 + (int32)(trials[k] - '0');
					reflectionTrials = (float32)(mask & (2048 | 4096 | 8192));
				}
				// (01/01/2027) .w + 16384, 32768 : les regles des sondes que l'application demande (NkProbeRules) ; 0 : rien
				if (mActiveProbes)
					reflectionTrials += (float32)(NkProbeRules() & (kNkProbeRuleSide | kNkProbeRuleLandscape));
				// cb.giFlags = ... + (energyBefore && energyBefore[0] == '1' ? 1024.f : 0.f)}; (31/12/2026) avant les essais
				cb.giFlags =
					NkVec4f{qPlan, mActiveProbes ? mProbesCard : 0.f, mActiveProbes ? mSondesReflets : 0.f,
							(raw && raw[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f : 0.f) +
								4.f * kTerm + (conesUnder && conesUnder[0] == '1' ? 512.f : 0.f) +
								(energyBefore && energyBefore[0] == '1' ? 1024.f : 0.f) + reflectionTrials};
			}
			if (mVoxelAO && mVoxelAO->HasCustomBounds()) {
				const NkVoxelAOConfig &vc = mVoxelAO->GetConfig();
				const float32 vsx = (vc.maxBounds.x - vc.minBounds.x) / (float32)(vc.resX ? vc.resX : 1u);
				cb.voxelMin = {vc.minBounds.x, vc.minBounds.y, vc.minBounds.z, vsx};
				// (03/12/2026) voxelMax.w >= 2 : la grille porte ses niveaux (des cones, voir
				// NkVoxelAOSystem::Televerser) et w est l'echelle de sa radiance (giScale) ; 1 : le chemin d'avant, au
				// bit.
				const float32 wGrid = vc.levels > 0u ? (vc.giScale > 2.f ? vc.giScale : 2.f) : 1.f;
				cb.voxelMax = {vc.maxBounds.x, vc.maxBounds.y, vc.maxBounds.z, wGrid};
			} else {
				cb.voxelMin = {-10.f, -5.f, -10.f, 20.f / 64.f};
				cb.voxelMax = {10.f, 5.f, 10.f, 0.f};
			}
			// ── LE CIEL VISIBLE, evalue en temps reel par le shader Skybox ────
			// Empaquetage dense en vec4, documente ici ET dans skybox.frag.nksl :
			// les deux doivent rester d'accord.
			{
				const NkSkyParams &SP = mSkyParams;
				// 9 = cubemap : cas HDRI, l'image vient d'un fichier et ne se
				// calcule pas. Le drapeau prime sur le modele procedural.
				//
				// Valeur volontairement ELOIGNEE des identifiants de modele : ils
				// se numerotent 0, 1, 2... et continueront de grandir. Garder le
				// cubemap a 2 aurait force a le renumeroter a chaque modele
				// ajoute : et une renumerotation muette entre le C++ et un shader
				// ne se signale pas, elle se constate a l'ecran, trop tard.
				const float32 modelId = mSkyFromCubemap ? 9.f : (float32)(int32)SP.model;
				cb.skyP0 = {modelId, SP.turbidity, SP.sunIntensity, SP.sunDisc ? 1.f : 0.f};
				cb.skySunDir = {SP.sunDirection.x, SP.sunDirection.y, SP.sunDirection.z, SP.cloudSpeed};
				cb.skyTopCol = {SP.skyTop.x, SP.skyTop.y, SP.skyTop.z, (SP.clouds && !NkSceneClouds().Active()) ? 1.f : 0.f};
				cb.skyHorizonCol = {SP.horizon.x, SP.horizon.y, SP.horizon.z, SP.cloudCoverage};
				cb.skyGroundCol = {SP.ground.x, SP.ground.y, SP.ground.z, SP.cloudDensity};
				cb.skySunCol = {SP.sunColor.x, SP.sunColor.y, SP.sunColor.z, SP.cloudScale};
				cb.skyCloudCol = {SP.cloudColor.x, SP.cloudColor.y, SP.cloudColor.z, 0.f};
				// .x intensite des etoiles, .y leur densite, .z nombre de lunes.
				cb.skyP7 = {SP.starIntensity, SP.starDensity, (float32)SP.moonCount, 0.f};
				// LUNES. Le tableau est parcouru sans cas particulier : « une » et
				// « plusieurs » suivent le meme chemin.
				{
					const NkVec4f zeroA{0.f, 1.f, 0.f, 0.f}; // rayon 0 = lune eteinte
					NkVec4f mA[2] = {zeroA, zeroA};
					NkVec4f mB[2] = {{0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f}};
					for (int32 m = 0; m < NkSkyParams::kMaxMoons && m < SP.moonCount; ++m) {
						const auto &Mo = SP.moons[m];
						mA[m] = {Mo.direction.x, Mo.direction.y, Mo.direction.z, Mo.angularSize};
						mB[m] = {Mo.color.x, Mo.color.y, Mo.color.z, Mo.brightness};
					}
					cb.skyMoonA0 = mA[0];
					cb.skyMoonB0 = mB[0];
					cb.skyMoonA1 = mA[1];
					cb.skyMoonB1 = mB[1];
					cb.skyMoonPhase = {SP.moons[0].phase, SP.moons[0].manualPhase ? 1.f : 0.f, SP.moons[1].phase,
									   SP.moons[1].manualPhase ? 1.f : 0.f};
					cb.skyStars2 = {SP.starRotation, SP.shootingRate, 0.f, 0.f};

					// ── HOSEK-WILKIE : cuisson par image ─────────────────────────
					// L'interpolation complete (3 canaux x 10 valeurs x 4 blocs de
					// Bezier) coute quelques centaines de multiplications : la
					// recuire a chaque image est plus simple et plus sur qu'un cache
					// avec detection de changement, pour un cout invisible.
					if (!mSkyFromCubemap && SP.model == NkSkyModel::NK_SkyModel_Hosek) {
						NkVec3f toSun = {-SP.sunDirection.x, -SP.sunDirection.y, -SP.sunDirection.z};
						const float32 sl = std::sqrt(toSun.x * toSun.x + toSun.y * toSun.y + toSun.z * toSun.z);
						const float32 elev = sl > 1e-6f ? std::asin(toSun.y / sl) : 1.f;
						NkVec3f alb = SP.ground; // le SOL de la scene sert d'albedo : c'est lui qui renvoie

						NkHosekSkyCoeffs cur;
						// Le modele n'est pas defini sous l'horizon : on cuit au ras
						// (0,5 deg) et le FONDU ci-dessous fait la nuit.
						NkHosekCookRGB(SP.turbidity, alb, elev < 0.0087f ? 0.0087f : elev, cur);

						// ── NORMALISATION SANS OEIL ──────────────────────────────
						// Le facteur d'exposition n'est PAS regle a la main : on cuit
						// une REFERENCE (soleil a 47 deg, meme turbidite, meme albedo)
						// et on evalue sa luminance au zenith. L'echelle amene cette
						// reference a 1,0 : comme Preetham et l'atmosphere, donc
						// changer de modele ne fait pas sauter l'exposition, et le
						// cycle du jour garde sa dynamique (la reference est FIXE, le
						// ciel courant varie autour).
						const float32 kRefElev = 0.82f;
						NkHosekSkyCoeffs ref;
						NkHosekCookRGB(SP.turbidity, alb, kRefElev, ref);
						const NkVec3f zr = NkHosekEvalRGB(ref, 1.f, 1.5707963f - kRefElev);
						const float32 refLuminance = 0.2126f * zr.x + 0.7152f * zr.y + 0.0722f * zr.z;
						const float32 scale = SP.sunIntensity / (refLuminance > 1e-6f ? refLuminance : 1e-6f);
						// Fondu crepusculaire sur ~8 deg sous l'horizon.
						const float32 fade = elev > 0.f ? 1.f : (elev < -0.14f ? 0.f : 1.f + elev / 0.14f);

						for (int32 i = 0; i < 9; i++)
							cb.skyHosekCoef[i] = {cur.coef[i].x, cur.coef[i].y, cur.coef[i].z, i == 0 ? scale : 0.f};
						cb.skyHosekRad = {cur.radiance.x, cur.radiance.y, cur.radiance.z, fade};
					}
				}
			}
			cb.viewMode = (float32)mViewMode; // 0=rendered(PBR) 1=solid/unlit (indépendant du wireframe)
			cb.matcapId = (float32)mMatcapId; // index 0..29 dans l'atlas des 30 matcaps
			// .x = 1 si une matcap PERSONNALISEE remplace l'atlas (cf. SetMatcapTexture) :
			// le shader echantillonne alors la texture entiere au lieu d'une tuile.
			// .y = LUMINOSITE DU CIEL AFFICHE. Le shader Skybox multipliait son
			// echantillon par iblStrength (0.05 par defaut) : le ciel sortait a
			// 5 % de sa luminosite, donc quasi noir, et paraissait absent alors
			// qu'il etait correctement genere. Ce sont deux grandeurs distinctes.
			// viewOpts.z = 1 si les tables LTC sont chargees (bindings 29/30) :
			// le shader bascule alors le speculaire surfacique du point
			// representatif vers l'integration LTC.
			// viewOpts.w (03/12/2026) = l'echelle de stockage des cubes d'IBL pour la part miroir du
			// cube du ciel (voir echMiroir plus haut) ; 0 sans echelle : le chemin d'avant.
			// viewOpts.x = -1 (08/12/2026) : NK_CONE_SPECULAIRE_MUTATION=1, la contre-epreuve du banc E-4 :
			// le speculaire reprend voxAO (le chemin d'avant) au lieu du cone le long de R. Sans matcap perso seulement
			// (le test du nuanceur est viewOpts.x > 0,5 pour la matcap : -1 n'y change rien).
			static const bool sConeSpecMutation = nkentseu::env::GetEnvVar("NK_CONE_SPECULAIRE_MUTATION") != nullptr;
			cb.viewOpts = {mMatcapCustom ? 1.f : (sConeSpecMutation ? -1.f : 0.f), mSkyIntensity,
						   (mLTC1Tex.IsValid() && mLTC2Tex.IsValid()) ? 1.f : 0.f, echMiroir};
			// yFlipNDC : UNIQUEMENT consommé par le SKYBOX (reconstruction du view-ray à
			// partir de vNDC). C'est l'orientation Y du VS PLEIN ÉCRAN du skybox, qui
			// n'a PAS d'inputs → le générateur HLSL ne le Y-négate PAS sur DX (il ne
			// négate que les VS 3D avec inputs+varyings). Donc le skybox se comporte
			// comme en OpenGL sur DX (NDC.y=+1 en haut, pas de flip) → yFlipNDC = -1.
			//   - Vulkan : viewport Y-flippé → top = vNDC.y = -1 → yFlipNDC = +1.
			//   - OpenGL ET DX11/DX12 : pas de flip du VS skybox → yFlipNDC = -1.
			// (Le précédent +1 pour DX supposait à tort que le skybox était Y-négaté
			// comme la 3D → HDR/skybox à l'envers sur DX. yFlipNDC ne touche QUE le
			// skybox ; les ombres au sol ne dépendent PAS de yFlipNDC.)
			// (01/12/2026) la convention est lue a UN endroit, ScreenYSign (les reflets dans l'ecran la lisent
			// aussi) ; le calcul d'avant, identique, garde ici :
			//   originAtTop = api VULKAN || METAL || DX11 || DX12 ; cb.yFlipNDC = originAtTop ? +1 : -1
			// (le commentaire ci-dessus, « DX : -1 », est d'avant la correction du 07/09/2026 : le code dit +1 sur DX.)
			cb.yFlipNDC = ScreenYSign();
			// Phase Planar Reflection : applique aussi la correction Vulkan
			// clip-space à mirrorViewProj (sinon le sampling du RT serait clippé
			// ou inversé sur Vulkan/DX). Identity en l'absence de reflet planaire.
			cb.mirrorViewProj = mCtx.mirrorViewProj;
			const auto reflApi = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			if (reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
				reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Metal) {
				NkMat4f vkClip = NkMat4f::Identity();
				vkClip[2][2] = 0.5f;
				vkClip[3][2] = 0.5f;
				cb.mirrorViewProj = vkClip * cb.mirrorViewProj;
			} else if (reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
					   reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12) {
				// DX : Z-remap [-1,1]→[0,1] (comme VK) ET FLIP Y du mirrorViewProj de
				// sampling. Vérifié PAR COMPARAISON VISUELLE demo4 DX12 vs VK (caméra
				// figée NK_FIX_CAM) : SANS ce flip Y, le reflet planaire du sol échantillonne
				// la MAUVAISE région (sol au lieu du bâtiment miroir, diff lower-third ~155
				// vs VK) ; AVEC, le reflet correspond EXACTEMENT à VK (diff ~0.1). Le RT de
				// réflexion est rendu par le pipeline 3D (VS HLSL Y-négaté → RT Y-down) ; la
				// coord projetée du sol doit donc être re-flippée en Y pour adresser la bonne
				// ligne. (Le retrait précédent : commit b0d81291, était une mauvaise
				// correction du symptôme "reflet dans l'espace", en réalité dû au HDR/skybox
				// inversé, depuis corrigé par yFlipNDC ; on rétablit donc ce flip Y.)
				NkMat4f dxClip = NkMat4f::Identity();
				dxClip[2][2] = 0.5f;
				dxClip[3][2] = 0.5f;
				// Le RT de reflexion n'est plus rendu Y-down (negation retiree) :
				// plus de re-flip. Mesure : reflet A a 278.5 et asymetrie 0.00 sur les
				// quatre dorsaux. C'etait une VRAIE compensation, elle part.
				cb.mirrorViewProj = dxClip * cb.mirrorViewProj;
			}
			// Flag isMirrorPass : lu par les shaders (Layered) pour skip le
			// shadow sampling pendant les passes miroir (les positions world
			// sont en Y inverse -> sample shadow incorrect).
			// cb.reflectionFlags = {mPendingMirrorActive ? 1.f : 0.f, 0.f, 0.f, 0.f};
			// (09/12/2026) .y = le poids du reflet ambiant F0 x A + B (SetReflectionWeightF0, pbr.frag) ; 0 : d'avant
			// cb.reflectionFlags = {mPendingMirrorActive ? 1.f : 0.f, mReflectionWeightF0 ? 1.f : 0.f, 0.f, 0.f};
			// (09/12/2026) .z = 1 avec NK_REFLET_PLAN_SOUS_HORIZON=1 : le reflet plan garde ses prises sous
			// l'horizon du plan (le chemin d'avant, la contre-epreuve ; pbr.frag, NkRefletPlanLire)
			const char *belowHorizon = env::GetEnvVar("NK_REFLET_PLAN_SOUS_HORIZON");
			cb.reflectionFlags = {mPendingMirrorActive ? 1.f : 0.f, mReflectionWeightF0 ? 1.f : 0.f,
								  (belowHorizon && belowHorizon[0] == '1') ? 1.f : 0.f, 0.f};
			// Dans un miroir, les positions du monde sont retournées : l'abri et les flaques y seraient faux.
			cb.rainState = mPendingMirrorActive ? NkVec4f{0.f, 0.f, 0.f, 0.f} : mRain.GetSurface().state;
			cb.rainShelter = mRain.GetSurface().shelter;
			// (14/12/2026, rendu-tr-socle, D4) ESSAI RETIRE : le plan de la passe dans le bloc camera (partage par tous
			// les plans d'une image, voir PBRCamUBO). Le plan vient avec le dessin du ciel : DrawSkybox. Texte d'alors
			// :
			// {
			// 	static const bool sSkyBefore = env::GetEnvVar("NK_MIROIR_CIEL_AVANT") != nullptr;
			// 	cb.planMiroir = (mPendingMirrorActive && mPendingMirrorPlan && !sSkyBefore) ? mPendingClipPlane
			// 																			 : NkVec4f{0.f, 0.f, 0.f, 0.f};
			// }
			// Phase Planar Reflection fix : ecrire dans le bon UBO selon le mode.
			// Sans cette redirection, Flush principal (qui suit FlushIntoRT)
			// ecrasait le UBO main avec reflectionFlags=0 + view=real, perdant
			// l'etat mirror.
			if (mPendingMirrorActive) {
				if (mFrameSlot < mUBOCameraMirrorRing.Size())
					mDevice->WriteBuffer(mUBOCameraMirrorRing[mFrameSlot], &cb, sizeof(cb));
			} else {
				if (mFrameSlot < mUBOCameraRing.Size())
					mDevice->WriteBuffer(mUBOCameraRing[mFrameSlot], &cb, sizeof(cb));
			}

			// Lights UBO
			// ── EXTENSION DU BLOC (2026-08-09), et POURQUOI cette forme ────────
			// `extra` est ajoute EN QUEUE, apres count/_p : jamais avant : les
			// AUTRES shaders (Skin, Layered, CarPaint...) declarent l'ancien bloc
			// et liront toujours `count` au meme decalage ; un bloc plus court
			// ignore simplement les octets qui suivent. Cote pbr.frag, les trois
			// remplisseurs sont des SCALAIRES (`_pad0.._pad2`), pas un tableau :
			// en std140 un tableau d'int a un pas de 16 octets (48 au lieu de 12)
			// et `extras` aurait ete lu 48 octets trop loin : le piege exact qui
			// a fait echouer (et reverter) la tentative precedente.
			struct LightsBlock {
					NkVec4f pos[32], color[32], dir[32], angles[32];
					int32 count, _p[3];
					// .x = loi d'attenuation (0 heritee, 1 physique 1/d² fenetree)
					// .y = largeur surfacique (m)  .z = hauteur (m)  .w reserve
					NkVec4f extra[32];
			} lb{};

			static_assert(offsetof(LightsBlock, extra) == 4 * 32 * 16 + 16,
						  "LightsBlock.extra doit suivre count+12 octets : le shader "
						  "le lit a cet offset exact (scalaires _pad0.._pad2)");

			lb.count = (int32)mCtx.lights.Size();
			for (int32 i = 0; i < lb.count && i < 32; i++) {
				auto &l = mCtx.lights[i];
				lb.pos[i] = {l.position.x, l.position.y, l.position.z, (float32)l.type};
				// EN LOI PHYSIQUE, L'INTENSITE EST UNE PUISSANCE EN WATTS (comme
				// Blender) : convertie ICI en intensite radiante selon la geometrie
				// de l'emetteur, pour que « 1000 W » eclaire pareil dans les deux
				// logiciels. Sans cette normalisation, la loi 1/d² etait juste mais
				// inutilisable : une intensite reglee a l'oeil pour la loi heritee
				// (~8) ne represente presque aucune energie en 1/d² (mesure par
				// capture : scene quasi noire).
				//   ponctuelle : I = P / 4π   (toute la sphere)
				//   spot       : I = P / (2π(1-cos θext)) (l'energie reste dans le cone)
				//   surfacique : I = P / π    (emetteur lambertien, approximation
				//                ponctuelle en attendant LTC)
				// La directionnelle n'attenue pas : la loi ne la concerne pas.
				// (21/12/2026) la conversion vit dans NkLightLaw.h : le rebond la lit aussi
				const float32 inten = NkLightIntensity(l);
				lb.color[i] = {l.color.x, l.color.y, l.color.z, inten};
				// Négative, la portée dit le côté de la carte du soleil voilé (NkCloudSunPass, NkShadowAtlas.glsli).
				lb.dir[i] = {l.direction.x, l.direction.y, l.direction.z,
							 i == mCloudLight ? -NkVolumetricClouds::kShadowTile : l.range};
				// angles : .x = cos(inner), .y = cos(outer) (precompute pour le shader),
				// .z = castShadow flag, .w = cookieIdx (-1 = pas de cookie).
				const float deg2rad = 3.14159265f / 180.f;
				// (17/11/2026, temps-reel-realiste) SONDE NK_OMBRE_SOLEIL_OFF=1 : les lumieres DIRECTIONNELLES ne
				// consultent plus la carte d'ombre (diagnostic du soleil qui n'entre pas dans le sejour de l'archviz :
				// separe « la lumiere n'arrive pas » de « la carte d'ombre la bloque »). Absente : rien ne change.
				static int32 sSunShadowOff = -1;
				if (sSunShadowOff < 0) {
					const char *v = env::GetEnvVar("NK_OMBRE_SOLEIL_OFF");
					sSunShadowOff = (v && v[0] == '1') ? 1 : 0;
				}
				const bool castsShadow =
					l.castShadow && !(sSunShadowOff == 1 && l.type == NkLightType::NK_LightType_Directional);
				lb.angles[i] = {std::cos(l.innerAngle * deg2rad), std::cos(l.outerAngle * deg2rad),
								(float32)castsShadow, (float32)l.cookieIdx};
				// Enfin televersees : la loi d'attenuation choisie ET les dimensions
				// de la surfacique (le panneau les exposait, le fichier les gardait,
				// le GPU ne les voyait jamais : defaut n°3 du carnet).
				// .w = TAILLE DE LA SOURCE pour le lobe speculaire (T31) : rayon
				// angulaire (rad) pour la directionnelle, rayon (m) pour la
				// ponctuelle et le projecteur ; 0 pour la surfacique, dont le
				// panneau elargit deja le reflet. Borne a >= 0 : une taille
				// negative n'a pas de sens et retrecirait le lobe.
				float32 sourceSize = 0.f;
				if (l.type == NkLightType::NK_LightType_Directional)
					sourceSize = l.sunAngularRadius;
				else if (l.type == NkLightType::NK_LightType_Point || l.type == NkLightType::NK_LightType_Spot)
					sourceSize = l.sourceRadius;
				if (!(sourceSize > 0.f))
					sourceSize = 0.f;
				lb.extra[i] = {(float32)l.attenuationMode, l.areaWidth, l.areaHeight, sourceSize};
			}
			if (mFrameSlot < mUBOLightsRing.Size())
				mDevice->WriteBuffer(mUBOLightsRing[mFrameSlot], &lb, sizeof(lb));
		}
	} // namespace renderer
} // namespace nkentseu
