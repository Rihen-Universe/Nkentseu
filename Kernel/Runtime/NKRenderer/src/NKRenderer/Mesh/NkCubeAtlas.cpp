// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkCubeAtlas.cpp  — NKRenderer (Mesh/)
// =============================================================================
// Le cube primitif et son depliage (voir NkCubeAtlas.h).
// =============================================================================
#include "NKRenderer/Mesh/NkCubeAtlas.h"
#include "NKPlatform/NkEnv.h" // NK_CUBE_MUTATION (contre-epreuves du banc (m13) de Nogee)

namespace nkentseu {
	namespace renderer {

		namespace {
			bool MutationCube(const char *name) noexcept {
				const char *m = env::GetEnvVar("NK_CUBE_MUTATION");
				return m != nullptr && NkString(m) == NkString(name);
			}
		} // namespace

		void NkCubeAtlasCase(uint32 face, float32 &umin, float32 &vmin, float32 &umax, float32 &vmax) noexcept {
			const uint32 f = face < NK_CUBE_FACES ? face : NK_CUBE_FACES - 1;
			const float32 column = static_cast<float32>(f % NK_CUBE_ATLAS_COLONNES);
			const float32 line = static_cast<float32>(f / NK_CUBE_ATLAS_COLONNES);
			// Un demi-texel de chaque cote : un texel entier entre deux cases voisines.
			const float32 marge = 0.5f / static_cast<float32>(NK_CUBE_ATLAS_TEXELS);
			umin = column / static_cast<float32>(NK_CUBE_ATLAS_COLONNES) + marge;
			umax = (column + 1.f) / static_cast<float32>(NK_CUBE_ATLAS_COLONNES) - marge;
			vmin = line / static_cast<float32>(NK_CUBE_ATLAS_ROWS) + marge;
			vmax = (line + 1.f) / static_cast<float32>(NK_CUBE_ATLAS_ROWS) - marge;
		}

		NkVec2f NkCubeAtlasUV(uint32 face, const NkVec2f &uvFace) noexcept {
			if (MutationCube("uv-partages"))
				return uvFace; // contre-epreuve : les six faces se partagent [0,1], comme avant
			float32 umin = 0.f, vmin = 0.f, umax = 0.f, vmax = 0.f;
			NkCubeAtlasCase(face, umin, vmin, umax, vmax);
			return NkVec2f(umin + uvFace.x * (umax - umin), vmin + uvFace.y * (vmax - vmin));
		}

		void NkBuildCubeData(NkVector<NkVertex3D> &sommets, NkVector<uint32> &indices) noexcept {
			// Deplace tel quel de NkMeshSystem::BuildPrimitives (bloc CUBE), sauf uv2 ci-dessous.
			// 6 faces x 4 verts, normals, uvs
			const NkVec3f n[6] = {{0, 0, 1}, {0, 0, -1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
			const NkVec3f t[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {1, 0, 0}};
			const NkVec3f p[8] = {{-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f},   {0.5f, 0.5f, 0.5f},
								  {-0.5f, 0.5f, 0.5f},	{-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f},
								  {0.5f, 0.5f, -0.5f},	{-0.5f, 0.5f, -0.5f}};
			const int fi[6][4] = {{1, 0, 3, 2}, {4, 5, 6, 7}, {0, 4, 7, 3}, {5, 1, 2, 6}, {3, 7, 6, 2}, {0, 1, 5, 4}};
			NkVec2f uvs[4] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
			if (MutationCube("uv-modifie")) {
				for (int v = 0; v < 4; v++)
					uvs[v].x = 1.f - uvs[v].x; // contre-epreuve : uv n'est plus celui d'avant
			}
			// « uv2-ancien » : uv2 = {0, 0} comme avant, pour comparer l'image du cube avant et apres (meme binaire).
			const bool oldUv2 = MutationCube("uv2-ancien");
			// PackColor(255, 255, 255) de NkMeshSystem.cpp : a << 24 | b << 16 | g << 8 | r.
			const uint32 white = (255u << 24) | (255u << 16) | (255u << 8) | 255u;
			sommets.Clear();
			indices.Clear();
			sommets.Resize(24);
			indices.Resize(36);
			for (int f = 0; f < 6; f++) {
				for (int v = 0; v < 4; v++) {
					auto &vt = sommets[static_cast<usize>(f * 4 + v)];
					vt.pos = p[fi[f][v]];
					vt.normal = n[f];
					vt.tangent = t[f];
					vt.uv = uvs[v];
					// (25/12/2026) AVANT : vt.uv2 = {0, 0}; (aucun depliage : le cube n'avait pas de second jeu d'UV,
					// la carte de lumiere lisait un seul texel). Remplace par l'atlas 3 x 2 pour que chaque face ait
					// sa case : la peinture sur le modele de Nogee ecrit dans uv2, sans toucher a `uv`, que les
					// materiaux qui se repetent sur les cubes (PV3DE, Tutoriels3D, Sandbox...) lisent.
					vt.uv2 = NkCubeAtlasUV(static_cast<uint32>(f), uvs[v]);
					if (oldUv2)
						vt.uv2 = {0, 0}; // contre-epreuve d'image : le cube d'avant, a comparer a l'ecran
					vt.color = white;
				}
				uint32 b = static_cast<uint32>(f * 4);
				indices[static_cast<usize>(f * 6 + 0)] = b;
				indices[static_cast<usize>(f * 6 + 1)] = b + 1;
				indices[static_cast<usize>(f * 6 + 2)] = b + 2;
				indices[static_cast<usize>(f * 6 + 3)] = b;
				indices[static_cast<usize>(f * 6 + 4)] = b + 2;
				indices[static_cast<usize>(f * 6 + 5)] = b + 3;
			}
		}

	} // namespace renderer
} // namespace nkentseu
