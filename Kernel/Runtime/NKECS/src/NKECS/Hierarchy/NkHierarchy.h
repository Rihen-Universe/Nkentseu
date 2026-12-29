// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkHierarchy.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La hiérarchie des entités : le composant NkParent et les fonctions qui posent un parent, parcourent les
 *        enfants et descendants, et détruisent un sous-arbre.
 * @ingroup ECSHierarchy
 */
//
// NkHierarchy.h
// =============================================================================
// Description :
//   La hierarchie parent / enfant d'un NkWorld, reduite a sa TOPOLOGIE : qui est
//   l'enfant de qui. Aucune transformation ici — un moteur 2D et un moteur 3D ne
//   composent pas leurs repères de la meme facon, et chacun le fait chez lui
//   (Unkeny : NkUnkenyHierarchie ; Noge : NkSceneGraph).
//
// Caracteristiques :
//   - UNE seule verite : le lien `NkParent` porte par l'ENFANT. Les enfants d'une
//     entite se DEDUISENT (requete), ils ne sont stockes nulle part. Une liste
//     d'enfants tenue a cote du lien parent est une seconde copie de la meme
//     relation, et deux copies divergent au premier Destroy qui oublie l'une.
//   - Aucun plafond : ni nombre d'enfants, ni profondeur (la garde anti-boucle
//     s'arrete a kMaxHierarchyDepth pour qu'un lien corrompu ne fige pas le jeu).
//   - Copiable bit a bit : NkParent passe dans une photo d'etat sans code.
//   - Un lien vers une entite MORTE se lit comme « racine » (IsAlive, generation) :
//     detruire un parent par NkWorld::Destroy ne fait planter personne.
//
// ⚠️ D'OU VIENT NkParent — la regle « chercher qui porte deja »
//   Noge avait deja ce composant, a l'identique (`ecs::NkParent { entity }`,
//   Noge/ECS/Components/Core/NkTransform.h). Il DESCEND ici pour que tout moteur
//   sur NKECS partage le meme lien ; Noge l'inclut desormais depuis ce fichier,
//   sans changement de nom, de champ ni de disposition.
//   Son `NkChildren` (64 enfants au plus) reste chez Noge : c'est SON cache,
//   entretenu par NkSceneGraph::SetParent. Les fonctions ci-dessous ne le
//   connaissent pas — un monde Noge passe par NkSceneGraph, pas par elles.
//
// Algorithmes implementes :
//   - Garde anti-cycle par remontee de la chaine des parents (O(profondeur))
//   - Enfants et descendants par requete sur NkParent (O(n) par appel : le prix
//     de la verite unique, assume ; un moteur qui en a besoin a chaque trame
//     trie une fois par profondeur, cf. Unkeny)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKECS_NKHIERARCHY_H__
#define __NKENTSEU_NKECS_NKHIERARCHY_H__

