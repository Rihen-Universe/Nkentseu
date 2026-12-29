#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSKELETONDEF_H__
#define __NKENTSEU_NKANIMA_NKSKELETONDEF_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkSkeletonDef.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La définition partagée d'un squelette (os, parents, pose de repos) et LA conversion de pose locale vers
 *        monde.
 * @ingroup NKAnima
 */

// Skeleton/ — LA structure de squelette du moteur (topologie + repos, monde) ; tout le reste la reference par index.
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/NkSkeletonDef.h
// DESCRIPTION: L'ACTIF SQUELETTE PARTAGE — LA structure de squelette du moteur.
//
//   NkBoneDef      — la definition d'un os, invariante entre les instances
//   NkSkeletonDef  — l'actif partage (l'equivalent d'un USkeleton)
//
// =============================================================================
//  UNE SEULE STRUCTURE (decision de Rodolf, 2026-09-04)
// =============================================================================
//  Il y en avait deux : celle-ci (matrices bind / inverse-bind, MONDE) et
//  `NkRetargetSkeleton` (parent + bindLocal + names + topo, LOCAL). Rodolf a
//  tranche contre la recommandation de les garder distinctes : « on les unifie
//  dans NkAnima car elle sera utile pour plusieurs systemes qui en auront
//  besoin. » `NkRetargetSkeleton` n'existe plus. Le reciblage consomme celle-ci.
//
//  LA CONVENTION DE REPOS EST ABSORBEE UNE FOIS, A L'IMPORT. La structure
//  stocke le MONDE (bindPose / inverseBindPose : c'est ce que la peau consomme).
//  Le LOCAL — ce dont le reciblage a besoin — se DERIVE :
//      local(j) = inverse(bindPose(parent(j))) * bindPose(j)
//  Il n'est jamais stocke : deux representations de la meme donnee finiraient
//  par diverger. Un importateur qui n'a que des locaux (FBX, chaine d'essai)
//  passe par FromLocalBind(), qui fait la FK UNE fois et remplit le monde.
//
//  Ce qui reste dans Noge, et pourquoi : `NkBonePose` (par-instance, anime
//  chaque image) et `NkSkeleton` (le composant, copiable par l'ECS). C'est la
//  frontiere qui a fait passer le composant de 77 064 a 88 octets.
// -----------------------------------------------------------------------------

#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

#include <cstring>

namespace nkentseu {
	namespace anim {

		/**
		 * @brief La définition d'un os, invariante entre toutes les instances : nom, parent, pose de repos monde et son
		 *        inverse.
		 * Aucune pose ici : c'est elle qui rendait le partage impossible.
		 * @ingroup NKAnima
		 */
		struct NkBoneDef {
				/**
				 * @brief La taille du tampon du nom d'un os, zéro final compris : un nom garde au plus 63 caractères.
				 */
				static constexpr uint32 kMaxBoneNameLen = 64u;
				char name[kMaxBoneNameLen] = {};
				int32 parent = -1;										   // index du parent (-1 = racine)
				math::NkMat4f bindPose = math::NkMat4f::Identity();		   // pose de repos, MONDE
				math::NkMat4f inverseBindPose = math::NkMat4f::Identity(); // son inverse (peau)
		};

