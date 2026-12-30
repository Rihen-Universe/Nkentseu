/**
 * @file NkEditMeshExport.cpp
 * @brief NkEditMesh : triangulation, sous-maillages, polygones, balayage et traits.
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

		void NkEditMesh::Triangulate(NkVector<NkVertex3D> &outV, NkVector<uint32> &outIdx,
									 NkVector<NkEmId> &outTriFace) const {
			outV.Clear();
			outIdx.Clear();
			outTriFace.Clear();
			outV.Resize((uint32)verts.Size());
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i) {
				NkVertex3D nv{};
				nv.pos = verts[i].pos;
				nv.normal = verts[i].normal;
				// RESTITUES depuis le sommet, jamais reinventes : ecrire ici une
				// tangente en dur changeait le repere tangent de tout le maillage a
				// chaque aller-retour en edition (cf. struct Vert).
				nv.tangent = verts[i].tangent;
				nv.uv = verts[i].uv;
				nv.uv2 = verts[i].uv2;
				nv.color = verts[i].color;
				outV[i] = nv;
			}
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				if (loop.Size() < 3)
					continue;
				for (uint32 i = 1; i + 1 < (uint32)loop.Size(); ++i) { // éventail
					outIdx.PushBack(loop[0]);
					outIdx.PushBack(loop[i]);
					outIdx.PushBack(loop[i + 1]);
					outTriFace.PushBack((NkEmId)f);
				}
			}
			// ORTHOGONALISATION de la tangente, sans la REMPLACER.
			// Historique : cette boucle ecrasait la tangente par NkEmOrthoTangent(normal),
			// ce qui annulait la tangente d'origine transportee depuis la source — un
			// aller-retour en edition changeait donc le repere tangent de tout le maillage.
			// (Correctif initial du bug « carres blancs » : une tangente COLINEAIRE a la
			// normale donnait normalize(0) = NaN. Le probleme etait la colinearite, pas la
			// tangente elle-meme.)
			// On conserve donc la DIRECTION fournie et on retire seulement sa composante
			// le long de la normale (Gram-Schmidt) ; on ne fabrique une tangente de toutes
			// pieces que si le residu est degenere — c'est-a-dire exactement le cas qui
			// produisait le NaN.
			for (uint32 i = 0; i < (uint32)outV.Size(); ++i) {
				const NkVec3f n = outV[i].normal;
				NkVec3f t = outV[i].tangent;
				t = t - n * n.Dot(t);
				const float32 l2 = t.Dot(t);
				outV[i].tangent = (l2 > 1e-12f) ? t * (1.f / sqrtf(l2)) : NkEmOrthoTangent(n);
			}
		}

		void NkEditMesh::TriangulateShaded(NkVector<NkVertex3D> &outV, NkVector<uint32> &outIdx,
										   NkVector<NkEmId> &outTriFace) const {
			outV.Clear();
			outIdx.Clear();
			outTriFace.Clear();
			const uint32 nv = (uint32)verts.Size();
			outV.Resize(nv);
			for (uint32 i = 0; i < nv; ++i) {
				NkVertex3D nvx{};
				nvx.pos = verts[i].pos;
				nvx.normal = verts[i].normal;
				nvx.tangent = verts[i].tangent; // restitue, cf. Triangulate
				nvx.uv = verts[i].uv;
				nvx.uv2 = verts[i].uv2;
				nvx.color = verts[i].color;
				outV[i] = nvx;
			}
			// claimed[v] = 1 -> le slot 1:1 du sommet v porte DÉJÀ la normale d'une face FLAT :
			// tout autre coin (flat d'une autre face, ou smooth) doit être DÉDOUBLÉ.
			NkVector<uint8> claimed;
			claimed.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				claimed[i] = 0;
			NkVector<uint32> remap; // indice de sortie du coin, indexé par sommet d'origine
			remap.Resize(nv);
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				const uint32 fn = (uint32)loop.Size();
				if (fn < 3)
					continue;
				const bool flat = (faces[f].smooth == 0);
				for (uint32 k = 0; k < fn; ++k) {
					const uint32 v = loop[k];
					if (v >= nv)
						continue;
					uint32 o = v;
					if (flat) {
						if (!claimed[v]) {
							claimed[v] = 1;
							outV[v].normal = faces[f].normal;
						} else {
							NkVertex3D cp = outV[v];
							cp.pos = verts[v].pos;
							cp.uv = verts[v].uv;
							cp.normal = faces[f].normal;
							o = (uint32)outV.Size();
							outV.PushBack(cp);
						}
					} else if (claimed[v]) { // sommet confisqué par une face flat -> copie lisse
						NkVertex3D cp = outV[v];
						cp.pos = verts[v].pos;
						cp.uv = verts[v].uv;
						cp.normal = verts[v].normal;
						o = (uint32)outV.Size();
						outV.PushBack(cp);
					}
					remap[v] = o; // un sommet n'apparaît qu'UNE fois dans la boucle d'une face
				}
				for (uint32 i = 1; i + 1 < fn; ++i) { // éventail
					outIdx.PushBack(remap[loop[0]]);
					outIdx.PushBack(remap[loop[i]]);
					outIdx.PushBack(remap[loop[i + 1]]);
					outTriFace.PushBack((NkEmId)f);
				}
			}
			// ORTHOGONALISATION de la tangente, sans la REMPLACER.
			// Historique : cette boucle ecrasait la tangente par NkEmOrthoTangent(normal),
			// ce qui annulait la tangente d'origine transportee depuis la source — un
			// aller-retour en edition changeait donc le repere tangent de tout le maillage.
			// (Correctif initial du bug « carres blancs » : une tangente COLINEAIRE a la
			// normale donnait normalize(0) = NaN. Le probleme etait la colinearite, pas la
			// tangente elle-meme.)
			// On conserve donc la DIRECTION fournie et on retire seulement sa composante
			// le long de la normale (Gram-Schmidt) ; on ne fabrique une tangente de toutes
			// pieces que si le residu est degenere — c'est-a-dire exactement le cas qui
			// produisait le NaN.
			for (uint32 i = 0; i < (uint32)outV.Size(); ++i) {
				const NkVec3f n = outV[i].normal;
				NkVec3f t = outV[i].tangent;
				t = t - n * n.Dot(t);
				const float32 l2 = t.Dot(t);
				outV[i].tangent = (l2 > 1e-12f) ? t * (1.f / sqrtf(l2)) : NkEmOrthoTangent(n);
			}
		}

		// ── SOUS-MAILLES DEDUITES DU MATERIAU PAR FACE ──────────────────────────
		// On ne range RIEN : on triangule dans l'ordre courant des faces et on ouvre
		// une plage a chaque changement d'index. Un slot porte par deux faces non
		// voisines produit donc DEUX plages — c'est la propriete demandee (« lier ou
		// non »), pas un defaut a corriger en triant.
		void NkEditMesh::BuildSubMeshRanges(NkVector<NkVertex3D> &outV, NkVector<uint32> &outIdx,
											NkVector<SubMeshRange> &outRanges, uint32 *outDistinctSlots) const {
			NkVector<NkEmId> triFace;
			TriangulateShaded(outV, outIdx, triFace);
			outRanges.Clear();

			// Slots distincts : compte de presence sur 16 bits, sans allocation
			// dependant du nombre de faces. On ne peut pas se contenter de compter les
			// plages — deux plages peuvent designer le meme slot, c'est tout l'objet.
			NkVector<uint8> seen;
			uint32 distinct = 0;

			const uint32 triCount = (uint32)triFace.Size();
			for (uint32 t = 0; t < triCount; ++t) {
				const NkEmId f = triFace[t];
				const uint16 mat = (f < (NkEmId)faces.Size()) ? faces[f].material : (uint16)0;
				if ((uint32)mat >= (uint32)seen.Size()) {
					const uint32 old = (uint32)seen.Size();
					seen.Resize((uint32)mat + 1);
					for (uint32 i = old; i <= (uint32)mat; ++i)
						seen[i] = 0;
				}
				if (!seen[mat]) {
					seen[mat] = 1;
					++distinct;
				}
				// Prolonge la plage courante si l'index n'a pas change, sinon en ouvre
				// une neuve a la position courante du tampon d'indices.
				if (outRanges.Size() > 0 && outRanges[(uint32)outRanges.Size() - 1].material == mat) {
					outRanges[(uint32)outRanges.Size() - 1].indexCount += 3;
				} else {
					SubMeshRange r;
					r.material = mat;
					r.firstIndex = t * 3;
					r.indexCount = 3;
					outRanges.PushBack(r);
				}
			}
			if (outDistinctSlots)
				*outDistinctSlots = distinct;
		}

		// Regle de Blender : une face n'est affectee que si TOUS ses coins sont
		// selectionnes (cf. la declaration pour le pourquoi). Un sommet ne porte
		// jamais de materiau.
		uint32 NkEditMesh::AssignMaterialToSelectedFaces(uint16 slot) {
			RefreshFaceSel();
			const bool fsel = faceSelOk;
			uint32 n = 0;
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				if (loop.Size() < 3)
					continue; // une arete fil n'est pas une surface : pas de materiau
				bool all = true;
				for (uint32 k = 0; k < (uint32)loop.Size(); ++k) {
					if (loop[k] >= (NkEmId)verts.Size() || !verts[loop[k]].sel) {
						all = false;
						break;
					}
				}
				// ⚠ CETTE LECTURE EXISTAIT ET NE POUVAIT RIEN LIRE : `faces[f].sel`
				// n'etait ecrit nulle part dans le moteur. Le commentaire disait deja
				// la bonne regle -- « en mode face, c'est `sel` de la face qui porte
				// l'intention, pas celui de ses coins » -- et personne ne la posait.
				// Maintenant qu'elle est posee, elle REMPLACE la deduction au lieu de
				// s'y ajouter : sinon deux faces opposees en peindraient six.
				if (fsel ? (faces[f].sel != 0) : all) {
					faces[f].material = slot;
					++n;
				}
			}
			return n;
		}

		void NkEditMesh::ToPolygons(NkVector<NkVertex3D> &ov, NkVector<uint32> &ofaceStart,
									NkVector<uint32> &ofaceVerts, NkVector<NkEditMesh::FaceAttrib> *ofaceAttrib) const {
			ov.Resize((uint32)verts.Size());
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i) {
				NkVertex3D nv{};
				nv.pos = verts[i].pos;
				nv.normal = verts[i].normal;
				// Tangente STOCKEE si elle est utilisable, sinon repli construit a
				// partir de la normale (sommets NES d'une operation d'edition, qui
				// n'en portent pas encore).
				nv.tangent = (verts[i].tangent.Dot(verts[i].tangent) > 1e-12f) ? verts[i].tangent
																			   : NkEmOrthoTangent(verts[i].normal);
				nv.uv = verts[i].uv;
				nv.uv2 = verts[i].uv2;
				nv.color = verts[i].color;
				ov[i] = nv;
			}
			ofaceStart.Clear();
			ofaceVerts.Clear();
			if (ofaceAttrib)
				ofaceAttrib->Clear();
			ofaceStart.PushBack(0);
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				// >= 2 : les « faces » à 2 sommets sont des ARÊTES FIL (extrusion de sommet,
				// façon Blender). Elles ne produisent pas de surface (Triangulate les ignore)
				// mais doivent survivre à l'aller-retour polygones (sinon elles disparaissent
				// dès la commande d'édition suivante).
				if (loop.Size() < 2)
					continue;
				for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
					ofaceVerts.PushBack(loop[k]);
				ofaceStart.PushBack((uint32)ofaceVerts.Size());
				// Emis DANS LA MEME BOUCLE et sous les memes `continue` que
				// ofaceStart : c'est ce qui garantit l'alignement des deux tableaux.
				// Les remplir separement en reparcourant `faces` reintroduirait
				// exactement le decalage que ce transport existe pour eviter (les
				// faces mortes et les aretes fil ne sont pas emises).
				// ⚠ MATERIAU ET OMBRAGE PARTENT ENSEMBLE, dans UNE seule entree. Les
				// emettre dans deux tableaux paralleles obligerait chaque operation a
				// repondre deux fois a « de quelle face vient cette face ? », et deux
				// reponses finissent par diverger sans qu'aucune erreur ne se declenche.
				if (ofaceAttrib) {
					FaceAttrib a;
					a.material = faces[f].material;
					a.smooth = faces[f].smooth;
					a.sel = faces[f].sel;
					a.stroke = faces[f].stroke;
					a.origine = faces[f].origine; // R32 : l'adresse suit la meme parente
					ofaceAttrib->PushBack(a);
				}
			}
		}

		// ── SONDE DE PHASES DE L'ENTONNOIR ──────────────────────────────────────
		// `BuildFromPolygons` est traverse par TOUTE operation d'edition. Ces trois
		// compteurs disent ou partent ses millisecondes, et surtout `appels` sert de
		// CONTROLE POSITIF : un chemin qu'on optimise sans verifier qu'il est
		// parcouru est un chemin qu'on optimise pour rien -- nous venons de le payer
		// sur `ExtrudeSelectedFacesInPlace`, dont un commentaire de 18 lignes
		// chiffrait le cout alors qu'il n'a aucun appelant de production.
		NkEmIpPhases &NkEmIpPhasesGet() {
			static NkEmIpPhases p;
			return p;
		}

		NkEmBfpPhases &NkEmBfpPhasesGet() {
			static NkEmBfpPhases p;
			return p;
		}

		bool NkEmBfpPhasesActives() {
			static const bool on = (getenv("NK_BFP_PHASES") != nullptr);
			return on;
		}

		// ── BALAYAGE D'UN PROFIL LE LONG D'UNE POLYLIGNE ───────────────────────
		// Voir l'en-tete pour le choix du repere a ROTATION MINIMALE. Le maillage
		// est bati en polygones (quads entre deux anneaux, plus les bouchons), puis
		// remis a BuildFromPolygons : une seule porte de construction.
		bool NkEditMesh::BuildSweep(const NkVec2f *profil, uint32 np, const NkVec3f *path, uint32 nc, bool closed,
									bool bouchons, const NkVec3f *refInitiale) {
			if (!profil || !path || np < 2 || nc < 2)
				return false;
			// SENS DU CONTOUR : aire signee (lacet de Gauss). POSITIVE -> on parcourt
			// le profil a l'envers. Le sens vise est celui du cube du depot, pas celui
			// des manuels : voir l'en-tete, et le banc sweep/sens-du-profil.
			NkVector<NkVec2f> pr;
			pr.Resize(np);
			{
				float32 aire = 0.f;
				for (uint32 k = 0; k < np; ++k) {
					const NkVec2f &u = profil[k];
					const NkVec2f &v = profil[(k + 1u) % np];
					aire += u.x * v.y - v.x * u.y;
				}
				for (uint32 k = 0; k < np; ++k)
					pr[k] = aire > 0.f ? profil[np - 1u - k] : profil[k];
			}
			profil = pr.Data();
			// tangentes : differences centrees, normalisees
			NkVector<NkVec3f> T;
			T.Resize(nc);
			for (uint32 i = 0; i < nc; ++i) {
				NkVec3f t = (i == 0)		 ? (path[1] - path[0])
							: (i + 1u == nc) ? (path[nc - 1] - path[nc - 2])
											 : (path[i + 1] - path[i - 1]);
				const float32 l = sqrtf(t.x * t.x + t.y * t.y + t.z * t.z);
				T[i] = l > 1e-9f ? NkVec3f{t.x / l, t.y / l, t.z / l} : NkVec3f{0.f, 0.f, 1.f};
			}
			// repere initial : celui qu'on demande, sinon un vecteur non colineaire a T0
			NkVec3f r{0.f, 1.f, 0.f};
			if (fabsf(T[0].y) > 0.9f)
				r = {1.f, 0.f, 0.f};
			if (refInitiale) {
				const NkVec3f &q = *refInitiale;
				const float32 d = q.x * T[0].x + q.y * T[0].y + q.z * T[0].z;
				const NkVec3f o{q.x - d * T[0].x, q.y - d * T[0].y, q.z - d * T[0].z};
				if (o.x * o.x + o.y * o.y + o.z * o.z > 1e-6f)
					r = o; // normalise juste apres, avec l'autre cas
			}
			{
				const float32 d = r.x * T[0].x + r.y * T[0].y + r.z * T[0].z;
				r = {r.x - d * T[0].x, r.y - d * T[0].y, r.z - d * T[0].z};
				const float32 l = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z);
				r = {r.x / l, r.y / l, r.z / l};
			}
			NkVector<NkVertex3D> V;
			NkVector<uint32> faceStart, faceVerts;
			V.Resize(np * nc);
			for (uint32 i = 0; i < nc; ++i) {
				if (i > 0) {
					// DOUBLE REFLEXION : deux reflexions transportent le repere sans
					// torsion parasite (Wang 2008). C'est trois produits scalaires.
					const NkVec3f v1 = path[i] - path[i - 1];
					const float32 c1 = v1.x * v1.x + v1.y * v1.y + v1.z * v1.z;
					NkVec3f rL = r, tL = T[i - 1];
					if (c1 > 1e-18f) {
						const float32 k1 = 2.f * (v1.x * r.x + v1.y * r.y + v1.z * r.z) / c1;
						rL = {r.x - k1 * v1.x, r.y - k1 * v1.y, r.z - k1 * v1.z};
						const float32 k2 = 2.f * (v1.x * T[i - 1].x + v1.y * T[i - 1].y + v1.z * T[i - 1].z) / c1;
						tL = {T[i - 1].x - k2 * v1.x, T[i - 1].y - k2 * v1.y, T[i - 1].z - k2 * v1.z};
					}
					const NkVec3f v2 = T[i] - tL;
					const float32 c2 = v2.x * v2.x + v2.y * v2.y + v2.z * v2.z;
					if (c2 > 1e-18f) {
						const float32 k3 = 2.f * (v2.x * rL.x + v2.y * rL.y + v2.z * rL.z) / c2;
						r = {rL.x - k3 * v2.x, rL.y - k3 * v2.y, rL.z - k3 * v2.z};
					} else
						r = rL;
					const float32 l = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z);
					if (l > 1e-9f)
						r = {r.x / l, r.y / l, r.z / l};
				}
				// binormale = T x N
				const NkVec3f b{T[i].y * r.z - T[i].z * r.y, T[i].z * r.x - T[i].x * r.z, T[i].x * r.y - T[i].y * r.x};
				for (uint32 k = 0; k < np; ++k) {
					NkVertex3D q{};
					q.pos = {path[i].x + r.x * profil[k].x + b.x * profil[k].y,
							 path[i].y + r.y * profil[k].x + b.y * profil[k].y,
							 path[i].z + r.z * profil[k].x + b.z * profil[k].y};
					q.normal = r;
					q.tangent = T[i];
					q.uv = {(float32)k / (float32)(np - 1), (float32)i / (float32)(nc - 1)};
					q.color = 0xFFFFFFFFu;
					V[i * np + k] = q;
				}
			}
			faceStart.PushBack(0u);
			const uint32 nSeg = closed ? np : np - 1u;
			for (uint32 i = 0; i + 1u < nc; ++i)
				for (uint32 k = 0; k < nSeg; ++k) {
					const uint32 k2 = (k + 1u) % np;
					const uint32 a = i * np + k, b2 = i * np + k2, c = (i + 1u) * np + k2, d = (i + 1u) * np + k;
					faceVerts.PushBack(a);
					faceVerts.PushBack(b2);
					faceVerts.PushBack(c);
					faceVerts.PushBack(d);
					faceStart.PushBack((uint32)faceVerts.Size());
				}
			if (closed && bouchons) {
				for (uint32 k = 0; k < np; ++k)
					faceVerts.PushBack(np - 1u - k); // premier anneau, sens inverse
				faceStart.PushBack((uint32)faceVerts.Size());
				for (uint32 k = 0; k < np; ++k)
					faceVerts.PushBack((nc - 1u) * np + k);
				faceStart.PushBack((uint32)faceVerts.Size());
			}
			BuildFromPolygons(V.Data(), (uint32)V.Size(), faceStart.Data(), (uint32)faceStart.Size() - 1u,
							  faceVerts.Data(), nullptr);
			RecomputeNormals();
			return true;
		}

		void NkEditMesh::BuildFromPolygons(const NkVertex3D *v, uint32 vc, const uint32 *faceStart, uint32 faceCount,
										   const uint32 *faceVerts, const FaceAttrib *faceAttrib) {
			Clear();
			verts.Resize(vc);
			for (uint32 i = 0; i < vc; ++i) {
				verts[i].pos = v[i].pos;
				verts[i].normal = v[i].normal;
				verts[i].uv = v[i].uv;
				// Attributs TRANSPORTES tels quels : ils ne servent pas a l'edition
				// topologique, mais sans eux l'aller-retour n'est pas une identite
				// (le repere tangent serait reinvente a la sortie) — cf. struct Vert.
				verts[i].tangent = v[i].tangent;
				verts[i].uv2 = v[i].uv2;
				verts[i].color = v[i].color;
				verts[i].hedge = NK_EM_INVALID;
				verts[i].sel = 0;
			}
			for (uint32 f = 0; f < faceCount; ++f) {
				const uint32 s = faceStart[f], e = faceStart[f + 1], n = e - s;
				if (n < 2)
					continue; // n == 2 => ARÊTE FIL (cf. ToPolygons)
				const NkEmId h0 = (NkEmId)hedges.Size();
				for (uint32 k = 0; k < n; ++k) {
					Hedge he;
					he.origin = faceVerts[s + k];
					he.next = h0 + ((k + 1) % n);
					he.face = (NkEmId)faces.Size();
					he.alive = 1;
					hedges.PushBack(he);
					if (verts[faceVerts[s + k]].hedge == NK_EM_INVALID)
						verts[faceVerts[s + k]].hedge = h0 + k;
				}
				Face fc;
				fc.hedge = h0;
				fc.alive = 1;
				// Indexe par `f`, l'index de la face D'ENTREE — pas par faces.Size().
				// Les deux different des qu'une face d'entree est sautee ci-dessus, et
				// c'est exactement le decalage silencieux qu'on cherche a eviter.
				if (faceAttrib) {
					fc.material = faceAttrib[f].material;
					// OMBRAGE HERITE DE LA FACE MERE (arbitrage 2026-08-22), et par la
					// MEME table de parente que le materiau. Il retombait a 0 ici :
					// BuildFromIndexed le RE-DEDUIT des normales des coins, mais ce
					// chemin-ci n'a pas de normales de coin a interroger — il n'a que
					// la parente, et elle etait ignoree.
					fc.smooth = faceAttrib[f].smooth;
					// L'INTENTION SURVIT A L'ALLER-RETOUR, par la meme table de parente. Une
					// face neuve qui herite de sa mere herite donc aussi de son etat choisi :
					// le capuchon d'une extrusion reste selectionne, comme dans Blender.
					fc.sel = faceAttrib[f].sel;
					// LE TRAIT SUIT LA MEME PARENTE. Sans cette ligne il serait un attribut
					// « qui survit » seulement aux operations passant par un AUTRE chemin --
					// la distinction que ce fichier a deja payee sur `smooth`, et qui ne se
					// voit pas tant qu'on ne l'exerce pas.
					fc.stroke = faceAttrib[f].stroke;
					fc.origine = faceAttrib[f].origine; // R32 : meme parente que le trait
				}
				faces.PushBack(fc);
			}
			// ── SONDE DE PHASES DE L'ENTONNOIR (NK_BFP_PHASES=1) ────────────────
			// CE CHEMIN-CI est celui que TOUTE operation d'edition traverse (16
			// operateurs, 26 appels). Il ne faut pas le confondre avec celui que
			// chiffre le commentaire d'ExtrudeSelectedFaces : celui-la porte sur
			// `ExtrudeSelectedFacesInPlace`, qui n'a AUCUN appelant de production.
			// Un commentaire mesure sur un chemin mort reste un commentaire sur un
			// chemin mort -- d'ou cette sonde-ci, sur le chemin vivant.
			// Elle sert AUSSI de controle positif : si le compteur reste a zero
			// pendant qu'on edite, c'est que ce n'est pas par ici qu'on passe.
			NkEmBfpPhases &ph = NkEmBfpPhasesGet();
			const bool phOn = NkEmBfpPhasesActives();
			NkChrono chT;
			LinkTwins();
			if (phOn) {
				ph.msLinkTwins += chT.Elapsed().ToMilliseconds();
				chT = NkChrono();
			}
			// ⚠️ LA COUCHE D'ARETES DE PREMIERE CLASSE, RECONSTRUITE ICI.
			// Sans cette ligne, TOUTE operation d'edition sortait avec une table
			// d'aretes VIDE -- et, bien plus grave, avec `canonOf` VIDE :
			//     au repos            table=960  canonOf=561
			//     apres subdivision   table=0    canonOf=0
			// Or `VertOwner()` retombe sur l'INDICE BRUT tant que `canonOf` est
			// vide (cf. la note de VertOwner, plus haut dans l'en-tete), et aucun
			// indice brut ne repond a une question topologique. Toute adjacence
			// calculee apres une operation travaillait donc sur une identite NON
			// SOUDEE, en silence. Le « 0 arete » du panneau n'etait que le symptome
			// visible d'une couche topologique absente.
			//
			// POURQUOI ICI, ET NULLE PART AILLEURS : 18 operations reconstruisent le
			// maillage et TOUTES entonnent dans cette fonction. Un appel ici en
			// couvre dix-huit ; un appel par operation serait dix-huit occasions
			// d'en oublier une. C'est deja ce que fait sa soeur `BuildFromIndexed`,
			// et l'ecart entre les deux ETAIT le defaut.
			//
			// COUT MESURE EN APPARIE (meme binaire, 7 runs, dispersion d'un run
			// isole : 93 %) : mediane 2,651 -> 3,603 ms sur une subdivision de
			// sphere, soit +36 %. Ce n'est PAS gratuit : `RebuildEdges` est un
			// parcours SEPARE, pas une fusion dans la boucle ci-dessus.
			// ⚠️ ET C'EST ASSUME : une identite topologique absente est un defaut de
			// CORRECTION, pas de performance -- 0,95 ms sur un geste manuel ne se
			// sent pas, une adjacence fausse se sent plus tard et sans rien lever.
			//
			// ⚠️ CET APPEL EST FAIT POUR MOURIR D'INANITION. Le modele vise est celui
			// de Blender : en edition le maillage est VIVANT et les operateurs le
			// MUTENT -- ils creent leurs aretes au passage, comme le font deja
			// `AddWireEdge` et `ExtrudeSelectedFacesInPlace`. Chaque operation
			// migree cesse de passer par ici ; le jour ou la derniere aura migre,
			// cette ligne n'aura plus d'appelant. On ne la supprime pas d'un coup.
			RebuildEdges();
			if (phOn) {
				ph.msRebuildEdges += chT.Elapsed().ToMilliseconds();
				chT = NkChrono();
			}
			RecomputeNormals();
			if (phOn) {
				ph.msRecomputeNormals += chT.Elapsed().ToMilliseconds();
				ph.calls++;
			}
		}

		// =====================================================================
		// COUCHE DE COMMANDES D'ÉDITION — ops paramétrées sur la sélection interne
		// (Vert::sel). Portées depuis Demo3D_*HE : logique topologique PURE (pas de
		// dépendance UI/GPU). L'appelant régénère le rendu (Triangulate) ensuite.
		// =====================================================================

		// -- LE TRAIT : QUATRE PORTES, ET UNE SEULE FACON DE DIRE OU IL EST ----
		// Le centre de la face est calcule ICI et nulle part ailleurs : deux
		// definitions du « centre » (moyenne des sommets contre barycentre d'aire)
		// donneraient deux traits differents pour le meme geste, et la difference
		// ne se verrait que sur les n-gons irreguliers.
		static NkVec3f EM_FaceCentre(const NkEditMesh &m, NkEmId f) {
			NkVector<NkEmId> lp;
			m.GetFaceVerts(f, lp);
			NkVec3f c{0.f, 0.f, 0.f};
			if (lp.Size() == 0)
				return c;
			for (uint32 k = 0; k < (uint32)lp.Size(); ++k)
				c = c + m.verts[lp[k]].pos;
			return c * (1.f / (float32)lp.Size());
		}

		uint32 NkEditMesh::TraceStroke(const NkVec3f &point, float32 radius, uint8 numero) {
			//   RAYON NUL OU NEGATIF = RIEN, ET ON LE DIT PAR LE RETOUR. Marquer la
			//   face la plus proche « pour faire quelque chose » ferait apparaitre un
			//   trait la ou le geste n'a rien touche.
			if (radius <= 0.f || numero == 0u)
				return 0u;
			const float32 r2 = radius * radius;
			uint32 n = 0u;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				const NkVec3f c = EM_FaceCentre(*this, (NkEmId)f);
				const NkVec3f d = c - point;
				if (d.x * d.x + d.y * d.y + d.z * d.z > r2)
					continue;
				//     ADDITIF : on n'efface pas ce qu'un tampon precedent a pose. C'est ce
				//     qui permet de DESSINER un trait en plusieurs touches.
				faces[f].stroke = numero;
				++n;
			}
			return n;
		}

		uint32 NkEditMesh::EraseStroke(uint8 numero) {
			uint32 n = 0u;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive || faces[f].stroke == 0u)
					continue;
				if (numero != 0u && faces[f].stroke != numero)
					continue;
				faces[f].stroke = 0u;
				++n;
			}
			return n;
		}

		uint32 NkEditMesh::CountStroke(uint8 numero) const {
			uint32 n = 0u;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f)
				if (faces[f].alive && faces[f].stroke == numero)
					++n;
			return n;
		}

		uint32 NkEditMesh::CountInnerStroke(uint8 numero) const {
			if (numero == 0u)
				return 0u;
			uint32 n = 0u;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive || faces[f].stroke != numero)
					continue;
				// Le tour de la face : chaque demi-arete a une jumelle, donc une voisine.
				const NkEmId h0 = faces[f].hedge;
				if (h0 == NK_EM_INVALID)
					continue;
				bool toutes = true;
				NkEmId h = h0;
				uint32 guard = 0u;
				do {
					const NkEmId t = hedges[h].twin;
					// UN BORD COMPTE COMME UNE VOISINE ABSENTE : la face n'est pas
					// interieure. C'est le cas d'une surface ouverte, et l'ignorer
					// ferait passer un trait de bord pour un trait solide.
					if (t == NK_EM_INVALID || hedges[t].face == NK_EM_INVALID || !faces[hedges[t].face].alive ||
						faces[hedges[t].face].stroke != numero) {
						toutes = false;
						break;
					}
					h = hedges[h].next;
				} while (h != h0 && ++guard < 64u);
				if (toutes)
					++n;
			}
			return n;
		}

		uint32 NkEditMesh::SelectStroke(uint8 numero) {
			//   LA SELECTION PRECEDENTE EST REMPLACEE, PAS COMPLETEE. « Creuse ici »
			//   designe le trait, pas le trait PLUS ce qui trainait d'avant -- un
			//   verbe qui s'appliquerait en plus a une ancienne selection ferait des
			//   degats loin du geste, et c'est le genre de surprise qu'on ne relie
			//   jamais a sa cause.
			uint32 n = 0u;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				const bool within = (faces[f].stroke == numero);
				faces[f].sel = within ? 1u : 0u;
				if (within)
					++n;
			}
			//   LES SOMMETS SUIVENT LES FACES : les operations lisent la selection de
			//   sommets (`LoopCutFromSelectedEdge` cherche une arete dont les DEUX
			//   extremites sont choisies). Poser `sel` sur les faces sans le propager
			//   donnerait une selection visible qu'aucun verbe ne verrait.
			for (uint32 v = 0; v < (uint32)verts.Size(); ++v)
				verts[v].sel = 0u;
			NkVector<NkEmId> lp;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive || faces[f].stroke != numero)
					continue;
				lp.Clear();
				GetFaceVerts((NkEmId)f, lp);
				for (uint32 k = 0; k < (uint32)lp.Size(); ++k)
					verts[lp[k]].sel = 1u;
			}
			return n;
		}
	} // namespace renderer
} // namespace nkentseu
