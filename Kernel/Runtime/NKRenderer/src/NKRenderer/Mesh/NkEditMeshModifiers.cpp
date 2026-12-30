/**
 * @file NkEditMeshModifiers.cpp
 * @brief NkEditMesh : la pile des modificateurs et leurs paramètres.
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

		// ── Sérialisation binaire (petit lecteur/écriveur d'octets, little-endian) ──
		namespace {
			struct NkEmW {
					NkVector<uint8> &b;

					void U8(uint8 v) {
						b.PushBack(v);
					}

					void U32(uint32 v) {
						b.PushBack((uint8)(v & 0xFF));
						b.PushBack((uint8)((v >> 8) & 0xFF));
						b.PushBack((uint8)((v >> 16) & 0xFF));
						b.PushBack((uint8)((v >> 24) & 0xFF));
					}

					void I32(int32 v) {
						U32((uint32)v);
					}

					void F32(float32 v) {
						union {
								float32 f;
								uint32 u;
						} c;

						c.f = v;
						U32(c.u);
					}
			};

			struct NkEmR {
					const uint8 *d;
					uint32 n;
					uint32 p;
					bool ok;

					NkEmR(const uint8 *dd, uint32 nn) : d(dd), n(nn), p(0), ok(true) {
					}

					uint8 U8() {
						if (p + 1 > n) {
							ok = false;
							return 0;
						}
						return d[p++];
					}

					uint32 U32() {
						if (p + 4 > n) {
							ok = false;
							return 0;
						}
						uint32 v = (uint32)d[p] | ((uint32)d[p + 1] << 8) | ((uint32)d[p + 2] << 16) |
								   ((uint32)d[p + 3] << 24);
						p += 4;
						return v;
					}

					int32 I32() {
						return (int32)U32();
					}

					float32 F32() {
						union {
								float32 f;
								uint32 u;
						} c;

						c.u = U32();
						return c.f;
					}
			};

			static const uint32 NK_EMREC_MAGIC = 0x4E4D4543u; // "NMEC"
		} // namespace

		// ── L'ECHANTILLONNAGE D'UN CHAMP : L'IMPLANTATION, UNE SEULE FOIS ──────
		// Cf. la declaration dans NkEditMesh.h pour la regle et ses raisons.
		void NkMaskSampleField(const NkVec3f *src, const float32 *weights, uint32 n, const NkVec3f *dst, float32 *out,
							   uint32 m, float32 tol) noexcept {
			if (!dst || !out || m == 0)
				return;
			for (uint32 i = 0; i < m; ++i)
				out[i] = 0.f;
			if (!src || !weights || n == 0)
				return;
			// Maille de la grille : la diagonale de la boite / 64, bornee. Trop fine,
			// on visite trop de cellules ; trop large, chaque cellule redevient une
			// recherche exhaustive.
			NkVec3f mn{1e30f, 1e30f, 1e30f}, mx{-1e30f, -1e30f, -1e30f};
			for (uint32 i = 0; i < n; ++i) {
				const NkVec3f &p = src[i];
				mn.x = (p.x < mn.x) ? p.x : mn.x;
				mn.y = (p.y < mn.y) ? p.y : mn.y;
				mn.z = (p.z < mn.z) ? p.z : mn.z;
				mx.x = (p.x > mx.x) ? p.x : mx.x;
				mx.y = (p.y > mx.y) ? p.y : mx.y;
				mx.z = (p.z > mx.z) ? p.z : mx.z;
			}
			const NkVec3f d = mx - mn;
			float32 diag = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
			if (diag <= 1e-6f)
				diag = 1.f;
			const float32 cell = diag / 64.f;
			const float32 invCell = 1.f / cell;

			struct Key {
					int32 x, y, z;
			};

			auto keyOf = [&](const NkVec3f &p) {
				Key k;
				k.x = (int32)floorf((p.x - mn.x) * invCell);
				k.y = (int32)floorf((p.y - mn.y) * invCell);
				k.z = (int32)floorf((p.z - mn.z) * invCell);
				return k;
			};
			auto hachage = [](const Key &k) {
				return (uint64)((uint64)(uint32)(k.x * 73856093) ^ (uint64)(uint32)(k.y * 19349663) ^
								(uint64)(uint32)(k.z * 83492791));
			};
			uint32 cap = 1u;
			while (cap < n * 2u)
				cap <<= 1;
			NkVector<uint64> keys;
			NkVector<int32> head;
			NkVector<int32> next;
			keys.Resize(cap);
			head.Resize(cap);
			next.Resize(n);
			for (uint32 i = 0; i < cap; ++i) {
				keys[i] = 0xFFFFFFFFFFFFFFFFull;
				head[i] = -1;
			}
			auto slotOf = [&](uint64 h) {
				uint32 slot = (uint32)(h & (uint64)(cap - 1u));
				while (keys[slot] != 0xFFFFFFFFFFFFFFFFull && keys[slot] != h)
					slot = (slot + 1u) & (cap - 1u);
				return slot;
			};
			for (uint32 i = 0; i < n; ++i) {
				const uint64 h = hachage(keyOf(src[i]));
				const uint32 slot = slotOf(h);
				keys[slot] = h;
				next[i] = head[slot];
				head[slot] = (int32)i;
			}
			// Parcourt les cellules d'un cube de rayon `rayon` autour du point.
			auto walk = [&](const NkVec3f &p, int32 radius, auto &&visit) {
				const Key k0 = keyOf(p);
				for (int32 dx = -radius; dx <= radius; ++dx)
					for (int32 dy = -radius; dy <= radius; ++dy)
						for (int32 dz = -radius; dz <= radius; ++dz) {
							const Key k{k0.x + dx, k0.y + dy, k0.z + dz};
							const uint64 h = hachage(k);
							const uint32 slot = slotOf(h);
							if (keys[slot] != h)
								continue;
							for (int32 j = head[slot]; j >= 0; j = next[(uint32)j])
								visit((uint32)j);
						}
			};
			const float32 epsAbs = 1e-9f;
			for (uint32 v = 0; v < m; ++v) {
				const NkVec3f &p = dst[v];
				// On elargit le voisinage tant qu'on n'a rien trouve : un point cree
				// LOIN des sources doit quand meme trouver ses plus proches, sinon il
				// naitrait a zero par accident de maillage.
				float32 best = 1e30f;
				for (int32 radius = 1; radius <= 8 && best > 1e29f; radius += (radius < 3 ? 1 : 3))
					walk(p, radius, [&](uint32 j) {
						const NkVec3f q = src[j] - p;
						const float32 d2 = q.x * q.x + q.y * q.y + q.z * q.z;
						if (d2 < best)
							best = d2;
					});
				if (best > 1e29f)
					continue;
				// LES PLUS PROCHES **A EGALITE** : la tolerance est RELATIVE a la
				// distance trouvee, donc elle vaut pour un maillage de 1 cm comme de
				// 10 m. A distance nulle (point conserve), seul lui-meme entre.
				const float32 dmin = sqrtf(best);
				const float32 threshold = dmin * (1.f + tol) + epsAbs;
				const float32 threshold2 = threshold * threshold;
				float32 sum = 0.f;
				uint32 cnt = 0;
				for (int32 radius = 1; radius <= 8 && cnt == 0; radius += (radius < 3 ? 1 : 3))
					walk(p, radius, [&](uint32 j) {
						const NkVec3f q = src[j] - p;
						const float32 d2 = q.x * q.x + q.y * q.y + q.z * q.z;
						if (d2 <= threshold2) {
							sum += weights[j];
							++cnt;
						}
					});
				if (cnt > 0)
					out[v] = sum / (float32)cnt;
			}
		}

		// ── LE REPORT DU MASQUE A TRAVERS UNE OPERATION ────────────────────────
		// N'est plus qu'un APPELANT de l'echantillonnage : le jour ou la regle
		// changera, elle changera pour les trois usages a la fois.
		uint32 NkEditMesh::MaskTransferFrom(const NkEditMesh &before, float32 tol) {
			if (!before.MaskExists() || before.VertCount() == 0 || VertCount() == 0)
				return 0;
			NkVector<NkVec3f> src, dst;
			src.Resize(before.VertCount());
			for (uint32 i = 0; i < before.VertCount(); ++i)
				src[i] = before.verts[i].pos;
			dst.Resize(VertCount());
			for (uint32 i = 0; i < VertCount(); ++i)
				dst[i] = verts[i].pos;
			NkVector<float32> out;
			out.Resize(VertCount());
			NkMaskSampleField(src.Data(), before.vertMask.Data(), (uint32)src.Size(), dst.Data(), out.Data(),
							  (uint32)dst.Size(), tol);
			MaskEnsure();
			uint32 poses = 0;
			for (uint32 i = 0; i < VertCount(); ++i) {
				vertMask[i] = out[i];
				if (out[i] > 0.f)
					++poses;
			}
			return poses;
		}

		void NkMeshEditRecorder::Serialize(NkVector<uint8> &out) const {
			out.Clear();
			NkEmW w{out};
			w.U32(NK_EMREC_MAGIC);
			w.U32(16u); // v16 (18/11/2026) : + les reglages des trois commandes de NETTOYAGE
			//       v15 : + la SYMETRIE du mode, enregistree avec le coup de brosse
			//       v14 : + la MATRICE du geste de gizmo (Transform de sculpture)
			//       v13 : + L'OUTIL TRANSFORM DE SCULPTURE (partie non masquee)
			//       v12 : + LE MASQUE EN BLOC (tout masquer / demasquer / inverser)
			//       v11 : + LE COUP DE BROSSE (params + polyligne)
			//       v10 : + l'INTENTION DE FACE (sans elle, deux gestes differents
			//       s'ecrivaient a l'identique -- 370 octets pour « deux faces
			//       opposees » comme pour « tout selectionner »)
			// v9 : + loopcut.slide (v8 : ToSphere/ShrinkFatten · v7 : dissolve · v6 : spin
			//       v5 : split · v4 : inset · v3 : bevel · v2 : loopcut.cuts)
			w.U32((uint32)mCommands.Size());
			for (uint32 i = 0; i < (uint32)mCommands.Size(); ++i) {
				const NkMeshEditCommand &c = mCommands[i];
				w.U8((uint8)c.op);
				w.U32((uint32)c.selection.Size());
				for (uint32 k = 0; k < (uint32)c.selection.Size(); ++k)
					w.U32(c.selection[k]);
				w.U8((uint8)(c.extrude.individual ? 1 : 0));
				w.F32(c.extrude.offset);
				w.I32(c.merge.mode);
				w.I32(c.subdiv.cuts);
				w.F32(c.planePoint.x);
				w.F32(c.planePoint.y);
				w.F32(c.planePoint.z);
				w.F32(c.planeNormal.x);
				w.F32(c.planeNormal.y);
				w.F32(c.planeNormal.z);
				for (int32 col = 0; col < 4; ++col)
					for (int32 row = 0; row < 4; ++row)
						w.F32(c.bisectXform[col][row]);
				w.U32((uint32)c.moveDeltas.Size());
				for (uint32 k = 0; k < (uint32)c.moveDeltas.Size(); ++k) {
					w.F32(c.moveDeltas[k].x);
					w.F32(c.moveDeltas[k].y);
					w.F32(c.moveDeltas[k].z);
				}
				w.I32(c.loopcut.cuts); // v2
				w.F32(c.bevel.offset); // v3
				w.I32(c.bevel.segments);
				w.U8((uint8)(c.bevel.vertexOnly ? 1 : 0));
				w.F32(c.inset.thickness); // v4
				w.F32(c.inset.depth);
				w.U8((uint8)(c.inset.individual ? 1 : 0));
				w.F32(c.esplit.gap);	// v5
				w.F32(c.spin.center.x); // v6
				w.F32(c.spin.center.y);
				w.F32(c.spin.center.z);
				w.F32(c.spin.axis.x);
				w.F32(c.spin.axis.y);
				w.F32(c.spin.axis.z);
				w.F32(c.spin.angle);
				w.I32(c.spin.steps);
				w.U8((uint8)(c.spin.duplicate ? 1 : 0));
				for (int32 col = 0; col < 4; ++col)
					for (int32 row = 0; row < 4; ++row)
						w.F32(c.spinXform[col][row]);
				w.I32(c.dissolve.mode);		// v7
				w.F32(c.tosphere.center.x); // v8
				w.F32(c.tosphere.center.y);
				w.F32(c.tosphere.center.z);
				w.F32(c.tosphere.factor);
				w.U8((uint8)(c.tosphere.individual ? 1 : 0));
				w.F32(c.shrinkfatten.offset);
				w.F32(c.loopcut.slide); // v9
				// v10 : L'INTENTION DE FACE. Ecrite EN FIN, comme les neuf paliers
				// precedents : un lecteur v9 s'arrete avant et lit exactement ce
				// qu'il lisait hier.
				w.U32((uint32)c.faceSel.Size());
				for (uint32 k = 0; k < (uint32)c.faceSel.Size(); ++k)
					w.U8(c.faceSel[k]);
				// v11 : LE COUP DE BROSSE. Ecrit EN FIN, comme les dix paliers
				// precedents : un lecteur v10 s'arrete avant et lit exactement ce
				// qu'il lisait hier.
				w.F32(c.sculpt.radius);
				w.F32(c.sculpt.strength);
				w.F32(c.sculpt.hardness);
				w.F32(c.sculpt.dir);
				w.U8(c.sculpt.falloff);
				w.U8(c.sculpt.primitive);
				for (uint32 k = 0; k < 48; ++k)
					w.U8((uint8)c.sculpt.brushName[k]);
				w.U32((uint32)c.sculptPoints.Size());
				for (uint32 k = 0; k < (uint32)c.sculptPoints.Size(); ++k) {
					w.F32(c.sculptPoints[k].x);
					w.F32(c.sculptPoints[k].y);
					w.F32(c.sculptPoints[k].z);
				}
				w.U32((uint32)c.sculptNormals.Size());
				for (uint32 k = 0; k < (uint32)c.sculptNormals.Size(); ++k) {
					w.F32(c.sculptNormals[k].x);
					w.F32(c.sculptNormals[k].y);
					w.F32(c.sculptNormals[k].z);
				}
				// v12 : LE MASQUE EN BLOC. Ecrit EN FIN, comme les onze paliers
				// precedents : un lecteur v11 s'arrete avant et lit exactement ce
				// qu'il lisait hier.
				w.U8(c.maskAll.mode);
				w.F32(c.maskAll.weights);
				// v13 : L'OUTIL TRANSFORM DE SCULPTURE. En fin, comme les douze
				// paliers precedents.
				w.F32(c.sculptXform.translate.x);
				w.F32(c.sculptXform.translate.y);
				w.F32(c.sculptXform.translate.z);
				w.F32(c.sculptXform.rotDeg.x);
				w.F32(c.sculptXform.rotDeg.y);
				w.F32(c.sculptXform.rotDeg.z);
				w.F32(c.sculptXform.scale.x);
				w.F32(c.sculptXform.scale.y);
				w.F32(c.sculptXform.scale.z);
				w.F32(c.sculptXform.pivot.x);
				w.F32(c.sculptXform.pivot.y);
				w.F32(c.sculptXform.pivot.z);
				w.U8(c.sculptXform.symX);
				w.U8(c.sculptXform.symY);
				w.U8(c.sculptXform.symZ);
				// v14 : la MATRICE du geste (le gizmo n'a pas d'euler a donner).
				for (int32 col = 0; col < 4; ++col)
					for (int32 row = 0; row < 4; ++row)
						w.F32(c.sculptXform.matrix[col][row]);
				w.U8(c.sculptXform.hasMatrix);
				// v15 : la SYMETRIE DU MODE au moment du coup de brosse.
				w.U8(c.sculpt.symX);
				w.U8(c.sculpt.symY);
				w.U8(c.sculpt.symZ);
				// v16 : LE NETTOYAGE, en fin comme les quinze paliers precedents.
				w.I32(c.isoles.neighbors);
				w.F32(c.isoles.standardDeviations);
				w.I32(c.isoles.passes);
				w.F32(c.isoles.ilotRelatif);
				w.F32(c.smoothing.sigmaNormals);
				w.F32(c.smoothing.spatialRadius);
				w.I32(c.smoothing.normalIterations);
				w.I32(c.smoothing.vertexIterations);
				w.F32(c.projMLS.relativeRadius);
				w.I32(c.projMLS.order);
			}
		}

		// =====================================================================
		// STACK DE MODIFICATEURS — Mirror / Array / Subsurf (non-destructif)
		// =====================================================================
		// ── OUTILS COMMUNS AUX MODIFICATEURS ────────────────────────────────────
		// Un modificateur travaille sur le maillage ENTIER. Ceux qui reutilisent une
		// operation d'edition (qui, elle, agit sur la SELECTION) doivent donc tout
		// selectionner puis restaurer — sans quoi le resultat dependrait de ce que
		// l'utilisateur avait clique avant, ce qui n'aurait aucun sens pour une pile
		// non destructive rejouee a chaque frame.
		static NkVector<uint8> NkEmSaveSel(const NkEditMesh &m) {
			NkVector<uint8> s;
			s.Resize(m.VertCount());
			for (uint32 i = 0; i < m.VertCount(); ++i)
				s[i] = m.verts[i].sel;
			return s;
		}

		static void NkEmRestoreSel(NkEditMesh &m, const NkVector<uint8> &s) {
			// La topologie a pu changer : on ne restaure que si la taille correspond,
			// sinon on repart d'une selection vide plutot que de reaffecter au hasard.
			if ((uint32)s.Size() == m.VertCount())
				m.SetVertSelection(s.Data(), (uint32)s.Size());
			else
				m.SelectNone();
		}

		// SOLIDIFIER : construit une SECONDE coque decalee le long des normales, et
		// (option) referme le BORD entre les deux. Sans la bordure, une surface
		// ouverte donnerait deux nappes separees — visuellement une epaisseur, mais un
		// maillage non ferme, ce qui casse tout ce qui suit (booleen, impression 3D).
		static void NkEmModSolidify(NkEditMesh &m, const NkMeshModifier &p) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// ATTRIBUTS PAR FACE. Solidify DOUBLE une surface : la coque externe et la
			// coque interne sont deux copies de la meme face, elles en heritent donc par
			// IDENTITE. Seule la tranche de bord est une face NEUVE.
			NkVector<NkEditMesh::FaceAttrib> fa;
			m.ToPolygons(pv, fs, fv, &fa);
			const uint32 vc = (uint32)pv.Size();
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			if (vc == 0 || fc == 0 || p.solidifyThickness <= 0.f)
				return;
			// offset -1 = tout vers l'interieur, +1 = tout vers l'exterieur, 0 = moitie
			// de chaque cote (convention Blender).
			const float32 o = (p.solidifyOffset < -1.f) ? -1.f : (p.solidifyOffset > 1.f ? 1.f : p.solidifyOffset);
			const float32 outAmt = p.solidifyThickness * (1.f + o) * 0.5f;
			const float32 inAmt = p.solidifyThickness * (1.f - o) * 0.5f;
			NkVector<NkVertex3D> ov;
			ov.Resize(vc * 2u);
			for (uint32 i = 0; i < vc; ++i) {
				ov[i] = pv[i];
				ov[i].pos = pv[i].pos + pv[i].normal * outAmt;
				ov[vc + i] = pv[i];
				ov[vc + i].pos = pv[i].pos - pv[i].normal * inAmt;
				ov[vc + i].normal = pv[i].normal * -1.f; // la coque interne regarde dedans
			}
			NkVector<uint32> nfs, nfv;
			NkVector<NkEditMesh::FaceAttrib> nfa;
			nfs.PushBack(0);
			auto attrDe = [&](uint32 f) -> NkEditMesh::FaceAttrib {
				return (f < (uint32)fa.Size()) ? fa[f] : NkEditMesh::FaceAttrib{};
			};
			for (uint32 f = 0; f < fc; ++f) { // coque externe
				for (uint32 k = fs[f]; k < fs[f + 1]; ++k)
					nfv.PushBack(fv[k]);
				nfs.PushBack((uint32)nfv.Size());
				nfa.PushBack(attrDe(f));
			}
			for (uint32 f = 0; f < fc; ++f) { // coque interne, winding INVERSE
				const uint32 s0 = fs[f], s1 = fs[f + 1];
				for (uint32 k = s1; k > s0; --k)
					nfv.PushBack(vc + fv[k - 1]);
				nfs.PushBack((uint32)nfv.Size());
				// La coque interne DOUBLE la face externe : meme materiau, meme ombrage.
				nfa.PushBack(attrDe(f));
			}
			if (p.solidifyRim) {
				// BORD = arete portee par UNE seule face (identite soudee). C'est la
				// seule facon de savoir ou la surface s'arrete.
				NkVector<uint32> canon;
				m.BuildVertexMerge(canon);
				auto CN = [&](uint32 v) {
					// Indice canonique du sommet.
					return (v < (uint32)canon.Size()) ? canon[v] : v;
				};
				NkHashMap<uint64, uint32> cnt;
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s0 = fs[f], s1 = fs[f + 1], n = s1 - s0;
					for (uint32 k = 0; k < n; ++k) {
						const uint32 a = CN(fv[s0 + k]), b = CN(fv[s0 + (k + 1) % n]);
						if (a == b)
							continue;
						const uint64 lo = a < b ? a : b, hi = a < b ? b : a;
						const uint64 key = (lo << 32) | hi;
						uint32 *e = cnt.Find(key);
						if (e)
							(*e)++;
						else
							cnt.InsertOrAssign(key, 1u);
					}
				}
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s0 = fs[f], s1 = fs[f + 1], n = s1 - s0;
					for (uint32 k = 0; k < n; ++k) {
						const uint32 ia = fv[s0 + k], ib = fv[s0 + (k + 1) % n];
						const uint32 a = CN(ia), b = CN(ib);
						if (a == b)
							continue;
						const uint64 lo = a < b ? a : b, hi = a < b ? b : a;
						const uint32 *e = cnt.Find((lo << 32) | hi);
						if (!e || *e != 1u)
							continue; // arete interieure : pas de bordure a creer
						nfv.PushBack(ib);
						nfv.PushBack(ia);
						nfv.PushBack(vc + ia);
						nfv.PushBack(vc + ib);
						nfs.PushBack((uint32)nfv.Size());
						// TRANCHE DE BORD : une face NEUVE, donc la regle des faces sans mere.
						// Ses deux voisines sont la coque externe et la coque interne de la MEME
						// face d'origine, ponderees par le meme segment de contour.
						// ⚠ AUCUN COMPTEUR DE PERTE N'EST EXPOSE ICI, et c'est deliberé : les
						// deux voisines portent le meme materiau PAR CONSTRUCTION, donc la perte
						// ne peut que valoir zero. Un compteur qui ne peut pas etre non nul
						// n'atteste rien — on ecrit la raison plutot qu'un zero rassurant.
						{
							const NkEditMesh::FaceAttrib at = attrDe(f);
							const uint16 mats[2] = {at.material, at.material};
							const uint8 sms[2] = {at.smooth, at.smooth};
							const uint8 trs[2] = {at.stroke, at.stroke};
							const float32 lg = (ov[ia].pos - ov[ib].pos).Len();
							const float32 weights[2] = {lg, lg};
							nfa.PushBack(EMAttribFromNeighbours(mats, sms, trs, weights, 2u, nullptr));
						}
					}
				}
			}
			{
				const uint32 nfc = (uint32)nfs.Size() - 1u;
				m.BuildFromPolygons(ov.Data(), (uint32)ov.Size(), nfs.Data(), nfc, nfv.Data(),
									(nfa.Size() == nfc) ? nfa.Data() : nullptr);
			}
			m.RecomputeNormals();
			m.RebuildEdges();
		}

		// BUILD (proportion de faces) et MASK (faces selectionnees) : meme mecanique,
		// seul le CRITERE de conservation change. Les mettre en commun evite deux
		// reconstructions de polygones qui divergeraient a la premiere correction.
		static void NkEmModFaceSubset(NkEditMesh &m, const NkMeshModifier &p, bool byRatio) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// ATTRIBUTS PAR FACE : Build et Mask SELECTIONNENT des faces, ils n'en
			// creent aucune. Heritage par IDENTITE, comme Mirror et Array.
			NkVector<NkEditMesh::FaceAttrib> fa;
			m.ToPolygons(pv, fs, fv, &fa);
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			if (fc == 0)
				return;
			uint32 keepN = fc;
			if (byRatio) {
				float32 r = p.buildRatio;
				r = (r < 0.f) ? 0.f : (r > 1.f ? 1.f : r);
				keepN = (uint32)((float32)fc * r + 0.5f);
			}
			NkVector<uint32> nfs, nfv;
			NkVector<NkEditMesh::FaceAttrib> nfa;
			nfs.PushBack(0);
			for (uint32 f = 0; f < fc; ++f) {
				bool keep;
				if (byRatio) {
					keep = (f < keepN);
				} else {
					// MASK : une face est retenue si TOUS ses sommets sont selectionnes
					// — meme convention que le remplissage orange de l'editeur, pour que
					// ce qu'on voit selectionne soit exactement ce qui reste.
					keep = true;
					for (uint32 k = fs[f]; k < fs[f + 1]; ++k)
						if (fv[k] >= m.VertCount() || !m.verts[fv[k]].sel) {
							keep = false;
							break;
						}
					if (p.maskInvert)
						keep = !keep;
				}
				if (!keep)
					continue;
				for (uint32 k = fs[f]; k < fs[f + 1]; ++k)
					nfv.PushBack(fv[k]);
				nfs.PushBack((uint32)nfv.Size());
				nfa.PushBack(f < (uint32)fa.Size() ? fa[f] : NkEditMesh::FaceAttrib{});
			}
			if (nfs.Size() < 2) {
				// Tout retirer donnerait un maillage vide et une scene qui semble avoir
				// disparu ; on prefere ne rien faire, l'utilisateur voit alors que le
				// reglage est a l'extreme.
				return;
			}
			{
				const uint32 nfc = (uint32)nfs.Size() - 1u;
				m.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), nfc, nfv.Data(),
									(nfa.Size() == nfc) ? nfa.Data() : nullptr);
			}
			m.RebuildEdges();
		}

		// DEFORMATIONS PURES : Cast / SimpleDeform / Smooth / Wave. Elles ne touchent
		// QUE les positions — la topologie est intacte, donc pas de reconstruction.
		static void NkEmModDeform(NkEditMesh &m, const NkMeshModifier &p) {
			const uint32 vc = m.VertCount();
			if (vc == 0)
				return;
			// Repere : centre et rayon moyen du maillage. Un rayon impose a zero ferait
			// imploser le modele, ce qui n'est jamais l'intention -> repli automatique.
			NkVec3f c{0.f, 0.f, 0.f};
			for (uint32 i = 0; i < vc; ++i)
				c = c + m.verts[i].pos;
			c = c * (1.f / (float32)vc);
			float32 rAvg = 0.f, ymin = 1e30f, ymax = -1e30f;
			const int32 ax = (p.type == NkModifierType::NK_ModifierType_Wave) ? p.waveAxis : p.deformAxis;
			auto comp = [&](const NkVec3f &v, int32 a) {
				// Composante d'un vecteur par son axe.
				return (a == 0) ? v.x : (a == 1 ? v.y : v.z);
			};
			for (uint32 i = 0; i < vc; ++i) {
				rAvg += (m.verts[i].pos - c).Len();
				const float32 t = comp(m.verts[i].pos - c, ax);
				if (t < ymin)
					ymin = t;
				if (t > ymax)
					ymax = t;
			}
			rAvg /= (float32)vc;
			const float32 span = (ymax - ymin) > 1e-6f ? (ymax - ymin) : 1.f;

			if (p.type == NkModifierType::NK_ModifierType_Smooth) {
				// Relaxation laplacienne sur l'identite SOUDEE : sans soudure, un cube
				// aux sommets dupliques n'aurait aucun voisin et rien ne bougerait.
				NkVector<uint32> pairs;
				m.GetUniqueEdges(pairs);
				NkVector<uint32> canon;
				m.BuildVertexMerge(canon);
				auto CN = [&](uint32 v) {
					// Indice canonique du sommet.
					return (v < (uint32)canon.Size()) ? canon[v] : v;
				};
				const int32 rep = (p.smoothRepeat < 1) ? 1 : p.smoothRepeat;
				for (int32 it = 0; it < rep; ++it) {
					NkVector<NkVec3f> sum;
					NkVector<uint32> deg;
					sum.Resize(vc);
					deg.Resize(vc);
					for (uint32 i = 0; i < vc; ++i) {
						sum[i] = NkVec3f{0.f, 0.f, 0.f};
						deg[i] = 0;
					}
					for (uint32 e = 0; e + 1 < (uint32)pairs.Size(); e += 2) {
						const uint32 a = CN(pairs[e]), b = CN(pairs[e + 1]);
						if (a >= vc || b >= vc)
							continue;
						sum[a] = sum[a] + m.verts[b].pos;
						deg[a]++;
						sum[b] = sum[b] + m.verts[a].pos;
						deg[b]++;
					}
					NkVector<NkVec3f> np;
					np.Resize(vc);
					for (uint32 i = 0; i < vc; ++i) {
						const uint32 r = CN(i);
						np[i] =
							(r < vc && deg[r] > 0)
								? m.verts[i].pos + (sum[r] * (1.f / (float32)deg[r]) - m.verts[r].pos) * p.smoothFactor
								: m.verts[i].pos;
					}
					for (uint32 i = 0; i < vc; ++i)
						m.verts[i].pos = np[i];
				}
				m.RecomputeNormals();
				return;
			}

			for (uint32 i = 0; i < vc; ++i) {
				NkVec3f v = m.verts[i].pos - c;
				if (p.type == NkModifierType::NK_ModifierType_Cast) {
					const float32 R = (p.castRadius > 1e-6f) ? p.castRadius : rAvg;
					NkVec3f tgt = v;
					if (p.castType == 0) { // SPHERE
						const float32 l = v.Len();
						tgt = (l > 1e-6f) ? v * (R / l) : v;
					} else if (p.castType == 1) { // CYLINDRE : rayon dans le plan normal a l'axe
						NkVec3f r = v;
						if (ax == 0)
							r.x = 0.f;
						else if (ax == 1)
							r.y = 0.f;
						else
							r.z = 0.f;
						const float32 l = r.Len();
						if (l > 1e-6f) {
							const NkVec3f s = r * (R / l);
							tgt = v + (s - r);
						}
					} else { // CUBE : projection sur la face dominante
						const float32 axv = v.x < 0.f ? -v.x : v.x, ayv = v.y < 0.f ? -v.y : v.y,
									  azv = v.z < 0.f ? -v.z : v.z;
						const float32 mx = (axv > ayv ? (axv > azv ? axv : azv) : (ayv > azv ? ayv : azv));
						if (mx > 1e-6f)
							tgt = v * (R / mx);
					}
					v = v + (tgt - v) * p.castFactor;
				} else if (p.type == NkModifierType::NK_ModifierType_Simple_Deform) {
					const float32 t = (comp(v, ax) - ymin) / span; // 0..1 le long de l'axe
					if (p.deformMode == 0) {					   // TORSION
						const float32 a = p.deformAngle * 3.14159265f / 180.f * t;
						const float32 ca = cosf(a), sa = sinf(a);
						if (ax == 1) {
							const float32 x = v.x * ca - v.z * sa, z = v.x * sa + v.z * ca;
							v.x = x;
							v.z = z;
						} else if (ax == 0) {
							const float32 y = v.y * ca - v.z * sa, z = v.y * sa + v.z * ca;
							v.y = y;
							v.z = z;
						} else {
							const float32 x = v.x * ca - v.y * sa, y = v.x * sa + v.y * ca;
							v.x = x;
							v.y = y;
						}
					} else if (p.deformMode == 1) { // COURBURE
						const float32 a = p.deformAngle * 3.14159265f / 180.f * (t - 0.5f);
						const float32 ca = cosf(a), sa = sinf(a);
						if (ax == 1) {
							const float32 x = v.x * ca - v.y * sa, y = v.x * sa + v.y * ca;
							v.x = x;
							v.y = y;
						} else {
							const float32 y = v.y * ca - v.z * sa, z = v.y * sa + v.z * ca;
							v.y = y;
							v.z = z;
						}
					} else if (p.deformMode == 2) { // EFFILEMENT
						const float32 k = 1.f + p.deformFactor * (t - 0.5f) * 2.f;
						if (ax == 1) {
							v.x *= k;
							v.z *= k;
						} else if (ax == 0) {
							v.y *= k;
							v.z *= k;
						} else {
							v.x *= k;
							v.y *= k;
						}
					} else { // ETIREMENT : allonge sur l'axe, retrecit autour (volume ~ conserve)
						const float32 k = 1.f + p.deformFactor;
						const float32 inv = (k > 1e-4f) ? 1.f / sqrtf(k) : 1.f;
						if (ax == 1) {
							v.y *= k;
							v.x *= inv;
							v.z *= inv;
						} else if (ax == 0) {
							v.x *= k;
							v.y *= inv;
							v.z *= inv;
						} else {
							v.z *= k;
							v.x *= inv;
							v.y *= inv;
						}
					}
				} else if (p.type == NkModifierType::NK_ModifierType_Wave) {
					// Onde RADIALE dans le plan perpendiculaire a l'axe : c'est la forme
					// de Blender (rides concentriques), pas une sinusoide le long d'un axe.
					NkVec3f r = v;
					if (ax == 0)
						r.x = 0.f;
					else if (ax == 1)
						r.y = 0.f;
					else
						r.z = 0.f;
					const float32 d = r.Len();
					const float32 w = (p.waveWidth > 1e-4f) ? p.waveWidth : 1e-4f;
					const float32 h = p.waveHeight * sinf(d / w - p.wavePhase);
					if (ax == 0)
						v.x += h;
					else if (ax == 1)
						v.y += h;
					else
						v.z += h;
				}
				m.verts[i].pos = c + v;
			}
			m.RecomputeNormals();
		}

		// OMBRAGE PAR ANGLE (« Auto Smooth ») : une face est LISSE si toutes ses
		// aretes partagees font un angle diedre inferieur au seuil. Au-dela, l'arete
		// doit rester franche — c'est ce qui distingue un cylindre (cotes lisses,
		// couvercles francs) d'une capsule.
		static void NkEmModAutoSmooth(NkEditMesh &m, const NkMeshModifier &p) {
			const float32 cosLim = cosf(p.autoSmoothAngle * 3.14159265f / 180.f);
			// On passe par le CYCLE RADIAL (BMesh etape 2) et non par GetUniqueEdges +
			// EdgeFaces(a, b, ...). Mesure du defaut de la premiere version : sur un
			// cube, toutes les faces ressortaient LISSES quel que soit le seuil — la
			// recherche par paire de sommets ne retrouvait pas les deux faces (sommets
			// dupliques par face), donc aucune arete n'etait jamais jugee vive et le
			// reglage n'avait aucun effet. Le cycle radial, lui, PORTE les faces.
			m.RebuildEdges();
			const uint32 fc = (uint32)m.faces.Size();
			NkVector<uint8> sharp;
			sharp.Resize(fc);
			for (uint32 f = 0; f < fc; ++f)
				sharp[f] = 0;
			NkVector<NkEmId> fs;
			for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e) {
				if (!m.edges[e].alive)
					continue;
				if (m.EdgeFaces((NkEmId)e, fs) != 2)
					continue; // bord, filaire ou non manifold : pas d angle diedre defini
				const NkEmId f0 = fs[0], f1 = fs[1];
				if (f0 >= fc || f1 >= fc)
					continue;
				if (m.faces[f0].normal.Dot(m.faces[f1].normal) < cosLim) {
					sharp[f0] = 1;
					sharp[f1] = 1;
				}
			}
			for (uint32 f = 0; f < fc; ++f)
				if (m.faces[f].alive)
					m.faces[f].smooth = sharp[f] ? (uint8)0 : (uint8)1;
			m.RecomputeNormals();
		}

		void NkMeshModifier::Apply(NkEditMesh &m) const {
			if (!enabled)
				return;
			// ── LOT DE MODIFICATEURS ────────────────────────────────────────────
			// Chacun traite le maillage ENTIER : un modificateur n'a pas de notion de
			// selection utilisateur (sauf Mask, dont c'est justement l'objet). Ceux
			// qui reutilisent une operation d'edition selectionnent donc TOUT d'abord,
			// puis restaurent — sinon le resultat dependrait de ce que l'utilisateur
			// avait clique avant d'ajouter le modificateur, ce qui serait imprevisible.
			switch (type) {
				case NkModifierType::NK_ModifierType_Triangulate: {
					NkVector<NkVertex3D> tv;
					NkVector<uint32> ti;
					NkVector<NkEmId> tf;
					m.Triangulate(tv, ti, tf);
					// minVerts : les faces plus PETITES sont laissees telles quelles.
					// Sans ce garde, « trianguler » a partir de 5 cotes decouperait
					// quand meme les quads — le reglage n'aurait aucun effet.
					if (triangulateMinVerts > 3) {
						NkVector<NkVertex3D> pv;
						NkVector<uint32> fs, fv;
						// IDENTITE : trianguler DECOUPE une face, ca n'en cree pas de neuve. Les
						// triangles d'un eventail sortent tous du MEME n-gon et en heritent.
						NkVector<NkEditMesh::FaceAttrib> fa;
						m.ToPolygons(pv, fs, fv, &fa);
						const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
						NkVector<uint32> nfs, nfv;
						NkVector<NkEditMesh::FaceAttrib> nfa;
						nfs.PushBack(0);
						for (uint32 f = 0; f < fc; ++f) {
							const uint32 s0 = fs[f], s1 = fs[f + 1], n = s1 - s0;
							const NkEditMesh::FaceAttrib at =
								(f < (uint32)fa.Size()) ? fa[f] : NkEditMesh::FaceAttrib{};
							if ((int32)n < triangulateMinVerts) {
								for (uint32 k = s0; k < s1; ++k)
									nfv.PushBack(fv[k]);
								nfs.PushBack((uint32)nfv.Size());
								nfa.PushBack(at);
								continue;
							}
							for (uint32 k = 1; k + 1 < n; ++k) { // eventail
								nfv.PushBack(fv[s0]);
								nfv.PushBack(fv[s0 + k]);
								nfv.PushBack(fv[s0 + k + 1]);
								nfs.PushBack((uint32)nfv.Size());
								nfa.PushBack(at);
							}
						}
						if (nfs.Size() > 1) {
							const uint32 nfc = (uint32)nfs.Size() - 1u;
							m.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), nfc, nfv.Data(),
												(nfa.Size() == nfc) ? nfa.Data() : nullptr);
						}
					} else if (!tv.Empty() && !ti.Empty()) {
						// IDENTITE, par une parente qui existait DEJA : `tf` donne le n-gon
						// d'origine de chaque triangle - elle sert au picking. Il n'y avait
						// qu'a la lire. Sans ca, ce chemin repeignait tout en slot 0.
						NkVector<uint16> tm;
						const uint32 triN = (uint32)ti.Size() / 3u;
						tm.Resize(triN);
						for (uint32 t = 0; t < triN; ++t) {
							const NkEmId sf = (t < (uint32)tf.Size()) ? tf[t] : NK_EM_INVALID;
							tm[t] =
								(sf != NK_EM_INVALID && sf < (NkEmId)m.faces.Size()) ? m.faces[sf].material : (uint16)0;
						}
						m.BuildFromIndexed(tv.Data(), (uint32)tv.Size(), ti.Data(), (uint32)ti.Size(), false,
										   tm.Data());
					}
					m.RebuildEdges();
					return;
				}
				case NkModifierType::NK_ModifierType_Weld: {
					const NkVector<uint8> keep = NkEmSaveSel(m);
					m.SelectAll();
					NkMergeParams mp;
					mp.mode = NkMergeParams::NK_Mode_By_Distance;
					mp.distance = (weldDistance > 0.f) ? weldDistance : 1e-4f;
					m.MergeSelectedVerts(mp);
					NkEmRestoreSel(m, keep);
					m.RebuildEdges();
					return;
				}
				case NkModifierType::NK_ModifierType_Bevel: {
					const NkVector<uint8> keep = NkEmSaveSel(m);
					m.SelectAll();
					NkBevelParams bp;
					bp.offset = bevelWidth;
					bp.segments = (bevelSegments < 1) ? 1 : bevelSegments;
					m.BevelSelected(bp);
					NkEmRestoreSel(m, keep);
					m.RebuildEdges();
					return;
				}
				case NkModifierType::NK_ModifierType_Edge_Split: {
					const NkVector<uint8> keep = NkEmSaveSel(m);
					m.SelectAll();
					NkEdgeSplitParams ep;
					m.SplitSelectedEdges(ep);
					NkEmRestoreSel(m, keep);
					m.RebuildEdges();
					return;
				}
				case NkModifierType::NK_ModifierType_Decimate: {
					const NkVector<uint8> keep = NkEmSaveSel(m);
					m.SelectAll();
					NkDissolveParams dp;
					m.DissolveSelected(dp);
					NkEmRestoreSel(m, keep);
					m.RebuildEdges();
					return;
				}
				case NkModifierType::NK_ModifierType_Screw: {
					const NkVector<uint8> keep = NkEmSaveSel(m);
					m.SelectAll();
					NkSpinParams sp;
					sp.steps = (screwSteps < 2) ? 2 : screwSteps;
					sp.angle = screwAngle * 3.14159265f / 180.f;
					sp.duplicate = true;
					sp.axis = (screwAxis == 0)	 ? NkVec3f{1.f, 0.f, 0.f}
							  : (screwAxis == 2) ? NkVec3f{0.f, 0.f, 1.f}
												 : NkVec3f{0.f, 1.f, 0.f};
					sp.center = {0.f, 0.f, 0.f};
					m.SpinSelected(sp, NkMat4f::Identity());
					NkEmRestoreSel(m, keep);
					m.RebuildEdges();
					return;
				}
				case NkModifierType::NK_ModifierType_Solidify:
					NkEmModSolidify(m, *this);
					return;
				case NkModifierType::NK_ModifierType_Build:
					NkEmModFaceSubset(m, *this, true);
					return;
				case NkModifierType::NK_ModifierType_Mask:
					NkEmModFaceSubset(m, *this, false);
					return;
				case NkModifierType::NK_ModifierType_Cast:
				case NkModifierType::NK_ModifierType_Simple_Deform:
				case NkModifierType::NK_ModifierType_Smooth:
				case NkModifierType::NK_ModifierType_Wave:
					NkEmModDeform(m, *this);
					return;
				case NkModifierType::NK_ModifierType_Smooth_By_Angle:
					NkEmModAutoSmooth(m, *this);
					return;
				default:
					break;
			}
			if (type == NkModifierType::NK_ModifierType_Subsurf) {
				const int32 lv = (subsurfLevels < 1) ? 1 : subsurfLevels;
				if (!subsurfSimple) {
					// CATMULL-CLARK : le vrai lissage. C'etait la lacune — le
					// modificateur appelait SubdivideSelectedFaces, une subdivision
					// LINEAIRE : elle densifie le maillage sans DEPLACER un seul sommet,
					// donc un cube subdivise restait un cube. Ce n'est pas le
					// modificateur « Subdivision Surface » de Blender, c'est son mode
					// « Simple » — desormais accessible par subsurfSimple.
					m.SubdivideCatmullClark(lv);
					return;
				}
				for (uint32 i = 0; i < m.VertCount(); ++i)
					m.verts[i].sel = 0; // aucune sél. -> TOUT
				NkSubdivideParams p;
				p.cuts = lv;
				m.SubdivideSelectedFaces(p);
				return;
			}
			// Mirror & Array travaillent en représentation polygones (CSR).
			NkVector<NkVertex3D> base;
			NkVector<uint32> fs, fv;
			// ATTRIBUTS PAR FACE : Mirror et Array COPIENT des faces, ils n'en creent
			// aucune. L'heritage est donc l'IDENTITE : chaque copie garde le materiau
			// et l'ombrage de son originale. Sans ce `&fa`, appliquer un modificateur
			// repeignait TOUT le maillage en slot 0, en silence, jusqu'au rendu.
			NkVector<NkEditMesh::FaceAttrib> fa;
			m.ToPolygons(base, fs, fv, &fa);
			const uint32 baseVC = (uint32)base.Size();
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			if (baseVC == 0 || fc == 0)
				return;

			if (type == NkModifierType::NK_ModifierType_Mirror) {
				NkVector<NkVertex3D> pv = base; // sortie sommets (base + miroir)
				NkVector<int32> mir;
				mir.Resize(baseVC);
				for (uint32 i = 0; i < baseVC; i++) {
					const float32 co = (mirrorAxis == 0)   ? base[i].pos.x
									   : (mirrorAxis == 1) ? base[i].pos.y
														   : base[i].pos.z;
					const float32 aco = (co < 0.f) ? -co : co;
					if (mirrorMerge && aco <= mirrorMergeDist) {
						mir[i] = (int32)i;
					} // sur le plan -> soudé
					else {
						NkVertex3D v = base[i];
						if (mirrorAxis == 0) {
							v.pos.x = -v.pos.x;
							v.normal.x = -v.normal.x;
						} else if (mirrorAxis == 1) {
							v.pos.y = -v.pos.y;
							v.normal.y = -v.normal.y;
						} else {
							v.pos.z = -v.pos.z;
							v.normal.z = -v.normal.z;
						}
						mir[i] = (int32)pv.Size();
						pv.PushBack(v);
					}
				}
				NkVector<uint32> nfs, nfv;
				NkVector<NkEditMesh::FaceAttrib> nfa;
				nfs.PushBack(0);
				auto attrDe = [&](uint32 f) -> NkEditMesh::FaceAttrib {
					return (f < (uint32)fa.Size()) ? fa[f] : NkEditMesh::FaceAttrib{};
				};
				for (uint32 f = 0; f < fc; f++) {
					for (uint32 k = fs[f]; k < fs[f + 1]; k++)
						nfv.PushBack(fv[k]);
					nfs.PushBack((uint32)nfv.Size());
					nfa.PushBack(attrDe(f));
				}
				for (uint32 f = 0; f < fc; f++) {
					const uint32 s = fs[f], e = fs[f + 1]; // faces miroir : winding inversé
					for (uint32 k = e; k > s; --k)
						nfv.PushBack((uint32)mir[fv[k - 1]]);
					nfs.PushBack((uint32)nfv.Size());
					// La face miroir est la MEME face, retournee : meme materiau.
					nfa.PushBack(attrDe(f));
				}
				{
					const uint32 nfc = (uint32)nfs.Size() - 1u;
					m.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), nfc, nfv.Data(),
										(nfa.Size() == nfc) ? nfa.Data() : nullptr);
				}
				return;
			}

			// Array
			int32 cnt = (arrayCount < 1) ? 1 : arrayCount;
			if (cnt < 2)
				return;
			NkVector<NkVertex3D> pv = base;
			NkVector<uint32> nfs, nfv;
			NkVector<NkEditMesh::FaceAttrib> nfa;
			nfs.PushBack(0);
			auto attrDe = [&](uint32 f) -> NkEditMesh::FaceAttrib {
				return (f < (uint32)fa.Size()) ? fa[f] : NkEditMesh::FaceAttrib{};
			};
			for (uint32 f = 0; f < fc; f++) {
				for (uint32 k = fs[f]; k < fs[f + 1]; k++)
					nfv.PushBack(fv[k]);
				nfs.PushBack((uint32)nfv.Size());
				nfa.PushBack(attrDe(f));
			}
			for (int32 c = 1; c < cnt; c++) {
				const uint32 voff = (uint32)pv.Size();
				for (uint32 i = 0; i < baseVC; i++) {
					NkVertex3D v = base[i];
					v.pos = v.pos + arrayOffset * (float32)c;
					pv.PushBack(v);
				}
				for (uint32 f = 0; f < fc; f++) {
					for (uint32 k = fs[f]; k < fs[f + 1]; k++)
						nfv.PushBack(fv[k] + voff);
					nfs.PushBack((uint32)nfv.Size());
					// Chaque exemplaire est une COPIE : meme materiau que son originale.
					nfa.PushBack(attrDe(f));
				}
			}
			{
				const uint32 nfc = (uint32)nfs.Size() - 1u;
				m.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), nfc, nfv.Data(),
									(nfa.Size() == nfc) ? nfa.Data() : nullptr);
			}
		}

		// ── TABLES DE PARAMETRES ────────────────────────────────────────────────
		// Les noms sont des CLES : ne jamais les renommer une fois publies, une courbe
		// d'animation ou un fichier enregistre les designerait encore.
		static const NkModParam kParamsMirror[] = {
			{"mirror_axis", "Axe", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, mirrorAxis), 0.f, 2.f},
			{"mirror_merge", "Souder au plan", NkModParamType::NK_ModParamType_Bool,
			 offsetof(NkMeshModifier, mirrorMerge), 0.f, 1.f},
			{"mirror_merge_dist", "Distance de soudure", NkModParamType::NK_ModParamType_Float,
			 offsetof(NkMeshModifier, mirrorMergeDist), 0.f, 1.f},
		};
		static const NkModParam kParamsArray[] = {
			{"array_count", "Nombre", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, arrayCount), 1.f,
			 256.f},
			{"array_offset", "Decalage", NkModParamType::NK_ModParamType_Vec3, offsetof(NkMeshModifier, arrayOffset),
			 0.f, 0.f},
		};
		static const NkModParam kParamsSubsurf[] = {
			{"subsurf_levels", "Niveaux", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, subsurfLevels),
			 0.f, 6.f},
			{"subsurf_simple", "Simple (lineaire)", NkModParamType::NK_ModParamType_Bool,
			 offsetof(NkMeshModifier, subsurfSimple), 0.f, 1.f},
		};

		static const NkModParam kParamsSolidify[] = {
			{"solidify_thickness", "Epaisseur", NkModParamType::NK_ModParamType_Float,
			 offsetof(NkMeshModifier, solidifyThickness), 0.f, 2.f},
			{"solidify_offset", "Decalage", NkModParamType::NK_ModParamType_Float,
			 offsetof(NkMeshModifier, solidifyOffset), -1.f, 1.f},
			{"solidify_rim", "Fermer le bord", NkModParamType::NK_ModParamType_Bool,
			 offsetof(NkMeshModifier, solidifyRim), 0.f, 1.f},
		};
		static const NkModParam kParamsTriangulate[] = {
			{"triangulate_min_verts", "Cotes minimum", NkModParamType::NK_ModParamType_Int,
			 offsetof(NkMeshModifier, triangulateMinVerts), 3.f, 16.f},
		};
		static const NkModParam kParamsWeld[] = {
			{"weld_distance", "Distance", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, weldDistance),
			 0.f, 1.f},
		};
		static const NkModParam kParamsBevel[] = {
			{"bevel_width", "Largeur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, bevelWidth), 0.f,
			 1.f},
			{"bevel_segments", "Segments", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, bevelSegments),
			 1.f, 12.f},
		};
		static const NkModParam kParamsScrew[] = {
			{"screw_steps", "Pas", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, screwSteps), 2.f,
			 128.f},
			{"screw_angle", "Angle", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, screwAngle),
			 -720.f, 720.f},
			{"screw_height", "Hauteur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, screwHeight),
			 -10.f, 10.f},
			{"screw_axis", "Axe", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, screwAxis), 0.f, 2.f},
		};
		static const NkModParam kParamsEdgeSplit[] = {
			{"edge_split_angle", "Angle", NkModParamType::NK_ModParamType_Float,
			 offsetof(NkMeshModifier, edgeSplitAngle), 0.f, 180.f},
		};
		static const NkModParam kParamsDecimate[] = {
			{"decimate_angle", "Angle planaire", NkModParamType::NK_ModParamType_Float,
			 offsetof(NkMeshModifier, decimateAngle), 0.f, 90.f},
		};
		static const NkModParam kParamsBuild[] = {
			{"build_ratio", "Proportion", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, buildRatio),
			 0.f, 1.f},
		};
		static const NkModParam kParamsMask[] = {
			{"mask_invert", "Inverser", NkModParamType::NK_ModParamType_Bool, offsetof(NkMeshModifier, maskInvert), 0.f,
			 1.f},
		};
		static const NkModParam kParamsCast[] = {
			{"cast_type", "Forme", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, castType), 0.f, 2.f},
			{"cast_factor", "Facteur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, castFactor),
			 -2.f, 2.f},
			{"cast_radius", "Rayon", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, castRadius), 0.f,
			 10.f},
		};
		static const NkModParam kParamsSimpleDeform[] = {
			{"deform_mode", "Mode", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, deformMode), 0.f,
			 3.f},
			{"deform_angle", "Angle", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, deformAngle),
			 -360.f, 360.f},
			{"deform_factor", "Facteur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, deformFactor),
			 -2.f, 2.f},
			{"deform_axis", "Axe", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, deformAxis), 0.f, 2.f},
		};
		static const NkModParam kParamsSmooth[] = {
			{"smooth_factor", "Facteur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, smoothFactor),
			 0.f, 1.f},
			{"smooth_repeat", "Repetitions", NkModParamType::NK_ModParamType_Int,
			 offsetof(NkMeshModifier, smoothRepeat), 1.f, 20.f},
		};
		static const NkModParam kParamsWave[] = {
			{"wave_height", "Hauteur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, waveHeight),
			 -2.f, 2.f},
			{"wave_width", "Largeur", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, waveWidth), 0.01f,
			 10.f},
			{"wave_phase", "Phase", NkModParamType::NK_ModParamType_Float, offsetof(NkMeshModifier, wavePhase), -100.f,
			 100.f},
			{"wave_axis", "Axe", NkModParamType::NK_ModParamType_Int, offsetof(NkMeshModifier, waveAxis), 0.f, 2.f},
		};
		static const NkModParam kParamsAutoSmooth[] = {
			{"auto_smooth_angle", "Angle", NkModParamType::NK_ModParamType_Float,
			 offsetof(NkMeshModifier, autoSmoothAngle), 0.f, 180.f},
		};

		const char *NkModifierTypeName(NkModifierType t) {
			switch (t) {
				case NkModifierType::NK_ModifierType_Mirror:
					return "Miroir";
				case NkModifierType::NK_ModifierType_Array:
					return "Tableau";
				case NkModifierType::NK_ModifierType_Subsurf:
					return "Subdivision de surface";
				case NkModifierType::NK_ModifierType_Solidify:
					return "Solidifier";
				case NkModifierType::NK_ModifierType_Triangulate:
					return "Trianguler";
				case NkModifierType::NK_ModifierType_Weld:
					return "Souder";
				case NkModifierType::NK_ModifierType_Bevel:
					return "Chanfrein";
				case NkModifierType::NK_ModifierType_Screw:
					return "Vis (revolution)";
				case NkModifierType::NK_ModifierType_Edge_Split:
					return "Separer les aretes";
				case NkModifierType::NK_ModifierType_Decimate:
					return "Simplifier";
				case NkModifierType::NK_ModifierType_Build:
					return "Construction";
				case NkModifierType::NK_ModifierType_Mask:
					return "Masque";
				case NkModifierType::NK_ModifierType_Cast:
					return "Projeter";
				case NkModifierType::NK_ModifierType_Simple_Deform:
					return "Deformation simple";
				case NkModifierType::NK_ModifierType_Smooth:
					return "Lisser";
				case NkModifierType::NK_ModifierType_Wave:
					return "Onde";
				case NkModifierType::NK_ModifierType_Smooth_By_Angle:
					return "Ombrage par angle";
			}
			return "?";
		}

		const NkModParam *NkModifierParams(NkModifierType t, uint32 &count) {
			switch (t) {
				case NkModifierType::NK_ModifierType_Mirror:
					count = (uint32)(sizeof(kParamsMirror) / sizeof(kParamsMirror[0]));
					return kParamsMirror;
				case NkModifierType::NK_ModifierType_Array:
					count = (uint32)(sizeof(kParamsArray) / sizeof(kParamsArray[0]));
					return kParamsArray;
				case NkModifierType::NK_ModifierType_Subsurf:
					count = (uint32)(sizeof(kParamsSubsurf) / sizeof(kParamsSubsurf[0]));
					return kParamsSubsurf;
#define NK_MOD_TABLE(T, A)                                                                                             \
	case NkModifierType::T:                                                                                            \
		count = (uint32)(sizeof(A) / sizeof(A[0]));                                                                    \
		return A
					NK_MOD_TABLE(NK_ModifierType_Solidify, kParamsSolidify);
					NK_MOD_TABLE(NK_ModifierType_Triangulate, kParamsTriangulate);
					NK_MOD_TABLE(NK_ModifierType_Weld, kParamsWeld);
					NK_MOD_TABLE(NK_ModifierType_Bevel, kParamsBevel);
					NK_MOD_TABLE(NK_ModifierType_Screw, kParamsScrew);
					NK_MOD_TABLE(NK_ModifierType_Edge_Split, kParamsEdgeSplit);
					NK_MOD_TABLE(NK_ModifierType_Decimate, kParamsDecimate);
					NK_MOD_TABLE(NK_ModifierType_Build, kParamsBuild);
					NK_MOD_TABLE(NK_ModifierType_Mask, kParamsMask);
					NK_MOD_TABLE(NK_ModifierType_Cast, kParamsCast);
					NK_MOD_TABLE(NK_ModifierType_Simple_Deform, kParamsSimpleDeform);
					NK_MOD_TABLE(NK_ModifierType_Smooth, kParamsSmooth);
					NK_MOD_TABLE(NK_ModifierType_Wave, kParamsWave);
					NK_MOD_TABLE(NK_ModifierType_Smooth_By_Angle, kParamsAutoSmooth);
#undef NK_MOD_TABLE
			}
			count = 0;
			return nullptr;
		}

		uint32 NkMeshModifier::ParamCount() const {
			uint32 n = 0;
			NkModifierParams(type, n);
			return n;
		}

		const NkModParam *NkMeshModifier::ParamAt(uint32 i) const {
			uint32 n = 0;
			const NkModParam *p = NkModifierParams(type, n);
			return (p && i < n) ? &p[i] : nullptr;
		}

		static bool NkEmStrEq(const char *a, const char *b) {
			if (!a || !b)
				return false;
			while (*a && *b) {
				if (*a != *b)
					return false;
				++a;
				++b;
			}
			return *a == *b;
		}

		const NkModParam *NkMeshModifier::FindParam(const char *name) const {
			uint32 n = 0;
			const NkModParam *p = NkModifierParams(type, n);
			for (uint32 i = 0; i < n; ++i)
				if (NkEmStrEq(p[i].name, name))
					return &p[i];
			return nullptr;
		}

		bool NkMeshModifier::GetParam(const char *name, float32 &out) const {
			const NkModParam *p = FindParam(name);
			if (!p || p->type == NkModParamType::NK_ModParamType_Vec3)
				return false;
			const uint8 *base = (const uint8 *)this + p->offset;
			switch (p->type) {
				case NkModParamType::NK_ModParamType_Bool:
					out = (*(const bool *)base) ? 1.f : 0.f;
					return true;
				case NkModParamType::NK_ModParamType_Int:
					out = (float32)(*(const int32 *)base);
					return true;
				default:
					out = *(const float32 *)base;
					return true;
			}
		}

		bool NkMeshModifier::SetParam(const char *name, float32 v) {
			const NkModParam *p = FindParam(name);
			if (!p || p->type == NkModParamType::NK_ModParamType_Vec3)
				return false;
			// Ecretage sur les bornes PUBLIEES : une courbe d'animation depasse
			// facilement (interpolation, rebond), et un arrayCount negatif ou un niveau
			// de subdivision a 30 ne sont pas des reglages, ce sont des plantages.
			if (p->maxV > p->minV) {
				if (v < p->minV)
					v = p->minV;
				if (v > p->maxV)
					v = p->maxV;
			}
			uint8 *base = (uint8 *)this + p->offset;
			switch (p->type) {
				case NkModParamType::NK_ModParamType_Bool:
					*(bool *)base = (v >= 0.5f);
					return true;
				// Arrondi au plus proche et non troncature : une courbe qui passe par
				// 2,999 vise 3, pas 2.
				case NkModParamType::NK_ModParamType_Int:
					*(int32 *)base = (int32)(v < 0.f ? v - 0.5f : v + 0.5f);
					return true;
				default:
					*(float32 *)base = v;
					return true;
			}
		}

		bool NkMeshModifier::GetParamVec3(const char *name, NkVec3f &out) const {
			const NkModParam *p = FindParam(name);
			if (!p || p->type != NkModParamType::NK_ModParamType_Vec3)
				return false;
			out = *(const NkVec3f *)((const uint8 *)this + p->offset);
			return true;
		}

		bool NkMeshModifier::SetParamVec3(const char *name, const NkVec3f &v) {
			const NkModParam *p = FindParam(name);
			if (!p || p->type != NkModParamType::NK_ModParamType_Vec3)
				return false;
			*(NkVec3f *)((uint8 *)this + p->offset) = v;
			return true;
		}

		// ── GESTION DE LA PILE ──────────────────────────────────────────────────
		bool NkModifierStack::Remove(uint32 index) {
			if (index >= (uint32)modifiers.Size())
				return false;
			for (uint32 i = index; i + 1 < (uint32)modifiers.Size(); ++i)
				modifiers[i] = modifiers[i + 1];
			modifiers.Resize((uint32)modifiers.Size() - 1);
			return true;
		}

		bool NkModifierStack::MoveUp(uint32 index) {
			if (index == 0 || index >= (uint32)modifiers.Size())
				return false;
			const NkMeshModifier t = modifiers[index - 1];
			modifiers[index - 1] = modifiers[index];
			modifiers[index] = t;
			return true;
		}

		bool NkModifierStack::MoveDown(uint32 index) {
			if (index + 1 >= (uint32)modifiers.Size())
				return false;
			return MoveUp(index + 1);
		}

		bool NkModifierStack::SetEnabled(uint32 index, bool on) {
			if (index >= (uint32)modifiers.Size())
				return false;
			modifiers[index].enabled = on;
			return true;
		}

		bool NkModifierStack::Duplicate(uint32 index) {
			if (index >= (uint32)modifiers.Size())
				return false;
			NkMeshModifier c = modifiers[index];
			c.id = mNextId++; // identifiant NEUF : animable independamment de l'original
			modifiers.PushBack(c);
			// Inseree JUSTE APRES l'original, comme Blender : la pile est un ordre
			// d'evaluation, une copie ajoutee a la fin n'aurait pas le meme effet.
			for (uint32 i = (uint32)modifiers.Size() - 1; i > index + 1; --i) {
				const NkMeshModifier t = modifiers[i - 1];
				modifiers[i - 1] = modifiers[i];
				modifiers[i] = t;
			}
			return true;
		}

		int32 NkModifierStack::IndexOfId(uint32 id) const {
			for (uint32 i = 0; i < (uint32)modifiers.Size(); ++i)
				if (modifiers[i].id == id)
					return (int32)i;
			return -1;
		}

		NkMeshModifier *NkModifierStack::FindById(uint32 id) {
			const int32 i = IndexOfId(id);
			return (i >= 0) ? &modifiers[(uint32)i] : nullptr;
		}

		const NkMeshModifier *NkModifierStack::FindById(uint32 id) const {
			const int32 i = IndexOfId(id);
			return (i >= 0) ? &modifiers[(uint32)i] : nullptr;
		}

		bool NkModifierStack::ApplyToBase(uint32 index, NkEditMesh &base, bool *outWarnNotFirst) {
			if (index >= (uint32)modifiers.Size())
				return false;
			if (outWarnNotFirst)
				*outWarnNotFirst = (index != 0);
			// On applique meme s'il est desactive ? NON : un modificateur eteint ne
			// participe pas au resultat affiche, le cuire produirait une geometrie que
			// l'utilisateur n'a jamais vue. On le retire simplement, comme Blender.
			if (modifiers[index].enabled)
				modifiers[index].Apply(base);
			return Remove(index);
		}

		void NkModifierStack::Evaluate(const NkEditMesh &base, NkEditMesh &out) const {
			out = base;
			for (uint32 i = 0; i < (uint32)modifiers.Size(); ++i)
				if (modifiers[i].enabled)
					modifiers[i].Apply(out);
		}

		bool NkMeshEditRecorder::Deserialize(const uint8 *data, uint32 size) {
			mCommands.Clear();
			NkEmR r(data, size);
			if (r.U32() != NK_EMREC_MAGIC)
				return false;
			const uint32 ver = r.U32(); // 1 = sans loopcut.cuts, 2 = avec
			mVersion = ver;				// RETENUE : un lecteur doit pouvoir DIRE ce qu'il a lu
			const uint32 count = r.U32();
			for (uint32 i = 0; i < count && r.ok; ++i) {
				NkMeshEditCommand c;
				c.op = (NkMeshEditOp)r.U8();
				const uint32 sc = r.U32();
				for (uint32 k = 0; k < sc && r.ok; ++k)
					c.selection.PushBack(r.U32());
				c.extrude.individual = (r.U8() != 0);
				c.extrude.offset = r.F32();
				c.merge.mode = r.I32();
				c.subdiv.cuts = r.I32();
				{
					float32 x = r.F32(), y = r.F32(), z = r.F32();
					c.planePoint = {x, y, z};
				}
				{
					float32 x = r.F32(), y = r.F32(), z = r.F32();
					c.planeNormal = {x, y, z};
				}
				for (int32 col = 0; col < 4; ++col)
					for (int32 row = 0; row < 4; ++row)
						c.bisectXform[col][row] = r.F32();
				const uint32 mc = r.U32();
				for (uint32 k = 0; k < mc && r.ok; ++k) {
					float32 x = r.F32(), y = r.F32(), z = r.F32();
					NkVec3f d = {x, y, z};
					c.moveDeltas.PushBack(d);
				}
				if (ver >= 2u)
					c.loopcut.cuts = r.I32();
				if (ver >= 3u) {
					c.bevel.offset = r.F32();
					c.bevel.segments = r.I32();
					c.bevel.vertexOnly = (r.U8() != 0);
				}
				if (ver >= 4u) {
					c.inset.thickness = r.F32();
					c.inset.depth = r.F32();
					c.inset.individual = (r.U8() != 0);
				}
				if (ver >= 5u)
					c.esplit.gap = r.F32();
				if (ver >= 6u) {
					float32 cx = r.F32(), cy = r.F32(), cz = r.F32();
					c.spin.center = {cx, cy, cz};
					float32 axx = r.F32(), axy = r.F32(), axz = r.F32();
					c.spin.axis = {axx, axy, axz};
					c.spin.angle = r.F32();
					c.spin.steps = r.I32();
					c.spin.duplicate = (r.U8() != 0);
					for (int32 col = 0; col < 4; ++col)
						for (int32 row = 0; row < 4; ++row)
							c.spinXform[col][row] = r.F32();
				}
				if (ver >= 7u)
					c.dissolve.mode = r.I32();
				if (ver >= 8u) {
					float32 sx = r.F32(), sy = r.F32(), sz = r.F32();
					c.tosphere.center = {sx, sy, sz};
					c.tosphere.factor = r.F32();
					c.tosphere.individual = (r.U8() != 0);
					c.shrinkfatten.offset = r.F32();
				}
				if (ver >= 9u)
					c.loopcut.slide = r.F32();
				if (ver >= 10u) {
					const uint32 fc = r.U32();
					for (uint32 k = 0; k < fc && r.ok; ++k)
						c.faceSel.PushBack(r.U8());
				}
				// v11 : LE COUP DE BROSSE. Meme regle que les dix paliers precedents :
				// on ne lit que si le fichier l'annonce. Un fichier v10 laisse la
				// commande avec ses valeurs par defaut et AUCUN point de trait -- donc
				// `Apply` rend false sur une op Sculpt vide, au lieu de sculpter avec
				// des parametres inventes.
				if (ver >= 11) {
					c.sculpt.radius = r.F32();
					c.sculpt.strength = r.F32();
					c.sculpt.hardness = r.F32();
					c.sculpt.dir = r.F32();
					c.sculpt.falloff = r.U8();
					c.sculpt.primitive = r.U8();
					for (uint32 k = 0; k < 48; ++k)
						c.sculpt.brushName[k] = (char)r.U8();
					c.sculpt.brushName[47] = 0; // le nom relu reste TOUJOURS termine
					const uint32 pc = r.U32();
					for (uint32 k = 0; k < pc && r.ok; ++k) {
						const float32 x = r.F32(), y = r.F32(), z = r.F32();
						c.sculptPoints.PushBack(NkVec3f{x, y, z});
					}
					const uint32 nc = r.U32();
					for (uint32 k = 0; k < nc && r.ok; ++k) {
						const float32 x = r.F32(), y = r.F32(), z = r.F32();
						c.sculptNormals.PushBack(NkVec3f{x, y, z});
					}
				}
				// v12 : LE MASQUE EN BLOC. Un fichier v11 laisse `maskAll` a ses
				// valeurs par defaut ; comme aucune de ses commandes ne porte l'op
				// MaskAll, ces valeurs ne sont jamais lues.
				if (ver >= 12) {
					c.maskAll.mode = r.U8();
					c.maskAll.weights = r.F32();
				}
				if (ver >= 13) {
					c.sculptXform.translate.x = r.F32();
					c.sculptXform.translate.y = r.F32();
					c.sculptXform.translate.z = r.F32();
					c.sculptXform.rotDeg.x = r.F32();
					c.sculptXform.rotDeg.y = r.F32();
					c.sculptXform.rotDeg.z = r.F32();
					c.sculptXform.scale.x = r.F32();
					c.sculptXform.scale.y = r.F32();
					c.sculptXform.scale.z = r.F32();
					c.sculptXform.pivot.x = r.F32();
					c.sculptXform.pivot.y = r.F32();
					c.sculptXform.pivot.z = r.F32();
					c.sculptXform.symX = r.U8();
					c.sculptXform.symY = r.U8();
					c.sculptXform.symZ = r.U8();
				}
				if (ver >= 14) {
					for (int32 col = 0; col < 4; ++col)
						for (int32 row = 0; row < 4; ++row)
							c.sculptXform.matrix[col][row] = r.F32();
					c.sculptXform.hasMatrix = r.U8();
				}
				if (ver >= 15) {
					c.sculpt.symX = r.U8();
					c.sculpt.symY = r.U8();
					c.sculpt.symZ = r.U8();
				}
				if (ver >= 16) {
					c.isoles.neighbors = r.I32();
					c.isoles.standardDeviations = r.F32();
					c.isoles.passes = r.I32();
					c.isoles.ilotRelatif = r.F32();
					c.smoothing.sigmaNormals = r.F32();
					c.smoothing.spatialRadius = r.F32();
					c.smoothing.normalIterations = r.I32();
					c.smoothing.vertexIterations = r.I32();
					c.projMLS.relativeRadius = r.F32();
					c.projMLS.order = r.I32();
				}
				// ⚠️ ver < 10 : `faceSel` RESTE VIDE, et ce n'est pas un oubli. Une
				//    session d'hier n'a jamais porte d'intention de face : lui en
				//    fabriquer une serait inventer une donnee qu'elle n'a pas. Elle se
				//    rejoue donc avec sa semantique d'origine -- la deduction depuis
				//    les sommets -- et `NkMeshEditRecorder::Version()` permet de LE
				//    DIRE a qui l'affiche, au lieu de le laisser croire.
				if (r.ok)
					mCommands.PushBack(c);
			}
			return r.ok;
		}
	} // namespace renderer
} // namespace nkentseu
