/**
 * @file NkRtConstraints.h
 * @brief Les contraintes d'os en temps réel : IK d'une chaîne (FABRIK), chaîne sur une courbe, allonge douce, visée,
 *        limites d'angle et copie de rotation.
 * @details LES CONTRAINTES D'OS, par image (14/10/2026) :
 *          l'IK d'une chaine de N os, la visee (regarder une cible), les limites d'angle.
 *
 *          D'OU VIENT CE FICHIER. Le document produit de NkAnimaEditor (design/07, § 4.4,
 *          manque n° 7) : « aucune contrainte n'est posee sur les os : chaine IK a plus de
 *          deux os, copie de rotation, limites d'angle ». NKAnima n'offrait que deux IK a
 *          deux os (NkRtSolveTwoBone, NkRtSolveTwoBoneHinge) et une borne de TORSION
 *          (NkRtTwist.h) : rien pour une queue, un tentacule, un doigt, un cou de serpent
 *          (le rig vise aussi les creatures, decision du 05/10) ; rien pour que les yeux du
 *          patient de PV3DE regardent le medecin, ou qu'un personnage de Nogee suive le
 *          joueur des yeux ; aucune borne de BALANCEMENT (le cone d'une epaule, d'une
 *          hanche). Ces trois outils sont ici, en fonctions pures sur des matrices MONDE,
 *          avec la meme convention que les autres solveurs du dossier :
 *            world[j] = world[parent(j)] * local[j] ; les sous-arbres sont rafraichis depuis
 *            `local`, qui n'est PAS mis a jour (l'appelant relit le local dans `world`).
 *          Rien n'est suppose des reperes des os : l'axe qui vise, l'axe de torsion sont des
 *          REGLAGES, dits dans le repere de l'os.
 *
 *          LE DOSAGE EST UN VRAI POIDS (note « un poids applique chaque image devient un
 *          taux », 26/09). Chaque fonction part de la pose qu'on lui DONNE (l'animation de
 *          cette image) et rend, au poids w, la rotation locale a la fraction w du chemin
 *          entre cette pose et la solution : a 0,5, la moitie de l'angle, mesuree par le
 *          banc. Cela suppose que l'appelant redonne chaque image la pose d'ANIMATION, et
 *          non le resultat de l'image precedente : c'est la reference stable.
 *
 *          CE QUI N'EST PAS FAIT, et dit : pendant la resolution, la chaine IK ne tient que
 *          le PLI de chaque joint (maxBend), pas les limites en ellipse ni la torsion
 *          (NkRtLimitBone se pose APRES : le bout peut alors manquer la cible, et la distance
 *          rendue le dit).
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTCONSTRAINTS_H__
#define __NKENTSEU_NKANIMA_NKRTCONSTRAINTS_H__

#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────
			/**
			 * @brief Les mutations du banc des contraintes : un défaut volontaire, allumé dans le même binaire, que le
			 * banc doit voir. Même principe que NkRtMutation (NkRtRig.h), dans un registre à part. Le produit ne les
			 * pose jamais ; seul le banc appelle NkRtConstraintSetMutations.
			 * @ingroup NKAnima
			 */
			enum NkRtConstraintMutation : uint32 {
				NK_RtConstraintMutation_None = 0u, ///< Aucune contre-épreuve : le produit.
				NK_RtConstraintMutation_Chain_No_Anchor = 1u
														  << 0, ///< chaine IK : la passe qui recolle la base est sautee
				NK_RtConstraintMutation_Chain_Pole_Off = 1u << 1, ///< chaine IK : le pole est ignore
				NK_RtConstraintMutation_Aim_No_Limit = 1u << 2,	  ///< visee : le cone est ignore
				NK_RtConstraintMutation_Aim_No_Up = 1u << 3, ///< visee : l'axe haut est ignore (plus court chemin seul)
				NK_RtConstraintMutation_Limit_Off = 1u << 4, ///< limites d'angle : rien n'est borne
				NK_RtConstraintMutation_Weight_Full = 1u << 5, ///< dosage : le poids est ignore (1 partout)
				NK_RtConstraintMutation_Spline_Chord =
					1u << 7, ///< chaine sur une courbe : le polygone des points au lieu de la courbe
				NK_RtConstraintMutation_Chain_No_Check =
					1u << 8, ///< chaines : la filiation des joints n'est plus verifiee (une chaine fausse est resolue)
				NK_RtConstraintMutation_Soft_Reach_Off = 1u
														 << 9, ///< allonge douce : la distance est rendue telle quelle
				NK_RtConstraintMutation_Pole_Flat =
					1u << 10, ///< pole depuis la pose : le pied du milieu sur la droite (aucun cote)
				NK_RtConstraintMutation_Bend_Free = 1u << 11, ///< chaine IK : le pli maximal des joints est ignore
				NK_RtConstraintMutation_Copy_World_Naive =
					1u << 6, ///< copie de rotation : l'ecart de la source est pris a son repos du MONDE (le parent qui
							 ///< tourne entraine la cible)
			};

			/**
			 * @brief Allume des mutations (banc seulement) pour tout le processus.
			 * @param bits Une combinaison de NkRtConstraintMutation ; 0 les éteint toutes.
			 * @note État global, sans verrou : à poser avant de lancer les fils qui résolvent des contraintes.
			 * @ingroup NKAnima
			 */
			void NkRtConstraintSetMutations(uint32 bits) noexcept;
			/**
			 * @brief Les mutations allumées.
			 * @return La combinaison de NkRtConstraintMutation en vigueur (0 hors du banc).
			 * @ingroup NKAnima
			 */
			[[nodiscard]] uint32 NkRtConstraintMutations() noexcept;

			/**
			 * @brief Une mutation est-elle allumée ?
			 * @param bit Une valeur de NkRtConstraintMutation.
			 * @return true si elle est allumée.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] inline bool NkRtConstraintMutated(uint32 bit) noexcept {
				return (NkRtConstraintMutations() & bit) != 0u;
			}

			/// @brief Le plus grand nombre de joints d'une chaine (les tableaux de travail sont sur
			/// la pile : aucune allocation par image).
			constexpr uint32 kNkRtChainMax = 32u;

			// ── 1. L'IK D'UNE CHAINE DE N OS (FABRIK) ─────────────────────────────
			/**
			 * @brief Les réglages de l'IK d'une chaîne de N os (FABRIK).
			 * @ingroup NKAnima
			 */
			struct NkRtChainIKSettings {
					uint32 iterations = 24;	   ///< passes aller-retour au plus
					float32 tolerance = 1e-5f; ///< distance au but suffisante (unites du monde : 0,01 mm)
					float32 weight = 1.f;	   ///< dosage depuis la pose donnee (0 : rien ne bouge, au bit pres)
					bool usePole = false;	   ///< plier les joints interieurs du cote de `pole`
					NkVec3f pole = {0.f, 0.f,
									0.f}; ///< un POINT du monde (le genou d'une patte d'insecte, le dos d'une queue)
					bool useEndRotation =
						false; ///< le bout prend l'orientation `endRotation` (la main tournee par son controle)
					NkRtQuat endRotation; ///< orientation MONDE du bout, si useEndRotation
					/// @brief Le PLI le plus grand a chaque joint interieur (radians, entre son os et celui
					/// d'avant) : une queue, un tentacule, une colonne ne se cassent pas en un point.
					/// Tenu PENDANT la resolution (passe de la base vers le bout) ; une cible que la
					/// chaine ne peut pas atteindre sans plier davantage n'est pas atteinte (la
					/// distance rendue le dit). pi : aucune borne. Une chaine bornee converge plus
					/// lentement : 64 passes (mesure : 9 joints a 15 degres, 0,15 mm apres 24
					/// passes, sous 0,1 mm avec 64). Avec un pole, le pole tourne
					/// ensuite chaque joint autour de ses voisins : le pli des voisins n'est plus
					/// garanti (mesure a faire le jour ou l'on combine les deux).
					float32 maxBend = 3.14159265f;
			};

			/**
			 * @brief Le résultat de l'IK d'une chaîne.
			 * @ingroup NKAnima
			 */
			struct NkRtChainIKResult {
					float32 distance = 0.f; ///< distance restante du bout a la cible
					uint32 iterations = 0;	///< passes faites
					bool reached = false;	///< distance <= tolerance
			};

			/**
			 * @brief Tourne une chaîne pour que son bout atteigne la cible.
			 * La base ne bouge pas ; aucun os ne s'allonge (les distances entre joints de la chaîne sont gardées). Hors
			 * d'allonge, la chaîne se tend vers la cible. Les tableaux de travail sont sur la pile : aucune allocation.
			 * @param rig Le squelette.
			 * @param local La pose locale, pour rafraîchir les sous-arbres.
			 * @param world La pose monde ; modifiée en place.
			 * @param chain Les joints, de la base au bout ; chacun est un ancêtre du suivant (des os intermédiaires
			 * sont permis et suivent leur ancêtre).
			 * @param count Le nombre de joints, de 2 à kNkRtChainMax.
			 * @param target La cible du bout, dans le monde.
			 * @param settings Les réglages.
			 * @return La distance restante, les passes faites, et si la cible est atteinte ; un résultat vide si la
			 * chaîne est refusée.
			 * @ingroup NKAnima
			 */
			NkRtChainIKResult NkRtSolveChainIK(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
											   const uint32 *chain, uint32 count, const NkVec3f &target,
											   const NkRtChainIKSettings &settings);

			/**
			 * @brief Le passage de FK à IK sans saut : le pôle qui fait refaire à une IK à deux os le pli de la pose
			 * donnée. C'est le milieu `b` poussé de `distance` hors de la droite (a, c), du côté où il plie. Avec la
			 * cible à la place de `c` et l'orientation du bout égale à celle de `c`, l'IK rend la pose FK. Le sens IK
			 * vers FK n'a besoin de rien : les rotations locales se relisent dans la pose.
			 * @param world La pose monde.
			 * @param a Le joint de base.
			 * @param b Le joint du milieu.
			 * @param c Le joint du bout.
			 * @param distance La distance du pôle à `b`, dans l'unité du monde.
			 * @param fallback La direction (unitaire) prise depuis `b` quand le membre est tendu et n'a pas de côté.
			 * @return Le pôle, dans le monde.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] NkVec3f NkRtPoleFromPose(const math::NkMat4f *world, uint32 a, uint32 b, uint32 c,
												   float32 distance, const NkVec3f &fallback) noexcept;

			// ── 1 bis. LA CHAINE SUR UNE COURBE (IK de courbe : colonne, queue, serpent) ──
			/// @brief Le plus grand nombre de points de controle d'une courbe.
			constexpr uint32 kNkRtSplineMaxPoints = 16u;

			/**
			 * @brief Les réglages de la chaîne posée sur une courbe.
			 * @ingroup NKAnima
			 */
			struct NkRtSplineIKSettings {
					float32 weight = 1.f;		   ///< dosage depuis la pose donnee
					uint32 samplesPerSegment = 32; ///< finesse de la courbe (au plus 64 par segment)
					bool useEndRotation = false;   ///< le bout prend l'orientation `endRotation`
					NkRtQuat endRotation; ///< Orientation imposée au bout quand useEndRotation est vrai.
			};

			/**
			 * @brief Pose une chaîne sur la courbe Catmull-Rom qui passe par des points de contrôle (IK de courbe :
			 * colonne, queue, serpent). La courbe est translatée pour partir de la base, qui ne bouge pas. Chaque joint
			 * est le premier point de la courbe, après le précédent, à la distance de son os : aucun os ne s'allonge.
			 * Si la courbe est plus courte que la chaîne, la suite continue droit dans la tangente de fin.
			 * @param rig Le squelette.
			 * @param local La pose locale.
			 * @param world La pose monde ; modifiée en place.
			 * @param chain Les joints, de la base au bout.
			 * @param count Le nombre de joints.
			 * @param points Les points de contrôle, dans le monde.
			 * @param pointCount Le nombre de points, de 2 à kNkRtSplineMaxPoints.
			 * @param settings Les réglages.
			 * @return La longueur de chaîne posée hors de la courbe (0 : toute la chaîne est dessus) ; -1 si la chaîne
			 * ou les points sont refusés.
			 * @ingroup NKAnima
			 */
			float32 NkRtSolveSplineIK(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
									  const uint32 *chain, uint32 count, const NkVec3f *points, uint32 pointCount,
									  const NkRtSplineIKSettings &settings);

			// ── 1 ter. L'ALLONGE DOUCE (le genou qui ne claque pas) ─────────────────
			/**
			 * @brief L'allonge douce : la distance de la base à la cible, rapprochée près de l'extension complète pour
			 * que le genou ne claque pas. Près de l'extension, l'angle d'un membre à deux os varie comme la racine de
			 * (L - d) : le dernier millimètre de cible déplie le genou de plusieurs degrés d'un coup. Au-delà de L - s,
			 * d devient (L - s) + s (1 - exp(-(d - (L - s)) / s)) : continue, de pente 1 en L - s, jamais au-delà de L.
			 * Le prix : au-delà de L - s, le bout n'atteint plus tout à fait la cible.
			 * @param d La distance de la base à la cible.
			 * @param totalLength La longueur totale du membre (L).
			 * @param softness La zone douce (s), bornée à `totalLength` ; <= 0 rend `d` tel quel.
			 * @return La distance rapprochée.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtSoftReachDistance(float32 d, float32 totalLength, float32 softness) noexcept;
			/**
			 * @brief La cible rapprochée de la base selon NkRtSoftReachDistance.
			 * @param base La base du membre, dans le monde.
			 * @param target La cible, dans le monde.
			 * @param totalLength La longueur totale du membre.
			 * @param softness La zone douce.
			 * @return La cible rapprochée ; `target` telle quelle si elle est sur la base.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] NkVec3f NkRtSoftReachTarget(const NkVec3f &base, const NkVec3f &target, float32 totalLength,
													  float32 softness) noexcept;

			// ── 2. LA VISEE (regarder une cible) ──────────────────────────────────
			/**
			 * @brief Les réglages de la visée.
			 * @ingroup NKAnima
			 */
			struct NkRtAimSettings {
					NkVec3f aimAxis = {0.f, 0.f, 1.f}; ///< l'axe de l'os (son repere) qui doit viser
					NkVec3f upAxis = {0.f, 1.f, 0.f};  ///< l'axe de l'os tenu vers `upWorld` (le roulis)
					NkVec3f upWorld = {0.f, 1.f, 0.f}; ///< le haut du monde
					bool keepUp = true;				///< faux : rotation la plus courte (le roulis de la pose est garde)
					float32 maxAngle = 3.14159265f; ///< le cone (radians) autour de la visee de la pose donnee
					float32 weight = 1.f;			///< dosage depuis la pose donnee
			};

			/**
			 * @brief Tourne un os pour que son axe de visée pointe vers la cible, sans sortir d'un cône autour de la
			 * direction qu'il avait dans la pose donnée.
			 * @param rig Le squelette.
			 * @param local La pose locale.
			 * @param world La pose monde ; modifiée en place.
			 * @param bone L'os qui vise.
			 * @param target La cible, dans le monde.
			 * @param settings Les réglages (axes, cône, dosage).
			 * @return L'angle qui reste entre l'axe et la cible, en radians (0 si atteinte, l'excès du cône sinon) ; -1
			 * si l'os est hors du squelette.
			 * @ingroup NKAnima
			 */
			float32 NkRtAimBone(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world, uint32 bone,
								const NkVec3f &target, const NkRtAimSettings &settings);

			// ── 3. LES LIMITES D'ANGLE (balancement en ellipse + torsion) ─────────
			/**
			 * @brief La limite d'angle d'une articulation : un balancement en ellipse et une torsion bornée.
			 * @ingroup NKAnima
			 */
			struct NkRtSwingTwistLimit {
					NkVec3f twistAxis = {0.f, 1.f, 0.f}; ///< l'axe de l'os (repere de reference)
					NkVec3f swingAxis = {0.f, 0.f, 1.f}; ///< le premier axe de balancement (orthogonalise a twistAxis)
					float32 swing1 = 3.14159265f;		 ///< demi-angle autour de swingAxis (radians)
					float32 swing2 = 3.14159265f;		 ///< demi-angle autour de twistAxis x swingAxis
					float32 twistMin = -3.14159265f;	 ///< torsion admise (radians)
					float32 twistMax = 3.14159265f; ///< Torsion maximale admise (radians).
			};

			/**
			 * @brief Borne une rotation locale autour de sa référence.
			 * L'écart d = ref^-1 * local = balancement * torsion ; le balancement est ramené dans l'ellipse
			 * (s1/swing1)^2 + (s2/swing2)^2 <= 1 en gardant sa direction, la torsion dans [twistMin, twistMax]. Une
			 * rotation déjà admise est rendue au bit près.
			 * @param local La rotation locale ; modifiée en place.
			 * @param ref La rotation locale de référence.
			 * @param limit La limite.
			 * @return true si quelque chose a été borné.
			 * @ingroup NKAnima
			 */
			bool NkRtLimitSwingTwist(NkRtQuat &local, const NkRtQuat &ref, const NkRtSwingTwistLimit &limit) noexcept;

			/**
			 * @brief La même borne sur un os de la pose monde : sa rotation locale est relue dans `world`, bornée,
			 * réécrite, et son sous-arbre rafraîchi.
			 * @param rig Le squelette.
			 * @param local La pose locale.
			 * @param world La pose monde ; modifiée en place.
			 * @param bone L'os borné.
			 * @param refLocal Sa rotation locale de référence.
			 * @param limit La limite.
			 * @return true si l'os a été borné.
			 * @ingroup NKAnima
			 */
			bool NkRtLimitBone(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world, uint32 bone,
							   const NkRtQuat &refLocal, const NkRtSwingTwistLimit &limit);

			/**
			 * @brief Les deux angles de balancement et la torsion d'une rotation autour de sa référence, tels que la
			 * borne les lit (pour les bancs et l'inspecteur).
			 * @param local La rotation locale.
			 * @param ref La rotation locale de référence.
			 * @param limit La limite (ses axes).
			 * @param s1 Reçoit le balancement autour de swingAxis, en radians.
			 * @param s2 Reçoit le balancement autour de twistAxis x swingAxis, en radians.
			 * @param twist Reçoit la torsion, en radians.
			 * @ingroup NKAnima
			 */
			void NkRtMeasureSwingTwist(const NkRtQuat &local, const NkRtQuat &ref, const NkRtSwingTwistLimit &limit,
									   float32 &s1, float32 &s2, float32 &twist) noexcept;

			// ── 4. LA COPIE DE ROTATION ───────────────────────────────────────────
			/**
			 * @brief Ou la rotation copiee s'applique.
			 */
			enum class NkRtCopySpace : uint8 {
				NK_RtCopySpace_World =
					0,				 ///< la cible tourne, autour de son pivot, comme la source a tourne DANS LE MONDE
				NK_RtCopySpace_Local ///< la rotation locale de la source est recopiee telle quelle (reperes des deux os
									 ///< pareils)
			};

			/**
			 * @brief Les réglages de la copie de rotation.
			 * @ingroup NKAnima
			 */
			struct NkRtCopyRotationSettings {
					/// @brief La part copiee : 1 la meme rotation, 0,3 la paupiere qui suit l'oeil, -1 en
					/// miroir ; 0 : rien ne bouge, au bit pres. C'est un vrai dosage (0,5 : la moitie
					/// de l'angle).
					float32 factor = 1.f;
					/// @brief Repère dans lequel la rotation est copiée.
					NkRtCopySpace space = NkRtCopySpace::NK_RtCopySpace_World;
					bool twistOnly = false;				 ///< ne copier que la torsion autour de `twistAxis`
					NkVec3f twistAxis = {0.f, 1.f, 0.f}; ///< dans le repere de reference de la source
			};

			/**
			 * @brief Copie la rotation d'un os sur un autre : ce qui est copié, c'est l'écart de la source à sa
			 * rotation locale de référence (D = ref^-1 * local). Un parent qui tourne n'est pas une rotation de la
			 * source : la tête tourne, l'œil ne bouge pas dans l'orbite, la paupière non plus. Dans le monde, D est dit
			 * par la place qu'aurait la source à sa référence sous son parent actuel, et la cible le prend autour de
			 * son pivot, par-dessus sa pose donnée ; en local, local(cible) = local donné * D. Le sous-arbre de la
			 * cible est rafraîchi.
			 * @param rig Le squelette.
			 * @param local La pose locale.
			 * @param world La pose monde ; modifiée en place.
			 * @param source L'os copié.
			 * @param sourceRefLocal La rotation locale de référence de la source.
			 * @param target L'os qui reçoit la rotation.
			 * @param settings Les réglages (part copiée, espace, torsion seule).
			 * @return L'angle appliqué, en radians.
			 * @ingroup NKAnima
			 */
			float32 NkRtCopyRotation(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
									 uint32 source, const NkRtQuat &sourceRefLocal, uint32 target,
									 const NkRtCopyRotationSettings &settings);

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTCONSTRAINTS_H__
