// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsRig.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le rig de chaque identite (06/12/2026, nkcharacter-modele-4). Sans la bibliotheque standard (regle de Rodolf).
//
//  CAUSE MESUREE (rig_proto.py, criteres_rig.json) : sous les poids MakeHuman bruts, la flexion de hanche etire une
//  arete de 4 a 5 mm de l'entrejambe de x4,13 (neutre) a x5,1 - x7,7 (corps masculins) : la part de la cuisse saute de
//  0,15 a 0,4 sur cette arete courte. Les articulations de MakeHuman sont anatomiques (la hanche a 8,4 cm au-dessus de
//  l'entrejambe) : le correctif porte sur les POIDS, pas sur leur placement.
//
//  NkCsLisserPoids : diffusion des poids sur la surface du CORPS de CETTE forme (repos de l'identite ou du melange),
//  ponderee par 1/l^2 (l : longueur de l'arete au repos), `tours` passes de Jacobi de pas `alpha`. L'operateur est
//  lineaire et ses lignes somment a 1 : la partition de l'unite est gardee ; une zone de poids uniformes ne bouge
//  pas (le lissage reste aux transitions) ; le poids 1/l^2 egalise la pente des poids dans l'ESPACE, donc la part qui
//  change sur une arete courte devient petite (l'etirement d'une arete suit la pente, pas le nombre d'aretes).
// -----------------------------------------------------------------------------
#pragma once

#include "NKAvatar/NkMakeHuman.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKMath/NkVec.h"

namespace nkentseu {
	namespace studio {

