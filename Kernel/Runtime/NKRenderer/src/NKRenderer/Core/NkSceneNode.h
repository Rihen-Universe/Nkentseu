/**
 * @file NkSceneNode.h
 * @brief Le nœud de scène par défaut (NkSceneNode) : transformation, parent et enfants, matrice monde recalculée à la
 *        demande.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Implementation par defaut de NkITransformable. Sert de base pour les
 *          classes du scene graph : NkStaticMesh, NkSkeletalMesh, NkLight, NkCamera,
 *          NkSprite, NkSceneGroup. La hierarchie parent/enfant est geree ici.
 *
 *          Pas de runtime polymorphism inutile : les noeuds n'embarquent pas de
 *          vtable supplementaire, juste les hooks de NkITransformable.
 *
 *          L'API est inspiree de UE Component / Unity Transform avec les conventions
 *          suivantes :
 *           - World matrix recalculee paresseusement (lazy) au premier
 *             GetWorldMatrix() apres un setter dirty.
 *           - SetParent transmet le dirty flag aux enfants.
 *           - Pas d'Update() per-frame : tant qu'on ne touche pas aux setters,
 *             le cache reste valide indefiniment.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSCENENODE_H__
#define __NKENTSEU_NKRENDERER_NKSCENENODE_H__
#include "NkITransformable.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Un nœud de la scène : transformation locale, parent, enfants et matrice monde gardée en cache.
		class NkSceneNode : public NkITransformable {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkSceneNode() noexcept = default;
				/// @brief Détruit le nœud.
				~NkSceneNode() noexcept override;

				/// @brief Copie interdite.
				NkSceneNode(const NkSceneNode &) = delete;
				/// @brief Affectation par copie interdite.
				NkSceneNode &operator=(const NkSceneNode &) = delete;

				// ── NkITransformable ───────────────────────────────────────────
				/// @brief La transformation locale.
				/// @return La transformation par rapport au parent.
				const NkTransform &GetLocalTransform() const noexcept override {
					return mLocal;
				}

				/// @brief Remplace la transformation locale.
				/// @param t La nouvelle transformation.
				void SetLocalTransform(const NkTransform &t) noexcept override;

				/// @brief Remplace la position locale.
				/// @param pos La position.
				void SetLocalPosition(NkVec3f pos) noexcept override;
				/// @brief Remplace la rotation locale.
				/// @param rot La rotation.
				void SetLocalRotation(NkQuatf rot) noexcept override;
				/// @brief Remplace l'échelle locale.
				/// @param s L'échelle.
				void SetLocalScale(NkVec3f s) noexcept override;

				/// @brief La position locale.
				/// @return La translation.
				NkVec3f GetLocalPosition() const noexcept override {
					return mLocal.translation;
				}

				/// @brief La rotation locale.
				/// @return La rotation.
				NkQuatf GetLocalRotation() const noexcept override {
					return mLocal.rotation;
				}

				/// @brief L'échelle locale.
				/// @return L'échelle.
				NkVec3f GetLocalScale() const noexcept override {
					return mLocal.scale;
				}

				/// @brief La matrice monde, recalculée si elle est périmée.
				/// @return La matrice.
				const NkMat4f &GetWorldMatrix() const noexcept override;
				/// @brief La position dans le monde.
				/// @return La position.
				NkVec3f GetWorldPosition() const noexcept override;

				/// @brief Le parent.
				/// @return Le parent, ou nul à la racine.
				NkITransformable *GetParent() const noexcept override {
					return mParent;
				}

				/// @brief Attache le nœud à un parent.
				/// @param parent Le parent, nul pour détacher.
				void SetParent(NkITransformable *parent) noexcept override;

				/// @brief Marque la matrice monde comme périmée.
				void MarkTransformDirty() noexcept override;

				// ── API additionnelle scene-graph ──────────────────────────────
				/// @brief Les enfants du nœud.
				/// @return La liste, sans possession.
				const NkVector<NkSceneNode *> &GetChildren() const noexcept {
					return mChildren;
				}

				/// @brief Ajoute un enfant.
				/// @param child Le nœud à attacher.
				void AddChild(NkSceneNode *child) noexcept;
				/// @brief Retire un enfant.
				/// @param child Le nœud à détacher.
				void RemoveChild(NkSceneNode *child) noexcept;

				/// @brief Nom optionnel (pour debug / editor outliner)
				const char *GetName() const noexcept {
					return mName;
				}

				/// @brief Nomme le nœud.
				/// @param n Le nom.
				void SetName(const char *n) noexcept {
					mName = n;
				}

			protected:
				NkTransform mLocal;
				mutable NkMat4f mWorldCached = NkMat4f::Identity();
				mutable bool mWorldDirty = true;

				NkITransformable *mParent = nullptr; // raw pointer non-owning
				NkVector<NkSceneNode *> mChildren;	 // non-owning
				const char *mName = nullptr;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSCENENODE_H__