		// L'ACTIF PARTAGE. Les instances le referencent par NkSharedPtr ; le
		// modifier apres creation modifierait TOUTES les instances — c'est le
		// contrat d'un USkeleton, on ne le cache pas.
		// ── LA conversion pose locale -> monde (2026-09-04), en UN endroit ──────
		/**
		 * @brief La conversion pose locale vers monde, en un seul endroit : world[j] = world[parent(j)] * local[j],
		 * dans l'ordre `topo` (parent avant enfant). Le clip, le reciblage, l'IK et l'éditeur l'appellent tous.
		 * @param topo L'ordre des joints ; nullptr pour l'ordre des indices, en supposant parent avant enfant (la
		 *             convention des exporteurs).
		 * @param n Le nombre de joints.
		 * @param parentOf La fonction qui rend le parent d'un joint (-1 pour une racine).
		 * @param local La pose locale, `n` matrices.
		 * @param world La pose monde, `n` matrices ; écrite.
		 * @param skip Optionnel (nullptr) : skip[j] vrai si le monde de j est déjà fixé (chaîne IK, joint saisi) ; il
		 * n'est pas recalculé, ses enfants en héritent.
		 * @param rootsFixed true : les racines gardent le monde déjà présent dans `world` (l'éditeur pose la racine
		 *                   lui-même) au lieu de local[j].
		 * @ingroup NKAnima
		 */
		template <class ParentOf>
		inline void NkForwardKinematicsCore(const uint32 *topo, uint32 n, ParentOf parentOf, const math::NkMat4f *local,
											math::NkMat4f *world, const bool *skip, bool rootsFixed) {
			for (uint32 oi = 0; oi < n; ++oi) {
				const uint32 j = topo ? topo[oi] : oi;
				if (j >= n || (skip && skip[j]))
					continue;
				const int32 p = parentOf(j);
				if (p >= 0 && (uint32)p < n)
					world[j] = world[(uint32)p] * local[j];
				else if (!rootsFixed)
					world[j] = local[j];
			}
		}

		/**
		 * @brief La conversion pose locale vers monde, sur des tableaux bruts : pour les topologies que possède un clip
		 * ou un éditeur, sans NkSkeletonDef sous la main.
		 * @param parent Le parent de chaque joint (-1 pour une racine).
		 * @param topo L'ordre des joints ; nullptr pour l'ordre des indices.
		 * @param n Le nombre de joints.
		 * @param local La pose locale, `n` matrices.
		 * @param world La pose monde, `n` matrices ; écrite.
		 * @param skip Optionnel (nullptr) : les joints dont le monde est déjà fixé.
		 * @param rootsFixed true : les racines gardent le monde déjà présent dans `world`.
		 * @ingroup NKAnima
		 */
		inline void NkForwardKinematics(const int32 *parent, const uint32 *topo, uint32 n, const math::NkMat4f *local,
										math::NkMat4f *world, const bool *skip = nullptr, bool rootsFixed = false) {
			NkForwardKinematicsCore(
				topo, n,
				[parent](uint32 j) {
					// Le parent de l'articulation j.
					return parent[j];
				},
				local, world, skip, rootsFixed);
		}

		/**
		 * @brief Le squelette partagé : l'actif que les instances référencent par NkSharedPtr.
		 * Le modifier après création modifie toutes les instances : c'est le contrat, il n'est pas caché.
		 * @ingroup NKAnima
		 */
		struct NkSkeletonDef {
				NkVector<NkBoneDef> bones; // dimensionne au reel, aucun plafond
				NkVector<uint32> topo;	   // ordre topologique (parent avant enfant), cf. BuildTopo
				char path[256] = {};	   // provenance (ex-skeletonPath)

				/**
				 * @brief Le nombre d'os.
				 * @return La taille de `bones`.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					return (uint32)bones.Size();
				}

				/**
				 * @brief L'os d'un nom (comparaison exacte, casse comprise).
				 * @param name Le nom cherché.
				 * @return L'indice de l'os, ou -1.
				 */
				[[nodiscard]] int32 FindBone(const char *name) const noexcept {
					for (uint32 i = 0; i < Count(); ++i)
						if (std::strcmp(bones[(NkVector<NkBoneDef>::SizeType)i].name, name) == 0)
							return static_cast<int32>(i);
					return -1;
				}

