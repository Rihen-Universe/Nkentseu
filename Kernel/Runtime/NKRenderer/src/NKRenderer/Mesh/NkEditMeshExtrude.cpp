/**
 * @file NkEditMeshExtrude.cpp
 * @brief NkEditMesh : raccord local des jumelles, extrusions et suppression.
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

		// ── RE-APPARIEMENT LOCAL DES JUMELLES ───────────────────────────────────
		// CE QU'ELLE REMPLACE, ET CE QU'ELLE NE PEUT PAS REMPLACER
		// `LinkTwins` global fait trois choses en O(MAILLAGE) : l'identite soudee,
		// la remise a zero de TOUTES les jumelles, puis un appariement par table sur
		// TOUTES les demi-aretes. La sonde de phases lui attribue 46 % du cout d'une
		// extrusion en place — de loin le premier poste.
		// 🔴 RE-MESURE DU 2026-08-29 : CE 46 % NE TIENT PLUS, ET IL A VOYAGE.
		// Sonde `NkEmIpPhases`, grille 128x128, 7 executions : sur l'extrusion EN
		// PLACE, `LinkTwins` fait 25,7 % en selection globale et 11,2 % en locale --
		// et en locale `LinkTwinsLocal` est DEJA pris 7 fois sur 7, donc ces 11,2 %
		// sont ce qui reste APRES localisation. Le premier poste est `CompactDead`
		// (31,3 % en local), pas celui-ci.
		// ⚠ ET SURTOUT : ce chiffre decrit l'extrusion EN PLACE, qui n'a AUCUN
		// appelant de production (seul le harnais l'appelle). Il a ete cite comme
		// s'il decrivait le chemin par la soupe, ou la mesure donne 18-25 %. Une
		// mesure juste sur un chemin mort reste une mesure sur un chemin mort, y
		// compris quand on la recopie de bonne foi. Dater et dire le chemin.
		//
		// ⚠ MAIS L'APPARIEMENT GLOBAL EST UN « PREMIER ARRIVE » SUR TOUT LE MAILLAGE,
		// et cela ne se localise PAS en general. Des que deux demi-aretes portent la
		// meme cle orientee — ce qui arrive exactement quand des sommets se
		// superposent — le resultat depend de l'ordre de parcours de la TOTALITE des
		// demi-aretes. C'est le cas `offset = 0`, ou la nappe extrudee retombe sur
		// l'originale. Le reproduire localement demanderait de refaire le parcours
		// global, c'est-a-dire de ne rien localiser.
		//
		// On ne triche donc pas : on DETECTE cette ambiguite et on retombe sur le
		// chemin global. La condition est locale et exacte — un sommet duplique dont
		// l'identite soudee n'est pas lui-meme s'est pose sur un sommet existant.
		//
		// QUAND ELLE S'APPLIQUE, POURQUOI ELLE SUFFIT
		// L'ensemble a re-apparier se FERME en un pas : les demi-aretes du capuchon
		// (leur sommet d'origine a change), celles des parois (elles sont neuves), et
		// les ANCIENNES jumelles des premieres — car une demi-arete restee dehors qui
		// pointait vers un capuchon pointe maintenant dans le vide. Rien d'autre ne
		// peut avoir besoin de changer : si une demi-arete hors de cet ensemble
		// devait s'apparier a une demi-arete de l'ensemble, sa jumelle d'avant etait
		// deja dans l'ensemble, donc elle y serait aussi.
		//
		// Rend false si l'ambiguite est detectee ; l'appelant appelle alors
		// `LinkTwins()`.
		bool NkEditMesh::LinkTwinsLocal(const NkVector<NkEmId> &touchees, const NkVector<uint32> &copies, uint32 nv0) {
			BuildVertexMerge(canonOf);
			const uint32 nc = (uint32)canonOf.Size();
			// ── LA CONDITION D'AMBIGUITE, ET CE QU'ELLE NE DOIT PAS CONFONDRE ────
			// `BuildVertexMerge` donne a chaque cellule le PREMIER sommet qui l'occupe.
			// Une copie ajoutee en fin de tableau n'est donc son propre representant
			// que si sa position etait libre.
			//
			// ⚠ PREMIERE VERSION, TROP LARGE : elle refusait des qu'une copie n'etait
			// pas son propre representant. Or deux copies peuvent tres bien se
			// confondre ENTRE ELLES -- c'est le cas de toute primitive qui duplique
			// ses sommets par face (un cube en a 24 pour 8 positions, une sphere UV en
			// a sur ses coutures et ses poles) : les copies heritent naturellement de
			// la meme superposition. Ce n'est pas une ambiguite, c'est la soudure
			// ordinaire, et elle ne cree aucune cle orientee en double.
			// Le drapeau `local` du harnais l'a montre tout de suite : UN SEUL des dix
			// cas prenait le chemin local. Sans lui, « 295 vertes » aurait voulu dire
			// « le chemin qu'on vient d'ecrire ne sert jamais ».
			//
			// CE QUI EST VRAIMENT AMBIGU : une copie posee sur un sommet qui EXISTAIT
			// DEJA (indice < nv0). C'est alors -- et alors seulement -- que la cle
			// orientee d'un capuchon devient identique a celle d'une paroi, et que
			// l'appariement depend de l'ordre de parcours de tout le maillage.
			// C'est exactement `offset = 0`.
			for (uint32 k = 0; k < (uint32)copies.Size(); ++k) {
				const uint32 c = copies[k];
				if (c >= nc) {
					canonOf.Clear();
					return false;
				}
				const uint32 r = canonOf[c];
				if (r != c && r < nv0) { // pose sur un sommet PREEXISTANT
					canonOf.Clear();
					return false;
				}
			}
			auto C = [&](uint32 v) -> uint64 {
				// Indice canonique du sommet.
				return (uint64)((v < nc) ? canonOf[v] : v);
			};

			// Fermeture de l'ensemble, en un pas.
			NkVector<NkEmId> A;
			NkEmFlatMap insideA((uint32)touchees.Size() * 4u + 16u);
			auto add = [&](NkEmId h) {
				if (h == NK_EM_INVALID || h >= (NkEmId)hedges.Size())
					return;
				if (insideA.Find((uint64)h))
					return;
				insideA.Insert((uint64)h, 1u);
				A.PushBack(h);
			};
			for (uint32 k = 0; k < (uint32)touchees.Size(); ++k) {
				add(touchees[k]);
				if (touchees[k] < (NkEmId)hedges.Size())
					add(hedges[touchees[k]].twin);
			}
			for (uint32 k = 0; k < (uint32)A.Size(); ++k)
				hedges[A[k]].twin = NK_EM_INVALID;

			// ⚠ ORDRE CROISSANT DES INDICES, comme le parcours global. `A` est
			// construit dans l'ordre des faces touchees, pas des indices : apparier
			// dans cet ordre-la donnerait le meme ENSEMBLE de paires sur un maillage
			// sans ambiguite, mais rien ne le garantit des que deux candidats existent.
			// Tri par insertion : `A` compte quelques dizaines d'elements pour une
			// edition locale, et un tri general couterait plus a ecrire qu'a executer.
			for (uint32 i = 1; i < (uint32)A.Size(); ++i) {
				const NkEmId x = A[i];
				uint32 j = i;
				while (j > 0 && A[j - 1] > x) {
					A[j] = A[j - 1];
					--j;
				}
				A[j] = x;
			}

			NkEmFlatMap map((uint32)A.Size() * 2u + 16u);
			for (uint32 k = 0; k < (uint32)A.Size(); ++k) {
				const NkEmId h = A[k];
				if (!hedges[h].alive || hedges[h].next == NK_EM_INVALID)
					continue;
				const uint64 o = C(hedges[h].origin);
				const uint64 d = C(hedges[hedges[h].next].origin);
				if (o == d)
					continue; // arete degeneree
				const uint32 *found = map.Find((d << 32) | o);
				if (found && hedges[*found].twin == NK_EM_INVALID) {
					hedges[h].twin = (NkEmId)*found;
					hedges[*found].twin = h;
				} else if (!found) {
					map.Insert((o << 32) | d, (uint32)h);
				}
			}
			canonOf.Clear(); // meme post-condition que le chemin global
			return true;
		}

		// ── EXTRUSION DE FACES, EN PLACE ────────────────────────────────────────
		// ETAPE 2 du chantier « cycles chaines ». La branche REGION (le defaut de
		// NkExtrudeParams) est reproduite a l'identique, mais SANS l'aller-retour par
		// la soupe de polygones : le maillage n'est plus detruit puis refait, il est
		// MUTE.
		//
		// ⚠ CE QUI DOIT ETRE REPRODUIT AU SOMMET PRES, ET POURQUOI
		// Le harnais compare V, F, E, bord, non-manifold, aire et centre. E et le
		// non-manifold sont recalcules PAR LE HARNAIS depuis la liste de faces et les
		// POSITIONS (soudure positionnelle), jamais depuis le cablage interne. Il
		// suffit donc de produire les MEMES faces sur les MEMES positions — mais il le
		// faut exactement, y compris dans les cas degeneres :
		//   `offset = 0` fait retomber la nappe extrudee SUR l'originale. La soudure
		//   fusionne alors les deux, et le cube rend `E=20 nonmanif=20`, la grille
		//   `nonmanif=16`. Une implantation « propre » qui refuserait la degenerescence
		//   donnerait un maillage plus sain — et une reference differente, sans qu'aucun
		//   defaut n'existe. On ACCEPTE la degenerescence, comme le chemin actuel.
		//
		// L'ORDRE DE DUPLICATION EST UN CONTRAT. Les sommets dupliques sont ajoutes a
		// la fin, dans l'ordre « faces selectionnees par indice croissant, puis coins
		// dans l'ordre du cycle de face » — exactement celui du chemin actuel. Un autre
		// ordre donnerait les memes formes avec d'autres numeros ; rien ne tomberait
		// aujourd'hui, et le premier temoin qui regarde un indice tomberait demain.
		bool NkEditMesh::ExtrudeSelectedFacesInPlace(const NkExtrudeParams &p, uint32 *outTwinsLocaux) {
			// ⚠ `outTwinsLocaux` N'EST PAS UN CONFORT DE DEBOGAGE. Le re-appariement
			// local retombe SILENCIEUSEMENT sur le chemin global quand il detecte une
			// ambiguite. Sans ce drapeau, une condition trop prudente ferait retomber
			// TOUS les cas, le resultat resterait juste, la mesure resterait bonne, et
			// personne ne saurait que le chemin qu'on vient d'ecrire ne sert jamais.
			if (outTwinsLocaux)
				*outTwinsLocaux = 0u;
			const uint32 nv0 = (uint32)verts.Size();
			const uint32 nf0 = (uint32)faces.Size();

			// -- 1. Faces selectionnees, dans l'ORDRE DES INDICES ----------------
			// Le meme ordre que `ToPolygons` : il saute les mortes et les aretes fil
			// (moins de 3 sommets), et c'est lui qui fixe la numerotation des copies.
			RefreshFaceSel();
			NkVector<NkEmId> selFaces;
			NkVector<uint32> selStart, selVerts; // boucles SAUVEGARDEES avant mutation
			selStart.PushBack(0);
			NkVec3f avgN{0.f, 0.f, 0.f};
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < nf0; ++f) {
				if (!faces[f].alive)
					continue;
				loop.Clear();
				GetFaceVerts((NkEmId)f, loop);
				const uint32 n = (uint32)loop.Size();
				if (n < 3)
					continue;
				bool sel = true;
				if (faceSelOk) {
					sel = faces[f].sel != 0;
				} else {
					for (uint32 k = 0; k < n && sel; ++k)
						sel = (loop[k] < (NkEmId)nv0) && verts[loop[k]].sel != 0;
				}
				if (!sel)
					continue;
				selFaces.PushBack((NkEmId)f);
				for (uint32 k = 0; k < n; ++k)
					selVerts.PushBack(loop[k]);
				selStart.PushBack((uint32)selVerts.Size());
				avgN = avgN + NkEmFaceCross(verts[loop[0]].pos, verts[loop[1]].pos, verts[loop[2]].pos);
			}
			if (selFaces.Empty())
				return false;
			{
				const float32 l = avgN.Len();
				avgN = (l > 1e-6f) ? avgN * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
			}

			// -- 2. Offset AUTO : bbox de TOUS les sommets ------------------------
			// Tous, y compris ceux qu'aucune face ne touche : c'est ce que fait le
			// chemin actuel (`pv` contient l'integralite du tableau de sommets), et une
			// bbox restreinte donnerait un autre offset, donc une autre geometrie.
			float32 off = p.offset;
			if (off < 0.f) {
				NkVec3f bmn{1e30f, 1e30f, 1e30f}, bmx{-1e30f, -1e30f, -1e30f};
				for (uint32 i = 0; i < nv0; ++i) {
					const NkVec3f q = verts[i].pos;
					bmn.x = (q.x < bmn.x ? q.x : bmn.x);
					bmn.y = (q.y < bmn.y ? q.y : bmn.y);
					bmn.z = (q.z < bmn.z ? q.z : bmn.z);
					bmx.x = (q.x > bmx.x ? q.x : bmx.x);
					bmx.y = (q.y > bmx.y ? q.y : bmx.y);
					bmx.z = (q.z > bmx.z ? q.z : bmx.z);
				}
				off = (bmx - bmn).Len() * 0.08f;
			}

			// -- 3. Normales par sommet, restreintes a la SELECTION ---------------
			NkVector<NkVec3f> vertN;
			if (p.direction == NkExtrudeParams::NK_Direction_Along_Normals) {
				NkVector<uint32> cano;
				BuildVertexMerge(cano);
				auto cn = [&](uint32 v) {
					// Indice canonique du sommet.
					return (v < (uint32)cano.Size()) ? cano[v] : v;
				};
				NkVector<NkVec3f> acc;
				acc.Resize(nv0);
				for (uint32 i = 0; i < nv0; ++i)
					acc[i] = {0.f, 0.f, 0.f};
				for (uint32 s = 0; s < (uint32)selFaces.Size(); ++s) {
					const uint32 b = selStart[s], e = selStart[s + 1];
					const NkVec3f fn =
						NkEmFaceCross(verts[selVerts[b]].pos, verts[selVerts[b + 1]].pos, verts[selVerts[b + 2]].pos);
					for (uint32 k = b; k < e; ++k) {
						const uint32 r = cn(selVerts[k]);
						if (r < nv0)
							acc[r] = acc[r] + fn;
					}
				}
				vertN.Resize(nv0);
				for (uint32 i = 0; i < nv0; ++i) {
					const uint32 r = cn(i);
					NkVec3f n = (r < nv0) ? acc[r] : NkVec3f{0.f, 0.f, 0.f};
					const float32 l = n.Len();
					vertN[i] = (l > 1e-6f) ? n * (1.f / l) : avgN;
				}
			}
			auto extrudePos = [&](const NkVec3f &base, uint32 srcIdx) -> NkVec3f {
				if (p.direction == NkExtrudeParams::NK_Direction_To_Cursor) {
					const NkVec3f d = p.target - base;
					const float32 t = (p.offset > 0.f) ? p.offset : 1.f;
					return base + d * (t > 1.f ? 1.f : t);
				}
				if (p.direction == NkExtrudeParams::NK_Direction_Along_Normals && srcIdx < (uint32)vertN.Size())
					return base + vertN[srcIdx] * off;
				return base + avgN * off;
			};

			// -- 4. Copies des sommets de la region -------------------------------
			// Copies creees et demi-aretes touchees : les deux entrees du
			// re-appariement local. Collectees ICI parce que c'est le seul endroit qui
			// les voit -- les rededuire ensuite reviendrait a re-parcourir le maillage,
			// c'est-a-dire a payer ce qu'on cherche a eviter.
			NkVector<uint32> copies;
			NkVector<NkEmId> touchees;
			NkVector<int32> vmap;
			vmap.Resize(nv0);
			for (uint32 i = 0; i < nv0; ++i)
				vmap[i] = -1;
			NkVector<uint8> vsel;
			vsel.Resize(nv0);
			for (uint32 i = 0; i < nv0; ++i)
				vsel[i] = 0;
			// ⚠ CAPACITE RESERVEE AVANT LES AJOUTS, ET C'EST LE MEME PIEGE POUR LA
			// TROISIEME FOIS DE LA NUIT. `PushBack` sur un tableau plein RELOGE tout :
			// 66 049 sommets, 262 144 demi-aretes, 131 072 faces. Un seul relogement
			// coute plus que l'operation entiere, et il est en O(MAILLAGE) alors que
			// l'extrusion est en O(REGION) — c'est-a-dire qu'il annule exactement ce
			// que le chantier cherche a obtenir.
			// MESURE (sonde de phases, unites de temoin) : « capuchon et parois »
			// pesait 1,496 sur 6,464 — 23 % d'une operation qui, elle, ne touche que
			// 3 faces.
			// Les bornes sont SUPERIEURES et exactes : au plus un sommet copie et une
			// paroi par coin selectionne. Sur-reserver un peu ne coute qu'une fois ;
			// sous-reserver rendrait la reservation inutile sans le dire.
			{
				const uint32 marge = (uint32)selVerts.Size();
				verts.Reserve(nv0 + marge);
				hedges.Reserve((uint32)hedges.Size() + 4u * marge);
				faces.Reserve((uint32)faces.Size() + marge);
			}
			for (uint32 k = 0; k < (uint32)selVerts.Size(); ++k) {
				const uint32 vi = selVerts[k];
				if (vi >= nv0 || vmap[vi] >= 0)
					continue;
				vmap[vi] = (int32)verts.Size();
				Vert nvv = verts[vi];
				nvv.pos = extrudePos(verts[vi].pos, vi);
				// MEME REPLI DE TANGENTE QUE ToPolygons : une tangente degeneree y est
				// remplacee par une orthogonale construite depuis la normale. Ne pas le
				// faire ici laisserait aux copies une tangente que l'ancien chemin
				// n'aurait jamais produite — invisible sur la topologie, visible au rendu.
				nvv.tangent = (verts[vi].tangent.Dot(verts[vi].tangent) > 1e-12f) ? verts[vi].tangent
																				  : NkEmOrthoTangent(verts[vi].normal);
				nvv.hedge = NK_EM_INVALID;
				nvv.diskEdge = NK_EM_INVALID;
				nvv.sel = 1;
				nvv.selOrder = 0;
				verts.PushBack(nvv);
				vsel.PushBack(1);
				copies.PushBack((uint32)verts.Size() - 1u);
			}

			// -- 5. Aretes ORIENTEES de la region ---------------------------------
			// Une arete est INTERIEURE a la region si son opposee (b,a) appartient
			// aussi a une face selectionnee. Seules les autres engendrent une paroi.
			NkEmFlatMap selDir((uint32)selVerts.Size());
			for (uint32 s = 0; s < (uint32)selFaces.Size(); ++s) {
				const uint32 b = selStart[s], e = selStart[s + 1], n = e - b;
				for (uint32 k = 0; k < n; ++k)
					selDir.Insert(((uint64)selVerts[b + k] << 32) | (uint64)selVerts[b + (k + 1u) % n], 1u);
			}

			// -- 6. LE CAPUCHON : la face selectionnee MONTE ----------------------
			// Elle garde son identite, son materiau et son ombrage ; seules ses
			// demi-aretes changent de sommet d'origine. C'est tout ce que « en place »
			// veut dire — et c'est ce que l'aller-retour obtenait en reconstruisant
			// l'integralite du maillage.
			for (uint32 s = 0; s < (uint32)selFaces.Size(); ++s) {
				const NkEmId f = selFaces[s];
				const NkEmId start = faces[f].hedge;
				NkEmId h = start;
				uint32 guard = 0;
				do {
					const uint32 o = hedges[h].origin;
					if (o < nv0 && vmap[o] >= 0)
						hedges[h].origin = (NkEmId)vmap[o];
					touchees.PushBack(h); // son sommet d'origine a change
					h = hedges[h].next;
				} while (h != start && h != NK_EM_INVALID && ++guard < 100000u);
			}

			// -- 7. LES PAROIS : un quad par arete de BORD de region --------------
			for (uint32 s = 0; s < (uint32)selFaces.Size(); ++s) {
				const NkEmId f = selFaces[s];
				// Lus AVANT tout PushBack sur `faces` : une reference y survivrait mal
				// a une reallocation, et le piege a deja ete paye ailleurs.
				const uint16 mat = faces[f].material;
				const uint8 sm = faces[f].smooth;
				const uint8 tr = faces[f].stroke;	 // LE TRAIT SUIT LA MERE, comme le reste
				const uint32 org = faces[f].origine; // R32 : l'origine aussi
				const uint32 b = selStart[s], e = selStart[s + 1], n = e - b;
				for (uint32 k = 0; k < n; ++k) {
					const uint32 a = selVerts[b + k], c = selVerts[b + (k + 1u) % n];
					if (selDir.Find(((uint64)c << 32) | (uint64)a))
						continue; // arete interieure : deux faces selectionnees la portent
					if (a >= nv0 || c >= nv0 || vmap[a] < 0 || vmap[c] < 0)
						continue;
					const uint32 quad[4] = {a, c, (uint32)vmap[c], (uint32)vmap[a]};
					const NkEmId h0 = (NkEmId)hedges.Size();
					const NkEmId gf = (NkEmId)faces.Size();
					for (uint32 q = 0; q < 4u; ++q) {
						Hedge he;
						he.origin = (NkEmId)quad[q];
						he.next = h0 + ((q + 1u) % 4u);
						he.face = gf;
						he.alive = 1;
						hedges.PushBack(he);
						touchees.PushBack(h0 + (NkEmId)q); // neuve
					}
					Face fa;
					fa.hedge = h0;
					fa.alive = 1;
					fa.material = mat; // heritage de la face MERE, comme le chemin actuel
					fa.smooth = sm;
					fa.stroke = tr;
					fa.origine = org;
					faces.PushBack(fa);
				}
			}

			// -- 8. Remise en etat, et rien de plus -------------------------------
			// ⚠ ETAPE 2, PHASE A : `LinkTwins` et `RecomputeNormals` restent GLOBAUX.
			// Ils sont en O(maillage), donc l'operation ne l'est pas encore ; ce qui a
			// disparu, c'est l'aller-retour par la soupe de polygones et la
			// reconstruction integrale des sommets et des demi-aretes. Les localiser
			// est la phase suivante — separee, pour qu'une divergence sache dire
			// laquelle des deux l'a causee.
			// ⚠ LA COMPACTION D'ABORD, ET ELLE REMAPPE `touchees`.
			// Premiere version : j'avais deplace `CompactDead` APRES l'appariement,
			// parce qu'elle renumerote et invalidait mes indices. Mesure : la region
			// GLOBALE passait de x0,47 a x1,04 -- apparier sur le tableau NON compacte,
			// c'est traiter autant de demi-aretes mortes que de vivantes. La solution
			// n'etait pas de deplacer la compaction mais de lui faire remapper la liste.
			// ── SONDE DE PHASES DU CHEMIN EN PLACE (NK_BFP_PHASES=1) ────────────
			NkEmIpPhases &ip = NkEmIpPhasesGet();
			const bool ipOn = NkEmBfpPhasesActives();
			NkChrono chI;
			CompactDead(&touchees);
			if (ipOn) {
				ip.msCompactDead += chI.Elapsed().ToMilliseconds();
				chI = NkChrono();
			}
			for (uint32 i = 0; i < (uint32)verts.Size(); ++i)
				verts[i].hedge = NK_EM_INVALID;
			for (uint32 h = 0; h < (uint32)hedges.Size(); ++h) {
				if (!hedges[h].alive)
					continue;
				const NkEmId o = hedges[h].origin;
				if (o < (NkEmId)verts.Size() && verts[o].hedge == NK_EM_INVALID)
					verts[o].hedge = (NkEmId)h;
			}
			if (ipOn) {
				ip.msVertHedge += chI.Elapsed().ToMilliseconds();
				chI = NkChrono();
			}
			edges.Clear();
			canonOf.Clear();
			// ⚠ SEUIL DE RENTABILITE, ET IL EST MESURE, PAS DEVINE.
			// Le chemin local construit son voisinage, le trie et le hache : c'est
			// GAGNANT quand le voisinage est petit devant le maillage, et PERDANT quand
			// la region le couvre -- il fait alors strictement plus de travail que le
			// balayage global qu'il remplace. Mesure sur une region couvrant tout :
			// x1,04 au lieu de x0,47. Un quart des demi-aretes est la limite ou les
			// deux se valent.
			// Le drapeau `local` du harnais rend ce choix VISIBLE cas par cas : sans
			// lui, un seuil trop prudent eteindrait le chemin local partout et rien
			// ne le dirait.
			const bool vautLaPeine = ((uint32)touchees.Size() * 4u < (uint32)hedges.Size());
			if (!vautLaPeine || !LinkTwinsLocal(touchees, copies, nv0))
				LinkTwins(); // region trop large, ou ambiguite positionnelle
			else {
				if (outTwinsLocaux)
					*outTwinsLocaux = 1u;
				if (ipOn)
					ip.twinsLocaux++;
			}
			if (ipOn) {
				ip.msLinkTwins += chI.Elapsed().ToMilliseconds();
				chI = NkChrono();
			}
			RecomputeNormals();
			if (ipOn) {
				ip.msRecomputeNormals += chI.Elapsed().ToMilliseconds();
				ip.calls++;
			}
			ApplyVertSel(vsel);
			return true;
		}

		bool NkEditMesh::ExtrudeSelectedFaces(const NkExtrudeParams &p) {
			// ⚠ LE BRANCHEMENT VERS `ExtrudeSelectedFacesInPlace` A ETE RETIRE, ET
			// C'EST UNE DECISION QUI REPOSE SUR UNE MESURE, PAS SUR UN DOUTE.
			// La version en place est JUSTE — le harnais l'atteste ligne a ligne
			// (famille `enplace/`) — mais elle est aujourd'hui PLUS LENTE sur une
			// edition locale : x1,16 a x1,40, mesure en normalisant par un temoin du
			// meme lancement. Elle ne gagne (x1,25) que lorsque la region couvre tout
			// le maillage.
			// La raison est entierement connue : quatre passes de remise en etat
			// heritees du chemin par la soupe de polygones restent en O(MAILLAGE) —
			// reconstruction globale de `Vert::hedge`, `CompactDead`, `LinkTwins`,
			// `RecomputeNormals`. Sonde a 65 536 faces : les desactiver toutes fait
			// tomber l'operation de 35,9 a 13,9 ms, et les 13,9 restants sont la
			// seule reconstruction de `Vert::hedge`.
			// ⚠ Supprimer l'aller-retour n'etait donc PAS l'endroit du gain. Tant que
			// ces quatre passes ne sont pas localisees, brancher ce chemin
			// RALENTIRAIT l'editeur. On garde le code, prouve, et on branche quand il
			// gagnera.
			//
			// ══ RE-MESURE DU 2026-08-29 : DEUX CHIFFRES CI-DESSUS NE TIENNENT PLUS ══
			// Le bloc qui precede est CONSERVE : il explique le debranchement, et sa
			// conclusion (« les quatre passes empechent de brancher ») reste vraie.
			// Mais deux de ses chiffres ont ete re-mesures et sont FAUX aujourd'hui.
			// Sonde `NkEmIpPhases` (NK_BFP_PHASES=1), grille 128x128, 7 executions,
			// min/max donnes parce qu'un ecart ne se lit pas contre le bruit :
			//
			//   selection LOCALE (3 faces)   moyenne      [min .. max]      part
			//     TOTAL                       5.113   [ 4.478 ..  5.901]   100.0 %
			//     CompactDead                 1.601   [ 1.420 ..  1.919]    31.3 %
			//     Vert::hedge                 0.173   [ 0.135 ..  0.280]     3.4 %
			//     LinkTwins                   0.574   [ 0.532 ..  0.689]    11.2 %
			//     RecomputeNormals            0.763   [ 0.550 ..  1.231]    14.9 %
			//   selection GLOBALE : CompactDead 17,7 % · Vert::hedge 1,9 %
			//                       LinkTwins 25,7 % · Normals 6,4 %
			//
			// 🔴 « les 13,9 restants sont la SEULE reconstruction de `Vert::hedge` » :
			//    FAUX AUJOURD'HUI. Cette passe mesure 0,173 ms en local et 0,270 ms en
			//    global. Elle est la PLUS PETITE des quatre, pas la plus grosse. Les
			//    intervalles ne se chevauchent pas avec `CompactDead` -- un ordre de
			//    grandeur separe les deux. La plus grosse est `CompactDead` (31 %).
			// 🔴 « `LinkTwins` global fait 46 % du cout » (commentaire de
			//    `LinkTwinsLocal`, plus bas) : ce 46 % decrit CE chemin-ci, qui n'a
			//    AUCUN appelant de production -- seul le harnais l'appelle. Il ne se
			//    transporte pas au chemin par la soupe, ou la mesure donne 18-25 %.
			//    Et ici `LinkTwinsLocal` est DEJA pris 7 fois sur 7 en selection
			//    locale : le levier est deja tire, il reste 11,2 %.
			//
			// CE QUI A COUTE UNE SEMAINE, ET QU'IL FAUT LIRE COMME UNE REGLE :
			// ces chiffres etaient JUSTES quand ils ont ete pris. Ils n'etaient pas
			// dates, et leur precision les a rendus credibles longtemps apres que le
			// code eut bouge. On en a tire « commencer par `Vert::hedge` » -- soit
			// 3,4 % de la cible -- et on l'a repete deux fois sans le re-mesurer.
			// ⚠ UN COMMENTAIRE MESURE QUI N'EST PAS DATE VIEILLIT SANS LE DIRE, ET IL
			// EST CRU D'AUTANT PLUS QU'IL EST PRECIS. Dater, dire la sonde, dire les
			// conditions -- ou ne pas chiffrer.
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : les faces non touchees gardent leur index, la face
			// extrudee le transmet a son CAPUCHON et a toutes ses PAROIS laterales.
			// Regle de Blender : les faces neuves d'une extrusion heritent de la face
			// d'origine, pas du slot 0.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			RefreshFaceSel();
			const bool fsel = faceSelOk;
			ToPolygons(pv, fs, fv, &fm);
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			NkVec3f avgN{0.f, 0.f, 0.f};
			int32 selCount = 0;
			NkVector<uint8> faceSel;
			faceSel.Resize(fc);
			for (uint32 f = 0; f < fc; f++) {
				const uint32 s = fs[f], e = fs[f + 1];
				// Les arêtes FIL (2 sommets) ne sont pas des faces extrudables.
				// L'INTENTION D'ABORD (transportee par `fm`, aligne sur `f` par
				// construction dans ToPolygons), la deduction en repli.
				//
				// ⚠️ DIVERGENCE DECLAREE AVEC `InsetSelectedFaces` (constatee le
				//    20/09, et DORMANTE tant qu'`inset` n'a pas d'appelant).
				//    CE REPLI-CI lit les COINS : `PolyFaceSelected` sur les
				//    polygones BRUTS de `ToPolygons`.
				//    LE REPLI D'`inset` lit l'IDENTITE SOUDEE : `vsel[...]` sur
				//    `EM_ToWeldedPolygons`. Les deux ne designent donc PAS le meme
				//    ensemble a partir de la meme selection de sommets.
				//    QUAND CA SE VOIT : seulement chez un appelant qui NE POSE PAS
				//    d'intention de face (`SetFaceSelection`). NKCraft la pose
				//    -- c'est le sens du commentaire de `NkDemo3D.cpp`, « sans
				//    cette ligne, l'ecran disait 2 et l'extrusion en prenait 6 » --
				//    donc l'application ne rencontre pas la divergence.
				//    MESURE : sur un cube, deux faces opposees couvrent les 8
				//    sommets soudes ; le repli soude en designe SIX la ou celui-ci
				//    en designe DEUX (`NKEditMeshHarness --loi-instrument`).
				// ⚠️ ET LA QUESTION N'EST PAS TRANCHEE : `PolyFaceSelected` est le
				//    predicat PUBLIC, mais rien n'etablit qu'il soit LA convention
				//    du moteur -- les autres replis n'ont pas ete recenses. Si un
				//    troisieme lit encore autrement, la question aura deja ete
				//    posee ici.
				const bool sel =
					(e - s >= 3) && (fsel ? (f < (uint32)fm.Size() && fm[f].sel != 0) : PolyFaceSelected(fv, s, e));
				faceSel[f] = sel ? 1 : 0;
				if (sel) {
					selCount++;
					avgN = avgN + NkEmFaceCross(pv[fv[s]].pos, pv[fv[s + 1]].pos, pv[fv[s + 2]].pos);
				}
			}
			if (selCount == 0)
				return false;
			{
				float32 l = avgN.Len();
				avgN = (l > 1e-6f) ? avgN * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
			}
			float32 off = p.offset;
			if (off < 0.f) {
				NkVec3f bmn{1e30f, 1e30f, 1e30f}, bmx{-1e30f, -1e30f, -1e30f};
				for (uint32 i = 0; i < (uint32)pv.Size(); i++) {
					NkVec3f q = pv[i].pos;
					bmn.x = (q.x < bmn.x ? q.x : bmn.x);
					bmn.y = (q.y < bmn.y ? q.y : bmn.y);
					bmn.z = (q.z < bmn.z ? q.z : bmn.z);
					bmx.x = (q.x > bmx.x ? q.x : bmx.x);
					bmx.y = (q.y > bmx.y ? q.y : bmx.y);
					bmx.z = (q.z > bmx.z ? q.z : bmx.z);
				}
				off = (bmx - bmn).Len() * 0.08f;
			}

			// ── NORMALES PAR SOMMET, restreintes aux faces SELECTIONNEES ────────
			// Necessaires a AlongNormals. Restreintes a la selection : inclure les
			// faces voisines NON extrudees ferait pencher la direction vers
			// l'exterieur de la region et tordrait le bord.
			// Accumulees sur l'identite SOUDEE puis redistribuees : sans cela, un coin
			// duplique par face partirait dans plusieurs directions et le maillage se
			// dechirerait le long des coutures.
			NkVector<NkVec3f> vertN;
			if (p.direction == NkExtrudeParams::NK_Direction_Along_Normals) {
				NkVector<uint32> canon;
				BuildVertexMerge(canon);
				auto cn = [&](uint32 v) {
					// Indice canonique du sommet.
					return (v < (uint32)canon.Size()) ? canon[v] : v;
				};
				NkVector<NkVec3f> acc;
				acc.Resize((uint32)pv.Size());
				for (uint32 i = 0; i < (uint32)acc.Size(); i++)
					acc[i] = {0.f, 0.f, 0.f};
				for (uint32 f = 0; f < fc; f++) {
					if (!faceSel[f])
						continue;
					const uint32 s = fs[f];
					// Normale NON normalisee = ponderation par l'aire : une grande face
					// doit peser plus qu'un triangle degenere.
					const NkVec3f fn = NkEmFaceCross(pv[fv[s]].pos, pv[fv[s + 1]].pos, pv[fv[s + 2]].pos);
					for (uint32 k = fs[f]; k < fs[f + 1]; k++) {
						const uint32 r = cn(fv[k]);
						if (r < (uint32)acc.Size())
							acc[r] = acc[r] + fn;
					}
				}
				vertN.Resize((uint32)pv.Size());
				for (uint32 i = 0; i < (uint32)pv.Size(); i++) {
					const uint32 r = cn(i);
					NkVec3f n = (r < (uint32)acc.Size()) ? acc[r] : NkVec3f{0.f, 0.f, 0.f};
					const float32 l = n.Len();
					// Repli sur la normale de region si l'accumulation s'annule (faces
					// opposees de part et d'autre du sommet) : mieux vaut la direction
					// commune qu'un deplacement nul silencieux.
					vertN[i] = (l > 1e-6f) ? n * (1.f / l) : avgN;
				}
			}

			// Deplacement d'UN sommet duplique, selon la variante demandee.
			auto extrudePos = [&](const NkVec3f &base, uint32 srcIdx) -> NkVec3f {
				if (p.direction == NkExtrudeParams::NK_Direction_To_Cursor) {
					// Chacun rejoint le point cible : les sommets convergent, la region
					// se ferme en pointe. offset sert de FRACTION du chemin (1 = au point).
					const NkVec3f d = p.target - base;
					const float32 t = (p.offset > 0.f) ? p.offset : 1.f;
					return base + d * (t > 1.f ? 1.f : t);
				}
				if (p.direction == NkExtrudeParams::NK_Direction_Along_Normals && srcIdx < (uint32)vertN.Size())
					return base + vertN[srcIdx] * off;
				return base + avgN * off;
			};

			if (p.individual) {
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
					NkVec3f fn = NkEmFaceCross(pv[fv[s]].pos, pv[fv[s + 1]].pos, pv[fv[s + 2]].pos);
					{
						float32 l = fn.Len();
						fn = (l > 1e-6f) ? fn * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
					}
					NkVector<uint32> dup;
					dup.Resize(n);
					for (uint32 k = 0; k < n; k++) {
						uint32 vi = fv[s + k];
						NkVertex3D nv = pv[vi];
						// ToCursor primes sur la normale de face : la cible est absolue.
						nv.pos = (p.direction == NkExtrudeParams::NK_Direction_To_Cursor) ? extrudePos(nv.pos, vi)
																						  : nv.pos + fn * off;
						dup[k] = (uint32)pv.Size();
						pv.PushBack(nv);
						vsel.PushBack(1);
					}
					for (uint32 k = 0; k < n; k++)
						nfv.PushBack(dup[k]);
					nfs.PushBack((uint32)nfv.Size()); // cap
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					for (uint32 k = 0; k < n; k++) {
						uint32 a = fv[s + k], b = fv[s + (k + 1) % n], na = dup[k], nb = dup[(k + 1) % n];
						nfv.PushBack(a);
						nfv.PushBack(b);
						nfv.PushBack(nb);
						nfv.PushBack(na);
						nfs.PushBack((uint32)nfv.Size());
						nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
					}
				}
				BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(),
								  nfm.Data());
				ApplyVertSel(vsel);
				return true;
			}

			NkHashMap<uint64, uint8> selDir;
			for (uint32 f = 0; f < fc; f++) {
				if (!faceSel[f])
					continue;
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				for (uint32 k = 0; k < n; k++) {
					uint32 a = fv[s + k], b = fv[s + (k + 1) % n];
					selDir.InsertOrAssign(((uint64)a << 32) | (uint64)b, (uint8)1);
				}
			}
			NkVector<int32> vmap;
			vmap.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)vmap.Size(); i++)
				vmap[i] = -1;
			NkVector<uint8> vsel;
			vsel.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)vsel.Size(); i++)
				vsel[i] = 0;
			for (uint32 f = 0; f < fc; f++) {
				if (!faceSel[f])
					continue;
				for (uint32 k = fs[f]; k < fs[f + 1]; k++) {
					uint32 vi = fv[k];
					if (vmap[vi] < 0) {
						vmap[vi] = (int32)pv.Size();
						NkVertex3D nv = pv[vi];
						nv.pos = extrudePos(nv.pos, vi); // Region / AlongNormals / ToCursor
						pv.PushBack(nv);
						vsel.PushBack(1);
					}
				}
			}
			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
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
				for (uint32 k = fs[f]; k < fs[f + 1]; k++)
					nfv.PushBack((uint32)vmap[fv[k]]);
				nfs.PushBack((uint32)nfv.Size());
				nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
			}
			for (uint32 f = 0; f < fc; f++) {
				if (!faceSel[f])
					continue;
				const uint32 s = fs[f], e = fs[f + 1], n = e - s;
				for (uint32 k = 0; k < n; k++) {
					uint32 a = fv[s + k], b = fv[s + (k + 1) % n];
					if (selDir.Find(((uint64)b << 32) | (uint64)a))
						continue; // arête intérieure (2 faces sél.)
					uint32 na = (uint32)vmap[a], nb = (uint32)vmap[b];
					nfv.PushBack(a);
					nfv.PushBack(b);
					nfv.PushBack(nb);
					nfv.PushBack(na);
					nfs.PushBack((uint32)nfv.Size());
					nfm.PushBack(f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{});
				}
			}
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(), nfm.Data());
			ApplyVertSel(vsel);
			return true;
		}

		// EXTRUDE SOMMETS (mode VERTEX) : chaque sommet sélectionné est DUPLIQUÉ et relié à
		// son original par une ARÊTE FIL (« face » à 2 sommets : pas de surface, mais une
		// vraie arête de la topologie, affichée dans la cage et éditable). La sélection passe
		// sur les NOUVEAUX sommets — à offset 0 ils sont confondus avec les originaux, comme
		// dans Blender : c'est l'utilisateur qui les déplace ensuite.
		bool NkEditMesh::ExtrudeSelectedVertices(const NkExtrudeParams &p) {
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : transporte a travers le round-trip. Les faces conservees gardent leur index.
			NkVector<NkEditMesh::FaceAttrib> fm;
			ToPolygons(pv, fs, fv, &fm);
			const uint32 baseVerts = (uint32)pv.Size();
			NkVector<uint32> src; // sommets sélectionnés
			for (uint32 i = 0; i < (uint32)verts.Size() && i < baseVerts; i++)
				if (verts[i].sel)
					src.PushBack(i);
			if (src.Empty())
				return false;
			const float32 off = (p.offset > 0.f) ? p.offset : 0.f;
			NkVector<uint8> vsel;
			vsel.Resize(baseVerts);
			for (uint32 i = 0; i < baseVerts; i++)
				vsel[i] = 0;
			for (uint32 k = 0; k < (uint32)src.Size(); k++) {
				const uint32 a = src[k];
				NkVertex3D nv = pv[a];
				nv.pos = nv.pos + verts[a].normal * off;
				const uint32 b = (uint32)pv.Size();
				pv.PushBack(nv);
				vsel.PushBack(1);
				fv.PushBack(a); // arête fil a-b
				fv.PushBack(b);
				fs.PushBack((uint32)fv.Size());
				// Une ARETE FIL n'est pas une surface : elle ne porte pas de
				// materiau, donc slot 0. Mais elle DOIT avoir son entree, sinon
				// `fm` et `fs` se desalignent et toutes les faces suivantes
				// changeraient de materiau en silence.
				fm.PushBack(NkEditMesh::FaceAttrib{});
			}
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), (uint32)fs.Size() - 1, fv.Data(), fm.Data());
			ApplyVertSel(vsel);
			return true;
		}

		// EXTRUDE ARÊTES (mode EDGE) : chaque arête dont les 2 extrémités sont sélectionnées
		// engendre une NOUVELLE arête (sommets dupliqués, partagés entre arêtes voisines) et
		// une FACE quad reliante (a,b,b',a'). Sélection = les nouveaux sommets. Offset 0 par
		// défaut (comportement Blender : le quad est plat tant que l'utilisateur n'a pas bougé).
		bool NkEditMesh::ExtrudeSelectedEdges(const NkExtrudeParams &p, uint32 *outMaterialChanged) {
			if (outMaterialChanged)
				*outMaterialChanged = 0;
			NkVector<uint32> pairs;
			GetUniqueEdges(pairs);
			NkVector<uint32> selA, selB;
			for (uint32 e = 0; e + 1 < (uint32)pairs.Size(); e += 2) {
				const uint32 a = pairs[e], b = pairs[e + 1];
				if (a >= (uint32)verts.Size() || b >= (uint32)verts.Size())
					continue;
				if (verts[a].sel && verts[b].sel) {
					selA.PushBack(a);
					selB.PushBack(b);
				}
			}
			if (selA.Empty())
				return false;
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// ATTRIBUTS PAR FACE : les faces EXISTANTES gardent les leurs. Sans ce
			// `&fa`, cette operation les remettait toutes a zero — une extrusion
			// d'arete repeignait le maillage entier en slot 0 et le rendait FLAT.
			NkVector<NkEditMesh::FaceAttrib> fa;
			ToPolygons(pv, fs, fv, &fa);
			const uint32 faceCountBefore = (fs.Size() > 0) ? (uint32)fs.Size() - 1u : 0u;
			// Faces incidentes a chaque arete (par INDICE de sommet, comme selA/selB).
			// Construit en UNE passe sur les faces emises par ToPolygons : c'est la
			// meme numerotation que `fa`, donc aucun decalage possible.
			NkHashMap<uint64, uint64> edgeFaces; // cle arete -> (f0+1) | ((f1+1) << 32)
			{
				auto ek = [](uint32 a, uint32 b) -> uint64 {
					const uint32 lo = (a < b) ? a : b, hi = (a < b) ? b : a;
					return ((uint64)lo << 32) | (uint64)hi;
				};
				for (uint32 f = 0; f < faceCountBefore; ++f) {
					const uint32 s0 = fs[f], e0 = fs[f + 1u], n0 = e0 - s0;
					if (n0 < 2u)
						continue;
					for (uint32 k = 0; k < n0; ++k) {
						const uint32 a = fv[s0 + k], b = fv[s0 + ((k + 1u) % n0)];
						if (a == b)
							continue;
						const uint64 key = ek(a, b);
						uint64 *q = edgeFaces.Find(key);
						const uint64 tag = (uint64)(f + 1u);
						if (!q)
							edgeFaces.InsertOrAssign(key, tag);
						else if ((*q & 0xFFFFFFFFull) != tag && (*q >> 32) == 0ull)
							edgeFaces.InsertOrAssign(key, *q | (tag << 32));
					}
				}
			}
			const uint32 baseVerts = (uint32)pv.Size();
			const float32 off = (p.offset > 0.f) ? p.offset : 0.f;
			NkVector<int32> dup; // sommet d'origine -> son duplicata (partagé)
			dup.Resize(baseVerts);
			for (uint32 i = 0; i < baseVerts; i++)
				dup[i] = -1;
			NkVector<uint8> vsel;
			vsel.Resize(baseVerts);
			for (uint32 i = 0; i < baseVerts; i++)
				vsel[i] = 0;
			auto dupOf = [&](uint32 v) -> uint32 {
				if (dup[v] >= 0)
					return (uint32)dup[v];
				NkVertex3D nv = pv[v];
				nv.pos = nv.pos + verts[v].normal * off;
				const uint32 id = (uint32)pv.Size();
				pv.PushBack(nv);
				vsel.PushBack(1);
				dup[v] = (int32)id;
				return id;
			};
			uint32 perdus = 0;
			for (uint32 k = 0; k < (uint32)selA.Size(); k++) {
				const uint32 a = selA[k], b = selB[k];
				const uint32 na = dupOf(a), nb = dupOf(b);
				fv.PushBack(a);
				fv.PushBack(b);
				fv.PushBack(nb);
				fv.PushBack(na);
				fs.PushBack((uint32)fv.Size());
				// LE QUAD CREE N'A PAS DE MERE : il herite de ses VOISINES, celles qui
				// touchent l'arete (a,b). Poids = longueur de contour partage — ici la
				// meme pour les deux, puisque c'est le MEME segment. L'egalite tranche
				// donc toujours, par l'indice le plus bas ; on passe quand meme par la
				// regle commune plutot que d'ecrire « prends le plus petit index », qui
				// serait un second enonce a maintenir.
				{
					const uint32 lo = (a < b) ? a : b, hi = (a < b) ? b : a;
					const uint64 key = ((uint64)lo << 32) | (uint64)hi;
					uint64 *q = edgeFaces.Find(key);
					uint16 mats[2];
					uint8 sms[2];
					uint8 trs[2];
					float32 weights[2];
					uint32 nn = 0;
					const float32 lg = (pv[a].pos - pv[b].pos).Len();
					if (q) {
						const uint32 f0 = (uint32)((*q) & 0xFFFFFFFFull);
						const uint32 f1 = (uint32)((*q) >> 32);
						if (f0 > 0u && (f0 - 1u) < (uint32)fa.Size()) {
							mats[nn] = fa[f0 - 1u].material;
							sms[nn] = fa[f0 - 1u].smooth;
							weights[nn] = lg;
							++nn;
						}
						if (f1 > 0u && (f1 - 1u) < (uint32)fa.Size()) {
							mats[nn] = fa[f1 - 1u].material;
							sms[nn] = fa[f1 - 1u].smooth;
							trs[nn] = fa[f1 - 1u].stroke;
							weights[nn] = lg;
							++nn;
						}
					}
					fa.PushBack(EM_AttribFromNeighbours(mats, sms, trs, weights, nn, &perdus));
				}
			}
			const uint32 nfc = (uint32)fs.Size() - 1u;
			BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), nfc, fv.Data(),
							  (fa.Size() == nfc) ? fa.Data() : nullptr);
			ApplyVertSel(vsel);
			if (outMaterialChanged)
				*outMaterialChanged = perdus;
			return true;
		}

		// DELETE : supprime les faces sélectionnées, compacte les sommets orphelins.
		// ── APRES UNE SUPPRESSION, LA SELECTION EST VIDE ────────────────────────
		// COMPORTEMENT BLENDER, confirme par Rodolf (14/09) : « dans Blender, la
		// selection est VIDE apres une suppression ».
		//
		// 🔴 CE QUE CA REPARE, ET CE N'EST PAS COSMETIQUE. La selection SURVIVAIT a
		//   la suppression : les sommets survivants gardaient leur `sel` et les faces
		//   survivantes leur `FaceAttrib::sel`. Sur un cube, supprimer deux faces
		//   opposees laissait les quatre autres SELECTIONNEES -- et un SECOND X
		//   vidait le cube : 6 faces, puis 4, puis 0. Une frappe de trop detruisait
		//   le travail. C'est Rodolf qui l'a signale.
		//
		// ⚠ LA REGLE EST POSEE ICI, DANS LE MOTEUR, ET PAS DANS LE MODELEUR. Tous
		//   les hotes (NKCraft, NkAnimaEditor, Nogee...) passent par cette
		//   fonction ; une regle posee dans un seul appelant aurait ete vraie a un
		//   seul endroit, et fausse partout ailleurs sans que rien ne le dise.
		//
		// MUTATION, DANS LE MEME BINAIRE : `NK_DEL_KEEPSEL=1` remet l'ANCIEN
		// comportement et ne touche a rien d'autre. Le banc `--suppression` de
		// NKEditMeshHarness DOIT alors rougir ; s'il reste vert, il ne teste rien.
		// Lu une seule fois : un getenv par face serait une mesure qui coute.
		bool NkEditMesh::DeleteSelected(NkEditMesh::DeleteMode mode) {
			static const bool keepSelAfterDelete = (getenv("NK_DEL_KEEPSEL") != nullptr);
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			// MATERIAU PAR FACE : transporte a travers le round-trip. Les faces survivantes gardent leur index ; la
			// face supprimee ne laisse rien.
			NkVector<NkEditMesh::FaceAttrib> fm;
			NkVector<NkEditMesh::FaceAttrib> nfm;
			RefreshFaceSel();
			const bool fsel = faceSelOk;
			ToPolygons(pv, fs, fv, &fm);
			const uint32 fc = (fs.Size() > 0) ? (uint32)fs.Size() - 1 : 0;
			NkVector<int32> remap;
			remap.Resize((uint32)pv.Size());
			for (uint32 i = 0; i < (uint32)remap.Size(); i++)
				remap[i] = -1;
			NkVector<NkVertex3D> nv2;
			NkVector<uint8> vsel;
			NkVector<uint32> nfs, nfv;
			nfs.PushBack(0);
			uint32 removed = 0;
			for (uint32 f = 0; f < fc; f++) {
				const uint32 s = fs[f], e = fs[f + 1];
				// LE SEUL ENDROIT QUI CHANGE ENTRE LES TROIS MODES. Tout le reste --
				// le remap, la reconstruction, le vidage de la selection -- est commun,
				// et c'est pour ca qu'il n'y a qu'une implementation.
				bool selF = false;
				if (mode == DeleteMode::NK_DeleteMode_Verts) {
					// « Vertices » de Blender : le sommet part, et TOUT ce qui s'appuie
					// dessus part avec lui.
					for (uint32 k = s; k < e && !selF; k++) {
						const uint32 vi = fv[k];
						if (vi < (uint32)verts.Size() && verts[vi].sel)
							selF = true;
					}
				} else if (mode == DeleteMode::NK_DeleteMode_Edges) {
					// « Edges » de Blender : deux sommets CONSECUTIFS de la boucle, donc
					// une arete de CETTE face. Le dernier segment referme la boucle.
					const uint32 n = e - s;
					for (uint32 k = 0; k < n && !selF; k++) {
						const uint32 a = fv[s + k], b = fv[s + ((k + 1u) % n)];
						if (a < (uint32)verts.Size() && b < (uint32)verts.Size() && verts[a].sel && verts[b].sel)
							selF = true;
					}
				} else {
					selF = fsel ? (f < (uint32)fm.Size() && fm[f].sel != 0) : PolyFaceSelected(fv, s, e);
				}
				if (selF) {
					removed++;
					continue;
				} // face supprimée
				for (uint32 k = s; k < e; k++) {
					uint32 vi = fv[k];
					if (remap[vi] < 0) {
						remap[vi] = (int32)nv2.Size();
						nv2.PushBack(pv[vi]);
						// APRES UNE SUPPRESSION, LA SELECTION EST VIDE (voir plus bas).
						vsel.PushBack(keepSelAfterDelete ? verts[vi].sel : (uint8)0);
					}
					nfv.PushBack((uint32)remap[vi]);
				}
				nfs.PushBack((uint32)nfv.Size());
				{
					NkEditMesh::FaceAttrib fa = f < (uint32)fm.Size() ? fm[f] : NkEditMesh::FaceAttrib{};
					// L'INTENTION DE FACE SE VIDE AUSSI, et c'est elle qui compte : les
					// operations lisent `FaceAttrib::sel` quand elle est valide, pas la
					// deduction depuis les sommets. La laisser allumee rendrait le vidage
					// des sommets purement decoratif -- un ecran a 0 et un second X qui
					// supprime quand meme.
					if (!keepSelAfterDelete)
						fa.sel = 0;
					nfm.PushBack(fa);
				}
			}
			if (removed == 0)
				return false;
			BuildFromPolygons(nv2.Data(), (uint32)nv2.Size(), nfs.Data(), (uint32)nfs.Size() - 1, nfv.Data(),
							  nfm.Data());
			ApplyVertSel(vsel);
			return true;
		}
	} // namespace renderer
} // namespace nkentseu
