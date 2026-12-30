/**
 * @file NkEditMeshSelection.cpp
 * @brief NkEditMesh : sélection, composantes connexes et compactage.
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

		void NkEditMesh::SelectAll() {
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i)
				verts[i].sel = 1;
		}

		void NkEditMesh::SelectNone() {
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i)
				verts[i].sel = 0;
		}

		bool NkEditMesh::AnyVertSelected() const {
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i)
				if (verts[i].sel)
					return true;
			return false;
		}

		// ── COMPOSANTES CONNEXES ────────────────────────────────────────────────
		// Parcours en profondeur sur l'IDENTITE SOUDEE. Le cycle disque (VertEdges)
		// est deja renseigne pour TOUTE copie coincidente — RebuildEdges donne a
		// chaque copie la tranche de son representant — donc on peut partir de
		// n'importe quel indice brut sans le canoniser d'abord. Verifie dans
		// RebuildEdges AVANT d'ecrire ceci : l'inverse aurait fait mourir le
		// parcours sur place, en silence, avec un resultat qui ressemble a une
		// reponse — une composante d'un seul sommet.
		uint32 NkEditMesh::ComputeConnectedComponents(NkVector<int32> &compOf) const {
			const uint32 n = (uint32)verts.Size();
			compOf.Clear();
			compOf.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				compOf[i] = -1;
			if (n == 0)
				return 0;

			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			auto cn = [&](uint32 v) -> uint32 {
				const uint32 r = (v < (uint32)canon.Size()) ? canon[v] : v;
				return (r < n) ? r : v;
			};

			// Composante du REPRESENTANT ; les copies la recopient a la fin.
			NkVector<int32> compRep;
			compRep.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				compRep[i] = -1;

			NkVector<uint32> stack;
			NkVector<NkEmId> inc;
			uint32 count = 0;

			for (uint32 i = 0; i < n; ++i) {
				const uint32 r0 = cn(i);
				if (compRep[r0] >= 0)
					continue;
				// Nouvelle composante. Un sommet ISOLE (aucune arete) en forme une a
				// lui seul : c'est voulu — Blender traite un sommet libre comme une
				// loose part, et l'invariant de somme l'exige.
				compRep[r0] = (int32)count;
				stack.Clear();
				stack.PushBack(r0);
				while (!stack.Empty()) {
					const uint32 v = stack.Back();
					stack.PopBack();
					VertEdges(v, inc);
					for (uint32 k = 0; k < (uint32)inc.Size(); ++k) {
						const NkEmId e = inc[k];
						if (e >= (NkEmId)edges.Size() || !edges[e].alive)
							continue;
						// L'arete porte deja des indices SOUDES ; on prend l'autre bout.
						const uint32 a = cn(edges[e].v0);
						const uint32 b = cn(edges[e].v1);
						const uint32 o = (a == v) ? b : a;
						if (o < n && compRep[o] < 0) {
							compRep[o] = (int32)count;
							stack.PushBack(o);
						}
					}
				}
				++count;
			}

			for (uint32 i = 0; i < n; ++i)
				compOf[i] = compRep[cn(i)];
			return count;
		}

		bool NkEditMesh::SelectLinked(uint32 seed, bool additive) {
			const uint32 n = (uint32)verts.Size();
			if (seed >= n)
				return false;
			NkVector<int32> compOf;
			ComputeConnectedComponents(compOf);
			const int32 want = compOf[seed];
			if (want < 0)
				return false;
			bool changed = false;
			for (uint32 i = 0; i < n; ++i) {
				if (compOf[i] != want)
					continue;
				if (!verts[i].sel) {
					verts[i].selOrder = ++selCounter; // entre dans l'historique, comme un clic
					verts[i].sel = 1;
					changed = true;
				}
			}
			if (!additive)
				for (uint32 i = 0; i < n; ++i)
					if (compOf[i] != want && verts[i].sel) {
						verts[i].sel = 0;
						verts[i].selOrder = 0;
						changed = true;
					}
			return changed;
		}

		bool NkEditMesh::SelectLinkedFromSelection() {
			const uint32 n = (uint32)verts.Size();
			NkVector<int32> compOf;
			const uint32 nc = ComputeConnectedComponents(compOf);
			if (nc == 0)
				return false;
			// Quelles composantes la selection touche-t-elle deja ?
			NkVector<uint8> hit;
			hit.Resize(nc);
			for (uint32 c = 0; c < nc; ++c)
				hit[c] = 0;
			bool any = false;
			for (uint32 i = 0; i < n; ++i)
				if (verts[i].sel && compOf[i] >= 0) {
					hit[(uint32)compOf[i]] = 1;
					any = true;
				}
			// RIEN DE SELECTIONNE = ON NE FAIT RIEN. Tout selectionner serait une
			// surprise, et un geste qui surprend est un geste qu'on annule.
			if (!any)
				return false;
			bool changed = false;
			for (uint32 i = 0; i < n; ++i) {
				if (compOf[i] < 0 || !hit[(uint32)compOf[i]] || verts[i].sel)
					continue;
				verts[i].selOrder = ++selCounter;
				verts[i].sel = 1;
				changed = true;
			}
			return changed;
		}

		bool NkEditMesh::PolyFaceSelected(const NkVector<uint32> &fv, uint32 s, uint32 e) const {
			for (uint32 k = s; k < e; k++) {
				const uint32 vi = fv[k];
				if (vi >= (uint32)verts.Size() || !verts[vi].sel)
					return false;
			}
			return e > s;
		}

		// ── POSER L'INTENTION DE FACE, ET PHOTOGRAPHIER CE QUI LA JUSTIFIE ──────
		// L'editeur pousse le tableau ENTIER, comme pour les sommets. La photo se
		// prend ICI, donc APRES que l'editeur a fait redescendre l'intention sur
		// les sommets et propage aux coincidents : prise avant, elle differerait du
		// tableau des la ligne suivante et l'intention serait perimee aussitot --
		// le cablage n'aurait servi a rien, et rien ne l'aurait dit.
		void NkEditMesh::SetFaceSelection(const uint8 *flags, uint32 count) {
			const uint32 nf = (uint32)faces.Size();
			for (uint32 f = 0; f < nf; ++f)
				faces[f].sel = (f < count && flags && flags[f]) ? (uint8)1 : (uint8)0;
			faceSelSnap.Resize((uint32)verts.Size());
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i)
				faceSelSnap[i] = verts[i].sel;
			faceSelPorte = true;
			faceSelOk = true;
		}

		// L'INTENTION EST-ELLE ENCORE A JOUR ? Elle ne l'est plus des que la
		// selection de sommets a change par un autre chemin -- et alors la deduction
		// redevient la bonne reponse. Une topologie qui change invalide aussi : les
		// faces ne sont plus les memes, leur intention ne veut plus rien dire.
		void NkEditMesh::RefreshFaceSel() {
			faceSelOk = false;
			if (!faceSelPorte)
				return;
			const uint32 nv = (uint32)verts.Size();
			if ((uint32)faceSelSnap.Size() != nv)
				return;
			for (uint32 i = 0; i < nv; ++i)
				if (faceSelSnap[i] != verts[i].sel)
					return;
			faceSelOk = true;
		}

		// ── SELECTION ORDONNEE ──────────────────────────────────────────────────
		// L'ordre est deduit des TRANSITIONS, pas d'un appel par clic : l'editeur
		// pousse son tableau ENTIER a chaque synchronisation, donc seuls les
		// changements reels doivent consommer un rang.
		void NkEditMesh::SetVertSelection(const uint8 *flags, uint32 count) {
			const uint32 n = (uint32)verts.Size();
			for (uint32 i = 0; i < n; ++i) {
				const uint8 want = (flags && i < count) ? (flags[i] ? (uint8)1 : (uint8)0) : (uint8)0;
				if (want && !verts[i].sel)
					verts[i].selOrder = ++selCounter; // nouvelle entree dans l'historique
				else if (!want)
					verts[i].selOrder = 0; // deselectionne : il sort de l'historique
				verts[i].sel = want;
			}
		}

		int32 NkEditMesh::FirstSelected() const {
			int32 best = -1, fallback = -1;
			uint32 bestOrder = 0xFFFFFFFFu;
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i) {
				if (!verts[i].sel)
					continue;
				if (fallback < 0)
					fallback = (int32)i;
				const uint32 o = verts[i].selOrder;
				if (o != 0 && o < bestOrder) {
					bestOrder = o;
					best = (int32)i;
				}
			}
			// Repli sur l'indice : une selection sans rang (script, chargement) doit
			// rester operable. Refuser serait plus deroutant qu'un ordre arbitraire.
			return (best >= 0) ? best : fallback;
		}

		int32 NkEditMesh::LastSelected() const {
			int32 best = -1, fallback = -1;
			uint32 bestOrder = 0;
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i) {
				if (!verts[i].sel)
					continue;
				fallback = (int32)i;
				const uint32 o = verts[i].selOrder;
				if (o > bestOrder) {
					bestOrder = o;
					best = (int32)i;
				}
			}
			return (best >= 0) ? best : fallback;
		}

		void NkEditMesh::ApplyVertSel(const NkVector<uint8> &vsel) {
			// Reapplication a plat APRES une re-topologie : les rangs de l'ancien
			// maillage ne designent plus rien (les sommets ont change d'identite), on
			// les efface plutot que de les laisser mentir. L'ordre repartira du
			// prochain geste.
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i) {
				verts[i].sel = (i < (uint32)vsel.Size()) ? vsel[i] : (uint8)0;
				verts[i].selOrder = 0;
			}
		}

		// EXTRUDE FACES : duplique les faces sélectionnées (cap), crée des quads latéraux sur
		// les arêtes de BORD, décale le cap le long de la normale. p.individual = chaque face
		// le long de SA normale (caps séparés). Préserve les n-gons.
		// ⚠ COMPORTEMENT BLENDER (défaut p.offset == 0) : le cap naît EXACTEMENT sur la face
		// d'origine et la SÉLECTION passe dessus. Rien ne bouge : l'utilisateur déplace/
		// tourne/redimensionne ensuite lui-même (gizmo, axe normal ou contrainte X/Y/Z).
		// ── COMPACTAGE DES FACES ET DEMI-ARETES MORTES ──────────────────────────
		// POURQUOI CETTE FONCTION EXISTE, ET CE QU'ELLE REPARE
		// Le chemin actuel (ToPolygons -> BuildFromPolygons) fait DISPARAITRE les
		// faces mortes sans que personne ne l'ait demande : `ToPolygons` ne les emet
		// pas, `BuildFromPolygons` reconstruit a partir de ce qu'il recoit. Une
		// operation EN PLACE, elle, les laisse ou elles sont.
		//
		// ⚠ CE N'EST PAS UN DETAIL D'HYGIENE. `Quadify` marque des faces mortes des
		// la construction d'une primitive, et le harnais imprime `faces.Size()` — le
		// TABLEAU, pas les vivantes. Une operation en place qui ne compacterait pas
		// rendrait donc un compte DIFFERENT sans qu'aucune topologie n'ait bouge.
		// C'est la forme la plus penible : le resultat est juste, le nombre est faux.
		void NkEditMesh::CompactDead(NkVector<NkEmId> *aRemapper) {
			const uint32 nf = (uint32)faces.Size(), nh = (uint32)hedges.Size();
			NkVector<uint32> fmap, hmap;
			fmap.Resize(nf);
			hmap.Resize(nh);
			uint32 nfAlive = 0, nhAlive = 0;
			for (uint32 f = 0; f < nf; ++f)
				fmap[f] = faces[f].alive ? nfAlive++ : NK_EM_INVALID;
			// Une demi-arete ne survit que si SA FACE survit : une demi-arete vivante
			// rattachee a une face morte est un residu, pas une entite.
			for (uint32 h = 0; h < nh; ++h) {
				const NkEmId hf = hedges[h].face;
				const bool ok = hedges[h].alive && hf != NK_EM_INVALID && hf < nf && faces[hf].alive;
				hmap[h] = ok ? nhAlive++ : NK_EM_INVALID;
			}
			if (nfAlive == nf && nhAlive == nh) {
				// INSTRUMENT : combien de fois paie-t-on les DEUX boucles de
				// cartographie pour decouvrir qu'il n'y a rien a compacter ?
				NkEmIpPhasesGet().compactNothing++;
				return; // rien de mort : on ne recopie pas pour rien
			}
			NkEmIpPhasesGet().compactDone++;
			NkVector<Hedge> nhv;
			nhv.Resize(nhAlive);
			for (uint32 h = 0; h < nh; ++h) {
				if (hmap[h] == NK_EM_INVALID)
					continue;
				Hedge he = hedges[h];
				he.next = (he.next < nh && hmap[he.next] != NK_EM_INVALID) ? hmap[he.next] : NK_EM_INVALID;
				he.twin = (he.twin < nh && hmap[he.twin] != NK_EM_INVALID) ? hmap[he.twin] : NK_EM_INVALID;
				he.face = (he.face < nf) ? fmap[he.face] : NK_EM_INVALID;
				// Les cycles radiaux et le lien vers l'arete sont repris a zero par le
				// prochain RebuildEdges : les remapper ici serait entretenir une vue
				// que l'on vient d'invalider.
				he.edge = NK_EM_INVALID;
				he.rNext = NK_EM_INVALID;
				he.rPrev = NK_EM_INVALID;
				nhv[hmap[h]] = he;
			}
			NkVector<Face> nfv;
			nfv.Resize(nfAlive);
			for (uint32 f = 0; f < nf; ++f) {
				if (fmap[f] == NK_EM_INVALID)
					continue;
				Face fa = faces[f];
				fa.hedge = (fa.hedge < nh && hmap[fa.hedge] != NK_EM_INVALID) ? hmap[fa.hedge] : NK_EM_INVALID;
				nfv[fmap[f]] = fa;
			}
			// ⚠ Swap ET NON AFFECTATION. `hedges = nhv;` recopie l integralite du
			// tableau — 262 144 demi-aretes sur une grille 256x256, et une seconde
			// fois pour les faces. MESURE : la compaction pesait ~20 ms sur les 46 ms
			// de l operation, plus que tout le reste reuni. Swap est en O(1) : les
			// deux tableaux echangent leurs pointeurs, et l ancien meurt avec la
			// variable locale.
			hedges.Swap(nhv);
			faces.Swap(nfv);
			// ⚠ LES INDICES QUE L'APPELANT DETIENT SONT REMAPPES ICI, PAS AILLEURS.
			// Cette fonction RENUMEROTE ; toute liste de demi-aretes collectee avant
			// elle designe autre chose apres. La remettre a jour au retour, cote
			// appelant, obligerait a garder une copie de `hmap` -- c'est-a-dire a
			// publier un detail interne pour reparer un effet de bord.
			// Les entrees dont la demi-arete est morte sont RETIREES, pas mises a
			// INVALID : une liste de « choses a re-apparier » qui contiendrait des
			// trous ferait travailler l'appelant sur du vide sans qu'il le sache.
			if (aRemapper) {
				NkVector<NkEmId> compact;
				for (uint32 i = 0; i < (uint32)aRemapper->Size(); ++i) {
					const NkEmId v = (*aRemapper)[i];
					if (v < nh && hmap[v] != NK_EM_INVALID)
						compact.PushBack((NkEmId)hmap[v]);
				}
				aRemapper->Swap(compact);
			}
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i)
				verts[i].hedge = NK_EM_INVALID;
		}
	} // namespace renderer
} // namespace nkentseu