		/// Les tours et le pas du lissage retenus (prototype rig_proto.py sur les formes d'entrainement, AVANT le banc).
		constexpr uint32 kNkCsRigTours = 32u;
		constexpr float64 kNkCsRigPas = 0.5;
		/// v2 : la pente de poids (par METRE) au-dela de laquelle un sommet est lisse ; ailleurs les poids ne bougent pas
		/// (la v1, partout, faisait monter les retournees du genou et changeait la part loin de l'articulation).
		constexpr float64 kNkCsRigPente = 10.0;
		/// (06/12, nkcharacter-modele-5) Le skinning du validateur : 0 lineaire, 1 quaternions duaux (DQS), 2 mixte (la
		/// moitie DQS sur les os du genou et du coude). Les trois voies sont mesurees sur criteres_rig.json ; la meilleure
		/// devient le defaut, les autres restent sous NK_CS_RIG_MODE (mutation de retour).
		/// (23/12, nkcharacter-modele-15, lot -16i) 4 : la voie « epaule » (DQS sur clavicule, omoplate, humerus), adoptee
		/// par Rodolf le 23/12 sur la planche avant160 (r3d) ; ancien, garde : 0 (lineaire). NK_CS_RIG_DEFAUT_B9=1 rend
		/// tout l'ancien defaut (b9) pour les comparaisons.
		// ancien : constexpr int32 kNkCsRigMode = 0;
		constexpr int32 kNkCsRigMode = 4;
		/// (23/12, lot -16i) La part du DQS sur les os de l'epaule dans la voie « epaule » (r3d : 0,5) ; ancien, garde : 1
		/// (la valeur ecrite dans le validateur, NK_CS_RIG_EPAULE_DQS).
		constexpr float64 kNkCsRigEpauleDqs = 0.5;
		/// (06/12, nkcharacter-modele-6) Le rythme scapulo-humeral : la part de l'elevation du bras, au-dela de
		/// max(30 deg, angle du repos), prise par la ceinture (clavicule et omoplate) ; 0 : la ceinture ne bouge pas
		/// (l'etat juge par Rodolf le 06/12). Anatomie : environ 1/3 (2 deg gleno-humeraux pour 1 scapulo-thoracique).
		/// NK_CS_RIG_RYTHME=<k> le remplace (mutation de retour).
		/// (06/12, nkcharacter-modele-7) 1/3 retenu (mesure_bras.py, rig_m7 : montee du dessus de l'epaule a 160 deg cote
		/// -2,76 -> -0,70 cm, retournees locales 28 -> 13 poses rouges, auto-intersections 27 -> 7) ; l'ancienne valeur,
		/// gardee : 0.0 (ceinture immobile, l'etat juge ROUGE par Rodolf).
		constexpr float64 kNkCsRigRythme = 1.0 / 3.0;
		/// (23/12, lot -16d) L'AXE DE L'OMOPLATE pour le bras DEVANT. 0 : la ceinture tourne autour de l'axe de levee du
		/// bras (l'axe lateral : elle bascule dans le plan sagittal avec lui) ; 1 : elle tourne VERS LE HAUT autour de
		/// l'axe antero-posterieur, comme sur le cote (Ludewig et al. 2009, JBJS Am 91:378 : la rotation vers le haut
		/// domine dans tous les plans de levee) ; -1 : la contre-epreuve, vers le bas (NK_CS_RIG_OMOPLATE,
		/// criteres_omoplate.json).
		/// (23/12, lot -16i) 1 : adopte par Rodolf le 23/12 sur la planche avant160 (r3d), malgre G1 (160 deg) et G2
		/// (quelques faces) encore rouges ; ancien, garde : 0.
		// ancien : constexpr int32 kNkCsRigOmoplate = 0;
		constexpr int32 kNkCsRigOmoplate = 1;
		/// (23/12, lot -16f, R1) L'aide de l'aisselle posterieure : la part (f) qu'un sommet du dos, derriere et sous la
		/// tete humerale (15 cm, amorti au-dela de 7,5 cm, fois sa part hors bras), prend de l'omoplate (shoulder01) ;
		/// 0 : rien (NK_CS_RIG_AISSELLE_POST, criteres_oe1_correctifs.json).
		constexpr float64 kNkCsRigAissellePost = 0.0;
		/// (23/12, lot -16f, R3) La forme correctrice du volume du dessus de l'epaule, pilotee par le g de l'epaule : la
		/// part (a) de la distance a la tete humerale perdue qui est rendue (12 cm, amorti au-dela de 6 cm) ; 0 : rien
		/// (NK_CS_RIG_EPAULE_VOL).
		/// (23/12, lot -16i) 1, rayon 20 cm, bras devant seulement : adopte par Rodolf le 23/12 sur la planche avant160
		/// (r3d) ; ancien, garde : 0 (rayon 0,12, toutes les poses). NK_CS_RIG_EPAULE_VOL_R, NK_CS_RIG_EPAULE_VOL_DEVANT.
		// ancien : constexpr float64 kNkCsRigEpauleVol = 0.0;
		constexpr float64 kNkCsRigEpauleVol = 1.0;
		constexpr float64 kNkCsRigEpauleVolR = 0.20;
		constexpr int32 kNkCsRigEpauleVolDevant = 1;
		/// (06/12, nkcharacter-modele-7) L'articulation d'aide de l'epaule (voir NkCsValidateur.cpp) : la part du poids de
		/// la zone de transition ceinture / humerus portee par une aide qui tourne de la moitie de l'humerus. 0 : sans
		/// aide (mutation de retour, NK_CS_RIG_AIDE=0).
		constexpr float64 kNkCsRigAide = 1.0;
		/// (06/12, nkcharacter-modele-8) LE CHEMIN DU BRAS LEVE (defaut D5 : devant, la main finissait au front). 1 : le
		/// chemin anatomique, le bras pend (rotation minimale vers le bas) puis se leve autour de l'axe du plan vise
		/// (lateral devant, antero-posterieur sur le cote) ; 0 : la rotation minimale depuis le repos en A (mutation de
		/// retour, NK_CS_RIG_CHEMIN=0), qui tord l'humerus vers le dedans (paradoxe de Codman).
		constexpr float64 kNkCsRigChemin = 1.0;
		/// (06/12, nkcharacter-modele-8) L'ARTICULATION DE TORSION DU BRAS : la part de la torsion humerale que garde
		/// upperarm01 (la racine, dans la zone de l'epaule) ; upperarm02 prend le reste autour du meme axe, si bien que le
		/// coude et la main finissent au meme endroit. 1 : toute la torsion a la racine (mutation de retour,
		/// NK_CS_RIG_TORSION_HAUT=1).
		constexpr float64 kNkCsRigTorsionHaut = 0.5;
		/// (06/12, nkcharacter-modele-9) LE TRAPEZE SUIT LA CLAVICULE : pour un sommet deja pondere par une clavicule, la
		/// part du poids du cou et du dos (neck01, neck02, spine01) qui passe a cette clavicule, multipliee par
		/// min(1, part de la clavicule / 0,25). Au repos rien ne change ; bras leve, le dessus de l'epaule monte avec la
		/// ceinture (verdict de Rodolf, photos : l'epaule monte vers l'oreille). 0 : la mutation de retour
		/// (NK_CS_RIG_TRAPEZE=0).
		/// (06/12, 21 h 15) Mis a 0 (ETAIT 0,6, jamais mesure) : ordre du coordinateur apres le verdict de Rodolf
		/// (« rien n'est mieux ») : on arrete les reglages de poids. Le code reste, essai possible par NK_CS_RIG_TRAPEZE.
		constexpr float64 kNkCsRigTrapeze = 0.0;
		/// (06/12, nkcharacter-modele-10) LES POIDS DE L'EPAULE PAR DIFFUSION DE CHALEUR (Baran et Popovic 2007, « bone
		/// heat ») : verdict de Rodolf, « le skinning n'est pas correct ». Les poids lisses diffusent sur la SURFACE : par
		/// la peau de l'aisselle, le flanc recoit du bras. Ici, dans la zone de l'epaule, chaque sommet est attache a l'os
		/// le plus proche QU'IL VOIT (le segment vers l'os ne sort pas du corps), H = c / d^2, puis (L + H) w = H p
		/// (L : laplacien 1/l^2 des aretes ; hors de la zone, les poids lisses tiennent le bord). La valeur est c ;
		/// 0 : sans (la mutation de retour, NK_CS_RIG_CHALEUR=0).
		constexpr float64 kNkCsRigChaleur = 0.0;
		/// (06/12, nkcharacter-modele-10) LE COUDE TENDU dans le jeu du bras leve (ordre du coordinateur : les photos
		/// montrent des bras tendus ; le coude du repos est flechi de 38 a 47 deg). 1 : l'avant-bras est aligne sur
		/// l'humerus (rotation minimale autour du coude) ; 0 : le coude du repos (la mutation de retour, NK_CS_RIG_COUDE=0).
		constexpr int32 kNkCsRigCoude = 0;
		/// (07/12, nkcharacter-modele-12) LES FORMES CORRECTRICES DE L'EPAULE ET DE L'AISSELLE (voir CorrEpaule dans
		/// NkCsValidateur.cpp), pilotees par l'elevation de l'humerus dans le repere du torse : le gain de la forme du
		/// torse (l'aisselle et la poitrine restent avec le torse), celui de la forme du fut (le bras reste un fut), et
		/// l'elevation (deg) ou elles valent pleinement. 0 et 0 : sans formes, la mutation de retour (NK_CS_RIG_CORR_TORSE=0
		/// NK_CS_RIG_CORR_BRAS=0 doit redonner d0 au bit).
		constexpr float64 kNkCsRigCorrTorse = 1.0;
		constexpr float64 kNkCsRigCorrBras = 1.0;
		constexpr float64 kNkCsRigCorrAngle = 160.0;
		/// (23/12, nkcharacter-modele-15, lot -16) LES ANCRES DU TORSE de CorrEpaule : un sommet de la zone plus de
		/// kNkCsRigCorrSousTorse (m) sous la tete humerale, medial, a plus de kNkCsRigCorrRayonTorse rayons du fut, suit le
		/// torse (mT = 1). 1,8 et 0,07 : l'ancien calcul (NK_CS_RIG_CORR_RR et NK_CS_RIG_CORR_Y les remplacent).
		constexpr float64 kNkCsRigCorrRayonTorse = 1.8;
		constexpr float64 kNkCsRigCorrSousTorse = 0.07;
		/// (23/12, lot -16) L'ANGLE OU LA FORME DU TORSE VAUT PLEINEMENT (la rampe gT, de theta0 a cet angle ; la forme
		/// du fut garde kNkCsRigCorrAngle). 0 : celui de kNkCsRigCorrAngle, l'ancien calcul au bit (NK_CS_RIG_CORR_ANGLE_T).
		constexpr float64 kNkCsRigCorrAngleTorse = 0.0;
		/// (23/12, lot -16) LE DEBUT DES ANCRES DU FUT de CorrEpaule le long de l'humerus (0 tete, 1 coude). 0,30 :
		/// l'ancien calcul (NK_CS_RIG_CORR_S0).
		constexpr float64 kNkCsRigCorrFutDebut = 0.30;
		/// (23/12, lot -16, voie 5) LE MELANGE TORSE/BRAS DE CorrEpaule PAR ROTATION autour de la tete humerale (une
		/// fraction de la rotation du bras vue du torse) au lieu de la moyenne des positions. 0 : la moyenne, l'ancien
		/// calcul au bit (NK_CS_RIG_CORR_ROT).
		constexpr int32 kNkCsRigCorrRotation = 0;
		/// (23/12, lot -16, voie 8) PASSES DE LISSAGE DU CHAMP m de CorrEpaule (mT, mA) sur toute la zone, ancres comprises,
		/// apres la resolution harmonique. 0 : l'ancien calcul au bit (NK_CS_RIG_CORR_LISSE_M).
		constexpr int32 kNkCsRigCorrLisseM = 0;
		/// (23/12, nkcharacter-modele-15) LE POIGNET, NOTRE REGLE w1 (criteres_poignet_w1.json ; retenue en banc par
		/// nkcharacter-modele-14 le 07/12 : poignet_45 7/7 ok et 6/7 moins etires, les cinq autres poses identiques au
		/// bit ; portee de poignet_poids.py, voir PoidsPoignet dans NkCsValidateur.cpp). Chez MakeHuman la transition
		/// avant-bras -> main est large et penchee (le devant en avance). Ici, pour chaque sommet qui ne porte que
		/// l'avant-bras (lowerarm01/02) et le sous-arbre du poignet (wrist, main, doigts), a s de 0,6 a 1,4 (s : la
		/// position le long de l'axe coude -> poignet du repos ; 0 au coude, 1 au poignet), la part du sous-arbre devient
		/// smoothstep(s ; A ; B) : une fonction de s seule, donc perpendiculaire a l'axe ; les proportions MakeHuman restent
		/// a l'interieur de chaque groupe. Les deux cotes, sur les poids BRUTS, avant le lissage. 1 : la regle ; 0 : sans
		/// (la mutation de retour, NK_CS_RIG_POIGNET=0 doit redonner zd0 au bit). NK_CS_RIG_POIGNET_A et _B : la fenetre
		/// essayee (banc seulement).
		constexpr int32 kNkCsRigPoignet = 1;
		constexpr float64 kNkCsRigPoignetA = 0.815;
		constexpr float64 kNkCsRigPoignetB = 1.115;
		/// (23/12, nkcharacter-modele-15, lot -16) LA FORME CORRECTRICE DU CREUX DE L'AISSELLE (voir CorrAisselle dans
		/// NkCsValidateur.cpp ; criteres_aisselle_correctrice.json) : apres le skinning et CorrEpaule, les sommets de la zone
		/// de l'aisselle (zone de CorrEpaule a moins de kNkCsRigAisselleR de la tete humerale, hors du fut ancre au bras)
		/// sont relaches vers les longueurs d'aretes du REPOS (kNkCsRigAisselleIt passes de Gauss-Seidel, le bord tenu) ;
		/// la forme ajoutee vaut gain * g(theta) * (relache - pose), g etant l'elevation de l'humerus de CorrEpaule. Le
		/// creux ne s'ecrase plus (aretes comprimees rendues) et ne s'etire plus (aretes tirees rendues). La valeur est le
		/// gain ; 0 : sans (la mutation de retour, NK_CS_RIG_AISSELLE=0 doit redonner l'ancien calcul au bit).
		constexpr float64 kNkCsRigAisselle = 0.0;
		constexpr int32 kNkCsRigAisselleIt = 60;
		constexpr float64 kNkCsRigAisselleR = 0.18;
		/// (23/12, lot -16, voie 7) 0 : la relaxation des longueurs (essai rouge : la peau se froisse) ; 1 : le lissage de
		/// Taubin (lambda 0,5, mu -0,53) des seuls sommets LIBRES de CorrEpaule (NK_CS_RIG_AISSELLE_MODE).
		constexpr int32 kNkCsRigAisselleMode = 0;
		/// (23/12, nkcharacter-modele-15, lot -16b) LA FORME SCULPTEE DU CREUX DE L'AISSELLE (voir CorrCreux dans
		/// NkCsValidateur.cpp ; criteres_aisselle_sculptee.json) : une forme correctrice dans l'espace de la pose, calculee
		/// sur chaque corps (aucun modelage a la main) : les sommets du creux (a moins de kNkCsRigCreuxR de la tete
		/// humerale, sous elle) sont pousses le long de leur normale posee selon l'ecart de courbure moyenne a celle du
		/// repos (kNkCsRigCreuxIt passes), avec le poids de l'elevation de l'humerus, smoothstep de A a B (deg). La
		/// valeur est le gain ; 0 : sans (l'ancien calcul au bit, NK_CS_RIG_CREUX=0).
		constexpr float64 kNkCsRigCreux = 0.0;
		constexpr int32 kNkCsRigCreuxIt = 20;
		constexpr float64 kNkCsRigCreuxR = 0.15;
		constexpr float64 kNkCsRigCreuxA = 120.0;
		constexpr float64 kNkCsRigCreuxB = 160.0;
		/// (16 h 00) 1 : la forme filtree (l'ecart de courbure lisse, la poussee amortie au bord) ; 0 : c1, la poussee
		/// sommet par sommet (essai rouge : plis neufs dans le creux) (NK_CS_RIG_CREUX_FILTRE).
		constexpr int32 kNkCsRigCreuxFiltre = 1;
		/// (23/12, lot -16c) 1 : la peau du creux GLISSE dans le plan tangent, de la zone comprimee vers la zone tiree
		/// (la direction donnee par la longueur des aretes), au lieu de la poussee le long de la normale ; 0 : la poussee
		/// (NK_CS_RIG_CREUX_GLISSE). Sans effet tant que kNkCsRigCreux vaut 0.
		constexpr int32 kNkCsRigCreuxGlisse = 0;
		/// (23/12, lot -16c suite) 1 : un maillage PLUS FIN dans le creux, pour les poses ecrites (NK_CS_RIG_POSES) : chaque
		/// face qui touche le creux recoit le milieu de ses aretes et son centre, poses par interpolation des poids et des
		/// formes correctrices de leurs parents (criteres_aisselle_fin.json) ; 0 : le maillage d'origine
		/// (NK_CS_RIG_RAFFINE). Les mesures internes du validateur restent sur le maillage d'origine.
		constexpr int32 kNkCsRigRaffine = 0;
		/// Le rayon du creux raffine autour de la tete humerale (m) (NK_CS_RIG_RAFFINE_R).
		constexpr float64 kNkCsRigRaffineR = 0.15;

		/// `entree` : les poids MakeHuman (os par os, paires creuses) ; `sommets` : la forme au repos (toute unite) ;
		/// `triangles` : les triangles du corps (3 indices par triangle) ; `pente` : par unite de `sommets` (<= 0 :
		/// partout). `sortie` : memes os, poids lisses (> 1e-6). Les sommets hors des triangles gardent leurs poids.
		void NkCsLisserPoids(const avatar::NkMhPoids &entree, const NkVector<math::NkVec3f> &sommets,
							 const NkVector<uint32> &triangles, uint32 tours, float64 alpha, float64 pente,
							 avatar::NkMhPoids &sortie);

	} // namespace studio
} // namespace nkentseu