				/**
				 * @brief La pose locale vers le monde, par NkForwardKinematicsCore ; `topo` absent ou de mauvaise
				 * taille donne l'ordre des indices.
				 * @param local La pose locale, Count() matrices.
				 * @param world La pose monde, Count() matrices ; écrite.
				 * @param skip Optionnel (nullptr) : les joints dont le monde est déjà fixé.
				 * @param rootsFixed true : les racines gardent le monde déjà présent dans `world`.
				 */
				void LocalToWorld(const math::NkMat4f *local, math::NkMat4f *world, const bool *skip = nullptr,
								  bool rootsFixed = false) const {
					const uint32 n = Count();
					const uint32 *order = ((uint32)topo.Size() == n && n > 0) ? topo.Data() : nullptr;
					NkForwardKinematicsCore(
						order, n,
						[this](uint32 j) {
							// Le parent de l'articulation j.
							return Parent(j);
						},
						local, world, skip, rootsFixed);
				}

				/**
				 * @brief Le parent d'un os.
				 * @param j L'indice de l'os.
				 * @return L'indice du parent ; -1 pour une racine ou hors bornes.
				 */
				[[nodiscard]] int32 Parent(uint32 j) const noexcept {
					return j < Count() ? bones[(NkVector<NkBoneDef>::SizeType)j].parent : -1;
				}

				// ── Pose de repos ─────────────────────────────────────────────
				/**
				 * @brief La pose de repos monde d'un os : stockée, donc une simple lecture.
				 * @param j L'indice de l'os.
				 * @return La matrice ; l'identité hors bornes.
				 */
				[[nodiscard]] math::NkMat4f BindWorld(uint32 j) const noexcept {
					return j < Count() ? bones[(NkVector<NkBoneDef>::SizeType)j].bindPose : math::NkMat4f::Identity();
				}

				/**
				 * @brief La position de repos monde d'un os.
				 * @param j L'indice de l'os.
				 * @return La position ; l'origine hors bornes.
				 */
				[[nodiscard]] math::NkVec3f BindWorldPos(uint32 j) const noexcept {
					return BindWorld(j) * math::NkVec3f{0.f, 0.f, 0.f};
				}

				/**
				 * @brief La pose de repos locale d'un os : dérivée, jamais stockée (local = inverse(monde(parent)) *
				 * monde(j) ; pour une racine, local = monde).
				 * @param j L'indice de l'os.
				 * @return La matrice ; l'identité hors bornes.
				 */
				[[nodiscard]] math::NkMat4f BindLocal(uint32 j) const noexcept {
					if (j >= Count())
						return math::NkMat4f::Identity();
					const NkBoneDef &b = bones[(NkVector<NkBoneDef>::SizeType)j];
					if (b.parent < 0 || (uint32)b.parent >= Count())
						return b.bindPose;
					return bones[(NkVector<NkBoneDef>::SizeType)b.parent].inverseBindPose * b.bindPose;
				}

				/**
				 * @brief La hauteur de la pose de repos : l'écart vertical entre le joint le plus bas et le plus haut.
				 * Ne suppose aucune convention de nommage : marche sur un quadrupède, un bras robotisé ou un
				 * personnage.
				 * @return La hauteur, dans l'unité du squelette ; 0 sans os.
				 */
				[[nodiscard]] float32 BindHeight() const noexcept {
					const uint32 n = Count();
					if (n == 0)
						return 0.f;
					float32 lo = 1e30f, hi = -1e30f;
					for (uint32 i = 0; i < n; ++i) {
						const float32 y = BindWorldPos(i).y;
						if (y < lo)
							lo = y;
						if (y > hi)
							hi = y;
					}
					const float32 h = hi - lo;
					return (h > 0.f) ? h : 0.f;
				}

				/**
				 * @brief Le vecteur des parents, au format que porte NkAnimationClip::jointParent.
				 * @return Un parent par os (copie).
				 */
				[[nodiscard]] NkVector<int32> ParentVector() const {
					NkVector<int32> out;
					out.Resize((NkVector<int32>::SizeType)Count());
					for (uint32 i = 0; i < Count(); ++i)
						out[(NkVector<int32>::SizeType)i] = bones[(NkVector<NkBoneDef>::SizeType)i].parent;
					return out;
				}

