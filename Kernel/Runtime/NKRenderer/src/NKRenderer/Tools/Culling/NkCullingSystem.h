/**
 * @file NkCullingSystem.h
 * @brief L'élimination des objets invisibles (frustum, occlusion, distance, faces arrière), accélérée par un octree.
 * @details NKRenderer v4.0  (Tools/Culling/)
 *
 *          Culling multi-technique : Frustum, Occlusion, Distance, Back-face.
 *          Utilise NkOctree<NkCullable> (NKContainers/Specialized) pour l'accélération.
 *
 *          Responsabilités :
 *            - Frustum culling : rejeter objets hors du frustum caméra
 *            - Occlusion culling : rejeter objets derrière d'autres (HZB)
 *            - Distance culling  : LOD + fade + cull par distance
 *            - Insertion/MAJ dans l'octree spatial
 *            - Statistiques : draw calls soumis vs culled
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCULLINGSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKCULLINGSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKContainers/Specialized/NkOctree.h"
#include "NKContainers/Associative/NkHashMap.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// Résultat de visibilité pour un draw call
		// =========================================================================
		/// @brief Le résultat du test de visibilité d'un objet.
		enum class NkCullResult : uint8 {
			NK_CullResult_Visible = 0, ///< Visible.
			NK_CullResult_Culled_Frustum, ///< Hors du champ de vue.
			NK_CullResult_Culled_Occlusion, ///< Caché par d'autres objets.
			NK_CullResult_Culled_Distance, ///< Trop loin.
			NK_CullResult_Culled_Backface, ///< Vu de dos.
		};

		// =========================================================================
		// Objet enregistré dans le système de culling
		// =========================================================================
		/// @brief Un objet enregistré pour l'élimination.
		struct NkCullable {
				uint64 id = 0; ///< Identifiant.
				NkAABB aabb; ///< Boîte englobante.
				float32 maxDrawDist = 1000.f; ///< Distance maximale de dessin.
				float32 minDrawDist = 0.f; ///< Distance minimale.
				bool alwaysVisible = false; ///< Vrai pour toujours le dessiner.
		};

		// (NkFrustum est defini dans Core/NkRendererTypes.h
		//  on le consomme directement ici.)

		// =========================================================================
		// Configuration du culling
		// =========================================================================
		/// @brief La configuration de l'élimination.
		struct NkCullingConfig {
				bool frustumCulling = true; ///< Vrai pour écarter hors du champ.
				bool occlusionCulling = false; ///< HZB : nécessite passe depth
				bool distanceCulling = true; ///< Vrai pour écarter par la distance.
				float32 maxDistance = 1000.f; ///< Distance maximale.
				float32 lodDistances[4] = {0.f, 50.f, 150.f, 400.f}; ///< Distances des niveaux de détail.
				float32 worldX = -5000.f, worldY = -500.f, worldZ = -5000.f; ///< Coin minimal du monde.
				float32 worldW = 10000.f, worldH = 1000.f, worldD = 10000.f; ///< Dimensions du monde.
		};

		// =========================================================================
		// NkCullingSystem
		// =========================================================================
		/// @brief Le système d'élimination des objets invisibles.
		class NkCullingSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkCullingSystem() = default;
				/// @brief Libère le système.
				~NkCullingSystem();

				/// @brief Initialise le système.
				/// @param cfg Configuration.
				/// @return Faux en cas d'échec.
				bool Init(const NkCullingConfig &cfg = {});
				/// @brief Libère les ressources.
				void Shutdown();

				// ── Enregistrement objets ─────────────────────────────────────────────
				/// @brief Enregistre un objet.
				/// @param id Identifiant.
				/// @param aabb Boîte.
				/// @param maxDist Distance maximale.
				/// @param alwaysVisible Vrai pour toujours le dessiner.
				void Register(uint64 id, const NkAABB &aabb, float32 maxDist = 1000.f, bool alwaysVisible = false);
				/// @brief Retire un objet.
				/// @param id Identifiant.
				void Unregister(uint64 id);
				/// @brief Déplace la boîte d'un objet.
				/// @param id Identifiant.
				/// @param newAABB Nouvelle boîte.
				void UpdateAABB(uint64 id, const NkAABB &newAABB);

				// ── Calcul de visibilité ──────────────────────────────────────────────
				/// @brief Prépare le champ de vue de l'image.
				/// @param cam Caméra.
				/// @param viewProj Matrice vue-projection.
				void BeginFrame(const NkCamera3D &cam, const NkMat4f &viewProj);

				/// @brief Teste un objet.
				/// @param id Identifiant.
				/// @param outLOD Reçoit le niveau de détail.
				/// @return Le résultat.
				NkCullResult TestDrawCall(uint64 id, int32 *outLOD = nullptr) const;

				/// @brief Les identifiants visibles.
				/// @param outIds Reçoit la liste.
				void QueryVisible(NkVector<uint64> &outIds) const;
				/// @brief Retire des tracés ceux qui sont invisibles.
				/// @param dcs Les tracés.
				/// @param count Leur nombre.
				/// @return Le nombre gardé.
				uint32 FilterDrawCalls(NkDrawCall3D *dcs, uint32 count) const;

				// ── Stats ─────────────────────────────────────────────────────────────
				/// @brief Les objets testés à la dernière image.
				/// @return La valeur.
				uint32 GetLastFrameTotal() const {
					return mStatTotal;
				}

				/// @brief Les objets visibles.
				/// @return La valeur.
				uint32 GetLastFrameVisible() const {
					return mStatVisible;
				}

				/// @brief Les objets écartés.
				/// @return La valeur.
				uint32 GetLastFrameCulled() const {
					return mStatCulled;
				}

				/// @brief Dessine l'arbre octal pour la mise au point.
				/// @param overlay Surimpressions.
				void DrawDebugOctree(class NkOverlayRenderer *overlay) const;

			private:
				using OctreeType = NkOctree<NkCullable>;

				NkCullingConfig mCfg;
				OctreeType *mOctree = nullptr;
				NkFrustum mFrustum;
				NkVec3f mCamPos = {};
				bool mReady = false;

				NkHashMap<uint64, NkCullResult> mResults;
				NkHashMap<uint64, int32> mLODs;
				NkHashMap<uint64, NkCullable> mRegistry;

				mutable uint32 mStatTotal = 0;
				mutable uint32 mStatVisible = 0;
				mutable uint32 mStatCulled = 0;

				NkCullResult EvaluateOne(const NkCullable &obj) const;
				int32 ComputeLOD(float32 dist) const;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCULLINGSYSTEM_H__
