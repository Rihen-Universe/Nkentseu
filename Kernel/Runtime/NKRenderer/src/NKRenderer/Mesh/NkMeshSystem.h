/**
 * @file NkMeshSystem.h
 * @brief Le système des maillages du renderer : description, sous-maillages et niveaux de détail, création et
 *        primitives (sphère, icosphère, plan...).
 * @details NKRenderer v4.0  (Mesh/)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMESHSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKMESHSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Associative/NkHashMap.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// Vertex layout
		// =========================================================================
		/// @brief Le sens d'un attribut de sommet.
		enum class NkVertexAttr : uint8 {
			NK_VertexAttr_Position = 0, ///< Position.
			NK_VertexAttr_Normal, ///< Normale.
			NK_VertexAttr_Tangent, ///< Tangente.
			NK_VertexAttr_Bitangent, ///< Bitangente.
			NK_VertexAttr_Color, ///< Couleur.
			NK_VertexAttr_Texcoord_0, ///< Coordonnées de texture.
			NK_VertexAttr_Texcoord_1, ///< Second jeu de coordonnées.
			NK_VertexAttr_Joints, ///< Indices d'os.
			NK_VertexAttr_Weights, ///< Poids d'os.
			NK_VertexAttr_Custom, ///< Attribut propre à l'application.
		};
		/// @brief Le format d'un attribut.
		enum class NkVertexFmt : uint8 {
			NK_VertexFmt_F1, ///< Un réel.
			NK_VertexFmt_F2, ///< Deux réels.
			NK_VertexFmt_F3, ///< Trois réels.
			NK_VertexFmt_F4, ///< Quatre réels.
			NK_VertexFmt_U8_X4_Norm, ///< color
			NK_VertexFmt_U16_X4,	 ///< joints
		};

		/// @brief Un attribut d'une disposition de sommets.
		struct NkVertexElement {
				NkVertexAttr attr; ///< Sens.
				NkVertexFmt fmt; ///< Format.
				uint32 location; ///< Emplacement dans le shader.
		};

		/// @brief La disposition des attributs d'un sommet.
		struct NkVertexLayout {
				NkVector<NkVertexElement> elements; ///< Les attributs.
				uint32 stride = 0; ///< Taille d'un sommet en octets.

				/// @brief La disposition 3D.
				/// @return La disposition.
				static NkVertexLayout Default3D();
				/// @brief La disposition 2D.
				/// @return La disposition.
				static NkVertexLayout Default2D();
				/// @brief La disposition d'un sommet lié à un squelette.
				/// @return La disposition.
				static NkVertexLayout Skinned();
				/// @brief La disposition des tracés de mise au point.
				/// @return La disposition.
				static NkVertexLayout Debug();
				/// @brief La disposition des particules.
				/// @return La disposition.
				static NkVertexLayout Particle();

				/// @brief Écrit les déclarations GLSL des attributs.
				/// @param version Version du langage.
				/// @return Le texte.
				NkString GenerateGLSL(uint32 version = 460) const;
				/// @brief Écrit les déclarations HLSL.
				/// @param dx12 Vrai pour la version 12.
				/// @return Le texte.
				NkString GenerateHLSL(bool dx12 = false) const;
				/// @brief Écrit les déclarations Metal.
				/// @return Le texte.
				NkString GenerateMSL() const;
		};

		// =========================================================================
		// Sub-mesh + LOD
		// =========================================================================
		/// @brief Un niveau de détail d'un sous-maillage.
		struct NkSubMeshLOD {
				uint32 firstIndex; ///< Premier indice.
				uint32 indexCount; ///< Nombre d'indices.
				float32 screenSize; ///< Taille à l'écran en dessous de laquelle ce niveau sert.
		};

		/// @brief Une partie d'un maillage avec son matériau.
		struct NkSubMesh {
				NkString name; ///< Nom.
				uint32 firstIndex = 0; ///< Premier indice.
				uint32 indexCount = 0; ///< Nombre d'indices.
				uint32 baseVertex = 0; ///< Décalage ajouté aux indices.
				NkMatHandle material; ///< Matériau.
				NkAABB bounds; ///< Boîte englobante.
				bool visible = true; ///< Vrai pour le dessiner.
				bool castShadow = true; ///< Vrai pour projeter des ombres.
				NkVector<NkSubMeshLOD> lods; ///< Niveaux de détail.
		};

		// =========================================================================
		// NkMeshDesc
		// =========================================================================
		/// @brief La description d'un maillage à créer.
		struct NkMeshDesc {
				NkVertexLayout layout; ///< Disposition des sommets.
				const void *vertices = nullptr; ///< Les sommets.
				uint32 vertexCount = 0; ///< Leur nombre.
				const uint32 *indices = nullptr; ///< Les indices.
				uint32 indexCount = 0; ///< Leur nombre.
				NkVector<NkSubMesh> subMeshes; ///< Les sous-maillages.
				bool dynamic = false; ///< Vrai si le contenu sera modifié.
				// keepCPU : conserve une copie CPU des vertices/indices dans le mesh
				// (modele Blender : le CPU est l'autorite, le GPU n'est qu'un cache).
				// Necessaire UNIQUEMENT pour ce qui touche les vertices cote CPU :
				// Edit Mode / modification de topologie, skinning CPU (fallback),
				// mesh de collision/raycast, generation procedurale. PAS necessaire
				// pour le rendu, ni le skinning/morphing/rigging GPU (bones+poids en
				// buffers GPU, deformation dans le vertex shader -> le CPU ne touche
				// jamais les vertices). Defaut = false (moteur de jeu : evite de
				// dupliquer des centaines de Mo de geometrie statique en RAM).
				// NkMeshDesc::Simple() l'active (petits meshes procéduraux/éditables) ;
				// Import (gros assets) le laisse a false.
				bool keepCPU = false; ///< Vrai pour garder une copie en mémoire centrale.
				NkAABB bounds; ///< Boîte englobante.
				NkString debugName; ///< Nom de mise au point.

				/// @brief Une description simple à partir des sommets et des indices.
				/// @param l Disposition.
				/// @param v Sommets.
				/// @param vc Nombre de sommets.
				/// @param i Indices.
				/// @param ic Nombre d'indices.
				/// @return La description.
				static NkMeshDesc Simple(const NkVertexLayout &l, const void *v, uint32 vc, const uint32 *i, uint32 ic);
		};

		// =========================================================================
		// NkMeshSystem
		// =========================================================================
		/// @brief Le système des maillages : création, mise à jour, formes de base et dessin.
		class NkMeshSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkMeshSystem() = default;
				/// @brief Libère les maillages.
				~NkMeshSystem();

				/// @brief Initialise le système.
				/// @param device Périphérique.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device);
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Crée un maillage.
				/// @param desc Description.
				/// @return La poignée.
				NkMeshHandle Create(const NkMeshDesc &desc);
				/// @brief Importe un maillage d'un fichier.
				/// @param path Chemin.
				/// @param importMaterials Vrai pour importer les matériaux.
				/// @return La poignée.
				NkMeshHandle Import(const NkString &path, bool importMaterials = true);

				/// @brief Remplace les sommets.
				/// @param h Maillage.
				/// @param data Sommets.
				/// @param count Nombre.
				/// @return Faux en cas d'échec.
				bool UpdateVertices(NkMeshHandle h, const void *data, uint32 count);
				/// @brief Remplace les indices.
				/// @param h Maillage.
				/// @param data Indices.
				/// @param count Nombre.
				/// @return Faux en cas d'échec.
				bool UpdateIndices(NkMeshHandle h, const uint32 *data, uint32 count);

				// Phase M.6 : update partiel du VBO. Utile pour Dynamic Paint
				// ou animation procedurale ou seul un sous-ensemble des vertices
				// change. firstVertex = index du 1er vertex a mettre a jour ;
				// count = nombre de vertices a uploader depuis `data`.
				// Le mesh doit avoir ete cree avec dynamic=true.
				/// @brief Remplace une plage de sommets.
				/// @param h Maillage.
				/// @param data Sommets.
				/// @param firstVertex Premier sommet.
				/// @param count Nombre d'éléments.
				/// @return Faux en cas d'échec.
				bool UpdateVerticesRange(NkMeshHandle h, const void *data, uint32 firstVertex, uint32 count);

				/// @brief Libère un maillage et remet la poignée à vide.
				/// @param h Poignée.
				void Release(NkMeshHandle &h);
				/// @brief Libère tous les maillages.
				void ReleaseAll();

				/// @brief Le nombre de sous-maillages.
				/// @param h Maillage.
				/// @return Le compte.
				uint32 GetSubMeshCount(NkMeshHandle h) const;
				/// @brief Un sous-maillage.
				/// @param h Maillage.
				/// @param idx Rang.
				/// @return Le sous-maillage.
				const NkSubMesh &GetSubMesh(NkMeshHandle h, uint32 idx) const;
				/// @brief Change le matériau d'un sous-maillage.
				/// @param h Maillage.
				/// @param idx Rang.
				/// @param m Matériau.
				/// @return Faux si le rang est hors limites.
				bool SetSubMeshMaterial(NkMeshHandle h, uint32 idx, NkMatHandle m);
				/// @brief La boîte englobante d'un maillage.
				/// @param h Maillage.
				/// @return La boîte.
				const NkAABB &GetBounds(NkMeshHandle h) const;

				/// @brief Primitives built-in
				NkMeshHandle GetCube();
				/// @brief La sphère de base.
				/// @param stacks Parallèles.
				/// @param slices Méridiens.
				/// @return La poignée.
				NkMeshHandle GetSphere(uint32 stacks = 32, uint32 slices = 32);
				/// @brief L'icosphère de base.
				/// @param subdivisions Subdivisions.
				/// @return La poignée.
				NkMeshHandle GetIcosphere(uint32 subdivisions = 3);
				/// @brief Le plan de base.
				/// @param divX Divisions en X.
				/// @param divY Divisions en Y.
				/// @return La poignée.
				NkMeshHandle GetPlane(uint32 divX = 1, uint32 divY = 1);
				/// @brief Le quadrilatère de base.
				/// @return La poignée.
				NkMeshHandle GetQuad();
				/// @brief Le cylindre de base.
				/// @param segs Segments.
				/// @return La poignée.
				NkMeshHandle GetCylinder(uint32 segs = 32);
				/// @brief Le cône de base.
				/// @param segs Segments.
				/// @return La poignée.
				NkMeshHandle GetCone(uint32 segs = 32);
				/// @brief La capsule de base.
				/// @param segs Segments.
				/// @return La poignée.
				NkMeshHandle GetCapsule(uint32 segs = 32);

				/// @brief Generateurs PARAMETRIQUES (menu Ajouter du modeleur) : un mesh
				/// NEUF par appel, l'appelant garde le handle. Solides FERMES.
				NkMeshHandle CreateSphereMesh(uint32 stacks, uint32 slices);
				/// @brief Crée une icosphère.
				/// @param subdivisions Subdivisions.
				/// @return La poignée.
				NkMeshHandle CreateIcosphereMesh(uint32 subdivisions);
				/// @brief Crée un plan.
				/// @param divX Divisions en X.
				/// @param divY Divisions en Y.
				/// @return La poignée.
				NkMeshHandle CreatePlaneMesh(uint32 divX, uint32 divY);
				/// @brief Crée un cylindre.
				/// @param segs Segments.
				/// @return La poignée.
				NkMeshHandle CreateCylinderMesh(uint32 segs);
				/// @brief Crée un cône.
				/// @param segs Segments.
				/// @return La poignée.
				NkMeshHandle CreateConeMesh(uint32 segs);
				/// @brief Crée un tore.
				/// @param majorSegs Segments du grand cercle.
				/// @param minorSegs Segments du tube.
				/// @param minorRadius Rayon du tube.
				/// @return La poignée.
				NkMeshHandle CreateTorusMesh(uint32 majorSegs, uint32 minorSegs, float32 minorRadius = 0.15f);
				/// @brief Crée une capsule.
				/// @param segs Segments.
				/// @param rings Anneaux.
				/// @return La poignée.
				NkMeshHandle CreateCapsuleMesh(uint32 segs, uint32 rings);

				/// @brief Draw (appelé par NkRender3D)
				void BindMesh(NkICommandBuffer *cmd, NkMeshHandle h);
				/// @brief Dessine un sous-maillage.
				/// @param cmd Liste de commandes.
				/// @param h Maillage.
				/// @param subIdx Rang.
				/// @param instances Nombre d'instances.
				void DrawSubMesh(NkICommandBuffer *cmd, NkMeshHandle h, uint32 subIdx, uint32 instances = 1);
				/// @brief Dessine tous les sous-maillages.
				/// @param cmd Liste de commandes.
				/// @param h Maillage.
				/// @param instances Nombre d'instances.
				void DrawAll(NkICommandBuffer *cmd, NkMeshHandle h, uint32 instances = 1);

				/// @brief Le tampon des sommets.
				/// @param h Maillage.
				/// @return Le tampon.
				NkBufferHandle GetVBO(NkMeshHandle h) const;
				/// @brief Le tampon des indices.
				/// @param h Maillage.
				/// @return Le tampon.
				NkBufferHandle GetIBO(NkMeshHandle h) const;

				// ── Acces CPU (modele Blender : le mesh CPU est l'autorite) ─────────
				/// @brief Disponible uniquement si le mesh a ete cree avec keepCPU=true.
				/// Retourne nullptr / 0 sinon. Ne fait AUCUN readback GPU.
				const void *GetVertices(NkMeshHandle h) const; // pointeur vers NkVertex3D[...]
				/// @brief Le nombre de sommets.
				/// @param h Maillage.
				/// @return Le compte.
				uint32 GetVertexCount(NkMeshHandle h) const;
				/// @brief La taille d'un sommet.
				/// @param h Maillage.
				/// @return En octets.
				uint32 GetVertexStride(NkMeshHandle h) const;
				/// @brief Les indices gardés en mémoire centrale.
				/// @param h Maillage.
				/// @return Les indices, ou nul.
				const uint32 *GetIndices(NkMeshHandle h) const;
				/// @brief Le nombre d'indices.
				/// @param h Maillage.
				/// @return Le compte.
				uint32 GetIndexCount(NkMeshHandle h) const;
				/// @brief Dit si les données sont gardées en mémoire centrale.
				/// @param h Maillage.
				/// @return Vrai si oui.
				bool HasCPUData(NkMeshHandle h) const;
				/// @brief (19/11/2026) LA REVISION de la copie CPU : un numero UNIQUE (tous maillages
				/// confondus) pose a la creation et a chaque UpdateVertices / UpdateVerticesRange ; 0 sans copie CPU.
				/// Un appelant qui deduit quelque chose des sommets (une boite) le garde tant que la revision ne bouge
				/// pas : la vue 3D de NKCraft relisait chaque image les 22 millions de sommets de la maison assemblee
				/// (~180 ms).
				uint32 GetCPURevision(NkMeshHandle h) const;

			private:
				struct MeshEntry {
						NkBufferHandle vbo, ibo;
						NkVertexLayout layout;
						uint32 vertexCount = 0, indexCount = 0;
						NkVector<NkSubMesh> subMeshes;
						NkAABB bounds;
						bool dynamic = false;
						NkString debugName;
						// Copie CPU optionnelle (keepCPU) : autorite mesh cote CPU.
						NkVector<uint8> cpuVerts; // vertexCount * layout.stride octets
						NkVector<uint32> cpuIdx;  // indexCount indices
						uint32 cpuRevision = 0;	  // GetCPURevision
				};

				NkIDevice *mDevice = nullptr;
				uint32 mRevisionCpu = 0; // le compteur des revisions (GetCPURevision)
				NkHashMap<uint64, MeshEntry> mMeshes;
				uint64 mNextId = 1;

				// Cached primitives
				NkMeshHandle mCube, mSphere, mIcosphere, mPlane, mQuad, mCylinder, mCone, mCapsule;
				bool mPrimitivesBuilt = false;

				void BuildPrimitives();
				NkMeshHandle Alloc(const MeshEntry &e);
				void BuildSphereData(uint32 stacks, uint32 slices, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
				void BuildIcosphereData(uint32 subs, NkVector<NkVertex3D> &verts, NkVector<uint32> &idx);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMESHSYSTEM_H__