				/**
				 * @brief Construit `topo` depuis les parents (parents avant enfants).
				 * C'est le seul filet contre une hiérarchie cyclique, où toute FK bouclerait à l'infini.
				 * @return false si le graphe a un cycle.
				 */
				bool BuildTopo() {
					const uint32 n = Count();
					topo.Clear();
					if (n == 0)
						return true;
					NkVector<uint8> done;
					done.Resize((NkVector<uint8>::SizeType)n);
					for (uint32 i = 0; i < n; ++i)
						done[(NkVector<uint8>::SizeType)i] = 0;
					uint32 emitted = 0, guard = 0;
					while (emitted < n && guard++ <= n) {
						const uint32 before = emitted;
						for (uint32 i = 0; i < n; ++i) {
							if (done[(NkVector<uint8>::SizeType)i])
								continue;
							const int32 p = Parent(i);
							if (p < 0 || (p < (int32)n && done[(NkVector<uint8>::SizeType)p])) {
								topo.PushBack(i);
								done[(NkVector<uint8>::SizeType)i] = 1;
								emitted++;
							}
						}
						if (emitted == before)
							return false; // cycle
					}
					return emitted == n;
				}

				// ── LA CONVERSION, A L'IMPORT, UNE FOIS ───────────────────────
				/**
				 * @brief Construit l'actif à l'import, une fois, depuis des transformations locales de repos : FK,
				 * monde et inverse monde remplis, `topo` construit.
				 * @param parents Le parent de chaque os (-1 pour une racine).
				 * @param localBind La pose de repos locale de chaque os.
				 * @param names Le nom de chaque os (copié, tronqué à kMaxBoneNameLen - 1 caractères) ; peut être plus
				 * court que `parents`.
				 * @param out Reçoit l'actif (remplacé).
				 * @return false si les tailles diffèrent ou si la hiérarchie a un cycle (aucun actif n'est alors
				 * produit à moitié).
				 */
				static bool FromLocalBind(const NkVector<int32> &parents, const NkVector<math::NkMat4f> &localBind,
										  const NkVector<const char *> &names, NkSkeletonDef &out) {
					const uint32 n = (uint32)parents.Size();
					if ((uint32)localBind.Size() != n)
						return false;
					out.bones.Clear();
					out.bones.Resize((NkVector<NkBoneDef>::SizeType)n);
					for (uint32 i = 0; i < n; ++i) {
						NkBoneDef &b = out.bones[(NkVector<NkBoneDef>::SizeType)i];
						b.parent = parents[(NkVector<int32>::SizeType)i];
						const char *nm =
							(i < (uint32)names.Size()) ? names[(NkVector<const char *>::SizeType)i] : nullptr;
						if (nm) {
							std::strncpy(b.name, nm, NkBoneDef::kMaxBoneNameLen - 1);
							b.name[NkBoneDef::kMaxBoneNameLen - 1] = '\0';
						}
					}
					if (!out.BuildTopo()) {
						out.bones.Clear();
						return false;
					}
					// FK par LA conversion (2026-09-04) -- la meme que le clip, le reciblage,
					// l'IK et l'editeur ; si elle se trompe, le test 0 du reciblage rougit.
					NkVector<math::NkMat4f> world;
					world.Resize((NkVector<math::NkMat4f>::SizeType)n);
					NkForwardKinematics(parents.Data(), out.topo.Data(), n, localBind.Data(), world.Data());
					for (uint32 k = 0; k < n; ++k) {
						NkBoneDef &b = out.bones[(NkVector<NkBoneDef>::SizeType)k];
						b.bindPose = world[(NkVector<math::NkMat4f>::SizeType)k];
						b.inverseBindPose = b.bindPose.Inverse();
					}
					return true;
				}
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSKELETONDEF_H__
