/**
 * @file NkRendererConfig.h
 * @brief La configuration du renderer : sous-systèmes actifs, mode du pipeline 3D, niveau de qualité, et préréglages
 *        prêts à l'emploi.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Configuration du renderer. Trois axes orthogonaux :
 *
 *           1. NkSubsystemFlags  : QUELS sous-systemes activer (opt-in granulaire)
 *           2. NkPipelineMode    : COMMENT le scene 3D est rasterisee (Forward / Forward+ / Deferred)
 *           3. NkRenderQuality   : combien de samples/casc/passes (Mobile..Cinematic)
 *
 *          + presets prets a l'emploi : ForGame / ForFilm / ForArchviz / For2D / ForEditor / ForMinimal
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERERCONFIG_H__
#define __NKENTSEU_NKRENDERER_NKRENDERERCONFIG_H__
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkCGXDetect.h"
#include "NKCore/NkPlatform.h" // NkGetPlatformInfo : etage RUNTIME de ForTarget
#include "NKContainers/String/NkString.h"
#include "NKMath/NkVec.h"

namespace nkentseu {
	namespace renderer {

		/// @brief L'interface graphique, reprise du module graphique.
		using NkGraphicsApi = graphics::NkGraphicsApi;

		// =====================================================================
		// SubsystemFlags : opt-in granulaire
		// L'utilisateur peut activer SEULEMENT ce qu'il consomme :
		//   ex. un jeu 2D : NK_SubsystemFlags_Render_2D | NK_SubsystemFlags_Text
		//   ex. un viewer model 3D : NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Shadow |
		//   NK_SubsystemFlags_Post_Process ex. tout : NK_SubsystemFlags_All
		// =====================================================================
		/// @brief Les sous-systèmes du moteur, à combiner.
		enum NkSubsystemFlags : uint32 {
			NK_SubsystemFlags_None = 0, ///< Aucun sous-système.
			NK_SubsystemFlags_Render_2D = 1u << 0,	  ///< batched sprites/shapes/lines
			NK_SubsystemFlags_Render_3D = 1u << 1,	  ///< mesh draw 3D
			NK_SubsystemFlags_Text = 1u << 2,		  ///< NKFont bridge (depend de RENDER2D)
			NK_SubsystemFlags_UI = 1u << 3,			  ///< NKUI bridge (depend de RENDER2D + TEXT)
			NK_SubsystemFlags_Shadow = 1u << 4,		  ///< CSM + PCSS (depend de RENDER3D)
			NK_SubsystemFlags_Post_Process = 1u << 5, ///< tonemap/bloom/fxaa/ssao
			NK_SubsystemFlags_VFX = 1u << 6,		  ///< particles + trails + decals
			NK_SubsystemFlags_Animation = 1u << 7,	  ///< skeletal + skinning + blendshapes
			NK_SubsystemFlags_Overlay = 1u << 8,	  ///< debug overlay (stats, gizmos) (depend de RENDER2D + TEXT)
			NK_SubsystemFlags_Simulation = 1u << 9,	  ///< physics debug viz
			NK_SubsystemFlags_Offscreen = 1u << 10,	  ///< render-to-texture targets
			NK_SubsystemFlags_Raytracing = 1u << 11,  ///< RT/path tracing (require RT-capable backend)
			NK_SubsystemFlags_GPU_Culling = 1u << 12, ///< compute-based frustum/occlusion culling

			/// @brief Bundles courants
			NK_SubsystemFlags_2D_Essentials = NK_SubsystemFlags_Render_2D | NK_SubsystemFlags_Text,
			NK_SubsystemFlags_3D_Base = ///< Le socle du rendu 3D.
				NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Shadow | NK_SubsystemFlags_Post_Process,
			/// @brief Les outils de mise au point.
			NK_SubsystemFlags_Debug = NK_SubsystemFlags_Overlay | NK_SubsystemFlags_Simulation,
			NK_SubsystemFlags_All = 0xFFFFFFFFu, ///< Tous les sous-systèmes.
		};

		/// @brief Réunit deux ensembles de sous-systèmes.
		/// @param a Premier ensemble.
		/// @param b Second ensemble.
		/// @return La réunion.
		inline NkSubsystemFlags operator|(NkSubsystemFlags a, NkSubsystemFlags b) noexcept {
			return static_cast<NkSubsystemFlags>(static_cast<uint32>(a) | static_cast<uint32>(b));
		}

		/// @brief Les sous-systèmes communs à deux ensembles.
		/// @param a Premier ensemble.
		/// @param b Second ensemble.
		/// @return L'intersection.
		inline NkSubsystemFlags operator&(NkSubsystemFlags a, NkSubsystemFlags b) noexcept {
			return static_cast<NkSubsystemFlags>(static_cast<uint32>(a) & static_cast<uint32>(b));
		}

		/// @brief Dit si un ensemble contient un sous-système.
		/// @param set L'ensemble.
		/// @param f Le sous-système.
		/// @return Vrai s'il le contient.
		inline bool NkHasFlag(NkSubsystemFlags set, NkSubsystemFlags f) noexcept {
			return (static_cast<uint32>(set) & static_cast<uint32>(f)) != 0;
		}

		// =====================================================================
		// Quality / Pipeline
		// =====================================================================
		/// @brief Le niveau de qualité du rendu.
		enum class NkRenderQuality : uint8 {
			NK_RenderQuality_Mobile = 0, ///< Appareil mobile.
			NK_RenderQuality_Low = 1, ///< Bas.
			NK_RenderQuality_Medium = 2, ///< Moyen.
			NK_RenderQuality_High = 3, ///< Haut.
			NK_RenderQuality_Ultra = 4, ///< Très haut.
			NK_RenderQuality_Cinematic = 5, ///< Qualité de film.
		};

		/// @brief La façon d'organiser le rendu.
		enum class NkPipelineMode : uint8 {
			NK_PipelineMode_Forward = 0,	  ///< simple, mobile-friendly
			NK_PipelineMode_Deferred = 1,	  ///< many lights, no forward MSAA
			NK_PipelineMode_Forward_Plus = 2, ///< clustered light culling, MSAA-friendly (default desktop)
			NK_PipelineMode_Tiled_Deferred = 3, ///< Différé par tuiles.
		};

		// =====================================================================
		// Sub-configs
		// =====================================================================
		/// @brief La configuration des ombres.
		struct NkShadowConfig {
				/// @brief NB: pour ne PAS allouer le sous-systeme shadow, retirer NK_SubsystemFlags_Shadow
				/// des subsystems flags. Ce `enabled` est un toggle runtime (active/desactive
				/// les passes shadow sans liberer les ressources).
				bool enabled = true;
				uint32 cascadeCount = 4;  ///< CSM split count (UE5 utilise 4)
				uint32 resolution = 2048; ///< par cascade
				float32 maxDistance = 200.f; ///< Distance au-delà de laquelle il n'y a plus d'ombre.
				float32 cascadeLambda = 0.85f; ///< 0=lineaire, 1=logarithmique
				bool softShadows = true;	   ///< PCF 3x3
				/// @brief PCSS PAR DEFAUT (decision de Rihen, 10 aout) : contact net,
				/// penombre qui grandit : le comportement d'une vraie source.
				bool pcss = true;
				float32 normalBias = 0.005f; ///< Décalage le long de la normale contre les taches d'ombre.
				float32 depthBias = 1.25f; ///< Décalage de profondeur.
				uint32 poissonSamples = 16; ///< Nombre d'échantillons de la pénombre.
				// ── Reglages REELLEMENT transmis aux shadow maps (2026-08) ──────
				/// @brief Les deux champs de biais ci-dessus datent d'une autre
				/// implementation et n'atteignaient JAMAIS les shadow maps
				/// virtuelles : on croyait regler le biais, rien ne bougeait.
				/// Ceux-ci leur sont passes a l'initialisation et se modifient a
				/// chaud.
				///   slopeBias        : anti-acne fin, en profondeur.
				///   normalBiasTexels : decale le point le long de sa normale, en
				///                      TEXELS du tile echantillonne. C'est LUI qui
				///                      empeche un objet de projeter son ombre sur
				///                      lui-meme. En texels et non en metres : une
				///                      constante monde (5 cm) etait juste pour la
				///                      cascade lointaine et 10 a 100 fois trop
				///                      grande pour la proche -- l'ombre ne touchait
				///                      plus le pied des objets.
				///   softness         : rayon du filtre, donc la douceur de la
				///                      penombre.
				/// Defauts identiques a ceux des shadow maps : rien ne change tant
				/// qu'on n'y touche pas.
				/// ZERO PAR DEFAUT (Rihen, 10 aout) : l'anti-acne est porte par le
				/// biais rasterizer du caster et le plan recepteur : ce biais-ci
				/// reste un levier de secours du panneau.
				float32 slopeBias = 0.f;
				/// @brief ZERO PAR DEFAUT (meme decision) : le plan recepteur du PCF tient
				/// les taps, le biais rasterizer tient le tap central. (Le culling
				/// des faces avant a ete essaye et REJETE : il eclairait l'interieur
				/// des objets fermes : dans un modeleur la camera y entre.)
				float32 normalBiasTexels = 0.f;
				/// @brief 0.005 PAR DEFAUT (Rihen, 10 aout : corrige de 0.05) : en PCSS
				/// c'est la TAILLE DE SOURCE (penombre max ~5 texels sur 4096), le
				/// contact reste net par construction.
				float32 softness = 0.005f;
		};

		// ── LE POINT BLANC DE LA COURBE ACES ────────────────────────────────
		/// @brief Valeur HDR (apres exposition) a partir de laquelle ACESFilm() rend
		/// exactement 1.0 : le blanc affiche. Tout ce qui depasse est ecrete.
		///
		/// Ce n'est pas un reglage : c'est la racine de la courbe employee dans
		/// pp_tonemap. En posant mapped = 1 dans
		///     (x(2.51x + 0.03)) / (x(2.43x + 0.59) + 0.14)
		/// il vient 0.08x^2 - 0.56x - 0.14 = 0, soit x = 7.24.
		///
		/// A QUOI CA SERT : les nombres que l'utilisateur regle (seuil de bloom,
		/// intensite d'emission) etaient exprimes en unites-SCENE alors qu'il
		/// raisonne en unites-ECRAN. Un seuil a 0.85 se lisait « juste sous le
		/// blanc » alors qu'il etait 3,1 diaphragmes EN DESSOUS : toute surface
		/// diffuse bien eclairee entrait dans le bloom, et flouter une grande
		/// zone diffuse sur un grand rayon donne une bouillie, pas un halo.
		/// (Rihen, 14 aout : « pourquoi le halo ressemble-t-il a une eponge ? »)
		///
		/// Le blanc en unites HDR depend de l'exposition : blanc = 7.24 / exposition.
		static constexpr float32 kNkAcesWhitePoint = 7.24f;

		// ── LE STYLE DE RENDU DE LA SCENE (07/12/2026) ─────
		/// @brief Ordre de Rodolf : « en fonction de ce que l'utilisateur veut, aller sur un ton realiste, toon ou
		///        custom ».
		/// Le style decide de la FIN de la chaine (pp_tonemap), jamais des reglages enregistres : revenir au Realiste
		/// rend l'image d'avant au bit, quels que soient les reglages poses entre-temps.
		///   REALISTE     : la chaine d'avant (ACES, exposition, halo, SSAO, saturation si colorGrading...), au bit.
		///   DESSINE      : la couleur de la scene sort BRUTE, bornee a [0, 1], encodee en sRGB exact : la palette d'un
		///                  toon (SetToonPalette) sort telle quelle. Ni courbe, ni exposition, ni halo, ni SSAO, ni
		///                  saturation, ni table, ni vignette, ni grain.
		///   PERSONNALISE : la courbe choisie (NkPostConfig::courbe), l'exposition, le contraste et la saturation
		///                  (appliques meme sans colorGrading) ; halo, SSAO, table, vignette, grain comme configures.
		enum class NkRenderLook : uint8 {
			NK_RenderLook_Realistic = 0, ///< Rendu réaliste.
			NK_RenderLook_Drawn = 1, ///< Rendu dessiné.
			NK_RenderLook_Custom = 2, ///< Réglages personnels.
		};
		/// @brief Courbe de tons du style Personnalise (le Realiste garde ACES). AUCUNE borne simplement la couleur a
		///        [0, 1].
		/// NEUTRE : la courbe « PBR Neutral » de Khronos (couleurs de base intactes jusqu'a 0,76, compression au-dela).
		/// (07/12) Ancien nom : `enum class NkToneCurve`. Renomme parce que
		/// renderer::NkCourbeTons existe deja : la courbe a points de l'etalonnage (Tools/PostProcess/NkColorGrading.h)
		/// ; tout fichier qui incluait les deux (NKCraft : NkDemo3D.cpp, NkRealisticRender.cpp) ne compilait plus.
		enum class NkToneOperator : uint8 {
			NK_ToneOperator_Aces = 0, ///< Courbe filmique de référence.
			NK_ToneOperator_Neutral = 1, ///< Courbe neutre.
			NK_ToneOperator_Reinhard = 2, ///< Courbe de Reinhard.
			NK_ToneOperator_None = 3, ///< Sans courbe.
		};

		/// @brief La configuration des post-traitements.
		struct NkPostConfig {
				/// @brief Tone mapping
				bool toneMapping = true;
				bool aces = true; ///< ACES Filmic ; sinon Reinhard
				float32 exposure = 1.f; ///< Exposition.
				float32 gamma = 2.2f; ///< Correction gamma.
				/// @brief Garde-fou HDR : borne max des valeurs HDR AVANT bloom + tonemap. Protege
				/// le materiel d'un emballement (valeurs HDR pathologiques -> bloom geant ->
				/// surcharge GPU -> extinction PC, cf. scenes sur-exposees facon Blender/UE).
				/// Inoffensif pour un rendu sain (un HDR normal de scene reste < ~16).
				///  > 0  : clamp actif a cette valeur (defaut 64, securite).
				///  <= 0 : DESACTIVE (aucun clamp), pour machines capables.
				/// Override runtime : variable d'env NK_HDR_CLAMP (ex. NK_HDR_CLAMP=0 off).
				float32 hdrSafetyClamp = 64.f;
				/// @brief Bloom (inline 13-sample cross dans tonemap ; dual-Kawase multi-pass a venir)
				bool bloom = true;
				/// @brief SEUIL EN FRACTION DU BLANC AFFICHE, depuis le 15 aout : plus en
				/// HDR absolu. 1.0 = « seules les sources plus brillantes que le
				/// blanc irradient », qui est la definition meme d'un bloom.
				/// L'ancien defaut valait 0.85 en unites HDR, soit 3,1 diaphragmes
				/// SOUS le blanc : un sol d'albedo 0.8 sous une lumiere a 1.1 y
				/// entrait, d'ou l'eponge. La conversion en HDR se fait au montage
				/// de la passe (x kNkAcesWhitePoint / exposition resolue).
				float32 bloomThreshold = 1.f;
				float32 bloomStrength = 1.5f; ///< intensite de la halo
				uint32 bloomPasses = 6; ///< Nombre de niveaux du halo.
				// (09/12/2026) LE HALO DU TRACEUR (NkFinitionImage, Halo) : > 0, la loi du traceur, son
				// rayon en fraction de la HAUTEUR rendue. Le seuil se lit alors en lumiere EXPOSEE (bloomThreshold /
				// exposition, sans le blanc d'ACES : le traceur irradie des 1, le temps reel des 7,24) et les six
				// niveaux de la remontee sont ponderes pour rendre trois gaussiennes r, 2r, 4r (0,5 0,3 0,2) au lieu de
				// l'eparpillement unique (0,7 : 55 % de l'energie dans les 4 premiers pixels, le traceur 28 % ;
				// outils\halo_sim.py du chantier). 0 : le halo d'avant, au bit.
				float32 tracerBloomRadius = 0.f; ///< Rayon du halo du traceur, zéro pour le halo d'avant.
				/// @brief SSAO (ground-truth ambient occlusion)
				bool ssao = true;
				float32 ssaoRadius = 0.5f; ///< en METRES depuis la v1 (rayon monde projete)
				float32 ssaoBias = 0.025f; ///< Décalage de l'occlusion en espace écran contre les taches.
				/// @brief Poids de l'obscurance dans le tonemap. 0 = AO nulle meme si la
				/// passe tourne : le reglage honnete pour « attenuer sans couper ».
				float32 ssaoIntensity = 1.f;
				uint32 ssaoSamples = 32; ///< Nombre d'échantillons de l'occlusion.
				/// @brief (02/12/2026) Le SSAO lit la profondeur au CENTRE d'un
				/// texel choisi sans ambiguite (pp_ssao.frag.nksl, NkCentreTexel), lecture ET reconstruction de la
				/// position. La passe tourne en demi-resolution sur la profondeur pleine : le centre de ses pixels
				/// tombe sur la frontiere de deux texels, que les dorsaux tranchent chacun a leur maniere (bandes du
				/// sol sous OpenGL). Faux par defaut : le calcul d'avant, au bit (PV3DE, NKCraft).
				/// NK_SSAO_CENTRE_TEXEL=1 ou 0, outil de mesure, l'emporte (NkPostChoice.h).
				bool ssaoCenterTexel = false;
				/// @brief (22/12/2026) L'OMBRE DE CONTACT : la passe SSAO en mode « contact » (seuls
				/// comptent les occludeurs qui font face au point ET sont au-dessus de lui, pp_ssao.frag.nksl), quand
				/// la SSAO (ssao) est eteinte. Le trait sombre sous une boule posee, au traceur : la lumiere du ciel et
				/// des rebonds qui ne passe plus pres du contact, que la grille de sondes, trop grossiere, ne porte
				/// pas. Faux ici (rien ne change pour PV3DE, NogeDemo, l'ancien rendu) ; vrai dans la configuration
				/// commune (NkRrImageConfig : la vue de NKCraft, Noge sous l'image commune) et dans la description de
				/// la scene (occlusion.contact). Quand ssao est vraie, la SSAO l'emporte, au bit. NK_OMBRE_CONTACT=0 :
				/// l'avant, au bit (aucune passe ; NkPostChoice.h). Les valeurs : mesurees contre le traceur
				/// (dans les notes de suivi).
				bool contact = false;
				/// Mesure (passage 4, piece_a4 contre le traceur) : rayon 0,5 m et force 3
				/// comblent 0,79 de l'ecart du sol sous la boule, l'image entiere bouge de +0,04/255, le bas de la
				/// boule ne bouge pas ; force 4 : 1,00 mais l'image +0,07 ; rayon 0,8 ou 1 : trop sombre (1,67 ; 1,80)
				/// ; 0,15 m : rien (0,08). (22/12/2026) L'OMBRE DE CONTACT PAR RAYONS (NkContactRayons,
				/// pp_ssao.frag.nksl) : le rayon est la LONGUEUR des rayons montants (l'epaisseur supposee d'un objet :
				/// 0,3 fois), la force multiplie l'occlusion moyenne des rayons (dans [0, 1]), le biais est l'ecart
				/// minimal derriere la surface vue. Mesure (passage 3) : 0,35 m et 2 mettent le
				/// creux au contact (y 452, comme le traceur), comblent 1,02 du sol et 0,85 du bord, l'image entiere
				/// 7,27 -> 7,25 ; 0,5 m : le sol plus loin trop sombre.
				// float32 contactRadius = 0.5f;  // (la somme des occludeurs vus)
				// float32 contactForce = 3.f;   //
				float32 contactRadius = 0.35f; ///< en METRES : la longueur des rayons
				float32 contactBiais = 0.01f;  ///< en METRES, comme ssaoBias
				float32 contactForce = 2.f;	   ///< l'occlusion moyenne des rayons, multipliee
				bool hbao = false;			   ///< upgrade vers HBAO (qualite > SSAO)
				/// @brief DOF
				bool dof = false;
				float32 dofFocusDist = 10.f; ///< Distance de mise au point de la profondeur de champ.
				float32 dofAperture = 0.1f; ///< Ouverture de la profondeur de champ.
				/// @brief Motion blur
				bool motionBlur = false;
				float32 motionBlurShutter = 0.5f; ///< Part du temps d'image pendant laquelle l'obturateur reste ouvert.
				/// @brief AA
				bool fxaa = true;
				bool taa = false; ///< necessite history buffer + jittered proj
				/// @brief (02/12/2026) Les VARIANTES de reglage du TAA, un champ de
				/// bits lu par pp_taa.frag.nksl et pp_taau.frag.nksl (1024 : le poids anti-clignotement d'Unreal en
				/// mouvement ; 2048 : la confiance gardee quand la boite rogne peu ; 4096 : l'image courante filtree).
				/// -1 (le defaut) ou 0 : aucune, le TAA d'avant. Noge y pose 7168 au lieu d'ecrire dans l'environnement
				/// du processus. NK_TAA_VARIANTE, outil de mesure, l'emporte quand elle est posee (NkPostChoice.h).
				int32 taaVariants = -1;
				/// @brief Color grading
				bool colorGrading = false;
				/// @brief (07/12/2026) Lu par pp_tonemap dans le style PERSONNALISE seulement (avant : par
				/// AUCUN nuanceur ; le Realiste l'ignore toujours, pour rester au bit). En log autour de 0,18, sur la
				/// luminance apres la courbe, les rapports des canaux gardes. Borne a [0,01 ; 5].
				float32 contrast = 1.f;
				float32 saturation = 1.f; ///< Saturation des couleurs.
				/// @brief (07/12/2026) Le style de rendu et la courbe du Personnalise (voir NkRenderLook).
				NkRenderLook renderLook = NkRenderLook::NK_RenderLook_Realistic;
				/// @brief Courbe de réduction des hautes lumières.
				NkToneOperator curve = NkToneOperator::NK_ToneOperator_Aces;
				// Phase L : 3D LUT cinema (16^3 par defaut identity).
				// Si lutStrength > 0, le tonemap blend la mapped color avec LUT(mapped).
				// User peut uploader son LUT custom via NkRenderer::SetColorGradingLUT().
				float32 lutStrength = 0.f; ///< 0 = no grading, 1 = full LUT applied
				uint32 lutSize = 16;	   ///< resolution du LUT 3D (16/32/64)
				/// @brief Phase L : Auto-exposure V1 (2026-07-30), la passe PP_AutoExposure
				/// mesure la luminance moyenne LOGARITHMIQUE de la scene (256
				/// echantillons, ponderee vers le centre) dans une cible 1x1, avec
				/// adaptation temporelle facon accommodation de l'oeil ; le tonemap
				/// adapte l'exposure pour que cette moyenne tombe sur `autoExposureKey`.
				/// (La V0 echantillonnait UN pixel : le centre du bloom, d'ou une
				/// exposition pilotee par ce qui se trouvait au milieu de l'ecran.)
				/// 0 = no auto, 1 = full auto-exp (override user exposure).
				/// Override runtime pour test : NK_AUTOEXP=<0..1>, NK_AUTOEXP_SPEED=<v>.
				float32 autoExposureStrength = 0.f;
				/// @brief SEUIL D'ACTIVATION, ECRIT UNE SEULE FOIS. Deux endroits doivent
				/// repondre la MEME chose : celui qui decide si la passe tourne
				/// (IsAutoExposureEnabled) et celui qui decide si le graphe doit
				/// etre reconstruit (SetPostConfig). Les separer, c'est cocher une
				/// case sans obtenir la passe qu'elle demande.
				static constexpr float32 kAutoExposureOn = 0.001f;

				/// @brief L'auto est-elle DEMANDEE par cette config ? (L'override
				/// d'environnement NK_AUTOEXP, lui, ne varie pas en cours de route :
				/// il ne peut donc pas provoquer un changement de jeu de passes.)
				bool AutoExposureRequested() const {
					return autoExposureStrength > kAutoExposureOn;
				}

				float32 autoExposureKey = 0.18f; ///< mid-gray target (Reinhard standard)
				/// @brief Vitesse d'adaptation (unites par seconde) : la valeur converge en
				/// 1 - exp(-dt * vitesse), donc independante du framerate. 2 = ~0.5 s
				/// pour 63 % du chemin, 0 = figee sur la premiere mesure.
				float32 autoExposureSpeed = 2.f;
				/// @brief Bornes de la LUMINANCE mesuree : evitent qu'une scene quasi noire
				/// (luma ~1e-5) fasse exploser l'exposure, ou qu'un flash la tue.
				float32 autoExposureMinLuma = 0.002f;
				float32 autoExposureMaxLuma = 8.f; ///< Luminance maximale prise par l'exposition automatique.
				/// @brief Bornes de l'EXPOSURE resultante (key / luma), appliquees dans le tonemap.
				float32 autoExposureMinExp = 0.05f;
				float32 autoExposureMaxExp = 40.f; ///< Exposition automatique maximale.
				/// @brief (28/11/2026) LA TOLERANCE AVEC HYSTERESIS, en IL : l'exposition ne repart que si la
				/// cible s'ecarte de plus de autoExposureToleranceIL, puis va jusqu'a moins de autoExposureEvStop
				/// (PP_AutoExposure). 0 : l'adaptation continue d'avant, a l'identique (NKCraft, le film, PV3DE). Noge
				/// pose 0,25 / 0,05 (Noge/Rendu/NkRenduNoge.h). Override : NK_AUTOEXP_TOLERANCE=<IL> (0 : coupee).
				float32 autoExposureToleranceIL = 0.f;
				float32 autoExposureEvStop = 0.05f; ///< Pas d'exposition, en indices de lumination.
				/// @brief SSR
				bool ssr = false;
				/// @brief (02/12/2026) Les reflets dans l'ecran BASCULABLES en cours de route : SetPostConfig
				/// avec un autre « ssr » les allume ou les eteint a l'image suivante (NkRendererImpl::BasculerReflets),
				/// sans recreer le renderer ni perdre la scene. Lu a la CREATION seulement : les liaisons 32 a 35 du
				/// jeu global y sont reservees sur les dorsaux ou la configuration allume les reflets (NkSsrDefaults :
				/// Vulkan, DX11). Faux par defaut : un changement de « ssr » apres la creation reste sans effet, comme
				/// avant (PV3DE, Noge, le film). NKCraft le pose, pour sa case « Reflets d'ecran ».
				bool ssrBasculable = false;
				/// @brief Vignette / grain
				bool vignette = false;
				float32 vignetteIntensity = 0.4f; ///< Force de l'assombrissement des bords.
				/// @brief (02/12/2026) LE GRAIN DE FILM, lu par pp_tonemap (avant : par AUCUNE passe) :
				/// apres la table de couleurs, chaque pixel x (1 + 0,25 force n (1 - luminance)), n un bruit
				/// triangulaire dans
				/// ]-1, 1[ fixe par pixel (NkGrainFilm, NkColorGrading.h : la meme loi pour le traceur final). Faux :
				/// rien (le rendu au bit).
				bool filmGrain = false;
				/// @brief La force du grain, de 0 a 1 (lue seulement si filmGrain).
				float32 filmGrainStr = 0.3f;
				/// @brief (02/12/2026) LA NETTETE DE LA SCENE, de 0 a 1 (0 : rien, le rendu au bit) : la loi de
				/// PP_Nettete (adaptative au contraste, bornee par le voisinage : ni halo ni anneau) appliquee dans
				/// pp_tonemap, juste apres ACES, sur la croix des quatre voisins. Pas sous l'exposition locale
				/// (PP_TonemapLE) ; sous E1 (NK_AGRANDIR), la nettete de sortie d'E1 reste la sienne.
				float32 sharpness = 0.f;
		};

		/// @brief La configuration de l'éclairage par image.
		struct NkIBLConfig {
				bool enabled = true; ///< Vrai pour l'activer.
				// AMBIANCE : c'est CETTE valeur qui fait foi. Elle est reappliquee
				// a l'initialisation et ecrasait donc le defaut pose dans
				// NkRender3D -- l'ambiance restait a 0.3 malgre le changement. A
				// 0.3, une scene sans aucune lumiere reste grise et plate.
				float32 iblStrength = 0.05f;   ///< [0..1] multiplicateur du terme ambient IBL
				uint32 irradianceMapSize = 32; ///< diffuse env (32x32 cubemap suffit)
				uint32 specularMapSize = 256;  ///< GGX prefiltered (mips = roughness)
				uint32 brdfLUTSize = 512;	   ///< 2D R16G16
				uint32 prefilterMipCount = 6;  ///< mips de la specular map

				// ── Phase N v0 : source IBL parametrable par l'application ──────
				/// @brief useHDR=false (default) -> gradient sky procedural avec les
				///   couleurs skyTop / horizon / ground ci-dessous.
				/// useHDR=true + hdrPath non vide -> charge un .hdr equirect 360
				///   et l'utilise comme source pour les convolutions IBL CPU.
				///   Cache disque automatique (cf. NkEnvironmentSystem).
				bool useHDR = false;
				NkString hdrPath = ""; ///< Chemin de l'image à large plage lumineuse.

				/// @brief Couleurs du gradient procedural (si useHDR=false).
				math::NkVec3f skyTop = {0.40f, 0.55f, 0.80f};
				math::NkVec3f horizon = {0.45f, 0.48f, 0.52f}; ///< Couleur de l'horizon sans image.
				math::NkVec3f ground = {0.10f, 0.08f, 0.06f}; ///< Couleur du sol sans image.

				/// @brief Phase N v0.5 : afficher le cubemap d'environnement en arriere-plan
				/// (skybox). Sinon le fond reste celui du clear color du framebuffer.
				/// Recommande : true quand useHDR=true pour voir l'environnement HDR
				/// entier (pas juste son reflet sur les objets).
				bool drawSkybox = false;
		};

		/// @brief La configuration des amas de lampes.
		struct NkClusterConfig {
				uint32 tilesX = 16; ///< Nombre de tuiles en largeur.
				uint32 tilesY = 9; ///< Nombre de tuiles en hauteur.
				uint32 sliceCount = 24; ///< depth slices (logarithmique)
				uint32 maxLightsPerCluster = 256; ///< Nombre maximal de lampes par amas.
		};

		/**
		 * @brief Echelle spatiale globale (style Blender).
		 *
		 * Convention : 1 unite world-space = `metersPerUnit` metres reels.
		 *   metersPerUnit = 1.f    -> 1 unit = 1 metre (defaut, style Blender/
		 *                              Godot/Unity).
		 *   metersPerUnit = 0.001f -> 1 unit = 1 millimetre (micro-scenes,
		 *                              molecules, microscopie).
		 *   metersPerUnit = 1000.f -> 1 unit = 1 kilometre (planetes, espace,
		 *                              terrain immense).
		 *
		 * Cette echelle affecte les conversions "mesure physique reelle <->
		 * coordonnees world" : triplanar tile size (m), distance attenuation
		 * lights (m), camera near/far par defaut, vitesse caracteres, audio
		 * 3D, etc.
		 *
		 * Le shader recoit metersPerUnit via les UBOs concernes (ex. ObjectUBO
		 * .triplanarParams.y). Convertir une distance metres -> units :
		 *   units = metres / metersPerUnit.
		 *
		 * ⚠ Unreal Engine utilise 1 unit = 1 cm (legacy Quake-era). On suit
		 * Blender (1 unit = 1 m) car c'est le standard moderne et plus
		 * intuitif pour les artistes.
		 */
		struct NkUnitSystem {
				float32 metersPerUnit = 1.f; ///< Longueur d'une unité du monde, en mètres.

				/// @brief m -> units : pratique pour ecrire "MetersToUnits(0.5f)" et que
				/// ca donne le scale correct quelle que soit l'echelle globale.
				float32 MetersToUnits(float32 meters) const noexcept {
					return metersPerUnit > 0.f ? meters / metersPerUnit : meters;
				}

				/// @brief Convertit des unités du monde en mètres.
				/// @param units La longueur en unités.
				/// @return La longueur en mètres.
				float32 UnitsToMeters(float32 units) const noexcept {
					return units * metersPerUnit;
				}
		};

		/// @brief Accesseurs globaux. Initial : metersPerUnit = 1.0f (1 unit = 1 m).
		/// Modifier via NkSetUnits() AVANT de creer la scene si tu veux
		/// travailler en mm ou en km : apres coup, tous les materials, lights,
		/// cameras, etc. devraient idealement etre re-scales (TODO V1).
		///
		/// Inline pour zero setup : pas de .cpp dedie a NkRendererConfig.
		/// Storage Meyers singleton : initialise lazy au premier appel,
		/// thread-safe C++11.
		inline NkUnitSystem &NkUnitsMutable() noexcept {
			static NkUnitSystem sUnits;
			return sUnits;
		}

		/// @brief Les unités du monde en vigueur.
		/// @return Le système d'unités.
		inline const NkUnitSystem &NkUnits() noexcept {
			return NkUnitsMutable();
		}

		/// @brief Fixe les unités du monde.
		/// @param u Le système d'unités.
		inline void NkSetUnits(const NkUnitSystem &u) noexcept {
			NkUnitsMutable() = u;
		}

		/**
		 * @brief la config globale
		 */
		struct NkRendererConfig {
				/// @brief Backend & resolution
				NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_OpenGL;
				uint32 width = 1280; ///< Largeur de la surface, en pixels.
				uint32 height = 720; ///< Hauteur de la surface, en pixels.

				/// @brief Sous-systemes actifs (opt-in granulaire)
				NkSubsystemFlags subsystems = NK_SubsystemFlags_All;

				/// @brief Pipeline & qualite
				NkPipelineMode pipeline = NkPipelineMode::NK_PipelineMode_Forward_Plus;
				NkRenderQuality quality = NkRenderQuality::NK_RenderQuality_High; ///< Niveau de qualité.
				bool hdr = true; ///< Vrai pour rendre en large plage lumineuse.
				bool vsync = true; ///< Vrai pour la synchronisation verticale.
				uint32 msaaSamples = 1; ///< Nombre d'échantillons par pixel.

				/// @brief Limites
				uint32 maxLights = 256;
				uint32 maxParticles = 100000; ///< Nombre maximal de particules.
				uint32 maxMeshes = 65536; ///< Nombre maximal de maillages.

				// ─── Frames in flight (ring buffer per-frame UBO) ───────────────
				/// @brief Combien de copies des UBOs per-frame (camera, lights, object) le
				/// renderer maintient pour eviter que le CPU stalle quand il ecrit
				/// un buffer encore lu par le GPU.
				///   1 = pas de ring (un seul buffer partage)
				///         -> WriteBuffer peut stall si GPU lit encore. Plus
				///            economique en VRAM mais cap typique ~60-80 fps.
				///   2 = double buffering (defaut)
				///         -> CPU ecrit slot[(N+1)%2] pendant que GPU lit slot[N%2].
				///            Coût VRAM : 2x les UBOs per-frame. Recommande.
				///   3 = triple buffering
				///         -> Marge supplementaire pour smooth-out les frames lourdes
				///            (utile en VR ou cinematic). Coût : 3x VRAM.
				/// Clampe a [1,3] dans NkRendererImpl::Initialize().
				uint32 framesInFlight = 2;

				/// @brief Sous-configs (consultees seulement si le sous-systeme est actif)
				NkShadowConfig shadow;
				NkPostConfig postProcess; ///< Post-traitements.
				NkIBLConfig ibl; ///< Éclairage par image.
				NkClusterConfig cluster; ///< Amas de lampes.

				/// @brief Voxel Ambient Occlusion (occlusion de proximite via voxelisation 3D).
				/// Cout non negligeable (texture 3D + compute) ; opt-in / desactive par
				/// defaut. L'app enregistre ses occluders via
				/// GetVoxelAO()->RegisterOccluder() puis Build(). false = sous-systeme
				/// NON alloue (gratuit) et GetVoxelAO() renvoie nullptr.
				bool voxelAOEnabled = false;

				/// @brief DEFERRED v1 (opt-in) : G-buffer MRT + lighting fullscreen a la
				/// place du forward pour les opaques simples ; skybox/instancies/
				/// skins/transparents/debug restent forward par-dessus. Necessite
				/// le post-process actif (cible HDR transiente).
				bool deferred = false;

				/// @brief Debug
				bool debugOverlay = false;
				bool wireframe = false; ///< Vrai pour l'affichage en fil de fer.
				bool validation = false; ///< active validation layer (Vulkan)

				// ─── Helpers ────────────────────────────────────────────────────
				/// @brief Dit si un sous-système est demandé.
				/// @param f Le sous-système.
				/// @return Vrai s'il l'est.
				bool Has(NkSubsystemFlags f) const noexcept {
					return NkHasFlag(subsystems, f);
				}

				/// @brief Demande un sous-système.
				/// @param f Le sous-système.
				void Enable(NkSubsystemFlags f) noexcept {
					subsystems = subsystems | f;
				}

				/// @brief Retire un sous-système.
				/// @param f Le sous-système.
				void Disable(NkSubsystemFlags f) noexcept {
					subsystems =
						static_cast<NkSubsystemFlags>(static_cast<uint32>(subsystems) & ~static_cast<uint32>(f));
				}

				// =================================================================
				// Presets
				// =================================================================
				/// @brief Configuration pour un jeu.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig ForGame(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_OpenGL,
												uint32 w = 1920, uint32 h = 1080) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_High;
					c.ApplyQuality();
					c.pipeline = NkPipelineMode::NK_PipelineMode_Forward_Plus;
					c.quality = NkRenderQuality::NK_RenderQuality_High;
					c.subsystems = NK_SubsystemFlags_Render_2D | NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Text |
								   NK_SubsystemFlags_Shadow | NK_SubsystemFlags_Post_Process | NK_SubsystemFlags_VFX |
								   NK_SubsystemFlags_Animation | NK_SubsystemFlags_Overlay;
					c.shadow.resolution = 2048;
					c.shadow.cascadeCount = 4;
					c.postProcess.bloom = true;
					c.postProcess.ssao = true;
					c.postProcess.fxaa = true;
					c.postProcess.aces = true;
					return c;
				}

				/// @brief Configuration pour un film.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig ForFilm(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_Vulkan,
												uint32 w = 3840, uint32 h = 2160) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_Cinematic;
					c.ApplyQuality();
					c.pipeline = NkPipelineMode::NK_PipelineMode_Deferred;
					c.quality = NkRenderQuality::NK_RenderQuality_Cinematic;
					c.subsystems = NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Shadow |
								   NK_SubsystemFlags_Post_Process | NK_SubsystemFlags_VFX |
								   NK_SubsystemFlags_Animation | NK_SubsystemFlags_Offscreen;
					c.shadow.resolution = 4096;
					c.shadow.cascadeCount = 4;
					c.shadow.softShadows = true;
					c.shadow.pcss = true;
					c.postProcess.bloom = true;
					c.postProcess.hbao = true;
					c.postProcess.dof = true;
					c.postProcess.motionBlur = true;
					c.postProcess.taa = true;
					c.postProcess.ssr = true;
					c.postProcess.colorGrading = true;
					c.vsync = false;
					return c;
				}

				/// @brief Configuration pour la visualisation d'architecture.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig ForArchviz(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_Vulkan,
												   uint32 w = 2560, uint32 h = 1440) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_Ultra;
					c.ApplyQuality();
					c.pipeline = NkPipelineMode::NK_PipelineMode_Deferred;
					c.quality = NkRenderQuality::NK_RenderQuality_Ultra;
					c.subsystems = NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Shadow |
								   NK_SubsystemFlags_Post_Process | NK_SubsystemFlags_Overlay;
					c.shadow.resolution = 4096;
					c.postProcess.hbao = true;
					c.postProcess.ssr = true;
					c.postProcess.bloom = false;
					c.postProcess.colorGrading = true;
					c.postProcess.taa = true;
					// ⚠️ DEVIATION ASSUMEE du palier ci-dessus : declaree, donc VISIBLE.
					c.OverrideAfterQuality(
						"archviz : bloom eteint volontairement (une image d'architecture ne halote pas)");
					return c;
				}

				/// @brief Configuration pour un appareil mobile.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig ForMobile(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_OpenGLES,
												  uint32 w = 1280, uint32 h = 720) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_Mobile;
					c.ApplyQuality();
					c.pipeline = NkPipelineMode::NK_PipelineMode_Forward;
					c.quality = NkRenderQuality::NK_RenderQuality_Mobile;
					c.subsystems = NK_SubsystemFlags_Render_2D | NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Text;
					c.hdr = false;
					c.postProcess.bloom = false;
					c.postProcess.ssao = false;
					c.postProcess.fxaa = false;
					return c;
				}

				/// @brief Configuration pour un rendu 2D.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig For2D(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_OpenGL, uint32 w = 1920,
											  uint32 h = 1080) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_Low;
					c.ApplyQuality();
					c.pipeline = NkPipelineMode::NK_PipelineMode_Forward;
					c.quality = NkRenderQuality::NK_RenderQuality_Low;
					c.subsystems = NK_SubsystemFlags_Render_2D | NK_SubsystemFlags_Text | NK_SubsystemFlags_UI |
								   NK_SubsystemFlags_Overlay;
					c.hdr = false;
					return c;
				}

				/// @brief Configuration pour un éditeur.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig ForEditor(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_OpenGL,
												  uint32 w = 2560, uint32 h = 1440) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_High;
					c.ApplyQuality();
					c.pipeline = NkPipelineMode::NK_PipelineMode_Forward_Plus;
					c.quality = NkRenderQuality::NK_RenderQuality_High;
					c.subsystems = NK_SubsystemFlags_All; // editor : tout activer
					c.debugOverlay = true;
					c.shadow.resolution = 1024;
					c.postProcess.fxaa = true;
					// ⚠️ DEVIATION ASSUMEE du palier ci-dessus : declaree, donc VISIBLE.
					c.OverrideAfterQuality(
						"editeur : ombre 1024 au lieu de 2048 -- latence et lisibilite priment sur la richesse");
					return c;
				}

				/// @brief Minimal : juste un device + un command buffer, rien d'autre.
				/// Utile pour tests ou pour batir son propre pipeline custom.
				static NkRendererConfig ForMinimal(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_OpenGL,
												   uint32 w = 800, uint32 h = 600) {
					NkRendererConfig c;
					c.api = api;
					c.width = w;
					c.height = h;

					// `quality` est la SOURCE ; ce preset l'EXPRIME. Les lignes qui
					// suivent sont posterieures, donc elles ecrasent -- c'est le contrat
					// arbitre par Rodolf le 2026-09-02.
					c.quality = NkRenderQuality::NK_RenderQuality_Low;
					c.ApplyQuality();
					c.subsystems = NK_SubsystemFlags_None;
					c.hdr = false;
					return c;
				}

				/// @brief Configuration pour un rendu hors écran.
				/// @param api Interface graphique.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return La configuration.
				static NkRendererConfig ForOffscreen(NkGraphicsApi api = NkGraphicsApi::NK_GraphicsApi_Vulkan,
													 uint32 w = 3840, uint32 h = 2160) {
					NkRendererConfig c = ForFilm(api, w, h);
					c.subsystems = c.subsystems | NK_SubsystemFlags_Offscreen;
					c.vsync = false;
					return c;
				}

				// =================================================================
				// QUALITE OPERANTE + SELECTEUR DE PROFIL  (2026-09-02)
				// =================================================================
				// Regle gravee : LE MOTEUR PORTE LA QUALITE, L'APPLICATION LA SUBIT.
				// Le jeu declare une INTENTION, jamais un REGLAGE.
				//
				// ⚠️ POURQUOI CE BLOC EXISTE, mesure du 2026-09-02 : `quality` etait
				// ECRIT 7 fois (les 6 presets + 1 application) et LU 0 fois dans le
				// depot entier. L'axe sur lequel la regle repose etait un mot que rien
				// n'executait. `ApplyQuality()` est la premiere lecture reelle.
				//
				// ⚠️ CE BLOC EST ADDITIF. Les six presets publics (ForGame, ForFilm,
				// ForArchviz, ForMobile, For2D, ForEditor) gardent EXACTEMENT leur
				// semantique : ils ecrivent leurs champs directement, et ils sont
				// honores. Decider qui gagne entre `quality` et un champ explicite est
				// un CHANGEMENT DE CONTRAT, pas un correctif : il attend Rodolf.

				/// @brief Trace d'un ecrasement explicite pose APRES ApplyQuality().
				/// ⚠️ C'est la porte de sortie par laquelle la regle peut fuir : si
				/// ecraser un reglage est silencieux et gratuit, `si (mobile) ->
				/// shadowRes = 512` revient par la fenetre et redevient le chemin
				/// normal. On la rend donc NOMMEE et VISIBLE -- jamais confondable avec
				/// un reglage ordinaire.
				uint32 qualityOverrideCount = 0;
				/// @brief Dernier réglage de qualité imposé par surcharge, nul s'il n'y en a pas.
				const char *qualityOverrideLast = nullptr;
				bool qualityAuto = false; ///< vrai si le profil vient de ForTarget()

				// =================================================================
				// PALIER « UNITES DE TEXTURE »  (2026-09-02)
				// =================================================================
				// ⚠️ POURQUOI CE PALIER EXISTE : le 2026-09-02, le Web est tombe sur
				// une VRAIE carte -- `PBR` demandait 17 echantillonneurs au fragment,
				// WebGL2 en accorde 16, glLinkProgram refuse, ecran vide. Le defaut
				// datait du 11/08 00h01 et personne ne l'avait vu, parce que le seul
				// web jamais execute (SwiftShader) en accorde plus de 16.
				//
				// 🔴 CE PALIER N'EST PAS UN TEST DE PLATEFORME. Il ne nomme ni le Web,
				// ni le mobile : il lit une LIMITE MESUREE sur le device
				// (`NkDeviceCaps::maxFragmentTextureUnits`). Un shader ne doit jamais
				// savoir OU il tourne ; il connait un BUDGET que le moteur lui donne.

				/// @brief Ce que l'etage fragment de PBR demande en version COMPLETE.
				/// Constante NOMMEE, pas un 17 dans une comparaison : le jour ou le
				/// shader grossit, c'est ICI que ca se voit -- et le banc
				/// `Tools/verif_budget_samplers.py` le dit le jour meme.
				static constexpr uint32 kPbrFullFragmentSamplers = 17;

				/// @brief Budget accorde par le device. DEFAUT = 16, et c'est une valeur
				/// DECIDEE, pas un zero par defaut : 16 est le minimum garanti par
				/// WebGL2/GLES 3.0. Tant que le device n'a pas parle, on suppose donc
				/// la cible la PLUS CONTRAIGNANTE.
				/// ⚠️ Le sens de l'erreur est choisi exprès : un defaut trop genereux
				/// rend un ECRAN VIDE, un defaut trop prudent rend une image
				/// legerement simplifiee. On se trompe du cote qui laisse voir.
				uint32 fragmentTextureUnits = 16;

				/// @brief Vrai quand le budget ne suffit pas a la version complete.
				[[nodiscard]] bool PbrNeedsCompact() const noexcept {
					return fragmentTextureUnits < kPbrFullFragmentSamplers;
				}

				/// @brief ⭐ Le moteur appelle ceci UNE FOIS, le device cree, avec
				/// `dev->GetCaps().maxFragmentTextureUnits`.
				/// ⚠️ On MONTE ici depuis une mesure, alors que `ForTarget()` ne fait
				/// que DESCENDRE -- et la difference est nette : ForTarget descend sur
				/// une heuristique de PERFORMANCE (RAM, coeurs), qui ne dit jamais de
				/// quoi la machine est capable. Ici on lit une LIMITE DURE rapportee
				/// par le pilote lui-meme. Une limite se croit ; une estimation, non.
				void ApplyDeviceLimits(uint32 maxFragmentTextureUnits) noexcept {
					if (maxFragmentTextureUnits > 0)
						fragmentTextureUnits = maxFragmentTextureUnits;
				}

				/// @brief Derive de `quality` TOUS les champs qui en dependent.
				/// C'est LA lecture de l'enum : la clause (3) du critere de reussite dit
				/// qu'un banc doit ECHOUER si on force `quality` a une autre valeur.
				void ApplyQuality() noexcept {
					switch (quality) {
						case NkRenderQuality::NK_RenderQuality_Mobile:
							shadow.resolution = 512;
							shadow.cascadeCount = 1;
							shadow.pcss = false;
							shadow.softShadows = false;
							shadow.poissonSamples = 4;
							hdr = false;
							maxLights = 16;
							postProcess.bloom = false;
							postProcess.ssao = false;
							postProcess.hbao = false;
							postProcess.taa = false;
							postProcess.ssr = false;
							break;
						case NkRenderQuality::NK_RenderQuality_Low:
							shadow.resolution = 1024;
							shadow.cascadeCount = 2;
							shadow.pcss = false;
							shadow.softShadows = true;
							shadow.poissonSamples = 8;
							hdr = false;
							maxLights = 32;
							postProcess.bloom = false;
							postProcess.ssao = false;
							postProcess.hbao = false;
							postProcess.taa = false;
							postProcess.ssr = false;
							break;
						case NkRenderQuality::NK_RenderQuality_Medium:
							shadow.resolution = 1024;
							shadow.cascadeCount = 3;
							shadow.pcss = false;
							shadow.softShadows = true;
							shadow.poissonSamples = 12;
							hdr = true;
							maxLights = 64;
							postProcess.bloom = true;
							postProcess.ssao = true;
							postProcess.hbao = false;
							postProcess.taa = false;
							postProcess.ssr = false;
							break;
						case NkRenderQuality::NK_RenderQuality_High:
							shadow.resolution = 2048;
							shadow.cascadeCount = 4;
							shadow.pcss = true;
							shadow.softShadows = true;
							shadow.poissonSamples = 16;
							hdr = true;
							maxLights = 256;
							postProcess.bloom = true;
							postProcess.ssao = true;
							postProcess.hbao = false;
							postProcess.taa = false;
							postProcess.ssr = false;
							break;
						case NkRenderQuality::NK_RenderQuality_Ultra:
							shadow.resolution = 4096;
							shadow.cascadeCount = 4;
							shadow.pcss = true;
							shadow.softShadows = true;
							shadow.poissonSamples = 24;
							hdr = true;
							maxLights = 512;
							postProcess.bloom = true;
							postProcess.ssao = true;
							postProcess.hbao = true;
							postProcess.taa = true;
							postProcess.ssr = true;
							break;
						case NkRenderQuality::NK_RenderQuality_Cinematic:
							shadow.resolution = 4096;
							shadow.cascadeCount = 4;
							shadow.pcss = true;
							shadow.softShadows = true;
							shadow.poissonSamples = 32;
							hdr = true;
							maxLights = 1024;
							postProcess.bloom = true;
							postProcess.ssao = true;
							postProcess.hbao = true;
							postProcess.taa = true;
							postProcess.ssr = true;
							postProcess.dof = true;
							postProcess.motionBlur = true;
							break;
					}
				}

				/// @brief Ecrasement explicite APRES ApplyQuality() : acte NOMME et TRACE.
				/// L'appelant DOIT dire quel champ et pourquoi. Le compte et la derniere
				/// raison sont lisibles par le moteur, donc journalisables -- une porte
				/// de sortie qui ne se voit pas devient le chemin normal.
				void OverrideAfterQuality(const char *why) noexcept {
					++qualityOverrideCount;
					qualityOverrideLast = why;
				}

				// ⭐ LA FABRIQUE QUE LE JEU APPELLE. Aucun argument de plateforme,
				// aucun nom de preset : c'est ce qui supprime le `si (mobile)`.
				// DEUX ETAGES, et aucun des deux n'etait a ecrire :
				//   1. la CIBLE, connue a la compilation (NKENTSEU_PLATFORM_*) ;
				//   2. la MACHINE, connue a l'execution (NkGetPlatformInfo()).
				// ⚠️ NkCGXDetect ne sert PAS ici : mesure du 2026-09-02, son .cpp fait
				// 3 lignes et ne contient aucune fonction -- c'est un fichier de macros,
				// pas un detecteur.
				/// @brief Configuration choisie selon la cible de compilation et la machine.
				/// @param w Largeur, zéro pour la choisir.
				/// @param h Hauteur, zéro pour la choisir.
				/// @return La configuration.
				static NkRendererConfig ForTarget(uint32 w = 0, uint32 h = 0) {
					NkRendererConfig c;

					// ── Etage 1 : la cible (compilation) ─────────────────────────
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_IOS) || defined(NKENTSEU_PLATFORM_HARMONYOS) ||    \
	defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
					c.api = NkGraphicsApi::NK_GraphicsApi_OpenGLES;
					c.quality = NkRenderQuality::NK_RenderQuality_Mobile;
					c.width = w ? w : 1280;
					c.height = h ? h : 720;
