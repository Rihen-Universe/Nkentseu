// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkGLTFWriter.cpp — l'ecrivain .glb (voir NkGLTFWriter.h).
//
// LE FORMAT .glb : [en-tete 12 o : 'glTF', 2, longueur] [morceau JSON : longueur,
// 'JSON', texte complete d'espaces a 4 o] [morceau BIN : longueur, 'BIN\0',
// donnees completees de zeros a 4 o]. Chaque bufferView commence sur 4 o.
// =============================================================================
#include "NKRenderer/Mesh/NkGLTFWriter.h"

#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h" // (07/12) env::GetEnvVar : la contre-epreuve de l'enroulement a la sortie

#include <cmath>
#include <cstdio>
#include <cstring>

namespace nkentseu {
	namespace renderer {

		using math::NkMat4f;
		using math::NkVec2f;
		using math::NkVec3f;

		namespace {
			struct Buffer {
					NkVector<nk_uint8> bytes;

					void Aligner() {
						while (bytes.Size() % 4u) {
							bytes.PushBack(0);
						}
					}

					uint32 Add(const void *p, usize n) {
						Aligner();
						const uint32 begin = (uint32)bytes.Size();
						const nk_uint8 *b = (const nk_uint8 *)p;
						for (usize i = 0; i < n; ++i) {
							bytes.PushBack(b[i]);
						}
						return begin;
					}
			};

			void Num(NkString &j, float32 v) {
				char b[48];
				if (!(v == v) || std::fabs(v) > 3.0e38f) {
					v = 0.f; // un NaN ou un infini n'est pas du JSON
				}
				std::snprintf(b, sizeof(b), "%.9g", (double)v);
				j.Append(b);
			}

			void Ent(NkString &j, long long v) {
				char b[32];
				std::snprintf(b, sizeof(b), "%lld", v);
				j.Append(b);
			}

			/// Une chaine JSON (guillemets et barres echappes).
			void Text(NkString &j, const NkString &s) {
				j.Append("\"");
				for (usize i = 0; i < s.Size(); ++i) {
					const char c = s[(uint32)i];
					if (c == '"' || c == '\\') {
						j.Append("\\");
						char t[2] = {c, 0};
						j.Append(t);
					} else if ((unsigned char)c < 0x20) {
						j.Append(" ");
					} else {
						char t[2] = {c, 0};
						j.Append(t);
					}
				}
				j.Append("\"");
			}

			struct View {
					uint32 offset, length;
					int32 target; ///< 34962 ARRAY_BUFFER, 34963 ELEMENT_ARRAY_BUFFER, 0 aucun
			};

			struct Accessor {
					uint32 view;
					uint32 composant; ///< 5126 FLOAT, 5123 UNSIGNED_SHORT, 5125 UNSIGNED_INT
					uint32 number;
					const char *type;
					bool bornes = false;
					float32 mn[3] = {0, 0, 0}, mx[3] = {0, 0, 0};
			};
		} // namespace

