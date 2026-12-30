/**
 * @file NkEditMeshEdges.cpp
 * @brief NkEditMesh : arêtes, déplacement proportionnel, création d'arêtes et de faces, subdivision et coupe en boucle.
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

		// MAKE FACE : ajoute UNE face n-gon depuis les sommets sélectionnés (ordre d'index).
		// F (« Make Face ») façon Blender : crée UNE face à partir des sommets sélectionnés.
		// DEUX PIÈGES corrigés ici, tous deux invisibles en SOLIDE et flagrants en FIL DE FER :
		//  1. COPIES COÏNCIDENTES. Les primitives dupliquent leurs coins PAR FACE (un coin de
		//     cube = 3 sommets distincts au même endroit) et la sélection se propage aux
		//     copies (« flushing »). Prendre bêtement tous les `verts[i].sel` transformait donc
		//     « 4 sommets » en 12 -> face à 12 côtés. On ne garde qu'UN représentant par
		//     sommet TOPOLOGIQUE (identité canonique BuildVertexMerge).
		//  2. ORDRE DU CONTOUR. Les sommets étaient poussés dans l'ORDRE DES INDICES, qui n'a
		//     aucune raison de suivre le contour : le polygone zigzaguait entre les coins et
		//     ses arêtes traversaient la face — exactement l'aspect « la face est faite de deux
		//     triangles » signalé. On les ORDONNE maintenant angulairement autour de leur
		//     barycentre, dans le plan de meilleur ajustement -> contour simple, non croisé.

		// ── ARETES DE PREMIER PLAN (etape 1 BMesh) ──────────────────────────────
		void NkEditMesh::RebuildEdges() {
			// Les aretes FILAIRES sont conservees : elles ne sont incidentes a aucune
			// face, donc aucune reconstruction depuis les demi-aretes ne pourrait les
			// retrouver. C'est toute la raison d'etre de cette liste.
			NkVector<Edge> wires;
			for (uint32 i = 0; i < (uint32)edges.Size(); ++i)
				if (edges[i].alive && edges[i].faceCount == 0 && edges[i].hedge == NK_EM_INVALID)
					wires.PushBack(edges[i]);

			// Identite SOUDEE : deux sommets exactement au meme endroit sont une seule
			// identite topologique. Sans cela, un cube (24 sommets dupliques par face)
			// donnerait 24 aretes distinctes la ou il n'y en a que 12.
			// L'identite soudee est CONSERVEE (membre `canonOf`) et non plus jetee en
			// sortant : EdgeBetween et AddWireEdge la recalculaient chacun de leur
			// cote, sur tous les sommets, pour repondre a une question locale.
			BuildVertexMerge(canonOf);
			auto cn = [&](uint32 v) {
				// Indice canonique du sommet.
				return (v < (uint32)canonOf.Size()) ? canonOf[v] : v;
			};

			edges.Clear();
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h)
				hedges[h].edge = NK_EM_INVALID;
			// TAILLE ANNONCEE, ET NON DEVINEE. Le nombre d'aretes vaut au plus le
			// nombre de demi-aretes ; la moitie en est une borne serree pour une
			// variete. La table plate ne grandit donc jamais ici — la dimensionner
			// juste n'etait PAS ce qui rendait la fonction super-quadratique
			// (c'etait la repartition dans les seaux, corrigee en Q73), c'est ce qui
			// reste une fois la classe redressee.
			// ⚠ La mesure « sans Reserve 27,3 ms / avec 18,9 ms » qui figurait ici
			// portait sur `NkHashMap`, qui n'est plus la table employee : elle a ete
			// retiree plutot que laissee decrire un objet disparu.
			NkEmFlatMap seen((uint32)hedges.Size() / 2u + 16u);
			NkVector<NkEmId> loop;
			// ⚠ LE TABLEAU DE TABLEAUX A DISPARU. Il collectait les demi-aretes de
			// chaque arete AVANT de les aplatir, parce qu'une tranche contigue exige
			// de connaitre sa taille d'avance. Un cycle chaine ne l'exige pas : on
			// branche chaque incidence au moment ou on la voit. Le banc mesurait ce
			// tableau a 18,3 ms pour 131 072 entrees ; il n'est plus alloue du tout.
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts((NkEmId)f, loop);
				if (loop.Size() < 3)
					continue;
				const NkEmId start = faces[f].hedge;
				NkEmId hh = start;
				uint32 guard = 0;
				do {
					const uint32 o = cn(hedges[hh].origin);
					const uint32 d = cn(hedges[hedges[hh].next].origin);
					if (o != d) {
						const uint64 lo = o < d ? o : d, hi = o < d ? d : o;
						const uint64 key = (lo << 32) | hi;
						const uint32 *ex = seen.Find(key);
						uint32 ei;
						if (ex) {
							ei = *ex;
						} else {
							Edge e{};
							e.v0 = (NkEmId)lo;
							e.v1 = (NkEmId)hi;
							e.hedge = NK_EM_INVALID; // pose par RadialAppend, cf. ci-dessous
							e.faceCount = 0;
							e.alive = 1;
							ei = (uint32)edges.Size();
							seen.Insert(key, ei);
							edges.PushBack(e);
						}
						// LIEN DEMI-ARETE -> ARETE et CYCLE RADIAL, poses ici parce que
						// c'est le seul endroit qui voit chaque incidence exactement une
						// fois. Les recalculer ailleurs reviendrait a re-deduire ce que ce
						// balayage vient d'etablir.
						// ⚠ RadialAppend branche EN FIN de cycle. Parcourir depuis la tete
						// rend donc les demi-aretes dans leur ORDRE D'APPARITION, celui-la
						// meme que le reservoir aplati produisait. Brancher en tete
						// donnerait le meme ENSEMBLE dans l'ordre INVERSE, et toutes les
						// lignes `bmesh2/` et `acces/` tomberaient sans qu'aucune
						// topologie n'ait bouge.
						hedges[hh].edge = (NkEmId)ei;
						RadialAppend((NkEmId)ei, hh);
						edges[ei].radialCount++;
					}
					hh = hedges[hh].next;
				} while (hh != start && hh != NK_EM_INVALID && ++guard < 100000u);
			}

			// Reinsere les filaires, sauf si une face les a entre-temps recouvertes
			// (une arete filaire qui devient bord d'une face n'est plus filaire).
			for (uint32 i = 0; i < (uint32)wires.Size(); ++i) {
				const uint32 o = cn(wires[i].v0), d = cn(wires[i].v1);
				if (o == d)
					continue;
				const uint64 lo = o < d ? o : d, hi = o < d ? d : o;
				if (seen.Find((lo << 32) | hi))
					continue;
				Edge e{};
				e.v0 = (NkEmId)lo;
				e.v1 = (NkEmId)hi;
				e.hedge = NK_EM_INVALID;
				e.faceCount = 0;
				e.alive = 1;
				edges.PushBack(e); // filaire : cycle radial VIDE (hedge INVALID, count 0)
			}

			// ── PLUS RIEN A APLATIR ─────────────────────────────────────────────
			// Le cycle radial est deja pose, incidence par incidence, pendant le
			// balayage. Il ne reste qu'a realigner `faceCount` sur `radialCount` :
			// deux compteurs qui divergent finissent toujours par se contredire, et
			// c'est alors le mauvais qui est lu.
			for (uint32 i = 0; i < (uint32)edges.Size(); ++i) {
				const uint32 k = edges[i].radialCount;
				edges[i].faceCount = (uint8)(k > 255u ? 255u : k);
			}

			// ── CYCLE DISQUE ────────────────────────────────────────────────────
			// Renseigne sur le sommet REPRESENTANT de l'identite soudee ; les copies
			// coincidentes partagent la meme tranche. Sinon, sur une primitive qui
			// duplique ses sommets par face, chaque copie ne verrait qu'une partie de
			// ses aretes — exactement le piege deja rencontre sur le comptage d'aretes.
			{
				const uint32 nv = (uint32)verts.Size();
				// Toutes les tetes remises a vide : les copies coincidentes restent
				// vides POUR TOUJOURS et sont resolues a la lecture (VertOwner).
				// Une seule ecriture par identite, donc une seule verite.
				for (uint32 i = 0; i < nv; ++i)
					verts[i].diskEdge = NK_EM_INVALID;
				// Branchement dans l'ORDRE DES INDICES d'arete, en FIN de cycle. Le
				// tri par comptage qu'on remplace produisait exactement cet ordre —
				// et `acces/`, `bmesh2/` et les empreintes `aretes/` le lisent.
				// ⚠ `edges[i].v0` et `v1` sont deja des REPRESENTANTS (poses via `cn`),
				// donc on branche bien sur l'identite soudee et pas sur une copie.
				for (uint32 i = 0; i < (uint32)edges.Size(); ++i) {
					if (!edges[i].alive)
						continue;
					if (edges[i].v0 < nv)
						DiskAppend(edges[i].v0, (NkEmId)i);
					if (edges[i].v1 < nv)
						DiskAppend(edges[i].v1, (NkEmId)i);
				}
			}
		}

		// ── ACCES AUX DEUX CYCLES ───────────────────────────────────────────────
		NkEmId NkEditMesh::EdgeBetween(uint32 a, uint32 b) const {
			// ⚠ CETTE FONCTION APPELAIT BuildVertexMerge A CHAQUE APPEL : une table
			// de hachage sur TOUS les sommets pour repondre a une question que le
			// cycle disque rend locale. MESURE : 20 appels coutaient 0,2 ms sur 1 089
			// sommets et 41 ms sur 66 049 — un cout qui suit la taille du MAILLAGE
			// alors que la reponse ne depend que du VOISINAGE. Un editeur en emet un
			// par clic ; le cas ne se voit sur aucun cube.
			// L'identite soudee est desormais celle que RebuildEdges a posee.
			const uint32 ca = VertOwner(a), cb = VertOwner(b);
			if (ca == cb)
				return NK_EM_INVALID;
			const uint32 lo = ca < cb ? ca : cb, hi = ca < cb ? cb : ca;
			// Balayage du DISQUE du sommet plutot que de toutes les aretes : c'est
			// precisement ce que le cycle disque apporte.
			if (lo < (uint32)verts.Size()) {
				const NkEmId head = verts[lo].diskEdge;
				NkEmId e = head;
				uint32 guard = 0;
				while (e != NK_EM_INVALID) {
					if (e < (NkEmId)edges.Size() && edges[e].alive && edges[e].v0 == lo && edges[e].v1 == hi)
						return e;
					e = DiskNext(e, lo);
					// Garde-fou : un cycle rompu ferait tourner l'editeur sans fin,
					// ce qui est pire qu'une mauvaise reponse — on sort.
					if (e == head || ++guard > (uint32)edges.Size() + 4u)
						break;
				}
			}
			return NK_EM_INVALID;
		}

		uint32 NkEditMesh::EdgeHedges(NkEmId e, NkVector<NkEmId> &out) const {
			out.Clear();
			if (e >= (NkEmId)edges.Size() || !edges[e].alive)
				return 0;
			const NkEmId head = edges[e].hedge;
			NkEmId h = head;
			uint32 guard = 0;
			while (h != NK_EM_INVALID && h < (NkEmId)hedges.Size()) {
				out.PushBack(h);
				h = hedges[h].rNext;
				if (h == head || ++guard > (uint32)hedges.Size() + 4u)
					break;
			}
			return (uint32)out.Size();
		}

		uint32 NkEditMesh::EdgeFaces(NkEmId e, NkVector<NkEmId> &out) const {
			out.Clear();
			if (e >= (NkEmId)edges.Size() || !edges[e].alive)
				return 0;
			const NkEmId head = edges[e].hedge;
			NkEmId h = head;
			uint32 guard = 0;
			while (h != NK_EM_INVALID) {
				if (h >= (NkEmId)hedges.Size())
					break;
				const NkEmId f = hedges[h].face;
				if (f != NK_EM_INVALID) {
					bool dup = false;
					for (uint32 j = 0; j < (uint32)out.Size(); ++j)
						if (out[j] == f) {
							dup = true;
							break;
						}
					if (!dup)
						out.PushBack(f);
				}
				h = hedges[h].rNext;
				if (h == head || ++guard > (uint32)hedges.Size() + 4u)
					break;
			}
			return (uint32)out.Size();
		}

		NkEmId NkEditMesh::EdgeOtherFace(NkEmId e, NkEmId f) const {
			// REFUS EXPLICITE sur une arete non manifold : « la face d'en face » n'y
			// existe pas. En retourner une au hasard donnerait un parcours qui semble
			// marcher et qui suit une branche arbitraire — le defaut precis que le
			// cycle radial existe pour rendre visible.
			if (e >= (NkEmId)edges.Size() || !edges[e].alive || edges[e].radialCount != 2)
				return NK_EM_INVALID;
			// Cycle a deux elements : la tete, puis sa suivante. On garde le meme
			// ORDRE de consultation que la tranche aplatie rendait.
			NkEmId h = edges[e].hedge;
			for (uint32 k = 0; k < 2u && h != NK_EM_INVALID; ++k) {
				if (h >= (NkEmId)hedges.Size())
					break;
				const NkEmId ff = hedges[h].face;
				if (ff != f)
					return ff;
				h = hedges[h].rNext;
			}
			return NK_EM_INVALID;
		}

		uint32 NkEditMesh::VertEdges(uint32 v, NkVector<NkEmId> &out) const {
			out.Clear();
			if (v >= (uint32)verts.Size())
				return 0;
			// La tranche est portee par le REPRESENTANT ; une copie coincidente n'a
			// pas la sienne, elle a la meme. Resoudre a la lecture plutot que de
			// recopier la tranche sur chaque copie, c'est ce qui permet a
			// AddWireEdge de la deplacer sans avoir a retrouver les 24 copies d'un
			// coin de cube.
			const uint32 r = VertOwner(v);
			const uint32 rr = (r < (uint32)verts.Size()) ? r : v;
			const NkEmId head = verts[rr].diskEdge;
			NkEmId e = head;
			uint32 guard = 0;
			while (e != NK_EM_INVALID && e < (NkEmId)edges.Size()) {
				out.PushBack(e);
				e = DiskNext(e, rr);
				if (e == head || ++guard > (uint32)edges.Size() + 4u)
					break;
			}
			return (uint32)out.Size();
		}

		uint32 NkEditMesh::NonManifoldEdgeCount() const {
			uint32 n = 0;
			for (uint32 i = 0; i < (uint32)edges.Size(); ++i)
				if (edges[i].alive && edges[i].radialCount > 2)
					n++;
			return n;
		}

		uint32 NkEditMesh::EdgeCount() const {
			uint32 n = 0;
			for (uint32 i = 0; i < (uint32)edges.Size(); ++i)
				if (edges[i].alive)
					n++;
			return n;
		}

		// ── GREFFE SUR UN CYCLE, A LA PLACE D'UN RELOGEMENT DE TRANCHE ─────────
		// AVANT (reservoir CSR) : la tranche d'un sommet etait CONTIGUE, donc on ne
		// pouvait pas y inserer. Ajouter une arete recopiait toute la tranche a la
		// fin de `diskPool` et laissait l'ancienne en espace MORT — 30 entrees
		// devenaient 48 sur un cube apres trois ajouts.
		// MAINTENANT : deux ecritures de voisinage. Rien n'est deplace, rien n'est
		// perdu, et le cout ne depend plus du degre du sommet.
		//
		// ⚠ GREFFE EN FIN DE CYCLE (juste AVANT la tete), pas en tete. Parcourir
		// depuis la tete rend alors les aretes dans leur ordre d'insertion, donc
		// dans l'ordre CROISSANT des indices — exactement ce que produisait le tri
		// par comptage qu'on remplace. Greffer en tete donnerait le meme ENSEMBLE
		// dans l'ordre inverse : la topologie serait juste et la moitie des lignes
		// du harnais tomberaient, sans que rien n'ait bouge.
		void NkEditMesh::DiskAppend(uint32 r, NkEmId e) {
			if (r >= (uint32)verts.Size() || e >= (NkEmId)edges.Size())
				return;
			const NkEmId head = verts[r].diskEdge;
			if (head == NK_EM_INVALID) {
				verts[r].diskEdge = e;
				DiskSetNext(e, r, e);
				DiskSetPrev(e, r, e);
				return;
			}
			const NkEmId queue = DiskPrev(head, r);
			DiskSetNext(e, r, head);
			DiskSetPrev(e, r, queue);
			DiskSetNext(queue, r, e);
			DiskSetPrev(head, r, e);
		}

		// Meme greffe, meme raison d'ordre, pour le cycle radial. La TETE est
		// `Edge::hedge` : le champ existait deja et designait « une demi-arete
		// porteuse ». Il n'a pas change de sens, il a gagné un cycle derriere lui.
		void NkEditMesh::RadialAppend(NkEmId e, NkEmId h) {
			if (e >= (NkEmId)edges.Size() || h >= (NkEmId)hedges.Size())
				return;
			const NkEmId head = edges[e].hedge;
			if (head == NK_EM_INVALID) {
				edges[e].hedge = h;
				hedges[h].rNext = h;
				hedges[h].rPrev = h;
				return;
			}
			const NkEmId queue = hedges[head].rPrev;
			hedges[h].rNext = head;
			hedges[h].rPrev = queue;
			hedges[queue].rNext = h;
			hedges[head].rPrev = h;
		}

		NkEmId NkEditMesh::AddWireEdge(uint32 a, uint32 b) {
			if (a >= (uint32)verts.Size() || b >= (uint32)verts.Size())
				return NK_EM_INVALID;
			// La structure doit exister avant qu'on la mette a jour. `canon` de la
			// bonne taille est la condition : un `canon` du maillage PRECEDENT aurait
			// la bonne forme et le mauvais contenu.
			if (edges.Empty() || (uint32)canonOf.Size() != (uint32)verts.Size())
				RebuildEdges();
			const uint32 ca = VertOwner(a), cb = VertOwner(b);
			if (ca == cb)
				return NK_EM_INVALID; // meme sommet topologique : pas d'arete a creer
			const uint32 lo = ca < cb ? ca : cb, hi = ca < cb ? cb : ca;
			// DEJA PRESENTE ? Par le DISQUE du sommet, pas par un balayage de toutes
			// les aretes. C'est precisement ce que le cycle disque apporte, et ce
			// balayage etait le second cout lineaire de la fonction.
			{
				const NkEmId head = verts[lo].diskEdge;
				NkEmId x = head;
				uint32 guard = 0;
				while (x != NK_EM_INVALID && x < (NkEmId)edges.Size()) {
					if (edges[x].alive && edges[x].v0 == lo && edges[x].v1 == hi)
						return x; // deja presente (bord de face ou filaire)
					x = DiskNext(x, lo);
					if (x == head || ++guard > (uint32)edges.Size() + 4u)
						break;
				}
			}
			// ── MISE A JOUR INCREMENTALE, ET RIEN DE PLUS ───────────────────────
			// AVANT : la fonction rappelait RebuildEdges() EN ENTIER apres avoir
			// empile l'arete, parce qu'empiler ne renseignait pas le cycle disque.
			// MESURE : 20 appels coutaient 11 ms sur 1 024 faces et 959 ms sur
			// 65 536 — soit ~48 ms par clic, et une croissance en x4,6 par x4 faces.
			// Tracer k aretes coutait k x n.
			// Or ni les faces ni les demi-aretes ne bougent quand on ajoute un
			// filaire : le seul etat a corriger est l'arete elle-meme et les deux
			// cycles disque de ses extremites. C'est le SEUL endroit de cette classe
			// ou la structure survit a l'operation ; partout ailleurs elle est
			// detruite et refaite (ToPolygons -> BuildFromPolygons).
			Edge e{};
			e.v0 = (NkEmId)lo;
			e.v1 = (NkEmId)hi;
			e.hedge = NK_EM_INVALID; // FILAIRE : aucune face incidente
			e.faceCount = 0;
			e.alive = 1;
			// Cycle radial VIDE : c'est exactement ce que RebuildEdges donne a un
			// filaire. Le piege d'un `radialStart` laisse a 0 — qui pointait sur la
			// tranche d'une AUTRE arete, inoffensif tant que le compte vaut 0 et faux
			// le jour ou quelqu'un lit le depart sans lire le compte — n'existe plus :
			// la tete vaut INVALID, et INVALID ne designe rien.
			e.radialCount = 0;
			const NkEmId ei = (NkEmId)edges.Size();
			edges.PushBack(e);
			DiskAppend(lo, ei);
			DiskAppend(hi, ei);
			return ei;
		}

		// ── LOT 5 : PROPORTIONAL EDITING + SYMETRIE ─────────────────────────────
		float32 NkEditMesh::ProportionalWeight(float32 d, float32 r, int32 falloff) {
			if (r <= 0.f)
				return d <= 0.f ? 1.f : 0.f;
			float32 t = 1.f - (d / r); // 1 au centre, 0 au bord
			if (t <= 0.f)
				return 0.f;
			if (t > 1.f)
				t = 1.f;
			switch (falloff) {
				case NkProportionalParams::NK_Falloff_Sphere:
					return sqrtf(1.f - (1.f - t) * (1.f - t));
				case NkProportionalParams::NK_Falloff_Root:
					return sqrtf(t);
				case NkProportionalParams::NK_Falloff_Sharp:
					return t * t;
				case NkProportionalParams::NK_Falloff_Linear:
					return t;
				case NkProportionalParams::NK_Falloff_Constant:
					return 1.f;
				case NkProportionalParams::NK_Falloff_Smooth:
				default:
					// Hermite 3t^2-2t^3 : tangente NULLE aux deux bouts, donc aucune
					// cassure ni au sommet tire ni a la limite du rayon. C'est ce qui
					// distingue une bosse propre d'un cone.
					return t * t * (3.f - 2.f * t);
			}
		}

		bool NkEditMesh::MoveSelected(const NkVec3f &delta, const NkProportionalParams &prop,
									  const NkSymmetryParams &sym) {
			const uint32 nv = (uint32)verts.Size();
			if (nv == 0)
				return false;

			// Identite SOUDEE : un coin duplique par face doit se deplacer d'un seul
			// bloc, sinon le maillage s'ouvre le long des coutures.
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			auto cn = [&](uint32 v) {
				// Indice canonique du sommet.
				return (v < (uint32)canon.Size()) ? canon[v] : v;
			};

			// Poids par sommet SOUDE. 1 = selectionne, 0 < w < 1 = entraine.
			NkVector<float32> w;
			w.Resize(nv);
			for (uint32 i = 0; i < nv; i++)
				w[i] = 0.f;
			bool any = false;
			for (uint32 i = 0; i < nv; i++)
				if (verts[i].sel) {
					w[cn(i)] = 1.f;
					any = true;
				}
			if (!any)
				return false;

			if (prop.enabled) {
				float32 r = prop.radius;
				if (r <= 0.f) {
					NkVec3f mn = verts[0].pos, mx = verts[0].pos;
					for (uint32 i = 1; i < nv; i++) {
						const NkVec3f q = verts[i].pos;
						mn.x = NkMin(mn.x, q.x);
						mn.y = NkMin(mn.y, q.y);
						mn.z = NkMin(mn.z, q.z);
						mx.x = NkMax(mx.x, q.x);
						mx.y = NkMax(mx.y, q.y);
						mx.z = NkMax(mx.z, q.z);
					}
					r = (mx - mn).Len() * 0.25f; // 25 % de la diagonale
				}
				// Distance EUCLIDIENNE au sommet selectionne le plus proche (mode par
				// defaut de Blender). O(n x s) : suffisant pour une selection d'edition,
				// et sans structure a maintenir — une accélération spatiale serait une
				// optimisation prematuree ici.
				NkVector<uint32> selIdx;
				for (uint32 i = 0; i < nv; i++)
					if (verts[i].sel)
						selIdx.PushBack(i);
				for (uint32 i = 0; i < nv; i++) {
					const uint32 ci = cn(i);
					if (w[ci] >= 1.f)
						continue; // deja plein poids
					float32 best = 1e30f;
					const NkVec3f q = verts[i].pos;
					for (uint32 k = 0; k < (uint32)selIdx.Size(); k++) {
						const float32 d = (verts[selIdx[k]].pos - q).Len();
						if (d < best)
							best = d;
					}
					const float32 ww = ProportionalWeight(best, r, prop.falloff);
					if (ww > w[ci])
						w[ci] = ww;
				}
			}

			// Positions AVANT deplacement : l'appariement miroir doit se faire sur le
			// maillage d'origine. Le faire au fur et a mesure ferait apparier des
			// sommets deja bouges et la symetrie deriverait.
			NkVector<NkVec3f> before;
			before.Resize(nv);
			for (uint32 i = 0; i < nv; i++)
				before[i] = verts[i].pos;

			// Deplacement direct.
			for (uint32 i = 0; i < nv; i++) {
				const float32 ww = w[cn(i)];
				if (ww > 0.f)
					verts[i].pos = verts[i].pos + delta * ww;
			}

			// ── SYMETRIE ────────────────────────────────────────────────────────
			if (sym.Any()) {
				// Un axe actif -> 1 miroir ; deux -> 3 ; trois -> 7 (toutes les
				// combinaisons non nulles de reflexions), comme Blender qui cumule les
				// cases cochees.
				const int32 combos[7][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0},
											{1, 0, 1}, {0, 1, 1}, {1, 1, 1}};
				for (int32 ci = 0; ci < 7; ci++) {
					const bool useX = combos[ci][0] != 0, useY = combos[ci][1] != 0, useZ = combos[ci][2] != 0;
					if ((useX && !sym.x) || (useY && !sym.y) || (useZ && !sym.z))
						continue;
					auto mirror = [&](NkVec3f p) {
						NkVec3f d2 = p - sym.center;
						if (useX)
							d2.x = -d2.x;
						if (useY)
							d2.y = -d2.y;
						if (useZ)
							d2.z = -d2.z;
						return sym.center + d2;
					};
					for (uint32 i = 0; i < nv; i++) {
						const float32 ww = w[cn(i)];
						if (ww <= 0.f)
							continue;
						const NkVec3f src = before[i];
						const NkVec3f tgt = mirror(src);
						// Sommet SUR le plan de symetrie : il est son propre miroir. Son
						// deplacement doit etre PROJETE dans le plan, sinon il quitte
						// l'axe et casse la symetrie qu'on cherche a maintenir.
						if ((tgt - src).Len() <= sym.tolerance) {
							NkVec3f d3 = delta * ww;
							if (useX)
								d3.x = 0.f;
							if (useY)
								d3.y = 0.f;
							if (useZ)
								d3.z = 0.f;
							verts[i].pos = src + d3;
							continue;
						}
						// Sinon : trouver le sommet a la position miroir dans le maillage
						// AVANT deplacement, et lui appliquer le delta reflechi.
						NkVec3f dm = delta;
						if (useX)
							dm.x = -dm.x;
						if (useY)
							dm.y = -dm.y;
						if (useZ)
							dm.z = -dm.z;
						for (uint32 j = 0; j < nv; j++) {
							if (w[cn(j)] > 0.f)
								continue; // deja deplace par la selection elle-meme
							if ((before[j] - tgt).Len() <= sym.tolerance)
								verts[j].pos = before[j] + dm * ww;
						}
					}
				}
			}

			RecomputeNormals();
			return true;
		}

		bool NkEditMesh::MakeEdgeFromSelected() {
			// Un seul REPRESENTANT par sommet topologique : les primitives dupliquent
			// leurs sommets par face, donc « deux sommets selectionnes » peut vouloir
			// dire six indices bruts pointant deux positions.
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			NkHashMap<uint32, uint8> taken;
			NkVector<uint32> sel;
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i) {
				if (!verts[i].sel)
					continue;
				const uint32 cc = (i < (uint32)canon.Size()) ? canon[i] : i;
				if (taken.Find(cc))
					continue;
				taken.InsertOrAssign(cc, (uint8)1);
				sel.PushBack(i);
			}
			if (sel.Size() != 2)
				return false;
			return AddWireEdge(sel[0], sel[1]) != NK_EM_INVALID;
		}

		bool NkEditMesh::MakeFaceFromSelected() {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : transporte a travers le round-trip. Les faces conservees gardent leur index.
			NkVector<NkEditMesh::FaceAttrib> fm;
			ToPolygons(pv, fs, fv, &fm);
			// ── 1) UN SEUL REPRÉSENTANT PAR SOMMET TOPOLOGIQUE ──────────────────────
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			const uint32 ncv = (uint32)canon.Size();
			NkHashMap<uint32, uint8> taken;
			NkVector<uint32> sel;
			for (uint32 i = 0; i < (uint32)verts.Size() && i < (uint32)pv.Size(); i++) {
				if (!verts[i].sel)
					continue;
				const uint32 c = (i < ncv) ? canon[i] : i;
				if (taken.Find(c) != nullptr)
					continue; // copie coïncidente du même sommet -> ignorée
				taken.InsertOrAssign(c, (uint8)1);
				sel.PushBack(i);
			}
			if (sel.Size() < 3)
				return false;
			// ── 2) ORDRE DU CONTOUR : tri angulaire dans le plan de meilleur ajustement ──
			const uint32 sn = (uint32)sel.Size();
			NkVec3f ctr{0.f, 0.f, 0.f};
			for (uint32 k = 0; k < sn; k++)
				ctr = ctr + pv[sel[k]].pos;
			ctr = ctr * (1.f / (float32)sn);
			// Normale du plan = le plus GRAND produit vectoriel trouvé entre deux rayons
			// (robuste : une somme « à la Newell » sur un ordre arbitraire peut s'annuler).
			// Recherche bornée aux 32 premiers sommets -> coût constant même sur « tout
			// sélectionner puis F ».
			NkVec3f nrm{0.f, 0.f, 0.f};
			float32 bestA = 0.f;
			const uint32 scan = (sn > 32u) ? 32u : sn;
			for (uint32 a = 0; a < scan; a++)
				for (uint32 b = a + 1; b < scan; b++) {
					const NkVec3f cr = (pv[sel[a]].pos - ctr).Cross(pv[sel[b]].pos - ctr);
					const float32 l = cr.Len();
					if (l > bestA) {
						bestA = l;
						nrm = cr;
					}
				}
			if (bestA > 1e-12f) {
				nrm = nrm * (1.f / bestA);
				// Base orthonormée du plan.
				NkVec3f u = pv[sel[0]].pos - ctr;
				u = u - nrm * u.Dot(nrm);
				float32 ul = u.Len();
				if (ul < 1e-8f) { // le 1er sommet est au barycentre : on prend n'importe quel axe
					u = (fabsf(nrm.x) < 0.9f) ? NkVec3f{1.f, 0.f, 0.f} : NkVec3f{0.f, 1.f, 0.f};
					u = u - nrm * u.Dot(nrm);
					ul = u.Len();
				}
				if (ul > 1e-8f) {
					u = u * (1.f / ul);
					const NkVec3f v = nrm.Cross(u);
					// Tri par insertion sur l'angle (zéro STL, zéro allocation).
					NkVector<float32> ang;
					ang.Resize(sn);
					for (uint32 k = 0; k < sn; k++) {
						const NkVec3f d = pv[sel[k]].pos - ctr;
						ang[k] = atan2f(d.Dot(v), d.Dot(u));
					}
					for (uint32 k = 1; k < sn; k++) {
						const float32 av = ang[k];
						const uint32 iv = sel[k];
						uint32 j = k;
						while (j > 0 && ang[j - 1] > av) {
							ang[j] = ang[j - 1];
							sel[j] = sel[j - 1];
							j--;
						}
						ang[j] = av;
						sel[j] = iv;
					}
				}
			}
			for (uint32 k = 0; k < (uint32)sel.Size(); k++)
				fv.PushBack(sel[k]);
			fs.PushBack((uint32)fv.Size());
			// LA FACE NEUVE N'HERITE DE PERSONNE : elle n'a pas de face mere, donc
			// slot 0. Son entree reste OBLIGATOIRE pour que `fm` suive `fs`.
			fm.PushBack(NkEditMesh::FaceAttrib{});
			NkVector<uint8> keep;
			keep.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)keep.Size(); i++)
				keep[i] = (i < (uint32)verts.Size() ? verts[i].sel : (uint8)0);
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), (uint32)fs.Size() - 1, fv.Data(), fm.Data());
			ApplyVertSel(keep);
			return true;
		}

		// SUBDIVIDE (Catmull-Clark) : chaque face sélectionnée -> n sous-quads (centre de
		// face + milieux d'arête PARTAGÉS). p.cuts itère la passe. Rien de sélectionné => TOUT.
		bool NkEditMesh::SubdivideSelectedFaces(const NkSubdivideParams &p) {
			bool changed = false;
			const int32 cuts = (p.cuts < 1) ? 1 : p.cuts;
			for (int32 c = 0; c < cuts; c++) {
				if (SubdivideSelectedOnce())
					changed = true;
				else
					break;
			}
			return changed;
		}

		bool NkEditMesh::SubdivideSelectedOnce() {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : recupere l'index de chaque face SOURCE, et le repose
			// sur chaque face FILLE. Sans ce transport, BuildFromPolygons reconstruit des
			// Face neuves et toutes retombent sur le slot 0 -- mesure prise avant le
			// correctif : un cube dont deux faces portaient le slot 1 tombait a
			// « slot1 2 -> 0 » des la premiere subdivision.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			RefreshFaceSel();
			const bool fsel = faceSelOk;
			ToPolygons(pv, fs, fv, &fm);
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			if (fc == 0)
				return false;
			NkVector<uint8> faceSel;
			faceSel.Resize(fc);
			int32 selCount = 0;
			for (uint32 f = 0; f < fc; f++) {
				bool s = fsel ? (f < (uint32)fm.Size() && fm[f].sel != 0) : PolyFaceSelected(fv, fs[f], fs[f + 1]);
				faceSel[f] = s ? 1 : 0;
				if (s)
					selCount++;
			}
			if (selCount == 0) {
				for (uint32 f = 0; f < fc; f++)
					faceSel[f] = 1;
				selCount = (int32)fc;
			} // rien -> TOUT le modèle
			NkHashMap<uint64, uint32> emid;
			auto lerp = [&](uint32 a, uint32 b) {
				NkVertex3D r = pv[a];
				r.pos = (pv[a].pos + pv[b].pos) * 0.5f;
				r.uv = (pv[a].uv + pv[b].uv) * 0.5f;
				return r;
			};
			auto edgeMid = [&](uint32 a, uint32 b) -> uint32 {
				uint32 lo = a < b ? a : b, hi = a < b ? b : a;
				uint64 key = ((uint64)lo << 32) | hi;
				uint32 *q = emid.Find(key);
				if (q)
					return *q;
				uint32 idx = (uint32)pv.Size();
				pv.PushBack(lerp(a, b));
				emid.InsertOrAssign(key, idx);
				return idx;
			};
			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			NkVector<uint8> vsel;
			vsel.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)vsel.Size(); i++)
				vsel[i] = 0;
			for (uint32 f = 0; f < fc; f++) {
				if (faceSel[f])
					continue;
				for (uint32 k = fs[f]; k < fs[f + 1]; k++)
					nfv.PushBack(fv[k]);
				nfs.PushBack((uint32)nfv.Size());
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}
			for (uint32 f = 0; f < fc; f++) {
				if (!faceSel[f])
					continue;
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				if (n < 3) {
					for (uint32 k = s; k < e; k++)
						nfv.PushBack(fv[k]);
					nfs.PushBack((uint32)nfv.Size());
					// Chaque fille herite de sa mere : regle de Blender, et la seule qui
					// garde l'affectation stable sur plusieurs subdivisions de suite.
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					continue;
				}
				NkVertex3D ctr{};
				NkVec3f cp{0, 0, 0};
				NkVec2f cuv{0, 0};
				for (uint32 k = s; k < e; k++) {
					cp = cp + pv[fv[k]].pos;
					cuv = cuv + pv[fv[k]].uv;
				}
				ctr = pv[fv[s]];
				ctr.pos = cp * (1.f / (float32)n);
				ctr.uv = cuv * (1.f / (float32)n);
				uint32 cidx = (uint32)pv.Size();
				pv.PushBack(ctr);
				if ((uint32)vsel.Size() <= cidx)
					vsel.Resize(cidx + 1);
				for (uint32 k = 0; k < n; k++) {
					uint32 v0 = fv[s + k], v1 = fv[s + (k + 1) % n], vp = fv[s + (k + n - 1) % n];
					uint32 m1 = edgeMid(v0, v1), m0 = edgeMid(vp, v0);
					{
						uint32 mx = cidx;
						if (m1 > mx)
							mx = m1;
						if (m0 > mx)
							mx = m0;
						if ((uint32)vsel.Size() <= mx)
							vsel.Resize(mx + 1);
					}
					nfv.PushBack(v0);
					nfv.PushBack(m1);
					nfv.PushBack(cidx);
					nfv.PushBack(m0);
					nfs.PushBack((uint32)nfv.Size());
					// Chaque fille herite de sa mere : regle de Blender, et la seule qui
					// garde l'affectation stable sur plusieurs subdivisions de suite.
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					vsel[cidx] = 1;
					vsel[m1] = 1;
					vsel[m0] = 1;
					if (v0 < (uint32)vsel.Size())
						vsel[v0] = 1;
				}
			}
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			ApplyVertSel(vsel);
			return true;
		}

		// LOOP CUT : depuis une ARÊTE sélectionnée, traverse l'ANNEAU de quads et insère
		// p.cuts boucles d'arêtes RÉGULIÈREMENT ESPACÉES (sommets PARTAGÉS entre quads
		// voisins de l'anneau). Maillages quad (façon Blender, Ctrl+R).
		// Limite assumée : pas d'aperçu au survol ni de « slide » modal — les coupes sont
		// posées aux fractions k/(cuts+1) de l'anneau, comme un Ctrl+R validé sans slide.
		bool NkEditMesh::LoopCutFromSelectedEdge(const NkLoopCutParams &p) {
			const int32 cuts = (p.cuts < 1) ? 1 : ((p.cuts > 32) ? 32 : p.cuts);
			// SLIDE (edge slide de Blender) : glisse les boucles insérées le long de l'anneau.
			// 0 = position médiane (comportement historique, strictement inchangé).
			// [!] LES BORNES ELLES-MEMES SONT DEGENERES, ET C'EST MESURE.
			//     A slide = +/-1 EXACTEMENT, les sommets inseres tombent SUR les
			//     sommets existants : ils fusionnent, et le maillage cesse d'en
			//     etre un. Sur un cube, 2 boucles donnent alors V=12 E=36 F=14,
			//     soit V-E+F = -10 au lieu de 2, avec 4 aretes non-manifold.
			//     SEUIL CHERCHE, PAS SUPPOSE : 0,990 et 0,995 sains ; 0,999 DEJA casse.
			//     Ma premiere valeur d ecretage (0,999) tombait du MAUVAIS COTE et ne
			//     corrigeait rien : le banc n a pas bouge d un chiffre. *Un correctif
			//     qui ne deplace aucune mesure est indiscernable d un placebo.*
			//
			//     On ecarte donc d'un epsilon au lieu d'accepter une valeur que
			//     notre propre documentation annonce comme valide et que le code ne
			//     sait pas honorer. *Saturer a ce que la geometrie permet, comme le
			//     bevel le fait deja pour sa largeur.*
			//     Decouvert parce qu'un modele a invente ce parametre : il n'a rien
			//     casse, il a REVELE un bord que personne n'avait eprouve.
			const float32 kSlideMax = 0.99f; // 0,995 mesure sain ; marge sous le seuil
			const float32 slide = (p.slide < -kSlideMax) ? -kSlideMax : ((p.slide > kSlideMax) ? kSlideMax : p.slide);
			// Arête de départ = 1re demi-arête vivante dont les 2 extrémités sont sélectionnées.
			NkEmId h0 = NK_EM_INVALID;
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h) {
				if (!hedges[h].alive)
					continue;
				uint32 o = hedges[h].origin, d = hedges[hedges[h].next].origin;
				if (o < (uint32)verts.Size() && d < (uint32)verts.Size() && verts[o].sel && verts[d].sel) {
					h0 = h;
					break;
				}
			}
			if (h0 == NK_EM_INVALID)
				return false;
			// L'anneau est identifié sur l'IDENTITÉ TOPOLOGIQUE (sommets soudés) : deux faces
			// voisines n'utilisent pas les mêmes INDICES pour l'arête qu'elles partagent
			// (attributs par coin), mais bien le même représentant canonique.
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			const uint32 ncv = (uint32)canon.Size();
			auto CV = [&](uint32 v) -> uint32 {
				// Indice canonique du sommet.
				return (v < ncv) ? canon[v] : v;
			};
			// Valeur stockée = ORIENTATION de l'arête dans l'anneau : 1 => le sens « positif »
			// (celui du SLIDE) va de `lo` vers `hi` ; 2 => il va de `hi` vers `lo`.
			// Nécessaire parce que l'ordre canonique lo->hi est arbitraire : sans cette
			// mémoire, une arête sur deux glisserait à contresens et la boucle se tordrait.
			NkHashMap<uint64, uint8> ring;
			auto addE = [&](uint32 a0, uint32 b0, bool posIsAtoB) {
				const uint32 a = CV(a0), b = CV(b0);
				uint32 lo = a < b ? a : b, hi = a < b ? b : a;
				const bool posLoHi = posIsAtoB ? (a < b) : (b < a);
				ring.InsertOrAssign(((uint64)lo << 32) | hi, (uint8)(posLoHi ? 1 : 2));
			};
			NkEmId h = h0;
			uint32 guard = 0;
			do {
				uint32 o = hedges[h].origin, d = hedges[hedges[h].next].origin;
				// Convention : le sens positif suit la demi-arête courante (o -> d). Le quad
				// étant parcouru q0->q1->q2->q3 avec h = (q0,q1) et hOpp = (q2,q3), le sommet
				// de coupe de `h` près de q0 fait face à celui de `hOpp` près de q3 : le sens
				// positif sur hOpp est donc q3 -> q2, soit l'INVERSE de (origin -> dest).
				addE(o, d, true);
				if (FaceSize(hedges[h].face) != 4)
					break;								   // anneau uniquement à travers des quads
				NkEmId hOpp = hedges[hedges[h].next].next; // arête opposée du quad
				addE(hedges[hOpp].origin, hedges[hedges[hOpp].next].origin, false);
				NkEmId tw = hedges[hOpp].twin;
				if (tw == NK_EM_INVALID)
					break; // bord -> anneau ouvert
				h = tw;
				// (la prochaine itération réécrit l'orientation de hOpp via son twin, avec
				//  EXACTEMENT la même valeur : twin(hOpp) va bien de q3 vers q2.)
			} while (h != h0 && ++guard < 100000u);
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : transporte a travers le round-trip. Chaque bande issue d un quad herite du quad d
			// origine.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			ToPolygons(pv, fs, fv, &fm);
			auto isRing = [&](uint32 a0, uint32 b0) -> bool {
				const uint32 a = CV(a0), b = CV(b0);
				uint32 lo = a < b ? a : b, hi = a < b ? b : a;
				return ring.Find(((uint64)lo << 32) | hi) != nullptr;
			};
			// Chaque arête de l'anneau reçoit `cuts` sommets, créés d'un bloc et INDEXÉS
			// DE `lo` VERS `hi` (ordre canonique) -> les 2 quads voisins d'une même arête
			// retrouvent EXACTEMENT les mêmes sommets : la boucle est soudée, pas dédoublée.
			NkHashMap<uint64, uint32> emid;
			auto edgeCutBase = [&](uint32 a0, uint32 b0) -> uint32 {
				// Clé CANONIQUE : les deux faces voisines qui partagent l'arête retrouvent les
				// MÊMES sommets de coupe -> la boucle insérée est soudée, pas dédoublée.
				const uint32 a = CV(a0), b = CV(b0);
				uint32 lo = a < b ? a : b, hi = a < b ? b : a;
				uint64 key = ((uint64)lo << 32) | hi;
				uint32 *q = emid.Find(key);
				if (q)
					return *q;
				// SLIDE : le sens positif de CETTE arête vient de la table `ring` (établie en
				// parcourant l'anneau). `sp` est le glissement ramené dans le repère lo->hi.
				const uint8 *ro = ring.Find(key);
				const bool posLoHi = (ro == nullptr) || (*ro != 2u);
				const float32 sp = posLoHi ? slide : -slide;
				const uint32 base = (uint32)pv.Size();
				for (int32 c = 0; c < cuts; c++) {
					float32 t = (float32)(c + 1) / (float32)(cuts + 1);
					// Glissement vers la boucle bordante `hi` (sp > 0) ou `lo` (sp < 0) :
					// t' = t + |sp| * (cible - t) -> à |sp| = 1 toutes les coupes se rabattent
					// exactement sur la boucle visée, comme le edge slide de Blender.
					if (sp != 0.f) {
						const float32 target = (sp > 0.f) ? 1.f : 0.f;
						const float32 a2 = (sp < 0.f) ? -sp : sp;
						t = t + a2 * (target - t);
						t = (t < 0.001f) ? 0.001f : ((t > 0.999f) ? 0.999f : t);
					}
					NkVertex3D nv = pv[lo];
					nv.pos = pv[lo].pos + (pv[hi].pos - pv[lo].pos) * t;
					nv.uv = pv[lo].uv + (pv[hi].uv - pv[lo].uv) * t;
					pv.PushBack(nv);
				}
				emid.InsertOrAssign(key, base);
				return base;
			};
			// Les `cuts` sommets de l'arête (a,b) RANGÉS DANS LE SENS a -> b.
			auto edgeCutsDir = [&](uint32 a, uint32 b, NkVector<uint32> &out) {
				out.Clear();
				const uint32 base = edgeCutBase(a, b);
				const bool fwd = (CV(a) < CV(b)); // les sommets sont stockés de lo vers hi
				for (int32 c = 0; c < cuts; c++)
					out.PushBack(base + (uint32)(fwd ? c : (cuts - 1 - c)));
			};
			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			NkVector<uint8> vsel;
			vsel.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)vsel.Size(); i++)
				vsel[i] = 0;
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			bool changed = false;
			for (uint32 f = 0; f < fc; f++) {
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				int32 re0 = -1, re1 = -1;
				if (n == 4) {
					for (uint32 k = 0; k < 4; k++)
						if (isRing(fv[s + k], fv[s + (k + 1) % 4])) {
							if (re0 < 0)
								re0 = (int32)k;
							else
								re1 = (int32)k;
						}
				}
				if (n == 4 && re0 >= 0 && re1 >= 0 && (re1 - re0) == 2) { // 2 arêtes opposées
					uint32 k0 = (uint32)re0;
					uint32 q0 = fv[s + k0], q1 = fv[s + (k0 + 1) % 4], q2 = fv[s + (k0 + 2) % 4],
						   q3 = fv[s + (k0 + 3) % 4];
					// A = coupes de l'arête (q0,q1) dans le sens q0->q1 ;
					// B = coupes de l'arête opposée (q2,q3) dans le sens q2->q3.
					// La boucle du quad étant q0->q1->q2->q3, A[i] fait face à B[cuts-1-i].
					NkVector<uint32> A, B;
					edgeCutsDir(q0, q1, A);
					edgeCutsDir(q2, q3, B);
					uint32 mx = 0;
					for (int32 c = 0; c < cuts; c++) {
						if (A[(uint32)c] > mx)
							mx = A[(uint32)c];
						if (B[(uint32)c] > mx)
							mx = B[(uint32)c];
					}
					if ((uint32)vsel.Size() <= mx)
						vsel.Resize(mx + 1);
					for (int32 c = 0; c < cuts; c++) {
						vsel[A[(uint32)c]] = 1;
						vsel[B[(uint32)c]] = 1;
					}
					changed = true;
					// Bande 0 : q0, A0, B(cuts-1), q3
					nfv.PushBack(q0);
					nfv.PushBack(A[0]);
					nfv.PushBack(B[(uint32)(cuts - 1)]);
					nfv.PushBack(q3);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					// Bandes intermédiaires : Ai, Ai+1, B(cuts-2-i), B(cuts-1-i)
					for (int32 c = 0; c + 1 < cuts; c++) {
						nfv.PushBack(A[(uint32)c]);
						nfv.PushBack(A[(uint32)(c + 1)]);
						nfv.PushBack(B[(uint32)(cuts - 2 - c)]);
						nfv.PushBack(B[(uint32)(cuts - 1 - c)]);
						nfs.PushBack((uint32)nfv.Size());
						nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					}
					// Bande finale : A(cuts-1), q1, q2, B0
					nfv.PushBack(A[(uint32)(cuts - 1)]);
					nfv.PushBack(q1);
					nfv.PushBack(q2);
					nfv.PushBack(B[0]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
				} else {
					for (uint32 k = s; k < e; k++)
						nfv.PushBack(fv[k]);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
				}
			}
			if (!changed)
				return false;
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			ApplyVertSel(vsel);
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
