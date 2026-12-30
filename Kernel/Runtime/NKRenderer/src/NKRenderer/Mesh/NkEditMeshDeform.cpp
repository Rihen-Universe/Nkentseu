/**
 * @file NkEditMeshDeform.cpp
 * @brief NkEditMesh : mise en sphère, gonflement, et transfert des masques.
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
		// HISTORIQUE UNDO/REDO (mémento : snapshots complets de NkEditMesh)
		// =====================================================================

		// Empile un snapshot en respectant le plafond (retire le plus ancien si dépassé).
		static void EM_PushCapped(NkVector<NkEditMesh> &stack, const NkEditMesh &m, uint32 limit) {
			stack.PushBack(m);
			while ((uint32)stack.Size() > limit) { // retire le plus ancien (décalage)
				for (uint32 i = 1; i < (uint32)stack.Size(); ++i)
					stack[i - 1] = stack[i];
				stack.Resize((uint32)stack.Size() - 1);
			}
		}

		void NkEditHistory::Clear() {
			mUndo.Clear();
			mRedo.Clear();
		}

		void NkEditHistory::Commit(const NkEditMesh &preState) {
			EM_PushCapped(mUndo, preState, mLimit);
			mRedo.Clear(); // nouvelle branche -> redo invalidé
		}

		bool NkEditHistory::Undo(NkEditMesh &mesh) {
			if (mUndo.Empty())
				return false;
			mRedo.PushBack(mesh);					// sauve l'état courant pour redo
			mesh = mUndo[(uint32)mUndo.Size() - 1]; // restaure le précédent
			mUndo.Resize((uint32)mUndo.Size() - 1);
			return true;
		}

		bool NkEditHistory::Redo(NkEditMesh &mesh) {
			if (mRedo.Empty())
				return false;
			mUndo.PushBack(mesh);
			mesh = mRedo[(uint32)mRedo.Size() - 1];
			mRedo.Resize((uint32)mRedo.Size() - 1);
			return true;
		}

		// =====================================================================
		// COMMANDE D'ÉDITION SÉRIALISABLE — pose la sélection puis dispatch l'op.
		// C'est ce qui rend la couche de commandes SCRIPTABLE (modificateurs + IA).
		// =====================================================================
		// =====================================================================
		// TO SPHERE / SHRINK-FATTEN — deformations RADIALES (façon Blender)
		// =====================================================================
		// Toutes deux operent sur l'IDENTITE SOUDEE (BuildVertexMerge) : les copies
		// coincidentes d'un meme coin recoivent EXACTEMENT le meme deplacement, sinon
		// la soudure (donc les jumeaux de demi-aretes) serait rompue au premier appel.
		bool NkEditMesh::ToSphereSelected(const NkToSphereParams &p) {
			RefreshFaceSel(); // sa boucle sur les faces lit FaceIsSelected
			const uint32 nv = (uint32)verts.Size();
			if (nv == 0 || fabsf(p.factor) < 1e-6f)
				return false;
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			NkVector<NkVec3f> target;
			NkVector<uint32> hits;
			target.Resize(nv);
			hits.Resize(nv);
			for (uint32 i = 0; i < nv; ++i) {
				target[i] = {0.f, 0.f, 0.f};
				hits[i] = 0;
			}
			if (!p.individual) {
				// RAYON MOYEN : moyenne des distances au centre, comptee UNE fois par
				// sommet soude (sinon les coins dupliques pesent 3x et le rayon derive).
				float64 sum = 0.0;
				uint32 cnt = 0;
				NkVector<uint8> seen;
				seen.Resize(nv);
				for (uint32 i = 0; i < nv; ++i)
					seen[i] = 0;
				for (uint32 i = 0; i < nv; ++i) {
					if (!verts[i].sel)
						continue;
					const uint32 cv = canon[i];
					if (seen[cv])
						continue;
					seen[cv] = 1;
					sum += (float64)(verts[i].pos - p.center).Len();
					cnt++;
				}
				if (cnt == 0)
					return false;
				const float32 R = (float32)(sum / (float64)cnt);
				for (uint32 i = 0; i < nv; ++i) {
					if (!verts[i].sel)
						continue;
					const NkVec3f d = verts[i].pos - p.center;
					const float32 l = d.Len();
					if (l < 1e-8f)
						continue;
					target[i] = p.center + d * (R / l);
					hits[i] = 1;
				}
			} else {
				// PAR ILOT : chaque face entierement selectionnee est spherisee autour de
				// SON barycentre ; un sommet partage prend la MOYENNE de ses cibles.
				NkVector<NkEmId> loop;
				NkVector<NkVec3f> acc;
				NkVector<uint32> acn;
				acc.Resize(nv);
				acn.Resize(nv);
				for (uint32 i = 0; i < nv; ++i) {
					acc[i] = {0.f, 0.f, 0.f};
					acn[i] = 0;
				}
				for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
					if (!faces[f].alive || !FaceIsSelected(f))
						continue;
					loop.Clear();
					GetFaceVerts(f, loop);
					const uint32 fn = (uint32)loop.Size();
					if (fn < 3)
						continue;
					NkVec3f fc = {0.f, 0.f, 0.f};
					for (uint32 k = 0; k < fn; ++k)
						fc = fc + verts[loop[k]].pos;
					fc = fc * (1.f / (float32)fn);
					float64 sum = 0.0;
					for (uint32 k = 0; k < fn; ++k)
						sum += (float64)(verts[loop[k]].pos - fc).Len();
					const float32 R = (float32)(sum / (float64)fn);
					for (uint32 k = 0; k < fn; ++k) {
						const uint32 vi = canon[loop[k]];
						const NkVec3f d = verts[loop[k]].pos - fc;
						const float32 l = d.Len();
						if (l < 1e-8f)
							continue;
						acc[vi] = acc[vi] + (fc + d * (R / l));
						acn[vi]++;
					}
				}
				for (uint32 i = 0; i < nv; ++i) {
					const uint32 cv = canon[i];
					if (!verts[i].sel || acn[cv] == 0)
						continue;
					target[i] = acc[cv] * (1.f / (float32)acn[cv]);
					hits[i] = 1;
				}
			}
			bool changed = false;
			for (uint32 i = 0; i < nv; ++i) {
				if (!hits[i])
					continue;
				const NkVec3f np = verts[i].pos + (target[i] - verts[i].pos) * p.factor;
				if ((np - verts[i].pos).Len() > 1e-7f)
					changed = true;
				verts[i].pos = np;
			}
			if (changed)
				RecomputeNormals();
			return changed;
		}

		bool NkEditMesh::ShrinkFattenSelected(const NkShrinkFattenParams &p) {
			const uint32 nv = (uint32)verts.Size();
			const uint32 nf = (uint32)faces.Size();
			if (nv == 0 || fabsf(p.offset) < 1e-7f)
				return false;
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			// Normale par sommet SOUDE = somme des normales de face NON normalisees
			// (donc ponderees par l'aire), accumulee sur le representant du groupe.
			NkVector<NkVec3f> acc;
			acc.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				acc[i] = {0.f, 0.f, 0.f};
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < nf; ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				if (loop.Size() < 3)
					continue;
				const NkVec3f n = NkEmFaceCross(verts[loop[0]].pos, verts[loop[1]].pos, verts[loop[2]].pos);
				for (uint32 k = 0; k < (uint32)loop.Size(); ++k) {
					const uint32 cv = canon[loop[k]];
					acc[cv] = acc[cv] + n;
				}
			}
			bool changed = false;
			for (uint32 i = 0; i < nv; ++i) {
				if (!verts[i].sel)
					continue;
				const NkVec3f n = acc[canon[i]];
				const float32 l = n.Len();
				if (l < 1e-10f)
					continue;
				verts[i].pos = verts[i].pos + n * (p.offset / l);
				changed = true;
			}
			if (changed)
				RecomputeNormals();
			return changed;
		}

		bool NkMeshEditCommand::Apply(NkEditMesh &m) const {
			// Rejoue la sélection enregistrée sur le maillage courant.
			for (uint32 i = 0; i < m.VertCount(); ++i)
				m.verts[i].sel = 0;
			for (uint32 k = 0; k < (uint32)selection.Size(); ++k) {
				const uint32 vi = selection[k];
				if (vi < m.VertCount())
					m.verts[vi].sel = 1;
			}
			// L'INTENTION DE FACE, SI LA COMMANDE EN PORTE UNE. Elle est posee APRES
			// la selection de sommets, parce que `SetFaceSelection` photographie cette
			// selection en meme temps que l'intention : l'ordre inverse enregistrerait
			// la selection de l'operation precedente.
			// ⚠️ VIDE = ON NE POSE RIEN, et c'est le repli qui donne aux sessions v9
			//    leur sens d'origine (deduction depuis les sommets). Poser un tableau
			//    vide reviendrait a dire « aucune face selectionnee », ce qui est une
			//    AFFIRMATION, alors que l'absence est une IGNORANCE.
			if (!faceSel.Empty())
				m.SetFaceSelection(faceSel.Data(), (uint32)faceSel.Size());
			switch (op) {
				case NkMeshEditOp::NK_MeshEditOp_Sculpt: {
					// UN COUP DE BROSSE. La commande porte TOUT ce dont le geste depend
					// (cf. NkSculptCmdParams) : rien n'est relu depuis un fichier de
					// brosse a l'execution, donc rejouer la session reproduit le geste
					// qui a ete fait, et non celui que la brosse est devenue depuis.
					if (sculptPoints.Empty())
						return false;
					NkBrushDesc d;
					d.radius = sculpt.radius;
					d.strength = sculpt.strength;
					d.hardness = sculpt.hardness;
					d.dir = sculpt.dir;
					d.falloff = (NkSculptFalloffKind)sculpt.falloff;
					d.op = (NkSculptOp)sculpt.primitive;
					d.valid = true;
					NkVector<NkSculptPoint> pts;
					pts.Resize((uint32)sculptPoints.Size());
					for (uint32 k = 0; k < (uint32)sculptPoints.Size(); ++k) {
						pts[k].pos = sculptPoints[k];
						pts[k].normal = (k < (uint32)sculptNormals.Size()) ? sculptNormals[k] : NkVec3f{0.f, 1.f, 0.f};
						pts[k].radius = sculpt.radius;
						pts[k].pressure = 1.f;
					}
					// LA SYMETRIE DEPLIE LE TRAIT AVANT QU'IL NE PARTE. Une seule
					// primitive, un seul chemin de deformation : ce sont les TAMPONS
					// qui se multiplient, pas le code. Et la couture est traitee la ou
					// elle se voit (cf. NkSculptExpandSymmetry).
					NkVector<NkSculptPoint> ptsSym;
					const bool aSym = (sculpt.symX || sculpt.symY || sculpt.symZ);
					if (aSym)
						NkSculptExpandSymmetry(pts.Data(), (uint32)pts.Size(), sculpt.symX, sculpt.symY, sculpt.symZ,
											   ptsSym);
					const NkSculptApply r = aSym ? NkSculptApplyStroke(m, d, ptsSym.Data(), (uint32)ptsSym.Size())
												 : NkSculptApplyStroke(m, d, pts.Data(), (uint32)pts.Size());
					// ⚠️ `applied` EST FAUX QUAND RIEN N'A BOUGE, et c'est ce que
					//    Demo3D_ApplyCmd attend pour ne pas commiter un undo vide : un
					//    trait hors du maillage ne doit pas laisser une etape d'annulation
					//    qui ne defait rien.
					return r.applied;
				}
				case NkMeshEditOp::NK_MeshEditOp_Sculpt_Transform: {
					// L'OUTIL TRANSFORM DE SCULPTURE. Il agit sur la partie NON
					// MASQUEE -- c'est le premier consommateur du masque.
					//
					// ⚠️ LE POIDS INTERPOLE, IL NE SEUILLE PAS. p' = p + (M·p - p) x
					//    (1 - masque) : un masque a 0,5 laisse passer la moitie du
					//    deplacement. Seuiller ferait apparaitre une marche la ou le
					//    masque a justement ete degrade.
					//
					// ⚠️ SANS MASQUE, IL DEPLACE TOUT, et c'est Blender : « la partie
					//    non masquee » d'un maillage sans masque, c'est le maillage.
					const uint32 vc = m.VertCount();
					if (vc == 0)
						return false;
					const NkSculptTransformParams &T = sculptXform;
					const float32 kD2R = 0.017453292f;
					const NkMat4f R = NkMat4f::RotationZ(NkAngle::FromRad(T.rotDeg.z * kD2R)) *
									  NkMat4f::RotationY(NkAngle::FromRad(T.rotDeg.y * kD2R)) *
									  NkMat4f::RotationX(NkAngle::FromRad(T.rotDeg.x * kD2R));
					const NkMat4f S = NkMat4f::Scale(T.scale);
					// La matrice du gizmo fait autorite quand elle est la : le geste
					// enregistre est ALORS exactement celui qui a ete vu.
					const NkMat4f M = T.hasMatrix ? T.matrix : (NkMat4f::Translate(T.translate) * R * S);
					// La reflexion d'un axe : S·M·S. On la compose pour chaque axe
					// symetrise, donc jusqu'a huit combinaisons -- exactement les
					// huit octants que Blender traite.
					auto refl = [](const NkMat4f &mm, int32 axe) {
						NkVec3f d{1.f, 1.f, 1.f};
						if (axe == 0)
							d.x = -1.f;
						else if (axe == 1)
							d.y = -1.f;
						else
							d.z = -1.f;
						const NkMat4f F = NkMat4f::Scale(d);
						return F * mm * F;
					};
					uint32 bouges = 0;
					for (uint32 i = 0; i < vc; ++i) {
						// MEME porte de mutation que les brosses : un seul `getenv`, deux sites.
						const float32 free = NkSculptMaskIgnored() ? 1.f : (1.f - m.MaskAt(i));
						if (free <= 0.f)
							continue; // entierement protege : pas un octet
						const NkVec3f p = m.verts[i].pos;
						const NkVec3f rel = p - T.pivot;
						// ⚠️ LE SOMMET POSE SUR LE PLAN DE SYMETRIE APPARTIENT AUX DEUX
						//    COTES. Premiere version : il suivait le cote positif (le
						//    test etait `< 0`). Mesure : sur un cube symetrise en X,
						//    l'anneau x = 0 partait de +0,5 pendant que ses voisins a
						//    x = -epsilon partaient de -0,5 -- le maillage se DECHIRAIT
						//    exactement sur la couture, la ou la symetrie devait le
						//    souder. On MOYENNE donc les transformations applicables :
						//    pour une translation le long de X, la moyenne vaut zero, et
						//    l'anneau reste sur le plan. C'est ce que fait Blender.
						const float32 kEps = 1e-6f;
						NkVec3f sum{0.f, 0.f, 0.f};
						uint32 nCombi = 0;
						for (int32 cx = 0; cx < 2; ++cx) {
							if (cx == 1 && !(T.symX && rel.x <= kEps))
								continue;
							if (cx == 0 && T.symX && rel.x < -kEps)
								continue;
							for (int32 cy = 0; cy < 2; ++cy) {
								if (cy == 1 && !(T.symY && rel.y <= kEps))
									continue;
								if (cy == 0 && T.symY && rel.y < -kEps)
									continue;
								for (int32 cz = 0; cz < 2; ++cz) {
									if (cz == 1 && !(T.symZ && rel.z <= kEps))
										continue;
									if (cz == 0 && T.symZ && rel.z < -kEps)
										continue;
									NkMat4f Mv = M;
									if (cx == 1)
										Mv = refl(Mv, 0);
									if (cy == 1)
										Mv = refl(Mv, 1);
									if (cz == 1)
										Mv = refl(Mv, 2);
									sum = sum + (T.pivot + (Mv * rel));
									++nCombi;
								}
							}
						}
						if (nCombi == 0)
							continue;
						const NkVec3f q = sum * (1.f / (float32)nCombi);
						const NkVec3f d = (q - p) * free;
						if (d.x == 0.f && d.y == 0.f && d.z == 0.f)
							continue;
						m.verts[i].pos = p + d;
						++bouges;
					}
					if (bouges == 0)
						return false;
					m.RecomputeNormals();
					return true;
				}
				case NkMeshEditOp::NK_MeshEditOp_Mask_All: {
					// LE MASQUE EN BLOC. Rend VRAI seulement si quelque chose a CHANGE :
					// `Demo3D_ApplyCmd` s'en sert pour ne pas commiter une etape
					// d'annulation qui ne defait rien -- « tout demasquer » sur un
					// maillage deja libre ne doit pas remplir la pile.
					// ⚠️ LE TEMOIN EST LA SOMME, PAS LE COMPTE. Deux masques differents
					//    peuvent avoir le meme nombre de sommets masques ; ils n'ont pas
					//    la meme somme. Et l'EXISTENCE du tableau compte aussi : liberer
					//    la memoire est un changement, meme quand la somme valait deja 0.
					const bool avaitTableau = m.MaskExists();
					const float32 before = m.MaskSum();
					if (maskAll.mode == 1u)
						m.MaskFillAll(maskAll.weights);
					else if (maskAll.mode == 2u)
						m.MaskInvert();
					else
						m.MaskClearAll();
					return (m.MaskExists() != avaitTableau) || (m.MaskSum() != before);
				}
				case NkMeshEditOp::NK_MeshEditOp_Extrude:
					return m.ExtrudeSelectedFaces(extrude);
				case NkMeshEditOp::NK_MeshEditOp_Extrude_Verts:
					return m.ExtrudeSelectedVertices(extrude);
				case NkMeshEditOp::NK_MeshEditOp_Extrude_Edges:
					return m.ExtrudeSelectedEdges(extrude);
				case NkMeshEditOp::NK_MeshEditOp_Delete:
					return m.DeleteSelectedFaces();
				case NkMeshEditOp::NK_MeshEditOp_Delete_Edges:
					return m.DeleteSelectedEdges();
				case NkMeshEditOp::NK_MeshEditOp_Delete_Verts:
					return m.DeleteSelectedVerts();
				case NkMeshEditOp::NK_MeshEditOp_Merge:
					return m.MergeSelectedVerts(merge);
				case NkMeshEditOp::NK_MeshEditOp_Make_Face:
					// F facon Blender : la MEME touche cree une ARETE avec deux sommets
					// selectionnes, et une FACE a partir de trois. Cette bascule est le
					// comportement de Blender, pas une commodite : avec deux sommets il
					// n'y a pas de face a creer, il y a un segment.
					// C'est ce que l'ancienne structure ne savait pas faire (une arete
					// n'existait qu'a travers ses faces) — cf. Edge / AddWireEdge.
					if (m.MakeEdgeFromSelected())
						return true;
					return m.MakeFaceFromSelected();
				case NkMeshEditOp::NK_MeshEditOp_Subdivide:
					return m.SubdivideSelectedFaces(subdiv);
				case NkMeshEditOp::NK_MeshEditOp_Loop_Cut:
					return m.LoopCutFromSelectedEdge(loopcut);
				case NkMeshEditOp::NK_MeshEditOp_Bisect:
					return m.BisectByPlane(planePoint, planeNormal, bisectXform);
				case NkMeshEditOp::NK_MeshEditOp_Bevel:
					return m.BevelSelected(bevel);
				case NkMeshEditOp::NK_MeshEditOp_Inset:
					return m.InsetSelectedFaces(inset);
				case NkMeshEditOp::NK_MeshEditOp_Edge_Split:
					return m.SplitSelectedEdges(esplit);
				case NkMeshEditOp::NK_MeshEditOp_Spin:
					return m.SpinSelected(spin, spinXform);
				case NkMeshEditOp::NK_MeshEditOp_Dissolve:
					return m.DissolveSelected(dissolve);
				case NkMeshEditOp::NK_MeshEditOp_To_Sphere:
					return m.ToSphereSelected(tosphere);
				case NkMeshEditOp::NK_MeshEditOp_Shrink_Fatten:
					return m.ShrinkFattenSelected(shrinkfatten);
				// (18/11/2026) LE NETTOYAGE : un appel chacune, la logique vit dans NkMeshNettoyage.
				case NkMeshEditOp::NK_MeshEditOp_Clean_Isolated:
					return NkEditCleanIsolated(m, isoles);
				case NkMeshEditOp::NK_MeshEditOp_Lisser_Aretes:
					return NkEditLisserAretes(m, lissage);
				case NkMeshEditOp::NK_MeshEditOp_Projeter_Surface:
					return NkEditProjeterMLS(m, projMLS);
				case NkMeshEditOp::NK_MeshEditOp_Move: {
					bool changed = false;
					for (uint32 k = 0; k < (uint32)selection.Size() && k < (uint32)moveDeltas.Size(); ++k) {
						const uint32 vi = selection[k];
						if (vi < m.VertCount()) {
							m.verts[vi].pos = m.verts[vi].pos + moveDeltas[k];
							changed = true;
						}
					}
					if (changed)
						m.RecomputeNormals();
					return changed;
				}
				default:
					return false;
			}
		}

		uint32 NkMeshEditRecorder::ReplayOnto(NkEditMesh &mesh) const {
			uint32 applied = 0;
			for (uint32 i = 0; i < (uint32)mCommands.Size(); ++i)
				if (mCommands[i].Apply(mesh))
					++applied;
			return applied;
		}
	} // namespace renderer
} // namespace nkentseu