#else
					c.api = NkGraphicsApi::NK_GraphicsApi_OpenGL;
					c.quality = NkRenderQuality::NK_RenderQuality_High;
					c.width = w ? w : 1920;
					c.height = h ? h : 1080;
#endif

					// ── Etage 2 : la machine (execution) ─────────────────────────
					// On ne MONTE jamais depuis ce qu'on a mesure -- on ne fait que
					// DESCENDRE quand la machine ne suit pas. Monter demanderait de
					// connaitre le GPU, et rien dans le depot ne le mesure aujourd'hui.
					if (const auto *info = NkGetPlatformInfo()) {
						const nk_uint64 kGio = 1024ull * 1024ull * 1024ull;
						if (info->totalMemory > 0 && info->totalMemory < 2 * kGio)
							c.quality = NkRenderQuality::NK_RenderQuality_Mobile;
						else if (info->totalMemory > 0 && info->totalMemory < 4 * kGio &&
								 c.quality > NkRenderQuality::NK_RenderQuality_Low)
							c.quality = NkRenderQuality::NK_RenderQuality_Low;
						else if (info->cpuCoreCount > 0 && info->cpuCoreCount <= 2 &&
								 c.quality > NkRenderQuality::NK_RenderQuality_Medium)
							c.quality = NkRenderQuality::NK_RenderQuality_Medium;
					}

					c.subsystems = NK_SubsystemFlags_Render_2D | NK_SubsystemFlags_Render_3D | NK_SubsystemFlags_Text |
								   NK_SubsystemFlags_Shadow | NK_SubsystemFlags_Post_Process |
								   NK_SubsystemFlags_Animation | NK_SubsystemFlags_Overlay;
					c.ApplyQuality(); // <- la qualite decide, PAS l'appelant
					c.qualityAuto = true;
					return c;
				}
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERERCONFIG_H__
