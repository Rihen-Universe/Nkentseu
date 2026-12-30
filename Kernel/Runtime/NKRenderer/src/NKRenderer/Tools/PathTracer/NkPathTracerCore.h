/**
 * @file NkPathTracerCore.h
 * @brief Notre traceur de chemins sur le processeur, sur toutes les unités de calcul : l'image de « Rendre
 *        l'image ».
 * @details Decision du coordinateur (09/11) apres la mesure : le temps reel ne fait pas la
 *          lumiere d'une piece (correlation 0,18 a 0,33 contre Cycles), le traceur de
 *          chemins la fait. Celui-ci est le NOTRE, sur processeur d'abord (le plus sur a
 *          prouver), toutes les unites de calcul :
 *            - BVH a decoupe par surface (SAH, 12 casiers ; MacDonald et Booth 1990) ;
 *            - intersection de Moller et Trumbore (1997) ;
 *            - estimateur de chemin avec lancer vers les lumieres (NEE) : soleil (disque de
 *              0,53 deg), sources locales choisies par REECHANTILLONNAGE d'importance (RIS,
 *              Talbot 2005 : 8 candidates tirees selon la puissance, une gardee selon sa
 *              contribution estimee) ; ciel en degrade par echantillonnage de la BSDF ;
 *            - BSDF : Lambert + micro-facettes GGX (Walter 2007) avec Fresnel de Schlick,
 *              metal par F0 = albedo ; VERRE : dielectrique lisse n = 1,5 (Fresnel exact,
 *              reflexion ou refraction tirees), et « verre mince » pour les rayons d'ombre
 *              (transmission (1 - F) x teinte : le soleil et les lampes passent la vitre) ;
 *            - roulette russe apres 3 rebonds, 8 rebonds au plus, ecretage des pics
 *              indirects (borne ecrite) ;
 *            - DEBRUITEUR ecrit ici : ondelette a trous a arretes preservees (Dammertz et
 *              al. 2010), sur l'eclairement demodule (couleur / albedo), guide par albedo,
 *              normale et variance de luminance ; 5 niveaux ;
 *            - exposition EV100 (facteur 1000 / (1,2 x 2^EV), unites de scene = lux x 1e-3)
 *              ou automatique (cle 0,18 sur la moyenne geometrique), ACES de Narkowicz (le
 *              meme ajustement que pp_tonemap.frag.nksl), sRGB.
 *          Il lit NkScArchviz (NkSceneArchviz.h) : la meme description que la reference.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPATHTRACERCORE_H__
#define __NKENTSEU_NKRENDERER_NKPATHTRACERCORE_H__

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/PathTracer/NkSceneArchviz.h"
#include "NKRenderer/Tools/PathTracer/NkImageFinishing.h" // (13/11) la finition de l'image

namespace nkentseu {
	namespace renderer {

		/// @brief La caméra du traceur.
		struct NkTcCamera {
				float32 eye[3] = {0.f, 1.6f, 5.f}; ///< Position de l'œil.
				float32 target[3] = {0.f, 1.6f, 0.f}; ///< Point visé.
				float32 focaleMM = 24.f; ///< capteur VERTICAL de 36 mm (comme NkCameraPoser)
				int32 L = 1280, H = 800; ///< Largeur et hauteur de l'image.
				/// @brief (13/11/2026) LA PROFONDEUR DE CHAMP (lentille mince) : le nombre d'ouverture f/N (0 :
				///        stenope, tout
				/// net -- l'image d'avant) ; le rayon de la lentille vaut focale / (2 N). `miseAuPoint` : la distance
				/// nette en metres le long de l'axe (0 : celle de la cible).
				float32 aperture = 0.f;
				float32 miseAuPoint = 0.f; ///< Distance de mise au point, nulle sans profondeur de champ.
		};

		/// @brief Les réglages d'un rendu par traçage de chemins.
		struct NkTcSettings {
				int32 spp = 64;			  ///< echantillons par pixel vises
				float32 maxSeconds = 0.f; ///< 0 : sans limite de temps
				int32 rebonds = 8; ///< Nombre maximal de rebonds.
				bool debruiter = true; ///< Vrai pour débruiter.
				bool expoAuto = false;	 ///< sinon l'EV de la scene
				float32 ecretage = 20.f; ///< borne de luminance d'une contribution indirecte
				/// @brief contre-epreuves
				bool withoutSun = false, withoutSky = false, withoutSources = false, unRebond = false;
				bool withoutMaps = false; ///< Vrai pour ignorer les cartes de matière.
				bool withoutClearcoat = false; ///< (10/11) contre-epreuve : ni vernis ni paillettes (la base seule)
				/// @brief (10/11) LE MODE ARGILE : toute matiere opaque devient un blanc mat (albedo 0,8, rugosite 0,6,
				/// ni metal, ni carte, ni vernis, ni lustre) ; le verre reste verre, l'emission reste ; exposition
				/// « haute cle » (+1 IL). La modelisation et la lumiere seules, comme une maquette d'argile.
				bool argile = false;
				/// @brief (12/11) LES REGLAGES DE L'IMAGE (le mode argile de NKCraft les pose ; ailleurs, les defauts
				/// donnent l'image d'avant) : la balance « monde » neutralise la teinte MOYENNE de l'image (en argile :
				/// des seules surfaces d'argile, albedo 0,8 -- toutes de la meme couleur, leur teinte est celle de
				/// la lumiere) ; la cle de l'exposition automatique ; une exposition manuelle (EV, < -100 : celle de
				/// la scene) ; les niveaux de gris.
				bool worldBalance = false;
				float32 expoKey = 0.18f; ///< Gris visé par l'exposition automatique.
				float32 evManuel = -1000.f; ///< Exposition imposée, -1000 pour l'automatique.
				bool grey = false; ///< Vrai pour le mode argile.
				/// @brief (10/11/2026) LES LUCIOLES des surfaces sombres et brillantes (ecrans, bureaux noirs) :
				/// le disque solaire et l'emission ne comptent plus par un rebond GGX (la lumiere directe
				/// les compte deja : double compte et pics geants), la rugosite est regularisee apres le
				/// premier rebond (>= 0,3), l'emission vue apres un rebond est ecretee. Faux : le chemin
				/// d'avant (contre-epreuve, NK_TRACEUR_LUCIOLES=1).
				bool regulariser = true;
				/// @brief (10/11/2026) LA BALANCE DES BLANCS (avant l'exposition) : `balanceK` > 0 neutralise une
				/// lumiere de cette temperature (K) ; `balanceX`, `balanceY` >= 0 : la moyenne d'une fenetre
				/// de (2 balanceR + 1)^2 pixels posee sur une surface blanche devient grise. Rien par defaut.
				float32 balanceK = 0.f;
				/// @brief Pixel et rayon de la balance des blancs, -1 pour la désactiver.
				int32 balanceX = -1, balanceY = -1, balanceR = 8;
				/// @brief (13/11/2026) LA FINITION (halo, etoiles, aberration, vignette, etalonnage : NkFinitionImage)
				///        ; a
				/// zero par defaut
				NkFinish end;
				/// @brief (13/11/2026) L'ECHANTILLONNAGE ADAPTATIF (mode final) : `spp` devient le MAXIMUM ; au-dela de
				/// `adaptMin` echantillons, un pixel dont l'erreur type de la moyenne passe sous `adaptSeuil` x sa
				/// luminance (plancher : `adaptPlancherRel` x la luminance moyenne de l'image) ne recoit plus rien ;
				/// on s'arrete quand presque tous ont converge (ou au temps). 0 : l'ancien rendu uniforme.
				float32 adaptThreshold = 0.f;
				int32 adaptMin = 32; ///< Échantillons minimaux avant l'arrêt adaptatif.
				float32 adaptRelativeFloor = 0.25f; ///< Plancher de l'erreur relative de l'arrêt adaptatif.
				float32 adaptFloor = 0.f; ///< pose par le rendu (luminance absolue), pas par l'appelant
				/// @brief (18/12/2026) LE GRAIN PAR PAQUETS (NkTuningZones.h) : > 0, les echantillons d'un pixel se
				/// tirent par paquets de cette taille, le grain s'estime par les moyennes des paquets, et le masque des
				/// pixels actifs (etendu a leurs 8 voisins) se pose entre deux paquets ; 0 : l'estimateur par
				/// echantillon du 13/11 (l'image d'avant). Traceur du processeur ; la carte garde l'estimateur par
				/// echantillon (phase 2).
				int32 adaptPacket = 0;
				/// @brief (13/11/2026) LE DEBRUITEUR : 2 = le nouveau (direct et indirect a part, variance prefiltree,
				///        a-trous
				/// de type SVGF) ; 1 = l'ancien (la contre-epreuve du banc) ; (24/11/2026, oidn) 3 = Intel OIDN par
				/// NkDenoiserSystem::DebruiterImage (absent : l'image reste non debruitee et le journal le dit)
				int32 debruiteur = 2;
				/// @brief (13/11/2026) LES CANDIDATES de l'echantillonnage des lampes (RIS, 1 a 32) : 8 par defaut
				///        (l'image
				/// d'avant) ; une scene aux centaines de lampes (la nuit) en demande plus
				int32 risCandidats = 8;
				/// @brief (13/11/2026) LA LUMIERE VOLUMETRIQUE : un milieu homogene (brouillard, poussiere) dans une
				///        boite --
				/// extinction `volDensity` par metre (0 : aucun, l'image d'avant), albedo de diffusion, phase de
				/// Henyey-Greenstein `volG` (> 0 : vers l'avant, les rayons de soleil) ; la boite `volBox` (min xyz,
				/// max xyz) si `volBoiteDonnee`, sinon celle de la scene
				float32 volDensity = 0.f;
				float32 volAlbedo = 0.9f; ///< Albédo du milieu.
				float32 volG = 0.3f; ///< Anisotropie du milieu.
				float32 volBox[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f}; ///< Boîte qui borne le milieu.
				bool givenBoxVol = false; ///< Vrai si la boîte du milieu est fournie.
				/// @brief (13/11/2026, plan RTX etape 3) LE LANCER DE RAYONS MATERIEL : NkTcRenderGPU cree un
				///        dispositif
				/// Vulkan sans fenetre qui demande les structures d'acceleration (BLAS des triangles dans l'ordre du
				/// paquet, TLAS d'une instance) et traverse par rayQuery ; sans elles, repli sur le calcul, la raison
				/// au journal. Faux : le calcul.
				bool rtx = false;
				/// @brief (17/11/2026) LE DEBRUITAGE TEMPOREL d'une suite d'images (film, scene immobile) :
				/// les sommes de l'image precedente, REPROJETEES par la profondeur et les deux cameras, s'ajoutent a
				/// celles de l'image avec le poids `temporel` (0 : aucun, l'image seule -- l'image d'avant ; 0,8 :
				/// environ 5 images d'historique). Un point cache dans l'image precedente (profondeur, plan tangent,
				/// normale) ou dont la luminance a trop change (reflet qui glisse) n'en recoit pas ; l'historique tombe
				/// a une nouvelle scene, a une autre taille ou a un saut de camera (NkTcForgetHistory le fait
				/// tomber a la demande).
				float32 temporel = 0.f;
				/// @brief (17/11/2026) LE NUMERO DE L'IMAGE dans la suite, ajoute a la graine de chaque echantillon : 0
				///        = la
				/// graine d'avant (la meme suite par pixel d'une image a l'autre). Avec `temporel`, des graines qui
				/// changent d'une image a l'autre font de l'historique de VRAIS echantillons en plus.
				int32 imageSeed = 0;
				/// @brief (17/11/2026) GARDER LA PREPARATION de la carte graphique d'un appel a l'autre (nuanceur,
				///        tampons) --
				/// comme NK_TRACEUR_GARDER=1 ; la vue progressive l'exige (NkTcReleaseGPU la fait tomber).
				bool keepPreparation = false;
		};

		/// @brief Les mesures d'un rendu.
		struct NkTcStats {
				/// @brief Temps de préparation, de rendu et de débruitage, en millisecondes.
				float64 msPreparation = 0.0, msRender = 0.0, msDebruitage = 0.0;
				int32 sppDone = 0; ///< Échantillons par pixel effectués.
				/// @brief (18/12/2026) les echantillons MOYENS par pixel (sppDone sans adaptatif) et les pixels
				/// arrives au plafond (tous, sans adaptatif)
				float32 meanSpp = 0.f;
				int32 pixelsPlafond = 0; ///< Pixels arrêtés au plafond d'échantillons.
				int32 fils = 0; ///< Nombre de fils employés.
				uint64 rays = 0; ///< Nombre de rayons lancés.
		};

		/// @brief Prepare la scene (BVH, cartes procedurales chargees depuis `mapsFolder`).
		bool NkTcPrepare(const NkScArchviz &s, const char *mapsFolder, NkTcStats *stats);

		/// @brief (19/11/2026) LES SEULES LUMIERES : si la scene preparee a la meme geometrie (P, N, UV, tri,
		/// triMat), les memes matieres (octet pour octet) et le meme dossier de cartes que `s`, recopie seulement sa
		/// lumiere (soleil, ciel et sa table, sources et leur repartition, exposition) sans refaire la BVH ni relire
		/// les cartes, et rend vrai. Sinon rend faux sans rien changer (`raison`, si non nul : pourquoi) : l'appelant
		/// fait NkTcPrepare.
		bool NkTcSetLights(const NkScArchviz &s, const char *mapsFolder, const char **reason);

		/// @brief Rend une vue. Ecrit `png` (debruite si demande) et `<png sans .png>_brut.png` (sans
		/// debruiteur). Rend faux si la scene n'est pas preparee ou si l'ecriture echoue.
		bool NkTcRender(const NkTcCamera &cam, const NkTcSettings &r, const char *png, NkTcStats *stats);

		/// @brief Banc de justesse sans scene externe (four blanc, verre, convergence) ; rend le nombre
		/// d'echecs. Ecrit le compte rendu sur la sortie.
		int32 NkTcBench();

		/// @brief (10/11/2026) LA SCENE PREPAREE A PLAT, pour la carte graphique (NkTraceurGPU) : un seul
		/// tableau de vec4 (noeuds, triangles dans l'ordre des feuilles, sommets, matieres, sources)
		/// et les cartes en RGBA8 -- trois tampons en tout : DX11 n'a que huit vues UAV.
		struct NkTcPacket {
				NkVector<float32> scene; ///< vec4 a plat
				NkVector<uint32> maps; ///< Données des cartes pour la carte graphique.
				/// @brief Décalages des nœuds, triangles, sommets, matières et lampes dans le tampon.
				int32 offNodes = 0, offTris = 0, offVertices = 0, offMats = 0, offSources = 0, nSources = 0;
				float32 totalPower = 0.f; ///< Puissance totale des lampes.
				int32 mapOff[16] = {0}, mapW[16] = {0}, mapH[16] = {0}; ///< (10/11) 16 classes au plus (kMatClasses)
				/// @brief Direction et éclairement du soleil.
				float32 soleilDir[3] = {0.f, 1.f, 0.f}, soleilE[3] = {0.f, 0.f, 0.f};
				/// @brief Couleurs du zénith et de l'horizon.
				float32 zenith[3] = {0.f, 0.f, 0.f}, horizon[3] = {0.f, 0.f, 0.f};
				float32 cielIntensite = 1.f; ///< Intensité du ciel.
				/// @brief (03/12/2026) le cosinus du demi-angle du soleil (NkScArchviz::soleilCosDemiAngle : le
				/// type de ciel) ; 0,2665 deg par defaut, la valeur d'avant
				float32 cosSoleil = 0.99998918f;
				int32 offCiel = 0, cielW = 0, cielH = 0; ///< (10/11) le ciel en table, a la suite de la scene
				/// @brief (10/11) le vernis et les paillettes, un vec4 par matiere (vernis, rugosite du vernis,
				/// paillettes, taille) a la suite ; 0 : aucune matiere vernie (le nuanceur lit
				/// cartes[13].w, a 0 dans les executables d'avant : la base seule, comme avant)
				int32 offVernis = 0;
				/// @brief (11/11/2026) les cartes d'objet, le masque et la feuille mince (NkScMateriau::carte, masque,
				/// translucide) : une table a la suite de la scene, lue par P.cartes[15].w ; 0 : aucune
				int32 offObject = 0;
				/// @brief (20/11/2026) LES PORTAILS DE LUMIERE (NK_TRACEUR_PORTAILS=1) : un rectangle par vitre
				/// ouverte sur le dehors, 4 vec4 chacun a la suite de la scene ((coin, aire), (U, |U|^2), (V, |V|^2),
				/// (normale, -)) ; nPortails = 0 : aucune table, le paquet d'avant au mot pres
				int32 offPortails = 0, nPortails = 0;
				/// @brief (03/12/2026) L'ABSORPTION EN VOLUME des dielectriques (NkScMateriau::absorption, 1/m) : un
				/// vec4 par matiere (rouge, vert, bleu, -) a la suite, lu par P.cartes[2].w ; 0 : aucune matiere
				/// absorbante, pas de table, le paquet d'avant au mot pres
				int32 offAbsorption = 0;
				/// @brief (04/12/2026) LA GRILLE DES LAMPES (NK_TRACEUR_GRILLE_LAMPES=<cote, m>) a la suite, lue par
				/// P.cartes[3].w : (min x, y, z, cote), (nx, ny, nz, part tiree dans la case), puis par case 8 vec4
				/// (indice en bits, cumul, indice en bits, cumul) pour ses 16 lampes ; 0 : aucune grille, le paquet
				/// d'avant au mot pres
				int32 offGrid = 0;
				/// @brief (05/12/2026) LE GUIDAGE DES CHEMINS (NK_TRACEUR_GUIDAGE=<cote d'une case, m>) a la suite, lu
				/// par P.cartes[4].w : l'en-tete, la table hachee des cases, leurs points representatifs, puis leurs
				/// cumuls (a zero ; la carte les apprend, NkTracerGPU.cpp) ; `guideCases` cases, cumuls en
				/// `guideOffCumuls` (128 vec4 par case). 0 : aucun guide, le paquet d'avant au mot pres
				int32 offGuide = 0, guideCases = 0, guideOffCumuls = 0;
		};

		/// @brief Prépare la scène sous la forme envoyée à la carte graphique.
		/// @param p Reçoit le paquet.
		/// @return Faux en cas d'échec.
		bool NkTcEmpaqueter(NkTcPacket &p);
		/// @brief (19/11/2026) LES SEULES LUMIERES : `p.scene` ne tient que les sources (4 vec4 chacune, en
		/// p.offSources = 0) puis la table du ciel (en p.offCiel = 4 x nSources, s'il y en a une), les memes valeurs
		/// que NkTcEmpaqueter, avec l'ambiance (soleil, zenith, horizon, puissance) ; ni noeuds, ni triangles, ni
		/// cartes. Pour une scene dont seules les lumieres ont change (NkTcSetLights) : l'appelant les ecrit a leur
		/// place dans le paquet d'avant, si nSources, cielW et cielH n'ont pas change.
		bool NkTcEmpaqueterLumieres(NkTcPacket &p);
		/// @brief (13/11/2026, plan RTX etape 3) les triangles de la scene preparee DANS L'ORDRE du paquet (celui de la
		///        BVH :
		/// l'indice de primitive de la BLAS vaut l'indice du bloc des triangles) : trois sommets monde par triangle,
		/// v0, v0 + e1, v0 + e2. NK_RTX_ORDRE_MUTATION=1 : l'ordre de la scene (contre-epreuve de la parite)
		bool NkTcTrianglesOrdonnes(NkVector<float32> &positions);
		/// @brief (13/11/2026) un entier rendu AU BIT PRES dans un flottant du paquet (son motif binaire ; le nuanceur
		///        le
		/// relit par floatBitsToInt) : les indices et decalages du paquet depassent 2^24 dans une grande scene
		float32 NkTcBits(int32 v);
		/// @brief (13/11/2026) le milieu participant du rendu qui commence (NkTcSettings.vol*) ; et sa boite / ses
		/// coefficients (extinction, albedo, phase) pour la carte graphique -- faux sans milieu
		void NkTcSetMedium(const NkTcSettings &r);
		bool NkTcMediumBox(float32 *mn3, float32 *mx3, float32 *sag3);
		/// @brief (05/12/2026) LA REGLE DU COMPTE DE L'EMISSION : vrai si une matiere que les rayons d'ombre
		/// traversent en ligne droite (le verre, l'eau) ne rearme pas le compte de l'emission (`spec`, `speculaire`)
		/// quand un chemin la REFRACTE (une reflexion le rearme toujours). Les deux traceurs (processeur et carte)
		/// suivent la meme reponse. NK_TRACEUR_SPEC_VITRE=1 l'allume, =0 l'eteint ; absente : le defaut.
		bool NkTcSpecVitre();
		/// @brief (05/12/2026) LA VITRE MINCE (option NK_TRACEUR_VITRE_MINCE=1, eteinte par defaut ; traceur de la
		/// carte) : une matiere a transmission que la bibliotheque dit « vitre_mince » (NkScMateriau::vitreMince) est
		/// une vitre a faces paralleles. Le chemin traverse chacune de ses faces SANS consommer de rebond et SANS
		/// refraction (la direction ressort inchangee de deux faces paralleles ; le decalage lateral, quelques
		/// millimetres, est ignore) : reflexion avec la probabilite F de Fresnel (cote air), sinon traversee (x
		/// teinte). Le rayon d'ombre y prend teinte x (1 - F) a l'angle du rayon (au lieu de teinte x 0,96). Le
		/// nuanceur la lit par NK_VITRE_MINCE.
		bool NkTcVitreMince();
		/// @brief (13/11) le banc du milieu participant (processeur) contre des valeurs exactes : four blanc, diffusion
		/// simple, sens de la phase, phase tiree ; renvoie le nombre d'echecs (NK_REALISTE=banc_milieu dans NKCraft)
		int32 NkTcMediumBench();
		/// @brief (05/12/2026) le banc de la regle du compte de l'emission (NkTcSpecVitre), processeur, contre des
		/// valeurs exactes (une vitre, un soleil de 5 deg) ; rend le nombre d'echecs. NK_REALISTE=banc_vitre.
		int32 NkTcGlassBench();
		/// @brief La fin commune (moyennes, exposition, image brute, debruiteur, image) depuis les sommes de la
		/// carte graphique : `o4` = 4 sections de L x H vec4 (couleur, albedo, normale, (profondeur,
		/// luminance au carre)), sommees sur `spp` echantillons.
		/// (10/11/2026) LES RAYONS D'UNE SONDE D'IRRADIANCE (NkSondesIrradiance) sur la scene preparee :
		/// `n` rayons depuis `o` dans les directions `dirs` (n x 3). Par rayon : la radiance arrivante
		/// `rad3` (n x 3 ; rayon « secondaire » : ni emission vue ni disque solaire, la lumiere aux
		/// impacts et le ciel compris), la distance du premier impact bornee a `dmax` (`dist`, une vitre
		/// compte comme un mur) et `dos` = 1 si le rayon frappe l'arriere d'une surface opaque, 2 s'il
		/// s'echappe vers le ciel sans rien toucher, 0 sinon. Ajoute
		/// les rayons lances a `*rayons`. Sans etat partage : appelable depuis plusieurs fils.
		bool NkTcProbeRays(const float32 o[3], const float32 *dirs, int32 n, uint64 seed, float32 dmax,
						   const NkTcSettings &r, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rays);
		/// @brief (20/11/2026) LA TRANSMISSION D'UN RAYON D'OMBRE sur la scene preparee, de `o` dans la
		/// direction `d` jusqu'a `tmax` -- celle du soleil du traceur aux impacts : 0 si un opaque le coupe, chaque
		/// vitre (matiere de transmission > 0,5) laisse passer sa teinte x 0,96, le milieu participant compris. `tr3`
		/// recoit la teinte. Faux sans scene preparee. Sans etat partage.
		bool NkTcRayTransmission(const float32 o[3], const float32 d[3], float32 tmax, float32 tr3[3]);
		/// @brief (09/12/2026) les lampes de la scene preparee, `n` leur nombre (0 et nul sans scene) : valable jusqu'a
		///        la
		/// prochaine preparation
		const NkScSource *NkTcSources(usize &n);
		/// @brief (09/12/2026) L'ECLAIREMENT DIRECT (E, unites de scene) du point `p` de normale `n` par TOUTES les
		///        sources de
		/// la scene preparee, avec leurs ombres ; ni soleil ni ciel. Une source sous `seuil` x l'eclairement sans ombre
		/// n'a pas son rayon : elle prend la visibilite moyenne des autres. Faux sans scene preparee. Sans etat
		/// partage. `seuil` < 0 : LA REFERENCE du banc, -seuil points au hasard sur la sphere de chaque source, sans
		/// raccourci. `coin` (contre-epreuve du banc, hors critere) : une source faible visee sur un coin de sa sphere,
		/// pas en son centre.
		bool NkTcEclairementDirect(const float32 p[3], const float32 n[3], float32 threshold, float32 rgb[3],
								   uint64 *rays, bool corner = false);

		/// @brief Termine un rendu à partir des sommes accumulées : moyenne, exposition et écriture.
		/// @param cam Caméra.
		/// @param r Réglages.
		/// @param png Chemin de l'image à écrire.
		/// @param o4 Sommes accumulées, quatre valeurs par pixel.
		/// @param spp Échantillons par pixel.
		/// @param msRender Durée du rendu, en millisecondes.
		/// @param rays Nombre de rayons.
		/// @param stats Reçoit les mesures.
		/// @return Faux en cas d'échec.
		bool NkTcFinaliserSommes(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const float32 *o4,
								 int32 spp, float64 msRender, uint64 rays, NkTcStats *stats);

		/// @brief (17/11/2026) LA MEME FIN que NkTcFinaliserSommes (moyennes, balance, exposition,
		/// debruiteur si `r.debruiter`, finition, ACES, sRGB), dans `rgba` (L x H x 4 octets, de haut en bas) au lieu
		/// d'un fichier, et sans ligne de journal : l'image de la vue progressive.
		bool NkTcFinaliserSommesRGBA(const NkTcCamera &cam, const NkTcSettings &r, const float32 *o4, int32 spp,
									 uint8 *rgba);

		/// @brief (17/11/2026) Fait tomber l'historique du debruitage temporel (NkTcSettings.temporel) : la prochaine
		///        image
		/// repart de ses seuls echantillons (debut d'un plan, coupe).
		void NkTcForgetHistory();
		/// @brief (24/11/2026, film-final-maison) Attend la fin d'image en tache de fond (NK_TRACEUR_ECRITURE_FOND=1 :
		/// finition, sRGB et PNG sur un fil a part pendant l'image suivante) : a appeler a la fin d'une liste.
		void NkTcWaitWrites();
		/// @brief (17/11/2026) LE BANC DE LA REPROJECTION (sans scene, sans carte) : un plan texture vu par deux
		///        cameras
		/// proches ; l'historique reprojete doit retomber sur le meme point du plan (ecart de texture < 2 %), un bord
		/// decouvert ne doit rien recevoir. 0 : vert ; NK_TRACEUR_TEMPOREL_MUTATION=1 (reprojection ignoree) : rouge.
		int32 NkTcTemporalBench();

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPATHTRACERCORE_H__
