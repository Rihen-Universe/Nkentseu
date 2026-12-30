/**
 * @file NkSkeleton2D.h
 * @brief Le squelette 2D : un NkSkeletonDef contraint au plan (os dans XY, rotation autour de Z), ses longueurs, ses
 *        emplacements animables, le fichier .nkskel et l'IK à deux os en 2D.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSKELETON2D_H__
#define __NKENTSEU_NKANIMA_NKSKELETON2D_H__

// Skeleton/ : LE SQUELETTE 2D : NkSkeletonDef CONTRAINT AU PLAN, et ce que la 2D ajoute.
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/Skeleton/NkSkeleton2D.h
//
// =============================================================================
//  POURQUOI CE FICHIER EXISTE (R30, plan valide par Rihen le 02/10/2026)
// =============================================================================
//  « Le squelette 2D vit dans NKAnima, comme un squelette 3D CONTRAINT AU PLAN
//  (os dans XY, rotation autour de Z), avec un mode 2D qui verrouille ces
//  contraintes dans les outils -- pas de second moteur d'animation. »
//
//  Donc : AUCUNE structure d'os nouvelle. Un squelette 2D EST un NkSkeletonDef
//  (memes os, memes matrices de repos MONDE, meme FK), dont chaque matrice reste
//  dans le plan : translation (x, y, 0), rotation autour de Z, echelle (sx, sy, 1).
//  Les clips sont des NkAnimationClip ordinaires (pistes d'os LOCALES,
//  skeletalLocal), melanges par Blend/NkAnimMix.h comme ceux de Noge. Un outil
//  3D qui ouvre le fichier voit un squelette ; un outil 2D y voit en plus :
//
//   - la LONGUEUR de chaque os (le long de son X local) : la 3D la deduit des
//     enfants, la 2D la dessine et l'IK s'en sert pour un os sans enfant ;
//   - les EMPLACEMENTS (« slots » de Spine) : une place de dessin rattachee a un
//     os, qui montre UNE de ses attaches (main ouverte / fermee, masque leve /
//     baisse) a un ORDRE DE DESSIN ; attache et ordre sont ANIMABLES -- par des
//     pistes de PROPRIETES a paliers du clip (NkSlot2DProperty), donc sans rien
//     changer au format du clip.
//
//  « Mode 2D » = NkLockToPlane : ce que les outils appliquent a toute matrice
//  qu'ils ecrivent ; NkSkeleton2D::Validate le verifie sur tout le squelette.
//
// =============================================================================
//  LE FICHIER .nkskel (CONVENTIONS_FICHIERS.md § 2)
// =============================================================================
//  [magic 'NKSK'(u32)] [version(u32)=1] [nbSections(u32)] puis des sections
//  [etiquette(u32)] [taille(u32)] [octets] -- une section inconnue est SAUTEE :
//   'BONE'  le squelette (NkSkeletonDef) : [n] par os : [nom] [parent(i32)]
//           [repos MONDE (16 f32)]  -- ce qu'un lecteur 3D lit ;
//   'PL2D'  LA MARQUE DU SQUELETTE 2D : [version=1] [n longueurs (f32)]
//           [nbEmplacements] par emplacement : [nom] [os(i32)] [nbAttaches]
//           [attaches...] [attache par defaut(i32)] [ordre par defaut(i32)].
//  Un .nkskel sans 'PL2D' est un squelette 3D : NkSkeleton2D le refuse s'il
//  sort du plan, l'accepte sinon (longueurs deduites des enfants).
//
//  CE QUI N'EST PAS ICI : aucun dessin, aucune physique (la chaine molle d'une
//  echarpe est celle du consommateur : Unkeny la confie a ses corps XPBD), aucun
//  maillage (Unkeny deforme son NkMaillage2D, Maillage/NkUnkenyMaillagePhysique).
// -----------------------------------------------------------------------------

#include "NKAnima/Blend/NkAnimMix.h"
#include "NKAnima/Skeleton/NkSkeletonDef.h"

namespace nkentseu {
	namespace anim {

		// ── LA PLACE D'UN OS DANS LE PLAN ─────────────────────────────────────────
		/**
		 * @brief Relative a son parent (ou au repere du squelette pour une racine) :
		 * translation dans XY, rotation autour de Z (RADIANS, sens trigonometrique),
		 * echelle XY. ⚠️ Echelles POSITIVES : un miroir se fait sur l'objet entier
		 * (son transform), pas sur un os -- la decomposition TRS ne le rendrait pas.
		 */
		struct NkBone2D {
				float32 x = 0.f; ///< Position locale en x.
				float32 y = 0.f; ///< Position locale en y.
				float32 angle = 0.f; ///< Angle local.
				float32 sx = 1.f; ///< Échelle locale en x.
				float32 sy = 1.f; ///< Échelle locale en y.
		};

		/**
		 * @brief La matrice d'une place d'os : T(x, y, 0) * Rz(angle) * S(sx, sy, 1).
		 * @param b La place de l'os.
		 * @return La matrice.
		 * @ingroup NKAnima
		 */
		NkMat4f NkBone2DToMatrix(const NkBone2D &b);
		/**
		 * @brief La place d'os d'une matrice (supposée dans le plan ; sinon, sa projection).
		 * @param m La matrice.
		 * @return La place de l'os.
		 * @ingroup NKAnima
		 */
		NkBone2D NkBone2DFromMatrix(const NkMat4f &m);
		/**
		 * @brief Une place d'os en translation, rotation et échelle 3D.
		 * @param b La place de l'os.
		 * @return La transformation (z = 0, rotation autour de Z, échelle z = 1).
		 * @ingroup NKAnima
		 */
		NkBoneTRS NkBone2DToTRS(const NkBone2D &b);
		/**
		 * @brief Une place d'os depuis une translation, rotation et échelle 3D (projetée sur le plan).
		 * @param t La transformation.
		 * @return La place de l'os.
		 * @ingroup NKAnima
		 */
		NkBone2D NkBone2DFromTRS(const NkBoneTRS &t);

		/**
		 * @brief Le mode 2D : la matrice ramenée au plan (z de translation à 0, rotation réduite à sa part autour de Z,
		 *        échelle z à 1). Ce que les outils 2D appliquent à tout ce qu'ils écrivent.
		 * @param m La matrice.
		 * @return La matrice dans le plan.
		 * @ingroup NKAnima
		 */
		NkMat4f NkLockToPlane(const NkMat4f &m);
		/**
		 * @brief La matrice est-elle dans le plan ?
		 * @param m La matrice.
		 * @param tol La tolérance.
		 * @return true si elle l'est à `tol` près.
		 * @ingroup NKAnima
		 */
		bool NkIsPlanar(const NkMat4f &m, float32 tol = 1e-4f);

		/**
		 * @brief Un angle ramené dans ]-pi, pi].
		 * @param a L'angle, en radians.
		 * @return L'angle replié, en radians.
		 * @ingroup NKAnima
		 */
		float32 NkWrapAngle(float32 a);

		// ── LES EMPLACEMENTS (slots) ──────────────────────────────────────────────
		/**
		 * @brief Un emplacement : une place de dessin rattachée à un os, qui montre une de ses attaches (main ouverte
		 * ou fermée) à un ordre de dessin ; attache et ordre sont animables.
		 * @ingroup NKAnima
		 */
		struct NkSlot2DDef {
				NkString name; ///< Nom de l'emplacement.
				int32 bone = -1;				///< l'os qui le porte
				NkVector<NkString> attachments; ///< ses attaches, par nom (Unkeny : des parties de maillage)
				int32 attachment = 0;			///< l'attache montree au repos (-1 = rien)
				int32 order = 0;				///< l'ordre de dessin au repos (le plus grand devant)
		};

		/**
		 * @brief Le nom de la piste de propriété qui anime un emplacement (cible vide : l'objet qui porte le squelette
		 * ; genre à paliers ; valeur en x). « Emplacement[<nom>].image » porte l'indice de l'attache montrée (-1 :
		 * rien) ; « Emplacement[<nom>].ordre » porte l'ordre de dessin.
		 * @param slot Le nom de l'emplacement.
		 * @param order true pour la piste de l'ordre, false pour celle de l'attache.
		 * @return Le nom de la propriété.
		 * @ingroup NKAnima
		 */
		NkString NkSlot2DProperty(const NkString &slot, bool order);
		/**
		 * @brief L'inverse de NkSlot2DProperty : lit le nom d'une piste d'emplacement.
		 * @param property Le nom de la propriété.
		 * @param slot Reçoit le nom de l'emplacement.
		 * @param order Reçoit true pour la piste de l'ordre.
		 * @return false si `property` n'est pas une piste d'emplacement.
		 * @ingroup NKAnima
		 */
		bool NkParseSlot2DProperty(const NkString &property, NkString &slot, bool &order);

		// ── LE SQUELETTE 2D ───────────────────────────────────────────────────────
		/**
		 * @brief Le squelette 2D : la structure partagée (repos monde dans le plan), la longueur de chaque os, et les
		 *        emplacements.
		 * Un outil 3D qui ouvre le fichier voit un squelette ; un outil 2D y voit en plus les longueurs et les
		 * emplacements.
		 * @ingroup NKAnima
		 */
		struct NkSkeleton2D {
				NkSkeletonDef skeleton;	   ///< LA structure (repos MONDE, dans le plan)
				NkVector<float32> lengths; ///< longueur de chaque os, le long de son X local
				NkVector<NkSlot2DDef> slots; ///< Les emplacements, dans l'ordre de dessin.

				/**
				 * @brief Le nombre d'os.
				 * @return Le nombre d'os du squelette.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					return skeleton.Count();
				}

				/**
				 * @brief L'os d'un nom (comparaison exacte).
				 * @param name Le nom cherché.
				 * @return L'indice de l'os, ou -1.
				 */
				[[nodiscard]] int32 FindBone(const char *name) const noexcept {
					return skeleton.FindBone(name);
				}

				/**
				 * @brief Le parent d'un os.
				 * @param j L'indice de l'os.
				 * @return L'indice du parent ; -1 pour une racine ou hors bornes.
				 */
				[[nodiscard]] int32 Parent(uint32 j) const noexcept {
					return skeleton.Parent(j);
				}

				/**
				 * @brief Vide le squelette (os, longueurs, emplacements).
				 */
				void Clear();

				/**
				 * @brief Ajoute un os à la fin, posé relativement à son parent.
				 * @param name Le nom de l'os.
				 * @param parent L'indice du parent, qui doit exister ; -1 pour une racine.
				 * @param local La place relative au parent.
				 * @param length La longueur, le long du X local.
				 * @return L'indice du nouvel os, ou -1 si le parent est refusé.
				 */
				int32 AddBone(const char *name, int32 parent, const NkBone2D &local, float32 length);
				/**
				 * @brief Ajoute un os par sa tête et sa queue en coordonnées du squelette ; l'angle et la longueur en
				 * sortent.
				 * @param name Le nom de l'os.
				 * @param parent L'indice du parent ; -1 pour une racine.
				 * @param head La tête.
				 * @param tail La queue.
				 * @return L'indice du nouvel os, ou -1 si le parent est refusé.
				 */
				int32 AddBoneHeadTail(const char *name, int32 parent, const NkVec2f &head, const NkVec2f &tail);

				/**
				 * @brief Le repos local d'un os, dérivé du monde (comme NkSkeletonDef::BindLocal).
				 * @param j L'indice de l'os.
				 * @return La place relative au parent.
				 */
				[[nodiscard]] NkBone2D BindLocal2D(uint32 j) const;
				/**
				 * @brief Change le repos local d'un os : son monde et celui de ses descendants suivent (les locaux des
				 *        descendants sont gardés).
				 * @param j L'indice de l'os.
				 * @param local La nouvelle place relative au parent.
				 */
				void SetBindLocal2D(uint32 j, const NkBone2D &local);
				/**
				 * @brief La pose de repos, en places locales.
				 * @param out Reçoit Count() places.
				 */
				void BindPose2D(NkVector<NkBone2D> &out) const;

				/**
				 * @brief La FK d'une pose locale 2D vers des matrices monde.
				 * @param local Count() places locales.
				 * @param world Reçoit Count() matrices.
				 */
				void PoseToWorld(const NkBone2D *local, NkMat4f *world) const;
				/**
				 * @brief La tête d'un os dans une pose monde.
				 * @param world La pose monde.
				 * @param j L'indice de l'os.
				 * @return La tête, en coordonnées du squelette.
				 */
				[[nodiscard]] NkVec2f Head(const NkMat4f *world, uint32 j) const;
				/**
				 * @brief La queue d'un os dans une pose monde (la tête plus sa longueur le long de son X).
				 * @param world La pose monde.
				 * @param j L'indice de l'os.
				 * @return La queue, en coordonnées du squelette.
				 */
				[[nodiscard]] NkVec2f Tail(const NkMat4f *world, uint32 j) const;

				/**
				 * @brief Tout tient-il ? Topologie, longueurs, os dans le plan, emplacements sur des os existants.
				 * @param why Optionnel (nullptr) : reçoit la première faute (chaîne statique).
				 * @return true si le squelette est valide.
				 */
				bool Validate(const char **why = nullptr) const;

				/**
				 * @brief Prépare un clip à recevoir des clés de ce squelette : mode local, parents, noms des pistes et
				 * des joints, ordre, inverse du repos.
				 * @param clip Le clip ; modifié en place.
				 * @param keyBind true : chaque os reçoit une clé à son repos au temps 0 (un os sans clé vaudrait
				 * l'identité et le squelette s'effondrerait).
				 */
				void PrepareClip(NkAnimationClip &clip, bool keyBind = true) const;

				// .nkskel (voir l'en-tete)
				/**
				 * @brief Écrit le squelette au format .nkskel : la section 'BONE' (ce qu'un lecteur 3D lit) puis la
				 * marque 2D 'PL2D'.
				 * @param out Reçoit les octets.
				 */
				void SaveToBytes(NkVector<nk_uint8> &out) const;
				/**
				 * @brief Lit un .nkskel ; un squelette 3D sans marque 2D est accepté s'il reste dans le plan (longueurs
				 * déduites des enfants).
				 * @param data Les octets.
				 * @param size Leur nombre.
				 * @param was2D Optionnel (nullptr) : reçoit true si la marque 'PL2D' était présente.
				 * @return false si les octets ne se lisent pas ou si le squelette sort du plan.
				 */
				bool LoadFromBytes(const nk_uint8 *data, usize size, bool *was2D = nullptr);
				/**
				 * @brief Écrit le squelette dans un fichier .nkskel.
				 * @param path Le chemin du fichier.
				 * @return false si l'écriture échoue.
				 */
				bool SaveBinary(const NkString &path) const;
				/**
				 * @brief Lit un fichier .nkskel.
				 * @param path Le chemin du fichier.
				 * @param was2D Optionnel (nullptr) : reçoit true si la marque 'PL2D' était présente.
				 * @return false si la lecture échoue.
				 */
				bool LoadBinary(const NkString &path, bool *was2D = nullptr);
		};

		/**
		 * @brief Lit seulement le squelette d'un .nkskel, comme le fait un outil 3D.
		 * @param path Le chemin du fichier.
		 * @param out Reçoit le squelette.
		 * @param is2D Optionnel (nullptr) : reçoit la présence de la marque 'PL2D'.
		 * @return false si la lecture échoue.
		 * @ingroup NKAnima
		 */
		bool NkLoadSkeletonDef(const NkString &path, NkSkeletonDef &out, bool *is2D = nullptr);

		// ── UNE CLE, UN ECHANTILLON D'OS 2D ──────────────────────────────────────
		/**
		 * @brief Ajoute une clé d'os 2D à un clip.
		 * @param clip Le clip ; modifié en place.
		 * @param bone L'indice de l'os.
		 * @param t Le temps de la clé, en secondes.
		 * @param local La place locale de l'os.
		 * @param interp L'interpolation de la clé.
		 * @ingroup NKAnima
		 */
		void NkAddBoneKey2D(NkAnimationClip &clip, uint32 bone, float32 t, const NkBone2D &local,
							NkInterpMode interp = NkInterpMode::NK_InterpMode_Linear);
		/**
		 * @brief La place locale d'un os à un instant, avec le même échantillonnage que NkSampleClip.
		 * @param clip Le clip.
		 * @param bone L'indice de l'os.
		 * @param t L'instant, en secondes.
		 * @return La place locale.
		 * @ingroup NKAnima
		 */
		NkBone2D NkSampleBone2D(const NkAnimationClip &clip, uint32 bone, float32 t);
		/**
		 * @brief Une pose d'os (NkAnimPose::bones, locale) en places d'os 2D.
		 * @param pose La pose.
		 * @param out Reçoit une place par os.
		 * @ingroup NKAnima
		 */
		void NkPoseToBones2D(const NkAnimPose &pose, NkVector<NkBone2D> &out);

		// ── LES MODELES DE DEPART ─────────────────────────────────────────────────
		/**
		 * @brief Les modèles de départ d'un squelette 2D.
		 * @ingroup NKAnima
		 */
		enum class NkSkeleton2DTemplate : uint8 {
			NK_Skeleton2DTemplate_Humanoid = 0, ///< de face : hanches, torse, cou, tete, bras et jambes G/D
			NK_Skeleton2DTemplate_Quadruped,	///< de profil, tourne vers +X : bassin, dos, cou, tete, queue, quatre
												///< pattes
			NK_Skeleton2DTemplate_Bird,		///< de profil, tourne vers +X : corps, cou, tete, bec, ailes, queue, pattes
			NK_Skeleton2DTemplate_Creature, ///< une seule racine : aucune forme imposee, on pose le reste
			NK_Skeleton2DTemplate_Humanoid_Profile, ///< de profil, tourne vers +X (le jeu de plateforme) : G derriere,
													///< D devant
			NK_Skeleton2DTemplate_Count ///< Nombre de gabarits ; ce n'en est pas un.
		};
		/**
		 * @brief Le nom affiché d'un modèle.
		 * @param t Le modèle.
		 * @return « Humanoide », « Quadrupede », « Oiseau », « Creature libre » ou « Humanoide de profil » ; « ? » hors
		 * de l'énumération. Chaîne statique.
		 * @ingroup NKAnima
		 */
		const char *NkSkeleton2DTemplateName(NkSkeleton2DTemplate t);
		/**
		 * @brief Fabrique un modèle, mis à la boîte [lo, hi] en coordonnées du squelette (celles du maillage qu'il
		 *        déformera) ; les os de gauche et de droite portent le suffixe « G » ou « D ».
		 * @param t Le modèle.
		 * @param lo Le coin bas de la boîte.
		 * @param hi Le coin haut de la boîte.
		 * @param out Reçoit le squelette.
		 * @return false si la boîte est vide.
		 * @ingroup NKAnima
		 */
		bool NkMakeSkeleton2D(NkSkeleton2DTemplate t, const NkVec2f &lo, const NkVec2f &hi, NkSkeleton2D &out);
		/**
		 * @brief Le nom de l'os symétrique (« BrasG » et « BrasD »).
		 * @param name Le nom.
		 * @return Le nom symétrique, vide s'il n'en a pas.
		 * @ingroup NKAnima
		 */
		NkString NkMirrorBoneName(const NkString &name);

		// ── L'IK A DEUX OS ────────────────────────────────────────────────────────
		/**
		 * @brief L'IK à deux os en géométrie pure : les angles monde des deux segments qui posent le bout sur la cible.
		 * @param root La racine de la chaîne.
		 * @param l1 La longueur de la racine au milieu.
		 * @param l2 La longueur du milieu au bout.
		 * @param target La cible.
		 * @param bendPositive true : le milieu (coude, genou) passe à gauche de la droite racine vers cible (sens
		 *                     trigonométrique).
		 * @param angle1 Reçoit l'angle monde du premier segment, en radians.
		 * @param angle2 Reçoit l'angle monde du second segment, en radians.
		 * @return false hors de portée : la chaîne s'aligne alors vers la cible.
		 * @ingroup NKAnima
		 */
		bool NkSolveTwoBoneIK2D(const NkVec2f &root, float32 l1, float32 l2, const NkVec2f &target, bool bendPositive,
								float32 &angle1, float32 &angle2);
		/**
		 * @brief L'IK à deux os sur une pose locale 2D : `mid` et son parent tournent pour que le point `effector`
		 * arrive sur la cible.
		 * @param s Le squelette.
		 * @param local La pose locale ; modifiée en place.
		 * @param mid L'os du milieu (l'avant-bras).
		 * @param effector Le point à amener, dans le repère local de `mid`, sans échelle (la tête d'un enfant, ou
		 *                 (longueur, 0) pour un bout).
		 * @param target La cible, en coordonnées du squelette.
		 * @param bendPositive Le sens du pli.
		 * @param weight Le mélange entre la pose et la solution (rotation), de 0 à 1.
		 * @return true si la cible est atteinte.
		 * @ingroup NKAnima
		 */
		bool NkApplyTwoBoneIK2D(const NkSkeleton2D &s, NkBone2D *local, uint32 mid, const NkVec2f &effector,
								const NkVec2f &target, bool bendPositive, float32 weight = 1.f);
		/**
		 * @brief Le même geste sur une pose monde déjà calculée (le consommateur a sa FK) : seules les rotations
		 * locales des deux os changent.
		 * @param worldUpper Le monde de l'os du haut (le parent de l'os du milieu).
		 * @param worldMid Le monde de l'os du milieu.
		 * @param localUpper La place locale de l'os du haut ; modifiée en place.
		 * @param localMid La place locale de l'os du milieu ; modifiée en place.
		 * @param effector Le point à amener, dans le repère local de l'os du milieu.
		 * @param target La cible, en coordonnées du squelette.
		 * @param bendPositive Le sens du pli.
		 * @param weight Le mélange entre la pose et la solution, de 0 à 1.
		 * @return true si la cible est atteinte.
		 * @ingroup NKAnima
		 */
		bool NkApplyTwoBoneIK2DWorld(const NkMat4f &worldUpper, const NkMat4f &worldMid, NkBone2D &localUpper,
									 NkBone2D &localMid, const NkVec2f &effector, const NkVec2f &target,
									 bool bendPositive, float32 weight = 1.f);
		/**
		 * @brief Le coude de la chaîne est-il à gauche de la droite racine vers bout ? Pour garder le sens d'un coude
		 *        pendant qu'on tire.
		 * @param worldUpper Le monde de l'os du haut.
		 * @param worldMid Le monde de l'os du milieu.
		 * @param effector Le bout, dans le repère local de l'os du milieu.
		 * @return true si le coude est à gauche.
		 * @ingroup NKAnima
		 */
		bool NkTwoBoneBendIsPositive2D(const NkMat4f &worldUpper, const NkMat4f &worldMid, const NkVec2f &effector);

		// ── LES EMPLACEMENTS D'UNE POSE ───────────────────────────────────────────
		/**
		 * @brief L'attache et l'ordre de chaque emplacement : ceux de la pose s'ils y sont animés (couverture > 0,5, un
		 *        palier), ceux du repos sinon.
		 * @param s Le squelette.
		 * @param pose La pose.
		 * @param attachment Reçoit une attache par emplacement (-1 : rien).
		 * @param order Reçoit un ordre par emplacement.
		 * @ingroup NKAnima
		 */
		void NkEvaluateSlots2D(const NkSkeleton2D &s, const NkAnimPose &pose, int32 *attachment, int32 *order);
		/**
		 * @brief L'ordre de dessin : les indices des emplacements, du fond vers l'avant ; à ordre égal, l'ordre de
		 *        déclaration.
		 * @param order L'ordre de chaque emplacement.
		 * @param n Le nombre d'emplacements.
		 * @param sorted Reçoit `n` indices.
		 * @ingroup NKAnima
		 */
		void NkDrawOrder2D(const int32 *order, uint32 n, uint32 *sorted);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSKELETON2D_H__
