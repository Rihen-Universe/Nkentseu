// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsLissage.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le lissage par-dessus la cage (voir NkCsLissage.h).
// -----------------------------------------------------------------------------
#include "NKCharacterStudio/NkCsLissage.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoText.h"
#include "NKMath/NkFunctions.h"
#include "NKRenderer/Mesh/NkEditMesh.h"

namespace nkentseu {
	namespace studio {

		namespace {

			/// L'indice de sommet d'un coin de face OBJ (« 12 », « 12/5 », « 12//3 », « 12/5/3 ») : le nombre avant le
			/// premier « / ». Faux si ce n'est pas un entier positif.
			bool IndiceCoin(const char *s, uint32 &out) {
				out = 0u;
				bool vu = false;
				while (*s >= '0' && *s <= '9') {
					out = out * 10u + (uint32)(*s - '0');
					++s;
					vu = true;
				}
				return vu && out > 0u && (*s == 0 || *s == '/');
			}

		} // namespace

		int32 NkCsSubdiviser(const char *cage, const char *sortie, uint32 niveaux) {
			NkFile fe(cage, NkFileMode::NK_FileMode_Read_Binary);
			if (!fe.IsOpen()) {
				NkPrintfOutput("[subdiviser] ECHEC : %s illisible\n", cage);
				return 2;
			}
			NkString t = fe.ReadAll();
			fe.Close();

			// la cage : les positions (v) et les faces (f, par indice de sommet ; les uv et normales sont ignorees)
			NkVector<renderer::NkVertex3D> v;
			NkVector<uint32> debut, coins;
			debut.PushBack(0u);
			uint32 quads = 0u, autres = 0u;
			geometry::text::NkLines L(t.Data(), t.Length());
			char j[geometry::text::kTokens][geometry::text::kTokenSize];
			uint32 nj = 0u;
			while (L.Next(j, nj)) {
				if (nj == 0u)
					continue;
				if (geometry::text::Equal(j[0], "v")) {
					float64 x = 0.0, y = 0.0, z = 0.0;
					if (nj < 4u || !geometry::text::Real(j[1], x) || !geometry::text::Real(j[2], y) ||
						!geometry::text::Real(j[3], z)) {
						NkPrintfOutput("[subdiviser] ECHEC : %s ligne %u : sommet illisible\n", cage, L.number);
						return 2;
					}
					renderer::NkVertex3D s{};
					s.pos = math::NkVec3f((float32)x, (float32)y, (float32)z);
					v.PushBack(s);
				} else if (geometry::text::Equal(j[0], "f")) {
					if (nj < 4u || nj > geometry::text::kTokens) {
						NkPrintfOutput("[subdiviser] ECHEC : %s ligne %u : face de %u coins (3 a %u)\n", cage, L.number,
									   nj > 0u ? nj - 1u : 0u, geometry::text::kTokens - 1u);
						return 2;
					}
					for (uint32 k = 1u; k < nj; ++k) {
						uint32 i = 0u;
						if (!IndiceCoin(j[k], i)) {
							NkPrintfOutput("[subdiviser] ECHEC : %s ligne %u : coin illisible (%s)\n", cage, L.number,
										   j[k]);
							return 2;
						}
						coins.PushBack(i - 1u);
					}
					debut.PushBack((uint32)coins.Size());
					if (nj == 5u)
						++quads;
					else
						++autres;
				}
			}
			const uint32 nv = (uint32)v.Size(), nf = (uint32)debut.Size() - 1u;
			for (usize k = 0; k < coins.Size(); ++k)
				if (coins[k] >= nv) {
					NkPrintfOutput("[subdiviser] ECHEC : %s : un coin nomme le sommet %u, la cage en a %u\n", cage,
								   (unsigned)(coins[k] + 1u), (unsigned)nv);
					return 2;
				}
			if (nv == 0u || nf == 0u) {
				NkPrintfOutput("[subdiviser] ECHEC : %s : cage vide\n", cage);
				return 2;
			}

			// la subdivision : celle de NkEditMesh, telle quelle (sur l'identite soudee)
			renderer::NkEditMesh m;
			m.BuildFromPolygons(v.Data(), nv, debut.Data(), nf, coins.Data());
			if (niveaux > 0u && !m.SubdivideCatmullClark((int32)niveaux)) {
				NkPrintfOutput("[subdiviser] ECHEC : %s : la subdivision n'a rien produit\n", cage);
				return 2;
			}
			NkVector<renderer::NkVertex3D> ov;
			NkVector<uint32> od, oc;
			m.ToPolygons(ov, od, oc);
			const uint32 mv = (uint32)ov.Size(), mf = (uint32)od.Size() - 1u;

			// les normales LISSEES : par sommet, la somme des aires vectorielles des faces qui le touchent (eventail depuis
			// le premier coin : deux fois l'aire vectorielle du polygone), puis normee
			NkVector<float64> n;
			n.Resize((usize)mv * 3u);
			for (usize k = 0; k < n.Size(); ++k)
				n[k] = 0.0;
			for (uint32 f = 0u; f < mf; ++f) {
				const uint32 a = oc[od[f]];
				float64 sx = 0.0, sy = 0.0, sz = 0.0;
				for (uint32 k = od[f] + 1u; k + 1u < od[f + 1u]; ++k) {
					const math::NkVec3f &pa = ov[a].pos, &pb = ov[oc[k]].pos, &pc = ov[oc[k + 1u]].pos;
					const float64 ux = (float64)pb.x - pa.x, uy = (float64)pb.y - pa.y, uz = (float64)pb.z - pa.z;
					const float64 wx = (float64)pc.x - pa.x, wy = (float64)pc.y - pa.y, wz = (float64)pc.z - pa.z;
					sx += uy * wz - uz * wy;
					sy += uz * wx - ux * wz;
					sz += ux * wy - uy * wx;
				}
				for (uint32 k = od[f]; k < od[f + 1u]; ++k) {
					n[(usize)oc[k] * 3u + 0u] += sx;
					n[(usize)oc[k] * 3u + 1u] += sy;
					n[(usize)oc[k] * 3u + 2u] += sz;
				}
			}

			// l'OBJ : aucun chemin dans l'en-tete (les deux chemins d'une meme cage doivent donner les memes octets)
			NkString out;
			char l[192];
			NkSnprintf(l, sizeof(l),
					   "# NKCharacter Studio : Catmull-Clark (NkEditMesh), %u niveau(x), par-dessus une cage de %u sommets et "
					   "%u faces\n",
					   (unsigned)niveaux, (unsigned)nv, (unsigned)nf);
			out.Append(l);
			for (uint32 i = 0u; i < mv; ++i) {
				NkSnprintf(l, sizeof(l), "v %.9g %.9g %.9g\n", (double)ov[i].pos.x, (double)ov[i].pos.y,
						   (double)ov[i].pos.z);
				out.Append(l);
			}
			for (uint32 i = 0u; i < mv; ++i) {
				const float64 x = n[(usize)i * 3u], y = n[(usize)i * 3u + 1u], z = n[(usize)i * 3u + 2u];
				const float64 ln = math::NkSqrt(x * x + y * y + z * z);
				if (ln > 0.0)
					NkSnprintf(l, sizeof(l), "vn %.7f %.7f %.7f\n", x / ln, y / ln, z / ln);
				else
					NkSnprintf(l, sizeof(l), "vn 0 0 1\n");
				out.Append(l);
			}
			for (uint32 f = 0u; f < mf; ++f) {
				out.Append("f");
				for (uint32 k = od[f]; k < od[f + 1u]; ++k) {
					NkSnprintf(l, sizeof(l), " %u//%u", (unsigned)(oc[k] + 1u), (unsigned)(oc[k] + 1u));
					out.Append(l);
				}
				out.Append("\n");
			}
			NkFile fs(sortie, NkFileMode::NK_FileMode_Write_Binary);
			if (!fs.IsOpen()) {
				NkPrintfOutput("[subdiviser] ECHEC : %s non ecrit\n", sortie);
				return 2;
			}
			fs.Write(out.Data(), out.Length());
			fs.Close();
			NkPrintfOutput("[subdiviser] cage %u sommets, %u faces (%u quads, %u autres) -> niveau %u : %u sommets, %u "
						   "faces : %s\n",
						   (unsigned)nv, (unsigned)nf, (unsigned)quads, (unsigned)autres, (unsigned)niveaux, (unsigned)mv,
						   (unsigned)mf, sortie);
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
