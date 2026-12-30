// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file Demo3D.cpp
 * @brief Demo 2
 * @details Demo minimaliste 3D :
 *            - Config ForGame (RENDER3D + RENDER2D + TEXT + SHADOW + POST_PROCESS + OVERLAY)
 *            - Camera 3D orbite autour de l'origine
 *            - Mesh primitives : sol (plane) + 4x4 sphere grid + cube central
 *            - 1 lumiere directionnelle + 2 lumieres ponctuelles colorees
 *
 *          Demontre le path complet : NkScene/Lights/DrawCalls -> Render3D::Submit
 *                                     -> RenderGraph -> Flush.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/VFX/NkVFXSystem.h"		  // sonde VFX
#include "NKRenderer/Tools/VFX/NkSPHSolver.h"		  // sonde fluide SPH (2026-09-04)
#include "NKRenderer/Tools/VFX/NkFluidGrid.h"		  // sonde FEU sur grille (NK_FIRE_PROBE=1, 2026-09-13)
#include "NKRenderer/Tools/VFX/NkFluidGridRaymarch.h" // idem : la marche de rayon CPU
#include "NKPhysics/NkVehicle.h"					  // sonde VEHICULE (NK_VEHICLE_PROBE=1)
#include "NKPhysics/NkRoadSurface.h"				  // NK_ROUTE_USEE=1 : la route usee sous la voiture (2026-11-16)
#include "NKPlatform/NkEnv.h"						  // idem : ses reglages, sans la bibliotheque standard
#include "NKLogger/NkLog.h"							  // idem : son journal
#include "Noge/Physics/NkVehicleTuningIO.h"			  // NK_VEHICLE_CONFIG (2026-09-14)
#include "NKRenderer/Mesh/NkFBXLoader.h"			  // le VRAI corps de la voiture (2026-09-13)
#include "NKPhysics/NkCloth.h"						  // sonde TISSU XPBD (NK_CLOTH_PROBE=1, 2026-09-05)
#include "NKVFX/NkWaterMeshBuilder.h"				  // sonde OCEAN (NK_OCEAN_PROBE=1, 2026-09-13)
#include "NKMath/NkWaterDisturbance.h"				  // COUPLAGE corps <-> eau (2026-09-14)
#include "NKMath/NkBuoyancy.h"						  // Archimede : l eau agit sur le corps
#include "Demo3DMannequin.h" // sonde VETEMENTS SUR MANNEQUIN (NK_MANNEQUIN_PROBE=1, 2026-09-05)
#include <cstdlib>
#include <cstring>
#include <cmath> // camera de poursuite (lissage independant de la cadence), 2026-09-13
#include "NKRenderer/Tools/VFX/NkGpuAtomicWitness.h" // temoin des atomiques NkSL (2026-09-05)
#include <cstdio>
#include "DemoCommon.h"
#include "NKWindow/Core/NkWESystem.h" // NkEvents()
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"	   // NkMouseWheelVerticalEvent, NkMouseButton
#include "NKEvent/NkEventDispatcher.h" // NkInput (IsMouseDown / MouseDeltaX/Y / IsKeyDown)
#include "NKRenderer/Tools/Shadow/NkShadowSystem.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
#include "NKRenderer/Core/NkCameraController.h"		  // NkOrbitCameraController3D / NkFlyCameraController3D
#include "NKRenderer/Core/NkGizmo.h"				  // NkGizmo3D (gizmo éditeur réutilisable)
#include "NKRenderer/Materials/NkMatcapLibrary.h"	  // noms des 30 matcaps (source unique)
#include "NKRenderer/Core/NkLightGizmo.h"			  // widgets des lumieres (facon Blender)
#include "NKImage/NKImage.h"						  // Phase H : test ecriture PNG procedural
#include "NKContainers/Associative/NkHashMap.h"		  // dedup arêtes Edit Mode
#include "NKRenderer/Mesh/NkEditMesh.h"				  // structure demi-arête n-gon
#include "NKRenderer/Mesh/NkEditOverlayStyle.h"		  // L'APPARENCE : une seule autorite
#include "NKFileSystem/NkFile.h"					  // save/load session d'édition (journal de commandes)
#include "NKTime/NkChrono.h"						  // mesure du coût des aperçus modaux (NK_MODAL_PERF)
#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h" // NK_GI_TEST : GI à un rebond
#include <cstdio>
#include <cstdlib> // getenv (override NK_GI_TEST)

namespace nkentseu {
	namespace demo {

		struct Demo3DState {
				NkSPHSolver *sphSolver = nullptr; // sonde SPH (2026-09-04)
				uint32 sphCount = 0;
				uint32 sphScene = 0;
				float32 sphH0 = 0.f, sphX0 = 0.f, sphTime = 0.f;
				float32 sphN2 = 1.f; // n^2 = hauteur/largeur de la colonne (M&M)
				float32 sphRhoSum = 0.f;
				uint32 sphRhoN = 0;
				float32 sphVmaxAll = 0.f;
				bool sphNaN = false;
				float32 sphMMSum = 0.f, sphMMSumD = 0.f, sphMMMax = 0.f;
				uint32 sphMMN = 0;
				bool sphMMDone = false;
				float32 sphCSum = 0.f, sphCMax = 0.f; // critere Martin & Moyce + cible Cebron
				NkMeshHandle meshSphere;
				NkMeshHandle meshPlane;
				NkMeshHandle meshCube;
				// sonde VEHICULE (NK_VEHICLE_PROBE=1) : un monde physique et une voiture
				nkentseu::physics::NkPhysicsWorld *vehWorld = nullptr;
				nkentseu::physics::NkVehicle *veh = nullptr;
				// NK_ROUTE_USEE=1 (2026-11-16) : la chaussee usee lue par les roues ; nullptr sans
				// le reglage. Jamais detruite avant la voiture (la voiture ne l'est pas non plus).
				nkentseu::physics::NkRoadSurface *vehRoute = nullptr;
				float32 vehClock = 0.f;
				// ── PILOTAGE / CAMERA / VRAI CORPS (2026-09-13) ─────────────────────
				// L'entree n'est plus ecrite en dur : soit le CLAVIER (fleches + espace,
				// H bascule conduite<->editeur), soit un SCENARIO ECRIT (liste de
				// couples temps/commande) sous NK_VEHICLE_SCENARIO=1. Aucune touche
				// n'est jamais simulee : le scenario appelle SetInput directement,
				// comme le banc NkSystemsRevivalTest.
				bool vehDrive = true; // conduite : la camera suit, les fleches pilotent
				float32 vehSteer = 0.f, vehThrottle = 0.f, vehBrake = 0.f; // derniere consigne ENVOYEE
				float32 vehSpin[4] = {0.f, 0.f, 0.f, 0.f}; // angle de roulement, rad (DERIVE de la vitesse)
				// Camera de poursuite + de quoi MESURER qu'elle suit et ne tremble pas.
				bool vehCamInit = false;
				bool vehCamFollow = true; // NK_VEHICLE_CAM=0 -> figee (volet negatif de v2)
				NkVec3f vehCamPos{}, vehCamTgt{}, vehCamPrev{};
				float32 vehCamJitMax = 0.f;
				float64 vehCamJitSum = 0.0;
				uint32 vehCamJitN = 0;
				// TREMBLER n'est pas AVANCER : une camera qui suit une voiture a 8 m/s
				// se deplace forcement de 0,06 m par image a 140 images/s. Ce qui
				// distingue un suivi lisse d'un tremblement, c'est la variation de ce
				// deplacement -- la difference SECONDE. On mesure les deux.
				NkVec3f vehCamDeltaPrev{};
				float32 vehCamSecMax = 0.f;
				float64 vehCamSecSum = 0.0;
				uint32 vehCamSecN = 0;
				float32 vehCamSecDt = 0.f; // la duree de l'image ou le pire a eu lieu : un chiffre porte sa cadence
				uint32 vehFramesIn = 0, vehFramesTot = 0; // images ou la voiture est CADREE (les 3 conditions)
				uint32 vehFramesNdc = 0, vehFramesVu = 0; // le detail : rectangle central / dans le tronc de vue
				float32 vehNdcMax = 0.f;				  // pire ecart au centre de l'image (max(|x|,|y|) en NDC)
				// ⚠️ MESURE DU 13/09 : « dans le rectangle central » NE TEMOIGNE PAS a lui
				// seul. Camera FIGEE, la voiture s'eloigne EN LIGNE DROITE : son ecart
				// angulaire au centre reste sous 0,5 et le volet negatif restait vert a
				// 2798/2798. Ce qui discrimine, c'est la DISTANCE (et donc la taille a
				// l'ecran) et l'appartenance au tronc de vue -- la voiture finit a plus de
				// 100 m, au-dela du plan lointain. On mesure les trois.
				float32 vehDistMin = 1e30f, vehDistMax = 0.f;
				float64 vehDistSum = 0.0;
				float32 vehDtPrec = 0.f, vehCamSecDtPrec = 0.f;
				// Le vrai corps : maillages CUITS (transforms de noeud FBX appliquees).
				bool vehModel = false;	// faux -> cube + spheres, et le journal le DIT
				NkMatInstHandle vehMat; // materiau de la voiture (couleur + normales du FBX)
				NkMeshHandle vehBodyMesh;
				NkMeshHandle vehWheelMesh[4];
				float32 vehWheelVisR[4] = {0.f, 0.f, 0.f, 0.f}; // rayon VISUEL de chaque roue (m)
				float32 vehPhysR = 0.f;							// rayon PHYSIQUE (NkVehicleTuning n'en a qu'UN)
				// Scenario ecrit + releves.
				bool vehScenario = false;
				uint32 vehPhase = 0;
				NkVec3f vehMarkPos{}, vehMarkRight{};
				float64 vehDtSum = 0.0;
				float32 vehDtMax = 0.f;
				uint32 vehDtN = 0;
				bool vehVerdict = false;
				// LE RELACHEMENT (2026-09-13) : de quoi mesurer la DECELERATION a l'instant
				// ou les gaz sont lachés, et pas seulement la vitesse 3 s plus tard.
				float32 vehCoastV0 = 0.f, vehCoastT0 = -1.f;
				bool vehCoastDit = false;
				bool vehNoCoast = false; // NK_VEHICLE_NOCOAST=1 : la mutation
				// ── BANC 2 : VITESSE DE POINTE ; BANC 3 : MANOEUVRE SERREE (2026-09-13) ──
				uint32 vehBanc = 1u; // NK_VEHICLE_SCENARIO=1 (route), 2 (pointe), 3 (serre)
				// ... 4 virage, 5 pentes, 6 frein en pente, 7 collisions, 8 trainee de
				// virage, 9 touche->image, 10 touche->consigne->poussee.
				float32 vehVprec = 0.f, vehTprec = 0.f;
				// banc 3 : la boite du cercle decrit, et le glissement lateral residuel
				float32 vehCx0 = 1e30f, vehCx1 = -1e30f, vehCz0 = 1e30f, vehCz1 = -1e30f;
				float64 vehSlipSum = 0.0;
				uint32 vehSlipN = 0;
				float64 vehVSum = 0.0;
				uint32 vehVN = 0;
				// ── LE DECOLLAGE (2026-09-13) ───────────────────────────────────────
				// La « saturation » du banc 2 n'en etait pas une : au verdict, 0 roue
				// sur 4 touchait le sol. Une vitesse de pointe se mesure ROUES AU SOL ;
				// on date donc la premiere perte de contact et la perte totale, et on
				// garde la vitesse maximale atteinte avec les QUATRE roues au sol.
				float32 vehPerteT = -1.f, vehPerteV = 0.f;
				uint32 vehPerteMasque = 0u;
				float32 vehDecolT = -1.f, vehDecolV = 0.f;
				float32 vehVmaxSol = 0.f, vehVmaxSolT = 0.f;
				// ── LA DERIVE EN LIGNE DROITE (2026-09-13) ──────────────────────────
				// Braquage NUL, et la voiture finit a 700 m de cote pour 3 500 parcourus.
				// On mesure le CAP et la VITESSE DE LACET, pas seulement la position :
				// une position est un integrale, elle ne dit pas si le couple est
				// constant (croissance lineaire du lacet) ou amplifie (exponentielle).
				float32 vehLacetPrec = 0.f, vehLacetT = 0.f;
				float32 vehRatioMax = 0.f;			  // pire |slipLat / slipLatPre| du balayage
				uint32 vehRatioN = 0, vehDepasse = 0; // echantillons, et ceux qui ont DEPASSE
				float32 vehKick = 0.f;
				// ── BANC 4 : LA TENUE EN COURBE (2026-09-13) ────────────────────────
				// Un virage a vitesse CONSTANTE, rayon mesure contre rayon geometrique,
				// et le point ou ca decroche. Tout se lit sur NkWheel, qui expose deja
				// la charge (suspForce) et le glissement lateral : rien a ajouter a
				// NKPhysics pour repondre.
				float32 vehCible = 8.f, vehSteerFixe = 0.30f;
				float64 vehOmSum = 0.0, vehVirVSum = 0.0, vehALatSum = 0.0;
				float64 vehNextSum = 0.0, vehNintSum = 0.0; // charges exterieure / interieure
				float64 vehSlipAVSum = 0.0, vehSlipARSum = 0.0;
				uint32 vehVirN = 0;
				float32 vehOmMax = 0.f;
				float32 vehVx0 = 1e30f, vehVx1 = -1e30f, vehVz0 = 1e30f, vehVz1 = -1e30f;
				float64 vehRoulisSum = 0.0; // dette de Q6 : l'angle de roulis, mesure et non suppose
				float32 vehRoulisMax = 0.f;
				// ── BANC 5 : LES PENTES (2026-09-13) ────────────────────────────────
				float32 vehPente = 0.f;	  // radians, > 0 = ca monte vers +Z
				float32 vehDemiSol = 0.f; // demi-taille du sol REELLEMENT posee
				float32 vehPz0 = 0.f, vehPv0 = 0.f, vehPt0 = 0.f;
				uint32 vehPhaseP = 0;
				// ── BANC 6 : LE FREIN TIENT-IL EN PENTE ? (2026-09-13) ──────────────
				// Banc DEDIE, parce que le banc 5 commence par 15 s de plein gaz : sur
				// un sol court la voiture en sortait, et sur un sol long l'OBB incline
				// l'ejecte. Ici elle ne bouge (presque) pas, donc 200 m suffisent a
				// TOUTES les pentes -- la taille du sol suit le BANC, pas l'habitude.
				NkVec3f vehHoldP0{};
				bool vehHoldArme = false, vehHoldDit = false;
				// ── BANC 7 : LES COLLISIONS (2026-09-13) ────────────────────────────
				float32 vehMurZ = 0.f, vehMurEp = 0.5f; // centre et demi-epaisseur du mur
				bool vehChocVu = false, vehChocDit = false;
				float32 vehChocT = 0.f, vehChocV = 0.f, vehPenMax = 0.f;
				float32 vehHMin = 1e30f, vehHMax = -1e30f, vehOmChoc = 0.f;
				uint32 vehSolPerdu = 0;
				// ── BANC 8 : LA TRAINEE EN VIRAGE (2026-09-13) ──────────────────────
				// Combien de vitesse coute un virage, a poussee NULLE ? On compare la
				// deceleration en roue libre EN LIGNE DROITE et EN COURBE, a la meme
				// vitesse. La difference EST la trainee de virage.
				bool vehTvArme = false, vehTvDit = false;
				float32 vehTvV0 = 0.f;
				// ── BANC 9 : DE LA TOUCHE A L'IMAGE (2026-09-14) ────────────────────
				// L'axe DROIT de la CAMERA : c'est lui qui definit « a droite » pour
				// Rodolf, puisque c'est ce qu'il voit. On le releve a l'instant du
				// braquage, et on y projette le deplacement.
				NkVec3f vehCamRight{}, vehG0{}, vehGFwd{}, vehGRight{}, vehGCamRight{};
				bool vehGArme = false, vehGDit = false;
				float32 vehGSteer = 0.f;
				// BANC 10 : le masque de touches, et l'echantillonnage de a(v).
				uint32 vehGMask = 0u;
				float32 vehAccT0 = -1.f, vehAccV0 = 0.f;
				int32 vehAccIdx = -1;
				bool vehAccFait[3] = {false, false, false};
				bool vehTdit0 = false, vehTdit1 = false, vehTdit2 = false;
				float32 vehTv0 = 0.f;
				// LE LANCEMENT : freiner a l'arret ne prouve rien. Sous NK_VEHICLE_VCIBLE,
				// le banc monte d'abord en vitesse touche HAUT, puis passe a la touche
				// demandee -- et c'est LA qu'il mesure.
				bool vehTlance = false, vehTfreinDit = false, vehTarretDit = false;
				// ⚠️ `vehCible` vaut 8 PAR DEFAUT : un test « > 0 » serait donc toujours
				// vrai et le banc 10 se lancerait TOUJOURS, y compris quand on mesure la
				// touche depuis l'arret. Ce qui commande, c'est que la variable ait ete
				// DONNEE -- pas la valeur qu'elle porte.
				bool vehCibleDonnee = false;
				float32 vehTlanceT = 0.f, vehTlanceV = 0.f, vehTdist = 0.f;
				float64 vehTvALat = 0.0, vehTvSlip = 0.0, vehTvDrag = 0.0;
				uint32 vehTvN = 0;
				bool vehKickFait = false;
				// sonde TISSU (NK_CLOTH_PROBE=1, 2026-09-05) : une nappe XPBD lachee sur une sphere, dans le vent
				nkentseu::physics::NkCloth *cloth = nullptr;
				nkentseu::math::NkUniformForceField clothWind;
				NkMeshHandle clothMesh;
				NkVector<renderer::NkVertex3D> clothVerts;
				NkVector<uint32> clothIdx;
				NkVector<NkVec3f> clothNormals;
				float32 clothTime = 0.f;
				float64 clothMsSum = 0.0;
				uint32 clothMsN = 0;
				uint32 clothBuildsSum = 0; // listes de paires reconstruites, cumul sur les images du relevé
				NkVec3f clothSphereC = {0.f, 0.f, 0.f};
				float32 clothSphereR = 0.f;
				// ── SONDE OCEAN (NK_OCEAN_PROBE=1, 2026-09-13) ──────────────────────
				// La grille projetee de NKVFX (NkProjectedGridBuild + NkProjectedGridVertex
				// + le pavage NkProjectedGridIndices), deplacee par la houle de Gerstner
				// (NkWaterEval), dessinee comme un MAILLAGE DYNAMIQUE : exactement le
				// chemin que le tissu emprunte deja (NkMeshSystem::UpdateVertices). Rien
				// n'est invente ici -- aucun nuanceur neuf, aucun Gerstner GPU, aucun ECS.
				bool ocean = false;
				vfx::NkWaterMeshParams oceanP;
				NkMeshHandle oceanMesh;
				NkVector<renderer::NkVertex3D> oceanVerts;
				NkVector<uint32> oceanIdx;
				// Le jacobien horizontal de chaque sommet, rendu par le producteur. La
				// hauteur se relit sur le sommet ; le jacobien NON -- sans lui, juger
				// l'ecume obligerait a RECONSTRUIRE la houle dans la sonde, donc a
				// mesurer une deuxieme implementation au lieu de celle qui peint.
				NkVector<float32> oceanJac;
				bool oceanShade = true; // NK_OCEAN_SHADE=0 : retour a la couleur constante de Q18
				// NK_OCEAN_SHADER=1 : le nuanceur d'eau de Resources/NKRenderer/Shaders/Water/,
				// branche par le chemin SUPPORTE (gabarit de materiau + hint de dossier).
				NkMatInstHandle oceanMat;
				bool oceanShaderDemande = false;
				float32 oceanTime = 0.f;
				uint32 oceanSlotCentre = 0u;	// (rows/2)(cols+1) + cols/2 : le sommet suivi image par image
				float32 oceanAmpDemandee = 0.f; // somme des amplitudes des trains, pour juger l'amplitude mesuree
				// Rugosite PBR de la surface (NK_OCEAN_ROUGH). 0,5 et pas 0,18 : MESURE du
				// 13/09, deux captures a la meme pose -- a 0,18 le speculaire d'une surface
				// presque horizontale mange l'albedo et l'eau sort GRISE, indiscernable du
				// sol. Ce n'est donc pas un gout, c'est le seul reglage mesure ou la
				// couleur demandee se voit.
				float32 oceanRough = 0.5f;
				// Mesures cumulees sur la course (le bilan est imprime au Shutdown).
				uint32 oceanFrames = 0u;	 // images ou la grille a RENDU des sommets
				uint32 oceanRefus = 0u;		 // images ou elle a REFUSE (zero sommet)
				uint32 oceanManquants = 0u;	 // pire nombre de sommets manquants vu
				float32 oceanEcartMax = 0.f; // max |y - baseY| sur tous les sommets, toutes les images
				// Sommet CENTRAL suivi image par image : sa variance verticale est la mesure
				// de « ca bouge VRAIMENT ». A amplitude nulle elle vaut zero AU BIT.
				float64 oceanYSum = 0.0, oceanYSum2 = 0.0;
				float64 oceanMsSum = 0.0;
				uint32 oceanMsN = 0u;
				// ── COUPLAGE CORPS <-> EAU (NK_OCEAN_CORPS, 2026-09-14) ──────────────
				// Rodolf, DEUX fois : « quand c'est calme on ne ressent pas l'impact du
				// cube en mouvement sur l'eau, pareil pour les spheres quand l'ocean est
				// en mouvement ». Les deux sens sont ici, et ils partagent UN SEUL etat :
				// `oceanChamp` est donne au producteur (donc il se VOIT) ET interroge par
				// la flottabilite (donc les spheres le sentent). Deux champs, et un corps
				// flotterait a cote de sa propre trace.
				// Defaut ACTIF : `NK_OCEAN_PROBE=1` est deja un choix explicite, et une
				// sonde d'ocean qui ne montre pas le defaut signale ne sert a rien.
				// `NK_OCEAN_CORPS=0` la rend a son etat d'avant (perturbation nulle ->
				// surface analytique AU BIT).
				bool oceanCorps = true;
				math::NkWaterDisturbance oceanChamp;
				math::NkWaterWake oceanSillage; // le CUBE qui glisse
				math::NkWaterWakeParams oceanWake;
				NkVec3f oceanCubePos = {0.f, 0.f, 0.f};
				float32 oceanCubeDemi = 0.7f; // demi-cote du cube
				float32 oceanCubeVol = 1.4f;  // m3 deplaces (choix : ~la moitie du cube)
				static const uint32 kOceanFlot = 3u;
				NkVec3f oceanFlotP[3];
				NkVec3f oceanFlotV[3];
				float32 oceanFlotR[3] = {0.6f, 0.45f, 0.8f};
				float32 oceanFlotM[3] = {0.f, 0.f, 0.f};
				math::NkWaterWake oceanFlotSillage[3];
				math::NkBuoyancyParams oceanBuoy;
				// Mesures du couplage, imprimees au Shutdown.
				float32 oceanCreuxMax = 0.f;	 // |perturbation| la plus grande vue
				float32 oceanFlotEcartMax = 0.f; // |y_corps - (surface + equilibre)| max
				uint32 oceanRidesTotal = 0u;
				// sonde VETEMENTS SUR MANNEQUIN (NK_MANNEQUIN_PROBE=1, 2026-09-05) : Demo3DMannequin.cpp
				Demo3DMannequinProbe *mannequin = nullptr;
				NkMeshHandle meshCylinderHat;
				// ── NK_GI_TEST : mur mobile pour éprouver le GI à un rebond ──────
				// Bornes de base du mur ; `giWallOffset` s'y ajoute et le GI est
				// recalculé à chaque déplacement — c'est la démonstration que
				// l'indirect suit la géométrie au lieu d'être pré-cuit.
				static constexpr float32 kGIWallMin[3] = {-1.6f, 0.f, 2.2f};
				static constexpr float32 kGIWallMax[3] = {1.6f, 2.6f, 2.8f};
				bool giTest = false;
				bool giOn = true;
				bool giAuto = false;
				bool giDirty = true;
				float32 giIntensity = 1.f;
				float32 giPhase = 0.f;
				NkVec3f giWallOffset = {0.f, 0.f, 0.f};
				// Transform effective du mur (clavier + gizmo) réellement utilisée par
				// le dernier calcul de GI : sert à détecter qu'il a bougé.
				NkMat4f giWallXform = NkMat4f::Identity();
				float32 giBuildMs = 0.f;
				float32 giInjectMs = 0.f;
				NkTexHandle cookieWindow; // E.6 : cookie 2D pour le spot
				NkTexHandle cookieCube;	  // E.6b : cookie cube pour le point red
				// NkVSM v2 : panneau "feuillage" alpha-teste (validation ombre trouee).
				NkMaterial *maskedMat = nullptr;
				NkTexHandle maskedTex;
				float32 angle = 0.f; // orbite camera
				// Mode d'affichage viewport (touche Z, façon Blender) : 0=RENDERED (PBR éclairé),
				// 1=SOLID (unlit, phare caméra), 2=WIREFRAME (unlit + fil de fer).
				int32 shadingMode = 0;
				// Source de COULEUR en modes unlit (SOLID/WIREFRAME) et en EDIT MODE, façon
				// option "Color" du mode Solid de Blender. 0=MATERIAL (couleur du matériau),
				// 1=GRIS uniforme (défaut), 2=CUSTOM (couleur choisie). Touche B pour cycler.
				int32 unlitColorMode = 1;
				NkVec3f unlitGray = {0.38f, 0.39f, 0.42f}; // gris moyen-foncé façon Blender
				NkVec3f unlitCustom = {0.45f, 0.62f, 0.85f};
				// Vues axiales (pavé num 1/3/7 = front/right/top…) : façon Blender, on passe en
				// PROJECTION ORTHO. Une orbite libre (clic-milieu) rebascule en perspective.
				bool orthoView = false;
				// Option (touche G off? non — touche dédiée) : montrer la grille en vue axiale ortho.
				bool viewGridInOrtho = true;
				// Panel debug : index PCF mode courant pour cycle (P)
				int32 pcfIdx = (int32)NkPCFMode::NK_PCFMode_PCF5_X5;
				// Phase H : true si le PNG a ete charge avec succes (vs fallback procedural).
				bool phaseHLoadOk = false;
				// [ / ] maintenus : ajustent le bias en continu (taux x dt) via l'update
				// frame (le poll clavier NkInput est casse sur Win32 -> on tracke l'etat
				// presse/relache a la main).
				bool biasUpHeld = false;   // ] enfonce
				bool biasDownHeld = false; // [ enfonce
				// ── Caméras réutilisables du moteur (NkCameraController.h) ──
				// ÉDITEUR (Blender) : orbit = milieu ; pan = Shift+milieu ; zoom = molette.
				renderer::NkOrbitCameraController3D editorCam;
				// SIMULATION (jeu/archviz) : fly/FPS (WASD + regard clic-droit).
				renderer::NkFlyCameraController3D simCam;
				bool useSimCam = false;	  // F = bascule éditeur/simulation
				float64 wheelAccum = 0.0; // molette accumulée (callback -> frame)
				// ── Sélection + gizmo (composant moteur réutilisable NkGizmo3D) ──
				bool pickPending = false; // front montant du clic gauche (callback)
				// DIAGNOSTIC DE SELECTION (NK_PICK_DIAG=1) : journalise, a chaque clic, le nombre
				// de candidats sommet/arete sous le curseur, l'arbitrage gizmo/maillage et l'element
				// elu -> permet de PROUVER (et non deviner) pourquoi un element visible n'etait pas
				// selectionnable sous un angle donne.
				bool pickDiag = false;
				// NK_PICK_AT="x,y" : clic de selection FORCE a ces pixels (capture headless, sans souris).
				bool pickForcePending = false;
				// NK_PICK_SCAN=1 : audit chiffre de selectabilite (ancienne vs nouvelle regle).
				bool pickScanPending = false;
				float32 pickForceX = 0.f, pickForceY = 0.f;
				int32 pickX = 0, pickY = 0; // position écran du clic (pixels)
				// Delta souris RÉEL par frame = (pos courante - pos précédente). NE PAS utiliser
				// NkInput.MouseDelta*() : ce delta d'événement n'est PAS remis à 0 sans mouvement
				// (valeur périmée conservée) -> le gizmo continuait de transformer souris immobile.
				float32 lastMouseX = 0.f, lastMouseY = 0.f;
				bool mouseTracked = false; // 1re frame : pas de delta
				// Indices des cibles : 16 sphères, 1 cube, 2 colonnes, 64 instanciés,
				// puis 3 éléments de décor longtemps NON sélectionnables — le sol (83),
				// le panneau feuillage alpha-testé (84) et le mur rouge du GI (85).
				// Ils étaient dessinés avec une transform EN DUR : aucun index gizmo, donc
				// ni clic ni déplacement possibles.
				static const int32 kIdxFloor = 83, kIdxFoliage = 84, kIdxGIWall = 85;
				static const int32 kNumObj = 16 + 1 + 2 + 64 + 3;
				renderer::NkGizmo3D gizmo; // sélection multiple + translate/rotate/scale/combiné
				// Mesh ÉDITÉ propre à un objet (persiste l'édition) : si valide, l'objet est
				// rendu avec CE mesh au lieu de sa primitive partagée. Rempli à la SORTIE d'edit.
				// ── LUMIERES PERSISTANTES (L1 etape 1) ──────────────────────────────
				// VERROU LEVE ICI. Les 4 lumieres etaient reconstruites EN DUR a chaque
				// frame dans Demo3D_Frame : tout deplacement au gizmo aurait ete ecrase a
				// l'image suivante. Coder le pick avant cette etape aurait donne une
				// manipulation qui marche a l'ecran et se reinitialise — pire que rien.
				// Elles vivent desormais dans l'ETAT : initialisees une fois, modifiables,
				// et seule leur animation reste optionnelle.
				static const int32 kNumLights = 4;
				renderer::NkLightDesc lights[kNumLights];
				bool lightsInit = false;
				// Le spot tournait via ctx.totalTime. On garde l'animation par DEFAUT (la
				// demo montre la projection dynamique du cookie), mais des que
				// l'utilisateur touche au spot elle DOIT s'arreter : sinon sa position
				// serait recalculee et son deplacement perdu a la frame suivante.
				bool spotAnimated = true;
				float32 spotAngle = 0.f; // phase courante, avancee seulement si animee
				NkMeshHandle objMesh[kNumObj]{};
				// AUTORITE TOPOLOGIQUE de l'objet edite : la structure demi-arete n-gon
				// TELLE QUELLE. Sans elle, on re-derivait la topologie depuis les TRIANGLES
				// du mesh de rendu (BuildFromIndexed + quadify), heuristique qui ne
				// reconstitue que les paires de triangles COPLANAIRES : une face creee avec F
				// (4 sommets non parfaitement coplanaires) ou tout n-gon a plus de 4 cotes
				// etait donc perdu -> sa diagonale de triangulation reapparaissait en fil de
				// fer. On conserve desormais la VRAIE topologie a la sortie d'edition, et on
				// la reprend telle quelle a la re-entree.
				renderer::NkEditMesh objHE[kNumObj];
				bool objHasHE[kNumObj] = {};
				// ── WIREFRAME N-GON (mode d'affichage fil de fer sans diagonales) ────
				// Le rasteriseur ne connait que des TRIANGLES : en fil de fer il trace donc la
				// diagonale de chaque quad. On construit a la place un BATCH PERSISTANT d'aretes
				// n-gon : les aretes d'une PRIMITIVE sont calculees UNE SEULE FOIS (BuildFromIndexed
				// + quadify + aretes uniques) puis re-emises, transformees, pour chacune de ses
				// instances. Le buffer GPU n'est reecrit que pour les objets dont la transform a
				// change (ici : le cube central anime) -> cout par frame quasi nul.
				NkMat4f objXform[kNumObj];			   // transform MONDE capturee a la soumission
				NkVector<NkVec3f> wireSphere;		   // aretes LOCALES de la primitive sphere (partagees)
				NkVector<NkVec3f> wireCube;			   // aretes LOCALES de la primitive cube (partagees)
				NkVector<NkVec3f> wireCustom[kNumObj]; // aretes d'un objet au maillage EDITE
				NkVector<float32> wireVerts;		   // batch MONDE : 7 float par vertex
				uint32 wireOff[kNumObj] = {};		   // tranche de chaque objet (en vertices)
				uint32 wireCnt[kNumObj] = {};
				NkMat4f wireXform[kNumObj]; // transform utilisee lors du dernier remplissage
				uint32 wireTotalV = 0;
				bool wireDirty = true;	  // reconstruire toute la table
				bool wireDiag = false;	  // NK_WIRE_DIAG=1 : compare topologie exacte / re-devinee
				int32 wireStamp = -12345; // signature topologique (objets edites)
				// ── Volet 2 : EDIT MODE mesh (édition façon Blender, sur l'OBJET SÉLECTIONNÉ) ──
				// TAB entre en édition de l'objet actif (gizmo.ActiveIndex). On CLONE ses
				// données CPU (modèle Blender : le CPU est l'autorité) en un mesh dynamique
				// propre -> éditer une sphère ne déforme pas les autres. Les vertices sont
				// édités en espace LOCAL ; l'ancre (transform monde de l'objet) sert au
				// rendu, au pick et aux marqueurs.
				NkMeshHandle editMesh;					 // clone dynamique du mesh édité
				NkVector<renderer::NkVertex3D> editRest; // vertices LOCAUX de repos (autorité CPU)
				NkVector<renderer::NkVertex3D> editLive; // rest + delta (re-upload pendant drag)
				NkVector<uint32> editIdx;				 // topologie (triangles)
				NkVector<uint32> editEdges;				 // arêtes UNIQUES (paires) pour la cage — bâti à l'entrée
				renderer::NkEditMesh editHE;			 // AUTORITÉ topologie (n-gon demi-arête)
				renderer::NkEditHistory editHistory;	 // undo/redo (mémento : snapshots de editHE)
				renderer::NkEditMesh editDragSnap;		 // pré-état capturé au DÉBUT d'un drag de sommets
				bool editDragSnapValid = false;
				renderer::NkMeshEditRecorder editRecorder; // journal des commandes (rejeu / modificateurs / IA)
				renderer::NkEditMesh editBase;			   // maillage de BASE (à l'entrée) pour le rejeu
				renderer::NkModifierStack editModifiers; // pile de modificateurs NON-DESTRUCTIFS (Mirror/Array/Subsurf)
				int32 editReplayStep = -1;				 // P : rejeu PAS-À-PAS (-1=off, 0=base, k=base+k commandes)
				bool editSavePending = false;			 // F5 : sauver la session (journal) sur disque
				bool editLoadPending = false;			 // F6 : charger une session + rejouer
				int32 editAddModPending = -1;			 // ajouter le modificateur de ce type
				// TYPE COURANT du menu « ajouter ». Il y a maintenant 17 modificateurs :
				// une touche par type serait ingerable, et Blender ne fait pas cela non
				// plus (il ouvre une liste). On cycle donc le type avec F8/F9 et on
				// l'ajoute avec F7 — F8/F9 gardent ainsi un role voisin de l'ancien.
				int32 editModTypePick = 0;
				bool editClearModPending = false; // F10 : vider la pile de modificateurs
				int32 editActiveMod = -1;		  // index du modificateur en cours de réglage
				// PARAMÈTRE courant du modificateur actif. Le réglage ne passe plus par un
				// `if (type == Mirror) … else if (type == Array) …` : il parcourt la TABLE
				// publiée par le modificateur. Ajouter un type de modificateur n'oblige donc
				// plus à revenir modifier la démo — et c'est la même table qu'un éditeur de
				// courbes utilisera pour proposer « quoi animer ».
				int32 editActiveParam = 0;
				int32 editModStackOp = 0; // 1=monter 2=descendre 3=activer/désactiver
										  // 4=dupliquer 5=retirer 6=appliquer
				bool editModParamCyclePending = false;
				int32 editModAdjustPending = 0;			  // [ / ] : ajuster (-1 / +1) le param principal
				bool editModCyclePending = false;		  // \ : changer de modificateur actif
				NkVector<renderer::NkEmId> editTriFace;	  // map triangle de rendu -> face n-gon (pick)
				NkVector<uint8> vertSel;				  // 1 = vertex sélectionné (taille = nb vertices)
				NkMat4f editAnchor = NkMat4f::Identity(); // transform monde de l'objet
				NkMat4f editAnchorInv = NkMat4f::Identity();
				// AABB LOCALE du mesh de RENDU édité (inclut le résultat des modificateurs).
				// Recalculée à chaque Demo3D_SyncFromHE ; transformée par editAnchor au moment
				// du draw call pour produire l'AABB MONDE attendue par NkRender3D::Submit.
				NkVec3f editLocalMin = {-1.f, -1.f, -1.f};
				NkVec3f editLocalMax = {1.f, 1.f, 1.f};
				int32 editObjIdx = -1;						 // objet en cours d'édition (index gizmo)
				NkVec3f editObjTint = {0.75f, 0.78f, 0.85f}; // matériau capturé de l'objet
				float32 editObjMetallic = 0.f;
				float32 editObjRoughness = 0.7f;
				int32 editSelMask = 1;	   // bits : 1=VERTEX 2=EDGE 4=FACE (touches 1/2/3 ; Shift+ = combiner)
				int32 editActiveVert = -1; // sommet ACTIF (dernier sélectionné) = rendu BLANC façon Blender
				// ── ÉLÉMENT ACTIF EN ARÊTE ET EN FACE ───────────────────────────────
				// Blender distingue TROIS états, pas deux : non sélectionné (noir),
				// sélectionné (orange) et ACTIF (blanc). L'actif n'est pas cosmétique :
				// c'est lui que visent « pivot = élément actif », les opérations « depuis
				// l'actif » et le futur Merge At Last. Le sommet actif existait déjà ;
				// l'arête et la face, non — en mode ARÊTE ou FACE on ne pouvait donc pas
				// savoir laquelle de plusieurs sélections servirait de référence.
				// L'arête est mémorisée par ses DEUX SOMMETS et non par un indice dans
				// `editEdges` : ce tableau est reconstruit à chaque changement de
				// topologie, un indice y deviendrait silencieusement faux.
				int32 editActiveEdgeA = -1, editActiveEdgeB = -1;
				int32 editActiveFace = -1;		  // identifiant de face n-gon (demi-arêtes)
				bool editXray = false;			  // Alt+Z : voir/sélectionner à travers (façon Blender)
				bool editMode = false;			  // TAB : bascule objet <-> édition
				bool editTogglePending = false;	  // TAB traité côté frame (accès meshSys)
				bool editWasDragging = false;	  // pour baker le delta en fin de drag
				bool editOverlayDirty = true;	  // reconstruire les buffers overlay (cage/points/faces)
				bool editExtrudePending = false;  // E : extrude région (traité côté frame)
				bool editDeletePending = false;	  // X : supprime faces (traité côté frame)
				bool editMergePending = false;	  // M : soude les vertices sélectionnés
				bool editMakeFacePending = false; // F : crée une face (n-gon) depuis la sélection
				bool editSubdivPending = false;	  // W : subdivise les faces sélectionnées
				bool editLoopCutPending = false;  // Ctrl+R : boucle d'arêtes (loop cut)
				int32 loopCuts = 1;				  // Ctrl+Shift+R : nb de boucles insérées (1..5)
				// ── BEVEL / CHANFREIN (façon Blender) ───────────────────────────
				// Ctrl+B = bevel d'ARÊTE · Ctrl+Shift+B = bevel de SOMMET.
				// Alt+B = cycle les SEGMENTS (1/2/3/4/6) · Alt+Shift+B = cycle la LARGEUR.
				// 0 = rien · 1 = bevel d'arête · 2 = bevel de sommet.
				int32 editBevelPending = 0;
				int32 bevelSegments = 1;   // 1 = chanfrein plat, N = arrondi
				float32 bevelOffset = 0.f; // 0 = AUTO (6 % de la diagonale de bbox)
				// ── INSET FACES (I) ─────────────────────────────────────────────
				// I = inset · Shift+I = bascule INDIVIDUEL / RÉGION · Alt+I = cycle la
				// profondeur (0 / creux / bossage), comme les propriétés d'outil Blender.
				bool editInsetPending = false;
				bool insetIndividual = true;
				float32 insetThickness = 0.f; // 0 = AUTO (8 % de la diagonale de bbox)
				float32 insetDepth = 0.f;
				// ── EDGE SPLIT / RIP (V) ────────────────────────────────────────
				// V = dé-soude les arêtes sélectionnées (déchirure). Shift+V = cycle
				// l'écartement (AUTO 1 % / 10 % / 25 % de la diagonale de bbox).
				bool editSplitPending = false;
				float32 splitGap = 0.f; // 0 = AUTO
				// ── SPIN / RÉVOLUTION (J) ───────────────────────────────────────
				// J = spin autour du CURSEUR 3D (comme Blender), axe vertical par défaut.
				// Shift+J = cycle les pas (6/12/24/32) · Alt+J = cycle l'angle (360/180/90).
				// ── DISSOLVE (Ctrl+X) ───────────────────────────────────────────
				// Contextuel comme Blender : dissout des SOMMETS / ARÊTES / FACES selon le
				// mode de sélection actif (1/2/3). 0 = rien, sinon 1 + mode (1..3).
				int32 editDissolvePending = 0;
				bool editSpinPending = false;
				int32 spinSteps = 12;
				float32 spinAngleDeg = 360.f;
				int32 spinAxis = 1; // 0=X 1=Y 2=Z
				bool spinDuplicate = false;
				// ── OUTILS DE SÉLECTION façon Blender ────────────────────────────
				// selTool : 0=aucun · 1=RECTANGLE (armé par B) · 2=LASSO (Ctrl+glisser) ·
				// 3=CERCLE (C, modal : on « peint » en maintenant le clic).
				int32 selTool = 0;
				bool selDragging = false; // tracé en cours
				// Front montant du clic gauche en MODE OBJET. Le mode édition a son propre
				// détecteur ; en mode objet il n'y en avait pas, faute d'outil qui en ait eu
				// besoin jusqu'ici (le gizmo gère son clic lui-même).
				bool prevLeftDownObj = false;
				float32 selX0 = 0.f, selY0 = 0.f; // origine du tracé (pixels écran)
				float32 selX1 = 0.f, selY1 = 0.f; // point courant
				NkVector<NkVec2f> selLasso;		  // contour libre (lasso)
				float32 selCircleR = 40.f;		  // rayon du cercle (pixels)
				int32 selMode = 0;				  // 0=remplacer · 1=ajouter (Shift) · 2=retirer (Ctrl)
				float32 lastWheel = 0.f;		  // molette de la frame (rayon du cercle)
				bool editUndoPending = false;	  // Ctrl+Z : annuler (traité côté frame)
				bool editRedoPending = false;	  // Ctrl+Shift+Z / Ctrl+Y : rétablir
				bool editReplayPending = false;	  // P : rejoue le journal depuis la base
				// Couteau/bisect (K) : trace une ligne (2 clics) -> plan de coupe.
				bool knifeArmed = false;
				bool knifeHasP0 = false;
				NkVec2f knifeP0 = {0.f, 0.f};
				bool editBisectPending = false; // couteau : plan prêt -> couper (côté frame)
				NkVec3f bisectPt = {0.f, 0.f, 0.f}, bisectN = {0.f, 1.f, 0.f};
				// Propriétés des outils (façon Blender) — réglées par Shift+touche, affichées au HUD.
				int32 subdivCuts = 1;			// nb d'itérations de subdivision (Shift+W)
				bool extrudeIndividual = false; // Extrude : région (0) vs faces individuelles (1) (Shift+E)
				int32 mergeMode = 0;			// 0=CENTER 1=FIRST 2=LAST (Shift+M)
				// ── OPERATIONS MODALES INTERACTIVES (façon Blender) ──────────────────
				// CADRE GENERIQUE, un seul mecanisme pour TOUTES les operations : on lance l'op,
				// on la PREVISUALISE en temps reel en bougeant la souris/la molette, puis clic
				// gauche = confirmer / Echap ou clic droit = annuler (retour a l'etat initial).
				// Principe : `modalSnap` est l'etat AVANT l'operation ; a chaque changement de
				// parametre on RESTAURE ce snapshot et on ré-applique l'op avec les parametres
				// courants -> l'apercu est toujours exact, jamais cumulatif. La confirmation
				// repart du meme snapshot et passe par Demo3D_ApplyCmd -> UN SEUL commit d'undo
				// et UNE SEULE entree de journal pour toute l'operation.
				//   modalOp : 0=aucune · 1=BEVEL ARETE · 2=BEVEL SOMMET · 3=INSET · 4=LOOP CUT ·
				//             5=SPIN · 6=EXTRUDE
				int32 modalOp = 0;
				int32 modalStartPending = 0;			// demande de lancement (callback clavier -> frame)
				bool modalCancelPending = false;		// Echap / clic droit
				renderer::NkEditMesh modalSnap;			// etat AVANT l'operation (source de tout apercu)
				NkVector<uint8> modalSelSnap;			// selection AVANT l'operation
				float32 modalVal = 0.f;					// parametre CONTINU pilote a la SOURIS
				float32 modalBase = 0.f;				// valeur au moment du lancement (ancre du drag)
				int32 modalSeg = 1;						// parametre ENTIER pilote a la MOLETTE
				float32 modalStartX = 0.f;				// position souris au lancement (pixels)
				float32 modalScale = 0.01f;				// conversion pixels -> unites du parametre
				bool modalDirty = true;					// les parametres ont change -> re-appliquer
				int32 modalLoopA = -1, modalLoopB = -1; // LOOP CUT : arete survolee (apercu de l'anneau)
				NkVector<uint32> modalSnapEdges;		// aretes UNIQUES du snapshot (survol du loop cut)
				// TO SPHERE : centre (espace MAILLAGE) fige au lancement = pivot courant.
				NkVec3f modalCenterLocal = {0.f, 0.f, 0.f};
				int32 modalFrames = 0;		  // frames ecoulees depuis le lancement
				bool modalEnvConfirm = false; // NK_MODAL_CONFIRM=1 : confirme automatiquement
				// Pilote headless : NK_MODAL_OP / NK_MODAL_VAL / NK_MODAL_SEG forcent les
				// parametres au lancement (les ops modales n'ont pas de souris en capture).
				bool modalEnvHasVal = false, modalEnvHasSeg = false;
				float32 modalEnvVal = 0.f;
				int32 modalEnvSeg = 1;
				// ── CURSEUR VIRTUEL DE L'OP MODALE ──────────────────────────────────
				// Tant que l'op tourne, la souris lui est EXCLUSIVE (cf. le verrou unique dans
				// Demo3D_Frame) : on integre nous-memes ses deltas dans un curseur VIRTUEL.
				// Avantage decisif : le meme curseur accepte des deltas SYNTHETIQUES injectes
				// par NK_MODAL_DRAG -> le geste souris devient verifiable en headless.
				float32 modalCurX = 0.f, modalCurY = 0.f;
				// Dernier etat REELLEMENT applique a l'apercu : tant qu'il n'a pas bouge, on ne
				// reconstruit RIEN (le critere est la VALEUR, pas « la souris a bouge »).
				float32 modalAppliedVal = 0.f;
				int32 modalAppliedSeg = 0;
				int32 modalAppliedLoopA = -2, modalAppliedLoopB = -2;
				bool modalHasApplied = false;
				uint32 modalSnapVerts = 0, modalSnapFaces = 0; // compteurs AVANT l'op (preuve d'annulation)
				// Injection d'evenements souris synthetiques (headless) :
				//   NK_MODAL_DRAG="dx,dy" · NK_MODAL_DRAG_FRAMES=<n> · NK_MODAL_WHEEL=<crans>
				//   NK_MODAL_CANCEL=1
				bool modalInjDrag = false;
				float32 modalInjDX = 0.f, modalInjDY = 0.f;
				int32 modalInjFrames = 8;
				int32 modalInjWheel = 0;
				bool modalInjWheelDone = false;
				bool modalInjCancel = false;
				// Mesures (NK_MODAL_PERF=1) : cout des apercus, chemin COMPLET vs POSITIONS.
				bool modalPerf = false;
				bool modalForceFull = false; // NK_MODAL_FORCEFULL=1 : desactive le chemin allege
				int32 modalPvFull = 0, modalPvPos = 0;
				float64 modalPvFullMs = 0.0, modalPvPosMs = 0.0;
				renderer::NkGizmo3D editGizmo; // 1 seule cible = PIVOT courant de la sélection
				// ── OMBRAGE FLAT / SMOOTH (façon Blender « Shade Flat / Shade Smooth ») ──
				// Shift+F = FLAT · Shift+S = SMOOTH. S'applique aux FACES SÉLECTIONNÉES si
				// la sélection en contient (mixte autorisé, comme Blender), sinon à TOUT le
				// maillage. 0 = rien à faire, 1 = passer en SMOOTH, 2 = passer en FLAT.
				int32 editShadePending = 0;
				// Dernier ombrage posé sur l'OBJET ENTIER (aucune face sélectionnée) : les
				// opérations qui RECONSTRUISENT la topologie (subdivide, loop cut, bisect…)
				// repartent de faces neuves (donc FLAT) — on ré-applique alors cet état pour
				// qu'un objet déclaré « smooth » le reste après une subdivision.
				bool editShadeSmoothAll = false;
				// ── CURSEUR 3D (façon Blender) ──────────────────────────────────────
				// Position MONDE, pivot possible (PIVOT_CURSOR), dessiné en permanence.
				// Placement : Shift + clic DROIT (raycast sous le curseur souris).
				NkVec3f cursor3D = {0.f, 0.f, 0.f};
				// Lumieres soumises cette frame (copie) : sert a dessiner leurs widgets
				// APRES le rendu de scene, et a les rendre selectionnables plus tard.
				NkVector<NkLightDesc> frameLights;
				int32 lightSel = -1; // index de lumiere selectionnee (-1 = aucune)
				bool showLightGizmos = true;
				// GIZMO DEDIE AUX LUMIERES — un second NkGizmo3D plutot qu'un partage
				// avec celui des objets : les deux ensembles n'ont ni les memes indices,
				// ni les memes manipulations autorisees, et un clic doit trancher entre
				// « j'attrape une lumiere » et « j'attrape un objet ». Deux instances
				// rendent cette arbitration explicite au lieu de la cacher dans un
				// espace d'indices partage.
				renderer::NkGizmo3D lightGizmo;
				// `lights[]` reste la BASE, jamais ecrite par le gizmo ; l'effet du
				// gizmo est recompose a chaque frame par Demo3D_LightEffective. C'est
				// exactement le contrat des objets (base figee + Apply), et c'est ce qui
				// evite la derive : accumuler dans la base ferait grossir les erreurs
				// d'arrondi a chaque frame de drag.
				bool lightDragPrev = false;
				bool cursorPlacePending = false; // Shift+clic droit -> replacer le curseur 3D
				float32 cursorPX = 0.f, cursorPY = 0.f;
				// PILOTE HEADLESS : force l'application de la transform de groupe en Edit Mode
				// SANS souris (NK_EDIT_SCALE) -> capture de la différence entre pivots.
				bool editForceXform = false;
				// Le mesh GPU d'affichage est-il aligné 1:1 sur editRest/editLive ? (faux dès
				// qu'un modificateur tourne ou que l'ombrage FLAT a dédoublé des coins.)
				bool editDisplay1to1 = true;
				// Nombre de sommets du mesh GPU d'AFFICHAGE tel qu'il a ete CREE (dernier
				// Demo3D_SyncFromHE complet). Le chemin allege « positions seules » n'est
				// legitime que si la nouvelle triangulation d'affichage a EXACTEMENT ce
				// nombre de sommets -> meme topologie, seuls les sommets ont bouge.
				uint32 editDisplayVC = 0;
				NkVector<renderer::NkVertex3D> editDispScratch; // tampon reutilise (zero alloc/frame)
				NkVector<uint32> editDispScratchIdx;
				NkVector<renderer::NkEmId> editDispScratchTF;
		};

		// Transform de BASE (repos, sans animation) d'un objet de la démo par son index
		// gizmo — MÊME disposition que la boucle de soumission. Sert d'ancre à l'Edit Mode.
		static NkMat4f Demo3D_ObjBase(int32 idx) {
			if (idx >= 0 && idx < 16) {
				int32 row = idx / 4, col = idx % 4;
				return NkMat4f::Translate({(col - 1.5f) * 1.2f, 0.5f, (row - 1.5f) * 1.2f}) *
					   NkMat4f::Scale({0.45f, 0.45f, 0.45f});
			}
			if (idx == 16)
				return NkMat4f::Translate({0.f, 0.5f, 0.f}) * NkMat4f::Scale({0.6f, 0.6f, 0.6f}); // cube central (figé)
			if (idx == 17)
				return NkMat4f::Translate({-4.f, 1.f, -2.f}) * NkMat4f::Scale({0.3f, 2.f, 0.3f}); // colonne 0
			if (idx == 18)
				return NkMat4f::Translate({1.f, 1.f, 4.f}) * NkMat4f::Scale({0.3f, 2.f, 0.3f}); // colonne 1
			if (idx >= 19 && idx < 83) {
				int32 g = idx - 19, gz = g / 8, gx = g % 8;
				return NkMat4f::Translate({(gx - 3.5f) * 0.55f, 1.6f, (gz - 3.5f) * 0.55f - 4.5f}) *
					   NkMat4f::Scale({0.18f, 0.18f, 0.18f});
			}
			// Décor devenu sélectionnable — MÊMES transforms que les draw calls.
			if (idx == Demo3DState::kIdxFloor)
				return NkMat4f::Scale({40.f, 1.f, 40.f}); // sol 80x80
			if (idx == Demo3DState::kIdxFoliage)
				return NkMat4f::Translate({4.f, 1.6f, -1.f}) * NkMat4f::RotationY(NkAngle::FromRad(0.6f)) *
					   NkMat4f::Scale({1.6f, 1.2f, 0.03f}); // panneau alpha-testé
			if (idx == Demo3DState::kIdxGIWall) {
				const NkVec3f c{(Demo3DState::kGIWallMin[0] + Demo3DState::kGIWallMax[0]) * 0.5f,
								(Demo3DState::kGIWallMin[1] + Demo3DState::kGIWallMax[1]) * 0.5f,
								(Demo3DState::kGIWallMin[2] + Demo3DState::kGIWallMax[2]) * 0.5f};
				return NkMat4f::Translate(c) *
					   NkMat4f::Scale({Demo3DState::kGIWallMax[0] - Demo3DState::kGIWallMin[0],
									   Demo3DState::kGIWallMax[1] - Demo3DState::kGIWallMin[1],
									   Demo3DState::kGIWallMax[2] - Demo3DState::kGIWallMin[2]});
			}
			return NkMat4f::Identity();
		}

		// Matériau (tint/metallic/roughness) d'un objet de la démo par son index — MÊMES
		// valeurs que la boucle de soumission. Sert à rendre le mesh ÉDITÉ avec le matériau
		// d'origine de l'objet (en RENDERED : couleur PBR de l'objet, pas un gris fixe).
		static void Demo3D_ObjMaterial(int32 idx, NkVec3f &tint, float32 &metallic, float32 &roughness) {
			if (idx >= 0 && idx < 16) {
				int32 row = idx / 4, col = idx % 4;
				tint = {(float32)col / 3.f, (float32)row / 3.f, 0.7f};
				metallic = (float32)col / 3.f;
				roughness = 0.05f + (float32)row / 3.f * 0.95f;
				return;
			}
			if (idx == 16) {
				tint = {1.f, 0.8f, 0.3f};
				metallic = 1.f;
				roughness = 0.15f;
				return;
			} // cube or
			if (idx == 17 || idx == 18) {
				tint = {0.7f, 0.7f, 0.7f};
				metallic = 0.f;
				roughness = 0.6f;
				return;
			}
			if (idx >= 19 && idx < 83) {
				int32 g = idx - 19, gz = g / 8, gx = g % 8;
				tint = {(float32)gx / 7.f, 0.6f, (float32)gz / 7.f};
				metallic = 0.f;
				roughness = 0.6f;
				return;
			}
			if (idx == Demo3DState::kIdxFloor) {
				tint = {0.12f, 0.12f, 0.13f};
				metallic = 0.f;
				roughness = 0.92f;
				return;
			}
			if (idx == Demo3DState::kIdxGIWall) {
				tint = {0.9f, 0.05f, 0.05f};
				metallic = 0.f;
				roughness = 0.85f;
				return;
			}
			tint = {0.75f, 0.78f, 0.85f};
			metallic = 0.f;
			roughness = 0.7f;
		}

		// ── ARETES N-GON D'UNE PRIMITIVE (cache local, calcule UNE fois) ─────────────
		// Reconstruit l'autorite demi-arete depuis les donnees CPU du mesh, QUADIFIE (ce
		// qui fusionne les paires de triangles en quads et fait disparaitre la diagonale),
		// puis extrait les aretes UNIQUES en espace LOCAL. Ces aretes servent ensuite a
		// TOUTES les instances de la primitive (une seule construction pour 16 spheres).
		static void Demo3D_NgonEdgesOf(renderer::NkMeshSystem *ms, NkMeshHandle h, NkVector<NkVec3f> &out) {
			out.Clear();
			if (!ms || !h.IsValid() || !ms->HasCPUData(h))
				return;
			const uint32 vc = ms->GetVertexCount(h), ic = ms->GetIndexCount(h);
			const auto *sv = (const renderer::NkVertex3D *)ms->GetVertices(h);
			const uint32 *si = ms->GetIndices(h);
			if (!sv || !si || vc == 0 || ic == 0)
				return;
			renderer::NkEditMesh em;
			em.BuildFromIndexed(sv, vc, si, ic, /*quadify*/ true);
			NkVector<uint32> eu;
			em.GetUniqueEdges(eu);
			out.Reserve((uint32)eu.Size());
			for (uint32 k = 0; k + 1 < (uint32)eu.Size(); k += 2) {
				out.PushBack(em.verts[eu[k]].pos);
				out.PushBack(em.verts[eu[k + 1]].pos);
			}
		}

		// Aretes n-gon EXACTES d'une structure demi-arete (aucune heuristique) : c'est la
		// topologie d'edition elle-meme, donc une face a N cotes donne N aretes, jamais la
		// diagonale de sa triangulation.
		static void Demo3D_NgonEdgesOfHE(const renderer::NkEditMesh &em, NkVector<NkVec3f> &out) {
			out.Clear();
			NkVector<uint32> eu;
			const_cast<renderer::NkEditMesh &>(em).GetUniqueEdges(eu);
			out.Reserve((uint32)eu.Size());
			for (uint32 k = 0; k + 1 < (uint32)eu.Size(); k += 2) {
				out.PushBack(em.verts[eu[k]].pos);
				out.PushBack(em.verts[eu[k + 1]].pos);
			}
		}

		// Aretes locales a utiliser pour un objet : son maillage EDITE s'il en a un,
		// sinon le cache partage de sa primitive (sphere pour 0..15, cube ailleurs).
		// PRIORITE ABSOLUE a la topologie demi-arete conservee (objHE) : c'est la seule
		// source qui connait les VRAIES faces n-gon. Le repli BuildFromIndexed+quadify ne
		// sert plus qu'aux primitives partagees (qui, elles, sont bien des quads plans).
		static const NkVector<NkVec3f> *Demo3D_WireSrc(Demo3DState *st, renderer::NkMeshSystem *ms, int32 i) {
			if (st->objMesh[i].IsValid()) {
				if (st->wireCustom[i].Empty()) {
					if (st->objHasHE[i]) {
						Demo3D_NgonEdgesOfHE(st->objHE[i], st->wireCustom[i]);
						// DIAGNOSTIC (NK_WIRE_DIAG=1) : montre noir sur blanc l'ecart entre la
						// VRAIE topologie n-gon et ce que l'ancienne re-derivation par
						// triangles+quadify retrouvait. Chaque arete en trop est une diagonale
						// de triangulation qui apparaissait a l'ecran en fil de fer.
						if (st->wireDiag) {
							NkVector<NkVec3f> guess;
							Demo3D_NgonEdgesOf(ms, st->objMesh[i], guess);
							logger.Info("[WireDiag] objet #{0} : {1} aretes n-gon EXACTES (topologie demi-arete) "
										"vs {2} aretes re-devinees (triangles + quadify) -> {3} diagonale(s) "
										"parasite(s) evitee(s)\n",
										i, (int32)(st->wireCustom[i].Size() / 2), (int32)(guess.Size() / 2),
										(int32)((guess.Size() - st->wireCustom[i].Size()) / 2));
						}
					} else
						Demo3D_NgonEdgesOf(ms, st->objMesh[i], st->wireCustom[i]);
				}
				return &st->wireCustom[i];
			}
			return (i < 16) ? &st->wireSphere : &st->wireCube;
		}

		// ── Couleur du fil de fer (mode d'affichage WIREFRAME), PARAMÉTRABLE ──────
		// Défaut calé sur Blender : en mode objet, le fil de fer y est un gris
		// SOMBRE, pas un blanc cassé. L'ancienne valeur {0.82,0.85,0.92} faisait
		// saturer les maillages denses (une sphère = ~2000 arêtes) en une masse
		// blanche illisible.
		// Réglable sans recompiler :
		//   NK_WIRE_COLOR="r,g,b"  composantes 0..1 (ex. "0.05,0.05,0.06" = quasi noir)
		//   NK_WIRE_ALPHA=<a>      opacité 0..1 (défaut 1)
		static NkVec4f gWireColor = {-1.f, 0.f, 0.f, 1.f}; // x<0 => pas encore résolu

		static const NkVec4f &Demo3D_WireColor() {
			if (gWireColor.x >= 0.f)
				return gWireColor;
			gWireColor = {0.28f, 0.29f, 0.33f, 1.f}; // gris sombre façon Blender
			if (const char *c = getenv("NK_WIRE_COLOR")) {
				float32 rgb[3] = {gWireColor.x, gWireColor.y, gWireColor.z};
				int32 k = 0;
				const char *p = c;
				while (k < 3 && *p) {
					rgb[k++] = (float32)atof(p);
					while (*p && *p != ',')
						p++;
					if (*p == ',')
						p++;
				}
				gWireColor.x = rgb[0];
				gWireColor.y = rgb[1];
				gWireColor.z = rgb[2];
			}
			if (const char *a = getenv("NK_WIRE_ALPHA"))
				gWireColor.w = (float32)atof(a);
			return gWireColor;
		}

		// Remplit la tranche d'un objet dans le batch MONDE (7 float par vertex).
		static void Demo3D_WireFillSlice(Demo3DState *st, int32 i, const NkVector<NkVec3f> *src) {
			const NkVec4f col = Demo3D_WireColor();
			const NkMat4f &X = st->objXform[i];
			float32 *dst = st->wireVerts.Data() + (uint64)st->wireOff[i] * 7;
			const uint32 n = st->wireCnt[i];
			for (uint32 k = 0; k < n; k++) {
				const NkVec3f w = X * (*src)[k];
				dst[k * 7 + 0] = w.x;
				dst[k * 7 + 1] = w.y;
				dst[k * 7 + 2] = w.z;
				dst[k * 7 + 3] = col.x;
				dst[k * 7 + 4] = col.y;
				dst[k * 7 + 5] = col.z;
				dst[k * 7 + 6] = col.w;
			}
		}

		// Synchronise le batch d'aretes n-gon avec la scene. Reconstruction COMPLETE
		// seulement quand la topologie change (un objet adopte un maillage edite, ou on
		// entre/sort d'edition) ; sinon on ne reecrit que les tranches des objets qui ont
		// REELLEMENT bouge (ici le seul cube central anime).
		static void Demo3D_SyncWireBatch(Demo3DState *st, renderer::NkRender3D *r3d, renderer::NkMeshSystem *ms) {
			int32 stamp = (st->editMode ? st->editObjIdx : -1) * 131 + 17;
			for (int32 i = 0; i < Demo3DState::kNumObj; i++)
				if (st->objMesh[i].IsValid())
					stamp += (i + 1) * 7;
			if (stamp != st->wireStamp) {
				st->wireStamp = stamp;
				st->wireDirty = true;
				for (int32 i = 0; i < Demo3DState::kNumObj; i++)
					if (!st->objMesh[i].IsValid())
						st->wireCustom[i].Clear();
			}
			if (st->wireSphere.Empty())
				Demo3D_NgonEdgesOf(ms, st->meshSphere, st->wireSphere);
			if (st->wireCube.Empty())
				Demo3D_NgonEdgesOf(ms, st->meshCube, st->wireCube);
			if (st->wireDirty) {
				uint32 off = 0;
				for (int32 i = 0; i < Demo3DState::kNumObj; i++) {
					st->wireOff[i] = off;
					st->wireCnt[i] = 0;
					if (st->editMode && st->editObjIdx == i)
						continue; // objet en edition : sa cage n-gon est deja dessinee par l'overlay
					const NkVector<NkVec3f> *src = Demo3D_WireSrc(st, ms, i);
					st->wireCnt[i] = (uint32)src->Size();
					off += st->wireCnt[i];
				}
				st->wireTotalV = off;
				st->wireVerts.Resize(off * 7);
				for (int32 i = 0; i < Demo3DState::kNumObj; i++) {
					if (!st->wireCnt[i])
						continue;
					Demo3D_WireFillSlice(st, i, Demo3D_WireSrc(st, ms, i));
					st->wireXform[i] = st->objXform[i];
				}
				r3d->SetNgonWireLines(st->wireVerts.Data(), off);
				st->wireDirty = false;
				logger.Info("[Demo3D] Wireframe n-gon : batch de {0} aretes ({1} vertices) pour {2} objets\n", off / 2,
							off, (int32)Demo3DState::kNumObj);
				return;
			}
			for (int32 i = 0; i < Demo3DState::kNumObj; i++) {
				if (!st->wireCnt[i] || st->wireXform[i] == st->objXform[i])
					continue;
				Demo3D_WireFillSlice(st, i, Demo3D_WireSrc(st, ms, i));
				st->wireXform[i] = st->objXform[i];
				r3d->UpdateNgonWireLines(st->wireVerts.Data() + (uint64)st->wireOff[i] * 7, st->wireOff[i],
										 st->wireCnt[i]);
			}
		}

		// ── Outils d'édition de topologie (Phase C) ──────────────────────────────────
		// Recalcule les normales par vertex = moyenne (pondérée par l'aire) des normales
		// de face. À appeler après toute déformation / changement de topologie.
		// ── Édition sur structure HALF-EDGE / n-gon (AUTORITÉ = editHE) ───────────────
		// Régénère le mesh de RENDU (triangulation de editHE) + cage + map tri->face n-gon,
		// et recrée le mesh GPU dynamique.
		static void Demo3D_SyncFromHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			// OMBRAGE : les commandes qui RECONSTRUISENT la topologie (subdivide, loop cut,
			// bisect…) recréent des faces neuves, donc FLAT par défaut. Si l'objet avait été
			// déclaré SMOOTH dans son ensemble, on ré-applique cet état ici -> un objet lissé
			// le reste après une subdivision (comportement attendu façon Blender).
			// (Un ombrage MIXTE posé face par face n'est PAS reconstitué après une op de
			// topologie : limite assumée — le flag vit sur la face, pas sur une couche
			// persistante indexée autrement.)
			if (st->editShadeSmoothAll && !st->editHE.AnyFaceSmooth())
				st->editHE.SetShadeSmooth(true, false);
			// BASE (editHE) -> pick + cage + overlay + sélection : on édite TOUJOURS la base,
			// même quand des modificateurs sont affichés (façon cage Blender : la cage = la base).
			st->editHE.Triangulate(st->editRest, st->editIdx, st->editTriFace);
			st->editLive = st->editRest;
			st->editActiveVert = -1; // la topologie a pu changer -> l'index actif n'est plus fiable
			st->editActiveEdgeA = st->editActiveEdgeB = -1;
			st->editActiveFace = -1;
			st->editHE.GetUniqueEdges(st->editEdges);
			if ((uint32)st->vertSel.Size() != st->editHE.VertCount())
				st->vertSel.Resize(st->editHE.VertCount());
			// AFFICHAGE SOLIDE = base, OU résultat des modificateurs (non-destructif : editHE
			// n'est jamais modifiée ; on triangule le résultat juste pour le mesh GPU affiché).
			// La triangulation d'AFFICHAGE est OMBRAGE-CONSCIENTE (TriangulateShaded) : les
			// coins des faces FLAT qui se disputent un sommet partagé y sont dédoublés, sans
			// quoi une sphère (dont les sommets sont partagés entre faces) ne pourrait JAMAIS
			// paraître facettée. La cage / le pick / la sélection, eux, restent sur la
			// triangulation 1:1 ci-dessus.
			renderer::NkEditMesh evalMesh;
			NkVector<renderer::NkVertex3D> evV;
			NkVector<uint32> evI;
			NkVector<renderer::NkEmId> evTF;
			if (!st->editModifiers.Empty()) {
				st->editModifiers.Evaluate(st->editHE, evalMesh);
				evalMesh.TriangulateShaded(evV, evI, evTF);
			} else {
				st->editHE.TriangulateShaded(evV, evI, evTF);
			}
			const renderer::NkVertex3D *dvData = evV.Data();
			uint32 dvCount = (uint32)evV.Size();
			const uint32 *diData = evI.Data();
			uint32 diCount = (uint32)evI.Size();
			// Le mesh d'affichage est-il encore aligné 1:1 sur la cage éditable ? Si oui, le
			// drag peut pousser directement editLive dans le VBO (chemin rapide) ; sinon
			// (modificateurs, ou coins dédoublés par l'ombrage FLAT) le solide n'est recalculé
			// qu'en FIN de drag — la cage, elle, suit toujours en temps réel.
			st->editDisplay1to1 = st->editModifiers.Empty() && (dvCount == (uint32)st->editRest.Size());
			st->editDisplayVC = dvCount; // reference du chemin allege « positions seules »
			// AABB LOCALE des vertices RÉELLEMENT affichés (base OU sortie des modificateurs).
			// Indispensable : NkRender3D::Submit fait son frustum culling sur dc.aabb, qui doit
			// être en espace MONDE -> on garde ici la boîte LOCALE et on la transforme par
			// l'ancre au moment du draw call.
			{
				NkVec3f mn{1e30f, 1e30f, 1e30f}, mx{-1e30f, -1e30f, -1e30f};
				for (uint32 i = 0; i < dvCount; i++) {
					const NkVec3f &p = dvData[i].pos;
					mn.x = NkMin(mn.x, p.x);
					mn.y = NkMin(mn.y, p.y);
					mn.z = NkMin(mn.z, p.z);
					mx.x = NkMax(mx.x, p.x);
					mx.y = NkMax(mx.y, p.y);
					mx.z = NkMax(mx.z, p.z);
				}
				if (dvCount == 0) {
					mn = {-1.f, -1.f, -1.f};
					mx = {1.f, 1.f, 1.f};
				}
				st->editLocalMin = mn;
				st->editLocalMax = mx;
			}
			if (st->editMesh.IsValid())
				ms->Release(st->editMesh);
			renderer::NkMeshDesc d =
				renderer::NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), dvData, dvCount, diData, diCount);
			d.dynamic = true;
			d.debugName = "Demo3D_EditMesh";
			st->editMesh = ms->Create(d);
			st->editOverlayDirty = true;
			// ── BATCH D'ARETES N-GON : PERIME DES QUE LA TOPOLOGIE CHANGE ──────────────
			// Le batch met en cache les aretes PAR OBJET. Un maillage edite a l'execution
			// (F, extrude, bevel, loop cut…) change de topologie : le cache doit tomber,
			// sinon le fil de fer affiche l'ancienne topologie (ou, apres persistance dans
			// l'objet, une topologie re-devinee depuis les triangles -> diagonales).
			// (Pas de `wireDirty = true` ici : tant qu'on EDITE, l'objet est EXCLU du batch —
			// sa cage n-gon est dessinee par l'overlay d'edition, deja reconstruit. Forcer
			// une reconstruction complete du batch a chaque apercu modal couterait cher pour
			// rien. La reconstruction est declenchee a la SORTIE d'edition, ou l'objet
			// reintegre le batch avec sa topologie n-gon reelle.)
			if (st->editObjIdx >= 0 && st->editObjIdx < Demo3DState::kNumObj)
				st->wireCustom[st->editObjIdx].Clear();
			// DIAGNOSTIC : etat topologique APRES chaque operation (le seul moment ou l'on
			// peut voir si une face n-gon a bien ete creee, ou si elle a ete triangulee).
			if (st->wireDiag) {
				uint32 nTri = 0, nQuad = 0, nNgon = 0;
				for (uint32 f = 0; f < (uint32)st->editHE.faces.Size(); f++) {
					if (!st->editHE.faces[f].alive)
						continue;
					const uint32 sz = st->editHE.FaceSize(f);
					if (sz == 3)
						nTri++;
					else if (sz == 4)
						nQuad++;
					else if (sz > 4)
						nNgon++;
				}
				logger.Info("[WireDiag] editHE apres sync : {0} tri / {1} quad / {2} n-gon | {3} aretes uniques "
							"(cage/fil de fer) | {4} triangles de rendu\n",
							nTri, nQuad, nNgon, (uint32)(st->editEdges.Size() / 2), (uint32)(st->editIdx.Size() / 3));
			}
		}

		// ── RE-SYNCHRO ALLÉGÉE : « LES SOMMETS ONT BOUGÉ, PAS LA TOPOLOGIE » ────────
		// Demo3D_SyncFromHE reconstruit TOUT et, surtout, DÉTRUIT puis RECRÉE le mesh GPU
		// (Release + Create) à chaque appel. Sur un aperçu modal, c'est une allocation
		// GPU PAR FRAME. Or les opérations purement GÉOMÉTRIQUES (To Sphere,
		// Shrink/Fatten, SLIDE de loop cut à nombre de coupes constant) laissent la
		// topologie INTACTE : mêmes faces, mêmes arêtes, même triangulation. On garde
		// alors le mesh GPU et on ne ré-uploade que les SOMMETS (UpdateVertices).
		// Économies : pas de Release/Create GPU, pas de GetUniqueEdges, pas de
		// redimensionnement de la sélection.
		// Retourne false si l'hypothèse ne tient pas (le nombre de sommets d'affichage a
		// changé) -> l'appelant doit repasser par le chemin complet.
		static bool Demo3D_SyncPosOnlyFromHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			if (!ms || !st->editMesh.IsValid() || st->editDisplayVC == 0)
				return false;
			if (st->editHE.VertCount() != (uint32)st->editRest.Size())
				return false; // la topologie a change -> chemin complet
			if (!st->editModifiers.Empty())
				return false; // avec modificateurs, la sortie n'est pas garantie stable
			// Cage / pick / overlay : la triangulation 1:1 est reconstruite (CPU pur, aucune
			// allocation GPU) — le contrat outV[i] == verts[i] garantit les mêmes tailles.
			st->editHE.Triangulate(st->editRest, st->editIdx, st->editTriFace);
			st->editLive = st->editRest;
			// Mesh d'AFFICHAGE : même triangulation ombrage-consciente, dans un tampon
			// réutilisé (aucune allocation par frame une fois chaud).
			st->editHE.TriangulateShaded(st->editDispScratch, st->editDispScratchIdx, st->editDispScratchTF);
			const uint32 dvCount = (uint32)st->editDispScratch.Size();
			if (dvCount != st->editDisplayVC)
				return false; // pas la même topologie d'affichage -> chemin complet
			ms->UpdateVertices(st->editMesh, st->editDispScratch.Data(), dvCount);
			st->editOverlayDirty = true;
			// Topologie identique, mais les SOMMETS ont bougé : le cache d'arêtes n-gon de
			// l'objet édité devient périmé (il sera recalculé à la sortie d'édition, seul
			// moment où l'objet réintègre le batch).
			if (st->editObjIdx >= 0 && st->editObjIdx < Demo3DState::kNumObj)
				st->wireCustom[st->editObjIdx].Clear();
			return true;
		}

		// Face n-gon d'un triangle de rendu — map EXACTE (produite par Triangulate).
		static renderer::NkEmId Demo3D_FaceOfTri(Demo3DState *st, uint32 triIdx) {
			return (triIdx < (uint32)st->editTriFace.Size()) ? st->editTriFace[triIdx] : renderer::NK_EM_INVALID;
		}

		// ── OCCLUSION REELLE (point unique, partagé par le PICK et le SURVOL) ───────
		// Le point MONDE `w` est-il caché par une face du maillage édité ? Lance un rayon
		// caméra -> point et cherche un triangle strictement DEVANT.
		//   • `skipA` / `skipB` : indices de sommets à IGNORER (les triangles qui touchent le
		//     candidat lui-même) — sans quoi un sommet de SILHOUETTE serait occulté par sa
		//     propre face et deviendrait incliquable. Passer -1/-1 quand le point n'est pas
		//     un sommet (milieu d'arête survolée) : la tolérance relative suffit alors.
		//   • Tolérance RELATIVE à la distance : les copies COINCIDENTES du même coin (les
		//     primitives dupliquent leurs sommets par face) touchent le candidat à tt ≈ dist
		//     et ne doivent pas compter comme occultantes.
		//   • X-ray ON : rien n'occulte (on voit et on sélectionne à travers, façon Blender).
		static bool Demo3D_PointOccluded(const Demo3DState *st, const NkVec3f &camPos, const NkVec3f &w, int32 skipA,
										 int32 skipB) {
			if (st->editXray)
				return false;
			NkVec3f dv = w - camPos;
			const float32 dist = dv.Len();
			if (dist < 1e-5f)
				return false;
			dv = dv * (1.f / dist);
			const float32 eps = NkMax(1e-4f, 3e-3f * dist);
			const uint32 rc = (uint32)st->editRest.Size();
			for (uint32 t = 0; t + 2 < (uint32)st->editIdx.Size(); t += 3) {
				const int32 i0 = (int32)st->editIdx[t], i1 = (int32)st->editIdx[t + 1], i2 = (int32)st->editIdx[t + 2];
				if (i0 == skipA || i1 == skipA || i2 == skipA || i0 == skipB || i1 == skipB || i2 == skipB)
					continue;
				if ((uint32)i0 >= rc || (uint32)i1 >= rc || (uint32)i2 >= rc)
					continue;
				const NkVec3f v0 = st->editAnchor * st->editRest[i0].pos;
				const NkVec3f v1 = st->editAnchor * st->editRest[i1].pos;
				const NkVec3f v2 = st->editAnchor * st->editRest[i2].pos;
				NkVec3f e1 = v1 - v0, e2 = v2 - v0, h = dv.Cross(e2);
				float32 aa = e1.Dot(h);
				if (fabsf(aa) < 1e-7f)
					continue;
				const float32 f = 1.f / aa;
				NkVec3f sv = camPos - v0;
				const float32 u = f * sv.Dot(h);
				if (u < 0.f || u > 1.f)
					continue;
				NkVec3f q = sv.Cross(e1);
				const float32 vv = f * dv.Dot(q);
				if (vv < 0.f || u + vv > 1.f)
					continue;
				const float32 tt = f * e2.Dot(q);
				if (tt > 1e-4f && tt < dist - eps)
					return true;
			}
			return false;
		}

		// ── P2 — ORIENTATION « NORMAL » DU GIZMO EN EDIT MODE (façon Blender) ────────
		// Calcule le repère de l'élément sélectionné et le pousse dans le gizmo :
		//   Z = normale, X = tangente (une arête de l'élément), Y = Z x X.
		//   • FACE   -> Z = normale de la face,       tangente = 1re arête de la face
		//   • ARÊTE  -> Z = moyenne des normales des faces adjacentes, tangente = direction
		//   • SOMMET -> Z = normale du sommet (moyenne des faces incidentes), tangente = une
		//               arête incidente
		//   • sélection MULTIPLE -> MOYENNE des normales (comme Blender).
		// Priorité FACE > ARÊTE > SOMMET selon le masque actif, avec repli si le niveau
		// prioritaire n'a rien de sélectionné. Tout est converti en espace MONDE (le gizmo
		// raisonne en monde) via l'ancre de l'objet édité.
		static void Demo3D_UpdateEditNormalFrame(Demo3DState *st) {
			auto &M = st->editHE;
			const NkVec3f org = st->editAnchor * NkVec3f{0.f, 0.f, 0.f};
			auto dirW = [&](NkVec3f d) {
				// Corps de la fonction locale.
				return (st->editAnchor * d) - org;
			};
			auto vsel = [&](uint32 i) {
				// Corps de la fonction locale.
				return i < (uint32)st->vertSel.Size() && st->vertSel[i] != 0;
			};
			NkVec3f n{0.f, 0.f, 0.f}, t{0.f, 0.f, 0.f};
			bool haveT = false;
			NkVector<renderer::NkEmId> fvn;
			// 1) FACES entièrement sélectionnées.
			if (st->editSelMask & 4) {
				for (uint32 f = 0; f < (uint32)M.faces.Size(); f++) {
					if (!M.faces[f].alive || !M.FaceIsSelected(f))
						continue;
					n = n + M.faces[f].normal;
					if (!haveT) {
						fvn.Clear();
						M.GetFaceVerts(f, fvn);
						if (fvn.Size() >= 2) {
							t = M.verts[fvn[1]].pos - M.verts[fvn[0]].pos;
							haveT = true;
						}
					}
				}
			}
			// 2) ARÊTES sélectionnées : normale = moyenne des faces adjacentes.
			if (n.Len() < 1e-6f) {
				for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size(); e += 2) {
					const uint32 a = st->editEdges[e], b = st->editEdges[e + 1];
					if (!vsel(a) || !vsel(b))
						continue;
					renderer::NkEmId f0, f1;
					const uint32 nf = M.EdgeFaces(a, b, f0, f1);
					if (nf >= 1)
						n = n + M.faces[f0].normal;
					if (nf >= 2)
						n = n + M.faces[f1].normal;
					if (!haveT) {
						t = M.verts[b].pos - M.verts[a].pos;
						haveT = true;
					}
				}
			}
			// 3) SOMMETS sélectionnés : normale du sommet + une arête incidente.
			if (n.Len() < 1e-6f) {
				for (uint32 i = 0; i < M.VertCount(); i++) {
					if (!vsel(i))
						continue;
					n = n + M.verts[i].normal;
					if (!haveT) {
						for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size(); e += 2) {
							const uint32 a = st->editEdges[e], b = st->editEdges[e + 1];
							if (a == i || b == i) {
								t = M.verts[b].pos - M.verts[a].pos;
								haveT = true;
								break;
							}
						}
					}
				}
			}
			if (n.Len() < 1e-6f) {
				st->editGizmo.ClearNormalFrame(); // rien d'exploitable -> repli Local/Global
				return;
			}
			if (!haveT)
				t = NkVec3f{1.f, 0.f, 0.f};
			st->editGizmo.SetNormalFrame(dirW(n), dirW(t));
		}

		// ── Pont sélection UI <-> COUCHE DE COMMANDES (editHE = moteur, ops paramétrées) ──
		// Les opérations d'édition (extrude/delete/merge/makeface/subdivide/loopcut/bisect)
		// vivent désormais dans NkEditMesh (moteur, sans dépendance UI/GPU) : base pour l'undo/
		// redo, les modificateurs et l'espace d'actions IA (NKAI). Ces wrappers poussent/
		// récupèrent la sélection du démo (st->vertSel) autour de l'appel, puis
		// Demo3D_SyncFromHE régénère le rendu (triangulation + cage + mesh GPU).
		static void Demo3D_PushSel(Demo3DState *st) {
			// SetVertSelection au lieu d'écrire `sel` à la main : c'est ce qui fait
			// vivre l'ORDRE DE SÉLECTION (Vert::selOrder), dont dépendent Merge At
			// First / At Last. L'ordre se déduit des TRANSITIONS, donc pousser le
			// tableau ENTIER à chaque synchronisation — ce que fait cette fonction —
			// n'écrase rien : seuls les changements réels consomment un rang.
			st->editHE.SetVertSelection(st->vertSel.Data(), (uint32)st->vertSel.Size());
			// Les primitives dupliquent leurs sommets PAR FACE : un coin cliqué n'est qu'UNE
			// des N copies coïncidentes. Sans propagation, la face/l'arête voisine ne se voit
			// pas sélectionnée ET la copie retenue peut appartenir à une face qui tourne le
			// dos à la caméra -> le marqueur orange serait masqué et « rien n'aurait l'air
			// sélectionné ». On étend donc la sélection à tous les sommets coïncidents.
			st->editHE.PropagateSelectionToCoincident();
		}

		static void Demo3D_PullSel(Demo3DState *st) {
			const uint32 n = st->editHE.VertCount();
			if ((uint32)st->vertSel.Size() != n)
				st->vertSel.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				st->vertSel[i] = st->editHE.verts[i].sel;
		}

		// Normalise la sélection de l'UI après un pick (ou une sélection scriptée) : passe par
		// l'AUTORITÉ (editHE) pour l'étendre aux sommets coïncidents, puis la relit.
		static void Demo3D_NormalizeSel(Demo3DState *st) {
			Demo3D_PushSel(st);
			Demo3D_PullSel(st);
		}

		// ── LUMIERE EFFECTIVE = base + transform du gizmo ───────────────────────────
		// La manipulation d'une lumiere n'est PAS celle d'un objet : chaque poignee
		// doit correspondre a un parametre qui existe reellement. NkLightGizmo dit
		// lesquels (CanTranslate / CanRotate / ScaleMeaning) et on s'y tient :
		//   • directionnelle : sa position n'entre dans aucun calcul d'eclairage, donc
		//     la deplacer ne changerait strictement rien a l'image. On l'ignore.
		//   • ponctuelle : rayonnement isotrope, la tourner ne change rien non plus.
		//   • echelle : elle ne « grossit » pas une lumiere, elle regle sa PORTEE
		//     (point/spot) ou ses DIMENSIONS (area). Une directionnelle n'a ni l'une
		//     ni l'autre.
		// Appliquer une transformation sans effet serait pire qu'inutile : le widget
		// bougerait, l'image non — l'outil mentirait sur son propre resultat.
		static renderer::NkLightDesc Demo3D_LightEffective(const Demo3DState *st, int32 li) {
			renderer::NkLightDesc L = st->lights[li];
			using LG = renderer::NkLightGizmo;
			// Base = simple translation a la position de reference. Le gizmo accumule
			// par-dessus, la base ne bouge jamais.
			const NkMat4f base = NkMat4f::Translate(L.position);
			const NkMat4f m = st->lightGizmo.Apply(li, base);
			const NkVec3f o = m * NkVec3f{0.f, 0.f, 0.f};
			// TRANSLATION ET ROTATION TOUJOURS APPLIQUEES. Premiere version : elles
			// etaient filtrees par CanTranslate/CanRotate, au motif qu'une manipulation
			// sans effet « mentirait sur le resultat ». C'etait une erreur de modele.
			// Dans Blender une lampe EST un objet de la scene : on deplace un soleil pour
			// le RANGER (le sortir du champ, l'aligner sur un repere) meme si sa position
			// n'entre dans aucun calcul d'eclairage, et on tourne une ponctuelle parce que
			// tourner un objet est un geste universel. Refuser cassait deux choses :
			// l'uniformite du geste, et le placement du WIDGET lui-meme, qui restait
			// coince a sa position d'origine. Ce que le type change, c'est l'EFFET sur
			// l'image — dit une fois dans le journal — pas le DROIT de manipuler.
			L.position = o;
			{
				// Direction transformee par la seule partie LINEAIRE : on soustrait
				// l'origine transformee, ce qui annule la translation quelle que soit la
				// composition de la matrice (pas besoin d'une API MulDir dediee).
				const NkVec3f d0 = L.direction.Normalized();
				const NkVec3f t = (m * d0) - o;
				const float32 tl = t.Len();
				if (tl > 1e-5f)
					L.direction = t * (1.f / tl);
			}
			// Facteur d'echelle lu sur un axe : longueur de l'image de X. Uniforme ici,
			// car portee et dimensions se reglent proportionnellement.
			const NkVec3f ax = (m * NkVec3f{1.f, 0.f, 0.f}) - o;
			const float32 k = ax.Len();
			if (k > 1e-4f) {
				switch (LG::ScaleMeaning(L.type)) {
					case renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Range:
						L.range *= k;
						break;
					case renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Dimensions:
						L.areaWidth *= k;
						L.areaHeight *= k;
						break;
					default:
						break; // None : la directionnelle n'a rien a redimensionner
				}
			}
			return L;
		}

		// ── PROJECTION MONDE -> ÉCRAN, AUTONOME ─────────────────────────────────────
		// Même convention que le gizmo, mais SANS dépendre des variables locales du bloc
		// d'édition : c'est ce qui permet de servir le mode OBJET autant que le mode
		// ÉDITION avec un seul code. Auparavant la projection était une lambda capturant
		// le contexte d'édition, ce qui enfermait de fait les outils de sélection par
		// zone dans le mode édition.
		struct Demo3D_ScreenProj {
				NkVec3f camPos{}, fwd{}, rgt{}, upv{};
				float32 thX = 1.f, thY = 1.f, vw = 1.f, vh = 1.f;

				static Demo3D_ScreenProj Make(NkVec3f pos, NkVec3f target, float32 fovYDeg, float32 w, float32 h) {
					Demo3D_ScreenProj p;
					p.camPos = pos;
					p.fwd = (target - pos).Normalized();
					p.rgt = p.fwd.Cross(NkVec3f{0.f, 1.f, 0.f}).Normalized();
					p.upv = p.rgt.Cross(p.fwd).Normalized();
					p.thY = tanf(fovYDeg * 0.5f * 3.14159265f / 180.f);
					p.thX = p.thY * (h > 0.f ? (w / h) : 1.f);
					p.vw = w;
					p.vh = h;
					return p;
				}

				// false si le point est DERRIÈRE la caméra : sans ce test, un objet dans le
				// dos se projetterait à l'écran par symétrie et serait sélectionné par une
				// zone qui ne le contient pas visuellement.
				bool operator()(NkVec3f P, float32 &px, float32 &py) const {
					const NkVec3f v = P - camPos;
					const float32 zc = v.Dot(fwd);
					if (zc <= 1e-3f)
						return false;
					const float32 nx = v.Dot(rgt) / (zc * thX), ny = v.Dot(upv) / (zc * thY);
					px = (nx * 0.5f + 0.5f) * vw;
					py = (0.5f - ny * 0.5f) * vh;
					return true;
				}
		};

		// ── SÉLECTION PAR ZONE, MODE OBJET ──────────────────────────────────────────
		// Pendant de Demo3D_SelectInZone (qui opère sur les sommets du maillage édité).
		// Ici la cible est l'OBJET : on teste le centre de son transform monde.
		// mode : 0 = remplacer · 1 = ajouter (Shift) · 2 = retirer (Ctrl).
		// LIMITE ASSUMÉE : test sur le CENTRE, pas sur la silhouette. Un objet très
		// étendu dont le centre est hors zone ne sera pas pris, alors que Blender le
		// prendrait dès qu'un de ses pixels est dans la zone. Traiter la silhouette
		// demanderait de lire le masque de sélection — à faire si la gêne se manifeste.
		template <class InZone>
		static void Demo3D_SelectObjectsInZone(Demo3DState *st, int32 mode, InZone inZone,
											   const Demo3D_ScreenProj &proj) {
			if (mode == 0)
				st->gizmo.ClearSelection();
			for (int32 i = 0; i < (int32)Demo3DState::kNumObj && i < renderer::NkGizmo3D::kMax; i++) {
				// Centre monde = colonne de translation du transform de la frame.
				const NkMat4f &X = st->objXform[i];
				const NkVec3f c = X * NkVec3f{0.f, 0.f, 0.f};
				float32 px = 0.f, py = 0.f;
				if (!proj(c, px, py))
					continue;
				if (!inZone(px, py))
					continue;
				if (mode == 2) {
					// ToggleSelection sur un objet DÉJÀ sélectionné = le retirer, en
					// réaffectant l'actif si c'est lui qu'on enlève.
					if (st->gizmo.IsSelected(i))
						st->gizmo.ToggleSelection(i);
				} else
					st->gizmo.AddToSelection(i);
			}
		}

		// ── SÉLECTION PAR ZONE ÉCRAN (rectangle / lasso / cercle) ────────────────────
		// Cœur COMMUN aux 3 outils : seul le PRÉDICAT « ce point écran est-il dans la zone »
		// change. Parcourt les éléments selon le MODE ACTIF (V/E/F) :
		//   • VERTEX : le sommet est dans la zone ;
		//   • EDGE   : le MILIEU de l'arête est dans la zone (approximation Blender usuelle) ;
		//   • FACE   : le CENTRE de la face est dans la zone.
		// mode : 0 = remplacer · 1 = ajouter (Shift) · 2 = retirer (Ctrl).
		// Hors X-ray, seuls les éléments TOURNÉS VERS LA CAMÉRA sont touchés (Blender ne
		// sélectionne pas à travers le maillage sans X-ray).
		template <class InZone, class Project>
		static void Demo3D_SelectInZone(Demo3DState *st, int32 mode, NkVec3f camPos, InZone inZone, Project project) {
			const uint32 nv = (uint32)st->editRest.Size();
			if ((uint32)st->vertSel.Size() < nv)
				st->vertSel.Resize(nv);
			if (mode == 0)
				for (uint32 i = 0; i < nv; i++)
					st->vertSel[i] = 0;
			const NkVec3f orgW = st->editAnchor * NkVec3f{0.f, 0.f, 0.f};
			auto wpos = [&](uint32 i) {
				// Corps de la fonction locale.
				return st->editAnchor * st->editRest[i].pos;
			};
			// FILTRE « DOS-CAMERA » ASSOUPLI : un element de SILHOUETTE a une normale
			// ~perpendiculaire a la vue (produit scalaire NORMALISE ~= 0) ; avec le test
			// strict `> 0` il basculait au hasard du bruit numerique et disparaissait des
			// selections rectangle/lasso/cercle alors qu'il est parfaitement visible. On
			// tolere desormais une legere inclinaison vers l'arriere (-0.2), ce qui couvre
			// toute la bande de silhouette sans laisser passer les faces franchement
			// tournees vers l'arriere.
			auto faces = [&](NkVec3f w, NkVec3f nLocal) {
				if (st->editXray)
					return true;
				NkVec3f nW = (st->editAnchor * nLocal) - orgW;
				NkVec3f toCam = camPos - w;
				const float32 ln = nW.Len(), lv = toCam.Len();
				if (ln < 1e-6f || lv < 1e-6f)
					return true;
				return (nW.Dot(toCam) / (ln * lv)) > -0.2f;
			};
			auto hit = [&](NkVec3f w) {
				float32 px, py;
				return project(w, px, py) && inZone(px, py);
			};
			const uint8 on = (mode == 2) ? (uint8)0 : (uint8)1;
			auto apply = [&](uint32 vi) {
				if (vi < (uint32)st->vertSel.Size())
					st->vertSel[vi] = on;
			};
			if (st->editSelMask & 1) { // VERTEX
				for (uint32 i = 0; i < nv; i++)
					if (faces(wpos(i), st->editRest[i].normal) && hit(wpos(i)))
						apply(i);
			}
			if (st->editSelMask & 2) { // EDGE (par le milieu)
				for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size(); e += 2) {
					const uint32 a = st->editEdges[e], b = st->editEdges[e + 1];
					if (a >= nv || b >= nv)
						continue;
					const NkVec3f wa = wpos(a), wb = wpos(b), mid = (wa + wb) * 0.5f;
					if (!faces(mid, st->editRest[a].normal) && !faces(mid, st->editRest[b].normal))
						continue;
					if (hit(mid)) {
						apply(a);
						apply(b);
					}
				}
			}
			if (st->editSelMask & 4) { // FACE (par le centre)
				NkVector<renderer::NkEmId> fvz;
				for (uint32 f = 0; f < (uint32)st->editHE.faces.Size(); f++) {
					if (!st->editHE.faces[f].alive)
						continue;
					fvz.Clear();
					st->editHE.GetFaceVerts(f, fvz);
					if (fvz.Size() < 3)
						continue;
					NkVec3f c{0.f, 0.f, 0.f};
					for (uint32 k = 0; k < (uint32)fvz.Size(); k++)
						c = c + wpos(fvz[k]);
					c = c * (1.f / (float32)fvz.Size());
					if (!faces(c, st->editHE.faces[f].normal))
						continue;
					if (hit(c))
						for (uint32 k = 0; k < (uint32)fvz.Size(); k++)
							apply(fvz[k]);
				}
			}
			Demo3D_NormalizeSel(st);
			st->editOverlayDirty = true;
		}

		// Point dans polygone (lancer de rayon horizontal, règle pair/impair) — lasso.
		static bool Demo3D_PointInPoly(const NkVector<NkVec2f> &poly, float32 px, float32 py) {
			bool in = false;
			const uint32 n = (uint32)poly.Size();
			for (uint32 i = 0, j = n - 1; i < n; j = i++) {
				const NkVec2f &A = poly[i], &B = poly[j];
				if (((A.y > py) != (B.y > py)) &&
					(px < (B.x - A.x) * (py - A.y) / ((B.y - A.y) != 0.f ? (B.y - A.y) : 1e-6f) + A.x))
					in = !in;
			}
			return in;
		}

		// ── BOUCLE D'ARÊTES / DE FACES (Alt+clic façon Blender) ─────────────────────
		// Rendue possible par la SOUDURE topologique (twins entre faces voisines).
		// add=false -> remplace la sélection ; add=true (Shift+Alt) -> l'ajoute.
		static void Demo3D_SelectLoop(Demo3DState *st, uint32 a, uint32 b, bool faceLoop, bool add) {
			const uint32 nv = (uint32)st->vertSel.Size();
			if (!add)
				for (uint32 i = 0; i < nv; i++)
					st->vertSel[i] = 0;
			if (faceLoop) {
				NkVector<renderer::NkEmId> loopF;
				st->editHE.GetFaceLoop(a, b, loopF);
				NkVector<renderer::NkEmId> fvl;
				for (uint32 k = 0; k < (uint32)loopF.Size(); k++) {
					fvl.Clear();
					st->editHE.GetFaceVerts(loopF[k], fvl);
					for (uint32 j = 0; j < (uint32)fvl.Size(); j++)
						if (fvl[j] < nv)
							st->vertSel[fvl[j]] = 1;
				}
				logger.Info("[Demo3D] Alt+clic : boucle de FACES -> {0} faces\n", (uint32)loopF.Size());
			} else {
				NkVector<uint32> loopE;
				st->editHE.GetEdgeLoop(a, b, loopE);
				for (uint32 k = 0; k + 1 < (uint32)loopE.Size(); k += 2) {
					if (loopE[k] < nv)
						st->vertSel[loopE[k]] = 1;
					if (loopE[k + 1] < nv)
						st->vertSel[loopE[k + 1]] = 1;
				}
				logger.Info("[Demo3D] Alt+clic : boucle d'ARETES -> {0} aretes\n", (uint32)(loopE.Size() / 2));
			}
			Demo3D_NormalizeSel(st);
			st->editOverlayDirty = true;
		}

		// Applique UNE commande d'édition (DONNÉE) : capture la sélection courante dans la
		// commande, snapshot le pré-état pour l'undo, exécute cmd.Apply, et SEULEMENT si la
		// géométrie a changé -> enregistre l'undo + PUSH la commande dans le journal (rejeu /
		// modificateurs / données IA) + resync. Point d'entrée unique des éditions.
		static bool Demo3D_ApplyCmd(Demo3DState *st, renderer::NkMeshSystem *ms, renderer::NkMeshEditCommand cmd) {
			cmd.selection.Clear(); // sélection = donnée rejouable
			for (uint32 i = 0; i < (uint32)st->vertSel.Size(); ++i)
				if (st->vertSel[i])
					cmd.selection.PushBack(i);
			Demo3D_PushSel(st);
			renderer::NkEditMesh snapshot = st->editHE; // pré-état (avec sélection live)
			if (!cmd.Apply(st->editHE))
				return false; // no-op -> ni undo ni enregistrement
			st->editHistory.Commit(snapshot);
			st->editRecorder.Push(cmd); // journalise la commande
			st->editReplayStep = -1;	// une édition sort du mode rejeu
			Demo3D_PullSel(st);
			Demo3D_SyncFromHE(st, ms);
			return true;
		}

		// EXTRUDE (E) — COMPORTEMENT BLENDER EXACT :
		//   • extrude selon le MODE DE SÉLECTION ACTIF : FACE (bit 4) > EDGE (bit 2) > VERTEX
		//     (bit 1) — face = cap + quads latéraux, arête = quad reliant, sommet = arête fil ;
		//   • OFFSET ZÉRO : la nouvelle géométrie naît EXACTEMENT sur l'originale ;
		//   • elle devient la SÉLECTION ; elle n'est PAS déplacée.
		// L'utilisateur la déplace ensuite lui-même au gizmo (G/R/S), le long de la normale
		// (orientation Normal câblée, cf. Demo3D_UpdateEditNormalFrame) ou contrainte X/Y/Z.
		// Aucun auto-move au runtime. (Shift+E bascule région <-> individuel, faces seulement.)
		static void Demo3D_ExtrudeHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			if (st->editSelMask & 4)
				c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Extrude; // FACES
			else if (st->editSelMask & 2)
				c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Edges; // ARÊTES
			else
				c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Verts; // SOMMETS
			c.extrude.individual = st->extrudeIndividual;
			c.extrude.offset = 0.f; // Blender : zéro déplacement, l'utilisateur bouge ensuite
			// Repli : en mode FACE sans aucune face entièrement sélectionnée, l'extrusion de
			// faces est un no-op -> on retombe sur l'extrusion d'arêtes puis de sommets, comme
			// Blender qui extrude « ce qui est sélectionné ».
			if (Demo3D_ApplyCmd(st, ms, c))
				return;
			if (c.op == renderer::NkMeshEditOp::NK_MeshEditOp_Extrude) {
				c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Edges;
				if (Demo3D_ApplyCmd(st, ms, c))
					return;
			}
			if (c.op != renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Verts) {
				c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Verts;
				Demo3D_ApplyCmd(st, ms, c);
			}
		}

		// DELETE (X) : supprime les faces sélectionnées, compacte — cf. NkEditMesh.
		static void Demo3D_DeleteHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Delete;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// MERGE (M) : soude les sommets sélectionnés (center/first/last, Shift+M) — cf. NkEditMesh.
		static void Demo3D_MergeHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Merge;
			c.merge.mode = (int32)st->mergeMode;
			// AT CURSOR : le curseur 3D vit en MONDE, le merge opere en espace
			// MAILLAGE -> on le ramene par l'ancre d'edition (meme convention que
			// le spin et le pivot curseur).
			c.merge.point = st->editAnchorInv * st->cursor3D;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// CREATE FACE (F) : une face n-gon depuis les sommets sélectionnés — cf. NkEditMesh.
		static void Demo3D_MakeFaceHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Make_Face;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// SUBDIVIDE (W) : Catmull-Clark, faces sélectionnées ou TOUT. subdivCuts passes en UNE
		// commande (donc UN seul undo) — cf. NkEditMesh.
		static void Demo3D_SubdivideHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Subdivide;
			c.subdiv.cuts = st->subdivCuts;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// LOOP CUT (Ctrl+R) : anneau de quads depuis l'arête sélectionnée — cf. NkEditMesh.
		// st->loopCuts = nombre de boucles insérées (Ctrl+Shift+R cycle 1..5, façon molette).
		static void Demo3D_LoopCutHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Loop_Cut;
			c.loopcut.cuts = st->loopCuts;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// BEVEL / CHANFREIN (Ctrl+B arête · Ctrl+Shift+B sommet) — cf. NkEditMesh.
		// Les paramètres (largeur, segments) vivent dans l'état de la démo, façon « propriétés
		// d'outil » Blender : Alt+B cycle les segments, Alt+Shift+B cycle la largeur.
		static void Demo3D_BevelHE(Demo3DState *st, renderer::NkMeshSystem *ms, bool vertexMode) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Bevel;
			c.bevel.offset = st->bevelOffset;
			c.bevel.segments = st->bevelSegments;
			c.bevel.vertexOnly = vertexMode;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// INSET FACES (I) — face plus petite à l'intérieur des faces sélectionnées.
		static void Demo3D_InsetHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Inset;
			c.inset.thickness = st->insetThickness;
			c.inset.depth = st->insetDepth;
			c.inset.individual = st->insetIndividual;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// EDGE SPLIT (V) — dé-soude les arêtes sélectionnées (déchirure) — cf. NkEditMesh.
		static void Demo3D_EdgeSplitHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Edge_Split;
			c.esplit.gap = st->splitGap;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// DISSOLVE (Ctrl+X) — retire l'élément SANS trouer (fusion en n-gon), contrairement
		// à X = supprimer. Le mode suit la sélection active : FACE (bit 4) > EDGE (bit 2) >
		// VERTEX (bit 1), exactement comme le Ctrl+X contextuel de Blender.
		static void Demo3D_DissolveHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Dissolve;
			c.dissolve.mode = (st->editSelMask & 4) ? 2 : ((st->editSelMask & 2) ? 1 : 0);
			Demo3D_ApplyCmd(st, ms, c);
		}

		// SPIN / RÉVOLUTION (J) — le profil sélectionné tourne autour du CURSEUR 3D.
		// Centre et axe sont donnés en MONDE (le curseur 3D l'est), la matrice editAnchor
		// (modèle->monde) permet à NkEditMesh de les ramener en local — même schéma que
		// le bisect. Façon Blender : le curseur 3D est le centre par défaut du spin.
		static void Demo3D_SpinHE(Demo3DState *st, renderer::NkMeshSystem *ms) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Spin;
			c.spin.center = st->cursor3D;
			c.spin.axis = (st->spinAxis == 0)	? NkVec3f{1.f, 0.f, 0.f}
						  : (st->spinAxis == 2) ? NkVec3f{0.f, 0.f, 1.f}
												: NkVec3f{0.f, 1.f, 0.f};
			c.spin.angle = st->spinAngleDeg * 0.01745329f;
			c.spin.steps = st->spinSteps;
			c.spin.duplicate = st->spinDuplicate;
			c.spinXform = st->editAnchor;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// KNIFE / BISECT (K) : coupe par un PLAN (tracé écran -> monde). Le plan est en espace
		// MONDE : on passe editAnchor (modèle->monde) à la commande — cf. NkEditMesh.
		static void Demo3D_BisectHE(Demo3DState *st, renderer::NkMeshSystem *ms, NkVec3f pPoint, NkVec3f pNormal) {
			renderer::NkMeshEditCommand c;
			c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Bisect;
			c.planePoint = pPoint;
			c.planeNormal = pNormal;
			c.bisectXform = st->editAnchor;
			Demo3D_ApplyCmd(st, ms, c);
		}

		// ══════════════════════════════════════════════════════════════════════════════
		// CADRE MODAL GENERIQUE (façon Blender) — un seul mecanisme pour toutes les ops
		// ══════════════════════════════════════════════════════════════════════════════
		static const char *Demo3D_ModalName(int32 op) {
			switch (op) {
				case 1:
					return "BEVEL ARETE";
				case 2:
					return "BEVEL SOMMET";
				case 3:
					return "INSET";
				case 4:
					return "LOOP CUT";
				case 5:
					return "SPIN";
				case 6:
					return "EXTRUDE";
				case 7:
					return "TO SPHERE";
				case 8:
					return "SHRINK/FATTEN";
			}
			return "-";
		}

		// L'operation a-t-elle un effet avec les parametres courants ? (un bevel/inset de
		// largeur nulle ne doit RIEN faire : la commande interpreterait 0 comme « AUTO ».)
		static bool Demo3D_ModalHasEffect(const Demo3DState *st) {
			if (st->modalOp == 1 || st->modalOp == 2 || st->modalOp == 3 || st->modalOp == 7)
				return st->modalVal > 1e-4f;
			if (st->modalOp == 8)
				return fabsf(st->modalVal) > 1e-6f; // deplacement SIGNE (gonfler / retrecir)
			return st->modalOp != 0;
		}

		// Construit la COMMANDE correspondant a l'etat modal courant. Point unique :
		// l'apercu et la confirmation utilisent exactement la meme commande.
		static renderer::NkMeshEditCommand Demo3D_ModalCmd(Demo3DState *st) {
			renderer::NkMeshEditCommand c;
			switch (st->modalOp) {
				case 1:
				case 2:
					c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Bevel;
					c.bevel.offset = st->modalVal;
					c.bevel.segments = st->modalSeg;
					c.bevel.vertexOnly = (st->modalOp == 2);
					break;
				case 3:
					c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Inset;
					c.inset.thickness = st->modalVal;
					c.inset.depth = st->insetDepth;
					c.inset.individual = st->insetIndividual;
					break;
				case 4:
					// LOOP CUT : molette = NOMBRE de coupes, souris = SLIDE (glissement des
					// coupes le long de l'anneau, facon Blender).
					c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Loop_Cut;
					c.loopcut.cuts = st->modalSeg;
					c.loopcut.slide = st->modalVal;
					break;
				case 5:
					c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Spin;
					c.spin.center = st->cursor3D;
					c.spin.axis = (st->spinAxis == 0)	? NkVec3f{1.f, 0.f, 0.f}
								  : (st->spinAxis == 2) ? NkVec3f{0.f, 0.f, 1.f}
														: NkVec3f{0.f, 1.f, 0.f};
					c.spin.angle = st->modalVal * 0.01745329f;
					c.spin.steps = st->modalSeg;
					c.spin.duplicate = st->spinDuplicate;
					c.spinXform = st->editAnchor;
					break;
				case 6:
					c.op = (st->editSelMask & 4)   ? renderer::NkMeshEditOp::NK_MeshEditOp_Extrude
						   : (st->editSelMask & 2) ? renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Edges
												   : renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Verts;
					c.extrude.individual = st->extrudeIndividual;
					c.extrude.offset = st->modalVal;
					break;
				case 7:
					// TO SPHERE : centre = PIVOT courant ramene en espace maillage (les 5 modes
					// de pivot sont donc reutilises tels quels) ; « origines individuelles »
					// bascule la spherisation par ilot.
					c.op = renderer::NkMeshEditOp::NK_MeshEditOp_To_Sphere;
					c.tosphere.center = st->modalCenterLocal;
					c.tosphere.factor = st->modalVal;
					c.tosphere.individual = (st->editGizmo.PivotMode() == renderer::NkGizmo3D::PIVOT_INDIVIDUAL);
					break;
				case 8:
					c.op = renderer::NkMeshEditOp::NK_MeshEditOp_Shrink_Fatten;
					c.shrinkfatten.offset = st->modalVal;
					break;
			}
			return c;
		}

		// Restaure le snapshot + la selection de depart. LOOP CUT : la selection est
		// remplacee par l'ARETE SURVOLEE -> l'anneau previsualise suit la souris, comme
		// le trait jaune de Blender avant confirmation.
		static void Demo3D_ModalRestore(Demo3DState *st) {
			st->editHE = st->modalSnap;
			st->vertSel = st->modalSelSnap;
			if (st->modalOp == 4 && st->modalLoopA >= 0 && st->modalLoopB >= 0) {
				for (uint32 i = 0; i < (uint32)st->vertSel.Size(); i++)
					st->vertSel[i] = 0;
				if ((uint32)st->modalLoopA < (uint32)st->vertSel.Size())
					st->vertSel[st->modalLoopA] = 1;
				if ((uint32)st->modalLoopB < (uint32)st->vertSel.Size())
					st->vertSel[st->modalLoopB] = 1;
			}
		}

		// L'op modale ne fait-elle QUE bouger des sommets (topologie inchangee) ? Si oui,
		// l'apercu peut emprunter le chemin allege « positions seules » (aucune
		// reconstruction du mesh GPU). Vrai pour To Sphere et Shrink/Fatten a topologie
		// figee, et pour le SLIDE du loop cut tant que le NOMBRE de coupes et l'arete
		// survolee ne changent pas (la topologie du resultat n'en depend que de ca).
		static bool Demo3D_ModalPosOnlyOk(const Demo3DState *st) {
			if (st->modalForceFull || !st->modalHasApplied)
				return false;
			if (st->modalOp == 7 || st->modalOp == 8)
				return true;
			if (st->modalOp == 4)
				return st->modalSeg == st->modalAppliedSeg && st->modalLoopA == st->modalAppliedLoopA &&
					   st->modalLoopB == st->modalAppliedLoopB;
			return false;
		}

		// APERCU : re-applique l'operation DEPUIS LE SNAPSHOT avec les parametres
		// courants, SANS toucher a l'historique ni au journal (rien n'est encore
		// confirme). Appele UNIQUEMENT quand un parametre a REELLEMENT change.
		static void Demo3D_ModalPreview(Demo3DState *st, renderer::NkMeshSystem *ms) {
			NkChrono pvChrono;
			const bool posOnly = Demo3D_ModalPosOnlyOk(st);
			Demo3D_ModalRestore(st);
			Demo3D_PushSel(st);
			if (Demo3D_ModalHasEffect(st)) {
				renderer::NkMeshEditCommand c = Demo3D_ModalCmd(st);
				// NkMeshEditCommand::Apply REPOSE la selection depuis `c.selection` (la
				// commande est une donnee rejouable). Sans la remplir, l'apercu appliquait
				// l'operation sur une selection VIDE -> aucun effet visible.
				c.selection.Clear();
				for (uint32 i = 0; i < (uint32)st->vertSel.Size(); ++i)
					if (st->vertSel[i])
						c.selection.PushBack(i);
				c.Apply(st->editHE);
			}
			Demo3D_PullSel(st);
			// CHEMIN ALLEGE : la topologie n'a pas bouge -> on ne ré-uploade que les sommets
			// (aucun Release/Create du mesh GPU). Repli automatique sur le chemin complet si
			// l'hypothese ne tient pas.
			bool usedPos = false;
			if (posOnly)
				usedPos = Demo3D_SyncPosOnlyFromHE(st, ms);
			if (!usedPos)
				Demo3D_SyncFromHE(st, ms);
			st->editOverlayDirty = true;
			// Etat REELLEMENT applique : sert de reference pour ne rien reconstruire tant
			// qu'aucun parametre n'a change.
			st->modalAppliedVal = st->modalVal;
			st->modalAppliedSeg = st->modalSeg;
			st->modalAppliedLoopA = st->modalLoopA;
			st->modalAppliedLoopB = st->modalLoopB;
			st->modalHasApplied = true;
			if (st->modalPerf) {
				const float64 ms2 = pvChrono.Elapsed().ToMilliseconds();
				if (usedPos) {
					st->modalPvPos++;
					st->modalPvPosMs += ms2;
				} else {
					st->modalPvFull++;
					st->modalPvFullMs += ms2;
				}
				logger.Info("[ModalPerf] apercu {0} : {1} ms (valeur={2} segments={3})\n",
							usedPos ? "POSITIONS" : "COMPLET", (float32)ms2, st->modalVal, st->modalSeg);
			}
			logger.Info("[Demo3D] MODAL {0} APERCU {1} (valeur={2} segments={3}) -> {4} sommets / {5} faces\n",
						Demo3D_ModalName(st->modalOp), usedPos ? "[positions]" : "[complet]", st->modalVal,
						st->modalSeg, (int32)st->editHE.VertCount(), (int32)st->editHE.FaceCount());
		}

		// CONFIRMATION (clic gauche) : on repart du snapshot et on rejoue l'operation par
		// le chemin NORMAL (Demo3D_ApplyCmd) -> UN SEUL undo et UNE SEULE commande
		// journalisee pour toute la manipulation modale.
		static void Demo3D_ModalConfirm(Demo3DState *st, renderer::NkMeshSystem *ms) {
			if (st->modalOp == 0)
				return;
			const int32 op = st->modalOp;
			const float32 val = st->modalVal;
			const int32 seg = st->modalSeg;
			const bool eff = Demo3D_ModalHasEffect(st);
			renderer::NkMeshEditCommand c = Demo3D_ModalCmd(st);
			Demo3D_ModalRestore(st);
			st->modalOp = 0;
			st->modalLoopA = st->modalLoopB = -1;
			if (eff)
				Demo3D_ApplyCmd(st, ms, c);
			else
				Demo3D_SyncFromHE(st, ms);
			st->editOverlayDirty = true;
			logger.Info("[Demo3D] MODAL {0} CONFIRME (valeur={1} segments={2}) -> {3} sommets / {4} faces\n",
						Demo3D_ModalName(op), val, seg, (int32)st->editHE.VertCount(), (int32)st->editHE.FaceCount());
			if (st->modalPerf) {
				logger.Info("[ModalPerf] bilan : {0} apercus COMPLETS ({1} ms total, {2} ms/apercu) · {3} "
							"apercus POSITIONS ({4} ms total, {5} ms/apercu)\n",
							st->modalPvFull, (float32)st->modalPvFullMs,
							(float32)(st->modalPvFull ? st->modalPvFullMs / st->modalPvFull : 0.0), st->modalPvPos,
							(float32)st->modalPvPosMs,
							(float32)(st->modalPvPos ? st->modalPvPosMs / st->modalPvPos : 0.0));
			}
		}

		// ANNULATION (Echap / clic droit) : retour EXACT a l'etat initial.
		static void Demo3D_ModalCancel(Demo3DState *st, renderer::NkMeshSystem *ms) {
			if (st->modalOp == 0)
				return;
			const int32 op = st->modalOp;
			st->modalLoopA = st->modalLoopB = -1;
			st->modalOp = 0;
			st->editHE = st->modalSnap;
			st->vertSel = st->modalSelSnap;
			Demo3D_PushSel(st);
			Demo3D_SyncFromHE(st, ms);
			st->editOverlayDirty = true;
			// PREUVE d'annulation exacte : on compare les compteurs AVANT/APRES (c'est ce que
			// verifie la capture headless NK_MODAL_CANCEL=1).
			const uint32 nvAfter = st->editHE.VertCount(), nfAfter = st->editHE.FaceCount();
			logger.Info("[Demo3D] MODAL {0} ANNULE -> etat initial restaure : {1} sommets / {2} faces "
						"(avant l'op : {3} / {4}) -> {5}\n",
						Demo3D_ModalName(op), (int32)nvAfter, (int32)nfAfter, (int32)st->modalSnapVerts,
						(int32)st->modalSnapFaces,
						(nvAfter == st->modalSnapVerts && nfAfter == st->modalSnapFaces) ? "IDENTIQUE" : "DIFFERENT !");
			if (st->modalPerf) {
				logger.Info("[ModalPerf] bilan : {0} apercus COMPLETS ({1} ms total, {2} ms/apercu) · {3} "
							"apercus POSITIONS ({4} ms total, {5} ms/apercu)\n",
							st->modalPvFull, (float32)st->modalPvFullMs,
							(float32)(st->modalPvFull ? st->modalPvFullMs / st->modalPvFull : 0.0), st->modalPvPos,
							(float32)st->modalPvPosMs,
							(float32)(st->modalPvPos ? st->modalPvPosMs / st->modalPvPos : 0.0));
			}
		}

		// LANCEMENT : capture le snapshot, initialise les parametres et l'ancre souris.
		static void Demo3D_ModalStart(Demo3DState *st, int32 op, renderer::NkMeshSystem *ms) {
			if (st->modalOp != 0)
				Demo3D_ModalCancel(st, ms); // une seule operation modale a la fois
			st->modalOp = op;
			st->modalSnap = st->editHE;
			st->modalSelSnap = st->vertSel;
			st->modalSnap.GetUniqueEdges(st->modalSnapEdges);
			st->modalFrames = 0;
			st->modalLoopA = st->modalLoopB = -1;
			st->modalSnapVerts = st->modalSnap.VertCount();
			st->modalSnapFaces = st->modalSnap.FaceCount();
			st->modalStartX = (float32)NkInput.MouseX();
			// CURSEUR VIRTUEL : point de depart = position reelle de la souris. Les deltas
			// (reels OU injectes par NK_MODAL_DRAG) s'y accumulent tant que l'op tourne.
			st->modalCurX = st->modalStartX;
			st->modalCurY = (float32)NkInput.MouseY();
			st->modalHasApplied = false;
			st->modalAppliedLoopA = st->modalAppliedLoopB = -2;
			st->modalInjWheelDone = false;
			st->modalPvFull = st->modalPvPos = 0;
			st->modalPvFullMs = st->modalPvPosMs = 0.0;
			// Echelle pixels -> unites du parametre : ~400 px de course couvrent la
			// diagonale de la boite englobante -> le reglage « tombe juste » quelle que
			// soit la taille du modele.
			NkVec3f bmin{1e30f, 1e30f, 1e30f}, bmax{-1e30f, -1e30f, -1e30f};
			for (uint32 i = 0; i < st->modalSnap.VertCount(); i++) {
				const NkVec3f &q = st->modalSnap.verts[i].pos;
				bmin.x = NkMin(bmin.x, q.x);
				bmin.y = NkMin(bmin.y, q.y);
				bmin.z = NkMin(bmin.z, q.z);
				bmax.x = NkMax(bmax.x, q.x);
				bmax.y = NkMax(bmax.y, q.y);
				bmax.z = NkMax(bmax.z, q.z);
			}
			const float32 diag = (st->modalSnap.VertCount() > 0) ? (bmax - bmin).Len() : 1.f;
			switch (op) {
				case 1:
				case 2:
					st->modalVal = 0.f;
					st->modalSeg = st->bevelSegments;
					st->modalScale = diag / 400.f;
					break;
				case 3:
					st->modalVal = 0.f;
					st->modalSeg = 1;
					st->modalScale = diag / 400.f;
					break;
				case 4:
					// LOOP CUT : la souris pilote le SLIDE (glissement des coupes le long de
					// l'anneau, facon Blender), la molette le NOMBRE de coupes. 0 = position
					// mediane ; ±1 = coupes rabattues sur l'une des deux boucles bordantes.
					st->modalVal = 0.f;
					st->modalSeg = st->loopCuts;
					st->modalScale = 1.f / 300.f; // 300 px de course = glissement complet
					break;
				case 5:
					st->modalVal = st->spinAngleDeg;
					st->modalSeg = st->spinSteps;
					st->modalScale = 1.f; // 1 degre par pixel
					break;
				case 6:
					st->modalVal = 0.f; // Blender : la geometrie nait sur place, puis on tire
					st->modalSeg = 1;
					st->modalScale = diag / 400.f;
					break;
				case 7:
					st->modalVal = 0.f; // facteur 0 = inchange ; 1 = sphere parfaite
					st->modalSeg = 1;
					st->modalScale = 1.f / 300.f; // 300 px de course = facteur 1
					break;
				case 8:
					st->modalVal = 0.f; // deplacement SIGNE le long des normales
					st->modalSeg = 1;
					st->modalScale = diag / 400.f;
					break;
			}
			if (st->modalEnvHasVal)
				st->modalVal = st->modalEnvVal; // pilote headless (pas de souris en capture)
			// L'ANCRE du drag est la valeur de depart : la souris ajoute son deplacement a
			// partir de la (sinon la valeur forcee serait aussitot ecrasee a 0).
			st->modalBase = st->modalVal;
			if (st->modalEnvHasSeg)
				st->modalSeg = st->modalEnvSeg;
			st->modalDirty = true;
			logger.Info("[Demo3D] MODAL {0} lance : souris=valeur · molette=segments · clic gauche=confirmer · "
						"Echap/clic droit=annuler (valeur={1} segments={2})\n",
						Demo3D_ModalName(op), st->modalVal, st->modalSeg);
		}

		// REJEU (P) : reconstruit editHE depuis le maillage de BASE (capturé à l'entrée) et
		// rejoue TOUTES les commandes enregistrées. Preuve que la couche de commandes est
		// scriptable (fondation modificateurs non-destructifs + données d'imitation IA).
		// REJEU PAS-À-PAS (P) : chaque appui applique UNE commande de plus depuis la base, pour
		// VOIR le modèle se reconstruire étape par étape (comme regarder rejouer la session —
		// exactement l'observation qu'aurait une IA d'apprentissage). Boucle : après la dernière
		// commande, un appui de plus revient à la base.
		static void Demo3D_ReplayEdits(Demo3DState *st, renderer::NkMeshSystem *ms) {
			const int32 total = (int32)st->editRecorder.Count();
			if (st->editReplayStep < 0)
				st->editReplayStep = 0; // 1er appui -> base (0 commande)
			else
				st->editReplayStep++; // appui suivant -> une commande de plus
			if (st->editReplayStep > total)
				st->editReplayStep = 0; // après la fin -> reboucle à la base

			st->editHE = st->editBase; // repart de la base
			int32 applied = 0;
			for (int32 i = 0; i < st->editReplayStep && i < total; ++i) // rejoue les k premières commandes
				if (st->editRecorder.At((uint32)i).Apply(st->editHE))
					++applied;
			st->vertSel.Clear();
			st->vertSel.Resize(st->editHE.VertCount());
			for (uint32 i = 0; i < st->editHE.VertCount(); ++i)
				st->vertSel[i] = st->editHE.verts[i].sel;
			Demo3D_SyncFromHE(st, ms);
			logger.Info("[Demo3D] Rejeu pas-a-pas: etape {0}/{1} ({2} appliquees) -> {3} faces\n", st->editReplayStep,
						total, applied, (int32)st->editHE.FaceCount());
		}

		// SAUVER (F5) : sérialise le journal de commandes -> fichier binaire .nmec (persistance
		// de la session : donnée d'imitation IA + modificateur sauvegardable).
		static void Demo3D_SaveSession(Demo3DState *st) {
			NkVector<uint8> bytes;
			st->editRecorder.Serialize(bytes);
			const char *path = "edit_session.nkmec";
			const bool ok = NkFile::WriteAllBytes(path, bytes);
			logger.Info("[Demo3D] Sauvegarde '{0}' : {1} commandes, {2} octets -> {3}\n", path,
						st->editRecorder.Count(), (int32)bytes.Size(), ok ? "OK" : "ECHEC");
		}

		// CHARGER (F6) : lit le fichier -> désérialise dans le journal -> rejoue depuis la base
		// (reconstruit le modèle édité). Le maillage de base courant doit correspondre.
		static void Demo3D_LoadSession(Demo3DState *st, renderer::NkMeshSystem *ms) {
			const char *path = "edit_session.nkmec";
			NkVector<uint8> bytes = NkFile::ReadAllBytes(path);
			if (bytes.Empty()) {
				logger.Warn("[Demo3D] Chargement '{0}' : fichier vide/absent\n", path);
				return;
			}
			if (!st->editRecorder.Deserialize(bytes.Data(), (uint32)bytes.Size())) {
				logger.Warn("[Demo3D] Chargement '{0}' : format invalide\n", path);
				return;
			}
			st->editHE = st->editBase;
			const uint32 applied = st->editRecorder.ReplayOnto(st->editHE);
			st->editReplayStep = -1;
			st->vertSel.Clear();
			st->vertSel.Resize(st->editHE.VertCount());
			for (uint32 i = 0; i < st->editHE.VertCount(); ++i)
				st->vertSel[i] = st->editHE.verts[i].sel;
			Demo3D_SyncFromHE(st, ms);
			logger.Info("[Demo3D] Session chargee '{0}' : {1} commandes rejouees -> {2} faces\n", path, applied,
						(int32)st->editHE.FaceCount());
		}

		// MODIFICATEURS — réglage des paramètres du modificateur ACTIF ([ / ]) et changement
		// du modificateur actif (\). Chaque changement ré-évalue la pile -> résultat live.
		static void Demo3D_AdjustMod(Demo3DState *st, renderer::NkMeshSystem *ms, int32 dir) {
			const int32 cnt = (int32)st->editModifiers.Count();
			if (cnt == 0)
				return;
			if (st->editActiveMod < 0 || st->editActiveMod >= cnt)
				st->editActiveMod = cnt - 1;
			renderer::NkMeshModifier &m = st->editModifiers.modifiers[st->editActiveMod];
			const uint32 pc = m.ParamCount();
			if (pc == 0)
				return;
			if (st->editActiveParam < 0 || st->editActiveParam >= (int32)pc)
				st->editActiveParam = 0;
			const renderer::NkModParam *p = m.ParamAt((uint32)st->editActiveParam);
			if (!p)
				return;
			// PAS D'INCRÉMENT PAR TYPE. Un booléen bascule, un entier avance de 1, un
			// réel avance d'un centième de sa plage (ou de 0,05 si la plage est libre).
			// Sans cette règle, un même geste ferait passer un compteur de 1 à 2 et une
			// distance de 0,001 à 1,001 — l'un utilisable, l'autre pas.
			if (p->type == renderer::NkModParamType::NK_ModParamType_Vec3) {
				NkVec3f v{0.f, 0.f, 0.f};
				m.GetParamVec3(p->name, v);
				const float32 stepv = 0.25f * (float32)dir;
				v = v + NkVec3f{stepv, 0.f, 0.f}; // décalage principal = X (cf. Array)
				m.SetParamVec3(p->name, v);
				logger.Info("[Demo3D] Modif[{0}] {1} = ({2}, {3}, {4})\n", st->editActiveMod, p->label, v.x, v.y, v.z);
			} else {
				float32 v = 0.f;
				m.GetParam(p->name, v);
				float32 step = 1.f;
				if (p->type == renderer::NkModParamType::NK_ModParamType_Bool)
					v = (v >= 0.5f) ? 0.f : 1.f;
				else {
					if (p->type == renderer::NkModParamType::NK_ModParamType_Float)
						step = (p->maxV > p->minV) ? (p->maxV - p->minV) * 0.01f : 0.05f;
					v += step * (float32)dir;
				}
				m.SetParam(p->name, v);
				m.GetParam(p->name, v); // relire : la valeur a pu être écrêtée
				logger.Info("[Demo3D] Modif[{0}] {1} ({2}) = {3}\n", st->editActiveMod, p->label, p->name, v);
			}
			Demo3D_SyncFromHE(st, ms);
		}

		// Passe au PARAMÈTRE suivant du modificateur actif (touche ; ). Générique :
		// la liste vient du modificateur, pas d'un switch dans la démo.
		static void Demo3D_CycleModParam(Demo3DState *st) {
			const int32 cnt = (int32)st->editModifiers.Count();
			if (cnt == 0 || st->editActiveMod < 0 || st->editActiveMod >= cnt)
				return;
			const renderer::NkMeshModifier &m = st->editModifiers.modifiers[st->editActiveMod];
			const uint32 pc = m.ParamCount();
			if (pc == 0)
				return;
			st->editActiveParam = (st->editActiveParam + 1) % (int32)pc;
			const renderer::NkModParam *p = m.ParamAt((uint32)st->editActiveParam);
			float32 v = 0.f;
			if (p) {
				m.GetParam(p->name, v);
				logger.Info("[Demo3D] Modif[{0}] parametre actif = {1} ({2}) = {3}\n", st->editActiveMod, p->label,
							p->name, v);
			}
		}

		// GESTION DE LA PILE — monter/descendre/activer/dupliquer/retirer/appliquer.
		// L'ORDRE de la pile est un paramètre de RÉSULTAT : miroir puis tableau ne
		// donne pas la même chose que tableau puis miroir. Pouvoir déplacer une entrée
		// n'est donc pas un confort d'interface.
		static void Demo3D_ModStackOp(Demo3DState *st, renderer::NkMeshSystem *ms, int32 op) {
			const int32 cnt = (int32)st->editModifiers.Count();
			if (cnt == 0) {
				logger.Info("[Demo3D] Pile de modificateurs vide.\n");
				return;
			}
			if (st->editActiveMod < 0 || st->editActiveMod >= cnt)
				st->editActiveMod = cnt - 1;
			const uint32 i = (uint32)st->editActiveMod;
			bool ok = false;
			switch (op) {
				case 1:
					ok = st->editModifiers.MoveUp(i);
					if (ok)
						st->editActiveMod--;
					break;
				case 2:
					ok = st->editModifiers.MoveDown(i);
					if (ok)
						st->editActiveMod++;
					break;
				case 3:
					ok = st->editModifiers.SetEnabled(i, !st->editModifiers.modifiers[i].enabled);
					break;
				case 4:
					ok = st->editModifiers.Duplicate(i);
					if (ok)
						st->editActiveMod = (int32)i + 1; // la copie devient active
					break;
				case 5:
					ok = st->editModifiers.Remove(i);
					if (ok && st->editActiveMod >= (int32)st->editModifiers.Count())
						st->editActiveMod = (int32)st->editModifiers.Count() - 1;
					break;
				case 6: {
					// APPLIQUER : cuit dans le maillage ÉDITABLE et retire de la pile.
					// L'opération est DESTRUCTIVE — d'où le snapshot d'annulation AVANT,
					// sans lequel un clic malheureux serait irréversible.
					st->editHistory.Commit(st->editHE);
					bool notFirst = false;
					ok = st->editModifiers.ApplyToBase(i, st->editHE, &notFirst);
					if (ok && notFirst)
						logger.Info("[Demo3D] ⚠ modificateur appliqué alors qu'il n'était PAS le premier : le "
									"resultat ne correspond pas a ce qui etait affiche (les precedents n'ont pas "
									"ete cuits). Comportement de Blender.\n");
					if (ok && st->editActiveMod >= (int32)st->editModifiers.Count())
						st->editActiveMod = (int32)st->editModifiers.Count() - 1;
					break;
				}
				default:
					break;
			}
			if (!ok) {
				logger.Info("[Demo3D] Operation de pile sans effet (bord de pile ?).\n");
				return;
			}
			st->editActiveParam = 0;
			Demo3D_SyncFromHE(st, ms);
			// État complet de la pile après l'opération : c'est ce qui permet de
			// vérifier l'ordre sans capture d'écran.
			for (uint32 k = 0; k < st->editModifiers.Count(); ++k) {
				const renderer::NkMeshModifier &mm = st->editModifiers.modifiers[k];
				logger.Info("[Demo3D][PILE] [{0}] {1} id={2} {3}{4}\n", k, renderer::NkModifierTypeName(mm.type), mm.id,
							mm.enabled ? "actif" : "ETEINT", ((int32)k == st->editActiveMod) ? "  <- selectionne" : "");
			}
		}

		static void Demo3D_CycleActiveMod(Demo3DState *st) {
			const int32 cnt = (int32)st->editModifiers.Count();
			if (cnt == 0) {
				st->editActiveMod = -1;
				return;
			}
			st->editActiveMod = (st->editActiveMod + 1) % cnt;
			const char *nm[3] = {"Mirror", "Array", "Subsurf"};
			logger.Info("[Demo3D] Modificateur actif = [{0}] {1}\n", st->editActiveMod,
						nm[(int32)st->editModifiers.modifiers[st->editActiveMod].type]);
		}

		// UNDO / REDO : restaure un snapshot de editHE, resynchronise sélection + rendu.
		static void Demo3D_UndoEdit(Demo3DState *st, renderer::NkMeshSystem *ms) {
			if (!st->editHistory.Undo(st->editHE))
				return;
			Demo3D_PullSel(st);
			Demo3D_SyncFromHE(st, ms);
		}

		static void Demo3D_RedoEdit(Demo3DState *st, renderer::NkMeshSystem *ms) {
			if (!st->editHistory.Redo(st->editHE))
				return;
			Demo3D_PullSel(st);
			Demo3D_SyncFromHE(st, ms);
		}

		// E.6b : cubemap procedurale 128x128x6 pour point light.
		// Chaque face = pattern "X" : 2 bandes diagonales lumineuses sur fond noir.
		// Tres contraste pour etre clairement visible meme avec autres lumieres.
		static const char *NkFormatMs(float32 ms) {
			static char b[32];
			std::snprintf(b, sizeof(b), "%.3f", ms);
			return b;
		}

		static NkTexHandle CreateLanternCubeCookie(NkTextureLibrary *texLib, NkIDevice *dev) {
			const uint32 S = 128;
			NkTextureCreateDesc d;
			d.width = S;
			d.height = S;
			d.depth = 1;
			d.format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
			d.isCubemap = true;
			d.mipLevels = 1;
			d.debugName = "Demo3D_LanternCube";
			NkTexHandle tex = texLib->Create(d);
			if (!tex.IsValid())
				return tex;

			std::vector<uint8_t> pixels(S * S * 4);
			for (uint32 face = 0; face < 6; face++) {
				for (uint32 y = 0; y < S; y++) {
					for (uint32 x = 0; x < S; x++) {
						// X pattern : bright si proche d'une diagonale (epaisseur 8 px)
						float dx = float(x) - S * 0.5f;
						float dy = float(y) - S * 0.5f;
						float diag1 = std::abs(dx - dy); // diagonale slash
						float diag2 = std::abs(dx + dy); // diagonale antislash
						bool onCross = diag1 < 8.f || diag2 < 8.f;
						// Trou central toujours brillant (faisceau "principal")
						float r = std::sqrt(dx * dx + dy * dy);
						bool centerHole = r < S * 0.10f;
						uint8_t v = (onCross || centerHole) ? 255 : 0; // contraste max
						uint32 idx = (y * S + x) * 4;
						pixels[idx + 0] = v;
						pixels[idx + 1] = v;
						pixels[idx + 2] = v;
						pixels[idx + 3] = 255;
					}
				}
				dev->WriteTextureRegion(texLib->GetRHIHandle(tex), pixels.data(), 0, 0, 0, S, S, 1, 0, face);
			}
			return tex;
		}

		// Genere un cookie procedural 256x256 RGBA : motif "window bars".
		// Barres + bordure noires (~12% de transmittance), centre/cellules blanches.
		static NkTexHandle CreateWindowCookie(NkTextureLibrary *texLib) {
			const uint32 W = 256, H = 256;
			std::vector<uint8_t> pixels(W * H * 4);
			for (uint32 y = 0; y < H; y++) {
				for (uint32 x = 0; x < W; x++) {
					bool barV = (x % 64) < 8;
					bool barH = (y % 64) < 8;
					bool border = (x < 8 || x >= W - 8 || y < 8 || y >= H - 8);
					uint8_t v = (barV || barH || border) ? 30 : 255;
					uint32 idx = (y * W + x) * 4;
					pixels[idx + 0] = v;
					pixels[idx + 1] = v;
					pixels[idx + 2] = v;
					pixels[idx + 3] = 255;
				}
			}
			NkTextureCreateDesc d;
			d.pixels = pixels.data();
			d.width = W;
			d.height = H;
			d.mipLevels = 1;
			d.format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
			d.debugName = "Demo3D_WindowCookie";
			return texLib->Create(d);
		}

		// Phase H : test de la pipeline texture file-based.
		//
		// Genere (si absent) un fichier PNG procedural "test_pattern.png" 256x256
		// contenant un motif damier color (4 quadrants RGB + bordures), puis le
		// charge via NkTextureLibrary::Load(). Demontre toute la chaine :
		//   1. NkImage::Alloc + SavePNG  -> ecriture disque
		//   2. NkTextureLibrary::Load    -> decode PNG + upload GPU + mip chain
		//   3. retourne un NkTexHandle utilisable comme tout autre texture.
		//
		// Le fichier est genere dans Resources/NKRenderer/Textures/Defaults/
		// (relativement au CWD ou au repo). On essaie d'abord ce chemin, sinon
		// fallback sur le CWD. La premiere execution genere le fichier ; les
		// suivantes le lisent. Si ecriture echoue (permissions / dir inexistant),
		// on retourne false et l'init utilise le cookie procedural.
		static const char *kPhaseHTestPathPrimary = "Resources/NKRenderer/Textures/Defaults/test_pattern.png";
		static const char *kPhaseHTestPathFallback = "test_pattern.png";

		static bool GenerateTestPatternPNG(const char *outPath) {
			// Verifie d'abord s'il existe deja (skip si present).
			if (FILE *f = ::fopen(outPath, "rb")) {
				::fclose(f);
				return true;
			}

			const int32 W = 256, H = 256;
			NkImage img = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (!img.IsValid()) {
				return false;
			}

			uint8_t *px = img.Pixels();
			const int32 stride = img.Stride();
			for (int32 y = 0; y < H; ++y) {
				uint8_t *row = px + (size_t)y * stride;
				for (int32 x = 0; x < W; ++x) {
					// 4 quadrants : rouge / vert / bleu / jaune.
					bool right = (x >= W / 2);
					bool bottom = (y >= H / 2);
					uint8_t r = (!right && !bottom) || (right && bottom) ? 255 : 0;
					uint8_t g = (right && !bottom) || (right && bottom) ? 255 : 0;
					uint8_t b = (!right && bottom) ? 255 : 0;
					// Damier 16x16 pour valider qu'on lit bien le PNG (et pas un
					// buffer noir/blanc).
					bool ck = ((x / 16) ^ (y / 16)) & 1;
					if (ck) {
						r = (uint8_t)(r * 0.6f);
						g = (uint8_t)(g * 0.6f);
						b = (uint8_t)(b * 0.6f);
					}
					// Bordure noire 4px pour visualiser les bords.
					bool border = (x < 4 || x >= W - 4 || y < 4 || y >= H - 4);
					if (border) {
						r = g = b = 0;
					}
					row[x * 4 + 0] = r;
					row[x * 4 + 1] = g;
					row[x * 4 + 2] = b;
					row[x * 4 + 3] = 255;
				}
			}
			bool ok = img.SavePNG(outPath);
			return ok;
		}

		// Helper d'affichage : nom court de PCFMode
		static const char *PcfModeName(NkPCFMode m) {
			switch (m) {
				case NkPCFMode::NK_PCFMode_None:
					return "NONE";
				case NkPCFMode::NK_PCFMode_PCF3_X3:
					return "PCF3x3";
				case NkPCFMode::NK_PCFMode_PCF5_X5:
					return "PCF5x5";
				case NkPCFMode::NK_PCFMode_Poisson:
					return "POISSON";
				case NkPCFMode::NK_PCFMode_PCSS:
					return "PCSS";
			}
			return "?";
		}

		// ⚠️ UN RÉGLAGE QUI NE PREND PAS, EN SILENCE (mesuré le 2026-09-14).
		// Sur un Windows **fr-FR**, `$env:NK_VEHICLE_MU = 0.90` en PowerShell écrit
		// la chaîne « 0,9 » — avec une VIRGULE, parce que l'affectation d'un NOMBRE
		// passe par la culture courante. `std::atof("0,9")` s'arrête au séparateur et
		// rend **0.0** : la variable ne fait rien, et rien ne le dit.
		// Constaté en lançant la commande que j'allais documenter : `mu` restait à
		// 0,4000 et le braquage à 0,00 alors que la ligne semblait juste.
		// On accepte donc la virgule. `$env:VAR = "0.90"` (guillemets) marchait déjà.
		// Et chaque banc ÉCHO sa valeur : un réglage qui ne prend pas doit SE VOIR.
		static float32 NkEnvFloat(const char *nom, float32 defaut) {
			const char *v = std::getenv(nom);
			if (!v || !v[0])
				return defaut;
			char net[64];
			uint32 k = 0;
			for (; v[k] && k < 63u; ++k)
				net[k] = (v[k] == ',') ? '.' : v[k];
			net[k] = '\0';
			return (float32)std::atof(net);
		}

		// ═══════════════════════════════════════════════════════════════════
		//  LA TABLE TOUCHE -> CONSIGNE (2026-09-14)
		//
		//  Rodolf a pilote et signale que GAUCHE et DROITE sont inversees. Aucun
		//  de mes huit bancs ne pouvait l'attraper : ils partent TOUS d'une
		//  consigne de braquage DEJA SIGNEE, jamais de la touche. La chaine
		//  physique est juste et elle est branchee a l'envers a son premier
		//  maillon.
		//
		//  Ces deux constantes sont ce maillon. Le clavier les ecrit, le banc 9
		//  les relit -- il ne SIMULE aucune touche, il lit la meme table.
		// ═══════════════════════════════════════════════════════════════════
		// Le plus grand numero de banc. Ecrit ICI, lu par le parseur : ajouter un
		// banc sans bouger cette ligne le rend injoignable, et en silence.
		static constexpr int kVehBancMax = 10;

		static constexpr float32 kSteerGauche = -1.f;
		static constexpr float32 kSteerDroite = +1.f;

		// ⚠️ ELARGIE LE 14/09 AUX TROIS ENTREES. La table ci-dessus ne couvrait que
		// le BRAQUAGE : l'accelerateur et le frein restaient traduits a l'interieur
		// du bloc clavier, en un seul exemplaire que AUCUN banc ne pouvait lire.
		// C'est exactement le defaut d'hier, sur les deux autres entrees.
		// Les cinq touches de conduite, en bits. Un banc ecrit ce masque A LA MAIN ;
		// le clavier l'assemble depuis IsKeyDown. Aucune touche n'est simulee : c'est
		// la TABLE qui est partagee, pas la frappe.
		enum : uint32 {
			kToucheGauche = 1u << 0,
			kToucheDroite = 1u << 1,
			kToucheHaut = 1u << 2,
			kToucheBas = 1u << 3,
			kToucheEspace = 1u << 4
		};

		// LE MAILLON. Tout ce qui traduit une touche en consigne est ICI et nulle
		// part ailleurs. Le clavier appelle, le banc 10 appelle. S'il en existait
		// deux exemplaires, un banc vert ne prouverait rien sur l'autre.
		static void Demo3D_ToucheVersConsigne(uint32 m, float32 *steer, float32 *thr, float32 *brk) noexcept {
			*steer = 0.f;
			*thr = 0.f;
			*brk = 0.f;
			if (m & kToucheGauche)
				*steer += kSteerGauche;
			if (m & kToucheDroite)
				*steer += kSteerDroite;
			if (m & kToucheHaut)
				*thr += 1.f;
			if (m & kToucheBas)
				*thr -= 1.f;
			if (m & kToucheEspace)
				*brk = 1.f;
		}

		// ═══════════════════════════════════════════════════════════════════
		//  LA TRANSFORMATION DE LA ROUE -- UN SEUL ENDROIT, UNE SEULE VERITE
		//
		//  Rodolf a vu les roues pencher a droite pendant que la voiture tournait
		//  a gauche. Ce n'etait PAS une compensation a retirer : le rendu
		//  RE-DERIVAIT la direction de la roue a partir du scalaire `steerAngle`
		//  autour d'un axe ECRIT EN DUR ({0,1,0}), tandis que la physique la
		//  derivait de `right`. Deux verites pour la meme chose ; elles ne
		//  coincidaient que tant que `NkQuat::Right()` rendait +X.
		//  Mesure : produit scalaire des deux directions = **+0,6027** a 26,65 deg
		//  et **+0,3743** a 34,19 deg -- soit cos(2*angle), la signature exacte
		//  d'un miroir.
		//
		//  ⚠️ ON N'A PAS AJOUTE DE SIGNE MOINS. La roue se construit depuis
		//  `w.steerFwd`, la direction que la PHYSIQUE utilise, sans angle et sans
		//  axe : il n'y a plus de second chemin ou une convention puisse diverger.
		//  Le banc lit CETTE fonction, pas une copie.
		// ═══════════════════════════════════════════════════════════════════
		static NkMat4f Demo3D_TransfoRoue(const NkVec3f &centre, const NkVec3f &steerFwd, const NkVec3f &up,
										  float32 roulement) {
			auto norme = [](const NkVec3f &v) {
				const float32 l = std::sqrt(v.Dot(v));
				return (l > 1e-8f) ? v * (1.f / l) : NkVec3f{0.f, 0.f, 1.f};
			};
			const NkVec3f eZ = norme(steerFwd);		// avant de la roue = celui de la physique
			const NkVec3f eX = norme(up.Cross(eZ)); // essieu (le maillage a son axe sur X)
			const NkVec3f eY = norme(eZ.Cross(eX)); // re-orthonormalise
			const float32 cs = std::cos(roulement), sn = std::sin(roulement);
			const NkVec3f cY = eY * cs + eZ * sn; // roulement AUTOUR DE L'ESSIEU
			const NkVec3f cZ = eZ * cs - eY * sn;
			NkMat4f M = NkMat4f::Identity();
			M[0][0] = eX.x;
			M[0][1] = eX.y;
			M[0][2] = eX.z;
			M[1][0] = cY.x;
			M[1][1] = cY.y;
			M[1][2] = cY.z;
			M[2][0] = cZ.x;
			M[2][1] = cZ.y;
			M[2][2] = cZ.z;
			M[3][0] = centre.x;
			M[3][1] = centre.y;
			M[3][2] = centre.z;
			return M;
		}

		bool Demo3D_Init(DemoCtx &ctx) {
			auto *st = new Demo3DState();
			ctx.userData = st;

			auto *meshSys = ctx.renderer->GetMeshSystem();

			// ── SONDE VFX (2026-09-03) — « est-ce que les particules RENDENT ? » ──
			// Six appelants reels de NkVFXSystem, ZERO demo active qui emette (les 4
			// CreateEmitter du depot sont dans Demo06_10.cpp.legacy, retire le 08/05).
			// Le code existe et il est appele -- ca ne prouve pas une image. Cette
			// sonde en fabrique une, sous NK_VFX_PROBE=1 seulement : aucun effet
			// pour quiconque ne pose pas la variable. Pas de texture : le champ
			// NkEmitterDesc::texture n est lu nulle part dans NkVFXSystem.cpp (mesure).
			// ── SONDE VEHICULE (2026-09-04) — Rodolf veut VOIR la voiture rouler ──
			// Sous NK_VEHICLE_PROBE=1 seulement. La surface, telle que la conception
			// l'ecrit : un monde, un sol, une voiture, quatre roues, SetInput.
			// ═══════════════════════════════════════════════════════════════════
			//  NK_OBB_PROBE=1 : L'OBB GEANT, SANS LE VEHICULE (2026-09-13)
			//
			//  Mesure a expliquer : sur un sol INCLINE, la voiture est projetee a
			//  15 km au premier contact, et la distance d'ejection suit la
			//  demi-taille du sol (200 m -> rien ; 2 000 -> -1 480 ; 20 000 ->
			//  -15 285). Un ecart proportionnel a une DIMENSION designe un calcul
			//  qui utilise une dimension la ou il faudrait une position relative.
			//
			//  ⚠️ CETTE SONDE N'A PAS DE VEHICULE : une simple caisse lachee sur le
			//  sol incline. Si le defaut survit, tout NkVehicle sort du champ des
			//  suspects ; s'il disparait, c'est moi qu'il faut regarder. Aucune
			//  image n'est necessaire -- tout se passe ici, a l'init.
			if (const char *op = std::getenv("NK_OBB_PROBE"); op && op[0] == '1') {
				using namespace nkentseu::physics;
				std::fprintf(stderr, "[OBB SONDE] caisse 1x1x1 (100 kg) lachee de 0,5 m sur un sol incline, "
									 "SANS vehicule. 600 pas a 1/60 s.\n");
				static const float32 kTailles[] = {200.f, 800.f, 2000.f, 8000.f, 20000.f};
				static const float32 kAngles[] = {5.f, 10.f, 20.f, -10.f};
				// ── TROISIEME ETAGE : LE MEME SOL, MAIS AVEC UN VEHICULE ────────
				// La caisse lachee ne reproduit rien, le rayon de roue est exact a
				// toutes les tailles. Il reste a savoir si c'est le VEHICULE qui
				// reveille le defaut -- et, si oui, lequel de ses ingredients.
				// Meme sol, meme pente, aucune image : tout ici.
				for (uint32 gg = 0; gg < 2u; ++gg)
					for (uint32 ia = 0; ia < 4u; ++ia) {
						for (uint32 it = 0; it < 5u; ++it) {
							const float32 th = kAngles[ia] / 57.29578f, S = kTailles[it];
							NkPhysicsWorld w;
							w.SetGravity({0.f, -9.81f, 0.f});
							NkBodyDef g;
							g.type = NkBodyType::NK_BodyType_Static;
							const float32 c = std::cos(th), sn = std::sin(th);
							g.orientation = NkQuatf(NkAngle::FromRad(-th), NkVec3f{1.f, 0.f, 0.f});
							g.position = {0.f, -0.5f * c, 0.5f * sn};
							collision::NkShape fg = collision::NkShape::Box3D(g.position, {S, 0.5f, S});
							fg.orientation = g.orientation;
							w.CreateBody(g, fg);
							// DEUX GEOMETRIES. Celle du repli (caisse cubique, ancres au BAS de
							// la caisse, rayon 0,35) laisse 58 cm entre le bas du chassis et le
							// sol. Celle que le FBX DERIVE n'en laisse que **6,8 cm** : ses
							// ancres sont a -0,026, pres du CENTRE de la caisse, et son rayon
							// vaut 0,476. Si seule la seconde casse, le coupable est le contact
							// CHASSIS/sol, ni la roue ni la taille du sol.
							const bool geoFbx = (gg == 1u);
							NkVehicle veh(w);
							if (geoFbx) {
								veh.SetChassisBox({0.f, 1.f, 0.f}, {1.020f, 0.667f, 2.200f}, 1200.f);
								veh.AddWheel({0.990f, -0.026f, -1.608f}, NkWheel::kPowered);
								veh.AddWheel({-0.990f, -0.026f, -1.608f}, NkWheel::kPowered);
								veh.AddWheel({0.840f, -0.026f, 1.618f}, NkWheel::kSteered);
								veh.AddWheel({-0.840f, -0.026f, 1.618f}, NkWheel::kSteered);
								veh.Tuning().wheelRadius = 0.476f;
							} else {
								veh.SetChassisBox({0.f, 1.f, 0.f}, {0.9f, 0.5f, 2.2f}, 1200.f);
								veh.AddWheel({-0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
								veh.AddWheel({0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
								veh.AddWheel({-0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
								veh.AddWheel({0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
							}
							if (auto *bb2 = w.GetBody(veh.Chassis()))
								bb2->orientation = g.orientation;
							// PLEIN GAZ : c'est ce que le banc 5 fait quand il explose, et c'est
							// le dernier ingredient que cette sonde isolee n'avait pas.
							veh.SetInput(0.f, 1.f, 0.f);
							uint32 pasFou = 0;
							NkVec3f avant{}, apres{};
							for (uint32 k = 0; k < 600u; ++k) {
								const NkVec3f p0v = w.GetBody(veh.Chassis())->position;
								w.Step(1.f / 60.f);
								const NkVec3f p1v = w.GetBody(veh.Chassis())->position;
								const NkVec3f dd = p1v - p0v;
								if (!pasFou && std::sqrt(dd.Dot(dd)) > 10.f) {
									pasFou = k + 1u;
									avant = p0v;
									apres = p1v;
								}
							}
							const NkVec3f fin = w.GetBody(veh.Chassis())->position;
							if (pasFou)
								std::fprintf(
									stderr,
									"[OBB VEHIC] geo %s, pente %+6.1f deg, demi-sol %6.0f m : EJECTE au pas %u -- "
									"(%.2f, %.2f, %.2f) -> (%.2f, %.2f, %.2f) ; dx/demi-taille = %+.5f\n",
									geoFbx ? "FBX " : "cube", kAngles[ia], S, pasFou, avant.x, avant.y, avant.z,
									apres.x, apres.y, apres.z, apres.x / S);
							else
								std::fprintf(
									stderr,
									"[OBB VEHIC] geo %s, pente %+6.1f deg, demi-sol %6.0f m : SAIN -- position finale "
									"(%.3f, %.3f, %.3f)\n",
									geoFbx ? "FBX " : "cube", kAngles[ia], S, fin.x, fin.y, fin.z);
						}
					}
				for (uint32 ia = 0; ia < 4u; ++ia) {
					for (uint32 it = 0; it < 5u; ++it) {
						const float32 th = kAngles[ia] / 57.29578f, S = kTailles[it];
						NkPhysicsWorld w;
						w.SetGravity({0.f, -9.81f, 0.f});
						NkBodyDef g;
						g.type = NkBodyType::NK_BodyType_Static;
						const float32 c = std::cos(th), sn = std::sin(th);
						g.orientation = NkQuatf(NkAngle::FromRad(-th), NkVec3f{1.f, 0.f, 0.f});
						g.position = {0.f, -0.5f * c, 0.5f * sn};
						collision::NkShape fg = collision::NkShape::Box3D(g.position, {S, 0.5f, S});
						fg.orientation = g.orientation;
						w.CreateBody(g, fg);
						NkBodyDef d;
						d.type = NkBodyType::NK_BodyType_Dynamic;
						d.position = {0.f, 0.5f, 0.f};
						d.orientation = g.orientation; // posee a plat SUR la pente
						d.material.density = 100.f;	   // 1 m3
						collision::NkShape fd = collision::NkShape::Box3D(d.position, {0.5f, 0.5f, 0.5f});
						fd.orientation = d.orientation;
						const NkBodyId id = w.CreateBody(d, fd);
						uint32 pasFou = 0;
						NkVec3f avant{}, apres{};
						for (uint32 k = 0; k < 600u; ++k) {
							const NkVec3f p0b = w.GetBody(id)->position;
							w.Step(1.f / 60.f);
							const NkVec3f p1b = w.GetBody(id)->position;
							const NkVec3f dd = p1b - p0b;
							if (!pasFou && std::sqrt(dd.Dot(dd)) > 10.f) {
								pasFou = k + 1u;
								avant = p0b;
								apres = p1b;
							}
						}
						// ── LE RAYCAST, ISOLE ──────────────────────────────────
						// La caisse lachee ne reproduit rien : le seul chemin que le
						// vehicule emprunte EN PLUS vers ce sol est le RAYON de roue.
						// Et la suspension applique sa force AU POINT TOUCHE :
						// `ApplyForceAtPoint(n * Fs, hit.point)` -> le bras de levier
						// est (hit.point - position). Un point touche a 15 km donne un
						// couple colossal pour une force ordinaire -- ce qui expliquerait
						// une ejection PROPORTIONNELLE a la demi-taille.
						{
							collision::NkRay3D r;
							r.origin = {0.f, 1.f, 0.f};
							r.dir = {0.f, -1.f, 0.f};
							r.maxT = 5.f;
							NkBodyId hb = NK_INVALID_BODY;
							collision::NkRayHit3D hh;
							const bool touche = w.Raycast(r, hb, hh, 0xFFFFFFFFu);
							std::fprintf(stderr,
										 "[OBB RAYON]  pente %+6.1f deg, demi-sol %6.0f m : touche=%d t=%.4f "
										 "point=(%.3f, %.3f, %.3f) normale=(%.4f, %.4f, %.4f)\n",
										 kAngles[ia], S, (int)touche, touche ? hh.t : -1.f, hh.point.x, hh.point.y,
										 hh.point.z, hh.normal.x, hh.normal.y, hh.normal.z);
						}
						const NkVec3f fin = w.GetBody(id)->position;
						if (pasFou)
							std::fprintf(stderr,
										 "[OBB SONDE] pente %+6.1f deg, demi-sol %6.0f m : EJECTEE au pas %u -- "
										 "(%.2f, %.2f, %.2f) -> (%.2f, %.2f, %.2f) ; dx/demi-taille = %+.5f\n",
										 kAngles[ia], S, pasFou, avant.x, avant.y, avant.z, apres.x, apres.y, apres.z,
										 apres.x / S);
						else
							std::fprintf(stderr,
										 "[OBB SONDE] pente %+6.1f deg, demi-sol %6.0f m : SAINE -- position finale "
										 "(%.3f, %.3f, %.3f)\n",
										 kAngles[ia], S, fin.x, fin.y, fin.z);
					}
				}
			}
			if (const char *vp = std::getenv("NK_VEHICLE_PROBE"); vp && vp[0] == '1') {
				using namespace nkentseu::physics;
				// NK_VEHICLE_HZ=<n> : le PAS FIXE du monde (defaut 60). C'est le seul
				// moyen de distinguer une erreur d'integration d'un couple reel : a
				// duree PHYSIQUE egale, un couple reel donne la meme derive, une
				// accumulation numerique non. Le constructeur prend deja la config --
				// rien a ajouter a NKPhysics pour poser la question.
				NkPhysicsConfig cfgVeh;
				if (const char *hz = std::getenv("NK_VEHICLE_HZ"); hz && hz[0]) {
					const float32 f = NkEnvFloat("NK_VEHICLE_HZ", 60.f);
					if (f > 1.f)
						cfgVeh.fixedTimeStep = 1.f / f;
					cfgVeh.maxSubSteps = 64; // sinon un pas plus fin est tronque par le garde-fou
				}
				// NK_VEHICLE_SUBSTEPS=<n> : sous-pas INTERNES par Step. Le vehicule ne voit
				// que h = fixedTimeStep / subSteps : deux chemins menent au meme h, et
				// c est ce qui permet de demander si le vrai parametre est la FREQUENCE
				// d Advance ou le PAS vu par le vehicule.
				if (const char *ss = std::getenv("NK_VEHICLE_SUBSTEPS"); ss && ss[0]) {
					const int32 n = (int32)std::atoi(ss);
					if (n > 1)
						cfgVeh.subSteps = n;
				}
				st->vehWorld = new NkPhysicsWorld(cfgVeh);
				st->vehWorld->SetGravity({0.f, -9.81f, 0.f});
				NkBodyDef sol;
				sol.type = NkBodyType::NK_BodyType_Static;
				sol.position = {0.f, -0.5f, 0.f};
				sol.orientation = NkQuatf::Identity();
				// ⚠️ LA TAILLE DU SOL EST UN INSTRUMENT, PAS UN DECOR (mesure du 13/09).
				// Le sol mesurait 400 x 400 m. Au banc 2 (plein gaz continu) la voiture
				// atteignait le bord a z = 200 m en 14,96 s, SORTAIT DE LA PISTE et
				// tombait dans le vide : le « palier a 108 m/s » qu'on prenait pour une
				// vitesse de pointe etait la VITESSE LIMITE D'UN CORPS EN CHUTE (0 roue
				// au sol, somme des forces de suspension = 0,0 N). Une piste trop courte
				// ne rend pas une mesure imprecise : elle rend la mesure d'autre chose.
				// 90 s a ~114 m/s demandent ~10 km ; on en met 20.
				const float32 demiSol = [] {
					const char *e = std::getenv("NK_VEHICLE_SCENARIO");
					// ⚠️ Le banc 5 (pentes) roule EN LIGNE DROITE lui aussi : 15 s de plein
					// gaz couvrent 203 m, donc il sortait d'un sol de 400 m exactement
					// comme le banc 2 avant Q3 -- et ses phases « roue libre » mesuraient
					// une CHUTE a 70 m/s. Le piege que j'avais nomme, retombe dedans sur
					// un banc NEUF : la taille du sol suit le BANC, pas l'habitude.
					// NK_VEHICLE_SOL=<demi-taille> : pour demander si un OBB GEANT est en
					// cause quand la voiture est projetee a 15 km au premier contact.
					if (const char *so = std::getenv("NK_VEHICLE_SOL"); so && so[0])
						return NkEnvFloat("NK_VEHICLE_SOL", 200.f);
					// ⚠️ MEME CORRECTION : ce test lisait lui aussi e[0]. « LA TAILLE DU
					// SOL SUIT LE BANC » -- encore faut-il que le banc soit lu en entier.
					// Les bancs de LIGNE DROITE (2 pointe, 5 pentes, 10 poussee) ont besoin
					// d'une piste de 40 km : sinon la voiture sort du sol et « sature » en
					// CHUTE LIBRE. C'est le piege dans lequel je suis tombe trois fois.
					const int nb = (e && e[0]) ? std::atoi(e) : 0;
					return (nb == 2 || nb == 5 || nb == 10) ? 20000.f : 200.f;
				}();
				// NK_VEHICLE_PENTE=<degres> : le sol s'incline. Le contrat de CreateBody
				// veut la forme en repere MONDE et la pose la tourne ensuite ; la normale
				// du plan devient (0, cos, -sin) pour une rotation de -theta autour de X,
				// donc +Z MONTE. On descend la caisse d'une demi-epaisseur LE LONG DE SA
				// NORMALE pour que la face superieure passe exactement par l'origine.
				if (const char *pe = std::getenv("NK_VEHICLE_PENTE"); pe && pe[0])
					st->vehPente = NkEnvFloat("NK_VEHICLE_PENTE", 0.f) / 57.29578f;
				if (std::fabs(st->vehPente) > 1e-5f) {
					const float32 c = std::cos(st->vehPente), sn = std::sin(st->vehPente);
					sol.orientation = NkQuatf(NkAngle::FromRad(-st->vehPente), NkVec3f{1.f, 0.f, 0.f});
					sol.position = {0.f, -0.5f * c, 0.5f * sn};
				}
				// ⚠️ LA FORME MONDE DOIT PORTER LA ROTATION ELLE-MEME.
				// `CreateBody` recoit la forme en repere MONDE et en deduit la forme de
				// REPOS en la ramenant par l'inverse de la pose ; a la simulation elle la
				// retransforme (`s.orientation = q * rest.orientation`). Donner une forme
				// SANS orientation avec un corps ORIENTE fait donc s'annuler les deux : le
				// sol restait axe sur les axes, normale de contact (0, 1, 0), pente LUE
				// 0,000 deg pour une consigne de 10. Le raycast, lui, honore bien
				// l'orientation (NkRayOBB3D) -- le defaut etait dans MON appel, pas dans
				// NKCollision. C'est le controle de normale qui l'a dit ; sans lui j'aurais
				// publie des « mesures de pente » prises sur un sol plat.
				collision::NkShape formeSol = collision::NkShape::Box3D(sol.position, {demiSol, 0.5f, demiSol});
				formeSol.orientation = sol.orientation;
				st->vehWorld->CreateBody(sol, formeSol);
				st->vehDemiSol = demiSol; // la condition d'essai se releve, elle ne se suppose pas
				// ── LE MUR (banc 7) ─────────────────────────────────────────────
				// Cree ICI, depuis la demo, par CreateBody : NKPhysics et NKCollision
				// ne sont pas touches. NK_VEHICLE_MUR=<z> (0 = pas de mur, c'est le
				// volet negatif), NK_VEHICLE_MUREP=<demi-epaisseur>.
				if (const char *mz = std::getenv("NK_VEHICLE_MUR"); mz && mz[0])
					st->vehMurZ = NkEnvFloat("NK_VEHICLE_MUR", 0.f);
				if (const char *me = std::getenv("NK_VEHICLE_MUREP"); me && me[0])
					st->vehMurEp = NkEnvFloat("NK_VEHICLE_MUREP", 0.5f);
				if (st->vehMurZ != 0.f) {
					NkBodyDef mur;
					mur.type = NkBodyType::NK_BodyType_Static;
					mur.position = {-4.f, 2.f, st->vehMurZ}; // meme x que startPos, declare plus bas
					mur.orientation = NkQuatf::Identity();
					collision::NkShape fm = collision::NkShape::Box3D(mur.position, {10.f, 2.f, st->vehMurEp});
					fm.orientation = mur.orientation;
					st->vehWorld->CreateBody(mur, fm);
					// ⚠️ LA CONDITION D'ESSAI SE VERIFIE, elle ne se suppose pas : un
					// rayon horizontal doit trouver la face avant la ou on la croit, avec
					// la normale qu'on croit. C'est exactement ce qui a demasque la pente
					// qui n'existait pas.
					collision::NkRay3D rm;
					rm.origin = {-4.f, 1.f, st->vehMurZ - 20.f};
					rm.dir = {0.f, 0.f, 1.f};
					rm.maxT = 30.f;
					NkBodyId hbm = NK_INVALID_BODY;
					collision::NkRayHit3D hm;
					const bool tm = st->vehWorld->Raycast(rm, hbm, hm, 0xFFFFFFFFu);
					// ⚠️ L'ATTENDU SE CALCULE. Il etait ecrit « 19,5000 » EN DUR, et il est
					// devenu faux des que le mur a change d'epaisseur -- le controle affichait
					// « t=19,9000 (attendu 19,5000) » sur un montage parfaitement correct.
					// Un attendu constant dans un message se perime sans prevenir, et c'est
					// la meme famille que la serie coherente qui ne mesure pas ce qu'on croit :
					// le controle doit se deduire de la condition d'essai, pas la repeter.
					const float32 tAttendu = 20.f - st->vehMurEp;
					std::fprintf(stderr,
								 "[VEHICULE MUR] centre z=%.2f, demi-epaisseur %.3f m -> face avant attendue a "
								 "z=%.3f\n"
								 "[VEHICULE MUR] CONTROLE : touche=%d t=%.4f (attendu %.4f) point=(%.3f, %.3f, %.3f) "
								 "normale=(%.4f, %.4f, %.4f) (attendue 0, 0, -1)\n",
								 st->vehMurZ, st->vehMurEp, st->vehMurZ - st->vehMurEp, (int)tm, tm ? hm.t : -1.f,
								 tAttendu, hm.point.x, hm.point.y, hm.point.z, hm.normal.x, hm.normal.y, hm.normal.z);
				}
				std::fprintf(stderr, "[VEHICULE PISTE] sol %.0f x %.0f m (demi-taille %.0f m)\n", 2.f * demiSol,
							 2.f * demiSol, demiSol);
				st->veh = new NkVehicle(*st->vehWorld);
				st->vehBanc = [] {
					// ⚠️ CORRIGE LE 14/09. Cette ligne lisait `e[0] - '0'` : UN SEUL
					// CARACTERE. « 10 » y valait donc 1 -- le banc 1, silencieusement,
					// avec le nom du banc 10 sur la ligne de commande et aucune erreur.
					// Un chiffre a deux caracteres n'est pas une extension du probleme,
					// c'est la meme famille que les attendus qui voyagent sans leur
					// condition : la valeur est acceptee, tronquee, et rien ne le dit.
					const char *e = std::getenv("NK_VEHICLE_SCENARIO");
					const int n = (e && e[0]) ? std::atoi(e) : 0;
					return (n >= 1 && n <= kVehBancMax) ? (uint32)n : 0u;
				}();
				st->vehScenario = st->vehBanc != 0u;
				if (const char *cf = std::getenv("NK_VEHICLE_CAM"); cf && cf[0] == '0')
					st->vehCamFollow = false; // volet NEGATIF de v2 : camera figee
				// ═══════════════════════════════════════════════════════════════
				//  LE VRAI CORPS (2026-09-13) — Futuristic_Car_2.1_fbx.fbx.
				//
				//  ⚠️ CE QUE LE CHARGEUR NE FAIT PAS, ET QU'IL FAUT FAIRE ICI :
				//  `renderer::LoadFBX` remplit `out.nodes` (TRS de chaque Model) mais
				//  n'APPLIQUE PAS ces transforms a la geometrie statique (cf. l'entete
				//  de NkFBXLoader.h). Ce modele a 15 Geometry placees par 16 Model :
				//  le maillage fusionne brut est donc un TAS a l'origine, couche sur
				//  le flanc (boite mesuree 2,488 x 7,096 x 2,087 -- la longueur sur Y).
				//  Le noeud racine `Car_Con_Box` porte Lcl Rotation = (-90, 0, 0) :
				//  la geometrie est Z-up, redressee par le noeud. On assemble donc
				//  soi-meme, puis on MESURE la boite obtenue au lieu de la supposer.
				//
				//  ⚠️ `Resources/Models/car.glb` est un LEURRE : 168 octets, JSON
				//  « NK low placeholder », `"primitives":[{}]`, maillage VIDE. Il
				//  donnerait une voiture INVISIBLE qu'on prendrait pour un defaut de
				//  rendu. On ne le charge jamais.
				//
				//  Ce qui est RENDU et ce qui est un proxy de rig : mesure par le
				//  MATERIAU, pas par le nom. Les 5 pieces dont le materiau s'appelle
				//  « box » (Car_Con_Box + les quatre *_Wheel_Force_*) sont les
				//  volumes de commande de l'addon voiture ; les 10 autres portent
				//  Futuristic_Car / _black / _glass. Seules ces 10 sont dessinees.
				// ═══════════════════════════════════════════════════════════════
				const NkVec3f startPos = {-4.f, 1.15f, -3.f};
				bool poseDepuisModele = false;
				NkVec3f halfEx = {0.9f, 0.5f, 2.2f}; // repli : la caisse cubique d'avant
				NkVec3f ancre[4] = {
					{-0.8f, -0.5f, 1.3f}, {0.8f, -0.5f, 1.3f}, {-0.8f, -0.5f, -1.3f}, {0.8f, -0.5f, -1.3f}};
				bool steered[4] = {true, true, false, false};
				{
					static const char *kChemins[] = {"Resources/Models/Futuristic_Car_2.1_fbx.fbx",
													 "../../../../Resources/Models/Futuristic_Car_2.1_fbx.fbx"};
					// Les QUATRE roues rendues, par le nom que l'artiste a donne au Model.
					// (Les noms sont melanges dans le fichier -- « Front_Steering_Mesh_2_R »
					// EST la roue avant droite : mesure, boite ronde en YZ, mince en X,
					// centree sur un des quatre coins. On garde le nom du fichier.)
					static const char *kRoues[4] = {"Back_Wheel_Mesh_1_L", "Back_Wheel_Mesh_1_R",
													"Front_Wheel_Mesh_2_L", "Front_Steering_Mesh_2_R"};
					renderer::NkGLTFMeshData fbx;
					bool charge = false;
					// NK_VEHICLE_NOMODEL=1 : LA MUTATION du volet negatif de v3 -- on refuse
					// de charger le modele, et le repli (cube + 4 spheres) doit se voir ET
					// se DIRE. Un repli silencieux donnerait une voiture invisible qu'on
					// prendrait pour un defaut de rendu. Meme idiome que NK_SPH_NOPRESSURE.
					const bool sansModele = [] {
						const char *e = std::getenv("NK_VEHICLE_NOMODEL");
						return e && e[0] == '1';
					}();
					for (uint32 c = 0; c < 2u && !charge && !sansModele; ++c)
						charge = renderer::LoadFBX(NkString(kChemins[c]), fbx);
					if (!charge || fbx.subMeshes.Empty()) {
						std::fprintf(stderr, "[VEHICULE MODELE] ECHEC (%s) -> on RETOMBE sur le cube + 4 spheres\n",
									 sansModele ? "NK_VEHICLE_NOMODEL=1, mutation demandee"
												: "FBX introuvable ou vide");
					} else {
						// (a) transforms MONDE de chaque noeud (le chargeur ne les applique pas)
						const uint32 nn = (uint32)fbx.nodes.Size();
						NkVector<NkMat4f> gm;
						NkVector<int32> parent;
						gm.Resize(nn);
						parent.Resize(nn);
						for (uint32 i = 0; i < nn; ++i)
							parent[i] = -1;
						for (uint32 i = 0; i < nn; ++i)
							for (uint32 c = 0; c < (uint32)fbx.nodes[i].children.Size(); ++c) {
								const int32 ch = fbx.nodes[i].children[c];
								if (ch >= 0 && ch < (int32)nn)
									parent[(uint32)ch] = (int32)i;
							}
						NkVector<uint8> fait;
						fait.Resize(nn);
						for (uint32 i = 0; i < nn; ++i)
							fait[i] = 0u;
						for (uint32 pass = 0; pass < nn + 1u; ++pass)
							for (uint32 i = 0; i < nn; ++i) {
								if (fait[i])
									continue;
								const int32 p = parent[i];
								if (p >= 0 && !fait[(uint32)p])
									continue;
								const renderer::NkGLTFNode &nd = fbx.nodes[i];
								const NkMat4f loc = nd.hasMatrix ? nd.matrix
																 : NkMat4f::TRS(nd.translation,
																				NkQuatf(nd.rotation.x, nd.rotation.y,
																						nd.rotation.z, nd.rotation.w),
																				nd.scale);
								gm[i] = (p >= 0) ? (gm[(uint32)p] * loc) : loc;
								fait[i] = 1u;
							}
						// (b) cuisson par groupe : 0 = caisse, 1..4 = les quatre roues
						NkVector<renderer::NkVertex3D> gv[5];
						NkVector<uint32> gi[5];
						NkVec3f bmin[5], bmax[5];
						for (uint32 g = 0; g < 5u; ++g) {
							bmin[g] = {1e30f, 1e30f, 1e30f};
							bmax[g] = {-1e30f, -1e30f, -1e30f};
						}
						uint32 ignores = 0;
						uint32 triDirect = 0, triMiroir = 0; // sens des ilots UV (det du jacobien)
						// L'etendue UV : on ne CONCLUT pas « c'est le rendu » sans avoir
						// verifie que les sommets portent bien des coordonnees de texture.
						NkVec2f uvMin = {1e30f, 1e30f}, uvMax = {-1e30f, -1e30f};
						uint32 uvNuls = 0;
						for (uint32 s = 0; s < (uint32)fbx.subMeshes.Size(); ++s) {
							const renderer::NkSubMesh &sm = fbx.subMeshes[s];
							// proxy de rig ? le materiau le dit
							const int32 mi = (s < (uint32)fbx.subMeshMaterial.Size()) ? fbx.subMeshMaterial[s] : -1;
							// ⚠️ MESURE DU 13/09 : le nom d'un materiau sort du chargeur AVEC sa
							// decoration FBX -- l'octet nul puis 0x01 puis « Material » (les
							// sous-mesh, eux, passent par FbxCleanName ; les materiaux non).
							// Comparer a « box » rendait 0 exclusion sur 5 attendues, et la
							// caisse mesurait 3,539 de large au lieu de 3,220 : les cylindres
							// de commande du rig etaient comptes dans le chassis. On coupe donc
							// au premier octet de controle avant de comparer.
							bool proxyDeRig = false;
							if (mi >= 0 && mi < (int32)fbx.materials.Size()) {
								const char *mn = fbx.materials[(uint32)mi].name.CStr();
								uint32 k = 0;
								char net[32] = {0};
								while (mn && mn[k] && (unsigned char)mn[k] >= 0x20u && k < 31u) {
									net[k] = mn[k];
									++k;
								}
								proxyDeRig = (std::strcmp(net, "box") == 0);
							}
							if (proxyDeRig) {
								++ignores;
								continue;
							}
							uint32 grp = 0;
							for (uint32 w = 0; w < 4u; ++w)
								if (sm.name == NkString(kRoues[w]))
									grp = w + 1u;
							int32 ni = -1;
							for (uint32 i = 0; i < nn; ++i)
								if (fbx.nodes[i].name == sm.name) {
									ni = (int32)i;
									break;
								}
							const NkMat4f M = (ni >= 0) ? gm[(uint32)ni] : NkMat4f::Identity();
							for (uint32 ii = 0; ii < sm.indexCount; ++ii) {
								const uint32 vi = fbx.indices[sm.firstIndex + ii] + sm.baseVertex;
								if (vi >= (uint32)fbx.vertices.Size())
									continue;
								renderer::NkVertex3D v = fbx.vertices[vi];
								const NkVec3f p0 = M.TransformPoint(v.pos);
								// ⚠️ NkMat4T::TransformVector NE COMPILE PAS (NkMat.h:994 : elle
								// renvoie un NkVec4 la ou sa signature promet un NkVec3). C'est un
								// modele : personne ne l'avait jamais instanciee, donc l'erreur
								// dormait. On ne touche pas a NKMath depuis ici -- on prend la
								// difference de deux points, ce qui EST la transformation d'une
								// direction pour une transformation affine (et celles-ci le sont :
								// tous les Lcl Scaling du fichier valent 1, mesure).
								const NkVec3f n = M.TransformPoint(v.pos + v.normal) - p0;
								const float32 ln = std::sqrt(n.Dot(n));
								v.pos = p0;
								v.normal = (ln > 1e-8f) ? n * (1.f / ln) : NkVec3f{0.f, 1.f, 0.f};
								if (v.uv.x == 0.f && v.uv.y == 0.f)
									++uvNuls;
								uvMin = {v.uv.x < uvMin.x ? v.uv.x : uvMin.x, v.uv.y < uvMin.y ? v.uv.y : uvMin.y};
								uvMax = {v.uv.x > uvMax.x ? v.uv.x : uvMax.x, v.uv.y > uvMax.y ? v.uv.y : uvMax.y};
								gi[grp].PushBack((uint32)gv[grp].Size());
								gv[grp].PushBack(v);
								bmin[grp] = {v.pos.x < bmin[grp].x ? v.pos.x : bmin[grp].x,
											 v.pos.y < bmin[grp].y ? v.pos.y : bmin[grp].y,
											 v.pos.z < bmin[grp].z ? v.pos.z : bmin[grp].z};
								bmax[grp] = {v.pos.x > bmax[grp].x ? v.pos.x : bmax[grp].x,
											 v.pos.y > bmax[grp].y ? v.pos.y : bmax[grp].y,
											 v.pos.z > bmax[grp].z ? v.pos.z : bmax[grp].z};
							}
						}
						bool complet = !gv[0].Empty();
						for (uint32 g = 1; g < 5u; ++g)
							if (gv[g].Empty())
								complet = false;
						if (!complet) {
							std::fprintf(stderr,
										 "[VEHICULE MODELE] ECHEC : caisse=%u sommets, roues=%u/%u/%u/%u -> on RETOMBE "
										 "sur le cube + 4 spheres\n",
										 (unsigned)gv[0].Size(), (unsigned)gv[1].Size(), (unsigned)gv[2].Size(),
										 (unsigned)gv[3].Size(), (unsigned)gv[4].Size());
						} else {
							// (c) l'ECHELLE, mesuree : on ramene la LONGUEUR de la caisse a 4,4 m
							//     (la longueur du chassis d'origine). Le fichier dit
							//     UnitScaleFactor = 100 (1 unite = 1 m) et la caisse mesure
							//     ~6,96 -> le modele n'est pas a l'echelle d'une vraie voiture.
							const NkVec3f tailleA = bmax[0] - bmin[0];
							const NkVec3f centreA = (bmax[0] + bmin[0]) * 0.5f;
							const float32 kLongueurCible = 4.4f;
							const float32 s = (tailleA.z > 1e-4f) ? (kLongueurCible / tailleA.z) : 1.f;
							// L'AVANT du modele est en -Z (les deux roues directrices y sont),
							// l'avant de la physique est en +Z (le banc : plein gaz -> +Z).
							// D'ou un lacet de 180 deg CUIT dans les sommets : (x,y,z) -> (-x,y,-z).
							const NkVec3f o = {-s * centreA.x, s * centreA.y, -s * centreA.z}; // origine chassis
							auto versChassis = [&](const NkVec3f &p) -> NkVec3f {
								return {-s * p.x - o.x, s * p.y - o.y, -s * p.z - o.z};
							};
							halfEx = tailleA * (s * 0.5f);
							// rayons VISUELS + centres des roues, mesures groupe par groupe
							NkVec3f cw[4];
							float32 sommeR = 0.f;
							for (uint32 w = 0; w < 4u; ++w) {
								const NkVec3f tw = (bmax[w + 1] - bmin[w + 1]) * s;
								const NkVec3f cwa = (bmax[w + 1] + bmin[w + 1]) * 0.5f;
								st->vehWheelVisR[w] = 0.5f * (tw.y > tw.z ? tw.y : tw.z); // l'axe MINCE est X
								sommeR += st->vehWheelVisR[w];
								cw[w] = versChassis(cwa);
							}
							st->vehPhysR = sommeR * 0.25f; // NkVehicleTuning n'a qu'UN rayon
							// Ancres de suspension : X/Z du modele, et un SEUL Y pour les quatre
							// (sinon la caisse reposerait de travers -- les roues avant du modele
							// sont plus petites que les arrieres, 2 rayons pour 1 seul dans la
							// physique). Au repos le centre de roue pend de 2/3 de la course.
							const float32 kRest = 0.35f; // NkVehicleTuning::restLength, valeur par defaut
							float32 yMoy = 0.f;
							for (uint32 w = 0; w < 4u; ++w)
								yMoy += cw[w].y;
							yMoy *= 0.25f;
							for (uint32 w = 0; w < 4u; ++w) {
								ancre[w] = {cw[w].x, yMoy + (2.f / 3.f) * kRest, cw[w].z};
								steered[w] = cw[w].z > 0.f; // +Z = avant : ce sont les roues directrices
							}
							// (d) cuisson finale dans le bon repere + creation des maillages
							for (uint32 g = 0; g < 5u; ++g) {
								const NkVec3f org = (g == 0) ? NkVec3f{0.f, 0.f, 0.f} : cw[g - 1];
								for (uint32 i = 0; i < (uint32)gv[g].Size(); ++i) {
									renderer::NkVertex3D &v = gv[g][i];
									v.pos = versChassis(v.pos) - org;
									v.normal = {-v.normal.x, v.normal.y, -v.normal.z};
									v.uv2 = v.uv;
									v.color = 0xFFFFFFFFu;
								}
								// ── LES TANGENTES (2026-09-13) ──────────────────────────
								// Elles etaient ECRITES EN DUR a (1, 0, 0) -- une constante
								// pour tout le maillage. Une carte de normales se lit dans le
								// repere tangent : avec une tangente constante, ce repere est
								// faux partout sauf par hasard, et la carrosserie se couvre de
								// marbrures qu'on prendrait pour la texture. Mesure visible a
								// la capture du 13/09. Ici chaque sommet appartient a UN SEUL
								// triangle (les indices sont developpes), donc la tangente du
								// triangle EST celle du sommet -- pas de lissage aux aretes,
								// et c'est dit plutot que sous-entendu.
								for (uint32 t3 = 0; t3 + 2 < (uint32)gv[g].Size(); t3 += 3) {
									renderer::NkVertex3D &a3 = gv[g][t3];
									renderer::NkVertex3D &b3 = gv[g][t3 + 1];
									renderer::NkVertex3D &c3 = gv[g][t3 + 2];
									const NkVec3f e1 = b3.pos - a3.pos, e2 = c3.pos - a3.pos;
									const float32 du1 = b3.uv.x - a3.uv.x, dv1 = b3.uv.y - a3.uv.y;
									const float32 du2 = c3.uv.x - a3.uv.x, dv2 = c3.uv.y - a3.uv.y;
									const float32 det = du1 * dv2 - du2 * dv1;
									if (det > 0.f)
										++triDirect;
									else if (det < 0.f)
										++triMiroir;
									NkVec3f T = (std::fabs(det) > 1e-12f) ? (e1 * dv2 - e2 * dv1) * (1.f / det)
																		  : NkVec3f{1.f, 0.f, 0.f};
									renderer::NkVertex3D *tri[3] = {&a3, &b3, &c3};
									for (uint32 k3 = 0; k3 < 3u; ++k3) {
										// Gram-Schmidt contre la normale du sommet : la tangente
										// doit vivre DANS le plan de la surface.
										const NkVec3f n3 = tri[k3]->normal;
										NkVec3f to = T - n3 * n3.Dot(T);
										const float32 lt = std::sqrt(to.Dot(to));
										tri[k3]->tangent = (lt > 1e-8f) ? to * (1.f / lt) : NkVec3f{1.f, 0.f, 0.f};
									}
								}
								renderer::NkMeshDesc md = renderer::NkMeshDesc::Simple(
									renderer::NkVertexLayout::Default3D(), gv[g].Data(), (uint32)gv[g].Size(),
									gi[g].Data(), (uint32)gi[g].Size());
								md.debugName = (g == 0) ? "Vehicule_Caisse" : "Vehicule_Roue";
								if (g == 0)
									st->vehBodyMesh = meshSys->Create(md);
								else
									st->vehWheelMesh[g - 1] = meshSys->Create(md);
							}
							st->vehModel = st->vehBodyMesh.IsValid();
							for (uint32 w = 0; w < 4u; ++w)
								if (!st->vehWheelMesh[w].IsValid())
									st->vehModel = false;
							poseDepuisModele = st->vehModel;
							// ═══════════════════════════════════════════════════════
							//  LA COULEUR (2026-09-13) — MESURER avant de conclure.
							//
							//  La voiture etait grise. Avant d'accuser le rendu, on
							//  demande au chargeur ce qu'il rapporte VRAIMENT : combien
							//  de materiaux, combien d'images DECODEES, et si les
							//  sommets portent des UV. Les trois reponses sont
							//  imprimees ci-dessous, qu'elles soient bonnes ou non.
							//  Si le modele n'avait AUCUNE texture, on poserait des
							//  materiaux credibles EN LE DISANT -- jamais en silence.
							// ═══════════════════════════════════════════════════════
							std::fprintf(
								stderr,
								"[VEHICULE COULEUR] le chargeur rapporte : %u materiau(x), %u image(s), UV des sommets "
								"cuits u[%.3f, %.3f] v[%.3f, %.3f], %u sommets a UV (0,0)\n",
								(unsigned)fbx.materials.Size(), (unsigned)fbx.images.Size(), uvMin.x, uvMax.x, uvMin.y,
								uvMax.y, (unsigned)uvNuls);
							for (uint32 mi2 = 0; mi2 < (uint32)fbx.materials.Size(); ++mi2) {
								const renderer::NkGLTFMaterial &gm = fbx.materials[mi2];
								std::fprintf(
									stderr,
									"[VEHICULE COULEUR]   materiau %u : couleur de base (%.2f, %.2f, %.2f, %.2f), "
									"metal %.2f, rugosite %.2f, images couleur=%d normales=%d emission=%d\n",
									mi2, gm.baseColorFactor.x, gm.baseColorFactor.y, gm.baseColorFactor.z,
									gm.baseColorFactor.w, gm.metallicFactor, gm.roughnessFactor, gm.baseColorImage,
									gm.normalImage, gm.emissiveImage);
							}
							for (uint32 ii2 = 0; ii2 < (uint32)fbx.images.Size(); ++ii2) {
								const renderer::NkGLTFImage &gi2 = fbx.images[ii2];
								std::fprintf(stderr, "[VEHICULE COULEUR]   image %u : uri=%s, decodee=%d, %dx%d\n", ii2,
											 gi2.uri.CStr(), (int)gi2.valid, gi2.valid ? gi2.decoded.Width() : 0,
											 gi2.valid ? gi2.decoded.Height() : 0);
							}
							// Les pixels sont DEJA decodes par le chargeur (NKImage, RGBA8) :
							// on les televerse tels quels au lieu de relire les fichiers.
							// C'est aussi ce qui prouve que la chaine du chargeur marche de
							// bout en bout, et pas seulement que les JPEG existent sur le disque.
							auto televerse = [&](int32 img, bool srgb, const char *nom) -> NkTexHandle {
								NkTexHandle h;
								if (img < 0 || img >= (int32)fbx.images.Size() || !fbx.images[(uint32)img].valid)
									return h;
								NkImage &src = fbx.images[(uint32)img].decoded;
								renderer::NkTextureCreateDesc td;
								td.pixels = src.Pixels();
								td.width = (uint32)src.Width();
								td.height = (uint32)src.Height();
								td.depth = 1;
								td.format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
								td.srgb = srgb;
								td.genMips = true;
								td.debugName = nom;
								if (auto *tl = ctx.renderer->GetTextures())
									h = tl->Create(td);
								return h;
							};
							// Quel materiau porte la carrosserie ? celui du plus gros sous-mesh
							// rendu -- pas un nom devine.
							int32 matCarross = -1;
							uint32 meilleur = 0;
							for (uint32 s2 = 0; s2 < (uint32)fbx.subMeshes.Size(); ++s2) {
								const int32 m2 =
									(s2 < (uint32)fbx.subMeshMaterial.Size()) ? fbx.subMeshMaterial[s2] : -1;
								if (m2 < 0)
									continue;
								if (fbx.subMeshes[s2].indexCount > meilleur) {
									meilleur = fbx.subMeshes[s2].indexCount;
									matCarross = m2;
								}
							}
							NkTexHandle texC, texN;
							if (matCarross >= 0) {
								texC = televerse(fbx.materials[(uint32)matCarross].baseColorImage, true,
												 "Voiture_Couleur");
								texN =
									televerse(fbx.materials[(uint32)matCarross].normalImage, false, "Voiture_Normales");
							}
							if (auto *mats = ctx.renderer->GetMaterials()) {
								if (renderer::NkMaterialInstance *inst = mats->CreateInstance(mats->DefaultPBR())) {
									if (texC.IsValid())
										inst->SetAlbedoMap(texC);
									// ⚠️ LA CARTE DE NORMALES EST OPT-IN, ET VOICI POURQUOI.
									// Mesure du 13/09 : avec elle, la carrosserie se couvre de
									// marbrures ; sans elle (meme texture de couleur, memes
									// tangentes), l'image est propre. La mutation a isole la
									// cause, on ne l'a pas devinee.
									// La raison est structurelle et elle se chiffre : `NkVertex3D`
									// porte `tangent` en NkVec3f et AUCUN SIGNE DE BITANGENTE (son
									// propre commentaire dit « .w en vec4 si besoin »). Le nuanceur
									// doit donc supposer une main unique pour B = N x T. Or ce
									// modele a des ilots UV MIROIR (le compte est au journal) :
									// sur ces triangles-la, la bitangente est de la mauvaise main
									// et l'eclairage s'inverse. Une voiture est justement l'actif
									// miroir par excellence -- une moitie reutilise les UV de
									// l'autre.
									// Livrer une image marbree en silence serait pire que de ne
									// pas poser la carte : NK_VEHICLE_NORMALMAP=1 la remet pour qui
									// veut la voir.
									const bool avecNormales = [] {
										const char *e = std::getenv("NK_VEHICLE_NORMALMAP");
										return e && e[0] == '1';
									}();
									if (texN.IsValid() && avecNormales)
										inst->SetNormalMap(texN, 1.f);
									// ⚠️ CE QUE LE FICHIER NE DIT PAS, et que je pose en le disant :
									// le FBX porte du PHONG, pas du PBR. Il n'y a AUCUNE metalite
									// dedans -- Phong n'en a pas la notion. Je pose donc metal = 0
									// (dielectrique, c'est ce que Phong veut dire) et je DERIVE la
									// rugosite de l'exposant de brillance mesure (9,6078) par la
									// conversion usuelle rugosite = sqrt(2/(n+2)) = 0,415. Ces deux
									// nombres sont des CHOIX, pas des lectures : ils sont ecrits ici
									// et imprimes au journal.
									inst->SetMetallic(0.f)->SetRoughness(0.415f);
									st->vehMat = inst->GetHandle();
								}
							}
							std::fprintf(
								stderr,
								"[VEHICULE COULEUR] carrosserie = materiau %d ; texture couleur valide=%d, normales "
								"valide=%d ; materiau d'instance valide=%d\n"
								"[VEHICULE COULEUR] POSE (le FBX est du Phong, il n'a pas de metalite) : metal 0,000 "
								"choisi, rugosite 0,415 DERIVEE de l'exposant de brillance 9,6078 par sqrt(2/(n+2))\n"
								"[VEHICULE COULEUR] ilots UV : %u triangles DIRECTS, %u MIROIR (%.1f %%) -> NkVertex3D "
								"n'a "
								"aucun signe de bitangente, donc la carte de normales marbre ces %.1f %% ; elle est "
								"OPT-IN (NK_VEHICLE_NORMALMAP=1), la couleur reste posee\n",
								matCarross, (int)texC.IsValid(), (int)texN.IsValid(), (int)st->vehMat.IsValid(),
								(unsigned)triDirect, (unsigned)triMiroir,
								(triDirect + triMiroir) ? 100.f * (float32)triMiroir / (float32)(triDirect + triMiroir)
														: 0.f,
								(triDirect + triMiroir) ? 100.f * (float32)triMiroir / (float32)(triDirect + triMiroir)
														: 0.f);
							std::fprintf(
								stderr,
								"[VEHICULE MODELE] %s : %u sous-mesh, %u ignores (materiau « box » = proxy de rig)\n"
								"[VEHICULE MODELE] boite ASSEMBLEE de la caisse (unites fichier) = %.3f x %.3f x %.3f, "
								"centre (%.3f, %.3f, %.3f)\n"
								"[VEHICULE MODELE] axe haut = Y APRES les transforms de noeud (racine Car_Con_Box : "
								"Lcl Rotation X = -90 deg ; geometrie Z-up)\n"
								"[VEHICULE MODELE] echelle = %.4f (longueur %.3f -> %.2f m) ; lacet 180 deg cuit "
								"(avant du modele en -Z, avant physique en +Z)\n"
								"[VEHICULE MODELE] demi-tailles chassis = (%.3f, %.3f, %.3f) m ; rayon PHYSIQUE = %.3f "
								"m (un seul), rayons VISUELS = %.3f/%.3f/%.3f/%.3f m\n"
								"[VEHICULE MODELE] ancres (repere chassis) : (%.3f,%.3f,%.3f)%s (%.3f,%.3f,%.3f)%s "
								"(%.3f,%.3f,%.3f)%s (%.3f,%.3f,%.3f)%s\n",
								kChemins[0], (unsigned)fbx.subMeshes.Size(), (unsigned)ignores, tailleA.x, tailleA.y,
								tailleA.z, centreA.x, centreA.y, centreA.z, s, tailleA.z, kLongueurCible, halfEx.x,
								halfEx.y, halfEx.z, st->vehPhysR, st->vehWheelVisR[0], st->vehWheelVisR[1],
								st->vehWheelVisR[2], st->vehWheelVisR[3], ancre[0].x, ancre[0].y, ancre[0].z,
								steered[0] ? " AV" : " AR", ancre[1].x, ancre[1].y, ancre[1].z,
								steered[1] ? " AV" : " AR", ancre[2].x, ancre[2].y, ancre[2].z,
								steered[2] ? " AV" : " AR", ancre[3].x, ancre[3].y, ancre[3].z,
								steered[3] ? " AV" : " AR");
						}
					}
				}
				st->veh->SetChassisBox(startPos, halfEx, 1200.f);
				// ⚠️ L'ORDRE D'AJOUT EST UN INSTRUMENT (2026-09-13). NkApplyImpulseAtPoint
				// modifie le corps IMMEDIATEMENT : la boucle des roues est un balayage
				// Gauss-Seidel, et la roue i+1 calcule son glissement sur l'etat deja
				// change par la roue i. L'ordre par defaut fait agir la roue DROITE de
				// chaque essieu en premier -- une asymetrie gauche/droite systematique.
				// NK_VEHICLE_MIRROR=1 inverse l'ordre SANS toucher aux positions : si la
				// derive change de SIGNE, c'est le balayage. Aucune autre cause ne peut
				// produire cette signature-la.
				const bool symForcee = [] {
					const char *e = std::getenv("NK_VEHICLE_SYM");
					return e && e[0] == '1';
				}();
				if (symForcee) {
					const float32 xAR = 0.5f * (std::fabs(ancre[0].x) + std::fabs(ancre[1].x));
					const float32 xAV = 0.5f * (std::fabs(ancre[2].x) + std::fabs(ancre[3].x));
					const float32 zAR = 0.5f * (ancre[0].z + ancre[1].z), zAV = 0.5f * (ancre[2].z + ancre[3].z);
					ancre[0] = {xAR, ancre[0].y, zAR};
					ancre[1] = {-xAR, ancre[1].y, zAR};
					ancre[2] = {xAV, ancre[2].y, zAV};
					ancre[3] = {-xAV, ancre[3].y, zAV};
				}
				const bool ordreMiroir = [] {
					const char *e = std::getenv("NK_VEHICLE_MIRROR");
					return e && e[0] == '1';
				}();
				// NK_VEHICLE_GEOMIRROR=1 : la CONTRE-EPREUVE. On miroite la GEOMETRIE
				// (negation des x) en gardant l'ordre. Si la derive s'inverse aussi
				// la-dedans, alors ce n'est pas l'ordre qui commande.
				const bool geoMiroir = [] {
					const char *e = std::getenv("NK_VEHICLE_GEOMIRROR");
					return e && e[0] == '1';
				}();
				static const uint32 kOrdreDroite[4] = {0u, 1u, 2u, 3u};
				static const uint32 kOrdreGauche[4] = {1u, 0u, 3u, 2u};
				const uint32 *ordre = ordreMiroir ? kOrdreGauche : kOrdreDroite;
				for (uint32 k = 0; k < 4u; ++k) {
					const uint32 w = ordre[k];
					NkVec3f a = ancre[w];
					if (geoMiroir)
						a.x = -a.x;
					st->veh->AddWheel(a, steered[w] ? NkWheel::kSteered : NkWheel::kPowered);
				}
				// LES ANCRES EN PLEINE PRECISION. A trois decimales elles paraissent
				// symetriques ; 1e-4 m d'ecart gauche/droite est deja un germe de lacet
				// permanent, et elles sont DERIVEES de boites englobantes de maillage,
				// donc rien ne garantit la symetrie au bit pres.
				{
					const float32 sAR = ancre[0].x + ancre[1].x, sAV = ancre[2].x + ancre[3].x;
					const float32 dAR = ancre[0].z - ancre[1].z, dAV = ancre[2].z - ancre[3].z;
					std::fprintf(stderr,
								 "[VEHICULE SYMETRIE] ancres en pleine precision :\n"
								 "   AR %.9g / %.9g (somme des x = %.3e)   AV %.9g / %.9g (somme des x = %.3e)\n"
								 "   ecart de z par essieu : AR %.3e, AV %.3e ; ordre = %s ; geometrie = %s\n",
								 ancre[0].x, ancre[1].x, sAR, ancre[2].x, ancre[3].x, sAV, dAR, dAV,
								 ordreMiroir ? "MIROIR (gauche d'abord)" : "normal (droite d'abord)",
								 geoMiroir ? "MIROITEE (x negatifs)" : "normale");
				}
				// Sur une pente, la caisse doit AUSSI etre inclinee : posee a plat elle
				// tomberait du nez et rebondirait, et on mesurerait le rebond au lieu de
				// la pente. SetChassisBox impose l'identite, on corrige juste apres.
				if (std::fabs(st->vehPente) > 1e-5f) {
					if (auto *bp = st->vehWorld->GetBody(st->veh->Chassis())) {
						bp->orientation = NkQuatf(NkAngle::FromRad(-st->vehPente), NkVec3f{1.f, 0.f, 0.f});
						bp->position = {startPos.x, startPos.y, startPos.z};
					}
				}
				// ── NK_ROUTE_USEE=1 : LA ROUTE USEE SOUS LA VOITURE (2026-11-16, oui de Rodolf) ──
				// Une chaussee degradee par calcul (NKPhysics/NkRoadSurface.h) posee SUR le sol en
				// boite, devant la voiture : 6 m de large, 200 m de long, au pas de 2 cm. Trous,
				// fissures, bords effondres, flaques qui cachent un trou ; chaque roue lit le relief
				// et la matiere sous elle. Reglages : NK_ROUTE_GRAINE (entier, defaut 1),
				// NK_ROUTE_USURE (0..1, defaut 0,7), NK_ROUTE_PLUIE (0..1, defaut 0) ; la virgule ou
				// le point. SANS NK_ROUTE_USEE RIEN NE CHANGE : pas de carte, le chemin d'avant au
				// bit (banc C3 de NKPhysics/tests/test_road.cpp). La chaussee n'est pas encore
				// DESSINEE : la voiture la sent, l'image viendra (ETAT_routes-degradees.md, E4).
				if (const char *ru = nkentseu::env::GetEnvVar("NK_ROUTE_USEE"); ru && ru[0] == '1') {
					// lecture d'un nombre sans la bibliotheque standard : [-]chiffres[.|,chiffres]
					auto lireNombre = [](const char *s, float32 defaut) -> float32 {
						if (!s || !s[0])
							return defaut;
						int32 i = 0;
						float32 signe = 1.f;
						if (s[i] == '-') {
							signe = -1.f;
							++i;
						}
						float32 v = 0.f, echelle = 1.f;
						bool chiffre = false, fraction = false;
						for (; s[i]; ++i) {
							const char c = s[i];
							if (c >= '0' && c <= '9') {
								chiffre = true;
								if (fraction) {
									echelle *= 0.1f;
									v += (float32)(c - '0') * echelle;
								} else
									v = v * 10.f + (float32)(c - '0');
							} else if ((c == '.' || c == ',') && !fraction)
								fraction = true;
							else
								break;
						}
						return chiffre ? signe * v : defaut;
					};
					nkentseu::physics::NkRoadWear reglage;
					const float32 graineLue = lireNombre(nkentseu::env::GetEnvVar("NK_ROUTE_GRAINE"), 1.f);
					reglage.seed = graineLue > 0.f ? (uint32)graineLue : 1u;
					reglage.wear = lireNombre(nkentseu::env::GetEnvVar("NK_ROUTE_USURE"), 0.7f);
					reglage.rain = lireNombre(nkentseu::env::GetEnvVar("NK_ROUTE_PLUIE"), 0.f);
					st->vehRoute = new nkentseu::physics::NkRoadSurface();
					st->vehRoute->Create(startPos.x - 3.f, startPos.z - 5.f, 0.02f, 301u, 10001u);
					nkentseu::physics::NkRoadDegrade(*st->vehRoute, reglage);
					st->veh->SetRoadSurface(st->vehRoute);
					logger.Infof("[VEHICULE ROUTE] route usee : graine %u, usure %.2f, pluie %.2f ; x %.1f..%.1f, "
								 "z %.1f..%.1f m, pas 2 cm, bosse max %.1f mm",
								 reglage.seed, reglage.wear, reglage.rain, st->vehRoute->OriginX(),
								 st->vehRoute->OriginX() + st->vehRoute->SizeX(), st->vehRoute->OriginZ(),
								 st->vehRoute->OriginZ() + st->vehRoute->SizeZ(), st->vehRoute->MaxBump() * 1e3f);
				}
				// NK_VEHICLE_CONFIG=<fichier.json> : LE REGLAGE VIENT D UN FICHIER.
				// Pose AVANT NK_VEHICLE_MU pour qu une variable d environnement puisse
				// encore surcharger un fichier -- le plus explicite gagne. Un fichier
				// absent ou illisible ne change RIEN et le dit : le defaut du produit
				// reste le defaut du produit.
				if (const char *cfg = std::getenv("NK_VEHICLE_CONFIG"); cfg && cfg[0]) {
					const bool okCfg = noge::LoadVehicleTuning(cfg, st->veh->Tuning());
					std::fprintf(stderr,
								 "[VEHICULE CONFIG] « %s » : %s ; apres chargement mu = %.4f, linearDamping = %.6f, "
								 "aire frontale = %.4f, engineForce = %.1f\n",
								 cfg,
								 okCfg ? "CHARGE" : "**NON CHARGE** (introuvable ou illisible) -- defauts conserves",
								 st->veh->Tuning().mu, st->veh->Tuning().linearDamping, st->veh->Tuning().frontalArea,
								 st->veh->Tuning().engineForce);
				}
				// ⚠️ LE FICHIER SE CHARGE **AVANT** CE QUE LA DEMO DERIVE DU MODELE.
				// Mesure du 14/09 : charge APRES, le fichier « jeu » -- qui ne contient
				// pourtant QUE les defauts -- faisait tomber l acceleration de
				// 1,9260 a 0,2282 m/s2. Cause : `wheelRadius` vaut 0,35 par defaut,
				// mais la demo le DERIVE du FBX a 0,476 ; le fichier ecrasait la mesure
				// par le defaut et les roues rapetissaient.
				// Ce qu une mesure REELLE peut etablir gagne donc sur ce qu un fichier
				// DECLARE, et la ligne ci-dessous, qui vient apres, fait autorite.
				// (Mon critere (k3) etait VERT pendant ce temps : il comparait les
				// STRUCTURES, pas le comportement. Une garde verte grace au defaut.)
				if (poseDepuisModele)
					st->veh->Tuning().wheelRadius = st->vehPhysR;
				else
					st->vehPhysR = st->veh->Tuning().wheelRadius;
				// NK_VEHICLE_NOCOAST=1 : LA MUTATION du relachement -- on remet a zero la
				// resistance au roulement ET le frein moteur, et on doit RETROUVER
				// exactement l'ancien comportement (la seule deceleration redevient le
				// linearDamping du corps, v(3 s) = v0 * exp(-0,02 * 3)). Si la mutation ne
				// rend pas l'ancien chiffre, le code ajoute fait autre chose en plus.
				st->vehNoCoast = [] {
					const char *e = std::getenv("NK_VEHICLE_NOCOAST");
					return e && e[0] == '1';
				}();
				if (st->vehNoCoast) {
					st->veh->Tuning().rollingResistance = 0.f;
					st->veh->Tuning().engineBrake = 0.f;
				}
				// NK_VEHICLE_NODRAG=1 : la mutation de la TRAINEE -- sans elle on doit
				// RETROUVER la courbe d'avant (1 097 km/h a 90 s, encore +1,64 m/s2).
				// NK_VEHICLE_NOACKERMANN=1 : roues avant PARALLELES, le comportement
				// d'avant le 13/09. Les deux mutations ne changent QUE le reglage : le
				// code ajoute reste sur le chemin, donc s'il faisait autre chose en plus
				// la mutation ne rendrait pas l'ancien chiffre.
				const bool sansTrainee = [] {
					const char *e = std::getenv("NK_VEHICLE_NODRAG");
					return e && e[0] == '1';
				}();
				const bool sansAckermann = [] {
					const char *e = std::getenv("NK_VEHICLE_NOACKERMANN");
					return e && e[0] == '1';
				}();
				if (sansTrainee)
					st->veh->Tuning().dragCd = 0.f;
				if (sansAckermann)
					st->veh->Tuning().ackermann = 0.f;
				// NK_VEHICLE_NOALT=1 : la mutation du balayage alterne -- on doit RETROUVER
				// la derive d'avant (cap +7,854 deg, lacet +0,004234 rad/s a t = 40 s).
				const bool sansAlternance = [] {
					const char *e = std::getenv("NK_VEHICLE_NOALT");
					return e && e[0] == '1';
				}();
				if (sansAlternance)
					st->veh->Tuning().alternateSweep = false;
				// NK_VEHICLE_NOSTATIC=1 : la mutation du frottement statique -- la retenue
				// revise la vitesse du DEBUT du pas, comme avant le correctif.
				if (const char *ns = std::getenv("NK_VEHICLE_NOSTATIC"); ns && ns[0] == '1')
					st->veh->Tuning().staticFriction = false;
				// NK_VEHICLE_NODRAGVIR=1 : la mutation de la trainee de virage.
				if (const char *nv = std::getenv("NK_VEHICLE_NODRAGVIR"); nv && nv[0] == '1')
					st->veh->Tuning().corneringDrag = 0.f;
				// ⚠️ NK_VEHICLE_MU=<valeur> : LE FROTTEMENT, POUR L'ESSAI SEULEMENT.
				// Le defaut du produit reste celui qu'Autotune derive du materiau du
				// CHASSIS -- 0,4000 -- et je ne le deplace pas : la tenue de route est
				// ce que Rodolf SENT, c'est sa decision, pas la mienne.
				// Cette variable existe pour qu'il puisse comparer les deux mondes avant
				// de trancher. Elle doit etre posee AVANT le premier sous-pas : Autotune
				// ne derive mu du materiau que s'il vaut encore zero.
				// NK_VEHICLE_MUCHASSIS=1 : LA MUTATION du 14/09. On redérive mu du
				// materiau du CHASSIS, c est-a-dire 0,40, c est-a-dire le monde d avant
				// la correction de grandeur. Si elle ne retrouve pas les chiffres
				// d avant, le lot fait autre chose que ce qu il annonce.
				if (const char *mc = std::getenv("NK_VEHICLE_MUCHASSIS"); mc && mc[0] == '1')
					st->veh->Tuning().muFromChassis = true;
				// NK_VEHICLE_PNEU=<valeur> : le frottement du PNEU, celui qui sert quand
				// mu vaut 0. C est la grandeur juste ; NK_VEHICLE_MU reste au-dessus.
				if (const char *tf = std::getenv("NK_VEHICLE_PNEU"); tf && tf[0])
					st->veh->Tuning().tyreFriction = NkEnvFloat("NK_VEHICLE_PNEU", 0.90f);
				if (const char *mu = std::getenv("NK_VEHICLE_MU"); mu && mu[0])
					st->veh->Tuning().mu = NkEnvFloat("NK_VEHICLE_MU", 0.f);
				if (const char *kk = std::getenv("NK_VEHICLE_KICK"); kk && kk[0])
					st->vehKick = NkEnvFloat("NK_VEHICLE_KICK", 0.f);
				if (const char *vc = std::getenv("NK_VEHICLE_VCIBLE"); vc && vc[0]) {
					st->vehCible = NkEnvFloat("NK_VEHICLE_VCIBLE", 8.f);
					st->vehCibleDonnee = true;
				}
				if (const char *tc = std::getenv("NK_VEHICLE_TOUCHE"); tc && tc[0])
				// 'n' = NEUTRE : le volet negatif de (g1). Aucune consigne, donc aucun
				// lacet et aucun deplacement lateral -- sinon le banc mesurerait la
				// derive residuelle en croyant mesurer une touche.
				{
					// La touche NOMMEE -> le MASQUE. Le banc n'ecrit plus de consigne
					// signee : il ecrit une touche, et c'est la table partagee qui la
					// traduit. gauche | droite | haut | bas | espace | neutre.
					const char c0 = (tc[0] >= 'A' && tc[0] <= 'Z') ? (char)(tc[0] + 32) : tc[0];
					st->vehGMask = (c0 == 'g')	 ? kToucheGauche
								   : (c0 == 'd') ? kToucheDroite
								   : (c0 == 'h') ? kToucheHaut
								   : (c0 == 'b') ? kToucheBas
								   : (c0 == 'e') ? kToucheEspace
												 : 0u; // 'n' = NEUTRE : le volet negatif
					float32 s9 = 0.f, t9 = 0.f, f9 = 0.f;
					Demo3D_ToucheVersConsigne(st->vehGMask, &s9, &t9, &f9);
					st->vehGSteer = s9;
				}
				if (const char *sf = std::getenv("NK_VEHICLE_STEER"); sf && sf[0])
					st->vehSteerFixe = NkEnvFloat("NK_VEHICLE_STEER", 0.30f);
				// NK_VEHICLE_SYM=1 : ancres forcees EXACTEMENT symetriques (meme |x| par
				// essieu, signes opposes). Isole les 1,5 um d'asymetrie que la cuisson du
				// FBX laisse, TOUT LE RESTE identique -- ce que NK_VEHICLE_NOMODEL ne fait
				// pas, puisqu'il change aussi la caisse, les rayons et l'empattement.
				std::fprintf(
					stderr,
					"[VEHICULE RELACHEMENT] resistance au roulement C_rr = %.4f, frein moteur = %.3f x engineForce "
					"par roue motrice%s\n"
					"[VEHICULE AIR] Cd = %.3f, rho = %.3f kg/m3, aire frontale = %.4f m2 (0 = derivee : "
					"4 x demiX x demiY = %.4f m2, le rectangle englobant -- il SURESTIME d'environ 15 %%)%s\n"
					"[VEHICULE DIRECTION] ackermann = %.2f (0 = roues paralleles, 1 = geometrie exacte)%s\n",
					st->veh->Tuning().rollingResistance, st->veh->Tuning().engineBrake,
					st->vehNoCoast ? " -- NK_VEHICLE_NOCOAST=1, MUTATION : les deux a zero" : "",
					st->veh->Tuning().dragCd, st->veh->Tuning().airDensity, st->veh->Tuning().frontalArea,
					4.f * halfEx.x * halfEx.y, sansTrainee ? " -- NK_VEHICLE_NODRAG=1, MUTATION : Cd a zero" : "",
					st->veh->Tuning().ackermann,
					sansAckermann ? " -- NK_VEHICLE_NOACKERMANN=1, MUTATION : roues paralleles" : "");
				std::fprintf(stderr,
							 "[VEHICULE PROBE] voiture creee (chassis id=%u) ; corps = %s ; pilotage = %s\n"
							 "[VEHICULE PROBE] CLAVIER : Haut = accelerer, Bas = marche arriere, Gauche/Droite = "
							 "braquer, Espace = frein, H = conduite/editeur\n",
							 (unsigned)st->veh->Chassis(),
							 poseDepuisModele ? "Futuristic_Car_2.1_fbx.fbx" : "CUBE + 4 SPHERES (repli)",
							 st->vehScenario ? "SCENARIO ECRIT (NK_VEHICLE_SCENARIO=1, aucune touche lue)" : "clavier");
			}
			// LE VENT (2026-09-05) : NK_VFX_WIND / NK_SPH_WIND = uniform|vortex|turb|curl:strength[:frequence]
			auto parseWind = [](const char *s, NkForceField &f) {
				if (!s || !s[0])
					return;
				if (s[0] == 'u')
					f.type = NkForceFieldType::NK_ForceFieldType_Uniform;
				else if (s[0] == 'v')
					f.type = NkForceFieldType::NK_ForceFieldType_Vortex;
				else if (s[0] == 't')
					f.type = NkForceFieldType::NK_ForceFieldType_Turbulence;
				else if (s[0] == 'c')
					f.type = NkForceFieldType::NK_ForceFieldType_Curl;
				const char *c1 = std::strchr(s, ':');
				if (c1) {
					f.strength = (float32)std::atof(c1 + 1);
					const char *c2 = std::strchr(c1 + 1, ':');
					if (c2)
						f.frequency = (float32)std::atof(c2 + 1);
				}
				f.direction = (f.type == NkForceFieldType::NK_ForceFieldType_Vortex) ? NkVec3f{0.f, 1.5f, 0.f}
																					 : NkVec3f{1.f, 0.f, 0.f};
				f.axis = {0.f, 1.f, 0.f};
				f.radius = 0.5f;
			};
			// NK_ATOMIC_TEST=1 : les atomiques sur tampon de NkSL, comptes sur le device courant (2026-09-05)
			if (const char *at = std::getenv("NK_ATOMIC_TEST"); at && at[0] == '1') {
				const uint32 N = 1048576u;
				for (int mut = 0; mut < 2; ++mut) {
					const NkGpuAtomicResult r = NkGpuAtomicWitness(ctx.renderer->GetDevice(), N, mut == 1);
					if (!r.ran)
						std::fprintf(stderr, "[ATOMIQUE TEMOIN] %s : n'a pas tourne (%s)\n",
									 mut ? "mutation (+=)" : "atomicAdd", r.why);
					else if (mut == 0)
						std::fprintf(stderr,
									 "[ATOMIQUE TEMOIN] atomicAdd depuis %u invocations : %u ; atomicMax : %u -> %s\n",
									 N, r.add, r.max, (r.add == N && r.max == N - 1) ? "OK (compte exact)" : "ECHEC");
					else
						std::fprintf(
							stderr,
							"[ATOMIQUE TEMOIN] mutation (+= ordinaire) depuis %u invocations : %u ; max %u -> %s\n", N,
							r.add, r.max,
							(r.add != N) ? "ROUGE comme attendu (le banc discrimine)"
										 : "ECHEC DU BANC : le compte est juste sans atomique");
				}
			}
			// NK_WIND_TEST=1 : la divergence discrete du bruit de curl contre celle de la turbulence (controle negatif)
			if (const char *wt = std::getenv("NK_WIND_TEST"); wt && wt[0] == '1') {
				for (int kind = 0; kind < 2; ++kind) {
					NkForceField f;
					f.type = kind == 0 ? NkForceFieldType::NK_ForceFieldType_Curl
									   : NkForceFieldType::NK_ForceFieldType_Turbulence;
					f.strength = 1.f;
					f.frequency = 2.f;
					f.seed = 3.f;
					double sumDiv = 0.0, sumA = 0.0;
					const float32 e = 0.002f;
					uint32 nsamp = 0;
					for (int i = 0; i < 10; ++i)
						for (int j = 0; j < 10; ++j)
							for (int k = 0; k < 10; ++k) {
								const NkVec3f p = {-2.f + 0.4f * i + 0.137f, -2.f + 0.4f * j + 0.071f,
												   -2.f + 0.4f * k + 0.211f};
								const NkVec3f ax1 = NkEvalForceField(f, {p.x + e, p.y, p.z}, 0.f),
											  ax0 = NkEvalForceField(f, {p.x - e, p.y, p.z}, 0.f);
								const NkVec3f ay1 = NkEvalForceField(f, {p.x, p.y + e, p.z}, 0.f),
											  ay0 = NkEvalForceField(f, {p.x, p.y - e, p.z}, 0.f);
								const NkVec3f az1 = NkEvalForceField(f, {p.x, p.y, p.z + e}, 0.f),
											  az0 = NkEvalForceField(f, {p.x, p.y, p.z - e}, 0.f);
								const float32 div = ((ax1.x - ax0.x) + (ay1.y - ay0.y) + (az1.z - az0.z)) / (2.f * e);
								const NkVec3f a = NkEvalForceField(f, p, 0.f);
								sumDiv += fabs(div);
								sumA += sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
								++nsamp;
							}
					const double divMoy = sumDiv / nsamp, aMoy = sumA / nsamp;
					std::fprintf(
						stderr, "[VENT TEMOIN] %s : |div| moyen %.4f / (|a| moyen %.4f x frequence %g) = %.4f -> %s\n",
						kind == 0 ? "bruit de curl" : "turbulence (controle)", divMoy, aMoy, f.frequency,
						divMoy / (aMoy * f.frequency),
						kind == 0 ? (divMoy / (aMoy * f.frequency) < 0.05 ? "OK (< 5 %, divergence nulle)" : "ECHEC")
								  : "(attendu : de l'ordre de 1)");
				}
			}
			// ── SONDE FLUIDE SPH (2026-09-04), sous NK_SPH_PROBE=1 seulement ─────────────
			// NK_SPH_SCENE=repos|dam|conserve (defaut dam). Un emetteur sans debit, un bloc
			// de naissances sur un reseau (h/2), le solveur SPH comme `desc.solver`.
			// NK_SPH_NOPRESSURE=1 : la mutation (pression coupee) -- le temoin repos DOIT rougir.
			// NK_SPH_N=<cote> : cote du bloc en particules (defaut 20 -> 8 000 en dam, 4 000 en repos).
			if (const char *sp = std::getenv("NK_SPH_PROBE"); sp && sp[0] == '1') {
				if (NkVFXSystem *vfx = ctx.renderer->GetVFX()) {
					static NkSPHSolver sSph;
					const char *scene = std::getenv("NK_SPH_SCENE");
					const bool repos = scene && scene[0] == 'r';
					const bool conserve = scene && scene[0] == 'c';
					uint32 cote = 20;
					if (const char *n = std::getenv("NK_SPH_N"); n && n[0])
						cote = (uint32)std::atoi(n);
					if (cote < 2)
						cote = 2;
					sSph.params.h = 0.1f;
					if (const char *hh = std::getenv("NK_SPH_H"); hh && hh[0])
						sSph.params.h = (float32)std::atof(hh); // resolution (instrument, pas scene) : d = h/2
					if (const char *sm = std::getenv("NK_SPH_SURF"); sm && sm[0])
						sSph.params.surfaceMode = (uint32)std::atoi(sm); // 1 dure, 0 aucune, 2 douce
					if (const char *av = std::getenv("NK_SPH_ALPHA"); av && av[0])
						sSph.params.artViscosity = (float32)std::atof(av); // Monaghan
					if (const char *wf = std::getenv("NK_SPH_WALL"); wf && wf[0])
						sSph.params.wallFriction = (float32)std::atof(wf); // 0 glisse, 1 non-glissement partiel
					if (const char *nu = std::getenv("NK_SPH_NU"); nu && nu[0])
						sSph.params.kinematicViscosity = (float32)std::atof(nu); // Morris, m2/s
					if (const char *ws = std::getenv("NK_SPH_WARM"); ws && ws[0])
						sSph.params.warmStart = (ws[0] == '1'); // demarrage a chaud des kappa
					if (const char *wsc = std::getenv("NK_SPH_WARMSCALE"); wsc && wsc[0])
						sSph.params.warmStartScale = (float32)std::atof(wsc); // amortissement de la poussee a chaud
					sSph.params.maxSpeed = 8.f;								  // filet de securite, dit s'il mord
					if (const char *mv = std::getenv("NK_SPH_MAXSPEED"); mv && mv[0])
						sSph.params.maxSpeed = (float32)std::atof(mv); // instrument : vmax reel sans le filet
					// NK_SPH_N2=<n^2> : hauteur/largeur de la colonne (defaut 1 = carree, la scene) ; 2 = la geometrie
					// de Martin & Moyce dont la table est ecrite plus bas (canal 3D, parois laterales = fantomes des
					// six faces).
					float32 n2 = 1.f;
					if (const char *nn = std::getenv("NK_SPH_N2"); nn && nn[0])
						n2 = (float32)std::atof(nn);
					if (n2 < 0.25f)
						n2 = 0.25f;
					if (const char *np = std::getenv("NK_SPH_NOPRESSURE"); np && np[0] == '1')
						sSph.pressureEnabled = false;
					if (const char *kk = std::getenv("NK_SPH_K"); kk && kk[0])
						sSph.params.stiffness = (float32)std::atof(kk); // raideur de l'equation d'etat (c = sqrt(k))
					if (const char *mu = std::getenv("NK_SPH_MU"); mu && mu[0])
						sSph.params.viscosity = (float32)std::atof(mu);
					if (const char *ms = std::getenv("NK_SPH_MAXSUB"); ms && ms[0])
						sSph.params.maxSubSteps = (uint32)std::atoi(ms);
					if (const char *g0 = std::getenv("NK_SPH_G0"); g0 && g0[0] == '1')
						sSph.params.gravity = {0.f, 0.f, 0.f}; // reseau parfait sans gravite : rien ne doit bouger
					const float32 d = sSph.params.h * 0.5f;	   // espacement du reseau
					NkVec3f bmin, bmax, blockMin, blockMax;
					if (repos || conserve) {
						// boite de la largeur du bloc : la surface libre reste plate, la densite doit revenir a rho0
						const float32 w = (float32)cote * d;
						bmin = {-w * 0.5f, -1.f, -w * 0.5f};
						bmax = {w * 0.5f, 1.5f, w * 0.5f};
						// NK_SPH_DROP=1 : le bloc part 0,3 m au-dessus du sol (chute) ; sinon il est POSE dessus
						// (mesure du 04/09 : separer « le repos tient » de « l'impact casse »).
						const char *drop = std::getenv("NK_SPH_DROP");
						const float32 y0 = -1.f + ((drop && drop[0] == '1') ? 0.3f : 0.f);
						blockMin = {-w * 0.5f, y0, -w * 0.5f};
						blockMax = {w * 0.5f, y0 + (float32)(cote / 2) * d, w * 0.5f};
					} else {
						// rupture de barrage : bloc de largeur a = cote*d, hauteur n2*a, dans le tiers gauche d'une
						// boite 3x plus longue (n2 = 1 : la scene, inchangee ; n2 = 2 : instrument NK_SPH_N2)
						const float32 w = (float32)cote * d;
						bmin = {-1.5f * w, -1.f, -w * 0.5f};
						bmax = {1.5f * w, -1.f + (n2 + 1.5f) * w, w * 0.5f};
						blockMin = {-1.5f * w, -1.f, -w * 0.5f};
						blockMax = {-0.5f * w, -1.f + n2 * w, w * 0.5f};
					}
					sSph.params.boundsMin = bmin;
					sSph.params.boundsMax = bmax;
					NkVector<NkParticleBirth> births;
					const uint32 nb = NkSPHSolver::FillBlock(births, blockMin, blockMax, d);
					NkEmitterDesc fd;
					fd.position = {0.f, 0.f, 0.f};
					fd.ratePerSec = 0.f;
					fd.maxParticles = nb + 16;
					fd.sizeStart = fd.sizeEnd = d * 1.6f;
					fd.colorStart = fd.colorEnd = {0.25f, 0.55f, 1.f, 0.9f};
					fd.blend = NkBlendMode::NK_BlendMode_Alpha;
					fd.gravity = {0.f, 0.f, 0.f}; // la gravite est celle du solveur
					fd.solver = &sSph;
					parseWind(std::getenv("NK_SPH_WIND"), fd.field);
					// NK_SPH_TARGET=cpu|gpu : la cible du fluide (defaut AUTO = GPU si compute, 2026-09-05)
					if (const char *tg = std::getenv("NK_SPH_TARGET"); tg && tg[0])
						fd.simTarget = (tg[0] == 'g')	? NkSimTarget::NK_SimTarget_GPU
									   : (tg[0] == 'c') ? NkSimTarget::NK_SimTarget_CPU
														: NkSimTarget::NK_SimTarget_Auto;
					NkEmitterId fid = vfx->CreateEmitter(fd);
					vfx->SpawnBirths(fid, births.Data(), (uint32)births.Size());
					std::fprintf(stderr,
								 "[SPH PROBE] scene=%s particules=%u h=%g d=%g masse=%g rho0=%g k=%g mu=%g nu=%g "
								 "chaud=%d (s=%g) n2=%g vmaxfilet=%g pression=%d boite=[%g,%g,%g]-[%g,%g,%g]\n",
								 repos ? "repos" : (conserve ? "conserve" : "dam"), nb, sSph.params.h, d,
								 sSph.params.Mass(), sSph.params.restDensity, sSph.params.stiffness,
								 sSph.params.viscosity, sSph.params.kinematicViscosity, (int)sSph.params.warmStart,
								 sSph.params.warmStartScale, n2, sSph.params.maxSpeed, (int)sSph.pressureEnabled,
								 bmin.x, bmin.y, bmin.z, bmax.x, bmax.y, bmax.z);
					st->sphSolver = &sSph;
					st->sphCount = nb;
					st->sphH0 = blockMax.y - blockMin.y;
					st->sphN2 = n2;
					st->sphX0 = blockMax.x;
					st->sphScene = repos ? 1 : (conserve ? 2 : 0);
				}
			}
			// ── SONDE TISSU XPBD (2026-09-05), sous NK_CLOTH_PROBE=1 seulement ─────────────
			// Une nappe NK_CLOTH_N x NK_CLOTH_N (defaut 32) de 1 m, lachee sur une sphere posee au
			// sol, dans un vent uniforme (NK_CLOTH_WIND = force en N par particule, projetee sur la
			// normale ; defaut 0,4 m g). Auto-collision active (NK_CLOTH_SELF=0 pour la couper).
			// Pas FIXE 1/60 ; le cout du pas est mesure (NkChrono) et dit toutes les 60 images :
			// c'est la courbe 32 / 128 / 256. Le tissu est dessine comme un MAILLAGE dynamique
			// (NkMeshSystem::UpdateVertices), pas comme des particules : c'est un maillage.
			if (const char *cp = std::getenv("NK_CLOTH_PROBE"); cp && cp[0] == '1') {
				using namespace nkentseu::physics;
				uint32 n = 32;
				if (const char *e = std::getenv("NK_CLOTH_N"); e && e[0])
					n = (uint32)std::atoi(e);
				if (n < 2)
					n = 2;
				auto *cl = new NkCloth();
				// nappe de 2,4 m sur une sphere R = 0,8 m : a 1 m / 0,35 m la scene tenait dans un
				// vingtieme du cadre (mesure sur la premiere capture). La physique ne change pas
				// d'echelle (memes temoins dans NKPhysics_Tests, a 1 m).
				const float32 side = 2.4f, sp = side / (float32)(n - 1);
				st->clothSphereR = 0.8f;
				st->clothSphereC = {0.f, 1.9f, 0.f}; // EN L AIR : au sol, la scene est cachee DANS le cube central de
													 // la demo (mesure : capture vide)
				cl->BuildGrid(n, n, {-0.5f * side, st->clothSphereC.y + st->clothSphereR + 0.2f, -0.5f * side},
							  {sp, 0.f, 0.f}, {0.f, 0.f, sp}, 0.2f * side * side);
				cl->params.thickness = 0.4f * sp;
				cl->params.friction = 0.3f;
				cl->params.damping = 1.f;
				cl->params.selfCollision = true;
				if (const char *sc = std::getenv("NK_CLOTH_SELF"); sc && sc[0] == '0')
					cl->params.selfCollision = false;
				if (const char *mk = std::getenv("NK_CLOTH_MARGINK"); mk && mk[0])
					cl->params.selfMarginK = (float32)std::atof(mk); // instrument : marge k vmax dt
				if (const char *e = std::getenv("NK_CLOTH_SUB"); e && e[0])
					cl->params.substeps = (uint32)std::atoi(e); // instrument : sous-pas
				if (const char *e = std::getenv("NK_CLOTH_IT"); e && e[0])
					cl->params.iterations = (uint32)std::atoi(e); // instrument : iterations
				if (const char *e = std::getenv("NK_CLOTH_SELFIT"); e && e[0] == '0')
					cl->params.selfEveryIteration = false; // paires : une fois par sous-pas
				cl->params.clock = [] {
					return NkChrono::Now().seconds;
				}; // le profil par phase (NKPhysics n'a pas d'horloge)
				cl->params.forceOnNormal = true; // une voile : le vent ne pousse que de face
				const float32 mP = 0.2f * side * side / (float32)(n * n);
				float32 wind = 0.4f * mP * 9.81f;
				if (const char *w = std::getenv("NK_CLOTH_WIND"); w && w[0])
					wind = (float32)std::atof(w);
				st->clothWind.force = {wind, 0.f, 0.f};
				cl->forceField = &st->clothWind;
				cl->colliders.PushBack(collision::NkShape::Sphere(st->clothSphereC, st->clothSphereR));
				cl->colliders.PushBack(collision::NkShape::Plane3D({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}));
				cl->Triangles(st->clothIdx);
				st->clothVerts.Resize(n * n);
				for (uint32 i = 0; i < n * n; ++i) {
					renderer::NkVertex3D &v = st->clothVerts[i];
					v.pos = cl->Positions()[i];
					v.normal = {0.f, 1.f, 0.f};
					v.tangent = {1.f, 0.f, 0.f};
					v.uv = {(float32)(i % n) / (float32)(n - 1), (float32)(i / n) / (float32)(n - 1)};
					v.uv2 = v.uv;
					v.color = 0xFFFFFFFFu;
				}
				renderer::NkMeshDesc md =
					renderer::NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), st->clothVerts.Data(), n * n,
												 st->clothIdx.Data(), (uint32)st->clothIdx.Size());
				md.dynamic = true;
				md.debugName = "Demo3D_Tissu";
				st->clothMesh = meshSys->Create(md);
				st->cloth = cl;
				std::fprintf(
					stderr,
					"[TISSU PROBE] nappe %ux%u (%u particules, %u triangles) epaisseur %.1f mm, vent %.4g N/particule "
					"(m g = %.4g), sphere R=%.2f, auto-collision=%d, sous-pas %u x %u, mesh valide=%d\n",
					n, n, n * n, (uint32)st->clothIdx.Size() / 3u, 1000.f * cl->params.thickness, wind, mP * 9.81f,
					st->clothSphereR, (int)cl->params.selfCollision, cl->params.substeps, cl->params.iterations,
					(int)st->clothMesh.IsValid());
			}
			// ── SONDE OCEAN (2026-09-13), sous NK_OCEAN_PROBE=1 seulement ─────────────────
			// LA PREMIERE IMAGE DE L'OCEAN. La chaine est minimale et n'invente rien :
			//     NkProjectedGridBuild -> NkProjectedGridVertex -> deplacement CPU par
			//     NkWaterEval ; NkProjectedGridIndices (le pavage) -> UpdateVertices.
			// Le tissu fait deja exactement ce chemin-la : c'est le controle positif de
			// « cable ». Pas de Gerstner GPU, pas de nuanceur neuf, pas d'ECS.
			//
			// Variables (toutes optionnelles) :
			//   NK_OCEAN_N=<n>        resolution de la grille EN ECRAN (defaut 64 -> 65x65 sommets)
			//   NK_OCEAN_BASEY=<m>    altitude du plan de repos (defaut 0.6 : au-dessus du sol
			//                         opaque de la demo (y=0) MEME DANS LES CREUX, -0,52 m)
			//   NK_OCEAN_ROUGH=<r>    rugosite PBR (defaut 0.5 ; a 0.18 l'eau sort grise)
			//   NK_OCEAN_DISP=<m>     demi-epaisseur de la tranche que la houle peut occuper
			//   NK_OCEAN_AMP=<k>      facteur sur les amplitudes (0 = LE CONTROLE NEGATIF de (o2))
			//   NK_OCEAN_STEEP=<k>    facteur sur la cambrure Q
			//   NK_OCEAN_RANGECAM=0   coupe la camera de portee -> la grille RETROUVE son domaine
			//                         et REFUSE quand l'oeil n'est pas au-dessus de la tranche
			//   NK_OCEAN_FLIP=1       inverse l'enroulement des triangles (instrument de face avant)
			if (const char *op = std::getenv("NK_OCEAN_PROBE"); op && op[0] == '1') {
				st->ocean = true;
				math::NkProjectedGridParams &g = st->oceanP.grid;
				uint32 n = 64u;
				if (const char *e = std::getenv("NK_OCEAN_N"); e && e[0])
					n = (uint32)std::atoi(e);
				if (n < 1u)
					n = 1u;
				g.cols = n;
				g.rows = n;
				// 0,6 m et pas 0,25 : le sol opaque de la demo est a y = 0, et les creux
				// descendent de 0,52 m sous le plan de repos. A 0,25 le sol RESSORT dans
				// les creux -- mesure faite, capture a l'appui : des plaques grises au
				// milieu de l'eau, qu'on prendrait pour un defaut de maillage.
				g.baseY = 0.6f;
				if (const char *e = std::getenv("NK_OCEAN_BASEY"); e && e[0])
					g.baseY = (float32)std::atof(e);
				g.displacementMax = 1.f; // MAJORE la somme des amplitudes ci-dessous (0,52 m)
				if (const char *e = std::getenv("NK_OCEAN_DISP"); e && e[0])
					g.displacementMax = (float32)std::atof(e);
				if (const char *e = std::getenv("NK_OCEAN_RANGECAM"); e && e[0] == '0')
					g.rangeCamera = false;
				float32 ampK = 1.f, steepK = 1.f;
				if (const char *e = std::getenv("NK_OCEAN_AMP"); e && e[0])
					ampK = (float32)std::atof(e);
				if (const char *e = std::getenv("NK_OCEAN_STEEP"); e && e[0])
					steepK = (float32)std::atof(e);
				if (const char *e = std::getenv("NK_OCEAN_ROUGH"); e && e[0])
					st->oceanRough = (float32)std::atof(e);
				// ── LA COULEUR PAR SOMMET (2026-09-13) : NkWaterShade + NkWaterFoam ──
				// Les deux fonctions existent depuis le 06/09 SANS UN SEUL APPELANT.
				// NK_OCEAN_SHADE=0 rend exactement l'image de Q18 (couleur constante
				// blanche x teinte petrole) : c'est le bras « sans couleur » de (c3).
				if (const char *e = std::getenv("NK_OCEAN_SHADE"); e && e[0] == '0')
					st->oceanShade = false;
				st->oceanP.shade = st->oceanShade;
				if (const char *e = std::getenv("NK_OCEAN_DEPTH"); e && e[0])
					st->oceanP.bottomDepth = (float32)std::atof(e);
				// Trois trains de Gerstner : une houle longue, une mer de vent, une ride.
				math::NkWaterParams &w = st->oceanP.waves;
				w.waveCount = 3u;
				w.depth = 0.f; // eau profonde : c = sqrt(g / k)
				w.waves[0].amplitude = 0.30f * ampK;
				w.waves[0].wavelength = 12.0f;
				w.waves[0].direction = {1.f, 0.f};
				w.waves[0].steepness = 0.55f * steepK;
				w.waves[0].phase = 0.f;
				w.waves[1].amplitude = 0.15f * ampK;
				w.waves[1].wavelength = 5.0f;
				w.waves[1].direction = {0.7071f, 0.7071f};
				w.waves[1].steepness = 0.50f * steepK;
				w.waves[1].phase = 1.3f;
				w.waves[2].amplitude = 0.07f * ampK;
				w.waves[2].wavelength = 2.2f;
				w.waves[2].direction = {-0.4061f, 0.9138f};
				w.waves[2].steepness = 0.40f * steepK;
				w.waves[2].phase = 2.6f;
				st->oceanAmpDemandee = w.waves[0].amplitude + w.waves[1].amplitude + w.waves[2].amplitude;
				st->oceanP.color = 0xFFFFFFFFu;
				st->oceanSlotCentre = (g.rows / 2u) * (g.cols + 1u) + g.cols / 2u;
				// (o1) LES DEUX COMPTES SONT CALCULES A LA MAIN ICI, et non demandes a la
				// bibliotheque qu'ils sont censes juger : (cols+1)(rows+1) sommets pour
				// cols x rows cellules, 6 indices par cellule.
				const uint32 attenduV = (n + 1u) * (n + 1u);
				const uint32 attenduI = 6u * n * n;
				const uint32 nv = vfx::NkWaterVertexCount(g);
				const uint32 ni = vfx::NkWaterIndexCount(g);
				st->oceanVerts.Resize(nv);
				st->oceanIdx.Resize(ni);
				st->oceanJac.Resize(nv);
				const uint32 ecritsI = vfx::NkWaterBuildIndices(g, st->oceanIdx.Data(), ni);
				if (const char *e = std::getenv("NK_OCEAN_FLIP"); e && e[0] == '1')
					for (uint32 t = 0; t + 2u < ecritsI; t += 3u) {
						const uint32 tmp = st->oceanIdx[t + 1u];
						st->oceanIdx[t + 1u] = st->oceanIdx[t + 2u];
						st->oceanIdx[t + 2u] = tmp;
					}
				// Sommets de depart : le plan de repos. Le maillage doit exister AVANT la
				// premiere camera ; il est entierement reecrit a chaque image.
				for (uint32 i = 0; i < nv; ++i) {
					renderer::NkVertex3D &v = st->oceanVerts[i];
					v.pos = {0.f, g.baseY, 0.f};
					v.normal = {0.f, 1.f, 0.f};
					v.tangent = {1.f, 0.f, 0.f};
					v.uv = {0.f, 0.f};
					v.uv2 = v.uv;
					v.color = 0xFFFFFFFFu;
				}
				renderer::NkMeshDesc md = renderer::NkMeshDesc::Simple(
					renderer::NkVertexLayout::Default3D(), st->oceanVerts.Data(), nv, st->oceanIdx.Data(), ecritsI);
				md.dynamic = true;
				md.debugName = "Demo3D_Ocean";
				st->oceanMesh = meshSys->Create(md);
				std::fprintf(stderr,
							 "[OCEAN PROBE] grille %ux%u : sommets %u (attendu a la main %u), indices %u (attendu a la "
							 "main %u, ecrits %u) | plan y=%.3f, tranche +-%.2f m, cameraPortee=%d | 3 trains, "
							 "amplitudes %.3f+%.3f+%.3f = %.3f m, cambrures %.3f/%.3f/%.3f | mesh valide=%d\n",
							 g.cols, g.rows, nv, attenduV, ni, attenduI, ecritsI, g.baseY, g.displacementMax,
							 (int)g.rangeCamera, w.waves[0].amplitude, w.waves[1].amplitude, w.waves[2].amplitude,
							 st->oceanAmpDemandee, w.waves[0].steepness, w.waves[1].steepness, w.waves[2].steepness,
							 (int)st->oceanMesh.IsValid());
				// ── NK_OCEAN_SHADER=1 : LE NUANCEUR D'EAU SE COMPILE-T-IL ENCORE ? ──
				// Resources/NKRenderer/Shaders/Water/ existe depuis NKRenderer v4.0 et
				// n'a AUCUN appelant. Avant de rever de le brancher, on MESURE : on
				// demande a la bibliotheque de le charger, et on dit ce qu'elle rend.
				// Aucun dessin, aucune liaison : c'est une sonde de CHARGEMENT.
				if (const char *e = std::getenv("NK_OCEAN_SHADER"); e && e[0] == '1') {
					st->oceanShaderDemande = true;
					if (auto *sl = ctx.renderer->GetShaders()) {
						// Type QUALIFIE : l'en-tete de la bibliotheque previent que
						// `NkShaderHandle` non qualifie se resout selon l'ordre d'include.
						const ::nkentseu::NkShaderHandle hw = sl->LoadOrCompileVF("Water", "", "");
						std::fprintf(stderr, "[OCEAN NUANCEUR] LoadOrCompileVF(\"Water\") -> valide=%d (id=%llu)\n",
									 (int)hw.IsValid(), (unsigned long long)hw.id);
					} else {
						std::fprintf(stderr,
									 "[OCEAN NUANCEUR] ce renderer n'expose aucune bibliotheque de nuanceurs\n");
					}
					// ── LE BRANCHEMENT, PAR LE CHEMIN QUI EXISTE DEJA ────────────────
					// `NkRender3D` choisit son pipeline ainsi : si le drawcall porte un
					// materiau valide, le pipeline du GABARIT de ce materiau REMPLACE le
					// pipeline PBR (NkRender3D.cpp:3128). Et `CompilePipeline` lit un
					// HINT de dossier de nuanceur range dans `vertSrcGL`, `fragSrcGL`
					// restant vide (NkMaterialSystem.cpp:752). Rien a ecrire dans le
					// renderer : le chemin est celui des gabarits d'origine.
					//
					// ⚠️ POURQUOI PERSONNE NE LE CHARGE : `RegisterBuiltins` enregistre
					// PBR, Toon, ToonInk, Emissive, Unlit, Skin, Hair, Anime... et PAS
					// Water. Le commentaire juste au-dessus de ces lignes decrit deja la
					// meme maladie pour ToonInk et Emissive : « leurs shaders existaient,
					// le registre les oubliait ». On enregistre donc ICI, dans la sonde,
					// plutot que de toucher un registre partage avec d'autres chantiers.
					if (auto *mats = ctx.renderer->GetMaterials()) {
						renderer::NkMaterialTemplateDesc d;
						d.type = renderer::NkMaterialType::NK_MaterialType_PBR_Metallic;
						d.name = "Ocean_Water";
						d.queue = renderer::NkRenderQueue::NK_RenderQueue_Opaque;
						d.cullMode = renderer::NkCullMode::NK_CullMode_None;
						d.vertSrcGL = "Water"; // le HINT : Resources/NKRenderer/Shaders/Water/
						const NkMatHandle tpl = mats->RegisterTemplate(d);
						if (auto *inst = mats->CreateInstance(tpl))
							st->oceanMat = inst->GetHandle();
						// ⚠️ LA QUESTION QUI TRANCHE, ET ELLE SE POSE ICI PLUTOT QU'A L'OEIL :
						// `NkRender3D` ne remplace le pipeline PBR que si `GetPipeline` du
						// gabarit rend un pipeline VALIDE. S'il rend l'invalide, le
						// drawcall reste peint par le PBR -- un repli SILENCIEUX, qu'aucune
						// image ne signale. On compare donc le pipeline du gabarit d'eau a
						// celui du PBR par defaut : egaux ou invalide = ce n'est pas le
						// nuanceur d'eau qui peint.
						const NkPipelineHandle pipeEau = mats->GetPipeline(tpl);
						const NkPipelineHandle pipePBR = mats->GetPipeline(mats->DefaultPBR());
						std::fprintf(stderr,
									 "[OCEAN NUANCEUR] gabarit 'Ocean_Water' (hint dossier=Water) : gabarit valide=%d, "
									 "instance valide=%d | pipeline eau valide=%d (id=%llu), pipeline PBR valide=%d "
									 "(id=%llu), IDENTIQUES=%d\n",
									 (int)tpl.IsValid(), (int)st->oceanMat.IsValid(), (int)pipeEau.IsValid(),
									 (unsigned long long)pipeEau.id, (int)pipePBR.IsValid(),
									 (unsigned long long)pipePBR.id, (int)(pipeEau.id == pipePBR.id));
					}
				}
				// ── COUPLAGE CORPS <-> EAU (2026-09-14) ──────────────────────────
				if (const char *e = std::getenv("NK_OCEAN_CORPS"); e && e[0] == '0')
					st->oceanCorps = false;
				if (st->oceanCorps) {
					st->oceanChamp.Reserve(256u);
					st->oceanWake.gain = 1.f;
					st->oceanWake.damping = 0.7f;
					st->oceanWake.spread = 0.5f;
					st->oceanWake.stepDistance = 0.6f;
					st->oceanBuoy.waterDensity = 1000.f;
					st->oceanBuoy.gravity = math::NK_NORMAL_GRAVITY;
					// LE CUBE part a gauche du plan de repos et glisse vers la droite.
					st->oceanCubePos = {-9.f, st->oceanP.grid.baseY, 0.f};
					st->oceanSillage.Reset(NkVec2f{st->oceanCubePos.x, st->oceanCubePos.z});
					// LES TROIS SPHERES, moins denses que l'eau : elles doivent MONTER et
					// suivre la houle. Elles sont lachees AU-DESSUS du plan pour qu'on les
					// voie tomber, rebondir et se stabiliser -- pas posees a la main sur
					// leur propre reponse.
					const float32 rhoCorps[3] = {350.f, 500.f, 250.f};
					const float32 px[3] = {2.5f, 5.0f, -2.0f};
					const float32 pz[3] = {2.0f, -3.0f, -5.5f};
					// L'amortissement de rayonnement : DERIVE, pas choisi. zeta = 0,25 sur
					// la plus grosse sphere (raideur k = rho g pi a^2, a = rayon de
					// flottaison a l'equilibre). Un seul lambda pour les trois : elles ont
					// des rayons voisins, et le dire vaut mieux qu'en fabriquer trois.
					float32 cEqRef = 0.f;
					const float32 rRef = st->oceanFlotR[2];
					const float32 vRef = 4.f / 3.f * 3.1415926535f * rRef * rRef * rRef;
					const float32 mRef = rhoCorps[2] * vRef;
					math::NkBuoyancyEquilibriumSphere(rRef, mRef, 1000.f, cEqRef);
					const float32 aRef = math::NkSphereWaterlineRadius(rRef, cEqRef);
					const float32 kRef = 1000.f * math::NK_NORMAL_GRAVITY * 3.1415926535f * aRef * aRef;
					st->oceanBuoy.linearDamping = 2.f * 0.25f * math::NkSqrt(kRef * mRef);
					for (uint32 i = 0; i < Demo3DState::kOceanFlot; ++i) {
						const float32 r = st->oceanFlotR[i];
						const float32 v = 4.f / 3.f * 3.1415926535f * r * r * r;
						st->oceanFlotM[i] = rhoCorps[i] * v;
						st->oceanFlotP[i] = {px[i], st->oceanP.grid.baseY + 2.5f, pz[i]};
						st->oceanFlotV[i] = {0.f, 0.f, 0.f};
						st->oceanFlotSillage[i].Reset(NkVec2f{px[i], pz[i]});
					}
					st->oceanP.disturbance = &st->oceanChamp; // <-- LE CABLE QUI MANQUAIT
					std::fprintf(stderr,
								 "[OCEAN CORPS] couplage ACTIF (NK_OCEAN_CORPS=0 pour l'eteindre) : "
								 "1 cube (demi-cote %.2f m, V deplace %.2f m3) qui glisse de x=-9 a "
								 "x=+9 et LAISSE UNE TRACE ; 3 spheres (r %.2f/%.2f/%.2f m, rho "
								 "%.0f/%.0f/%.0f kg/m3) lachees a +2,5 m qui doivent TOMBER, "
								 "remonter et SUIVRE la houle | amortissement derive lambda = %.1f "
								 "N.s/m (zeta 0,25 sur la plus grosse) | sillage : gain %.2f, "
								 "amortissement %.2f /s, etalement %.2f m/s, un lacher tous les "
								 "%.2f m\n",
								 st->oceanCubeDemi, st->oceanCubeVol, st->oceanFlotR[0], st->oceanFlotR[1],
								 st->oceanFlotR[2], rhoCorps[0], rhoCorps[1], rhoCorps[2], st->oceanBuoy.linearDamping,
								 st->oceanWake.gain, st->oceanWake.damping, st->oceanWake.spread,
								 st->oceanWake.stepDistance);
				} else {
					std::fprintf(stderr, "[OCEAN CORPS] couplage ETEINT (NK_OCEAN_CORPS=0) : la "
										 "surface vaut la valeur analytique AU BIT\n");
				}
				const math::NkWaterOptics &o = st->oceanP.optics;
				std::fprintf(
					stderr,
					"[OCEAN COULEUR] shade=%d | FOND PLAT INVENTE (le producteur n'a pas de terrain) : %.2f m sous le "
					"plan, albedo (%.2f %.2f %.2f) | absorption (%.3f %.3f %.3f) m^-1, couleur profonde (%.2f %.2f "
					"%.2f) | ecume : rivage < %.2f m, cretes > %.2f m, deferlement J < %.2f\n",
					(int)st->oceanP.shade, st->oceanP.bottomDepth, st->oceanP.bottomColor.x, st->oceanP.bottomColor.y,
					st->oceanP.bottomColor.z, o.absorption.x, o.absorption.y, o.absorption.z, o.deepColor.x,
					o.deepColor.y, o.deepColor.z, o.shoreDepth, o.crestHeight, o.breakJacobian);
			}
			// ── SONDE VETEMENTS SUR MANNEQUIN (2026-09-05), sous NK_MANNEQUIN_PROBE=1 seulement ─────
			// Le corps (glTF / FBX skinne), ses capsules, ses vetements : Demo3DMannequin.cpp.
			st->mannequin = Demo3DMannequinInit(meshSys);
			if (st->mannequin)
				st->meshCylinderHat = meshSys->GetCylinder();
			if (const char *probe = std::getenv("NK_VFX_PROBE"); probe && probe[0] == '1') {
				if (NkVFXSystem *vfx = ctx.renderer->GetVFX()) {
					NkEmitterDesc d;
					d.position = {0.f, 1.5f, 0.f};
					d.ratePerSec = 400.f;
					d.lifeMin = 1.f;
					d.lifeMax = 2.f;
					d.speedMin = 1.5f;
					d.speedMax = 3.f;
					d.sizeStart = 0.25f;
					d.sizeEnd = 0.f;
					d.colorStart = {1.f, 0.6f, 0.1f, 1.f};
					d.colorEnd = {1.f, 0.1f, 0.f, 0.f};
					d.gravity = {0.f, 0.8f, 0.f};
					d.velocityDir = {0.f, 1.f, 0.f};
					d.velocityRand = 0.6f;
					d.maxParticles = 1000;
					parseWind(std::getenv("NK_VFX_WIND"), d.field);
					if (const char *pm = std::getenv("NK_VFX_MASS"); pm && pm[0])
						d.particleMass = (float32)std::atof(pm); // kg : le vent (newtons) / masse
					// NK_VFX_TARGET=cpu|gpu : la cible de simulation demandee (defaut AUTO = GPU si compute)
					// (2026-09-05).
					if (const char *tg = std::getenv("NK_VFX_TARGET"); tg && tg[0])
						d.simTarget = (tg[0] == 'g')   ? NkSimTarget::NK_SimTarget_GPU
									  : (tg[0] == 'c') ? NkSimTarget::NK_SimTarget_CPU
													   : NkSimTarget::NK_SimTarget_Auto;
					// NK_VFX_DETERMINISTE=1 : fontaine SANS hasard (direction fixe, vitesse fixe, vie fixe ; la
					// rotation reste tiree mais le disque de repli est symetrique) -- deux cibles doivent donner la
					// meme image (2026-09-05).
					if (const char *dm = std::getenv("NK_VFX_DETERMINISTE"); dm && dm[0] == '1') {
						d.velocityRand = 0.f;
						d.velocityDir = {0.35f, 1.f, 0.f};
						d.speedMin = d.speedMax = 2.f;
						d.lifeMin = d.lifeMax = 1.5f;
						d.gravity = {0.f, -3.f, 0.f};
					}
					// NK_VFX_BLEND=additive|alpha|opaque : le melange declare (2026-09-04).
					if (const char *bm = std::getenv("NK_VFX_BLEND"); bm && bm[0]) {
						if (bm[0] == 'a' && bm[1] == 'l')
							d.blend = NkBlendMode::NK_BlendMode_Alpha;
						else if (bm[0] == 'o')
							d.blend = NkBlendMode::NK_BlendMode_Opaque;
						else if (bm[0] == 'm')
							d.blend = NkBlendMode::NK_BlendMode_Multiply; // pas de fabrique : le repli doit se DIRE
						else
							d.blend = NkBlendMode::NK_BlendMode_Additive;
						std::fprintf(stderr, "[VFX PROBE] blend demande : %s -> mode %u\n", bm, (unsigned)d.blend);
					}
					// Borne 2 (2026-09-04). NK_VFX_TEXTURE=damier : un damier 2x2 (magenta / vert,
					// 64x64 texels pour rester net en filtrage lineaire) -- les quatre quadrants
					// doivent se lire sur la particule. NK_VFX_ONE=1 : UNE particule immobile et
					// grande, face camera. NK_VFX_COUNT=N : N particules vivantes en regime etabli
					// (courbe du cout).
					if (const char *tx = std::getenv("NK_VFX_TEXTURE"); tx && tx[0] == 'd') {
						if (NkTextureLibrary *tl = ctx.renderer->GetTextures()) {
							const uint32 S = 64;
							static uint8 px[64 * 64 * 4];
							for (uint32 y = 0; y < S; ++y)
								for (uint32 x = 0; x < S; ++x) {
									const bool magenta = ((x < S / 2) == (y < S / 2));
									uint8 *p = &px[(y * S + x) * 4];
									p[0] = magenta ? 255 : 0;
									p[1] = magenta ? 0 : 255;
									p[2] = magenta ? 255 : 0;
									p[3] = 255;
								}
							NkTextureCreateDesc td;
							td.pixels = px;
							td.width = S;
							td.height = S;
							td.debugName = "VfxProbeDamier";
							d.texture = tl->Create(td);
							std::fprintf(stderr, "[VFX PROBE] texture damier 2x2 (64x64) posee sur l'emetteur\n");
						}
					}
					if (const char *one = std::getenv("NK_VFX_ONE"); one && one[0] == '1') {
						d.ratePerSec = 60.f;			 // nait des la premiere image ; maxParticles = 1 borne a UNE
						d.position = {-1.3f, 0.9f, 0.f}; // a gauche et bas : hors du panneau HUD translucide qui
														 // recouvrait le quadrant haut-droit
						d.lifeMin = d.lifeMax = 1000.f;
						d.speedMin = d.speedMax = 0.f;
						d.sizeStart = d.sizeEnd = 1.5f;
						d.gravity = {0.f, 0.f, 0.f};
						d.velocityRand = 0.f;
						d.colorStart = d.colorEnd = {1.f, 1.f, 1.f, 1.f};
						d.maxParticles = 1;
					}
					if (const char *cnt = std::getenv("NK_VFX_COUNT"); cnt && cnt[0]) {
						const uint32 n = (uint32)std::atoi(cnt);
						d.maxParticles = n;
						d.ratePerSec = (float32)n; // n vivantes en ~1 s, vie 1-2 s : regime etabli ~ n
						if (const char *sz = std::getenv("NK_VFX_SIZE");
							sz && sz[0]) { // taille bornee : mesurer sans surdessin
							d.sizeStart = (float32)std::atof(sz);
							d.sizeEnd = d.sizeStart;
						}
						d.lifeMin = 1.f;
						d.lifeMax = 2.f;
					}
					NkEmitterId eid = vfx->CreateEmitter(d);
					std::fprintf(stderr, "[VFX PROBE] emetteur cree id=%llu (vfx=%p)\n", (unsigned long long)eid.id,
								 (void *)vfx);
				} else {
					std::fprintf(stderr, "[VFX PROBE] GetVFX() == nullptr : sous-systeme VFX non alloue\n");
				}
			}
			st->meshSphere = meshSys->GetSphere();
			st->meshPlane = meshSys->GetPlane();
			st->meshCube = meshSys->GetCube();
			// Volet 2 : le mesh éditable n'est plus une grille test — il est CLONÉ à la
			// volée depuis l'objet sélectionné à l'entrée en Edit Mode (TAB), cf. la
			// section « EDIT MODE » dans la frame. Les primitives (sphère/cube) gardent
			// leurs données CPU (NkMeshDesc::keepCPU par défaut) -> clonage sans readback.

			// ── AIMANTATION (« snap ») — RÉGLÉE POUR LES DEUX MODES ────────────────
			// Auparavant seul le gizmo OBJET était configuré ; le gizmo d'ÉDITION
			// gardait les défauts de la classe. Ils coïncidaient, donc l'aimantation
			// paraissait identique dans les deux modes — mais par accident : changer
			// le pas ici n'aurait rien changé en édition. Les deux sont désormais
			// réglés au même endroit, ce qui rend la coïncidence VOULUE.
			//   translate (unités monde) · rotation (degrés) · échelle (delta).
			for (renderer::NkGizmo3D *gz : {&st->gizmo, &st->editGizmo}) {
				gz->SetSnapSteps(/*translate*/ 0.5f, /*rotation°*/ 15.f, /*échelle*/ 0.1f);
				// Bascule PERSISTANTE façon Blender (Shift+Tab), que Ctrl inverse.
				// Éteinte par défaut : Ctrl aimante, comme avant.
				gz->SetSnapEnabled(false);
				// Grille ABSOLUE : NK_SNAP_ABS=1. Par défaut incrément RELATIF, qui est
				// aussi le défaut de Blender.
				if (const char *sa = getenv("NK_SNAP_ABS"))
					gz->SetSnapAbsolute(sa[0] && sa[0] != '0');
				if (const char *so = getenv("NK_SNAP_ON"))
					gz->SetSnapEnabled(so[0] && so[0] != '0');
				if (const char *ss = getenv("NK_SNAP_STEP"))
					gz->SetSnapTranslate((float32)atof(ss));
			}

			// ── Phase E.6 : creation procedurale des cookies + bind ──────────────
			auto *texLib = ctx.renderer->GetTextures();
			auto *r3d = ctx.renderer->GetRender3D();
			auto *device = ctx.renderer->GetDevice();

			// ── NkVSM v2 : caster ALPHA-TESTED de validation ─────────────────────
			// Panneau "feuillage" : disques de matiere (alpha=255) sur fond TROUE
			// (alpha=0). SetCastShadowAlphaTest(true) -> l'ombre projetee au sol
			// doit montrer les TROUS entre les disques (pipeline Shadow_AlphaTest)
			// et non le rectangle plein. NB : la passe COULEUR reste opaque (le
			// PBR ne fait pas d'alpha-blend) — c'est l'OMBRE qui valide la feature.
			if (texLib && ctx.renderer->GetMaterials()) {
				const uint32 TW = 128, TH = 128;
				NkVector<uint8> px;
				px.Resize((usize)TW * TH * 4u);
				for (uint32 y = 0; y < TH; y++) {
					for (uint32 x = 0; x < TW; x++) {
						const int32 lx = (int32)(x % 32) - 16;
						const int32 ly = (int32)(y % 32) - 16;
						const bool inDisc = (lx * lx + ly * ly) <= 12 * 12;
						uint8 *p = &px[((usize)y * TW + x) * 4u];
						p[0] = 46;
						p[1] = inDisc ? 168 : 60;
						p[2] = 52;
						p[3] = inDisc ? 255 : 0;
					}
				}
				NkTextureCreateDesc td;
				td.pixels = px.Data();
				td.width = TW;
				td.height = TH;
				td.srgb = true;
				td.debugName = "Demo3D_MaskedLeaf";
				st->maskedTex = texLib->Create(td);
				// NB : le template PBR est enregistre sous "Default_PBR" — on passe
				// par l'overload TYPE (pas de nom en dur qui casse silencieusement).
				st->maskedMat =
					NkMaterial::Create(ctx.renderer->GetMaterials(), NkMaterialType::NK_MaterialType_PBR_Metallic);
				if (!st->maskedMat)
					logger.Errorf("[Demo3D] Creation material panneau masked KO\n");
				if (st->maskedMat && st->maskedTex.IsValid())
					st->maskedMat->SetAlbedoMap(st->maskedTex)->SetRoughness(0.8f)->SetCastShadowAlphaTest(true);
			}
			if (texLib && r3d) {
				// Phase H : test de la pipeline file-based.
				// On genere un PNG "test_pattern.png" puis on le charge via
				// NkTextureLibrary::Load(). Si la chaine fonctionne, on l'utilise
				// comme cookie spot (plus visible que le procedural en RAM car
				// sample par texture(...) GLSL avec mips). Fallback : cookie
				// procedural (CreateWindowCookie) si Load echoue.
				const char *pngPath = nullptr;
				if (GenerateTestPatternPNG(kPhaseHTestPathPrimary)) {
					pngPath = kPhaseHTestPathPrimary;
				} else if (GenerateTestPatternPNG(kPhaseHTestPathFallback)) {
					pngPath = kPhaseHTestPathFallback;
				}

				if (pngPath) {
					NkLoadOptions opts;
					// Cookie : on veut le PNG en valeur lineaire (pas de gamma)
					// pour que la modulation lumiere*cookie soit correcte. On
					// pourrait passer srgb=true pour un albedo PBR classique.
					opts.srgb = false;
					opts.genMipmaps = true;	  // mips utiles pour cookie
					opts.useClampEdge = true; // cookie : pas de tiling
					opts.debugName = "Demo3D_PhaseH_TestPattern";
					st->cookieWindow = texLib->Load(NkString(pngPath), opts);
					if (st->cookieWindow.IsValid() && st->cookieWindow.id != texLib->GetError().id) {
						logger.Info("[Demo3D][Phase H] PNG charge OK depuis '{0}'\n", pngPath);
						st->phaseHLoadOk = true;
					} else {
						logger.Errorf("[Demo3D][Phase H] Echec Load PNG, fallback procedural\n");
						st->cookieWindow = CreateWindowCookie(texLib);
					}
				} else {
					logger.Errorf("[Demo3D][Phase H] Impossible d'ecrire le PNG de test, fallback procedural\n");
					st->cookieWindow = CreateWindowCookie(texLib);
				}

				if (st->cookieWindow.IsValid()) {
					r3d->SetLightCookie3D(0, texLib->GetRHIHandle(st->cookieWindow));
					logger.Info("[Demo3D] Cookie 2D bind au slot 0\n");
				}
				// E.6b : cube cookie pour le point light rouge (procedural, OK).
				if (device) {
					st->cookieCube = CreateLanternCubeCookie(texLib, device);
					if (st->cookieCube.IsValid()) {
						r3d->SetLightCookieCube3D(0, texLib->GetRHIHandle(st->cookieCube));
						logger.Info("[Demo3D] Lantern cube cookie cree + bind au slot 0\n");
					}
				}
			}

			// ── Shortcuts clavier pour tweak des params shadow en live ──
			// [ / ] : shadowBias -+ 0.0005
			// , / . : sceneRadius -+ 1.0
			// P     : cycle PCF mode
			// R     : reset to defaults
			// V     : toggle VSync (utile pour mesurer le vrai FPS GPU)
			auto *shadowSys = ctx.renderer->GetShadow();
			auto *renderer = ctx.renderer;
			// Molette souris -> zoom caméra (accumulée ici, appliquée dans Demo3D_Frame).
			NkEvents().AddEventCallback<NkMouseWheelVerticalEvent>([st](NkMouseWheelVerticalEvent *e) {
				// Corps de la fonction locale.
				st->wheelAccum += e->GetDeltaY();
			});
			// Clic GAUCHE -> demande de sélection (ray-pick, traité dans Demo3D_Frame).
			NkEvents().AddEventCallback<NkMouseButtonPressEvent>([st](NkMouseButtonPressEvent *e) {
				if (e->GetButton() == NkMouseButton::NK_MouseButton_Left) {
					st->pickPending = true;
					st->pickX = e->GetX();
					st->pickY = e->GetY();
				}
				// CURSEUR 3D façon Blender : Shift + clic DROIT le place sous la souris
				// (raycast sur la surface visible, repli sur le plan du sol y=0). Le clic
				// droit SEUL reste libre (regard de la caméra fly).
				// Clic DROIT pendant une operation MODALE : annulation (convention Blender).
				if (e->GetButton() == NkMouseButton::NK_MouseButton_Right && st->modalOp != 0 &&
					!(NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift)))
					st->modalCancelPending = true;
				if (e->GetButton() == NkMouseButton::NK_MouseButton_Right &&
					(NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift))) {
					st->cursorPlacePending = true;
					st->cursorPX = (float32)e->GetX();
					st->cursorPY = (float32)e->GetY();
				}
			});
			// F : bascule caméra ÉDITEUR (orbit) <-> SIMULATION (fly). En EDIT MODE, F crée
			// une face (n-gon) depuis la sélection -> ne pas basculer la caméra.
			NkEvents().AddEventCallback<NkKeyPressEvent>([st](NkKeyPressEvent *e) {
				if (e->GetKey() == NkKey::NK_Key_F && !st->editMode) {
					st->useSimCam = !st->useSimCam;
					logger.Info("[Demo3D] Camera = {0}\n", st->useSimCam
															   ? "SIMULATION (fly: WASD+clic droit)"
															   : "EDITEUR (orbit: milieu/Shift+milieu/molette)");
				}
			});
			// H : CONDUIRE <-> EDITER (2026-09-13, sonde VEHICULE). En conduite, la
			// caméra suit la voiture et les flèches pilotent ; en édition, on retrouve
			// la caméra orbit/fly et la voiture roule sur son erre. La bascule n'existe
			// que si la sonde est active — sans elle, H reste libre.
			NkEvents().AddEventCallback<NkKeyPressEvent>([st](NkKeyPressEvent *e) {
				if (e->GetKey() == NkKey::NK_Key_H && st->veh && !st->editMode) {
					st->vehDrive = !st->vehDrive;
					st->vehCamInit = false; // la caméra se replace sans glisser depuis l'ancienne pose
					logger.Info("[Demo3D] Vehicule = {0}\n",
								st->vehDrive
									? "CONDUITE (fleches = braquer/accelerer, Bas = marche arriere, Espace = frein)"
									: "EDITEUR (la voiture continue sur son erre)");
				}
			});
			// Pavé numérique façon Blender : 1=FRONT (Ctrl=BACK) · 3=RIGHT (Ctrl=LEFT) ·
			// 7=TOP (Ctrl=BOTTOM). Snap de la caméra éditeur.
			NkEvents().AddEventCallback<NkKeyPressEvent>([st](NkKeyPressEvent *e) {
				auto &c = st->editorCam;
				const NkVec3f t = c.GetTarget();
				const float32 d = c.GetDistance();
				const float32 P = 1.55f; // ~90° (clamp pitch)
				const bool ctrl =
					NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
				const NkKey k = e->GetKey();
				bool axisView = false;
				if (k == NkKey::NK_Key_Numpad_1) {
					axisView = true;
					if (!ctrl) {
						c.SetCenter(t, d, 1.5708f, 0.f);
						logger.Info("[Demo3D] Vue FRONT (ortho)\n");
					} else {
						c.SetCenter(t, d, -1.5708f, 0.f);
						logger.Info("[Demo3D] Vue BACK (ortho)\n");
					}
				} else if (k == NkKey::NK_Key_Numpad_3) {
					axisView = true;
					if (!ctrl) {
						c.SetCenter(t, d, 0.f, 0.f);
						logger.Info("[Demo3D] Vue RIGHT (ortho)\n");
					} else {
						c.SetCenter(t, d, 3.1416f, 0.f);
						logger.Info("[Demo3D] Vue LEFT (ortho)\n");
					}
				} else if (k == NkKey::NK_Key_Numpad_7) {
					axisView = true;
					if (!ctrl) {
						c.SetCenter(t, d, 0.f, P);
						logger.Info("[Demo3D] Vue TOP (ortho)\n");
					} else {
						c.SetCenter(t, d, 0.f, -P);
						logger.Info("[Demo3D] Vue BOTTOM (ortho)\n");
					}
				} else if (k == NkKey::NK_Key_Numpad_5) {
					st->orthoView = !st->orthoView;
					logger.Info("[Demo3D] Projection = {0}\n", st->orthoView ? "ORTHO" : "PERSPECTIVE");
				} // pavé 5 = toggle ortho/persp
				// ── NK_GI_TEST : pilotage du mur rouge et A/B de l'indirect ──────
				// Touches actives UNIQUEMENT sous l'override, pour ne rien voler au
				// keymap habituel de la démo.
				else if (st->giTest && (k == NkKey::NK_Key_Numpad_4 || k == NkKey::NK_Key_Numpad_6 ||
										k == NkKey::NK_Key_Numpad_8 || k == NkKey::NK_Key_Numpad_2)) {
					const float32 step = 0.35f;
					if (k == NkKey::NK_Key_Numpad_4)
						st->giWallOffset.x -= step;
					else if (k == NkKey::NK_Key_Numpad_6)
						st->giWallOffset.x += step;
					else if (k == NkKey::NK_Key_Numpad_8)
						st->giWallOffset.z -= step;
					else
						st->giWallOffset.z += step;
					st->giDirty = true; // le GI est recalculé : l'indirect SUIT le mur
				} else if (st->giTest && k == NkKey::NK_Key_Numpad_0) {
					st->giOn = !st->giOn;
					st->giDirty = true;
					logger.Info("[Demo3D] GI {0}\n", st->giOn ? "ON" : "OFF");
				} else if (st->giTest && k == NkKey::NK_Key_Numpad_9) {
					st->giAuto = !st->giAuto;
					logger.Info("[Demo3D] va-et-vient auto du mur : {0}\n", st->giAuto ? "ON" : "OFF");
				}
				if (axisView)
					st->orthoView = true; // vue axiale -> ortho auto (façon Blender)
			});
			// Réglages viewport/debug sur F-keys (hors keymap Blender essentiel) :
			//   F1=grille on/off · F2/F3/F4=grille internes/majeures/axes · F11/F12=opacité plan -/+
			//   V=VSync
			NkEvents().AddEventCallback<NkKeyPressEvent>([renderer, st](NkKeyPressEvent *e) {
				const NkKey k = e->GetKey();
				if (k == NkKey::NK_Key_V) {
					static bool vsync = true;
					vsync = !vsync;
					renderer->SetVSync(vsync);
					logger.Info("[Demo3D] VSync = {0}\n", vsync);
				}
				if (auto *r3d = renderer->GetRender3D()) {
					// Z (hors drag, SANS Alt) = cycle mode d'affichage façon Blender :
					// RENDERED -> SOLID -> WIREFRAME. (En drag, Z = verrou d'axe ;
					// Alt+Z = toggle X-ray en Edit Mode, géré dans le keymap.)
					const bool altHeld =
						NkInput.IsKeyDown(NkKey::NK_Key_Left_Alt) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Alt);
					const bool ctrlHeld =
						NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
					// !ctrl : Ctrl+Z est réservé à l'UNDO en edit mode (ne pas cycler l'affichage).
					if (k == NkKey::NK_Key_Z && !altHeld && !ctrlHeld && !st->gizmo.IsDragging() &&
						!st->editGizmo.IsDragging()) {
						st->shadingMode = (st->shadingMode + 1) % 6;
						const char *sm[6] = {"RENDERED", "SOLID", "WIREFRAME", "NORMAL", "UV", "AO"};
						// viewMode shader : 0=PBR éclairé, 1=matcap unlit, 2=normal, 3=uv, 4=ao.
						const int32 vm[6] = {0, 1, 1, 2, 3, 4};
						r3d->SetWireframe(st->shadingMode == 2); // wireframe = rasterizer fil de fer
						r3d->SetViewMode(vm[st->shadingMode]);
						logger.Info("[Demo3D] Affichage = {0}\n", sm[st->shadingMode]);
					}
					// B : cycle la SOURCE DE COULEUR en edit/unlit (façon "Color" du mode
					// Solid de Blender) : MATERIAL -> GRIS -> CUSTOM.
					if (k == NkKey::NK_Key_B) {
						st->unlitColorMode = (st->unlitColorMode + 1) % 3;
						const char *cm[3] = {"MATERIAL", "GRIS", "CUSTOM"};
						logger.Info("[Demo3D] Couleur unlit/edit = {0}\n", cm[st->unlitColorMode]);
					}
					// M : cycle le preset MatCap (effet en mode SOLID/WIREFRAME).
					// En EDIT MODE, M = Merge (soudure) -> ne pas cycler le matcap.
					if (k == NkKey::NK_Key_M && !st->editMode) {
						r3d->SetMatcap(r3d->Matcap() + 1);
						// Nom lu dans NkMatcapLibrary : source unique, pas de liste dupliquee
						// ici qui se desynchroniserait du contenu reel de l'atlas.
						logger.Info("[Demo3D] MatCap = {0} ({1}/{2})\n", renderer::NkMatcapLibrary::Name(r3d->Matcap()),
									r3d->Matcap() + 1, (int32)renderer::NkRender3D::kMatcapCount);
					}
					auto &g = r3d->GetInfiniteGridParams();
					if (k == NkKey::NK_Key_F1) {
						bool on = !r3d->IsInfiniteGridEnabled();
						r3d->SetInfiniteGridEnabled(on);
						logger.Info("[Demo3D] Grille = {0}\n", on);
					}
					if (k == NkKey::NK_Key_F2) {
						g.showMinor = !g.showMinor;
						logger.Info("[Demo3D] Grille internes = {0}\n", g.showMinor);
					}
					if (k == NkKey::NK_Key_F3) {
						g.showMajor = !g.showMajor;
						logger.Info("[Demo3D] Grille majeures = {0}\n", g.showMajor);
					}
					if (k == NkKey::NK_Key_F4) {
						g.showAxes = !g.showAxes;
						logger.Info("[Demo3D] Grille axes = {0}\n", g.showAxes);
					}
					if (k == NkKey::NK_Key_F11) {
						g.cellColor.w = NkMax(0.0f, g.cellColor.w - 0.05f);
						logger.Info("[Demo3D] Opacite plan = {0}\n", g.cellColor.w);
					}
					if (k == NkKey::NK_Key_F12) {
						g.cellColor.w = NkMin(1.0f, g.cellColor.w + 0.05f);
						logger.Info("[Demo3D] Opacite plan = {0}\n", g.cellColor.w);
					}
					// F5/F6 = sauver/charger la SESSION d'édition -> ne marchent qu'en EDIT MODE.
					if ((k == NkKey::NK_Key_F5 || k == NkKey::NK_Key_F6) && !st->editMode)
						logger.Info("[Demo3D] {0} : entre d'abord en EDIT MODE (Tab) sur un objet selectionne\n",
									k == NkKey::NK_Key_F5 ? "F5 (sauver session)" : "F6 (charger session)");
				}
			});
			// ── KEYMAP GIZMO façon Blender ────────────────────────────────────────
			//   G / R / S = translate / rotate / scale (hors drag)  ·  C = combiné  ·  TAB = cycle
			//   Alt+G / Alt+R / Alt+S = efface translation / rotation / échelle des sélectionnés
			//   A = tout sélectionner  ·  Alt+A = tout désélectionner  ·  , = orientation (G/L/N)
			//   (pendant un drag : X/Y/Z = verrou d'axe, Ctrl = snap)
			NkEvents().AddEventCallback<NkKeyPressEvent>([st](NkKeyPressEvent *e) {
				const NkKey k = e->GetKey();
				const bool alt =
					NkInput.IsKeyDown(NkKey::NK_Key_Left_Alt) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Alt);
				const char *mn[4] = {"TRANSLATE", "ROTATE", "SCALE", "COMBINE (T+R+S)"};
				using GZ = renderer::NkGizmo3D;
				// SHIFT+TAB : bascule l'AIMANTATION, comme Blender — et comme lui, Ctrl
				// l'INVERSE ensuite le temps d'un geste. Testé AVANT le TAB nu, sinon la
				// combinaison entrerait en mode édition. Réglée sur les DEUX gizmos : une
				// aimantation qui ne vaudrait que dans un mode serait pire qu'aucune.
				if (k == NkKey::NK_Key_Tab &&
					(NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift))) {
					const bool on = !st->gizmo.IsSnapEnabled();
					st->gizmo.SetSnapEnabled(on);
					st->editGizmo.SetSnapEnabled(on);
					logger.Info("[Demo3D] Aimantation = {0} (pas {1}, grille {2}) — Ctrl inverse\n", on ? "ON" : "off",
								st->gizmo.SnapTranslate(), st->gizmo.IsSnapAbsolute() ? "ABSOLUE" : "increment");
					return;
				}
				// TAB : bascule OBJET <-> EDIT MODE. Traité côté frame (accès meshSys pour
				// cloner le mesh de l'objet sélectionné). Façon Blender.
				if (k == NkKey::NK_Key_Tab) {
					st->editTogglePending = true;
					return;
				}
				const bool shiftG =
					NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
				// ── OMBRAGE FLAT / SMOOTH (Blender : menu Object > Shade Flat/Smooth, ou
				//    Mesh > Shading en Edit Mode). Blender n'a PAS de raccourci direct : on
				//    prend Shift+S = SMOOTH et Shift+F = FLAT (S et F seules restent l'échelle
				//    et « créer une face »). Traité côté frame (accès meshSys pour resync).
				// !alt : Shift+ALT+S est reserve a TO SPHERE (edition spherique, cf. plus bas)
				// -> sans ce garde, l'ombrage smooth avalerait la combinaison.
				if (shiftG && !alt && (k == NkKey::NK_Key_S || k == NkKey::NK_Key_F)) {
					if (!st->editMode) {
						// LIMITE ASSUMÉE : hors édition, les objets partagent la MÊME primitive
						// GPU — changer leur ombrage la modifierait pour tous. On passe donc par
						// l'Edit Mode (le maillage y est cloné) ; le résultat PERSISTE ensuite en
						// mode objet, l'objet adoptant son mesh édité à la sortie (TAB).
						logger.Info("[Demo3D] Ombrage : entre en EDIT MODE (Tab) sur l'objet, puis "
									"Shift+S (smooth) / Shift+F (flat)\n");
					} else
						st->editShadePending = (k == NkKey::NK_Key_S) ? 1 : 2;
					return;
				}
				// ── POINT DE PIVOT (Blender : touche `.`) — cycle les 5 modes ────────
				//    Alt+`.` = remet le CURSEUR 3D à l'origine du monde.
				//    (Le placement du curseur 3D = Shift + clic DROIT, cf. callback souris.)
				if (k == NkKey::NK_Key_Period) {
					if (alt) {
						st->cursor3D = {0.f, 0.f, 0.f};
						logger.Info("[Demo3D] Curseur 3D remis a l'origine\n");
					} else {
						// Les DEUX gizmos (objet + édition) partagent le mode : un seul réglage
						// utilisateur, valable en mode OBJET comme en mode ÉDITION.
						st->gizmo.CyclePivot();
						st->editGizmo.SetPivotMode(st->gizmo.PivotMode());
						logger.Info("[Demo3D] Point de pivot = {0}\n", st->gizmo.PivotName());
					}
					return;
				}
				// En EDIT MODE : touches 1/2/3 = sous-mode sélection VERTEX / EDGE / FACE.
				if (st->editMode) {
					// 1/2/3 = mode SEUL (vertex/arête/face) ; Shift+1/2/3 = COMBINER (toggle),
					// façon Blender (on peut avoir plusieurs modes actifs à la fois).
					{
						const bool shiftK =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
						int32 bit = (k == NkKey::NK_Key_Num_1)	 ? 1
									: (k == NkKey::NK_Key_Num_2) ? 2
									: (k == NkKey::NK_Key_Num_3) ? 4
																 : 0;
						if (bit) {
							if (shiftK)
								st->editSelMask ^= bit;
							else
								st->editSelMask = bit;
							if (st->editSelMask == 0)
								st->editSelMask = bit; // toujours >=1 mode actif
							st->editOverlayDirty = true;
							logger.Info("[Demo3D] Edit modes = {0}{1}{2}\n", (st->editSelMask & 1) ? "V" : "-",
										(st->editSelMask & 2) ? "E" : "-", (st->editSelMask & 4) ? "F" : "-");
							return;
						}
					}
					// ── BEVEL / CHANFREIN (façon Blender) ──────────────────────────
					// Ctrl+B = bevel d'ARÊTE · Ctrl+Shift+B = bevel de SOMMET (Blender à
					// l'identique). B SEULE reste la sélection RECTANGLE : on intercepte donc
					// AVANT elle, et on ajoute Alt+B / Alt+Shift+B pour régler les propriétés
					// de l'outil (segments / largeur), à la place de la molette modale.
					if (k == NkKey::NK_Key_B) {
						const bool shiftB =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
						const bool ctrlB =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
						if (ctrlB) {
							// MODAL (façon Blender) : lance l'operation en APERCU ; la souris regle la
							// largeur, la molette les segments, clic gauche confirme, Echap/clic droit annule.
							st->modalStartPending = shiftB ? 2 : 1;
							return;
						}
						if (alt) {
							if (shiftB) {
								// Largeur : AUTO (0) -> 3 % -> 6 % -> 10 % -> AUTO. Les valeurs sont
								// des fractions de la diagonale de bbox, résolues côté NkEditMesh.
								const float32 cyc[4] = {0.f, 0.05f, 0.12f, 0.25f};
								int32 i = 0;
								for (int32 j = 0; j < 4; j++)
									if (st->bevelOffset == cyc[j])
										i = j;
								st->bevelOffset = cyc[(i + 1) % 4];
								logger.Info("[Demo3D] Bevel largeur = {0}\n",
											st->bevelOffset <= 0.f ? "AUTO (6% bbox)" : "manuelle");
							} else {
								const int32 cyc[5] = {1, 2, 3, 4, 6};
								int32 i = 0;
								for (int32 j = 0; j < 5; j++)
									if (st->bevelSegments == cyc[j])
										i = j;
								st->bevelSegments = cyc[(i + 1) % 5];
								logger.Info("[Demo3D] Bevel segments = {0}\n", st->bevelSegments);
							}
							return;
						}
					}
					// ── OUTILS DE SÉLECTION (façon Blender) ────────────────────────
					// B = arme la sélection RECTANGLE (le prochain glisser trace la boîte).
					// C = bascule le mode CERCLE (on « peint » en maintenant le clic ;
					//     molette = rayon). Échap = quitte l'outil courant.
					// (Le LASSO n'a pas de touche : Ctrl + glisser, comme dans Blender.)
					if (k == NkKey::NK_Key_B) {
						st->selTool = (st->selTool == 1) ? 0 : 1;
						st->selDragging = false;
						logger.Info("[Demo3D] Selection RECTANGLE : {0}\n",
									st->selTool == 1 ? "ARMEE (glisser)" : "off");
						return;
					}
					if (k == NkKey::NK_Key_C) {
						st->selTool = (st->selTool == 3) ? 0 : 3;
						st->selDragging = false;
						logger.Info("[Demo3D] Selection CERCLE : {0}\n",
									st->selTool == 3 ? "ON (clic=peindre, molette=rayon)" : "off");
						return;
					}
					// Echap pendant une operation MODALE : annulation (retour a l'etat initial).
					if (k == NkKey::NK_Key_Escape && st->modalOp != 0) {
						st->modalCancelPending = true;
						return;
					}
					if (k == NkKey::NK_Key_Escape && st->selTool != 0) {
						st->selTool = 0;
						st->selDragging = false;
						st->selLasso.Clear();
						logger.Info("[Demo3D] Outil de selection : annule\n");
						return;
					}
					// Alt+Z : toggle X-RAY (voir/sélectionner à travers le mesh), façon Blender.
					if (k == NkKey::NK_Key_Z && alt) {
						st->editXray = !st->editXray;
						st->editOverlayDirty = true;
						logger.Info("[Demo3D] X-ray = {0}\n", st->editXray);
						return;
					}
					// Ctrl+Z = ANNULER · Ctrl+Shift+Z / Ctrl+Y = RÉTABLIR (historique d'édition).
					// Traité côté frame (accès meshSys pour resync). Façon Blender.
					{
						const bool ctrlZ =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
						const bool shiftZ =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
						if (ctrlZ && k == NkKey::NK_Key_Z) {
							if (shiftZ)
								st->editRedoPending = true;
							else
								st->editUndoPending = true;
							return;
						}
						if (ctrlZ && k == NkKey::NK_Key_Y) {
							st->editRedoPending = true;
							return;
						}
					}
					// P : REJOUE le journal des commandes depuis le maillage de base (preuve que
					// la couche de commandes est scriptable -> modificateurs + données IA).
					if (k == NkKey::NK_Key_P) {
						st->editReplayPending = true;
						return;
					}
					// F5 / F6 : SAUVER / CHARGER la session (journal sérialisé sur disque).
					if (k == NkKey::NK_Key_F5) {
						st->editSavePending = true;
						return;
					}
					if (k == NkKey::NK_Key_F6) {
						st->editLoadPending = true;
						return;
					}
					// F7 = AJOUTER le modificateur du type courant · F8/F9 = changer de type
					// · F10 = vider la pile. Le type courant est journalise a chaque
					// changement : sans cela, avec 17 entrees, on ne saurait pas ce qu'on
					// s'apprete a ajouter.
					if (k == NkKey::NK_Key_F7) {
						st->editAddModPending = st->editModTypePick;
						return;
					}
					if (k == NkKey::NK_Key_F8 || k == NkKey::NK_Key_F9) {
						const int32 last = (int32)renderer::NkModifierType::NK_ModifierType_Smooth_By_Angle;
						st->editModTypePick += (k == NkKey::NK_Key_F9) ? 1 : -1;
						if (st->editModTypePick < 0)
							st->editModTypePick = last;
						if (st->editModTypePick > last)
							st->editModTypePick = 0;
						uint32 np = 0;
						renderer::NkModifierParams((renderer::NkModifierType)st->editModTypePick, np);
						logger.Info("[Demo3D] Type a ajouter (F7) = [{0}] {1} — {2} parametres\n", st->editModTypePick,
									renderer::NkModifierTypeName((renderer::NkModifierType)st->editModTypePick), np);
						return;
					}
					if (k == NkKey::NK_Key_F10) {
						st->editClearModPending = true;
						return;
					}
					// Réglage du modificateur ACTIF : ] augmente · [ diminue le param principal ·
					// \ change de modificateur actif (Mirror=axe, Array=copies, Subsurf=niveaux).
					if (k == NkKey::NK_Key_Right_Bracket) {
						st->editModAdjustPending = +1;
						return;
					}
					if (k == NkKey::NK_Key_Left_Bracket) {
						st->editModAdjustPending = -1;
						return;
					}
					// ── GESTION DE LA PILE (Blender : panneau Modificateurs) ─────────
					// L'ORDRE de la pile est un parametre de RESULTAT — miroir puis tableau
					// ne donne pas la meme chose que tableau puis miroir — donc deplacer une
					// entree n'est pas un confort d'interface. Toutes ces touches sont sous
					// SHIFT pour ne pas voler les raccourcis d'edition existants :
					//   Shift+\   parametre suivant du modificateur actif
					//   Shift+Haut / Shift+Bas   monter / descendre dans la pile
					//   Shift+E   activer/desactiver     Shift+D   dupliquer
					//   Shift+Suppr  retirer             Shift+Entree  APPLIQUER (destructif)
					if (k == NkKey::NK_Key_Backslash && shiftG) {
						st->editModParamCyclePending = true;
						return;
					}
					if (shiftG && (k == NkKey::NK_Key_Up || k == NkKey::NK_Key_Down)) {
						st->editModStackOp = (k == NkKey::NK_Key_Up) ? 1 : 2;
						return;
					}
					if (shiftG && k == NkKey::NK_Key_E) {
						st->editModStackOp = 3;
						return;
					}
					if (shiftG && k == NkKey::NK_Key_D) {
						st->editModStackOp = 4;
						return;
					}
					if (shiftG && k == NkKey::NK_Key_Delete) {
						st->editModStackOp = 5;
						return;
					}
					if (shiftG && k == NkKey::NK_Key_Enter) {
						st->editModStackOp = 6; // APPLIQUER : destructif, snapshot d'annulation pose
						return;
					}
					if (k == NkKey::NK_Key_Backslash) {
						st->editModCyclePending = true;
						return;
					}
					// A / Alt+A : tout sélectionner / désélectionner (les VERTICES).
					if (k == NkKey::NK_Key_A) {
						const uint8 v = alt ? 0 : 1;
						for (uint32 i = 0; i < (uint32)st->vertSel.Size(); i++)
							st->vertSel[i] = v;
						st->editOverlayDirty = true;
						return;
					}
					// Outils topologie (hors drag). Shift+touche = règle la PROPRIÉTÉ de l'outil
					// (façon Blender) ; touche seule = applique.
					if (!st->editGizmo.IsDragging()) {
						const bool shiftK =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
						const bool ctrlK =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
						// Ctrl+R = LOOP CUT (boucle d'arêtes) depuis l'arête sélectionnée.
						// Ctrl+Shift+R = règle le NOMBRE de coupes (1..5), façon molette Blender.
						if (k == NkKey::NK_Key_R && ctrlK) {
							if (shiftK) {
								st->loopCuts = (st->loopCuts % 5) + 1;
								logger.Info("[Demo3D] Loop cut : {0} coupe(s)\n", st->loopCuts);
							} else
								st->modalStartPending =
									4; // MODAL : anneau previsualise au survol, molette = nb de coupes
							return;
						}
						if (k == NkKey::NK_Key_E) {
							if (shiftK) {
								st->extrudeIndividual = !st->extrudeIndividual;
								logger.Info("[Demo3D] Extrude = {0}\n",
											st->extrudeIndividual ? "INDIVIDUEL" : "REGION");
							} else
								st->modalStartPending = 6; // MODAL : la souris tire l'extrusion le long de la normale
							return;
						}
						if (k == NkKey::NK_Key_X) {
							// Ctrl+X = DISSOLVE contextuel (Blender) : fusionne au lieu de trouer.
							// X seule reste « supprimer les faces » (déjà en place).
							if (ctrlK)
								st->editDissolvePending = 1;
							else
								st->editDeletePending = true;
							return;
						}
						if (k == NkKey::NK_Key_M) {
							if (shiftK) {
								st->mergeMode = (st->mergeMode + 1) % 6; // 6 modes facon Blender
								const char *mm[6] = {"CENTER", "FIRST", "LAST", "AT CURSOR", "COLLAPSE", "BY DISTANCE"};
								logger.Info("[Demo3D] Merge = {0}\n", mm[st->mergeMode]);
							} else
								st->editMergePending = true;
							return;
						}
						if (k == NkKey::NK_Key_F) {
							st->editMakeFacePending = true;
							return;
						}
						// J = SPIN / RÉVOLUTION. Blender n'a PAS de raccourci par défaut pour
						// Spin (menu Mesh > Spin) : on prend J, libre chez nous. Shift+J = pas,
						// Alt+J = angle. Le centre est le CURSEUR 3D, comme dans Blender.
						if (k == NkKey::NK_Key_J) {
							if (shiftK) {
								const int32 cyc[4] = {6, 12, 24, 32};
								int32 i = 0;
								for (int32 j = 0; j < 4; j++)
									if (st->spinSteps == cyc[j])
										i = j;
								st->spinSteps = cyc[(i + 1) % 4];
								logger.Info("[Demo3D] Spin pas = {0}\n", st->spinSteps);
							} else if (alt) {
								const float32 cyc[3] = {360.f, 180.f, 90.f};
								int32 i = 0;
								for (int32 j = 0; j < 3; j++)
									if (st->spinAngleDeg == cyc[j])
										i = j;
								st->spinAngleDeg = cyc[(i + 1) % 3];
								logger.Info("[Demo3D] Spin angle = {0} deg\n", st->spinAngleDeg);
							} else
								st->modalStartPending = 5; // MODAL : souris = angle, molette = nb de pas
							return;
						}
						// V = EDGE SPLIT (Blender met « rip » sur V ; V était libre chez nous,
						// on y place la dé-soudure d'arêtes, qui en est la variante topologique).
						// Shift+V = cycle l'écartement de la déchirure.
						if (k == NkKey::NK_Key_V) {
							if (shiftK) {
								const float32 cyc[3] = {0.f, 0.15f, 0.35f};
								int32 i = 0;
								for (int32 j = 0; j < 3; j++)
									if (st->splitGap == cyc[j])
										i = j;
								st->splitGap = cyc[(i + 1) % 3];
								logger.Info("[Demo3D] Edge split ecart = {0}\n",
											st->splitGap <= 0.f ? "AUTO (1% bbox)" : "large");
							} else
								st->editSplitPending = true;
							return;
						}
						// I = INSET FACES (Blender à l'identique — I était libre chez nous).
						// Shift+I = bascule INDIVIDUEL / RÉGION · Alt+I = cycle la profondeur.
						if (k == NkKey::NK_Key_I) {
							if (shiftK) {
								st->insetIndividual = !st->insetIndividual;
								logger.Info("[Demo3D] Inset = {0}\n", st->insetIndividual ? "INDIVIDUEL" : "REGION");
							} else if (alt) {
								const float32 cyc[3] = {0.f, -0.2f, 0.2f}; // plat · creux · bossage
								int32 i = 0;
								for (int32 j = 0; j < 3; j++)
									if (st->insetDepth == cyc[j])
										i = j;
								st->insetDepth = cyc[(i + 1) % 3];
								logger.Info("[Demo3D] Inset profondeur = {0}\n", st->insetDepth);
							} else
								st->modalStartPending = 3; // MODAL : la souris regle l'epaisseur
							return;
						}
						// ── EDITION SPHERIQUE / RADIALE (MODALES) ─────────────────────
						// Shift+Alt+S = TO SPHERE (raccourci IDENTIQUE a Blender).
						// Ctrl+Alt+S  = SHRINK/FATTEN. Blender utilise Alt+S, mais Alt+S est
						// DEJA PRIS ici par « effacer l'echelle du gizmo » (et Shift+S par
						// l'ombrage smooth) : on decale donc sur Ctrl+Alt+S plutot que de
						// casser un raccourci existant. Les deux passent par le MEME cadre
						// modal que bevel/inset/loop cut : aucun code specifique.
						if (k == NkKey::NK_Key_S && alt && (shiftK || ctrlK)) {
							st->modalStartPending = shiftK ? 7 : 8;
							return;
						}
						if (k == NkKey::NK_Key_W) {
							if (shiftK) {
								st->subdivCuts = (st->subdivCuts % 4) + 1;
								logger.Info("[Demo3D] Subdiv coupes = {0}\n", st->subdivCuts);
							} else
								st->editSubdivPending = true;
							return;
						}
						// K : arme le COUTEAU/BISECT (les 2 prochains clics tracent la ligne de coupe).
						if (k == NkKey::NK_Key_K) {
							st->knifeArmed = !st->knifeArmed;
							st->knifeHasP0 = false;
							logger.Info("[Demo3D] Couteau = {0}\n", st->knifeArmed ? "ARME (clic 2 points)" : "off");
							return;
						}
					}
				}
				// Gizmo ACTIF selon le mode : objet, vertices, ou LUMIERE.
				// Une lumiere selectionnee capte G/R/S exactement comme un objet — c'est
				// le modele Blender, ou une lampe EST un objet de la scene. Mais toutes
				// les manipulations n'ont pas d'effet sur elle, d'ou le filtre ci-dessous.
				const bool lightActive = (!st->editMode && st->lightSel >= 0 && st->lightSel < Demo3DState::kNumLights);
				renderer::NkGizmo3D &G = st->editMode ? st->editGizmo : (lightActive ? st->lightGizmo : st->gizmo);
				if (G.IsDragging())
					return; // en plein drag : X/Y/Z = verrou (pas de switch)
				// G/R/S NE SONT JAMAIS REFUSES sur une lumiere. Comme dans Blender, une
				// lampe EST un objet de la scene : elle se deplace, tourne et se
				// redimensionne toujours. Le type ne restreint pas le GESTE, il determine
				// seulement son EFFET sur l'image — et c'est cela qu'on dit, au lieu
				// d'ignorer la touche.
				// Premiere version : la touche etait REFUSEE quand la manipulation n'avait
				// pas d'effet visible. Erreur de modele : on deplace un soleil pour le
				// RANGER dans la scene, pas pour changer l'eclairage, et refuser empechait
				// aussi de bouger son WIDGET. Uniformite du geste d'abord.
				if (lightActive && !alt) {
					using LGZ = renderer::NkLightGizmo;
					const renderer::NkLightDesc &SL = st->lights[st->lightSel];
					if (k == NkKey::NK_Key_G && !LGZ::CanTranslate(SL.type))
						logger.Info("[Demo3D][LUMIERE] deplacement autorise, mais l'eclairage ne changera pas : "
									"une directionnelle n'utilise que sa direction.\n");
					if (k == NkKey::NK_Key_R && !LGZ::CanRotate(SL.type))
						logger.Info("[Demo3D][LUMIERE] rotation autorisee, mais l'eclairage ne changera pas : "
									"une ponctuelle rayonne dans toutes les directions.\n");
					// L'echelle d'une lumiere ne l'agrandit pas : elle regle sa PORTEE
					// (point/spot) ou ses DIMENSIONS (area). Le dire evite de chercher
					// pourquoi le widget ne « grossit » pas comme un objet.
					if (k == NkKey::NK_Key_S) {
						const renderer::NkLightScaleMeaning sm = LGZ::ScaleMeaning(SL.type);
						logger.Info("[Demo3D][LUMIERE] echelle -> {0}\n",
									sm == renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Range ? "portee"
									: sm == renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Dimensions
										? "dimensions"
										: "aucun parametre (directionnelle)");
					}
				}
				if (k == NkKey::NK_Key_G) {
					if (alt)
						G.ClearSelectedTranslate();
					else
						G.SetMode(GZ::MODE_TRANSLATE);
				}
				if (k == NkKey::NK_Key_R) {
					if (alt)
						G.ClearSelectedRotation();
					else
						G.SetMode(GZ::MODE_ROTATE);
				}
				if (k == NkKey::NK_Key_S) {
					if (alt)
						G.ClearSelectedScale();
					else
						G.SetMode(GZ::MODE_SCALE);
				}
				if (k == NkKey::NK_Key_C)
					G.SetMode(GZ::MODE_COMBINE);
				if (k == NkKey::NK_Key_A) {
					if (alt)
						G.ClearSelection();
					else
						G.SelectAll();
				}
				if (k == NkKey::NK_Key_Comma) {
					G.CycleOrientation();
					const char *o[3] = {"GLOBAL", "LOCAL", "NORMAL"};
					logger.Info("[Demo3D] Orientation = {0}\n", o[G.Orientation()]);
				}
				if (k == NkKey::NK_Key_G || k == NkKey::NK_Key_R || k == NkKey::NK_Key_S || k == NkKey::NK_Key_C)
					logger.Info("[Demo3D] Gizmo mode = {0}\n", mn[G.Mode()]);
			});
			if (shadowSys) {
				// ── Scène CLOSE : AUTO-FIT de la cascade directionnelle aux casters ──
				// La cascade est ajustée chaque frame aux bornes RÉELLES de tous les casters
				// (sphères + grille 8x8 de cubes + poteaux) : centre ancré au monde (pas de
				// swimming) + rayon au plus serré (couverture complète SANS gaspiller la
				// résolution). Un rayon fixe trop grand perdait les petites ombres ; un rayon
				// suivant la caméra les faisait glisser/disparaître. L'auto-fit résout les deux.
				shadowSys->GetConfig().autoFitDirectional = true;
				NkEvents().AddEventCallback<NkKeyPressEvent>([shadowSys, st](NkKeyPressEvent *e) {
					auto &cfg = shadowSys->GetConfig();
					// Debug ombres sur F-keys (libère [ ] P N M R pour le keymap Blender) :
					//   F5/F6 = bias -/+ (maintenu = continu) · F7 = cycle PCF ·
					//   F8/F9 = softness -/+ · F10 = reset ombres.
					switch (e->GetKey()) {
						case NkKey::NK_Key_F5:
							if (!st->biasDownHeld)
								cfg.shadowBias = NkMax(0.0001f, cfg.shadowBias - 0.0005f);
							st->biasDownHeld = true;
							break;
						case NkKey::NK_Key_F6:
							if (!st->biasUpHeld)
								cfg.shadowBias += 0.0005f;
							st->biasUpHeld = true;
							break;
						case NkKey::NK_Key_F7:
							st->pcfIdx = (st->pcfIdx + 1) % 5;
							cfg.quality = (NkVSMShadowQuality)st->pcfIdx;
							break;
						case NkKey::NK_Key_F8:
							cfg.softness = NkMax(0.0005f, cfg.softness - 0.001f);
							break;
						case NkKey::NK_Key_F9:
							cfg.softness = NkMin(0.020f, cfg.softness + 0.001f);
							break;
						case NkKey::NK_Key_F10:
							cfg.shadowBias = 0.001f;
							cfg.softness = 0.003f;
							cfg.quality = NkVSMShadowQuality::NK_VSMShadowQuality_PCF5_X5;
							st->pcfIdx = (int32)NkVSMShadowQuality::NK_VSMShadowQuality_PCF5_X5;
							break;
						default:
							break;
					}
				});
				// Relache F5 / F6 -> stoppe l'evolution continue du bias.
				NkEvents().AddEventCallback<NkKeyReleaseEvent>([st](NkKeyReleaseEvent *e) {
					if (e->GetKey() == NkKey::NK_Key_F5)
						st->biasDownHeld = false;
					if (e->GetKey() == NkKey::NK_Key_F6)
						st->biasUpHeld = false;
				});
			}

			// ── Grille infinie style Blender (remplace la DrawDebugGrid finie) ──────
			// Intérieur des cellules gris SEMI-transparent (cellColor.w) : on voit à
			// travers mais les lignes restent visibles. Axes X rouge / Z bleu sur le plan.
			if (auto *r3d = ctx.renderer->GetRender3D()) {
				r3d->SetInfiniteGridEnabled(true);
				auto &g = r3d->GetInfiniteGridParams();
				g.cellSize = 1.0f;
				g.majorEvery = 10.0f;
				g.fadeEnd = 10.0f; // FACTEUR de portée : rayon net ~ hauteur_cam * 10 (proportionnel)
				g.planeY = 0.01f;  // 1 cm au-dessus du sol solide -> grille visible, pas de z-fight
				g.lineColor = {0.42f, 0.45f, 0.52f,
							   1.0f}; // gris moyen : bien visible sur fond sombre MAIS sous le seuil du bloom
				g.cellColor = {0.09f, 0.10f, 0.12f, 0.18f}; // intérieur = PLAN INFINI (.w=opacité ; 0=transparent)
				g.axisXColor = {1.0f, 0.0f, 0.0f, 1.0f};	// X rouge PLEIN
				g.axisZColor = {0.0f, 0.0f, 1.0f, 1.0f};	// Z bleu PLEIN
				// Axes du SHADER grille DÉSACTIVÉS : on dessine les 3 axes X/Y/Z en lignes 3D
				// réelles (DrawDebugLine, cf. Frame). Raison : l'axe Y en projection écran dans
				// le FS avait des artefacts (quittait l'origine / pas parallèle aux verticales
				// en perspective). Une vraie ligne 3D est correcte partout (perspective, ancrée,
				// top/bottom) ET cohérente en épaisseur pour les 3.
				g.showAxes = false;
			}

			// ── Caméras réutilisables du moteur ──────────────────────────────────
			// Éditeur (Blender) : orbit autour de (0,0.5,0). Simulation (fly) : recul sur -Z.
			// NK_CAM_DIST : recule la caméra orbit (rayon) pour les captures de test. Défaut 6.5.
			float32 camRadius = 6.5f;
			if (const char *cd = getenv("NK_CAM_DIST")) {
				float32 v = (float32)atof(cd);
				if (v > 0.5f)
					camRadius = v;
			}
			// NK_CAM_YAW / NK_CAM_PITCH (radians) : pose d'orbite déterministe pour les
			// captures — indispensable pour reproduire un bug « dépendant de l'angle de vue ».
			float32 camYaw = 0.7f, camPitch = 0.4f;
			if (const char *cy = getenv("NK_CAM_YAW"))
				camYaw = (float32)atof(cy);
			if (const char *cp = getenv("NK_CAM_PITCH"))
				camPitch = (float32)atof(cp);
			// NK_CAM_TARGET="x,y,z" : recentre l'orbite sur un point donné (défaut (0,0.5,0)).
			// Indispensable pour capturer un objet ÉLOIGNÉ de l'origine (ex. colonne #18 en
			// (1,1,4)) au même cadrage que l'utilisateur, donc pour reproduire les bugs
			// dépendants de la position de l'objet.
			NkVec3f camCenter{0.f, 0.5f, 0.f};
			if (const char *ct = getenv("NK_CAM_TARGET")) {
				float32 tv[3] = {camCenter.x, camCenter.y, camCenter.z};
				int32 k = 0;
				const char *p = ct;
				while (k < 3 && *p) {
					tv[k++] = (float32)atof(p);
					while (*p && *p != ',')
						p++;
					if (*p == ',')
						p++;
				}
				camCenter = {tv[0], tv[1], tv[2]};
			}
			st->editorCam.SetCenter(camCenter, camRadius, camYaw, camPitch);
			st->simCam.SetPose({0.f, 1.5f, 6.f}, -1.5708f, -0.15f);

			{
				const char *giEnv = getenv("NK_GI_TEST");
				st->giTest = (giEnv && giEnv[0] && giEnv[0] != '0');
				const char *giInt = getenv("NK_GI_INTENSITY");
				if (giInt && giInt[0])
					st->giIntensity = (float32)atof(giInt);
				// NK_GI_AUTO : démarre le va-et-vient sans clavier — sert à mesurer
				// le coût du GI en mouvement dans une capture automatisée.
				const char *giAuto = getenv("NK_GI_AUTO");
				st->giAuto = (giAuto && giAuto[0] && giAuto[0] != '0');
				if (st->giTest) {
					logger.Info("[Demo3D] === NK_GI_TEST : GI a un rebond (mur rouge mobile) ===\n");
					logger.Info("[Demo3D] PAVE NUM 4/6 : deplacer le mur en X | 8/2 : en Z\n");
					logger.Info("[Demo3D] PAVE NUM 0 : GI on/off (A/B)   9 : va-et-vient auto\n");
					logger.Info("[Demo3D] La lumiere rouge de la scene est RETIREE : tout rouge = rebond\n");
				}
			}

			logger.Info("[Demo3D] Init OK — meshes : sphere={0} plane={1} cube={2}\n", (uint64)st->meshSphere.id,
						(uint64)st->meshPlane.id, (uint64)st->meshCube.id);
			return true;
		}

		// ── NK_GI_TEST : (re)construction de la grille de GI ─────────────────────
		// Re-voxelise le sol + le mur à sa position COURANTE, puis réinjecte
		// l'éclairage. Appelée uniquement quand quelque chose a bougé : l'injection
		// v1 est en CPU, donc on ne la paie pas à chaque frame pour rien. Les deux
		// coûts sont relevés pour être affichés à l'écran — c'est ce qui permet de
		// juger si l'indirect peut suivre une scène animée.
		// Transform de base COMPLÈTE d'un objet : celle de Demo3D_ObjBase, plus le
		// décalage clavier du mur du GI. Toute la chaîne (cible du gizmo, ancre d'Edit
		// Mode, draw, occluder) doit passer par ICI — sinon l'un d'eux travaille sur
		// une position que les autres ignorent, et la cage d'édition se retrouve
		// décalée par rapport à l'objet affiché.
		static NkMat4f Demo3D_ObjBaseFull(const Demo3DState *st, int32 idx) {
			if (st && idx == Demo3DState::kIdxGIWall)
				return NkMat4f::Translate(st->giWallOffset) * Demo3D_ObjBase(idx);
			return Demo3D_ObjBase(idx);
		}

		// AABB MONDE d'un cube unitaire (±0,5) transformé : les 8 coins puis min/max.
		// Sert à faire suivre l'occluder du GI quand le mur est déplacé AU GIZMO
		// (translation, mais aussi rotation ou mise à l'échelle).
		static void Demo3D_XformAABB(const NkMat4f &m, NkVec3f &outMin, NkVec3f &outMax) {
			outMin = {1e30f, 1e30f, 1e30f};
			outMax = {-1e30f, -1e30f, -1e30f};
			for (int32 c = 0; c < 8; c++) {
				const NkVec3f l{(c & 1) ? 0.5f : -0.5f, (c & 2) ? 0.5f : -0.5f, (c & 4) ? 0.5f : -0.5f};
				const NkVec3f p = m * l;
				outMin.x = NkMin(outMin.x, p.x);
				outMin.y = NkMin(outMin.y, p.y);
				outMin.z = NkMin(outMin.z, p.z);
				outMax.x = NkMax(outMax.x, p.x);
				outMax.y = NkMax(outMax.y, p.y);
				outMax.z = NkMax(outMax.z, p.z);
			}
		}

		static void Demo3D_RebuildGI(Demo3DState *st, NkRenderer *renderer, const NkVector<NkLightDesc> &lights) {
			auto *vao = renderer ? renderer->GetVoxelAO() : nullptr;
			if (!vao)
				return;
			vao->Clear();
			NkVoxelOccluder floorOcc;
			floorOcc.minWorld = {-8.f, -0.6f, -8.f};
			floorOcc.maxWorld = {8.f, 0.05f, 8.f};
			floorOcc.opacity = 1.f;
			floorOcc.albedo = {0.5f, 0.5f, 0.5f};
			vao->RegisterOccluder(floorOcc);
			// L'occluder épouse la transform EFFECTIVE du mur (clavier + gizmo) : la
			// lumière rebondit donc toujours exactement sur le mur qu'on voit bouger.
			NkVoxelOccluder wall;
			Demo3D_XformAABB(st->giWallXform, wall.minWorld, wall.maxWorld);
			wall.opacity = 1.f;
			wall.albedo = {0.9f, 0.05f, 0.05f};
			vao->RegisterOccluder(wall);
			vao->Build();
			// GI éteint = injection de zéro : l'opacité (donc l'AO) reste, seul
			// l'indirect disparaît. L'A/B ne change donc QUE ce qu'on veut mesurer.
			vao->SetGIIntensity(st->giOn ? st->giIntensity : 0.f);
			vao->InjectLighting(lights);
			st->giBuildMs = vao->GetLastBuildMs();
			st->giInjectMs = vao->GetLastInjectMs();
		}

		// ── ENTREE EN EDITION SUR UN OBJET ──────────────────────────────────────
		// Extraite telle quelle du corps de frame — MEME code, MEME ordre. C'est le
		// premier pas, et le seul risque, du chantier MULTI-OBJETS : tant que
		// l'entree etait ecrite en ligne au milieu de la frame, il etait impossible
		// de la rejouer pour un SECOND objet sans la dupliquer. Le comportement doit
		// rester strictement identique — verifie par NK_EDIT_IDENTITY (0 partout) et
		// par capture avant/apres.
		//
		// Elle remplit l'etat d'edition COURANT. L'etape suivante consistera a la
		// faire ecrire dans un EMPLACEMENT (Demo3DEditSlot) plutot que directement
		// dans st, puis a garder un emplacement par objet edite.
		static void Demo3D_EnterEditOnObject(Demo3DState *st, renderer::NkMeshSystem *ms, renderer::NkRender3D *r3d,
											 int32 sel) {
			(void)r3d;
			if (sel < 0) {
				logger.Info("[Demo3D] Sélectionne un objet (clic) avant TAB.\n");
			} else {
				// Source = le mesh DÉJÀ édité de l'objet s'il existe (on continue
				// l'édition), sinon la primitive partagée.
				// ⚠️ La règle « <16 = sphère, sinon CUBE » supposait que tout objet
				// non-sphère était un cube. Le sol est un PLAN : on entrait donc en
				// édition sur une cage de cube étirée à 80×1×80, sans rapport avec
				// la géométrie réellement affichée — d'où un « cube invisible » qu'on
				// déplaçait et qui laissait le sol sur place.
				NkMeshHandle prim = st->meshCube;
				if (sel < 16)
					prim = st->meshSphere;
				else if (sel == Demo3DState::kIdxFloor)
					prim = st->meshPlane;
				const bool hadEdit = st->objMesh[sel].IsValid();
				const NkMeshHandle src = hadEdit ? st->objMesh[sel] : prim;
				if (!ms || !ms->HasCPUData(src)) {
					logger.Warn("[Demo3D] Mesh sans copie CPU (keepCPU) — édition impossible.\n");
				} else {
					const uint32 vc = ms->GetVertexCount(src);
					const uint32 ic = ms->GetIndexCount(src);
					const auto *sv = (const renderer::NkVertex3D *)ms->GetVertices(src);
					const uint32 *si = ms->GetIndices(src);
					// AUTORITÉ half-edge n-gon. Si l'objet a DÉJÀ été édité, on reprend sa
					// topologie EXACTE (objHE) : re-dériver depuis les triangles avec
					// quadify perdrait toute face n-gon non reconstituable (face créée
					// avec F non parfaitement plane, n-gon à plus de 4 côtés…) et
					// ferait réapparaître les diagonales de triangulation en fil de fer.
					// Sinon seulement : reconstruction heuristique depuis la primitive.
					if (hadEdit && st->objHasHE[sel] && st->objHE[sel].VertCount() > 0) {
						st->editHE = st->objHE[sel];
						logger.Info("[Demo3D] EDIT MODE : topologie n-gon reprise telle quelle "
									"({0} faces) — aucune re-derivation depuis les triangles\n",
									(int32)st->editHE.FaceCount());
					} else
						st->editHE.BuildFromIndexed(sv, vc, si, ic, /*quadify*/ true);
					// ── NK_EDIT_IDENTITY=1 : contrôle d'ALLER-RETOUR ──────────────
					// Entrer en édition puis en ressortir SANS rien modifier doit être
					// une IDENTITÉ. Ce contrôle compare le maillage re-trianguté au
					// maillage SOURCE, attribut par attribut. Il vaut mieux qu'une
					// comparaison de captures : celle-ci est polluée par le gizmo et le
					// liseré de sélection, qui ne s'affichent QUE dans l'image « après »
					// — j'ai d'abord conclu à tort à un changement de matériau sur cette
					// base. Ici, aucune surcouche ne peut fausser le verdict.
					if (getenv("NK_EDIT_IDENTITY")) {
						NkVector<NkVertex3D> rv;
						NkVector<uint32> ri;
						NkVector<renderer::NkEmId> rtf;
						st->editHE.Triangulate(rv, ri, rtf);
						const uint32 n = (vc < (uint32)rv.Size()) ? vc : (uint32)rv.Size();
						uint32 dPos = 0, dNrm = 0, dTan = 0, dUV = 0, dUV2 = 0, dCol = 0;
						float32 maxPos = 0.f, maxTan = 0.f;
						for (uint32 k = 0; k < n; k++) {
							const NkVec3f dp = rv[k].pos - sv[k].pos;
							const NkVec3f dt = rv[k].tangent - sv[k].tangent;
							const float32 lp = dp.Len(), lt = dt.Len();
							if (lp > 1e-5f) {
								dPos++;
								if (lp > maxPos)
									maxPos = lp;
							}
							if ((rv[k].normal - sv[k].normal).Len() > 1e-4f)
								dNrm++;
							if (lt > 1e-4f) {
								dTan++;
								if (lt > maxTan)
									maxTan = lt;
							}
							if ((rv[k].uv - sv[k].uv).Len() > 1e-5f)
								dUV++;
							if ((rv[k].uv2 - sv[k].uv2).Len() > 1e-5f)
								dUV2++;
							if (rv[k].color != sv[k].color)
								dCol++;
						}
						logger.Info("[Demo3D][IDENTITE] objet #{0} : {1} sommets compares | "
									"pos={2} (max {3}) normal={4} tangent={5} (max {6}) "
									"uv={7} uv2={8} color={9}  <- 0 partout = aller-retour NEUTRE\n",
									sel, n, dPos, maxPos, dNrm, dTan, maxTan, dUV, dUV2, dCol);
					}
					st->editHistory.Clear();   // nouvel objet en édition -> historique neuf
					st->editRecorder.Clear();  // journal des commandes neuf
					st->editModifiers.Clear(); // pile de modificateurs neuve
					st->editActiveMod = -1;
					st->editBase = st->editHE; // maillage de BASE pour le rejeu (modificateurs/IA)
					st->editReplayStep = -1;
					st->vertSel.Clear();
					st->vertSel.Resize(st->editHE.VertCount());
					for (uint32 i = 0; i < st->editHE.VertCount(); i++)
						st->vertSel[i] = 0;
					st->editMesh = {};
					Demo3D_SyncFromHE(st, ms);
					// Le mesh objet a été cloné dans editHE -> on le libère ; il sera
					// ré-adopté (mis à jour) à la sortie d'édition.
					if (hadEdit) {
						ms->Release(st->objMesh[sel]);
						st->objMesh[sel] = {};
					}
					// Ancre = transform MONDE de l'objet (base repos + delta gizmo).
					st->editAnchor = st->gizmo.Apply(sel, Demo3D_ObjBaseFull(st, sel));
					st->editAnchorInv = st->editAnchor.Inverse();
					st->editObjIdx = sel;
					// Capture le matériau de l'objet -> le mesh édité garde sa couleur PBR.
					Demo3D_ObjMaterial(sel, st->editObjTint, st->editObjMetallic, st->editObjRoughness);
					st->editGizmo.ClearSelection();
					st->editWasDragging = false;
					st->editOverlayDirty = true;
					st->editMode = true;
					// Compte flat/smooth : l'ombrage est DEDUIT des normales source par
					// BuildFromIndexed. Le tracer ici permet de verifier sans capture
					// qu'un aller-retour en edition ne rabat pas tout le modele en FLAT.
					uint32 nSmooth = 0, nFlat = 0;
					for (uint32 fi = 0; fi < (uint32)st->editHE.faces.Size(); fi++) {
						if (!st->editHE.faces[fi].alive)
							continue;
						if (st->editHE.faces[fi].smooth)
							nSmooth++;
						else
							nFlat++;
					}
					logger.Info("[Demo3D] EDIT MODE objet #{0} ({1} vertices, ombrage : {2} faces "
								"smooth / {3} faces flat).\n",
								sel, vc, nSmooth, nFlat);
				}
			}
		}

		void Demo3D_Frame(DemoCtx &ctx, float32 dt) {
			auto *st = (Demo3DState *)ctx.userData;
			// Delta souris RÉEL de la frame = (courant - précédent) -> vaut 0 sans mouvement
			// (contrairement à NkInput.MouseDelta*() périmé). Alimente les 2 gizmos (objet + edit).
			const float32 curMouseX = (float32)NkInput.MouseX();
			const float32 curMouseY = (float32)NkInput.MouseY();
			float32 frameMDX = 0.f, frameMDY = 0.f;
			if (st->mouseTracked) {
				frameMDX = curMouseX - st->lastMouseX;
				frameMDY = curMouseY - st->lastMouseY;
			}
			st->lastMouseX = curMouseX;
			st->lastMouseY = curMouseY;
			st->mouseTracked = true;
			// NK_GRID_CLEAN=1 : capture « grille SEULE » -> pas de sol opaque, pas d'axes debug
			// 3D épais ; on montre la VRAIE grille infinie (lignes fines AA + axes sol fins du
			// shader X=rouge/Z=bleu). Sert à juger le shader infinitegrid à l'œil.
			static int gridClean = -1;
			if (gridClean == -1) {
				const char *v = getenv("NK_GRID_CLEAN");
				gridClean = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			// DIAG (gated NK_FIX_CAM) : fige la caméra + le temps pour comparer DX12/VK
			// au MÊME angle/pose. Pose déterministe identique sur les 2 backends.
			static int fixcam = -1;
			if (fixcam == -1) {
				const char *v = getenv("NK_FIX_CAM");
				fixcam = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			// NK_FIX_CAM : fige la CAMÉRA uniquement (angle constant), le temps continue
			// -> le spot bouge toujours. Isole "flicker vient de la caméra" vs "de l'ombre".
			if (fixcam) {
				st->angle = 0.6f;
			} else {
				st->angle += dt * 0.45f;
			}

			// [ / ] maintenus : evolution CONTINUE du bias (taux x dt). Permet de
			// balayer rapidement la plage sans marteler la touche.
			if (st->biasUpHeld || st->biasDownHeld) {
				if (auto *ssys = ctx.renderer->GetShadow()) {
					auto &cfg = ssys->GetConfig();
					const float32 kBiasRate = 0.02f; // unites de bias par seconde
					if (st->biasUpHeld)
						cfg.shadowBias += kBiasRate * dt;
					if (st->biasDownHeld)
						cfg.shadowBias = NkMax(0.0001f, cfg.shadowBias - kBiasRate * dt);
				}
			}

			if (!ctx.renderer->BeginFrame())
				return;

			auto *r3d = ctx.renderer->GetRender3D();
			if (!r3d) {
				ctx.renderer->Present();
				ctx.renderer->EndFrame();
				return;
			}

			// ── PILOTE HEADLESS D'EDIT MODE (captures agents/CI, sans souris) ────────────
			// NK_EDIT_MODE=1 : entre en EDIT MODE sur un objet (NK_GIZMO_OBJ, défaut 16 = cube
			// central), sélectionne un sous-ensemble façon démo, et applique éventuellement UNE
			// opération pour une capture avant/après :
			//   NK_EDIT_SELMASK=<1..7> : modes de sél. RENDUS (1=V 2=E 4=F ; défaut 1=vertex).
			//   NK_EDIT_SEL=top|all|face|edge|vert : sous-ensemble sélectionné (défaut top =
			//       faces +Y ; face/edge/vert = UN SEUL élément, idéal pour juger le rendu).
			//   NK_EDIT_OP=extrude|subdivide|loopcut|none : op déclenchée (défaut none).
			//   NK_EDIT_CUTS=<n>        : nombre de coupes du loop cut (défaut 1).
			//   NK_EDIT_ORIENT=g|l|n    : orientation du gizmo d'édition (global/local/normal).
			//   NK_SHADING=<0..5>       : mode d'affichage (0=RENDERED 1=SOLID …), comme en objet.
			// ⚠ NK_EDIT_MOVE n'est PAS le comportement de l'extrude : c'est un ARTEFACT DE
			//   CAPTURE. E crée la géométrie à offset ZÉRO (donc invisible en image fixe) ;
			//   NK_EDIT_MOVE la déplace APRÈS coup, uniquement pour la rendre visible.
			// ── PILOTE HEADLESS : POINT DE PIVOT + CURSEUR 3D (captures agents/CI) ──────
			//   NK_PIVOT=<0..4> ou <m|b|c|i|a> : median · boîte englobante · curseur 3D ·
			//        origines individuelles · élément actif. Vaut pour les DEUX gizmos.
			//   NK_CURSOR3D="x,y,z"            : place le curseur 3D (monde).
			{
				static bool gPivotInit = false;
				if (!gPivotInit) {
					gPivotInit = true;
					if (const char *pv = getenv("NK_PIVOT")) {
						const char c0 = pv[0];
						int32 pm = 0;
						if (c0 >= '0' && c0 <= '4')
							pm = c0 - '0';
						else if (c0 == 'b' || c0 == 'B')
							pm = renderer::NkGizmo3D::PIVOT_BBOX;
						else if (c0 == 'c' || c0 == 'C')
							pm = renderer::NkGizmo3D::PIVOT_CURSOR;
						else if (c0 == 'i' || c0 == 'I')
							pm = renderer::NkGizmo3D::PIVOT_INDIVIDUAL;
						else if (c0 == 'a' || c0 == 'A')
							pm = renderer::NkGizmo3D::PIVOT_ACTIVE;
						st->gizmo.SetPivotMode(pm);
						st->editGizmo.SetPivotMode(pm);
						logger.Info("[Demo3D] NK_PIVOT -> {0}\n", renderer::NkGizmo3D::PivotName(pm));
					}
					// ── PILOTE HEADLESS DES OPERATIONS MODALES ───────────────────────────
					// Une op modale se pilote normalement a la SOURIS : en capture (headless) il
					// n'y en a pas. Ces variables forcent donc les parametres au lancement, ce qui
					// permet de PROUVER l'apercu temps reel sur une image fixe.
					//   NK_MODAL_OP=bevel|bevelvert|inset|loopcut|spin|extrude
					//   NK_MODAL_VAL=<parametre continu>  · NK_MODAL_SEG=<parametre entier>
					//   NK_MODAL_CONFIRM=1 : confirme automatiquement (preuve du commit d'undo unique)
					if (const char *mv = getenv("NK_MODAL_VAL")) {
						st->modalEnvHasVal = true;
						st->modalEnvVal = (float32)atof(mv);
					}
					if (const char *mg = getenv("NK_MODAL_SEG")) {
						st->modalEnvHasSeg = true;
						st->modalEnvSeg = atoi(mg);
					}
					if (getenv("NK_MODAL_CONFIRM"))
						st->modalEnvConfirm = true;
					// ── INJECTION D'EVENEMENTS SOURIS SYNTHETIQUES (verification headless) ──
					// La souris est CAPTUREE par l'op modale : on injecte donc le MEME signal
					// qu'un vrai geste, dans le MEME curseur virtuel, et on prouve en capture
					// que l'apercu evolue avec le drag, que la molette change les segments et
					// que l'annulation restaure EXACTEMENT l'etat initial.
					//   NK_MODAL_DRAG="dx,dy"   deplacement TOTAL, etale sur N frames
					//   NK_MODAL_DRAG_FRAMES=N  nombre de frames du drag (defaut 8)
					//   NK_MODAL_WHEEL=<crans>  crans de molette (parametre ENTIER)
					//   NK_MODAL_CANCEL=1       Echap synthetique a la fin du drag
					if (const char *md = getenv("NK_MODAL_DRAG")) {
						float32 dv2[2] = {0.f, 0.f};
						int32 kk2 = 0;
						const char *p2 = md;
						while (kk2 < 2 && *p2) {
							dv2[kk2++] = (float32)atof(p2);
							while (*p2 && *p2 != ',')
								p2++;
							if (*p2 == ',')
								p2++;
						}
						st->modalInjDrag = true;
						st->modalInjDX = dv2[0];
						st->modalInjDY = dv2[1];
						logger.Info("[Demo3D] NK_MODAL_DRAG -> drag synthetique ({0}, {1}) px\n", dv2[0], dv2[1]);
					}
					if (const char *mf = getenv("NK_MODAL_DRAG_FRAMES")) {
						st->modalInjFrames = atoi(mf);
						if (st->modalInjFrames < 1)
							st->modalInjFrames = 1;
					}
					if (const char *mw = getenv("NK_MODAL_WHEEL"))
						st->modalInjWheel = atoi(mw);
					if (getenv("NK_MODAL_CANCEL"))
						st->modalInjCancel = true;
					if (getenv("NK_MODAL_PERF")) {
						st->modalPerf = true;
						logger.Info("[Demo3D] NK_MODAL_PERF actif : cout de chaque apercu modal mesure\n");
					}
					if (getenv("NK_MODAL_FORCEFULL")) {
						st->modalForceFull = true;
						logger.Info(
							"[Demo3D] NK_MODAL_FORCEFULL actif : chemin allege DESACTIVE (mesure de reference)\n");
					}
					if (getenv("NK_WIRE_DIAG")) {
						st->wireDiag = true;
						logger.Info("[Demo3D] NK_WIRE_DIAG actif : comparaison topologie n-gon exacte / re-devinee\n");
					}
					if (getenv("NK_PICK_DIAG")) {
						st->pickDiag = true;
						logger.Info("[Demo3D] NK_PICK_DIAG actif : diagnostic de selection au clic\n");
					}
					if (const char *cu = getenv("NK_CURSOR3D")) {
						float32 cv[3] = {0.f, 0.f, 0.f};
						int32 kk = 0;
						const char *p = cu;
						while (kk < 3 && *p) {
							cv[kk++] = (float32)atof(p);
							while (*p && *p != ',')
								p++;
							if (*p == ',')
								p++;
						}
						st->cursor3D = {cv[0], cv[1], cv[2]};
						logger.Info("[Demo3D] NK_CURSOR3D -> ({0}, {1}, {2})\n", cv[0], cv[1], cv[2]);
					}
				}
			}
			// Le curseur 3D est une donnée de la DÉMO : on le pousse dans les deux gizmos
			// (il y sert de pivot en mode PIVOT_CURSOR).
			st->gizmo.Set3DCursor(st->cursor3D);
			st->editGizmo.Set3DCursor(st->cursor3D);

			// Séquence multi-frames : frame0 entrer -> frame1 sélectionner -> frame2 (op).
			{
				static int32 gEditDrv = -2;
				if (gEditDrv == -2)
					gEditDrv = getenv("NK_EDIT_MODE") ? 0 : -1;
				if (gEditDrv == 0) {
					int32 obj = 16;
					if (const char *go = getenv("NK_GIZMO_OBJ"))
						obj = atoi(go);
					st->gizmo.Select(obj);
					st->gizmo.SetMode(0);		  // gizmo d'édition en TRANSLATE (flèches pleines)
					st->editTogglePending = true; // consommé juste après -> entre en édition ce frame
					if (const char *sm = getenv("NK_EDIT_SELMASK")) {
						int32 m = atoi(sm) & 7;
						if (m)
							st->editSelMask = m;
					}
					// ── CROCHET DE MESURE DU RAYON X, IDENTIQUE A CELUI DU MODELEUR ────
					// Il est ici pour que la comparaison avec le modeleur porte sur LE MEME
					// montage. Sans lui, on comparerait deux etats qu'on ne sait pas egaux --
					// et c'est exactement l'erreur qui a rendu un negatif inutilisable le
					// 17/09 : bascule du rayon X non verifiee, conclusion tiree quand meme.
					if (const char *xr = getenv("NK_EDIT_XRAY")) {
						st->editXray = (xr[0] && xr[0] != '0');
						logger.Info("[MARQ] crochet NK_EDIT_XRAY : editXray = {0}\n", st->editXray ? 1 : 0);
					}
					if (const char *sh = getenv("NK_SHADING")) {
						st->shadingMode = atoi(sh) % 6;
						const int32 vm[6] = {0, 1, 1, 2, 3, 4};
						r3d->SetWireframe(st->shadingMode == 2);
						r3d->SetViewMode(vm[st->shadingMode]);
					}
					if (const char *cu = getenv("NK_EDIT_CUTS")) {
						const int32 c = atoi(cu);
						if (c >= 1)
							st->loopCuts = c;
					}
					// Paramètres du BEVEL pour les captures headless (Ctrl+B / Ctrl+Shift+B).
					//   NK_BEVEL_OFF=<largeur locale>  (0 / absent => AUTO 6 % de la bbox)
					//   NK_BEVEL_SEG=<1..16>           (1 = chanfrein plat, N = arrondi)
					if (const char *bo = getenv("NK_BEVEL_OFF"))
						st->bevelOffset = (float32)atof(bo);
					if (const char *bs = getenv("NK_BEVEL_SEG")) {
						const int32 s = atoi(bs);
						if (s >= 1)
							st->bevelSegments = s;
					}
					// Paramètres de l'INSET (touche I).
					//   NK_INSET_THICK=<épaisseur> (0/absent => AUTO 8 % de la bbox)
					//   NK_INSET_DEPTH=<profondeur le long de la normale, signé>
					//   NK_INSET_MODE=individual|region
					if (const char *it = getenv("NK_INSET_THICK"))
						st->insetThickness = (float32)atof(it);
					if (const char *id = getenv("NK_INSET_DEPTH"))
						st->insetDepth = (float32)atof(id);
					if (const char *im = getenv("NK_INSET_MODE"))
						st->insetIndividual = (im[0] != 'r' && im[0] != 'R');
					// NK_SPLIT_GAP=<ecart> : écartement de la déchirure (0 => AUTO 1 % bbox).
					if (const char *sg = getenv("NK_SPLIT_GAP"))
						st->splitGap = (float32)atof(sg);
					// SPIN : NK_SPIN_AXIS=x|y|z · NK_SPIN_ANGLE=<deg> · NK_SPIN_STEPS=<n> ·
					// NK_SPIN_DUP=1 (copies isolées). Le CENTRE est le curseur 3D (NK_CURSOR3D).
					if (const char *sa = getenv("NK_SPIN_AXIS"))
						st->spinAxis = (sa[0] == 'x' || sa[0] == 'X') ? 0 : ((sa[0] == 'z' || sa[0] == 'Z') ? 2 : 1);
					if (const char *sang = getenv("NK_SPIN_ANGLE"))
						st->spinAngleDeg = (float32)atof(sang);
					if (const char *sst = getenv("NK_SPIN_STEPS")) {
						const int32 n = atoi(sst);
						if (n >= 1)
							st->spinSteps = n;
					}
					if (const char *sd = getenv("NK_SPIN_DUP"))
						st->spinDuplicate = (sd[0] != '0');
					if (const char *or_ = getenv("NK_EDIT_ORIENT"))
						st->editGizmo.SetOrientationByName(or_);
					gEditDrv = 1;
				} else if (gEditDrv == 1 && st->editMode) {
					// Sélection démo : faces +Y ("top"), TOUT, ou UN SEUL élément (face/edge/vert).
					const char *sel = getenv("NK_EDIT_SEL");
					const char s0 = sel ? sel[0] : 't';
					const bool selAll = (s0 == 'a' || s0 == 'A');
					const bool selNone = (s0 == 'n' || s0 == 'N'); // capture « rien sélectionné »
					const bool selOneFace = (s0 == 'f' || s0 == 'F');
					const bool selOneEdge = (s0 == 'e' || s0 == 'E');
					const bool selOneVert = (s0 == 'v' || s0 == 'V');
					// NK_EDIT_PRESUB=<n> : SUBDIVISE tout le maillage n fois AVANT la sélection
					// et l'opération -> permet des captures « arête/sommet INTÉRIEUR » (dissolve)
					// sans avoir à enchaîner deux opérations dans le pilote headless.
					if (const char *psb = getenv("NK_EDIT_PRESUB")) {
						const int32 n = atoi(psb);
						if (n >= 1) {
							st->editHE.SelectNone();
							renderer::NkSubdivideParams sp;
							sp.cuts = n;
							st->editHE.SubdivideSelectedFaces(sp);
							if (auto *msP = ctx.renderer->GetMeshSystem())
								Demo3D_SyncFromHE(st, msP);
							st->editHistory.Clear();
							st->editBase = st->editHE;
						}
					}
					const uint32 vc = st->editHE.VertCount();
					for (uint32 i = 0; i < vc && i < (uint32)st->vertSel.Size(); i++)
						st->vertSel[i] = 0;
					st->editActiveVert = -1;
					st->editActiveEdgeA = st->editActiveEdgeB = -1;
					st->editActiveFace = -1;
					const uint32 fcnt = (uint32)st->editHE.faces.Size();
					NkVector<renderer::NkEmId> fvv;
					int32 nsel = 0;
					// DIAGNOSTIC TOPOLOGIE (P0) : compte les faces par nombre de côtés et les
					// arêtes UNIQUES du n-gon. Un cube quadifié doit donner 6 quads / 24 arêtes
					// (12 arêtes géométriques dédoublées car les sommets sont dupliqués par
					// face dans la primitive) et AUCUN triangle -> pas de diagonale possible.
					{
						uint32 nTri = 0, nQuad = 0, nNgon = 0, nWire = 0;
						for (uint32 f = 0; f < fcnt; f++) {
							if (!st->editHE.faces[f].alive)
								continue;
							const uint32 sz = st->editHE.FaceSize(f);
							if (sz == 2)
								nWire++;
							else if (sz == 3)
								nTri++;
							else if (sz == 4)
								nQuad++;
							else if (sz > 4)
								nNgon++;
						}
						logger.Info("[Demo3D] Topologie n-gon : {0} tri / {1} quad / {2} n-gon / {3} fil "
									"| {4} aretes uniques (cage) | {5} triangles de rendu\n",
									nTri, nQuad, nNgon, nWire, (uint32)(st->editEdges.Size() / 2),
									(uint32)(st->editIdx.Size() / 3));
					}
					// NK_EDIT_SELIDX="i,j,k,..." : selectionne des sommets PAR INDICE. Sert a
					// rejouer en headless le geste « je prends N sommets puis F » (creation de
					// face n-gon), impossible a exprimer avec les selections thematiques.
					const char *selIdx = getenv("NK_EDIT_SELIDX");
					if (selIdx) {
						const char *pp = selIdx;
						while (*pp) {
							const int32 vi = atoi(pp);
							if (vi >= 0 && (uint32)vi < (uint32)st->vertSel.Size()) {
								if (!st->vertSel[vi])
									nsel++;
								st->vertSel[vi] = 1;
								st->editActiveVert = vi;
							}
							while (*pp && *pp != ',')
								pp++;
							if (*pp == ',')
								pp++;
						}
						logger.Info("[Demo3D] NK_EDIT_SELIDX -> {0} sommets selectionnes par indice\n", nsel);
					} else if (selNone) {
						// rien à faire : tout est déjà désélectionné ci-dessus
					} else if (selOneFace || selOneEdge || selOneVert) {
						// UN SEUL élément : on prend la face la mieux alignée sur une DIRECTION
						// cible (NK_EDIT_FACEDIR, défaut +Y = face du dessus, bien visible), ou
						// sa 1re arête / son 1er sommet. « xz » vise une face OBLIQUE — utile
						// pour juger l'orientation « Normal » du gizmo sur une sphère.
						NkVec3f want{0.f, 1.f, 0.f};
						if (const char *fd = getenv("NK_EDIT_FACEDIR")) {
							if (fd[0] == 'x')
								want = (fd[1] == 'z') ? NkVec3f{0.707f, 0.f, 0.707f} : NkVec3f{1.f, 0.f, 0.f};
							else if (fd[0] == 'z')
								want = NkVec3f{0.f, 0.f, 1.f};
						}
						int32 best = -1;
						float32 bestY = -2.f;
						for (uint32 f = 0; f < fcnt; f++) {
							if (!st->editHE.faces[f].alive || st->editHE.FaceSize(f) < 3)
								continue;
							const float32 y = st->editHE.faces[f].normal.Dot(want);
							if (y > bestY) {
								bestY = y;
								best = (int32)f;
							}
						}
						if (best >= 0) {
							fvv.Clear();
							st->editHE.GetFaceVerts((renderer::NkEmId)best, fvv);
							const uint32 fn = (uint32)fvv.Size();
							// La caméra de capture regarde le coin +X/+Z : on choisit le sommet /
							// l'arête qui maximise (x+z) pour que l'élément sélectionné soit BIEN
							// VISIBLE au centre de l'image (sinon on tombe sur le coin du fond).
							auto score = [&](uint32 vi) {
								return st->editHE.verts[vi].pos.x + st->editHE.verts[vi].pos.z;
							};
							uint32 k0 = 0;
							if (selOneVert) {
								float32 bs = -1e30f;
								for (uint32 k = 0; k < fn; k++)
									if (score(fvv[k]) > bs) {
										bs = score(fvv[k]);
										k0 = k;
									}
							} else if (selOneEdge) {
								float32 bs = -1e30f;
								for (uint32 k = 0; k < fn; k++) {
									const float32 s2 = score(fvv[k]) + score(fvv[(k + 1) % fn]);
									if (s2 > bs) {
										bs = s2;
										k0 = k;
									}
								}
							}
							const uint32 take = selOneVert ? 1u : (selOneEdge ? 2u : fn);
							for (uint32 k = 0; k < take && k < fn; k++) {
								const uint32 vi = fvv[(k0 + k) % fn];
								if (vi < (uint32)st->vertSel.Size()) {
									st->vertSel[vi] = 1;
									st->editActiveVert = (int32)vi;
									nsel++;
								}
							}
						}
					} else {
						for (uint32 f = 0; f < fcnt; f++) {
							if (!st->editHE.faces[f].alive)
								continue;
							if (!selAll && st->editHE.faces[f].normal.y < 0.5f)
								continue; // "top" = faces tournées vers le haut (+Y)
							fvv.Clear();
							st->editHE.GetFaceVerts(f, fvv);
							for (uint32 k = 0; k < (uint32)fvv.Size(); k++) {
								const uint32 vi = fvv[k];
								if (vi < (uint32)st->vertSel.Size()) {
									if (!st->vertSel[vi])
										nsel++;
									st->vertSel[vi] = 1;
									st->editActiveVert = (int32)vi;
								}
							}
						}
					}
					st->editOverlayDirty = true;
					logger.Info("[Demo3D] NK_EDIT_MODE: selection {0} -> {1} sommets (mask={2})\n",
								selAll		 ? "all"
								: selNone	 ? "none"
								: selOneFace ? "face"
								: selOneEdge ? "edge"
								: selOneVert ? "vert"
											 : "top",
								nsel, st->editSelMask);
					// La sélection scriptée ci-dessus ne touche qu'UNE copie de chaque sommet
					// coïncident : on la normalise (comme après un pick souris) pour que les
					// arêtes de la cage soient reconnues comme sélectionnées.
					Demo3D_NormalizeSel(st);
					// NK_SEL_LOOP=edge|face : applique une SÉLECTION DE BOUCLE (équivalent
					// Alt+clic) depuis la 1re arête sélectionnée -> preuve en capture headless
					// que le parcours de boucle fonctionne (il dépend de la soudure).
					if (const char *sl = getenv("NK_SEL_LOOP")) {
						int32 ea = -1, eb = -1;
						for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size() && ea < 0; e += 2) {
							const uint32 a2 = st->editEdges[e], b2 = st->editEdges[e + 1];
							if (a2 < (uint32)st->vertSel.Size() && b2 < (uint32)st->vertSel.Size() && st->vertSel[a2] &&
								st->vertSel[b2]) {
								ea = (int32)a2;
								eb = (int32)b2;
							}
						}
						if (ea >= 0)
							Demo3D_SelectLoop(st, (uint32)ea, (uint32)eb, (sl[0] == 'f' || sl[0] == 'F'), false);
					}
					// NK_SHADE=flat|smooth : ombrage (Shade Flat / Shade Smooth). S'applique
					// aux FACES SÉLECTIONNÉES s'il y en a, sinon à TOUT le maillage — même
					// règle que Shift+F / Shift+S.
					if (const char *shd = getenv("NK_SHADE"))
						st->editShadePending = (shd[0] == 's' || shd[0] == 'S') ? 1 : 2;
					gEditDrv = 2;
				} else if (gEditDrv == 2) {
					if (const char *op = getenv("NK_EDIT_OP")) {
						// Comparaison de préfixe (pas de <string.h> ici) : les nouvelles ops ont
						// des noms longs, l'initiale ne suffit plus à les distinguer.
						auto isOp = [](const char *s, const char *pre) -> bool {
							while (*pre) {
								char a = *s++, b = *pre++;
								if (a >= 'A' && a <= 'Z')
									a = (char)(a - 'A' + 'a');
								if (a != b)
									return false;
							}
							return true;
						};
						if (isOp(op, "bevelvert")) {
							st->editBevelPending = 2; // Bevel de SOMMET
						} else if (isOp(op, "bevel")) {
							st->editBevelPending = 1; // Bevel d'ARÊTE
						} else if (isOp(op, "inset")) {
							st->editInsetPending = true; // Inset faces
						} else if (isOp(op, "edgesplit") || isOp(op, "split")) {
							st->editSplitPending = true; // Edge split / rip
						} else if (isOp(op, "spin")) {
							st->editSpinPending = true; // Spin / révolution
						} else if (isOp(op, "dissolve")) {
							st->editDissolvePending = 1; // Dissolve contextuel
						} else if (isOp(op, "makeface") || isOp(op, "face")) {
							st->editMakeFacePending = true; // F : face (n-gon) depuis la selection
						} else if (op[0] == 'e' || op[0] == 'E')
							st->editExtrudePending = true; // Extrude
						else if (op[0] == 's' || op[0] == 'S')
							st->editSubdivPending = true; // Subdivide
						else if (op[0] == 'l' || op[0] == 'L')
							st->editLoopCutPending = true; // Loop cut
					}
					// NK_MODAL_OP : lance l'operation en mode MODAL (apercu non confirme), au
					// lieu de l'appliquer directement comme NK_EDIT_OP.
					if (const char *mo = getenv("NK_MODAL_OP")) {
						auto isM = [](const char *a, const char *pre) -> bool {
							while (*pre) {
								char x = *a++, y = *pre++;
								if (x >= 'A' && x <= 'Z')
									x = (char)(x - 'A' + 'a');
								if (x != y)
									return false;
							}
							return true;
						};
						if (isM(mo, "bevelvert"))
							st->modalStartPending = 2;
						else if (isM(mo, "bevel"))
							st->modalStartPending = 1;
						else if (isM(mo, "inset"))
							st->modalStartPending = 3;
						else if (isM(mo, "loopcut"))
							st->modalStartPending = 4;
						else if (isM(mo, "spin"))
							st->modalStartPending = 5;
						else if (isM(mo, "extrude"))
							st->modalStartPending = 6;
						else if (isM(mo, "tosphere") || isM(mo, "sphere"))
							st->modalStartPending = 7;
						else if (isM(mo, "shrink") || isM(mo, "fatten"))
							st->modalStartPending = 8;
					}
					gEditDrv = 3;
				} else if (gEditDrv == 3 && st->editMode) {
					// NK_EDIT_MOVE=<dy> : après l'op, déplace la sélection le long de +Y (local)
					// -> illustre le « grab » qui SUIT l'extrude façon Blender (et rend le
					// résultat nettement visible en capture). Applique directement sur l'autorité
					// editHE puis resynchronise (undo hors périmètre de ce pilote de capture).
					if (const char *mv = getenv("NK_EDIT_MOVE")) {
						const float32 dy = (float32)atof(mv);
						auto *msMv = ctx.renderer->GetMeshSystem();
						const uint32 hv = st->editHE.VertCount();
						for (uint32 i = 0; i < hv && i < (uint32)st->vertSel.Size(); i++)
							if (st->vertSel[i])
								st->editHE.verts[i].pos.y += dy;
						st->editHE.RecomputeNormals();
						if (msMv)
							Demo3D_SyncFromHE(st, msMv);
					}
					// NK_EDIT_SCALE=<d> : applique une ÉCHELLE de groupe (delta, ex. -0.5 =
					// rétrécir de moitié) par le MÊME chemin que le drag du gizmo d'édition,
					// SANS souris. Combiné à NK_PIVOT, c'est LA preuve visuelle de la
					// différence entre points de pivot (Median vs Origines individuelles…).
					if (const char *sc = getenv("NK_EDIT_SCALE")) {
						const float32 d = (float32)atof(sc);
						st->editGizmo.SetSelectedTransform({0.f, 0.f, 0.f}, NkMat4f::Identity(), {d, d, d});
						st->editForceXform = true; // applique la transform de groupe chaque frame
					}
					// NK_PICK_AT="x,y" : arme un CLIC DE SELECTION a ces pixels ecran. Sert a
					// prouver en headless (sans souris) que le pick attrape bien un sommet/une
					// arete VISIBLE sous un angle de camera donne (NK_CAM_YAW/NK_CAM_PITCH).
					if (getenv("NK_PICK_SCAN"))
						st->pickScanPending = true;
					if (const char *pa = getenv("NK_PICK_AT")) {
						float32 pv[2] = {0.f, 0.f};
						int32 kk = 0;
						const char *pp = pa;
						while (kk < 2 && *pp) {
							pv[kk++] = (float32)atof(pp);
							while (*pp && *pp != ',')
								pp++;
							if (*pp == ',')
								pp++;
						}
						st->pickForceX = pv[0];
						st->pickForceY = pv[1];
						st->pickForcePending = true;
					}
					gEditDrv = 4;
				} else if (gEditDrv == 4) {
					// NK_EDIT_EXIT=1 : ressort d'EDIT MODE (TAB) -> l'objet ADOPTE le mesh
					// édité et se rend SANS la cage : capture « objet propre » qui prouve que
					// le résultat (ex. ombrage smooth) persiste hors édition.
					if (getenv("NK_EDIT_EXIT") && !st->editForceXform)
						st->editTogglePending = true;
					gEditDrv = 5;
				}
			}

			// ── Volet 2 : TAB traité ici (accès meshSys) : entre/sort d'EDIT MODE ──
			// Entrée : CLONE les données CPU de l'objet sélectionné (modèle Blender) en
			// un mesh dynamique propre + capture son ancre (transform monde). Sortie :
			// désactive l'édition (le mesh cloné garde son dernier état).
			if (st->editTogglePending) {
				st->editTogglePending = false;
				auto *ms = ctx.renderer->GetMeshSystem();
				if (st->editMode) {
					// Sortie d'édition : on PERSISTE le mesh édité DANS l'objet -> il garde
					// sa nouvelle forme en mode objet (au lieu de retomber sur la primitive
					// partagée). Transfert de propriété (pas de Release).
					if (st->editObjIdx >= 0 && st->editObjIdx < Demo3DState::kNumObj) {
						if (st->objMesh[st->editObjIdx].IsValid() && ms)
							ms->Release(st->objMesh[st->editObjIdx]);
						st->objMesh[st->editObjIdx] = st->editMesh; // l'objet adopte le mesh édité
						st->editMesh = {};
						// L'objet adopte AUSSI la topologie n-gon REELLE (pas seulement les
						// triangles) : le fil de fer et la re-entree en edition repartent de la
						// verite, plus d'une topologie re-devinee par quadify.
						st->objHE[st->editObjIdx] = st->editHE;
						st->objHasHE[st->editObjIdx] = true;
						st->wireCustom[st->editObjIdx].Clear();
						st->wireDirty = true;
						st->wireStamp = -12345; // force la reconstruction complete du batch
					}
					st->editMode = false;
					st->editObjIdx = -1;
					r3d->ClearEditOverlay();
				} else {
					const int32 sel = st->gizmo.ActiveIndex();
					if (sel < 0)
						logger.Info("[Demo3D] Sélectionne un objet (clic) avant TAB.\n");
					else
						Demo3D_EnterEditOnObject(st, ms, r3d, sel);
				}
			}

			// ── Caméra : ÉDITEUR (orbit/pan/zoom, Blender) ou SIMULATION (fly), via
			//    les contrôleurs RÉUTILISABLES du moteur. F bascule. NK_FIX_CAM fige.
			//    Éditeur : orbit=clic MILIEU, pan=Shift+MILIEU, zoom=molette.
			//    Simulation : regard=clic DROIT, déplacement=WASD + E/Q (Shift=rapide).
			NkCamera3DData camData;
			camData.up = {0.f, 1.f, 0.f};
			camData.fovY = 60.f;
			camData.aspect = (float32)ctx.width / (float32)ctx.height;
			camData.nearPlane = 0.1f;
			camData.farPlane = 100.f;
			NkCamera3D cam(camData);

			// ── SONDE VFX : tick (2026-09-03) ────────────────────────────────
			// Mesure : NkRendererImpl cree le VFX (InitVFX) et le DESSINE (passe
			// 'VFX' du graphe), mais n'appelle JAMAIS NkVFXSystem::Update(dt, cam).
			// Ni Noge (NkParticleSystem : « l'animation est faite par le pipeline
			// NKRenderer » -- faux), ni aucune demo active. aliveCount reste a 0,
			// la passe saute chaque emetteur : zero particule a l'image, sur les
			// deux backends. Le legacy Demo06_VFX faisait ce tick lui-meme.
			// Cette sonde le fait, pour PROUVER que le dessin marche des que la
			// simulation avance. Sous NK_VFX_PROBE=1 seulement.
			{
				static const bool kProbe = [] {
					const char *e = std::getenv("NK_VFX_PROBE");
					return e && e[0] == '1';
				}();
				static const unsigned maxFramesProbe = [] { // pour le verdict SPH a la derniere image
					const char *e = std::getenv("NK_MAXFRAMES");
					return e ? (unsigned)std::atoi(e) : 0u;
				}();
				// ── SONDE VEHICULE : LE PILOTAGE (2026-09-13) ─────────────────────
				// L'entree venait d'ici, ECRITE EN DUR : SetInput(0, 1, 0). Elle vient
				// desormais soit du CLAVIER (c'est le lot : que Rodolf conduise), soit
				// d'un SCENARIO ECRIT. ⚠️ Aucune touche n'est JAMAIS simulee : le
				// scenario est une liste de couples (temps, commande) qui appelle
				// SetInput directement -- exactement ce que fait le banc
				// NkSystemsRevivalTest. Le clavier est pour Rodolf, pas pour la mesure.
				if (st->veh && st->vehWorld) {
					st->vehClock += dt;
					st->vehDtSum += (float64)dt;
					st->vehDtMax = dt > st->vehDtMax ? dt : st->vehDtMax;
					++st->vehDtN;
					const auto *b0 = st->vehWorld->GetBody(st->veh->Chassis());
					float32 steer = 0.f, thr = 0.f, brk = 0.f;
					if (st->vehDtN == 30u) { // apres plusieurs sous-pas fixes : Autotune a tourne
						const auto &tA = st->veh->Tuning();
						std::fprintf(
							stderr,
							"[VEHICULE AUTOTUNE] mu = %.4f (PNEU ; tyreFriction = %.4f), engineForce = %.1f N/roue "
							"motrice, brakeForce = %.1f "
							"N/roue, raideur = %.1f N/m, amortissement = %.1f N.s/m\n"
							"[VEHICULE AUTOTUNE] traction MAXIMALE = mu x somme(Fsusp des motrices) = %.4f x %.1f "
							"= %.1f N, contre 2 x engineForce = %.1f N demandes -> la voiture est %s\n",
							tA.mu, tA.tyreFriction, tA.engineForce, tA.brakeForce, tA.stiffness, tA.damping, tA.mu,
							1200.f * 9.81f * 0.5f, tA.mu * 1200.f * 9.81f * 0.5f, 2.f * tA.engineForce,
							(tA.mu * 1200.f * 9.81f * 0.5f < 2.f * tA.engineForce) ? "LIMITEE PAR L'ADHERENCE"
																				   : "limitee par le moteur");
					}
					if (st->vehScenario && st->vehDtN == 1u) {
						st->vehMarkPos = b0->position; // sinon la 1re « derive » se mesure depuis (0,0,0)
						st->vehMarkRight = b0->orientation.Right();
					}
					if (st->vehBanc == 2u) {
						// ══ BANC 2 : LA VITESSE DE POINTE ══════════════════════════
						// Plein gaz, ligne droite, jusqu'a ce que ca sature. Ce banc
						// existe pour MESURER la voiture telle qu'elle est AVANT
						// d'ajouter la trainee : une prediction de vitesse de pointe
						// batie sur un coefficient de frottement SUPPOSE ne vaut rien.
						steer = 0.f;
						thr = 1.f;
						brk = 0.f;
						// Contact : la mesure qui decide si « vitesse de pointe » veut dire
						// quelque chose. On la prend a CHAQUE image, pas tous les 5 s.
						{
							uint32 auSol = 0u, masque = 0u;
							for (uint32 w6 = 0; w6 < st->veh->WheelCount(); ++w6)
								if (st->veh->Wheel(w6).grounded) {
									++auSol;
									masque |= (1u << w6);
								}
							const float32 vf = st->veh->ForwardSpeed();
							if (auSol == 4u) {
								if (vf > st->vehVmaxSol) {
									st->vehVmaxSol = vf;
									st->vehVmaxSolT = st->vehClock;
								}
							} else if (st->vehPerteT < 0.f && st->vehClock > 1.f) {
								st->vehPerteT = st->vehClock;
								st->vehPerteV = vf;
								st->vehPerteMasque = masque;
								std::fprintf(stderr,
											 "[VEHICULE DECOLLAGE] PREMIERE perte de contact a t=%.2f s, v=%.3f m/s "
											 "(%.1f km/h) : %u roue(s) au sol\n",
											 st->vehClock, vf, vf * 3.6f, auSol);
							}
							if (auSol == 0u && st->vehDecolT < 0.f && st->vehClock > 1.f) {
								st->vehDecolT = st->vehClock;
								st->vehDecolV = vf;
								std::fprintf(stderr,
											 "[VEHICULE DECOLLAGE] contact TOTALEMENT perdu a t=%.2f s, v=%.3f m/s "
											 "(%.1f km/h) -- au-dela, aucune traction : ce n'est plus une voiture qui "
											 "roule\n",
											 st->vehClock, vf, vf * 3.6f);
							}
						}
						if (st->vehClock - st->vehTprec >= 5.f) {
							const float32 v = st->veh->ForwardSpeed();
							const float32 dtp = st->vehClock - st->vehTprec;
							// CAP et VITESSE DE LACET : le cap vient de l'axe avant du
							// chassis projete a plat ; la vitesse de lacet est lue
							// directement sur le corps, pas derivee du cap.
							const NkVec3f fw = b0->orientation.Forward();
							const float32 cap = std::atan2(fw.x, fw.z) * 57.29578f;
							std::fprintf(stderr,
										 "[VEHICULE DERIVE] t=%6.1f s : cap %+8.3f deg, lacet %+.6f rad/s, "
										 "x = %+10.3f m, z = %+10.3f m\n",
										 st->vehClock, cap, b0->angularVelocity.y, b0->position.x, b0->position.z);
							std::fprintf(
								stderr,
								"[VEHICULE POINTE] t=%6.1f s : v = %7.3f m/s (%6.1f km/h), dv/dt = %+.4f m/s2\n",
								st->vehClock, v, v * 3.6f, (v - st->vehVprec) / dtp);
							st->vehVprec = v;
							st->vehTprec = st->vehClock;
						}
					} else if (st->vehBanc == 9u) {
						// ══ BANC 9 : LA TOUCHE FAIT-ELLE TOURNER DU BON COTE ? ════
						// NK_VEHICLE_TOUCHE=gauche|droite. Le banc applique la consigne
						// que CETTE TOUCHE produit, en relisant la table partagee avec le
						// clavier. Aucune touche n'est pressee ni simulee.
						const float32 v = st->veh->ForwardSpeed();
						const float32 err = 8.f - v;
						thr = err > 0.f ? (err * 0.5f > 1.f ? 1.f : err * 0.5f) : 0.f;
						brk = 0.f;
						steer = (st->vehClock >= 8.f) ? st->vehGSteer : 0.f;
						if (!st->vehGArme && st->vehClock >= 8.f) {
							st->vehGArme = true;
							st->vehG0 = b0->position;
							st->vehGFwd = b0->orientation.Forward();
							st->vehGRight = b0->orientation.Right();
							// ⚠️ L'AXE DE LA CAMERA SE FIGE A L'INSTANT DU BRAQUAGE.
							// La camera de poursuite TOURNE AVEC LA VOITURE : projeter le
							// deplacement sur son axe FINAL rend « gauche -> a gauche » pour
							// les deux touches, parce que l'axe a suivi le mouvement qu'on
							// voulait mesurer. Un temoin qui tourne avec ce qu'il observe ne
							// temoigne de rien. On fige donc l'axe au depart.
							st->vehGCamRight = st->vehCamRight;
						}
						if (st->vehGArme && !st->vehGDit && st->vehClock >= 10.f) {
							st->vehGDit = true;
							const NkVec3f d = b0->position - st->vehG0;
							// ── (r1) LES DEUX CHEMINS, COMPARES ────────────────────
							// La PHYSIQUE pointe la roue selon `steerFwd`. Le RENDU la
							// pointait en re-derivant l'angle autour d'un axe ECRIT EN DUR
							// ({0,1,0}). Si les deux chemins disent la meme chose, leur
							// produit scalaire vaut +1. Sinon le rendu est une SECONDE
							// verite, et c'est la faute -- pas un signe a inverser.
							for (uint32 wq2 = 0; wq2 < st->veh->WheelCount(); ++wq2) {
								const auto &wd3 = st->veh->Wheel(wq2);
								if (!(wd3.flags & nkentseu::physics::NkWheel::kSteered))
									continue;
								// Le banc lit LA MEME fonction que le dessin, et en extrait la
								// colonne 2 (l'avant de la roue). S'il recopiait la construction,
								// il redeviendrait une seconde verite -- celle qu'on vient de
								// supprimer.
								const NkMat4f Mv =
									Demo3D_TransfoRoue(wd3.worldPos, wd3.steerFwd, b0->orientation.Up(), 0.f);
								const NkVec3f vuFwd = {Mv[2][0], Mv[2][1], Mv[2][2]};
								std::fprintf(stderr,
											 "[VEHICULE ROUE] roue %u : angle %+.2f deg ; physique steerFwd "
											 "(%.4f, %.4f, %.4f) ; rendu (%.4f, %.4f, %.4f) ; **produit scalaire "
											 "%+.4f**\n",
											 wq2, wd3.steerAngle * 57.29578f, wd3.steerFwd.x, wd3.steerFwd.y,
											 wd3.steerFwd.z, vuFwd.x, vuFwd.y, vuFwd.z, wd3.steerFwd.Dot(vuFwd));
								// LE CRITERE QUI FERME LES DEUX DEFAUTS D UN COUP : la roue penche
								// du MEME cote que la voiture part, dans l axe de l IMAGE. Deux
								// grandeurs, un seul signe attendu.
								std::fprintf(stderr,
											 "[VEHICULE ROUE]   roue penche sur l axe droit CAMERA : %+.4f "
											 "(la voiture part du meme signe)\n",
											 wd3.steerFwd.Dot(st->vehGCamRight));
							}
							// Trois lectures du MEME deplacement, dans trois reperes :
							//  - le monde (x brut)
							//  - l'axe « droit » du CHASSIS (NkQuatf::Right)
							//  - l'axe « droit » de la CAMERA (cross(forward, up)) : c'est
							//    CELUI-LA qui dit ce que Rodolf voit.
							std::fprintf(
								stderr,
								"[VEHICULE TOUCHE] %s -> consigne %+.2f : lacet %+.6f rad/s\n"
								"[VEHICULE TOUCHE]   deplacement (%.4f, %.4f, %.4f) en 2 s\n"
								"[VEHICULE TOUCHE]   projete sur Right() du CHASSIS  = %+.4f m\n"
								"[VEHICULE TOUCHE]   projete sur GetRight() CAMERA   = %+.4f m  <- ce que Rodolf VOIT\n"
								"[VEHICULE TOUCHE]   axes : chassis Right (%.3f, %.3f, %.3f) | camera Right "
								"(%.3f, %.3f, %.3f) | produit scalaire %+.4f\n",
								st->vehGSteer < 0.f ? "GAUCHE" : (st->vehGSteer > 0.f ? "DROITE" : "NEUTRE"),
								st->vehGSteer, b0->angularVelocity.y, d.x, d.y, d.z, d.Dot(st->vehGRight),
								d.Dot(st->vehGCamRight), st->vehGRight.x, st->vehGRight.y, st->vehGRight.z,
								st->vehGCamRight.x, st->vehGCamRight.y, st->vehGCamRight.z,
								st->vehGRight.Dot(st->vehGCamRight));
						}
					} else if (st->vehBanc == 10u) {
						// ══ BANC 10 : LE MAILLON QUE PERSONNE NE SURVEILLAIT ══════
						// Rodolf : « je ne peux ni accelerer ni freiner en vitesse ».
						// Avant d'accuser la physique, on mesure LE FIL :
						//   (a1) la touche HAUT produit-elle un throttle non nul ?
						//   (a2) la touche ESPACE produit-elle un brake non nul, et
						//        est-elle DISTINCTE de la marche arriere (touche BAS) ?
						//   (a3) si le fil est bon : l'acceleration REELLE a 5, 15, 25 m/s.
						//
						// Le banc n'ecrit AUCUNE consigne : il ecrit un MASQUE DE TOUCHES
						// et appelle Demo3D_ToucheVersConsigne -- LA MEME fonction que le
						// clavier. Aucune touche n'est pressee ni simulee.
						// NK_VEHICLE_TOUCHE = haut | bas | espace | gauche | droite | neutre
						//
						// Phase 1 (0-2 s)  : masque VIDE -> volet negatif, thr et brk
						//                    doivent valoir EXACTEMENT zero.
						// Phase 2 (2 s ->) : la touche demandee, TENUE.
						//
						// ⚠️ ATTENDU ECRIT AVANT LA MESURE (m = 1200 kg, mu = 0,40,
						// 2 roues motrices sur 4, aire 4 x 1,020 x 0,667 = 2,7214 m2) :
						//   traction dispo = mu x (poids porte par les motrices)
						//                  = 0,40 x 5886 = 2354,4 N -> 1,962 m/s2 = 0,20 g
						//   demande moteur = 2 x 4708,8 = 9417,6 N = 0,80 g
						//   -> le pneu sature a UN QUART de ce que le moteur demande.
						//   a(v) = [2354,4 - 88,3(roul. avant) - 0,500 v^2(aero) - 24 v(amort.)] / 1200
						//   a(5) = 1,778   a(15) = 1,495   a(25) = 1,128 m/s2
						// Le TRANSFERT DE CHARGE vers l'arriere sous acceleration augmente
						// Fsusp des motrices : je m'attends donc a mesurer PLUS que ces
						// valeurs, et si c'est le cas la raison est nommee d'avance.
						// ⚠️ FREINER A L'ARRET NE PROUVE RIEN, et c'est « EN VITESSE » que
						// Rodolf dit ne pas pouvoir freiner. Sous NK_VEHICLE_VCIBLE=<m/s>,
						// le banc tient d'abord la touche HAUT jusqu'a la vitesse demandee,
						// puis bascule sur la touche etudiee. La mesure commence LA.
						const float32 vB = st->veh->ForwardSpeed();
						if (st->vehCibleDonnee && !st->vehTlance && st->vehClock >= 2.f && vB >= st->vehCible) {
							st->vehTlance = true;
							st->vehTlanceT = st->vehClock;
							st->vehTlanceV = vB;
							st->vehTdist = 0.f;
							std::fprintf(stderr,
										 "[VEHICULE FIL LANCE] v = %.4f m/s (%.1f km/h) atteinte a t=%.2f s -> "
										 "on passe a la touche etudiee\n",
										 vB, vB * 3.6f, st->vehClock);
						}
						const uint32 mB = (st->vehClock < 2.f)					   ? 0u
										  : (st->vehCibleDonnee && !st->vehTlance) ? kToucheHaut
																				   : st->vehGMask;
						Demo3D_ToucheVersConsigne(mB, &steer, &thr, &brk);
						if (st->vehTlance) {
							st->vehTdist += std::fabs(vB) * dt;
							// (a2 bis) LE FREIN EN VITESSE : la deceleration sur 1 s, puis la
							// distance et le temps d'arret complet. Un chiffre, pas un ressenti.
							if (!st->vehTfreinDit && (st->vehClock - st->vehTlanceT) >= 1.f) {
								st->vehTfreinDit = true;
								const float32 dtf = st->vehClock - st->vehTlanceT;
								float32 sFsT = 0.f;
								for (uint32 wf = 0; wf < st->veh->WheelCount(); ++wf)
									sFsT += st->veh->Wheel(wf).suspForce;
								const auto &tF = st->veh->Tuning();
								std::fprintf(stderr,
											 "[VEHICULE FREIN] sur %.3f s : %.4f -> %.4f m/s, deceleration MESUREE "
											 "%+.4f m/s2 (%.3f g)\n"
											 "[VEHICULE FREIN]   demande FREIN %.1f N (%u roues x %.1f) = %.3f g ; "
											 "adherence DISPONIBLE mu x somme Fsusp = %.4f x %.1f = %.1f N = %.3f g "
											 "-> facteur %.2f\n",
											 dtf, st->vehTlanceV, vB, (vB - st->vehTlanceV) / dtf,
											 std::fabs((vB - st->vehTlanceV) / dtf) / 9.81f,
											 (float32)st->veh->WheelCount() * tF.brakeForce,
											 (unsigned)st->veh->WheelCount(), tF.brakeForce,
											 (float32)st->veh->WheelCount() * tF.brakeForce / (1200.f * 9.81f), tF.mu,
											 sFsT, tF.mu * sFsT, tF.mu * sFsT / (1200.f * 9.81f),
											 tF.mu * sFsT > 1e-3f
												 ? (float32)st->veh->WheelCount() * tF.brakeForce / (tF.mu * sFsT)
												 : 0.f);
							}
							if (!st->vehTarretDit && std::fabs(vB) < 0.05f) {
								st->vehTarretDit = true;
								std::fprintf(stderr,
											 "[VEHICULE FREIN] ARRET a t=%.2f s : %.3f s et %.2f m depuis %.3f m/s "
											 "(%.1f km/h)\n",
											 st->vehClock, st->vehClock - st->vehTlanceT, st->vehTdist, st->vehTlanceV,
											 st->vehTlanceV * 3.6f);
							}
						}
						// (a1)(a2) volet NEGATIF : aucune touche -> zero au bit.
						if (!st->vehTdit0 && st->vehClock >= 1.5f) {
							st->vehTdit0 = true;
							st->vehTv0 = vB;
							std::fprintf(stderr,
										 "[VEHICULE FIL a0] NEGATIF, masque VIDE a t=%.2f s : steer=%+.8f thr=%+.8f "
										 "brk=%+.8f (attendu : exactement 0) ; v=%+.6f m/s\n",
										 st->vehClock, steer, thr, brk, vB);
						}
						// La consigne que la touche produit, relevee au premier pas ou
						// elle s'applique -- et ce que SetInput en fera (Clamp -1..1 pour
						// le gaz, 0..1 pour le frein) : « freiner » et « reculer » ne sont
						// PAS le meme geste si l'un sort un thr negatif et l'autre un brk.
						if (!st->vehTdit1 && st->vehClock >= 2.f) {
							st->vehTdit1 = true;
							const float32 cThr = thr < -1.f ? -1.f : (thr > 1.f ? 1.f : thr);
							const float32 cBrk = brk < 0.f ? 0.f : (brk > 1.f ? 1.f : brk);
							std::fprintf(stderr,
										 "[VEHICULE FIL a1] touche « %s » (masque 0x%02X) -> steer=%+.4f thr=%+.4f "
										 "brk=%+.4f ; apres Clamp de SetInput : thr=%+.4f brk=%+.4f\n",
										 st->vehGMask == kToucheHaut	 ? "HAUT (accelerer)"
										 : st->vehGMask == kToucheBas	 ? "BAS (marche arriere)"
										 : st->vehGMask == kToucheEspace ? "ESPACE (frein)"
										 : st->vehGMask == kToucheGauche ? "GAUCHE"
										 : st->vehGMask == kToucheDroite ? "DROITE"
																		 : "NEUTRE (aucune)",
										 (unsigned)st->vehGMask, steer, thr, brk, cThr, cBrk);
						}
						// ... et la VITESSE a t+2 s : une consigne qui ne fait rien bouger
						// n'est pas une consigne.
						if (!st->vehTdit2 && st->vehClock >= 4.f) {
							st->vehTdit2 = true;
							std::fprintf(stderr,
										 "[VEHICULE FIL a2] 2 s apres la touche : v = %+.6f m/s (elle valait %+.6f a "
										 "l'instant de l'appui) -> variation %+.6f m/s\n",
										 vB, st->vehTv0, vB - st->vehTv0);
						}
						// ── (a3) L'ACCELERATION REELLE A TROIS VITESSES ───────────
						// Fenetre de 0,25 s au passage de chaque cible, et le BILAN DES
						// FORCES au meme instant : si la poussee tombe, on dit POURQUOI.
						{
							static const float32 kCibles[3] = {5.f, 15.f, 25.f};
							if (st->vehAccIdx < 0) {
								for (int32 ic = 0; ic < 3; ++ic)
									if (!st->vehAccFait[ic] && vB >= kCibles[ic]) {
										st->vehAccIdx = ic;
										st->vehAccT0 = st->vehClock;
										st->vehAccV0 = vB;
										break;
									}
							} else if ((st->vehClock - st->vehAccT0) >= 0.25f) {
								const int32 ic = st->vehAccIdx;
								const float32 dtA = st->vehClock - st->vehAccT0;
								const float32 aM = (vB - st->vehAccV0) / dtA;
								float32 sFsMot = 0.f, sFsTot = 0.f;
								uint32 auSolA = 0u;
								for (uint32 wa = 0; wa < st->veh->WheelCount(); ++wa) {
									const auto &wA = st->veh->Wheel(wa);
									sFsTot += wA.suspForce;
									if (wA.flags & nkentseu::physics::NkWheel::kPowered)
										sFsMot += wA.suspForce;
									if (wA.grounded)
										++auSolA;
								}
								const auto &tA2 = st->veh->Tuning();
								const float32 aire2 = tA2.frontalArea > 0.f ? tA2.frontalArea : 4.f * 1.020f * 0.667f;
								const float32 Fa = 0.5f * tA2.airDensity * tA2.dragCd * aire2 * vB * vB;
								const float32 Fr = tA2.rollingResistance * sFsTot;
								const float32 Fd = 0.02f * 1200.f * vB;
								const float32 Fdispo = tA2.mu * sFsMot;		// ce que la GOMME peut passer
								const float32 Fdem = 2.f * tA2.engineForce; // ce que le MOTEUR demande
								std::fprintf(
									stderr,
									"[VEHICULE POUSSEE] a v = %.3f m/s (%.1f km/h) : acceleration MESUREE "
									"%+.4f m/s2 sur %.3f s ; %u/4 roues au sol\n"
									"[VEHICULE POUSSEE]   demande MOTEUR %.1f N (%.3f g) ; adherence DISPONIBLE "
									"sur les motrices mu x %.1f = %.1f N (%.3f g) -> facteur %.2f\n"
									"[VEHICULE POUSSEE]   pertes : aero %.1f N + roulement %.1f N + "
									"amortissement %.1f N = %.1f N (%.4f m/s2)\n"
									"[VEHICULE POUSSEE]   -> attendu [%.1f - %.1f]/1200 = %+.4f m/s2 ; "
									"ecart mesure/attendu %+.1f %%\n",
									vB, vB * 3.6f, aM, dtA, (unsigned)auSolA, Fdem, Fdem / (1200.f * 9.81f), sFsMot,
									Fdispo, Fdispo / (1200.f * 9.81f), Fdispo > 1e-3f ? Fdem / Fdispo : 0.f, Fa, Fr, Fd,
									Fa + Fr + Fd, (Fa + Fr + Fd) / 1200.f, Fdispo, Fa + Fr + Fd,
									(Fdispo - (Fa + Fr + Fd)) / 1200.f,
									std::fabs(Fdispo - (Fa + Fr + Fd)) > 1e-3f
										? 100.f * (aM / ((Fdispo - (Fa + Fr + Fd)) / 1200.f) - 1.f)
										: 0.f);
								st->vehAccFait[ic] = true;
								st->vehAccIdx = -1;
							}
						}
					} else if (st->vehBanc == 8u) {
						// ══ BANC 8 : TRAINEE EN VIRAGE ════════════════════════════
						// 0-10 s : montee en vitesse, ligne droite. A 10 s : gaz coupes
						// ET braquage applique. On mesure la deceleration sur 4 s.
						const float32 v = st->veh->ForwardSpeed();
						if (st->vehClock < 10.f) {
							const float32 err = st->vehCible - v;
							thr = err > 0.f ? (err * 0.5f > 1.f ? 1.f : err * 0.5f) : 0.f;
							brk = err < 0.f ? (-err * 0.5f > 1.f ? 1.f : -err * 0.5f) : 0.f;
							steer = 0.f;
						} else {
							thr = 0.f;
							brk = 0.f;
							steer = st->vehSteerFixe;
							if (!st->vehTvArme) {
								st->vehTvArme = true;
								st->vehTvV0 = v;
							}
							const float32 om = std::fabs(b0->angularVelocity.y);
							st->vehTvALat += (float64)(v * om);
							for (uint32 wt = 0; wt < st->veh->WheelCount(); ++wt) {
								st->vehTvSlip += (float64)std::fabs(st->veh->Wheel(wt).slipLat);
								// La trainee REELLEMENT appliquee, roue par roue. Ma loi a
								// l'echelle du vehicule suppose la force laterale repartie
								// SELON LA CHARGE ; si elle ne l'est pas, somme(F^2/Fs) est
								// plus grande (Cauchy-Schwarz : le minimum est atteint quand
								// F est proportionnelle a Fs). On MESURE donc la somme au
								// lieu de la deduire d'une hypothese de repartition.
								st->vehTvDrag += (float64)st->veh->Wheel(wt).dragLat;
							}
							++st->vehTvN;
							if (!st->vehTvDit && st->vehClock >= 14.f) {
								st->vehTvDit = true;
								std::fprintf(
									stderr,
									"[VEHICULE TRAINEE] braquage %.2f : v %.4f -> %.4f m/s en 4 s, "
									"deceleration **%.5f m/s2** ; a_lat moyenne %.4f m/s2 ; glissement "
									"lateral moyen par roue %.6f m/s\n"
									"[VEHICULE TRAINEE] trainee induite MESUREE : somme(F_drag)/m = **%.5f m/s2** ; "
									"loi a l'echelle du vehicule c*a_lat^2/g = %.5f (BORNE INFERIEURE, cf. code)\n",
									st->vehSteerFixe, st->vehTvV0, v, (st->vehTvV0 - v) / 4.f,
									(float32)(st->vehTvALat / (float64)st->vehTvN),
									(float32)(st->vehTvSlip / (float64)(st->vehTvN * 4u)),
									(float32)(st->vehTvDrag / (float64)st->vehTvN) / 1200.f,
									0.083f * (float32)(st->vehTvALat / (float64)st->vehTvN) *
										(float32)(st->vehTvALat / (float64)st->vehTvN) / 9.81f);
							}
						}
					} else if (st->vehBanc == 7u) {
						// ══ BANC 7 : LE CHOC ══════════════════════════════════════
						// On monte a la vitesse cible, puis GAZ COUPES 15 m avant le mur :
						// le choc est PUR, aucune poussee ne le masque.
						const float32 v = st->veh->ForwardSpeed();
						const float32 reste = st->vehMurZ - b0->position.z;
						// ⚠️ LA DISTANCE DE ROUE LIBRE SUIT LA VITESSE, pas une constante.
						// A 15 m fixes, la voiture visant 5 m/s s'ARRETAIT avant le mur :
						// gaz coupes, le frein moteur (0,10 x engineForce x 2 = 942 N) plus
						// le roulement donnent 0,93 m/s2, et 5 m/s ne survivent pas a 15 m.
						// Une seconde de roue libre, donc une distance egale a la vitesse.
						const bool approche = (st->vehMurZ != 0.f) && (reste < (v > 3.f ? v : 3.f));
						steer = 0.f;
						if (approche) {
							thr = 0.f;
							brk = 0.f;
						} else {
							const float32 err = st->vehCible - v;
							thr = err > 0.f ? (err * 0.5f > 1.f ? 1.f : err * 0.5f) : 0.f;
							brk = 0.f;
						}
						// La penetration : face avant du chassis moins face avant du mur.
						const float32 penet = (b0->position.z + 2.200f) - (st->vehMurZ - st->vehMurEp);
						if (st->vehMurZ != 0.f && !st->vehChocVu && penet > 0.f) {
							st->vehChocVu = true;
							st->vehChocT = st->vehClock;
							st->vehChocV = v;
						}
						if (st->vehChocVu) {
							if (penet > st->vehPenMax)
								st->vehPenMax = penet;
							st->vehHMin = b0->position.y < st->vehHMin ? b0->position.y : st->vehHMin;
							st->vehHMax = b0->position.y > st->vehHMax ? b0->position.y : st->vehHMax;
							const float32 om = std::sqrt(b0->angularVelocity.Dot(b0->angularVelocity));
							if (om > st->vehOmChoc)
								st->vehOmChoc = om;
							uint32 au = 0;
							for (uint32 wc = 0; wc < st->veh->WheelCount(); ++wc)
								if (st->veh->Wheel(wc).grounded)
									++au;
							if (au < 4u)
								++st->vehSolPerdu;
							if (!st->vehChocDit && (st->vehClock - st->vehChocT) >= 2.f) {
								st->vehChocDit = true;
								std::fprintf(stderr,
											 "[VEHICULE CHOC] contact a t=%.3f s, vitesse d'impact **%.4f m/s** ; "
											 "2 s plus tard : vitesse **%+.5f m/s**, penetration courante %.5f m, "
											 "MAXIMALE **%.5f m**\n"
											 "[VEHICULE CHOC] apres choc : hauteur %.4f a %.4f m (repos 0,735), "
											 "|omega| max **%.5f rad/s**, images sans les 4 roues au sol : %u\n",
											 st->vehChocT, st->vehChocV, st->veh->ForwardSpeed(), penet, st->vehPenMax,
											 st->vehHMin, st->vehHMax, st->vehOmChoc, (unsigned)st->vehSolPerdu);
							}
						}
						// VOLET NEGATIF : sans mur, on releve les MEMES grandeurs au meme
						// endroit, pour montrer qu'elles restent plates.
						if (st->vehMurZ == 0.f && !st->vehChocDit && b0->position.z > 125.f) {
							st->vehChocDit = true;
							std::fprintf(stderr,
										 "[VEHICULE CHOC] SANS MUR : z=%.2f franchi, vitesse %.4f m/s (aucune "
										 "deceleration), hauteur %.4f m, |omega| %.5f rad/s\n",
										 b0->position.z, v, b0->position.y,
										 std::sqrt(b0->angularVelocity.Dot(b0->angularVelocity)));
						}
					} else if (st->vehBanc == 6u) {
						// ══ BANC 6 : TENUE AU FREIN, A L'ARRET, EN PENTE ══════════
						// Frein a fond du debut a la fin. On laisse 3 s a la suspension
						// pour s'asseoir, puis on mesure le DEPLACEMENT sur 10 s.
						steer = 0.f;
						thr = 0.f;
						brk = 1.f;
						if (!st->vehHoldArme && st->vehClock >= 3.f) {
							st->vehHoldArme = true;
							st->vehHoldP0 = b0->position;
						}
						if (st->vehHoldArme && !st->vehHoldDit && st->vehClock >= 13.f) {
							st->vehHoldDit = true;
							const NkVec3f d = b0->position - st->vehHoldP0;
							const float32 le = std::sqrt(d.Dot(d));
							// La CONDITION D'ESSAI se releve, elle aussi : pente reellement
							// vue par les roues, et demi-taille du sol reellement posee.
							uint32 auSolH = 0;
							NkVec3f nH = {0.f, 0.f, 0.f};
							for (uint32 wh = 0; wh < st->veh->WheelCount(); ++wh)
								if (st->veh->Wheel(wh).grounded) {
									nH = nH + st->veh->Wheel(wh).contactNormal;
									++auSolH;
								}
							if (auSolH)
								nH = nH * (1.f / (float32)auSolH);
							std::fprintf(stderr,
										 "[VEHICULE FREIN] pente consigne %.3f deg / LUE %.3f deg ; demi-sol %.0f m ; "
										 "%u roues au sol\n"
										 "[VEHICULE FREIN] frein a fond, 10 s a l'arret : deplacement **%.6f m** "
										 "(%.4f mm/s), vitesse finale %+.6f m/s\n",
										 st->vehPente * 57.29578f, std::atan2(-nH.z, nH.y) * 57.29578f, st->vehDemiSol,
										 auSolH, le, 1000.f * le / 10.f, st->veh->ForwardSpeed());
						}
					} else if (st->vehBanc == 5u) {
						// ══ BANC 5 : LES PENTES ═══════════════════════════════════
						// Trois phases datees, aucune touche simulee :
						//   0-15 s  plein gaz : MONTE-T-ELLE, et a quelle vitesse
						//  15-25 s  RIEN : recule-t-elle, et de combien par seconde
						//  25-35 s  FREIN A FOND : tient-elle, ou reptation
						const float32 v = st->veh->ForwardSpeed();
						// Quatre phases : la 3e existe pour que la 2e RENDE son verdict, et
						// pour mesurer le recul DEPUIS L ARRET (le seul qui compte pour un
						// demarrage en cote) plutot que depuis une vitesse residuelle.
						uint32 ph =
							st->vehClock < 15.f ? 0u : (st->vehClock < 25.f ? 1u : (st->vehClock < 35.f ? 2u : 3u));
						steer = 0.f;
						thr = (ph == 0u) ? 1.f : 0.f;
						brk = (ph == 2u) ? 1.f : 0.f;
						if (ph != st->vehPhaseP) {
							static const char *kNom[4] = {"PLEIN GAZ", "RIEN (roue libre)", "FREIN A FOND",
														  "RIEN, DEPUIS L ARRET"};
							const float32 dz = b0->position.z - st->vehPz0;
							std::fprintf(
								stderr,
								"[VEHICULE PENTE] fin de « %s » a t=%.2f s : v=%+.4f m/s, deplacement le long de "
								"la pente %+.4f m, vitesse moyenne %+.4f m/s\n",
								kNom[st->vehPhaseP], st->vehClock, v, dz / std::cos(st->vehPente),
								(st->vehClock - st->vehPt0) > 0.01f
									? (dz / std::cos(st->vehPente)) / (st->vehClock - st->vehPt0)
									: 0.f);
							st->vehPhaseP = ph;
							st->vehPz0 = b0->position.z;
							st->vehPv0 = v;
							st->vehPt0 = st->vehClock;
							// LA PENTE SE PROUVE PAR LA NORMALE DE CONTACT, pas par la
							// variable qu'on a posee : sur theta degres elle doit valoir
							// (0, cos, -sin). Sans ce controle, un sol reste plat en
							// silence et tous les chiffres seraient ceux du plat.
							{
								uint32 auSolP = 0;
								NkVec3f nMoy = {0.f, 0.f, 0.f};
								for (uint32 wp = 0; wp < st->veh->WheelCount(); ++wp)
									if (st->veh->Wheel(wp).grounded) {
										nMoy = nMoy + st->veh->Wheel(wp).contactNormal;
										++auSolP;
									}
								if (auSolP)
									nMoy = nMoy * (1.f / (float32)auSolP);
								std::fprintf(stderr,
											 "[VEHICULE PENTE] controle : %u roues au sol, normale de contact "
											 "(%.4f, %.4f, %.4f) -> pente LUE %.3f deg, consigne %.3f deg\n",
											 auSolP, nMoy.x, nMoy.y, nMoy.z, std::atan2(-nMoy.z, nMoy.y) * 57.29578f,
											 st->vehPente * 57.29578f);
							}
							std::fprintf(stderr, "[VEHICULE PENTE] debut de « %s »\n", kNom[ph]);
						}
					} else if (st->vehBanc == 4u) {
						// ══ BANC 4 : VIRAGE A VITESSE CONSTANTE ═══════════════════
						// 0-8 s : ligne droite, montee en vitesse. Ensuite : braquage
						// CONSTANT, vitesse tenue par un regulateur PROPORTIONNEL ECRIT.
						// Ce n'est pas une touche simulee : c'est une consigne calculee,
						// comme les phases datees des autres bancs.
						const float32 v = st->veh->ForwardSpeed();
						const float32 err = st->vehCible - v;
						thr = err > 0.f ? (err * 0.5f > 1.f ? 1.f : err * 0.5f) : 0.f;
						brk = err < 0.f ? (-err * 0.5f > 1.f ? 1.f : -err * 0.5f) : 0.f;
						steer = (st->vehClock >= 8.f) ? st->vehSteerFixe : 0.f;
						if (st->vehClock >= 16.f) { // regime etabli
							const float32 om = b0->angularVelocity.y;
							st->vehOmSum += (float64)std::fabs(om);
							st->vehVirVSum += (float64)v;
							st->vehALatSum += (float64)(v * std::fabs(om)); // a_lat = v * omega
							if (std::fabs(om) > st->vehOmMax)
								st->vehOmMax = std::fabs(om);
							// ⚠️ ETIQUETTE CORRIGEE LE 14/09, ET C EST LE BANC QUI ETAIT FAUX,
							// PAS LA MESURE. Avant la correction de repere, braquage > 0
							// tournait vers +X, que la camera rend a GAUCHE : j'avais donc
							// ecrit « virage a DROITE » sur un virage a gauche, et designe
							// l'exterieur par localPos.x < 0. Le repere corrige, braquage > 0
							// tourne vers -X (droite de l'image), et l'exterieur est le cote
							// +X. Les NOMBRES publies restent bons -- charge, rayon, a_lat ne
							// dependent pas du sens -- seuls les MOTS gauche/droite etaient
							// inverses. Controle : l'exterieur doit rester le PLUS CHARGE.
							for (uint32 wv = 0; wv < st->veh->WheelCount(); ++wv) {
								const auto &wq = st->veh->Wheel(wv);
								// Derive du MEME vecteur que la physique (cf. banc 3) : l'exterieur
								// est le cote OPPOSE a celui vers lequel on braque. Ecrit ainsi, il
								// n'y a plus de signe a retourner si la convention change.
								const NkVec3f rLoc4 = b0->orientation.Conjugate() * b0->orientation.Right();
								const bool exterieur = (wq.localPos.Dot(rLoc4) * st->vehSteerFixe) < 0.f;
								if (exterieur)
									st->vehNextSum += (float64)wq.suspForce;
								else
									st->vehNintSum += (float64)wq.suspForce;
								if (wq.flags & nkentseu::physics::NkWheel::kSteered)
									st->vehSlipAVSum += (float64)std::fabs(wq.slipLat);
								else
									st->vehSlipARSum += (float64)std::fabs(wq.slipLat);
							}
							const NkVec3f pv = b0->position;
							st->vehVx0 = pv.x < st->vehVx0 ? pv.x : st->vehVx0;
							st->vehVx1 = pv.x > st->vehVx1 ? pv.x : st->vehVx1;
							st->vehVz0 = pv.z < st->vehVz0 ? pv.z : st->vehVz0;
							st->vehVz1 = pv.z > st->vehVz1 ? pv.z : st->vehVz1;
							// LE ROULIS (dette de Q6). L'angle de roulis est l'inclinaison
							// de l'axe DROIT du chassis par rapport a l'horizontale : si la
							// caisse penche vers l'exterieur, cet axe pique. asin(right.y).
							const float32 roulis =
								std::asin(b0->orientation.Right().y < -1.f
											  ? -1.f
											  : (b0->orientation.Right().y > 1.f ? 1.f : b0->orientation.Right().y));
							st->vehRoulisSum += (float64)std::fabs(roulis);
							if (std::fabs(roulis) > st->vehRoulisMax)
								st->vehRoulisMax = std::fabs(roulis);
							++st->vehVirN;
						}
					} else if (st->vehBanc == 3u) {
						// ══ BANC 3 : LA MANOEUVRE SERREE (Ackermann) ══════════════
						// 4 s pour prendre ~3 m/s, puis braquage a fond. On releve la
						// BOITE du cercle decrit (donc son rayon) et le glissement
						// lateral RESIDUEL des roues directrices -- c'est exactement
						// ce que la conception §4 appelle « racler ».
						const bool enVirage = st->vehClock >= 4.f;
						steer = enVirage ? 1.f : 0.f;
						thr = (st->veh->ForwardSpeed() < 3.f) ? 1.f : 0.f;
						brk = 0.f;
						if (st->vehClock >= 9.f) { // 5 s de plus pour s'installer dans le cercle
							const NkVec3f pc = b0->position;
							st->vehCx0 = pc.x < st->vehCx0 ? pc.x : st->vehCx0;
							st->vehCx1 = pc.x > st->vehCx1 ? pc.x : st->vehCx1;
							st->vehCz0 = pc.z < st->vehCz0 ? pc.z : st->vehCz0;
							st->vehCz1 = pc.z > st->vehCz1 ? pc.z : st->vehCz1;
							for (uint32 w3 = 0; w3 < st->veh->WheelCount(); ++w3)
								if (st->veh->Wheel(w3).flags & nkentseu::physics::NkWheel::kSteered) {
									st->vehSlipSum += (float64)std::fabs(st->veh->Wheel(w3).slipLat);
									++st->vehSlipN;
								}
							st->vehVSum += (float64)st->veh->ForwardSpeed();
							++st->vehVN;
							if (!st->vehCoastDit) { // une seule fois : les angles installes
								st->vehCoastDit = true;
								float32 aG = 0.f, aD = 0.f;
								for (uint32 w4 = 0; w4 < st->veh->WheelCount(); ++w4) {
									const auto &wd = st->veh->Wheel(w4);
									if (!(wd.flags & nkentseu::physics::NkWheel::kSteered))
										continue;
									// ⚠️ LIBELLE CORRIGE LE 14/09. Ce test disait « localPos.x > 0
									// donc DROITE » : vrai tant que Right() rendait +X. La
									// contradiction retiree a sa source, le cote +X est la GAUCHE,
									// et le banc annoncait chaque roue sous le nom de l'autre.
									// On derive le cote du MEME vecteur que la physique, ramene en
									// local : aucun signe ecrit, et la ligne suit si la convention
									// rebouge. (Les NOMBRES etaient bons ; seuls les MOTS mentaient.)
									const NkVec3f rLoc = b0->orientation.Conjugate() * b0->orientation.Right();
									if (wd.localPos.Dot(rLoc) > 0.f)
										aD = wd.steerAngle;
									else
										aG = wd.steerAngle;
								}
								std::fprintf(
									stderr,
									"[VEHICULE SERRE] angles installes a fond : roue DROITE %+.2f deg, roue GAUCHE "
									"%+.2f deg (ecart %.2f deg) ; consigne maxSteerDeg = %.1f deg\n",
									aD * 57.29578f, aG * 57.29578f, std::fabs(aD - aG) * 57.29578f,
									st->veh->Tuning().maxSteerDeg);
							}
						}
					} else if (st->vehScenario) {
						// LE SCENARIO ECRIT — six phases, chacune avec ce qu'elle prouve.
						// (t de debut, braquage, accelerateur, frein, ce qu'on y mesure)
						struct Phase {
								float32 t0;
								float32 s, a, f;
								const char *quoi;
						};

						static const Phase kScn[] = {
							{0.0f, 0.f, 0.f, 0.f, "repos : la voiture se pose"},
							{1.5f, 0.f, 1.f, 0.f, "ACCELERATEUR : ForwardSpeed doit CROITRE"},
							{4.5f, 0.f, 0.f, 0.f, "RIEN : volet negatif -- sans touche la vitesse doit TENDRE VERS 0"},
							{7.5f, 0.f, 1.f, 0.f, "ACCELERATEUR : on reprend de la vitesse pour braquer"},
							{10.5f, 1.f, 1.f, 0.f, "BRAQUAGE : la trajectoire doit DEVIER (position laterale)"},
							{14.5f, 0.f, 0.f, 1.f, "FREIN : ForwardSpeed doit DECROITRE jusqu'a l'arret"},
							{17.5f, 0.f, 0.f, 0.f, "fin"}};
						const uint32 kN = (uint32)(sizeof(kScn) / sizeof(kScn[0]));
						uint32 p = 0;
						while (p + 1u < kN && st->vehClock >= kScn[p + 1u].t0)
							++p;
						if (p != st->vehPhase) {
							// FRONTIERE DE PHASE : on releve, et pour le braquage on
							// mesure la DERIVE LATERALE (projection sur l'axe droit du
							// repere pris au debut de la phase), pas une impression.
							const NkVec3f d = b0->position - st->vehMarkPos;
							std::fprintf(
								stderr,
								"[VEHICULE SCENARIO] t=%.2fs fin de « %s » : v=%+.3f m/s, pos=(%.3f, %.3f, %.3f), "
								"deplacement depuis le debut de la phase = %.3f m, DERIVE LATERALE = %+.3f m\n",
								st->vehClock, kScn[st->vehPhase].quoi, st->veh->ForwardSpeed(), b0->position.x,
								b0->position.y, b0->position.z, (float32)std::sqrt(d.Dot(d)), d.Dot(st->vehMarkRight));
							st->vehPhase = p;
							st->vehMarkPos = b0->position;
							st->vehMarkRight = b0->orientation.Right();
							if (p == 2u) { // « RIEN » : on date le relachement pour mesurer a(v0)
								st->vehCoastV0 = st->veh->ForwardSpeed();
								st->vehCoastT0 = st->vehClock;
								st->vehCoastDit = false;
							}
							std::fprintf(stderr,
										 "[VEHICULE SCENARIO] t=%.2fs debut de « %s » -> SetInput(%.1f, %.1f, %.1f)\n",
										 st->vehClock, kScn[p].quoi, kScn[p].s, kScn[p].a, kScn[p].f);
						}
						steer = kScn[p].s;
						thr = kScn[p].a;
						brk = kScn[p].f;
					} else if (st->vehDrive) {
						// LE CLAVIER — fleches + espace. Pas de ZQSD/WASD : ces touches
						// appartiennent deja a la camera fly et au gizmo de l'editeur.
						// Il ASSEMBLE le masque et appelle la table ; il ne traduit plus
						// rien lui-meme, sinon le banc 10 mesurerait un second exemplaire.
						uint32 mT = 0u;
						if (NkInput.IsKeyDown(NkKey::NK_Key_Left))
							mT |= kToucheGauche;
						if (NkInput.IsKeyDown(NkKey::NK_Key_Right))
							mT |= kToucheDroite;
						if (NkInput.IsKeyDown(NkKey::NK_Key_Up))
							mT |= kToucheHaut;
						if (NkInput.IsKeyDown(NkKey::NK_Key_Down))
							mT |= kToucheBas;
						if (NkInput.IsKeyDown(NkKey::NK_Key_Space))
							mT |= kToucheEspace;
						Demo3D_ToucheVersConsigne(mT, &steer, &thr, &brk);
					}
					// a(v0) : difference finie sur 0,25 s apres le relachement. Le chiffre
					// que la formule PREDIT, pas une borne. Predit avant la mesure :
					// C_rr*g + 2*k_fm*engineForce/m + d_lin*v0 = 0,1472 + 0,7848 + 0,1264
					//                                          = 1,0584 m/s2.
					if (st->vehCoastT0 >= 0.f && !st->vehCoastDit && (st->vehClock - st->vehCoastT0) >= 0.25f) {
						st->vehCoastDit = true;
						const float32 dtc = st->vehClock - st->vehCoastT0;
						const float32 v1 = st->veh->ForwardSpeed();
						const float32 eF = st->veh->Tuning().engineForce;
						const float32 aPredite = st->veh->Tuning().rollingResistance * 9.81f +
												 2.f * st->veh->Tuning().engineBrake * eF / 1200.f +
												 0.02f * st->vehCoastV0;
						std::fprintf(
							stderr,
							"[VEHICULE RELACHEMENT] a(v0) mesuree sur %.3f s : (%.4f - %.4f) / %.3f = %.4f m/s2 ; "
							"predite %.4f m/s2 ; ecart %+.1f %%\n",
							dtc, st->vehCoastV0, v1, dtc, (st->vehCoastV0 - v1) / dtc, aPredite,
							aPredite > 1e-6f ? 100.f * (((st->vehCoastV0 - v1) / dtc) / aPredite - 1.f) : 0.f);
					}
					// ── LE COUP DE POUCE (NK_VEHICLE_KICK) ────────────────────────
					// Un lacet CONNU, injecte UNE FOIS a t = 20,0 s. C est la seule facon
					// de separer le germe de l amplificateur : meme germe a plusieurs pas,
					// et on regarde s il decroit ou s il croit. Ce n est pas une touche
					// simulee -- c est une condition initiale ecrite, comme le reste du
					// scenario.
					if (st->vehKick != 0.f && !st->vehKickFait && st->vehClock >= 20.f) {
						st->vehKickFait = true;
						auto *bk = st->vehWorld->GetBody(st->veh->Chassis());
						bk->angularVelocity.y += st->vehKick;
						std::fprintf(stderr, "[VEHICULE COUP] t=%.2f s : lacet %+.6f rad/s injecte une fois\n",
									 st->vehClock, st->vehKick);
					}
					// LE RAPPORT DU BALAYAGE : ce qui RESTE sur ce qui ENTRAIT. On
					// n echantillonne qu au-dessus de la vitesse plancher (0,05 m/s),
					// sinon le gel du residuel fausserait le rapport.
					for (uint32 wr = 0; wr < st->veh->WheelCount(); ++wr) {
						const auto &wd2 = st->veh->Wheel(wr);
						if (!wd2.grounded || std::fabs(wd2.slipLatPre) <= 0.05f)
							continue;
						const float32 r = wd2.slipLat / wd2.slipLatPre;
						++st->vehRatioN;
						if (r < 0.f)
							++st->vehDepasse;
						if (std::fabs(r) > st->vehRatioMax)
							st->vehRatioMax = std::fabs(r);
					}
					st->vehSteer = steer;
					st->vehThrottle = thr;
					st->vehBrake = brk;
					st->veh->SetInput(steer, thr, brk);
					st->vehWorld->Advance(dt); // la voiture avance DEDANS, au pas fixe
					// ROULEMENT DES ROUES — DERIVE de la vitesse du chassis, pas simule :
					// NkWheel ne porte AUCUN angle de roulement (il porte le braquage, la
					// compression, le contact). Une roue qui tourne au rythme de la caisse
					// n'invente rien tant qu'on le dit : elle ne patine pas a l'image.
					{
						const float32 v = st->veh->ForwardSpeed();
						for (uint32 w = 0; w < 4u && w < st->veh->WheelCount(); ++w) {
							const float32 r = st->vehWheelVisR[w] > 1e-3f ? st->vehWheelVisR[w] : st->vehPhysR;
							if (r > 1e-3f)
								st->vehSpin[w] += (v / r) * dt;
						}
					}
					if ((ctx.frame % 60u) == 0u) {
						const auto *b = st->vehWorld->GetBody(st->veh->Chassis());
						// le braquage REEL est celui des roues DIRECTRICES : l'ordre des
						// roues vient des groupes du FBX, la roue 0 n'est pas forcement
						// une roue avant.
						float32 braquageReel = 0.f;
						for (uint32 w = 0; w < st->veh->WheelCount(); ++w)
							if (std::fabs(st->veh->Wheel(w).steerAngle) > std::fabs(braquageReel))
								braquageReel = st->veh->Wheel(w).steerAngle;
						std::fprintf(stderr,
									 "[VEHICULE PROBE] frame %u t=%.2fs : pos=(%.2f, %.2f, %.2f) v=%.2f m/s roues au "
									 "sol=%d%d%d%d "
									 "consigne=(braquage %+.2f, gaz %+.2f, frein %.2f) braquage reel=%+.1f deg\n",
									 (unsigned)ctx.frame, st->vehClock, b->position.x, b->position.y, b->position.z,
									 st->veh->ForwardSpeed(), (int)st->veh->Wheel(0).grounded,
									 (int)st->veh->Wheel(1).grounded, (int)st->veh->Wheel(2).grounded,
									 (int)st->veh->Wheel(3).grounded, st->vehSteer, st->vehThrottle, st->vehBrake,
									 braquageReel * 57.29578f);
					}
					// ── LE VERDICT, a la derniere image (NK_MAXFRAMES) ────────────
					// Un chiffre porte sa configuration : on redit la cadence sous
					// laquelle il a ete pris, sinon « 0,08 m par image » ne veut rien
					// dire (a 30 images/s la camera parcourt deux fois plus par image
					// qu'a 60, pour exactement le meme mouvement).
					if (maxFramesProbe && ctx.frame + 1 == maxFramesProbe && !st->vehVerdict) {
						st->vehVerdict = true;
						if (st->vehBanc == 2u) {
							const float32 v = st->veh->ForwardSpeed();
							// ── LE BILAN DES FORCES, pas seulement la vitesse ──────────
							// Ma prediction supposait que TOUTE la force moteur passe et
							// que la trainee voit ForwardSpeed. Les deux se verifient ici
							// plutot que de laisser un ecart inexplique.
							const auto *bb = st->vehWorld->GetBody(st->veh->Chassis());
							const NkVec3f vv = bb->linearVelocity;
							const float32 vnorm = std::sqrt(vv.Dot(vv));
							float32 sumFs = 0.f;
							uint32 auSol = 0;
							for (uint32 w5 = 0; w5 < st->veh->WheelCount(); ++w5) {
								sumFs += st->veh->Wheel(w5).suspForce;
								if (st->veh->Wheel(w5).grounded)
									++auSol;
							}
							const auto &tg = st->veh->Tuning();
							const float32 aire = tg.frontalArea > 0.f ? tg.frontalArea : 4.f * 1.020f * 0.667f;
							const float32 Faero = 0.5f * tg.airDensity * tg.dragCd * aire * vnorm * vnorm;
							const float32 Froul = tg.rollingResistance * sumFs;
							const float32 Famort = 0.02f * 1200.f * vnorm;
							std::fprintf(stderr,
										 "[VEHICULE POINTE] VERDICT apres %.1f s : v = %.3f m/s (%.1f km/h), "
										 "dv/dt sur les 5 dernieres secondes = %+.5f m/s2\n"
										 "[VEHICULE POINTE] BILAN : |v| = %.3f m/s contre ForwardSpeed %.3f m/s (ecart "
										 "%+.2f %%) ; "
										 "roues au sol %u/4 ; somme Fsusp = %.1f N (poids = %.1f N)\n"
										 "[VEHICULE POINTE] FORCES a l'equilibre : trainee %.1f N + roulement %.1f N + "
										 "amortissement %.1f N = %.1f N -> force motrice REELLEMENT delivree ; "
										 "2 x engineForce = %.1f N (ecart %+.1f %%)\n",
										 st->vehClock, v, v * 3.6f, (v - st->vehVprec) / (st->vehClock - st->vehTprec),
										 vnorm, v, v > 1e-3f ? 100.f * (vnorm / v - 1.f) : 0.f, (unsigned)auSol, sumFs,
										 1200.f * 9.81f, Faero, Froul, Famort, Faero + Froul + Famort,
										 2.f * tg.engineForce,
										 tg.engineForce > 1e-3f
											 ? 100.f * ((Faero + Froul + Famort) / (2.f * tg.engineForce) - 1.f)
											 : 0.f);
							{
								const NkVec3f fw = bb->orientation.Forward();
								std::fprintf(
									stderr,
									"[VEHICULE DERIVE] VERDICT : cap final %+.4f deg, lacet final %+.6f rad/s, "
									"position (%.3f, %.3f) -> ecart lateral %.3f m pour %.3f m parcourus "
									"(%.4f %%)\n",
									std::atan2(fw.x, fw.z) * 57.29578f, bb->angularVelocity.y, bb->position.x,
									bb->position.z, bb->position.x + 4.f, bb->position.z + 3.f,
									bb->position.z > 1.f ? 100.f * (bb->position.x + 4.f) / (bb->position.z + 3.f)
														 : 0.f);
							}
							{
								const auto &cfgv = st->vehWorld->Config();
								const float32 hVeh =
									cfgv.fixedTimeStep / (float32)(cfgv.subSteps > 1 ? cfgv.subSteps : 1);
								std::fprintf(
									stderr,
									"[VEHICULE BALAYAGE] pas fixe %.5f s / %d sous-pas -> h vu par le vehicule "
									"%.5f s (%.1f Hz) ; rapport |residuel / entrant| MAX %.4f sur %u echantillons ; "
									"depassements (signe inverse) %u (%.2f %%)\n",
									cfgv.fixedTimeStep, cfgv.subSteps, hVeh, hVeh > 1e-9f ? 1.f / hVeh : 0.f,
									st->vehRatioMax, (unsigned)st->vehRatioN, (unsigned)st->vehDepasse,
									st->vehRatioN ? 100.f * (float32)st->vehDepasse / (float32)st->vehRatioN : 0.f);
							}
							std::fprintf(
								stderr,
								"[VEHICULE DECOLLAGE] VERDICT : premiere perte de contact t=%.2f s v=%.3f m/s ; "
								"contact nul t=%.2f s v=%.3f m/s ; VITESSE MAX LES QUATRE ROUES AU SOL = %.3f m/s "
								"(%.1f km/h) atteinte a t=%.2f s\n",
								st->vehPerteT, st->vehPerteV, st->vehDecolT, st->vehDecolV, st->vehVmaxSol,
								st->vehVmaxSol * 3.6f, st->vehVmaxSolT);
						}
						if (st->vehBanc == 4u && st->vehVirN) {
							const float32 n = (float32)st->vehVirN;
							const float32 om = (float32)(st->vehOmSum / (float64)st->vehVirN);
							const float32 vm = (float32)(st->vehVirVSum / (float64)st->vehVirN);
							const float32 aLat = (float32)(st->vehALatSum / (float64)st->vehVirN);
							const float32 rOm = (om > 1e-6f) ? vm / om : 0.f;
							const float32 dx = st->vehVx1 - st->vehVx0, dz = st->vehVz1 - st->vehVz0;
							const float32 rBoite = 0.25f * (dx + dz);
							const float32 delta = st->vehSteerFixe * st->veh->Tuning().maxSteerDeg / 57.29578f;
							const float32 rGeo = (std::fabs(delta) > 1e-4f) ? 3.226f / std::tan(std::fabs(delta)) : 0.f;
							const float32 aMax = st->veh->Tuning().mu * 9.81f;
							const float32 next = (float32)(st->vehNextSum / (float64)st->vehVirN) * 0.5f; // 2 roues
							const float32 nint = (float32)(st->vehNintSum / (float64)st->vehVirN) * 0.5f;
							const float32 dTheo = 1200.f * aLat * 0.735f / 1.830f;
							std::fprintf(
								stderr,
								"[VEHICULE VIRAGE] consigne : braquage %.2f (delta %.2f deg), vitesse cible %.2f m/s ; "
								"%u releves\n"
								"[VEHICULE VIRAGE] vitesse tenue %.3f m/s ; lacet moyen %.5f rad/s (max %.5f)\n"
								"[VEHICULE VIRAGE] RAYON : v/omega = %.3f m | boite = %.3f m | geometrique = %.3f m "
								"-> mesure/geometrique = %.4f (les deux estimations different de %.2f %%)\n"
								"[VEHICULE VIRAGE] ACCELERATION LATERALE %.4f m/s2 pour un plafond mu*g = %.4f m/s2 "
								"-> %.1f %% du budget ; vitesse limite sqrt(mu*g*R) = %.3f m/s\n"
								"[VEHICULE VIRAGE] CHARGES : exterieur %.1f N / interieur %.1f N -> ecart %.1f N, "
								"theorie m*a*h/voie = %.1f N (ecart %+.1f %%)\n"
								"[VEHICULE VIRAGE] GLISSEMENT RESIDUEL : avant %.5f m/s, arriere %.5f m/s -> %s\n",
								st->vehSteerFixe, delta * 57.29578f, st->vehCible, (unsigned)st->vehVirN, vm, om,
								st->vehOmMax, rOm, rBoite, rGeo, rGeo > 1e-3f ? rOm / rGeo : 0.f,
								rOm > 1e-3f ? 100.f * std::fabs(rBoite - rOm) / rOm : 0.f, aLat, aMax,
								aMax > 1e-6f ? 100.f * aLat / aMax : 0.f, std::sqrt(aMax * rOm), next, nint,
								next - nint, dTheo, dTheo > 1e-3f ? 100.f * ((next - nint) / dTheo - 1.f) : 0.f,
								(float32)(st->vehSlipAVSum / (float64)(st->vehVirN * 2u)),
								(float32)(st->vehSlipARSum / (float64)(st->vehVirN * 2u)),
								(st->vehSlipAVSum > st->vehSlipARSum * 1.2)	  ? "SOUS-VIRAGE"
								: (st->vehSlipARSum > st->vehSlipAVSum * 1.2) ? "SURVIRAGE"
																			  : "neutre");
							// LE ROULIS : la dette de Q6. Le deport du centre de masse vaut
							// h_cg * sin(roulis) ; le surcroit de transfert qu'il explique
							// vaut m*g*deport/voie. On le compare a l'ecart observe.
							const float32 roulisMoy = (float32)(st->vehRoulisSum / (float64)st->vehVirN);
							const float32 deport = 0.735f * std::sin(roulisMoy);
							const float32 dRoulis = 1200.f * 9.81f * deport / 1.830f;
							std::fprintf(
								stderr,
								"[VEHICULE VIRAGE] ROULIS : %.4f deg moyen (max %.4f) -> deport du centre de masse "
								"%.5f m -> transfert supplementaire explique %.1f N, contre %.1f N d'ecart "
								"observe (%.0f %% de l'ecart)\n",
								roulisMoy * 57.29578f, st->vehRoulisMax * 57.29578f, deport, dRoulis,
								(next - nint) - dTheo,
								std::fabs((next - nint) - dTheo) > 1e-3f ? 100.f * dRoulis / ((next - nint) - dTheo)
																		 : 0.f);
						}
						if (st->vehBanc == 3u) {
							const float32 dx = st->vehCx1 - st->vehCx0, dz = st->vehCz1 - st->vehCz0;
							std::fprintf(stderr,
										 "[VEHICULE SERRE] VERDICT : boite du cercle %.3f x %.3f m -> rayon %.3f m ; "
										 "vitesse moyenne %.3f m/s ; glissement lateral RESIDUEL moyen des roues "
										 "directrices %.5f m/s (%u releves)\n",
										 dx, dz, 0.25f * (dx + dz),
										 st->vehVN ? (float32)(st->vehVSum / (float64)st->vehVN) : 0.f,
										 st->vehSlipN ? (float32)(st->vehSlipSum / (float64)st->vehSlipN) : 0.f,
										 (unsigned)st->vehSlipN);
						}
						const float32 dtMoy = st->vehDtN ? (float32)(st->vehDtSum / (float64)st->vehDtN) : 0.f;
						const float32 jitMoy =
							st->vehCamJitN ? (float32)(st->vehCamJitSum / (float64)st->vehCamJitN) : 0.f;
						std::fprintf(
							stderr,
							"[VEHICULE VERDICT] %u images, dt moyen %.4f s (%.1f images/s), dt max %.4f s ; corps = "
							"%s\n"
							"[VEHICULE VERDICT] CADRAGE : %u/%u images CADREES = %.1f %% (rectangle central %u, tronc "
							"de "
							"vue %u, distance <= 20 m) ; pire ecart au centre %.3f ; distance min/moy/max "
							"%.1f/%.1f/%.1f m ; "
							"camera %s\n"
							"[VEHICULE VERDICT] SUIVI : deplacement de la camera entre deux images -- moyen %.4f m, "
							"max %.4f m (soit %.2f m/s au pire : c'est la VITESSE de la voiture, pas un tremblement)\n"
							"[VEHICULE VERDICT] STABILITE : variation de ce deplacement (difference SECONDE, le vrai "
							"tremblement) -- moyenne %.5f m, max %.5f m, ce max entre une image de %.4f s et la "
							"precedente "
							"de %.4f s (dt moyen %.4f s)\n",
							(unsigned)st->vehDtN, dtMoy, dtMoy > 1e-6f ? 1.f / dtMoy : 0.f, st->vehDtMax,
							st->vehModel ? "Futuristic_Car_2.1_fbx.fbx" : "CUBE + 4 SPHERES (repli)",
							(unsigned)st->vehFramesIn, (unsigned)st->vehFramesTot,
							st->vehFramesTot ? 100.f * (float32)st->vehFramesIn / (float32)st->vehFramesTot : 0.f,
							(unsigned)st->vehFramesNdc, (unsigned)st->vehFramesVu, st->vehNdcMax,
							st->vehFramesTot ? st->vehDistMin : 0.f,
							st->vehFramesTot ? (float32)(st->vehDistSum / (float64)st->vehFramesTot) : 0.f,
							st->vehDistMax, st->vehCamFollow ? "QUI SUIT" : "FIGEE (volet negatif)", jitMoy,
							st->vehCamJitMax, dtMoy > 1e-6f ? st->vehCamJitMax / dtMoy : 0.f,
							st->vehCamSecN ? (float32)(st->vehCamSecSum / (float64)st->vehCamSecN) : 0.f,
							st->vehCamSecMax, st->vehCamSecDt, st->vehCamSecDtPrec, dtMoy);
					}
				}
				// sonde TISSU : pas FIXE 1/60, cout du pas mesure, sommets renvoyes au maillage
				if (st->cloth && st->clothMesh.IsValid()) {
					const float32 fdt = 1.f / 60.f;
					NkChrono chrono;
					st->cloth->Step(fdt, st->clothTime);
					const float64 ms = chrono.Elapsed().milliseconds;
					st->clothTime += fdt;
					st->clothMsSum += ms;
					++st->clothMsN;
					st->clothBuildsSum += st->cloth->Stats().selfBuilds;
					st->cloth->ComputeNormals(st->clothNormals);
					const NkVec3f *X = st->cloth->Positions();
					const NkVec3f *N = st->clothNormals.Data();
					const uint32 cn = st->cloth->ParticleCount();
					renderer::NkVertex3D *V = st->clothVerts.Data();
					for (uint32 i = 0; i < cn; ++i) {
						V[i].pos = X[i];
						V[i].normal = N[i];
					}
					if (auto *ms3 = ctx.renderer->GetMeshSystem())
						ms3->UpdateVertices(st->clothMesh, V, cn);
					if ((ctx.frame % 60u) == 0u) {
						const auto &cs = st->cloth->Stats();
						std::fprintf(stderr,
									 "[TISSU PROBE] image %u t=%.2f s : %u particules, pas %.2f ms (moyenne %.2f ms "
									 "sur %u images), etirement max %.2f %%, penetration %.3f mm, contacts %u, "
									 "auto-contacts %u (paires %u, listes %.2f/image en moyenne, k=%.2f), dmin %.1f "
									 "mm, vmax %.2f m/s, sous-pas %u x %u\n",
									 (unsigned)ctx.frame, st->clothTime, cs.particles, (float32)ms,
									 (float32)(st->clothMsSum / (float64)st->clothMsN), st->clothMsN,
									 100.f * cs.maxStretch, 1000.f * cs.maxPenetration, cs.contacts, cs.selfContacts,
									 cs.selfPairs, (float32)st->clothBuildsSum / (float32)st->clothMsN,
									 st->cloth->params.selfMarginK, 1000.f * cs.minSelfDistance, cs.maxSpeed,
									 cs.substeps, cs.iterations);
						const auto &pf = st->cloth->Profile();
						std::fprintf(
							stderr,
							"[TISSU PROFIL] total %.2f ms = prediction %.2f | structurelles %.2f | cisaillement %.2f | "
							"flexion %.2f | colliders %.2f | auto : listes %.2f + resolution %.2f | vitesses %.2f | "
							"mesure %.2f (flexion %.3g m/N, paires par iteration=%d)\n",
							pf.total, pf.predict, pf.structural, pf.shear, pf.bend, pf.colliders, pf.selfBuild,
							pf.selfSolve, pf.velocities, pf.measure, st->cloth->params.bendCompliance,
							(int)st->cloth->params.selfEveryIteration);
						st->clothMsSum = 0.0;
						st->clothMsN = 0;
						st->clothBuildsSum = 0;
					}
				}
				// sonde MANNEQUIN : pas FIXE 1/60, squelette -> peau -> capsules -> vetements, mesures
				if (st->mannequin)
					Demo3DMannequinUpdate(st->mannequin, ctx.renderer->GetMeshSystem(), ctx.frame);
				// sonde SPH : pas FIXE 1/60 (reproductible), verdicts chiffres a la derniere image
				if (st->sphSolver)
					if (NkVFXSystem *vfx = ctx.renderer->GetVFX()) {
						const float32 fdt = 1.f / 60.f;
						if (!kProbe)
							vfx->Update(fdt, camData);
						st->sphTime += fdt;
						const NkSPHStats &ss = st->sphSolver->Stats();
						if (ss.densityMean != ss.densityMean || ss.maxSpeed != ss.maxSpeed)
							st->sphNaN = true;
						if (ss.maxSpeed > st->sphVmaxAll)
							st->sphVmaxAll = ss.maxSpeed;
						if (st->sphTime > 2.f) {
							st->sphRhoSum += ss.densityMean;
							++st->sphRhoN;
						}
						const float32 rho0 = st->sphSolver->params.restDensity;
						if ((ctx.frame % 30u) == 0u ||
							ctx.frame < 8u) // les premieres images une a une : c'est la qu'un demarrage a chaud se juge
							std::fprintf(stderr,
										 "[SPH PROBE] frame %u t=%.2fs : vivantes %u  rho/rho0 moy %.3f (min %.3f max "
										 "%.3f)  vmax %.2f m/s  bornees %u  sous-pas %u (visq %u)  front x=%.3f  "
										 "y[%.3f..%.3f]  sol rho/rho0 %.3f  fantomes %u  agglutinees %u  iter dens "
										 "%.1f / div %.1f  resid dens %.3f %% / div %.3f %%  bornes-iter %u  chaud %u "
										 "(resid brut avant %.2f %% apres %.2f %%, min %.3f)  sync %u  %.2f ms\n",
										 (unsigned)ctx.frame, st->sphTime, ss.alive, ss.densityMean / rho0,
										 ss.densityMin / rho0, ss.densityMax / rho0, ss.maxSpeed, ss.speedClamped,
										 ss.subSteps, ss.subStepsViscous, ss.maxX, ss.minY, ss.maxY,
										 ss.densityFloorMean / rho0, ss.boundary, ss.clumped, ss.iterDensity,
										 ss.iterDivergence, ss.residualDensity * 100.f, ss.residualDivergence * 100.f,
										 ss.iterCapHits, ss.warmStarts, ss.warmResidualBefore * 100.f,
										 ss.warmResidualAfter * 100.f, ss.warmMinRatio, ss.syncs, ss.ms);
						// PROFIL GPU PAR PASSE (NK_SPH_PROFILE=1) : ms GPU par sorte de noyau, attente CPU des
						// relectures a part.
						if (ss.gpuProfile && (ctx.frame % 30u) == 0u) {
							static const char *kPass[16] = {"naiss",   "count", "fill",	  "scatter", "dens",  "kappa",
															"correct", "chaud", "memo",	  "nonp",	 "apply", "reduce",
															"integ",   "stats", "voisin", "?"};
							float32 tot = 0.f;
							std::fprintf(stderr, "[SPH PROFIL] frame %u :", (unsigned)ctx.frame);
							for (uint32 k = 0; k < 15u; ++k) {
								if (ss.gpuPassN[k] == 0)
									continue;
								tot += ss.gpuPassMs[k];
								std::fprintf(stderr, " %s %.2f (%u)", kPass[k], ss.gpuPassMs[k], ss.gpuPassN[k]);
							}
							std::fprintf(
								stderr,
								" | GPU total %.2f ms | attente CPU des relectures %.2f ms | image CPU %.2f ms\n", tot,
								ss.cpuWaitMs, ss.ms);
						}
						// RUPTURE DE BARRAGE -- critere adimensionnel de Martin & Moyce (1952), Part IV,
						// Phil. Trans. R. Soc. A 244(882) 312-324. Table telle que reproduite dans Lethe
						// (chaos-polymtl/lethe, examples/multiphysics/dam-break/dam-break-2d.py, colonne
						// 3,5 x 7 soit n^2 = hauteur/largeur = 2) : Z = x/a en fonction de T = t sqrt(2 g / a).
						// Martin & Moyce adimensionnent par T = t sqrt(n^2 g / a) ; pour NOTRE colonne carree
						// (n^2 = 1) cela donne T = t sqrt(g / a). La table n^2 = 1 n'a pas ete trouvee en
						// source ouverte (Cebron & Sigrist, arXiv:1002.3213, fig. 4, ne donne qu'une courbe) :
						// on applique la table n^2 = 2 sous l'adimensionnement de M&M, et on le DIT.
						// Lethe ajoute +0,175 a T de sa simulation (retard de la vanne dans l'experience) :
						// les deux lectures (sans et avec ce decalage) sont imprimees.
						// Le front mesure est le front DENSE (rho >= 0,5 rho0), pas l'eclat isole devant.
						// Ritter (2 sqrt(g h0) t, vitesse asymptotique, lit sec) etait un faux critere.
						if (st->sphScene == 0) {
							static const float32 kT[14] = {0.f,	  0.41f, 0.84f, 1.19f, 1.43f, 1.63f, 1.82f,
														   1.97f, 2.2f,	 2.32f, 2.5f,  2.64f, 2.82f, 2.96f};
							static const float32 kZ[14] = {1.f,	  1.11f, 1.23f, 1.44f, 1.67f, 1.89f, 2.11f,
														   2.33f, 2.56f, 2.78f, 3.f,   3.22f, 3.44f, 3.67f};
							// CIBLE SPH 2D (Cébron & Sigrist, arXiv:1002.3213, fig. 4, colonne CARRÉE, T = t sqrt(g/H))
							// : courbe « Numerical [9] » (Colagrossi & Landrini 2003) / SPHYSICS2, LUE À L'ŒIL sur la
							// figure (± 0,05 sur Z) -- pas une table : le dire. C'est la cible à 15 % pour un SPH de
							// même famille.
							static const float32 kTc[6] = {0.f, 0.5f, 1.0f, 1.5f, 2.0f, 2.3f};
							static const float32 kZc[6] = {1.f, 1.15f, 1.55f, 2.2f, 2.95f, 3.5f};
							auto zCebron = [&](float32 Tq) -> float32 {
								if (Tq < 0.f || Tq > kTc[5])
									return -1.f;
								for (int q = 1; q < 6; ++q)
									if (Tq <= kTc[q])
										return kZc[q - 1] +
											   (kZc[q] - kZc[q - 1]) * (Tq - kTc[q - 1]) / (kTc[q] - kTc[q - 1]);
								return kZc[5];
							};
							auto zTable = [&](float32 Tq) -> float32 { // interpolation lineaire, -1 hors table
								if (Tq < 0.f || Tq > kT[13])
									return -1.f;
								for (int q = 1; q < 14; ++q)
									if (Tq <= kT[q])
										return kZ[q - 1] + (kZ[q] - kZ[q - 1]) * (Tq - kT[q - 1]) / (kT[q] - kT[q - 1]);
								return kZ[13];
							};
							const float32 n2 = st->sphN2;	  // hauteur / largeur de la colonne (1 = scene carree ; 2 =
															  // geometrie de la table)
							const float32 a = st->sphH0 / n2; // largeur de la colonne
							const float32 Tad = st->sphTime * sqrtf(n2 * 9.8f / a);
							const float32 Zmes = 1.f + (ss.frontDenseX - st->sphX0) / a;
							const float32 Zexp = zTable(Tad), ZexpD = zTable(Tad + 0.175f);
							const bool wall =
								ss.frontDenseX >= st->sphSolver->params.boundsMax.x - 0.5f * st->sphSolver->params.h;
							if ((ctx.frame % 3u) == 0u && Zexp > 0.f && !wall && !st->sphMMDone) {
								const float32 Zc = (n2 == 1.f)
													   ? zCebron(Tad)
													   : -1.f; // n^2 = 1 seulement : T = t sqrt(g/a), comme la figure
								const float32 ec =
									Zc > 0.f ? fabsf((Zmes - 1.f) - (Zc - 1.f)) / (Zc - 1.f > 1e-3f ? Zc - 1.f : 1e-3f)
											 : -1.f;
								const float32 e0 =
									fabsf((Zmes - 1.f) - (Zexp - 1.f)) / (Zexp - 1.f > 1e-3f ? Zexp - 1.f : 1e-3f);
								const float32 e1 =
									ZexpD > 0.f ? fabsf((Zmes - 1.f) - (ZexpD - 1.f)) / (ZexpD - 1.f) : -1.f;
								std::fprintf(stderr,
											 "[SPH TEMOIN] dam break M&M t=%.3fs T=%.2f : Z mesure %.3f (front dense "
											 "%.3f m, eclat %.3f m) | table Z=%.3f ecart %.0f %% | avec +0,175 : "
											 "Z=%.3f ecart %.0f %% | Cebron 2D Z=%.3f ecart %.0f %%\n",
											 st->sphTime, Tad, Zmes, ss.frontDenseX - st->sphX0, ss.maxX - st->sphX0,
											 Zexp, e0 * 100.f, ZexpD, e1 * 100.f, Zc, ec * 100.f);
								if (Tad >= 0.6f) { // en dessous, (Zexp - 1) est trop petit pour qu'un ecart relatif ait
												   // un sens
									st->sphMMSum += e0;
									st->sphMMSumD += (e1 >= 0.f ? e1 : e0);
									++st->sphMMN;
									if (ec >= 0.f) {
										st->sphCSum += ec;
										if (ec > st->sphCMax)
											st->sphCMax = ec;
									}
									if (e0 > st->sphMMMax)
										st->sphMMMax = e0;
								}
							}
							if ((wall || Zexp < 0.f) && !st->sphMMDone && st->sphMMN > 0) {
								st->sphMMDone = true;
								const float32 moy = st->sphMMSum / (float32)st->sphMMN,
											  moyD = st->sphMMSumD / (float32)st->sphMMN;
								std::fprintf(
									stderr,
									"[SPH TEMOIN] dam break M&M (n2=%g%s), verdict sur %u points (T >= 0,6, jusqu'au "
									"mur) : ecart moyen %.0f %% (max %.0f %%) ; avec +0,175 : %.0f %% -> %s\n",
									n2,
									n2 == 2.f ? ", la geometrie de la table"
											  : ", table n2=2 appliquee sous l'adimensionnement de M&M",
									st->sphMMN, moy * 100.f, st->sphMMMax * 100.f, moyD * 100.f,
									(moy <= 0.30f || moyD <= 0.30f)
										? "OK (+-30 %, experience 3D avec frottement : tolerance dite)"
										: "ECHEC (>30 %)"); // 30 % (lot du 04/09) : M&M est une EXPERIENCE 3D avec
															// frottement ; la comparaison n'est legitime que sur sa
															// geometrie (NK_SPH_N2=2, mesure : 9 % brut)
								const float32 moyC = st->sphCSum / (float32)st->sphMMN;
								if (n2 == 1.f)
									std::fprintf(stderr,
												 "[SPH TEMOIN] dam break Cebron 2D (cible SPH, lue fig. 4) : ecart "
												 "moyen %.0f %% (max %.0f %%) sur Z-1 -> %s\n",
												 moyC * 100.f, st->sphCMax * 100.f,
												 moyC <= 0.15f ? "OK (+-15 %)" : "ECHEC (>15 %)");
								else
									std::fprintf(stderr,
												 "[SPH TEMOIN] dam break Cebron 2D : non compare (la figure est une "
												 "colonne carree, n2=%g ici)\n",
												 n2);
							}
						}
						if (maxFramesProbe && ctx.frame + 1 == maxFramesProbe) {
							const float32 rhoMoy = st->sphRhoN ? st->sphRhoSum / (float32)st->sphRhoN : 0.f;
							const bool okN = ss.alive == st->sphCount;
							const bool okRho = fabsf(rhoMoy / rho0 - 1.f) <= 0.05f;
							const bool okStab = !st->sphNaN && st->sphVmaxAll < st->sphSolver->params.maxSpeed;
							std::fprintf(stderr, "[SPH TEMOIN] conservation : vivantes %u / %u, masse %.4f kg -> %s\n",
										 ss.alive, st->sphCount, ss.alive * st->sphSolver->params.Mass(),
										 okN ? "OK" : "ECHEC");
							if (st->sphScene == 1) {
								std::fprintf(
									stderr,
									"[SPH TEMOIN] repos : rho/rho0 moyen apres 2 s = %.3f (surface y=%.3f) -> %s\n",
									rhoMoy / rho0, ss.maxY, okRho ? "OK (+-5 %)" : "ECHEC (hors +-5 %)");
								const bool okSol = fabsf(ss.densityFloorMean / rho0 - 1.f) <= 0.05f;
								std::fprintf(stderr, "[SPH TEMOIN] repos, couche du sol : rho/rho0 = %.3f -> %s\n",
											 ss.densityFloorMean / rho0, okSol ? "OK (+-5 %)" : "ECHEC (hors +-5 %)");
								std::fprintf(stderr, "[SPH TEMOIN] repos calme : vmax a la fin = %.3f m/s -> %s\n",
											 ss.maxSpeed, ss.maxSpeed < 0.1f ? "OK (< 0,1)" : "ECHEC (>= 0,1)");
							}
							std::fprintf(
								stderr,
								"[SPH TEMOIN] stabilite : %.2f s simulees, vmax global %.2f m/s, NaN=%d -> %s\n",
								st->sphTime, st->sphVmaxAll, (int)st->sphNaN, okStab ? "OK" : "ECHEC");
						}
					}
				if (kProbe)
					if (NkVFXSystem *vfx = ctx.renderer->GetVFX()) {
						// NK_FIXED_DT=1 : pas fixe 1/60 s (2026-09-05) -- deux cibles CPU/GPU comparees au MEME instant
						// physique ; au dt reel, deux courses ne sont jamais a la meme image (mesure : 225 contre 144
						// i/s).
						static const bool kFixedDt = [] {
							const char *e = std::getenv("NK_FIXED_DT");
							return e && e[0] == '1';
						}();
						vfx->Update(kFixedDt ? (1.f / 60.f) : dt, camData);
						// sonde VFX : compte -- toutes les 30 images
						if ((ctx.frame % 30u) == 0u)
							std::fprintf(stderr,
										 "[VFX PROBE] frame %u : dt=%g total particules vivantes=%u  "
										 "cam=(%g,%g,%g)->(%g,%g,%g)\n",
										 (unsigned)ctx.frame, dt, (unsigned)vfx->GetActiveParticleCount(),
										 camData.position.x, camData.position.y, camData.position.z, camData.target.x,
										 camData.target.y, camData.target.z);
						if ((ctx.frame % 30u) == 0u)
							std::fprintf(stderr, "[VFX PROBE] frame %u : GPU %s ms  CPU %.3f ms  (chrono GPU %s)\n",
										 (unsigned)ctx.frame,
										 ctx.renderer->GetStats().gpuTimeValid
											 ? NkFormatMs(ctx.renderer->GetStats().gpuTimeMs)
											 : "--",
										 ctx.renderer->GetStats().cpuTimeMs,
										 ctx.renderer->GetStats().gpuTimeValid ? "mesure" : "ABSENT");
						if ((ctx.frame % 30u) == 0u) {
							const NkVFXSystem::NkVFXProfile &pr = vfx->Profile();
							const NkRendererStats &st = ctx.renderer->GetStats();
							std::fprintf(
								stderr,
								"[VFX PROFILE] frame %u : CPU naissance %.3f  integration %.3f  sommets %.3f  envoi "
								"%.3f (%u Ko)  commandes %.3f ms | GPU passe VFX %s ms | vivantes %u, nees %u\n",
								(unsigned)ctx.frame, pr.spawnMs, pr.simMs, pr.buildMs, pr.uploadMs,
								pr.uploadBytes / 1024u, pr.drawMs, st.gpuVfxValid ? NkFormatMs(st.gpuVfxMs) : "--",
								pr.alive, pr.spawned);
						}
					}
			}

			const float32 wheelRaw = (float32)st->wheelAccum;
			st->wheelAccum = 0.0;

			// ══════════════════════════════════════════════════════════════════════════
			// ║  VERROU SOURIS DES OPERATIONS MODALES — POINT DE GARDE UNIQUE          ║
			// ══════════════════════════════════════════════════════════════════════════
			// Demande de l'auteur, comportement BLENDER : « quand une commande est donnee,
			// la souris n'a plus le meme effet tant que ce n'est pas valide ». Tant qu'un
			// operateur modal tourne, la souris lui est EXCLUSIVE.
			// PRINCIPE (un seul endroit, surtout pas un cas par cas) : on NEUTRALISE ICI les
			// canaux d'entree souris partages, et on met les valeurs BRUTES de cote pour le
			// seul consommateur autorise (le bloc modal). Tous les consommateurs en aval
			// (camera editeur/simu, gizmo objet, gizmo d'edition, outils de selection
			// rectangle/lasso/cercle, curseur 3D, couteau) lisent frameMDX/frameMDY/wheel
			// et deviennent donc INERTES sans qu'aucun d'eux n'ait a connaitre le mode modal.
			// Les CLICS, eux, sont consommes en fin de bloc modal (clickNow/gin.leftPressed/
			// gin.leftDown remis a false) — le seul chemin par lequel un clic peut atteindre
			// la selection ou une poignee de gizmo.
			// A la sortie (confirmation OU annulation), modalOp repasse a 0 : rien n'est
			// memorise, tout redevient strictement normal des la frame suivante.
			const bool modalLock = (st->modalOp != 0);
			const float32 modalMDX = frameMDX; // deltas BRUTS : reserves a l'op modale
			const float32 modalMDY = frameMDY;
			const float32 modalWheelRaw = wheelRaw;
			if (modalLock) {
				frameMDX = 0.f; // -> aucune orbite / pan / regard, aucun drag de gizmo
				frameMDY = 0.f;
				st->cursorPlacePending = false; // Shift+clic droit ne replace pas le curseur 3D
				st->knifeArmed = false;			// le couteau ne peut pas s'armer pendant l'op
				st->knifeHasP0 = false;
				if (st->selTool != 0 || st->selDragging) { // aucun outil de selection par zone
					st->selTool = 0;
					st->selDragging = false;
					st->selLasso.Clear();
				}
				if (!st->editMode)
					st->modalOp = 0; // filet de securite : plus d'edition -> plus d'op modale
			}
			// La molette : ZOOM camera en temps normal, parametre ENTIER de l'op quand une op
			// modale tourne (et RAYON du cercle en outil de selection cercle).
			const float32 wheel = modalLock ? 0.f : wheelRaw;
			// La molette alimente le RAYON du cercle de selection dans LES DEUX modes :
			// l'outil cercle existe desormais aussi en mode objet, et sans cette ligne son
			// rayon y serait fige (la molette repartirait au zoom camera).
			st->lastWheel = ((st->selTool == 3) || (st->editMode && modalLock)) ? modalWheelRaw : 0.f;
			if (!fixcam) {
				// FIX drift caméra : delta RECALCULÉ par frame (frameMDX/MDY = pos courante -
				// pos précédente, = 0 sans mouvement), et NON NkInput.MouseDelta*() qui reste
				// FIGÉ à sa dernière valeur non nulle quand la souris s'arrête -> sinon
				// clic-milieu/droit maintenu SANS bouger faisait dériver orbit/pan/look.
				// (Même correctif que les 2 gizmos, cf. gin.mouseDX = frameMDX plus bas.)
				const float32 mdx = frameMDX;
				const float32 mdy = frameMDY;
				const bool shift = NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift);
				if (st->useSimCam) {
					if (NkInput.IsMouseDown(NkMouseButton::NK_MouseButton_Right))
						st->simCam.Look(mdx, -mdy);
					const float32 spd = (shift ? 12.f : 4.f) * dt;
					float32 fwd = 0.f, rgt = 0.f, up = 0.f;
					if (NkInput.IsKeyDown(NkKey::NK_Key_W) || NkInput.IsKeyDown(NkKey::NK_Key_Up))
						fwd += spd;
					if (NkInput.IsKeyDown(NkKey::NK_Key_S) || NkInput.IsKeyDown(NkKey::NK_Key_Down))
						fwd -= spd;
					if (NkInput.IsKeyDown(NkKey::NK_Key_D) || NkInput.IsKeyDown(NkKey::NK_Key_Right))
						rgt += spd;
					if (NkInput.IsKeyDown(NkKey::NK_Key_A) || NkInput.IsKeyDown(NkKey::NK_Key_Left))
						rgt -= spd;
					if (NkInput.IsKeyDown(NkKey::NK_Key_E))
						up += spd;
					if (NkInput.IsKeyDown(NkKey::NK_Key_Q))
						up -= spd;
					st->simCam.Move(fwd, rgt, up);
					if (wheel != 0.f)
						st->simCam.Move(wheel * 0.6f, 0.f, 0.f); // molette = avancer
					st->simCam.Apply(cam);
				} else {
					const bool ctrl =
						NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
					// FIX 2 : pivot d'orbite = CENTROÏDE de la sélection (façon Blender
					// « orbit around selection »). Le centroïde vient du gizmo actif (objet
					// hors édit mode, vertices en édit mode) — barycentre calculé au dernier
					// Update() (GetPivot()). Sans sélection -> pivot inchangé (cible courante).
					bool haveSelPivot = false;
					NkVec3f selPivot = {0.f, 0.f, 0.f};
					if (st->editMode) {
						if (st->editGizmo.HasSelection()) {
							selPivot = st->editGizmo.GetPivot();
							haveSelPivot = true;
						}
					} else if (st->gizmo.HasSelection()) {
						selPivot = st->gizmo.GetPivot();
						haveSelPivot = true;
					}
					if (NkInput.IsMouseDown(NkMouseButton::NK_MouseButton_Middle)) {
						if (shift)
							st->editorCam.Pan(-mdx, -mdy); // "grab" façon Blender : on tire la scène (axes inversés)
						else {
							if (mdx != 0.f || mdy != 0.f)
								st->orthoView = false; // orbite libre -> perspective (Blender)
							// Orbite RIGIDE autour du centroïde de la sélection (position ET
							// cible tournent ENSEMBLE) : aucun re-visée du pivot -> AUCUN saut
							// au premier orbit. Sans sélection : orbite normale autour de la
							// cible courante. Le pan (ci-dessus) reste intact (jamais re-pivoté).
							if (haveSelPivot)
								st->editorCam.OrbitAroundPivot(selPivot, mdx, mdy);
							else
								st->editorCam.Rotate(mdx, mdy);
						}
					}
					// Molette façon Blender : seule = ZOOM ; Shift+molette = PAN VERTICAL ;
					// Ctrl+molette = PAN HORIZONTAL. (mdx/mdy pixels ~10-20 ; une crantée de
					// molette ~1 -> multiplier pour un pan comparable.)
					// (En mode CERCLE de sélection, la molette est réservée au rayon ; pendant
					// une op MODALE, `wheel` vaut deja 0 — cf. le verrou souris unique.)
					if (wheel != 0.f && st->selTool != 3) { // l'outil CERCLE capte la molette (rayon)
						const float32 step = wheel * 22.f;
						if (shift)
							st->editorCam.Pan(0.f, step); // vertical
						else if (ctrl)
							st->editorCam.Pan(step, 0.f); // horizontal
						else
							st->editorCam.Zoom(wheel); // zoom
					}
					// Nav éditeur façon Blender = souris uniquement (molette milieu / Shift+milieu /
					// molette). Pas de WASD ici -> G/R/S/A restent libres pour le gizmo/sélection.
					st->editorCam.Apply(cam);
					// Projection ORTHO en vue axiale (façon Blender) : orthoSize dérivé de la
					// distance pour un cadrage comparable à la perspective (demi-hauteur ≈ d·tan(fov/2)).
					if (st->orthoView) {
						const float32 dist = (cam.GetPosition() - cam.GetTarget()).Len();
						cam.SetOrtho(true, dist * 0.55f);
						// Option : afficher la grille en vue axiale ortho (façon Blender).
						r3d->SetInfiniteGridEnabled(st->viewGridInOrtho);
					} else {
						cam.SetOrtho(false);
					}
				}
			} else {
				st->editorCam.Apply(cam); // NK_FIX_CAM : pose figée déterministe
			}

			// ── LA CAMERA QUI SUIT LA VOITURE (2026-09-13) ────────────────────────
			// Elle ecrase la camera d'edition tant qu'on CONDUIT (H bascule). Elle est
			// derriere la voiture, sur l'horizontale : le lacet du chassis est pris a
			// PLAT (composante Y retiree) -- sinon chaque tangage de suspension ferait
			// piquer la camera, et c'est precisement le tremblement qu'on veut eviter.
			// Le lissage est INDEPENDANT DE LA CADENCE : alpha = 1 - exp(-k*dt). Ecrit
			// en alpha constant, la camera tremblerait a 30 images/s et pas a 120 --
			// et le chiffre de stabilite ne voudrait plus rien dire.
			if (st->veh && st->vehWorld && st->vehDrive) {
				const auto *b = st->vehWorld->GetBody(st->veh->Chassis());
				if (b) {
					const NkVec3f f = b->orientation.Forward();
					NkVec3f plat = {f.x, 0.f, f.z};
					const float32 lp = std::sqrt(plat.Dot(plat));
					plat = (lp > 1e-4f) ? plat * (1.f / lp) : NkVec3f{0.f, 0.f, 1.f};
					const float32 kRecul = 9.f, kHauteur = 3.4f, kVisee = 4.f, kViseeH = 1.2f;
					const NkVec3f veutP = b->position - plat * kRecul + NkVec3f{0.f, kHauteur, 0.f};
					const NkVec3f veutT = b->position + plat * kVisee + NkVec3f{0.f, kViseeH, 0.f};
					if (!st->vehCamInit) {
						st->vehCamPos = veutP;
						st->vehCamTgt = veutT;
						st->vehCamPrev = veutP;
						st->vehCamInit = true;
					} else if (st->vehCamFollow) {
						const float32 aP = 1.f - std::exp(-6.f * dt); // position : souple
						const float32 aT =
							1.f - std::exp(-12.f * dt); // visee : plus vive, sinon on perd la voiture en virage
						st->vehCamPos = st->vehCamPos + (veutP - st->vehCamPos) * aP;
						st->vehCamTgt = st->vehCamTgt + (veutT - st->vehCamTgt) * aT;
					}
					cam.SetPosition(st->vehCamPos);
					cam.SetTarget(st->vehCamTgt);
					st->vehCamRight = cam.GetRight(); // l'axe droit de l'IMAGE
					cam.SetOrtho(false);
					// ── LES DEUX CHIFFRES DE v2, releves ICI (la camera est definitive) ──
					// 1) la voiture reste-t-elle dans le rectangle central de l'image ?
					//    (projection du chassis par le viewProj de CETTE image)
					// 2) la camera tremble-t-elle ? (deplacement entre deux images)
					const NkMat4f vp = cam.GetViewProj();
					const NkVec3f ndc = vp.TransformPoint(b->position);
					const float32 ax = std::fabs(ndc.x), ay = std::fabs(ndc.y);
					const float32 pire = ax > ay ? ax : ay;
					const NkVec3f versCam = b->position - st->vehCamPos;
					const float32 dist = std::sqrt(versCam.Dot(versCam));
					const bool dansRect = (pire <= 0.5f);
					const bool vue = cam.IsSphereVisible(b->position, 2.5f); // rayon englobant de la voiture
					const bool cadree = dansRect && vue && dist <= 20.f;
					++st->vehFramesTot;
					if (dansRect)
						++st->vehFramesNdc;
					if (vue)
						++st->vehFramesVu;
					if (cadree)
						++st->vehFramesIn;
					if (pire > st->vehNdcMax)
						st->vehNdcMax = pire;
					st->vehDistSum += (float64)dist;
					if (dist < st->vehDistMin)
						st->vehDistMin = dist;
					if (dist > st->vehDistMax)
						st->vehDistMax = dist;
					const NkVec3f dcam = st->vehCamPos - st->vehCamPrev;
					const float32 jit = std::sqrt(dcam.Dot(dcam));
					if (st->vehFramesTot > 1u) {
						st->vehCamJitSum += (float64)jit;
						++st->vehCamJitN;
						if (jit > st->vehCamJitMax)
							st->vehCamJitMax = jit;
						if (st->vehFramesTot > 2u) {
							const NkVec3f sec = dcam - st->vehCamDeltaPrev;
							const float32 ls = std::sqrt(sec.Dot(sec));
							st->vehCamSecSum += (float64)ls;
							++st->vehCamSecN;
							if (ls > st->vehCamSecMax) {
								st->vehCamSecMax = ls;
								st->vehCamSecDt = dt;
								st->vehCamSecDtPrec = st->vehDtPrec;
							}
						}
						st->vehCamDeltaPrev = dcam;
					}
					st->vehCamPrev = st->vehCamPos;
					st->vehDtPrec = dt;
					if (st->vehScenario && (ctx.frame % 120u) == 0u)
						std::fprintf(stderr,
									 "[VEHICULE CAMERA] frame %u t=%.2fs %s : voiture a (%.3f, %.3f) en NDC, a %.1f m "
									 "-> %s ; %u/%u images cadrees\n",
									 (unsigned)ctx.frame, st->vehClock,
									 st->vehCamFollow ? "SUIT" : "FIGEE (volet negatif)", ndc.x, ndc.y, dist,
									 cadree ? "CADREE" : (vue ? "hors cadre" : "HORS DU TRONC DE VUE"),
									 (unsigned)st->vehFramesIn, (unsigned)st->vehFramesTot);
				}
			}

			// ── Lights ───────────────────────────────────────────────────────────
			NkSceneContext sctx;
			sctx.camera = cam;
			sctx.time = ctx.totalTime;

			// ── INITIALISATION UNIQUE DES LUMIERES ──────────────────────────────
			// Auparavant ces 4 descripteurs etaient reecrits a CHAQUE frame : la scene
			// etait donc figee par construction, et aucune manipulation n'aurait pu
			// survivre. On ne les ecrit plus qu'une fois ; ensuite l'etat fait foi.
			if (!st->lightsInit) {
				st->lightsInit = true;

				// [0] Soleil directionnel
				NkLightDesc &sun = st->lights[0];
				sun = NkLightDesc{};
				sun.type = NkLightType::NK_LightType_Directional;
				sun.direction = {-0.4f, -1.f, -0.3f};
				sun.color = {1.f, 0.95f, 0.85f};
				sun.intensity = 3.f;
				sun.castShadow = true;
				sun.shadowStatic = true; // NkVSM v1 cache : le soleil ne bouge pas

				// [1] Ponctuelle rouge — cube cookie « lantern » (E.6b). Boostee
				// (intensite 12, portee 10) pour que le motif en X reste lisible face
				// au soleil et au spot. Legerement haute pour ne pas etre dans le sol.
				NkLightDesc &redLight = st->lights[1];
				redLight = NkLightDesc{};
				redLight.type = NkLightType::NK_LightType_Point;
				redLight.position = {3.f, 2.5f, 0.f};
				redLight.color = {1.f, 0.2f, 0.1f};
				redLight.intensity = 12.f;
				redLight.range = 10.f;
				redLight.cookieIdx = 0;
				redLight.castShadow = true;
				redLight.shadowStatic = true;

				// [2] Fill bleue
				NkLightDesc &blue = st->lights[2];
				blue = NkLightDesc{};
				blue.type = NkLightType::NK_LightType_Point;
				blue.position = {-2.f, 1.f, 1.f};
				blue.color = {0.2f, 0.5f, 1.f};
				blue.intensity = 2.5f;
				blue.range = 8.f;
				blue.castShadow = true;
				blue.shadowStatic = true;

				// [3] Spot avec cookie procedural « barreaux » projete au sol.
				NkLightDesc &spot = st->lights[3];
				spot = NkLightDesc{};
				spot.type = NkLightType::NK_LightType_Spot;
				spot.position = {3.f, 4.f, 0.f};
				spot.direction = (NkVec3f{0.f, 0.f, 0.f} - spot.position).Normalized();
				spot.color = {1.f, 0.95f, 0.85f};
				spot.intensity = 8.f;
				spot.range = 10.f;
				spot.innerAngle = 18.f;
				spot.outerAngle = 28.f;
				spot.cookieIdx = 0;
				spot.castShadow = true;
			}

			// ANIMATION DU SPOT — desormais OPTIONNELLE et pilotee par une phase
			// PROPRE, pas par ctx.totalTime. Deux raisons : (1) des que l'utilisateur
			// deplacera le spot il faudra couper l'animation sans figer le temps
			// global ; (2) lire l'horloge globale rendait la scene non reproductible
			// entre deux captures, ce qui fausse toute comparaison avant/apres.
			// NK_LIGHT_ANIM=0 fige l'animation (captures deterministes).
			{
				static int32 sAnimEnv = -1;
				if (sAnimEnv == -1) {
					const char *v = getenv("NK_LIGHT_ANIM");
					sAnimEnv = (v && v[0] == '0') ? 0 : 1;
				}
				if (sAnimEnv && st->spotAnimated && !fixcam) {
					st->spotAngle += dt * 0.3f;
					NkLightDesc &spot = st->lights[3];
					spot.position = {3.f * cosf(st->spotAngle), 4.f, 3.f * sinf(st->spotAngle)};
					spot.direction = (NkVec3f{0.f, 0.f, 0.f} - spot.position).Normalized();
				}
			}

			// Soumission : la source de verite est l'ETAT, compose avec le gizmo.
			// Passer `lights[li]` directement rendrait la manipulation invisible dans
			// l'image — le widget bougerait, l'eclairage non.
			for (int32 li = 0; li < Demo3DState::kNumLights; li++)
				sctx.lights.PushBack(Demo3D_LightEffective(st, li));

			sctx.ambientIntensity = 0.15f;

			// ── WIDGETS DES LUMIERES ────────────────────────────────────────────
			// Une lumiere eclaire mais ne se voit pas : sans marqueur elle n'est ni
			// cliquable ni manipulable. On memorise les descripteurs soumis pour les
			// dessiner en surcouche apres le rendu (le widget doit passer PAR-DESSUS
			// la scene, sinon il disparait dans la geometrie).
			st->frameLights.Clear();
			for (uint32 li = 0; li < (uint32)sctx.lights.Size(); li++)
				st->frameLights.PushBack(sctx.lights[li]);

			// ── NK_GI_TEST : GI à un rebond, avec mur ROUGE MOBILE ───────────────
			// Cette scène contient déjà une lumière rouge : elle rendrait le test
			// ambigu (le rouge observé viendrait-il du rebond ou d'elle ?). On la
			// retire donc sous l'override, pour qu'AUCUNE source rouge n'existe et
			// que toute teinte rouge ne puisse venir que du rebond sur le mur.
			if (st->giTest) {
				for (uint32 li = 0; li < (uint32)sctx.lights.Size();) {
					const NkVec3f &c = sctx.lights[li].color;
					if (c.x > 0.5f && c.y < 0.35f && c.z < 0.35f)
						sctx.lights.Erase(sctx.lights.Begin() + li);
					else
						li++;
				}
				// Va-et-vient automatique : le mur balaie l'axe X et le GI suit.
				if (st->giAuto) {
					st->giPhase += dt;
					const float32 nx = math::NkSin(st->giPhase * 0.6f) * 2.2f;
					if (math::NkAbs(nx - st->giWallOffset.x) > 0.02f) {
						st->giWallOffset.x = nx;
						st->giDirty = true;
					}
				}
				// Transform effective du mur = décalage clavier PUIS décalage gizmo.
				// (On appelle gizmo.Apply directement : la lambda userXform n'est
				// définie que plus bas, après BeginScene. Même résultat, le gizmo
				// n'étant mis à jour qu'en fin de frame.)
				const NkMat4f wallXform =
					st->gizmo.Apply(Demo3DState::kIdxGIWall, Demo3D_ObjBaseFull(st, Demo3DState::kIdxGIWall));
				// Déplacé au gizmo ? On compare la transform à celle du dernier calcul :
				// c'est ce qui fait que TIRER LE MUR À LA SOURIS met le GI à jour.
				for (int32 e = 0; e < 16 && !st->giDirty; e++) {
					if (math::NkAbs(((const float32 *)&wallXform)[e] - ((const float32 *)&st->giWallXform)[e]) > 1e-4f)
						st->giDirty = true;
				}
				if (st->giDirty) {
					st->giWallXform = wallXform;
					Demo3D_RebuildGI(st, ctx.renderer, sctx.lights);
					st->giDirty = false;
				}
			}

			r3d->BeginScene(sctx);

			// Transform utilisateur (décalage gizmo) appliqué à un objet : délégué au
			// composant NkGizmo3D (source unique : draw calls ET pick/marqueur passent par lui).
			// FIX 1 (contour de sélection qui suit l'objet) : on MÉMORISE la matrice EXACTE
			// utilisée pour dessiner l'objet actif, afin de la réutiliser telle quelle pour le
			// masque de contour (SubmitSelection). Sinon le contour recalculait userXform APRÈS
			// gizmo.Update() (qui applique le drag) alors que l'objet a été dessiné AVANT ->
			// l'objet et son liseré utilisaient deux états de transform décalés d'une frame
			// pendant translate/scale/rotate (et, pour le cube central animé, la base figée
			// Demo3D_ObjBase au lieu de sa matrice animée). Capturer la matrice dessinée garantit
			// que l'objet ET le contour partagent EXACTEMENT la même transform.
			const int32 selDrawIdx = st->gizmo.ActiveIndex();
			NkMat4f selDrawXform = NkMat4f::Identity();
			bool selDrawValid = false;
			auto userXform = [&](int32 idx, const NkMat4f &base) {
				const NkMat4f m = st->gizmo.Apply(idx, base);
				if (idx == selDrawIdx) {
					selDrawXform = m;
					selDrawValid = true;
				}
				return m;
			};

			// Couleur EFFECTIVE d'un objet : la couleur uniforme (gris/custom) est une
			// propriété du MODE D'AFFICHAGE SOLID/WIREFRAME UNIQUEMENT (façon Blender), PAS
			// de l'edit mode. L'edit mode fonctionne dans N'IMPORTE QUEL mode d'affichage
			// (RENDERED garde le matériau PBR, NORMAL/UV/AO gardent leur canal, etc.).
			const bool grayActive = (st->unlitColorMode != 0) && (st->shadingMode == 1 || st->shadingMode == 2);
			auto effTint = [st, grayActive](NkVec3f matTint) -> NkVec3f {
				if (!grayActive)
					return matTint;
				return (st->unlitColorMode == 2) ? st->unlitCustom : st->unlitGray;
			};
			// Mesh EFFECTIF d'un objet : son mesh édité persistant s'il existe, sinon la
			// primitive partagée. Permet à l'édition de survivre au retour en mode objet.
			auto meshFor = [st](int32 idx, NkMeshHandle prim) -> NkMeshHandle {
				return (idx >= 0 && idx < Demo3DState::kNumObj && st->objMesh[idx].IsValid()) ? st->objMesh[idx] : prim;
			};

			// ── Sol ──────────────────────────────────────────────────────────────
			// RETIRÉ : la grille infinie sert désormais de sol de référence (façon Blender/
			// Unreal). Un sol solide coplanaire au plan y=0 de la grille provoquait du
			// z-fighting sur GL/DX (grille qui semblait NON coplanaire / inclinée). Sans sol,
			// plus aucune surface coplanaire -> grille propre sur tous les backends.
			// NB : sans sol, pas de récepteur d'ombres au sol dans cette démo (les casters
			// castent quand même dans l'atlas). Pour ré-afficher les ombres au sol, remettre
			// un sol ET décaler la grille (planeY) ou la rendre en depth-bias constant.
			// NK_GRID_CLEAN : on saute le sol opaque + on active les axes fins du shader
			// (X rouge / Z bleu) pour voir clairement la grille infinie.
			if (gridClean) {
				static bool gclInit = false;
				if (!gclInit) {
					gclInit = true;
					auto &g = r3d->GetInfiniteGridParams();
					g.showAxes = true;						   // axes sol FINS AA du shader
					g.axisXColor = {0.90f, 0.20f, 0.25f, 1.f}; // X rouge
					g.axisZColor = {0.20f, 0.45f, 0.90f, 1.f}; // Z bleu
					g.lineColor = {0.55f, 0.58f, 0.66f, 1.0f}; // lignes un peu plus lisibles
					g.cellColor = {0.10f, 0.11f, 0.13f, 0.0f}; // pas de remplissage opaque
				}
			}
			// Objet en cours d'édition : sa cage remplace son rendu normal, comme pour
			// tous les autres objets — sinon la primitive d'origine reste affichée PAR
			// DESSUS la cage, et on croit déplacer une forme fantôme.
			if (!gridClean && !(st->editMode && st->editObjIdx == Demo3DState::kIdxFloor)) {
				NkDrawCall3D dc;
				// meshFor : si le sol a été ÉDITÉ, c'est SON mesh qui est rendu — sinon
				// l'extrusion faite en Edit Mode ne serait visible qu'en Edit Mode.
				dc.mesh = meshFor(Demo3DState::kIdxFloor, st->meshPlane);
				// Passe par userXform : le sol suit le gizmo comme n'importe quel objet.
				dc.transform = userXform(Demo3DState::kIdxFloor, Demo3D_ObjBaseFull(st, Demo3DState::kIdxFloor));
				dc.aabb = {{-40, 0, -40}, {40, 0, 40}};
				dc.castShadow = false; // reçoit les ombres (pas caster)
				dc.tint = effTint({0.12f, 0.12f, 0.13f});
				dc.metallic = 0.f;
				dc.roughness = 0.92f;
				r3d->Submit(dc);
				// ── sonde VEHICULE : LE CORPS (2026-09-13) ────────────────────────
				// Le maillage du FBX est cuit en repere CHASSIS (echelle, lacet de 180
				// deg et recentrage deja dans les sommets) : il suffit donc de le poser
				// sur la transformation du corps physique, sans rien recalculer -- c'est
				// ce qui rend la comparaison « le modele suit-il le chassis ? » exacte
				// au dernier chiffre, et non approximative.
				// Si le modele manque, on RETOMBE sur le cube + 4 spheres -- jamais une
				// voiture invisible en silence (le journal l'a deja dit a l'init).
				if (st->veh && st->vehWorld) {
					const auto *b = st->vehWorld->GetBody(st->veh->Chassis());
					NkDrawCall3D vc;
					vc.mesh = st->vehModel ? st->vehBodyMesh : st->meshCube;
					vc.transform = st->vehModel ? NkMat4f::TRS(b->position, b->orientation, {1.f, 1.f, 1.f})
												: NkMat4f::TRS(b->position, b->orientation, {1.8f, 1.0f, 4.4f});
					vc.aabb = {b->position - NkVec3f{4.f, 4.f, 4.f}, b->position + NkVec3f{4.f, 4.f, 4.f}};
					vc.tint = st->vehModel ? NkVec3f{1.f, 1.f, 1.f} : NkVec3f{0.85f, 0.15f, 0.1f};
					if (st->vehModel && st->vehMat.IsValid())
						vc.material = st->vehMat;
					vc.metallic = 0.6f;
					vc.roughness = 0.35f;
					r3d->Submit(vc);
					for (uint32 wi = 0; wi < st->veh->WheelCount(); ++wi) {
						const auto &w = st->veh->Wheel(wi);
						const bool vraieRoue = st->vehModel && wi < 4u && st->vehWheelMesh[wi].IsValid();
						NkDrawCall3D wc;
						wc.mesh = vraieRoue ? st->vehWheelMesh[wi] : st->meshSphere;
						const float32 rPhys = st->veh->Tuning().wheelRadius;
						if (vraieRoue) {
							// NkVehicle n'a qu'UN rayon pour les quatre roues, le modele en
							// a deux (avant plus petites que les arriere). On corrige la
							// HAUTEUR de chaque roue de l'ecart, pour que le bas de la roue
							// DESSINEE touche exactement le point de contact calcule.
							const NkVec3f up = b->orientation.Up();
							const NkVec3f c = w.worldPos - up * (rPhys - st->vehWheelVisR[wi]);
							// La roue pointe la ou la PHYSIQUE la pointe : `w.steerFwd`.
							// Aucun angle re-derive, aucun axe ecrit en dur, aucun signe.
							wc.transform = Demo3D_TransfoRoue(c, w.steerFwd, up, st->vehSpin[wi]);
							wc.aabb = {c - NkVec3f{1.5f, 1.5f, 1.5f}, c + NkVec3f{1.5f, 1.5f, 1.5f}};
							wc.tint = {1.f, 1.f, 1.f};
							// Les roues partagent le materiau de la carrosserie : mesure du
							// fichier -- les quatre roues rendues portent « Futuristic_Car.001 »,
							// le MEME materiau que la caisse. Une seule exception dans tout le
							// modele, le vitrage (Cube.013, « _glass », opacite 0,135) : il est
							// cuit dans le groupe caisse, donc il recoit lui aussi la couleur de
							// carrosserie, et sa transparence n'est PAS cablee. C'est dit.
							if (st->vehMat.IsValid())
								wc.material = st->vehMat;
						} else {
							wc.transform =
								NkMat4f::TRS(w.worldPos, b->orientation, {rPhys * 2.f, rPhys * 2.f, rPhys * 2.f});
							wc.aabb = {w.worldPos - NkVec3f{1.5f, 1.5f, 1.5f}, w.worldPos + NkVec3f{1.5f, 1.5f, 1.5f}};
							wc.tint = w.grounded ? NkVec3f{0.1f, 0.1f, 0.1f} : NkVec3f{0.9f, 0.9f, 0.1f};
						}
						wc.metallic = 0.f;
						wc.roughness = 0.9f;
						r3d->Submit(wc);
					}
				}
			}

			// ── SONDE OCEAN : la grille est reconstruite POUR CETTE camera, la houle
			//    deplace ses sommets, et le maillage dynamique part au dessin.
			//    C'est ICI et pas dans la phase d'update : la grille projetee depend de
			//    la camera de CETTE image, et la camera n'est definitive qu'apres les
			//    controleurs (editorCam.Apply ci-dessus). La construire plus tot ferait
			//    suivre l'eau avec une image de retard -- ce qu'on ne verrait qu'en
			//    mouvement, donc jamais sur une capture.
			if (st->ocean && st->oceanMesh.IsValid()) {
				const float32 fdt = 1.f / 60.f; // pas FIXE : deux courses donnent la MEME image
				st->oceanP.time = st->oceanTime;
				// ── LE COUPLAGE, AVANT LA CONSTRUCTION DES SOMMETS ───────────────────
				// L'ORDRE EST UN PARAMETRE DE RESULTAT : les corps bougent, ils
				// deposent leur carene et leurs rides, ET ENSUITE la grille lit la
				// surface. Faire l'inverse peindrait l'eau d'avant le mouvement --
				// une image de retard, qu'on ne verrait qu'en mouvement, donc jamais
				// sur une capture.
				if (st->oceanCorps) {
					const float32 baseY = st->oceanP.grid.baseY;
					// LE CUBE : trajet aller-retour entre x = -9 et x = +9, a 2,5 m/s.
					// Il est KINEMATIQUE (on impose sa position) : ce qu'on veut montrer
					// est son effet SUR l'eau, pas sa propre dynamique.
					{
						const float32 vitesse = 2.5f, demiCourse = 9.f;
						const float32 periode = 4.f * demiCourse / vitesse;
						float32 u = st->oceanTime - periode * (float32)(int32)(st->oceanTime / periode);
						const float32 quart = periode * 0.25f;
						float32 x;
						if (u < 2.f * quart)
							x = -demiCourse + vitesse * u;
						else
							x = demiCourse - vitesse * (u - 2.f * quart);
						st->oceanCubePos = {x, baseY + st->oceanCubeDemi * 0.35f, 0.f};
						st->oceanRidesTotal +=
							st->oceanSillage.Update(st->oceanChamp, 1u, NkVec2f{x, 0.f}, 2.2f * st->oceanCubeDemi,
													st->oceanCubeVol, st->oceanTime, st->oceanWake);
					}
					// LES SPHERES : Archimede + poids, integration semi-implicite au pas
					// FIXE de l'image. Chacune est EXCLUE de sa propre perturbation
					// (owner 2+i) : sans ca elle s'enfonce dans le bassin qu'elle creuse,
					// et la boucle est silencieuse -- temoins (f3)/(f3n) de
					// test_water_coupling.cpp.
					for (uint32 i = 0; i < Demo3DState::kOceanFlot; ++i) {
						const uint32 owner = 2u + i;
						const float32 r = st->oceanFlotR[i];
						const math::NkBuoyancyResult br =
							math::NkBuoyancySphere(st->oceanBuoy, st->oceanP.waves, st->oceanFlotP[i], r,
												   st->oceanFlotV[i], st->oceanTime, &st->oceanChamp, baseY, owner);
						const NkVec3f poids = {0.f, -st->oceanFlotM[i] * st->oceanBuoy.gravity, 0.f};
						const NkVec3f acc = (br.force + poids) * (1.f / st->oceanFlotM[i]);
						st->oceanFlotV[i] = st->oceanFlotV[i] + acc * fdt;
						st->oceanFlotP[i] = st->oceanFlotP[i] + st->oceanFlotV[i] * fdt;
						// Sa carene : le rayon de flottaison courant, etale x3 (le meme
						// choix que le banc, et il est nomme la-bas comme reglage).
						const float32 cote = br.surfaceY - st->oceanFlotP[i].y;
						const float32 aFlot = math::NkSphereWaterlineRadius(r, cote);
						if (br.immersedVolume > 0.f && aFlot > 1e-3f) {
							st->oceanFlotSillage[i].Update(
								st->oceanChamp, owner, NkVec2f{st->oceanFlotP[i].x, st->oceanFlotP[i].z}, 3.f * aFlot,
								br.immersedVolume, st->oceanTime, st->oceanWake);
						} else {
							st->oceanChamp.RemoveHull(owner); // sortie de l'eau : plus de carene
						}
						const float32 ec = st->oceanFlotP[i].y - br.surfaceY;
						const float32 aec = ec < 0.f ? -ec : ec;
						if (aec > st->oceanFlotEcartMax)
							st->oceanFlotEcartMax = aec;
					}
					st->oceanChamp.Prune(st->oceanTime);
					const float32 creux = st->oceanChamp.Height(st->oceanCubePos.x, 0.f, st->oceanTime);
					const float32 acreux = creux < 0.f ? -creux : creux;
					if (acreux > st->oceanCreuxMax)
						st->oceanCreuxMax = acreux;
				}
				NkChrono chrono;
				uint32 manquants = 0u;
				const uint32 nv = vfx::NkWaterBuildVertices(cam.GetProj(), cam.GetView(), cam.GetPosition(), st->oceanP,
															st->oceanVerts.Data(), (uint32)st->oceanVerts.Size(),
															&manquants, st->oceanJac.Data());
				const float64 msO = chrono.Elapsed().milliseconds;
				st->oceanMsSum += msO;
				++st->oceanMsN;
				st->oceanTime += fdt;
				if (manquants > st->oceanManquants)
					st->oceanManquants = manquants;
				if (nv == 0u) {
					// LE REFUS SE DIT. Zero sommet a deux causes que le producteur separe :
					// la grille n'est pas visible (hors du champ, hors domaine sans camera de
					// portee) ou elle a des TROUS -- `manquants` tranche.
					++st->oceanRefus;
					if (st->oceanRefus == 1u)
						std::fprintf(
							stderr,
							"[OCEAN PROBE] image %u : la grille REFUSE (sommets manquants %u) -- rien n'est dessine\n",
							(unsigned)ctx.frame, manquants);
				} else {
					++st->oceanFrames;
					NkVec3f omin{1e30f, 1e30f, 1e30f}, omax{-1e30f, -1e30f, -1e30f};
					float32 ecartImage = 0.f;
					for (uint32 i = 0; i < nv; ++i) {
						const NkVec3f &p = st->oceanVerts[i].pos;
						omin.x = NkMin(omin.x, p.x);
						omin.y = NkMin(omin.y, p.y);
						omin.z = NkMin(omin.z, p.z);
						omax.x = NkMax(omax.x, p.x);
						omax.y = NkMax(omax.y, p.y);
						omax.z = NkMax(omax.z, p.z);
						const float32 d = p.y - st->oceanP.grid.baseY;
						const float32 ad = d < 0.f ? -d : d;
						if (ad > ecartImage)
							ecartImage = ad;
					}
					if (ecartImage > st->oceanEcartMax)
						st->oceanEcartMax = ecartImage;
					const float64 yc =
						(float64)st->oceanVerts[st->oceanSlotCentre < nv ? st->oceanSlotCentre : 0u].pos.y;
					st->oceanYSum += yc;
					st->oceanYSum2 += yc * yc;
					if (auto *ms3 = ctx.renderer->GetMeshSystem())
						ms3->UpdateVertices(st->oceanMesh, st->oceanVerts.Data(), nv);
					NkDrawCall3D oc;
					oc.mesh = st->oceanMesh;
					oc.aabb = {omin, omax};
					// NK_OCEAN_SHADER=1 : le pipeline du gabarit REMPLACE le PBR pour ce
					// seul drawcall. Sans la variable, `oceanMat` reste invalide et la
					// ligne est un non-evenement : l'image d'aujourd'hui est gardee.
					oc.material = st->oceanMat;
					// ⚠️ LA TEINTE DEVIENT BLANCHE QUAND LA COULEUR PAR SOMMET EXISTE, et
					// ce n'est pas un gout : le nuanceur PBR fait `vColor = aColor * tint`
					// puis `albedo = texture * vColor` (pbr.vert / pbr.frag). Garder la
					// teinte petrole MULTIPLIERAIT Beer-Lambert par elle -- on peindrait
					// deux fois la meme intention, et la couleur mesuree ne serait plus
					// celle qui arrive a l'ecran. Sans couleur par sommet, on garde
					// exactement la teinte de Q18.
					oc.tint = st->oceanShade ? NkVec3f{1.f, 1.f, 1.f} : NkVec3f{0.05f, 0.28f, 0.42f};
					oc.metallic = 0.f;
					oc.roughness = st->oceanRough; // NK_OCEAN_ROUGH : instrument de rugosite
					oc.castShadow = false;
					r3d->Submit(oc);
					// ── LES CORPS QUI INFLUENCENT CETTE EAU ──────────────────────────
					if (st->oceanCorps) {
						NkDrawCall3D cc;
						cc.mesh = st->meshCube;
						const float32 d = st->oceanCubeDemi;
						cc.transform = NkMat4f::TRS(st->oceanCubePos, NkQuatf::Identity(), {2.f * d, 2.f * d, 2.f * d});
						cc.aabb = {st->oceanCubePos - NkVec3f{d, d, d}, st->oceanCubePos + NkVec3f{d, d, d}};
						cc.tint = {0.97f, 0.60f, 0.16f}; // orange Rihen : le corps ACTIF
						cc.metallic = 0.f;
						cc.roughness = 0.5f;
						r3d->Submit(cc);
						for (uint32 i = 0; i < Demo3DState::kOceanFlot; ++i) {
							NkDrawCall3D fc;
							fc.mesh = st->meshSphere;
							const float32 r = st->oceanFlotR[i];
							fc.transform =
								NkMat4f::TRS(st->oceanFlotP[i], NkQuatf::Identity(), {2.f * r, 2.f * r, 2.f * r});
							fc.aabb = {st->oceanFlotP[i] - NkVec3f{r, r, r}, st->oceanFlotP[i] + NkVec3f{r, r, r}};
							fc.tint = {0.04f, 0.33f, 0.37f}; // petrole Rihen : les FLOTTEURS
							fc.metallic = 0.f;
							fc.roughness = 0.4f;
							r3d->Submit(fc);
						}
					}
					// ── RELEVE DE COULEUR (une seule image : l'image 60) ─────────────
					// (c1) la couleur varie-t-elle avec la geometrie, et dans quel sens ?
					// (c2) l'ecume est-elle sur les CRETES, ou repartie au hasard ?
					// Tout est recalcule DEPUIS les memes fonctions que le producteur, et
					// compare a ce qui est REELLEMENT empaquete dans le sommet : une sonde
					// qui recopierait la composition finirait par en mesurer une autre.
					if (ctx.frame == 60u && st->ocean) {
						const math::NkWaterOptics &opt = st->oceanP.optics;
						// Les memes optiques SANS la source rivage ni la source cretes :
						// il ne reste que le DEFERLEMENT (le jacobien). C'est la source
						// que le negatif de (c2) nomme, et NkWaterFoam l'isole tout seul
						// (ses deux autres branches sont gardees par `> 1e-6f`).
						math::NkWaterOptics optJ = opt;
						optJ.shoreDepth = 0.f;
						optJ.crestHeight = 0.f;
						const float32 baseY = st->oceanP.grid.baseY;
						const uint32 c0 = st->oceanVerts[0].color;
						uint32 differents = 0u, ecumeux = 0u, ecumeuxJ = 0u, desaccords = 0u;
						float64 sL = 0.0, sL2 = 0.0, sY = 0.0, sY2 = 0.0, sLY = 0.0; // (c1b) couleur FINALE
						float64 sS = 0.0, sS2 = 0.0, sSY = 0.0;						 // (c1a) Beer-Lambert SEUL
						float64 hEcume = 0.0, hAutres = 0.0;
						float32 lMin = 1e30f, lMax = -1e30f, jMin = 1e30f, jMax = -1e30f, fMax = 0.f;
						for (uint32 i = 0; i < nv; ++i) {
							const uint32 col = st->oceanVerts[i].color;
							if (col != c0)
								++differents;
							// Depaquetage : l'octet de poids FAIBLE est le rouge (cf.
							// NkWaterPackColor, miroir de NkMeshSystem.cpp:356).
							const float32 r = (float32)(col & 0xFFu) / 255.f;
							const float32 g2 = (float32)((col >> 8) & 0xFFu) / 255.f;
							const float32 b2 = (float32)((col >> 16) & 0xFFu) / 255.f;
							const float32 lum = 0.2126f * r + 0.7152f * g2 + 0.0722f * b2;
							const float32 waveY = st->oceanVerts[i].pos.y - baseY;
							const float32 jac = st->oceanJac[i];
							const float32 depth = math::NkWaterDepth(baseY + waveY, baseY - st->oceanP.bottomDepth);
							const NkVec3f eau = math::NkWaterShade(opt, st->oceanP.bottomColor, depth);
							const float32 lumShade = 0.2126f * eau.x + 0.7152f * eau.y + 0.0722f * eau.z;
							const float32 f = math::NkWaterFoam(opt, depth, waveY, jac);
							const float32 fJ = math::NkWaterFoam(optJ, depth, waveY, jac);
							// CONTROLE DE COHERENCE : la couleur que je MESURE est-elle
							// celle qui est PEINTE ? Tolerance 2/255, le quantum de
							// l'empaquetage.
							const uint32 attendu =
								vfx::NkWaterPackColor(vfx::NkWaterSurfaceColor(st->oceanP, waveY, jac));
							if (st->oceanShade) {
								const int32 dr = (int32)(attendu & 0xFFu) - (int32)(col & 0xFFu);
								const int32 dg = (int32)((attendu >> 8) & 0xFFu) - (int32)((col >> 8) & 0xFFu);
								const int32 db = (int32)((attendu >> 16) & 0xFFu) - (int32)((col >> 16) & 0xFFu);
								if (dr > 2 || dr < -2 || dg > 2 || dg < -2 || db > 2 || db < -2)
									++desaccords;
							}
							if (f > 0.f) {
								++ecumeux;
								hEcume += waveY;
							} else {
								hAutres += waveY;
							}
							if (fJ > 0.f)
								++ecumeuxJ;
							if (f > fMax)
								fMax = f;
							if (lum < lMin)
								lMin = lum;
							if (lum > lMax)
								lMax = lum;
							if (jac < jMin)
								jMin = jac;
							if (jac > jMax)
								jMax = jac;
							sL += lum;
							sL2 += (float64)lum * lum;
							sS += lumShade;
							sS2 += (float64)lumShade * lumShade;
							sY += waveY;
							sY2 += (float64)waveY * waveY;
							sLY += (float64)lum * waveY;
							sSY += (float64)lumShade * waveY;
						}
						const float64 n = (float64)nv;
						auto correl = [n](float64 sa, float64 sa2, float64 sb, float64 sb2, float64 sab) -> float64 {
							const float64 va = sa2 / n - (sa / n) * (sa / n);
							const float64 vb = sb2 / n - (sb / n) * (sb / n);
							if (va <= 0.0 || vb <= 0.0)
								return 0.0; // une des deux ne varie pas : il n'y a pas de correlation a rendre
							return (sab / n - (sa / n) * (sb / n)) / NkSqrt((float32)(va * vb));
						};
						const float64 ecartL = NkSqrt((float32)NkMax(0.0, sL2 / n - (sL / n) * (sL / n)));
						std::fprintf(
							stderr,
							"[OCEAN COULEUR] image 60, %u sommets | couleurs differentes du sommet 0 : %u | clarte "
							"moyenne %.4f, ecart-type %.6f, min %.4f max %.4f | desaccords peinture/mesure : %u\n",
							nv, differents, (float32)(sL / n), (float32)ecartL, lMin, lMax, desaccords);
						std::fprintf(stderr,
									 "[OCEAN COULEUR] (c1a) correlation (y - plan) x clarte de Beer-Lambert SEUL : "
									 "%+.4f | (c1b) meme correlation sur la couleur FINALE (ecume comprise) : %+.4f\n",
									 (float32)correl(sY, sY2, sS, sS2, sSY), (float32)correl(sY, sY2, sL, sL2, sLY));
						std::fprintf(stderr,
									 "[OCEAN COULEUR] (c2) ecume : %u sommets ecumeux sur %u (max %.3f) | hauteur "
									 "moyenne des ecumeux %+.4f m contre %+.4f m pour les autres | source DEFERLEMENT "
									 "seule : %u sommets | jacobien [%.4f, %.4f]\n",
									 ecumeux, nv, fMax, (float32)(ecumeux ? hEcume / (float64)ecumeux : 0.0),
									 (float32)((nv - ecumeux) ? hAutres / (float64)(nv - ecumeux) : 0.0), ecumeuxJ,
									 jMin, jMax);
					}
					if ((ctx.frame % 30u) == 0u)
						std::fprintf(stderr,
									 "[OCEAN PROBE] image %u t=%.2f s : %u sommets, ecart max au plan %.4f m "
									 "(amplitudes demandees %.3f m), grille %.3f ms/image (moyenne %.3f sur %u), "
									 "empreinte [%.1f %.1f]x[%.1f %.1f] m\n",
									 (unsigned)ctx.frame, st->oceanTime, nv, ecartImage, st->oceanAmpDemandee,
									 (float32)msO, (float32)(st->oceanMsSum / (float64)st->oceanMsN), st->oceanMsN,
									 omin.x, omax.x, omin.z, omax.z);
				}
			}

			// sonde TISSU : la nappe (maillage dynamique, orange Rihen) et la sphere (petrole Rihen)
			if (st->cloth && st->clothMesh.IsValid()) {
				const NkVec3f *X = st->cloth->Positions();
				NkVec3f amin{1e30f, 1e30f, 1e30f}, amax{-1e30f, -1e30f, -1e30f};
				for (uint32 i = 0; i < st->cloth->ParticleCount(); ++i) {
					amin.x = NkMin(amin.x, X[i].x);
					amin.y = NkMin(amin.y, X[i].y);
					amin.z = NkMin(amin.z, X[i].z);
					amax.x = NkMax(amax.x, X[i].x);
					amax.y = NkMax(amax.y, X[i].y);
					amax.z = NkMax(amax.z, X[i].z);
				}
				NkDrawCall3D tc;
				tc.mesh = st->clothMesh;
				tc.aabb = {amin - NkVec3f{0.05f, 0.05f, 0.05f}, amax + NkVec3f{0.05f, 0.05f, 0.05f}};
				tc.tint = {0.97f, 0.60f, 0.16f}; // orange Rihen #F79A28
				tc.metallic = 0.f;
				tc.roughness = 0.9f;
				r3d->Submit(tc);
				NkDrawCall3D sc;
				sc.mesh = st->meshSphere;
				const float32 R = st->clothSphereR;
				sc.transform = NkMat4f::TRS(st->clothSphereC, NkQuatf::Identity(), {2.f * R, 2.f * R, 2.f * R});
				sc.aabb = {st->clothSphereC - NkVec3f{R, R, R}, st->clothSphereC + NkVec3f{R, R, R}};
				sc.tint = {0.04f, 0.33f, 0.37f}; // petrole Rihen #0A555F
				sc.metallic = 0.f;
				sc.roughness = 0.6f;
				r3d->Submit(sc);
				static bool sDit = false;
				if (!sDit) {
					sDit = true;
					std::fprintf(stderr,
								 "[TISSU PROBE] dessin soumis : nappe aabb [%.2f %.2f %.2f]-[%.2f %.2f %.2f], sphere "
								 "en (%.2f %.2f %.2f)\n",
								 amin.x, amin.y, amin.z, amax.x, amax.y, amax.z, st->clothSphereC.x, st->clothSphereC.y,
								 st->clothSphereC.z);
				}
			}

			// sonde MANNEQUIN : corps (petrole), vetements, chapeau
			if (st->mannequin)
				Demo3DMannequinDraw(st->mannequin, r3d, st->meshCylinderHat);

			// ── NK_GI_TEST : le mur rouge, RENDU à la position qui sert au GI ────
			// Même AABB que l'occluder injecté (source unique kGIWallMin/Max +
			// offset) : la lumière rebondit exactement sur le mur qu'on voit.
			if (st->giTest && !(st->editMode && st->editObjIdx == Demo3DState::kIdxGIWall)) {
				// EXACTEMENT la transform qui a servi à l'occluder (clavier + gizmo).
				const NkMat4f wm = userXform(Demo3DState::kIdxGIWall, Demo3D_ObjBaseFull(st, Demo3DState::kIdxGIWall));
				NkVec3f mn, mx;
				Demo3D_XformAABB(wm, mn, mx);
				NkDrawCall3D dc;
				dc.mesh = meshFor(Demo3DState::kIdxGIWall, st->meshCube);
				dc.transform = wm;
				dc.aabb = {mn, mx};
				dc.tint = effTint({0.9f, 0.05f, 0.05f});
				dc.metallic = 0.f;
				dc.roughness = 0.85f;
				r3d->Submit(dc);
			}

			// ── Grille 4x4 de spheres : grille PBR canonique ─────────────────────
			// Colonnes -> metallic (0..1) : voir l'effet F0 changer
			// Lignes   -> roughness (~0..1) : voir le blur GGX changer
			// La sphere top-left (col=0, row=0) est dielectric mirror -> reflet net
			// du sky. Top-right (col=3, row=0) est metal poli -> reflet teinte par
			// l'albedo. Bottom-row : surfaces rugueuses, ambient diffus dominant.
			for (int row = 0; row < 4; row++) {
				for (int col = 0; col < 4; col++) {
					float32 x = (col - 1.5f) * 1.2f;
					float32 z = (row - 1.5f) * 1.2f;

					NkDrawCall3D dc;
					dc.mesh = meshFor(row * 4 + col, st->meshSphere);
					dc.transform = userXform(row * 4 + col, // idx pick = row*4+col
											 NkMat4f::Translate({x, 0.5f, z}) * NkMat4f::Scale({0.45f, 0.45f, 0.45f}));
					st->objXform[row * 4 + col] = dc.transform;
					dc.aabb = {{x - 0.25f, 0.25f, z - 0.25f}, {x + 0.25f, 0.75f, z + 0.25f}};
					dc.tint = effTint({(float32)col / 3.f, (float32)row / 3.f, 0.7f});
					dc.metallic = (float32)col / 3.f;				   // 0, 0.33, 0.66, 1
					dc.roughness = 0.05f + (float32)row / 3.f * 0.95f; // 0.05 .. 1
					// En Edit Mode, l'objet édité est remplacé par son clone (plus bas).
					if (!(st->editMode && st->editObjIdx == row * 4 + col))
						r3d->Submit(dc);
				}
			}

			// ── DÉMO GPU INSTANCING : grille 8x8 de cubes via SubmitInstanced ─────
			// Avec NK_INSTANCING_GPU=1 -> 1 SEUL draw (gl_InstanceID). Sans -> chemin
			// object-UBO (N draws, correct). Dans les deux cas, 64 cubes en grille
			// derrière la scène : s'ils sont bien répartis -> instancing OK.
			{
				NkDrawCallInstanced inst;
				inst.mesh = st->meshCube;
				for (int gz = 0; gz < 8; gz++) {
					for (int gx = 0; gx < 8; gx++) {
						const int32 idx = 19 + gz * 8 + gx;
						const float32 x = (gx - 3.5f) * 0.55f;
						const float32 z = (gz - 3.5f) * 0.55f - 4.5f; // décalé derrière le sol
						const NkMat4f xf =
							userXform(idx, NkMat4f::Translate({x, 1.6f, z}) * NkMat4f::Scale({0.18f, 0.18f, 0.18f}));
						st->objXform[idx] = xf;
						const NkVec3f tint = effTint({(float32)gx / 7.f, 0.6f, (float32)gz / 7.f});
						if (st->editMode && st->editObjIdx == idx)
							continue;					  // édité -> via editMesh
						if (st->objMesh[idx].IsValid()) { // édité persisté -> draw séparé
							NkDrawCall3D dc;
							dc.mesh = st->objMesh[idx];
							dc.transform = xf;
							dc.aabb = {{x - 0.15f, 1.4f, z - 0.15f}, {x + 0.15f, 1.8f, z + 0.15f}};
							dc.tint = tint;
							dc.metallic = 0.f;
							dc.roughness = 0.6f;
							r3d->Submit(dc);
						} else {
							inst.transforms.PushBack(xf);
							inst.tints.PushBack(tint);
						}
					}
				}
				inst.aabb = {{-3.f, 1.f, -9.f}, {3.f, 2.5f, 0.f}};
				if (!inst.transforms.Empty())
					r3d->SubmitInstanced(inst);
			}

			// ── Cube central rotatif : metal or poli (gold metallic, low rough) ──
			// Transform calculé UNE fois -> SOURCE UNIQUE partagée par le draw call ET le
			// marqueur de sélection (plus bas). Le marqueur applique cette même matrice à ses
			// coins -> il suit position + rotation + échelle SANS recalcul ni duplication.
			NkMat4f cubeXform = NkMat4f::Translate({0, 0.5f + sinf(ctx.totalTime * 1.5f) * 0.2f, 0}) *
								NkMat4f::RotationY(NkAngle::FromRad(ctx.totalTime * 0.8f)) *
								NkMat4f::Scale({0.6f, 0.6f, 0.6f});
			{
				NkDrawCall3D dc;
				dc.mesh = meshFor(16, st->meshCube);
				dc.transform = userXform(16, cubeXform); // idx pick cube central = 16
				st->objXform[16] = dc.transform;
				dc.aabb = {{-0.35f, 0.1f, -0.35f}, {0.35f, 0.9f, 0.35f}};
				dc.tint = effTint({1.f, 0.8f, 0.3f}); // gold albedo (ou gris en edit/unlit)
				dc.metallic = 1.f;
				dc.roughness = 0.15f;
				if (!(st->editMode && st->editObjIdx == 16))
					r3d->Submit(dc);
			}

			// ── Colonnes bloquantes pour visualiser les ombres point/spot ────────
			// NkVSM v0 : ces colonnes castent des ombres pour TOUTES les lights
			// (sun + red + blue + spot) -> on doit voir 4 ombres differentes
			// projetees sur le sol pour chaque colonne.
			// Position colonnes :
			//   - col0 a (-4, 1, -2) : devant la red light pour ombre rouge
			//   - col1 a (1, 1, 4)   : derriere les spheres pour ombre spot
			for (int c = 0; c < 2; c++) {
				float32 cx = (c == 0) ? -4.f : 1.f;
				float32 cz = (c == 0) ? -2.f : 4.f;
				NkDrawCall3D dc;
				dc.mesh = meshFor(17 + c, st->meshCube);
				dc.transform = userXform(17 + c, // idx pick colonnes = 17,18
										 NkMat4f::Translate({cx, 1.f, cz}) *
											 NkMat4f::Scale({0.3f, 2.f, 0.3f})); // colonne 2m haute
				st->objXform[17 + c] = dc.transform;
				dc.aabb = {{cx - 0.2f, 0.f, cz - 0.2f}, {cx + 0.2f, 2.f, cz + 0.2f}};
				dc.tint = effTint({0.7f, 0.7f, 0.7f});
				dc.metallic = 0.f;
				dc.roughness = 0.6f;
				dc.castShadow = true;
				if (!(st->editMode && st->editObjIdx == 17 + c))
					r3d->Submit(dc);
			}

			// ── NkVSM v2 : panneau feuillage ALPHA-TESTED (ombre trouee) ──────────
			// Panneau vertical au-dessus du sol, entre le soleil et le sol : son
			// ombre doit montrer les trous entre les disques (Shadow_AlphaTest).
			if (st->maskedMat && !(st->editMode && st->editObjIdx == Demo3DState::kIdxFoliage)) {
				NkDrawCall3D dc;
				dc.mesh = meshFor(Demo3DState::kIdxFoliage, st->meshCube);
				dc.transform = userXform(Demo3DState::kIdxFoliage, Demo3D_ObjBaseFull(st, Demo3DState::kIdxFoliage));
				dc.aabb = {{4.f - 1.7f, 0.3f, -1.f - 1.7f}, {4.f + 1.7f, 2.9f, -1.f + 1.7f}};
				dc.material = st->maskedMat->GetInstHandle();
				dc.castShadow = true;
				r3d->Submit(dc);
			}

			// ── WIREFRAME N-GON : synchronise le batch d'aretes (mode d'affichage 2) ──
			// Appele APRES toutes les soumissions : st->objXform[] contient les transforms
			// MONDE reellement utilisees pour le rendu, donc le fil de fer colle pile aux
			// objets (y compris le cube central anime). Hors mode wireframe, rien n'est fait.
			{
				const bool wireMode = (st->shadingMode == 2);
				r3d->SetNgonWireframe(wireMode);
				if (wireMode) {
					if (auto *msW = ctx.renderer->GetMeshSystem())
						Demo3D_SyncWireBatch(st, r3d, msW);
				} else
					st->wireDirty = true; // on rebatira au prochain passage en fil de fer
			}

			// ── Volet 2 : EDIT MODE — gizmo centroïde + pick VERTEX/EDGE/FACE + marqueurs ──
			// Modèle Blender : la sélection est un ENSEMBLE de vertices ; le gizmo a UNE
			// seule cible = leur centroïde ; le drag applique la transform de groupe (G,
			// autour du centroïde) à tous les vertices sélectionnés. 1/2/3 changent ce que
			// le clic sélectionne (vertex / arête / face). Marqueurs = taille écran (fins).
			// Outils topologie sur le HALF-EDGE (n-gon) : opèrent sur editHE puis régénèrent
			// le mesh de rendu (Demo3D_SyncFromHE). AVANT le bloc édition (peut le faire sortir).
			if (st->editMode && st->editMesh.IsValid()) {
				auto *meshSysT = ctx.renderer->GetMeshSystem();
				if (meshSysT) {
					// Undo/redo d'abord (historique de editHE).
					if (st->editUndoPending) {
						st->editUndoPending = false;
						Demo3D_UndoEdit(st, meshSysT);
						logger.Info("[Demo3D] Undo -> {0} faces (undo={1} redo={2})\n", (int32)st->editHE.FaceCount(),
									st->editHistory.UndoCount(), st->editHistory.RedoCount());
					}
					if (st->editRedoPending) {
						st->editRedoPending = false;
						Demo3D_RedoEdit(st, meshSysT);
						logger.Info("[Demo3D] Redo -> {0} faces (undo={1} redo={2})\n", (int32)st->editHE.FaceCount(),
									st->editHistory.UndoCount(), st->editHistory.RedoCount());
					}
					if (st->editReplayPending) {
						st->editReplayPending = false;
						Demo3D_ReplayEdits(st, meshSysT);
					}
					if (st->editSavePending) {
						st->editSavePending = false;
						Demo3D_SaveSession(st);
					}
					if (st->editLoadPending) {
						st->editLoadPending = false;
						Demo3D_LoadSession(st, meshSysT);
					}
					// NK_MOD_ADD="t[,t…]" : empile ces types UNE FOIS au demarrage. Sans ce
					// levier, une pile de modificateurs ne serait verifiable qu'a la main —
					// donc pas en capture, donc pas de facon reproductible.
					static bool modAddDone = false;
					if (!modAddDone && st->editMode) {
						if (const char *ma = getenv("NK_MOD_ADD")) {
							modAddDone = true;
							const char *p = ma;
							while (*p) {
								renderer::NkMeshModifier mod;
								mod.type = (renderer::NkModifierType)atoi(p);
								const uint32 id = st->editModifiers.Add(mod);
								logger.Info("[Demo3D][PILE] NK_MOD_ADD -> {0} (id={1})\n",
											renderer::NkModifierTypeName(mod.type), id);
								while (*p && *p != ',')
									p++;
								if (*p == ',')
									p++;
							}
							st->editActiveMod = (int32)st->editModifiers.Count() - 1;
							Demo3D_SyncFromHE(st, meshSysT);
						}
					}
					// Modificateurs (F7 ajouter le type courant, F8/F9 changer de type, F10 vider).
					if (st->editAddModPending >= 0) {
						renderer::NkMeshModifier mod;
						mod.type = (renderer::NkModifierType)st->editAddModPending;
						st->editModifiers.Add(mod);
						st->editAddModPending = -1;
						st->editActiveMod = (int32)st->editModifiers.Count() - 1; // le nouveau = actif (réglable [ ])
						Demo3D_SyncFromHE(st, meshSysT);
						logger.Info("[Demo3D] + Modificateur {0} (id={1}) — pile={2} · reglage [ / ] · "
									"parametre suivant Shift+\\ · actif \\ · monter/descendre Shift+Haut/Bas · "
									"activer Shift+E · dupliquer Shift+D · retirer Shift+Suppr · APPLIQUER "
									"Shift+Entree · vider F10\n",
									renderer::NkModifierTypeName(mod.type),
									st->editModifiers.modifiers[st->editModifiers.Count() - 1].id,
									st->editModifiers.Count());
					}
					if (st->editClearModPending) {
						st->editClearModPending = false;
						st->editModifiers.Clear();
						st->editActiveMod = -1;
						Demo3D_SyncFromHE(st, meshSysT);
						logger.Info("[Demo3D] Modificateurs vides -> retour a la base editable\n");
					}
					if (st->editModAdjustPending != 0) {
						Demo3D_AdjustMod(st, meshSysT, st->editModAdjustPending);
						st->editModAdjustPending = 0;
					}
					if (st->editModCyclePending) {
						st->editModCyclePending = false;
						st->editActiveParam = 0; // nouveau modificateur -> premier parametre
						Demo3D_CycleActiveMod(st);
					}
					if (st->editModParamCyclePending) {
						st->editModParamCyclePending = false;
						Demo3D_CycleModParam(st);
					}
					if (st->editModStackOp != 0) {
						const int32 op = st->editModStackOp;
						st->editModStackOp = 0;
						Demo3D_ModStackOp(st, meshSysT, op);
					}
					// ── OMBRAGE FLAT / SMOOTH (Shift+F / Shift+S) ─────────────────
					// Pousse la sélection dans l'autorité (une face est « sélectionnée »
					// quand TOUS ses sommets le sont), pose Face::smooth, recalcule les
					// normales, puis régénère le mesh de rendu. Aucune topologie touchée
					// -> la cage n-gon et les marqueurs d'édition sont intacts.
					if (st->editShadePending != 0) {
						const bool wantSmooth = (st->editShadePending == 1);
						st->editShadePending = 0;
						Demo3D_NormalizeSel(st);
						// Y a-t-il une face ENTIÈREMENT sélectionnée ? Si oui -> ombrage
						// PARTIEL (mixte, façon Blender) ; sinon -> objet entier.
						bool anyFaceSel = false;
						for (uint32 f = 0; f < (uint32)st->editHE.faces.Size() && !anyFaceSel; f++)
							if (st->editHE.faces[f].alive && st->editHE.FaceIsSelected(f))
								anyFaceSel = true;
						st->editHE.SetShadeSmooth(wantSmooth, /*selectedOnly*/ true);
						if (!anyFaceSel)
							st->editShadeSmoothAll = wantSmooth; // état « objet » mémorisé
						Demo3D_SyncFromHE(st, meshSysT);
						logger.Info("[Demo3D] Shade {0} ({1}) -> {2} face(s) lissee(s)\n",
									wantSmooth ? "SMOOTH" : "FLAT", anyFaceSel ? "faces selectionnees" : "objet entier",
									st->editHE.AnyFaceSmooth() ? (st->editHE.AllFacesSmooth() ? "toutes" : "une partie")
															   : "aucune");
					}
					// Lancement d'une OPERATION MODALE (le callback clavier n'a pas acces au
					// systeme de meshes : il pose une demande, traitee ici).
					if (st->modalStartPending != 0) {
						const int32 mop = st->modalStartPending;
						st->modalStartPending = 0;
						Demo3D_ModalStart(st, mop, meshSysT);
					}
					if (st->editExtrudePending) {
						st->editExtrudePending = false;
						Demo3D_ExtrudeHE(st, meshSysT);
						logger.Info("[Demo3D] Extrude -> {0} faces\n", (int32)st->editHE.FaceCount());
					}
					if (st->editMakeFacePending) {
						st->editMakeFacePending = false;
						Demo3D_MakeFaceHE(st, meshSysT);
						logger.Info("[Demo3D] Create face -> {0} faces\n", (int32)st->editHE.FaceCount());
					}
					if (st->editSubdivPending) {
						st->editSubdivPending = false;
						Demo3D_SubdivideHE(st, meshSysT); // subdivCuts passes en 1 commande (1 undo)
						logger.Info("[Demo3D] Subdivide x{0} -> {1} faces\n", st->subdivCuts,
									(int32)st->editHE.FaceCount());
					}
					if (st->editLoopCutPending) {
						st->editLoopCutPending = false;
						Demo3D_LoopCutHE(st, meshSysT);
						logger.Info("[Demo3D] Loop cut -> {0} faces\n", (int32)st->editHE.FaceCount());
					}
					if (st->editDissolvePending != 0) {
						st->editDissolvePending = 0;
						const int32 v0 = (int32)st->editHE.VertCount(), f0 = (int32)st->editHE.FaceCount();
						NkVector<uint32> e0;
						st->editHE.GetUniqueEdges(e0);
						const char *dm =
							(st->editSelMask & 4) ? "FACES" : ((st->editSelMask & 2) ? "ARETES" : "SOMMETS");
						Demo3D_DissolveHE(st, meshSysT);
						NkVector<uint32> e1;
						st->editHE.GetUniqueEdges(e1);
						logger.Info("[Demo3D] Dissolve {0} : {1} sommets/{2} aretes/{3} faces -> "
									"{4} sommets/{5} aretes/{6} faces (fusion en n-gon, PAS un trou)\n",
									dm, v0, (int32)(e0.Size() / 2), f0, (int32)st->editHE.VertCount(),
									(int32)(e1.Size() / 2), (int32)st->editHE.FaceCount());
					}
					if (st->editSpinPending) {
						st->editSpinPending = false;
						const int32 v0 = (int32)st->editHE.VertCount(), f0 = (int32)st->editHE.FaceCount();
						Demo3D_SpinHE(st, meshSysT);
						const char *axn[3] = {"X", "Y", "Z"};
						logger.Info("[Demo3D] Spin (axe={0} angle={1}deg pas={2} {3}) : {4} sommets/{5} faces "
									"-> {6} sommets/{7} faces\n",
									axn[st->spinAxis % 3], st->spinAngleDeg, st->spinSteps,
									st->spinDuplicate ? "duplique" : "relie", v0, f0, (int32)st->editHE.VertCount(),
									(int32)st->editHE.FaceCount());
					}
					if (st->editSplitPending) {
						st->editSplitPending = false;
						const int32 v0 = (int32)st->editHE.VertCount(), f0 = (int32)st->editHE.FaceCount();
						Demo3D_EdgeSplitHE(st, meshSysT);
						logger.Info(
							"[Demo3D] Edge split (ecart={0}) : {1} sommets/{2} faces -> {3} sommets/{4} faces\n",
							st->splitGap, v0, f0, (int32)st->editHE.VertCount(), (int32)st->editHE.FaceCount());
					}
					if (st->editInsetPending) {
						st->editInsetPending = false;
						const int32 v0 = (int32)st->editHE.VertCount(), f0 = (int32)st->editHE.FaceCount();
						Demo3D_InsetHE(st, meshSysT);
						logger.Info("[Demo3D] Inset {0} (epaisseur={1} profondeur={2}) : {3} sommets/{4} faces "
									"-> {5} sommets/{6} faces\n",
									st->insetIndividual ? "INDIVIDUEL" : "REGION", st->insetThickness, st->insetDepth,
									v0, f0, (int32)st->editHE.VertCount(), (int32)st->editHE.FaceCount());
					}
					if (st->editBevelPending != 0) {
						const bool vmode = (st->editBevelPending == 2);
						st->editBevelPending = 0;
						const int32 v0 = (int32)st->editHE.VertCount(), f0 = (int32)st->editHE.FaceCount();
						Demo3D_BevelHE(st, meshSysT, vmode);
						logger.Info("[Demo3D] Bevel {0} (largeur={1} segments={2}) : {3} sommets/{4} faces "
									"-> {5} sommets/{6} faces\n",
									vmode ? "SOMMET" : "ARETE", st->bevelOffset, st->bevelSegments, v0, f0,
									(int32)st->editHE.VertCount(), (int32)st->editHE.FaceCount());
					}
					if (st->editBisectPending) {
						st->editBisectPending = false;
						Demo3D_BisectHE(st, meshSysT, st->bisectPt, st->bisectN);
						logger.Info("[Demo3D] Bisect -> {0} faces\n", (int32)st->editHE.FaceCount());
					}
					if (st->editMergePending) {
						st->editMergePending = false;
						Demo3D_MergeHE(st, meshSysT);
						logger.Info("[Demo3D] Merge -> {0} vertices\n", (int32)st->editHE.VertCount());
					}
					if (st->editDeletePending) {
						st->editDeletePending = false;
						Demo3D_DeleteHE(st, meshSysT);
						if (st->editHE.FaceCount() == 0 || st->editIdx.Empty()) {
							if (st->editMesh.IsValid())
								meshSysT->Release(st->editMesh);
							st->editMesh = {};
							st->editMode = false;
							st->editObjIdx = -1;
							r3d->ClearEditOverlay();
							logger.Info("[Demo3D] Delete : mesh vide -> sortie edit mode\n");
						} else
							logger.Info("[Demo3D] Delete faces -> {0} faces\n", (int32)st->editHE.FaceCount());
					}
				}
			}

			if (st->editMode && st->editMesh.IsValid()) {
				auto *meshSysF = ctx.renderer->GetMeshSystem();
				// NON const : une operation MODALE peut changer le nombre de sommets EN COURS
				// de frame (apercu applique / annule) -> on le reevalue juste apres.
				int32 nv = (int32)st->editRest.Size();

				// Projection monde->écran (même convention que le gizmo).
				const NkVec3f camPos = cam.GetPosition(), camTgt = cam.GetTarget();
				const NkVec3f fwd = (camTgt - camPos).Normalized();
				const NkVec3f rgt = fwd.Cross(NkVec3f{0.f, 1.f, 0.f}).Normalized();
				const NkVec3f upv = rgt.Cross(fwd).Normalized();
				const float32 thY = tanf(60.f * 0.5f * 3.14159265f / 180.f);
				const float32 thX = thY * ((float32)ctx.width / (float32)ctx.height);
				const float32 VW = (float32)ctx.width, VH = (float32)ctx.height;
				auto project = [&](NkVec3f P, float32 &px, float32 &py) -> bool {
					NkVec3f v = P - camPos;
					float32 zc = v.Dot(fwd);
					if (zc <= 1e-3f)
						return false;
					float32 nx = v.Dot(rgt) / (zc * thX), ny = v.Dot(upv) / (zc * thY);
					px = (nx * 0.5f + 0.5f) * VW;
					py = (0.5f - ny * 0.5f) * VH;
					return true;
				};
				auto worldV = [&](int32 i) {
					// Corps de la fonction locale.
					return st->editAnchor * st->editRest[i].pos;
				};
				// ── AUDIT DE SELECTABILITE (NK_PICK_SCAN=1) ──────────────────────────
				// PREUVE INSTRUMENTEE, independante de toute coordonnee souris : pour CHAQUE
				// sommet du maillage on simule un clic PILE DESSUS (rayon curseur passant par sa
				// propre position ecran) et on compare deux verdicts de visibilite :
				//   ANCIEN : le sommet est garde s'il est dans la MOITIE AVANT du segment
				//            [entree, sortie] du rayon dans le maillage (depth < (tNear+tFar)/2) ;
				//   NOUVEAU : occlusion REELLE (une face cache-t-elle le sommet ?), triangles
				//            incidents ignores.
				// Le compteur « visible mais rejete » chiffre exactement le bug rapporte :
				// « meme directement visible, cliquer un sommet/une arete reste complexe sous
				// certains angles ». Il doit tomber a 0 avec la nouvelle regle.
				if (st->pickScanPending) {
					st->pickScanPending = false;
					auto rayTri = [&](NkVec3f ro, NkVec3f rd, int32 i0, int32 i1, int32 i2, float32 &tt) -> bool {
						const NkVec3f v0 = worldV(i0), v1 = worldV(i1), v2 = worldV(i2);
						NkVec3f e1 = v1 - v0, e2 = v2 - v0, h = rd.Cross(e2);
						const float32 aa = e1.Dot(h);
						if (fabsf(aa) < 1e-7f)
							return false;
						const float32 f = 1.f / aa;
						NkVec3f sv = ro - v0;
						const float32 u = f * sv.Dot(h);
						if (u < 0.f || u > 1.f)
							return false;
						NkVec3f q = sv.Cross(e1);
						const float32 vv = f * rd.Dot(q);
						if (vv < 0.f || u + vv > 1.f)
							return false;
						tt = f * e2.Dot(q);
						return tt > 1e-4f;
					};
					int32 nProj = 0, nOldKeep = 0, nNewKeep = 0, nVisibleButRejected = 0, nOldGhost = 0;
					// Un utilisateur ne clique JAMAIS au pixel exact du sommet : il vise a quelques
					// pixels pres. Or l'ancienne regle calculait son plan median sur le rayon du
					// CURSEUR, pas sur celui du sommet -> c'est la que tout se joue. On simule donc
					// un clic decale de kOffPx pixels dans les 4 directions (toujours dans le rayon
					// de pick de 14 px), ce qui reproduit fidelement le geste reel.
					const float32 kOffPx = 8.f;
					const float32 offs[4][2] = {{kOffPx, 0.f}, {-kOffPx, 0.f}, {0.f, kOffPx}, {0.f, -kOffPx}};
					for (int32 i = 0; i < nv; i++) {
						const NkVec3f w = worldV(i);
						float32 px, py;
						if (!project(w, px, py))
							continue;
						if (px < 0.f || py < 0.f || px >= VW || py >= VH)
							continue;
						nProj++;
						// Verdict NOUVEAU : occlusion REELLE (triangles incidents ignores).
						bool occ = false;
						NkVec3f dv = w - camPos;
						const float32 dist = dv.Len();
						if (dist > 1e-5f) {
							dv = dv * (1.f / dist);
							const float32 eps = NkMax(1e-4f, 3e-3f * dist);
							for (uint32 t = 0; t + 2 < (uint32)st->editIdx.Size() && !occ; t += 3) {
								const int32 a0 = (int32)st->editIdx[t], a1 = (int32)st->editIdx[t + 1],
											a2 = (int32)st->editIdx[t + 2];
								if (a0 == i || a1 == i || a2 == i)
									continue;
								float32 tt;
								if (rayTri(camPos, dv, a0, a1, a2, tt) && tt < dist - eps)
									occ = true;
							}
						}
						const bool newKeep = !occ;
						if (newKeep)
							nNewKeep++;
						// Verdict ANCIEN : plan median du rayon CURSEUR, pour 4 visees decalees.
						bool oldKeepAll = true, oldKeepAny = false;
						for (int32 o = 0; o < 4; o++) {
							const float32 cx = px + offs[o][0], cy = py + offs[o][1];
							const float32 nx = cx / VW * 2.f - 1.f, ny = 1.f - cy / VH * 2.f;
							NkVec3f rd = fwd + rgt * (nx * thX) + upv * (ny * thY);
							const float32 rl = rd.Len();
							if (rl > 1e-6f)
								rd = rd * (1.f / rl);
							float32 tNear = 1e30f, tFar = -1e30f;
							for (uint32 t = 0; t + 2 < (uint32)st->editIdx.Size(); t += 3) {
								float32 tt;
								if (!rayTri(camPos, rd, (int32)st->editIdx[t], (int32)st->editIdx[t + 1],
											(int32)st->editIdx[t + 2], tt))
									continue;
								if (tt < tNear)
									tNear = tt;
								if (tt > tFar)
									tFar = tt;
							}
							const float32 depthMid = (tNear < 1e29f) ? 0.5f * (tNear + tFar) : 1e30f;
							const bool ok = (depthMid >= 1e29f) || (dist < depthMid + 1e-3f);
							if (ok)
								oldKeepAny = true;
							else
								oldKeepAll = false;
						}
						if (oldKeepAll)
							nOldKeep++;
						if (newKeep && !oldKeepAll)
							nVisibleButRejected++;
						if (!newKeep && oldKeepAny)
							nOldGhost++;
					}
					logger.Info("[PickScan] {0} sommets a l'ecran | VISIBLES (occlusion reelle) : {1} · "
								"fiables avec l'ANCIENNE regle (4 visees a 8 px) : {2}\n",
								nProj, nNewKeep, nOldKeep);
					logger.Info("[PickScan] VISIBLES MAIS PERDUS par l'ancienne regle sous au moins une "
								"visee (= le bug rapporte) : {0} · caches pourtant acceptes (faux positifs) : {1}\n",
								nVisibleButRejected, nOldGhost);
				}
				// (L'occlusion au pick est gérée par un test de PROFONDEUR par rayon curseur,
				//  plus bas dans le bloc de sélection — indépendant de l'orientation caméra.)

				// Centroïde monde + BOÎTE ENGLOBANTE monde de la sélection courante.
				NkVec3f cen = {0.f, 0.f, 0.f};
				NkVec3f selMin{1e30f, 1e30f, 1e30f}, selMax{-1e30f, -1e30f, -1e30f};
				int32 selCnt = 0;
				for (int32 i = 0; i < nv; i++)
					if (st->vertSel[i]) {
						const NkVec3f w = worldV(i);
						cen = cen + w;
						selMin.x = NkMin(selMin.x, w.x);
						selMin.y = NkMin(selMin.y, w.y);
						selMin.z = NkMin(selMin.z, w.z);
						selMax.x = NkMax(selMax.x, w.x);
						selMax.y = NkMax(selMax.y, w.y);
						selMax.z = NkMax(selMax.z, w.z);
						selCnt++;
					}
				if (selCnt > 0)
					cen = cen * (1.f / (float32)selCnt);

				// ── POINT DE PIVOT (façon Blender) en EDIT MODE ───────────────────────
				// Le gizmo d'édition n'a qu'UNE cible : on lui donne directement le pivot
				// choisi comme base, si bien que son pivot interne (barycentre d'une seule
				// cible) EST le pivot demandé — rotation, échelle ET position d'affichage
				// suivent donc tous le mode courant, sans cas particulier.
				//   MEDIAN     : barycentre des sommets sélectionnés (défaut).
				//   BBOX       : centre de la boîte englobante de la sélection.
				//   CURSOR     : curseur 3D.
				//   INDIVIDUAL : gizmo au barycentre (comme Blender) ; la transform, elle,
				//                est appliquée par ÉLÉMENT (cf. plus bas).
				//   ACTIVE     : sommet ACTIF (dernier sélectionné).
				const int32 editPivotMode = st->editGizmo.PivotMode();
				NkVec3f pivotW = cen;
				if (selCnt > 0 && editPivotMode == renderer::NkGizmo3D::PIVOT_BBOX)
					pivotW = (selMin + selMax) * 0.5f;
				else if (editPivotMode == renderer::NkGizmo3D::PIVOT_CURSOR)
					pivotW = st->cursor3D;
				else if (editPivotMode == renderer::NkGizmo3D::PIVOT_ACTIVE && st->editActiveVert >= 0 &&
						 st->editActiveVert < nv)
					pivotW = worldV(st->editActiveVert);

				// Cible unique du gizmo = le PIVOT courant.
				renderer::NkGizmoTarget vt[1];
				vt[0] = {NkMat4f::Translate(pivotW), {0.001f, 0.001f, 0.001f}, 0.0001f};
				const int32 gcount = (selCnt > 0) ? 1 : 0;

				st->editGizmo.SetCamera(camPos, camTgt, 60.f, VW, VH);
				// P2 : repère « Normal » (Z = normale de l'élément sélectionné) recalculé
				// chaque frame HORS drag — pendant un drag on fige le repère, sinon les axes
				// tourneraient sous la souris au fur et à mesure que la surface se déforme.
				if (!st->editGizmo.IsDragging())
					Demo3D_UpdateEditNormalFrame(st);
				renderer::NkGizmoInput gin;
				gin.mouseX = (float32)NkInput.MouseX();
				gin.mouseY = (float32)NkInput.MouseY();
				// Delta RECALCULÉ par frame (pos - posPrécédente), pas MouseDeltaX() qui
				// reste figé à sa dernière valeur non nulle quand la souris s'arrête —
				// sinon le gizmo d'édition dérive à souris immobile (même bug que l'objet).
				gin.mouseDX = frameMDX;
				gin.mouseDY = frameMDY;
				// ── ARBITRAGE GIZMO <-> MAILLAGE (façon Blender) ─────────────────────
				// Le gizmo etait PRIORITAIRE sur le clic : ses poignees de PLAN et ses
				// RUBANS DE ROTATION sont de grandes courbes qui traversent le maillage,
				// elles avalaient donc des clics destines a un sommet/arete visible juste
				// dessous. Desormais on compare les DISTANCES ECRAN : le gizmo ne prend le
				// clic que s'il est REELLEMENT plus proche du curseur que le meilleur
				// candidat sommet/arete. (Les FACES ne participent pas a l'arbitrage : leur
				// « distance » serait 0 des que le curseur est dans la silhouette, et le
				// gizmo deviendrait inattrapable.)
				bool clickNow = st->pickPending;
				st->pickPending = false;
				// Pilote headless : NK_PICK_AT="x,y" force un clic de selection a ces pixels.
				if (st->pickForcePending) {
					st->pickForcePending = false;
					gin.mouseX = st->pickForceX;
					gin.mouseY = st->pickForceY;
					clickNow = true;
					logger.Info("[Demo3D] NK_PICK_AT -> clic force en ({0}, {1})\n", gin.mouseX, gin.mouseY);
				}
				float32 meshPx = 1e30f;
				if (clickNow && !st->editGizmo.IsDragging()) {
					if (st->editSelMask & 1)
						for (int32 i = 0; i < nv; i++) {
							float32 px, py;
							if (project(worldV(i), px, py)) {
								const float32 d = sqrtf((px - gin.mouseX) * (px - gin.mouseX) +
														(py - gin.mouseY) * (py - gin.mouseY));
								if (d < 14.f && d < meshPx)
									meshPx = d;
							}
						}
					if (st->editSelMask & 2)
						for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size(); e += 2) {
							const uint32 ia = st->editEdges[e], ib = st->editEdges[e + 1];
							if (ia >= (uint32)nv || ib >= (uint32)nv)
								continue;
							float32 ax, ay, bx, by;
							if (!project(worldV((int32)ia), ax, ay) || !project(worldV((int32)ib), bx, by))
								continue;
							const float32 dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
							float32 tt = (l2 > 1e-6f) ? ((gin.mouseX - ax) * dx + (gin.mouseY - ay) * dy) / l2 : 0.f;
							tt = tt < 0.f ? 0.f : (tt > 1.f ? 1.f : tt);
							const float32 qx = ax + tt * dx, qy = ay + tt * dy;
							const float32 d =
								sqrtf((gin.mouseX - qx) * (gin.mouseX - qx) + (gin.mouseY - qy) * (gin.mouseY - qy));
							if (d < 12.f && d < meshPx)
								meshPx = d;
						}
				}
				const float32 gizPx = st->editGizmo.HandlePickDistPx(gin.mouseX, gin.mouseY);
				const bool meshWinsClick = (meshPx < gizPx);
				if (st->pickDiag && clickNow)
					logger.Info("[PickDiag] arbitrage : maillage={0} px · gizmo={1} px -> {2}\n", meshPx, gizPx,
								meshWinsClick ? "MAILLAGE" : "GIZMO");
				gin.leftPressed = clickNow && !meshWinsClick;
				gin.leftDown = NkInput.IsMouseDown(NkMouseButton::NK_MouseButton_Left);
				// ══ OPERATION MODALE EN COURS : APERCU TEMPS REEL (façon Blender) ══════
				// Un seul et meme mecanisme pour toutes les ops : on RESTAURE le snapshot puis
				// on ré-applique la commande avec les parametres courants. Souris = parametre
				// continu · molette = parametre entier · clic gauche = confirmer · Echap/clic
				// droit = annuler. Rien n'entre dans l'historique tant que ce n'est pas confirme.
				if (st->modalOp != 0) {
					// TO SPHERE : le CENTRE est le PIVOT courant, fige au lancement (comme
					// Blender) et ramene en espace maillage — sinon il deriverait a chaque
					// apercu puisque la geometrie bouge.
					if (st->modalFrames == 0)
						st->modalCenterLocal = st->editAnchorInv * pivotW;
					st->modalFrames++;
					// ── CURSEUR VIRTUEL : deltas souris REELS + deltas SYNTHETIQUES ────────
					// La souris est capturee par l'op : ses deltas bruts (modalMDX/MDY) ne vont
					// nulle part ailleurs. NK_MODAL_DRAG="dx,dy" injecte le meme signal, etale
					// sur NK_MODAL_DRAG_FRAMES frames -> le geste devient rejouable en capture.
					float32 injDX = 0.f, injDY = 0.f;
					if (st->modalInjDrag && st->modalFrames <= st->modalInjFrames) {
						injDX = st->modalInjDX / (float32)st->modalInjFrames;
						injDY = st->modalInjDY / (float32)st->modalInjFrames;
					}
					st->modalCurX += modalMDX + injDX;
					st->modalCurY += modalMDY + injDY;
					// MOLETTE -> parametre ENTIER (segments du bevel, coupes du loop cut, pas du spin).
					// NK_MODAL_WHEEL=<crans> injecte le meme signal une seule fois.
					int32 wheelNotches = 0;
					if (st->lastWheel != 0.f) {
						wheelNotches = (st->lastWheel > 0.f) ? 1 : -1;
						st->lastWheel = 0.f;
					}
					if (st->modalInjWheel != 0 && !st->modalInjWheelDone && st->modalFrames >= 2) {
						st->modalInjWheelDone = true;
						wheelNotches += st->modalInjWheel;
						logger.Info("[Demo3D] NK_MODAL_WHEEL -> {0} cran(s) de molette injectes\n", st->modalInjWheel);
					}
					if (wheelNotches != 0) {
						const int32 lo = (st->modalOp == 5) ? 3 : 1;
						const int32 hi = (st->modalOp == 5) ? 64 : 16;
						const int32 before = st->modalSeg;
						st->modalSeg = NkMax(lo, NkMin(hi, st->modalSeg + wheelNotches));
						if (st->modalSeg != before)
							st->modalDirty = true;
					}
					// SOURIS -> parametre CONTINU (largeur du bevel, epaisseur de l'inset, angle
					// du spin, hauteur de l'extrusion, SLIDE du loop cut). Course horizontale du
					// CURSEUR VIRTUEL depuis le lancement.
					if (st->modalScale != 0.f) {
						float32 nvv = st->modalBase + (st->modalCurX - st->modalStartX) * st->modalScale;
						if (st->modalOp == 5)
							nvv = NkMax(1.f, NkMin(360.f, nvv));
						else if (st->modalOp == 7)
							nvv = NkMax(0.f, NkMin(2.f, nvv)); // facteur To Sphere (Blender autorise > 1)
						else if (st->modalOp == 4)
							nvv = NkMax(-1.f, NkMin(1.f, nvv)); // SLIDE du loop cut : -1 .. +1
						else if (st->modalOp != 6 && st->modalOp != 8)
							nvv = NkMax(0.f, nvv); // largeur/epaisseur : jamais negative
						// (extrude et shrink/fatten sont SIGNES : on ne borne pas)
						if (fabsf(nvv - st->modalVal) > 1e-6f) {
							st->modalVal = nvv;
							st->modalDirty = true;
						}
					}
					// LOOP CUT : ANNEAU SOUS LE CURSEUR — l'apercu suit la souris AVANT
					// confirmation (c'etait la demande initiale). Le survol est teste sur la
					// topologie du SNAPSHOT, pas sur l'apercu (qui change a chaque frame).
					// OCCLUSION : sans test, le survol pouvait elire une arete CACHEE derriere le
					// maillage (elle est proche a l'ECRAN, mais invisible). On reutilise le test
					// d'occlusion reel du pick au clic (Demo3D_PointOccluded) sur le point de
					// l'arete le plus proche du curseur. Cout maitrise : on ne teste que les
					// candidats qui AMELIORENT le meilleur score courant (quelques-uns).
					if (st->modalOp == 4 &&
						(modalMDX != 0.f || modalMDY != 0.f || injDX != 0.f || injDY != 0.f || st->modalLoopA < 0)) {
						const float32 hx = st->modalCurX, hy = st->modalCurY;
						int32 ha = -1, hb = -1;
						float32 hbest = 1e30f;
						int32 occTests = 0, occRejects = 0;
						const uint32 snv = st->modalSnap.VertCount();
						for (uint32 e = 0; e + 1 < (uint32)st->modalSnapEdges.Size(); e += 2) {
							const uint32 ia = st->modalSnapEdges[e], ib = st->modalSnapEdges[e + 1];
							if (ia >= snv || ib >= snv)
								continue;
							const NkVec3f wa = st->editAnchor * st->modalSnap.verts[ia].pos;
							const NkVec3f wb = st->editAnchor * st->modalSnap.verts[ib].pos;
							float32 ax, ay, bx, by;
							if (!project(wa, ax, ay) || !project(wb, bx, by))
								continue;
							const float32 dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
							float32 tt = (l2 > 1e-6f) ? ((hx - ax) * dx + (hy - ay) * dy) / l2 : 0.f;
							tt = tt < 0.f ? 0.f : (tt > 1.f ? 1.f : tt);
							const float32 qx = ax + tt * dx, qy = ay + tt * dy;
							const float32 d = sqrtf((hx - qx) * (hx - qx) + (hy - qy) * (hy - qy));
							if (d >= hbest)
								continue;
							// Point 3D correspondant au point ECRAN le plus proche : c'est LUI
							// qu'on teste (les extremites peuvent etre visibles alors que le
							// milieu de l'arete est masque, et reciproquement).
							const NkVec3f wq = wa + (wb - wa) * tt;
							occTests++;
							if (Demo3D_PointOccluded(st, camPos, wq, -1, -1)) {
								occRejects++;
								continue; // arete CACHEE : on ne la previsualise pas
							}
							hbest = d;
							ha = (int32)ia;
							hb = (int32)ib;
						}
						if (st->pickDiag && occTests > 0)
							logger.Info("[PickDiag] survol loop cut : {0} candidats testes, {1} rejetes (caches)\n",
										occTests, occRejects);
						if (ha >= 0 && (ha != st->modalLoopA || hb != st->modalLoopB)) {
							st->modalLoopA = ha;
							st->modalLoopB = hb;
							st->modalDirty = true;
						}
					}
					// APERCU : UNIQUEMENT si un parametre a REELLEMENT change depuis la derniere
					// application (la comparaison porte sur la VALEUR, pas sur « la souris a
					// bouge ») -> aucune reconstruction inutile du mesh GPU.
					if (st->modalDirty && st->modalHasApplied && st->modalVal == st->modalAppliedVal &&
						st->modalSeg == st->modalAppliedSeg && st->modalLoopA == st->modalAppliedLoopA &&
						st->modalLoopB == st->modalAppliedLoopB)
						st->modalDirty = false; // rien n'a bouge : on ne reconstruit RIEN
					if (st->modalDirty) {
						st->modalDirty = false;
						Demo3D_ModalPreview(st, meshSysF);
					}
					// Pilote headless : le drag injecte doit s'etre DEROULE avant de confirmer /
					// d'annuler, sinon on ne prouverait rien de l'evolution de l'apercu.
					const int32 injEnd = st->modalInjDrag ? (st->modalInjFrames + 2) : 3;
					const bool autoConfirm = (st->modalEnvConfirm && st->modalFrames > injEnd);
					if (st->modalInjCancel && st->modalFrames > injEnd) {
						st->modalInjCancel = false;
						st->modalCancelPending = true;
						logger.Info("[Demo3D] NK_MODAL_CANCEL -> Echap synthetique envoye a l'op modale\n");
					}
					if (st->modalCancelPending) {
						st->modalCancelPending = false;
						Demo3D_ModalCancel(st, meshSysF);
					} else if (clickNow || autoConfirm) {
						Demo3D_ModalConfirm(st, meshSysF);
					}
					// L'operation modale CONSOMME la souris : ni pick, ni poignee de gizmo, ni
					// outil de selection. (Les DELTAS et la MOLETTE ont deja ete neutralises par
					// le verrou unique en amont ; ici on neutralise le CLIC, dernier canal.)
					clickNow = false;
					gin.leftPressed = false;
					gin.leftDown = false;
					nv = (int32)st->editRest.Size(); // la topologie vient peut-etre de changer
				}
				gin.shiftDown =
					NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
				gin.ctrlDown =
					NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl);
				gin.lockAxis = -1;
				if (st->editGizmo.IsDragging()) {
					if (NkInput.IsKeyDown(NkKey::NK_Key_X))
						gin.lockAxis = 0;
					else if (NkInput.IsKeyDown(NkKey::NK_Key_Y))
						gin.lockAxis = 1;
					else if (NkInput.IsKeyDown(NkKey::NK_Key_Z))
						gin.lockAxis = 2;
				}
				const bool wasDrag = st->editGizmo.IsDragging();
				st->editGizmo.Update(vt, gcount, gin);
				const bool grabbedHandle = (!wasDrag && st->editGizmo.IsDragging());

				// Clic qui n'a PAS attrapé une poignée -> pick VERTEX/EDGE/FACE en espace écran.
				// COUTEAU/BISECT armé : les 2 clics tracent la ligne -> plan de coupe.
				if (clickNow && !grabbedHandle && st->knifeArmed) {
					NkVec2f pc{gin.mouseX, gin.mouseY};
					if (!st->knifeHasP0) {
						st->knifeP0 = pc;
						st->knifeHasP0 = true;
					} else {
						auto rayOf = [&](NkVec2f s) -> NkVec3f {
							float32 nx = s.x / VW * 2.f - 1.f, ny = 1.f - s.y / VH * 2.f;
							NkVec3f d = fwd + rgt * (nx * thX) + upv * (ny * thY);
							float32 l = d.Len();
							return (l > 1e-6f) ? d * (1.f / l) : fwd;
						};
						NkVec3f d0 = rayOf(st->knifeP0), d1 = rayOf(pc), nrm = d0.Cross(d1);
						float32 l = nrm.Len();
						if (l > 1e-4f) {
							st->bisectPt = camPos;
							st->bisectN = nrm * (1.f / l);
							st->editBisectPending = true;
						}
						st->knifeArmed = false;
						st->knifeHasP0 = false;
					}
					st->editOverlayDirty = true;
				}
				// ── OUTILS DE SÉLECTION PAR ZONE (rectangle / lasso / cercle) ─────────
				// Traités AVANT le pick ponctuel : tant qu'un outil est actif, il consomme
				// le clic. Modificateurs façon Blender : Shift = ajouter, Ctrl = retirer.
				bool zoneToolConsumed = false;
				const bool altDown =
					NkInput.IsKeyDown(NkKey::NK_Key_Left_Alt) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Alt);
				if (st->selTool == 3) { // CERCLE modal : on peint tant que le bouton est tenu
					st->selX1 = gin.mouseX;
					st->selY1 = gin.mouseY;
					if (st->lastWheel != 0.f) {
						st->selCircleR += st->lastWheel * 6.f;
						st->selCircleR = NkMax(6.f, NkMin(400.f, st->selCircleR));
					}
					if (gin.leftDown) {
						const float32 cx = gin.mouseX, cy = gin.mouseY, r2 = st->selCircleR * st->selCircleR;
						Demo3D_SelectInZone(
							st, gin.ctrlDown ? 2 : 1, camPos,
							[&](float32 px, float32 py) { return (px - cx) * (px - cx) + (py - cy) * (py - cy) <= r2; },
							project);
					}
					zoneToolConsumed = true;
				} else if (clickNow && !grabbedHandle && !st->knifeArmed && !altDown &&
						   (st->selTool == 1 || gin.ctrlDown)) {
					// Démarre un tracé : RECTANGLE si armé par B, sinon LASSO (Ctrl+glisser).
					st->selDragging = true;
					st->selTool = (st->selTool == 1) ? 1 : 2;
					st->selX0 = st->selX1 = gin.mouseX;
					st->selY0 = st->selY1 = gin.mouseY;
					st->selLasso.Clear();
					st->selLasso.PushBack(NkVec2f{gin.mouseX, gin.mouseY});
					// Rectangle : Shift=ajouter, Ctrl=retirer. Lasso (déjà Ctrl) : Shift=retirer.
					st->selMode =
						(st->selTool == 1) ? (gin.shiftDown ? 1 : (gin.ctrlDown ? 2 : 0)) : (gin.shiftDown ? 2 : 1);
					zoneToolConsumed = true;
				}
				if (st->selDragging) {
					st->selX1 = gin.mouseX;
					st->selY1 = gin.mouseY;
					if (st->selTool == 2) {
						// Lasso : on n'ajoute un point que s'il s'éloigne (contour léger).
						const NkVec2f &lp = st->selLasso[(uint32)st->selLasso.Size() - 1];
						if (fabsf(lp.x - gin.mouseX) + fabsf(lp.y - gin.mouseY) > 3.f)
							st->selLasso.PushBack(NkVec2f{gin.mouseX, gin.mouseY});
					}
					if (!gin.leftDown) { // relâché -> on applique la zone
						if (st->selTool == 1) {
							const float32 x0 = NkMin(st->selX0, st->selX1), x1 = NkMax(st->selX0, st->selX1);
							const float32 y0 = NkMin(st->selY0, st->selY1), y1 = NkMax(st->selY0, st->selY1);
							Demo3D_SelectInZone(
								st, st->selMode, camPos,
								[&](float32 px, float32 py) { return px >= x0 && px <= x1 && py >= y0 && py <= y1; },
								project);
							logger.Info("[Demo3D] Selection RECTANGLE appliquee\n");
						} else if (st->selTool == 2 && st->selLasso.Size() >= 3) {
							Demo3D_SelectInZone(
								st, st->selMode, camPos,
								[&](float32 px, float32 py) { return Demo3D_PointInPoly(st->selLasso, px, py); },
								project);
							logger.Info("[Demo3D] Selection LASSO appliquee ({0} points)\n",
										(uint32)st->selLasso.Size());
						}
						st->selDragging = false;
						st->selTool = 0; // one-shot, comme Blender
						st->selLasso.Clear();
					}
					zoneToolConsumed = true;
				}

				// Pick sur la BASE (editRest/editIdx = editHE), même sous modificateurs -> on
				// sélectionne/édite la cage de base et le résultat modifié se recalcule.
				if (clickNow && !grabbedHandle && !st->knifeArmed && !zoneToolConsumed) {
					st->editOverlayDirty = true; // la sélection va changer -> reconstruire l'overlay
					const float32 mx = gin.mouseX, my = gin.mouseY;
					// TOGGLE façon Blender : on mémorise l'état AVANT le nettoyage pour savoir
					// si l'élément cliqué était DÉJÀ sélectionné -> dans ce cas le clic le
					// DÉSÉLECTIONNE (au lieu de le re-sélectionner). Shift+clic = toggle sans
					// vider le reste de la sélection.
					NkVector<uint8> prevSel = st->vertSel;
					auto wasSel = [&](uint32 i) {
						// Corps de la fonction locale.
						return i < (uint32)prevSel.Size() && prevSel[i] != 0;
					};
					if (!gin.shiftDown)
						for (int32 i = 0; i < nv; i++)
							st->vertSel[i] = 0;
					// Rayon curseur -> profondeurs d'ENTRÉE (near) et de SORTIE (far) dans le
					// mesh. Un sommet est "devant" (visible) s'il est dans la moitié NEAR
					// (depth < milieu). Test de PROFONDEUR (pas de normale) -> INDÉPENDANT de
					// l'orientation caméra (corrige "impossible de sélectionner selon l'angle").
					// ── VISIBILITE : OCCLUSION REELLE (remplace l'heuristique « moitie near ») ──
					// CAUSE RACINE du « sous certains angles, impossible de cliquer un sommet/une
					// arete pourtant visible » : on calculait les profondeurs d'ENTREE (tNear) et de
					// SORTIE (tFar) du rayon curseur dans le maillage, puis on ne gardait que les
					// elements situes dans la MOITIE AVANT (depth < (tNear+tFar)/2). Cette
					// heuristique n'est vraie que si la surface est ~perpendiculaire a la vue : sur
					// une face RASANTE (ou un maillage fin, ou un rayon qui frole la silhouette ->
					// tNear ~= tFar), la profondeur varie enormement d'un bout a l'autre de la face
					// et des sommets PARFAITEMENT VISIBLES tombaient derriere le plan median ->
					// rejetes. Idem pour le filtre « dos-camera » par NORMALE : un sommet de
					// SILHOUETTE a une normale ~perpendiculaire a la vue (produit scalaire ~= 0) et
					// basculait au hasard du bruit numerique.
					// MAINTENANT : le rayon curseur ne sert plus qu'au pick de FACE ; la visibilite
					// d'un candidat sommet/arete est testee par un VRAI lancer de rayon
					// camera -> candidat (les triangles INCIDENTS au candidat sont ignores, sans
					// quoi un sommet de silhouette serait occulte par sa propre face). Comme le test
					// ne tourne que sur les quelques candidats SOUS LE CURSEUR, il reste bon marche.
					const float32 rNdcX = mx / VW * 2.f - 1.f, rNdcY = 1.f - my / VH * 2.f;
					NkVec3f rDir = fwd + rgt * (rNdcX * thX) + upv * (rNdcY * thY);
					{
						float32 l = rDir.Len();
						if (l > 1e-6f)
							rDir = rDir * (1.f / l);
					}
					float32 tNear = 1e30f;
					// tFar / depthMid ne servent PLUS a filtrer : ils ne sont conserves que pour le
					// DIAGNOSTIC (NK_PICK_DIAG), afin de montrer noir sur blanc ce que l'ANCIENNE
					// heuristique « moitie near » aurait rejete.
					float32 tFar = -1e30f;
					int32 nearestTri = -1;
					for (uint32 t = 0; t + 2 < (uint32)st->editIdx.Size(); t += 3) {
						const NkVec3f v0 = worldV(st->editIdx[t]), v1 = worldV(st->editIdx[t + 1]),
									  v2 = worldV(st->editIdx[t + 2]);
						NkVec3f e1 = v1 - v0, e2 = v2 - v0, h = rDir.Cross(e2);
						float32 aa = e1.Dot(h);
						if (fabsf(aa) < 1e-7f)
							continue;
						float32 f = 1.f / aa;
						NkVec3f sv = camPos - v0;
						float32 u = f * sv.Dot(h);
						if (u < 0.f || u > 1.f)
							continue;
						NkVec3f q = sv.Cross(e1);
						float32 vv = f * rDir.Dot(q);
						if (vv < 0.f || u + vv > 1.f)
							continue;
						float32 tt = f * e2.Dot(q);
						if (tt > 1e-4f) {
							if (tt < tNear) {
								tNear = tt;
								nearestTri = (int32)t;
							}
							if (tt > tFar)
								tFar = tt;
						}
					}
					// Le point `w` est-il cache par une face ? `sa`/`sb` = indices a IGNORER
					// (les triangles qui touchent le candidat lui-meme). IMPLEMENTATION UNIQUE
					// (Demo3D_PointOccluded), partagee avec le SURVOL de l'anneau de loop cut.
					auto occluded = [&](NkVec3f w, int32 sa, int32 sb) -> bool {
						return Demo3D_PointOccluded(st, camPos, w, sa, sb);
					};
					// ── CANDIDATS : le plus proche du CURSEUR gagne (Blender), la PROFONDEUR ne
					//    sert qu'a departager les quasi-ex aequo (fenetre de 1.5 px).
					// AVANT : n'importe quel element dans le rayon l'emportait pourvu qu'il soit le
					// plus proche de la camera -> un sommet a 13 px battait celui pile sous le
					// curseur. Desormais l'ordre est : distance ecran, puis profondeur.
					static const int32 kMaxCand = 32;
					const float32 kTiePx = 1.5f;
					int32 cI[kMaxCand], cJ[kMaxCand];
					float32 cD[kMaxCand], cZ[kMaxCand];
					NkVec3f cP[kMaxCand];
					int32 nC = 0;
					// Insertion TRIEE par distance ecran croissante (tableau borne : on garde les
					// kMaxCand meilleurs). Zero STL, zero allocation.
					auto pushCand = [&](int32 ia, int32 ib, float32 d, float32 z, NkVec3f pw) {
						if (nC == kMaxCand && d >= cD[kMaxCand - 1])
							return;
						int32 pos = (nC < kMaxCand) ? nC : (kMaxCand - 1);
						if (nC < kMaxCand)
							nC++;
						while (pos > 0 && cD[pos - 1] > d) {
							cI[pos] = cI[pos - 1];
							cJ[pos] = cJ[pos - 1];
							cD[pos] = cD[pos - 1];
							cZ[pos] = cZ[pos - 1];
							cP[pos] = cP[pos - 1];
							pos--;
						}
						cI[pos] = ia;
						cJ[pos] = ib;
						cD[pos] = d;
						cZ[pos] = z;
						cP[pos] = pw;
					};
					// Parcourt les candidats tries et retient le PREMIER non occulte, puis, dans
					// la fenetre d'egalite, celui qui est le plus PROCHE DE LA CAMERA.
					auto electCand = [&](int32 &oa, int32 &ob) {
						oa = -1;
						ob = -1;
						float32 winD = 1e30f, winZ = 1e30f;
						for (int32 k = 0; k < nC; k++) {
							if (oa >= 0 && cD[k] > winD + kTiePx)
								break;
							if (occluded(cP[k], cI[k], cJ[k]))
								continue;
							if (oa < 0 || cZ[k] < winZ) {
								if (oa < 0)
									winD = cD[k];
								winZ = cZ[k];
								oa = cI[k];
								ob = cJ[k];
							}
						}
					};
					// VERTEX : rayon de pick en PIXELS ECRAN (constant, independant du zoom).
					const float32 kVertPx = 14.f;
					int32 bestV = -1, bestVdummy = -1;
					if (st->editSelMask & 1) {
						nC = 0;
						for (int32 i = 0; i < nv; i++) {
							NkVec3f w = worldV(i);
							float32 px, py;
							if (!project(w, px, py))
								continue;
							const float32 d = sqrtf((px - mx) * (px - mx) + (py - my) * (py - my));
							if (d < kVertPx)
								pushCand(i, i, d, (w - camPos).Len(), w);
						}
						if (st->pickDiag)
							logger.Info("[PickDiag] VERTEX : {0} candidat(s) dans {1} px\n", nC, kVertPx);
						electCand(bestV, bestVdummy);
					}
					// EDGE : distance ecran au SEGMENT ; le point teste pour l'occlusion est le
					// point de l'arete le plus proche du curseur (et non son milieu : sur une
					// arete longue et rasante, le milieu peut etre cache alors que le bout
					// cliquable est parfaitement visible).
					const float32 kEdgePx = 12.f;
					int32 bestEa = -1, bestEb = -1;
					if (st->editSelMask & 2) {
						nC = 0;
						for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size(); e += 2) {
							const int32 ia = (int32)st->editEdges[e], ib = (int32)st->editEdges[e + 1];
							if (ia >= nv || ib >= nv)
								continue;
							const NkVec3f wa = worldV(ia), wb = worldV(ib);
							float32 ax, ay, bx, by;
							if (!project(wa, ax, ay) || !project(wb, bx, by))
								continue;
							const float32 dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
							float32 tt = (l2 > 1e-6f) ? ((mx - ax) * dx + (my - ay) * dy) / l2 : 0.f;
							tt = tt < 0.f ? 0.f : (tt > 1.f ? 1.f : tt);
							const float32 qx = ax + tt * dx, qy = ay + tt * dy;
							const float32 d = sqrtf((mx - qx) * (mx - qx) + (my - qy) * (my - qy));
							if (d >= kEdgePx)
								continue;
							const NkVec3f pw = wa + (wb - wa) * tt;
							pushCand(ia, ib, d, (pw - camPos).Len(), pw);
						}
						if (st->pickDiag)
							logger.Info("[PickDiag] EDGE : {0} candidat(s) dans {1} px\n", nC, kEdgePx);
						electCand(bestEa, bestEb);
					}
					// FACE : le triangle le plus PROCHE touche par le rayon curseur (nearestTri).
					const int32 bestFt = (st->editSelMask & 4) ? nearestTri : -1;
					// PREUVE : verdict de l'ANCIENNE regle (« moitie near ») sur l'element elu.
					if (st->pickDiag) {
						const float32 depthMid = (tNear < 1e29f) ? 0.5f * (tNear + tFar) : 1e30f;
						if (bestV >= 0) {
							const float32 dep = (worldV(bestV) - camPos).Len();
							logger.Info("[PickDiag] sommet elu #{0} : profondeur={1} · plan median ancien={2} -> "
										"ANCIENNE REGLE = {3}\n",
										bestV, dep, depthMid, (dep < depthMid + 1e-3f) ? "gardait" : "REJETAIT (bug)");
						}
						if (bestEa >= 0) {
							const NkVec3f midw = (worldV(bestEa) + worldV(bestEb)) * 0.5f;
							const float32 dep = (midw - camPos).Len();
							logger.Info("[PickDiag] arete elue ({0},{1}) : profondeur milieu={2} · plan median "
										"ancien={3} -> ANCIENNE REGLE = {4}\n",
										bestEa, bestEb, dep, depthMid,
										(dep < depthMid + 1e-3f) ? "gardait" : "REJETAIT (bug)");
						}
					}
					if (st->pickDiag)
						logger.Info("[PickDiag] clic ({0},{1}) -> vertex={2} arete=({3},{4}) face(tri)={5}\n", mx, my,
									bestV, bestEa, bestEb, bestFt);
					// Élection PAR PRIORITÉ façon Blender : vertex (près d'un sommet) > arête
					// (près d'une arête) > face (rayon). Chacun n'est retenu que dans son seuil.
					// ── ALT+CLIC : BOUCLE (edge loop / face loop) façon Blender ──────
					// Alt+clic sur une ARÊTE -> toute la boucle d'arêtes ; sur une FACE ->
					// l'anneau de faces. Shift+Alt+clic ajoute à la sélection existante.
					// Ce parcours n'est possible que grâce à la SOUDURE topologique.
					bool loopDone = false;
					if (altDown && (bestEa >= 0 || bestFt >= 0)) {
						uint32 la = 0, lb = 0;
						bool faceLoop = false, ok = false;
						if (bestEa >= 0) { // une arête est sous le curseur -> edge loop
							la = (uint32)bestEa;
							lb = (uint32)bestEb;
							ok = true;
						} else { // sinon la face touchée -> anneau de faces
							renderer::NkEmId f = Demo3D_FaceOfTri(st, (uint32)bestFt / 3u);
							NkVector<renderer::NkEmId> fvl;
							if (f != renderer::NK_EM_INVALID)
								st->editHE.GetFaceVerts(f, fvl);
							if (fvl.Size() >= 2) {
								la = fvl[0];
								lb = fvl[1];
								faceLoop = true;
								ok = true;
							}
						}
						if (ok) {
							Demo3D_SelectLoop(st, la, lb, faceLoop, gin.shiftDown);
							loopDone = true;
						}
					}
					if (loopDone) {
						// sélection déjà posée + normalisée par Demo3D_SelectLoop
					} else if (bestV >= 0) {
						// Déjà sélectionné -> DÉSÉLECTION (toggle), sinon sélection.
						const uint8 on = wasSel((uint32)bestV) ? (uint8)0 : (uint8)1;
						st->vertSel[bestV] = on;
						st->editActiveVert = on ? bestV : -1; // actif = dernier sélectionné (blanc)
						// Un clic sur un SOMMET périme l'arête et la face actives : garder
						// un ancien élément actif d'un autre type ferait cohabiter deux
						// « références » blanches et on ne saurait plus laquelle fait foi.
						st->editActiveEdgeA = st->editActiveEdgeB = -1;
						st->editActiveFace = -1;
					} else if (bestEa >= 0) {
						// Une arête est « déjà sélectionnée » si ses DEUX extrémités l'étaient.
						const uint8 on = (wasSel((uint32)bestEa) && wasSel((uint32)bestEb)) ? (uint8)0 : (uint8)1;
						st->vertSel[bestEa] = on;
						st->vertSel[bestEb] = on;
						st->editActiveVert = on ? bestEb : -1;
						st->editActiveEdgeA = on ? bestEa : -1;
						st->editActiveEdgeB = on ? bestEb : -1;
						st->editActiveFace = -1;
					} else if (bestFt >= 0) {
						// FACE N-GON : triangle touché -> sa face n-gon (quadify) -> tous ses sommets.
						// Face « déjà sélectionnée » = TOUS ses sommets l'étaient (même convention
						// que le remplissage orange) -> le clic la vide.
						renderer::NkEmId f = Demo3D_FaceOfTri(st, (uint32)bestFt / 3u);
						NkVector<renderer::NkEmId> fv;
						if (f != renderer::NK_EM_INVALID) {
							st->editHE.GetFaceVerts(f, fv);
						} else {
							fv.PushBack(st->editIdx[bestFt]);
							fv.PushBack(st->editIdx[bestFt + 1]);
							fv.PushBack(st->editIdx[bestFt + 2]);
						}
						bool allWere = fv.Size() > 0;
						for (uint32 k = 0; k < (uint32)fv.Size(); k++)
							if (!wasSel(fv[k]))
								allWere = false;
						const uint8 on = allWere ? (uint8)0 : (uint8)1;
						for (uint32 k = 0; k < (uint32)fv.Size(); k++) {
							st->vertSel[fv[k]] = on;
							if (on)
								st->editActiveVert = (int32)fv[k];
						}
						if (!on)
							st->editActiveVert = -1;
						// La FACE active est l'identifiant n-gon, pas le triangle touché :
						// une face quadrangulaire couvre deux triangles, et retenir le
						// triangle ferait clignoter l'actif selon la moitié cliquée.
						st->editActiveFace = (on && f != renderer::NK_EM_INVALID) ? (int32)f : -1;
						st->editActiveEdgeA = st->editActiveEdgeB = -1;
					}
					// Sélection étendue à tous les sommets COÏNCIDENTS : sans ça, le coin retenu
					// peut appartenir à une face qui tourne le dos à la caméra -> son marqueur
					// serait masqué et le sommet paraîtrait NON sélectionné (régression vue par
					// l'auteur). Après propagation, au moins une copie visible passe en orange.
					Demo3D_NormalizeSel(st);
					// L'ACTIF (marqueur BLANC) doit lui aussi être une copie VISIBLE : on le
					// recale sur le sommet coïncident dont la normale fait face à la caméra.
					if (st->editActiveVert >= 0 && st->editActiveVert < nv) {
						const NkVec3f aw = worldV(st->editActiveVert);
						const NkVec3f orgA = st->editAnchor * NkVec3f{0.f, 0.f, 0.f};
						for (int32 i = 0; i < nv; i++) {
							if (!st->vertSel[i] || (worldV(i) - aw).Len() > 1e-4f)
								continue;
							const NkVec3f nW = (st->editAnchor * st->editRest[i].normal) - orgA;
							if (nW.Dot(camPos - aw) > 0.f) {
								st->editActiveVert = i;
								break;
							}
						}
					}
					// L'ACTIF ne doit jamais rester « fantôme » : s'il vient d'être désélectionné
					// (ou n'existe plus), on retombe sur le dernier sommet encore sélectionné.
					if (st->editActiveVert < 0 || st->editActiveVert >= nv || !st->vertSel[st->editActiveVert]) {
						st->editActiveVert = -1;
						for (int32 i = nv - 1; i >= 0; i--)
							if (st->vertSel[i]) {
								st->editActiveVert = i;
								break;
							}
					}
				}
				// Garder la cible-0 sélectionnée pour que les poignées s'affichent.
				if (selCnt > 0 && !st->editGizmo.IsDragging())
					st->editGizmo.SelectAll();

				// Début de drag -> snapshot du pré-état (positions AVANT déplacement) pour l'undo.
				if (!st->editWasDragging && st->editGizmo.IsDragging() && selCnt > 0) {
					Demo3D_PushSel(st);
					st->editDragSnap = st->editHE;
					st->editDragSnapValid = true;
				}
				// Drag : applique la transform de groupe aux verts sélectionnés, AUTOUR DU
				// POINT DE PIVOT courant (façon Blender). ApplyAbout() recompose le décalage
				// utilisateur (translation + rotation + échelle) autour d'un point MONDE
				// arbitraire -> un seul chemin pour les 5 modes.
				if ((st->editGizmo.IsDragging() || st->editForceXform) && selCnt > 0) {
					// ORIGINES INDIVIDUELLES : chaque FACE entièrement sélectionnée est
					// transformée autour de SON PROPRE barycentre. Un sommet partagé par
					// plusieurs faces sélectionnées prend la MOYENNE de leurs centres (cas
					// des coins soudés) ; un sommet sélectionné n'appartenant à AUCUNE face
					// entièrement sélectionnée (sélection de sommets/arêtes isolés) retombe
					// sur le pivot commun — limite honnête, Blender y utilise ses « îlots ».
					const bool individual = (editPivotMode == renderer::NkGizmo3D::PIVOT_INDIVIDUAL);
					NkVector<NkVec3f> indOrg;
					NkVector<uint32> indCnt;
					if (individual) {
						indOrg.Resize((uint32)nv);
						indCnt.Resize((uint32)nv);
						for (int32 i = 0; i < nv; i++) {
							indOrg[(uint32)i] = {0.f, 0.f, 0.f};
							indCnt[(uint32)i] = 0;
						}
						NkVector<renderer::NkEmId> fvi;
						for (uint32 f = 0; f < (uint32)st->editHE.faces.Size(); f++) {
							if (!st->editHE.faces[f].alive)
								continue;
							fvi.Clear();
							st->editHE.GetFaceVerts(f, fvi);
							const uint32 fn = (uint32)fvi.Size();
							if (fn < 2)
								continue;
							bool allSel = true;
							for (uint32 k = 0; k < fn && allSel; k++)
								if (fvi[k] >= (uint32)st->vertSel.Size() || !st->vertSel[fvi[k]])
									allSel = false;
							if (!allSel)
								continue;
							NkVec3f fc{0.f, 0.f, 0.f};
							for (uint32 k = 0; k < fn; k++)
								fc = fc + worldV((int32)fvi[k]);
							fc = fc * (1.f / (float32)fn);
							for (uint32 k = 0; k < fn; k++) {
								const uint32 vi = fvi[k];
								if (vi < (uint32)nv) {
									indOrg[vi] = indOrg[vi] + fc;
									indCnt[vi]++;
								}
							}
						}
					}
					const NkMat4f Gcommon = st->editGizmo.ApplyAbout(0, pivotW);
					for (int32 i = 0; i < nv; i++) {
						st->editLive[i] = st->editRest[i];
						if (!st->vertSel[i])
							continue;
						if (individual && indCnt[(uint32)i] > 0) {
							const NkVec3f O = indOrg[(uint32)i] * (1.f / (float32)indCnt[(uint32)i]);
							st->editLive[i].pos = st->editAnchorInv * (st->editGizmo.ApplyAbout(0, O) * worldV(i));
						} else
							st->editLive[i].pos = st->editAnchorInv * (Gcommon * worldV(i));
					}
					// Update rapide du mesh solide seulement s'il est 1:1 avec la cage (ni
					// modificateur, ni coins dédoublés par l'ombrage FLAT) : sinon le solide a un
					// AUTRE nombre de sommets -> on laisse la cage bouger et le solide se recale en
					// fin de drag. L'overlay (cage) suit toujours via editLive.
					if (meshSysF && st->editDisplay1to1)
						meshSysF->UpdateVertices(st->editMesh, st->editLive.Data(), (uint32)nv);
					st->editOverlayDirty = true; // positions changées -> overlay suit le mesh
				}
				// Fin de drag -> baker les positions dans l'AUTORITÉ editHE + RECALCUL des
				// normales (la surface a changé -> l'éclairage suit). Topologie inchangée
				// -> pas de re-triangulation, juste positions+normales.
				if (st->editWasDragging && !st->editGizmo.IsDragging()) {
					const uint32 hv = st->editHE.VertCount();
					for (int32 i = 0; i < nv; i++) {
						st->editRest[i] = st->editLive[i];
						if ((uint32)i < hv)
							st->editHE.verts[i].pos = st->editLive[i].pos;
					}
					st->editHE.RecomputeNormals();
					for (int32 i = 0; i < nv && (uint32)i < hv; i++)
						st->editRest[i].normal = st->editHE.verts[i].normal;
					st->editLive = st->editRest;
					// Mesh d'affichage 1:1 : update rapide. Sinon (modificateurs / coins dédoublés
					// par l'ombrage FLAT) : régénérer -> le résultat affiché se recale sur les
					// nouvelles positions de la base.
					if (st->editDisplay1to1) {
						if (meshSysF)
							meshSysF->UpdateVertices(st->editMesh, st->editLive.Data(), (uint32)nv);
					} else if (meshSysF) {
						Demo3D_SyncFromHE(st, meshSysF);
					}
					st->editGizmo.ResetSelected();
					st->editOverlayDirty = true;
					// Enregistre le déplacement dans l'historique (pré-état snapshoté au début)
					// ET comme commande Move (donnée rejouable : delta par sommet déplacé).
					if (st->editDragSnapValid) {
						st->editHistory.Commit(st->editDragSnap);
						renderer::NkMeshEditCommand mc;
						mc.op = renderer::NkMeshEditOp::NK_MeshEditOp_Move;
						const uint32 hv = st->editHE.VertCount(), bv = st->editDragSnap.VertCount();
						for (uint32 i = 0; i < hv && i < bv; ++i) {
							NkVec3f d = st->editHE.verts[i].pos - st->editDragSnap.verts[i].pos;
							if (d.x != 0.f || d.y != 0.f || d.z != 0.f) {
								mc.selection.PushBack(i);
								mc.moveDeltas.PushBack(d);
							}
						}
						if (mc.selection.Size() > 0)
							st->editRecorder.Push(mc);
						st->editDragSnapValid = false;
					}
				}
				st->editWasDragging = st->editGizmo.IsDragging();

				// Dessin du mesh édité à son ancre (les vertices sont en espace LOCAL).
				// ⚠ dc.aabb doit être en espace MONDE : NkRender3D::Submit() frustum-cull le
				// draw call avec camera.IsAABBVisible(dc.aabb) SANS lui appliquer dc.transform
				// (comme tous les autres draw calls de la démo, qui passent déjà du monde).
				// Une AABB LOCALE ici décrivait une boîte au voisinage de l'ORIGINE : sur un
				// objet éloigné (colonne #18 en (1,1,4)) le mesh était cullé dès que l'origine
				// sortait du champ -> cage + marqueurs visibles (dessinés en debug, non cullés)
				// mais AUCUNE surface solide. On transforme donc les 8 coins de l'AABB locale
				// par l'ancre, fusionnés avec la position live des sommets (déformation en cours
				// de drag, où le mesh GPU est mis à jour sans repasser par Demo3D_SyncFromHE).
				{
					NkDrawCall3D dc;
					dc.mesh = st->editMesh;
					dc.transform = st->editAnchor;
					NkVec3f amin{1e30f, 1e30f, 1e30f}, amax{-1e30f, -1e30f, -1e30f};
					auto growW = [&](NkVec3f w) {
						amin.x = NkMin(amin.x, w.x);
						amin.y = NkMin(amin.y, w.y);
						amin.z = NkMin(amin.z, w.z);
						amax.x = NkMax(amax.x, w.x);
						amax.y = NkMax(amax.y, w.y);
						amax.z = NkMax(amax.z, w.z);
					};
					const NkVec3f lmn = st->editLocalMin, lmx = st->editLocalMax;
					for (int32 c = 0; c < 8; c++)
						growW(st->editAnchor *
							  NkVec3f{(c & 1) ? lmx.x : lmn.x, (c & 2) ? lmx.y : lmn.y, (c & 4) ? lmx.z : lmn.z});
					for (int32 i = 0; i < nv; i++)
						growW(st->editAnchor * st->editLive[i].pos);
					dc.aabb = {amin, amax};
					dc.tint = effTint(st->editObjTint); // matériau de l'objet (gris en SOLID/WIREFRAME)
					dc.metallic = st->editObjMetallic;
					dc.roughness = st->editObjRoughness;
					r3d->Submit(dc);
				}

				// ── Overlay d'édition PERSISTANT (batch GPU) ───────────────────────────
				// Reconstruit SEULEMENT quand ça change (entrée/sélection/drag/mode/xray).
				// L'orbite caméra ne reconstruit RIEN : le GPU redessine les buffers gardés
				// -> fluide même sur mesh dense. Occlusion = depth-test (X-ray OFF) ; offset
				// le long de la NORMALE (indépendant caméra) pour vaincre le z-fighting.
				if (st->editOverlayDirty) {
					st->editOverlayDirty = false;
					auto liveW = [&](int32 i) {
						// Corps de la fonction locale.
						return st->editAnchor * st->editLive[i].pos;
					};
					auto normW = [&](int32 i) -> NkVec3f {
						NkVec3f nW = (st->editAnchor * (st->editLive[i].pos + st->editLive[i].normal)) - liveW(i);
						float32 l = nW.Len();
						return (l > 1e-6f) ? nW * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
					};
					// Rayon monde (dimensionne points + offset).
					NkVec3f bmin{1e30f, 1e30f, 1e30f}, bmax{-1e30f, -1e30f, -1e30f};
					for (int32 i = 0; i < nv; i++) {
						NkVec3f w = liveW(i);
						bmin.x = NkMin(bmin.x, w.x);
						bmin.y = NkMin(bmin.y, w.y);
						bmin.z = NkMin(bmin.z, w.z);
						bmax.x = NkMax(bmax.x, w.x);
						bmax.y = NkMax(bmax.y, w.y);
						bmax.z = NkMax(bmax.z, w.z);
					}
					float32 rad = (bmax - bmin).Len() * 0.5f;
					if (rad < 1e-4f)
						rad = 1.f;
					const float32 dotS = rad * 0.012f; // demi-taille des points (monde)
					// Plus de décalage le long de la normale : cage/points/faces sont
					// COPLANAIRES à la surface. Le depth-bias des pipelines (lignes + fill)
					// évite le z-fighting -> tout COLLE au modèle (pas de flottement).
					auto pushV = [&](NkVector<float> &A, NkVec3f p, NkVec4f c) {
						A.PushBack(p.x);
						A.PushBack(p.y);
						A.PushBack(p.z);
						A.PushBack(c.x);
						A.PushBack(c.y);
						A.PushBack(c.z);
						A.PushBack(c.w);
					};
					// Palette Blender Edit Mode : cage NOIRE fine, sélection JAUNE-ORANGE VIF.
					const NkVec4f cageCol = nkentseu::renderer::NkEditOverlayStyle::Edge(); // arête non sélectionnée
					const NkVec4f selEdgeCol =
						nkentseu::renderer::NkEditOverlayStyle::SelectedEdge(); // arête sélectionnée (vif)
					const NkVec4f actVertCol =
						nkentseu::renderer::NkEditOverlayStyle::Active(); // extrémité = sommet ACTIF
					// ── P0 — CAGE = ARÊTES RÉELLES DU N-GON ──────────────────────────────
					// st->editEdges vient de NkEditMesh::GetUniqueEdges (topologie demi-arête,
					// chaque arête UNE SEULE FOIS, arêtes internes dissoutes par Quadify
					// exclues). On ne dessine JAMAIS les arêtes des triangles de RENDU : sur
					// un quad la diagonale de triangulation n'existe pas (cube = 12 arêtes,
					// pas 18), exactement comme Blender.
					// ⚠ PLUS AUCUN décalage géométrique de la cage. Il valait rad * 0.0035 le long de
					// la radiale depuis le centre de la bbox, donc PROPORTIONNEL À LA TAILLE de
					// l'objet : sur la colonne #18 (bbox monde 0.3 x 2 x 0.3 -> rayon 2.05) il faisait
					// 0.0072 alors que la demi-épaisseur n'est que de 0.3 — soit 2,4 % de décollement
					// latéral : la cage ne suivait donc pas exactement la silhouette. Pire, marqueurs de
					// sommets et remplissage de face sont tracés SANS ce décalage -> les trois ne
					// coïncidaient pas. Le z-fighting est déjà traité côté pipeline par le depth-bias des
					// passes overlay (« DebugLine » / « DebugTriFill » : depthBiasConst = depthBiasSlope
					// = -1.5). Cage, marqueurs et fill sont maintenant STRICTEMENT coplanaires à la
					// surface -> tout COLLE au modèle, exactement comme dans Blender.
					auto liftW = [&](int32 i) {
						// Corps de la fonction locale.
						return liveW(i);
					};
					(void)normW;
					NkVector<float> L;
					L.Reserve((uint32)st->editEdges.Size() * 7);
					// Passe 0 = arêtes non sélectionnées, passe 1 = sélectionnées (tracées
					// APRÈS -> elles gagnent le z-fight et restent franches).
					for (int32 pass = 0; pass < 2; pass++) {
						for (uint32 e = 0; e + 1 < (uint32)st->editEdges.Size(); e += 2) {
							const uint32 a = st->editEdges[e], b = st->editEdges[e + 1];
							if (a >= (uint32)st->vertSel.Size() || b >= (uint32)st->vertSel.Size())
								continue;
							// ── COULEUR PAR EXTRÉMITÉ (interpolation, façon Blender) ──────
							// Le buffer de lignes porte une couleur PAR SOMMET (pos3 + rgba4) :
							// le GPU interpole donc le long de l'arête, sans surcoût ni
							// découpage en segments. Effet : une arête dont UNE SEULE extrémité
							// est sélectionnée apparaît en DÉGRADÉ orange -> noir (« arête
							// semi-sélectionnée ») ; avec ses DEUX extrémités sélectionnées elle
							// est entièrement orange (cas « arête sélectionnée » du flushing) ;
							// sans aucune, elle reste noire. Le sommet ACTIF tire vers le BLANC.
							const bool selA = (st->vertSel[a] != 0), selB = (st->vertSel[b] != 0);
							const bool any = (selA || selB);
							if (any != (pass == 1))
								continue; // passe 0 = arêtes neutres, passe 1 = arêtes touchées
							// ARÊTE ACTIVE : blanche sur TOUTE sa longueur, pas seulement à
							// l'extrémité. Un dégradé n'aurait pas dit « cette arête est la
							// référence » mais « cette extrémité est le sommet actif » — deux
							// informations différentes qu'il ne faut pas confondre.
							const bool actE = (st->editActiveEdgeA >= 0 &&
											   (((int32)a == st->editActiveEdgeA && (int32)b == st->editActiveEdgeB) ||
												((int32)a == st->editActiveEdgeB && (int32)b == st->editActiveEdgeA)));
							auto vcol = [&](uint32 v, bool s) {
								if (actE)
									return actVertCol; // arête ACTIVE -> blanche entièrement
								if (s && (int32)v == st->editActiveVert)
									return actVertCol; // extrémité ACTIVE -> blanc
								return s ? selEdgeCol : cageCol;
							};
							pushV(L, liftW((int32)a), vcol(a, selA));
							pushV(L, liftW((int32)b), vcol(b, selB));
						}
					}
					r3d->SetEditOverlayLines(L.Empty() ? nullptr : L.Data(), (uint32)(L.Size() / 7));
					// POINTS : marqueurs de vertices en SPRITE ÉCRAN-CONSTANT (taille en pixels
					// fixe quel que soit le zoom, façon Blender). Chaque point = un quad dont
					// chaque sommet porte {centre monde, coin en PIXELS, couleur} (9 floats) ;
					// le vertex shader billboarde en espace écran. Mode VERTEX actif seulement.
					(void)dotS;
					// Les marqueurs de VERTICES / centres de face NE passent PLUS par l'overlay
					// point-sprite (rendu « carré CREUX / crochet d'angle » peu fiable, surtout en
					// DX12). Ils sont dessinés en QUADS PLEINS face-caméra via DrawDebugTriangle (MÊME
					// chemin overlay no-depth que le gizmo solide -> correct OpenGL ET DX12), plus bas,
					// chaque frame, hors du batch persistant. On vide donc le batch de points.
					r3d->SetEditOverlayPoints(nullptr, 0);
					// Le REMPLISSAGE des faces sélectionnées ne passe plus par ce batch
					// persistant : il est tracé chaque frame en DrawDebugTriangle (même
					// chemin que les marqueurs, validé DX12 + GL) — cf. bloc ci-dessous.
					r3d->SetEditOverlayTris(nullptr, 0);
					r3d->SetEditOverlayXray(st->editXray);
				}
				// ── DIAG (NK_DIAG_BIGTRI=1) : détecte les triangles d'overlay qui EXPLOSENT
				// à l'écran (« carrés blancs »). Projette les 3 sommets et loggue tout
				// triangle dont la bbox écran dépasse le seuil (px) ou dont un sommet est
				// derrière le plan near. Purement diagnostique, coût nul si l'env est absent.
				static int32 gDiagBig = -2;
				if (gDiagBig == -2) {
					const char *dv = getenv("NK_DIAG_BIGTRI");
					gDiagBig = (dv && dv[0] && dv[0] != '0') ? atoi(dv) : 0;
				}
				auto diagTri = [&](const char *tag, NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f col) {
					if (!gDiagBig)
						return;
					float32 mnx = 1e30f, mny = 1e30f, mxx = -1e30f, mxy = -1e30f;
					int32 behind = 0;
					const NkVec3f P[3] = {a, b, c};
					for (int32 k = 0; k < 3; k++) {
						const NkVec3f v = P[k] - camPos;
						const float32 zc = v.Dot(fwd);
						if (zc <= 1e-3f) {
							behind++;
							continue;
						}
						const float32 sx = (0.5f + (v.Dot(rgt) / (zc * thX)) * 0.5f) * VW;
						const float32 sy = (0.5f - (v.Dot(upv) / (zc * thY)) * 0.5f) * VH;
						mnx = NkMin(mnx, sx);
						mny = NkMin(mny, sy);
						mxx = NkMax(mxx, sx);
						mxy = NkMax(mxy, sy);
					}
					const float32 w = (mxx > mnx) ? (mxx - mnx) : 0.f, h = (mxy > mny) ? (mxy - mny) : 0.f;
					if (behind > 0 || w > (float32)gDiagBig || h > (float32)gDiagBig)
						logger.Info("[DIAG] {0} behind={1} bbox={2}x{3} col=({4},{5},{6},{7}) a=({8},{9},{10})\n", tag,
									behind, w, h, col.x, col.y, col.z, col.w, a.x, a.y, a.z);
				};
				// ── P1 — REMPLISSAGE ORANGE TRANSLUCIDE DES FACES SÉLECTIONNÉES ────────
				// Façon Blender : TOUTE la surface de la face sélectionnée est teintée (pas
				// un simple point au centre). On triangule la face N-GON en éventail sur sa
				// VRAIE boucle (editHE), pas sur les triangles de rendu, et on trace via
				// DrawDebugTriangle. overlay=false -> pipeline « DebugTriFill » (LESS_EQUAL +
				// biais négatif, sans écriture de profondeur) : le fill colle à la surface et
				// reste occlus par la géométrie devant. X-ray -> overlay=true (voir à travers).
				// Une face est sélectionnée si TOUS ses sommets le sont (convention Blender) :
				// le fill apparaît donc aussi en mode VERTEX/EDGE, comme dans Blender.
				{
					auto liveWf = [&](int32 i) {
						// Corps de la fonction locale.
						return st->editAnchor * st->editLive[i].pos;
					};
					const NkVec4f faceFill = nkentseu::renderer::NkEditOverlayStyle::FaceRemplissage();
					const uint32 fcntF = (uint32)st->editHE.faces.Size();
					NkVector<renderer::NkEmId> fvf;
					for (uint32 f = 0; f < fcntF; f++) {
						if (!st->editHE.faces[f].alive)
							continue;
						fvf.Clear();
						st->editHE.GetFaceVerts(f, fvf);
						const uint32 fn = (uint32)fvf.Size();
						if (fn < 3)
							continue; // arête fil : pas de surface
						bool allSel = true;
						for (uint32 k = 0; k < fn && allSel; k++) {
							const uint32 vi = fvf[k];
							if (vi >= (uint32)st->vertSel.Size() || !st->vertSel[vi] ||
								vi >= (uint32)st->editLive.Size())
								allSel = false;
						}
						if (!allSel)
							continue;
						const NkVec3f p0 = liveWf((int32)fvf[0]);
						for (uint32 k = 1; k + 1 < fn; k++) { // éventail sur la boucle n-gon
							diagTri("facefill", p0, liveWf((int32)fvf[k]), liveWf((int32)fvf[k + 1]), faceFill);
							r3d->DrawDebugTriangle(p0, liveWf((int32)fvf[k]), liveWf((int32)fvf[k + 1]), faceFill, 0.f,
												   st->editXray);
						}
					}
				}
				// ── Marqueurs VERTEX / centre-de-FACE façon Blender : petits QUADS PLEINS ──────
				// Carré PLEIN (2 triangles) face-caméra, taille ÉCRAN-CONSTANTE (~3 px de côté),
				// via DrawDebugTriangle en overlay no-depth (même chemin que le gizmo solide ->
				// rendu identique OpenGL / DX12). Non sél. = sombre, sél. = orange, actif = blanc ;
				// PLEIN dans tous les cas (fin liseré sombre dessous pour la lisibilité). Rendu
				// chaque frame (suit la caméra pour rester écran-constant).
				// ── CROCHET : LES MEMES COMPTEURS QUE DANS LE MODELEUR ────────────
				// ⚠️ ILS EXISTENT POUR UNE COMPARAISON, PAS POUR UN DIAGNOSTIC LOCAL.
				//    Rodolf a valide CE dessin-ci et refuse celui du modeleur. Or les deux
				//    sites sont le meme code porte : tant que la meme mesure n'a pas couru
				//    des deux cotes, on ne peut designer aucun des deux comme fautif.
				//    `NK_MARQ_PROBE=1`.
				static const bool nkMarqProbe = []() {
					const char *v = getenv("NK_MARQ_PROBE");
					return v && v[0] && v[0] != '0';
				}();
				static uint32 nkMarqFrame = 0u;
				uint32 nkMarqTri = 0u, nkMarqCull = 0u, nkMarqPts = 0u, nkGizmoTri = 0u;
				{
					auto liveWv = [&](int32 i) {
						// Corps de la fonction locale.
						return st->editAnchor * st->editLive[i].pos;
					};
					// ── L'ADRESSE ECRAN DE CHAQUE MARQUEUR TRACE ────────────────────
					// ⚠️ C'EST LA MESURE QUI MANQUAIT, ET ELLE REMPLACE UN RAPPORT DE
					//    PIXELS BRUITE. Compter des pixels de marqueur dans une boite
					//    confond deux effets : les sommets ECARTES par le filtre
					//    d'orientation (legitime, ~la moitie d'un cube) et les
					//    marqueurs ROGNES par la surface (le defaut). Le rapport
					//    62/123 de l'etalon vaut 50 % -- exactement ce que la seule
					//    moitie face-camera donnerait : le chiffre ne dit RIEN du
					//    rognage. En publiant les ADRESSES des marqueurs reellement
					//    traces, on va voir a chacune si elle est entiere : le verdict
					//    devient discret, « 8 entiers sur 12 traces ».
					// ⚠️ CECI N'EST VALIDE QUE PARCE QUE LA CAMERA EST FIGEE
					//    (NK_FIX_CAM). Sans cela, les adresses imprimees a une image
					//    ne vaudraient pas pour l'image capturee. C'etait le
					//    prealable, et c'est pour ca qu'il etait non negociable.
					auto marqTrace = [&](int32 i, int32 etat, NkVec3f wp, float32 demiPx) {
						if (!nkMarqProbe || nkMarqFrame != 1u)
							return;
						const NkVec3f vv = wp - camPos;
						const float32 zc = vv.Dot(fwd);
						if (zc <= 1e-3f)
							return;
						const float32 sx = (0.5f + (vv.Dot(rgt) / (zc * thX)) * 0.5f) * VW + (0.f);
						const float32 sy = (0.5f - (vv.Dot(upv) / (zc * thY)) * 0.5f) * VH + (0.f);
						logger.Info("[MARQPOS] i={0} etat={1} x={2} y={3} demi={4}\n", i, etat, (int32)(sx + 0.5f),
									(int32)(sy + 0.5f), demiPx);
					};
					// Les marqueurs sont tracés SANS depth-test (fiabilité DX12) : sans filtre,
					// on verrait aussi ceux du DOS du modèle « à travers ». Blender ne les montre
					// qu'en X-ray. Filtre d'orientation : un marqueur dont la normale tourne le
					// dos à la caméra est caché (X-ray OFF), gardé (X-ray ON).
					const NkVec3f orgW = st->editAnchor * NkVec3f{0.f, 0.f, 0.f};
					auto facingCam = [&](NkVec3f w, NkVec3f nLocal) {
						if (st->editXray)
							return true;
						const NkVec3f nW = (st->editAnchor * nLocal) - orgW;
						return nW.Dot(camPos - w) > 0.f;
					};
					// px (demi-côté écran) -> demi-taille MONDE à la profondeur du point.
					const float32 pxToWorld = (2.f * thY) / VH;
					auto fillQuad = [&](NkVec3f w, float32 halfPx, NkVec4f col) {
						float32 d = (w - camPos).Dot(fwd);
						if (d < 1e-3f)
							d = 1e-3f;
						const float32 h = halfPx * pxToWorld * d;
						// ── LE DECALAGE VERS LA CAMERA ─────────────────────────────────
						// ⚠️ MESURE AVANT CORRECTIF, adresse par adresse : rayon X eteint,
						//    5 marqueurs ENTIERS sur 7 -- un rogne a 7 px sur ~13, un ABSENT
						//    a 0 px, avale par la surface. Un quad face-camera centre
						//    EXACTEMENT sur le sommet plonge pour moitie dans le volume, et
						//    cette moitie perd le test de profondeur. Le biais de
						//    rasterisation (-1,5) n'y peut rien : il decale la profondeur DU
						//    FRAGMENT, pas la POSITION du quad.
						// Deux proprietes font que c'est un correctif et non une triche :
						//   - le decalage est une FRACTION de la demi-taille MONDE `h`, donc
						//     il grandit avec la distance exactement comme le quad : pas de
						//     flottement de loin, pas d'enfoncement de pres ;
						//   - il suit le RAYON DE VUE, donc la projection ecran ne bouge pas
						//     et le marqueur reste centre sur son sommet.
						// ⚠️ ET IL RESTE PETIT. Un decalage large ferait surgir le coin
						//    OCCULTE : ce ne serait plus un decalage mais une desactivation du
						//    test de profondeur, et l'utilisateur selectionnerait un sommet
						//    qu'il ne voit pas. Blender ne le montre pas (capture 053421 :
						//    7 coins sur 8). Le banc exige les DEUX : 7 entiers sur 7, ET
						//    toujours 7 adresses tracees, pas 8.
						{
							const NkVec3f vers = camPos - w;
							const float32 l2 = vers.Dot(vers);
							if (l2 > 1e-12f)
								w = w + vers * ((nkentseu::renderer::NkEditOverlayStyle::kShiftTowardCamera * h) /
												sqrtf(l2));
						}
						const NkVec3f rx = rgt * h, uy = upv * h;
						const NkVec3f c00 = w - rx - uy, c10 = w + rx - uy, c11 = w + rx + uy, c01 = w - rx + uy;
						// ⚠ OVERLAY vs DEPTH : les marqueurs suivent le X-RAY, exactement comme
						// le remplissage de face. X-ray OFF -> depth-test : le marqueur est
						// OCCLUS par ce qui est devant (autre objet de la scène, ou le modèle
						// lui-même). X-ray ON -> no-depth : on voit à travers (façon Blender).
						// Le GIZMO, lui, reste no-depth dans TOUS les cas (dessiné plus bas).
						diagTri("marker", c00, c10, c11, col);
						nkMarqTri += 2u;
						r3d->DrawDebugTriangle(c00, c10, c11, col, 0.f, st->editXray);
						r3d->DrawDebugTriangle(c00, c11, c01, col, 0.f, st->editXray);
					};
					// Carré PLEIN + fin liseré sombre dessous (les 2 sont PLEINS -> jamais creux).
					const NkVec4f rim = nkentseu::renderer::NkEditOverlayStyle::Rim();
					auto dot = [&](NkVec3f w, float32 core, NkVec4f col) {
						// ⚠️ LE LISERE EST SAUTE QUAND IL VAUT ZERO, PAS TRACE A TAILLE NULLE.
						//    Un quad de cote nul coute quand meme deux triangles, un envoi et
						//    une place dans le tampon de debogage -- et il fausserait le
						//    compteur `triangles(marqueurs)` sur lequel la sonde s'appuie.
						//    Blender n'en dessine pas (mesure du 18/09) : on n'en dessine plus.
						if (nkentseu::renderer::NkEditOverlayStyle::kExtraRim > 0.f)
							fillQuad(w, core + nkentseu::renderer::NkEditOverlayStyle::kExtraRim,
									 rim);		// liseré sombre (dessous)
						fillQuad(w, core, col); // coeur PLEIN (dessus)
					};
					// VERTICES (mode VERTEX) : ~3 px de côté (half ~1.5), discret.
					// Code couleur Blender : NOIR = non sélectionné, ORANGE = sélectionné,
					// BLANC = sommet ACTIF (dernier sélectionné).
					if (st->editSelMask & 1) {
						for (int32 i = 0; i < nv; i++) {
							NkVec3f w = liveWv(i);
							if (!facingCam(w, st->editLive[i].normal)) {
								++nkMarqCull;
								continue; // sommet du dos -> caché (sauf X-ray), façon Blender
							}
							++nkMarqPts;
							// ⚠️ ACCOLADES OBLIGATOIRES. Cette chaine if/else n'en avait pas : elle
							//    tenait tant que chaque branche portait UNE instruction. Le jour ou
							//    une seconde y entre -- ici la trace d'adresse -- la chaine se casse,
							//    et le compilateur ne dit pas « il manque des accolades » mais
							//    « expected expression », deux lignes plus bas.
							if (i == st->editActiveVert) {
								marqTrace(i, 2, w, nkentseu::renderer::NkEditOverlayStyle::kHalfVertexActive);
								dot(w, nkentseu::renderer::NkEditOverlayStyle::kHalfVertexActive,
									nkentseu::renderer::NkEditOverlayStyle::Active()); // actif = BLANC
							} else if (i < (int32)st->vertSel.Size() && st->vertSel[i]) {
								marqTrace(i, 1, w, nkentseu::renderer::NkEditOverlayStyle::kHalfVertexSel);
								dot(w, nkentseu::renderer::NkEditOverlayStyle::kHalfVertexSel,
									nkentseu::renderer::NkEditOverlayStyle::SelectedVertex()); // sél. = ORANGE
							} else {
								marqTrace(i, 0, w, nkentseu::renderer::NkEditOverlayStyle::kHalfVertex);
								dot(w, nkentseu::renderer::NkEditOverlayStyle::kHalfVertex,
									nkentseu::renderer::NkEditOverlayStyle::Vertex()); // non sél. = NOIR
							}
						}
					}
					// CENTRES DE FACE (mode FACE) : petit carré plein au barycentre de chaque face.
					if (st->editSelMask & 4) {
						const uint32 fcnt = (uint32)st->editHE.faces.Size();
						NkVector<renderer::NkEmId> fvd;
						for (uint32 f = 0; f < fcnt; f++) {
							if (!st->editHE.faces[f].alive)
								continue;
							fvd.Clear();
							st->editHE.GetFaceVerts(f, fvd);
							const uint32 fn = (uint32)fvd.Size();
							if (fn < 3)
								continue;
							NkVec3f cW{0.f, 0.f, 0.f};
							bool allSel = true;
							for (uint32 k = 0; k < fn; k++) {
								const uint32 vi = fvd[k];
								if (vi < (uint32)st->editLive.Size())
									cW = cW + liveWv((int32)vi);
								if (vi >= (uint32)st->vertSel.Size() || !st->vertSel[vi])
									allSel = false;
							}
							cW = cW * (1.f / (float32)fn);
							if (!facingCam(cW, st->editHE.faces[f].normal))
								continue; // face du dos -> point caché (sauf X-ray)
							if ((int32)f == st->editActiveFace) {
								// FACE ACTIVE : centre BLANC et contour blanc. Le seul point
								// central ne suffisait pas — sur un n-gon large, un point de
								// 4 px au barycentre ne dit pas QUELLE face est active quand
								// plusieurs se touchent. Le contour lève l'ambiguïté.
								dot(cW, nkentseu::renderer::NkEditOverlayStyle::kHalfFaceActive,
									nkentseu::renderer::NkEditOverlayStyle::Active());
								for (uint32 k = 0; k < fn; k++) {
									const uint32 v0 = fvd[k], v1 = fvd[(k + 1) % fn];
									if (v0 >= (uint32)st->editLive.Size() || v1 >= (uint32)st->editLive.Size())
										continue;
									r3d->DrawDebugLine(liveWv((int32)v0), liveWv((int32)v1),
													   NkVec4f{1.f, 1.f, 1.f, 1.f}, 0.f, st->editXray);
								}
							} else if (allSel)
								dot(cW, nkentseu::renderer::NkEditOverlayStyle::kHalfFaceSel,
									nkentseu::renderer::NkEditOverlayStyle::SelectedVertex()); // face sél. = ORANGE
							else
								dot(cW, nkentseu::renderer::NkEditOverlayStyle::kHalfFace,
									nkentseu::renderer::NkEditOverlayStyle::Vertex()); // face = point NOIR
						}
					}
				}
				// Poignées du gizmo (OVERLAY) — rendu chaque frame (peu de lignes, négligeable).
				// Rendu PLEIN (façon Blender solide) IDENTIQUE au gizmo objet : 2 callbacks
				// (drawLine pour tiges/liserés fins + drawTri pour formes PLEINES : cônes/cubes/
				// rubans). Le 2e callback active la surcharge Draw(drawLine, drawTri) du gizmo —
				// mêmes couleurs d'axe (X rouge, Y vert, Z bleu) et mêmes formes que l'objet.
				st->editGizmo.Draw([&](NkVec3f a, NkVec3f b, NkVec4f c) { r3d->DrawDebugLine(a, b, c, 0.f, true); },
								   [&](NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f col) {
									   diagTri("gizmo", a, b, c, col);
									   ++nkGizmoTri;
									   r3d->DrawDebugTriangle(a, b, c, col, 0.f, true);
								   });
				if (nkMarqProbe && nkMarqFrame < 40u) {
					logger.Info("[MARQ] n={0} selMask={1} xray={2} sommets(traces)={3} sommets(rejetes "
								"par l'orientation)={4} triangles(marqueurs)={5} triangles(gizmo)={6} "
								"overlay(marqueurs)={7}\n",
								(int32)nkMarqFrame, (int32)st->editSelMask, st->editXray ? 1 : 0, (int32)nkMarqPts,
								(int32)nkMarqCull, (int32)nkMarqTri, (int32)nkGizmoTri, st->editXray ? 1 : 0);
					++nkMarqFrame;
				}
			}

			// ── Gizmo éditeur (composant réutilisable NkGizmo3D) ────────────────────
			// Table des CIBLES (transform de BASE + demi-extent mesh + rayon de pick),
			// MÊME ordre/indices que les draw calls. Le gizmo compose le décalage
			// utilisateur lui-même (Apply), gère pick + drag + dessin, et rend en OVERLAY.
			{
				renderer::NkGizmoTarget targets[Demo3DState::kNumObj];
				int32 n = 0;
				const NkVec3f H = {0.5f, 0.5f, 0.5f};
				auto *msG = ctx.renderer->GetMeshSystem();
				// Pour un objet ÉDITÉ, le marqueur OBB épouse l'AABB LOCALE réelle du mesh
				// modifié (centre + demi-extent), au lieu du demi-extent fixe de la primitive.
				// Demi-extent réel d'un mesh (données CPU) : indispensable pour que le
				// marqueur ÉPOUSE la forme. Un plan est PLAT — lui donner le demi-extent
				// cubique {0.5,0.5,0.5} par défaut dessinait une boîte en volume autour
				// d'un sol d'épaisseur nulle, au lieu d'un contour posé dessus.
				auto meshHalf = [&](NkMeshHandle mh, NkVec3f &half, NkVec3f &center) -> bool {
					if (!mh.IsValid() || !msG || !msG->HasCPUData(mh))
						return false;
					const auto *vv = (const renderer::NkVertex3D *)msG->GetVertices(mh);
					const uint32 vc = msG->GetVertexCount(mh);
					if (!vv || vc == 0)
						return false;
					NkVec3f mn{1e30f, 1e30f, 1e30f}, mx{-1e30f, -1e30f, -1e30f};
					for (uint32 i = 0; i < vc; i++) {
						const NkVec3f p = vv[i].pos;
						mn.x = NkMin(mn.x, p.x);
						mn.y = NkMin(mn.y, p.y);
						mn.z = NkMin(mn.z, p.z);
						mx.x = NkMax(mx.x, p.x);
						mx.y = NkMax(mx.y, p.y);
						mx.z = NkMax(mx.z, p.z);
					}
					center = (mn + mx) * 0.5f;
					half = (mx - mn) * 0.5f;
					return true;
				};
				// Variante qui connaît la PRIMITIVE de l'objet : le mesh édité prime, sinon
				// on mesure la primitive elle-même (sphère, cube, plan) au lieu de supposer
				// un cube. `prim` invalide = ancien comportement (demi-extent H).
				auto fitTargetMesh = [&](int32 idx, const NkMat4f &base, float32 pickR,
										 NkMeshHandle prim) -> renderer::NkGizmoTarget {
					NkVec3f h, c;
					if (idx >= 0 && idx < Demo3DState::kNumObj && st->objMesh[idx].IsValid() &&
						meshHalf(st->objMesh[idx], h, c))
						return {base * NkMat4f::Translate(c), h, pickR};
					if (meshHalf(prim, h, c))
						return {base * NkMat4f::Translate(c), h, pickR};
					return {base, H, pickR};
				};
				auto fitTarget = [&](int32 idx, const NkMat4f &base, float32 pickR) -> renderer::NkGizmoTarget {
					if (idx >= 0 && idx < Demo3DState::kNumObj && st->objMesh[idx].IsValid() && msG &&
						msG->HasCPUData(st->objMesh[idx])) {
						const auto *vv = (const renderer::NkVertex3D *)msG->GetVertices(st->objMesh[idx]);
						const uint32 vc = msG->GetVertexCount(st->objMesh[idx]);
						NkVec3f mn{1e30f, 1e30f, 1e30f}, mx{-1e30f, -1e30f, -1e30f};
						for (uint32 i = 0; i < vc; i++) {
							NkVec3f p = vv[i].pos;
							mn.x = NkMin(mn.x, p.x);
							mn.y = NkMin(mn.y, p.y);
							mn.z = NkMin(mn.z, p.z);
							mx.x = NkMax(mx.x, p.x);
							mx.y = NkMax(mx.y, p.y);
							mx.z = NkMax(mx.z, p.z);
						}
						if (vc > 0) {
							NkVec3f c = (mn + mx) * 0.5f, h = (mx - mn) * 0.5f;
							return {base * NkMat4f::Translate(c), h, pickR};
						}
					}
					return {base, H, pickR};
				};
				for (int row = 0; row < 4; row++)
					for (int col = 0; col < 4; col++) // 16 sphères
						targets[n++] = fitTarget(row * 4 + col,
												 NkMat4f::Translate({(col - 1.5f) * 1.2f, 0.5f, (row - 1.5f) * 1.2f}) *
													 NkMat4f::Scale({0.45f, 0.45f, 0.45f}),
												 0.35f);
				targets[n++] = fitTarget(16, cubeXform, 0.45f); // cube central
				targets[n++] = fitTarget(17, NkMat4f::Translate({-4.f, 1.f, -2.f}) * NkMat4f::Scale({0.3f, 2.f, 0.3f}),
										 1.3f); // colonne 0
				targets[n++] = fitTarget(18, NkMat4f::Translate({1.f, 1.f, 4.f}) * NkMat4f::Scale({0.3f, 2.f, 0.3f}),
										 1.3f); // colonne 1
				for (int gz = 0; gz < 8; gz++)
					for (int gx = 0; gx < 8; gx++) // 64 cubes INSTANCIÉS
						targets[n++] =
							fitTarget(19 + gz * 8 + gx,
									  NkMat4f::Translate({(gx - 3.5f) * 0.55f, 1.6f, (gz - 3.5f) * 0.55f - 4.5f}) *
										  NkMat4f::Scale({0.18f, 0.18f, 0.18f}),
									  0.2f);

				// ── Décor sélectionnable (sol, feuillage, mur du GI) ─────────────
				// Le pick du gizmo teste désormais la BOÎTE de l'objet (cf. NkGizmo.h) :
				// un sol de 80×80 ne capte donc que les clics qui tombent réellement
				// dessus, au lieu de voler ceux des objets posés sur lui — ce qui était
				// impossible avec une sphère de pick.
				// Chaque cible reçoit SA primitive : le sol est un PLAN, son marqueur est
				// donc plat et posé dessus, pas une boîte qui l'enveloppe.
				targets[n++] = fitTargetMesh(Demo3DState::kIdxFloor, Demo3D_ObjBaseFull(st, Demo3DState::kIdxFloor),
											 0.5f, st->meshPlane);
				targets[n++] = fitTargetMesh(Demo3DState::kIdxFoliage, Demo3D_ObjBaseFull(st, Demo3DState::kIdxFoliage),
											 1.2f, st->meshCube);
				targets[n++] = fitTargetMesh(Demo3DState::kIdxGIWall, Demo3D_ObjBaseFull(st, Demo3DState::kIdxGIWall),
											 1.4f, st->meshCube);

				// Gizmo OBJET actif UNIQUEMENT hors Edit Mode (sinon c'est le gizmo vertices).
				if (!st->editMode) {
					// NK_GIZMO_SHOW=<mode> : sélectionne le cube central + fixe le mode
					// (0=Translate 1=Rotate 2=Scale 3=Combine) pour une CAPTURE headless du
					// gizmo (sans souris). One-shot. Sans cette variable : comportement normal.
					static bool gizShowInit = false;
					if (!gizShowInit) {
						gizShowInit = true;
						if (const char *gv = getenv("NK_GIZMO_SHOW")) {
							// NK_GIZMO_OBJ=<idx> : objet à sélectionner (défaut 14 = sphère mate
							// avant, hors halo de la lumière centrale -> gizmo bien lisible).
							int32 gobj = 14;
							if (const char *go = getenv("NK_GIZMO_OBJ"))
								gobj = atoi(go);
							st->gizmo.Select(gobj);
							st->gizmo.SetMode(atoi(gv) & 3);
						}
						// NK_GIZMO_MULTI="a,b,c" : sélectionne PLUSIEURS objets pour une
						// capture headless. Sans ce levier, impossible de tester en capture
						// que le liseré marque bien TOUS les sélectionnés et pas seulement
						// l'actif — c'était précisément le bug. Le premier index devient
						// l'objet ACTIF (Select vide la sélection), les suivants s'ajoutent.
						if (const char *gm = getenv("NK_GIZMO_MULTI")) {
							const char *p = gm;
							bool first = true;
							while (*p) {
								const int32 id = atoi(p);
								if (first) {
									st->gizmo.Select(id);
									first = false;
								} else
									st->gizmo.AddToSelection(id);
								while (*p && *p != ',')
									p++;
								if (*p == ',')
									p++;
							}
						}
						// NK_SEL_TEST_XFORM=1 : non-régression du FIX 1 (contour qui suit
						// l'objet). Sélectionne un objet (NK_GIZMO_OBJ, défaut 14) et lui
						// applique une transform NON-IDENTITÉ FIGÉE (translation + rotation Y
						// connues) par le MÊME chemin interne que le drag gizmo
						// (SetSelectedTransform -> mTr/mRot). En capture, le liseré orange DOIT
						// épouser l'objet à sa position TRANSFORMÉE (pas à l'origine).
						if (getenv("NK_SEL_TEST_XFORM")) {
							int32 tobj = 14;
							if (const char *go = getenv("NK_GIZMO_OBJ"))
								tobj = atoi(go);
							st->gizmo.Select(tobj);
							st->gizmo.SetSelectedTransform({1.4f, 0.6f, 0.f},
														   NkMat4f::RotationY(NkAngle::FromRad(0.9f)), {0.f, 0.f, 0.f});
						}
						// NK_GIZMO_OBB=0 : masque la cage OBB de sélection (gizmo SEUL, épuré).
						if (const char *ob = getenv("NK_GIZMO_OBB"))
							st->gizmo.SetDrawObjectBounds(!(ob[0] == '0'));
						// NK_SELECT_OUTLINE=1 : liseré silhouette façon Blender (OPTION
						// distincte de l'AABB) — fin contour orange qui épouse le maillage
						// sélectionné, via post-process de détection de bord. Couleur/épaisseur
						// surchargeables (NK_OUTLINE_THICK). L'AABB reste dispo en parallèle.
						// NB : le liseré silhouette est désormais ACTIF PAR DÉFAUT (indicateur
						// de sélection par défaut, à la place de l'AABB). NK_SELECT_OUTLINE=0
						// le désactive ; NK_OUTLINE_THICK règle l'épaisseur.
						if (const char *so = getenv("NK_SELECT_OUTLINE")) {
							float32 thick = 3.f;
							if (const char *ot = getenv("NK_OUTLINE_THICK"))
								thick = (float32)atof(ot);
							r3d->SetSelectionOutline(!(so[0] == '0'), {1.f, 0.45f, 0.05f, 1.f}, thick);
						} else if (const char *ot = getenv("NK_OUTLINE_THICK")) {
							r3d->SetSelectionOutline(true, {1.f, 0.45f, 0.05f, 1.f}, (float32)atof(ot));
						}
						// NK_SHADING=<0..5> : force le mode d'affichage (0=RENDERED, 1=SOLID
						// unlit, 2=WIREFRAME, 3=NORMAL, 4=UV, 5=AO) pour une capture headless.
						if (const char *sh = getenv("NK_SHADING")) {
							st->shadingMode = atoi(sh) % 6;
							const int32 vm[6] = {0, 1, 1, 2, 3, 4};
							r3d->SetWireframe(st->shadingMode == 2);
							r3d->SetViewMode(vm[st->shadingMode]);
						}
						// NK_MATCAP=<0..29> : choisit la matcap dans l'atlas des 30, sans
						// avoir a marteler M. Indispensable pour capturer une matcap donnee
						// de facon reproductible (comparaison avant/apres).
						if (const char *mcv = getenv("NK_MATCAP"))
							r3d->SetMatcap(atoi(mcv));
					}
					st->gizmo.SetCamera(cam.GetPosition(), cam.GetTarget(), 60.f, (float32)ctx.width,
										(float32)ctx.height);
					renderer::NkGizmoInput gin;
					gin.mouseX = (float32)NkInput.MouseX();
					gin.mouseY = (float32)NkInput.MouseY();
					gin.mouseDX = frameMDX;
					gin.mouseDY = frameMDY;
					gin.leftPressed = st->pickPending;
					st->pickPending = false;
					gin.leftDown = NkInput.IsMouseDown(NkMouseButton::NK_MouseButton_Left);
					gin.shiftDown =
						NkInput.IsKeyDown(NkKey::NK_Key_Left_Shift) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Shift);
					gin.ctrlDown = NkInput.IsKeyDown(NkKey::NK_Key_Left_Ctrl) ||
								   NkInput.IsKeyDown(NkKey::NK_Key_Right_Ctrl); // SNAP
					gin.lockAxis = -1;
					if (st->gizmo.IsDragging()) {
						if (NkInput.IsKeyDown(NkKey::NK_Key_X))
							gin.lockAxis = 0;
						else if (NkInput.IsKeyDown(NkKey::NK_Key_Y))
							gin.lockAxis = 1;
						else if (NkInput.IsKeyDown(NkKey::NK_Key_Z))
							gin.lockAxis = 2;
					}
					// NK_SEL_AT="x,y" : force UNE FOIS un clic de sélection OBJET à ces
					// pixels et journalise l'index attrapé. Le levier NK_PICK_AT existant
					// ne pilote que le pick de SOMMETS en Edit Mode ; sans équivalent ici,
					// la sélection d'objets ne pouvait être vérifiée qu'à la souris — donc
					// pas de façon reproductible.
					static bool selAtDone = false;
					if (!selAtDone) {
						if (const char *sa = getenv("NK_SEL_AT")) {
							selAtDone = true;
							float32 sv[2] = {0.f, 0.f};
							int32 sk = 0;
							const char *sp = sa;
							while (sk < 2 && *sp) {
								sv[sk++] = (float32)atof(sp);
								while (*sp && *sp != ',')
									sp++;
								if (*sp == ',')
									sp++;
							}
							gin.mouseX = sv[0];
							gin.mouseY = sv[1];
							gin.leftPressed = true;
						}
					}
					// ── PICK ET MANIPULATION DES LUMIERES ────────────────────────────
					// Passe AVANT le gizmo des objets, parce qu'un clic doit etre attribue
					// a un seul destinataire : si les deux le traitaient, deplacer une
					// lumiere selectionnerait aussi l'objet qui se trouve derriere.
					//
					// ARBITRATION — la meme que pour les objets dans son PRINCIPE (le plus
					// proche du curseur gagne), mais sur la DISTANCE ECRAN et non sur un
					// rayon 3D. Un widget de lumiere n'a pas de volume : sa taille a l'ecran
					// est constante par construction, donc un test geometrique rendrait une
					// lumiere lointaine impossible a cliquer alors qu'elle reste aussi
					// grosse a l'ecran qu'une proche. On compare donc des PIXELS.
					bool lightClaimedClick = false;
					{
						using LG = renderer::NkLightGizmo;
						const Demo3D_ScreenProj lproj = Demo3D_ScreenProj::Make(
							cam.GetPosition(), cam.GetTarget(), 60.f, (float32)ctx.width, (float32)ctx.height);
						st->lightGizmo.SetCamera(cam.GetPosition(), cam.GetTarget(), 60.f, (float32)ctx.width,
												 (float32)ctx.height);
						// Cibles du gizmo : extent et rayon de pick NULS, volontairement. Le
						// pick 3D interne de NkGizmo3D ne doit JAMAIS attraper une lumiere —
						// c'est le test ecran ci-dessous qui tranche. On garde malgre tout
						// Update() pour ses poignees, son pivot et son drag.
						renderer::NkGizmoTarget ltg[Demo3DState::kNumLights];
						for (int32 li = 0; li < Demo3DState::kNumLights; li++) {
							ltg[li].base = NkMat4f::Translate(st->lights[li].position);
							ltg[li].localHalf = {0.f, 0.f, 0.f};
							ltg[li].pickRadius = 0.f;
						}
						renderer::NkGizmoInput lin = gin;
						// NK_LIGHT_PICK_AT="x,y" : force UNE FOIS un clic a ces pixels et
						// journalise la lumiere attrapee. Sans ce levier, le pick des lumieres
						// ne serait verifiable qu'a la souris, donc pas en capture.
						static bool lpAtDone = false;
						if (!lpAtDone) {
							if (const char *lp = getenv("NK_LIGHT_PICK_AT")) {
								lpAtDone = true;
								float32 lv[2] = {0.f, 0.f};
								int32 lk = 0;
								const char *pl = lp;
								while (lk < 2 && *pl) {
									lv[lk++] = (float32)atof(pl);
									while (*pl && *pl != ',')
										pl++;
									if (*pl == ',')
										pl++;
								}
								gin.mouseX = lv[0];
								gin.mouseY = lv[1];
								gin.leftPressed = true;
								lin.mouseX = lv[0];
								lin.mouseY = lv[1];
								lin.leftPressed = true;
							}
						}
						if (gin.leftPressed && !st->lightGizmo.IsDragging() && st->showLightGizmos) {
							int32 best = -1;
							float32 bestD2 = 1e30f;
							for (int32 li = 0; li < Demo3DState::kNumLights; li++) {
								// On projette l'ANCRE du widget — le meme point que celui du
								// dessin, et sur la lumiere EFFECTIVE : viser ou l'on voit.
								const renderer::NkLightDesc eff = Demo3D_LightEffective(st, li);
								float32 lx = 0.f, ly = 0.f;
								if (!lproj(LG::Anchor(eff), lx, ly))
									continue; // derriere la camera
								if (!LG::HitScreen(lx, ly, gin.mouseX, gin.mouseY))
									continue;
								const float32 dx = gin.mouseX - lx, dy = gin.mouseY - ly;
								const float32 d2 = dx * dx + dy * dy;
								if (d2 < bestD2) {
									bestD2 = d2;
									best = li;
								}
							}
							if (best >= 0) {
								// Selection faite ICI : on prive le gizmo de l'evenement pour
								// qu'il ne la defasse pas avec son propre pick 3D (qui, cibles
								// nulles, ne trouverait rien et viderait la selection).
								st->lightGizmo.Select(best);
								st->lightSel = best;
								lin.leftPressed = false;
								lightClaimedClick = true;
								// MODE PAR DEFAUT : TRANSLATE pour TOUS les types, comme pour un objet.
								// Le type ne restreint pas les gestes disponibles ; il determine
								// seulement lesquels ont un effet VISIBLE, ce que le journal dit une
								// fois, a la selection.
								const renderer::NkLightDesc &BL = st->lights[best];
								st->lightGizmo.SetMode(renderer::NkGizmo3D::MODE_TRANSLATE);
								static const char *kLName[4] = {"directionnelle", "ponctuelle", "spot", "surfacique"};
								const int32 ti = (int32)BL.type & 3;
								// Ce que la manipulation CHANGE pour ce type : annonce a la selection,
								// plutot qu'en refusant une touche. L'utilisateur sait a quoi s'attendre
								// et garde la main.
								const char *note = "";
								if (!LG::CanTranslate(BL.type))
									note = " (la deplacer ne change pas l'eclairage : seule sa direction compte)";
								else if (!LG::CanRotate(BL.type))
									note = " (la tourner ne change pas l'eclairage : rayonnement isotrope)";
								logger.Info("[Demo3D][LUMIERE] selection -> {0} ({1}) a {2} px du curseur{3}\n", best,
											kLName[ti], sqrtf(bestD2), note);
							}
						}
						// NK_LIGHT_MOVE="dx,dy,dz" : deplace UNE FOIS la lumiere selectionnee,
						// sans souris. Ce levier ne sert pas a piloter la demo : il sert a
						// PROUVER que la manipulation change bien l'ECLAIRAGE et pas seulement
						// le widget. Sans lui, une capture ne montrerait qu'un marqueur qui
						// bouge — ce qui est precisement l'illusion contre laquelle
						// Demo3D_LightEffective a ete ecrite.
						static bool lmvDone = false;
						if (!lmvDone && st->lightSel >= 0) {
							if (const char *lm = getenv("NK_LIGHT_MOVE")) {
								lmvDone = true;
								float32 mv[3] = {0.f, 0.f, 0.f};
								int32 mk = 0;
								const char *pm = lm;
								while (mk < 3 && *pm) {
									mv[mk++] = (float32)atof(pm);
									while (*pm && *pm != ',')
										pm++;
									if (*pm == ',')
										pm++;
								}
								st->lightGizmo.SetSelectedTransform({mv[0], mv[1], mv[2]}, NkMat4f::Identity(),
																	{0.f, 0.f, 0.f});
								const renderer::NkLightDesc ef = Demo3D_LightEffective(st, st->lightSel);
								logger.Info("[Demo3D][LUMIERE] NK_LIGHT_MOVE ({0}, {1}, {2}) -> lumiere {3} "
											"effective en ({4}, {5}, {6})\n",
											mv[0], mv[1], mv[2], st->lightSel, ef.position.x, ef.position.y,
											ef.position.z);
							}
						}
						const bool lwasDrag = st->lightGizmo.IsDragging();
						st->lightGizmo.Update(ltg, Demo3DState::kNumLights, lin);
						if (!lwasDrag && st->lightGizmo.IsDragging())
							lightClaimedClick = true; // poignee saisie : le clic est a nous
						st->lightSel = st->lightGizmo.ActiveIndex();
						// LE CLIC EST CONSOMME : sans cela, deplacer une lumiere selectionnerait
						// en meme temps l'objet situe derriere elle.
						if (lightClaimedClick)
							gin.leftPressed = false;
						if (st->lightDragPrev && !st->lightGizmo.IsDragging()) {
							// Fin de drag : on RENTRE le resultat dans la base et on remet le
							// gizmo a zero. Sinon la base et l'accumulation divergeraient et le
							// pick (qui projette l'effective) finirait par ne plus tomber la ou
							// l'on voit le widget apres plusieurs manipulations.
							for (int32 li = 0; li < Demo3DState::kNumLights; li++)
								st->lights[li] = Demo3D_LightEffective(st, li);
							st->lightGizmo.ResetSelected();
							// Une lumiere manipulee ne peut plus etre animee : son animation
							// reecrirait la position a la frame suivante et effacerait le geste.
							if (st->lightSel == 3)
								st->spotAnimated = false;
							logger.Info("[Demo3D][LUMIERE] {0} : position ({1}, {2}, {3}), portee {4}\n",
										st->lightSel < 0 ? 0 : st->lightSel,
										st->lights[st->lightSel < 0 ? 0 : st->lightSel].position.x,
										st->lights[st->lightSel < 0 ? 0 : st->lightSel].position.y,
										st->lights[st->lightSel < 0 ? 0 : st->lightSel].position.z,
										st->lights[st->lightSel < 0 ? 0 : st->lightSel].range);
						}
						st->lightDragPrev = st->lightGizmo.IsDragging();
					}
					st->gizmo.Update(targets, n, gin);
					if (getenv("NK_SEL_AT")) {
						static int32 lastLogged = -2;
						const int32 nowSel = st->gizmo.ActiveIndex();
						if (nowSel != lastLogged) {
							lastLogged = nowSel;
							const char *what = "?";
							if (nowSel < 0)
								what = "rien";
							else if (nowSel < 16)
								what = "sphere";
							else if (nowSel == 16)
								what = "cube central";
							else if (nowSel <= 18)
								what = "colonne";
							else if (nowSel < 83)
								what = "cube instancie";
							else if (nowSel == Demo3DState::kIdxFloor)
								what = "SOL";
							else if (nowSel == Demo3DState::kIdxFoliage)
								what = "PANNEAU FEUILLAGE";
							else if (nowSel == Demo3DState::kIdxGIWall)
								what = "MUR GI";
							logger.Info("[Demo3D] selection -> index {0} ({1})\n", nowSel, what);
						}
					}

					// ── OUTILS DE SÉLECTION PAR ZONE, MODE OBJET ─────────────────────
					// B = rectangle, Ctrl+glisser = lasso, C = cercle — exactement les
					// mêmes touches qu'en mode édition, et la même logique de zone.
					// Ces outils n'existaient QU'EN ÉDITION : tout leur code avait été
					// écrit à l'intérieur du bloc `if (st->editMode && ...)`, donc en mode
					// objet il n'était jamais atteint. Ce n'était ni un choix ni une
					// limite technique — juste l'endroit où ils avaient été développés.
					// Blender les propose dans les deux modes : seule la CIBLE change
					// (sommets/arêtes/faces en édition, objets ici).
					{
						const Demo3D_ScreenProj proj = Demo3D_ScreenProj::Make(cam.GetPosition(), cam.GetTarget(), 60.f,
																			   (float32)ctx.width, (float32)ctx.height);
						// NK_OBJ_ZONE="x0,y0,x1,y1" : applique UNE FOIS un rectangle de
						// sélection en mode objet, sans souris. Sans ce levier, la sélection
						// par zone ne serait vérifiable qu'à la main — donc pas en capture,
						// donc pas de façon reproductible.
						static bool objZoneDone = false;
						if (!objZoneDone) {
							objZoneDone = true;
							if (const char *oz = getenv("NK_OBJ_ZONE")) {
								float32 zv[4] = {0.f, 0.f, 0.f, 0.f};
								int32 zk = 0;
								const char *pz = oz;
								while (zk < 4 && *pz) {
									zv[zk++] = (float32)atof(pz);
									while (*pz && *pz != ',')
										pz++;
									if (*pz == ',')
										pz++;
								}
								const float32 zx0 = NkMin(zv[0], zv[2]), zx1 = NkMax(zv[0], zv[2]);
								const float32 zy0 = NkMin(zv[1], zv[3]), zy1 = NkMax(zv[1], zv[3]);
								Demo3D_SelectObjectsInZone(
									st, 0,
									[&](float32 px, float32 py) {
										return px >= zx0 && px <= zx1 && py >= zy0 && py <= zy1;
									},
									proj);
								int32 nSel = 0;
								for (int32 q = 0; q < (int32)Demo3DState::kNumObj; q++)
									if (st->gizmo.IsSelected(q))
										nSel++;
								logger.Info("[Demo3D][ZONE OBJET] rectangle -> {0} objets selectionnes, "
											"actif={1}\n",
											nSel, st->gizmo.ActiveIndex());
							}
						}
						const bool clickNowObj = gin.leftDown && !st->prevLeftDownObj;
						st->prevLeftDownObj = gin.leftDown;
						const bool altDownObj =
							NkInput.IsKeyDown(NkKey::NK_Key_Left_Alt) || NkInput.IsKeyDown(NkKey::NK_Key_Right_Alt);
						// Le gizmo a la priorité : si une poignée est saisie, on ne démarre
						// pas de zone (sinon tout déplacement tracerait un rectangle).
						// Le gizmo des LUMIERES compte autant : tirer une poignee de lumiere
						// ne doit pas tracer un rectangle de selection par-dessus.
						const bool gizmoBusy = st->gizmo.IsDragging() || st->lightGizmo.IsDragging();

						if (st->selTool == 3) { // CERCLE : on peint tant que le bouton est tenu
							st->selX1 = gin.mouseX;
							st->selY1 = gin.mouseY;
							if (st->lastWheel != 0.f) {
								st->selCircleR += st->lastWheel * 6.f;
								st->selCircleR = NkMax(6.f, NkMin(400.f, st->selCircleR));
							}
							if (gin.leftDown && !gizmoBusy) {
								const float32 cx = gin.mouseX, cy = gin.mouseY;
								const float32 r2 = st->selCircleR * st->selCircleR;
								Demo3D_SelectObjectsInZone(
									st, gin.ctrlDown ? 2 : 1,
									[&](float32 px, float32 py) {
										return (px - cx) * (px - cx) + (py - cy) * (py - cy) <= r2;
									},
									proj);
							}
						} else if (clickNowObj && !gizmoBusy && !altDownObj && (st->selTool == 1 || gin.ctrlDown)) {
							st->selDragging = true;
							st->selTool = (st->selTool == 1) ? 1 : 2; // 1=rectangle, 2=lasso
							st->selX0 = st->selX1 = gin.mouseX;
							st->selY0 = st->selY1 = gin.mouseY;
							st->selLasso.Clear();
							st->selLasso.PushBack(NkVec2f{gin.mouseX, gin.mouseY});
							st->selMode = (st->selTool == 1) ? (gin.shiftDown ? 1 : (gin.ctrlDown ? 2 : 0))
															 : (gin.shiftDown ? 2 : 1);
						}
						if (st->selDragging) {
							st->selX1 = gin.mouseX;
							st->selY1 = gin.mouseY;
							if (st->selTool == 2) {
								const NkVec2f &lp = st->selLasso[(uint32)st->selLasso.Size() - 1];
								if (fabsf(lp.x - gin.mouseX) + fabsf(lp.y - gin.mouseY) > 3.f)
									st->selLasso.PushBack(NkVec2f{gin.mouseX, gin.mouseY});
							}
							if (!gin.leftDown) { // relâché -> on applique la zone
								if (st->selTool == 1) {
									const float32 x0 = NkMin(st->selX0, st->selX1), x1 = NkMax(st->selX0, st->selX1);
									const float32 y0 = NkMin(st->selY0, st->selY1), y1 = NkMax(st->selY0, st->selY1);
									Demo3D_SelectObjectsInZone(
										st, st->selMode,
										[&](float32 px, float32 py) {
											return px >= x0 && px <= x1 && py >= y0 && py <= y1;
										},
										proj);
									logger.Info("[Demo3D] OBJET : selection RECTANGLE appliquee\n");
								} else if (st->selTool == 2 && st->selLasso.Size() >= 3) {
									Demo3D_SelectObjectsInZone(
										st, st->selMode,
										[&](float32 px, float32 py) {
											return Demo3D_PointInPoly(st->selLasso, px, py);
										},
										proj);
									logger.Info("[Demo3D] OBJET : selection LASSO appliquee ({0} points)\n",
												(uint32)st->selLasso.Size());
								}
								st->selDragging = false;
								st->selTool = 0; // one-shot, comme Blender
								st->selLasso.Clear();
							}
						}
					}

					// ── Sélection « outline silhouette » (option NK_SELECT_OUTLINE) ──
					// Soumet l'objet ACTIF au masque de silhouette : le liseré orange
					// épousera son maillage (post-process edge-detect). Limité aux objets
					// NON instanciés (spheres 0-15, cube 16, colonnes 17-18) ; les cubes
					// instanciés (19+) n'ont pas de transform per-instance côté drawcall
					// simple -> hors périmètre de cette démo.
					if (r3d->IsSelectionOutlineEnabled() && st->gizmo.HasSelection()) {
						// TOUS les objets sélectionnés, pas seulement l'ACTIF. Le code ne
						// soumettait que gizmo.ActiveIndex() : en sélection multiple, un seul
						// objet recevait le liseré orange alors que le gizmo, lui, agissait
						// bien sur tout le groupe — l'affichage mentait sur l'état réel.
						// Blender entoure tous les sélectionnés, l'actif d'une teinte plus
						// claire ; ici le masque de silhouette est monochrome, donc tous
						// ressortent de la même couleur (distinction actif/sélectionné à
						// faire plus tard, elle demande un second canal de masque).
						const int32 activeIdx = st->gizmo.ActiveIndex();
						int32 nOut = 0;
						// Les cubes INSTANCIÉS (19..82) sont inclus : ils n'ont pas de drawcall
						// individuel dans la passe principale (un seul draw instancié), mais le
						// masque de silhouette, lui, accepte un draw par objet — leur transform
						// est connue (objXform, renseignée à la construction du batch). Il n'y
						// avait donc aucune raison de les exclure : c'était une limite de
						// commodité, pas une contrainte technique.
						for (int32 i = 0; i < (int32)Demo3DState::kNumObj && i < renderer::NkGizmo3D::kMax; i++) {
							if (!st->gizmo.IsSelected(i))
								continue;
							NkDrawCall3D sdc;
							sdc.mesh = meshFor(i, (i < 16) ? st->meshSphere : st->meshCube);
							// Matrice EXACTE ayant servi à dessiner l'objet cette frame
							// (objXform est renseigné à la soumission). Sans ça, le liseré
							// se décale de l'objet dès qu'une transformation est en cours.
							// Repli : recalcul depuis la base de repos (objet pas encore
							// soumis cette frame, ex. tout premier pick).
							sdc.transform = (selDrawValid && i == selDrawIdx)
												? selDrawXform
												: ((i < (int32)Demo3DState::kNumObj) ? st->objXform[i]
																					 : userXform(i, Demo3D_ObjBase(i)));
							// L'objet ACTIF reçoit un liseré de teinte plus claire (façon
							// Blender) : sans cette distinction, impossible de savoir sur quel
							// objet porteront les opérations qui ne visent que l'actif.
							r3d->SubmitSelection(sdc, i == activeIdx);
							nOut++;
						}
						(void)nOut;
					}

					// Rendu PLEIN (façon Blender solide) : lignes fines (tiges/liserés) via
					// DrawDebugLine + formes PLEINES (cônes/cubes/rubans) via DrawDebugTriangle,
					// toutes en overlay (au-dessus de la scène, alpha-blend). Le 2e callback active
					// la surcharge Draw(drawLine, drawTri) du gizmo.
					// NK_OUTLINE_ONLY=1 : masque le gizmo pour une capture « liseré silhouette
					// SEUL » (le contour devient l'unique indicateur de sélection à l'écran).
					static int outlineOnly = -1;
					if (outlineOnly == -1) {
						const char *v = getenv("NK_OUTLINE_ONLY");
						outlineOnly = (v && v[0] && v[0] != '0') ? 1 : 0;
					}
					if (!outlineOnly)
						st->gizmo.Draw([&](NkVec3f a, NkVec3f b, NkVec4f c) { r3d->DrawDebugLine(a, b, c, 0.f, true); },
									   [&](NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f col) {
										   r3d->DrawDebugTriangle(a, b, c, col, 0.f, true);
									   });
				}
			}

			// ── WIDGETS DES LUMIERES (facon Blender) ────────────────────────────────
			// Dessines en OVERLAY (dernier argument true) : un widget masque par la
			// geometrie ne sert a rien — on doit pouvoir attraper une lumiere placee
			// derriere un objet. NK_LIGHT_GIZMOS=0 les masque pour une capture propre ;
			// NK_LIGHT_SEL=<n> selectionne la n-ieme lumiere (teinte claire), ce qui
			// rend la distinction actif/selectionne verifiable en capture.
			{
				static int lgShow = -1;
				if (lgShow == -1) {
					const char *v = getenv("NK_LIGHT_GIZMOS");
					lgShow = (v && v[0] == '0') ? 0 : 1;
					if (const char *ls = getenv("NK_LIGHT_SEL"))
						st->lightSel = atoi(ls);
				}
				// NK_LIGHT_STYLE=<0|1|2> : 0 = symbole filaire facon Blender (defaut),
				// 1 = billboard facon Unreal, 2 = l'ancien solide 3D. Les DEUX designs
				// demandes sont dans le systeme ; ce levier permet de les comparer sur
				// la meme scene, sans recompiler et donc de facon reproductible.
				if (lgShow && st->showLightGizmos) {
					const NkVec3f camP = cam.GetPosition();
					// AXES ECRAN DE LA CAMERA — indispensables aux deux nouveaux designs :
					// un symbole « face camera » calcule depuis les axes du monde resterait
					// plaque dans un plan fixe et disparaitrait de profil. Meme construction
					// que Demo3D_ScreenProj, pour que ce qu'on DESSINE et ce qu'on PROJETTE
					// au pick soient rigoureusement le meme repere.
					{
						const NkVec3f fwd = (cam.GetTarget() - camP).Normalized();
						const NkVec3f rgt = fwd.Cross(NkVec3f{0.f, 1.f, 0.f}).Normalized();
						renderer::NkLightGizmo::SetCameraAxes(rgt, rgt.Cross(fwd).Normalized());
					}
					for (uint32 li = 0; li < (uint32)st->frameLights.Size(); li++) {
						const renderer::NkLightDesc &L = st->frameLights[li];
						// Distance camera->lumiere : dimensionne le corps du widget pour
						// qu'il reste lisible de loin sans ecraser la scene de pres.
						const float32 dist = (L.position - camP).Len();
						const bool sel = ((int32)li == st->lightSel);
						renderer::NkLightGizmo::Draw(
							L, sel, sel, dist,
							[&](NkVec3f a, NkVec3f b, NkVec4f c) { r3d->DrawDebugLine(a, b, c, 0.f, true); },
							[&](NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f col) {
								r3d->DrawDebugTriangle(a, b, c, col, 0.f, true);
							});
					}
					// POIGNEES DE MANIPULATION de la lumiere selectionnee. Sans elles le
					// pick serait sans suite : on saurait quelle lumiere est prise, sans
					// pouvoir la bouger. Dessinees APRES les widgets pour rester au-dessus.
					if (st->lightSel >= 0)
						st->lightGizmo.Draw(
							[&](NkVec3f a, NkVec3f b, NkVec4f c) { r3d->DrawDebugLine(a, b, c, 0.f, true); },
							[&](NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f col) {
								r3d->DrawDebugTriangle(a, b, c, col, 0.f, true);
							});
				}
			}

			// (Le gizmo d'édition de vertices + pick VERTEX/EDGE/FACE + marqueurs fins
			//  sont désormais gérés plus haut, dans la section « EDIT MODE ».)

			// ── Axes X/Y/Z en LIGNES 3D réelles (DrawDebugLine) : correct partout ───
			// (perspective, ancrés à l'origine, parallèles aux objets verticaux, top/bottom OK).
			// Remplace les axes du SHADER grille (désactivés via g.showAxes=false à l'Init) qui
			// avaient des artefacts de projection sur l'axe Y. Étendus loin -> effet "infini".
			// NK_GRID_CLEAN : on masque ces axes debug 3D épais (la grille du shader dessine
			// alors ses PROPRES axes sol fins AA -> rendu épuré pour juger la grille).
			// ── CURSEUR 3D façon Blender ─────────────────────────────────────────────
			// Placement (Shift + clic DROIT) : rayon sous la souris -> 1) surface du mesh
			// ÉDITÉ si l'on est en Edit Mode (intersection exacte des triangles), 2) sinon
			// le plan du SOL (y=0), 3) sinon un plan face-caméra passant par la position
			// actuelle du curseur (cas d'un rayon qui monte, jamais de « pas de résultat »).
			// Dessin : petit cercle POINTILLÉ rouge/blanc + croix, taille écran-constante,
			// en overlay (toujours visible) — comme dans Blender.
			{
				const NkVec3f ccPos = cam.GetPosition(), ccTgt = cam.GetTarget();
				const NkVec3f cfwd = (ccTgt - ccPos).Normalized();
				const NkVec3f crgt = cfwd.Cross(NkVec3f{0.f, 1.f, 0.f}).Normalized();
				const NkVec3f cup = crgt.Cross(cfwd).Normalized();
				const float32 cthY = tanf(60.f * 0.5f * 3.14159265f / 180.f);
				const float32 cthX = cthY * ((float32)ctx.width / (float32)ctx.height);
				if (st->cursorPlacePending) {
					st->cursorPlacePending = false;
					const float32 nx = st->cursorPX / (float32)ctx.width * 2.f - 1.f;
					const float32 ny = 1.f - st->cursorPY / (float32)ctx.height * 2.f;
					NkVec3f rd = cfwd + crgt * (nx * cthX) + cup * (ny * cthY);
					const float32 rl = rd.Len();
					if (rl > 1e-6f)
						rd = rd * (1.f / rl);
					float32 bestT = 1e30f;
					if (st->editMode) { // surface du maillage édité (Möller–Trumbore)
						for (uint32 t = 0; t + 2 < (uint32)st->editIdx.Size(); t += 3) {
							const NkVec3f v0 = st->editAnchor * st->editLive[st->editIdx[t]].pos;
							const NkVec3f v1 = st->editAnchor * st->editLive[st->editIdx[t + 1]].pos;
							const NkVec3f v2 = st->editAnchor * st->editLive[st->editIdx[t + 2]].pos;
							const NkVec3f e1 = v1 - v0, e2 = v2 - v0, h = rd.Cross(e2);
							const float32 aa = e1.Dot(h);
							if (fabsf(aa) < 1e-7f)
								continue;
							const float32 fi = 1.f / aa;
							const NkVec3f s = ccPos - v0;
							const float32 u = fi * s.Dot(h);
							if (u < 0.f || u > 1.f)
								continue;
							const NkVec3f q = s.Cross(e1);
							const float32 vvv = fi * rd.Dot(q);
							if (vvv < 0.f || u + vvv > 1.f)
								continue;
							const float32 tt = fi * e2.Dot(q);
							if (tt > 1e-4f && tt < bestT)
								bestT = tt;
						}
					}
					if (bestT > 1e29f && fabsf(rd.y) > 1e-5f) { // plan du sol y=0
						const float32 tg = -ccPos.y / rd.y;
						if (tg > 1e-4f)
							bestT = tg;
					}
					if (bestT > 1e29f) { // repli : plan face-caméra passant par le curseur
						const float32 dn = rd.Dot(cfwd);
						if (fabsf(dn) > 1e-5f)
							bestT = (st->cursor3D - ccPos).Dot(cfwd) / dn;
					}
					if (bestT > 1e-4f && bestT < 1e29f) {
						st->cursor3D = ccPos + rd * bestT;
						logger.Info("[Demo3D] Curseur 3D -> ({0}, {1}, {2})\n", st->cursor3D.x, st->cursor3D.y,
									st->cursor3D.z);
					}
				}
				// Dessin (taille ~14 px de rayon quelle que soit la distance).
				const NkVec3f CC = st->cursor3D;
				float32 depth = (CC - ccPos).Dot(cfwd);
				if (depth < 0.05f)
					depth = 0.05f;
				const float32 Rw = 14.f * ((2.f * cthY) / (float32)ctx.height) * depth;
				const NkVec4f colR{0.92f, 0.16f, 0.13f, 1.f}, colW{1.f, 1.f, 1.f, 1.f};
				NkVec3f prevC = CC + crgt * Rw;
				for (int32 kseg = 1; kseg <= 32; kseg++) {
					const float32 a = (float32)kseg * 6.2831853f / 32.f;
					const NkVec3f P = CC + (crgt * cosf(a) + cup * sinf(a)) * Rw;
					r3d->DrawDebugLine(prevC, P, (kseg & 1) ? colR : colW, 0.f, true); // pointillés bicolores
					prevC = P;
				}
				// Croix : 4 branches courtes qui dépassent du cercle (repère de placement).
				r3d->DrawDebugLine(CC - crgt * (Rw * 2.0f), CC - crgt * (Rw * 0.7f), colW, 0.f, true);
				r3d->DrawDebugLine(CC + crgt * (Rw * 0.7f), CC + crgt * (Rw * 2.0f), colW, 0.f, true);
				r3d->DrawDebugLine(CC - cup * (Rw * 2.0f), CC - cup * (Rw * 0.7f), colW, 0.f, true);
				r3d->DrawDebugLine(CC + cup * (Rw * 0.7f), CC + cup * (Rw * 2.0f), colW, 0.f, true);
			}

			if (!gridClean) {
				const float32 A = 1000.f;
				const float32 h = 0.02f; // légèrement au-dessus du sol/grille -> pas de z-fight (pointillés)
				r3d->DrawDebugLine({-A, h, 0.f}, {A, h, 0.f}, {1.f, 0.f, 0.f, 1.f});	 // X rouge
				r3d->DrawDebugLine({0.f, -A, 0.f}, {0.f, A, 0.f}, {0.f, 1.f, 0.f, 1.f}); // Y vert
				r3d->DrawDebugLine({0.f, h, -A}, {0.f, h, A}, {0.f, 0.f, 1.f, 1.f});	 // Z bleu
			}

			// ── Overlay ──────────────────────────────────────────────────────────
			if (auto *overlay = ctx.renderer->GetOverlay()) {
				overlay->BeginOverlay(ctx.renderer->GetCmd(), ctx.width, ctx.height);
				overlay->DrawStats(ctx.renderer->GetStats());
				{
					const char *sm[6] = {"RENDERED", "SOLID", "WIREFRAME", "NORMAL", "UV", "AO"};
					const char *cm[3] = {"MATERIAL", "GRIS", "CUSTOM"};
					int32 mcId = 0;
					if (auto *r3dh = ctx.renderer->GetRender3D())
						mcId = r3dh->Matcap();
					// Nom lu dans NkMatcapLibrary : source unique. Une liste recopiee ici
					// se desynchroniserait du contenu reel de l'atlas au premier ajout.
					const char *mcName = renderer::NkMatcapLibrary::Name(mcId);
					// MatCap pertinent seulement en SOLID/WIREFRAME (modes 1 et 2).
					if (st->shadingMode == 1 || st->shadingMode == 2)
						overlay->DrawText(
							{20.f, 35.f},
							"Demo 3D  |  API : %s  |  Affichage(Z): %s  |  MatCap(M): %s (%d/%d)  |  Couleur(B): %s",
							NkGraphicsApiName(ctx.api), sm[st->shadingMode % 6], mcName, mcId + 1,
							(int32)renderer::NkRender3D::kMatcapCount, cm[st->unlitColorMode % 3]);
					else
						overlay->DrawText({20.f, 35.f}, "Demo 3D  |  API : %s  |  Affichage(Z): %s  |  Couleur(B): %s",
										  NkGraphicsApiName(ctx.api), sm[st->shadingMode % 6],
										  cm[st->unlitColorMode % 3]);
				}
				overlay->DrawText({20.f, 55.f}, "FPS approx: %.1f  |  dt: %.2f ms", dt > 1e-4f ? 1.f / dt : 0.f,
								  dt * 1000.f);

				// ── SONDE FEU SUR GRILLE (2026-09-13), sous NK_FIRE_PROBE=1 seulement ────
				// Le feu SIMULE — combustion, corps noir, grille MAC, advection en flux —
				// n'avait AUCUN hote fenetre : il ne produisait que des PNG. C'est ce qui
				// a fait dire a Rodolf, devant NK_VFX_PROBE (une fontaine de particules
				// qui n'utilise PAS ce solveur), que « on n'a pas l'impression que c'est
				// le feu ». Il avait raison, et aucun parametre ne l'aurait change.
				//
				// ⚠️⚠️ CE QUE CETTE SONDE COUTE EST AFFICHE A COTE DE CE QU'ELLE MONTRE,
				// et ce n'est pas une politesse : la mesure (NK_FLUID_MAC=d) dit que la
				// SIMULATION domine la marche de rayon d'un facteur 6,40 a 240x180, et
				// qu'une image coute ~283 ms. On montre donc ~3,5 images/s, sur un
				// phenomene lent, AVEC le chiffre ecrit dans le bandeau. Une verite lente
				// vaut mieux qu'une absence — mais elle doit se dire lente.
				// ⚠️ Porter la MARCHE sur GPU ne sauverait rien : si elle devenait
				// gratuite, on passerait de 3,54 a 4,09 images/s (+15 %). Le levier est
				// la SIMULATION, ou la taille de la grille (NK_FIRE_CELL).
				//
				// Chemin : marche de rayon CPU -> NkTextureLibrary::Update -> ShowTexture.
				// Les trois briques existaient ; rien n'a ete ajoute au moteur.
				if (const char *fp = std::getenv("NK_FIRE_PROBE"); fp && fp[0] == '1') {
					static renderer::NkFluidGrid sFeu;
					static NkVector<uint8> sImg, sImgPrec;
					static NkTexHandle sTex{};
					static bool sPret = false;
					static uint32 sCellules = 0;
					static float32 sMsSim = 0.f, sMsMarche = 0.f, sBouge = 0.f;
					const uint32 FW = 240, FH = 180; // la definition que la mesure designe

					NkTextureLibrary *texLib = ctx.renderer->GetTextures();
					if (!sPret && texLib != nullptr) {
						renderer::NkFluidGridParams p;
						p.boundsMin = {-0.2f, 0.f, -0.2f};
						p.boundsMax = {0.2f, 0.8f, 0.2f};
						// NK_FIRE_CELL : le SEUL levier qui change vraiment le temps d'image.
						// Plus grand = moins de cellules = plus fluide et moins detaille. Le
						// conflit est reel et mesure : les structures font 4-5 cm sur une
						// source de 12 cm, donc une grille assez grossiere pour tourner vite
						// n'a plus de volutes a montrer. Le bouton est offert, pas cache.
						p.cellSize = 0.0125f;
						if (const char *cc = std::getenv("NK_FIRE_CELL"); cc && cc[0])
							p.cellSize = (float32)std::atof(cc);
						// Les reglages de combustion de ConstruirePanache(avecFeu), ceux dont
						// le commentaire calcule l'equilibre a ~1760 K.
						p.burnRate = 9.f;
						p.heatPerFuel = 900.f;
						p.sootPerFuel = 1.0f;
						p.coolingRate = 2.5f;
						p.temperatureDissipation = 0.f;
						p.densityDissipation = 0.5f;
						p.buoyancyAlpha = 0.25f;
						p.pressureTolerance = 1.0e-4f;
						p.vorticityConfinement = 8.f;
						// ⚠️⚠️ TEMOINS DE MESURE ETEINTS — chemin TEMPS REEL.
						// Regle posee le 13/09, et la FORMULATION compte plus que la
						// decision : dans le BANC ils restent TOUJOURS allumes, SANS
						// interrupteur (un juge qui peut fermer les yeux ne juge plus) ;
						// ICI ils sont ETEINTS, et c'est l'EXTINCTION qui s'annonce —
						// dans le bandeau ET dans le journal, jamais l'allumage. Un
						// reglage qu'il faut penser a ARMER se fait oublier ; un bandeau
						// qui dit « temoins eteints » se voit.
						// ⚠️ CE QUI RESTE MALGRE TOUT : `MeasureVelocity`, parce que ce
						// n'est PAS une mesure — elle borne les vitesses a maxSpeed,
						// donc c'est un filet de securite, donc de la physique.
						p.measureControls = false;
						if (sFeu.Init(p)) {
							sCellules = sFeu.Nx() * sFeu.Ny() * sFeu.Nz();
							NkTextureCreateDesc td;
							td.width = FW;
							td.height = FH;
							td.format = NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
							td.debugName = "NK_FIRE_PROBE";
							sTex = texLib->Create(td);
							sPret = sTex.IsValid();
						}
					}

					if (sPret) {
						const float32 fdt = 1.f / 60.f; // pas FIXE : le temps d'image varie
						// NK_FIRE_FREEZE=1 : on ne fait plus AVANCER la simulation. C'est le
						// controle negatif du critere « ca bouge » — la marche etant
						// deterministe et sans GPU, un champ fige doit rendre deux images
						// IDENTIQUES AU BIT, donc 0,000 % de pixels differents. Sans lui,
						// « X % de pixels bougent » n'aurait aucun zero de reference.
						const char *fz = std::getenv("NK_FIRE_FREEZE");
						if (!(fz && fz[0] == '1')) {
							sFeu.EmitSphere({0.f, 0.06f, 0.f}, 0.06f, 0.05f * fdt, 0.f, 5.f * fdt);
							sFeu.Step(fdt);
							sMsSim = sFeu.Stats().ms;
						}

						renderer::NkFluidRaymarchParams rp;
						rp.width = FW;
						rp.height = FH;
						rp.cameraPos = {0.f, 0.30f, 1.20f};
						rp.cameraTarget = {0.f, 0.25f, 0.f};
						rp.fovDegrees = 40.f;
						// ⚠️ OMBRES COUPEES, et c'est une DECISION MESUREE : la marche
						// d'ombre pese ~75 a 85 % des echantillons (mesure : le cout tombe
						// a 0,152 du total a 240x180). C'est le premier levier, et il
						// existait deja dans les parametres.
						rp.shadowMarch = false;
						rp.emission = true; // sinon on ne voit que de la fumee grise
						renderer::NkFluidRaymarchStats rs;
						renderer::NkFluidRaymarchRender(sFeu, rp, sImg, rs);
						sMsMarche = rs.ms;

						// « Le volume se VOIT bouger » : le pourcentage de pixels qui
						// DIFFERENT de l'image precedente. Compare au zero exact que rend
						// NK_FIRE_FREEZE=1, c'est une mesure, pas une impression.
						if (sImgPrec.Size() == sImg.Size() && sImg.Size() > 0) {
							const uint32 n = (uint32)sImg.Size();
							const uint8 *a = sImg.Data();
							const uint8 *b = sImgPrec.Data();
							uint32 diff = 0;
							for (uint32 k = 0; k < n; k += 4)
								if (a[k] != b[k] || a[k + 1] != b[k + 1] || a[k + 2] != b[k + 2])
									++diff;
							sBouge = (float32)diff * 400.f / (float32)n; // 100 * diff / (n/4)
						}
						sImgPrec = sImg;

						texLib->Update(sTex, sImg.Data(), FW * 4u);
						// En haut a droite, a l'echelle 2 : assez grand pour se voir, assez
						// petit pour ne pas cacher la demo.
						const float32 dw = (float32)FW * 2.f, dh = (float32)FH * 2.f;
						overlay->ShowTexture(sTex, {(float32)ctx.width - dw - 20.f, 20.f, dw, dh});

						const float32 msImage = sMsSim + sMsMarche;
						overlay->DrawText({20.f, 95.f},
										  "[NK_FIRE_PROBE] FEU SUR GRILLE %u x %u x %u = %u cellules  |  "
										  "%.2f images/s  |  sim %.1f ms + marche %.1f ms = %.1f ms",
										  sFeu.Nx(), sFeu.Ny(), sFeu.Nz(), sCellules,
										  (msImage > 0.f) ? 1000.f / msImage : 0.f, sMsSim, sMsMarche, msImage);
						overlay->DrawText({20.f, 115.f},
										  "[NK_FIRE_PROBE] Tmax %.0f K  |  pixels qui bougent : %.3f %%  "
										  "(NK_FIRE_FREEZE=1 doit rendre 0,000)  |  marche CPU, ombres coupees",
										  (double)sFeu.Stats().maxTemperature, (double)sBouge);
						// ⚠️ C'EST L'EXTINCTION QUI S'ANNONCE, PAS L'ALLUMAGE. Cette
						// ligne se lit meme quand personne ne la cherche — alors qu'un
						// reglage qu'il faut penser a armer se fait oublier.
						overlay->DrawText({20.f, 135.f},
										  "[NK_FIRE_PROBE] TEMOINS DE MESURE ETEINTS : %s  |  divergence, "
										  "enstrophie, masse et chaleur NON MESUREES ici (le banc, lui, les "
										  "garde TOUJOURS allumes)",
										  sFeu.Stats().controlsOff ? "OUI" : "NON — ils tournent encore");

						// ⚠️ LE MEME CHIFFRE DANS LE JOURNAL, ET CE N'EST PAS UN DOUBLON.
						// Le bandeau ne se lit qu'a l'ecran : une course headless rendrait
						// « code 0, zero erreur » SANS QU'AUCUNE LIGNE NE PROUVE que ce bloc
						// a seulement tourne. C'est exactement la faute que ce depot a deja
						// payee — `nk_harmony_renderdemo.jpeg` a fait classer HarmonyOS en
						// echec a tort parce que la capture montrait la DEMO 0, qui n'avait
						// jamais exerce la 3D. Je l'ai reproduite ce soir : ma premiere
						// course rendait code 0 et 0 erreur... sur Demo 0, sans jamais
						// atteindre cette ligne. Un verdict doit laisser une trace LISIBLE
						// hors de l'ecran.
						if ((ctx.frame % 30u) == 0u)
							std::fprintf(stderr,
										 "[NK_FIRE_PROBE] frame %u | %u cellules | %.2f img/s | sim %.1f ms + "
										 "marche %.1f ms = %.1f ms | Tmax %.0f K | pixels qui bougent %.3f %% | "
										 "TEMOINS ETEINTS : %s\n",
										 (unsigned)ctx.frame, sCellules, (msImage > 0.f) ? 1000.f / msImage : 0.f,
										 sMsSim, sMsMarche, msImage, (double)sFeu.Stats().maxTemperature,
										 (double)sBouge, sFeu.Stats().controlsOff ? "OUI" : "NON");
					}
				}
				// Phase H : indication visuelle du chargement texture file-based.
				overlay->DrawText({20.f, 75.f}, "[Phase H] Texture file-based : %s",
								  st->phaseHLoadOk ? "test_pattern.png LOAD OK" : "fallback procedural");
				// Aide gizmo : mode + orientation + rappel des touches.
				const char *gmName[4] = {"TRANSLATE", "ROTATE", "SCALE", "COMBINE (T+R+S)"};
				const char *orName[3] = {"GLOBAL", "LOCAL", "NORMAL"};
				const char *seName[3] = {"VERTEX", "EDGE", "FACE"};
				if (st->editMode) {
					char modeStr[8];
					int mi = 0;
					if (st->editSelMask & 1)
						modeStr[mi++] = 'V';
					if (st->editSelMask & 2)
						modeStr[mi++] = 'E';
					if (st->editSelMask & 4)
						modeStr[mi++] = 'F';
					modeStr[mi] = '\0';
					(void)seName;
					// L'orientation courante du gizmo est affichée AUSSI en edit mode (P2) :
					// « NORMAL* » = un repère d'élément (normale de face/arête/sommet) est
					// effectivement posé ; « NORMAL » sans étoile = repli Local.
					const int32 eo = st->editGizmo.Orientation() % 3;
					const bool nf = (eo == 2) && st->editGizmo.HasNormalFrame();
					overlay->DrawText({20.f, 100.f},
									  "EDIT MODE (obj #%d)  |  Modes(1/2/3,Shift=combi): %s  |  Gizmo(G/R/S/C): %s  |  "
									  "Orient(,): %s%s  |  X-ray(Alt+Z): %s",
									  st->editObjIdx, modeStr, gmName[st->editGizmo.Mode() & 3], orName[eo],
									  nf ? "*" : "", st->editXray ? "ON" : "OFF");
					overlay->DrawText({20.f, 118.f},
									  "E=extrude %s(Sh:%s) X=suppr M=souder(Sh:%s) W=subdiv(Sh:x%d) "
									  "Ctrl+R=loopcut(Sh:x%d) K=couteau%s | TAB=sortir",
									  (st->editSelMask & 4)	  ? "FACES"
									  : (st->editSelMask & 2) ? "ARETES"
															  : "SOMMETS",
									  st->extrudeIndividual ? "indiv" : "region",
									  (st->mergeMode == 2)	 ? "last"
									  : (st->mergeMode == 1) ? "first"
															 : "center",
									  st->subdivCuts, st->loopCuts,
									  st->knifeArmed ? (st->knifeHasP0 ? "[2e pt]" : "[1er pt]") : "");
					// Outils de sélection : rappel des raccourcis + outil modal actif.
					const char *stName[4] = {"-", "RECTANGLE", "LASSO", "CERCLE"};
					overlay->DrawText({20.f, 136.f},
									  "Selection: B=rect  Ctrl+glisser=lasso  C=cercle(molette=rayon)  "
									  "Alt+clic=boucle  |  outil: %s%s",
									  stName[st->selTool & 3],
									  (st->selTool == 3) ? "  (clic=peindre, Echap=sortir)" : "");
					// Nouvelles opérations de maillage (lot 2) — sur DEUX lignes : la barre
					// d'aide dépasserait la largeur de l'écran sur une seule.
					overlay->DrawText({20.f, 172.f},
									  "Ctrl+B=bevel ARETE  Ctrl+Shift+B=bevel SOMMET (Alt+B=segments x%d, "
									  "Alt+Shift+B=largeur %s)  |  I=inset %s (Shift=mode, Alt=prof %.2f)",
									  st->bevelSegments, st->bevelOffset <= 0.f ? "AUTO" : "manuelle",
									  st->insetIndividual ? "indiv" : "region", st->insetDepth);
					overlay->DrawText({20.f, 190.f},
									  "V=edge split (Shift=ecart %s)  |  J=spin %d pas / %.0f deg "
									  "(Shift=pas, Alt=angle, centre=curseur 3D)  |  Ctrl+X=dissolve %s  |  "
									  "Shift+Alt+S=TO SPHERE  Ctrl+Alt+S=SHRINK/FATTEN",
									  st->splitGap <= 0.f ? "AUTO" : "large", st->spinSteps, st->spinAngleDeg,
									  (st->editSelMask & 4) ? "FACES" : ((st->editSelMask & 2) ? "ARETES" : "SOMMETS"));
					// Ombrage courant (Shift+S / Shift+F) + point de pivot (.) + curseur 3D.
					const bool anySm = st->editHE.AnyFaceSmooth();
					const bool allSm = st->editHE.AllFacesSmooth();
					// OPERATION MODALE EN COURS : bandeau facon Blender (op + valeurs + sortie).
					if (st->modalOp != 0) {
						overlay->DrawText({20.f, 208.f},
										  "[MODAL] %s  |  SOURIS CAPTUREE (ni camera, ni selection, ni gizmo)  |  "
										  "%s(souris): %.4f  |  %s(molette): %d%s  |  clic gauche=CONFIRMER  ·  "
										  "Echap/clic droit=ANNULER",
										  Demo3D_ModalName(st->modalOp), (st->modalOp == 4) ? "slide" : "valeur",
										  st->modalVal, (st->modalOp == 4) ? "coupes" : "segments", st->modalSeg,
										  (st->modalOp == 4) ? "  |  anneau: survol souris (occlusion testee)" : "");
					}
					overlay->DrawText({20.f, 154.f},
									  "Ombrage(Shift+S/Shift+F): %s  |  Pivot(.): %s  |  Curseur 3D: "
									  "Shift+clic droit (Alt+. = origine)",
									  allSm ? "SMOOTH" : (anySm ? "MIXTE" : "FLAT"), st->editGizmo.PivotName());
				} else {
					overlay->DrawText(
						{20.f, 100.f},
						"OBJET  |  Gizmo(G/R/S/C): %s  |  Orient(,): %s  |  Pivot(.): %s  |  TAB=editer l'objet "
						"selectionne",
						gmName[st->gizmo.Mode() & 3], orName[st->gizmo.Orientation() % 3], st->gizmo.PivotName());
					overlay->DrawText({20.f, 118.f}, "clic=sel  Shift+clic=multi  A/Alt+A=tout/rien  Alt+G/R/S=clear  "
													 "|  Ctrl=snap  X/Y/Z=verrou axe  |  Shift+clic droit=curseur 3D");
				}

				// ── Tracé des OUTILS DE SÉLECTION (overlay 2D, façon Blender) ──────
				// Rectangle en POINTILLÉS, lasso en ligne fine, cercle en contour.
				if (st->editMode && st->selTool != 0) {
					if (auto *r2dS = ctx.renderer->GetRender2D()) {
						const NkVec4f col{1.f, 1.f, 1.f, 0.85f};
						if (st->selTool == 1 && st->selDragging) {
							const float32 x0 = NkMin(st->selX0, st->selX1), x1 = NkMax(st->selX0, st->selX1);
							const float32 y0 = NkMin(st->selY0, st->selY1), y1 = NkMax(st->selY0, st->selY1);
							// Pointillés : segments de 6 px espacés de 6 px sur les 4 bords.
							for (float32 x = x0; x < x1; x += 12.f) {
								const float32 xe = NkMin(x + 6.f, x1);
								r2dS->DrawLine({x, y0}, {xe, y0}, col, 1.f);
								r2dS->DrawLine({x, y1}, {xe, y1}, col, 1.f);
							}
							for (float32 y = y0; y < y1; y += 12.f) {
								const float32 ye = NkMin(y + 6.f, y1);
								r2dS->DrawLine({x0, y}, {x0, ye}, col, 1.f);
								r2dS->DrawLine({x1, y}, {x1, ye}, col, 1.f);
							}
						} else if (st->selTool == 2 && st->selLasso.Size() >= 2) {
							for (uint32 i = 1; i < (uint32)st->selLasso.Size(); i++)
								r2dS->DrawLine(st->selLasso[i - 1], st->selLasso[i], col, 1.f);
							r2dS->DrawLine(st->selLasso[(uint32)st->selLasso.Size() - 1], st->selLasso[0], col, 1.f);
						} else if (st->selTool == 3) {
							// Cercle : 48 segments autour du curseur.
							const int32 kSeg = 48;
							float32 pxp = st->selX1 + st->selCircleR, pyp = st->selY1;
							for (int32 i = 1; i <= kSeg; i++) {
								const float32 a = (float32)i * 6.2831853f / (float32)kSeg;
								const float32 nx = st->selX1 + cosf(a) * st->selCircleR;
								const float32 ny = st->selY1 + sinf(a) * st->selCircleR;
								r2dS->DrawLine({pxp, pyp}, {nx, ny}, col, 1.f);
								pxp = nx;
								pyp = ny;
							}
						}
					}
				}

				// ── Debug panel : params shadow live-tunable ───────────────────────
				// Background semi-transparent en haut a droite
				if (auto *r2d = ctx.renderer->GetRender2D()) {
					NkRectF panel = {(float32)ctx.width - 320.f, 10.f, 310.f, 180.f};
					r2d->FillRect(panel, {0.f, 0.f, 0.f, 0.6f});
				}
				const float32 px = (float32)ctx.width - 310.f;
				overlay->DrawText({px, 30.f}, "== Shadow tweak (panel debug) ==");
				if (auto *sh = ctx.renderer->GetShadow()) {
					const auto &cfg = sh->GetConfig();
					overlay->DrawText({px, 50.f}, "F5/F6    bias     : %.4f", cfg.shadowBias);
					overlay->DrawText({px, 70.f}, " VSM atlas : %u px", sh->GetAtlasSize());
					overlay->DrawText({px, 90.f}, "F7       quality  : %d", (int)cfg.quality);
					overlay->DrawText({px, 110.f}, "F8/F9    softness : %.3f", cfg.softness);
					overlay->DrawText({px, 130.f}, " slots: %u (rend %u | cache %u)", sh->GetActiveSlotCount(),
									  sh->GetRenderedSlotsCount(), sh->GetCachedSlotsCount());
				} else {
					overlay->DrawText({px, 50.f}, "(no shadow system)");
				}
				overlay->DrawText({px, 160.f}, "framesInFlight : %u", (uint32)ctx.renderer->GetConfig().framesInFlight);

				overlay->EndOverlay();
			}

			ctx.renderer->Present();
			ctx.renderer->EndFrame();
		}

		void Demo3D_Shutdown(DemoCtx &ctx) {
			// sonde MANNEQUIN : le bilan (maximums sur la course) avant de rendre l etat
			if (auto *stm = static_cast<Demo3DState *>(ctx.userData))
				Demo3DMannequinReport(stm->mannequin);
			// sonde OCEAN : le bilan de la course. La VARIANCE VERTICALE du sommet
			// central est le verdict de (o2) « ca bouge VRAIMENT » ; a amplitude nulle
			// elle vaut zero AU BIT, et l'ecart au plan de repos aussi.
			if (auto *sto = static_cast<Demo3DState *>(ctx.userData); sto && sto->ocean) {
				const float64 nF = (float64)(sto->oceanFrames ? sto->oceanFrames : 1u);
				const float64 moy = sto->oceanYSum / nF;
				const float64 var = sto->oceanYSum2 / nF - moy * moy;
				std::fprintf(stderr,
							 "[OCEAN PROBE] BILAN : %u images dessinees, %u refus, pire manquants %u | ecart max |y - "
							 "plan| = %.9f m (amplitudes demandees %.3f m) | sommet central : moyenne %.6f m, variance "
							 "verticale %.9e m2 | %.3f ms/image sur %u images\n",
							 sto->oceanFrames, sto->oceanRefus, sto->oceanManquants, sto->oceanEcartMax,
							 sto->oceanAmpDemandee, moy, var,
							 (float32)(sto->oceanMsN ? sto->oceanMsSum / (float64)sto->oceanMsN : 0.0), sto->oceanMsN);
			}
			auto *st = (Demo3DState *)ctx.userData;
			if (st && st->maskedMat)
				NkMaterial::Destroy(st->maskedMat);
			delete st;
			ctx.userData = nullptr;
			logger.Info("[Demo3D] Shutdown\n");
		}

	} // namespace demo
} // namespace nkentseu
