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
		constexpr int32 kNkCsRigMode = 0;
		/// (06/12, nkcharacter-modele-6) Le rythme scapulo-humeral : la part de l'elevation du bras, au-dela de
		/// max(30 deg, angle du repos), prise par la ceinture (clavicule et omoplate) ; 0 : la ceinture ne bouge pas
		/// (l'etat juge par Rodolf le 06/12). Anatomie : environ 1/3 (2 deg gleno-humeraux pour 1 scapulo-thoracique).
		/// NK_CS_RIG_RYTHME=<k> le remplace (mutation de retour).
		/// (06/12, nkcharacter-modele-7) 1/3 retenu (mesure_bras.py, rig_m7 : montee du dessus de l'epaule a 160 deg cote
		/// -2,76 -> -0,70 cm, retournees locales 28 -> 13 poses rouges, auto-intersections 27 -> 7) ; l'ancienne valeur,
		/// gardee : 0.0 (ceinture immobile, l'etat juge ROUGE par Rodolf).
		constexpr float64 kNkCsRigRythme = 1.0 / 3.0;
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

		/// `entree` : les poids MakeHuman (os par os, paires creuses) ; `sommets` : la forme au repos (toute unite) ;
		/// `triangles` : les triangles du corps (3 indices par triangle) ; `pente` : par unite de `sommets` (<= 0 :
		/// partout). `sortie` : memes os, poids lisses (> 1e-6). Les sommets hors des triangles gardent leurs poids.
		void NkCsLisserPoids(const avatar::NkMhPoids &entree, const NkVector<math::NkVec3f> &sommets,
							 const NkVector<uint32> &triangles, uint32 tours, float64 alpha, float64 pente,
							 avatar::NkMhPoids &sortie);

	} // namespace studio
} // namespace nkentseu
