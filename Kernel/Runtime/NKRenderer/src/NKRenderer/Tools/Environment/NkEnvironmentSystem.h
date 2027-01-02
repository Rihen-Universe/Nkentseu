/**
 * @file NkEnvironmentSystem.h
 * @brief Les ressources de l'éclairage par image (IBL) : cubemap d'irradiance, cubemap préfiltrée et table BRDF.
 * @details NKRenderer v5.0  (Tools/Environment/)
 *
 *          Image-Based Lighting (IBL) ressources :
 *            - Irradiance cubemap (diffuse pre-integrated, convolution Lambert)
 *            - Prefilter cubemap  (specular GGX pre-integrated, mips par roughness)
 *            - BRDF LUT 2D        (split-sum Karis)
 *
 *          Etat actuel : convolution CPU complete (Phase D.2d livree). Le compute GPU
 *          pour les convolutions est reporté a Phase N v1 (gain init 0.5-2s -> <50ms).
 *
 *          Source IBL parametrable via NkEnvironmentConfig::source :
 *            - NK_EnvSource_Procedural : gradient sky (skyTop/horizon/ground), default
 *            - NK_EnvSource_HDR_File   : .hdr equirect 360 charge depuis hdrPath
 *            - NK_EnvSource_None       : pas d'auto-load, l'app appelle LoadProcedural()
 *                                   ou LoadFromHDR() explicitement plus tard
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKENVIRONMENTSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKENVIRONMENTSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Tools/Environment/NkVolumetricClouds.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Source de l'environnement IBL choisie au Init par l'application.
		enum class NkEnvSource : uint8 {
			NK_EnvSource_Procedural = 0, ///< gradient sky parametrable (default)
			NK_EnvSource_HDR_File = 1,	 ///< charge un .hdr equirect 360 depuis hdrPath
			NK_EnvSource_None = 2,		 ///< pas d'auto-load (textures creées mais vides)
		};

		/// @brief La configuration des cartes d'environnement.
		struct NkEnvironmentConfig {
				uint32 irradianceSize = 32; ///< taille du cubemap irradiance (D.2b : 32-64)
				uint32 prefilterSize = 128; ///< taille du cubemap specular (D.2b : 128-512)
				uint32 prefilterMips = 5;	///< niveaux de mips du specular cubemap
				uint32 brdfLUTSize = 256;	///< taille du LUT 2D (D.2b : 256x256)
				/// @brief Cache disque : active par defaut, fichiers dans le repertoire courant.
				/// Mettre cacheDir = "" ou enableCache = false pour desactiver.
				bool enableCache = true;
				/// @brief Dossier du cache, vide pour le dossier courant.
				const char *cacheDir = ""; // "" = repertoire courant

				// Phase N v1 : convolutions irradiance + prefilter sur GPU
				// (compute NkSL, cf. NkIBLCompute). Fallback CPU automatique si
				// le backend n'a pas de compute ou si un kernel echoue.
				// Override runtime : NK_IBL_GPU=0 force le CPU ;
				// NK_IBL_VERIFY=1 execute AUSSI le CPU et loggue l'ecart max.
				bool gpuConvolution = true; ///< Vrai pour filtrer sur la carte graphique.

				// ── Source IBL (Phase N v0) ─────────────────────────────────────
				/// @brief L'app choisit comment Init() initialise l'IBL. Retro-compat :
				/// default = PROCEDURAL avec les couleurs ci-dessous.
				NkEnvSource source = NkEnvSource::NK_EnvSource_Procedural;

				/// @brief Parametres du gradient sky (utilises si source == PROCEDURAL).
				NkVec3f skyTop = {0.40f, 0.55f, 0.80f};
				NkVec3f horizon = {0.45f, 0.48f, 0.52f}; ///< Couleur de l'horizon.
				NkVec3f ground = {0.10f, 0.08f, 0.06f}; ///< Couleur du sol.

				/// @brief Chemin du .hdr equirect (utilise si source == HDR_FILE).
				/// Le fichier doit etre une projection equirectangulaire 360 RGB96F.
				/// Ex: "Resources/HDRI/studio.hdr" (PolyHaven ou similaire).
				NkString hdrPath = "";
		};

		// ── MODELES DE CIEL PROCEDURAL ──────────────────────────────────────────
		/// @brief Le degrade a trois couleurs etait le SEUL ciel disponible : pas de
		/// soleil, pas de diffusion, pas de nuage. Ce n'etait pas casse, ce
		/// n'etait pas implemente -- Rihen a demande les trois, au choix.
		enum class NkSkyModel : uint8 {
			/// @brief Degrade zenith -> horizon -> sol selon la hauteur du rayon.
			/// C'est l'ancien comportement, et il reste le DEFAUT : les scenes
			/// existantes ne doivent pas changer d'aspect sans qu'on le demande.
			NK_SkyModel_Gradient = 0,
			/// @brief Ciel physique analytique (Preetham et al., 1999). Un vrai modele
			/// de diffusion atmospherique : la couleur depend de la position du
			/// soleil et de la turbidite de l'air. C'est lui qui donne le bleu
			/// profond au zenith, le blanchiment vers l'horizon et les teintes
			/// chaudes au couchant -- gratuitement, parce qu'elles sortent du
			/// modele et non d'un reglage.
			NK_SkyModel_Physical = 1,
			/// @brief Diffusion simple Rayleigh + Mie, integree le long du rayon. Ecrite
			/// DEPUIS LA PHYSIQUE et non depuis une table de coefficients : chaque
			/// terme se verifie, ce qui n'est pas le cas d'un modele tabule.
			///
			/// Ce qu'elle apporte de plus que Preetham : le soleil SOUS L'HORIZON.
			/// Preetham n'est pas defini pour un soleil couche (son terme en
			/// exp(B/cos theta) diverge) ; ici l'integration continue de
			/// fonctionner et donne le crepuscule, puis la nuit. C'est exactement
			/// ce dont un cycle jour/nuit a besoin.
			NK_SkyModel_Atmosphere = 2,
			/// @brief Hosek & Wilkie, SIGGRAPH 2012 : le modele MESURE. Ses tables de
			/// coefficients (BSD 3-clauses, copie VERBATIM verifiee par empreinte
			/// SHA-256 depuis la distribution officielle 1.4a) sont cuites cote
			/// CPU en 9 coefficients par canal ; le shader n'evalue que la
			/// formule. C'est le plus fidele des quatre en plein jour ; comme
			/// Preetham, il n'est pas defini sous l'horizon (l'atmosphere
			/// Rayleigh + Mie reste le modele des crepuscules).
			NK_SkyModel_Hosek = 3,
			/// @brief Modele de PRAGUE (« A Fitted Radiance and Attenuation Model for
			/// Realistic Atmospheres », SIGGRAPH 2021) : variante sol/XYZ, BSD
			/// 3-clauses, jeu de donnees de 18,4 Mo copie verbatim (SHA-256
			/// verifiee) dans Resources/NKRenderer/Sky/SkyModelDataset.dat.
			/// C'est le successeur MESURE de Hosek par la meme equipe, et il est
			/// defini jusqu'a -4,2 DEGRES SOUS L'HORIZON : les couchants mesures.
			/// Trop couteux pour un pixel shader : il est CUIT en cubemap a la
			/// regeneration (le shader l'affiche via le chemin cubemap, avec les
			/// surcouches etoiles/lunes/nuages par-dessus).
			NK_SkyModel_Prague = 4,
			/// @brief SOLEIL ALIEN : la fonctionnalite « Alien World » du code Hosek
			/// officiel (cuisson SPECTRALE + corps noir a la temperature
			/// demandee). Un soleil de 3 000 K rougit LE CIEL ENTIER, pas
			/// seulement son disque : c'est le monde qui change d'etoile.
			/// Cuit en cubemap comme Prague, memes surcouches animees.
			NK_SkyModel_Alien = 5,
		};

		// ── Coefficients cuits du modele Hosek-Wilkie ───────────────────────
		/// @brief Resultat de l'interpolation des tables pour UN triplet (turbidite,
		/// albedo, elevation du soleil). C'est CE qui descend au GPU : dix vec4
		/// et non les tables elles-memes (65 Ko).
		struct NkHosekSkyCoeffs {
				NkVec3f coef[9];  ///< A..I de la formule etendue, par canal RGB
				NkVec3f radiance; ///< facteur de radiance par canal
		};

		/// @brief Cuisson : interpolation de Bezier quintique sur l'elevation, lineaire
		/// sur la turbidite et l'albedo : adaptee du code officiel BSD (v1.4a,
		/// ArHosekSkyModel.c), tables incluses telles quelles. L'elevation est
		/// attendue >= 0 : le modele n'est pas defini sous l'horizon.
		void NkHosekCookRGB(float32 turbidity, const NkVec3f &albedo, float32 sunElevRad, NkHosekSkyCoeffs &out);
		/// @brief Evaluation CPU de la formule (meme calcul que le shader). Sert a la
		/// NORMALISATION : on evalue une reference pour caler l'exposition sans
		/// avoir a regler un facteur a l'oeil.
		NkVec3f NkHosekEvalRGB(const NkHosekSkyCoeffs &c, float32 cosTheta, float32 gamma);

		// ── (10/11/2026) LE CIEL HOSEK-WILKIE SUR LE PROCESSEUR, TEL QUE LE NUANCEUR LE MONTRE ──
		// Meme cuisson et meme normalisation que NkRender3D (« NORMALISATION SANS OEIL » : la
		// reference a 47 deg ramenee a 1, x sunIntensity ; fondu sous l'horizon), meme formule
		// que NkSkyHosek (skybox.frag.nksl), SANS le disque solaire (le soleil est une lumiere).
		// Sert a l'IBL (la cubemap d'eclairage suit enfin le ciel affiche), au traceur de chemins
		// et a la reference Cycles (la meme table).
		struct NkSkyParams; // plus bas

		/// @brief Un ciel préparé pour le modèle analytique.
		struct NkHosekSky {
				NkHosekSkyCoeffs cur; ///< Coefficients courants du modèle de ciel.
				float32 scale = 1.f, fade = 1.f; ///< Échelle et fondu.
				NkVec3f towardSun = {0.f, 1.f, 0.f}; ///< Direction du soleil.
				NkVec3f sol = {0.10f, 0.08f, 0.06f}; ///< Couleur du sol.
		};

		/// @brief Prépare le ciel analytique à partir des paramètres.
		/// @param P Paramètres.
		/// @param c Reçoit le ciel préparé.
		void NkHosekSkyPrepare(const NkSkyParams &P, NkHosekSky &c);
		/// @brief radiance du ciel dans la direction (dx, dy, dz) unitaire, Y en haut
		NkVec3f NkHosekCielEval(const NkHosekSky &c, float32 dx, float32 dy, float32 dz);
		/// @brief La table lat-long (W x H, RGB a plat) de la radiance x `facteur` : texel (i, j) =
		/// theta = pi (j + 0,5) / H depuis le zenith, phi = 2 pi (i + 0,5) / W ;
		/// direction = (sin theta cos phi, cos theta, sin theta sin phi).
		void NkHosekCielTable(const NkSkyParams &P, float32 factor, int32 W, int32 H, NkVector<float32> &rgb);
		/// @brief (13/11/2026, Rodolf : « pour le ciel, ajouter les nuages et tout, c'est déjà possible sur NKCraft »)
		///        LA
		/// COUCHE DE NUAGES du ciel procedural, exposee telle quelle : c'est la fonction du point d'entree unique
		/// (SampleSkyModel, le ciel du temps reel), pas une copie. Le traceur la recoit en table (NkSceneArchviz).
		/// Rend `ciel` inchange si P.clouds est faux, sous l'horizon ou a couverture nulle.
		NkVec3f NkSkyNuages(NkVec3f ciel, float32 dx, float32 dy, float32 dz, const NkSkyParams &P);

		/// @brief Parametres complets du ciel procedural. La COUCHE DE NUAGES est
		/// independante du modele de base : on peut couvrir aussi bien un degrade
		/// stylise qu'un ciel physique.
		struct NkSkyParams {
				NkSkyModel model = NkSkyModel::NK_SkyModel_Gradient; ///< Le modèle de ciel.

				// ── Degrade (model == GRADIENT) ─────────────────────────────
				NkVec3f skyTop = {0.40f, 0.55f, 0.80f}; ///< Couleur du zénith.
				NkVec3f horizon = {0.45f, 0.48f, 0.52f}; ///< Couleur de l'horizon.
				NkVec3f ground = {0.10f, 0.08f, 0.06f}; ///< Couleur du sol.

				// ── Soleil ──────────────────────────────────────────────────
				/// @brief DIRECTION DE PROPAGATION, comme pour les lumieres du moteur :
				/// un soleil au zenith descend, donc (0,-1,0). Garder la meme
				/// convention que NkLightDesc::direction evite d'avoir a se
				/// demander laquelle s'applique quand on branchera le ciel sur
				/// le soleil de la scene.
				NkVec3f sunDirection = {0.35f, -0.65f, 0.35f};
				/// @brief Turbidite : 1 = air de haute montagne, 2-3 = ciel clair,
				/// 6-10 = atmosphere chargee/brumeuse. Au-dela le modele perd
				/// son sens physique.
				float32 turbidity = 2.5f;
				/// @brief Le DISQUE solaire lui-meme. Sans lui le ciel physique n'a pas
				/// de source visible, ce qui se remarque immediatement.
				bool sunDisc = true;
				float32 sunIntensity = 1.f; ///< Intensité du soleil.
				/// @brief TEINTE du soleil. Le modele physique deduit deja la couleur du
				/// ciel de la position du soleil et de la turbidite ; celle-ci
				/// s'applique au DISQUE, pour un soleil volontairement chaud ou
				/// froid sans avoir a mentir sur la turbidite. Blanc = neutre.
				NkVec3f sunColor = {1.f, 1.f, 1.f};

				// ── Couche de nuages (optionnelle, par-dessus le modele) ────
				bool clouds = false; ///< Vrai pour dessiner des nuages.
				/// @brief Couverture : 0 = ciel degage, 1 = entierement couvert. C'est
				/// un SEUIL sur le bruit, pas une opacite -- d'ou son nom.
				float32 cloudCoverage = 0.5f;
				/// @brief Densite : opacite des nuages une fois formes.
				float32 cloudDensity = 1.f;
				/// @brief Echelle : taille des motifs. Petit = gros nuages.
				float32 cloudScale = 2.f;
				NkVec3f cloudColor = {1.f, 1.f, 1.f}; ///< Couleur des nuages.
				/// @brief VITESSE DE DEFILEMENT des nuages, en unites de bruit par seconde.
				/// Sans effet sur la cuisson CPU (une cubemap est une image fixe) :
				/// elle n'a de sens que pour le ciel evalue EN TEMPS REEL dans le
				/// shader. Elle vit ici quand meme, parce que « ce qu'est ce ciel »
				/// doit se decrire a UN seul endroit -- sinon les deux chemins
				/// finissent par decrire deux ciels differents.
				float32 cloudSpeed = 0.02f;

				// ── Etoiles ─────────────────────────────────────────────────
				// Elles s'effacent TOUTES SEULES quand le ciel s'eclaire : leur
				// visibilite est l'inverse de la luminosite locale. Un cycle
				// jour/nuit les fera donc apparaitre et disparaitre sans qu'on
				// ait a les piloter. Comme cloudSpeed, elles n'ont de sens que
				// pour le ciel evalue en temps reel.
				float32 starIntensity = 0.f; ///< 0 = aucune
				float32 starDensity = 200.f; ///< plus grand = plus fines et nombreuses
				/// @brief Temperature de surface de l'etoile (modele SOLEIL ALIEN).
				/// 5 778 K = notre soleil ; 3 000 K = naine rouge ; 15 000 K =
				/// etoile bleue. La teinte du MONDE entier en decoule.
				float32 alienTempK = 5778.f;
				/// @brief (03/12/2026) L'ECHELLE DE STOCKAGE DE L'IBL. Les cubes d'irradiance et de prefiltre sont
				/// en 8 bits, bornes a [0, 1] ; le ciel physique (Hosek) a une radiance proportionnelle a sunIntensity
				/// (45 pour un soleil de 45 klux) : son irradiance y etait ECRETEE a 1, et le temps reel de la cour
				/// avait des ombres trente fois trop noires. Les cubes stockent la valeur x storageScale ; Render3D
				/// divise la force de l'IBL par l'echelle des cubes envoyes (GetStorageScale). 1 : rien ne change (le
				/// defaut, au bit).
				float32 storageScale = 1.f;
				/// @brief (06/12/2026) LE SOL ECLAIRE SOUS L'HORIZON (ciel de Hosek). Le ciel y est multiplie par
				/// son echelle (sunIntensity / luminance de reference, ~45) mais le sol prenait `ground` TEL QUEL
				/// (0,25)
				/// : 180 fois plus sombre que le ciel, et un chrome qui regarde vers le bas (l'echelle de la piscine)
				/// refletait du noir. Vrai : sous l'horizon, la radiance d'un sol lambertien d'albedo `ground` (le meme
				/// albedo que Hosek recoit) eclaire par ce ciel et par le soleil : ground x (E ciel horizontal +
				/// solEclairementSoleil x sin(hauteur du soleil) x sunColor) / pi. Faux (le defaut) : rien ne change,
				/// au
				/// bit (ni le cube, ni sa cle).
				bool solEclaire = false;
				/// @brief L'eclairement du soleil sur un plan qui lui fait face, dans les unites de la radiance du ciel
				///        (celles
				/// de la directionnelle : sa force). 0 : le sol n'est eclaire que par le ciel.
				float32 solEclairementSoleil = 0.f;
				/// @brief ROTATION CELESTE, en radians par seconde. Le champ d'etoiles
				/// tourne lentement, comme la voute vue du sol. A 0 il est fige.
				/// Une valeur realiste est minuscule (2*PI / 86164 s) ; pour un
				/// film on l'accelere sans complexe, c'est le but d'un reglage.
				float32 starRotation = 0.f;
				/// @brief ETOILES FILANTES : nombre d'apparitions par minute, en moyenne.
				/// 0 = aucune. Elles sont TIREES DU TEMPS, pas d'un generateur
				/// aleatoire : chaque creneau horaire produit toujours la meme
				/// etoile filante, donc une capture se rejoue a l'identique.
				float32 shootingRate = 0.f;

				// ── Lunes ───────────────────────────────────────────────────
				/// @brief PLUSIEURS sont possibles : c'est un tableau, pas un cas
				/// particulier. Une lune de plus ne coute qu'une iteration.
				///
				/// LEUR PHASE N'EST PAS UN REGLAGE : elle se DEDUIT de la position
				/// du soleil. Une lune est une sphere eclairee par lui ; le
				/// croissant sort donc du calcul, et il change tout seul quand le
				/// soleil descend. Un curseur de phase aurait permis d'afficher un
				/// croissant incoherent avec l'eclairage de la scene -- exactement
				/// le genre d'etat affiche sans rapport avec l'etat effectif qu'on
				/// a passe la soiree a supprimer.
				static constexpr int32 kMaxMoons = 2;

				/// @brief Une lune.
				struct NkSkyMoon {
						/// @brief Direction VERS la lune (et non de propagation, contrairement
						/// au soleil) : c'est « ou elle est dans le ciel », qui est la
						/// facon dont on y pense.
						NkVec3f direction = {0.4f, 0.5f, -0.75f};
						float32 angularSize = 0.03f; ///< rayon apparent, en radians
						NkVec3f color = {1.f, 0.97f, 0.92f}; ///< Couleur de la lune.
						float32 brightness = 1.f; ///< Luminosité.
						/// @brief PHASE FORCEE, en option. Par defaut la phase se DEDUIT du
						/// soleil : la lune est une sphere qu'il eclaire, le croissant
						/// sort du calcul et change tout seul. C'est ce qu'on veut
						/// quand on cherche la coherence.
						///
						/// Mais un film n'a pas toujours ce besoin : forcer un
						/// croissant est un CHOIX DE MISE EN SCENE legitime. On
						/// l'autorise donc, explicitement -- ce n'est plus un etat
						/// affiche par accident, c'est une intention declaree.
						bool manualPhase = false;
						/// @brief -1 = nouvelle lune a gauche, 0 = pleine, +1 = nouvelle a
						/// droite. L'angle du terminateur, en somme.
						float32 phase = 0.25f;
				};

				int32 moonCount = 0; ///< 0 = aucune
				NkSkyMoon moons[kMaxMoons]; ///< Les lunes.
		};

		/**
		 * @brief La radiance du ciel procédural dans quelques directions, sans nuage ni disque solaire.
		 * @param sky Le ciel. Prague, Alien et l'atmosphère sont lus par le modèle de Hosek, de même échelle.
		 * @param directions Directions unitaires, Y en haut.
		 * @param count Nombre de directions.
		 * @param radiance Reçoit une radiance par direction.
		 */
		void NkSkyRadianceSamples(const NkSkyParams &sky, const NkVec3f *directions, uint32 count, NkVec3f *radiance);

		/// @brief Le système des cartes d'environnement : ciel, filtrage et table de réflectance.
		class NkEnvironmentSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkEnvironmentSystem() = default;
				/// @brief Libère le système.
				~NkEnvironmentSystem();

				/// @brief Initialise le système.
				/// @param device Périphérique.
				/// @param cfg Configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, const NkEnvironmentConfig &cfg = {});
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Genere une cubemap procedurale gradient sky -> horizon -> ground
				/// et l'upload dans mIrradiance + mPrefilter. Utile comme placeholder
				/// ou pour des scenes stylisees sans HDR realiste.
				void LoadProcedural(const NkVec3f &skyTop, const NkVec3f &horizon, const NkVec3f &ground);

				/// @brief Version COMPLETE : modele de ciel au choix (degrade ou physique),
				/// disque solaire et couche de nuages. LoadProcedural ci-dessus s'y
				/// ramene avec model = GRADIENT : les appels existants sont donc
				/// inchanges, y compris le contenu genere.
				void LoadProceduralEx(const NkSkyParams &params);

				/// @brief ── MODELES CUITS EN QUASI TEMPS REEL (Prague, soleil alien) ─
				/// Recuit la table du modele (mesure : ~11 ms pour Prague) et
				/// reecrit la SEULE cubemap visible : sans les convolutions
				/// d'eclairage, qui restent sur la regeneration complete. C'est
				/// ce qui permet au ciel MESURE de suivre le soleil en continu :
				/// la partie lente n'a jamais ete le modele, c'etait
				/// l'irradiance. Rend faux si le modele n'est pas cuit ou si ses
				/// donnees manquent.
				bool RefreshBakedSkyVisual(const NkSkyParams &params);

				/// @brief Phase N v0 : charge un .hdr equirectangulaire (360 RGB96F) et
				/// l'utilise comme source pour les convolutions irradiance +
				/// prefilter. CPU-side (tout comme LoadProcedural) ; future v1
				/// portera la conversion en compute shader GPU. Retourne true
				/// si le chargement et la convolution ont reussi.
				bool LoadFromHDR(const NkString &path);

				/// @brief Accesseurs RHI pour Render3D / NkMaterialSystem (binding 8/9/10 du shader PBR).
				NkTextureHandle GetIrradianceCubemap() const {
					return mIrradiance;
				}

				/// @brief La carte préfiltrée.
				/// @return La poignée.
				NkTextureHandle GetPrefilterCubemap() const {
					return mPrefilter;
				}

				/// @brief La table de réflectance.
				/// @return La poignée.
				NkTextureHandle GetBRDFLUT() const {
					return mBrdfLUT;
				}

				/// @brief (09/12/2026) LA TABLE (A, B) DU TRACEUR : vrai, la table integre ce que le traceur de
				/// chemins integre (NkPathTracerCore.cpp EvalBase : Smith SEPARABLE exact, a2 = rugosite^4, Schlick
				/// F(v.h)), 256 echantillons, arrondie ; faux, la table d'avant (Karis, k = a/2, 32 echantillons,
				/// tronquee), au bit. Mesure (outils/table_ab.py) : la table d'avant rend F0 x A +
				/// B de 6 a 22 % SOUS ce que le traceur integre aux angles rasants (parquet, n.v 0,2 a 0,35 : 0,88 a
				/// 0,93 ; murs rugueux : 0,78 a 0,86). La table est reecrite tout de suite si elle existe ; la cle du
				/// cache disque la distingue.
				void SetTracerBrdfTable(bool tracer);

				/// @brief Dit si la table de réflectance est celle du traceur.
				/// @return Vrai si oui.
				bool GetTracerBrdfTable() const {
					return mTracerBrdfTable;
				}

				/// @brief L'échantillonneur de l'environnement.
				/// @return La poignée.
				NkSamplerHandle GetEnvSampler() const {
					return mEnvSampler;
				}

				/// @brief L'échantillonneur de la table.
				/// @return La poignée.
				NkSamplerHandle GetLUTSampler() const {
					return mLutSampler;
				}

				/// @brief (03/12/2026) l'echelle de stockage des cubes d'IBL ENVOYES a la carte
				/// (NkSkyParams::storageScale) ; 1 sans echelle.
				float32 GetStorageScale() const {
					return mStorageScale;
				}

				/// @brief Phase N v1 : cubemap dedie au skybox (RGBA32F, mip 0, sans
				/// Reinhard tonemap) pour preserver le vrai dynamic range HDR
				/// dans le background. Le tEnvPrefilter (binding=9) reste
				/// utilise par le shader PBR pour l'IBL specular (avec tonemap
				/// necessaire pour eviter le clamp blanc des reflexions).
				/// En source PROCEDURAL, ce cubemap est rempli avec le gradient
				/// sky pour que le skybox reste utilisable sans HDR.
				NkTextureHandle GetSkyEnvCube() const {
					return mSkyEnvCube;
				}

				// (18/11/2026) LE CIEL HORS DU FIL DE L'IMAGE : apres le premier ciel (synchrone),
				// LoadProceduralEx lance le calcul du ciel et de son IBL sur un fil a part (le dernier demande gagne) ;
				// Pump(), au debut de chaque image, envoie les textures d'un calcul fini et lance le suivant.
				// NK_IBL_SYNCHRONE=1 : tout sur le fil de l'image, comme avant (contre-epreuve).
				/// @brief Avance les calculs en attente.
				void Pump();

				/**
				 * @brief Accorde l'ambiance et les reflets aux nuages en volume ; appelée à chaque image.
				 * @details Le dernier ciel procédural est refait, en fond, quand un réglage des nuages change, puis
				 *          toutes les kCloudSkySeconds de la scène, ou quand la caméra s'éloigne. Sans nuage, ou sous
				 *          une image HDRI, rien ne se passe.
				 * @param volume Les nuages de la scène.
				 * @param time Temps de la scène, en secondes.
				 * @param eye Position de la caméra, en mètres.
				 */
				void FollowClouds(const NkCloudVolume &volume, float32 time, const NkVec3f &eye);

				/// @brief Écart de temps de la scène entre deux ambiances refaites sous des nuages qui bougent.
				static constexpr float32 kCloudSkySeconds = 10.f;

			private:
				/// Les nuages d'un calcul de l'ambiance : leurs réglages, l'instant et le lieu.
				struct CloudRequest {
						NkCloudVolume volume;
						float32 time = 0.f;
						NkVec3f eye;
						bool active = false;
				};

				NkSkyParams mLastSky;	  ///< Le dernier ciel procédural demandé.
				bool mLastSkyKnown = false; ///< Faux avant le premier, et sous une image HDRI.
				CloudRequest mClouds;	  ///< Les nuages que porte, ou que portera, l'ambiance.

				struct NkIBLDeferred; // le calcul de fond (NkEnvironmentSystem.cpp)
				NkIBLDeferred *mDeferred = nullptr;
				bool mFirstIBL = false;	 // le premier ciel est fait
				float32 mStorageScale = 1.f; // (03/12/2026) l'echelle des cubes envoyes
				bool mPompe = false; // (19/11) Pump() a deja ete appele : sans lui, le ciel reste synchrone (une
									 // application qui ne l'appelle pas n'enverrait jamais un ciel calcule en fond)
				bool mDeferredWrite = false; // vrai pendant le calcul de fond : les ecritures sont gardees
				bool mLutFaite = false;		 // la LUT BRDF ne depend pas du ciel : une fois
				uint32 mLutSize = 0;
				NkVector<uint8> mKeptLut;
				bool mTracerBrdfTable = false;						   // SetTracerBrdfTable
				bool mTracerKeptLut = false;						   // la table gardee est celle du traceur
				void ComputeProceduralIBL(const NkSkyParams &params, const CloudRequest &clouds); // l'ancien corps de LoadProceduralEx
				void WriteIBL(NkTextureHandle t, const void *data, uint32 w, uint32 h, uint32 mip, uint32 face,
							  usize bytes, bool whole);
				void LaunchIBL(const NkSkyParams &params);
				void UploadIBL(bool all);
				void WaitIBL(bool forgetPending);

				NkIDevice *mDevice = nullptr;
				NkEnvironmentConfig mCfg;

				NkTextureHandle mIrradiance; // samplerCube (binding 8)
				NkTextureHandle mPrefilter;	 // samplerCube (binding 9, mip-mapped)
				NkTextureHandle mBrdfLUT;	 // sampler2D   (binding 10)
				NkTextureHandle mSkyEnvCube; // samplerCube (binding 11, RGBA32F, HDR brut)

				NkSamplerHandle mEnvSampler; // linear clamp pour cubemaps
				NkSamplerHandle mLutSampler; // linear clamp pour BRDF LUT
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKENVIRONMENTSYSTEM_H__
