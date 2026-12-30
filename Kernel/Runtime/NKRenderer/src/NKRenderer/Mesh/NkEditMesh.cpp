/**
 * @file NkEditMesh.cpp
 * @brief NKRenderer — maillage éditable demi-arête (n-gon)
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

		// ── Tangente ORTHOGONALE à la normale (anti-NaN) ──────────────────────────
		// ⚠ BUG « carrés blancs » : la tangente était figée à (1,0,0) pour TOUS les
		// sommets. Sur les faces ±X d'un cube (normale (±1,0,0)) la tangente est alors
		// COLINÉAIRE à la normale : le vertex shader PBR fait un Gram-Schmidt
		// T - dot(T,N)*N  == VECTEUR NUL  -> normalize(0) = NaN -> TBN NaN -> N NaN.
		// En mode d'affichage NORMAL (viewMode 2) la couleur vaut N*0.5+0.5, donc NaN,
		// et le NaN se propage dans la chaîne de bloom (down/up) : il ressort en un
		// gros RECTANGLE BLANC aligné écran qui masque l'objet — identique sur TOUS
		// les backends (c'est de l'arithmétique flottante, pas du RHI).
		// On génère donc une tangente réellement perpendiculaire à la normale.
		NkVec3f NkEmOrthoTangent(const NkVec3f &n) {
			const float32 l = n.Len();
			if (l < 1e-6f)
				return {1.f, 0.f, 0.f}; // normale dégénérée -> tangente arbitraire valide
			const NkVec3f nn = n * (1.f / l);
			// Axe de référence NON colinéaire à nn (seuil large : évite un cross ~nul).
			const NkVec3f ref = (nn.y < 0.9f && nn.y > -0.9f) ? NkVec3f{0.f, 1.f, 0.f} : NkVec3f{1.f, 0.f, 0.f};
			NkVec3f t = ref.Cross(nn);
			const float32 tl = t.Len();
			if (tl < 1e-6f)
				return {1.f, 0.f, 0.f};
			return t * (1.f / tl);
		}

		void NkEditMesh::BuildFromIndexed(const NkVertex3D *v, uint32 vc, const uint32 *idx, uint32 ic, bool quadify,
										  const uint16 *triMaterial, uint32 *outMaterialChanged) {
			Clear();
			verts.Resize(vc);
			for (uint32 i = 0; i < vc; i++) {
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
			const uint32 triCount = ic / 3;
			faces.Reserve(triCount);
			hedges.Reserve(ic);
			for (uint32 t = 0; t < triCount; t++) {
				const uint32 a = idx[t * 3], b = idx[t * 3 + 1], c = idx[t * 3 + 2];
				const NkEmId f = (NkEmId)faces.Size();
				const NkEmId h0 = (NkEmId)hedges.Size(), h1 = h0 + 1, h2 = h0 + 2;
				Hedge e0, e1, e2;
				e0.origin = a;
				e0.next = h1;
				e0.face = f;
				e1.origin = b;
				e1.next = h2;
				e1.face = f;
				e2.origin = c;
				e2.next = h0;
				e2.face = f;
				hedges.PushBack(e0);
				hedges.PushBack(e1);
				hedges.PushBack(e2);
				Face fc;
				fc.hedge = h0;
				fc.alive = 1;
				// OMBRAGE : on DEDUIT flat/smooth des normales SOURCE au lieu de retomber sur
				// le defaut FLAT. Sans cela, entrer en mode edition puis en ressortir SANS
				// RIEN MODIFIER applatissait le modele : la sphere lissee revenait facettee,
				// parce que Face::smooth valait 0 pour toutes les faces reconstruites.
				//
				// Critere : une face est FLAT si ses coins portent la MEME normale dans la
				// source — c'est la definition meme du plat (une normale par face, donc des
				// coins dedoubles). Des qu'ils different, la source portait des normales
				// moyennees, donc SMOOTH.
				//
				// Seuil serre a 0.99999 (~0,26 degre) : plus laxiste, une surface lissee tres
				// dense — dont les coins voisins ne different que de quelques dixiemes de
				// degre — passerait pour plate. LIMITE ASSUMEE : au-dela de la densite ou
				// l'ecart tombe sous 0,26 degre la deduction bascule sur FLAT, mais a cette
				// densite plat et lisse sont visuellement indiscernables.
				{
					const NkVec3f &na = v[a].normal, &nb = v[b].normal, &nc = v[c].normal;
					const float32 kFlatDot = 0.99999f;
					fc.smooth = (na.Dot(nb) >= kFlatDot && nb.Dot(nc) >= kFlatDot && nc.Dot(na) >= kFlatDot) ? 0 : 1;
				}
				// MATERIAU PAR FACE : TRANSPORTE, jamais deduit. Contrairement a
				// `smooth` juste au-dessus, aucune donnee geometrique ne le porte —
				// s'il n'est pas fourni ici, il est perdu et toutes les faces
				// retombent sur le slot 0 sans qu'aucune erreur ne se declenche.
				if (triMaterial)
					fc.material = triMaterial[t];
				faces.PushBack(fc);
				if (verts[a].hedge == NK_EM_INVALID)
					verts[a].hedge = h0;
				if (verts[b].hedge == NK_EM_INVALID)
					verts[b].hedge = h1;
				if (verts[c].hedge == NK_EM_INVALID)
					verts[c].hedge = h2;
			}
			LinkTwins();
			RecomputeNormals();
			if (outMaterialChanged)
				*outMaterialChanged = 0;
			if (quadify) {
				// Quadify FUSIONNE des faces : c'est le seul endroit de cette
				// fonction ou un materiau peut se perdre, et le compte remonte.
				const uint32 perdus = Quadify();
				if (outMaterialChanged)
					*outMaterialChanged = perdus;
			}
			// ── NORMALES DE SOMMET : on REND celles de la SOURCE ────────────────
			// RecomputeNormals() (ci-dessus, et de nouveau depuis Quadify) recalcule
			// chaque normale de sommet comme la moyenne, ponderee par l'aire, des faces
			// incidentes. C'est indispensable pour les FACES (Face::normal sert aux
			// operations topologiques) et pour la geometrie CREEE par l'edition — mais
			// c'est FAUX pour une primitive dont les normales sont ANALYTIQUES : sur une
			// sphere UV, la moyenne des facettes n'est pas la normale exacte de la sphere.
			// Mesure : 1040 sommets sur 1089 changeaient au simple fait d'entrer en mode
			// edition et d'en ressortir, d'ou l'impression que le materiau avait change
			// alors que la geometrie n'avait pas bouge d'un micron.
			// Les operations d'edition rappellent RecomputeNormals() apres coup : la
			// geometrie nouvelle obtient bien des normales recalculees ; seule l'ENTREE
			// en edition reste neutre.
			for (uint32 i = 0; i < vc && i < (uint32)verts.Size(); i++)
				verts[i].normal = v[i].normal;
			// Liste d'aretes de premier plan, construite DES l'entree : l'editeur peut
			// ainsi compter/afficher les aretes sans dependre du premier AddWireEdge
			// (qui, lui, garde un rebuild paresseux en filet). Une construction partant
			// de zero n'a par definition aucune arete filaire a preserver.
			RebuildEdges();
		}

		uint32 NkEditMesh::FaceSize(NkEmId f) const {
			if (f >= (NkEmId)faces.Size() || !faces[f].alive)
				return 0;
			const NkEmId start = faces[f].hedge;
			if (start == NK_EM_INVALID)
				return 0;
			NkEmId h = start;
			uint32 n = 0, guard = 0;
			do {
				++n;
				h = hedges[h].next;
				if (++guard > 100000u)
					break;
			} while (h != start && h != NK_EM_INVALID);
			return n;
		}

		float32 NkEditMesh::FaceArea(NkEmId f) const {
			if (f >= (NkEmId)faces.Size() || !faces[f].alive)
				return 0.f;
			const NkEmId start = faces[f].hedge;
			if (start == NK_EM_INVALID)
				return 0.f;
			// NEWELL : somme des produits vectoriels le long du cycle. Vaut pour un
			// n-gon quelconque, la ou 0.5*|AB x AC| ne vaut que pour un triangle —
			// et une face fusionnee est justement un n-gon.
			NkVec3f acc{0.f, 0.f, 0.f};
			NkEmId h = start;
			uint32 n = 0, guard = 0;
			do {
				const NkEmId nx = hedges[h].next;
				if (nx == NK_EM_INVALID)
					break;
				const uint32 a = hedges[h].origin, b = hedges[nx].origin;
				if (a >= (uint32)verts.Size() || b >= (uint32)verts.Size())
					break;
				acc = acc + verts[a].pos.Cross(verts[b].pos);
				++n;
				h = nx;
			} while (h != start && ++guard < 100000u);
			if (n < 3u)
				return 0.f;
			return 0.5f * acc.Len();
		}

		// LE TRAIT D'UNE FACE SANS MERE : L'UNANIMITE, PAS LA DOMINANTE.
		//
		// [!] J'AI ECRIT LA DOMINANTE D'ABORD, PAR SYMETRIE AVEC LE MATERIAU, ET
		//     LE TEMOIN L'A CONDAMNEE. Un biseau sur un cube dont 3 faces sont
		//     tracees en marquait 54 sur 78 : chaque bande de biseau touchant une
		//     face tracee heritait, puis servait de voisine a la suivante. Le
		//     trait se propageait de proche en proche jusqu'a couvrir l'objet.
		//     Signature de la dilatation : le centre du trait se deplacait de
		//     13 % de la diagonale SANS DEPENDRE de la largeur du biseau
		//     (13,32 / 13,07 / 12,87 % pour 0,05 / 0,10 / 0,15) -- un effet
		//     geometrique aurait suivi la largeur, celui-ci est structurel.
		//
		// Le materiau peut se permettre la dominante : il PARTITIONNE la surface,
		// toute face en a un. Un trait, lui, est une EXCEPTION sur la surface :
		// en cas de doute il ne s'etend pas. Une face n'herite donc que si
		// TOUTES ses voisines portent le meme trait -- une bande entre tracé et
		// non-tracé reste dehors.
		static uint8 EM_UnanimousStroke(const uint8 *traits, uint32 n) {
			if (n == 0 || !traits)
				return 0u;
			const uint8 t0 = traits[0];
			if (t0 == 0u)
				return 0u;
			for (uint32 i = 1; i < n; ++i)
				if (traits[i] != t0)
					return 0u;
			return t0;
		}

		uint16 EM_MaterialDominant(const uint16 *mats, const float32 *weights, uint32 n) {
			if (n == 0 || !mats || !weights)
				return 0;
			NkVector<uint16> ids;
			NkVector<float32> tot;
			for (uint32 i = 0; i < n; ++i) {
				uint32 k = 0;
				bool found = false;
				for (; k < (uint32)ids.Size(); ++k)
					if (ids[k] == mats[i]) {
						found = true;
						break;
					}
				if (!found) {
					ids.PushBack(mats[i]);
					tot.PushBack(weights[i]);
				} else
					tot[k] += weights[i];
			}
			uint16 best = ids[0];
			float32 bestA = tot[0];
			for (uint32 k = 1; k < (uint32)ids.Size(); ++k) {
				const float32 ref = (bestA > tot[k]) ? bestA : tot[k];
				const float32 tol = ((ref > 1.f) ? ref : 1.f) * 1e-6f;
				if (tot[k] > bestA + tol) {
					best = ids[k];
					bestA = tot[k];
				} else if (tot[k] >= bestA - tol && ids[k] < best) {
					best = ids[k]; // egalite d'aire : l'indice le plus bas tranche
					if (tot[k] > bestA)
						bestA = tot[k];
				}
			}
			return best;
		}

		// OMBRAGE FUSIONNE : le OU. Ecrit une fois, applique aux MEMES contributeurs
		// que le materiau, donc par la MEME table de parente.
		//
		// ⚠ POURQUOI DEUX REGLES D'AGREGATION ET NON UNE. La table de parente est
		// unique — c'est elle qui devait l'etre — mais les deux attributs n'ont pas
		// la meme nature : `smooth` est un BOOLEEN dont la reunion a un sens (« au
		// moins un contributeur etait lisse »), un index de materiau n'en a pas
		// (l'union de deux couleurs n'est pas une couleur). Appliquer la dominance
		// par l'aire a `smooth` ferait basculer a FLAT une face lissee des qu'un
		// voisin plat et plus grand la rejoint : une regression d'ombrage visible,
		// pour la seule satisfaction d'avoir une phrase unique.
		//   > Une regle unique qui degrade un cas reel n'est pas plus simple, elle
		//   > est seulement plus courte a enoncer.
		uint8 EM_SmoothMerged(const uint8 *smooths, uint32 n) {
			if (!smooths)
				return 0;
			for (uint32 i = 0; i < n; ++i)
				if (smooths[i])
					return 1;
			return 0;
		}

		// Nombre de contributeurs dont le materiau N'EST PAS celui retenu. C'est la
		// PERTE, et elle se compte — elle ne se suppose pas nulle.
		uint32 EM_MaterialLost(const uint16 *mats, uint32 n, uint16 retenu) {
			uint32 k = 0;
			for (uint32 i = 0; i < n; ++i)
				if (mats[i] != retenu)
					++k;
			return k;
		}

		// ATTRIBUT D'UNE FACE CREEE (sans mere) : elle herite de ses faces VOISINES.
		// `poids[i]` = longueur de contour que la face creee partage avec la voisine i.
		// Accumule dans `outLost` le nombre de voisines dont le materiau n'a pas ete
		// retenu — la perte, comptee et non supposee. Le compteur est ACCUMULATIF :
		// une operation cree plusieurs faces, et c'est leur total qui interesse.
		NkEditMesh::FaceAttrib EM_AttribFromNeighbours(const uint16 *mats, const uint8 *smooths,
															  const uint8 *traits, const float32 *weights, uint32 n,
															  uint32 *outLost) {
			NkEditMesh::FaceAttrib a;
			if (n == 0)
				return a; // aucune voisine : slot 0 et FLAT, faute de mieux — et rien de perdu
			a.material = EM_MaterialDominant(mats, weights, n);
			a.smooth = EM_SmoothMerged(smooths, n);
			// Unanimite : en cas de doute le trait ne s'etend pas (voir EM_UnanimousStroke).
			a.stroke = EM_UnanimousStroke(traits, n);
			// UNE FACE SANS MERE NE PORTE PAS LE TRAIT, et c'est un choix, pas un
			// oubli. Ces faces naissent ENTRE des voisines (la bande d'un biseau, le
			// pont d'une coupe) : leur faire heriter du trait l'elargirait a chaque
			// operation jusqu'a couvrir l'objet, et personne ne saurait quand ca a
			// commence. Le trait ne grandit donc pas tout seul ; il ne retrecit pas
			// non plus, puisque toute face AYANT une mere en herite.
			// CONDITION DE RETRAIT : si la mesure montre un trait troue apres biseau,
			// c'est ici que ca se corrige, avec EM_TraitDominant deja ecrite.
			if (outLost)
				*outLost += EM_MaterialLost(mats, n, a.material);
			return a;
		}

		uint32 NkEditMesh::Quadify(float32 coplanarDot) {
			uint32 materiauxPerdus = 0;
			// Paires de triangles CONSÉCUTIFS (issus de la triangulation quad-par-quad).
			for (uint32 f1 = 0; f1 + 1 < (uint32)faces.Size(); f1 += 2) {
				const uint32 f2 = f1 + 1;
				if (!faces[f1].alive || !faces[f2].alive)
					continue;
				if (FaceSize(f1) != 3 || FaceSize(f2) != 3)
					continue;
				if (faces[f1].normal.Dot(faces[f2].normal) < coplanarDot)
					continue;
				// Demi-arête partagée h (dans f1) dont le twin est dans f2.
				NkEmId h = NK_EM_INVALID, start = faces[f1].hedge, hh = start;
				uint32 guard = 0;
				do {
					const NkEmId tw = hedges[hh].twin;
					if (tw != NK_EM_INVALID && hedges[tw].alive && hedges[tw].face == f2) {
						h = hh;
						break;
					}
					hh = hedges[hh].next;
				} while (hh != start && ++guard < 100000u);
				if (h == NK_EM_INVALID)
					continue; // triangles non adjacents
				// AIRES MESUREES AVANT LA COUTURE : apres, f2 est morte (aire 0) et
				// f1 porte deja le quad. Les lire trop tard ferait gagner f1 a tous
				// les coups — c'est-a-dire une regle qui ne peut pas departager.
				const float32 aires[2] = {FaceArea((NkEmId)f1), FaceArea((NkEmId)f2)};
				const uint16 mats[2] = {faces[f1].material, faces[f2].material};
				const NkEmId tw = hedges[h].twin;
				const NkEmId hA = hedges[h].next, hB = hedges[hA].next;	 // f1 : b->c, c->a
				const NkEmId hC = hedges[tw].next, hD = hedges[hC].next; // f2 : a->d, d->b
				hedges[hB].next = hC;
				hedges[hD].next = hA; // recoud la boucle quad
				hedges[hA].face = f1;
				hedges[hB].face = f1;
				hedges[hC].face = f1;
				hedges[hD].face = f1;
				faces[f1].hedge = hA;
				// f1 survit et absorbe f2 : l'ombrage doit suivre. Les deux triangles d'un
				// meme quad source portent normalement le meme reglage, mais on prend le OU
				// pour ne jamais perdre un lissage lors de la fusion.
				// Passe par EM_SmoothMerged, comme Dissolve : le OU etait ecrit ici en
				// clair, et le second site de fusion aurait eu a le re-decider.
				{
					const uint8 sm[2] = {faces[f1].smooth, faces[f2].smooth};
					faces[f1].smooth = EM_SmoothMerged(sm, 2u);
				}
				// MATERIAU : contributeur dominant par l'aire, egalite tranchee par
				// l'indice le plus bas. Un materiau ne se re-derive pas — contrairement
				// a `smooth` juste au-dessus, qu'un OU suffit a conserver parce qu'il
				// n'a que deux etats. Ici, ne rien faire equivaudrait a « f1 gagne
				// toujours », c'est-a-dire a laisser l'ORDRE DE PARCOURS decider.
				{
					const uint16 retenu = EM_MaterialDominant(mats, aires, 2u);
					materiauxPerdus += EM_MaterialLost(mats, 2u, retenu);
					faces[f1].material = retenu;
				}
				faces[f2].alive = 0;
				const uint32 a = hedges[h].origin, b = hedges[tw].origin;
				hedges[h].alive = 0;
				hedges[tw].alive = 0;
				hedges[h].face = NK_EM_INVALID;
				hedges[tw].face = NK_EM_INVALID;
				verts[a].hedge = hC;
				verts[b].hedge = hA; // repointe (h/tw morts)
			}
			RecomputeNormals();
			return materiauxPerdus;
		}

		// Grille de hachage spatiale : positions quantifiées au pas `eps` puis hachées. Les
		// sommets STRICTEMENT identiques (cas des primitives, qui réutilisent les mêmes
		// coordonnées pour chaque face) tombent forcément dans la même cellule. O(n) : aucune
		// comparaison par paires.
		void NkEditMesh::BuildVertexMerge(NkVector<uint32> &canon, float32 eps) const {
			const uint32 n = (uint32)verts.Size();
			canon.Resize(n);
			if (eps <= 0.f)
				eps = 1e-4f;
			const float32 inv = 1.f / eps;
			NkEmFlatMap cell(n);
			for (uint32 i = 0; i < n; ++i) {
				const NkVec3f p = verts[i].pos;
				// Arrondi (et non plancher) : deux coordonnées EXACTEMENT égales donnent la
				// même clé quel que soit leur signe.
				const int64 qx = (int64)(p.x * inv + (p.x >= 0.f ? 0.5f : -0.5f));
				const int64 qy = (int64)(p.y * inv + (p.y >= 0.f ? 0.5f : -0.5f));
				const int64 qz = (int64)(p.z * inv + (p.z >= 0.f ? 0.5f : -0.5f));
				const uint64 key =
					((uint64)(qx & 0x1FFFFF)) | (((uint64)(qy & 0x1FFFFF)) << 21) | (((uint64)(qz & 0x1FFFFF)) << 42);
				const uint32 *found = cell.Find(key);
				if (found)
					canon[i] = *found; // rattaché au représentant du groupe
				else {
					canon[i] = i;
					cell.Insert(key, i);
				}
			}
		}

		void NkEditMesh::PropagateSelectionToCoincident() {
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			const uint32 n = (uint32)verts.Size();
			NkVector<uint8> repSel;
			repSel.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				repSel[i] = 0;
			// Le rang est propage AVEC la selection : sans cela, une copie coincidente
			// activee par propagation entrerait dans l'historique avec le rang 0 (ou,
			// pire, un rang plus recent), et « le premier selectionne » pourrait
			// designer une copie que l'utilisateur n'a jamais cliquee. On retient donc,
			// par identite soudee, le PLUS PETIT rang non nul rencontre.
			NkVector<uint32> repOrder;
			repOrder.Resize(n);
			for (uint32 i = 0; i < n; ++i)
				repOrder[i] = 0;
			for (uint32 i = 0; i < n; ++i)
				if (verts[i].sel) {
					repSel[canon[i]] = 1;
					const uint32 o = verts[i].selOrder;
					if (o != 0 && (repOrder[canon[i]] == 0 || o < repOrder[canon[i]]))
						repOrder[canon[i]] = o;
				}
			for (uint32 i = 0; i < n; ++i) {
				verts[i].sel = repSel[canon[i]];
				verts[i].selOrder = verts[i].sel ? repOrder[canon[i]] : 0u;
			}
		}

		void NkEditMesh::LinkTwins() {
			// ⚠ Les jumeaux sont appariés sur l'IDENTITÉ TOPOLOGIQUE (position soudée), PAS
			// sur les indices bruts : sinon, avec des sommets dupliqués par face (primitives),
			// aucune demi-arête ne trouve son opposée dans la face voisine et le maillage
			// reste une collection de faces isolées (loop cut qui ne boucle pas, cage qui
			// compte les arêtes en double). Les attributs par coin ne sont pas touchés
			// -> rendu strictement inchangé.
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			const uint32 nv = (uint32)canon.Size();
			auto C = [&](uint32 v) -> uint64 {
				// Indice canonique du sommet.
				return (uint64)((v < nv) ? canon[v] : v);
			};
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h)
				hedges[h].twin = NK_EM_INVALID;
			NkEmFlatMap map((uint32)hedges.Size());
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h) {
				if (!hedges[h].alive || hedges[h].next == NK_EM_INVALID)
					continue;
				const uint64 o = C(hedges[h].origin);
				const uint64 d = C(hedges[hedges[h].next].origin);
				if (o == d)
					continue;					  // arête dégénérée
				const uint64 opp = (d << 32) | o; // demi-arête opposée (d->o)
				const uint32 *found = map.Find(opp);
				if (found && hedges[*found].twin == NK_EM_INVALID) {
					hedges[h].twin = (NkEmId)*found;
					hedges[*found].twin = h;
				} else if (!found) {
					map.Insert((o << 32) | d, h);
				}
			}
		}

		void NkEditMesh::GetFaceVerts(NkEmId f, NkVector<NkEmId> &out) const {
			out.Clear();
			if (f >= (NkEmId)faces.Size())
				return;
			const NkEmId start = faces[f].hedge;
			if (start == NK_EM_INVALID)
				return;
			NkEmId h = start;
			uint32 guard = 0;
			do {
				out.PushBack(hedges[h].origin);
				h = hedges[h].next;
				if (++guard > 100000u)
					break; // garde-fou (topologie cassée)
			} while (h != start && h != NK_EM_INVALID);
		}

		// CONVENTION DE WINDING — le moteur rend en FRONT = HORAIRE (cf. primitives
		// NkMeshSystem : le cube déclare n[4]={0,1,0} pour la face du dessus dont la
		// boucle {3,7,6,2} donne (p1-p0)x(p2-p0) = -Y). Le produit vectoriel « CCW »
		// standard sort donc des normales INVERSÉES : on prend l'opposé (p2-p0)x(p1-p0).
		// Sans ça : éclairage retourné sur le maillage édité, extrusions vers l'INTÉRIEUR
		// et orientation « Normal » du gizmo à l'envers.
		NkVec3f NkEmFaceCross(const NkVec3f &p0, const NkVec3f &p1, const NkVec3f &p2) {
			return (p2 - p0).Cross(p1 - p0);
		}

		// (09/11/2026) LE SEUIL D'UNE NORMALE EST CELUI DE SON PROBLEME, pas celui de `NkVec3f::Len()`.
		// `Len()` rend 0 sous 1e-6 (NkVec.h, defaut A2, garde tel quel : le tissu en depend). Le produit
		// vectoriel d'une face est son AIRE (x 2) : une face de moins de 0,5 mm2 (en metres) sortait avec la
		// normale de REPLI (0, 1, 0), eclairee comme un plafond. Mesure : NKAvatar au niveau 2 (deux
		// subdivisions), 56 320 sommets sur 879 488 avec (0, 1, 0) aux plis des paupieres, des levres et des
		// narines, rendus en TACHES BLANCHES. Ici la longueur se reprend SANS garde quand l'ancienne a echoue :
		// le repli ne vaut plus que pour une face DEGENEREE (sinus de son angle sous kNkEmSinusDegenere) ou un
		// sommet dont les faces S'ANNULENT (somme sous kNkEmSinusDegenere de la somme des longueurs). Au-dessus
		// de l'ancien seuil, rien ne change (le meme `Len()`, au bit pres).
		static const float32 kNkEmSinusDegenere = 1e-5f;

		static inline float32 NkEmRawLength(const NkVec3f &v) {
			return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
		}

		// La longueur d'une normale, `Len()` d'abord ; sous son seuil, la longueur brute si elle depasse
		// `kNkEmSinusDegenere * reference` (reference : |e1| |e2| pour une face, la somme des longueurs pour un
		// sommet). 0 si le vecteur est vraiment degenere.
		// CONTRE-EPREUVE : `NK_EM_NORMALES_SEUIL_LEN=1` (lu une fois) rend l'ancien seuil absolu de Len().
		static bool NkEmNormalsThresholdLen() {
			static const int32 v = [] {
				const char *e = getenv("NK_EM_NORMALES_SEUIL_LEN");
				return (e && e[0] == '1') ? 1 : 0;
			}();
			return v != 0;
		}

		static inline float32 NkEmNormalLength(const NkVec3f &n, float32 reference) {
			const float32 l = n.Len();
			if (l > 1e-8f)
				return l;
			if (NkEmNormalsThresholdLen())
				return 0.f;
			const float32 brute = NkEmRawLength(n);
			return (brute > 0.f && brute > kNkEmSinusDegenere * reference) ? brute : 0.f;
		}

		void NkEditMesh::RecomputeNormals() {
			const uint32 nv = (uint32)verts.Size();
			const uint32 nf = (uint32)faces.Size();
			// 1) Normale de chaque face (vecteur NON normalisé = pondération par l'aire).
			NkVector<NkVec3f> fn;
			fn.Resize(nf);
			bool anySmooth = false;
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < nf; ++f) {
				fn[f] = {0.f, 0.f, 0.f};
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				if (loop.Size() < 3)
					continue;
				const NkVec3f p0 = verts[loop[0]].pos, p1 = verts[loop[1]].pos, p2 = verts[loop[2]].pos;
				NkVec3f n = NkEmFaceCross(p0, p1, p2);
				// (09/11/2026) le seuil de la face, pas celui de Len() (voir NkEmNormalLength)
				const float32 l = NkEmNormalLength(n, NkEmRawLength(p1 - p0) * NkEmRawLength(p2 - p0));
				faces[f].normal = (l > 0.f) ? n * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
				fn[f] = n;
				if (faces[f].smooth)
					anySmooth = true;
			}
			// 2) Accumulation FLAT (par index de sommet) — chemin historique, aucun coût
			//    supplémentaire tant qu'aucune face n'est lissée.
			NkVector<NkVec3f> flatAcc;
			flatAcc.Resize(nv);
			for (uint32 i = 0; i < nv; ++i)
				flatAcc[i] = {0.f, 0.f, 0.f};
			// (09/11/2026) la SOMME DES LONGUEURS des normales versees a chaque sommet : la reference du seuil
			// relatif (NkEmNormalLength), qui distingue des faces qui s'annulent de faces simplement petites
			NkVector<float32> flatMag, smoothMag;
			flatMag.Resize(nv, 0.f);
			// 3) Accumulation SMOOTH (par sommet SOUDÉ) : seules les faces smooth y
			//    contribuent, et toutes les copies coïncidentes partagent le résultat.
			NkVector<uint32> canon;
			NkVector<NkVec3f> smoothAcc;
			NkVector<uint8> vertSmooth; // 1 = le sommet appartient à >=1 face lissée
			if (anySmooth) {
				BuildVertexMerge(canon);
				smoothAcc.Resize(nv);
				smoothMag.Resize(nv, 0.f);
				vertSmooth.Resize(nv);
				for (uint32 i = 0; i < nv; ++i) {
					smoothAcc[i] = {0.f, 0.f, 0.f};
					vertSmooth[i] = 0;
				}
			}
			auto C = [&](uint32 v) {
				// Indice canonique du sommet.
				return (anySmooth && v < (uint32)canon.Size()) ? canon[v] : v;
			};
			for (uint32 f = 0; f < nf; ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts(f, loop);
				if (loop.Size() < 3)
					continue;
				const bool sm = anySmooth && faces[f].smooth != 0;
				const float32 mf = NkEmRawLength(fn[f]);
				for (uint32 k = 0; k < (uint32)loop.Size(); ++k) {
					const uint32 v = loop[k];
					if (v >= nv)
						continue;
					if (sm) {
						const uint32 c = C(v);
						if (c < nv) {
							smoothAcc[c] = smoothAcc[c] + fn[f];
							smoothMag[c] += mf;
						}
						vertSmooth[v] = 1;
					} else {
						flatAcc[v] = flatAcc[v] + fn[f];
						flatMag[v] += mf;
					}
				}
			}
			// 4) Normale finale du sommet. Un sommet touché À LA FOIS par des faces flat et
			//    des faces smooth (possible seulement si l'index est PARTAGÉ entre faces —
			//    les primitives, elles, dupliquent les coins) mélange les deux contributions :
			//    limite assumée de la structure, qui porte UNE normale par SOMMET et non par
			//    COIN (comme Blender le ferait avec des « loops »).
			for (uint32 i = 0; i < nv; ++i) {
				NkVec3f n = flatAcc[i];
				float32 sum = flatMag[i];
				if (anySmooth && vertSmooth[i]) {
					const uint32 c = C(i);
					if (c < nv) {
						n = n + smoothAcc[c];
						sum += smoothMag[c];
					}
				}
				// (09/11/2026) le seuil du sommet, pas celui de Len() (voir NkEmNormalLength). Contre-epreuve :
				// `NK_EM_NORMALES_SEUIL_LEN=1`, l'ancien seuil absolu (les taches blanches du niveau 2 reviennent).
				const float32 l = NkEmNormalLength(n, sum);
				verts[i].normal = (l > 0.f) ? n * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
			}
		}

		bool NkEditMesh::SetShadeSmooth(bool smooth, bool selectedOnly) {
			RefreshFaceSel(); // en tete : la validite se calcule une fois, pas par face
			const uint8 want = smooth ? (uint8)1 : (uint8)0;
			// Y a-t-il au moins une face sélectionnée ? Sinon on traite TOUT le maillage
			// (équivalent du « Shade Smooth » appliqué à l'objet entier).
			bool anySel = false;
			if (selectedOnly)
				for (uint32 f = 0; f < (uint32)faces.Size() && !anySel; ++f)
					if (faces[f].alive && FaceIsSelected(f))
						anySel = true;
			bool changed = false;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				if (anySel && !FaceIsSelected(f))
					continue;
				if (faces[f].smooth != want) {
					faces[f].smooth = want;
					changed = true;
				}
			}
			if (changed)
				RecomputeNormals();
			return changed;
		}

		bool NkEditMesh::AnyFaceSmooth() const {
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f)
				if (faces[f].alive && faces[f].smooth)
					return true;
			return false;
		}

		bool NkEditMesh::AllFacesSmooth() const {
			bool any = false;
			for (uint32 f = 0; f < (uint32)faces.Size(); ++f) {
				if (!faces[f].alive)
					continue;
				any = true;
				if (!faces[f].smooth)
					return false;
			}
			return any;
		}

		// Demi-arête vivante correspondant à l'arête (a,b), comparée sur l'IDENTITÉ
		// TOPOLOGIQUE (sommets soudés) : deux faces voisines n'emploient pas les mêmes
		// indices pour l'arête qu'elles partagent.
		static NkEmId NkEmFindHedge(const NkEditMesh &m, const NkVector<uint32> &canon, uint32 a, uint32 b) {
			const uint32 n = (uint32)canon.Size();
			auto C = [&](uint32 v) {
				// Indice canonique du sommet.
				return (v < n) ? canon[v] : v;
			};
			const uint32 ca = C(a), cb = C(b);
			for (uint32 h = 0; h < (uint32)m.hedges.Size(); ++h) {
				if (!m.hedges[h].alive || m.hedges[h].next == NK_EM_INVALID)
					continue;
				const uint32 o = C(m.hedges[h].origin), d = C(m.hedges[m.hedges[h].next].origin);
				if ((o == ca && d == cb) || (o == cb && d == ca))
					return (NkEmId)h;
			}
			return NK_EM_INVALID;
		}

		// -- ADJACENCE TOPOLOGIQUE POUR LES BOUCLES ---------------------------------
		// Valence (nb d'ARETES uniques incidentes) et « sur un bord » de chaque sommet
		// CANONIQUE (soude). Ces deux informations sont ce qui distingue, facon Blender,
		// un coin de cube (ferme, valence 3) d'un bord de grille (ouvert, valence 3 lui
		// aussi) : sans elles, la boucle derive sur l'un ou deborde sur l'autre.
		struct NkEmVertAdj {
				NkVector<uint16> valence;	// nb d'aretes uniques au sommet canonique
				NkVector<uint8> onBoundary; // 1 = au moins une arete incidente sans jumeau
		};

		static void NkEmBuildVertAdj(const NkEditMesh &m, const NkVector<uint32> &canon, NkEmVertAdj &out) {
			const uint32 nv = (uint32)m.verts.Size();
			const uint32 nc = (uint32)canon.Size();
			auto C = [&](uint32 v) {
				// Indice canonique du sommet.
				return (v < nc) ? canon[v] : v;
			};
			out.valence.Resize(nv);
			out.onBoundary.Resize(nv);
			for (uint32 i = 0; i < nv; ++i) {
				out.valence[i] = 0;
				out.onBoundary[i] = 0;
			}
			NkHashMap<uint64, uint8> seen;
			seen.Reserve((uint32)m.hedges.Size());
			for (uint32 h = 0; h < (uint32)m.hedges.Size(); ++h) {
				if (!m.hedges[h].alive || m.hedges[h].next == NK_EM_INVALID)
					continue;
				const uint32 o = C(m.hedges[h].origin), d = C(m.hedges[m.hedges[h].next].origin);
				if (o == d || o >= nv || d >= nv)
					continue;
				if (m.hedges[h].twin == NK_EM_INVALID) { // arete de BORD (maillage ouvert)
					out.onBoundary[o] = 1;
					out.onBoundary[d] = 1;
				}
				const uint32 lo = o < d ? o : d, hi = o < d ? d : o;
				const uint64 key = ((uint64)lo << 32) | hi;
				if (seen.Find(key))
					continue; // arete deja comptee (l'autre demi-arete)
				seen.InsertOrAssign(key, (uint8)1);
				out.valence[o] = (uint16)(out.valence[o] + 1);
				out.valence[d] = (uint16)(out.valence[d] + 1);
			}
		}

		// -- EDGE LOOP (Alt+clic) : REGLES DE BLENDER --------------------------------
		// La boucle avance d'arete en arete ; a chaque sommet traverse, la regle depend de
		// sa VALENCE (c'est exactement ce que fait le « loop walker » de Blender) :
		//
		//  - valence 4, sommet INTERIEUR (grille de quads reguliere) -> on CONTINUE TOUT
		//    DROIT : l'arete opposee a celle d'ou l'on vient, via next(twin(next(h))). La
		//    boucle file donc tout droit jusqu'au bord du maillage.
		//
		//  - valence 3, sommet INTERIEUR (coin ferme : TOUS les coins d'un cube brut) :
		//    « tout droit » n'existe pas. Blender ne derive PAS au hasard, la boucle suit
		//    le BORD DE LA FACE courante, c.-a-d. next(h). Sur un cube elle referme donc
		//    l'ANNEAU DE 4 ARETES qui fait le tour (le contour de la face cliquee) - au
		//    lieu des 7 aretes que donnait next(twin(next(h))) : cette regle-la tournait
		//    d'une face a chaque coin, puis repartait dans l'autre sens au 2e passage, en
		//    cumulant DEUX anneaux distincts moins l'arete de depart (4 + 4 - 1 = 7).
		//
		//  - sommet de BORD (une arete incidente sans jumeau : bord d'une grille ouverte),
		//    POLE (valence != 3 et != 4), ou face non-quad -> la boucle S'ARRETE.
		//    ATTENTION : c'est ici que la distinction bord/interieur est indispensable, un
		//    sommet du bord d'une grille est AUSSI de valence 3 mais ne doit surtout pas
		//    partir le long du bord - Blender s'y arrete.
		void NkEditMesh::GetEdgeLoop(uint32 a, uint32 b, NkVector<uint32> &outPairs) const {
			outPairs.Clear();
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			const NkEmId h0 = NkEmFindHedge(*this, canon, a, b);
			if (h0 == NK_EM_INVALID)
				return;
			const uint32 nc = (uint32)canon.Size();
			auto C = [&](uint32 v) {
				// Indice canonique du sommet.
				return (v < nc) ? canon[v] : v;
			};
			NkEmVertAdj adj;
			NkEmBuildVertAdj(*this, canon, adj);
			NkHashMap<uint64, uint8> seen;
			auto emit = [&](NkEmId h) -> bool { // false si l'arete etait DEJA dans la boucle
				const uint32 o = hedges[h].origin, d = hedges[hedges[h].next].origin;
				const uint32 co = C(o), cd = C(d);
				const uint32 lo = co < cd ? co : cd, hi = co < cd ? cd : co;
				const uint64 key = ((uint64)lo << 32) | hi;
				if (seen.Find(key))
					return false;
				seen.InsertOrAssign(key, (uint8)1);
				outPairs.PushBack(o);
				outPairs.PushBack(d);
				return true;
			};
			// Avance d'un cran : h va (u -> v) ; renvoie la demi-arete sortante de v qui
			// prolonge la boucle selon les regles ci-dessus. NK_EM_INVALID = fin de boucle.
			auto step = [&](NkEmId h) -> NkEmId {
				if (h == NK_EM_INVALID || FaceSize(hedges[h].face) != 4)
					return NK_EM_INVALID;		  // on ne progresse qu'a travers des QUADS
				const NkEmId hn = hedges[h].next; // v -> w, dans la MEME face
				if (hn == NK_EM_INVALID)
					return NK_EM_INVALID;
				const uint32 v = C(hedges[hn].origin); // sommet traverse
				if (v >= (uint32)adj.valence.Size())
					return NK_EM_INVALID;
				if (adj.onBoundary[v])
					return NK_EM_INVALID; // bord du maillage -> Blender s'arrete
				const uint16 val = adj.valence[v];
				if (val == 4) {
					// RadialTwin et non `twin` : sur une arete portee par plus de deux
					// faces, `twin` en designe une ARBITRAIREMENT et la boucle basculait
					// sur une branche que personne n'avait choisie, sans le dire. On
					// s'arrete, comme Blender.
					const NkEmId tw = RadialTwin(hn); // w -> v, face voisine
					if (tw == NK_EM_INVALID)
						return NK_EM_INVALID;
					return hedges[tw].next; // v -> x : l'arete OPPOSEE a celle d'ou l'on vient
				}
				if (val == 3)
					return hn;		  // coin ferme : on suit le contour de la face (anneau du cube)
				return NK_EM_INVALID; // pole -> arret
			};
			emit(h0);
			// Sens AVANT. Si l'on retombe sur une arete deja emise, la boucle est FERMEE :
			// inutile (et nuisible) d'explorer le sens arriere - c'est exactement ce qui
			// faisait cumuler deux anneaux sur un cube.
			bool closed = false;
			{
				NkEmId h = h0;
				uint32 guard = 0;
				while (h != NK_EM_INVALID && ++guard < 100000u) {
					h = step(h);
					if (h == NK_EM_INVALID)
						break; // bord / pole atteint : boucle OUVERTE
					if (!emit(h)) {
						closed = true; // on a reboucle
						break;
					}
				}
			}
			if (closed)
				return;
			// Sens ARRIERE (boucle ouverte : grille, bord de maillage) - on repart du jumeau,
			// qui pointe dans l'autre sens. Meme regle : pas de jumeau unique, pas de
			// sens arriere.
			NkEmId h = RadialTwin(h0);
			uint32 guard = 0;
			while (h != NK_EM_INVALID && ++guard < 100000u) {
				h = step(h);
				if (h == NK_EM_INVALID || !emit(h))
					break;
			}
		}

		// -- FACE LOOP / EDGE RING (Alt+clic en mode FACE) ---------------------------
		// Anneau des faces traversees par l'arete (a,b) : de quad en quad par l'arete
		// OPPOSEE (meme parcours que le loop cut). Sur un cube brut cela donne bien les 4
		// faces qui font le tour. Si l'anneau bute sur un BORD, on repart dans l'AUTRE
		// sens depuis l'arete de depart, pour ne pas rendre une demi-boucle.
		void NkEditMesh::GetFaceLoop(uint32 a, uint32 b, NkVector<NkEmId> &outFaces) const {
			outFaces.Clear();
			NkVector<uint32> canon;
			BuildVertexMerge(canon);
			const NkEmId hStart = NkEmFindHedge(*this, canon, a, b);
			if (hStart == NK_EM_INVALID)
				return;
			NkHashMap<uint64, uint8> seenF;
			// Parcourt l'anneau depuis h ; renvoie true si l'anneau s'est REFERME sur h0.
			auto walk = [&](NkEmId h, NkEmId h0) -> bool {
				uint32 guard = 0;
				while (h != NK_EM_INVALID && ++guard < 100000u) {
					const NkEmId f = hedges[h].face;
					if (f == NK_EM_INVALID || f >= (NkEmId)faces.Size() || !faces[f].alive)
						return false;
					if (!seenF.Find((uint64)f)) {
						seenF.InsertOrAssign((uint64)f, (uint8)1);
						outFaces.PushBack(f);
					}
					if (FaceSize(f) != 4)
						return false; // l'anneau ne traverse que des quads
					const NkEmId hn = hedges[h].next;
					if (hn == NK_EM_INVALID)
						return false;
					const NkEmId hOpp = hedges[hn].next; // arete opposee du quad
					if (hOpp == NK_EM_INVALID)
						return false;
					const NkEmId tw = hedges[hOpp].twin;
					if (tw == NK_EM_INVALID)
						return false; // bord -> anneau ouvert de ce cote
					if (tw == h0)
						return true; // anneau referme
					h = tw;
				}
				return false;
			};
			if (walk(hStart, hStart))
				return; // anneau complet
			const NkEmId back = hedges[hStart].twin;
			if (back != NK_EM_INVALID)
				walk(back, back);
		}

		bool NkEditMesh::FaceIsSelected(NkEmId f) const {
			if (f >= (NkEmId)faces.Size() || !faces[f].alive)
				return false;
			// L'INTENTION D'ABORD. La deduction ci-dessous reste le repli, et elle
			// reste juste pour tout ce qui vient du niveau SOMMET (boite, lasso, tout
			// selectionner) : c'est la qu'on veut deduire.
			if (faceSelOk)
				return faces[f].sel != 0;
			const NkEmId start = faces[f].hedge;
			if (start == NK_EM_INVALID)
				return false;
			NkEmId h = start;
			uint32 guard = 0, n = 0;
			do {
				const uint32 o = hedges[h].origin;
				if (o >= (uint32)verts.Size() || !verts[o].sel)
					return false;
				++n;
				h = hedges[h].next;
				if (++guard > 100000u)
					break;
			} while (h != start && h != NK_EM_INVALID);
			return n >= 3;
		}

		uint32 NkEditMesh::EdgeFaces(uint32 a, uint32 b, NkEmId &f0, NkEmId &f1) const {
			f0 = NK_EM_INVALID;
			f1 = NK_EM_INVALID;
			uint32 n = 0;
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h) {
				if (!hedges[h].alive || hedges[h].next == NK_EM_INVALID)
					continue;
				const uint32 o = hedges[h].origin, d = hedges[hedges[h].next].origin;
				if (!((o == a && d == b) || (o == b && d == a)))
					continue;
				const NkEmId f = hedges[h].face;
				if (f == NK_EM_INVALID || f >= (NkEmId)faces.Size() || !faces[f].alive)
					continue;
				if (n == 0) {
					f0 = f;
					n = 1;
				} else if (f != f0) {
					f1 = f;
					return 2;
				}
			}
			return n;
		}

		void NkEditMesh::GetUniqueEdges(NkVector<uint32> &outPairs) const {
			outPairs.Clear();
			// Aretes FILAIRES d'abord : elles n'ont AUCUNE demi-arete, donc la boucle
			// ci-dessous ne peut pas les trouver. Sans ce premier passage, un segment
			// cree avec F serait invisible en fil de fer — il existerait dans la
			// structure sans jamais etre dessine.
			for (uint32 e = 0; e < (uint32)edges.Size(); ++e) {
				if (!edges[e].alive || edges[e].faceCount != 0)
					continue;
				outPairs.PushBack(edges[e].v0);
				outPairs.PushBack(edges[e].v1);
			}
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h) {
				if (!hedges[h].alive)
					continue; // arête interne dissoute (quadify)
				const NkEmId tw = hedges[h].twin;
				if (tw == NK_EM_INVALID || h < tw) { // une seule des deux demi-arêtes
					const uint32 o = hedges[h].origin;
					const uint32 d = hedges[hedges[h].next].origin;
					outPairs.PushBack(o);
					outPairs.PushBack(d);
				}
			}
		}
	} // namespace renderer
} // namespace nkentseu