		bool NkWriteGLB(const NkString &path, const NkGLTFWriteDesc &d, NkString *why) {
			auto Refusal = [&](const char *m) {
				if (why != nullptr) {
					*why = NkString(m);
				}
				return false;
			};
			if (d.positions == nullptr || d.vertexCount == 0 || d.indices == nullptr || d.indexCount < 3) {
				return Refusal("maillage vide (positions ou triangles absents)");
			}
			const bool peau = d.jointCount > 0 && d.jointWorld != nullptr && d.jointParent != nullptr &&
							  d.joints4 != nullptr && d.weights4 != nullptr;
			for (uint32 i = 0; i < d.indexCount; ++i) {
				if (d.indices[i] >= d.vertexCount) {
					return Refusal("un indice de triangle depasse le nombre de sommets");
				}
			}
			Buffer bin;
			NkVector<View> views;
			NkVector<Accessor> acc;
			auto ViewOf = [&](const void *p, usize n, int32 target) -> uint32 {
				View v;
				v.offset = bin.Add(p, n);
				v.length = (uint32)n;
				v.target = target;
				views.PushBack(v);
				return (uint32)views.Size() - 1u;
			};
			auto Acc = [&](uint32 view, uint32 comp, uint32 n, const char *type) -> uint32 {
				Accessor a;
				a.view = view;
				a.composant = comp;
				a.number = n;
				a.type = type;
				acc.PushBack(a);
				return (uint32)acc.Size() - 1u;
			};
			auto Bornes = [&](uint32 a, const NkVec3f *p, uint32 n) {
				Accessor &x = acc[a];
				x.bornes = true;
				for (uint32 c = 0; c < 3; ++c) {
					x.mn[c] = 1e30f;
					x.mx[c] = -1e30f;
				}
				for (uint32 i = 0; i < n; ++i) {
					const float32 v[3] = {p[i].x, p[i].y, p[i].z};
					for (uint32 c = 0; c < 3; ++c) {
						x.mn[c] = v[c] < x.mn[c] ? v[c] : x.mn[c];
						x.mx[c] = v[c] > x.mx[c] ? v[c] : x.mx[c];
					}
				}
			};
			const uint32 nv = d.vertexCount;
			// Les attributs.
			NkVector<float32> f3;
			auto Vec3 = [&](const NkVec3f *p) -> uint32 {
				f3.Resize(nv * 3u);
				for (uint32 i = 0; i < nv; ++i) {
					f3[i * 3] = p[i].x;
					f3[i * 3 + 1] = p[i].y;
					f3[i * 3 + 2] = p[i].z;
				}
				return ViewOf(f3.Data(), (usize)nv * 12u, 34962);
			};
			const uint32 aPos = Acc(Vec3(d.positions), 5126, nv, "VEC3");
			Bornes(aPos, d.positions, nv);
			int32 aNor = -1, aUv = -1, aJoi = -1, aPoi = -1;
			int32 aJoi1 = -1;
			int32 aPoi1 = -1;
			// (08/12/2026) LE SECOND JEU D'INFLUENCES (CRITERES_8, L) : ecrit seulement si
			// l'appelant le donne, qu'un sommet y a un poids non nul, et sans la contre-epreuve.
			const char *fourOnly = env::GetEnvVar("NK_EXPORT_GLTF_4_INFLUENCES");
			bool second =
				d.joints4b != nullptr && d.weights4b != nullptr && !(fourOnly != nullptr && fourOnly[0] == '1');
			if (second) {
				bool nonNull = false;
				for (uint32 i = 0; i < nv * 4u && !nonNull; ++i) {
					nonNull = d.weights4b[i] > 0.f;
				}
				second = nonNull;
			}
			if (d.normals != nullptr) {
				aNor = (int32)Acc(Vec3(d.normals), 5126, nv, "VEC3");
			}
			if (d.uvs != nullptr) {
				NkVector<float32> f2;
				f2.Resize(nv * 2u);
				for (uint32 i = 0; i < nv; ++i) {
					f2[i * 2] = d.uvs[i].x;
					f2[i * 2 + 1] = d.uvs[i].y;
				}
				aUv = (int32)Acc(ViewOf(f2.Data(), (usize)nv * 8u, 34962), 5126, nv, "VEC2");
			}
			if (peau) {
				NkVector<uint16> j4;
				NkVector<float32> w4;
				j4.Resize(nv * 4u);
				w4.Resize(nv * 4u);
				NkVector<uint16> j4b;
				NkVector<float32> w4b;
				if (second) {
					j4b.Resize(nv * 4u);
					w4b.Resize(nv * 4u);
				}
				for (uint32 i = 0; i < nv; ++i) {
					float32 s = 0.f;
					for (uint32 k = 0; k < 4; ++k) {
						const float32 ji = d.joints4[i * 4 + k];
						const int32 j = (int32)(ji + 0.5f);
						const float32 w = d.weights4[i * 4 + k];
						j4[i * 4 + k] = (uint16)((j >= 0 && (uint32)j < d.jointCount && w > 0.f) ? j : 0);
						w4[i * 4 + k] = w > 0.f ? w : 0.f;
						s += w4[i * 4 + k];
					}
					if (second) {
						for (uint32 k = 0; k < 4; ++k) {
							const int32 j = (int32)(d.joints4b[i * 4 + k] + 0.5f);
							const float32 w = d.weights4b[i * 4 + k];
							j4b[i * 4 + k] = (uint16)((j >= 0 && (uint32)j < d.jointCount && w > 0.f) ? j : 0);
							w4b[i * 4 + k] = w > 0.f ? w : 0.f;
							s += w4b[i * 4 + k];
						}
					}
					// glTF exige des poids NORMALISES (somme 1) : les 8 ensemble quand le second jeu est ecrit.
					if (s > 1e-12f) {
						for (uint32 k = 0; k < 4; ++k) {
							w4[i * 4 + k] /= s;
							if (second) {
								w4b[i * 4 + k] /= s;
							}
						}
					} else {
						w4[i * 4] = 1.f;
					}
				}
				aJoi = (int32)Acc(ViewOf(j4.Data(), (usize)nv * 8u, 34962), 5123, nv, "VEC4");
				aPoi = (int32)Acc(ViewOf(w4.Data(), (usize)nv * 16u, 34962), 5126, nv, "VEC4");
				if (second) {
					aJoi1 = (int32)Acc(ViewOf(j4b.Data(), (usize)nv * 8u, 34962), 5123, nv, "VEC4");
					aPoi1 = (int32)Acc(ViewOf(w4b.Data(), (usize)nv * 16u, 34962), 5126, nv, "VEC4");
				}
			}
			// (07/12/2026) L'ENROULEMENT, A LA SORTIE : le symetrique de LoadGLTF. Si
			// l'appelant donne des indices dans l'enroulement du depot, on echange ICI les deux derniers
			// indices de chaque triangle ; les sommets et les normales ne changent pas. Sans cela, chaque
			// triangle exporte par NkAnimaEditor sortait retourne (6 126 sur 6 126 sur le modele d'etude ;
			// banc : NkAnimaEditor --banc-rig, r3). MUTATION : NK_EXPORT_GLTF_SANS_ENROULEMENT=1.
			NkVector<uint32> idxNorme;
			const uint32 *outputIdx = d.indices;
			const char *withoutWinding = env::GetEnvVar("NK_EXPORT_GLTF_SANS_ENROULEMENT");
			if (d.enroulementDuDepot && !(withoutWinding != nullptr && withoutWinding[0] == '1')) {
				idxNorme.Resize(d.indexCount);
				for (uint32 i = 0; i < d.indexCount; ++i) {
					idxNorme[i] = d.indices[i];
				}
				for (uint32 i = 0; i + 2 < d.indexCount; i += 3) {
					idxNorme[i + 1] = d.indices[i + 2];
					idxNorme[i + 2] = d.indices[i + 1];
				}
				outputIdx = idxNorme.Data();
			}
			const uint32 aIdx = Acc(ViewOf(outputIdx, (usize)d.indexCount * 4u, 34963), 5125, d.indexCount, "SCALAR");
			// Les cibles de morph.
			NkVector<int32> aMorphPos, aMorphNor;
			for (uint32 m = 0; m < (uint32)d.morphs.Size(); ++m) {
				const NkGLTFWriteMorph &mo = d.morphs[m];
				if (mo.dPos == nullptr) {
					return Refusal("une forme n'a pas de deltas de position");
				}
				const uint32 a = Acc(Vec3(mo.dPos), 5126, nv, "VEC3");
				Bornes(a, mo.dPos, nv);
				aMorphPos.PushBack((int32)a);
				aMorphNor.PushBack(mo.dNormal != nullptr ? (int32)Acc(Vec3(mo.dNormal), 5126, nv, "VEC3") : -1);
			}

			// (22/11/2026, nkavatar-p4) LES PARTIES (NkGLTFWritePart) : leurs attributs, leurs indices, leur image.
			// Rien sans partie : le fichier d'avant, octet pour octet.
			struct AccPart {
					int32 pos = -1, nor = -1, uv = -1, joi = -1, poi = -1, idx = -1, image = -1;
			};

			NkVector<AccPart> pa;
			NkVector<uint32> imageViews;
			for (uint32 k = 0; k < (uint32)d.parts.Size(); ++k) {
				const NkGLTFWritePart &p = d.parts[k];
				if (p.positions == nullptr || p.vertexCount == 0 || p.indices == nullptr || p.indexCount < 3) {
					return Refusal("une partie est vide (positions ou triangles absents)");
				}
				for (uint32 i = 0; i < p.indexCount; ++i) {
					if (p.indices[i] >= p.vertexCount) {
						return Refusal("un indice de triangle d'une partie depasse ses sommets");
					}
				}
				const uint32 n = p.vertexCount;
				AccPart a;
				NkVector<float32> g;
				auto V3 = [&](const NkVec3f *q) -> uint32 {
					g.Resize(n * 3u);
					for (uint32 i = 0; i < n; ++i) {
						g[i * 3] = q[i].x;
						g[i * 3 + 1] = q[i].y;
						g[i * 3 + 2] = q[i].z;
					}
					return ViewOf(g.Data(), (usize)n * 12u, 34962);
				};
				a.pos = (int32)Acc(V3(p.positions), 5126, n, "VEC3");
				Bornes((uint32)a.pos, p.positions, n);
				if (p.normals != nullptr) {
					a.nor = (int32)Acc(V3(p.normals), 5126, n, "VEC3");
				}
				if (p.uvs != nullptr) {
					g.Resize(n * 2u);
					for (uint32 i = 0; i < n; ++i) {
						g[i * 2] = p.uvs[i].x;
						g[i * 2 + 1] = p.uvs[i].y;
					}
					a.uv = (int32)Acc(ViewOf(g.Data(), (usize)n * 8u, 34962), 5126, n, "VEC2");
				}
				if (peau && p.joints4 != nullptr && p.weights4 != nullptr) {
					NkVector<uint16> j4;
					NkVector<float32> w4;
					j4.Resize(n * 4u);
					w4.Resize(n * 4u);
					for (uint32 i = 0; i < n; ++i) {
						float32 s = 0.f;
						for (uint32 c = 0; c < 4; ++c) {
							const int32 jj = (int32)(p.joints4[i * 4 + c] + 0.5f);
							const float32 w = p.weights4[i * 4 + c];
							j4[i * 4 + c] = (uint16)((jj >= 0 && (uint32)jj < d.jointCount && w > 0.f) ? jj : 0);
							w4[i * 4 + c] = w > 0.f ? w : 0.f;
							s += w4[i * 4 + c];
						}
						if (s > 1e-12f) {
							for (uint32 c = 0; c < 4; ++c) {
								w4[i * 4 + c] /= s;
							}
						} else {
							w4[i * 4] = 1.f;
						}
					}
					a.joi = (int32)Acc(ViewOf(j4.Data(), (usize)n * 8u, 34962), 5123, n, "VEC4");
					a.poi = (int32)Acc(ViewOf(w4.Data(), (usize)n * 16u, 34962), 5126, n, "VEC4");
				}
				a.idx = (int32)Acc(ViewOf(p.indices, (usize)p.indexCount * 4u, 34963), 5125, p.indexCount, "SCALAR");
				if (!p.baseColorPng.Empty() && p.uvs != nullptr) {
					const NkVector<nk_uint8> png = NkFile::ReadAllBytes(p.baseColorPng.CStr());
					if (png.Size() < 8u) {
						return Refusal("la texture d'une partie est illisible");
					}
					a.image = (int32)imageViews.Size();
					imageViews.PushBack(ViewOf(png.Data(), png.Size(), 0));
				}
				pa.PushBack(a);
			}
			int32 aIbm = -1;
			if (peau) {
				NkVector<float32> ibm;
				ibm.Resize(d.jointCount * 16u);
				for (uint32 j = 0; j < d.jointCount; ++j) {
					const NkMat4f m = d.inverseBind != nullptr ? d.inverseBind[j] : d.jointWorld[j].Inverse();
					for (uint32 e = 0; e < 16; ++e) {
						ibm[j * 16 + e] = m.data[e];
					}
				}
				aIbm = (int32)Acc(ViewOf(ibm.Data(), (usize)d.jointCount * 64u, 0), 5126, d.jointCount, "MAT4");
			}
			bin.Aligner();

			// ── LE JSON ────────────────────────────────────────────────────────
			NkString j("{\"asset\":{\"version\":\"2.0\",\"generator\":\"Nkentseu NkGLTFWriter (NkAnimaEditor)\"}");
			// Les noeuds : les joints d'abord (0..J-1), puis le maillage (J).
			const uint32 noeudMaillage = peau ? d.jointCount : 0u;
			j.Append(",\"scene\":0,\"scenes\":[{\"nodes\":[");
			bool premier = true;
			if (peau) {
				for (uint32 k = 0; k < d.jointCount; ++k) {
					if (d.jointParent[k] < 0 || (uint32)d.jointParent[k] >= d.jointCount) {
						if (!premier) {
							j.Append(",");
						}
						Ent(j, k);
						premier = false;
					}
				}
			}
			if (!premier) {
				j.Append(",");
			}
			Ent(j, noeudMaillage);
			for (uint32 k = 0; k < (uint32)pa.Size();
				 ++k) { // (22/11/2026) les parties : un noeud chacune, apres le maillage
				j.Append(",");
				Ent(j, noeudMaillage + 1u + k);
			}
			j.Append("]}],\"nodes\":[");
			if (peau) {
				for (uint32 k = 0; k < d.jointCount; ++k) {
					if (k > 0) {
						j.Append(",");
					}
					j.Append("{\"name\":");
					char fallback[24];
					std::snprintf(fallback, sizeof(fallback), "joint_%u", k);
					Text(j, d.jointNames != nullptr && !d.jointNames[k].Empty() ? d.jointNames[k] : NkString(fallback));
					const int32 p = d.jointParent[k];
					const NkMat4f local = (p >= 0 && (uint32)p < d.jointCount)
											  ? d.jointWorld[p].Inverse() * d.jointWorld[k]
											  : d.jointWorld[k];
					j.Append(",\"matrix\":[");
					for (uint32 e = 0; e < 16; ++e) {
						if (e > 0) {
							j.Append(",");
						}
						Num(j, local.data[e]);
					}
					j.Append("]");
					bool enfants = false;
					for (uint32 c = 0; c < d.jointCount; ++c) {
						if (d.jointParent[c] == (int32)k) {
							j.Append(enfants ? "," : ",\"children\":[");
							Ent(j, c);
							enfants = true;
						}
					}
					if (enfants) {
						j.Append("]");
					}
					// (08/12/2026, K4) l'os de torsion : son os suivi et sa part, en extras du noeud.
					const char *withoutTwist = env::GetEnvVar("NK_EXPORT_GLTF_SANS_TORSION");
					const bool torsionEcrite = !(withoutTwist != nullptr && withoutTwist[0] == '1');
					// (08/12/2026) avant, un seul extras pour la torsion :
					// if (torsionEcrite && d.jointTwistSource != nullptr && !d.jointTwistSource[k].Empty()) {
					//     j.Append(",\"extras\":{\"twistSource\":"); Texte(j, d.jointTwistSource[k]);
					//     j.Append(",\"twistFraction\":"); Num(j, ...); j.Append("}"); }
					// Gardee en commentaire : l'os d'aide (swingSource) partage le meme objet extras. Sans os d'aide,
					// les octets ecrits sont les memes qu'avant (meme ordre, memes separateurs).
					const bool torsionIci =
						torsionEcrite && d.jointTwistSource != nullptr && !d.jointTwistSource[k].Empty();
					const bool aideIci = d.jointSwingSource != nullptr && !d.jointSwingSource[k].Empty();
					if (torsionIci || aideIci) {
						j.Append(",\"extras\":{");
						if (torsionIci) {
							j.Append("\"twistSource\":");
							Text(j, d.jointTwistSource[k]);
							j.Append(",\"twistFraction\":");
							Num(j, d.jointTwistFraction != nullptr ? d.jointTwistFraction[k] : 0.f);
						}
						if (aideIci) {
							j.Append(torsionIci ? ",\"swingSource\":" : "\"swingSource\":");
							Text(j, d.jointSwingSource[k]);
							j.Append(",\"swingFraction\":");
							Num(j, d.jointSwingFraction != nullptr ? d.jointSwingFraction[k] : 0.f);
						}
						j.Append("}");
					}
					j.Append("}");
				}
				j.Append(",");
			}
			j.Append("{\"name\":");
			Text(j, d.name);
			j.Append(",\"mesh\":0");
			if (peau) {
				j.Append(",\"skin\":0");
			}
			j.Append("}");
			for (uint32 k = 0; k < (uint32)pa.Size(); ++k) { // (22/11/2026) les parties
				j.Append(",{\"name\":");
				Text(j, d.parts[k].name);
				j.Append(",\"mesh\":");
				Ent(j, 1u + k);
				if (peau && pa[k].joi >= 0) {
					j.Append(",\"skin\":0");
				}
				j.Append("}");
			}
			j.Append("]");
			// Le maillage.
			j.Append(",\"meshes\":[{\"name\":");
			Text(j, d.name);
			j.Append(",\"primitives\":[{\"attributes\":{\"POSITION\":");
			Ent(j, aPos);
			if (aNor >= 0) {
				j.Append(",\"NORMAL\":");
				Ent(j, aNor);
			}
			if (aUv >= 0) {
				j.Append(",\"TEXCOORD_0\":");
				Ent(j, aUv);
			}
			if (aJoi >= 0) {
				j.Append(",\"JOINTS_0\":");
				Ent(j, aJoi);
				j.Append(",\"WEIGHTS_0\":");
				Ent(j, aPoi);
			}
			if (aJoi1 >= 0) {
				j.Append(",\"JOINTS_1\":");
				Ent(j, aJoi1);
				j.Append(",\"WEIGHTS_1\":");
				Ent(j, aPoi1);
			}
			j.Append("},\"indices\":");
			Ent(j, aIdx);
			j.Append(",\"material\":0,\"mode\":4");
			if (!d.morphs.Empty()) {
				j.Append(",\"targets\":[");
				for (uint32 m = 0; m < (uint32)d.morphs.Size(); ++m) {
					j.Append(m > 0 ? ",{\"POSITION\":" : "{\"POSITION\":");
					Ent(j, aMorphPos[m]);
					if (aMorphNor[m] >= 0) {
						j.Append(",\"NORMAL\":");
						Ent(j, aMorphNor[m]);
					}
					j.Append("}");
				}
				j.Append("]");
			}
			j.Append("}]");
			if (!d.morphs.Empty()) {
				j.Append(",\"weights\":[");
				for (uint32 m = 0; m < (uint32)d.morphs.Size(); ++m) {
					if (m > 0) {
						j.Append(",");
					}
					Num(j, d.morphs[m].defaultWeight);
				}
				j.Append("],\"extras\":{\"targetNames\":[");
				for (uint32 m = 0; m < (uint32)d.morphs.Size(); ++m) {
					if (m > 0) {
						j.Append(",");
					}
					Text(j, d.morphs[m].name);
				}
				j.Append("]}");
			}
			j.Append("}");
			for (uint32 k = 0; k < (uint32)pa.Size(); ++k) { // (22/11/2026) les maillages des parties (sans formes)
				const AccPart &a = pa[k];
				j.Append(",{\"name\":");
				Text(j, d.parts[k].name);
				j.Append(",\"primitives\":[{\"attributes\":{\"POSITION\":");
				Ent(j, a.pos);
				if (a.nor >= 0) {
					j.Append(",\"NORMAL\":");
					Ent(j, a.nor);
				}
				if (a.uv >= 0) {
					j.Append(",\"TEXCOORD_0\":");
					Ent(j, a.uv);
				}
				if (a.joi >= 0) {
					j.Append(",\"JOINTS_0\":");
					Ent(j, a.joi);
					j.Append(",\"WEIGHTS_0\":");
					Ent(j, a.poi);
				}
				j.Append("},\"indices\":");
				Ent(j, a.idx);
				j.Append(",\"material\":");
				Ent(j, 1u + k);
				j.Append(",\"mode\":4}]}");
			}
			j.Append("]");
			// Le materiau.
			j.Append(",\"materials\":[{\"name\":\"Materiau\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[");
			for (uint32 c = 0; c < 4; ++c) {
				if (c > 0) {
					j.Append(",");
				}
				Num(j, d.baseColor[c]);
			}
			j.Append("],\"metallicFactor\":0,\"roughnessFactor\":");
			Num(j, d.roughness);
			j.Append("}}");
			for (uint32 k = 0; k < (uint32)pa.Size(); ++k) { // (22/11/2026) un materiau par partie
				const NkGLTFWritePart &p = d.parts[k];
				j.Append(",{\"name\":");
				Text(j, p.name);
				j.Append(",\"pbrMetallicRoughness\":{\"baseColorFactor\":[");
				for (uint32 c = 0; c < 4; ++c) {
					if (c > 0) {
						j.Append(",");
					}
					Num(j, p.baseColor[c]);
				}
				j.Append("],\"metallicFactor\":0,\"roughnessFactor\":");
				Num(j, p.roughness);
				if (pa[k].image >= 0) {
					j.Append(",\"baseColorTexture\":{\"index\":");
					Ent(j, pa[k].image);
					j.Append("}");
				}
				j.Append("}");
				if (p.alphaBlend) {
					j.Append(",\"alphaMode\":\"BLEND\"");
				}
				if (p.doubleSided) {
					j.Append(",\"doubleSided\":true");
				}
				j.Append("}");
			}
			j.Append("]");
			// (22/11/2026) les images embarquees et leurs textures (une texture par image)
			if (!imageViews.Empty()) {
				j.Append(",\"images\":[");
				for (uint32 i = 0; i < (uint32)imageViews.Size(); ++i) {
					j.Append(i > 0 ? ",{\"bufferView\":" : "{\"bufferView\":");
					Ent(j, imageViews[i]);
					j.Append(",\"mimeType\":\"image/png\"}");
				}
				j.Append("],\"textures\":[");
				for (uint32 i = 0; i < (uint32)imageViews.Size(); ++i) {
					j.Append(i > 0 ? ",{\"source\":" : "{\"source\":");
					Ent(j, i);
					j.Append("}");
				}
				j.Append("]");
			}
			// La peau.
			if (peau) {
				j.Append(",\"skins\":[{\"inverseBindMatrices\":");
				Ent(j, aIbm);
				j.Append(",\"joints\":[");
				for (uint32 k = 0; k < d.jointCount; ++k) {
					if (k > 0) {
						j.Append(",");
					}
					Ent(j, k);
				}
				j.Append("]}]");
			}
			// Les accesseurs, les vues, le tampon.
			j.Append(",\"accessors\":[");
			for (uint32 a = 0; a < (uint32)acc.Size(); ++a) {
				const Accessor &x = acc[a];
				j.Append(a > 0 ? ",{\"bufferView\":" : "{\"bufferView\":");
				Ent(j, x.view);
				j.Append(",\"componentType\":");
				Ent(j, x.composant);
				j.Append(",\"count\":");
				Ent(j, x.number);
				j.Append(",\"type\":\"");
				j.Append(x.type);
				j.Append("\"");
				if (x.bornes) {
					j.Append(",\"min\":[");
					Num(j, x.mn[0]);
					j.Append(",");
					Num(j, x.mn[1]);
					j.Append(",");
					Num(j, x.mn[2]);
					j.Append("],\"max\":[");
					Num(j, x.mx[0]);
					j.Append(",");
					Num(j, x.mx[1]);
					j.Append(",");
					Num(j, x.mx[2]);
					j.Append("]");
				}
				j.Append("}");
			}
			j.Append("],\"bufferViews\":[");
			for (uint32 v = 0; v < (uint32)views.Size(); ++v) {
				j.Append(v > 0 ? ",{\"buffer\":0,\"byteOffset\":" : "{\"buffer\":0,\"byteOffset\":");
				Ent(j, views[v].offset);
				j.Append(",\"byteLength\":");
				Ent(j, views[v].length);
				if (views[v].target != 0) {
					j.Append(",\"target\":");
					Ent(j, views[v].target);
				}
				j.Append("}");
			}
			j.Append("],\"buffers\":[{\"byteLength\":");
			Ent(j, (long long)bin.bytes.Size());
			j.Append("}]}");

			// ── L'ASSEMBLAGE .glb ──────────────────────────────────────────────
			while (j.Size() % 4u) {
				j.Append(" ");
			}
			const uint32 lj = (uint32)j.Size(), lb = (uint32)bin.bytes.Size();
			const uint32 total = 12u + 8u + lj + 8u + lb;
			NkVector<nk_uint8> output;
			output.Reserve(total);
			auto U32 = [&](uint32 v) {
				for (uint32 k = 0; k < 4; ++k) {
					output.PushBack((nk_uint8)((v >> (8u * k)) & 0xFFu));
				}
			};
			U32(0x46546C67u); // 'glTF'
			U32(2u);
			U32(total);
			U32(lj);
			U32(0x4E4F534Au); // 'JSON'
			for (uint32 i = 0; i < lj; ++i) {
				output.PushBack((nk_uint8)j[i]);
			}
			U32(lb);
			U32(0x004E4942u); // 'BIN\0'
			for (uint32 i = 0; i < lb; ++i) {
				output.PushBack(bin.bytes[i]);
			}
			if (!NkFile::WriteAllBytes(path.CStr(), output)) {
				return Refusal("ecriture du fichier refusee");
			}
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
