/**
 * @file NkEditMeshSubdivide.cpp
 * @brief NkEditMesh : subdivision de Catmull-Clark et fusion des sommets.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkEditMesh.h"
#include "NKRenderer/Mesh/NkMeshNettoyage.h" // (18/11/2026) commandes de nettoyage
#include "NKRenderer/Tools/MeshSculpt/NkMeshSculpt.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKTime/NkChrono.h" // sonde de phases de l'entonnoir (NK_BFP_PHASES)
#include <cstdlib>			 // getenv

#include <stddef.h> // offsetof : parametres adressables par nom
#include <cmath>	// cosf / sinf / atan2f — profils d'arc du bevel, rotations du spin
#include "NkEditMeshInternal.h"

namespace nkentseu {
	namespace renderer {

		// MERGE : soude les sommets sélectionnés en un (centroïde / premier / dernier),
		// retire les faces dégénérées (<3 sommets distincts), compacte.
		// ── CATMULL-CLARK ───────────────────────────────────────────────────────
		// Une passe. Voir NkEditMesh.h pour les regles et le pourquoi de chacune.
		static NkVertex3D NkEmMixVerts(const NkVertex3D *v, const uint32 *idx, uint32 n) {
			NkVertex3D o{};
			if (n == 0)
				return o;
			const float32 inv = 1.f / (float32)n;
			NkVec3f nrm{0.f, 0.f, 0.f}, tan{0.f, 0.f, 0.f};
			NkVec2f uv{0.f, 0.f}, uv2{0.f, 0.f};
			float32 cr = 0.f, cg = 0.f, cb = 0.f, ca = 0.f;
			for (uint32 k = 0; k < n; ++k) {
				const NkVertex3D &s = v[idx[k]];
				nrm = nrm + s.normal;
				tan = tan + s.tangent;
				uv = uv + s.uv;
				uv2 = uv2 + s.uv2;
				cr += (float32)((s.color >> 0) & 0xFFu);
				cg += (float32)((s.color >> 8) & 0xFFu);
				cb += (float32)((s.color >> 16) & 0xFFu);
				ca += (float32)((s.color >> 24) & 0xFFu);
			}
			const NkVec3f an = nrm * inv, at = tan * inv;
			const float32 ln = an.Len(), lt = at.Len();
			o.normal = (ln > 1e-6f) ? an * (1.f / ln) : NkVec3f{0.f, 1.f, 0.f};
			o.tangent = (lt > 1e-6f) ? at * (1.f / lt) : NkEmOrthoTangent(o.normal);
			o.uv = uv * inv;
			o.uv2 = uv2 * inv;
			// Couleur moyennee canal par canal : melanger les 32 bits d'un coup
			// melangerait le rouge d'un sommet avec le vert d'un autre.
			auto q = [](float32 x, float32 k) {
				const float32 r = x * k + 0.5f;
				const int32 i = (int32)(r < 0.f ? 0.f : (r > 255.f ? 255.f : r));
				return (uint32)i;
			};
			o.color = q(cr, inv) | (q(cg, inv) << 8) | (q(cb, inv) << 16) | (q(ca, inv) << 24);
			return o;
		}

		bool NkEditMesh::SubdivideCatmullClark(int32 levels) {
			if (levels < 1)
				return false;
			bool any = false;
			for (int32 lvl = 0; lvl < levels; ++lvl) {
				NkVector<NkVertex3D> pv;
				NkVector<uint32> fs, fv;
				// MATERIAU PAR FACE : meme transport que la subdivision lineaire.
				NkVector<NkEditMesh::FaceAttrib> fm;
				NkVector<NkEditMesh::FaceAttrib> nfm;
				ToPolygons(pv, fs, fv, &fm);
				const uint32 vc = (uint32)pv.Size();
				const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
				if (vc == 0 || fc == 0)
					return any;

				NkVector<uint32> canon;
				BuildVertexMerge(canon);
				auto CN = [&](uint32 v) {
					// Indice canonique du sommet.
					return (v < (uint32)canon.Size()) ? canon[v] : v;
				};

				// ── 1) POINT DE FACE : barycentre des sommets de la face ────────
				NkVector<NkVec3f> facePt;
				facePt.Resize(fc);
				for (uint32 f = 0; f < fc; ++f) {
					NkVec3f c{0.f, 0.f, 0.f};
					const uint32 s0 = fs[f], s1 = fs[f + 1], n = s1 - s0;
					for (uint32 k = s0; k < s1; ++k)
						c = c + pv[fv[k]].pos;
					facePt[f] = (n > 0) ? c * (1.f / (float32)n) : c;
				}

				// ── 2) ARETES SOUDEES : milieu, somme des points de face, degre ──
				struct EdgeAcc {
						NkVec3f pa{0.f, 0.f, 0.f}, pb{0.f, 0.f, 0.f}, fsum{0.f, 0.f, 0.f};
						uint32 nface = 0;
						// ⚠ LA CLE EST RANGEE ICI, ET C'EST LE CORRECTIF.
						// L'accumulation ci-dessous parcourait `edgeOf` — donc l'ORDRE DES
						// SEAUX d'une table de hachage — pour sommer `sumMid[v] += mid` en
						// FLOTTANTS. L'addition flottante n'est pas associative : changer la
						// fonction de hachage changeait les derniers bits des positions
						// lissees, et les heuristiques gloutonnes d'aval (decimation QEM,
						// retopologie) basculaient sur les quasi-egalites. Mesure : decim
						// 768->168 devenait 768->166, retopo 108 quads devenait 104.
						//   > Le defaut n'etait pas dans la table : il etait ici, dans du
						//   > code qui s'appuyait sans le dire sur un ordre que personne
						//   > n'avait jamais garanti.
						// En portant (ka,kb) sur l'accumulateur, la boucle parcourt
						// `edgeAcc` PAR INDICE — l'ordre du balayage des faces, qui, lui,
						// ne depend que du maillage.
						uint32 ka = 0, kb = 0;
				};

				NkHashMap<uint64, uint32> edgeOf;
				NkVector<EdgeAcc> edgeAcc;
				auto edgeKey = [](uint32 a, uint32 b) {
					const uint64 lo = a < b ? a : b, hi = a < b ? b : a;
					return (lo << 32) | hi;
				};
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s0 = fs[f], s1 = fs[f + 1], n = s1 - s0;
					for (uint32 k = 0; k < n; ++k) {
						const uint32 ia = fv[s0 + k], ib = fv[s0 + (k + 1) % n];
						const uint32 ca = CN(ia), cb = CN(ib);
						if (ca == cb)
							continue;
						const uint64 key = edgeKey(ca, cb);
						uint32 *ex = edgeOf.Find(key);
						uint32 ei;
						if (ex) {
							ei = *ex;
						} else {
							ei = (uint32)edgeAcc.Size();
							EdgeAcc e;
							e.pa = pv[ia].pos;
							e.pb = pv[ib].pos;
							e.ka = (uint32)(key >> 32);
							e.kb = (uint32)(key & 0xFFFFFFFFu);
							edgeAcc.PushBack(e);
							edgeOf.InsertOrAssign(key, ei);
						}
						edgeAcc[ei].fsum = edgeAcc[ei].fsum + facePt[f];
						edgeAcc[ei].nface++;
					}
				}

				// ── 3) SOMMETS DEPLACES, par identite soudee ────────────────────
				NkVector<NkVec3f> sumF, sumMid, bnd1, bnd2;
				NkVector<uint32> degF, degE, nBnd;
				sumF.Resize(vc);
				sumMid.Resize(vc);
				bnd1.Resize(vc);
				bnd2.Resize(vc);
				degF.Resize(vc);
				degE.Resize(vc);
				nBnd.Resize(vc);
				for (uint32 i = 0; i < vc; ++i) {
					sumF[i] = sumMid[i] = bnd1[i] = bnd2[i] = NkVec3f{0.f, 0.f, 0.f};
					degF[i] = degE[i] = nBnd[i] = 0;
				}
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s0 = fs[f], s1 = fs[f + 1];
					// Chaque identite soudee ne doit compter la face QU'UNE fois, meme si
					// plusieurs de ses copies apparaissent dans le meme polygone.
					for (uint32 k = s0; k < s1; ++k) {
						const uint32 c = CN(fv[k]);
						bool seen = false;
						for (uint32 j = s0; j < k; ++j)
							if (CN(fv[j]) == c) {
								seen = true;
								break;
							}
						if (seen)
							continue;
						sumF[c] = sumF[c] + facePt[f];
						degF[c]++;
					}
				}
				// PAR INDICE, jamais par l'ordre des seaux : cf. EdgeAcc::ka/kb.
				for (uint32 ei = 0; ei < (uint32)edgeAcc.Size(); ++ei) {
					const EdgeAcc &e = edgeAcc[ei];
					const uint32 a = e.ka, b = e.kb;
					const NkVec3f mid = (e.pa + e.pb) * 0.5f;
					for (int32 side = 0; side < 2; ++side) {
						const uint32 v = side ? b : a;
						if (v >= vc)
							continue;
						sumMid[v] = sumMid[v] + mid;
						degE[v]++;
						if (e.nface < 2) {
							// Bord : on retient les DEUX premiers milieux — la regle de
							// bordure ne fait intervenir qu'eux.
							if (nBnd[v] == 0)
								bnd1[v] = mid;
							else if (nBnd[v] == 1)
								bnd2[v] = mid;
							nBnd[v]++;
						}
					}
				}
				NkVector<NkVec3f> newPos;
				newPos.Resize(vc);
				for (uint32 i = 0; i < vc; ++i)
					newPos[i] = pv[i].pos;
				for (uint32 i = 0; i < vc; ++i) {
					const uint32 c = CN(i);
					if (c >= vc)
						continue;
					const uint32 n = degE[c];
					if (n < 2) {
						newPos[i] = pv[c].pos; // sommet isole ou pendant : inchange
						continue;
					}
					if (nBnd[c] >= 2) {
						// BORD : (M1 + 6V + M2) / 8. N'utilise que la bordure, donc le bord
						// reste franc au lieu d'etre aspire vers l'interieur.
						newPos[i] = (bnd1[c] + pv[c].pos * 6.f + bnd2[c]) * (1.f / 8.f);
						continue;
					}
					const float32 fn = (float32)n;
					const NkVec3f F = (degF[c] > 0) ? sumF[c] * (1.f / (float32)degF[c]) : pv[c].pos;
					const NkVec3f R = sumMid[c] * (1.f / fn);
					newPos[i] = (F + R * 2.f + pv[c].pos * (fn - 3.f)) * (1.f / fn);
				}

				// ── 4) RECONSTRUCTION : n quads par face de n coins ─────────────
				// Les attributs restent PAR COIN. Un point d'arete est indexe par la
				// paire de coins D'ORIGINE (et non par l'arete soudee) : deux faces de
				// part et d'autre d'une couture d'UV gardent ainsi chacune le leur.
				NkVector<NkVertex3D> ov;
				ov.Resize(vc);
				for (uint32 i = 0; i < vc; ++i) {
					ov[i] = pv[i];
					ov[i].pos = newPos[i];
				}
				NkHashMap<uint64, uint32> cornerEdge;
				NkVector<uint32> nfs, nfv;
				nfs.PushBack(0);
				uint32 pair[2];
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s0 = fs[f], s1 = fs[f + 1], n = s1 - s0;
					if (n < 3)
						continue;
					// Point de face (position issue du barycentre, attributs moyens).
					NkVertex3D fvtx = NkEmMixVerts(pv.Data(), &fv[s0], n);
					fvtx.pos = facePt[f];
					const uint32 fIdx = (uint32)ov.Size();
					ov.PushBack(fvtx);
					// Points d'arete du contour.
					NkVector<uint32> ep;
					ep.Resize(n);
					for (uint32 k = 0; k < n; ++k) {
						const uint32 ia = fv[s0 + k], ib = fv[s0 + (k + 1) % n];
						const uint64 ck = edgeKey(ia, ib);
						uint32 *ex = cornerEdge.Find(ck);
						if (ex) {
							ep[k] = *ex;
							continue;
						}
						pair[0] = ia;
						pair[1] = ib;
						NkVertex3D e = NkEmMixVerts(pv.Data(), pair, 2);
						const uint32 ca = CN(ia), cb = CN(ib);
						uint32 *sei = (ca != cb) ? edgeOf.Find(edgeKey(ca, cb)) : nullptr;
						if (sei) {
							const EdgeAcc &ea = edgeAcc[*sei];
							e.pos = (ea.nface >= 2)
										? (ea.pa + ea.pb + ea.fsum * (1.f / (float32)ea.nface) * 2.f) * 0.25f
										: (ea.pa + ea.pb) * 0.5f;
						} else {
							e.pos = (pv[ia].pos + pv[ib].pos) * 0.5f;
						}
						ep[k] = (uint32)ov.Size();
						ov.PushBack(e);
						cornerEdge.InsertOrAssign(ck, ep[k]);
					}
					for (uint32 k = 0; k < n; ++k) {
						const uint32 prev = (k + n - 1) % n;
						nfv.PushBack(fv[s0 + k]); // sommet d'origine, DEPLACE
						nfv.PushBack(ep[k]);	  // arete suivante
						nfv.PushBack(fIdx);		  // centre de face
						nfv.PushBack(ep[prev]);	  // arete precedente
						nfs.PushBack((uint32)nfv.Size());
						// Chaque quad fille herite de sa face mere, comme en subdivision lineaire.
						nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					}
				}
				if (nfs.Size() < 2)
					return any;
				NkVector<uint8> vsel;
				vsel.Resize((uint32)ov.Size());
				for (uint32 i = 0; i < (uint32)ov.Size(); ++i)
					vsel[i] = (i < vc && i < (uint32)verts.Size()) ? verts[i].sel : (uint8)0;
				BuildFromPolygons(ov.Data(), (uint32)ov.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(),
								  nfm.Data());
				ApplyVertSel(vsel);
				RecomputeNormals();
				RebuildEdges();
				any = true;
			}
			return any;
		}

		bool NkEditMesh::MergeSelectedVerts(const NkMergeParams &p) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : transporte a travers la soudure.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			ToPolygons(pv, fs, fv, &fm);
			NkVec3f c{0.f, 0.f, 0.f};
			int32 n = 0;
			for (uint32 i = 0; i < (uint32)pv.Size(); i++)
				if (i < (uint32)verts.Size() && verts[i].sel) {
					c = c + pv[i].pos;
					n++;
				}
			// PREMIER / DERNIER SELECTIONNE au sens des GESTES, pas des indices.
			// L'indice reflete l'ordre de construction du maillage ; sur un cube dont
			// les sommets sont dupliques par face, « plus petit indice » designait une
			// copie arbitraire, sans rapport avec le premier coin clique.
			int32 first = FirstSelected(), last = LastSelected();
			if (first < 0 || first >= (int32)pv.Size())
				first = 0;
			if (last < 0 || last >= (int32)pv.Size())
				last = first;
			if (n < 2)
				return false;
			c = c * (1.f / (float32)n);
			NkVector<int32> map;
			map.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)map.Size(); i++)
				map[i] = (int32)i;

			if (p.mode == NkMergeParams::NK_Mode_Collapse) {
				// COLLAPSE : un merge PAR ILOT CONNEXE de la selection, chacun vers son
				// propre centre — c'est ce qui le distingue de Center (merge global).
				// Connexite etablie sur l'identite SOUDEE via les aretes : union-find.
				NkVector<uint32> canon;
				BuildVertexMerge(canon);
				auto cn = [&](uint32 v) {
					// Indice canonique du sommet.
					return (v < (uint32)canon.Size()) ? canon[v] : v;
				};
				NkVector<uint32> parent;
				parent.Resize((uint32)pv.Size());
				for (uint32 i = 0; i < (uint32)parent.Size(); i++)
					parent[i] = i;
				auto find = [&](uint32 x) {
					while (parent[x] != x) {
						parent[x] = parent[parent[x]];
						x = parent[x];
					}
					return x;
				};
				NkVector<uint32> pairs;
				GetUniqueEdges(pairs);
				auto selC = [&](uint32 v) {
					// Le sommet est-il sélectionné ?
					return v < (uint32)verts.Size() && verts[v].sel != 0;
				};
				for (uint32 e = 0; e + 1 < (uint32)pairs.Size(); e += 2) {
					const uint32 a = pairs[e], b = pairs[e + 1];
					if (selC(a) && selC(b)) {
						const uint32 ra = find(cn(a)), rb = find(cn(b));
						if (ra != rb)
							parent[ra] = rb;
					}
				}
				// Centre par ilot : chaque identite soudee comptee UNE fois (les copies
				// coincidentes fausseraient la moyenne).
				NkHashMap<uint32, uint32> repOf;  // racine -> sommet representant
				NkHashMap<uint64, uint8> counted; // (racine<<32|canonId) deja compte
				NkHashMap<uint32, NkVec3f> sum;
				NkHashMap<uint32, uint32> cnt;
				for (uint32 i = 0; i < (uint32)pv.Size(); i++) {
					if (!selC(i))
						continue;
					const uint32 r = find(cn(i));
					if (!repOf.Find(r))
						repOf.InsertOrAssign(r, i);
					const uint64 key = ((uint64)r << 32) | cn(i);
					if (!counted.Find(key)) {
						counted.InsertOrAssign(key, (uint8)1);
						NkVec3f *s = sum.Find(r);
						if (s)
							*s = *s + pv[i].pos;
						else
							sum.InsertOrAssign(r, pv[i].pos);
						uint32 *k2 = cnt.Find(r);
						if (k2)
							(*k2)++;
						else
							cnt.InsertOrAssign(r, 1u);
					}
				}
				for (uint32 i = 0; i < (uint32)pv.Size(); i++) {
					if (!selC(i))
						continue;
					const uint32 r = find(cn(i));
					const uint32 rep2 = *repOf.Find(r);
					map[i] = (int32)rep2;
					pv[rep2].pos = *sum.Find(r) * (1.f / (float32)(*cnt.Find(r)));
				}
			} else if (p.mode == NkMergeParams::NK_Mode_By_Distance) {
				// BY DISTANCE (« Remove Doubles ») : grappes de sommets selectionnes plus
				// proches que le seuil, chaque grappe vers son centre. Quantification
				// spatiale au pas du seuil — meme technique que BuildVertexMerge, mais au
				// seuil UTILISATEUR et restreinte a la selection.
				float32 eps = p.distance;
				if (eps <= 0.f) {
					NkVec3f mn = pv[0].pos, mx = pv[0].pos;
					for (uint32 i = 1; i < (uint32)pv.Size(); i++) {
						mn.x = NkMin(mn.x, pv[i].pos.x);
						mn.y = NkMin(mn.y, pv[i].pos.y);
						mn.z = NkMin(mn.z, pv[i].pos.z);
						mx.x = NkMax(mx.x, pv[i].pos.x);
						mx.y = NkMax(mx.y, pv[i].pos.y);
						mx.z = NkMax(mx.z, pv[i].pos.z);
					}
					eps = (mx - mn).Len() * 0.001f; // 0,1 % de la diagonale
					if (eps <= 0.f)
						eps = 1e-4f;
				}
				const float32 inv = 1.f / eps;
				NkHashMap<uint64, uint32> cell; // cle spatiale -> representant
				NkHashMap<uint64, NkVec3f> csum;
				NkHashMap<uint64, uint32> ccnt;
				bool merged = false;
				for (uint32 i = 0; i < (uint32)pv.Size(); i++) {
					if (!(i < (uint32)verts.Size() && verts[i].sel))
						continue;
					const NkVec3f q = pv[i].pos;
					const int64 qx = (int64)(q.x * inv + (q.x >= 0.f ? 0.5f : -0.5f));
					const int64 qy = (int64)(q.y * inv + (q.y >= 0.f ? 0.5f : -0.5f));
					const int64 qz = (int64)(q.z * inv + (q.z >= 0.f ? 0.5f : -0.5f));
					const uint64 key = ((uint64)(qx & 0x1FFFFF)) | (((uint64)(qy & 0x1FFFFF)) << 21) |
									   (((uint64)(qz & 0x1FFFFF)) << 42);
					uint32 *rep2 = cell.Find(key);
					if (rep2) {
						map[i] = (int32)(*rep2);
						merged = true;
						NkVec3f *s = csum.Find(key);
						*s = *s + q;
						(*ccnt.Find(key))++;
					} else {
						cell.InsertOrAssign(key, i);
						csum.InsertOrAssign(key, q);
						ccnt.InsertOrAssign(key, 1u);
					}
				}
				if (!merged)
					return false; // aucun couple sous le seuil : rien a faire
				for (auto it = cell.Begin(); it != cell.End(); ++it)
					pv[it->Second].pos = (*csum.Find(it->First)) * (1.f / (float32)(*ccnt.Find(it->First)));
			} else {
				// Center / First / Last / AtCursor : UN seul representant global.
				const int32 rep = (p.mode == NkMergeParams::NK_Mode_Last) ? last : first;
				NkVec3f target = (p.mode == NkMergeParams::NK_Mode_First)		? pv[(uint32)first].pos
								 : (p.mode == NkMergeParams::NK_Mode_Last)		? pv[(uint32)last].pos
								 : (p.mode == NkMergeParams::NK_Mode_At_Cursor) ? p.point
																				: c;
				pv[(uint32)rep].pos = target;
				for (uint32 i = 0; i < (uint32)pv.Size(); i++)
					if (i < (uint32)verts.Size() && verts[i].sel)
						map[i] = rep;
			}
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			NkVector<int32> remap;
			remap.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)remap.Size(); i++)
				remap[i] = -1;
			NkVector<NkVertex3D> nv2;
			NkVector<uint8> vsel;
			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			NkVector<uint32> loop;
			for (uint32 f = 0; f < fc; f++) {
				loop.Clear();
				for (uint32 k = fs[f]; k < fs[f + 1]; k++) {
					uint32 vi = (uint32)map[fv[k]];
					if (loop.Empty() || loop[loop.Size() - 1] != vi)
						loop.PushBack(vi);
				} // retire doublons consécutifs
				if (loop.Size() >= 2 && loop[0] == loop[loop.Size() - 1])
					loop.Resize((uint32)loop.Size() - 1);
				if (loop.Size() < 3)
					continue; // face dégénérée
				for (uint32 k = 0; k < (uint32)loop.Size(); k++) {
					uint32 vi = loop[k];
					if (remap[vi] < 0) {
						remap[vi] = (int32)nv2.Size();
						nv2.PushBack(pv[vi]);
						vsel.PushBack(vi < (uint32)verts.Size() ? verts[vi].sel : (uint8)0);
					}
					nfv.PushBack((uint32)remap[vi]);
				}
				nfs.PushBack((uint32)nfv.Size());
				// SOUDURE : la face survivante garde SON index. Une face degeneree par la
				// fusion est sautee juste au-dessus, donc `nfm` reste aligne sur `nfs`.
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}
			BuildFromPolygons(nv2.Data(), (uint32)nv2.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(),
							  nfm.Data());
			ApplyVertSel(vsel);
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