#include "NKECS/NkECSDefines.h"
#include "NKECS/World/NkWorld.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace ecs {

		/**
		 * @brief Profondeur au-delà de laquelle une chaîne de parents est tenue pour corrompue.
		 * @note Une boucle écrite à la main dans NkParent s'arrête là. Aucune scène réelle n'en
		 *       approche : c'est un garde-fou, pas une limite de conception.
		 */
		static constexpr uint32 kMaxHierarchyDepth = 1024u;

		// =====================================================================
		// NkParent — le lien, porte par l'ENFANT. Invalid() = racine.
		// =====================================================================
		/**
		 * @struct NkParent
		 * @brief Le composant qui relie un enfant à son parent ; il est porté par l'ENFANT.
		 * @note Une entité sans NkParent, ou dont `entity` vaut Invalid(), est une racine. Le lien
		 *       se pose par NkSetParent, qui refuse les boucles.
		 * @ingroup ECSHierarchy
		 */
		struct NkParent {
				NkEntityId entity = NkEntityId::Invalid(); ///< Invalid() = racine
		};
		NK_COMPONENT(NkParent)

		/**
		 * @fn NkGetParent
		 * @brief Le parent VIVANT de `e`, ou Invalid() (racine, ou parent detruit).
		 * @param world Monde où vit l'entité.
		 * @param e     Entité dont on cherche le parent.
		 * @return Le parent s'il est vivant ; NkEntityId::Invalid() pour une racine ou un parent détruit.
		 */
		inline NkEntityId NkGetParent(const NkWorld &world, NkEntityId e) noexcept {
			const NkParent *p = world.Get<NkParent>(e);
			if (p == nullptr || !world.IsAlive(p->entity)) {
				return NkEntityId::Invalid();
			}
			return p->entity;
		}

		/**
		 * @fn NkIsDescendantOf
		 * @brief `e` est-il `ancestor`, ou l'un de ses descendants ? (e == ancestor : vrai)
		 * @param world    Monde où vivent les entités.
		 * @param e        Entité testée.
		 * @param ancestor Ancêtre supposé.
		 * @return true si `ancestor` est `e` ou se trouve en remontant ses parents vivants
		 *         (kMaxHierarchyDepth pas au plus) ; false sinon, ou si `e` est mort.
		 */
		inline bool NkIsDescendantOf(const NkWorld &world, NkEntityId e, NkEntityId ancestor) noexcept {
			NkEntityId cur = e;
			for (uint32 d = 0; d <= kMaxHierarchyDepth && world.IsAlive(cur); ++d) {
				if (cur == ancestor) {
					return true;
				}
				cur = NkGetParent(world, cur);
			}
			return false;
		}

		/**
		 * @fn NkHierarchyDepth
		 * @brief Nombre de parents vivants au-dessus de `e` (0 = racine).
		 * @param world Monde où vit l'entité.
		 * @param e     Entité mesurée.
		 * @return La profondeur, bornée par kMaxHierarchyDepth.
		 */
		inline uint32 NkHierarchyDepth(const NkWorld &world, NkEntityId e) noexcept {
			uint32 d = 0;
			NkEntityId cur = NkGetParent(world, e);
			while (cur.IsValid() && d < kMaxHierarchyDepth) {
				++d;
				cur = NkGetParent(world, cur);
			}
			return d;
		}

		/**
		 * @fn NkSetParent
		 * @brief Rattache `child` a `parent`. `parent` Invalid() = detacher (racine).
		 * Refuse — rend false sans rien changer — une entite morte, un lien de
		 * soi a soi, et tout lien qui fermerait une boucle (parent descendant
		 * de child). C'est la garde que NkSceneGraph::SetParent n'avait pas.
		 * @param world  Monde où vivent les entités (NkParent y est ajouté ou retiré).
		 * @param child  Entité à rattacher ; elle doit être vivante.
		 * @param parent Nouveau parent, ou NkEntityId::Invalid() pour faire de `child` une racine.
		 * @return true si le lien est posé (ou retiré) ; false, sans rien changer, sinon.
		 * @note Ajoute ou retire un composant : pas pendant le parcours d'une requête.
		 */
		inline bool NkSetParent(NkWorld &world, NkEntityId child, NkEntityId parent) noexcept {
			if (!world.IsAlive(child)) {
				return false;
			}
			if (!parent.IsValid()) {
				if (world.Has<NkParent>(child)) {
					world.Remove<NkParent>(child);
				}
				return true;
			}
			if (!world.IsAlive(parent) || parent == child || NkIsDescendantOf(world, parent, child)) {
				return false;
			}
			NkParent link;
			link.entity = parent;
			world.Add<NkParent>(child, link);
			return true;
		}

		/**
		 * @fn NkCollectChildren
		 * @brief Les enfants DIRECTS vivants de `parent`, dans l'ordre de la requete.
		 * @param world  Monde parcouru (une requête sur NkParent, O(n) par appel).
		 * @param parent Entité dont on veut les enfants.
		 * @param out    Vidé puis rempli avec les enfants trouvés.
		 */
		inline void NkCollectChildren(NkWorld &world, NkEntityId parent, NkVector<NkEntityId> &out) noexcept {
			out.Clear();
			world.Query<NkParent>().ForEach([&](NkEntityId id, NkParent &p) {
				if (p.entity == parent) {
					out.PushBack(id);
				}
			});
		}

		/**
		 * @fn NkCollectDescendants
		 * @brief Tous les descendants vivants de `root` (sans lui), parents AVANT
		 * enfants : l'ordre qu'il faut pour propager une transformation.
		 * @param world Monde parcouru (une requête par entité rencontrée).
		 * @param root  Racine du sous-arbre ; elle n'est pas mise dans `out`.
		 * @param out   Vidé puis rempli niveau par niveau (kMaxHierarchyDepth niveaux au plus).
		 */
		inline void NkCollectDescendants(NkWorld &world, NkEntityId root, NkVector<NkEntityId> &out) noexcept {
			out.Clear();
			NkVector<NkEntityId> level;
			NkCollectChildren(world, root, level);
			NkVector<NkEntityId> next;
			NkVector<NkEntityId> children;
			for (uint32 d = 0; d < kMaxHierarchyDepth && level.Size() > 0u; ++d) {
				next.Clear();
				for (nk_usize i = 0; i < level.Size(); ++i) {
					out.PushBack(level[i]);
					NkCollectChildren(world, level[i], children);
					for (nk_usize k = 0; k < children.Size(); ++k) {
						next.PushBack(children[k]);
					}
				}
				level = next;
			}
		}

		/**
		 * @fn NkDestroyRecursive
		 * @brief Detruit `root` ET toute sa descendance, feuilles d'abord.
		 * ⚠️ Pas pendant une iteration de Query : NkWorld::Destroy deplace les
		 *    lignes d'archetype (meme regle que Destroy).
		 * @param world Monde où les entités sont détruites.
		 * @param root  Racine du sous-arbre ; rien n'est fait si elle est déjà morte.
		 */
		inline void NkDestroyRecursive(NkWorld &world, NkEntityId root) noexcept {
			if (!world.IsAlive(root)) {
				return;
			}
			NkVector<NkEntityId> all;
			NkCollectDescendants(world, root, all);
			for (nk_usize i = all.Size(); i > 0u; --i) {
				world.Destroy(all[i - 1u]);
			}
			world.Destroy(root);
		}

	} // namespace ecs
} // namespace nkentseu

#endif // __NKENTSEU_NKECS_NKHIERARCHY_H__
