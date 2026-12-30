/**
 * @file NkAutoRig.h
 * @brief Le rig automatique : des repères détectés sur le maillage (ou posés à la main), l'armature construite depuis
 *        eux, ses contrôles, et l'IK à deux os.
 * @details Rig/ : le rig 3D : armature editable (tete/queue/roulis), rig automatique, document du rig.
 *
 *          FICHIER: NKAnima/Rig/NkAutoRig.h
 *          LE RIG AUTOMATIQUE (facon Mixamo, AccuRIG d'iClone) : a partir
 *            d'un maillage SANS squelette, poser un squelette MODELE (humanoide,
 *            quadrupede, chaine) en le calant sur le maillage.
 *
 *            1. DETECTER des REPERES (menton, poignets, coudes, aine, genoux...) par la
 *               geometrie seule : la boite, des COUPES horizontales du maillage (on
 *               compte ses ilots : deux jambes sous l'aine, un tronc au-dessus), la
 *               symetrie gauche/droite, l'axe principal des bras.
 *            2. L'UTILISATEUR CORRIGE les reperes a la main (ils se deplacent dans la
 *               vue ; la symetrie deplace le repere miroir avec).
 *            3. CONSTRUIRE l'armature depuis les reperes (noms .L/.R, parents, roulis).
 *            4. ENGENDRER les CONTROLES (Rigify, Control Rig d'UE5) : IK a deux os des
 *               bras et des jambes (cible + pole), la colonne, la racine, le regard.
 *
 *          ⚠️ CONVENTIONS : Y en haut, le personnage regarde +Z, sa gauche est +X
 *             (glTF). Un maillage couche ou tourne donne des reperes faux -- ils se
 *             corrigent a la main, et le rapport dit ce qui a ete suppose.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKAUTORIG_H__
#define __NKENTSEU_NKANIMA_NKAUTORIG_H__

#include "NKAnima/Rig/NkArmature.h"
#include "NKAnima/Skin/NkSkinMesh.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le gabarit du rig automatique : humanoïde, quadrupède ou chaîne (queue, tentacule, serpent).
		 * @ingroup NKAnima
		 */
		enum class NkRigTemplate : uint8 {
			NK_RigTemplate_Humanoid = 0, ///< Humanoïde.
			NK_RigTemplate_Quadruped, ///< Quadrupède.
			NK_RigTemplate_Chain, ///< Chaîne : queue, tentacule, serpent.
			NK_RigTemplate_Count ///< Nombre de gabarits ; ce n'en est pas un.
		};
		/**
		 * @brief Le nom affiché d'un gabarit.
		 * @param t Le gabarit.
		 * @return « Humanoide », « Quadrupede » ou « Chaine (queue, tentacule, serpent) » ; « ? » hors de
		 * l'énumération. Chaîne statique.
		 * @ingroup NKAnima
		 */
		const char *NkRigTemplateName(NkRigTemplate t);

		/**
		 * @brief Un REPERE du rig automatique.
		 */
		struct NkRigLandmark {
				NkString id;	///< « poignet.L » (le suffixe dit le cote, la symetrie s'en sert)
				NkString label; ///< « Poignet gauche »
				math::NkVec3f position{0.f, 0.f, 0.f}; ///< Position du repère.
				bool manual = false; ///< deplace par l'utilisateur (ou l'IA) depuis la detection
		};

		/**
		 * @brief Le compte rendu de la détection des repères : ce qui a été trouvé, ce qui a été supposé, et les
		 * mesures du corps.
		 * @ingroup NKAnima
		 */
		struct NkAutoRigReport {
				bool ok = false; ///< Vrai si la détection a abouti.
				NkString message; ///< ce qui a ete trouve, ce qui a ete suppose
				float32 height = 0.f; ///< Hauteur mesurée du corps.
				float32 groinY = 0.f; ///< Hauteur mesurée de l'entrejambe.
				float32 halfTrunk = 0.f; ///< Demi-largeur médiane mesurée du tronc.
				uint32 slices = 0; ///< Nombre de tranches analysées.
		};

		/**
		 * @brief Les réglages de la détection et de la construction.
		 * @ingroup NKAnima
		 */
		struct NkAutoRigOptions {
				uint32 slices = 96;	   ///< coupes horizontales du maillage
				uint32 chainLinks = 6; ///< NK_RigTemplate_Chain : nombre d'os
				uint32 vertebrae = 3;  ///< humanoide : os de la colonne (bassin compris)
				/// @brief (08/12/2026, D8) humanoide : la PROFONDEUR (z) de l'epaule est posee au milieu
				/// de l'avant et de l'arriere du corps, dans la tranche du maillage a sa hauteur et a son ecartement
				/// (le point de l'axe du bras prolonge sortait du volume, derriere le dos, sur un bras en A tourne vers
				/// l'avant). Coude, poignet et main gardent leur calcul. Faux par defaut : les reperes d'avant, au bit.
				bool landmarksInsideVolume = false;
		};

		/**
		 * @brief Les repères d'un gabarit à leur place par défaut dans une boîte, sans maillage : un point de départ
		 * que l'utilisateur pose lui-même.
		 * @param t Le gabarit.
		 * @param bmin Le coin bas de la boîte, dans l'espace du modèle.
		 * @param bmax Le coin haut de la boîte.
		 * @param out Reçoit les repères (remplacé).
		 * @ingroup NKAnima
		 */
		void NkRigDefaultLandmarks(NkRigTemplate t, const math::NkVec3f &bmin, const math::NkVec3f &bmax,
								   NkVector<NkRigLandmark> &out);
		/**
		 * @brief Détecte les repères sur le maillage, en positions de repos.
		 * @param mesh Le maillage de la peau.
		 * @param t Le gabarit.
		 * @param opt Les réglages (nombre de coupes, os de la colonne...).
		 * @param out Reçoit les repères.
		 * @param report Optionnel (nullptr) : reçoit le compte rendu.
		 * @return false si le maillage n'a aucun triangle ou si la détection échoue.
		 * @ingroup NKAnima
		 */
		bool NkRigDetectLandmarks(const NkSkinMesh &mesh, NkRigTemplate t, const NkAutoRigOptions &opt,
								  NkVector<NkRigLandmark> &out, NkAutoRigReport *report = nullptr);
		/**
		 * @brief Le repère d'un id.
		 * @param l Les repères.
		 * @param id L'id cherché (« poignet.L »).
		 * @return Son indice, ou -1.
		 * @ingroup NKAnima
		 */
		int32 NkRigFindLandmark(const NkVector<NkRigLandmark> &l, const char *id);
		/**
		 * @brief Déplace un repère ; il devient manuel.
		 * @param l Les repères ; modifiés en place.
		 * @param id L'id du repère.
		 * @param p La nouvelle position, dans l'espace du modèle.
		 * @param symmetry true : son miroir (poignet.L et poignet.R) suit en miroir X.
		 * @return false si l'id n'existe pas.
		 * @ingroup NKAnima
		 */
		bool NkRigMoveLandmark(NkVector<NkRigLandmark> &l, const char *id, const math::NkVec3f &p, bool symmetry);
		/**
		 * @brief Construit l'armature du modèle depuis les repères.
		 * @param t Le gabarit.
		 * @param l Les repères.
		 * @param opt Les réglages (os de la colonne, maillons d'une chaîne...).
		 * @param out Reçoit l'armature.
		 * @return false si les repères ne suffisent pas au gabarit.
		 * @ingroup NKAnima
		 */
		bool NkRigBuildArmature(NkRigTemplate t, const NkVector<NkRigLandmark> &l, const NkAutoRigOptions &opt,
								NkArmature &out);

		// =====================================================================
		// LES CONTROLES (Rigify / Control Rig)
		// =====================================================================
		/**
		 * @brief La sorte d'un contrôle du rig.
		 * @ingroup NKAnima
		 */
		enum class NkRigControlKind : uint8 {
			NK_RigControlKind_IK_Two_Bone = 0, ///< bras, jambe : cible de l'extremite + pole du coude/genou
			NK_RigControlKind_Spine,		   ///< la colonne : une poignee au sommet, la chaine se courbe
			NK_RigControlKind_Root,			   ///< deplace tout le personnage
			NK_RigControlKind_Look_At,		   ///< la tete vise la cible
			NK_RigControlKind_Count ///< Nombre de genres de contrôle ; ce n'en est pas un.
		};
		/**
		 * @brief Le nom affiché d'une sorte de contrôle.
		 * @param k La sorte.
		 * @return « IK a deux os », « Colonne », « Racine » ou « Regard » ; « ? » hors de l'énumération. Chaîne
		 * statique.
		 * @ingroup NKAnima
		 */
		const char *NkRigControlKindName(NkRigControlKind k);

		/**
		 * @brief Un contrôle du rig : une poignée qui pilote une chaîne d'os.
		 * @ingroup NKAnima
		 */
		struct NkRigControl {
				NkString name; ///< « IK_bras.L »
				NkRigControlKind kind = NkRigControlKind::NK_RigControlKind_IK_Two_Bone; ///< Genre du contrôle.
				NkVector<int32> chain;				 ///< os, de la racine de la chaine a son bout
				math::NkVec3f target{0.f, 0.f, 0.f}; ///< au repos : le bout de la chaine
				math::NkVec3f pole{0.f, 0.f, 0.f};	 ///< IK : ou pointe le coude / le genou
				bool active = true; ///< Vrai : le contrôle est actif.
		};

		/**
		 * @brief Les contrôles d'un gabarit, sur l'armature construite (trouvés par les noms du gabarit).
		 * @param t Le gabarit.
		 * @param arm L'armature.
		 * @param out Reçoit les contrôles (remplacé).
		 * @ingroup NKAnima
		 */
		void NkRigGenerateControls(NkRigTemplate t, const NkArmature &arm, NkVector<NkRigControl> &out);

		/**
		 * @brief L'IK à deux os en 3D : la chaîne a, b, c (positions monde) atteint la cible, le coude dans le plan (a,
		 *        cible, pôle).
		 * @param a La position de la racine (épaule, hanche).
		 * @param b La position du milieu (coude, genou).
		 * @param c La position du bout (poignet, cheville).
		 * @param target La cible du bout.
		 * @param pole Le point vers lequel plier le milieu.
		 * @param bOut Reçoit la nouvelle position de `b`.
		 * @param cOut Reçoit la nouvelle position de `c`.
		 * @return false si la cible est hors de portée (la chaîne se tend alors vers elle).
		 * @ingroup NKAnima
		 */
		bool NkSolveTwoBoneIK(const math::NkVec3f &a, const math::NkVec3f &b, const math::NkVec3f &c,
							  const math::NkVec3f &target, const math::NkVec3f &pole, math::NkVec3f &bOut,
							  math::NkVec3f &cOut);
		/**
		 * @brief La même IK, sur des matrices monde de joints : les trois joints tournent (rotation minimale) pour
		 * arriver sur les positions résolues. Les enfants de la chaîne ne sont pas touchés : l'appelant refait la FK.
		 * @param world Les matrices monde ; celles de `ia`, `ib` et `ic` sont modifiées.
		 * @param ia L'indice de la racine de la chaîne.
		 * @param ib L'indice du milieu.
		 * @param ic L'indice du bout.
		 * @param target La cible du bout, dans le monde.
		 * @param pole Le point vers lequel plier le milieu, dans le monde.
		 * @return false si la cible est hors de portée.
		 * @ingroup NKAnima
		 */
		bool NkApplyTwoBoneIK(math::NkMat4f *world, uint32 ia, uint32 ib, uint32 ic, const math::NkVec3f &target,
							  const math::NkVec3f &pole);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKAUTORIG_H__
