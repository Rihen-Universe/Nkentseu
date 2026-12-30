/**
 * @file NkEditMeshBevel.cpp
 * @brief NkEditMesh : chanfrein et incrustation des faces.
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

		// =====================================================================
		// OUTILS COMMUNS AUX OPÉRATIONS « TOPOLOGIE SOUDÉE » (bevel, inset, split, spin)
		// ---------------------------------------------------------------------
		// Ces opérations ont besoin d'une VRAIE adjacence : savoir quelles faces bordent
		// une arête, tourner autour d'un sommet. Or les primitives/imports dupliquent les
		// coins PAR FACE (cube = 24 sommets pour 8 positions) : dans l'espace des INDICES
		// bruts, deux faces voisines ne partagent aucun sommet. On travaille donc sur une
		// copie SOUDÉE (un sommet par position, cf. BuildVertexMerge) — exactement le
		// modèle Blender : maillage soudé, attributs portés par les coins.
		// =====================================================================
		NkVec3f EM_Norm(const NkVec3f &v) {
			const float32 l = v.Len();
			return (l > 1e-8f) ? v * (1.f / l) : NkVec3f{0.f, 0.f, 0.f};
		}

		// Diagonale de la boîte englobante = ÉCHELLE du maillage (offsets AUTO).
		float32 EM_BBoxDiag(const NkVector<NkVertex3D> &pv) {
			if (pv.Empty())
				return 0.f;
			NkVec3f mn = pv[0].pos, mx = pv[0].pos;
			for (uint32 i = 1; i < (uint32)pv.Size(); ++i) {
				const NkVec3f q = pv[i].pos;
				mn.x = (q.x < mn.x) ? q.x : mn.x;
				mn.y = (q.y < mn.y) ? q.y : mn.y;
				mn.z = (q.z < mn.z) ? q.z : mn.z;
				mx.x = (q.x > mx.x) ? q.x : mx.x;
				mx.y = (q.y > mx.y) ? q.y : mx.y;
				mx.z = (q.z > mx.z) ? q.z : mx.z;
			}
			return (mx - mn).Len();
		}

		// Polygones SOUDÉS : un sommet par position (représentant du groupe coïncident).
		// vsel = sélection soudée (OU logique du groupe) ; wmap[i] = indice soudé de i.
		// `ofm`, quand il est fourni, recoit l'index de materiau de chaque face
		// EMISE -- donc apres le saut des faces effondrees par la soudure. C'est
		// pour ca qu'il est rempli au meme endroit que `fs`, et pas dans une boucle
		// separee : les deux tableaux doivent sauter les memes faces.
		void EM_ToWeldedPolygons(const NkEditMesh &m, NkVector<NkVertex3D> &pv, NkVector<uint32> &fs,
										NkVector<uint32> &fv, NkVector<uint8> &vsel, NkVector<uint32> &wmap,
										NkVector<NkEditMesh::FaceAttrib> *ofm) {
			NkVector<NkVertex3D> rv;
			NkVector<uint32> rfs, rfv;
			NkVector<NkEditMesh::FaceAttrib> rfm;
			m.ToPolygons(rv, rfs, rfv, ofm ? &rfm : nullptr);
			if (ofm)
				ofm->Clear();
			NkVector<uint32> canon;
			m.BuildVertexMerge(canon);
			const uint32 n = (uint32)rv.Size();
			NkVector<int32> newIdx;
			newIdx.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				newIdx[i] = -1;
			pv.Clear();
			vsel.Clear();
			wmap.Resize(n);
			for (uint32 i = 0; i < n; ++i) {
				const uint32 c = (i < (uint32)canon.Size()) ? canon[i] : i;
				if (newIdx[c] < 0) {
					newIdx[c] = (int32)pv.Size();
					pv.PushBack(rv[c]);
					vsel.PushBack(0);
				}
				wmap[i] = (uint32)newIdx[c];
				if (i < m.VertCount() && m.verts[i].sel)
					vsel[wmap[i]] = 1;
			}
			fs.Clear();
			fv.Clear();
			fs.PushBack(0);
			const uint32 fc = (rfs.Size() > 0) ? (uint32)rfs.Size() - 1 : 0;
			for (uint32 f = 0; f < fc; ++f) {
				const uint32 s = rfs[f], e = rfs[f + 1];
				const uint32 st = (uint32)fv.Size();
				const bool wire = (e - s) < 3u; // arête FIL : à préserver telle quelle
				for (uint32 k = s; k < e; ++k) {
					const uint32 w = wmap[rfv[k]];
					if ((uint32)fv.Size() > st && fv[(uint32)fv.Size() - 1] == w)
						continue; // doublon consécutif né de la soudure
					fv.PushBack(w);
				}
				while ((uint32)fv.Size() > st + 1u && fv[(uint32)fv.Size() - 1] == fv[st])
					fv.Resize((uint32)fv.Size() - 1);
				const uint32 got = (uint32)fv.Size() - st;
				if (got < 2u || (!wire && got < 3u)) {
					fv.Resize(st);
					continue;
				} // face effondrée
				fs.PushBack((uint32)fv.Size());
				if (ofm)
					ofm->PushBack(f < (uint32)rfm.Size() ? rfm[f] : NkEditMesh::FaceAttrib{});
			}
		}

		// =====================================================================
		// BEVEL / CHANFREIN (Ctrl+B · Ctrl+Shift+B) — algorithme PAR COIN
		// ---------------------------------------------------------------------
		// Idée : chaque COIN (face, sommet) est remplacé par 1 ou 2 points, selon que ses
		// deux arêtes sont chanfreinées ou non :
		//   • aucune des deux, sommet non touché      -> 1 point : le sommet lui-même ;
		//   • aucune des deux, sommet TOUCHÉ          -> 2 points, reculés le long des deux
		//                                                arêtes (c'est ce qui transforme la
		//                                                face « du bout » en n-gon) ;
		//   • une seule chanfreinée                   -> 1 point, reculé le long de l'AUTRE ;
		//   • les deux chanfreinées                   -> 1 point INTÉRIEUR à la face.
		// Les points « reculés le long d'une arête » sont MÉMORISÉS par clé (sommet, arête) :
		// les deux faces qui partagent une arête non chanfreinée obtiennent donc le MÊME
		// point -> aucune fissure. Ensuite :
		//   (a) chaque face d'origine est ré-émise avec ses coins remplacés ;
		//   (b) chaque arête chanfreinée engendre une BANDE de `segments` quads ;
		//   (c) chaque sommet touché engendre une face de RACCORD si l'anneau de points
		//       autour de lui n'est pas dégénéré (coin où >= 3 arêtes sont chanfreinées,
		//       bevel de sommet, ou bevel arrondi dont l'arc creuse le coin).
		// Le bevel de SOMMET est le MÊME code avec « aucune arête chanfreinée, sommets
		// sélectionnés touchés » : chaque face incidente gagne un point, l'anneau devient
		// la petite face de coin.
		// =====================================================================
		bool NkEditMesh::BevelSelected(const NkBevelParams &p, uint32 *outMaterialChanged) {
			if (outMaterialChanged)
				*outMaterialChanged = 0;
			NkVector<NkVertex3D> wv;
			NkVector<uint32> wfs, wfv;
			NkVector<uint8> wsel;
			NkVector<uint32> wmap;
			// Les attributs par face voyagent jusqu'au maillage soude : c'est LUI qui
			// porte l'adjacence dont les faces creees vont heriter.
			NkVector<NkEditMesh::FaceAttrib> wfa;
			EM_ToWeldedPolygons(*this, wv, wfs, wfv, wsel, wmap, &wfa);
			const uint32 wfc = (wfs.Size() > 0) ? (uint32)wfs.Size() - 1 : 0;
			if (wfc == 0)
				return false;
			NkEditMesh W;
			W.BuildFromPolygons(wv.Data(), (uint32)wv.Size(), wfs.Data(), wfc, wfv.Data(),
								(wfa.Size() == wfc) ? wfa.Data() : nullptr);
			uint32 perdus = 0;
			const uint32 NV = W.VertCount();
			for (uint32 i = 0; i < NV && i < (uint32)wsel.Size(); ++i)
				W.verts[i].sel = wsel[i];
			const uint32 HC = (uint32)W.hedges.Size();
			if (HC == 0 || NV == 0)
				return false;

			// prevOf[h] : demi-arête précédente dans la boucle de face. Le COIN « h » est
			// délimité par prevOf[h] (arête entrante) et h (arête sortante).
			NkVector<NkEmId> prevOf;
			prevOf.Resize(HC);
			for (uint32 i = 0; i < HC; ++i)
				prevOf[i] = NK_EM_INVALID;
			for (uint32 f = 0; f < (uint32)W.faces.Size(); ++f) {
				if (!W.faces[f].alive || W.faces[f].hedge == NK_EM_INVALID)
					continue;
				const NkEmId s = W.faces[f].hedge;
				NkEmId h = s;
				uint32 g = 0;
				do {
					const NkEmId nx = W.hedges[h].next;
					if (nx == NK_EM_INVALID)
						break;
					prevOf[nx] = h;
					h = nx;
				} while (h != s && ++g < 100000u);
			}

			auto dstOf = [&](NkEmId h) -> uint32 {
				const NkEmId nx = W.hedges[h].next;
				return (nx == NK_EM_INVALID) ? W.hedges[h].origin : W.hedges[nx].origin;
			};
			auto ekey = [](uint32 a, uint32 b) -> uint64 {
				const uint32 lo = (a < b) ? a : b, hi = (a < b) ? b : a;
				return ((uint64)lo << 32) | (uint64)hi;
			};

			// Arêtes CHANFREINÉES (les deux extrémités sélectionnées + un jumeau) et
			// sommets TOUCHÉS (mode sommet : simplement les sommets sélectionnés).
			NkHashMap<uint64, uint8> selE;
			NkVector<uint8> touched;
			touched.Resize(NV);
			for (uint32 i = 0; i < NV; ++i)
				touched[i] = 0;
			if (p.vertexOnly) {
				for (uint32 i = 0; i < NV; ++i)
					touched[i] = W.verts[i].sel ? (uint8)1 : (uint8)0;
			} else {
				for (uint32 h = 0; h < HC; ++h) {
					if (!W.hedges[h].alive || W.hedges[h].twin == NK_EM_INVALID)
						continue; // arête de BORD -> non chanfreinable (limite assumée)
					const uint32 a = W.hedges[h].origin, b = dstOf((NkEmId)h);
					if (a == b || a >= NV || b >= NV)
						continue;
					if (!W.verts[a].sel || !W.verts[b].sel)
						continue;
					selE.InsertOrAssign(ekey(a, b), (uint8)1);
					touched[a] = 1;
					touched[b] = 1;
				}
			}
			bool anyTouched = false;
			for (uint32 i = 0; i < NV && !anyTouched; ++i)
				anyTouched = (touched[i] != 0);
			if (!anyTouched)
				return false;

			float32 off = p.offset;
			if (off <= 0.f)
				off = EM_BBoxDiag(wv) * 0.06f;
			if (off <= 1e-7f)
				return false;
			int32 seg = (p.segments < 1) ? 1 : ((p.segments > 16) ? 16 : p.segments);
			if (p.vertexOnly)
				seg = 1; // un bevel de sommet produit UNE face de coin

			// ── Nuage de points de sortie (mémorisation par clé -> pas de fissure) ──
			NkVector<NkVertex3D> np;
			NkVector<uint8> nsel;
			NkHashMap<uint64, uint32> origPt, edgePt;
			auto pushPt = [&](const NkVertex3D &v, uint8 s) -> uint32 {
				const uint32 id = (uint32)np.Size();
				np.PushBack(v);
				nsel.PushBack(s);
				return id;
			};
			auto tAlong = [&](uint32 v, uint32 w) -> float32 {
				const float32 lim = (W.verts[w].pos - W.verts[v].pos).Len() * 0.45f;
				return (off > lim) ? lim : off; // jamais plus de 45 % de l'arête
			};
			auto getOrig = [&](uint32 v) -> uint32 {
				uint32 *q = origPt.Find((uint64)v);
				if (q)
					return *q;
				const uint32 id = pushPt(wv[v], W.verts[v].sel);
				origPt.InsertOrAssign((uint64)v, id);
				return id;
			};
			auto getEdgePt = [&](uint32 v, uint32 w) -> uint32 {
				const uint64 k = ((uint64)v << 32) | (uint64)w;
				uint32 *q = edgePt.Find(k);
				if (q)
					return *q;
				NkVertex3D nv = wv[v];
				nv.pos = W.verts[v].pos + EM_Norm(W.verts[w].pos - W.verts[v].pos) * tAlong(v, w);
				const uint32 id = pushPt(nv, (uint8)1);
				edgePt.InsertOrAssign(k, id);
				return id;
			};

			NkVector<uint32> ptPrev, ptNext;
			ptPrev.Resize(HC);
			ptNext.Resize(HC);
			for (uint32 h = 0; h < HC; ++h) {
				ptPrev[h] = 0;
				ptNext[h] = 0;
			}
			for (uint32 h = 0; h < HC; ++h) {
				if (!W.hedges[h].alive || W.hedges[h].face == NK_EM_INVALID)
					continue;
				const uint32 v = W.hedges[h].origin;
				const NkEmId hp = prevOf[h];
				if (v >= NV || hp == NK_EM_INVALID)
					continue;
				const uint32 pv2 = W.hedges[hp].origin, nv2 = dstOf((NkEmId)h);
				if (!touched[v]) {
					const uint32 id = getOrig(v);
					ptPrev[h] = id;
					ptNext[h] = id;
					continue;
				}
				const bool sp = (selE.Find(ekey(pv2, v)) != nullptr);
				const bool sn = (selE.Find(ekey(v, nv2)) != nullptr);
				if (!sp && !sn) {
					ptPrev[h] = getEdgePt(v, pv2);
					ptNext[h] = getEdgePt(v, nv2);
				} else if (sp && !sn) {
					const uint32 id = getEdgePt(v, nv2);
					ptPrev[h] = id;
					ptNext[h] = id;
				} else if (!sp && sn) {
					const uint32 id = getEdgePt(v, pv2);
					ptPrev[h] = id;
					ptNext[h] = id;
				} else {
					// Les deux arêtes du coin reculent : le point est l'INTERSECTION des deux
					// droites décalées. Pour un coin droit, cela vaut v + t1*u1 + t2*u2.
					const NkVec3f u1 = EM_Norm(W.verts[pv2].pos - W.verts[v].pos);
					const NkVec3f u2 = EM_Norm(W.verts[nv2].pos - W.verts[v].pos);
					float32 s = u1.Cross(u2).Len(); // sin de l'angle du coin
					if (s < 0.2f)
						s = 0.2f; // coin très aigu : on borne l'étirement
					NkVertex3D nvx = wv[v];
					nvx.pos = W.verts[v].pos + (u1 * tAlong(v, pv2) + u2 * tAlong(v, nv2)) * (1.f / s);
					const uint32 id = pushPt(nvx, (uint8)1);
					ptPrev[h] = id;
					ptNext[h] = id;
				}
			}

			// ── ARCS (segments > 1) : points intermédiaires du profil arrondi. Calculés
			// UNE SEULE FOIS par demi-arête chanfreinée, donc PARTAGÉS entre la bande et la
			// face de raccord -> pas de fissure. Slerp autour du sommet = arc de cercle.
			NkVector<int32> arcBase;
			arcBase.Resize(HC);
			for (uint32 h = 0; h < HC; ++h)
				arcBase[h] = -1;
			NkVector<uint32> arcData;
			if (seg > 1) {
				for (uint32 h = 0; h < HC; ++h) {
					if (!W.hedges[h].alive || W.hedges[h].face == NK_EM_INVALID)
						continue;
					const NkEmId tw = W.hedges[h].twin;
					if (tw == NK_EM_INVALID)
						continue;
					const uint32 v = W.hedges[h].origin, w2 = dstOf((NkEmId)h);
					if (!selE.Find(ekey(v, w2)))
						continue;
					const NkEmId rot = W.hedges[tw].next; // demi-arête suivante autour de v
					if (rot == NK_EM_INVALID)
						continue;
					const uint32 iA = ptNext[h], iB = ptPrev[rot];
					// CENTRE de l'arc : surtout PAS le sommet lui-même (le profil bomberait
					// HORS de la surface). C'est le « coin intérieur » : le point d'où les deux
					// extrémités du profil sont à la MÊME distance = la largeur du chanfrein.
					// Les deux extrémités valent v + Σ t*u sur des sous-ensembles d'arêtes ; leur
					// centre commun est v + Σ t*u sur l'UNION, soit P0 + P1 - v, moins la part
					// COMMUNE (la direction de l'arête chanfreinée) quand les deux extrémités
					// sont des points intérieurs de face.
					const NkEmId hp2 = prevOf[h];
					const bool p0Int = (hp2 != NK_EM_INVALID) && (selE.Find(ekey(W.hedges[hp2].origin, v)) != nullptr);
					const bool p1Int = (selE.Find(ekey(v, dstOf(rot))) != nullptr);
					NkVec3f c = np[iA].pos + np[iB].pos - W.verts[v].pos;
					if (p0Int && p1Int)
						c = c - EM_Norm(W.verts[w2].pos - W.verts[v].pos) * tAlong(v, w2);
					const NkVec3f r0 = np[iA].pos - c, r1 = np[iB].pos - c;
					const float32 l0 = r0.Len(), l1 = r1.Len();
					const NkVec3f e0 = EM_Norm(r0), e1 = EM_Norm(r1);
					NkVec3f ax = e0.Cross(e1);
					const float32 sn = ax.Len();
					float32 cs = e0.Dot(e1);
					cs = (cs > 1.f) ? 1.f : ((cs < -1.f) ? -1.f : cs);
					const bool arcOk = (l0 > 1e-6f && l1 > 1e-6f && sn > 1e-5f);
					if (arcOk)
						ax = ax * (1.f / sn);
					const float32 ang = atan2f(sn, cs);
					arcBase[h] = (int32)arcData.Size();
					for (int32 j = 1; j < seg; ++j) {
						const float32 t = (float32)j / (float32)seg;
						NkVertex3D nvx = np[iA];
						if (arcOk) { // Rodrigues : rotation de e0 autour de ax
							const float32 a = ang * t, ca = cosf(a), sa = sinf(a);
							const NkVec3f er = e0 * ca + ax.Cross(e0) * sa + ax * (ax.Dot(e0) * (1.f - ca));
							nvx.pos = c + er * (l0 + (l1 - l0) * t);
						} else {
							nvx.pos = np[iA].pos + (np[iB].pos - np[iA].pos) * t;
						}
						arcData.PushBack(pushPt(nvx, (uint8)1));
					}
				}
			}

			// ── Faces de sortie ──────────────────────────────────────────────
			NkVector<uint32> nfs, nfv;
			// UNE entree d'attribut par face EMISE. Poussee dans `endFace`, sous la
			// meme condition d'acceptation que `nfs` : une face refusee (anneau
			// degenere) ne doit pas laisser d'attribut orphelin derriere elle, sinon
			// TOUTES les faces suivantes changent de couleur en silence.
			NkVector<NkEditMesh::FaceAttrib> nfa;
			nfs.PushBack(0);
			auto pushCorner = [&](uint32 st, uint32 id) {
				if ((uint32)nfv.Size() > st && nfv[(uint32)nfv.Size() - 1] == id)
					return; // doublon consécutif
				nfv.PushBack(id);
			};
			auto endFace = [&](uint32 st, uint32 minN, const NkEditMesh::FaceAttrib &at) -> bool {
				while ((uint32)nfv.Size() > st + 1u && nfv[(uint32)nfv.Size() - 1] == nfv[st])
					nfv.Resize((uint32)nfv.Size() - 1);
				if ((uint32)nfv.Size() - st < minN) {
					nfv.Resize(st); // anneau dégénéré -> pas de face
					return false;
				}
				nfs.PushBack((uint32)nfv.Size());
				nfa.PushBack(at);
				return true;
			};
			// Attribut d'une face incidente de `W`, sous une forme directement
			// utilisable par la regle d'heritage.
			auto attribDe = [&](NkEmId f) -> NkEditMesh::FaceAttrib {
				NkEditMesh::FaceAttrib a;
				if (f != NK_EM_INVALID && f < (NkEmId)W.faces.Size() && W.faces[f].alive) {
					a.material = W.faces[f].material;
					a.smooth = W.faces[f].smooth;
					// R32 : une face d'origine du biseau EST sa mere (coins remplaces) ;
					// elle garde donc son adresse. Les bandes, elles, n'ont pas de mere
					// et restent a 0 (EM_AttribFromNeighbours).
					a.origine = W.faces[f].origine;
				}
				return a;
			};
			// (a) faces d'origine, coins remplacés
			for (uint32 f = 0; f < (uint32)W.faces.Size(); ++f) {
				if (!W.faces[f].alive || W.faces[f].hedge == NK_EM_INVALID)
					continue;
				const uint32 minN = (W.FaceSize((NkEmId)f) >= 3u) ? 3u : 2u; // 2 = arête FIL
				const NkEmId s = W.faces[f].hedge;
				const uint32 st = (uint32)nfv.Size();
				NkEmId h = s;
				uint32 g = 0;
				do {
					pushCorner(st, ptPrev[h]);
					pushCorner(st, ptNext[h]);
					h = W.hedges[h].next;
				} while (h != s && h != NK_EM_INVALID && ++g < 100000u);
				// (a) CETTE FACE A UNE MERE : c'est la face d'origine elle-meme, dont on
				// n'a remplace que les coins. Aucune regle a arbitrer, aucune perte.
				endFace(st, minN, attribDe((NkEmId)f));
			}
			// (b) BANDES de chanfrein (une par arête chanfreinée, `seg` quads chacune)
			NkVector<uint32> A, B;
			for (uint32 h = 0; h < HC; ++h) {
				if (!W.hedges[h].alive || W.hedges[h].face == NK_EM_INVALID)
					continue;
				const NkEmId tw = W.hedges[h].twin;
				if (tw == NK_EM_INVALID || (uint32)tw < h)
					continue; // une seule fois par arête
				const uint32 a = W.hedges[h].origin, b = dstOf((NkEmId)h);
				if (!selE.Find(ekey(a, b)))
					continue;
				const NkEmId rotA = W.hedges[tw].next, rotB = W.hedges[h].next;
				if (rotA == NK_EM_INVALID || rotB == NK_EM_INVALID)
					continue;
				A.Clear();
				B.Clear();
				A.PushBack(ptNext[h]); // côté A : a0 -> … -> a1
				if (arcBase[h] >= 0)
					for (int32 j = 0; j < seg - 1; ++j)
						A.PushBack(arcData[(uint32)arcBase[h] + (uint32)j]);
				A.PushBack(ptPrev[rotA]);
				B.PushBack(ptNext[tw]); // côté B : b1 -> … -> b0 (sens du tour autour de b)
				if (arcBase[tw] >= 0)
					for (int32 j = 0; j < seg - 1; ++j)
						B.PushBack(arcData[(uint32)arcBase[tw] + (uint32)j]);
				B.PushBack(ptPrev[rotB]);
				if ((int32)A.Size() != seg + 1 || (int32)B.Size() != seg + 1)
					continue;
				// (b) LA BANDE N'A PAS DE MERE. Ses deux voisines sont les faces de part
				// et d'autre de l'arete chanfreinee ; le poids de chacune est la longueur
				// du contour partage LE LONG de cette arete — cote face(h) entre A[0] et
				// B[seg], cote face(tw) entre A[seg] et B[0]. Les deux different des que
				// les reculs des deux cotes different, ce qui est le cas general.
				//
				// ⚠ UN SEUL ATTRIBUT POUR TOUTE LA BANDE, calcule ici et non par quad :
				// seuls le premier et le dernier quad touchent une voisine, ceux du
				// milieu ne touchent que l'arc. Leur donner un attribut « propre »
				// ferait apparaitre une couture de couleur au milieu d'un chanfrein,
				// la ou la geometrie est continue.
				NkEditMesh::FaceAttrib atBand;
				{
					const uint16 mats[2] = {W.faces[W.hedges[h].face].material, W.faces[W.hedges[tw].face].material};
					const uint8 sms[2] = {W.faces[W.hedges[h].face].smooth, W.faces[W.hedges[tw].face].smooth};
					const uint8 trs[2] = {W.faces[W.hedges[h].face].stroke, W.faces[W.hedges[tw].face].stroke};
					const float32 weights[2] = {(np[A[0]].pos - np[B[(uint32)seg]].pos).Len(),
												(np[A[(uint32)seg]].pos - np[B[0]].pos).Len()};
					atBand = EM_AttribFromNeighbours(mats, sms, trs, weights, 2u, &perdus);
				}
				for (int32 j = 0; j < seg; ++j) {
					const uint32 st = (uint32)nfv.Size();
					pushCorner(st, B[(uint32)(seg - j)]);
					pushCorner(st, A[(uint32)j]);
					pushCorner(st, A[(uint32)(j + 1)]);
					pushCorner(st, B[(uint32)(seg - j - 1)]);
					endFace(st, 3u, atBand);
				}
			}
			// (c) faces de RACCORD aux sommets (anneau des points autour du sommet, parcouru
			//     à l'ENVERS pour que la face regarde vers l'extérieur).
			NkVector<uint32> ring, rr;
			for (uint32 v = 0; v < NV; ++v) {
				if (!touched[v] || W.verts[v].hedge == NK_EM_INVALID)
					continue;
				ring.Clear();
				// (c) LA FACE DE RACCORD N'A PAS DE MERE NON PLUS. Ses voisines sont
				// TOUTES les faces incidentes au sommet, et le poids de chacune est la
				// longueur du morceau d'anneau pose sur elle : le segment ptPrev[h] ->
				// ptNext[h] de la demi-arete qui lui appartient.
				// Collecte faite DANS le meme tour que l'anneau, sous les memes sorties
				// (`open`) : un second parcours pourrait s'arreter ailleurs et ponderer
				// des faces qui ne sont pas celles de l'anneau retenu.
				NkVector<uint16> cmats;
				NkVector<uint8> csms;
				NkVector<uint8> ctrs;
				NkVector<float32> cpoids;
				bool open = false;
				const NkEmId h0 = W.verts[v].hedge;
				NkEmId h = h0;
				uint32 g = 0;
				do {
					ring.PushBack(ptPrev[h]);
					ring.PushBack(ptNext[h]);
					{
						const NkEmId fh = W.hedges[h].face;
						if (fh != NK_EM_INVALID && fh < (NkEmId)W.faces.Size() && W.faces[fh].alive) {
							cmats.PushBack(W.faces[fh].material);
							csms.PushBack(W.faces[fh].smooth);
							ctrs.PushBack(W.faces[fh].stroke);
							// ⚠ VAUT ZERO quand les deux aretes du coin sont chanfreinees
							// (ptPrev == ptNext, le recul est un point unique). Toutes les
							// ponderations sont alors nulles et l'indice le plus bas
							// tranche — c'est la clause d'egalite de la regle, pas une
							// exception : le cas est frequent (chanfreiner TOUTES les
							// aretes d'un cube le produit a chaque coin).
							cpoids.PushBack((np[ptPrev[h]].pos - np[ptNext[h]].pos).Len());
						}
					}
					if (arcBase[h] >= 0)
						for (int32 j = 0; j < seg - 1; ++j)
							ring.PushBack(arcData[(uint32)arcBase[h] + (uint32)j]);
					const NkEmId tw = W.hedges[h].twin;
					if (tw == NK_EM_INVALID) {
						open = true;
						break;
					}
					h = W.hedges[tw].next;
					if (h == NK_EM_INVALID) {
						open = true;
						break;
					}
				} while (h != h0 && ++g < 4096u);
				if (open)
					continue; // sommet de BORD : pas de raccord (limite assumée)
				// Anneau parcouru à l'ENVERS (orientation sortante), compacté.
				rr.Clear();
				for (uint32 k = (uint32)ring.Size(); k > 0; --k) {
					const uint32 id = ring[k - 1];
					if (!rr.Empty() && rr[(uint32)rr.Size() - 1] == id)
						continue;
					rr.PushBack(id);
				}
				while (rr.Size() > 1u && rr[(uint32)rr.Size() - 1] == rr[0])
					rr.Resize((uint32)rr.Size() - 1);
				const uint32 rn = (uint32)rr.Size();
				if (rn < 3u)
					continue; // anneau dégénéré -> le coin est déjà fermé par les faces voisines
				// UN SEUL attribut pour tout le raccord, eventail compris : un coin de
				// chanfrein est UNE surface, comme la bande. Les triangles de l'eventail
				// ne sont qu'une triangulation, pas des faces distinctes pour l'oeil.
				const NkEditMesh::FaceAttrib atCorner = EM_AttribFromNeighbours(
					cmats.Data(), csms.Data(), ctrs.Data(), cpoids.Data(), (uint32)cmats.Size(), &perdus);
				if (rn <= 4u) {
					const uint32 st = (uint32)nfv.Size();
					for (uint32 k = 0; k < rn; ++k)
						nfv.PushBack(rr[k]);
					nfs.PushBack((uint32)nfv.Size());
					nfa.PushBack(atCorner);
					continue;
				}
				// COIN ARRONDI (bevel à plusieurs segments) : l'anneau est très NON PLAN.
				// Une seule n-gon serait triangulée en éventail depuis un de ses coins ->
				// bosses visibles. On pose donc un point central sur la sphère du coin et on
				// raccorde en éventail : coin lisse, faces quasi équilatérales.
				{
					// Le « coin intérieur » (centre de la sphère du coin) : v reculé le long de
					// TOUTES ses arêtes. Les points de l'anneau sont à peu près à distance
					// `offset` de ce point — on y pose donc le point central du raccord.
					NkVec3f ic = W.verts[v].pos;
					{
						NkEmId hh = W.verts[v].hedge;
						uint32 gg = 0;
						do {
							const uint32 dv = dstOf(hh);
							ic = ic + EM_Norm(W.verts[dv].pos - W.verts[v].pos) * tAlong(v, dv);
							const NkEmId tw2 = W.hedges[hh].twin;
							if (tw2 == NK_EM_INVALID)
								break;
							hh = W.hedges[tw2].next;
						} while (hh != W.verts[v].hedge && hh != NK_EM_INVALID && ++gg < 4096u);
					}
					NkVec3f cen{0.f, 0.f, 0.f};
					float32 rad = 0.f;
					for (uint32 k = 0; k < rn; ++k) {
						cen = cen + np[rr[k]].pos;
						rad += (np[rr[k]].pos - ic).Len();
					}
					cen = cen * (1.f / (float32)rn);
					rad /= (float32)rn;
					NkVertex3D nvc = wv[v];
					const NkVec3f dir = EM_Norm(cen - ic);
					nvc.pos = (dir.LenSq() > 0.f) ? (ic + dir * rad) : cen;
					const uint32 cid = pushPt(nvc, (uint8)1);
					for (uint32 k = 0; k < rn; ++k) {
						nfv.PushBack(cid);
						nfv.PushBack(rr[k]);
						nfv.PushBack(rr[(k + 1u) % rn]);
						nfs.PushBack((uint32)nfv.Size());
						nfa.PushBack(atCorner);
					}
				}
			}

			if (nfs.Size() < 2u || np.Empty())
				return false;
			const uint32 nfc = (uint32)nfs.Size() - 1u;
			BuildFromPolygons(np.Data(), (uint32)np.Size(), nfs.Data(), nfc, nfv.Data(),
							  (nfa.Size() == nfc) ? nfa.Data() : nullptr);
			ApplyVertSel(nsel);
			if (outMaterialChanged)
				*outMaterialChanged = perdus;
			return true;
		}

		// =====================================================================
		// INSET FACES (I) — face plus petite à l'intérieur + bande de raccord
		// ---------------------------------------------------------------------
		// INDIVIDUAL : chaque face sélectionnée reçoit son propre contour intérieur
		//   (rétréci par bissectrice de coin dans le plan de la face) ; la bande relie
		//   les 4 côtés. Deux faces voisines gardent leur contour extérieur COMMUN
		//   (maillage soudé) mais obtiennent des intérieurs séparés — exactement Blender.
		// REGION : la sélection est un bloc. Seules les arêtes de BORD de la région
		//   (celles qui n'ont qu'UNE face sélectionnée) engendrent la bande ; les arêtes
		//   intérieures restent partagées. Le déplacement d'un sommet de bord est la
		//   SOMME des directions « vers l'intérieur » de ses arêtes de bord (sur un coin
		//   droit, cela recule bien de `thickness` sur chaque côté).
		// =====================================================================
		bool NkEditMesh::InsetSelectedFaces(const NkInsetParams &p) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			NkVector<uint8> vsel;
			NkVector<uint32> wmap;
			// MATERIAU PAR FACE : transporte a travers le round-trip soude.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			RefreshFaceSel();
			const bool fsel = faceSelOk;
			EM_ToWeldedPolygons(*this, pv, fs, fv, vsel, wmap, &fm);
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			if (fc == 0)
				return false;
			NkVector<uint8> faceSel;
			faceSel.Resize(fc);
			uint32 selCount = 0;
			for (uint32 f = 0; f < fc; ++f) {
				const uint32 s = fs[f], e = fs[f + 1];
				// L'intention voyage dans `fm`, que le round-trip SOUDE transporte aussi
				// (EM_ToWeldedPolygons relaie les attributs de ToPolygons, face par face).
				//
				// ⚠️ DIVERGENCE DECLAREE AVEC `ExtrudeSelectedFaces` (constatee le
				//    20/09, et DORMANTE tant que cette fonction n'a pas d'appelant
				//    hors banc -- recense le 20/09 : aucun).
				//    CE REPLI-CI lit l'IDENTITE SOUDEE (`vsel` sur les polygones
				//    de `EM_ToWeldedPolygons`).
				//    LE REPLI D'`extrude` lit les COINS (`PolyFaceSelected` sur les
				//    polygones bruts). Les deux ne designent donc PAS le meme
				//    ensemble a partir de la meme selection de sommets.
				//    QUAND CA SE VOIT : seulement chez un appelant qui NE POSE PAS
				//    d'intention de face (`SetFaceSelection`). NKCraft la pose,
				//    donc l'application ne rencontre pas la divergence -- ne pas
				//    lire ce paragraphe comme un defaut d'usage, c'en etait un dans
				//    une premiere redaction et c'etait faux.
				//    MESURE : sur un cube, deux faces opposees couvrent les 8
				//    sommets soudes ; ce repli en designe SIX la ou celui d'extrude
				//    en designe DEUX (`NKEditMeshHarness --loi-instrument`).
				// ⚠️ LAQUELLE DES DEUX EST **LA** CONVENTION N'EST PAS TRANCHE.
				//    `PolyFaceSelected` est le predicat PUBLIC, ce qui le rend
				//    probable, mais les autres replis du fichier n'ont pas ete
				//    recenses. Celui qui en trouvera un troisieme saura que la
				//    question a ete posee et laissee ouverte, pas oubliee.
				bool sel = (e - s) >= 3u;
				if (sel && fsel)
					sel = (f < (uint32)fm.Size()) && (fm[f].sel != 0);
				else
					for (uint32 k = s; k < e && sel; ++k)
						sel = (fv[k] < (uint32)vsel.Size()) && (vsel[fv[k]] != 0);
				faceSel[f] = sel ? (uint8)1 : (uint8)0;
				selCount += sel ? 1u : 0u;
			}
			if (selCount == 0)
				return false;
			float32 thick = p.thickness;
			if (thick <= 0.f)
				thick = EM_BBoxDiag(pv) * 0.08f;
			if (thick <= 1e-7f && p.depth == 0.f)
				return false;

			// Normale d'une face (convention moteur : cf. NkEmFaceCross).
			auto faceNormal = [&](uint32 f) -> NkVec3f {
				const uint32 s = fs[f], e = fs[f + 1];
				NkVec3f n{0.f, 0.f, 0.f};
				for (uint32 k = s + 1; k + 1 < e; ++k)
					n = n + NkEmFaceCross(pv[fv[s]].pos, pv[fv[k]].pos, pv[fv[k + 1]].pos);
				return EM_Norm(n);
			};

			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			NkVector<uint8> nsel;
			nsel.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)nsel.Size(); ++i)
				nsel[i] = 0;
			for (uint32 f = 0; f < fc; ++f) { // faces NON sélectionnées : recopiées telles quelles
				if (faceSel[f])
					continue;
				for (uint32 k = fs[f]; k < fs[f + 1]; ++k)
					nfv.PushBack(fv[k]);
				nfs.PushBack((uint32)nfv.Size());
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}

			if (p.individual) {
				NkVector<uint32> inner;
				for (uint32 f = 0; f < fc; ++f) {
					if (!faceSel[f])
						continue;
					const uint32 s = fs[f], e = fs[f + 1], n = e - s;
					const NkVec3f fn = faceNormal(f);
					inner.Clear();
					for (uint32 k = 0; k < n; ++k) {
						const uint32 v = fv[s + k], pr = fv[s + (k + n - 1u) % n], nx = fv[s + (k + 1u) % n];
						const NkVec3f d1 = pv[pr].pos - pv[v].pos, d2 = pv[nx].pos - pv[v].pos;
						const NkVec3f u1 = EM_Norm(d1), u2 = EM_Norm(d2);
						float32 t1 = thick, t2 = thick;
						const float32 l1 = d1.Len() * 0.45f, l2 = d2.Len() * 0.45f;
						if (t1 > l1)
							t1 = l1;
						if (t2 > l2)
							t2 = l2;
						float32 sn = u1.Cross(u2).Len();
						if (sn < 0.2f)
							sn = 0.2f;
						NkVertex3D nv = pv[v];
						nv.pos = pv[v].pos + (u1 * t1 + u2 * t2) * (1.f / sn) + fn * p.depth;
						inner.PushBack((uint32)pv.Size());
						pv.PushBack(nv);
						nsel.PushBack(1);
					}
					for (uint32 k = 0; k < n; ++k) // face INTÉRIEURE (même winding)
						nfv.PushBack(inner[k]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					for (uint32 k = 0; k < n; ++k) { // BANDE de raccord
						nfv.PushBack(fv[s + k]);
						nfv.PushBack(fv[s + (k + 1u) % n]);
						nfv.PushBack(inner[(k + 1u) % n]);
						nfv.PushBack(inner[k]);
						nfs.PushBack((uint32)nfv.Size());
						nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					}
				}
				if (nfs.Size() < 2u)
					return false;
				BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(),
								  nfm.Data());
				ApplyVertSel(nsel);
				return true;
			}

			// ── MODE RÉGION ──────────────────────────────────────────────────
			const uint32 baseVC = (uint32)pv.Size();
			NkHashMap<uint64, uint8> dirEdge; // arêtes ORIENTÉES des faces sélectionnées
			for (uint32 f = 0; f < fc; ++f) {
				if (!faceSel[f])
					continue;
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				for (uint32 k = 0; k < n; ++k)
					dirEdge.InsertOrAssign(((uint64)fv[s + k] << 32) | (uint64)fv[s + (k + 1u) % n], (uint8)1);
			}
			NkVector<NkVec3f> disp, nrm;
			disp.Resize(baseVC);
			nrm.Resize(baseVC);
			for (uint32 i = 0; i < baseVC; ++i) {
				disp[i] = {0.f, 0.f, 0.f};
				nrm[i] = {0.f, 0.f, 0.f};
			}
			NkVector<uint8> inRegion;
			inRegion.Resize(baseVC);
			for (uint32 i = 0; i < baseVC; ++i)
				inRegion[i] = 0;
			bool anyBoundary = false;
			for (uint32 f = 0; f < fc; ++f) {
				if (!faceSel[f])
					continue;
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				const NkVec3f fn = faceNormal(f);
				NkVec3f cen{0.f, 0.f, 0.f};
				for (uint32 k = 0; k < n; ++k) {
					cen = cen + pv[fv[s + k]].pos;
					inRegion[fv[s + k]] = 1;
					nrm[fv[s + k]] = nrm[fv[s + k]] + fn;
				}
				cen = cen * (1.f / (float32)n);
				for (uint32 k = 0; k < n; ++k) {
					const uint32 a = fv[s + k], b = fv[s + (k + 1u) % n];
					if (dirEdge.Find(((uint64)b << 32) | (uint64)a))
						continue; // arête INTÉRIEURE à la région
					anyBoundary = true;
					// Direction « vers l'intérieur de la face », perpendiculaire à l'arête.
					const NkVec3f d = EM_Norm(pv[b].pos - pv[a].pos);
					const NkVec3f m = (pv[a].pos + pv[b].pos) * 0.5f;
					NkVec3f w = cen - m;
					w = EM_Norm(w - d * w.Dot(d));
					disp[a] = disp[a] + w;
					disp[b] = disp[b] + w;
				}
			}
			if (!anyBoundary && p.depth == 0.f)
				return false; // région fermée sans profondeur -> rien à faire
			NkVector<int32> innerOf;
			innerOf.Resize(baseVC);
			for (uint32 i = 0; i < baseVC; ++i)
				innerOf[i] = -1;
			for (uint32 i = 0; i < baseVC; ++i) {
				if (!inRegion[i])
					continue;
				NkVertex3D nv = pv[i];
				nv.pos = pv[i].pos + disp[i] * thick + EM_Norm(nrm[i]) * p.depth;
				innerOf[i] = (int32)pv.Size();
				pv.PushBack(nv);
				nsel.PushBack(1);
			}
			for (uint32 f = 0; f < fc; ++f) { // faces sélectionnées -> version intérieure
				if (!faceSel[f])
					continue;
				for (uint32 k = fs[f]; k < fs[f + 1]; ++k)
					nfv.PushBack((uint32)innerOf[fv[k]]);
				nfs.PushBack((uint32)nfv.Size());
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}
			for (uint32 f = 0; f < fc; ++f) { // BANDE sur les seules arêtes de BORD
				if (!faceSel[f])
					continue;
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				for (uint32 k = 0; k < n; ++k) {
					const uint32 a = fv[s + k], b = fv[s + (k + 1u) % n];
					if (dirEdge.Find(((uint64)b << 32) | (uint64)a))
						continue;
					nfv.PushBack(a);
					nfv.PushBack(b);
					nfv.PushBack((uint32)innerOf[b]);
					nfv.PushBack((uint32)innerOf[a]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
				}
			}
			if (nfs.Size() < 2u)
				return false;
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			ApplyVertSel(nsel);
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
