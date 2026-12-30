/**
 * @file NkArmature.h
 * @brief L'armature éditable : des os à tête, queue et roulis, leurs repères de joint, les opérations du mode
 *        édition, la symétrie X et l'import depuis des joints.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKARMATURE_H__
#define __NKENTSEU_NKANIMA_NKARMATURE_H__

// Rig/ : le rig 3D : armature editable (tete/queue/roulis), rig automatique, document du rig.
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/Rig/NkArmature.h
// DESCRIPTION: L'ARMATURE EDITABLE (le « mode Edition » de Blender) : des os
//   definis par une TETE, une QUEUE et un ROULIS, en espace modele, au repos.
//
// =============================================================================
//  CE QUE C'EST, ET CE QUE CE N'EST PAS
// =============================================================================
//  NkSkeletonDef (Skeleton/) est l'actif que la PEAU consomme : des matrices de
//  repos et leurs inverses. Il ne dit ni ou un os SE TERMINE, ni comment il
//  ROULE autour de lui-meme -- deux choses qu'un artiste manipule toute la
//  journee dans Blender, Maya ou le Skeleton Editor d'UE5. Cette structure les
//  porte, et produit l'actif (RestJointWorld) quand on la valide.
//
//  LE REPERE D'UN OS (convention de Blender, `vec_roll_to_mat3`) :
//    Y = tete -> queue ; X et Z = la rotation minimale qui amene (0,1,0) sur Y,
//    puis le roulis autour de Y. Origine = la tete.
//
//  LE REPERE DU JOINT = repere de l'os * `jointOffset`. Un os cree ici a un
//  decalage IDENTITE. Un os IMPORTE (glTF, FBX) garde son repere d'origine,
//  quel qu'il soit (bien des exporteurs mettent X le long de l'os) : le decalage
//  est calcule une fois a l'import (FromJoints). Editer la tete, la queue ou le
//  roulis fait tourner le joint AVEC l'os -- les pistes d'animation, ecrites
//  dans les reperes de joints, restent lisibles.
//
//  ⚠️ CONVENTIONS DE L'ESPACE MODELE : Y en haut (glTF). Le cote GAUCHE du
//     personnage est +X (face a +Z, comme glTF) -- c'est le cote « .L » des
//     noms (Blender met aussi .L du cote +X).
// -----------------------------------------------------------------------------

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le cote d'un os, lu dans son NOM d'abord (.L/.R, Left/Right...), sinon
		 * dans sa position (x > 0 : gauche).
		 */
		enum class NkBoneSide : uint8 { NK_BoneSide_Center = 0, NK_BoneSide_Left, NK_BoneSide_Right };

		/**
		 * @brief La forme d'affichage d'un os : octaèdre, bâton, enveloppe ou os segmenté (B-Bone).
		 */
		enum class NkBoneDisplay : uint8 {
			NK_BoneDisplay_Octahedral = 0, ///< Octaèdre.
			NK_BoneDisplay_Stick, ///< Bâton.
			NK_BoneDisplay_Envelope, ///< Enveloppe.
			NK_BoneDisplay_BBone, ///< Os segmenté (B-Bone).
			NK_BoneDisplay_Count ///< Nombre de formes d'affichage ; ce n'en est pas une.
		};

		/**
		 * @brief Un os de l'armature : tête, queue, roulis, parent, et les réglages de peau, d'affichage, de torsion et
		 *        d'aide.
		 * @ingroup NKAnima
		 */
		struct NkArmatureBone {
				NkString name; ///< Nom de l'os.
				/// @brief Identite PERSISTANTE (renommer, supprimer puis annuler, deplacer dans
				/// la liste : l'uid suit l'os). Les pistes d'animation s'y rattachent.
				uint32 uid = 0;
				int32 parent = -1; ///< Indice du parent (-1 : racine).
				math::NkVec3f head{0.f, 0.f, 0.f}; ///< Tête de l'os, au repos.
				math::NkVec3f tail{0.f, 0.1f, 0.f}; ///< Queue de l'os, au repos.
				/// @brief Roulis autour de l'axe tete -> queue, en RADIANS.
				float32 roll = 0.f;
				/// @brief Tete collee a la queue du parent (les deux bougent ensemble).
				bool connected = false;
				/// @brief L'os deforme la peau (les os de controle, eux, non).
				bool deform = true;
				/// @brief Groupe de couleur (-1 : selon le cote).
				int32 group = -1;
				/// @brief Rayon de l'enveloppe (affichage, poids par enveloppe) ; 0 = 10 % de la longueur.
				float32 envelope = 0.f;
				/// @brief Segments d'un B-Bone (affichage) ; 1 = os rigide.
				uint8 segments = 1;
				/// @brief Repere du joint = repere de l'os * jointOffset (identite pour un os ne ici).
				math::NkMat4f jointOffset = math::NkMat4f::Identity();
				/// @brief (07/12/2026) OS DE TORSION : vide pour un os ordinaire. Sinon, le nom
				/// de l'os SOURCE dont la torsion (decomposition balancement/torsion de sa rotation locale autour
				/// de l'axe du parent au repos) est recopiee, multipliee par twistFraction : + 0,5 quand la source
				/// est l'enfant du parent (avant-bras : hand ; cou : head), - 0,5 quand la source est le parent
				/// lui-meme (bras : l'os garde la moitie de la torsion a l'epaule). Les poids :
				/// NkRigDocument::AutoWeights.
				NkString twistSource;
				float32 twistFraction = 0.f; ///< Part de la torsion de twistSource recopiée (voir twistSource).
				/// @brief (08/12/2026, PLAN_epaule_rig) OS D'AIDE : vide pour un os ordinaire. Sinon, le
				/// nom de l'os SOURCE dont le BALANCEMENT (la rotation locale sans sa torsion autour de l'axe de la
				/// source au repos) est suivi, multiplie par swingFraction (0,5 : l'aide de l'epaule suit la moitie du
				/// bras). Pose par NkTwistConstraint (lien kind 1) ; cree par NkAutoRig sous NK_RIG34_AIDE=1 seulement.
				NkString swingSource;
				float32 swingFraction = 0.f; ///< Part du balancement de swingSource suivie (voir swingSource).
		};

		/**
		 * @brief L'armature éditable d'un modèle : la liste des os et les opérations du mode édition.
		 * Les opérations rendent l'indice touché, ou -1 si elles refusent. Utilisée depuis un seul fil (l'éditeur ou
		 * l'outil qui la possède).
		 * @ingroup NKAnima
		 */
		class NkArmature {
			public:
				NkVector<NkArmatureBone> bones; ///< Les os de l'armature.

				// ── Lecture ──────────────────────────────────────────────────────
				/**
				 * @brief Le nombre d'os.
				 * @return La taille de `bones`.
				 */
				uint32 Count() const {
					return (uint32)bones.Size();
				}

				/**
				 * @brief L'os d'un nom (comparaison exacte).
				 * @param name Le nom cherché.
				 * @return L'indice de l'os, ou -1.
				 */
				int32 Find(const char *name) const;
				/**
				 * @brief L'os d'un identifiant persistant.
				 * @param uid L'identifiant.
				 * @return L'indice de l'os, ou -1.
				 */
				int32 FindUid(uint32 uid) const;
				/**
				 * @brief La longueur d'un os, de la tête à la queue.
				 * @param i L'indice de l'os.
				 * @return La longueur ; 0 hors bornes.
				 */
				float32 Length(uint32 i) const;
				/**
				 * @brief Le repère de l'os : Y de la tête vers la queue, tourné du roulis, origine à la tête.
				 * @param i L'indice de l'os.
				 * @return Le repère, dans l'espace du modèle ; l'identité hors bornes.
				 */
				math::NkMat4f BoneMatrix(uint32 i) const;
				/**
				 * @brief Le repère du joint au repos (BoneMatrix * jointOffset) : ce que la peau voit.
				 * @param i L'indice de l'os.
				 * @return Le repère, dans l'espace du modèle.
				 */
				math::NkMat4f JointMatrix(uint32 i) const;
				/**
				 * @brief Le rayon d'enveloppe effectif.
				 * @param i L'indice de l'os.
				 * @return Le rayon posé, ou 10 % de la longueur s'il ne l'est pas.
				 */
				float32 EnvelopeRadius(uint32 i) const;
				/**
				 * @brief Le côté d'un os : par son nom d'abord, sinon par sa position (x > 0 : gauche).
				 * @param i L'indice de l'os.
				 * @return Le côté ; le centre hors bornes.
				 */
				NkBoneSide Side(uint32 i) const;
				/**
				 * @brief `ancestor` est-il `i` ou l'un de ses parents ?
				 * @param ancestor L'ancêtre supposé.
				 * @param i L'os testé.
				 * @return true si c'est le cas.
				 */
				bool IsAncestor(uint32 ancestor, uint32 i) const;
				/**
				 * @brief L'ordre topologique (parent avant enfant).
				 * @param out Reçoit les indices des os.
				 * @return false en cas de cycle.
				 */
				bool Topo(NkVector<uint32> &out) const;
				/**
				 * @brief Les repères de joints au repos, un par os : la pose de liaison, dans le monde.
				 * @param out Reçoit un repère par os.
				 */
				void RestJointWorld(NkVector<math::NkMat4f> &out) const;
				/**
				 * @brief Le repère local de repos d'un joint, relatif à son parent.
				 * @param i L'indice de l'os.
				 * @return Le repère ; l'identité hors bornes.
				 */
				math::NkMat4f RestJointLocal(uint32 i) const;

				// ── Operations du mode Edition (rendent l'indice touche, -1 si refus) ──
				/**
				 * @brief Ajoute un os.
				 * @param name Le nom voulu, rendu unique.
				 * @param head La tête, dans l'espace du modèle.
				 * @param tail La queue, dans l'espace du modèle.
				 * @param parent L'indice du parent ; -1 ou hors bornes pour une racine.
				 * @param connected true : la tête est collée à la queue du parent.
				 * @return L'indice du nouvel os.
				 */
				int32 Add(const char *name, const math::NkVec3f &head, const math::NkVec3f &tail, int32 parent = -1,
						  bool connected = false);
				/**
				 * @brief Ajoute un enfant connecté qui part de la queue de `i` et finit en `tail`.
				 * @param i L'indice de l'os parent.
				 * @param tail La queue du nouvel os.
				 * @return L'indice du nouvel os, ou -1 hors bornes.
				 */
				int32 Extrude(uint32 i, const math::NkVec3f &tail);
				/**
				 * @brief Coupe un os en `cuts + 1` os connectés ; les enfants passent au dernier.
				 * @param i L'indice de l'os.
				 * @param cuts Le nombre de coupes, de 1 à 64.
				 * @return false hors bornes ou si `cuts` est hors de [1, 64].
				 */
				bool Subdivide(uint32 i, uint32 cuts);
				/**
				 * @brief Supprime un os : ses enfants passent à son parent, déconnectés.
				 * @param i L'indice de l'os.
				 * @param remap Optionnel (nullptr) : reçoit, pour chaque ancien indice, le nouveau (-1 pour `i`).
				 * @return false hors bornes.
				 */
				bool Remove(uint32 i, NkVector<int32> *remap = nullptr);
				/**
				 * @brief Déplace la tête ; une tête connectée entraîne la queue du parent.
				 * @param i L'indice de l'os.
				 * @param p La nouvelle tête, dans l'espace du modèle.
				 */
				void SetHead(uint32 i, const math::NkVec3f &p);
				/**
				 * @brief Déplace la queue ; les enfants connectés suivent.
				 * @param i L'indice de l'os.
				 * @param p La nouvelle queue, dans l'espace du modèle.
				 */
				void SetTail(uint32 i, const math::NkVec3f &p);
				/**
				 * @brief Déplace l'os entier (tête et queue).
				 * @param i L'indice de l'os.
				 * @param d Le déplacement, dans l'espace du modèle.
				 */
				void Translate(uint32 i, const math::NkVec3f &d);
				/**
				 * @brief Règle le roulis d'un os.
				 * @param i L'indice de l'os ; hors bornes, rien ne change.
				 * @param radians Le roulis autour de l'axe tête vers queue, en radians.
				 */
				void SetRoll(uint32 i, float32 radians);
				/**
				 * @brief Change le parent d'un os ; refuse un cycle.
				 * @param i L'indice de l'os.
				 * @param parent L'indice du nouveau parent, ou -1 pour une racine.
				 * @param connected true : la tête saute à la queue du parent.
				 * @return false hors bornes ou si l'os deviendrait son propre ancêtre.
				 */
				bool SetParent(uint32 i, int32 parent, bool connected);
				/**
				 * @brief Renomme un os ; un nom déjà pris reçoit un suffixe « .001 ».
				 * @param i L'indice de l'os.
				 * @param name Le nom voulu.
				 * @return Le nom posé ; vide hors bornes.
				 */
				NkString Rename(uint32 i, const char *name);
				/**
				 * @brief Le nom libre le plus proche du nom voulu (« Os », « Os.001 »...).
				 * @param wanted Le nom voulu.
				 * @param skip L'indice d'un os à ne pas compter (celui qu'on renomme) ; -1 pour aucun.
				 * @return Le nom libre (nouvelle chaîne).
				 */
				NkString UniqueName(const char *wanted, int32 skip = -1) const;
				/**
				 * @brief La symétrie X : crée ou met à jour le miroir d'un os.
				 * Nom miroir (.L et .R ; un os de côté sans suffixe reçoit .L ou .R), tête et queue en x vers -x,
				 * roulis opposé, parent miroir s'il existe.
				 * @param i L'indice de l'os.
				 * @return L'indice du miroir ; -1 pour un os du centre.
				 */
				int32 Symmetrize(uint32 i);

				// ── Import ───────────────────────────────────────────────────────
				/**
				 * @brief Une armature depuis des joints (glTF, FBX, clip) : la tête au joint, la queue vers les enfants
				 * (ou prolongée pour une feuille), le roulis et le décalage calculés pour que JointMatrix(i) rende
				 * exactement `world[i]`.
				 * @param world Le repère monde de chaque joint.
				 * @param parent Le parent de chaque joint (-1 pour une racine).
				 * @param names Le nom de chaque joint (copié).
				 * @param n Le nombre de joints.
				 * @return L'armature.
				 */
				static NkArmature FromJoints(const math::NkMat4f *world, const int32 *parent, const NkString *names,
											 uint32 n);

				/**
				 * @brief La relecture des os de torsion et des os d'aide (extras glTF par nœud, ou tout autre format).
				 * @param sources La source de torsion de chaque os ; nullptr pour aucune.
				 * @param fractions La fraction de torsion de chaque os ; nullptr pour 0.
				 * @param n Le nombre d'entrées (au plus Count() lues).
				 * @param swingSources Optionnel (nullptr) : la source de balancement de chaque os d'aide.
				 * @param swingFractions Optionnel (nullptr) : la fraction de balancement de chaque os d'aide.
				 * @return Le nombre d'os de torsion et d'aide dont la source existe dans l'armature (ceux que
				 *         NkTwistConstraint::Build contraindra).
				 */
				uint32 ImportTwist(const NkString *sources, const float32 *fractions, uint32 n,
								   const NkString *swingSources = nullptr, const float32 *swingFractions = nullptr) {
					uint32 constrained = 0;
					for (uint32 i = 0; i < n && i < Count(); ++i) {
						bones[i].twistSource = sources != nullptr ? sources[i] : NkString();
						bones[i].twistFraction = fractions != nullptr ? fractions[i] : 0.f;
						if (!bones[i].twistSource.Empty() && Find(bones[i].twistSource.CStr()) >= 0) {
							++constrained;
						}
						bones[i].swingSource = swingSources != nullptr ? swingSources[i] : NkString();
						bones[i].swingFraction = swingFractions != nullptr ? swingFractions[i] : 0.f;
						if (!bones[i].swingSource.Empty() && Find(bones[i].swingSource.CStr()) >= 0) {
							++constrained;
						}
					}
					return constrained;
				}

				// ── Noms et cotes ────────────────────────────────────────────────
				/**
				 * @brief Le nom miroir : « bras.L » donne « bras.R », « LeftArm » donne « RightArm », « main_gauche »
				 * donne « main_droite »...
				 * @param name Le nom.
				 * @return Le nom miroir ; vide si le nom ne dit pas de côté.
				 */
				static NkString MirrorName(const char *name);
				/**
				 * @brief Le côté dit par le nom seul.
				 * @param name Le nom.
				 * @return Le côté ; le centre si le nom n'en dit rien.
				 */
				static NkBoneSide SideOfName(const char *name);

				/// @brief Le compteur d'uid (le prochain a donner).
				uint32 nextUid = 1;

			private:
				uint32 NewUid() {
					return nextUid++;
				}
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKARMATURE_H__
