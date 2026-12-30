/**
 * @file NkEditMeshCut.cpp
 * @brief NkEditMesh : scission des arêtes, révolution, dissolution et coupe par un plan.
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
		// EDGE SPLIT (V) — dé-soudure locale le long des arêtes sélectionnées
		// ---------------------------------------------------------------------
		// Autour de chaque sommet touché, on parcourt le VENTILATEUR de faces
		// (rot(h) = twin(h).next). Chaque traversée d'une arête SÉLECTIONNÉE ouvre un
		// nouveau GROUPE ; chaque groupe reçoit sa propre copie du sommet, décalée d'un
		// demi-`gap` le long de la normale moyenne de ses faces. Après reconstruction,
		// LinkTwins n'apparie plus les demi-arêtes de part et d'autre (positions
		// différentes) : la déchirure est réelle et les twins restent cohérents.
		// =====================================================================
		// ── LES DEUX PORTES ─────────────────────────────────────────────────────
		// Elles ne different que par la designation des aretes a couper. Le corps,
		// lui, n'existe qu'en un exemplaire (`SplitImpl`, juste en dessous) : une
		// seconde decoupe de ventilateur ecrite a cote de celle-ci divergerait, et
		// l'en-tete de ce fichier l'interdit explicitement.
		bool NkEditMesh::SplitSelectedEdges(const NkEdgeSplitParams &p) {
			// Chemin HISTORIQUE, inchange : `edgeList == nullptr` fait deduire les
			// aretes de la selection de sommets, et `keepGeometry == false` laisse la
			// regle d'ecart existante jouer telle quelle.
			return SplitImpl(p, nullptr, 0u, false, nullptr);
		}

		bool NkEditMesh::SplitEdges(const NkEmId *edges, uint32 count, bool keepGeometry, uint32 *outDuplicated) {
			if (outDuplicated)
				*outDuplicated = 0u;
			if (edges == nullptr || count == 0u)
				return false;
			return SplitImpl(NkEdgeSplitParams{}, edges, count, keepGeometry, outDuplicated);
		}

		bool NkEditMesh::SplitImpl(const NkEdgeSplitParams &p, const NkEmId *edgeList, uint32 edgeCount,
								   bool keepGeometry, uint32 *outDuplicated) {
			NkVector<NkVertex3D> wv;
			NkVector<uint32> wfs, wfv;
			NkVector<uint8> wsel;
			NkVector<uint32> wmap;
			// MATERIAU PAR FACE : transporte a travers le round-trip soude.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			EM_ToWeldedPolygons(*this, wv, wfs, wfv, wsel, wmap, &fm);
			const uint32 wfc = (wfs.Size() > 0) ? (uint32)wfs.Size() - 1 : 0;
			if (wfc == 0)
				return false;
			NkEditMesh W;
			W.BuildFromPolygons(wv.Data(), (uint32)wv.Size(), wfs.Data(), wfc, wfv.Data());
			const uint32 NV = W.VertCount(), HC = (uint32)W.hedges.Size();
			if (NV == 0 || HC == 0)
				return false;
			for (uint32 i = 0; i < NV && i < (uint32)wsel.Size(); ++i)
				W.verts[i].sel = wsel[i];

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
			NkHashMap<uint64, uint8> selE;
			NkVector<uint8> touched;
			touched.Resize(NV);
			for (uint32 i = 0; i < NV; ++i)
				touched[i] = 0;
			// ── DESIGNATION DES ARETES A COUPER — LE SEUL POINT OU LES DEUX PORTES
			//    DIFFERENT. Tout ce qui suit ne lit plus que `selE` et `touched`.
			if (edgeList == nullptr) {
				// PORTE HISTORIQUE, mot pour mot ce qu'elle etait : une arete est
				// coupee si SES DEUX EXTREMITES sont selectionnees.
				for (uint32 h = 0; h < HC; ++h) {
					if (!W.hedges[h].alive || W.hedges[h].twin == NK_EM_INVALID)
						continue; // arête de BORD : déjà ouverte
					const uint32 a = W.hedges[h].origin, b = dstOf((NkEmId)h);
					if (a == b || a >= NV || b >= NV || !W.verts[a].sel || !W.verts[b].sel)
						continue;
					selE.InsertOrAssign(ekey(a, b), (uint8)1);
					touched[a] = 1;
					touched[b] = 1;
				}
			} else {
				// PORTE DES COUTURES : les aretes sont DESIGNEES. Leurs extremites sont
				// des indices de `this->verts` ; `wmap` les traduit vers l'indexation
				// SOUDEE de W, la seule ou `ekey` a un sens. (`wmap` est indexe comme
				// `verts` : ToPolygons fait `ov.Resize(verts.Size())` puis `ov[i] = ...`,
				// verifie, pas suppose.)
				for (uint32 i = 0; i < edgeCount; ++i) {
					const NkEmId e = edgeList[i];
					if (e >= (NkEmId)edges.Size() || !edges[e].alive)
						continue;
					const uint32 v0 = edges[e].v0, v1 = edges[e].v1;
					if (v0 >= (uint32)wmap.Size() || v1 >= (uint32)wmap.Size())
						continue;
					const uint32 a = wmap[v0], b = wmap[v1];
					if (a == b || a >= NV || b >= NV)
						continue;
					selE.InsertOrAssign(ekey(a, b), (uint8)1);
					touched[a] = 1;
					touched[b] = 1;
				}
			}
			if (selE.Empty())
				return false;
			float32 gap = p.gap;
			if (gap <= 0.f)
				gap = EM_BBoxDiag(wv) * 0.01f;
			// ⚠ APRES la regle existante, et deliberement : `gap <= 0` signifie ici
			// « ecart AUTOMATIQUE de 1 % de la diagonale », pas « ecart nul » — une
			// convention qui contredit celle du meme fichier (NkExtrudeParams : « < 0
			// => AUTO, == 0 => la geometrie nait EXACTEMENT sur l'originale »). On ne
			// corrige PAS ce defaut ici : un defaut qui change de sens casse
			// silencieusement ses appelants. On le contourne, on le documente, et il
			// est signale pour arbitrage.
			// Une de-soudure de couture est TOPOLOGIQUE : deplacer les positions
			// deformerait le modele qu'on cherche seulement a deplier.
			if (keepGeometry)
				gap = 0.f;

			NkVector<NkVertex3D> np = wv;
			NkVector<uint8> nsel;
			nsel.Resize((uint32)np.Size());
			for (uint32 i = 0; i < (uint32)nsel.Size(); ++i)
				nsel[i] = 0;
			NkVector<int32> cornerOf; // coin (demi-arête) -> sommet de sortie
			cornerOf.Resize(HC);
			for (uint32 i = 0; i < HC; ++i)
				cornerOf[i] = -1;
			bool splitAny = false;
			NkVector<NkEmId> fanH;
			NkVector<int32> fanG;
			NkVector<NkVec3f> gN;
			NkVector<int32> gIdx;
			for (uint32 v = 0; v < NV; ++v) {
				if (!touched[v] || W.verts[v].hedge == NK_EM_INVALID)
					continue;
				const NkEmId h0 = W.verts[v].hedge;
				// 1) point de départ : le bord du ventilateur s'il est OUVERT, sinon la
				//    demi-arête qui suit immédiatement une arête sélectionnée (sans quoi le
				//    1er et le dernier groupe du tour seraient comptés deux fois).
				NkEmId start = h0;
				bool closed = true;
				{
					NkEmId x = h0;
					uint32 g = 0;
					while (++g < 4096u) {
						const NkEmId pr = prevOf[x];
						const NkEmId tw = (pr == NK_EM_INVALID) ? NK_EM_INVALID : W.hedges[pr].twin;
						if (tw == NK_EM_INVALID) {
							start = x;
							closed = false;
							break;
						}
						x = tw;
						if (x == h0)
							break;
					}
				}
				if (closed) {
					NkEmId x = h0;
					uint32 g = 0;
					do {
						const NkEmId tw = W.hedges[x].twin;
						if (tw == NK_EM_INVALID)
							break;
						if (selE.Find(ekey(v, dstOf(x)))) {
							start = W.hedges[tw].next;
							break;
						}
						x = W.hedges[tw].next;
					} while (x != h0 && x != NK_EM_INVALID && ++g < 4096u);
				}
				// 2) parcours du ventilateur : groupe incrémenté à chaque arête sélectionnée.
				fanH.Clear();
				fanG.Clear();
				gN.Clear();
				gIdx.Clear();
				gN.PushBack({0.f, 0.f, 0.f});
				gIdx.PushBack((int32)v); // groupe 0 = le sommet d'origine
				int32 grp = 0;
				NkEmId x = start;
				uint32 g = 0;
				while (x != NK_EM_INVALID && ++g < 4096u) {
					fanH.PushBack(x);
					fanG.PushBack(grp);
					if (W.hedges[x].face != NK_EM_INVALID)
						gN[(uint32)grp] = gN[(uint32)grp] + W.faces[W.hedges[x].face].normal;
					const NkEmId tw = W.hedges[x].twin;
					if (tw == NK_EM_INVALID)
						break; // fin d'un ventilateur ouvert
					const NkEmId nx = W.hedges[tw].next;
					if (nx == NK_EM_INVALID || nx == start)
						break; // tour complet
					if (selE.Find(ekey(v, dstOf(x)))) {
						++grp;
						gN.PushBack({0.f, 0.f, 0.f});
						gIdx.PushBack(-1);
					}
					x = nx;
				}
				// 3) un seul groupe -> le sommet reste partagé (arête isolée : cf. limites).
				if (gIdx.Size() > 1u) {
					splitAny = true;
					for (uint32 q = 1; q < (uint32)gIdx.Size(); ++q) {
						gIdx[q] = (int32)np.Size();
						np.PushBack(wv[v]);
						nsel.PushBack(1); // les morceaux DÉTACHÉS deviennent la sélection
						if (outDuplicated)
							*outDuplicated += 1u;
					}
					// ⚠ ON SAUTE LE DEPLACEMENT, ON NE LE MULTIPLIE PAS PAR ZERO.
					// `pos + EM_Norm(gN[q]) * 0.f` semble inoffensif, mais `gN[q]` peut
					// etre le vecteur NUL (normales de groupe qui s'annulent) : sa
					// normalisation donnerait un NaN, et NaN * 0 reste NaN. La geometrie
					// serait alors detruite par la ligne censee ne rien faire — et le
					// controle « identique au bit » aurait eu raison de rougir.
					if (!keepGeometry) {
						for (uint32 q = 0; q < (uint32)gIdx.Size(); ++q) {
							const uint32 id = (uint32)gIdx[q];
							np[id].pos = np[id].pos + EM_Norm(gN[q]) * (gap * 0.5f);
						}
					}
				}
				for (uint32 q = 0; q < (uint32)fanH.Size(); ++q)
					cornerOf[fanH[q]] = gIdx[(uint32)fanG[q]];
			}
			if (!splitAny)
				return false;

			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			for (uint32 f = 0; f < (uint32)W.faces.Size(); ++f) {
				if (!W.faces[f].alive || W.faces[f].hedge == NK_EM_INVALID)
					continue;
				const NkEmId s = W.faces[f].hedge;
				NkEmId h = s;
				uint32 g = 0;
				do {
					nfv.PushBack((cornerOf[h] >= 0) ? (uint32)cornerOf[h] : W.hedges[h].origin);
					h = W.hedges[h].next;
				} while (h != s && h != NK_EM_INVALID && ++g < 100000u);
				nfs.PushBack((uint32)nfv.Size());
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}
			BuildFromPolygons(np.Data(), (uint32)np.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			ApplyVertSel(nsel);
			return true;
		}

		// =====================================================================
		// SPIN / RÉVOLUTION (J) — le profil sélectionné tourne autour d'un axe
		// ---------------------------------------------------------------------
		// Le centre et l'axe arrivent dans l'espace du CURSEUR 3D (monde éditeur) : on les
		// ramène en local par l'inverse de `localToSpin` (l'axe est une DIRECTION : on le
		// transforme comme une différence de deux points, ce qui reste juste sous une
		// transform à rotation/échelle quelconque).
		// =====================================================================
		bool NkEditMesh::SpinSelected(const NkSpinParams &p, const NkMat4f &localToSpin, uint32 *outMaterialChanged) {
			if (outMaterialChanged)
				*outMaterialChanged = 0;
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			NkVector<uint8> vsel;
			NkVector<uint32> wmap;
			// MATERIAU PAR FACE : transporte a travers la revolution.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			EM_ToWeldedPolygons(*this, pv, fs, fv, vsel, wmap, &fm);
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			const uint32 baseVC = (uint32)pv.Size();
			if (baseVC == 0)
				return false;
			const NkMat4f inv = localToSpin.Inverse();
			const NkVec3f ctr = inv * p.center;
			NkVec3f ax = EM_Norm((inv * (p.center + p.axis)) - ctr);
			if (ax.LenSq() < 1e-12f)
				ax = {0.f, 1.f, 0.f};
			const int32 steps = (p.steps < 1) ? 1 : ((p.steps > 256) ? 256 : p.steps);

			// Profil : sommets sélectionnés + arêtes dont les DEUX extrémités le sont.
			NkVector<int32> slot;
			slot.Resize(baseVC);
			NkVector<uint32> prof;
			for (uint32 i = 0; i < baseVC; ++i) {
				slot[i] = -1;
				if (i < (uint32)vsel.Size() && vsel[i]) {
					slot[i] = (int32)prof.Size();
					prof.PushBack(i);
				}
			}
			if (prof.Empty())
				return false;
			NkVector<uint32> eA, eB;
			NkVector<uint8> faceSel;
			faceSel.Resize(fc);
			{
				NkHashMap<uint64, uint8> seen;
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s = fs[f], e = fs[f + 1], n = e - s;
					bool allSel = (n >= 3u);
					for (uint32 k = 0; k < n; ++k) {
						const uint32 a = fv[s + k], b = fv[s + (k + 1u) % n];
						if (slot[a] < 0 || slot[b] < 0) {
							allSel = false;
							continue;
						}
						const uint32 lo = (a < b) ? a : b, hi = (a < b) ? b : a;
						const uint64 key = ((uint64)lo << 32) | (uint64)hi;
						if (seen.Find(key))
							continue;
						seen.InsertOrAssign(key, (uint8)1);
						eA.PushBack(a);
						eB.PushBack(b);
					}
					faceSel[f] = allSel ? (uint8)1 : (uint8)0;
				}
			}
			if (eA.Empty() && !p.duplicate)
				return false; // pas d'arête à balayer

			// FACES INCIDENTES A CHAQUE ARETE DU PROFIL. Une bande laterale nait d une
			// ARETE, pas d une face : elle herite donc de son VOISINAGE, comme toute
			// face creee. Construit sur la MEME numerotation que `fm` (celle de
			// EM_ToWeldedPolygons), donc aucun decalage possible.
			NkHashMap<uint64, uint64> edgeFaces; // cle arete -> (f0+1) | ((f1+1) << 32)
			{
				for (uint32 f = 0; f < fc; ++f) {
					const uint32 s = fs[f], e = fs[f + 1], n = e - s;
					if (n < 2u)
						continue;
					for (uint32 k = 0; k < n; ++k) {
						const uint32 a = fv[s + k], b = fv[s + (k + 1u) % n];
						if (a == b)
							continue;
						const uint32 lo = (a < b) ? a : b, hi = (a < b) ? b : a;
						const uint64 key = ((uint64)lo << 32) | (uint64)hi;
						uint64 *q = edgeFaces.Find(key);
						const uint64 tag = (uint64)(f + 1u);
						if (!q)
							edgeFaces.InsertOrAssign(key, tag);
						else if ((*q & 0xFFFFFFFFull) != tag && (*q >> 32) == 0ull)
							edgeFaces.InsertOrAssign(key, *q | (tag << 32));
					}
				}
			}
			uint32 perdus = 0;

			// Anneaux successifs du balayage : ring[k * pn + j].
			const uint32 pn = (uint32)prof.Size();
			NkVector<uint32> ring;
			ring.Resize((uint32)(steps + 1) * pn);
			for (uint32 j = 0; j < pn; ++j)
				ring[j] = prof[j];
			for (int32 k = 1; k <= steps; ++k) {
				const float32 t = p.angle * (float32)k / (float32)steps;
				const float32 cs = cosf(t), sn = sinf(t);
				for (uint32 j = 0; j < pn; ++j) {
					const NkVec3f r = pv[prof[j]].pos - ctr;
					NkVertex3D nv = pv[prof[j]];
					nv.pos = ctr + r * cs + ax.Cross(r) * sn + ax * (ax.Dot(r) * (1.f - cs)); // Rodrigues
					ring[(uint32)k * pn + j] = (uint32)pv.Size();
					pv.PushBack(nv);
				}
			}

			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			for (uint32 f = 0; f < fc; ++f) { // la géométrie d'origine est CONSERVÉE
				for (uint32 k = fs[f]; k < fs[f + 1]; ++k)
					nfv.PushBack(fv[k]);
				nfs.PushBack((uint32)nfv.Size());
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}
			if (p.duplicate) { // copies ISOLÉES des faces sélectionnées à chaque pas
				for (int32 k = 1; k <= steps; ++k)
					for (uint32 f = 0; f < fc; ++f) {
						if (!faceSel[f])
							continue;
						for (uint32 q = fs[f]; q < fs[f + 1]; ++q)
							nfv.PushBack(ring[(uint32)k * pn + (uint32)slot[fv[q]]]);
						nfs.PushBack((uint32)nfv.Size());
						// Chaque copie herite de la face dont elle est la copie.
						nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					}
			} else { // bandes reliant les anneaux consécutifs
				// ── L'ORIENTATION SE DECIDE UNE FOIS, POUR TOUTE LA SURFACE (25/09) ──
				// ⚠️ DEFAUT MESURE : la regle « la normale du quad doit FUIR l'axe »
				//    etait appliquee QUAD PAR QUAD. Elle est juste pour une surface
				//    convexe vue du dehors, et FAUSSE pour la paroi INTERIEURE d'un
				//    recipient, qu'on regarde depuis la cavite : ses quads etaient
				//    retournes vers l'exterieur, donc en desaccord avec leurs voisins.
				//    Sur le bol du jeu revolution : 95 aretes interieures sur 1 201
				//    (7,91 %) parcourues dans le MEME sens par leurs deux faces, 189
				//    faces sur 1 056 (17,9 %) -- deux anneaux de 48, exactement les
				//    deux cercles ou la paroi interieure rencontre le reste. A l'ecran,
				//    un coin noir dans le bol, que Rodolf a vu et qu'aucun compte de
				//    trous ni de non-manifold ne signalait (0 bord, 0 non-manifold).
				//
				// LA REGLE JUSTE EST UN INVARIANT, PAS UNE HEURISTIQUE : on construit
				// tous les quads avec LE MEME enroulement -- ce qui rend la surface
				// coherente par construction -- puis on retourne l'ENSEMBLE si le
				// volume signe de la surface fermee est negatif (normales rentrantes).
				// Le volume signe ne se trompe pas la ou « fuir l'axe » se trompait :
				// il ne regarde pas un quad, il regarde le solide.
				// Pour un profil OUVERT, le volume ne veut rien dire ; on retombe alors
				// sur l'ancienne regle, mais prise EN SOMME sur tous les quads, donc
				// une seule decision, donc une surface coherente dans tous les cas.
				bool retourner = false;
				{
					float64 vol = 0.0, radial = 0.0;
					for (int32 k = 0; k < steps; ++k)
						for (uint32 e = 0; e < (uint32)eA.Size(); ++e) {
							const uint32 a0 = ring[(uint32)k * pn + (uint32)slot[eA[e]]];
							const uint32 b0 = ring[(uint32)k * pn + (uint32)slot[eB[e]]];
							const uint32 a1 = ring[(uint32)(k + 1) * pn + (uint32)slot[eA[e]]];
							const uint32 b1 = ring[(uint32)(k + 1) * pn + (uint32)slot[eB[e]]];
							const NkVec3f p0 = pv[a0].pos - ctr, p1 = pv[b0].pos - ctr;
							const NkVec3f p2 = pv[b1].pos - ctr, p3 = pv[a1].pos - ctr;
							vol += (float64)p0.Dot(p1.Cross(p2)) + (float64)p0.Dot(p2.Cross(p3));
							const NkVec3f n4 = NkEmFaceCross(pv[a0].pos, pv[b0].pos, pv[b1].pos);
							NkVec3f rad = (pv[a0].pos + pv[b0].pos + pv[a1].pos + pv[b1].pos) * 0.25f - ctr;
							rad = rad - ax * rad.Dot(ax);
							if (rad.LenSq() > 1e-12f)
								radial += (float64)n4.Dot(rad);
						}
					// ⚠️ LE SIGNE EST MESURE, PAS SUPPOSE. J'avais ecrit « volume negatif =
					//    normales rentrantes », par la convention usuelle. Faux ICI : les
					//    assemblages de boites, qui s'affichent correctement depuis
					//    toujours, rendent un volume signe NEGATIF par cette formule
					//    (chaise -0,0156 ; table -0,0158, mesures du 25/09). La premiere
					//    version a donc retourne le bol dans le mauvais sens : le coin
					//    noir avait disparu, et tout l'interieur etait devenu noir a sa
					//    place. On lit le signe sur ce qui marche deja, jamais dans un
					//    manuel.
					retourner = (vol > 1e-9) || (vol > -1e-9 && vol < 1e-9 && radial < 0.0);
				}
				for (int32 k = 0; k < steps; ++k) {
					for (uint32 e = 0; e < (uint32)eA.Size(); ++e) {
						const uint32 a0 = ring[(uint32)k * pn + (uint32)slot[eA[e]]];
						const uint32 b0 = ring[(uint32)k * pn + (uint32)slot[eB[e]]];
						const uint32 a1 = ring[(uint32)(k + 1) * pn + (uint32)slot[eA[e]]];
						const uint32 b1 = ring[(uint32)(k + 1) * pn + (uint32)slot[eB[e]]];
						if (retourner) {
							nfv.PushBack(a1);
							nfv.PushBack(b1);
							nfv.PushBack(b0);
							nfv.PushBack(a0);
						} else {
							nfv.PushBack(a0);
							nfv.PushBack(b0);
							nfv.PushBack(b1);
							nfv.PushBack(a1);
						}
						nfs.PushBack((uint32)nfv.Size());
						// ⚠️ UNE BANDE LATERALE N'A PAS DE FACE MERE : elle nait d'une
						// ARETE du profil, pas d'une face.
						//
						// ⚠️ CORRIGE LE 2026-08-23. Cette ligne posait le SLOT 0, avec
						// pour raison ecrite qu'heriter d'une des deux faces adjacentes
						// « privilegierait arbitrairement un cote ». L'arbitrage de
						// Rodolf a retire cette raison : une face creee herite de son
						// VOISINAGE, dominance par la longueur de contour partage,
						// egalite par l'indice le plus bas. Ce n'est plus arbitraire,
						// et le slot 0 est une couleur comme une autre, pas un
						// « sans materiau » : le poser repeignait la bande en silence.
						//   > Une regle qui traine une exception que personne ne se
						//   > rappelle est pire que pas de regle : elle fait croire
						//   > qu on peut predire le comportement.
						{
							const uint32 va = eA[e], vb = eB[e];
							const uint32 lo = (va < vb) ? va : vb, hi = (va < vb) ? vb : va;
							const uint64 key = ((uint64)lo << 32) | (uint64)hi;
							uint64 *q = edgeFaces.Find(key);
							uint16 mats[2];
							uint8 sms[2];
							uint8 trs[2];
							float32 weights[2];
							uint32 nn = 0;
							// Les deux voisines partagent le MEME segment : longueurs
							// egales, donc c'est l'indice le plus bas qui tranche. On passe
							// quand meme par la regle commune plutot que de recrire
							// « prends le plus petit », qui serait un second enonce.
							const float32 lg = (pv[a0].pos - pv[b0].pos).Len();
							if (q) {
								const uint32 f0 = (uint32)((*q) & 0xFFFFFFFFull);
								const uint32 f1 = (uint32)((*q) >> 32);
								if (f0 > 0u && (f0 - 1u) < (uint32)fm.Size()) {
									mats[nn] = fm[f0 - 1u].material;
									sms[nn] = fm[f0 - 1u].smooth;
									weights[nn] = lg;
									++nn;
								}
								if (f1 > 0u && (f1 - 1u) < (uint32)fm.Size()) {
									mats[nn] = fm[f1 - 1u].material;
									sms[nn] = fm[f1 - 1u].smooth;
									trs[nn] = fm[f1 - 1u].stroke;
									weights[nn] = lg;
									++nn;
								}
							}
							nfm.PushBack(EM_AttribFromNeighbours(mats, sms, trs, weights, nn, &perdus));
						}
					}
				}
			}
			NkVector<uint8> nsel;
			nsel.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)nsel.Size(); ++i)
				nsel[i] = 0;
			for (uint32 j = 0; j < pn; ++j) // sélection = DERNIER anneau (façon Blender)
				nsel[ring[(uint32)steps * pn + j]] = 1;
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			ApplyVertSel(nsel);
			if (outMaterialChanged)
				*outMaterialChanged = perdus;
			return true;
		}

		// =====================================================================
		// DISSOLVE (Ctrl+X) — retire des éléments SANS trouer : les faces voisines
		// fusionnent en n-gon. C'est l'opposé de « supprimer » (X).
		// ---------------------------------------------------------------------
		// UN SEUL algorithme pour les trois modes : on marque les arêtes à RETIRER, puis
		// on reparcourt les contours. Pour une demi-arête de contour h, la suivante est
		// obtenue en avançant dans la face et, TANT QUE l'arête rencontrée est retirée, en
		// passant chez le voisin par le jumeau :  x = next(h) ; while(retiree(x)) x = next(twin(x)).
		// Ce parcours saute naturellement les sommets devenus intérieurs à la région —
		// c'est ce qui rend le dissolve de SOMMET et de FACE identiques à celui d'ARÊTE.
		// =====================================================================
		bool NkEditMesh::DissolveSelected(const NkDissolveParams &p, uint32 *outMaterialChanged) {
			RefreshFaceSel(); // la validite se calcule sur l'original, avant la soudure
			if (outMaterialChanged)
				*outMaterialChanged = 0;
			NkVector<NkVertex3D> wv;
			NkVector<uint32> wfs, wfv;
			NkVector<uint8> wsel;
			NkVector<uint32> wmap;
			// MATERIAU PAR FACE : recupere DES la soudure, donc dans le meme ordre
			// que les faces de `W`. Le lire plus tard supposerait que cet ordre est
			// conserve — une hypothese qu'on n'a pas a prendre.
			NkVector<NkEditMesh::FaceAttrib> wfm;
			EM_ToWeldedPolygons(*this, wv, wfs, wfv, wsel, wmap, &wfm);
			const uint32 wfc = (wfs.Size() > 0) ? (uint32)wfs.Size() - 1 : 0;
			if (wfc == 0)
				return false;
			NkEditMesh W;
			W.BuildFromPolygons(wv.Data(), (uint32)wv.Size(), wfs.Data(), wfc, wfv.Data(),
								(wfm.Size() == wfc) ? wfm.Data() : nullptr);
			// (wfm porte materiau ET ombrage depuis l'arbitrage du 2026-08-22 : le
			// maillage soude est donc une copie fidele des attributs, pas seulement
			// de la topologie.)
			const uint32 NV = W.VertCount(), HC = (uint32)W.hedges.Size();
			if (NV == 0 || HC == 0)
				return false;
			for (uint32 i = 0; i < NV && i < (uint32)wsel.Size(); ++i)
				W.verts[i].sel = wsel[i];
			// ⚠ L'INTENTION TRAVERSE LA SOUDURE, MAIS PAS SA VALIDITE. `wfm` porte `sel`
			// et BuildFromPolygons la restitue face par face, dans l'ordre de W. Mais W
			// est un maillage NEUF, sans photo : laisse a lui-meme, il rededuirait
			// depuis les sommets soudes -- exactement la deduction qu'on quitte. La
			// validite a ete calculee sur l'original ; c'est elle qu'on lui transmet.
			W.faceSelPorte = faceSelOk;
			W.faceSelOk = faceSelOk;
			auto dstOf = [&](NkEmId h) -> uint32 {
				const NkEmId nx = W.hedges[h].next;
				return (nx == NK_EM_INVALID) ? W.hedges[h].origin : W.hedges[nx].origin;
			};

			// ── 1) Arêtes à RETIRER, selon le mode ───────────────────────────
			NkVector<uint8> gone; // par demi-arête (symétrique avec son jumeau)
			gone.Resize(HC);
			for (uint32 i = 0; i < HC; ++i)
				gone[i] = 0;
			const int32 mode = (p.mode < 0 || p.mode > 2) ? 1 : p.mode;
			NkVector<uint8> faceSel;
			if (mode == 2) {
				faceSel.Resize((uint32)W.faces.Size());
				for (uint32 f = 0; f < (uint32)W.faces.Size(); ++f)
					faceSel[f] = (W.faces[f].alive && W.FaceIsSelected((NkEmId)f)) ? (uint8)1 : (uint8)0;
			}
			uint32 removedCount = 0;
			for (uint32 h = 0; h < HC; ++h) {
				const NkEmId tw = W.hedges[h].twin;
				if (!W.hedges[h].alive || tw == NK_EM_INVALID)
					continue; // arête de BORD : rien à fusionner
				if (W.hedges[h].face == NK_EM_INVALID || W.hedges[tw].face == NK_EM_INVALID)
					continue;
				if (W.hedges[h].face == W.hedges[tw].face)
					continue; // même face des deux côtés : dégénéré
				const uint32 a = W.hedges[h].origin, b = dstOf((NkEmId)h);
				if (a >= NV || b >= NV)
					continue;
				bool kill = false;
				if (mode == 0)
					kill = (W.verts[a].sel != 0) || (W.verts[b].sel != 0); // Verts
				else if (mode == 1)
					kill = (W.verts[a].sel != 0) && (W.verts[b].sel != 0); // Edges
				else
					kill = (faceSel[W.hedges[h].face] != 0) && (faceSel[W.hedges[tw].face] != 0); // Faces
				if (!kill)
					continue;
				if (!gone[h])
					++removedCount;
				gone[h] = 1;
				gone[tw] = 1;
			}
			if (removedCount == 0)
				return false;

			// -- 1bis) REGIONS FUSIONNEES ET MATERIAU RETENU PAR REGION --------
			// ⚠ LE CONTOUR NE SUFFIT PAS A CONNAITRE LES CONTRIBUTEURS. Une face
			// entierement INTERIEURE a la region (toutes ses aretes retirees) n'est
			// jamais visitee par le parcours du contour -- son materiau et son aire
			// disparaitraient du calcul sans que rien ne le signale. On regroupe donc
			// les faces par COMPOSANTE CONNEXE des aretes retirees, ce qui les tient
			// toutes, contour ou pas.
			const uint32 WFC = (uint32)W.faces.Size();
			NkVector<uint32> parent;
			parent.Resize(WFC);
			for (uint32 i = 0; i < WFC; ++i)
				parent[i] = i;
			auto find = [&](uint32 x) {
				while (parent[x] != x) {
					parent[x] = parent[parent[x]]; // compression de chemin
					x = parent[x];
				}
				return x;
			};
			for (uint32 h = 0; h < HC; ++h) {
				if (!gone[h])
					continue;
				const NkEmId tw = W.hedges[h].twin;
				if (tw == NK_EM_INVALID)
					continue;
				const NkEmId fa2 = W.hedges[h].face, fb2 = W.hedges[tw].face;
				if (fa2 == NK_EM_INVALID || fb2 == NK_EM_INVALID || fa2 >= WFC || fb2 >= WFC)
					continue;
				const uint32 ra = find(fa2), rb = find(fb2);
				if (ra != rb)
					parent[ra] = rb;
			}
			// Regroupement en CSR : une seule passe par face, jamais un balayage par
			// region (qui serait quadratique sur un gros maillage).
			NkVector<uint32> cnt, deb, fill;
			cnt.Resize(WFC);
			deb.Resize(WFC + 1u);
			for (uint32 i = 0; i < WFC; ++i)
				cnt[i] = 0;
			for (uint32 f = 0; f < WFC; ++f)
				if (W.faces[f].alive)
					cnt[find(f)]++;
			deb[0] = 0;
			for (uint32 i = 0; i < WFC; ++i)
				deb[i + 1u] = deb[i] + cnt[i];
			fill = deb;
			NkVector<uint16> mflat;
			NkVector<uint8> sflat;
			NkVector<float32> aflat;
			mflat.Resize(deb[WFC]);
			sflat.Resize(deb[WFC]);
			aflat.Resize(deb[WFC]);
			for (uint32 f = 0; f < WFC; ++f) {
				if (!W.faces[f].alive)
					continue;
				const uint32 r = find(f), k = fill[r]++;
				// Les DEUX attributs sont ranges par la MEME table de parente et au
				// meme rang : aucun des deux ne peut se retrouver aligne sur une autre
				// face que l'autre.
				mflat[k] = W.faces[f].material;
				sflat[k] = W.faces[f].smooth;
				aflat[k] = W.FaceArea((NkEmId)f);
			}
			NkVector<NkEditMesh::FaceAttrib> attribRegion;
			attribRegion.Resize(WFC);
			uint32 materiauxPerdus = 0;
			for (uint32 r = 0; r < WFC; ++r) {
				attribRegion[r] = NkEditMesh::FaceAttrib{};
				if (cnt[r] == 0)
					continue;
				const uint16 retenu = EM_MaterialDominant(&mflat[deb[r]], &aflat[deb[r]], cnt[r]);
				attribRegion[r].material = retenu;
				attribRegion[r].smooth = EM_SmoothMerged(&sflat[deb[r]], cnt[r]);
				// Une region d'UNE seule face n'est pas une fusion : EM_MaterialLost y
				// rend 0 de lui-meme, sans qu'on ait a le supposer.
				materiauxPerdus += EM_MaterialLost(&mflat[deb[r]], cnt[r], retenu);
			}

			// ── 2) Contours des régions fusionnées ───────────────────────────
			NkVector<uint8> seen;
			seen.Resize(HC);
			for (uint32 i = 0; i < HC; ++i)
				seen[i] = 0;
			NkVector<uint32> nfs, nfv;
			NkVector<NkEditMesh::FaceAttrib> nfm; // materiau de chaque face EMISE (une entree par nfs)
			nfs.PushBack(0);
			NkVector<uint8> touchedV; // sommets du contour d'une région fusionnée -> sélection
			touchedV.Resize(NV);
			for (uint32 i = 0; i < NV; ++i)
				touchedV[i] = 0;
			for (uint32 h0 = 0; h0 < HC; ++h0) {
				if (seen[h0] || gone[h0] || !W.hedges[h0].alive || W.hedges[h0].face == NK_EM_INVALID)
					continue;
				const uint32 st = (uint32)nfv.Size();
				bool merged = false;
				NkEmId h = (NkEmId)h0;
				uint32 g = 0;
				bool bad = false;
				do {
					seen[h] = 1;
					nfv.PushBack(W.hedges[h].origin);
					NkEmId x = W.hedges[h].next;
					uint32 g2 = 0;
					while (x != NK_EM_INVALID && gone[x] && ++g2 < 100000u) {
						merged = true;
						const NkEmId tx = W.hedges[x].twin;
						if (tx == NK_EM_INVALID) {
							bad = true;
							break;
						}
						x = W.hedges[tx].next;
					}
					if (bad || x == NK_EM_INVALID)
						break;
					h = x;
				} while (h != (NkEmId)h0 && ++g < 100000u);
				const uint32 n = (uint32)nfv.Size() - st;
				if (bad || n < 3u) {
					nfv.Resize(st); // contour dégénéré -> abandonné
					continue;
				}
				if (merged)
					for (uint32 k = st; k < (uint32)nfv.Size(); ++k)
						touchedV[nfv[k]] = 1;
				// La face emise appartient a la region de la face d'ou part son
				// contour : elle prend le materiau retenu pour cette region.
				{
					const NkEmId fh = W.hedges[h0].face;
					nfm.PushBack((fh != NK_EM_INVALID && fh < WFC) ? attribRegion[find(fh)] : NkEditMesh::FaceAttrib{});
				}
				nfs.PushBack((uint32)nfv.Size());
			}
			if (nfs.Size() < 2u)
				return false;

			// ── 3) COMPACTAGE : on ne garde que les sommets réellement utilisés ──
			NkVector<int32> remap;
			remap.Resize(NV);
			for (uint32 i = 0; i < NV; ++i)
				remap[i] = -1;
			NkVector<NkVertex3D> np;
			NkVector<uint8> nsel;
			for (uint32 k = 0; k < (uint32)nfv.Size(); ++k) {
				const uint32 v = nfv[k];
				if (remap[v] < 0) {
					remap[v] = (int32)np.Size();
					np.PushBack(wv[v]);
					nsel.PushBack(touchedV[v]);
				}
				nfv[k] = (uint32)remap[v];
			}
			const uint32 nfc = (uint32)nfs.Size() - 1u;
			BuildFromPolygons(np.Data(), (uint32)np.Size(), nfs.Data(), nfc, nfv.Data(),
							  (nfm.Size() == nfc) ? nfm.Data() : nullptr);
			ApplyVertSel(nsel);
			if (outMaterialChanged)
				*outMaterialChanged = materiauxPerdus;
			return true;
		}

		// BISECT / KNIFE : coupe le maillage par un PLAN. Chaque arête traversante reçoit un
		// sommet d'intersection (partagé) et chaque face traversée est coupée en 2. planePoint/
		// planeNormal dans l'espace de `xform` (modèle->monde éditeur, ou identité IA).
		bool NkEditMesh::BisectByPlane(const NkVec3f &pPoint, const NkVec3f &pNormal, const NkMat4f &xform) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : transporte a travers le round-trip. Les morceaux d une face coupee heritent de la
			// face d origine.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			ToPolygons(pv, fs, fv, &fm);
			NkVector<float32> sd;
			sd.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)pv.Size(); i++) {
				NkVec3f w = xform * pv[i].pos;
				sd[i] = (w - pPoint).Dot(pNormal);
			}
			NkHashMap<uint64, uint32> cross;
			auto crossV = [&](uint32 a, uint32 b) -> int32 {
				if (sd[a] * sd[b] >= 0.f)
					return -1; // même côté (ou sur le plan)
				uint32 lo = a < b ? a : b, hi = a < b ? b : a;
				uint64 key = ((uint64)lo << 32) | hi;
				uint32 *q = cross.Find(key);
				if (q)
					return (int32)*q;
				float32 t = sd[a] / (sd[a] - sd[b]);
				NkVertex3D nv = pv[a];
				nv.pos = pv[a].pos + (pv[b].pos - pv[a].pos) * t;
				nv.uv = pv[a].uv + (pv[b].uv - pv[a].uv) * t;
				uint32 idx = (uint32)pv.Size();
				pv.PushBack(nv);
				cross.InsertOrAssign(key, idx);
				return (int32)idx;
			};
			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			NkVector<uint32> selCross;
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			NkVector<uint32> loop;
			NkVector<uint32> cpos;
			bool changed = false;
			for (uint32 f = 0; f < fc; f++) {
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				loop.Clear();
				cpos.Clear();
				for (uint32 k = 0; k < n; k++) {
					loop.PushBack(fv[s + k]);
					int32 cv = crossV(fv[s + k], fv[s + (k + 1) % n]);
					if (cv >= 0) {
						cpos.PushBack((uint32)loop.Size());
						loop.PushBack((uint32)cv);
						selCross.PushBack((uint32)cv);
					}
				}
				if (cpos.Size() == 2) { // face traversée -> 2 sous-faces
					uint32 c0 = cpos[0], c1 = cpos[1], L = (uint32)loop.Size();
					changed = true;
					for (uint32 i = c0; i <= c1; i++)
						nfv.PushBack(loop[i]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					for (uint32 i = c1; i < L; i++)
						nfv.PushBack(loop[i]);
					for (uint32 i = 0; i <= c0; i++)
						nfv.PushBack(loop[i]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
				} else {
					for (uint32 i = 0; i < (uint32)loop.Size(); i++)
						nfv.PushBack(loop[i]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
				}
			}
			if (!changed)
				return false;
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			NkVector<uint8> vsel;
			vsel.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)vsel.Size(); i++)
				vsel[i] = 0;
			for (uint32 i = 0; i < (uint32)selCross.Size(); i++)
				if (selCross[i] < (uint32)vsel.Size())
					vsel[selCross[i]] = 1;
			ApplyVertSel(vsel);
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
