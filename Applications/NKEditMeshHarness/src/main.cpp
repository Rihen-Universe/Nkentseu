// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file main.cpp
 * @brief NKEditMeshHarness — harnais de NON-REGRESSION de NkEditMesh
 * @details POURQUOI CE PROGRAMME EXISTE
 *            La refonte de NkEditMesh vers un modele BMesh (arete de PREMIER PLAN, au
 *            lieu d'une arete qui n'existe qu'a travers ses faces) touche tout ce qui a
 *            ete construit sur l'edition : parcours, boucles, soudure, operations. Sans
 *            filet, la seule facon de savoir si elle casse quelque chose serait de
 *            re-tester chaque outil A LA MAIN, a la souris, sur chaque primitive —
 *            c'est-a-dire de ne pas le savoir.
 *
 *            Ce harnais applique une BATTERIE FIXE d'operations a des primitives fixes
 *            et imprime une SIGNATURE par etape. La methode convenue est :
 *              1. capturer la signature AVANT la refonte (reference) ;
 *              2. refondre ;
 *              3. rejouer et exiger des chiffres IDENTIQUES.
 *            Toute divergence est une regression a expliquer, pas a arbitrer.
 *
 *          CE QUE MESURE LA SIGNATURE
 *            Des invariants TOPOLOGIQUES et GEOMETRIQUES, pas des details de
 *            representation interne — sinon la refonte les changerait par construction
 *            et le harnais ne prouverait rien :
 *              V/F      sommets et faces VIVANTS
 *              E        aretes uniques apres SOUDURE des sommets coincidents
 *              bord     aretes portees par UNE seule face (0 = maillage ferme)
 *              nonmanif aretes portees par PLUS de deux faces (0 attendu)
 *              aire     somme des aires des triangles (invariant geometrique)
 *              centre   barycentre des sommets vivants
 *            L'aire et le centre attrapent les regressions que le comptage seul laisse
 *            passer : une operation peut conserver V/F/E tout en deplacant la geometrie.
 *
 *          USAGE
 *            NKEditMeshHarness              -> imprime la signature de chaque cas
 *            NKEditMeshHarness --baseline   -> ecrit editmesh_baseline.txt
 *            NKEditMeshHarness --check      -> compare a editmesh_baseline.txt, code de
 *                                              sortie 1 si divergence (utilisable en CI)
 *            NKEditMeshHarness --volumes-implicites | --tube-anneaux | --mannequin <recette.txt> <sortie.obj>
 *                                           -> les bancs du lot P1 (NkBenchVolumes.h), modes a part :
 *                                              aucune ligne dans la reference
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Mesh/NkEditMesh.h"
#include "NKRenderer/Mesh/NkMeshFamilles.h"
#include "NKRenderer/Mesh/NkMeshFileFamily.h"
#include "NKGraph/NkGraphDocument.h"
#include "NKGraph/NkNodeGraph.h"
#include "NKRenderer/Mesh/NkMeshRetopo.h"
#include "NKRenderer/Mesh/NkMeshDecimate.h"
#include "NKRenderer/Mesh/NkMeshAnalysis.h"
#include "NKRenderer/Mesh/NkPLYLoader.h"
#include "NKRenderer/Mesh/NkSTLLoader.h"
#include "NKRenderer/Mesh/NkDAELoader.h"
#include "NKRenderer/Mesh/NkUSDALoader.h"
#include "NKRenderer/Core/NkGizmo.h"
#include "NKEditorKit/NkTheme.h"
#include "NKEditorKit/NkShortcutTable.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/String/NkFormat.h" // formatage TYPE des lignes de mesure
#include "NKTime/NkChrono.h"			  // mesure de cout, derriere --perf uniquement
#include "NKLogger/NkLog.h"
#include "NkBenchRoot.h"
#include "NkBenchVolumes.h" // les bancs du lot P1 : volumes implicites, tube d'anneaux, mannequin

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h> // qsort : ensembles d aretes tries pour la mesure de portee
#include <string.h>

using namespace nkentseu;
using namespace nkentseu::renderer;

// ── PRIMITIVES D'ENTREE ─────────────────────────────────────────────────────
// Regenerees ici plutot que tirees de NkMeshSystem : ce sont les DONNEES du
// test, pas ce qui est teste, et NkMeshSystem exige un peripherique graphique.
// Les formules sont celles du moteur, a l'identique.

static void MakeCube(NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
	v.Clear();
	idx.Clear();
	const NkVec3f n[6] = {{0, 0, 1}, {0, 0, -1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
	const NkVec3f t[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {1, 0, 0}};
	const NkVec3f p[8] = {{-0.5f, -0.5f, 0.5f},	 {0.5f, -0.5f, 0.5f},  {0.5f, 0.5f, 0.5f},	{-0.5f, 0.5f, 0.5f},
						  {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}};
	const int32 fi[6][4] = {{1, 0, 3, 2}, {4, 5, 6, 7}, {0, 4, 7, 3}, {5, 1, 2, 6}, {3, 7, 6, 2}, {0, 1, 5, 4}};
	const NkVec2f uvs[4] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
	for (int32 f = 0; f < 6; f++) {
		for (int32 k = 0; k < 4; k++) {
			NkVertex3D vt{};
			vt.pos = p[fi[f][k]];
			vt.normal = n[f];
			vt.tangent = t[f];
			vt.uv = uvs[k];
			vt.uv2 = {0.f, 0.f};
			vt.color = 0xFFFFFFFFu;
			v.PushBack(vt);
		}
		const uint32 b = (uint32)f * 4u;
		idx.PushBack(b);
		idx.PushBack(b + 1);
		idx.PushBack(b + 2);
		idx.PushBack(b);
		idx.PushBack(b + 2);
		idx.PushBack(b + 3);
	}
}

static void MakeSphere(uint32 stacks, uint32 slices, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
	v.Clear();
	idx.Clear();
	for (uint32 i = 0; i <= stacks; i++) {
		const bool pole = (i == 0 || i == stacks);
		const float32 phi = 3.14159265358979f * (float32)i / (float32)stacks;
		const float32 sp = pole ? 0.f : sinf(phi);
		const float32 cp = (i == 0) ? 1.f : ((i == stacks) ? -1.f : cosf(phi));
		for (uint32 j = 0; j <= slices; j++) {
			const float32 th = 2.f * 3.14159265358979f * (float32)j / (float32)slices;
			const float32 x = sp * cosf(th), y = cp, z = sp * sinf(th);
			NkVertex3D vt{};
			vt.pos = {x * 0.5f, y * 0.5f, z * 0.5f};
			vt.normal = pole ? NkVec3f{0.f, cp, 0.f} : NkVec3f{x, y, z};
			vt.tangent = {-sinf(th), 0.f, cosf(th)};
			vt.uv = {pole ? ((float32)j + 0.5f) / (float32)slices : (float32)j / (float32)slices,
					 1.f - (float32)i / (float32)stacks};
			vt.uv2 = {0.f, 0.f};
			vt.color = 0xFFFFFFFFu;
			v.PushBack(vt);
		}
	}
	const uint32 S1 = slices + 1;
	for (uint32 i = 0; i < stacks; i++)
		for (uint32 j = 0; j < slices; j++) {
			const uint32 b = i * S1 + j;
			if (i == 0) {
				idx.PushBack(b);
				idx.PushBack(b + S1);
				idx.PushBack(b + S1 + 1);
			} else if (i + 1 == stacks) {
				idx.PushBack(b);
				idx.PushBack(b + S1);
				idx.PushBack(b + 1);
			} else {
				idx.PushBack(b);
				idx.PushBack(b + S1);
				idx.PushBack(b + 1);
				idx.PushBack(b + 1);
				idx.PushBack(b + S1);
				idx.PushBack(b + S1 + 1);
			}
		}
}

static void MakeGrid(uint32 n, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
	v.Clear();
	idx.Clear();
	for (uint32 z = 0; z <= n; z++)
		for (uint32 x = 0; x <= n; x++) {
			NkVertex3D vt{};
			vt.pos = {(float32)x / (float32)n - 0.5f, 0.f, (float32)z / (float32)n - 0.5f};
			vt.normal = {0.f, 1.f, 0.f};
			vt.tangent = {1.f, 0.f, 0.f};
			vt.uv = {(float32)x / (float32)n, (float32)z / (float32)n};
			vt.uv2 = {0.f, 0.f};
			vt.color = 0xFFFFFFFFu;
			v.PushBack(vt);
		}
	for (uint32 z = 0; z < n; z++)
		for (uint32 x = 0; x < n; x++) {
			const uint32 a = z * (n + 1) + x, b = a + 1, c = a + n + 1, d = c + 1;
			idx.PushBack(a);
			idx.PushBack(c);
			idx.PushBack(b);
			idx.PushBack(b);
			idx.PushBack(c);
			idx.PushBack(d);
		}
}

// ── SIGNATURE ───────────────────────────────────────────────────────────────
struct Sig {
		uint32 verts = 0, faces = 0, edges = 0, boundary = 0, nonManifold = 0, tris = 0;
		float32 area = 0.f;
		NkVec3f center{0.f, 0.f, 0.f};
};

static Sig Signature(const NkEditMesh &m) {
	Sig s;
	// Soudure : deux sommets EXACTEMENT au meme endroit sont une seule identite
	// topologique. Sans elle, une primitive dont les faces dupliquent leurs
	// sommets (cube = 24) n'aurait aucune arete partagee et le comptage serait
	// faux — c'est exactement le piege qui bloquait le loop cut a l'epoque.
	NkVector<uint32> canon;
	m.BuildVertexMerge(canon);

	NkVector<uint8> vAlive;
	vAlive.Resize(m.VertCount());
	for (uint32 i = 0; i < m.VertCount(); i++)
		vAlive[i] = 0;

	NkHashMap<uint64, uint32> edgeCount;
	NkVector<NkEmId> loop;
	for (uint32 f = 0; f < m.FaceCount(); f++) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		if (loop.Size() < 3)
			continue;
		s.faces++;
		s.tris += (uint32)loop.Size() - 2u;
		for (uint32 k = 0; k < (uint32)loop.Size(); k++) {
			const uint32 a = loop[k], b = loop[(k + 1) % (uint32)loop.Size()];
			if (a < vAlive.Size())
				vAlive[a] = 1;
			const uint32 ca = (a < canon.Size()) ? canon[a] : a;
			const uint32 cb = (b < canon.Size()) ? canon[b] : b;
			const uint64 lo = ca < cb ? ca : cb, hi = ca < cb ? cb : ca;
			const uint64 key = (lo << 32) | hi;
			uint32 *e = edgeCount.Find(key);
			if (e)
				(*e)++;
			else
				edgeCount.InsertOrAssign(key, 1u);
		}
		// Aire par eventail : independante de la triangulation choisie tant que
		// la face est plane, et stable pour une face non plane donnee.
		for (uint32 k = 1; k + 1 < (uint32)loop.Size(); k++) {
			const NkVec3f &p0 = m.verts[loop[0]].pos, &p1 = m.verts[loop[k]].pos, &p2 = m.verts[loop[k + 1]].pos;
			s.area += (p1 - p0).Cross(p2 - p0).Len() * 0.5f;
		}
	}
	for (uint32 i = 0; i < vAlive.Size(); i++)
		if (vAlive[i]) {
			s.verts++;
			s.center = s.center + m.verts[i].pos;
		}
	if (s.verts)
		s.center = s.center * (1.f / (float32)s.verts);
	for (auto it = edgeCount.Begin(); it != edgeCount.End(); ++it) {
		s.edges++;
		const uint32 c = it->Second; // NkPair expose First/Second (pas key/value)
		if (c == 1)
			s.boundary++;
		else if (c > 2)
			s.nonManifold++;
	}
	return s;
}

static int32 gFail = 0;
static char gLines[512][256];
static int32 gLineCount = 0;

static void Emit(const char *name, const Sig &s) {
	// Aire et centre arrondis : on compare des invariants, pas le dernier bit
	// d'un flottant. Une refonte peut changer l'ORDRE des sommations sans rien
	// changer au maillage — exiger l'egalite binaire ferait echouer le harnais
	// pour du bruit d'arrondi.
	if (gLineCount < 512) {
		snprintf(gLines[gLineCount], 256,
				 "%-34s V=%-6u F=%-6u E=%-6u bord=%-5u nonmanif=%-3u tri=%-6u A=%.4f C=(%.4f,%.4f,%.4f)", name, s.verts,
				 s.faces, s.edges, s.boundary, s.nonManifold, s.tris, (double)s.area, (double)s.center.x,
				 (double)s.center.y, (double)s.center.z);
		gLineCount++;
	}
}

// ── BATTERIE ────────────────────────────────────────────────────────────────
static void Battery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;

	struct Prim {
			const char *name;
			int32 kind; // 0=cube 1=sphere 2=grille
	};

	const Prim prims[3] = {{"cube", 0}, {"sphere16", 1}, {"grille4", 2}};

	for (int32 pi = 0; pi < 3; pi++) {
		auto build = [&](NkEditMesh &m, bool quadify) {
			if (prims[pi].kind == 0)
				MakeCube(v, idx);
			else if (prims[pi].kind == 1)
				MakeSphere(16, 16, v, idx);
			else
				MakeGrid(4, v, idx);
			m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), quadify);
		};
		char nm[128];

		// Construction seule, avec et sans quadification : c'est la fondation de
		// tout le reste, une divergence ici invalide toutes les lignes suivantes.
		{
			NkEditMesh m;
			build(m, false);
			snprintf(nm, sizeof(nm), "%s/build-tri", prims[pi].name);
			Emit(nm, Signature(m));
		}
		{
			NkEditMesh m;
			build(m, true);
			snprintf(nm, sizeof(nm), "%s/build-quad", prims[pi].name);
			Emit(nm, Signature(m));
		}
		// Aller-retour polygones : doit etre NEUTRE.
		{
			NkEditMesh m;
			build(m, true);
			NkVector<NkVertex3D> pv;
			NkVector<uint32> fs, fv;
			m.ToPolygons(pv, fs, fv);
			NkEditMesh m2;
			m2.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), (uint32)(fs.Size() > 0 ? fs.Size() - 1 : 0),
								 fv.Data());
			snprintf(nm, sizeof(nm), "%s/polygones-aller-retour", prims[pi].name);
			Emit(nm, Signature(m2));
		}

		// Operations, chacune sur un maillage NEUF (pas d'enchainement : une
		// regression precoce ne doit pas contaminer les lignes suivantes).
		struct Op {
				const char *name;
				int32 id;
		};

		const Op ops[10] = {{"selectall+extrude-faces", 0}, {"selectall+extrude-aretes", 1},
							{"selectall+subdiv", 2},		{"selectall+inset", 3},
							{"selectall+bevel", 4},			{"selectall+split-aretes", 5},
							{"selectall+dissolve", 6},		{"selectall+tosphere", 7},
							{"selectall+shrinkfatten", 8},	{"selectall+shade-smooth", 9}};
		for (int32 oi = 0; oi < 10; oi++) {
			NkEditMesh m;
			build(m, true);
			m.SelectAll();
			bool ok = false;
			switch (ops[oi].id) {
				case 0:
					ok = m.ExtrudeSelectedFaces();
					break;
				case 1:
					ok = m.ExtrudeSelectedEdges();
					break;
				case 2:
					ok = m.SubdivideSelectedFaces();
					break;
				case 3:
					ok = m.InsetSelectedFaces();
					break;
				case 4:
					ok = m.BevelSelected();
					break;
				case 5:
					ok = m.SplitSelectedEdges();
					break;
				case 6:
					ok = m.DissolveSelected();
					break;
				case 7: {
					NkToSphereParams p;
					ok = m.ToSphereSelected(p);
					break;
				}
				case 8: {
					NkShrinkFattenParams p;
					ok = m.ShrinkFattenSelected(p);
					break;
				}
				case 9:
					ok = m.SetShadeSmooth(true);
					break;
			}
			snprintf(nm, sizeof(nm), "%s/%s%s", prims[pi].name, ops[oi].name, ok ? "" : " [REFUSE]");
			Emit(nm, Signature(m));
		}
	}
}

// ── BATTERIE ARETES FILAIRES (etape 1 BMesh : F sur 2 sommets) ──────────────
// Cas AJOUTES EN FIN de batterie : les 39 signatures historiques restent aux
// memes lignes, donc comparables a l'ancienne reference ligne a ligne.
// La Signature() ne compte que les aretes PORTEES PAR DES FACES (c'est voulu :
// elle mesure la topologie de surface) ; les aretes filaires sont donc mesurees
// ici par EdgeCount() et GetUniqueEdges(), les deux chemins que l'editeur
// utilise reellement (structure + affichage fil de fer).
static void WireBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);

	// F sur deux sommets NON relies (coins opposes de la face 0 : verts 0 et 2,
	// positions p[1] et p[3] — la diagonale n'existe pas apres quadify).
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		const uint32 e0 = m.EdgeCount();
		m.verts[0].sel = 1;
		m.verts[2].sel = 1;
		const bool ok = m.MakeEdgeFromSelected();
		NkVector<uint32> pairs;
		m.GetUniqueEdges(pairs);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s ok=%d E:%u->%u filDeFer=%u", "cube/F-2sommets-diagonale",
					 ok ? 1 : 0, e0, m.EdgeCount(), (uint32)(pairs.Size() / 2));
			gLineCount++;
		}
	}
	// F sur deux sommets DEJA relies par une arete de face : rien de nouveau.
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		const uint32 e0 = m.EdgeCount();
		m.verts[0].sel = 1;
		m.verts[1].sel = 1; // arete du bord de la face 0 : existe deja
		const bool ok = m.MakeEdgeFromSelected();
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s ok=%d E:%u->%u (deja presente : rien cree)",
					 "cube/F-2sommets-deja-relies", ok ? 1 : 0, e0, m.EdgeCount());
			gLineCount++;
		}
	}
	// PERSISTANCE : l'arete filaire doit survivre a RebuildEdges — c'est la
	// promesse centrale de l'entite (rien d'autre ne peut la recreer).
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.verts[0].sel = 1;
		m.verts[2].sel = 1;
		m.MakeEdgeFromSelected();
		const uint32 avant = m.EdgeCount();
		m.RebuildEdges();
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s E avant rebuild=%u apres=%u (identique attendu)",
					 "cube/filaire-survit-au-rebuild", avant, m.EdgeCount());
			gLineCount++;
		}
	}
}

// Cas MERGE ajoutes en fin de batterie (les 42 precedents gardent leurs lignes).
static void MergeBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	// COLLAPSE sur DEUX ilots disjoints (2 coins opposes du cube, copies
	// comprises) : chaque ilot doit fusionner vers SON centre -> il reste 2
	// sommets topologiques la ou Center n'en laisserait qu'un.
	{
		NkEditMesh m2;
		m2.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkVector<uint32> canon;
		m2.BuildVertexMerge(canon);
		// coin A = position de verts[0] ; coin B = son oppose. Selectionne toutes
		// les copies de chaque coin (flushing simule).
		const NkVec3f pa = m2.verts[0].pos;
		const NkVec3f pb = {-pa.x, -pa.y, -pa.z};
		for (uint32 i = 0; i < m2.VertCount(); i++) {
			const NkVec3f q = m2.verts[i].pos;
			if ((q - pa).Len() < 1e-6f || (q - pb).Len() < 1e-6f)
				m2.verts[i].sel = 1;
		}
		NkMergeParams mp;
		mp.mode = NkMergeParams::NK_Mode_Collapse;
		const bool ok = m2.MergeSelectedVerts(mp);
		Emit("cube/merge-collapse-2ilots", Signature(m2));
		(void)ok;
	}
	// BY DISTANCE avec un seuil couvrant un coin (les 3 copies co-localisees d'un
	// coin sont deja soudees topologiquement : rien ne doit fusionner d'autre) —
	// verifie que le seuil n'attrape pas les coins voisins a 1.0 d'ecart.
	{
		NkEditMesh m2;
		m2.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m2.SelectAll();
		NkMergeParams mp;
		mp.mode = NkMergeParams::NK_Mode_By_Distance;
		mp.distance = 0.1f; // < arete (1.0) : aucune fusion inter-coins attendue
		const bool ok = m2.MergeSelectedVerts(mp);
		char nm[96];
		snprintf(nm, sizeof(nm), "cube/merge-bydistance-0.1%s", ok ? "" : " [REFUSE]");
		Emit(nm, Signature(m2));
	}
}

// Cas EXTRUDE ajoutes en fin (les 44 precedents gardent leurs lignes).
// Cible : la SPHERE, seule primitive assez courbe pour que Region et
// AlongNormals divergent visiblement. Sur un cube les deux coincideraient face
// par face et le test ne prouverait rien.
static void ExtrudeBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeSphere(16, 16, v, idx);

	struct Case {
			const char *name;
			int32 dir;
	};

	const Case cs[3] = {{"region", NkExtrudeParams::NK_Direction_Region},
						{"along-normals", NkExtrudeParams::NK_Direction_Along_Normals},
						{"to-cursor", NkExtrudeParams::NK_Direction_To_Cursor}};
	for (int32 i = 0; i < 3; i++) {
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.SelectAll();
		NkExtrudeParams p;
		p.direction = cs[i].dir;
		p.offset = 0.2f;
		p.target = {0.f, 2.f, 0.f}; // ToCursor : point au-dessus de la sphere
		const bool ok = m.ExtrudeSelectedFaces(p);
		char nm[96];
		snprintf(nm, sizeof(nm), "sphere16/extrude-%s%s", cs[i].name, ok ? "" : " [REFUSE]");
		Emit(nm, Signature(m));
	}
}

// Cas LOT 5 ajoutes en fin (les 47 precedents gardent leurs lignes).
// Cible : la GRILLE 4x4 — surface plane et reguliere, donc l'effet du
// proportional editing et de la symetrie se lit dans l'aire et le barycentre
// sans etre masque par une courbure preexistante.
static void Lot5Battery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeGrid(4, v, idx);

	// UN seul sommet (le coin 0) tire vers le haut, trois regimes.
	struct Case {
			const char *name;
			bool prop;
			int32 falloff;
			bool symX;
	};

	const Case cs[4] = {{"move-simple", false, 0, false},
						{"move-proportional-smooth", true, NkProportionalParams::NK_Falloff_Smooth, false},
						{"move-proportional-sharp", true, NkProportionalParams::NK_Falloff_Sharp, false},
						{"move-symetrie-X", false, 0, true}};
	for (int32 i = 0; i < 4; i++) {
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.verts[0].sel = 1; // coin (-0.5, 0, -0.5)
		NkProportionalParams pp;
		pp.enabled = cs[i].prop;
		pp.falloff = cs[i].falloff;
		pp.radius = 0.6f;
		NkSymmetryParams sy;
		sy.x = cs[i].symX;
		const bool ok = m.MoveSelected({0.f, 0.4f, 0.f}, pp, sy);
		char nm[96];
		snprintf(nm, sizeof(nm), "grille4/%s%s", cs[i].name, ok ? "" : " [REFUSE]");
		Emit(nm, Signature(m));
	}
	// Courbe d'influence : valeurs a distances fixes, pour que toute modification
	// de la formule se voie immediatement dans la reference.
	{
		char buf[256];
		snprintf(buf, sizeof(buf),
				 "smooth(0,.25,.5,.75)=%.3f/%.3f/%.3f/%.3f sphere(.5)=%.3f sharp(.5)=%.3f const(.9)=%.3f",
				 (double)NkEditMesh::ProportionalWeight(0.f, 1.f, NkProportionalParams::NK_Falloff_Smooth),
				 (double)NkEditMesh::ProportionalWeight(0.25f, 1.f, NkProportionalParams::NK_Falloff_Smooth),
				 (double)NkEditMesh::ProportionalWeight(0.5f, 1.f, NkProportionalParams::NK_Falloff_Smooth),
				 (double)NkEditMesh::ProportionalWeight(0.75f, 1.f, NkProportionalParams::NK_Falloff_Smooth),
				 (double)NkEditMesh::ProportionalWeight(0.5f, 1.f, NkProportionalParams::NK_Falloff_Sphere),
				 (double)NkEditMesh::ProportionalWeight(0.5f, 1.f, NkProportionalParams::NK_Falloff_Sharp),
				 (double)NkEditMesh::ProportionalWeight(0.9f, 1.f, NkProportionalParams::NK_Falloff_Constant));
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s %s", "courbes/influence", buf);
			gLineCount++;
		}
	}
}

// ── ORDRE DE SELECTION : Merge At First / At Last ───────────────────────────
// LE CAS QUI COMPTE : les MEMES deux sommets, selectionnes dans l'ORDRE INVERSE.
// Avec l'ancien comportement (plus petit / plus grand INDICE), les deux scenarios
// donnaient exactement la meme ligne — le harnais ne pouvait donc pas distinguer
// « ca marche » de « ca ne regarde pas l'ordre ». Ici les deux lignes DOIVENT
// differer, et l'une doit etre l'image de l'autre.
static void SelOrderBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	// Deux coins opposes. Chacun existe en plusieurs COPIES (le cube duplique ses
	// sommets par face) : un « clic » selectionne donc toutes les copies du coin,
	// exactement comme le fait l'editeur apres propagation aux coincidents.
	for (int32 rev = 0; rev < 2; rev++) {
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		const NkVec3f pa = m.verts[0].pos;
		const NkVec3f pb = {-pa.x, -pa.y, -pa.z};
		const NkVec3f p1 = rev ? pb : pa, p2 = rev ? pa : pb;
		NkVector<uint8> flags;
		flags.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); i++)
			flags[i] = 0;
		// CLIC 1 puis CLIC 2 : deux appels successifs, chacun poussant le tableau
		// ENTIER — c'est ce que fait l'editeur a chaque synchronisation. L'ordre
		// doit survivre a cette repetition.
		for (uint32 i = 0; i < m.VertCount(); i++)
			if ((m.verts[i].pos - p1).Len() < 1e-6f)
				flags[i] = 1;
		m.SetVertSelection(flags.Data(), (uint32)flags.Size());
		for (uint32 i = 0; i < m.VertCount(); i++)
			if ((m.verts[i].pos - p2).Len() < 1e-6f)
				flags[i] = 1;
		m.SetVertSelection(flags.Data(), (uint32)flags.Size());
		const int32 fi = m.FirstSelected(), li = m.LastSelected();
		const NkVec3f fp = (fi >= 0) ? m.verts[(uint32)fi].pos : NkVec3f{0.f, 0.f, 0.f};
		const NkVec3f lp = (li >= 0) ? m.verts[(uint32)li].pos : NkVec3f{0.f, 0.f, 0.f};
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s premier=(%.2f,%.2f,%.2f) dernier=(%.2f,%.2f,%.2f)",
					 rev ? "ordre/cube-clic-B-puis-A" : "ordre/cube-clic-A-puis-B", (double)fp.x, (double)fp.y,
					 (double)fp.z, (double)lp.x, (double)lp.y, (double)lp.z);
			gLineCount++;
		}
		// Merge At First : tout converge vers le PREMIER CLIQUE. Le centre du
		// maillage resultant en porte la trace, donc la signature suffit.
		NkEditMesh mf = m;
		NkMergeParams mp;
		mp.mode = NkMergeParams::NK_Mode_First;
		const bool okF = mf.MergeSelectedVerts(mp);
		char nm[96];
		snprintf(nm, sizeof(nm), "ordre/merge-first-%s%s", rev ? "BA" : "AB", okF ? "" : " [REFUSE]");
		Emit(nm, Signature(mf));
		NkEditMesh ml = m;
		mp.mode = NkMergeParams::NK_Mode_Last;
		const bool okL = ml.MergeSelectedVerts(mp);
		snprintf(nm, sizeof(nm), "ordre/merge-last-%s%s", rev ? "BA" : "AB", okL ? "" : " [REFUSE]");
		Emit(nm, Signature(ml));
	}
	// DESELECTION : un sommet retire puis reselectionne repasse EN DERNIER. Sans
	// cela, « dernier selectionne » designerait un geste ancien et Merge At Last
	// viserait un coin que l'utilisateur croit avoir abandonne.
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		const NkVec3f pa = m.verts[0].pos;
		const NkVec3f pb = {-pa.x, -pa.y, -pa.z};
		NkVector<uint8> flags;
		flags.Resize(m.VertCount());
		auto set = [&](NkVec3f p, uint8 on) {
			for (uint32 i = 0; i < m.VertCount(); i++)
				if ((m.verts[i].pos - p).Len() < 1e-6f)
					flags[i] = on;
		};
		for (uint32 i = 0; i < m.VertCount(); i++)
			flags[i] = 0;
		set(pa, 1);
		m.SetVertSelection(flags.Data(), (uint32)flags.Size()); // A : rang 1
		set(pb, 1);
		m.SetVertSelection(flags.Data(), (uint32)flags.Size()); // B : rang 2
		set(pa, 0);
		m.SetVertSelection(flags.Data(), (uint32)flags.Size()); // A retire
		set(pa, 1);
		m.SetVertSelection(flags.Data(), (uint32)flags.Size()); // A revient -> rang 3
		const int32 fi = m.FirstSelected(), li = m.LastSelected();
		const NkVec3f fp = (fi >= 0) ? m.verts[(uint32)fi].pos : NkVec3f{0.f, 0.f, 0.f};
		const NkVec3f lp = (li >= 0) ? m.verts[(uint32)li].pos : NkVec3f{0.f, 0.f, 0.f};
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s premier=(%.2f,%.2f,%.2f) dernier=(%.2f,%.2f,%.2f)",
					 "ordre/cube-A-retire-puis-remis", (double)fp.x, (double)fp.y, (double)fp.z, (double)lp.x,
					 (double)lp.y, (double)lp.z);
			gLineCount++;
		}
	}
}

// ── BMESH ETAPE 2 : CYCLE RADIAL ET CYCLE DISQUE ────────────────────────────
// Le cas qui compte est le NON-MANIFOLD : une arete portee par TROIS faces. La
// structure ne savait pas la representer — `Hedge::twin` ne designe qu'UNE
// opposee, donc l'appariement en retenait deux et la troisieme devenait
// invisible pour tout parcours. On construit donc une jonction en T (un cube
// plus une cloison collee sur une de ses aretes) et on verifie que :
//   1. l'arete partagee est bien vue avec TROIS faces ;
//   2. « la face d'en face » est REFUSEE la-bas, au lieu d'en rendre une au
//      hasard ;
//   3. la boucle d'aretes S'ARRETE a cette arete, comme dans Blender, au lieu
//      de basculer sur une branche que personne n'a choisie.
static void Bmesh2Battery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	// ── Reference : le cube seul ────────────────────────────────────────────
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		// Disque : sur un cube, chaque coin porte exactement 3 aretes.
		NkVector<NkEmId> disk;
		const uint32 d0 = m.VertEdges(0, disk);
		// Radial : toute arete d'un cube ferme porte exactement 2 faces.
		uint32 rad2 = 0, radOther = 0;
		for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e) {
			if (!m.edges[e].alive)
				continue;
			if (m.RadialCount((NkEmId)e) == 2)
				rad2++;
			else
				radOther++;
		}
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s aretes=%u radial2=%u autres=%u nonmanif=%u disque(v0)=%u",
					 "bmesh2/cube-cycles", m.EdgeCount(), rad2, radOther, m.NonManifoldEdgeCount(), d0);
			gLineCount++;
		}
	}
	// ── Jonction en T : une cloison collee sur l'arete (0.5,-0.5,±0.5) ──────
	// La cloison partage EXACTEMENT deux sommets du cube ; l'arete qui les relie
	// se retrouve donc portee par 3 faces (2 du cube + 1 de la cloison).
	NkVector<NkVertex3D> vt = v;
	NkVector<uint32> it = idx;
	{
		const NkVec3f a = {0.5f, -0.5f, 0.5f}, b = {0.5f, -0.5f, -0.5f};
		const NkVec3f c = {1.5f, -0.5f, -0.5f}, d = {1.5f, -0.5f, 0.5f};
		const NkVec3f q[4] = {a, b, c, d};
		const uint32 base = (uint32)vt.Size();
		for (int32 k = 0; k < 4; k++) {
			NkVertex3D x{};
			x.pos = q[k];
			x.normal = {0.f, 1.f, 0.f};
			x.tangent = {1.f, 0.f, 0.f};
			x.color = 0xFFFFFFFFu;
			vt.PushBack(x);
		}
		it.PushBack(base);
		it.PushBack(base + 1);
		it.PushBack(base + 2);
		it.PushBack(base);
		it.PushBack(base + 2);
		it.PushBack(base + 3);
	}
	{
		NkEditMesh m;
		m.BuildFromIndexed(vt.Data(), (uint32)vt.Size(), it.Data(), (uint32)it.Size(), true);
		m.RebuildEdges();
		// Retrouve l'arete partagee par ses deux sommets (indices bruts : les
		// copies coincidentes sont resolues en interne).
		int32 ia = -1, ib = -1;
		const NkVec3f pa = {0.5f, -0.5f, 0.5f}, pb = {0.5f, -0.5f, -0.5f};
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			if (ia < 0 && (m.verts[i].pos - pa).Len() < 1e-6f)
				ia = (int32)i;
			if (ib < 0 && (m.verts[i].pos - pb).Len() < 1e-6f)
				ib = (int32)i;
		}
		const NkEmId e = (ia >= 0 && ib >= 0) ? m.EdgeBetween((uint32)ia, (uint32)ib) : NK_EM_INVALID;
		NkVector<NkEmId> fs;
		const uint32 nf = (e != NK_EM_INVALID) ? m.EdgeFaces(e, fs) : 0u;
		const NkEmId other = (e != NK_EM_INVALID && nf > 0) ? m.EdgeOtherFace(e, fs[0]) : NK_EM_INVALID;
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s radial=%u faces=%u nonmanif=%u autreface=%s", "bmesh2/jonction-T",
					 (e != NK_EM_INVALID) ? m.RadialCount(e) : 0u, nf, m.NonManifoldEdgeCount(),
					 (other == NK_EM_INVALID) ? "REFUSEE" : "rendue");
			gLineCount++;
		}
		// La boucle d'aretes partant de cette arete ne doit pas traverser la
		// jonction. On compare au meme depart sur le cube SEUL.
		NkVector<uint32> loopT;
		if (ia >= 0 && ib >= 0)
			m.GetEdgeLoop((uint32)ia, (uint32)ib, loopT);
		NkEditMesh mc;
		mc.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		mc.RebuildEdges();
		int32 ja = -1, jb = -1;
		for (uint32 i = 0; i < mc.VertCount(); ++i) {
			if (ja < 0 && (mc.verts[i].pos - pa).Len() < 1e-6f)
				ja = (int32)i;
			if (jb < 0 && (mc.verts[i].pos - pb).Len() < 1e-6f)
				jb = (int32)i;
		}
		NkVector<uint32> loopC;
		if (ja >= 0 && jb >= 0)
			mc.GetEdgeLoop((uint32)ja, (uint32)jb, loopC);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s boucle-cube=%u aretes  boucle-jonction=%u aretes",
					 "bmesh2/boucle-arretee", (uint32)(loopC.Size() / 2), (uint32)(loopT.Size() / 2));
			gLineCount++;
		}
		Emit("bmesh2/jonction-T-signature", Signature(m));
	}
	// ── ARETE FILAIRE : cycle radial VIDE, et elle reste dans le disque ─────
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const uint32 before = m.EdgeCount();
		// Deux coins OPPOSES du cube : la diagonale n'est bordee par aucune face.
		int32 ia = -1, ib = -1;
		const NkVec3f pa = m.verts[0].pos, pb = {-pa.x, -pa.y, -pa.z};
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			if (ia < 0 && (m.verts[i].pos - pa).Len() < 1e-6f)
				ia = (int32)i;
			if (ib < 0 && (m.verts[i].pos - pb).Len() < 1e-6f)
				ib = (int32)i;
		}
		const NkEmId we = (ia >= 0 && ib >= 0) ? m.AddWireEdge((uint32)ia, (uint32)ib) : NK_EM_INVALID;
		NkVector<NkEmId> disk;
		const uint32 dAfter = (ia >= 0) ? m.VertEdges((uint32)ia, disk) : 0u;
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s aretes %u->%u  radial=%u filaire=%s disque(v)=%u",
					 "bmesh2/arete-filaire", before, m.EdgeCount(), (we != NK_EM_INVALID) ? m.RadialCount(we) : 99u,
					 (we != NK_EM_INVALID && m.EdgeIsWire(we)) ? "oui" : "non", dAfter);
			gLineCount++;
		}
	}
}

// ── AIMANTATION (« snap ») ──────────────────────────────────────────────────
// Le cas qui compte est un objet HORS GRILLE au depart. Sans cela, increment
// relatif et grille absolue donnent le meme resultat et le harnais ne
// distinguerait pas « ca marche » de « ca ne regarde pas le mode ».
// L'objet part a x = 0,3 avec un pas de 0,5 :
//   increment RELATIF -> 0,3 + k x 0,5  (0,8 · 1,3 · 1,8 …) : jamais sur la grille ;
//   grille ABSOLUE    -> m x 0,5        (0,5 · 1,0 · 1,5 …) : toujours sur la grille.
// Le drag est un VRAI drag : on cherche une poignee a l'ecran, on la presse, puis
// on tire — c'est le chemin reel de DoPick/DoDrag, pas une fonction de calcul
// isolee qui pourrait etre juste sans que l'outil le soit.
static void SnapBattery() {
	using GZ = nkentseu::renderer::NkGizmo3D;
	const float32 kStart = 0.3f, kStep = 0.5f;

	auto runDrag = [&](bool snapOn, bool absolute, float32 &outX) -> bool {
		GZ g;
		g.SetCamera({0.f, 3.f, 6.f}, {0.f, 0.f, 0.f}, 60.f, 1280.f, 720.f);
		g.SetSnapSteps(kStep, 15.f, 0.1f);
		g.SetSnapEnabled(snapOn);
		g.SetSnapAbsolute(absolute);
		g.Select(0);
		g.SetMode(GZ::MODE_TRANSLATE);
		nkentseu::renderer::NkGizmoTarget t;
		t.base = NkMat4f::Translate({kStart, 0.f, 0.f});
		t.localHalf = {0.5f, 0.5f, 0.5f};
		t.pickRadius = 1.f;
		nkentseu::renderer::NkGizmoInput in;
		// 1) Une passe a VIDE : c'est elle qui calcule pivot, base et poignees.
		g.Update(&t, 1, in);
		// 2) Cherche une poignee : balayage grossier de l'ecran, on garde le point
		//    le plus proche au sens de HandlePickDistPx (c'est l'arbitrage reel).
		float32 bestD = 1e30f, bx = 0.f, by = 0.f;
		for (int32 y = 0; y < 720; y += 4)
			for (int32 x = 0; x < 1280; x += 4) {
				const float32 d = g.HandlePickDistPx((float32)x, (float32)y);
				if (d < bestD) {
					bestD = d;
					bx = (float32)x;
					by = (float32)y;
				}
			}
		if (bestD > 1e29f)
			return false; // aucune poignee trouvee
		// 3) Presse la poignee.
		in.mouseX = bx;
		in.mouseY = by;
		in.leftPressed = true;
		in.leftDown = true;
		g.Update(&t, 1, in);
		in.leftPressed = false;
		// 4) Tire. VERROU sur X : quelle que soit la poignee attrapee, le
		//    deplacement est celui de l'axe X — le test ne depend donc pas de
		//    l'endroit exact ou le balayage a trouve une poignee.
		in.lockAxis = 0;
		for (int32 k = 0; k < 24; k++) {
			in.mouseDX = 6.f;
			in.mouseDY = 0.f;
			in.mouseX += 6.f;
			in.ctrlDown = false; // l'aimantation vient de la BASCULE, pas de Ctrl
			g.Update(&t, 1, in);
		}
		const NkMat4f m = g.Apply(0, t.base);
		outX = (m * NkVec3f{0.f, 0.f, 0.f}).x;
		return true;
	};

	auto onGrid = [&](float32 v) {
		const float32 r = v / kStep;
		const float32 d = r - (float32)((int32)(r < 0.f ? r - 0.5f : r + 0.5f));
		return (d < 0.f ? -d : d) < 1e-3f;
	};

	float32 xFree = 0.f, xRel = 0.f, xAbs = 0.f;
	const bool okF = runDrag(false, false, xFree);
	const bool okR = runDrag(true, false, xRel);
	const bool okA = runDrag(true, true, xAbs);
	if (gLineCount < 512) {
		snprintf(gLines[gLineCount], 256,
				 "%-34s libre=%.3f increment=%.3f(grille:%s) absolu=%.3f(grille:%s) depart=%.2f pas=%.2f",
				 (okF && okR && okA) ? "snap/translate-x" : "snap/translate-x [ECHEC]", (double)xFree, (double)xRel,
				 onGrid(xRel) ? "oui" : "non", (double)xAbs, onGrid(xAbs) ? "oui" : "non", (double)kStart,
				 (double)kStep);
		gLineCount++;
	}
	// Ctrl INVERSE la bascule : aimantation ON + Ctrl = PAS d'aimantation. C'est
	// la difference de fond avec « Ctrl = aimanter », et c'est ce qui permet de
	// s'echapper ponctuellement quand on travaille aimante en permanence.
	{
		GZ g;
		g.SetSnapEnabled(false);
		const bool a = g.SnapActive(false), b = g.SnapActive(true);
		g.SetSnapEnabled(true);
		const bool c = g.SnapActive(false), d = g.SnapActive(true);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s off:sansCtrl=%d avecCtrl=%d | on:sansCtrl=%d avecCtrl=%d",
					 "snap/bascule-inversee-par-ctrl", a ? 1 : 0, b ? 1 : 0, c ? 1 : 0, d ? 1 : 0);
			gLineCount++;
		}
	}
}

// ── SUBDIVISION DE SURFACE : CATMULL-CLARK vs SIMPLE ────────────────────────
// LE CAS QUI COMPTE est le RAYON, pas le nombre de faces. Une subdivision
// LINEAIRE et une Catmull-Clark produisent la MEME topologie (n quads par face
// de n coins) : compter sommets et faces ne distingue pas l'une de l'autre. Ce
// qui les separe, c'est que Catmull-Clark DEPLACE les sommets vers la surface
// limite. On mesure donc la distance au centre :
//   cube de cote 1 (rayon des coins = 0,866) ;
//   subdivision SIMPLE  -> le cube reste un cube, rayon max inchange ;
//   CATMULL-CLARK       -> la forme se contracte vers la sphere limite.
// Un test qui n'aurait verifie que V/F/E aurait valide un modificateur qui ne
// lisse rien — c'est exactement le defaut qui existait.
static void CatmullBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	auto radii = [](const NkEditMesh &m, float32 &rmin, float32 &rmax, float32 &vol) {
		rmin = 1e30f;
		rmax = 0.f;
		NkVec3f c{0.f, 0.f, 0.f};
		uint32 n = 0;
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			c = c + m.verts[i].pos;
			n++;
		}
		if (n)
			c = c * (1.f / (float32)n);
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			const float32 r = (m.verts[i].pos - c).Len();
			if (r < rmin)
				rmin = r;
			if (r > rmax)
				rmax = r;
		}
		vol = 0.f;
	};
	// Reference : le cube brut.
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		float32 a, b, c;
		radii(m, a, b, c);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s rayon min=%.4f max=%.4f", "subsurf/cube-reference", (double)a,
					 (double)b);
			gLineCount++;
		}
	}
	// SIMPLE (lineaire) : densifie, ne deforme pas.
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Subsurf;
		mod.subsurfSimple = true;
		mod.subsurfLevels = 1;
		mod.Apply(m);
		float32 a, b, c;
		radii(m, a, b, c);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s rayon min=%.4f max=%.4f", "subsurf/simple-n1", (double)a,
					 (double)b);
			gLineCount++;
		}
		Emit("subsurf/simple-n1-signature", Signature(m));
	}
	// CATMULL-CLARK : lisse. Niveaux 1 et 2 pour montrer la convergence.
	for (int32 lv = 1; lv <= 2; lv++) {
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Subsurf;
		mod.subsurfSimple = false;
		mod.subsurfLevels = lv;
		mod.Apply(m);
		float32 a, b, c;
		radii(m, a, b, c);
		char nm[96];
		snprintf(nm, sizeof(nm), "subsurf/catmull-n%d", lv);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s rayon min=%.4f max=%.4f", nm, (double)a, (double)b);
			gLineCount++;
		}
		snprintf(nm, sizeof(nm), "subsurf/catmull-n%d-signature", lv);
		Emit(nm, Signature(m));
	}
	// GRILLE OUVERTE : le BORD doit rester franc. C'est la regle de bordure
	// (M1 + 6V + M2)/8 : sans elle le contour serait aspire vers l'interieur et
	// un plan subdivise retrecirait — defaut classique de Catmull-Clark naif.
	{
		NkVector<NkVertex3D> gv;
		NkVector<uint32> gi;
		MakeGrid(4, gv, gi);
		NkEditMesh m;
		m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		float32 x0 = -1e30f;
		for (uint32 i = 0; i < m.VertCount(); ++i)
			if (m.verts[i].pos.x > x0)
				x0 = m.verts[i].pos.x;
		m.SubdivideCatmullClark(1);
		float32 x1 = -1e30f;
		for (uint32 i = 0; i < m.VertCount(); ++i)
			if (m.verts[i].pos.x > x1)
				x1 = m.verts[i].pos.x;
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s bord x avant=%.4f apres=%.4f (retrait=%.4f)",
					 "subsurf/grille-bord-franc", (double)x0, (double)x1, (double)(x0 - x1));
			gLineCount++;
		}
		Emit("subsurf/grille-catmull-signature", Signature(m));
	}
}

// ── PILE DE MODIFICATEURS ───────────────────────────────────────────────────
// Trois choses a prouver, et une seule est evidente.
//   1. L'ORDRE COMPTE : miroir-puis-tableau et tableau-puis-miroir ne donnent pas
//      le meme maillage. Si les deux signatures etaient egales, « remonter un
//      modificateur » ne servirait a rien et le reordonnancement serait decoratif.
//   2. L'IDENTIFIANT SURVIT au reordonnancement : c'est ce qui permettra a une
//      courbe d'animation de viser un modificateur qu'on a deplace entre-temps.
//      Pointer par INDICE se casserait au premier MoveUp.
//   3. APPLIQUER cuit le modificateur dans le maillage ET le retire de la pile :
//      le resultat doit etre celui de l'evaluation, et la pile doit avoir maigri.
static void ModStackBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	NkEditMesh base;
	base.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);

	NkMeshModifier mir;
	mir.type = NkModifierType::NK_ModifierType_Mirror;
	mir.mirrorAxis = 0;
	NkMeshModifier arr;
	arr.type = NkModifierType::NK_ModifierType_Array;
	arr.arrayCount = 3;
	arr.arrayOffset = {2.f, 0.f, 0.f};

	// 1) Miroir PUIS tableau.
	{
		NkModifierStack st;
		st.Add(mir);
		st.Add(arr);
		NkEditMesh out;
		st.Evaluate(base, out);
		Emit("pile/miroir-puis-tableau", Signature(out));
	}
	// 2) Tableau PUIS miroir — obtenu en REMONTANT le second, pas en reconstruisant
	//    la pile : c'est MoveUp qui est teste, pas ma capacite a ecrire deux piles.
	uint32 idMir = 0, idArr = 0;
	{
		NkModifierStack st;
		idMir = st.Add(mir);
		idArr = st.Add(arr);
		st.MoveUp(1); // le tableau passe en premier
		NkEditMesh out;
		st.Evaluate(base, out);
		Emit("pile/tableau-puis-miroir", Signature(out));
		// L'identifiant suit le modificateur, l'indice non.
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s miroir: id=%u indice=%d | tableau: id=%u indice=%d",
					 "pile/id-stable-apres-remontee", idMir, st.IndexOfId(idMir), idArr, st.IndexOfId(idArr));
			gLineCount++;
		}
	}
	// 3) DESACTIVER : un modificateur eteint ne doit rien produire.
	{
		NkModifierStack st;
		st.Add(mir);
		st.Add(arr);
		st.SetEnabled(1, false);
		NkEditMesh out;
		st.Evaluate(base, out);
		Emit("pile/tableau-desactive", Signature(out));
	}
	// 4) RETIRER et DUPLIQUER.
	{
		NkModifierStack st;
		st.Add(mir);
		st.Add(arr);
		const uint32 n0 = st.Count();
		st.Duplicate(0); // la copie s'insere JUSTE APRES l'original
		const uint32 n1 = st.Count();
		const bool dupAfter = (st.Count() >= 2) && (st.modifiers[1].type == NkModifierType::NK_ModifierType_Mirror);
		const bool idNeuf = (st.Count() >= 2) && (st.modifiers[1].id != st.modifiers[0].id);
		st.Remove(1);
		const uint32 n2 = st.Count();
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s count %u->%u->%u  copie juste apres=%d  id neuf=%d",
					 "pile/dupliquer-retirer", n0, n1, n2, dupAfter ? 1 : 0, idNeuf ? 1 : 0);
			gLineCount++;
		}
	}
	// 5) APPLIQUER : cuit dans la base et retire de la pile. Le maillage obtenu
	//    doit etre celui qu'on aurait eu en evaluant, sinon « appliquer » ne
	//    signifierait pas « figer ce que je vois ».
	{
		NkModifierStack st;
		st.Add(mir);
		NkEditMesh baked = base;
		bool warn = true;
		const bool ok = st.ApplyToBase(0, baked, &warn);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s ok=%d reste=%u avertissement-pas-premier=%d",
					 "pile/appliquer-miroir", ok ? 1 : 0, st.Count(), warn ? 1 : 0);
			gLineCount++;
		}
		Emit("pile/appliquer-miroir-signature", Signature(baked));
	}
	// 6) PARAMETRES ADRESSABLES PAR NOM — le socle de la future animation.
	//    On regle, on relit, et on verifie l'ECRETAGE : une courbe qui deborde ne
	//    doit pas produire un arrayCount negatif ni 40 niveaux de subdivision.
	{
		NkMeshModifier m = arr;
		float32 got = 0.f;
		m.SetParam("array_count", 7.f);
		m.GetParam("array_count", got);
		float32 clampLo = 0.f, clampHi = 0.f;
		m.SetParam("array_count", -5.f);
		m.GetParam("array_count", clampLo);
		m.SetParam("array_count", 9999.f);
		m.GetParam("array_count", clampHi);
		// Arrondi au PLUS PROCHE : 2,999 vise 3, pas 2.
		float32 round = 0.f;
		m.SetParam("array_count", 2.999f);
		m.GetParam("array_count", round);
		NkVec3f off{0.f, 0.f, 0.f};
		m.SetParamVec3("array_offset", NkVec3f{1.f, 2.f, 3.f});
		m.GetParamVec3("array_offset", off);
		const bool inconnu = m.SetParam("parametre_qui_nexiste_pas", 1.f);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256,
					 "%-34s count=%.0f ecrete[%.0f..%.0f] arrondi(2.999)=%.0f offset=(%.0f,%.0f,%.0f) inconnu=%d",
					 "pile/parametres-par-nom", (double)got, (double)clampLo, (double)clampHi, (double)round,
					 (double)off.x, (double)off.y, (double)off.z, inconnu ? 1 : 0);
			gLineCount++;
		}
		// Inventaire publie : c'est ce que parcourra une interface ou un editeur de
		// courbes pour proposer « quoi animer ».
		uint32 tot = 0;
		char buf[192];
		buf[0] = 0;
		for (int32 t = 0; t < 3; t++) {
			uint32 n = 0;
			NkModifierParams((NkModifierType)t, n);
			tot += n;
		}
		snprintf(buf, sizeof(buf), "%s=%u %s=%u %s=%u total=%u",
				 NkModifierTypeName(NkModifierType::NK_ModifierType_Mirror),
				 NkMeshModifier{NkModifierType::NK_ModifierType_Mirror}.ParamCount(),
				 NkModifierTypeName(NkModifierType::NK_ModifierType_Array),
				 NkMeshModifier{NkModifierType::NK_ModifierType_Array}.ParamCount(),
				 NkModifierTypeName(NkModifierType::NK_ModifierType_Subsurf),
				 NkMeshModifier{NkModifierType::NK_ModifierType_Subsurf}.ParamCount(), tot);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s %s", "pile/inventaire-parametres", buf);
			gLineCount++;
		}
	}
}

// ── LOT DE MODIFICATEURS ────────────────────────────────────────────────────
// Chaque modificateur est applique a une primitive CHOISIE pour que son effet
// soit LISIBLE dans la signature — un modificateur teste sur une forme ou il ne
// change rien ne prouve rien. Ceux qui deforment sans toucher la topologie
// (Cast, Simple Deform, Smooth, Wave) sont juges sur l'AIRE et le rayon, les
// autres sur V/F/E.
static void ModsBattery() {
	NkVector<NkVertex3D> cv, gv;
	NkVector<uint32> ci, gi;
	MakeCube(cv, ci);
	MakeGrid(4, gv, gi);

	auto mk = [&](bool grid) {
		NkEditMesh m;
		if (grid)
			m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		else
			m.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		return m;
	};
	auto rayonMax = [](const NkEditMesh &m) {
		NkVec3f c{0.f, 0.f, 0.f};
		for (uint32 i = 0; i < m.VertCount(); ++i)
			c = c + m.verts[i].pos;
		if (m.VertCount())
			c = c * (1.f / (float32)m.VertCount());
		float32 r = 0.f;
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			const float32 d = (m.verts[i].pos - c).Len();
			if (d > r)
				r = d;
		}
		return r;
	};

	// ── GENERATE ────────────────────────────────────────────────────────────
	{ // SOLIDIFIER une GRILLE : c'est le cas ou il sert. Sur un cube (deja ferme)
	  // l'effet serait invisible dans le comptage. Le bord doit se refermer :
	  // bord=0 apres, alors que la grille en avait 32.
		NkEditMesh m = mk(true);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Solidify;
		mod.solidifyThickness = 0.1f;
		mod.solidifyRim = true;
		mod.Apply(m);
		Emit("mod/solidify-grille", Signature(m));
	}
	{ // Sans bordure : la coque reste OUVERTE -> le bord doit reapparaitre.
		NkEditMesh m = mk(true);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Solidify;
		mod.solidifyThickness = 0.1f;
		mod.solidifyRim = false;
		mod.Apply(m);
		Emit("mod/solidify-sans-bord", Signature(m));
	}
	{
		NkEditMesh m = mk(false);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Triangulate;
		mod.triangulateMinVerts = 4;
		mod.Apply(m);
		Emit("mod/triangulate-cube", Signature(m));
	}
	{ // minVerts = 5 : les quads du cube doivent RESTER des quads.
		NkEditMesh m = mk(false);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Triangulate;
		mod.triangulateMinVerts = 5;
		mod.Apply(m);
		Emit("mod/triangulate-min5-inerte", Signature(m));
	}
	{
		NkEditMesh m = mk(false);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Weld;
		mod.weldDistance = 0.6f; // > demi-arete : des coins voisins doivent fusionner
		mod.Apply(m);
		Emit("mod/weld-0.6", Signature(m));
	}
	{
		NkEditMesh m = mk(false);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Bevel;
		mod.bevelWidth = 0.1f;
		mod.bevelSegments = 1;
		mod.Apply(m);
		Emit("mod/bevel-cube", Signature(m));
	}
	{
		NkEditMesh m = mk(true);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Screw;
		mod.screwSteps = 6;
		mod.screwAngle = 180.f;
		mod.Apply(m);
		Emit("mod/screw-grille", Signature(m));
	}
	{
		NkEditMesh m = mk(false);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Edge_Split;
		mod.Apply(m);
		Emit("mod/edgesplit-cube", Signature(m));
	}
	{
		NkEditMesh m = mk(false);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Decimate;
		mod.Apply(m);
		Emit("mod/decimate-cube", Signature(m));
	}
	{ // BUILD : la proportion est LE parametre a animer. 0,5 doit retirer la moitie
	  // des faces — c'est le seul modificateur dont l'interet est le temps.
		for (int32 k = 0; k < 2; k++) {
			NkEditMesh m = mk(false);
			NkMeshModifier mod;
			mod.type = NkModifierType::NK_ModifierType_Build;
			mod.buildRatio = k ? 1.f : 0.5f;
			mod.Apply(m);
			Emit(k ? "mod/build-1.0" : "mod/build-0.5", Signature(m));
		}
	}
	{ // MASK : garde les faces dont TOUS les sommets sont selectionnes.
		NkEditMesh m = mk(false);
		const NkVec3f pa = m.verts[0].pos;
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			fl[i] = (m.verts[i].pos.z > 0.f) ? 1 : 0; // une face du cube
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
		(void)pa;
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Mask;
		mod.Apply(m);
		Emit("mod/mask-face-avant", Signature(m));
	}

	// ── DEFORM (topologie inchangee : on juge le RAYON et l'AIRE) ────────────
	{
		// Sur un CUBE tous les sommets sont a la meme distance du centre : le rayon
		// max ne bougerait pas et le test ne prouverait rien. On prend donc une
		// GRILLE, dont les sommets ont des rayons varies, et on mesure MIN et MAX —
		// c'est l'ECART entre eux qui dit si la forme a ete projetee.
		// DEUX formes, parce qu'aucune ne suffit seule. Sur un CUBE tous les sommets
		// sont deja a la meme distance du centre : la projection SPHERIQUE ne les
		// bouge pas — resultat juste, mais qui ne prouve rien. Sur une GRILLE plane,
		// sphere et cylindre COINCIDENT (les sommets sont a y = 0), ce qui est
		// egalement correct et egalement peu discriminant. Les deux ensemble
		// distinguent bien les trois modes.
		const char *nm[3] = {"mod/cast-sphere", "mod/cast-cylindre", "mod/cast-cube"};
		for (int32 t = 0; t < 6; t++) {
			NkEditMesh m = mk(t < 3);
			float32 a0 = 1e30f, b0 = 0.f;
			for (uint32 i = 0; i < m.VertCount(); ++i) {
				const float32 d = m.verts[i].pos.Len();
				if (d < a0)
					a0 = d;
				if (d > b0)
					b0 = d;
			}
			NkMeshModifier mod;
			mod.type = NkModifierType::NK_ModifierType_Cast;
			mod.castType = t % 3;
			mod.castFactor = 1.f;
			mod.Apply(m);
			float32 a1 = 1e30f, b1 = 0.f;
			for (uint32 i = 0; i < m.VertCount(); ++i) {
				const float32 d = m.verts[i].pos.Len();
				if (d < a1)
					a1 = d;
				if (d > b1)
					b1 = d;
			}
			if (gLineCount < 512) {
				char cn[96];
				snprintf(cn, sizeof(cn), "%s-%s", nm[t % 3], (t < 3) ? "grille" : "cube");
				snprintf(gLines[gLineCount], 256, "%-34s rayon [%.4f..%.4f] -> [%.4f..%.4f]", cn, (double)a0,
						 (double)b0, (double)a1, (double)b1);
				gLineCount++;
			}
		}
	}
	{
		const char *nm[4] = {"mod/deform-torsion", "mod/deform-courbure", "mod/deform-effilement",
							 "mod/deform-etirement"};
		for (int32 d = 0; d < 4; d++) {
			NkEditMesh m = mk(false);
			const float32 r0 = rayonMax(m);
			NkMeshModifier mod;
			mod.type = NkModifierType::NK_ModifierType_Simple_Deform;
			mod.deformMode = d;
			mod.deformAngle = 90.f;
			mod.deformFactor = 0.5f;
			mod.Apply(m);
			if (gLineCount < 512) {
				snprintf(gLines[gLineCount], 256, "%-34s rayon max %.4f -> %.4f", nm[d], (double)r0,
						 (double)rayonMax(m));
				gLineCount++;
			}
		}
	}
	{ // LISSER : sur un cube soude, la relaxation contracte vers le centre.
		NkEditMesh m = mk(false);
		const float32 r0 = rayonMax(m);
		NkMeshModifier mod;
		mod.type = NkModifierType::NK_ModifierType_Smooth;
		mod.smoothFactor = 0.5f;
		mod.smoothRepeat = 3;
		mod.Apply(m);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s rayon max %.4f -> %.4f", "mod/smooth-cube", (double)r0,
					 (double)rayonMax(m));
			gLineCount++;
		}
	}
	{ // ONDE : la PHASE doit changer le resultat — c'est ce qui la rend animable.
		float32 r[2] = {0.f, 0.f};
		for (int32 k = 0; k < 2; k++) {
			NkEditMesh m = mk(true);
			NkMeshModifier mod;
			mod.type = NkModifierType::NK_ModifierType_Wave;
			mod.waveHeight = 0.3f;
			mod.waveWidth = 0.2f;
			mod.wavePhase = k ? 1.57f : 0.f;
			mod.Apply(m);
			r[k] = rayonMax(m);
		}
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s phase 0 -> rayon %.4f | phase 1,57 -> rayon %.4f",
					 "mod/wave-phase-animable", (double)r[0], (double)r[1]);
			gLineCount++;
		}
	}
	{ // OMBRAGE PAR ANGLE : a 30 deg un cube reste FRANC (angles a 90), a 100 deg
	  // il passe entierement en lisse. Le seuil doit donc changer le compte.
		for (int32 k = 0; k < 2; k++) {
			NkEditMesh m = mk(false);
			NkMeshModifier mod;
			mod.type = NkModifierType::NK_ModifierType_Smooth_By_Angle;
			mod.autoSmoothAngle = k ? 100.f : 30.f;
			mod.Apply(m);
			uint32 sm = 0, fl2 = 0;
			for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
				if (!m.faces[f].alive)
					continue;
				if (m.faces[f].smooth)
					sm++;
				else
					fl2++;
			}
			if (gLineCount < 512) {
				snprintf(gLines[gLineCount], 256, "%-34s seuil %.0f deg -> %u lisses / %u franches",
						 k ? "mod/autosmooth-100deg" : "mod/autosmooth-30deg", (double)mod.autoSmoothAngle, sm, fl2);
				gLineCount++;
			}
		}
	}
	// INVENTAIRE : ce que l'editeur de courbes verra.
	{
		uint32 tot = 0, types = 0;
		for (int32 t = 0; t <= (int32)NkModifierType::NK_ModifierType_Smooth_By_Angle; t++) {
			uint32 n = 0;
			NkModifierParams((NkModifierType)t, n);
			tot += n;
			if (n)
				types++;
		}
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s %u types, %u parametres animables", "mod/inventaire-global", types,
					 tot);
			gLineCount++;
		}
	}
}

// ── TABLE DE RACCOURCIS ─────────────────────────────────────────────────────
// On y verse l'inventaire REEL des raccourcis de l'editeur, releve dans
// Demo3D.cpp. Deux choses a prouver :
//   1. la table REPOND — la meme touche donne une commande differente selon le
//      contexte, ce que la suite de `if` imbriques faisait de facon implicite ;
//   2. elle DETECTE LES CONFLITS. C'est sa raison d'etre : `Shift+S` etait deja
//      pris par « ombrage smooth », ce qui m'a force a des combinaisons moins
//      naturelles pour la pile de modificateurs — et je ne l'ai decouvert qu'a la
//      compilation, par hasard. Une table le dit tout de suite.
static void ShortcutBattery() {
	using namespace nkentseu::editorkit;
	NkShortcutTable t;
	// ⚠ ORDRE SIGNIFIANT : le plus SPECIFIQUE d'abord, comme les `if` imbriques
	// qu'on remplace testaient le mode edition avant le mode objet.
	// — mode EDITION
	t.Bind("mesh.extrude", "Extruder", NkKey::NK_Key_E, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.inset", "Inserer", NkKey::NK_Key_I, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.knife", "Couteau", NkKey::NK_Key_K, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.subdivide", "Subdiviser", NkKey::NK_Key_W, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.merge", "Souder", NkKey::NK_Key_M, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.delete", "Supprimer", NkKey::NK_Key_X, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.edge_split", "Separer les aretes", NkKey::NK_Key_V, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.spin", "Spin", NkKey::NK_Key_J, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	t.Bind("mesh.loopcut", "Loop cut", NkKey::NK_Key_R, NK_ShortcutMod_Ctrl, NK_ShortcutCtx_Edit);
	t.Bind("mesh.bevel_edge", "Chanfrein arete", NkKey::NK_Key_B, NK_ShortcutMod_Ctrl, NK_ShortcutCtx_Edit);
	t.Bind("mesh.bevel_vert", "Chanfrein sommet", NkKey::NK_Key_B, (uint8)(NK_ShortcutMod_Ctrl | NK_ShortcutMod_Shift),
		   NK_ShortcutCtx_Edit);
	t.Bind("mesh.dissolve", "Dissoudre", NkKey::NK_Key_X, NK_ShortcutMod_Ctrl, NK_ShortcutCtx_Edit);
	t.Bind("mesh.to_sphere", "To sphere", NkKey::NK_Key_S, (uint8)(NK_ShortcutMod_Shift | NK_ShortcutMod_Alt),
		   NK_ShortcutCtx_Edit);
	t.Bind("mesh.shade_smooth", "Ombrage doux", NkKey::NK_Key_S, NK_ShortcutMod_Shift, NK_ShortcutCtx_Edit);
	t.Bind("mesh.shade_flat", "Ombrage franc", NkKey::NK_Key_F, NK_ShortcutMod_Shift, NK_ShortcutCtx_Edit);
	t.Bind("mesh.xray", "Voir a travers", NkKey::NK_Key_Z, NK_ShortcutMod_Alt, NK_ShortcutCtx_Edit);
	// — mode OBJET
	t.Bind("object.translate", "Deplacer", NkKey::NK_Key_G, NK_ShortcutMod_None, NK_ShortcutCtx_Object);
	t.Bind("object.rotate", "Tourner", NkKey::NK_Key_R, NK_ShortcutMod_None, NK_ShortcutCtx_Object);
	t.Bind("object.scale", "Redimensionner", NkKey::NK_Key_S, NK_ShortcutMod_None, NK_ShortcutCtx_Object);
	// — GLOBAL
	t.Bind("view.toggle_mode", "Objet / Edition", NkKey::NK_Key_Tab, NK_ShortcutMod_None, NK_ShortcutCtx_Global);
	t.Bind("view.toggle_snap", "Aimantation", NkKey::NK_Key_Tab, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("view.cycle_pivot", "Point de pivot", NkKey::NK_Key_Period, NK_ShortcutMod_None, NK_ShortcutCtx_Global);
	t.Bind("view.cycle_orient", "Orientation", NkKey::NK_Key_Comma, NK_ShortcutMod_None, NK_ShortcutCtx_Global);
	t.Bind("select.all", "Tout selectionner", NkKey::NK_Key_A, NK_ShortcutMod_None, NK_ShortcutCtx_Global);
	t.Bind("select.none", "Tout deselectionner", NkKey::NK_Key_A, NK_ShortcutMod_Alt, NK_ShortcutCtx_Global);
	// — pile de MODIFICATEURS
	t.Bind("mod.param_next", "Parametre suivant", NkKey::NK_Key_Backslash, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("mod.move_up", "Monter", NkKey::NK_Key_Up, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("mod.move_down", "Descendre", NkKey::NK_Key_Down, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("mod.toggle", "Activer / desactiver", NkKey::NK_Key_E, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("mod.duplicate", "Dupliquer", NkKey::NK_Key_D, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("mod.remove", "Retirer", NkKey::NK_Key_Delete, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	t.Bind("mod.apply", "Appliquer", NkKey::NK_Key_Enter, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);

	// 1) LE MEME `R` selon le contexte : loop cut en edition (avec Ctrl), rotation
	//    en objet. C'est ce que la table doit savoir faire.
	const NkShortcutBinding *rObj = t.Lookup(NkKey::NK_Key_R, NK_ShortcutMod_None, NK_ShortcutCtx_Object);
	const NkShortcutBinding *rEdit = t.Lookup(NkKey::NK_Key_R, NK_ShortcutMod_Ctrl, NK_ShortcutCtx_Edit);
	// 2) `E` : extruder en edition, mais Shift+E gere la pile — deux commandes
	//    distinctes sur la meme touche, separees par le modificateur.
	const NkShortcutBinding *e1 = t.Lookup(NkKey::NK_Key_E, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
	const NkShortcutBinding *e2 = t.Lookup(NkKey::NK_Key_E, NK_ShortcutMod_Shift, NK_ShortcutCtx_Edit);
	// 3) Combinaison non liee -> rien. Une table qui rendrait « quelque chose »
	//    ferait executer une commande au hasard.
	const NkShortcutBinding *none = t.Lookup(NkKey::NK_Key_Q, NK_ShortcutMod_None, NK_ShortcutCtx_Object);
	if (gLineCount < 512) {
		snprintf(gLines[gLineCount], 256, "%-34s R/objet=%s CtrlR/edit=%s E/edit=%s ShiftE=%s Q=%s",
				 "raccourcis/contexte", rObj ? rObj->command : "-", rEdit ? rEdit->command : "-",
				 e1 ? e1->command : "-", e2 ? e2->command : "-", none ? none->command : "aucune");
		gLineCount++;
	}

	// 4) CONFLITS. Deux liaisons repondant a la meme combinaison dans des contextes
	//    qui se recoupent. Ici `Shift+E` (pile, GLOBAL) recouvre le mode edition, et
	//    `Shift+S` / `Shift+Alt+S` illustrent le voisinage qui m'avait pose probleme.
	char first[64] = {};
	uint32 ca = 0, cb = 0;
	if (t.ConflictAt(0, ca, cb)) {
		const NkShortcutBinding *a = t.At(ca);
		const NkShortcutBinding *b = t.At(cb);
		snprintf(first, sizeof(first), "%s vs %s", a ? a->command : "?", b ? b->command : "?");
	}
	if (gLineCount < 512) {
		snprintf(gLines[gLineCount], 256, "%-34s liaisons=%u conflits=%u premier=[%s]", "raccourcis/conflits",
				 t.Count(), t.ConflictCount(), first[0] ? first : "aucun");
		gLineCount++;
	}

	// 4bis) LE CAS QUI PROUVE LE DETECTEUR. La table ci-dessus n'a AUCUN conflit :
	//    resultat honnete, mais qui ne prouve rien — un detecteur casse afficherait
	//    zero lui aussi. On rejoue donc le conflit REEL rencontre le 31/07 : vouloir
	//    « Shift+S » pour activer un modificateur alors que Shift+S est deja
	//    l'ombrage doux en mode edition. Les contextes se recoupent (GLOBAL recouvre
	//    EDIT), c'est donc bien un conflit — et c'est exactement ce que j'avais
	//    decouvert a la compilation, par hasard, faute de table.
	{
		NkShortcutTable c;
		c.Bind("mesh.shade_smooth", "Ombrage doux", NkKey::NK_Key_S, NK_ShortcutMod_Shift, NK_ShortcutCtx_Edit);
		c.Bind("mod.toggle", "Activer le modificateur", NkKey::NK_Key_S, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
		// Et un NON-conflit tres proche : meme touche, meme modificateur, contextes
		// DISJOINTS. S'il etait compte, la table crierait au loup des qu'une touche
		// sert dans deux modes — ce qui est la norme chez Blender.
		c.Bind("select.link", "Selection liee", NkKey::NK_Key_L, NK_ShortcutMod_None, NK_ShortcutCtx_Edit);
		c.Bind("object.link", "Lier a la scene", NkKey::NK_Key_L, NK_ShortcutMod_None, NK_ShortcutCtx_Object);
		uint32 ia = 0, ib = 0;
		const bool got = c.ConflictAt(0, ia, ib);
		const NkShortcutBinding *ba = got ? c.At(ia) : nullptr;
		const NkShortcutBinding *bb = got ? c.At(ib) : nullptr;
		const NkShortcutBinding *win = c.Lookup(NkKey::NK_Key_S, NK_ShortcutMod_Shift, NK_ShortcutCtx_Edit);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s conflits=%u [%s vs %s] gagne-en-edition=%s",
					 "raccourcis/conflit-reel-shift-s", c.ConflictCount(), ba ? ba->command : "-",
					 bb ? bb->command : "-", win ? win->command : "-");
			gLineCount++;
		}
	}

	// 5) AFFICHAGE : le texte montre a l'utilisateur vient de la table, il ne peut
	//    donc plus mentir — c'etait le defaut du champ `shortcut` de
	//    NkEditorCommand, une chaine recopiee a la main.
	char f1[32] = {}, f2[32] = {}, f3[32] = {};
	t.FormatFor("mesh.bevel_vert", f1, sizeof(f1));
	t.FormatFor("mod.apply", f2, sizeof(f2));
	t.FormatFor("view.cycle_pivot", f3, sizeof(f3));
	if (gLineCount < 512) {
		snprintf(gLines[gLineCount], 256, "%-34s bevel_vert=%s apply=%s pivot=%s", "raccourcis/affichage", f1, f2, f3);
		gLineCount++;
	}

	// 6) RECONFIGURATION : deplacer une commande doit changer ce qui la declenche
	//    ET ce qui est affiche. Les deux viennent de la meme donnee, donc ils ne
	//    peuvent pas diverger — c'est tout l'interet.
	t.Rebind("mod.apply", NkKey::NK_Key_Enter, (uint8)(NK_ShortcutMod_Ctrl | NK_ShortcutMod_Shift),
			 NK_ShortcutCtx_Global);
	const NkShortcutBinding *before = t.Lookup(NkKey::NK_Key_Enter, NK_ShortcutMod_Shift, NK_ShortcutCtx_Global);
	const NkShortcutBinding *after =
		t.Lookup(NkKey::NK_Key_Enter, (uint8)(NK_ShortcutMod_Ctrl | NK_ShortcutMod_Shift), NK_ShortcutCtx_Global);
	char f4[32] = {};
	t.FormatFor("mod.apply", f4, sizeof(f4));
	if (gLineCount < 512) {
		snprintf(gLines[gLineCount], 256, "%-34s ancienne=%s nouvelle=%s affiche=%s", "raccourcis/reconfiguration",
				 before ? before->command : "aucune", after ? after->command : "aucune", f4);
		gLineCount++;
	}
}

// ── ANALYSE STRUCTURELLE ────────────────────────────────────────────────────
// La brique qui sert a la fois la RETOPOLOGIE, la REPARATION et la DONNEE
// D'APPRENTISSAGE. Les cas sont choisis pour qu'une mesure fausse se voie :
//   • le CUBE donne des chiffres connus d'avance (Euler = 2, genre 0, 8 poles) ;
//   • CATMULL-CLARK doit PRESERVER le nombre de sommets irreguliers — c'est une
//     propriete mathematique du schema, et une subdivision naive la casserait ;
//   • la SYMETRIE doit CHUTER quand on casse la forme, sinon « 1,0 partout » ne
//     prouverait rien ;
//   • la JONCTION EN T doit refuser de donner un genre : un genre calcule sur un
//     maillage non manifold serait un entier plausible et faux.
static void AnalysisBattery() {
	NkVector<NkVertex3D> cv, gv;
	NkVector<uint32> ci, gi;
	MakeCube(cv, ci);
	MakeGrid(4, gv, gi);
	auto line = [](const char *nm, const NkMeshStats &a) {
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256,
					 "%-34s S=%u A=%u F=%u euler=%d genre=%d quad=%.2f poles(3/5/6+)=%u/%u/%u reg=%u bord=%u", nm,
					 a.verts, a.edges, a.faces, a.euler, a.genus, (double)a.quadRatio, a.poles.valence3,
					 a.poles.valence5, a.poles.valence6plus, a.poles.regular, a.poles.boundary);
			gLineCount++;
		}
	};

	// 1) CUBE : tous les chiffres sont connus d'avance. Euler = 8-12+6 = 2, donc
	//    genre 0. Huit coins de valence 3 : un cube n'a QUE des poles.
	NkEditMesh cube;
	cube.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
	{
		const NkMeshStats a = NkMeshAnalysis::Analyze(cube);
		line("analyse/cube", a);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s brut=%u soude=%u ferme=%d manifold=%d isoles=%u degen=%u",
					 "analyse/cube-sante", a.rawVerts, a.verts, a.IsClosed() ? 1 : 0, a.IsManifold() ? 1 : 0,
					 a.looseVerts, a.degenerateFaces);
			gLineCount++;
		}
	}

	// 2) LE CAS QUI COMPTE — CATMULL-CLARK PRESERVE LES SOMMETS IRREGULIERS.
	//    Le cube a 8 coins de valence 3. Apres subdivision il en a TOUJOURS 8 :
	//    les points d'arete et de face naissent tous reguliers (valence 4). Une
	//    subdivision qui deplacerait ou multiplierait les poles serait fausse, et
	//    le comptage de sommets seul ne le montrerait pas.
	for (int32 lv = 1; lv <= 2; lv++) {
		NkEditMesh m = cube;
		m.SubdivideCatmullClark(lv);
		char nm[64];
		snprintf(nm, sizeof(nm), "analyse/catmull-n%d-poles-invariants", lv);
		line(nm, NkMeshAnalysis::Analyze(m));
	}

	// 3) GRILLE : maillage OUVERT. Le genre doit valoir -1 (refus) et non un
	//    entier calcule sur une formule qui ne s'applique pas.
	NkEditMesh grid;
	grid.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
	line("analyse/grille-ouverte", NkMeshAnalysis::Analyze(grid));

	// 4) SYMETRIE. Un cube est symetrique sur les trois axes. On DEPLACE ensuite
	//    un seul coin : la symetrie doit chuter sur les axes concernes. Sans ce
	//    second cas, « 1,00 partout » ne prouverait rien du tout.
	{
		const NkMeshStats a = NkMeshAnalysis::Analyze(cube);
		NkEditMesh bent = cube;
		const NkVec3f target = bent.verts[0].pos;
		for (uint32 i = 0; i < bent.VertCount(); ++i)
			if ((bent.verts[i].pos - target).Len() < 1e-6f)
				bent.verts[i].pos = bent.verts[i].pos + NkVec3f{0.35f, 0.f, 0.f};
		const NkMeshStats b = NkMeshAnalysis::Analyze(bent);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s cube x/y/z=%.2f/%.2f/%.2f  coin deplace=%.2f/%.2f/%.2f",
					 "analyse/symetrie", (double)a.symmetry.x, (double)a.symmetry.y, (double)a.symmetry.z,
					 (double)b.symmetry.x, (double)b.symmetry.y, (double)b.symmetry.z);
			gLineCount++;
		}
	}

	// 5) JONCTION EN T : non manifold. Le genre doit etre REFUSE.
	{
		NkVector<NkVertex3D> vt = cv;
		NkVector<uint32> it = ci;
		const NkVec3f a = {0.5f, -0.5f, 0.5f}, b = {0.5f, -0.5f, -0.5f};
		const NkVec3f c = {1.5f, -0.5f, -0.5f}, d = {1.5f, -0.5f, 0.5f};
		const NkVec3f q[4] = {a, b, c, d};
		const uint32 base = (uint32)vt.Size();
		for (int32 k = 0; k < 4; k++) {
			NkVertex3D x{};
			x.pos = q[k];
			x.normal = {0.f, 1.f, 0.f};
			x.tangent = {1.f, 0.f, 0.f};
			x.color = 0xFFFFFFFFu;
			vt.PushBack(x);
		}
		it.PushBack(base);
		it.PushBack(base + 1);
		it.PushBack(base + 2);
		it.PushBack(base);
		it.PushBack(base + 2);
		it.PushBack(base + 3);
		NkEditMesh m;
		m.BuildFromIndexed(vt.Data(), (uint32)vt.Size(), it.Data(), (uint32)it.Size(), true);
		const NkMeshStats an = NkMeshAnalysis::Analyze(m);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s nonmanif=%u bordA=%u genre=%d (doit valoir -1)",
					 "analyse/jonction-T-refus-genre", an.nonManifoldEdges, an.boundaryEdges, an.genus);
			gLineCount++;
		}
	}

	// 6) DENSITE. Un cube a des aretes toutes egales : ecart relatif nul. Une
	//    grille etiree sur un axe doit montrer un ecart non nul — sinon la mesure
	//    ne mesure rien.
	{
		const NkMeshStats a = NkMeshAnalysis::Analyze(cube);
		NkEditMesh stretched = grid;
		for (uint32 i = 0; i < stretched.VertCount(); ++i)
			stretched.verts[i].pos.x *= 3.f;
		const NkMeshStats b = NkMeshAnalysis::Analyze(stretched);
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256,
					 "%-34s cube ecart=%.3f (min %.2f max %.2f) | grille etiree ecart=%.3f (min %.2f max %.2f)",
					 "analyse/densite", (double)a.edgeDeviation, (double)a.edgeMin, (double)a.edgeMax,
					 (double)b.edgeDeviation, (double)b.edgeMin, (double)b.edgeMax);
			gLineCount++;
		}
	}
}

// -- GRAPHE DE NOEUDS (NKGraph, couche 1) ------------------------------------
// Le coeur commun aux materiaux, au VFX, a la modelisation procedurale et au
// blueprint. Les cas sont choisis pour qu'une implantation FAUSSE echoue :
//   * les noeuds sont crees dans l'ordre INVERSE de l'ordre topologique, sinon
//     un tri qui renverrait simplement l'ordre d'insertion passerait aussi ;
//   * la conversion implicite est testee DANS LES DEUX SENS, parce qu'une table
//     symetrique par erreur laisserait passer la perte d'information ;
//   * le cycle est REFUSE a la connexion, et on verifie que le graphe reste
//     triable apres le refus -- un refus qui laisserait le lien en place ne se
//     verrait pas au compte de liens seul.
// Ecriture d'une ligne de rapport. Fonction STATIQUE et non lambda : une lambda
// a ellipse C n'est pas du C++ valide.
// ⚠️ VERIFICATION DU FORMAT PAR LE COMPILATEUR (ajoutee le 2026-08-22).
// Sans cet attribut, un format qui reclame plus de valeurs qu'on ne lui en passe
// ne casse RIEN de visible : il lit de la memoire indeterminee et affiche un
// chiffre PLAUSIBLE. Constate ici meme -- `ops/coupe-par-plan` annoncait
// « nonmanif=18 » sur un cube parfaitement manifold, parce que le format
// demandait sept %u et n'en recevait que six. Le chiffre etait credible, et il
// accusait BisectByPlane a tort.
// L'attribut fait verifier CHAQUE appel a la compilation : un desalignement
// devient un avertissement, plus un faux resultat.
#if defined(__GNUC__) || defined(__clang__)
// ⚠️ ERREUR, PAS AVERTISSEMENT, ET SEULEMENT DANS CE FICHIER. Un avertissement
// se noie dans la sortie d'un build de 25 projets ; or un banc qui affiche un
// chiffre faux est PIRE qu'un banc absent -- on lui fait confiance. Ici, un
// format desaligne doit arreter la compilation. La portee reste locale : aucun
// autre projet du depot n'est affecte.
#pragma GCC diagnostic error "-Wformat"
#define NK_FMT_CHECK(a, b) __attribute__((format(printf, a, b)))
#else
#define NK_FMT_CHECK(a, b)
#endif

static void GraphPut(const char *fmt, ...) NK_FMT_CHECK(1, 2);

// ── FORMATAGE TYPE : `Put` REMPLACE `GraphPut` DANS LES BATTERIES MESUREES ──
// Consigne de Rodolf (2026-08-22) : pas de formatage variadique dans du code qui
// produit une MESURE. `Infof` ne corrige rien -- meme mecanique, meme capacite a
// fabriquer un nombre credible. C'est ce qui a produit ici « nonmanif=18 » sur un
// cube parfaitement manifold : sept `%u` pour six arguments, le septieme lu dans
// la pile.
//
// `NkFormat` capture chaque argument PAR SON TYPE : il n'y a plus de
// reinterpretation possible, donc plus de nombre invente. Un argument absent
// laisse un TROU VISIBLE au lieu d'un entier plausible.
//
// ⚠️ La sortie doit rester IDENTIQUE AU CARACTERE PRES : le harnais compare ses
// lignes a une reference versionnee. Correspondance des specificateurs :
//   %-34s -> {n:<34}   %u/%d -> {n}   %.4f -> {n:.4f}   %.1f -> {n:.1f}
// ⚠️ COMPORTEMENT MESURE SUR ARGUMENT MANQUANT (2026-08-22) : `NkFormat` ne
// laisse PAS un trou -- il LEVE et arrete le banc, sur
// « nkformat: index d'argument hors limites ». C'est plus fort qu'un trou : un
// banc qui meurt ne peut pas mentir, alors qu'un trou peut se lire de travers.
// Mesure faite en injectant reellement un appel a court d'arguments, pas deduite
// du code.
// ⚠️ Effet de bord a connaitre : l'arret intervient EN COURS de course, apres que
// les lignes precedentes ont ete produites. Une sortie tronquee est donc le
// symptome d'un format fautif, pas d'un plantage du moteur.
template <typename... A> static void Put(const char *fmt, const A &...a) {
	if (gLineCount >= 512)
		return;
	const NkString ligne = NkFormat(NkStringView(fmt), a...);
	const char *src = ligne.Data();
	uint32 i = 0;
	for (; src && src[i] && i < 255u; ++i)
		gLines[gLineCount][i] = src[i];
	gLines[gLineCount][i] = 0;
	gLineCount++;
}

static void GraphPut(const char *fmt, ...) {
	if (gLineCount >= 512)
		return;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(gLines[gLineCount], 256, fmt, ap);
	va_end(ap);
	gLineCount++;
}

static void GraphBattery() {
	using namespace nkentseu::graph;
	// 1) TRI TOPOLOGIQUE SUR UN LOSANGE, INSERE A L'ENVERS.
	//    Dependances : A -> B, A -> C, B -> D, C -> D.
	//    On cree D, C, B, A dans CET ordre. L'ordre d'insertion est donc
	//    exactement l'inverse du resultat attendu : si le tri renvoyait
	//    l'ordre de creation, A finirait dernier et le cas echouerait.
	{
		NkNodeGraph g;
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId d = g.AddNode("sortie"), c = g.AddNode("droite");
		NkNodeId b = g.AddNode("gauche"), a = g.AddNode("source");
		const NkNodeId ids[4] = {a, b, c, d};
		const char *nom[4] = {"A", "B", "C", "D"};
		for (int32 i = 0; i < 4; i++) {
			g.AddSocket(ids[i], "in", T, NkSocketDir::NK_SocketDir_Input);
			g.AddSocket(ids[i], "in2", T, NkSocketDir::NK_SocketDir_Input);
			g.AddSocket(ids[i], "out", T, NkSocketDir::NK_SocketDir_Output);
		}
		g.Connect(a, "out", b, "in");
		g.Connect(a, "out", c, "in");
		g.Connect(b, "out", d, "in");
		g.Connect(c, "out", d, "in2");
		NkVector<NkNodeId> order;
		const bool ok = g.TopoSort(order);
		char buf[96];
		int32 w = 0;
		for (uint32 i = 0; i < (uint32)order.Size() && w < 80; ++i) {
			const char *n = "?";
			for (int32 k = 0; k < 4; k++)
				if (ids[k] == order[i])
					n = nom[k];
			w += snprintf(buf + w, sizeof(buf) - (size_t)w, "%s%s", w ? ">" : "", n);
		}
		// Attendu : A en premier, D en dernier. Insertion faite en D,C,B,A.
		GraphPut("%-34s ok=%d ordre=%s (insere D,C,B,A) noeuds=%u liens=%u", "graphe/topo-losange-insere-inverse",
				 ok ? 1 : 0, buf, g.NodeCount(), g.LinkCount());
	}

	// 2) CYCLE REFUSE A LA CONNEXION. A -> B -> C, puis C -> A.
	//    On verifie (a) le code d'erreur, (b) que le lien n'a PAS ete cree,
	//    (c) que le graphe reste triable. Un refus qui poserait quand meme le
	//    lien donnerait le meme code d'erreur mais casserait le tri.
	{
		NkNodeGraph g;
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId a = g.AddNode("a"), b = g.AddNode("b"), c = g.AddNode("c");
		const NkNodeId ids[3] = {a, b, c};
		for (int32 i = 0; i < 3; i++) {
			g.AddSocket(ids[i], "in", T, NkSocketDir::NK_SocketDir_Input);
			g.AddSocket(ids[i], "out", T, NkSocketDir::NK_SocketDir_Output);
		}
		g.Connect(a, "out", b, "in");
		g.Connect(b, "out", c, "in");
		const NkLinkError e = g.Connect(c, "out", a, "in");
		NkVector<NkNodeId> order;
		const bool ok = g.TopoSort(order);
		GraphPut("%-34s refus=%s liens=%u (doit rester 2) triable=%d cycle=%d", "graphe/cycle-refuse",
				 NkLinkErrorName(e), g.LinkCount(), ok ? 1 : 0, g.HasCycle() ? 1 : 0);
	}

	// 3) TYPES. La conversion declaree est DIRIGEE : reel -> vecteur autorise
	//    n'autorise PAS vecteur -> reel. Une table symetrique par erreur
	//    accepterait les deux, et le graphe calculerait faux sans rien dire.
	{
		NkNodeGraph g;
		const NkTypeId R = g.RegisterType("reel");
		const NkTypeId V = g.RegisterType("vecteur");
		const NkTypeId M = g.RegisterType("maillage");
		g.AllowConversion(R, V); // un reel alimente un vecteur, pas l'inverse
		NkNodeId s = g.AddNode("source"), p = g.AddNode("puits");
		g.AddSocket(s, "reel", R, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(s, "vect", V, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(p, "reel", R, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(p, "vect", V, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(p, "mail", M, NkSocketDir::NK_SocketDir_Input);
		const NkLinkError e1 = g.Connect(s, "reel", p, "vect"); // conversion permise
		const NkLinkError e2 = g.Connect(s, "vect", p, "reel"); // sens interdit
		const NkLinkError e3 = g.Connect(s, "reel", p, "mail"); // aucun rapport
		GraphPut("%-34s reel>vect=%s | vect>reel=%s | reel>maillage=%s", "graphe/conversion-dirigee",
				 NkLinkErrorName(e1), NkLinkErrorName(e2), NkLinkErrorName(e3));
	}

	// 4) UNE ENTREE, UNE SOURCE. Brancher une seconde source REMPLACE la
	//    premiere (Blender, Unreal). Le compte de liens doit rester a 1 ET la
	//    source doit etre la NOUVELLE -- un remplacement qui garderait
	//    l'ancienne donnerait le meme compte.
	{
		NkNodeGraph g;
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId x = g.AddNode("x"), y = g.AddNode("y"), z = g.AddNode("z");
		g.AddSocket(x, "out", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(y, "out", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(z, "in", T, NkSocketDir::NK_SocketDir_Input);
		g.Connect(x, "out", z, "in");
		g.Connect(y, "out", z, "in");
		const NkLink *in = g.IncomingOf(z, 0);
		GraphPut("%-34s liens=%u (doit valoir 1) source=%s", "graphe/entree-source-unique", g.LinkCount(),
				 in ? (in->fromNode == y ? "y-la-nouvelle" : "x-l-ancienne-BUG") : "aucune-BUG");
	}

	// 5) SUPPRESSION. Le noeud du MILIEU d'une chaine emporte SES DEUX liens.
	//    Supprimer une extremite n'en emporterait qu'un : le milieu est le seul
	//    cas ou une implantation qui oublierait un sens se verrait.
	{
		NkNodeGraph g;
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId a = g.AddNode("a"), b = g.AddNode("b"), c = g.AddNode("c");
		const NkNodeId ids[3] = {a, b, c};
		for (int32 i = 0; i < 3; i++) {
			g.AddSocket(ids[i], "in", T, NkSocketDir::NK_SocketDir_Input);
			g.AddSocket(ids[i], "out", T, NkSocketDir::NK_SocketDir_Output);
		}
		g.Connect(a, "out", b, "in");
		g.Connect(b, "out", c, "in");
		const uint32 before = g.LinkCount();
		g.RemoveNode(b);
		GraphPut("%-34s avant=%u apres=%u (doit valoir 0) noeuds=%u b-retrouve=%d", "graphe/suppression-milieu", before,
				 g.LinkCount(), g.NodeCount(), g.Find(b) ? 1 : 0);
	}

	// 6) SENS ET SOCKETS. « ce socket n'existe pas » et « vous branchez une
	//    entree sur une entree » ne se corrigent pas de la meme facon : le coeur
	//    doit les DISTINGUER, sinon l'interface ne peut rien expliquer.
	{
		NkNodeGraph g;
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId a = g.AddNode("a"), b = g.AddNode("b");
		g.AddSocket(a, "in", T, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(a, "out", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(b, "in", T, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(b, "out", T, NkSocketDir::NK_SocketDir_Output);
		const NkLinkError e1 = g.Connect(a, "in", b, "in");	   // sortie<-entree
		const NkLinkError e2 = g.Connect(a, "out", b, "out");  // entree<-sortie
		const NkLinkError e3 = g.Connect(a, "out", b, "truc"); // n'existe pas
		const NkLinkError e4 = g.Connect(a, "out", a, "in");   // soi-meme
		GraphPut("%-34s entree-src=%s sortie-dst=%s inconnu=%s boucle-soi=%s", "graphe/sens-et-sockets",
				 NkLinkErrorName(e1), NkLinkErrorName(e2), NkLinkErrorName(e3), NkLinkErrorName(e4));
	}

	// 7) IDENTIFIANTS STABLES. Apres suppression, un nouveau noeud ne doit PAS
	//    reprendre l'identifiant libere : une sauvegarde ou une courbe
	//    d'animation qui designerait l'ancien pointerait silencieusement sur le
	//    nouveau. Meme regle que pour les modificateurs.
	{
		NkNodeGraph g;
		NkNodeId a = g.AddNode("a"), b = g.AddNode("b");
		g.RemoveNode(a);
		NkNodeId c = g.AddNode("c");
		GraphPut("%-34s a=%u b=%u c=%u (c doit differer de a) recycle=%d", "graphe/identifiants-stables", a, b, c,
				 (c == a) ? 1 : 0);
	}
}

// -- GRAPHE : SERIALISATION ET ANNULER/REFAIRE -------------------------------
// Deux mecanismes dont TOUS les consommateurs dependent (materiaux, VFX,
// blueprint, modelisation). Les cas visent les deux pieges connus :
//   * un aller-retour qui « marche » mais REATTRIBUE les identifiants liberes ;
//   * une annulation qui ressuscite le noeud mais PAS ses liens.
// Les deux produisent un resultat plausible et faux.
static void GraphIOBattery() {
	using namespace nkentseu::graph;

	// Graphe de reference, construit avec tout ce qui peut se perdre en route :
	// des types, une conversion dirigee, des libelles a espaces et accents, et
	// UN TROU dans les identifiants (un noeud supprime).
	auto build = [](NkNodeGraph &g) {
		const NkTypeId R = g.RegisterType("reel");
		const NkTypeId V = g.RegisterType("vecteur");
		g.AllowConversion(R, V);
		NkNodeId a = g.AddNode("bruit.perlin", "Bruit de Perlin");
		NkNodeId jete = g.AddNode("temporaire", "a jeter");
		NkNodeId b = g.AddNode("deplacer", "Deplacement de surface");
		g.AddSocket(a, "sortie", R, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(jete, "sortie", R, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(b, "quantite", V, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(b, "resultat", V, NkSocketDir::NK_SocketDir_Output);
		g.Connect(a, "sortie", b, "quantite"); // passe par la conversion
		g.RemoveNode(jete);					   // <- le trou dans les identifiants
		return jete;
	};

	// 1) ALLER-RETOUR. On serialise, on relit dans un graphe NEUF, on reserialise :
	//    les deux textes doivent etre identiques caractere pour caractere. Comparer
	//    des comptes ne prouverait rien -- des libelles ou des conversions perdus
	//    laisseraient les comptes intacts.
	{
		NkNodeGraph g;
		build(g);
		NkString t1;
		g.Serialize(t1);
		NkNodeGraph relu;
		const bool ok = relu.Deserialize(t1.CStr());
		NkString t2;
		relu.Serialize(t2);
		bool identique = (t1.Size() == t2.Size());
		if (identique)
			for (uint32 i = 0; i < (uint32)t1.Size(); ++i)
				if (t1.CStr()[i] != t2.CStr()[i]) {
					identique = false;
					break;
				}
		GraphPut("%-34s lu=%d identique=%d octets=%u noeuds=%u liens=%u", "graphe/io-aller-retour", ok ? 1 : 0,
				 identique ? 1 : 0, (uint32)t1.Size(), relu.NodeCount(), relu.LinkCount());
	}

	// 2) LE PIEGE. Apres rechargement, un nouveau noeud ne doit PAS recuperer
	//    l'identifiant du noeud supprime. Sans la ligne `compteurs` du fichier,
	//    un aller-retour par ailleurs correct recyclerait cet identifiant, et une
	//    reference sauvegardee ailleurs pointerait en silence sur autre chose.
	{
		NkNodeGraph g;
		const NkNodeId jete = build(g);
		NkString t;
		g.Serialize(t);
		NkNodeGraph relu;
		relu.Deserialize(t.CStr());
		const NkNodeId neuf = relu.AddNode("apres.rechargement");
		GraphPut("%-34s supprime=%u nouveau-apres-relecture=%u recycle=%d", "graphe/io-identifiants-non-recycles", jete,
				 neuf, (neuf == jete) ? 1 : 0);
	}

	// 3) LA SEMANTIQUE SURVIT, pas seulement les donnees. Le graphe recharge doit
	//    encore ACCEPTER ce que la conversion permet et REFUSER le reste : c'est
	//    ce qui prouve que les lignes `conv` et les types ont ete relus, et pas
	//    seulement reecrits a l'identique.
	{
		NkNodeGraph g;
		build(g);
		NkString t;
		g.Serialize(t);
		NkNodeGraph relu;
		relu.Deserialize(t.CStr());
		const NkTypeId R = relu.FindType("reel");
		const NkTypeId V = relu.FindType("vecteur");
		const NkTypeId M = relu.RegisterType("maillage");
		NkNodeId src = relu.AddNode("src"), dst = relu.AddNode("dst");
		relu.AddSocket(src, "r", R, NkSocketDir::NK_SocketDir_Output);
		relu.AddSocket(dst, "v", V, NkSocketDir::NK_SocketDir_Input);
		relu.AddSocket(dst, "m", M, NkSocketDir::NK_SocketDir_Input);
		const NkLinkError e1 = relu.Connect(src, "r", dst, "v"); // conversion relue
		const NkLinkError e2 = relu.Connect(src, "r", dst, "m"); // sans rapport
		GraphPut("%-34s types-retrouves=%d/%d reel>vect=%s reel>maillage=%s", "graphe/io-semantique-survit", R ? 1 : 0,
				 V ? 1 : 0, NkLinkErrorName(e1), NkLinkErrorName(e2));
	}

	// 4) ANNULATION D'UNE SUPPRESSION AU MILIEU. Le noeud du milieu emporte DEUX
	//    liens. Apres annulation, le noeud doit revenir ET les deux liens aussi,
	//    AVEC LEURS IDENTIFIANTS D'ORIGINE. Une annulation qui ne ressusciterait
	//    que le noeud laisserait un graphe coupe en deux, d'apparence saine.
	{
		NkNodeGraph g;
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId a = g.AddNode("a"), b = g.AddNode("b"), c = g.AddNode("c");
		const NkNodeId ids[3] = {a, b, c};
		for (int32 i = 0; i < 3; i++) {
			g.AddSocket(ids[i], "in", T, NkSocketDir::NK_SocketDir_Input);
			g.AddSocket(ids[i], "out", T, NkSocketDir::NK_SocketDir_Output);
		}
		NkLinkId l1 = 0, l2 = 0;
		g.Connect(a, "out", b, "in", &l1);
		g.Connect(b, "out", c, "in", &l2);

		NkGraphHistory h;
		h.Reset(g);
		g.RemoveNode(b);
		h.Commit(g);
		const uint32 apresSuppr = g.LinkCount();
		const bool undo = h.Undo(g);
		// On PRELEVE l'etat ici, avant le refaire : mesurer apres donnerait l'etat
		// d'apres, et la ligne annoncerait autre chose que ce qu'elle mesure.
		const uint32 noeudsApresAnnule = g.NodeCount();
		const uint32 liensApresAnnule = g.LinkCount();
		const NkLink *r0 = g.LinkAt(0);
		const NkLink *r1 = g.LinkAt(1);
		const bool memesIds = r0 && r1 && ((r0->id == l1 && r1->id == l2) || (r0->id == l2 && r1->id == l1));
		const bool bRevenu = g.Find(b) != nullptr;
		const bool redo = h.Redo(g);
		GraphPut("%-34s apres-suppr=%u | annule=%d b-revenu=%d noeuds=%u liens=%u memes-ids=%d | refait liens=%u",
				 "graphe/undo-restaure-les-liens", apresSuppr, undo ? 1 : 0, bRevenu ? 1 : 0, noeudsApresAnnule,
				 liensApresAnnule, memesIds ? 1 : 0, redo ? g.LinkCount() : 999u);
	}

	// 5) LA BRANCHE REFAISABLE EST ABANDONNEE quand on modifie apres avoir
	//    annule -- comportement de tous les editeurs. On verifie aussi qu'une
	//    remontee complete redonne EXACTEMENT l'etat initial, texte compris :
	//    comparer des comptes laisserait passer une derive de position ou de
	//    libelle.
	{
		NkNodeGraph g;
		NkGraphHistory h;
		g.AddNode("depart");
		h.Reset(g);
		NkString avant;
		g.Serialize(avant);
		g.AddNode("un");
		h.Commit(g);
		g.AddNode("deux");
		h.Commit(g);
		const uint32 profAvant = h.UndoDepth();
		h.Undo(g);
		h.Undo(g);
		NkString apres;
		g.Serialize(apres);
		bool retourExact = (avant.Size() == apres.Size());
		if (retourExact)
			for (uint32 i = 0; i < (uint32)avant.Size(); ++i)
				if (avant.CStr()[i] != apres.CStr()[i]) {
					retourExact = false;
					break;
				}
		const uint32 refaisable = h.RedoDepth();
		g.AddNode("nouvelle-branche"); // abandonne la branche refaisable
		h.Commit(g);
		GraphPut("%-34s prof=%u retour-exact=%d refaisable-avant=%u apres-nouvelle-branche=%u",
				 "graphe/undo-branche-abandonnee", profAvant, retourExact ? 1 : 0, refaisable, h.RedoDepth());
	}
}

// -- GRAPHE : SOUS-GRAPHES ET PLAN APLATI ------------------------------------
// Un sous-graphe n'est pas « un graphe range dans un noeud » : c'est une brique
// NOMMEE, definie une fois et INSTANCIEE plusieurs fois -- corriger le groupe
// une fois doit corriger les cinq instances. Les cas visent ce qui distingue une
// vraie implantation d'une approximation :
//   * apres aplatissement, les noeuds d'instance et de frontiere ont DISPARU, et
//     les entrees pointent sur les etapes REELLES, a travers les frontieres ;
//   * deux instances du meme groupe donnent DEUX calculs, pas un partage ;
//   * une entree libre vaut NK_EVAL_NO_SOURCE et surtout PAS 0 -- 0 est un index
//     d'etape valide, et cette confusion produit un resultat plausible.
static void GraphDocBattery() {
	using namespace nkentseu::graph;

	// Construit le groupe « double » : entree -> A -> B -> sortie.
	auto buildGroup = [](NkNodeGraph &g) {
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId gin = g.AddNode(NK_NODE_GROUP_IN, "entree");
		NkNodeId a = g.AddNode("calc.a", "A");
		NkNodeId b = g.AddNode("calc.b", "B");
		NkNodeId gout = g.AddNode(NK_NODE_GROUP_OUT, "sortie");
		g.AddSocket(gin, "e", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(a, "in", T, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(a, "out", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(b, "in", T, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(b, "out", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(gout, "s", T, NkSocketDir::NK_SocketDir_Input);
		g.Connect(gin, "e", a, "in");
		g.Connect(a, "out", b, "in");
		g.Connect(b, "out", gout, "s");
	};

	// Rend « src>A>B>dst » a partir du plan : ce sont les LIBELLES des etapes,
	// donc ce qui subsiste reellement apres aplatissement.
	auto trace = [](const NkGraphDocument &doc, const NkEvalPlan &plan, char *buf, uint32 cap) {
		uint32 w = 0;
		buf[0] = 0;
		for (uint32 i = 0; i < plan.Size() && w + 1 < cap; ++i) {
			const NkEvalStep &st = plan.steps[i];
			const NkNode *n = doc.GraphAt(st.graph).Find(st.node);
			const int32 k = snprintf(buf + w, (size_t)(cap - w), "%s%s", w ? ">" : "", n ? n->label.CStr() : "?");
			if (k <= 0)
				break;
			w += (uint32)k;
		}
	};

	// 1) L'APLATISSEMENT ELIMINE LA FRONTIERE. Le plan doit contenir src, A, B,
	//    dst -- ni le noeud d'instance, ni les deux noeuds de frontiere. Et
	//    surtout : l'entree de `dst` doit pointer sur l'etape de B, qui se trouve
	//    de l'autre cote d'une frontiere. Compter les etapes ne suffirait pas ;
	//    c'est ce raccordement qui prouve l'aplatissement.
	{
		NkGraphDocument doc;
		const uint32 gi = doc.AddGraph("double");
		buildGroup(doc.GraphAt(gi));
		const uint32 ri = doc.AddGraph("racine");
		doc.SetRoot(ri);
		NkNodeGraph &r = doc.GraphAt(ri);
		const NkTypeId T = r.RegisterType("flux");
		NkNodeId src = r.AddNode("source", "src");
		NkNodeId inst = r.AddNode(NK_NODE_INSTANCE, "inst");
		NkNodeId dst = r.AddNode("puits", "dst");
		r.Find(inst)->subgraph = NkString("double");
		r.AddSocket(src, "out", T, NkSocketDir::NK_SocketDir_Output);
		r.AddSocket(inst, "e", T, NkSocketDir::NK_SocketDir_Input);
		r.AddSocket(inst, "s", T, NkSocketDir::NK_SocketDir_Output);
		r.AddSocket(dst, "in", T, NkSocketDir::NK_SocketDir_Input);
		r.Connect(src, "out", inst, "e");
		r.Connect(inst, "s", dst, "in");

		NkEvalPlan plan;
		const NkPlanError e = doc.BuildPlan(plan);
		char t[128];
		trace(doc, plan, t, sizeof(t));
		// L'etape de `dst` est la derniere ; sa source doit etre l'etape de B.
		const char *srcDeDst = "?";
		if (plan.Size() > 0) {
			const NkEvalStep &last = plan.steps[plan.Size() - 1];
			if (last.inputs.Size() > 0 && last.inputs[0].srcStep != NK_EVAL_NO_SOURCE &&
				last.inputs[0].srcStep < plan.Size()) {
				const NkEvalStep &p = plan.steps[last.inputs[0].srcStep];
				const NkNode *n = doc.GraphAt(p.graph).Find(p.node);
				if (n)
					srcDeDst = n->label.CStr();
			}
		}
		GraphPut("%-34s %s etapes=%u [%s] dst<-%s (doit etre B)", "graphe/aplati-frontiere-disparait",
				 NkPlanErrorName(e), plan.Size(), t, srcDeDst);
	}

	// 2) LE CAS QUI TRANCHE -- DEUX INSTANCES DU MEME GROUPE.
	//    Une implantation qui memoriserait le resultat par GRAPHE n'emettrait le
	//    groupe qu'UNE fois, et les deux branches liraient la meme valeur. Il faut
	//    donc voir A et B DEUX fois, et les deux puits doivent pointer sur des
	//    etapes DIFFERENTES.
	{
		NkGraphDocument doc;
		const uint32 gi = doc.AddGraph("double");
		buildGroup(doc.GraphAt(gi));
		const uint32 ri = doc.AddGraph("racine");
		doc.SetRoot(ri);
		NkNodeGraph &r = doc.GraphAt(ri);
		const NkTypeId T = r.RegisterType("flux");
		NkNodeId d1 = 0, d2 = 0;
		for (int32 k = 0; k < 2; k++) {
			char sn[16], in[16], dn[16];
			snprintf(sn, sizeof(sn), "src%d", k + 1);
			snprintf(in, sizeof(in), "i%d", k + 1);
			snprintf(dn, sizeof(dn), "dst%d", k + 1);
			NkNodeId src = r.AddNode("source", sn);
			NkNodeId inst = r.AddNode(NK_NODE_INSTANCE, in);
			NkNodeId dst = r.AddNode("puits", dn);
			r.Find(inst)->subgraph = NkString("double");
			r.AddSocket(src, "out", T, NkSocketDir::NK_SocketDir_Output);
			r.AddSocket(inst, "e", T, NkSocketDir::NK_SocketDir_Input);
			r.AddSocket(inst, "s", T, NkSocketDir::NK_SocketDir_Output);
			r.AddSocket(dst, "in", T, NkSocketDir::NK_SocketDir_Input);
			r.Connect(src, "out", inst, "e");
			r.Connect(inst, "s", dst, "in");
			(k == 0 ? d1 : d2) = dst;
		}
		NkEvalPlan plan;
		const NkPlanError e = doc.BuildPlan(plan);
		uint32 nbA = 0, s1 = NK_EVAL_NO_SOURCE, s2 = NK_EVAL_NO_SOURCE;
		for (uint32 i = 0; i < plan.Size(); ++i) {
			const NkNode *n = doc.GraphAt(plan.steps[i].graph).Find(plan.steps[i].node);
			if (!n)
				continue;
			if (strcmp(n->label.CStr(), "A") == 0)
				nbA++;
			if (n->id == d1 && plan.steps[i].inputs.Size())
				s1 = plan.steps[i].inputs[0].srcStep;
			if (n->id == d2 && plan.steps[i].inputs.Size())
				s2 = plan.steps[i].inputs[0].srcStep;
		}
		GraphPut("%-34s %s etapes=%u A-emis=%u (doit valoir 2) dst1<-%u dst2<-%u distincts=%d",
				 "graphe/aplati-deux-instances", NkPlanErrorName(e), plan.Size(), nbA, s1, s2,
				 (s1 != s2 && s1 != NK_EVAL_NO_SOURCE) ? 1 : 0);
	}

	// 3) RECURSION REFUSEE, directe ET indirecte. L'indirecte est le vrai cas :
	//    une garde qui ne comparerait qu'au graphe courant laisserait passer
	//    G -> H -> G et ferait deborder la pile.
	{
		NkGraphDocument dd;
		const uint32 g = dd.AddGraph("G");
		dd.SetRoot(g);
		{
			NkNodeGraph &x = dd.GraphAt(g);
			NkNodeId i = x.AddNode(NK_NODE_INSTANCE, "moi-meme");
			x.Find(i)->subgraph = NkString("G");
		}
		NkEvalPlan p1;
		const NkPlanError e1 = dd.BuildPlan(p1);

		NkGraphDocument di;
		const uint32 a = di.AddGraph("G"), b = di.AddGraph("H");
		di.SetRoot(a);
		{
			NkNodeId i = di.GraphAt(a).AddNode(NK_NODE_INSTANCE, "vers-H");
			di.GraphAt(a).Find(i)->subgraph = NkString("H");
			NkNodeId j = di.GraphAt(b).AddNode(NK_NODE_INSTANCE, "retour-G");
			di.GraphAt(b).Find(j)->subgraph = NkString("G");
		}
		NkEvalPlan p2;
		const NkPlanError e2 = di.BuildPlan(p2);

		NkGraphDocument du;
		const uint32 u = du.AddGraph("racine");
		du.SetRoot(u);
		{
			NkNodeId i = du.GraphAt(u).AddNode(NK_NODE_INSTANCE, "fantome");
			du.GraphAt(u).Find(i)->subgraph = NkString("nexiste.pas");
		}
		NkEvalPlan p3;
		const NkPlanError e3 = du.BuildPlan(p3);

		GraphPut("%-34s directe=%s indirecte=%s inconnu=%s", "graphe/aplati-recursion-refusee", NkPlanErrorName(e1),
				 NkPlanErrorName(e2), NkPlanErrorName(e3));
	}

	// 4) LA SENTINELLE. Une entree LIBRE doit valoir NK_EVAL_NO_SOURCE et non 0 :
	//    0 est l'index de la PREMIERE etape, donc une sentinelle a zero ferait
	//    lire sa sortie a chaque entree non branchee -- resultat plausible, faux,
	//    et invisible au comptage.
	{
		NkGraphDocument doc;
		const uint32 ri = doc.AddGraph("racine");
		doc.SetRoot(ri);
		NkNodeGraph &r = doc.GraphAt(ri);
		const NkTypeId T = r.RegisterType("flux");
		NkNodeId premier = r.AddNode("premier", "P");
		NkNodeId libre = r.AddNode("libre", "L");
		r.AddSocket(premier, "out", T, NkSocketDir::NK_SocketDir_Output);
		r.AddSocket(libre, "in", T, NkSocketDir::NK_SocketDir_Input);
		// AUCUNE connexion : l'entree de L reste libre.
		NkEvalPlan plan;
		const NkPlanError e = doc.BuildPlan(plan);
		uint32 srcLibre = 12345u;
		for (uint32 i = 0; i < plan.Size(); ++i)
			if (plan.steps[i].node == libre && plan.steps[i].inputs.Size())
				srcLibre = plan.steps[i].inputs[0].srcStep;
		GraphPut("%-34s %s etapes=%u entree-libre=%s (0 serait un BUG)", "graphe/aplati-entree-libre",
				 NkPlanErrorName(e), plan.Size(),
				 srcLibre == NK_EVAL_NO_SOURCE ? "sans-source" : (srcLibre == 0 ? "ETAPE-0-BUG" : "autre-BUG"));
	}

	// 5) ALLER-RETOUR DU DOCUMENT. Le champ `subgraph` est ce qui se perd le plus
	//    facilement : un document relu sans lui donnerait des instances vides,
	//    donc un plan reduit au graphe racine. On compare les TEXTES, puis on
	//    verifie que le plan RECONSTRUIT est identique -- une donnee peut survivre
	//    a l'ecriture et ne plus rien piloter.
	{
		NkGraphDocument doc;
		const uint32 gi = doc.AddGraph("double");
		buildGroup(doc.GraphAt(gi));
		const uint32 ri = doc.AddGraph("racine");
		doc.SetRoot(ri);
		NkNodeGraph &r = doc.GraphAt(ri);
		const NkTypeId T = r.RegisterType("flux");
		NkNodeId src = r.AddNode("source", "src");
		NkNodeId inst = r.AddNode(NK_NODE_INSTANCE, "inst");
		NkNodeId dst = r.AddNode("puits", "dst");
		r.Find(inst)->subgraph = NkString("double");
		r.AddSocket(src, "out", T, NkSocketDir::NK_SocketDir_Output);
		r.AddSocket(inst, "e", T, NkSocketDir::NK_SocketDir_Input);
		r.AddSocket(inst, "s", T, NkSocketDir::NK_SocketDir_Output);
		r.AddSocket(dst, "in", T, NkSocketDir::NK_SocketDir_Input);
		r.Connect(src, "out", inst, "e");
		r.Connect(inst, "s", dst, "in");

		NkString t1;
		doc.Serialize(t1);
		NkGraphDocument relu;
		const bool lu = relu.Deserialize(t1.CStr());
		NkString t2;
		relu.Serialize(t2);
		bool identique = (t1.Size() == t2.Size());
		if (identique)
			for (uint32 i = 0; i < (uint32)t1.Size(); ++i)
				if (t1.CStr()[i] != t2.CStr()[i]) {
					identique = false;
					break;
				}
		NkEvalPlan pa, pb;
		doc.BuildPlan(pa);
		const NkPlanError eb = relu.BuildPlan(pb);
		char ta[128], tb[128];
		trace(doc, pa, ta, sizeof(ta));
		trace(relu, pb, tb, sizeof(tb));
		bool memeTrace = true;
		for (uint32 i = 0; ta[i] || tb[i]; ++i)
			if (ta[i] != tb[i]) {
				memeTrace = false;
				break;
			}
		GraphPut("%-34s lu=%d texte-identique=%d graphes=%u plan=%s [%s] meme-plan=%d", "graphe/doc-aller-retour",
				 lu ? 1 : 0, identique ? 1 : 0, relu.GraphCount(), NkPlanErrorName(eb), tb, memeTrace ? 1 : 0);
	}
}

// -- GRAPHE : INTERFACE D'UN GROUPE INSTANCIE --------------------------------
// Le defaut se produit des qu'un groupe est MODIFIE APRES avoir ete instancie.
// Sans controle, une entree se retrouve silencieusement debranchee et le calcul
// continue avec une valeur manquante.
//
// LE CAS QUI TRANCHE est le troisieme : les deux graphes attribuent le MEME
// NUMERO a des types de NOMS DIFFERENTS. Chaque graphe tient son propre
// registre, donc un controle par identifiant les croirait d'accord. Seul un
// controle par NOM refuse. C'est pour cela qu'un registre partage n'aurait pas
// suffi : il aurait rendu la comparaison moins couteuse, sans rien refuser.
static void GraphIfaceBattery() {
	using namespace nkentseu::graph;

	// Groupe « G » : interface = entree « e » (flux) -> sortie « s » (flux).
	auto buildG = [](NkNodeGraph &g) {
		const NkTypeId T = g.RegisterType("flux");
		NkNodeId gin = g.AddNode(NK_NODE_GROUP_IN, "entree");
		NkNodeId mid = g.AddNode("calc", "M");
		NkNodeId gout = g.AddNode(NK_NODE_GROUP_OUT, "sortie");
		g.AddSocket(gin, "e", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(mid, "in", T, NkSocketDir::NK_SocketDir_Input);
		g.AddSocket(mid, "out", T, NkSocketDir::NK_SocketDir_Output);
		g.AddSocket(gout, "s", T, NkSocketDir::NK_SocketDir_Input);
		g.Connect(gin, "e", mid, "in");
		g.Connect(mid, "out", gout, "s");
	};

	// Fabrique un document dont la racine instancie G, avec l'interface DEMANDEE
	// sur le noeud d'instance. `premierType` est enregistre EN PREMIER dans la
	// racine : il recoit donc l'identifiant 1, comme « flux » dans le groupe.
	auto essai = [&](const char *premierType, const char *nomEntree, const char *typeEntree, bool socketEnTrop,
					 NkString &detailOut) {
		NkGraphDocument doc;
		buildG(doc.GraphAt(doc.AddGraph("G")));
		const uint32 ri = doc.AddGraph("racine");
		doc.SetRoot(ri);
		NkNodeGraph &r = doc.GraphAt(ri);
		const NkTypeId premier = r.RegisterType(premierType);
		const NkTypeId tEntree = r.RegisterType(typeEntree);
		const NkTypeId tFlux = r.RegisterType("flux");
		(void)premier;
		NkNodeId inst = r.AddNode(NK_NODE_INSTANCE, "inst");
		r.Find(inst)->subgraph = NkString("G");
		r.AddSocket(inst, nomEntree, tEntree, NkSocketDir::NK_SocketDir_Input);
		r.AddSocket(inst, "s", tFlux, NkSocketDir::NK_SocketDir_Output);
		if (socketEnTrop)
			r.AddSocket(inst, "oublie", tFlux, NkSocketDir::NK_SocketDir_Input);
		NkEvalPlan plan;
		const NkPlanError e = doc.BuildPlan(plan);
		detailOut = plan.errorDetail;
		return e;
	};

	NkString d1, d2, d3, d4;
	// 1) conforme : meme nom, meme type. Sans ce cas, un controle qui refuserait
	//    TOUT passerait les trois autres et ne prouverait rien.
	const NkPlanError e1 = essai("flux", "e", "flux", false, d1);
	// 2) nom absent : le groupe attend « e », l'instance offre « entree ».
	const NkPlanError e2 = essai("flux", "entree", "flux", false, d2);
	// 3) LE CAS QUI TRANCHE : « maillage » est enregistre EN PREMIER dans la
	//    racine, il porte donc l'identifiant 1 -- exactement celui de « flux »
	//    dans le groupe. Les numeros coincident, les noms non.
	const NkPlanError e3 = essai("maillage", "e", "maillage", false, d3);
	// 4) socket EN TROP : un fil branche sur rien.
	const NkPlanError e4 = essai("flux", "e", "flux", true, d4);

	GraphPut("%-34s conforme=%s | nom-absent=%s | MEME-ID-AUTRE-NOM=%s | en-trop=%s", "graphe/interface-groupe",
			 NkPlanErrorName(e1), NkPlanErrorName(e2), NkPlanErrorName(e3), NkPlanErrorName(e4));
	// Le message doit NOMMER le socket fautif : un code d'erreur seul obligerait
	// a chercher dans un document qui peut compter des dizaines de groupes.
	GraphPut("%-34s [%s] [%s] [%s]", "graphe/interface-messages", d2.CStr(), d3.CStr(), d4.CStr());
}

// -- DECIMATION QEM ----------------------------------------------------------
// Premiere passe de RETOPOLOGIE : alleger EN GARDANT LA FORME. La decimation par
// clustering deja presente dans NKGen moyenne les sommets par cellule de grille,
// donc elle arrondit les aretes vives ; QEM mesure de combien la surface
// s'ecarterait des plans d'origine et retire d'abord ce qui ne porte pas la
// forme.
//
// Les cas sont batis pour qu'une implantation FAUSSE echoue :
//   * sur une surface PLANE, l'erreur QEM d'une contraction interieure est
//     exactement nulle -- l'erreur de forme doit donc rester ~0 meme apres une
//     decimation massive. Une implantation approximative deformerait ;
//   * le drapeau de BORD est teste dans les DEUX positions sur le meme maillage :
//     sans lui la boite englobante doit RETRECIR. Un seul essai ne prouverait
//     rien, puisqu'une bbox intacte peut simplement signifier qu'on n'a rien
//     decime ;
//   * les compteurs de REFUS doivent etre NON NULS : un garde-fou qui ne se
//     declenche jamais ne prouve rien, il decore.
static void DecimateBattery() {
	NkVector<NkVertex3D> gv, cv;
	NkVector<uint32> gi, ci;
	MakeGrid(8, gv, gi);
	MakeCube(cv, ci);

	auto bboxOf = [](const NkEditMesh &m, float32 &dx, float32 &dz) {
		const NkMeshStats a = NkMeshAnalysis::Analyze(m);
		dx = a.bboxMax.x - a.bboxMin.x;
		dz = a.bboxMax.z - a.bboxMin.z;
	};

	// 1) SURFACE PLANE. Toutes les contractions interieures coutent exactement
	//    zero, donc on peut alleger tres fort SANS deformer. C'est la propriete
	//    qui distingue QEM d'une decimation qui se contente de compter.
	{
		NkEditMesh ref;
		ref.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		NkEditMesh m = ref;
		NkDecimateParams p;
		p.targetRatio = 0.15f;
		NkDecimateStats st;
		const bool ok = NkMeshDecimate::DecimateQEM(m, p, &st);
		float32 mean = 0.f, max = 0.f;
		NkMeshDecimate::ShapeError(m, ref, mean, max);
		float32 dx = 0.f, dz = 0.f;
		bboxOf(m, dx, dz);
		GraphPut("%-34s ok=%d tris %u->%u contract=%u | erreur moy=%.5f max=%.5f | bbox %.2fx%.2f",
				 "decim/plan-erreur-nulle", ok ? 1 : 0, st.trisBefore, st.trisAfter, st.collapses, (double)mean,
				 (double)max, (double)dx, (double)dz);
	}

	// 2) LE DRAPEAU DE BORD, DANS LES DEUX POSITIONS, sur le meme maillage et la
	//    meme cible.
	//
	//    PREMIERE VERSION DE CE CAS : une grille PLATE. Elle ne prouvait RIEN --
	//    sur un plan, deplacer un sommet DANS le plan coute zero, avec ou sans
	//    contrainte de bord ; les deux essais donnaient la meme boite englobante.
	//    Il faut une surface COURBE a bord plat : la ou l'interieur bombe, un bord
	//    non retenu se fait aspirer vers le haut et vers le centre.
	{
		NkEditMesh dome;
		dome.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		for (uint32 i = 0; i < dome.VertCount(); ++i) {
			const float32 x = dome.verts[i].pos.x, z = dome.verts[i].pos.z;
			// cos s'annule en +/-0,5 : le BORD reste plat a y=0, l'interieur bombe.
			dome.verts[i].pos.y = 0.35f * cosf(3.14159265f * x) * cosf(3.14159265f * z);
		}
		dome.RecomputeNormals();
		float32 dx0 = 0.f, dy0 = 0.f;
		{
			const NkMeshStats a = NkMeshAnalysis::Analyze(dome);
			dx0 = a.bboxMax.x - a.bboxMin.x;
			dy0 = a.bboxMax.y - a.bboxMin.y;
		}

		NkEditMesh avec = dome, sans = dome;
		NkDecimateParams pa;
		pa.targetRatio = 0.12f;
		pa.preserveBoundary = true;
		NkDecimateParams ps = pa;
		ps.preserveBoundary = false;
		NkDecimateStats sa, ss;
		NkMeshDecimate::DecimateQEM(avec, pa, &sa);
		NkMeshDecimate::DecimateQEM(sans, ps, &ss);
		const NkMeshStats ra = NkMeshAnalysis::Analyze(avec);
		const NkMeshStats rs = NkMeshAnalysis::Analyze(sans);
		const float32 dxa = ra.bboxMax.x - ra.bboxMin.x, dxs = rs.bboxMax.x - rs.bboxMin.x;
		GraphPut("%-34s depart larg=%.3f | avec-bord larg=%.3f bords=%u | sans-bord larg=%.3f bords=%u | perte=%.3f",
				 "decim/bord-retenu-ou-non", (double)dx0, (double)dxa, ra.boundaryEdges, (double)dxs, rs.boundaryEdges,
				 (double)(dxa - dxs));
		(void)dy0;
	}

	// 3) MAILLAGE FERME. Un cube subdivise deux fois est une variete fermee. Apres
	//    decimation il doit le RESTER : zero arete non manifold. Et les compteurs
	//    de refus doivent etre non nuls, sinon les garde-fous ne servent a rien.
	{
		NkEditMesh ref;
		ref.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		ref.SubdivideCatmullClark(3);
		const NkMeshStats before = NkMeshAnalysis::Analyze(ref);
		NkEditMesh m = ref;
		NkDecimateParams p;
		p.targetRatio = 0.35f;
		NkDecimateStats st;
		NkMeshDecimate::DecimateQEM(m, p, &st);
		const NkMeshStats after = NkMeshAnalysis::Analyze(m);
		float32 mean = 0.f, max = 0.f;
		NkMeshDecimate::ShapeError(m, ref, mean, max);
		GraphPut("%-34s tris %u->%u | nonmanif %u->%u ferme=%d | err moy=%.4f", "decim/ferme-reste-manifold",
				 st.trisBefore, st.trisAfter, before.nonManifoldEdges, after.nonManifoldEdges, after.IsClosed() ? 1 : 0,
				 (double)mean);

		// CE QUE CE CAS MONTRE, ET QUI N'EST PAS CE QUE J'ATTENDAIS.
		// Je pensais qu'a cible absurde la condition de lien finirait par refuser.
		// Elle ne refuse jamais ici : contracter une arete de tetraedre est LICITE
		// au sens du lien, et donne deux triangles superposes -- une variete fermee
		// degeneree. Le resultat est donc coherent, mais inutilisable.
		// Conclusion a retenir : la cible en nombre de faces n'est PAS un garde-fou
		// de qualite. Le vrai controle est le PLAFOND D'ERREUR (cas suivant).
		NkEditMesh ex = ref;
		NkDecimateParams pe;
		pe.targetRatio = 0.004f; // 3 triangles vises : impossible sur une variete fermee
		NkDecimateStats se;
		NkMeshDecimate::DecimateQEM(ex, pe, &se);
		const NkMeshStats ea = NkMeshAnalysis::Analyze(ex);
		GraphPut("%-34s tris %u->%u (cible 3) | refus lien=%u flip=%u | nonmanif=%u ferme=%d",
				 "decim/cible-absurde-degenere", se.trisBefore, se.trisAfter, se.rejectedLink, se.rejectedFlip,
				 ea.nonManifoldEdges, ea.IsClosed() ? 1 : 0);

		// Meme a l'extreme, un cube subdivise ne met PAS la condition de lien en
		// defaut : sa regularite fait que toute contraction reste licite. Il faut
		// une forme construite pour la violer.
		//
		// TUBE OUVERT A TROIS COTES. Sur l'arete du bas b0-b1, le sommet b2 est
		// voisin des DEUX extremites sans etre oppose a l'arete (une seule face la
		// porte, elle est au bord). Contracter b0 dans b1 pincerait le tube : deux
		// nappes se toucheraient par un sommet. C'est exactement ce que la
		// condition de lien existe pour refuser.
		//
		// On lance les DEUX versions : avec le controle, aucune arete non manifold
		// ne doit apparaitre ; sans lui, le maillage doit se degrader. Un seul essai
		// ne prouverait rien.
		{
			const float32 h = 0.866f;
			const NkVec3f P6[6] = {{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.5f, 0.f, h},
								   {0.f, 1.f, 0.f}, {1.f, 1.f, 0.f}, {0.5f, 1.f, h}};
			const uint32 T6[18] = {0, 1, 4, 0, 4, 3, 1, 2, 5, 1, 5, 4, 2, 0, 3, 2, 3, 5};
			NkVector<NkVertex3D> tv;
			NkVector<uint32> ti;
			for (int32 k = 0; k < 6; k++) {
				NkVertex3D x{};
				x.pos = P6[k];
				x.normal = {0.f, 1.f, 0.f};
				x.tangent = {1.f, 0.f, 0.f};
				x.color = 0xFFFFFFFFu;
				tv.PushBack(x);
			}
			for (int32 k = 0; k < 18; k++)
				ti.PushBack(T6[k]);

			NkEditMesh tubeA, tubeB;
			tubeA.BuildFromIndexed(tv.Data(), 6, ti.Data(), 18, false);
			tubeB = tubeA;
			NkDecimateParams pt;
			// 6 triangles au depart : viser 20 % donnerait 1, ce qui effondre tout et
			// ne teste rien. On vise 4 -- juste assez pour que la seule contraction
			// possible soit celle que la condition de lien doit refuser.
			pt.targetFaces = 4;
			pt.preserveTopology = true;
			NkDecimateParams pn = pt;
			pn.preserveTopology = false;
			NkDecimateStats sA, sB;
			const bool okA = NkMeshDecimate::DecimateQEM(tubeA, pt, &sA);
			const bool okB = NkMeshDecimate::DecimateQEM(tubeB, pn, &sB);
			const NkMeshStats aA = NkMeshAnalysis::Analyze(tubeA);
			const NkMeshStats aB = NkMeshAnalysis::Analyze(tubeB);
			GraphPut("%-34s avec ok=%d tris=%u refus-lien=%u nonmanif=%u | sans ok=%d tris=%u nonmanif=%u",
					 "decim/condition-de-lien", okA ? 1 : 0, sA.trisAfter, sA.rejectedLink, aA.nonManifoldEdges,
					 okB ? 1 : 0, sB.trisAfter, aB.nonManifoldEdges);
		}
	}

	// 4) L'ERREUR DOIT CROITRE quand la cible se resserre. Une erreur qui
	//    stagnerait signalerait que la cible n'est pas suivie, ou que la mesure
	//    ne mesure rien.
	{
		NkEditMesh ref;
		ref.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		ref.SubdivideCatmullClark(3);
		char buf[160];
		int32 w = 0;
		for (int32 k = 0; k < 3; k++) {
			const float32 ratios[3] = {0.60f, 0.30f, 0.12f};
			NkEditMesh m = ref;
			NkDecimateParams p;
			p.targetRatio = ratios[k];
			NkDecimateStats st;
			NkMeshDecimate::DecimateQEM(m, p, &st);
			float32 mean = 0.f, max = 0.f;
			NkMeshDecimate::ShapeError(m, ref, mean, max);
			w += snprintf(buf + w, sizeof(buf) - (size_t)w, "%s%.0f%%:tris=%u,err=%.4f", w ? " | " : "",
						  (double)(ratios[k] * 100.f), st.trisAfter, (double)mean);
		}
		GraphPut("%-34s %s", "decim/erreur-croit-avec-la-cible", buf);
	}

	// 5) LE PLAFOND D'ERREUR. « Allege tant que tu ne deformes pas » plutot que
	//    « atteins ce compte coute que coute » : avec un plafond serre sur un cube
	//    subdivise, la cible ne doit PAS etre atteinte -- et c'est le comportement
	//    voulu, pas un echec.
	{
		NkEditMesh ref;
		ref.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		ref.SubdivideCatmullClark(3);
		NkEditMesh m = ref;
		NkDecimateParams p;
		p.targetRatio = 0.05f;
		p.maxError = 1e-5f;
		NkDecimateStats st;
		NkMeshDecimate::DecimateQEM(m, p, &st);
		GraphPut("%-34s tris %u->%u cible-atteinte=%d (0 attendu) refus-cout=%u cout-max=%.6f", "decim/plafond-erreur",
				 st.trisBefore, st.trisAfter, st.reachedTarget ? 1 : 0, st.rejectedCost, (double)st.maxCost);
	}
}

// -- RETOPOLOGIE : CHAMP DE CROIX + FUSION QUAD-DOMINANTE --------------------
// Le juge de paix est le DEMI-CYLINDRE : une grille pliee autour de l'axe X.
//   * Quadify() exige la coplanarite (cos > 0,985) ; a 8 segments le diedre
//     entre les deux triangles d'une cellule vaut ~22,5 degres (cos 0,924) --
//     Quadify doit donc rendre ZERO quad. Si le champ reussit la ou Quadify
//     echoue, la fusion guidee apporte reellement quelque chose ;
//   * le champ est initialise sur l'arete LA PLUS LONGUE, la DIAGONALE (45
//     degres de travers, alignement ~0,71). Mesurer a 0 iteration PUIS a 20
//     prouve que le lissage TRAVAILLE -- sans le depart oblique, un champ ne
//     faisant rien passerait le test.
static void RetopoBattery() {
	NkVector<NkVertex3D> gv, cv;
	NkVector<uint32> gi, ci;
	MakeGrid(8, gv, gi);
	MakeCube(cv, ci);

	// La grille pliee en demi-cylindre autour de X : le bord droit reste droit
	// (le long de X), les anneaux suivent la courbure. Rayon 1/pi pour que la
	// longueur deroulee reste 1.
	auto bend = [&](NkEditMesh &m) {
		const float32 r = 1.f / 3.14159265f;
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			const float32 z = m.verts[i].pos.z;
			const float32 th = 3.14159265f * (z + 0.5f);
			m.verts[i].pos.y = r * sinf(th);
			m.verts[i].pos.z = r * cosf(th);
		}
		m.RecomputeNormals();
	};
	// Alignement d'une direction tangente au cylindre sur la croix attendue
	// {axe X, direction d'anneau} : l'anneau vit dans le plan YZ, donc
	// sqrt(y^2+z^2) mesure la composante d'anneau. Une diagonale donne ~0,71,
	// une direction alignee ~1.
	auto alignCyl = [](const NkVec3f &d) {
		const float32 ring = sqrtf(d.y * d.y + d.z * d.z);
		const float32 ax = fabsf(d.x);
		return ax > ring ? ax : ring;
	};

	// 1) LE LISSAGE TRAVAILLE. Champ a 0 iteration (depart diagonal) puis a 20 :
	//    l'alignement moyen doit MONTER nettement. Les deux chiffres cote a cote
	//    sont la preuve ; l'un sans l'autre ne prouverait rien.
	{
		NkEditMesh cyl;
		cyl.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), false);
		bend(cyl);
		NkVector<NkVec3f> d0, d20;
		NkVector<uint8> p0, p20;
		NkMeshRetopo::ComputeCrossField(cyl, 40.f, 0, d0, p0);
		NkMeshRetopo::ComputeCrossField(cyl, 40.f, 20, d20, p20);
		float32 a0 = 0.f, a20 = 0.f;
		uint32 pinned = 0;
		for (uint32 i = 0; i < (uint32)d0.Size(); ++i) {
			a0 += alignCyl(d0[i]);
			a20 += alignCyl(d20[i]);
			if (p20[i])
				pinned++;
		}
		if (!d0.Empty()) {
			a0 /= (float32)d0.Size();
			a20 /= (float32)d0.Size();
		}
		GraphPut("%-34s faces=%u epinglees=%u | align 0-iter=%.3f -> 20-iter=%.3f (doit monter)",
				 "retopo/champ-lissage-travaille", (uint32)d0.Size(), pinned, (double)a0, (double)a20);
	}

	// 2) CE QUE LE CYLINDRE PROUVE -- ET CE QU'IL NE PROUVE PAS.
	//    Je croyais Quadify incapable ici (diedre 22,5 degres). FAUX, et le
	//    premier passage du harnais l'a montre : un cylindre est une surface
	//    DEVELOPPABLE, chaque cellule pliee reste un rectangle PLAN, donc
	//    Quadify reussit aussi (64 quads). Le diedre est entre CELLULES, pas
	//    dans la cellule. Ce cas prouve donc l'ALIGNEMENT du champ et la
	//    coherence d'orientation des quads emis (zero arete non manifold) --
	//    la discrimination naif/champ, elle, est au cas suivant.
	{
		NkEditMesh naive, field;
		naive.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), false);
		bend(naive);
		field = naive;
		naive.Quadify(0.985f);
		const NkMeshStats an = NkMeshAnalysis::Analyze(naive);
		NkRetopoParams rp; // targetRatio=1 : fusion seule, sans decimation
		NkRetopoStats rs;
		const bool ok = NkMeshRetopo::QuadDominant(field, rp, &rs);
		const NkMeshStats af = NkMeshAnalysis::Analyze(field);
		GraphPut(
			"%-34s naif quads=%u (cellules PLANES : il reussit aussi) | champ ok=%d quads=%u align=%.3f nonmanif=%u",
			"retopo/cylindre-alignement", an.quads, ok ? 1 : 0, rs.quadsOut, (double)rs.alignMean, af.nonManifoldEdges);
	}

	// 2bis) LA VRAIE DISCRIMINATION : APRES DECIMATION. Quadify ne considere que
	//    les paires CONSECUTIVES (f, f+1) issues d'une triangulation
	//    quad-par-quad ; apres une decimation QEM, cet ordre n'existe plus.
	//    Le champ, lui, apparie par adjacence reelle. Les deux chiffres cote a
	//    cote sont la preuve que la fusion guidee apporte quelque chose.
	{
		NkEditMesh m;
		m.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		m.SubdivideCatmullClark(3);
		NkDecimateParams dp;
		dp.targetRatio = 0.35f;
		NkMeshDecimate::DecimateQEM(m, dp, nullptr);
		NkEditMesh naive = m, field = m;
		naive.Quadify(0.985f);
		const NkMeshStats an = NkMeshAnalysis::Analyze(naive);
		NkRetopoParams rp; // fusion seule : la decimation est deja faite
		NkRetopoStats rs;
		NkMeshRetopo::QuadDominant(field, rp, &rs);
		GraphPut("%-34s naif quads=%u | champ quads=%u tris-restants=%u (le champ doit dominer largement)",
				 "retopo/apres-decimation-naif-champ", an.quads, rs.quadsOut, rs.trisOut);
	}

	// 3) PIPELINE COMPLET sur un maillage FERME : cube Catmull-Clark (quads) ->
	//    decimation QEM (triangles) -> fusion (quads a nouveau). Le maillage doit
	//    RESTER ferme et manifold -- c'est ce que casserait une emission de quads
	//    aux orientations incoherentes, et qu'aucun compte de faces ne montre.
	{
		NkEditMesh m;
		m.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		m.SubdivideCatmullClark(3);
		NkRetopoParams rp;
		rp.targetRatio = 0.35f;
		NkRetopoStats rs;
		const bool ok = NkMeshRetopo::QuadDominant(m, rp, &rs);
		const NkMeshStats a = NkMeshAnalysis::Analyze(m);
		GraphPut("%-34s ok=%d decim %u->%u tris | sortie quads=%u tris=%u ratio=%.2f | ferme=%d manifold=%d genre=%d",
				 "retopo/pipeline-ferme-manifold", ok ? 1 : 0, rs.decim.trisBefore, rs.decim.trisAfter, rs.quadsOut,
				 rs.trisOut, (double)rs.quadRatio, a.IsClosed() ? 1 : 0, a.IsManifold() ? 1 : 0, a.genus);
	}

	// 4) LE SEUIL DE QUALITE AGIT. Premier essai sur le cylindre : INERTE, ses
	//    cellules sont des rectangles exacts, qualite 1,0 partout, rien a
	//    filtrer. On le mesure donc sur le maillage DECIME, dont les triangles
	//    irreguliers donnent des quads de qualite variable : le seuil strict
	//    doit en refuser une partie.
	{
		NkEditMesh m;
		m.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		m.SubdivideCatmullClark(3);
		NkDecimateParams dp;
		dp.targetRatio = 0.35f;
		NkMeshDecimate::DecimateQEM(m, dp, nullptr);
		NkEditMesh a = m, b = m;
		NkRetopoParams pa;
		NkRetopoParams pb;
		pb.minQuadQuality = 0.75f;
		NkRetopoStats sa, sb;
		NkMeshRetopo::QuadDominant(a, pa, &sa);
		NkMeshRetopo::QuadDominant(b, pb, &sb);
		GraphPut("%-34s defaut(0,25) quads=%u | strict(0,75) quads=%u (doit chuter)", "retopo/seuil-qualite-agit",
				 sa.quadsOut, sb.quadsOut);
	}

	// 5) ARETE VIVE EPINGLEE. Sur un cube BRUT (aretes a 90 degres), toutes les
	//    faces touchent une arete vive : elles doivent etre epinglees, et le
	//    champ doit etre aligne sur les axes SANS aucun lissage. C'est le premier
	//    temps du calcul (les epingles) teste isolement du second (le lissage).
	{
		NkEditMesh cube;
		cube.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), false);
		NkVector<NkVec3f> d;
		NkVector<uint8> pin;
		NkMeshRetopo::ComputeCrossField(cube, 40.f, 0, d, pin);
		uint32 pinned = 0;
		float32 axisAlign = 0.f;
		for (uint32 i = 0; i < (uint32)d.Size(); ++i) {
			if (pin[i])
				pinned++;
			float32 best = fabsf(d[i].x);
			if (fabsf(d[i].y) > best)
				best = fabsf(d[i].y);
			if (fabsf(d[i].z) > best)
				best = fabsf(d[i].z);
			axisAlign += best;
		}
		if (!d.Empty())
			axisAlign /= (float32)d.Size();
		GraphPut("%-34s faces=%u epinglees=%u (toutes attendues) | align-axes=%.3f (1,0 attendu)",
				 "retopo/aretes-vives-epinglees", (uint32)d.Size(), pinned, (double)axisAlign);
	}
}

// -- THEMES ------------------------------------------------------------------
// Regle de UI_SPEC 10bis : les couleurs PORTEUSES DE SENS vivent DANS le theme
// -- axes, etats de selection, types d'assets compris. Laissees en dur, le theme
// clair serait illisible sans que personne s'en apercoive avant la capture.
//
// Les cas visent les deux pieges du systeme :
//   * un theme UTILISATEUR ne redefinit que quelques couleurs ; un chargeur naif
//     laisserait les autres a zero, donc NOIR, et le theme paraitrait charge tout
//     en etant inutilisable ;
//   * un theme clair fabrique en INVERSANT les gris garderait les couleurs
//     metier du sombre -- elles deviendraient illisibles sur fond clair. On le
//     MESURE au lieu de l'affirmer.
static void ThemeBattery() {
	using namespace nkentseu::editorkit;

	// 1) ALLER-RETOUR. On modifie deux roles, on enregistre, on relit dans une
	//    base NEUVE : les deux modifications ET les 27 autres doivent survivre.
	//    Enregistrer puis relire un theme INCHANGE ne prouverait rien.
	{
		NkTheme t = NkTheme::Dark();
		t.SetName("Mon theme");
		t.Set(NkRole::NK_Role_Accent_UI, NkTheme::FromHex("#123456"));
		t.Set(NkRole::NK_Role_Axis_X, NkTheme::FromHex("#ABCDEF"));
		NkString txt;
		t.Save(txt);
		NkTheme relu = NkTheme::Dark();
		uint32 unknown = 0, applied = 0;
		const bool ok = relu.Load(txt.CStr(), &unknown, &applied);
		uint32 diff = 0;
		for (uint16 i = 0; i < (uint16)NkRole::NK_Role_Count; ++i)
			if (relu.Get((NkRole)i) != t.Get((NkRole)i))
				diff++;
		GraphPut("%-34s lu=%d appliques=%u inconnus=%u | roles differents=%u (0 attendu) nom=%s", "theme/aller-retour",
				 ok ? 1 : 0, applied, unknown, diff, relu.Name().CStr());
	}

	// 2) LE PIEGE — HERITAGE D'UN THEME PARTIEL. Trois lignes seulement. Les
	//    trois doivent ecraser, les 26 autres doivent rester CELLES DE LA BASE.
	//    Un chargeur qui repartirait de zero les mettrait a noir : le compte de
	//    roles appliques serait le meme, et rien ne le signalerait.
	{
		const char *partiel = "nktheme 1\n"
							  "nom Bleu nuit\n"
							  "accent_ui = #2266FF\n"
							  "panel_bg = #101820\n"
							  "# une ligne de commentaire, doit etre ignoree\n"
							  "accent_sel = #FFAA22\n";
		const NkTheme base = NkTheme::Dark();
		NkTheme t = NkTheme::Dark();
		uint32 unknown = 0, applied = 0;
		t.Load(partiel, &unknown, &applied);
		uint32 herites = 0, noirs = 0;
		for (uint16 i = 0; i < (uint16)NkRole::NK_Role_Count; ++i) {
			const NkRole r = (NkRole)i;
			if (r == NkRole::NK_Role_Accent_UI || r == NkRole::NK_Role_Panel_Bg || r == NkRole::NK_Role_Accent_Sel)
				continue;
			if (t.Get(r) == base.Get(r))
				herites++;
			if ((t.Get(r) >> 8) == 0u)
				noirs++;
		}
		char h[10];
		NkTheme::ToHex(t.Get(NkRole::NK_Role_Accent_UI), h);
		GraphPut("%-34s appliques=%u | herites=%u/%u noirs=%u (0 attendu) | accent_ui=%s nom=%s",
				 "theme/heritage-partiel", applied, herites, (uint32)NkRole::NK_Role_Count - 3u, noirs, h,
				 t.Name().CStr());
	}

	// 3) ROLE INCONNU TOLERE. Un theme ecrit pour une version plus recente doit
	//    se charger quand meme, en le SIGNALANT. Refuser tout le fichier pour une
	//    ligne inconnue rendrait chaque ajout de role incompatible avec l'existant.
	{
		const char *futur = "nktheme 1\n"
							"accent_ui = #2266FF\n"
							"couleur_de_2027 = #FF00FF\n"
							"axis_x = #FF0000\n";
		NkTheme t = NkTheme::Dark();
		uint32 unknown = 0, applied = 0;
		const bool ok = t.Load(futur, &unknown, &applied);
		char h[10];
		NkTheme::ToHex(t.Get(NkRole::NK_Role_Axis_X), h);
		GraphPut("%-34s lu=%d inconnus=%u (1 attendu) appliques=%u (2 attendus) | axis_x=%s",
				 "theme/role-inconnu-tolere", ok ? 1 : 0, unknown, applied, h);
	}

	// 4) CE QUI JUSTIFIE TOUT LE SYSTEME. Le theme clair n'INVERSE pas les gris,
	//    il les REMPLACE, et il ASSOMBRIT les couleurs metier. On mesure le
	//    contraste de l'axe Y sur le fond de panneau dans les deux themes, PUIS
	//    celui qu'on aurait eu en gardant la couleur du sombre sur fond clair.
	//    Ce troisieme chiffre est la preuve : s'il n'etait pas nettement plus
	//    faible, mettre les axes dans le theme n'aurait servi a rien.
	{
		const NkTheme d = NkTheme::Dark();
		const NkTheme l = NkTheme::Light();
		const float32 cd = NkTheme::Contrast(d.Get(NkRole::NK_Role_Axis_Y), d.Get(NkRole::NK_Role_Panel_Bg));
		const float32 cl = NkTheme::Contrast(l.Get(NkRole::NK_Role_Axis_Y), l.Get(NkRole::NK_Role_Panel_Bg));
		const float32 naif = NkTheme::Contrast(d.Get(NkRole::NK_Role_Axis_Y), l.Get(NkRole::NK_Role_Panel_Bg));
		GraphPut("%-34s axeY/panneau sombre=%.2f clair=%.2f | couleur-du-sombre-sur-clair=%.2f (doit chuter)",
				 "theme/couleurs-metier-dans-theme", (double)cd, (double)cl, (double)naif);
	}

	// 5) VALIDATION. L'utilisateur pouvant fabriquer ses themes, il en fabriquera
	//    un illisible. Les deux themes livres doivent passer largement ; un theme
	//    volontairement mauvais doit etre signale bas. Sans le mauvais cas, un
	//    validateur qui renverrait toujours un grand nombre passerait aussi.
	{
		const NkTheme d = NkTheme::Dark();
		const NkTheme l = NkTheme::Light();
		NkTheme mauvais = NkTheme::Dark();
		mauvais.Set(NkRole::NK_Role_Text, NkTheme::FromHex("#303030")); // gris sur gris
		NkThemeIssue id{}, il{}, im{};
		const uint32 fd = d.Validate(&id);
		const uint32 fl = l.Validate(&il);
		const uint32 fm = mauvais.Validate(&im);
		GraphPut("%-34s defauts sombre=%u clair=%u (0 attendu) | theme casse : %u defaut(s), pire %s sur %s = %.2f "
				 "(exige %.1f)",
				 "theme/validation-contraste", fd, fl, fm, NkRoleName(im.fg), NkRoleName(im.bg), (double)im.ratio,
				 (double)im.required);
		// Le SEUIL DEPEND DE L'USAGE, et le verifier compte : le meme rapport doit
		// passer pour un element graphique et echouer pour du texte. Un validateur
		// a seuil unique rendrait ces deux lignes identiques.
		GraphPut("%-34s pire rapport brut sombre=%.2f clair=%.2f | seuils texte=4,5 graphique=3,0",
				 "theme/seuils-par-usage", (double)d.WorstContrast(), (double)l.WorstContrast());
	}

	// 6) ROLES D'APPLICATION. Le garde-fou n.1 de NKGraph applique aux themes :
	//    NKCraft enregistre SES roles, NKEditorKit n'a pas a les connaitre.
	//    LE PIEGE est l'enregistrement : une sauvegarde qui ne parcourrait que
	//    l'enumeration du coeur perdrait ces roles EN SILENCE, et le fichier
	//    paraitrait pourtant complet. On verifie donc l'aller-retour, pas la
	//    simple ecriture.
	{
		const uint16 brosse = NkRoleRegistry::Register("nk3d.anneau_brosse");
		const uint16 encore = NkRoleRegistry::Register("nk3d.anneau_brosse");
		const uint16 cle = NkRoleRegistry::Register("nk3d.cle_anim");
		NkTheme t = NkTheme::Dark();
		t.Set(brosse, NkTheme::FromHex("#FF00AA"));
		t.Set(cle, NkTheme::FromHex("#00FF88"));
		NkString txt;
		t.Save(txt);
		NkTheme relu = NkTheme::Dark();
		uint32 unknown = 0, applied = 0;
		relu.Load(txt.CStr(), &unknown, &applied);
		char h[10];
		NkTheme::ToHex(relu.Get(brosse), h);
		GraphPut("%-34s ids coeur=%u ext=%u,%u idempotent=%d | apres aller-retour %s inconnus=%u",
				 "theme/roles-application", (uint32)NkRole::NK_Role_Count, brosse, cle, (brosse == encore) ? 1 : 0, h,
				 unknown);
	}

	// 7) UN THEME D'UNE AUTRE APPLICATION SE CHARGE QUAND MEME. C'est la
	//    consequence recherchee : Nogee lisant un theme ecrit pour NkAnima ne doit
	//    pas echouer, seulement ignorer ce qu'il ne connait pas. Refuser tout le
	//    fichier rendrait les themes non partageables entre applications.
	{
		const char *autre = "nktheme 1\n"
							"nom Venu d'ailleurs\n"
							"accent_ui = #445566\n"
							"nkanima.cle_de_pose = #FFEE00\n"
							"nogee.gizmo_lumiere = #00EEFF\n";
		NkTheme t = NkTheme::Dark();
		uint32 unknown = 0, applied = 0;
		const bool ok = t.Load(autre, &unknown, &applied);
		char h[10];
		NkTheme::ToHex(t.Get(NkRole::NK_Role_Accent_UI), h);
		GraphPut("%-34s lu=%d appliques=%u inconnus=%u (2 attendus) | accent_ui=%s", "theme/theme-d-une-autre-app",
				 ok ? 1 : 0, applied, unknown, h);
	}

	// 8) BIBLIOTHEQUE. « Choisir parmi plusieurs ou creer le sien » suppose une
	//    LISTE. Et un theme utilisateur qui REPREND UN NOM EXISTANT doit le
	//    REMPLACER : c'est ce qu'attend quelqu'un qui surcharge « Sombre » depuis
	//    son dossier personnel. En ajouter un homonyme donnerait deux entrees
	//    indistinguables dans le menu.
	{
		NkThemeLibrary lib;
		lib.AddBuiltins();
		const uint32 apresBuiltins = lib.Count();
		// Un theme NEUF, base sur le clair : il doit hériter du CLAIR, pas du sombre.
		lib.AddFromText("nktheme 1\nnom Papier\naccent_ui = #AA3300\n", false);
		const bool trouve = lib.SetCurrent("Papier");
		const bool clairHerite = (lib.Current().Get(NkRole::NK_Role_Window_Bg) == NkTheme::FromHex("#F5F5F5"));
		// Une SURCHARGE de « Sombre » : le compte ne doit PAS augmenter.
		const uint32 avantSurcharge = lib.Count();
		lib.AddFromText("nktheme 1\nnom Sombre\nwindow_bg = #000000\n", true);
		const bool remplace = (lib.Count() == avantSurcharge);
		lib.SetCurrent("Sombre");
		char h[10];
		NkTheme::ToHex(lib.Current().Get(NkRole::NK_Role_Window_Bg), h);
		GraphPut("%-34s builtins=%u | Papier trouve=%d herite-du-clair=%d | surcharge sans doublon=%d Sombre.fond=%s",
				 "theme/bibliotheque", apresBuiltins, trouve ? 1 : 0, clairHerite ? 1 : 0, remplace ? 1 : 0, h);
	}

	// 9) LES SIX COULEURS IMPOSEES par Rihen sont bien la, aux roles decides en
	//    UI_SPEC 10bis. Un test qui se contenterait de charger le theme ne dirait
	//    pas si j'ai respecte l'affectation.
	{
		const NkTheme d = NkTheme::Dark();

		struct Att {
				NkRole r;
				const char *hex;
		};

		// LES TROIS GRIS NE SONT PLUS CONTRACTUELS. Rihen a demande le 31/07 un
		// theme sombre facon GitHub Dark, qui les REMPLACE (#010409 / #0D1117 /
		// #161B22). Ce qui reste impose, ce sont les couleurs PORTEUSES DE SENS :
		// l'orange unique et les deux sarcelles. Elles traversent les themes parce
		// qu'elles disent quelque chose -- « selectionne », « noeud de donnees » --
		// alors qu'un gris de fond ne dit rien qu'un autre gris ne dirait aussi bien.
		//
		// La HIERARCHIE A TROIS NIVEAUX, elle, reste la regle : fenetre plus sombre
		// que panneau, panneau plus sombre qu'en-tete. C'est elle qui structure la
		// lecture, pas les valeurs exactes -- et c'est elle qu'on verifie ci-dessous.
		const Att att[3] = {
			{NkRole::NK_Role_Accent_Sel, "#F2980E"},
			{NkRole::NK_Role_Node_Data_Header, "#0A545E"},
			{NkRole::NK_Role_Node_Data_Header_Hot, "#095461"},
		};
		uint32 conformes = 0;
		for (int32 i = 0; i < 3; ++i)
			if (d.Get(att[i].r) == NkTheme::FromHex(att[i].hex))
				conformes++;
		// Les deux sarcelles doivent RESTER proches : c'est voulu (meme en-tete,
		// deux etats). Si elles s'ecartaient, ce serait une seconde famille.
		const float32 ecart =
			NkTheme::Contrast(d.Get(NkRole::NK_Role_Node_Data_Header), d.Get(NkRole::NK_Role_Node_Data_Header_Hot));
		// La hierarchie a trois niveaux : chaque cran doit etre PLUS CLAIR que le
		// precedent. Comparer les luminances plutot que les valeurs permet a un
		// theme de changer de palette sans casser la regle.
		const float32 lWin = NkTheme::Contrast(d.Get(NkRole::NK_Role_Window_Bg), 0x000000FFu);
		const float32 lPan = NkTheme::Contrast(d.Get(NkRole::NK_Role_Panel_Bg), 0x000000FFu);
		const float32 lHdr = NkTheme::Contrast(d.Get(NkRole::NK_Role_Panel_Header), 0x000000FFu);
		const bool hierarchie = (lWin < lPan) && (lPan < lHdr);
		GraphPut("%-34s porteuses de sens=%u/3 | ecart sarcelles=%.3f | hierarchie a 3 niveaux=%d",
				 "theme/palette-imposee", conformes, (double)ecart, hierarchie ? 1 : 0);
	}
}

// ── COMPOSANTES CONNEXES / `L` ──────────────────────────────────────────────
// Ce que ces cas verifient, et pourquoi chacun est la :
//
//  1. UN CUBE = UNE composante. MakeCube duplique ses sommets PAR FACE (24 pour
//     8 positions) : une connexite par indice BRUT y verrait 6 ilots, un par
//     face. Ce cas echoue bruyamment si l'identite soudee n'est pas respectee —
//     c'est le seul qui protege le choix central de l'implementation.
//  2. DEUX cubes disjoints = DEUX composantes, et `L` depuis l'un ne prend que
//     l'autre moitie. C'est le geste de Rihen, litteralement.
//  3. LES DEUX INVARIANTS de la specification : la somme des tailles egale le
//     nombre de sommets, et aucun sommet ne reste sans composante. Ils tiennent
//     lieu de test exhaustif — on ne peut pas les satisfaire par hasard.
static void LinkedBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);

	// ── 1. Un seul cube ─────────────────────────────────────────────────────
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		NkVector<int32> comp;
		const uint32 nc = m.ComputeConnectedComponents(comp);
		uint32 assigned = 0;
		for (uint32 i = 0; i < (uint32)comp.Size(); ++i)
			if (comp[i] >= 0)
				assigned++;
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s composantes=%u sommets=%u assignes=%u", "linked/cube-soude", nc,
					 (uint32)m.verts.Size(), assigned);
			gLineCount++;
		}
	}

	// ── 2. Deux cubes disjoints ─────────────────────────────────────────────
	{
		NkVector<NkVertex3D> v2 = v;
		NkVector<uint32> i2 = idx;
		const uint32 base = (uint32)v.Size();
		for (uint32 i = 0; i < (uint32)v.Size(); ++i) {
			NkVertex3D t = v[i];
			t.pos.x += 10.f; // largement hors tolerance de soudure
			v2.PushBack(t);
		}
		for (uint32 i = 0; i < (uint32)idx.Size(); ++i)
			i2.PushBack(idx[i] + base);

		NkEditMesh m;
		m.BuildFromIndexed(v2.Data(), (uint32)v2.Size(), i2.Data(), (uint32)i2.Size(), true);
		m.RebuildEdges();
		NkVector<int32> comp;
		const uint32 nc = m.ComputeConnectedComponents(comp);

		// Tailles par composante -> invariant de somme.
		uint32 sizes[8] = {0, 0, 0, 0, 0, 0, 0, 0};
		uint32 orphelins = 0;
		for (uint32 i = 0; i < (uint32)comp.Size(); ++i) {
			if (comp[i] < 0)
				orphelins++;
			else if ((uint32)comp[i] < 8)
				sizes[comp[i]]++;
		}
		uint32 somme = 0;
		for (uint32 c = 0; c < 8 && c < nc; ++c)
			somme += sizes[c];

		// `L` depuis le sommet 0 : il ne doit prendre QUE son ilot.
		m.SelectNone();
		const bool ok = m.SelectLinked(0, true);
		uint32 sel = 0;
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i)
			if (m.verts[i].sel)
				sel++;

		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s composantes=%u somme=%u sommets=%u orphelins=%u L(ok=%d)=%u",
					 "linked/deux-cubes", nc, somme, (uint32)m.verts.Size(), orphelins, ok ? 1 : 0, sel);
			gLineCount++;
		}

		// Ctrl+L depuis la meme selection : l'ilot est DEJA entier, donc il ne
		// doit rien ajouter -- et le dire (aChange=0). C'est ce cas qui a revele
		// que mon booleen repondait « oui » sans que rien ne bouge.
		// Puis, sans aucune selection, il doit REFUSER.
		const bool grew = m.SelectLinkedFromSelection();
		uint32 sel2 = 0;
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i)
			if (m.verts[i].sel)
				sel2++;
		m.SelectNone();
		const bool vide = m.SelectLinkedFromSelection();
		if (gLineCount < 512) {
			snprintf(gLines[gLineCount], 256, "%-34s aChange=%d apres=%u surSelectionVide=%d", "linked/ctrl-L",
					 grew ? 1 : 0, sel2, vide ? 1 : 0);
			gLineCount++;
		}
	}
}

// ── MATERIAU PAR FACE ───────────────────────────────────────────────────────
// CE QUE MESURE CETTE BATTERIE, ET POURQUOI ELLE EXISTE
// Rodolf : « l'objectif est que un groupe de vertex ou de face lier ou non
// partage meme material comme sur blender ». Le mot qui commande est
// « lier ou NON » : les faces d'un meme materiau n'ont aucune raison d'etre
// connexes. La figure de reference est donc DEUX FACES OPPOSEES d'un cube
// (+Z et -Z), qui ne partagent aucune arete.
//
// La partie facile est le stockage. La partie difficile — et la seule qui
// distingue un vrai materiau par face d'un decoupage cosmetique — est la
// SURVIE AUX OPERATIONS TOPOLOGIQUES : toutes passent par le round-trip
// ToPolygons/BuildFromPolygons, qui reconstruit les `Face` a neuf.
//
// REGIMES COUVERTS : subdivision lineaire, Catmull-Clark, extrusion,
// triangulation, soudure. La DECIMATION l'est desormais aussi : la regle
// d'heritage a ete tranchee le 2026-08-22 (contributeur dominant par l'aire,
// egalite par l'indice le plus bas) et elle est mesuree par la batterie
// `matfus/`, avec ses deux criteres MIS EN DESACCORD. NON COUVERTS : tout
// ce qui touche au rendu.
static void MaterialBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);

	// Trouve la face dont la normale est la plus proche de `dir`. On designe les
	// faces par leur GEOMETRIE et jamais par un index en dur : quadify peut
	// reordonner, et un test qui suppose l'ordre mesurerait l'ordre, pas le
	// materiau.
	auto faceAlong = [](const NkEditMesh &m, NkVec3f dir) -> uint32 {
		uint32 best = 0;
		float32 bestDot = -2.f;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			const float32 d = m.faces[f].normal.Dot(dir);
			if (d > bestDot) {
				bestDot = d;
				best = f;
			}
		}
		return best;
	};

	auto countMat = [](const NkEditMesh &m, uint16 slot) -> uint32 {
		uint32 n = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == slot)
				n++;
		return n;
	};

	// Deux faces partagent-elles une arete ? Sert a PROUVER que la figure est bien
	// « non liee » au lieu de le supposer.
	auto shareEdge = [](const NkEditMesh &m, uint32 fa, uint32 fb) -> bool {
		NkVector<NkEmId> la, lb;
		m.GetFaceVerts(fa, la);
		m.GetFaceVerts(fb, lb);
		uint32 common = 0;
		for (uint32 i = 0; i < (uint32)la.Size(); ++i)
			for (uint32 j = 0; j < (uint32)lb.Size(); ++j)
				if (la[i] == lb[j])
					common++;
		return common >= 2; // deux sommets communs = une arete commune
	};

	// Construit le cube SOUDE (quadify) et pose le slot 1 sur +Z et -Z.
	auto makeTwoIslands = [&](NkEditMesh &m) {
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const uint32 fz = faceAlong(m, {0.f, 0.f, 1.f});
		const uint32 fmz = faceAlong(m, {0.f, 0.f, -1.f});
		m.faces[fz].material = 1;
		m.faces[fmz].material = 1;
		return shareEdge(m, fz, fmz);
	};

	// ── 1. La figure elle-meme : deux ilots, aucune arete commune ────────────
	{
		NkEditMesh m;
		const bool touching = makeTwoIslands(m);
		Put("{0:<34} faces={1} slot1={2} slot0={3} aretecommune={4} (0 attendu)", "mat/ilots-disjoints",
			(uint32)m.faces.Size(), countMat(m, 1), countMat(m, 0), touching ? 1 : 0);
	}

	// ── 2. Les sous-mailles sont DEDUITES, et un slot donne DEUX plages ──────
	// ⚠ FIGURE CHOISIE : DEUX CUBES SEPARES, pas les deux faces opposees d'un
	// seul. Premiere version de ce cas ecrite sur un cube unique : elle exigeait
	// 2 plages et n'en obtenait qu'1 — non parce que le regroupement etait faux,
	// mais parce que +Z et -Z sont CONSECUTIVES dans l'ordre des faces, donc
	// elles fusionnent en une seule plage. Le cas mesurait l'ordre des faces, pas
	// le regroupement par materiau. Deux cubes distants mettent d'autres faces
	// entre les deux ilots : la plage ne PEUT plus etre unique, et le resultat ne
	// depend plus d'un hasard d'ordonnancement.
	{
		NkVector<NkVertex3D> v2 = v;
		NkVector<uint32> i2 = idx;
		const uint32 base = (uint32)v.Size();
		for (uint32 i = 0; i < (uint32)v.Size(); ++i) {
			NkVertex3D t = v[i];
			t.pos.x += 10.f; // largement hors tolerance de soudure
			v2.PushBack(t);
		}
		for (uint32 i = 0; i < (uint32)idx.Size(); ++i)
			i2.PushBack(idx[i] + base);

		NkEditMesh m;
		m.BuildFromIndexed(v2.Data(), (uint32)v2.Size(), i2.Data(), (uint32)i2.Size(), true);
		m.RebuildEdges();
		// Le +Z de CHAQUE cube porte le slot 1. Aucun des deux ne touche l'autre.
		uint32 fa = 0, fb = 0;
		float32 da = -2.f, db = -2.f;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			NkVector<NkEmId> lp;
			m.GetFaceVerts(f, lp);
			if (lp.Size() == 0)
				continue;
			const bool droite = m.verts[lp[0]].pos.x > 5.f; // le cube translate
			const float32 d = m.faces[f].normal.Dot({0.f, 0.f, 1.f});
			if (droite && d > db) {
				db = d;
				fb = f;
			}
			if (!droite && d > da) {
				da = d;
				fa = f;
			}
		}
		m.faces[fa].material = 1;
		m.faces[fb].material = 1;

		NkVector<NkVertex3D> ov;
		NkVector<uint32> oi;
		NkVector<NkEditMesh::SubMeshRange> ranges;
		uint32 distinct = 0;
		m.BuildSubMeshRanges(ov, oi, ranges, &distinct);
		uint32 plagesSlot1 = 0, idxSlot1 = 0;
		for (uint32 r = 0; r < (uint32)ranges.Size(); ++r)
			if (ranges[r].material == 1) {
				plagesSlot1++;
				idxSlot1 += ranges[r].indexCount;
			}
		Put("{0:<34} slots={1} plages={2} plages-slot1={3} (2 attendues) indices-slot1={4} total={5}",
			"mat/sous-mailles-deduites", distinct, (uint32)ranges.Size(), plagesSlot1, idxSlot1, (uint32)oi.Size());
	}

	// ── 3. SURVIE A LA SUBDIVISION LINEAIRE — le cas qui tranche ─────────────
	// Deux subdivisions : chaque face mere donne 4 filles, puis 16. Les deux
	// ilots doivent porter 16 faces slot 1 au total (2 x 4 x ... selon le
	// decoupage), et SURTOUT rester non nuls.
	{
		NkEditMesh m;
		makeTwoIslands(m);
		const uint32 avant = countMat(m, 1);
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		const uint32 apres1 = countMat(m, 1);
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		const uint32 apres2 = countMat(m, 1);
		Put("{0:<34} slot1 {1} -> {2} -> {3} | faces={4} (doit croitre, jamais tomber a 0)", "mat/survie-subdivision",
			avant, apres1, apres2, (uint32)m.faces.Size());
	}

	// ── 4. SURVIE A CATMULL-CLARK ───────────────────────────────────────────
	{
		NkEditMesh m;
		makeTwoIslands(m);
		const uint32 avant = countMat(m, 1);
		m.SubdivideCatmullClark(1);
		Put("{0:<34} slot1 {1} -> {2} | faces={3}", "mat/survie-catmull", avant, countMat(m, 1),
			(uint32)m.faces.Size());
	}

	// ── 5. SURVIE A L'EXTRUSION ─────────────────────────────────────────────
	{
		NkEditMesh m;
		makeTwoIslands(m);
		const uint32 avant = countMat(m, 1);
		const uint32 facesAvant = (uint32)m.faces.Size();
		// ⚠ SelectAll, pas un `faces[f].sel = 1` pose a la main. Premiere version
		// de ce cas : elle selectionnait la seule face +Z par son drapeau et
		// affichait « slot1 2 -> 2 », donc VERT — alors que le compte de faces
		// n'avait pas bouge d'une unite : l'extrusion n'avait rien fait. Un cas
		// qui reussit parce que l'operation ne s'est pas produite ne prouve rien.
		// D'ou le temoin `faces` dans la signature : il rend le no-op visible.
		m.SelectAll();
		NkExtrudeParams ep;
		ep.offset = 0.5f;
		const bool ok = m.ExtrudeSelectedFaces(ep);
		Put("{0:<34} slot1 {1} -> {2} | faces {3} -> {4} ok={5} (faces DOIVENT croitre)", "mat/survie-extrusion", avant,
			countMat(m, 1), facesAvant, (uint32)m.faces.Size(), ok ? 1 : 0);
	}

	// ── 6. SURVIE A LA TRIANGULATION ────────────────────────────────────────
	// Les n triangles d'un n-gon doivent TOUS porter l'index de leur face mere :
	// slot 1 sur 2 quads = 4 triangles = 12 indices, jamais 6.
	{
		NkEditMesh m;
		makeTwoIslands(m);
		NkVector<NkVertex3D> ov;
		NkVector<uint32> oi;
		NkVector<NkEditMesh::SubMeshRange> ranges;
		m.BuildSubMeshRanges(ov, oi, ranges, nullptr);
		uint32 idxSlot1 = 0;
		for (uint32 r = 0; r < (uint32)ranges.Size(); ++r)
			if (ranges[r].material == 1)
				idxSlot1 += ranges[r].indexCount;
		Put("{0:<34} indices-slot1={1} (12 attendus : 2 quads -> 4 tris) total={2}", "mat/survie-triangulation",
			idxSlot1, (uint32)oi.Size());
	}

	// ── 7. AFFECTATION PAR SOMMETS — la regle de Blender ─────────────────────
	// Selectionner les 4 coins d'une face affecte CETTE face ; une face dont un
	// seul coin manque n'est PAS affectee. C'est ce qui rend « un groupe de
	// vertex partage meme material » sans inventer de materiau par sommet.
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const uint32 fz = faceAlong(m, {0.f, 0.f, 1.f});
		NkVector<NkEmId> loop;
		m.GetFaceVerts(fz, loop);
		m.SelectNone();
		for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
			m.verts[loop[k]].sel = 1;
		const uint32 nAffect = m.AssignMaterialToSelectedFaces(2);
		// Puis on RETIRE un coin : plus aucune face ne doit etre entierement
		// couverte par la selection.
		NkEditMesh m2;
		m2.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m2.RebuildEdges();
		NkVector<NkEmId> loop2;
		m2.GetFaceVerts(faceAlong(m2, {0.f, 0.f, 1.f}), loop2);
		m2.SelectNone();
		for (uint32 k = 1; k < (uint32)loop2.Size(); ++k) // saute le premier coin
			m2.verts[loop2[k]].sel = 1;
		const uint32 nPartiel = m2.AssignMaterialToSelectedFaces(2);
		Put("{0:<34} tousCoins={1} (1 attendu) unCoinManquant={2} (0 attendu)", "mat/assign-par-sommets", nAffect,
			nPartiel);
	}

	// ── 8. LES SLOTS NE SE RENUMEROTENT JAMAIS ──────────────────────────────
	// Supprimer un slot du milieu laisse un TROU. Si on decalait, toutes les
	// faces d'index superieur changeraient de materiau EN SILENCE.
	{
		NkEditMesh m;
		makeTwoIslands(m);
		m.materialSlots.Clear();
		for (uint32 i = 0; i < 3; ++i) {
			NkEditMesh::MaterialSlot s;
			s.id = 100u + i;
			m.materialSlots.PushBack(s);
		}
		const uint32 fmz = faceAlong(m, {0.f, 0.f, -1.f});
		m.faces[fmz].material = 2;
		m.materialSlots[1].alive = 0; // supprime CELUI DU MILIEU
		Put("{0:<34} slots={1} vivants={2} id[2]={3} (102 attendu) faceMz={4} (2 attendu)",
			"mat/slots-trou-jamais-decalage", (uint32)m.materialSlots.Size(),
			(uint32)(m.materialSlots[0].alive + m.materialSlots[1].alive + m.materialSlots[2].alive),
			m.materialSlots[2].id, (uint32)m.faces[fmz].material);
	}

	// ── 9. LES SLOTS SURVIVENT A UNE OPERATION D'EDITION ─────────────────────
	// Clear() est appele a chaque BuildFromPolygons : si les slots y passaient,
	// la liste des materiaux du maillage disparaitrait a la premiere extrusion.
	{
		NkEditMesh m;
		makeTwoIslands(m);
		NkEditMesh::MaterialSlot s;
		s.id = 777;
		m.materialSlots.PushBack(s);
		const uint32 avant = (uint32)m.materialSlots.Size();
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		Put("{0:<34} slots {1} -> {2} | dernier id={3} (777 attendu)", "mat/slots-survivent-a-l-edition", avant,
			(uint32)m.materialSlots.Size(),
			m.materialSlots.Size() ? m.materialSlots[(uint32)m.materialSlots.Size() - 1].id : 0u);
	}

	// ── 10. DECIMATION : LE MATERIAU SURVIT ─────────────────────────────────
	// ⚠ LIGNE RENOMMEE (`mat/decim-non-tranche` -> `mat/decim-transport`) LE
	// 2026-08-22, et sa valeur a change : `slot1 2 -> 0` est devenu `2 -> 1`.
	// L'ancien nom disait vrai a l'epoque — la regle d'heritage attendait un
	// arbitrage — et il aurait menti a partir du jour ou l'arbitrage est tombe.
	// Un nom de cas qui decrit un ETAT PROVISOIRE devient faux sans que rien ne
	// le signale : c'est la ligne elle-meme qui aurait rassure a tort.
	//
	// ⚠ ET LE ZERO D'AVANT N'ETAIT PAS « la regle n'est pas choisie », c'etait
	// « le materiau DISPARAIT » : la decimation reconstruisait par
	// BuildFromIndexed, qui ne transportait rien, donc TOUTES les faces
	// retombaient sur le slot 0. Mesure, pas relecture. Ce qui manquait n'etait
	// pas un arbitrage, c'etait un transport — et l'arbitrage ne portait meme
	// pas sur ce chemin-la (QEM SUPPRIME des faces, il n'en fusionne aucune).
	{
		NkEditMesh m;
		makeTwoIslands(m);
		const uint32 avant = countMat(m, 1);
		NkDecimateParams dp;
		dp.targetRatio = 0.5f;
		NkDecimateStats st;
		NkMeshDecimate::DecimateQEM(m, dp, &st);
		Put("{0:<34} slot1 {1} -> {2} | tris {3}->{4} (0 = le materiau disparaissait)", "mat/decim-transport", avant,
			countMat(m, 1), st.trisBefore, st.trisAfter);
	}

	// ── 11. `smooth` TRAVERSE MAINTENANT, PAR LA MEME TABLE QUE LE MATERIAU ──
	// ⚠ CETTE LIGNE A CHANGE DE VALEUR LE 2026-08-22 : `12 -> 0` est devenu
	// `12 -> 24`. Elle avait ete ecrite comme un TEMOIN — « voici ce que smooth
	// fait deja » — et elle disait vrai. Mais elle presentait un DEFAUT comme un
	// comportement : `BuildFromPolygons` creait des Face neuves et perdait
	// l'ombrage, alors que `BuildFromIndexed` le RE-DEDUIT des normales des
	// coins. Un attribut qui « survit » grace a un AUTRE chemin ne survit qu'aux
	// operations qui passent par ce chemin-la.
	//
	// ⚠ ET LE TEMOIN NE POUVAIT PAS LE DIRE : il mesure un maillage
	// ENTIEREMENT lisse, ou « tout perdre » et « tout garder » sont les deux
	// seules reponses possibles. C'est la batterie `smooth/`, sur un maillage
	// MIXTE, qui distingue l'heredite d'un `smooth = 1` pose partout.
	{
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			m.faces[f].smooth = 1;
		uint32 avant = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].smooth)
				avant++;
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		uint32 apres = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].smooth)
				apres++;
		Put("{0:<34} smooth {1} -> {2} sur {3} faces (24 = les filles heritent)", "mat/temoin-smooth", avant, apres,
			(uint32)m.faces.Size());
	}

	// ── 12. SURVIE A LA SOUDURE ─────────────────────────────────────────────
	// ⚠ AJOUTEE EN FIN, comme SelOrderBattery et LinkedBattery le font au niveau
	// des batteries : une insertion AU MILIEU decale toutes les lignes suivantes
	// et `--check` les signale comme des divergences alors qu'aucune valeur n'a
	// bouge. Erreur commise puis corrigee ici : 2 fausses divergences.
	// Le cube importe duplique ses coins par face (24 sommets pour 8 positions).
	// Une soudure par distance les fusionne : les faces SURVIVANTES doivent
	// garder leur index. C'est le cas le plus proche d'un import reel, ou le
	// premier geste de l'utilisateur est « Remove Doubles ».
	{
		NkEditMesh m;
		makeTwoIslands(m);
		const uint32 avant = countMat(m, 1);
		const uint32 vAvant = (uint32)m.verts.Size();
		m.SelectAll();
		NkMergeParams mp;
		mp.mode = NkMergeParams::NK_Mode_By_Distance;
		mp.distance = 0.001f;
		const bool ok = m.MergeSelectedVerts(mp);
		Put("{0:<34} slot1 {1} -> {2} | sommets {3} -> {4} ok={5}", "mat/survie-soudure", avant, countMat(m, 1), vAvant,
			(uint32)m.verts.Size(), ok ? 1 : 0);
	}
}

// ── HISTORIQUE ANNULER / REFAIRE DU MAILLAGE ────────────────────────────────
// POURQUOI CETTE BATTERIE EXISTE
// `NkEditHistory` etait, au 2026-08-22, un SYSTEME ENTIER NON PROUVE : aucune de
// ses methodes n'etait appelee par un banc console du depot. Mesure de la
// colonne trois (cf. NKRenderer/ROADMAP.md) : `Commit`, `CanUndo`, `UndoCount`,
// `SetLimit`, `Undo`, `Redo` -- zero couverture.
//
// ⚠️ Le harnais contenait pourtant deja `h.Undo(g)` : c'est l'historique du
// GRAPHE (NkGraph), pas celui du maillage. Un comptage par mot-cle declarait
// donc l'annulation couverte. C'est la raison pour laquelle cette batterie
// existe, et la raison pour laquelle elle nomme ses cas `hist/` et non `undo/`.
//
// CE QUE MESURE LA SIGNATURE
// Un HACHAGE D'ETAT COMPLET (positions, index de materiau, selection, rangs de
// selection) plutot qu'un compte de sommets : une annulation qui restaure le bon
// NOMBRE de sommets aux MAUVAISES positions passerait un comptage.
//
// REGIMES COUVERTS : aller-retour simple et en chaine, pile vide, plafond,
// branche abandonnee, et la survie des attributs (materiau par face, selection,
// ordre de selection). NON COUVERT : la concurrence (l'historique n'est pas
// thread-safe et ne pretend pas l'etre) et le cout memoire des instantanes.
// ⚠️ CES SEPT CAS SAVENT ECHOUER — VERIFIE, PAS SUPPOSE (2026-08-22).
// Une batterie verte du premier coup sur un systeme jamais exerce doit etre
// suspectee avant d'etre crue : c'est « reussir pour la mauvaise raison ».
// Deux defauts ont donc ete injectes dans NkEditHistory, puis retires :
//   • EM_PushCapped jetant le plus RECENT au lieu du plus ancien
//       -> hist/plafond : « x 0.5 -> 0.5 » au lieu de « -> 2.5 »
//   • Commit ne vidant plus la pile de refaire
//       -> hist/branche-abandonnee : « apresNouveauCommit=1 » au lieu de 0,
//          « canRedo=1 » au lieu de 0
// Dans les deux essais, les CINQ autres cas sont restes verts : les cas ne se
// contaminent pas entre eux. Un garde-fou qu'on n'a pas vu echouer ne garde rien.
static void HistoryBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);

	// Hachage d'ETAT COMPLET. On veut qu'un octet qui bouge se voie : un
	// aller-retour d'annulation doit rendre un etat IDENTIQUE, pas un etat
	// « de la meme taille ».
	auto empreinte = [](const NkEditMesh &m) -> uint64 {
		uint64 h = 1469598103934665603ull; // FNV-1a 64
		auto mange = [&h](const void *p, uint32 n) {
			const unsigned char *b = (const unsigned char *)p;
			for (uint32 i = 0; i < n; ++i) {
				h ^= (uint64)b[i];
				h *= 1099511628211ull;
			}
		};
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i) {
			mange(&m.verts[i].pos, (uint32)sizeof(NkVec3f));
			mange(&m.verts[i].sel, 1u);
			mange(&m.verts[i].selOrder, (uint32)sizeof(uint32));
		}
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			mange(&m.faces[f].alive, 1u);
			mange(&m.faces[f].sel, 1u);
			mange(&m.faces[f].material, (uint32)sizeof(uint16));
		}
		return h;
	};

	auto cube = [&](NkEditMesh &m) {
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
	};

	// ── 1. ALLER-RETOUR : annuler rend l'etat EXACT, refaire rend le mute ────
	{
		NkEditMesh m;
		cube(m);
		NkEditHistory h;
		const uint64 avant = empreinte(m);
		h.Commit(m); // pre-etat, AVANT la mutation
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		const uint64 mute = empreinte(m);
		const bool undo = h.Undo(m);
		const uint64 apresUndo = empreinte(m);
		const bool redo = h.Redo(m);
		const uint64 apresRedo = empreinte(m);
		Put("{0:<34} undo={1} redo={2} | retourExact={3} refaitExact={4} muteDifferent={5}", "hist/aller-retour",
			undo ? 1 : 0, redo ? 1 : 0, apresUndo == avant ? 1 : 0, apresRedo == mute ? 1 : 0, mute != avant ? 1 : 0);
	}

	// ── 2. PILE VIDE : ne ment pas, ne casse rien ────────────────────────────
	{
		NkEditMesh m;
		cube(m);
		NkEditHistory h;
		const uint64 avant = empreinte(m);
		const bool u = h.Undo(m);
		const bool r = h.Redo(m);
		Put("{0:<34} undoVide={1} (0 attendu) redoVide={2} (0 attendu) etatIntact={3} canUndo={4}", "hist/pile-vide",
			u ? 1 : 0, r ? 1 : 0, empreinte(m) == avant ? 1 : 0, h.CanUndo() ? 1 : 0);
	}

	// ── 3. PLAFOND : jette le PLUS ANCIEN, pas le plus recent ────────────────
	// Le sens compte : jeter le plus recent rendrait l'annulation inutile.
	{
		NkEditMesh m;
		cube(m);
		NkEditHistory h;
		h.SetLimit(3);
		const float32 x0 = m.verts[0].pos.x; // referentiel : sans lui, x final ne prouve rien
		// Cinq mutations distinctes, chacune precedee de son Commit.
		for (int32 k = 0; k < 5; ++k) {
			h.Commit(m);
			m.verts[0].pos.x += 1.f; // mutation minimale et tracable
		}
		const uint32 prof = h.UndoCount();
		// On remonte tout ce qu'on peut : avec un plafond de 3, on doit revenir a
		// x0 + 2 (les deux plus anciens points de retour ont ete jetes), pas a x0.
		// ⚠️ ON COMPTE LES REMONTEES ET ON RAPPELLE x0. Premiere version de ce cas :
		// elle affichait « x=2.5 » sans dire d'ou l'on part ni combien de retours ont
		// eu lieu -- donc invérifiable, et incapable de distinguer « 3 retours sur la
		// bonne pile » de « 2 retours seulement ». Un chiffre sans son referentiel
		// n'est pas une mesure.
		uint32 remontees = 0;
		while (h.CanUndo() && h.Undo(m))
			remontees++;
		Put("{0:<34} profondeur={1} (3 attendue) remontees={2} | x {3:.1f} -> {4:.1f} (x0+2 attendu : 2 plus anciens "
			"jetes)",
			"hist/plafond", prof, remontees, x0, m.verts[0].pos.x);
	}

	// ── 4. BRANCHE ABANDONNEE : un commit apres annulation invalide le refaire ─
	{
		NkEditMesh m;
		cube(m);
		NkEditHistory h;
		h.Commit(m);
		m.verts[0].pos.x += 1.f;
		h.Undo(m);
		const uint32 refaisableAvant = h.RedoCount();
		h.Commit(m); // nouvelle branche
		m.verts[0].pos.y += 1.f;
		Put("{0:<34} refaisableAvant={1} (1 attendu) apresNouveauCommit={2} (0 attendu) canRedo={3}",
			"hist/branche-abandonnee", refaisableAvant, h.RedoCount(), h.CanRedo() ? 1 : 0);
	}

	// ── 5. LE MATERIAU PAR FACE SURVIT A L'ANNULATION ────────────────────────
	// Le lien entre les deux chantiers de la nuit, et il n'avait jamais ete
	// verifie. L'instantane est une COPIE de NkEditMesh, donc l'index de materiau
	// devrait suivre « par construction » -- mais « par construction » est
	// exactement le genre d'affirmation qui se revele fausse le jour ou un champ
	// est ajoute apres coup. On le mesure au lieu de le supposer.
	{
		NkEditMesh m;
		cube(m);
		uint32 fz = 0;
		float32 meilleur = -2.f;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			const float32 d = m.faces[f].normal.Dot({0.f, 0.f, 1.f});
			if (d > meilleur) {
				meilleur = d;
				fz = f;
			}
		}
		m.faces[fz].material = 7;
		NkEditMesh::MaterialSlot slot;
		slot.id = 4242;
		m.materialSlots.PushBack(slot);

		auto compte7 = [](const NkEditMesh &x) {
			uint32 n = 0;
			for (uint32 f = 0; f < (uint32)x.faces.Size(); ++f)
				if (x.faces[f].alive && x.faces[f].material == 7)
					n++;
			return n;
		};
		const uint32 avant = compte7(m);

		NkEditHistory h;
		h.Commit(m);
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		const uint32 apresSubdiv = compte7(m);
		h.Undo(m);
		Put("{0:<34} slot7 {1} -> {2} -> {3} (retour a {4} attendu) | slots={5} id={6}", "hist/materiau-survit", avant,
			apresSubdiv, compte7(m), avant, (uint32)m.materialSlots.Size(),
			m.materialSlots.Size() ? m.materialSlots[(uint32)m.materialSlots.Size() - 1].id : 0u);
	}

	// ── 6. LA SELECTION ET SON ORDRE SURVIVENT ───────────────────────────────
	// L'ordre de selection n'est pas un detail : « fusionner au premier / au
	// dernier » en depend (famille `ordre/`). Une annulation qui rend la bonne
	// selection dans le mauvais ORDRE casserait ces commandes en silence.
	{
		NkEditMesh m;
		cube(m);
		// La selection passe par SetVertSelection (tableau ENTIER), comme le fait
		// l'editeur : c'est lui qui attribue les rangs de selection.
		NkVector<uint8> f1;
		f1.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			f1[i] = (i < 4) ? (uint8)1 : (uint8)0;
		m.SetVertSelection(f1.Data(), (uint32)f1.Size());
		uint32 selAvant = 0, ordreAvant = 0;
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i)
			if (m.verts[i].sel) {
				selAvant++;
				ordreAvant += m.verts[i].selOrder;
			}
		NkEditHistory h;
		h.Commit(m);
		NkVector<uint8> f2;
		f2.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			f2[i] = (i == 9) ? (uint8)1 : (uint8)0;
		m.SetVertSelection(f2.Data(), (uint32)f2.Size());
		h.Undo(m);
		uint32 selApres = 0, ordreApres = 0;
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i)
			if (m.verts[i].sel) {
				selApres++;
				ordreApres += m.verts[i].selOrder;
			}
		Put("{0:<34} selectionnes {1} -> {2} | somme des rangs {3} -> {4} (identiques attendus)",
			"hist/selection-survit", selAvant, selApres, ordreAvant, ordreApres);
	}

	// ── 7. ANNULATIONS EN CHAINE : trois mutations, trois retours ────────────
	{
		NkEditMesh m;
		cube(m);
		NkEditHistory h;
		const uint64 origine = empreinte(m);
		for (int32 k = 0; k < 3; ++k) {
			h.Commit(m);
			m.verts[(uint32)k].pos.y += 0.5f;
		}
		uint32 remontees = 0;
		while (h.CanUndo() && h.Undo(m))
			remontees++;
		Put("{0:<34} remontees={1} (3 attendues) retourOrigine={2} profondeur={3} refaisables={4}", "hist/chaine",
			remontees, empreinte(m) == origine ? 1 : 0, h.UndoCount(), h.RedoCount());
	}
}

// ── LES SIX OPERATIONS QUI N'AVAIENT AUCUN BANC ─────────────────────────────
// POURQUOI CETTE BATTERIE EXISTE
// Mesure de la colonne trois (cf. NKRenderer/ROADMAP.md, 2026-08-22) : six
// commandes d'edition de `NkEditMesh` n'etaient appelees par AUCUN banc console
// du depot -- `BisectByPlane`, `DeleteSelectedFaces`, `ExtrudeSelectedVertices`,
// `LoopCutFromSelectedEdge`, `MakeFaceFromSelected`, `SpinSelected`.
//
// ⚠️ `SpinSelected` comptait pourtant comme exercee : le harnais contient bien
// « Spin », mais uniquement en LIAISON DE RACCOURCI CLAVIER
// (`t.Bind("mesh.spin", ...)`). L'operation n'etait jamais appelee. C'est le
// motif « compter des noms au lieu de mesurer des usages » -- chercher le NOM
// d'une capacite et chercher son USAGE donnent deux reponses differentes.
//
// CE QUE MESURE LA SIGNATURE
// Pour chaque operation : son booleen de retour, ET l'effet TOPOLOGIQUE attendu
// (comptes de sommets/faces/aretes, bord, non-manifold). Le booleen seul ne
// prouve rien -- une operation peut rendre `true` sans avoir rien change ; c'est
// exactement le faux vert qui avait ete pris en flagrant delit sur
// `mat/survie-extrusion`. D'ou le temoin « avant -> apres » sur chaque ligne.
//
// REGIMES COUVERTS : le cas nominal de chaque operation, plus son REFUS quand la
// selection ne s'y prete pas. NON COUVERT : la qualite geometrique du resultat
// (planeite du chanfrein, regularite du pas de la vis) -- ces bancs mesurent la
// topologie, pas l'esthetique.
static void SixOpsBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	NkVector<NkVertex3D> gv;
	NkVector<uint32> gi;
	MakeGrid(4, gv, gi);

	auto cube = [&](NkEditMesh &m) {
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
	};
	auto grille = [&](NkEditMesh &m) {
		m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		m.RebuildEdges();
	};
	auto facesVivantes = [](const NkEditMesh &m) {
		uint32 n = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				n++;
		return n;
	};
	// Selectionne toutes les copies coincidentes d'une position : le cube duplique
	// ses coins par face, donc « cliquer un coin » en touche plusieurs.
	auto selPos = [](NkEditMesh &m, const NkVec3f &p, float32 eps = 1e-5f) {
		NkVector<uint8> f;
		f.Resize(m.VertCount());
		uint32 n = 0;
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			const bool hit = (m.verts[i].pos - p).Len() < eps;
			f[i] = hit ? (uint8)1 : (uint8)0;
			if (hit)
				n++;
		}
		m.SetVertSelection(f.Data(), (uint32)f.Size());
		return n;
	};

	// ── 1. SUPPRIMER LES FACES SELECTIONNEES ────────────────────────────────
	// Supprimer une face d'un cube ouvre un TROU : le bord passe de 0 a 4 aretes.
	// C'est cet invariant qu'on mesure, pas le seul compte de faces.
	{
		NkEditMesh m;
		cube(m);
		const Sig avant = Signature(m);
		// Selectionne la face +Z par ses quatre coins.
		uint32 fz = 0;
		float32 best = -2.f;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			const float32 d = m.faces[f].normal.Dot({0.f, 0.f, 1.f});
			if (d > best) {
				best = d;
				fz = f;
			}
		}
		NkVector<NkEmId> boucle;
		m.GetFaceVerts(fz, boucle);
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			fl[i] = 0;
		for (uint32 k = 0; k < (uint32)boucle.Size(); ++k)
			fl[boucle[k]] = 1;
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
		const bool ok = m.DeleteSelectedFaces();
		m.RebuildEdges();
		const Sig apres = Signature(m);
		Put("{0:<34} ok={1} faces {2} -> {3} | bord {4} -> {5} (un trou s ouvre) nonmanif={6}", "ops/supprimer-faces",
			ok ? 1 : 0, avant.faces, apres.faces, avant.boundary, apres.boundary, apres.nonManifold);
	}

	// ── 2. SUPPRIMER SANS RIEN DE SELECTIONNE : doit REFUSER ────────────────
	// Le refus compte autant que l'effet : une commande qui « reussit » sur une
	// selection vide detruirait le modele au premier raccourci mal frappe.
	{
		NkEditMesh m;
		cube(m);
		m.SelectNone();
		const uint32 avant = facesVivantes(m);
		const bool ok = m.DeleteSelectedFaces();
		Put("{0:<34} ok={1} (0 attendu) faces {2} -> {3} (inchange attendu)", "ops/supprimer-refus", ok ? 1 : 0, avant,
			facesVivantes(m));
	}

	// ── 3. EXTRUDER DES SOMMETS -> ARETES FIL ───────────────────────────────
	// L'extrusion de sommet ne cree pas de surface : elle cree des « faces » a
	// deux sommets, les aretes fil de Blender. Le compte de FACES ne doit donc
	// pas bouger comme pour une extrusion de face -- c'est le piege de ce cas.
	{
		NkEditMesh m;
		cube(m);
		const uint32 vAvant = m.VertCount();
		const uint32 fAvant = facesVivantes(m);
		selPos(m, m.verts[0].pos);
		NkExtrudeParams p;
		p.offset = 0.4f;
		const bool ok = m.ExtrudeSelectedVertices(p);
		m.RebuildEdges();
		// ⚠️ ON SEPARE FACES PLEINES ET ARETES FIL. Premiere version de ce cas :
		// elle affichait « faces pleines 6 -> 9 » en comptant TOUTES les faces
		// vivantes -- or l extrusion de sommet ne cree aucune surface, elle cree
		// des faces a DEUX sommets (les aretes fil de Blender). Le libelle mentait
		// sur ce qu il comptait, et c est precisement le piege que le commentaire
		// d en-tete annonce.
		uint32 pleines = 0, fils = 0;
		{
			NkVector<NkEmId> b;
			for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
				if (!m.faces[f].alive)
					continue;
				b.Clear();
				m.GetFaceVerts(f, b);
				if (b.Size() >= 3)
					pleines++;
				else if (b.Size() == 2)
					fils++;
			}
		}
		Put("{0:<34} ok={1} sommets {2} -> {3} | faces pleines {4} -> {5} (INCHANGE attendu) aretes fil={6}",
			"ops/extruder-sommets", ok ? 1 : 0, vAvant, m.VertCount(), fAvant, pleines, fils);
	}

	// ── 4. FAIRE UNE FACE DEPUIS LA SELECTION (touche F) ────────────────────
	// On supprime une face puis on la RECONSTRUIT depuis les quatre coins du
	// trou : le bord doit revenir a 0. C'est l'aller-retour qui prouve
	// l'operation, pas un simple « +1 face ».
	{
		NkEditMesh m;
		cube(m);
		uint32 fz = 0;
		float32 best = -2.f;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			const float32 d = m.faces[f].normal.Dot({0.f, 0.f, 1.f});
			if (d > best) {
				best = d;
				fz = f;
			}
		}
		NkVector<NkEmId> boucle;
		m.GetFaceVerts(fz, boucle);
		NkVector<NkVec3f> coins;
		for (uint32 k = 0; k < (uint32)boucle.Size(); ++k)
			coins.PushBack(m.verts[boucle[k]].pos);
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			fl[i] = 0;
		for (uint32 k = 0; k < (uint32)boucle.Size(); ++k)
			fl[boucle[k]] = 1;
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
		m.DeleteSelectedFaces();
		m.RebuildEdges();
		const Sig troue = Signature(m);
		// Re-selectionne les memes positions (les indices ont pu bouger) puis F.
		NkVector<uint8> fl2;
		fl2.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			fl2[i] = 0;
			for (uint32 k = 0; k < (uint32)coins.Size(); ++k)
				if ((m.verts[i].pos - coins[k]).Len() < 1e-5f)
					fl2[i] = 1;
		}
		m.SetVertSelection(fl2.Data(), (uint32)fl2.Size());
		const bool ok = m.MakeFaceFromSelected();
		m.RebuildEdges();
		const Sig refait = Signature(m);
		Put("{0:<34} ok={1} faces {2} -> {3} | bord {4} -> {5} (retour a 0 attendu)", "ops/faire-face", ok ? 1 : 0,
			troue.faces, refait.faces, troue.boundary, refait.boundary);
	}

	// ── 5. COUPE DE BOUCLE (Ctrl+R) ─────────────────────────────────────────
	// Sur une grille de quads, inserer une boucle ajoute des sommets ET des
	// faces sans ouvrir de bord ni creer de non-manifold.
	{
		NkEditMesh m;
		grille(m);
		const Sig avant = Signature(m);
		// Une arete interieure : ses DEUX extremites selectionnees.
		bool pose = false;
		for (uint32 h = 0; h < (uint32)m.hedges.Size() && !pose; ++h) {
			const uint32 o = m.hedges[h].origin;
			const uint32 d = m.hedges[m.hedges[h].next].origin;
			if (o >= m.VertCount() || d >= m.VertCount())
				continue;
			NkVector<uint8> fl;
			fl.Resize(m.VertCount());
			for (uint32 i = 0; i < m.VertCount(); ++i)
				fl[i] = (i == o || i == d) ? (uint8)1 : (uint8)0;
			m.SetVertSelection(fl.Data(), (uint32)fl.Size());
			pose = true;
		}
		NkLoopCutParams p;
		p.cuts = 1;
		const bool ok = m.LoopCutFromSelectedEdge(p);
		m.RebuildEdges();
		const Sig apres = Signature(m);
		Put("{0:<34} ok={1} sommets {2} -> {3} faces {4} -> {5} | nonmanif={6} bord {7} -> {8}", "ops/coupe-de-boucle",
			ok ? 1 : 0, avant.verts, apres.verts, avant.faces, apres.faces, apres.nonManifold, avant.boundary,
			apres.boundary);
	}

	// ── 6. VIS / REVOLUTION (SpinSelected) ──────────────────────────────────
	// Une revolution de 360 degres en 12 pas autour de Y, sur une grille : elle
	// doit multiplier la geometrie. `duplicate=false` -> la source est deplacee.
	{
		NkEditMesh m;
		grille(m);
		m.SelectAll();
		const Sig avant = Signature(m);
		NkSpinParams p;
		// ⚠️ AXE DECALE, ET C EST LE FOND DU CAS. Premiere version : centre a
		// l origine, donc l axe TRAVERSAIT la grille -- la surface balayee se
		// recoupait elle-meme et rendait 88 aretes non-manifold. Ce chiffre ne
		// disait rien du code : il disait que la FIGURE etait mal choisie. Un tour
		// de potier tourne autour d un axe EXTERIEUR au profil.
		p.center = {-3.f, 0.f, 0.f};
		p.axis = {0.f, 1.f, 0.f};
		p.angle = 3.14159265f; // demi-tour : evite le recouvrement exact du tour complet
		p.steps = 6;
		p.duplicate = true;
		const bool ok = m.SpinSelected(p, NkMat4f::Identity());
		m.RebuildEdges();
		const Sig apres = Signature(m);
		Put("{0:<34} ok={1} sommets {2} -> {3} faces {4} -> {5} | nonmanif {6} -> {7} (temoin)", "ops/vis-revolution",
			ok ? 1 : 0, avant.verts, apres.verts, avant.faces, apres.faces, avant.nonManifold, apres.nonManifold);
	}

	// ── 7. COUPE PAR UN PLAN (Bisect) ───────────────────────────────────────
	// Le plan Y=0 traverse le cube en son milieu : la coupe doit AJOUTER des
	// sommets sur l'intersection, sans ouvrir le volume.
	{
		NkEditMesh m;
		cube(m);
		m.SelectAll();
		const Sig avant = Signature(m);
		const bool ok = m.BisectByPlane({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, NkMat4f::Identity());
		m.RebuildEdges();
		const Sig apres = Signature(m);
		// ⚠️ LE NON-MANIFOLD EST DONNE AVANT ET APRES. Sans son temoin, « nonmanif=18 »
		// ne dit pas si la coupe l a INTRODUIT ou s il etait deja la -- et la
		// signature mesure sur l IDENTITE SOUDEE, ou des sommets coincidents crees
		// par la coupe peuvent confondre deux aretes distinctes. Le chiffre est
		// donc une OBSERVATION a instruire, pas un verdict sur BisectByPlane.
		Put("{0:<34} ok={1} sommets {2} -> {3} faces {4} -> {5} | bord {6} -> {7} nonmanif {8} -> {9}",
			"ops/coupe-par-plan", ok ? 1 : 0, avant.verts, apres.verts, avant.faces, apres.faces, avant.boundary,
			apres.boundary, avant.nonManifold, apres.nonManifold);
	}
}

// ── LES FAMILLES, CONSTRUITES SANS APPLICATION (22/09, Q10.1) ──────────────
// CE QUE CE BANC PROUVE, ET POURQUOI IL FALLAIT LE PROUVER
// Les constructeurs de familles ont quitte NKCraft pour NKRenderer, afin que
// Noge, Nogee et NKScena puissent s'en servir. « Ils ont demenage » est une
// phrase ; ce banc est la mesure. Il tourne dans un binaire de CONSOLE : aucune
// fenetre, aucun GPU, aucun noeud de scene, aucun `Demo3DHost*`. S'il construit
// une porte chinoise de 21 pieces ici, alors n'importe quel hote le peut.
//
// ⚠️ LES ATTENDUS NE SONT PAS DICTES A LA MAIN. Un nombre de pieces recopie se
//    perime au premier ajout de detail. On mesure des INVARIANTS : chaque piece
//    a un nom NON VIDE et une matiere, aucun nom n'est en double, les indices
//    designent des sommets qui existent, le nombre d'indices est un multiple de
//    3, et l'objet POSE SUR LE SOL (y minimal a zero, a un millimetre pres,
//    puisque c'est le contrat des coordonnees objet).
//
// ⚠️ ET LE NIVEAU DE DETAIL EST COMPARE A LUI-MEME : « detaille » doit produire
//    STRICTEMENT plus de faces que « simple » sur la meme famille. C'est le seul
//    critere qui ne depende d'aucun chiffre grave.
// ── CONSTRUIRE UNE FAMILLE ET L'ECRIRE EN .OBJ (25/09, Q17) ──────────────────
// Pourquoi ici, et pas un second constructeur en Python : l'ajustement de
// parametres par projection doit optimiser LA FAMILLE REELLE, celle qui sera
// posee dans la scene. Une reimplementation approchee optimiserait une autre
// geometrie et rendrait des parametres justes pour elle seule -- la famille de
// defauts « mesurer une reconstruction au lieu de la chose ».
// Ce mode n'ouvre aucune fenetre et ne touche pas au GPU.
//
// USAGE : --famille-obj <sortie.obj> --nom <famille> [--style S] [--largeur L]
//         [--hauteur H] [--profondeur P] [--nombre N] [--fenetres F] [--simple]
// L'ECRITURE .OBJ, PARTAGEE PAR LES DEUX MODES (un seul fichier, un balayage).
// Deux ecritures separees divergeraient, et la comparaison « identique au bit »
// comparerait alors deux formats.
static bool EcrireObj(const char *chemin, const NkVector<renderer::NkFamilyPart> &pieces, int32 n) {
	FILE *f = fopen(chemin, "wb");
	if (!f)
		return false;
	fprintf(f, "# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis - Rihen\n");
	uint32 base = 1;
	for (int32 i = 0; i < n; ++i) {
		const renderer::NkFamilyPart &q = pieces[(usize)i];
		fprintf(f, "g %s\n", q.name);
		for (usize v = 0; v < q.verts.Size(); ++v)
			fprintf(f, "v %.6f %.6f %.6f\n", (double)q.verts[v].pos.x, (double)q.verts[v].pos.y,
					(double)q.verts[v].pos.z);
		for (usize k = 0; k + 2 < q.indices.Size(); k += 3)
			fprintf(f, "f %u %u %u\n", base + q.indices[k], base + q.indices[k + 1], base + q.indices[k + 2]);
		base += (uint32)q.verts.Size();
	}
	fclose(f);
	return true;
}

static int32 FamilleVersObj(int32 argc, char **argv) {
	renderer::NkFamilyParams p;
	const char *sortie = nullptr;
	p.detaille = true;
	for (int32 i = 1; i < argc; ++i) {
		auto suivant = [&](const char *cle) -> const char * {
			return (strcmp(argv[i], cle) == 0 && i + 1 < argc) ? argv[++i] : nullptr;
		};
		if (const char *v = suivant("--famille-obj"))
			sortie = v;
		else if (const char *v = suivant("--nom"))
			snprintf(p.family, sizeof(p.family), "%s", v);
		else if (const char *v = suivant("--style"))
			snprintf(p.style, sizeof(p.style), "%s", v);
		else if (const char *v = suivant("--largeur"))
			p.width = (float32)atof(v);
		else if (const char *v = suivant("--hauteur"))
			p.height = (float32)atof(v);
		else if (const char *v = suivant("--profondeur"))
			p.depth = (float32)atof(v);
		else if (const char *v = suivant("--nombre"))
			p.number = atoi(v);
		else if (const char *v = suivant("--fenetres"))
			p.fenetres = atoi(v);
		else if (strcmp(argv[i], "--simple") == 0)
			p.detaille = false;
	}
	if (!sortie || !p.family[0]) {
		NkLog::Instance().Error("--famille-obj demande aussi --nom <famille>");
		return 2;
	}
	// LES FAMILLES EN FICHIERS (Q16) : chargees AVANT de construire. Sans projet
	// ni application ici -- le banc lit le dossier du depot.
	{
		char pq[256] = {0};
		const int32 nf = renderer::NkFamilyFileLoad("data/familles", pq, sizeof(pq));
		printf("FAMILLES_FICHIERS %d lue(s) dans data/familles%s%s\n", (int)nf, pq[0] ? " ; " : "", pq);
		fflush(stdout);
	}
	NkVector<renderer::NkFamilyPart> pieces;
	char pourquoi[256] = {0};
	// ── `--fichier-seul` : SANS LE REPLI C++ (mutation, Q16) ──────────────────
	// ⚠️ ELLE EXISTE PARCE QUE MON PREMIER « IDENTIQUE AU BIT » ETAIT FAUX. Avec
	//    le repli, un interprete qui echoue rend quand meme le bon objet : le md5
	//    est vert, et il est vert GRACE AU DEFAUT. La preuve doit pouvoir echouer,
	//    donc elle doit pouvoir couper le repli.
	bool fichierSeul = false;
	for (int32 i = 1; i < argc; ++i)
		if (strcmp(argv[i], "--fichier-seul") == 0)
			fichierSeul = true;
	const int32 n = fichierSeul ? renderer::NkFamilyFileBuild(p, pieces, pourquoi, sizeof(pourquoi))
								: renderer::NkFamilyBuild(p, pieces, pourquoi, sizeof(pourquoi));
	if (n <= 0) {
		// Le refus va AUSSI sur la sortie standard : un banc dont le motif part
		// dans un journal qu'on ne lit pas est un banc muet.
		printf("FAMILLE_REFUS n=%d motif=%s\n", (int)n, pourquoi[0] ? pourquoi : "(aucun motif ecrit)");
		fflush(stdout);
		NkLog::Instance().Error("famille refusee : {0}", pourquoi);
		return 1;
	}
	if (!EcrireObj(sortie, pieces, n)) {
		// ⚠️ UN BANC MUET SUR L'ECHEC D'ECRITURE M'A FAIT CROIRE A UN PLANTAGE :
		//    le dossier de sortie n'existait pas, la famille etait parfaitement
		//    construite, et je bisectais une recette saine.
		printf("FAMILLE_ECHEC ecriture impossible : %s (le dossier existe-t-il ?)\n", sortie);
		fflush(stdout);
		NkLog::Instance().Error("ecriture impossible : {0}", sortie);
		return 1;
	}
	uint32 base = 0;
	for (int32 i = 0; i < n; ++i)
		base += (uint32)pieces[(usize)i].verts.Size();
	++base;
	printf("FAMILLE_OBJ %s : %d pieces, %u sommets\n", sortie, (int)n, (unsigned)(base - 1));
	fflush(stdout);
	return 0;
}

// ── BALAYAGE : N JEUX DE PARAMETRES EN UN SEUL PROCESSUS (25/09, Q17) ───────
// ⚠️ IL EXISTE POUR UNE RAISON MESUREE : l'ajustement par projection evalue des
//    dizaines de candidats. Un processus par candidat coute ~0,2 s de LANCEMENT,
//    soit plus que tout le reste -- dans un outil de mesure on s'en moque, dans
//    l'application non. Ici, un seul processus construit tout.
// Le fichier d'entree : une ligne par candidat, « largeur hauteur profondeur
// nombre ». La sortie : <dossier>/000.obj, 001.obj, ...
// USAGE : --famille-balayage <tuples.txt> --nom <famille> --sortie-dir <dossier>
static int32 FamilleBalayage(int32 argc, char **argv) {
	const char *tuples = nullptr, *dossier = nullptr, *nom = nullptr;
	for (int32 i = 1; i < argc; ++i) {
		auto suivant = [&](const char *cle) -> const char * {
			return (strcmp(argv[i], cle) == 0 && i + 1 < argc) ? argv[++i] : nullptr;
		};
		if (const char *v = suivant("--famille-balayage"))
			tuples = v;
		else if (const char *v = suivant("--sortie-dir"))
			dossier = v;
		else if (const char *v = suivant("--nom"))
			nom = v;
	}
	if (!tuples || !dossier || !nom) {
		printf("FAMILLE_ECHEC --famille-balayage demande --nom et --sortie-dir\n");
		return 2;
	}
	{
		char pq[256] = {0};
		(void)renderer::NkFamilyFileLoad("data/familles", pq, sizeof(pq));
	}
	FILE *f = fopen(tuples, "rb");
	if (!f) {
		printf("FAMILLE_ECHEC tuples illisibles : %s\n", tuples);
		return 1;
	}
	char ligne[256];
	int32 k = 0, ok = 0;
	while (fgets(ligne, sizeof(ligne), f)) {
		float32 a[4] = {0.f, 0.f, 0.f, 0.f};
		if (sscanf(ligne, "%f %f %f %f", &a[0], &a[1], &a[2], &a[3]) < 3) {
			++k;
			continue;
		}
		renderer::NkFamilyParams p;
		snprintf(p.family, sizeof(p.family), "%s", nom);
		p.width = a[0];
		p.height = a[1];
		p.depth = a[2];
		p.number = (int32)(a[3] + 0.5f);
		p.detaille = true;
		NkVector<renderer::NkFamilyPart> pieces;
		char pq[256] = {0};
		const int32 n = renderer::NkFamilyBuild(p, pieces, pq, sizeof(pq));
		char chemin[400];
		snprintf(chemin, sizeof(chemin), "%s/%03d.obj", dossier, (int)k);
		if (n > 0 && EcrireObj(chemin, pieces, n))
			++ok;
		++k;
	}
	fclose(f);
	printf("FAMILLE_BALAYAGE %d/%d ecrits dans %s\n", (int)ok, (int)k, dossier);
	fflush(stdout);
	return ok > 0 ? 0 : 1;
}

static void FamillesBattery() {
	struct Cas {
			const char *famille;
			const char *style;
	};

	static const Cas cas[] = {{"porte", "chinois"}, {"porte", "simple"}, {"table", ""}, {"maison", "deux_pans"}};
	for (const Cas &c : cas) {
		NkFamilyParams p;
		snprintf(p.family, sizeof(p.family), "%s", c.famille);
		snprintf(p.style, sizeof(p.style), "%s", c.style);
		p.detaille = true;
		NkVector<NkFamilyPart> pieces;
		char pourquoi[256] = {0};
		const int32 n = NkFamilyBuild(p, pieces, pourquoi, sizeof(pourquoi));

		uint32 sommets = 0, tris = 0, faces = 0;
		uint32 sansNom = 0, sansMat = 0, doublons = 0, indexFaux = 0, pasMultiple3 = 0;
		float32 bas = 1e30f, haut = -1e30f;
		for (int32 i = 0; i < n; ++i) {
			const NkFamilyPart &q = pieces[(usize)i];
			if (!q.name[0])
				++sansNom;
			if (!q.matiere[0])
				++sansMat;
			for (int32 k = 0; k < i; ++k)
				if (strcmp(pieces[(usize)k].name, q.name) == 0)
					++doublons;
			if ((q.indices.Size() % 3u) != 0u)
				++pasMultiple3;
			for (uint32 k = 0; k < (uint32)q.indices.Size(); ++k)
				if (q.indices[k] >= (uint32)q.verts.Size())
					++indexFaux;
			for (uint32 k = 0; k < (uint32)q.verts.Size(); ++k) {
				const float32 y = q.verts[k].pos.y;
				if (y < bas)
					bas = y;
				if (y > haut)
					haut = y;
			}
			sommets += (uint32)q.verts.Size();
			tris += (uint32)q.indices.Size() / 3u;
			faces += q.faces;
		}
		// le meme objet en « simple » : la comparaison qui ne dicte aucun chiffre
		NkFamilyParams ps = p;
		ps.detaille = false;
		NkVector<NkFamilyPart> simples;
		char pq2[256] = {0};
		const int32 ns = NkFamilyBuild(ps, simples, pq2, sizeof(pq2));
		uint32 facesSimple = 0;
		for (int32 i = 0; i < ns; ++i)
			facesSimple += simples[(usize)i].faces;

		char nom[64];
		snprintf(nom, sizeof(nom), "famille/%s%s%s", c.famille, c.style[0] ? "-" : "", c.style);
		Put("{0:<34} pieces={1} sommets={2} tris={3} faces={4} | simple={5} detail>simple={6} | sansnom={7} "
			"sansmat={8} doublons={9} index-faux={10} tri3={11} bas={12:.4f} haut={13:.3f}",
			nom, n, sommets, tris, faces, facesSimple, (faces > facesSimple) ? 1 : 0, sansNom, sansMat, doublons,
			indexFaux, (pasMultiple3 == 0u) ? 1 : 0, (n > 0) ? bas : 0.f, (n > 0) ? haut : 0.f);
	}

	// ── LE REFUS NOMME, ET LES VALEURS AUTORISEES ──────────────────────────
	// ⚠️ CE CAS EXISTE A CAUSE D'UN DEFAUT PAYE : le 21/09, le modele a ecrit
	//    `silhouette vase` et le DOCUMENT ENTIER a ete refuse. Un champ enumere
	//    doit dire ses valeurs, et une valeur inconnue doit etre CORRIGEE vers le
	//    defaut nomme -- pas faire tout perdre.
	{
		NkFamilyParams p;
		snprintf(p.family, sizeof(p.family), "%s", "soucoupe");
		NkVector<NkFamilyPart> v;
		char pourquoi[256] = {0};
		const int32 n = NkFamilyBuild(p, v, pourquoi, sizeof(pourquoi));
		char rempl[32] = {0};
		const bool okVase = NkFamilyAllowedValue("revolution", "silhouette", "vase", rempl, sizeof(rempl));
		char r2[32] = {0};
		const bool okConique = NkFamilyAllowedValue("revolution", "silhouette", "conique", r2, sizeof(r2));
		char r3[32] = {0};
		const bool okStyle = NkFamilyAllowedValue("porte", "style", "gothique", r3, sizeof(r3));
		uint32 nbFam = 0;
		while (NkFamilyName((int32)nbFam))
			++nbFam;
		Put("{0:<34} inconnue->refus={1} pieces={2} | 'vase' refuse={3} corrige='{4}' | 'conique' accepte={5} | "
			"'gothique' refuse={6} corrige='{7}' | familles={8}",
			"famille/valeurs-autorisees", (n < 0) ? 1 : 0, (int32)v.Size(), okVase ? 0 : 1, rempl, okConique ? 1 : 0,
			okStyle ? 0 : 1, r3, nbFam);
	}
}

// ── LE BALAYAGE D'UN PROFIL LE LONG D'UNE COURBE (21/09) ───────────────────
// POURQUOI CE BANC EXISTE
// NkEditMesh::BuildSweep a ete ecrit pour le COYAU d'un toit chinois : une
// piece dont la courbure ne s'obtient ni par revolution (l'axe n'existe pas) ni
// par extrusion droite. Le piege du balayage n'est pas le maillage, c'est
// L'ORIENTATION du profil le long du chemin, et il est SILENCIEUX : un tube
// vrille se compile, s'affiche, et n'a l'air faux que de pres.
//
// ⚠️ LES QUATRE CAS SONT CHOISIS CONTRE LE REPERE DE FRENET, pas pour flatter
//    le notre. Frenet est le choix « evident » : il est cite partout. Il a deux
//    defauts que ces cas mesurent -- il n'existe pas quand la courbure est nulle
//    (cas 1, segment droit), et il SE RETOURNE de 180 degres a un point
//    d'inflexion (cas 3, chemin en S). Un banc qui ne ferait que le quart de
//    cercle (cas 2) verdirait avec Frenet comme avec la rotation minimale, et ne
//    prouverait donc rien du choix fait dans le code.
//
// LE NEGATIF, MESURE LE 21/09 (deux mutations posees dans NkEditMesh.cpp, puis
// RETIREES) -- sans lui, quatre lignes vertes ne prouveraient que d'avoir tourne.
//   (a) repere de FRENET discret a la place de la rotation minimale :
//       inflexion-en-S passe de saut/pas 1.0071 a 4.1632. Les cas 1 et 2 restent
//       verts, et c'est le fait interessant : ils ne discriminent PAS Frenet.
//   (b) vrille artificielle de 0.2 rad par station : quart-de-cercle passe de
//       ecart-hors-plan 0.000000 a 0.427850, inflexion-en-S a 4.1211.
// ⚠️ CE QUE CE BANC NE COUVRE PAS, et la mesure le dit : le cas 1 (chemin droit)
//    n'a rougi sous AUCUNE des deux mutations. Son critere de rayon constant est
//    invariant par rotation du profil autour de l'axe -- il juge la topologie et
//    la fermeture, pas l'orientation. Le prendre pour un temoin de la vrille
//    serait l'erreur exacte que ce fichier documente ailleurs.
//
// Aucun attendu n'est dicte par l'oeil : le cas 1 se juge par une identite
// (Euler V-E+F = 2 sur un tube ferme, rayon constant), le cas 2 par une
// invariance geometrique (une courbe PLANE ne doit pas faire tourner le profil
// hors de son plan), le cas 3 par une continuite (aucun saut entre deux anneaux
// voisins), le cas 4 par un refus nomme.
static void SweepBattery() {
	// Profil carre de demi-cote r, contour FERME, parcouru dans un sens fixe.
	const float32 r = 0.5f;
	const NkVec2f prof[4] = {{-r, -r}, {r, -r}, {r, r}, {-r, r}};

	// ── 1. CHEMIN DROIT : la ou Frenet n'existe pas ─────────────────────────
	{
		NkVec3f chemin[5];
		for (uint32 i = 0; i < 5; ++i)
			chemin[i] = {0.f, 0.f, (float32)i}; // 4 segments le long de +Z
		NkEditMesh m;
		const bool ok = m.BuildSweep(prof, 4, chemin, 5, true, true);
		m.RebuildEdges();
		const Sig s2 = Signature(m);
		// Rayon : distance de chaque sommet a l'axe du chemin (ici l'axe Z).
		float32 rmin = 1e9f, rmax = 0.f;
		for (uint32 v = 0; v < (uint32)m.verts.Size(); ++v) {
			const NkVec3f &q = m.verts[v].pos;
			const float32 d = sqrtf(q.x * q.x + q.y * q.y);
			if (d < rmin)
				rmin = d;
			if (d > rmax)
				rmax = d;
		}
		// COHERENCE INTERNE, pas attendu dicte : un tube bouche est une sphere
		// topologique, donc V - E + F = 2. Le compteur juge la topologie sans
		// qu'on lui souffle le nombre de faces.
		const int32 euler = (int32)s2.verts - (int32)s2.edges + (int32)s2.faces;
		Put("{0:<34} ok={1} sommets={2} faces={3} aretes={4} | euler={5} rayon {6:.4f}..{7:.4f} bord={8} "
			"nonmanif={9}",
			"sweep/chemin-droit", ok ? 1 : 0, s2.verts, s2.faces, s2.edges, euler, rmin, rmax, s2.boundary,
			s2.nonManifold);
	}

	// ── 2. QUART DE CERCLE PLAN : l'invariance hors du plan ─────────────────
	// Le chemin vit dans le plan XZ. Une orientation a rotation minimale ne fait
	// JAMAIS tourner le profil autour de la tangente sur une courbe plane : la
	// composante Y de chaque sommet reste donc exactement +-r. C'est la mesure.
	{
		const uint32 nc = 13;
		NkVec3f chemin[13];
		for (uint32 i = 0; i < nc; ++i) {
			const float32 a = 1.5707963f * (float32)i / (float32)(nc - 1); // 0 -> pi/2
			chemin[i] = {3.f * sinf(a), 0.f, 3.f * (1.f - cosf(a))};
		}
		NkEditMesh m;
		const bool ok = m.BuildSweep(prof, 4, chemin, nc, true, true);
		m.RebuildEdges();
		const Sig s2 = Signature(m);
		float32 pireY = 0.f;
		for (uint32 v = 0; v < (uint32)m.verts.Size(); ++v) {
			const float32 e = fabsf(fabsf(m.verts[v].pos.y) - r);
			if (e > pireY)
				pireY = e;
		}
		const int32 euler = (int32)s2.verts - (int32)s2.edges + (int32)s2.faces;
		Put("{0:<34} ok={1} sommets={2} faces={3} | euler={4} ecart-hors-plan={5:.6f} bord={6} nonmanif={7}",
			"sweep/quart-de-cercle", ok ? 1 : 0, s2.verts, s2.faces, euler, pireY, s2.boundary, s2.nonManifold);
	}

	// ── 3. CHEMIN EN S : le point d'inflexion, la ou Frenet se retourne ─────
	// Deux arcs de courbure opposee. La mesure est une CONTINUITE : le plus grand
	// deplacement d'un meme point du profil entre deux anneaux voisins, rapporte
	// au plus grand pas du chemin. Sans vrille ce rapport reste proche de 1. Un
	// retournement de 180 degres a l'inflexion ferait sauter un coin du profil a
	// l'oppose, soit 2*r*racine(2) = 1.414 d'un coup -- plusieurs fois le pas.
	{
		const uint32 nc = 41;
		NkVec3f chemin[41];
		for (uint32 i = 0; i < nc; ++i) {
			const float32 t = 6.2831853f * (float32)i / (float32)(nc - 1); // 0 -> 2*pi
			chemin[i] = {sinf(t) * 2.f, 0.f, t};						   // sinus : inflexion en t = pi
		}
		NkEditMesh m;
		const bool ok = m.BuildSweep(prof, 4, chemin, nc, true, true);
		m.RebuildEdges();
		const Sig s2 = Signature(m);
		float32 sautMax = 0.f, pasMax = 0.f;
		for (uint32 i = 0; i + 1u < nc; ++i) {
			const NkVec3f d = chemin[i + 1] - chemin[i];
			const float32 pas = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
			if (pas > pasMax)
				pasMax = pas;
		}
		// ⚠️ LES SOMMETS SONT LUS DANS L'ORDRE DE CONSTRUCTION (anneau i, point k),
		//    pas par recherche geometrique : une recherche du « plus proche »
		//    masquerait justement le saut qu'on cherche.
		for (uint32 i = 0; i + 1u < nc; ++i)
			for (uint32 k = 0; k < 4; ++k) {
				const NkVec3f &a = m.verts[i * 4u + k].pos;
				const NkVec3f &b = m.verts[(i + 1u) * 4u + k].pos;
				const NkVec3f d = b - a;
				const float32 l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
				if (l > sautMax)
					sautMax = l;
			}
		const float32 rapport = pasMax > 1e-6f ? sautMax / pasMax : 0.f;
		const int32 euler = (int32)s2.verts - (int32)s2.edges + (int32)s2.faces;
		Put("{0:<34} ok={1} sommets={2} faces={3} | euler={4} saut/pas={5:.4f} (vrille si >> 1) nonmanif={6}",
			"sweep/inflexion-en-S", ok ? 1 : 0, s2.verts, s2.faces, euler, rapport, s2.nonManifold);
	}

	// ── 3bis. LE SENS DU PROFIL, MESURE SUR LA NORMALE REELLEMENT SOUMISE ──
	// PREMIERE VERSION DE CE CAS, ET POURQUOI ELLE ETAIT FAUSSE (21/09)
	// J'avais d'abord juge par le VOLUME SIGNE de l'ordre des sommets, et exige
	// qu'il soit POSITIF -- la convention des manuels. Sur cette base j'ai
	// « corrige » deux endroits du modeleur. Puis j'ai mesure la primitive du
	// depot : le cube unite du modeleur donne un volume signe de -1,000000, la
	// sphere -0,515, le cylindre -0,520. LA CONVENTION DU DEPOT EST L'INVERSE DE
	// CELLE DES MANUELS, et mes deux corrections allaient donc a l'envers. Elles
	// ont ete retirees.
	//
	// ⚠️ LA LECON EST SUR L'INSTRUMENT, PAS SUR LE SIGNE. Le volume signe mesure
	//    l'ORDRE DES SOMMETS ; ce que le rendu eclaire, c'est la NORMALE que
	//    RecomputeNormals calcule et que le maillage soumet. Entre les deux il y
	//    a une convention interne (NkEmFaceCross), et se tromper dessus donne un
	//    instrument exact, coherent, et faux. On mesure donc ce que le rendu
	//    consomme : la normale du sommet, contre la direction qui s'eloigne du
	//    centre de la piece. Et on le CALIBRE sur le cube du depot au lieu de le
	//    decreter : le cube est la reference, le balayage doit lui ressembler.
	{
		auto dehors = [](const NkEditMesh &m) {
			NkVec3f c{0.f, 0.f, 0.f};
			uint32 n = 0;
			for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i) {
				c.x += m.verts[i].pos.x;
				c.y += m.verts[i].pos.y;
				c.z += m.verts[i].pos.z;
				++n;
			}
			if (!n)
				return 0.f;
			c = {c.x / (float32)n, c.y / (float32)n, c.z / (float32)n};
			uint32 ok = 0, tot = 0;
			for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i) {
				const NkVec3f d{m.verts[i].pos.x - c.x, m.verts[i].pos.y - c.y, m.verts[i].pos.z - c.z};
				const NkVec3f &nn = m.verts[i].normal;
				const float32 dd = d.x * nn.x + d.y * nn.y + d.z * nn.z;
				if (fabsf(dd) < 1e-9f)
					continue;
				++tot;
				if (dd > 0.f)
					++ok;
			}
			return tot ? (float32)ok / (float32)tot : 0.f;
		};
		// LA REFERENCE : le cube du depot, passe par la meme RecomputeNormals.
		NkVector<NkVertex3D> cv;
		NkVector<uint32> ci;
		MakeCube(cv, ci);
		NkEditMesh ref;
		ref.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		ref.RecomputeNormals();
		const float32 fRef = dehors(ref);

		NkVec3f chemin[4];
		for (uint32 i = 0; i < 4; ++i)
			chemin[i] = {0.f, 0.f, (float32)i};
		const NkVec2f direct[4] = {{-r, -r}, {r, -r}, {r, r}, {-r, r}};
		const NkVec2f inverse[4] = {{-r, r}, {r, r}, {r, -r}, {-r, -r}};
		NkEditMesh m1, m2;
		m1.BuildSweep(direct, 4, chemin, 4, true, true);
		m2.BuildSweep(inverse, 4, chemin, 4, true, true);
		m1.RecomputeNormals();
		m2.RecomputeNormals();
		const float32 f1 = dehors(m1), f2 = dehors(m2);
		Put("{0:<34} cube-reference={1:.3f} | profil direct={2:.3f} inverse={3:.3f} | insensible={4} conforme={5}",
			"sweep/sens-du-profil", fRef, f1, f2, (f1 == f2) ? 1 : 0, (f1 == fRef && f2 == fRef) ? 1 : 0);
	}

	// ── 4. LE REFUS NOMME : un chemin d'un seul point ───────────────────────
	// Un balayage sans segment n'a pas de sens. La fonction doit rendre faux ET
	// NE RIEN TOUCHER : le maillage garde le cube qu'il contenait. Sans ce cas,
	// « rend faux » serait invérifiable d'un « rend faux apres avoir tout efface ».
	{
		NkVector<NkVertex3D> cv;
		NkVector<uint32> ci;
		MakeCube(cv, ci);
		NkEditMesh m;
		m.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		m.RebuildEdges();
		const Sig avant = Signature(m);
		const NkVec3f un[1] = {{0.f, 0.f, 0.f}};
		const bool ok = m.BuildSweep(prof, 4, un, 1, true, true);
		m.RebuildEdges();
		const Sig apres = Signature(m);
		Put("{0:<34} refus={1} intact={2} | sommets {3} -> {4} faces {5} -> {6}", "sweep/chemin-trop-court", ok ? 0 : 1,
			(avant.verts == apres.verts && avant.faces == apres.faces) ? 1 : 0, avant.verts, apres.verts, avant.faces,
			apres.faces);
	}
}

// ── LA CONVENTION D'ENROULEMENT, MESUREE SANS GPU ───────────────────────────
// POURQUOI CE CAS EXISTE
// Le 2026-08-22, un arbitrage demandant `frontFace = CW` dans tout le moteur a
// ete RETIRE : l'agent rendu avait deduit une convention d'un « cull=FRONT et
// cull=NONE donnent la meme image », et la vraie cause etait un retournement
// vertical manquant dans le generateur GLSL. Il compensait un flip absent par une
// fausse convention. La convention d'enroulement du depot a donc ete declaree
// « question ouverte ».
//
// ⚠️ ELLE NE L'EST PAS COTE CPU, ET CE CAS LE PROUVE SANS ALLUMER DE GPU.
// La question « quelle normale le noyau calcule-t-il pour une boucle donnee ? »
// se tranche par arithmetique, pas par capture d'ecran. Aucun shader, aucun flip,
// aucun etat de rasterisation n'intervient dans NkEmFaceCross.
//
// LA MESURE : on compare la normale que NkEditMesh CALCULE pour chaque face du
// cube a la normale DECLAREE par la primitive dans ses propres donnees. Si les
// deux coincident, la convention du noyau est celle des primitives -- et le
// produit vectoriel CCW standard, lui, donne l'oppose.
//
// ⚠️ Ce cas ne dit RIEN de l'etat de rasterisation a declarer (`frontFace`) :
// c'est une question de rendu, elle depend du GPU et du generateur de shaders, et
// elle reste ouverte. Confondre les deux est exactement l'erreur qui a coute
// l'arbitrage retire. Un banc doit dire ce qu'il ne couvre pas.
static void WindingBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);

	NkEditMesh m;
	m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
	m.RebuildEdges();

	// Pour chaque face vivante : la normale calculee par le noyau, contre la
	// normale portee par les sommets source (la primitive declare la sienne).
	uint32 accord = 0, desaccord = 0;
	float32 pireEcart = 0.f;
	NkVector<NkEmId> boucle;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
		if (!m.faces[f].alive)
			continue;
		boucle.Clear();
		m.GetFaceVerts(f, boucle);
		if (boucle.Size() < 3)
			continue;
		// Normale DECLAREE : celle du premier coin (la primitive donne la meme a
		// tous les coins d'une face plate).
		const NkVec3f declaree = m.verts[boucle[0]].normal;
		const NkVec3f calculee = m.faces[f].normal;
		const float32 d = declaree.Dot(calculee);
		if (d > 0.9f)
			accord++;
		else
			desaccord++;
		const float32 ecart = 1.f - (d < 0.f ? -d : d);
		if (ecart > pireEcart)
			pireEcart = ecart;
	}

	// Le produit vectoriel CCW standard, calcule ICI a la main sur une face
	// connue : il doit donner l'OPPOSE de ce que le noyau calcule.
	//   face du dessus du cube : boucle {3,7,6,2}, normale declaree (0,1,0)
	const NkVec3f p3 = {-0.5f, 0.5f, 0.5f};
	const NkVec3f p7 = {-0.5f, 0.5f, -0.5f};
	const NkVec3f p6 = {0.5f, 0.5f, -0.5f};
	const NkVec3f u = p7 - p3;
	const NkVec3f w = p6 - p3;
	const NkVec3f ccw = {u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x};
	// ccw.y < 0 alors que la primitive declare +Y => face avant = SENS HORAIRE.

	Put("{0:<34} accord={1} desaccord={2} (0 attendu) pire ecart={3:.4f} | CCW sur face +Y = {4:.1f} (negatif "
		"attendu)",
		"enroulement/noyau-contre-primitive", accord, desaccord, pireEcart, ccw.y);
}

// ── SURVIE DU MATERIAU A TRAVERS LES AUTRES OPERATIONS ──────────────────────
// Le materiau par face traverse deja la subdivision lineaire, Catmull-Clark,
// l'extrusion de faces et la soudure (famille `mat/`). Onze operations restaient
// non cablees : toutes passent par le round-trip ToPolygons/BuildFromPolygons,
// qui reconstruit les `Face` a neuf et perd donc tout ce qu'elles portaient.
//
// Cette batterie mesure la survie a travers celles qui ont deja un banc de
// topologie (famille `ops/`), donc celles dont on peut verifier que l'operation
// a REELLEMENT eu lieu -- sans quoi un « materiau conserve » ne prouverait que
// l'inaction.
//
// ⚠️ CHAQUE LIGNE PORTE SON TEMOIN D'ACTIVITE (faces avant -> apres, ou sommets).
// Une operation qui ne fait rien conserve trivialement le materiau : c'est le
// faux vert deja pris en flagrant delit sur `mat/survie-extrusion`.
static void MatSurvieBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	NkVector<NkVertex3D> gv;
	NkVector<uint32> gi;
	MakeGrid(4, gv, gi);

	auto compte = [](const NkEditMesh &m, uint16 slot) {
		uint32 n = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == slot)
				n++;
		return n;
	};
	auto vivantes = [](const NkEditMesh &m) {
		uint32 n = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				n++;
		return n;
	};
	// Pose le slot 1 sur TOUTES les faces vivantes : on veut voir si l'operation
	// ramene des faces au slot 0, pas suivre une face en particulier.
	auto peindre = [&](NkEditMesh &m) {
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				m.faces[f].material = 1;
	};
	auto cube = [&](NkEditMesh &m) {
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
	};
	auto grille = [&](NkEditMesh &m) {
		m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		m.RebuildEdges();
	};
	auto faceVers = [](const NkEditMesh &m, NkVec3f dir) {
		uint32 best = 0;
		float32 bd = -2.f;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			const float32 d = m.faces[f].normal.Dot(dir);
			if (d > bd) {
				bd = d;
				best = f;
			}
		}
		return best;
	};
	auto selFace = [](NkEditMesh &m, uint32 f) {
		NkVector<NkEmId> b;
		m.GetFaceVerts(f, b);
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			fl[i] = 0;
		for (uint32 k = 0; k < (uint32)b.Size(); ++k)
			fl[b[k]] = 1;
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
	};

	// ── 1. SUPPRESSION DE FACES ─────────────────────────────────────────────
	{
		NkEditMesh m;
		cube(m);
		peindre(m);
		const uint32 av = compte(m, 1), fav = vivantes(m);
		selFace(m, faceVers(m, {0.f, 0.f, 1.f}));
		m.DeleteSelectedFaces();
		m.RebuildEdges();
		Put("{0:<34} slot1 {1} -> {2} | faces {3} -> {4} (l operation a bien eu lieu)", "matops/supprimer-faces", av,
			compte(m, 1), fav, vivantes(m));
	}

	// ── 2. FAIRE UNE FACE (touche F) ────────────────────────────────────────
	// La face NEUVE ne peut hériter de personne : elle prend le slot 0. Ce qui
	// doit survivre, ce sont les AUTRES.
	{
		NkEditMesh m;
		cube(m);
		peindre(m);
		const uint32 av = compte(m, 1);
		const uint32 f0 = faceVers(m, {0.f, 0.f, 1.f});
		NkVector<NkEmId> b;
		m.GetFaceVerts(f0, b);
		NkVector<NkVec3f> coins;
		for (uint32 k = 0; k < (uint32)b.Size(); ++k)
			coins.PushBack(m.verts[b[k]].pos);
		selFace(m, f0);
		m.DeleteSelectedFaces();
		m.RebuildEdges();
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			fl[i] = 0;
			for (uint32 k = 0; k < (uint32)coins.Size(); ++k)
				if ((m.verts[i].pos - coins[k]).Len() < 1e-5f)
					fl[i] = 1;
		}
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
		const bool ok = m.MakeFaceFromSelected();
		m.RebuildEdges();
		Put("{0:<34} slot1 {1} -> {2} (5 attendu) | slot0={3} (1 : la face neuve) ok={4}", "matops/faire-face", av,
			compte(m, 1), compte(m, 0), ok ? 1 : 0);
	}

	// ── 3. EXTRUSION DE SOMMETS ─────────────────────────────────────────────
	{
		NkEditMesh m;
		cube(m);
		peindre(m);
		const uint32 av = compte(m, 1), vav = m.VertCount();
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			fl[i] = ((m.verts[i].pos - m.verts[0].pos).Len() < 1e-5f) ? (uint8)1 : (uint8)0;
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
		NkExtrudeParams p;
		p.offset = 0.4f;
		m.ExtrudeSelectedVertices(p);
		m.RebuildEdges();
		Put("{0:<34} slot1 {1} -> {2} | sommets {3} -> {4}", "matops/extruder-sommets", av, compte(m, 1), vav,
			m.VertCount());
	}

	// ── 4. COUPE DE BOUCLE ──────────────────────────────────────────────────
	{
		NkEditMesh m;
		grille(m);
		peindre(m);
		const uint32 av = compte(m, 1), fav = vivantes(m);
		for (uint32 h = 0; h < (uint32)m.hedges.Size(); ++h) {
			const uint32 o = m.hedges[h].origin;
			const uint32 d = m.hedges[m.hedges[h].next].origin;
			if (o >= m.VertCount() || d >= m.VertCount())
				continue;
			NkVector<uint8> fl;
			fl.Resize(m.VertCount());
			for (uint32 i = 0; i < m.VertCount(); ++i)
				fl[i] = (i == o || i == d) ? (uint8)1 : (uint8)0;
			m.SetVertSelection(fl.Data(), (uint32)fl.Size());
			break;
		}
		NkLoopCutParams p;
		p.cuts = 1;
		m.LoopCutFromSelectedEdge(p);
		m.RebuildEdges();
		Put("{0:<34} slot1 {1} -> {2} | faces {3} -> {4}", "matops/coupe-de-boucle", av, compte(m, 1), fav,
			vivantes(m));
	}

	// ── 5. COUPE PAR UN PLAN ────────────────────────────────────────────────
	{
		NkEditMesh m;
		cube(m);
		peindre(m);
		const uint32 av = compte(m, 1), fav = vivantes(m);
		m.SelectAll();
		m.BisectByPlane({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, NkMat4f::Identity());
		m.RebuildEdges();
		Put("{0:<34} slot1 {1} -> {2} | faces {3} -> {4}", "matops/coupe-par-plan", av, compte(m, 1), fav, vivantes(m));
	}

	// ── 6. VIS / REVOLUTION ─────────────────────────────────────────────────
	{
		NkEditMesh m;
		grille(m);
		peindre(m);
		const uint32 av = compte(m, 1), fav = vivantes(m);
		m.SelectAll();
		NkSpinParams p;
		p.center = {-3.f, 0.f, 0.f};
		p.axis = {0.f, 1.f, 0.f};
		p.angle = 3.14159265f;
		p.steps = 6;
		p.duplicate = true;
		m.SpinSelected(p, NkMat4f::Identity());
		m.RebuildEdges();
		Put("{0:<34} slot1 {1} -> {2} | faces {3} -> {4}", "matops/vis-revolution", av, compte(m, 1), fav, vivantes(m));
	}

	// ── 7. DEFORMATION PURE (shrink/fatten) ─────────────────────────────────
	// Elle ne change AUCUNE face : le materiau doit survivre a l'identique, et
	// le compte de faces doit rester constant -- c'est ce dernier qui prouve
	// qu'on mesure bien une deformation et non une refonte topologique.
	{
		NkEditMesh m;
		cube(m);
		peindre(m);
		const uint32 av = compte(m, 1), fav = vivantes(m);
		m.SelectAll();
		NkShrinkFattenParams p;
		p.offset = 0.2f;
		// ⚠️ ON AFFICHE `ok`, ET C EST TOUT L INTERET DE CETTE LIGNE. Premiere
		// version de ce cas : elle annonçait « slot1 6 -> 6 » et passait pour
		// verte -- alors que sur un cube SelectAll, ShrinkFatten est REFUSE
		// (la reference le dit depuis toujours : « cube/selectall+shrinkfatten
		// [REFUSE] »). Le materiau etait conserve parce que RIEN N AVAIT EU LIEU.
		// C est exactement le faux vert deja pris sur mat/survie-extrusion, et je
		// l ai reproduit moi-meme deux jours plus tard.
		const bool ok = m.ShrinkFattenSelected(p);
		m.RebuildEdges();
		Put("{0:<34} ok={1} slot1 {2} -> {3} | faces {4} -> {5} (si ok=0, ce cas ne prouve RIEN)",
			"matops/deformation-pure", ok ? 1 : 0, av, compte(m, 1), fav, vivantes(m));
	}
	// ⚠️ AJOUTEES EN FIN, et j'ai du les DEPLACER pour ca. Premiere version :
	// inserees avant le cas 7, elles decalaient toutes les lignes suivantes et
	// `--check` signalait une divergence de VALEUR sur `matops/deformation-pure`
	// alors qu'aucune valeur n'avait bouge. Meme erreur que `mat/survie-soudure`
	// la veille : dans ce fichier, un cas neuf va TOUJOURS a la fin.
	// ── 8 a 12. LES CINQ DERNIERES OPERATIONS ───────────────────────────────
	// Chacune est deja exercee par la batterie principale (familles `cube/` et
	// `grille4/`), donc on sait qu'elles fonctionnent. Ce qu'on ajoute ici est la
	// seule chose qu'aucune ne mesurait : le materiau survit-il ?
	// Chaque ligne porte `ok` ET le compte de faces : sans les deux, un « slot1
	// conserve » peut vouloir dire « l'operation a ete refusee ».
	{
		struct Cas {
				const char *nom;
				int32 quoi; // 0 bevel, 1 inset, 2 split, 3 dissolve, 4 extrude-aretes
		};

		const Cas cs[5] = {{"matops/chanfrein", 0},
						   {"matops/inset", 1},
						   {"matops/split-aretes", 2},
						   {"matops/dissolve", 3},
						   {"matops/extruder-aretes", 4}};
		for (int32 c = 0; c < 5; ++c) {
			NkEditMesh m;
			// La grille pour dissolve (refuse sur un cube ferme), le cube sinon.
			if (cs[c].quoi == 3)
				grille(m);
			else
				cube(m);
			peindre(m);
			const uint32 av = compte(m, 1), fav = vivantes(m);
			m.SelectAll();
			bool ok = false;
			if (cs[c].quoi == 0) {
				NkBevelParams p;
				p.segments = 1;
				ok = m.BevelSelected(p);
			} else if (cs[c].quoi == 1) {
				NkInsetParams p;
				p.thickness = 0.1f;
				ok = m.InsetSelectedFaces(p);
			} else if (cs[c].quoi == 2) {
				NkEdgeSplitParams p;
				ok = m.SplitSelectedEdges(p);
			} else if (cs[c].quoi == 3) {
				NkDissolveParams p;
				ok = m.DissolveSelected(p);
			} else {
				NkExtrudeParams p;
				p.offset = 0.2f;
				ok = m.ExtrudeSelectedEdges(p);
			}
			m.RebuildEdges();
			Put("{0:<34} ok={1} slot1 {2} -> {3} | faces {4} -> {5}", cs[c].nom, ok ? 1 : 0, av, compte(m, 1), fav,
				vivantes(m));
		}
	}
}

// ── LES QUATRE CHARGEURS QUI N AVAIENT AUCUN BANC ───────────────────────────
// POURQUOI CETTE BATTERIE EXISTE
// Mesure de la colonne trois (cf. NKRenderer/ROADMAP.md) : OBJ, glTF et FBX sont
// couverts par NkAssetIODemo et NkFBXParityDemo. **PLY, STL, DAE et USDA ne
// l etaient par aucun banc du depot** -- quatre chargeurs livres, jamais exerces.
//
// CE QUE MESURE LA SIGNATURE
// Le compte de sommets et de triangles, plus la BOITE ENGLOBANTE. Le compte seul
// ne suffit pas : un chargeur qui lit les bons NOMBRES aux mauvaises POSITIONS
// (permutation d axes, echelle, boutisme) passerait un comptage. La bbox attrape
// ces trois-la.
//
// ⚠️ LA FIGURE EST UN CUBE, ET C EST CE QUI REND LE BANC LISIBLE : sa bbox doit
// etre un cube centre. Une bbox non cubique denonce immediatement une echelle ou
// un axe permute, sans qu on ait besoin de connaitre le fichier.
//
// ⚠️ PLY et STL sont exerces en ASCII **ET** en BINAIRE, et la ligne compare les
// deux entre eux : deux encodages du meme cube doivent donner la MEME geometrie.
// C est le controle le plus fort de cette batterie, parce qu il ne depend
// d aucune valeur ecrite a la main -- il compare le chargeur a lui-meme.
//
// REGIMES COUVERTS : lecture de fichiers presents, et refus propre sur fichier
// absent. NON COUVERT : les materiaux et les hierarchies de ces formats (DAE et
// USDA en portent ; ce banc ne regarde que la geometrie), et les gros fichiers.
// ANCRE DU DEPOT : mutualisee dans `Applications/Common/NkBenchRoot.h`.
// Elle etait ecrite ici, et deux autres bancs en portaient une copie -- dont
// une FAUSSE : elle n ancrait que les ressources, pas cette reference-ci.
// Trois copies d une meme regle divergent ; une seule ne peut pas.
static NkString CheminRessource(const char *relatif) {
	return NkBenchPath(relatif);
}

static void LoadersBattery() {
	struct Cas {
			const char *nom;
			const char *chemin;
			int32 type; // 0 PLY, 1 STL, 2 DAE, 3 USDA
	};

	const Cas cs[6] = {
		{"chargeurs/ply-ascii", "Resources/Models/test/cube_ascii.ply", 0},
		{"chargeurs/ply-binaire", "Resources/Models/test/cube_bin.ply", 0},
		{"chargeurs/stl-ascii", "Resources/Models/test/cube_ascii.stl", 1},
		{"chargeurs/stl-binaire", "Resources/Models/test/cube_bin.stl", 1},
		{"chargeurs/dae", "Resources/Models/test/cube.dae", 2},
		{"chargeurs/usda", "Resources/Models/test/cube.usda", 3},
	};

	// Empreintes gardees pour la comparaison ASCII <-> binaire.
	uint32 vPly[2] = {0, 0}, tPly[2] = {0, 0};
	uint32 vStl[2] = {0, 0}, tStl[2] = {0, 0};
	float32 dPly[2] = {0.f, 0.f}, dStl[2] = {0.f, 0.f};

	for (int32 c = 0; c < 6; ++c) {
		renderer::NkGLTFMeshData d;
		bool ok = false;
		if (cs[c].type == 0)
			ok = renderer::LoadPLY(CheminRessource(cs[c].chemin), d);
		else if (cs[c].type == 1)
			ok = renderer::LoadSTL(CheminRessource(cs[c].chemin), d);
		else if (cs[c].type == 2)
			ok = renderer::LoadDAE(CheminRessource(cs[c].chemin), d);
		else
			ok = renderer::LoadUSDA(CheminRessource(cs[c].chemin), d);

		const uint32 nv = (uint32)d.vertices.Size();
		const uint32 nt = (uint32)d.indices.Size() / 3u;
		// Boite englobante : c est elle qui attrape un axe permute ou une echelle.
		float32 mnx = 1e30f, mny = 1e30f, mnz = 1e30f;
		float32 mxx = -1e30f, mxy = -1e30f, mxz = -1e30f;
		for (uint32 i = 0; i < nv; ++i) {
			const NkVec3f &p = d.vertices[i].pos;
			if (p.x < mnx)
				mnx = p.x;
			if (p.y < mny)
				mny = p.y;
			if (p.z < mnz)
				mnz = p.z;
			if (p.x > mxx)
				mxx = p.x;
			if (p.y > mxy)
				mxy = p.y;
			if (p.z > mxz)
				mxz = p.z;
		}
		const float32 dx = (nv ? mxx - mnx : 0.f), dy = (nv ? mxy - mny : 0.f), dz = (nv ? mxz - mnz : 0.f);
		// « Cubique » : les trois cotes egaux a 1 % pres. Une RELATION entre les
		// trois dimensions, pas une valeur en dur -- le banc reste juste si
		// quelqu un remplace le cube de test par un cube d une autre taille.
		const float32 mx = (dx > dy ? (dx > dz ? dx : dz) : (dy > dz ? dy : dz));
		const float32 mn = (dx < dy ? (dx < dz ? dx : dz) : (dy < dz ? dy : dz));
		const int32 cubique = (mx > 1e-6f && (mx - mn) / mx < 0.01f) ? 1 : 0;

		if (cs[c].type == 0) {
			vPly[c] = nv;
			tPly[c] = nt;
			dPly[c] = dx;
		} else if (cs[c].type == 1) {
			vStl[c - 2] = nv;
			tStl[c - 2] = nt;
			dStl[c - 2] = dx;
		}

		Put("{0:<34} ok={1} sommets={2} triangles={3} | bbox {4:.3f}x{5:.3f}x{6:.3f} cubique={7}", cs[c].nom,
			ok ? 1 : 0, nv, nt, dx, dy, dz, cubique);
	}

	// ── LA COMPARAISON QUI NE DEPEND D AUCUNE VALEUR ECRITE A LA MAIN ────────
	// ⚠️ `> 0` EN PLUS DE L EGALITE, ET CE N EST PAS DU ZELE. Premiere version :
	// elle testait `vPly[0] == vPly[1]` seul, et annoncait « identiques=1 » alors
	// que les DEUX valaient zero -- les fichiers n etaient pas trouves. Un
	// controle d egalite sans controle d existence reussit toujours sur du vide.
	// ASCII et binaire encodent le MEME cube : le chargeur doit rendre la meme
	// geometrie. Si les deux divergent, l un des deux chemins est faux -- et on
	// le sait sans avoir eu besoin de connaitre le bon compte.
	Put("{0:<34} PLY ascii/bin sommets {1}/{2} tris {3}/{4} identiques={5} | cote {6:.3f}/{7:.3f}",
		"chargeurs/ply-ascii-vs-binaire", vPly[0], vPly[1], tPly[0], tPly[1],
		(vPly[0] > 0u && vPly[0] == vPly[1] && tPly[0] == tPly[1]) ? 1 : 0, dPly[0], dPly[1]);
	Put("{0:<34} STL ascii/bin sommets {1}/{2} tris {3}/{4} identiques={5} | cote {6:.3f}/{7:.3f}",
		"chargeurs/stl-ascii-vs-binaire", vStl[0], vStl[1], tStl[0], tStl[1],
		(vStl[0] > 0u && vStl[0] == vStl[1] && tStl[0] == tStl[1]) ? 1 : 0, dStl[0], dStl[1]);

	// ── REFUS PROPRE SUR FICHIER ABSENT ─────────────────────────────────────
	// Un chargeur qui rend `true` sur un fichier inexistant ferait passer un
	// maillage VIDE pour un import reussi.
	{
		renderer::NkGLTFMeshData a, b, e, u;
		const int32 rp = renderer::LoadPLY(NkString("Resources/Models/test/_absent_.ply"), a) ? 1 : 0;
		const int32 rs = renderer::LoadSTL(NkString("Resources/Models/test/_absent_.stl"), b) ? 1 : 0;
		const int32 rd = renderer::LoadDAE(NkString("Resources/Models/test/_absent_.dae"), e) ? 1 : 0;
		const int32 ru = renderer::LoadUSDA(NkString("Resources/Models/test/_absent_.usda"), u) ? 1 : 0;
		Put("{0:<34} ply={1} stl={2} dae={3} usda={4} (0 attendu partout)", "chargeurs/refus-fichier-absent", rp, rs,
			rd, ru);
	}
}

// -- ACCESSEURS, PREDICATS TOPOLOGIQUES ET LES TROIS SYSTEMES VOISINS --------
// Ce que couvre cette batterie : les 19 methodes publiques que les six bancs
// n'appelaient pas. Elles sont pour l'essentiel des LECTURES -- et c'est
// precisement pourquoi elles etaient restees dehors : un accesseur ne casse
// rien de visible quand il ment, il fait mentir celui qui s'en sert.
//
// DEUX REGLES APPLIQUEES A CHAQUE CAS.
//  1. Pour une operation, son booleen de retour ET son effet observable --
//     jamais l'un des deux seul (`MoveDown`, `ReplayOnto`).
//  2. Pour un predicat, une forme ou il repond OUI et une ou il repond NON.
//     Un predicat teste sur un seul cas ne prouve pas qu'il discrimine : la
//     fonction qui rend toujours `true` passerait.
static void AccessBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;

	// -- 1. LES QUATRE CLASSES D'ARETE : une PARTITION, pas quatre comptes ----
	// L'invariant qui tient a toute taille de maillage : chaque arete vivante
	// tombe dans EXACTEMENT une classe. Un cube ferme n'a que du manifold ;
	// une grille ouverte a des bords. Les deux formes ensemble prouvent que les
	// predicats discriminent.
	for (int32 forme = 0; forme < 2; ++forme) {
		if (forme == 0)
			MakeCube(v, idx);
		else
			MakeGrid(3, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		uint32 vivantes = 0, fil = 0, bord = 0, manif = 0, nonmanif = 0;
		for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e) {
			if (!m.edges[e].alive)
				continue;
			vivantes++;
			if (m.EdgeIsWire((NkEmId)e))
				fil++;
			if (m.EdgeIsBoundary((NkEmId)e))
				bord++;
			if (m.EdgeIsManifold((NkEmId)e))
				manif++;
			if (m.EdgeIsNonManifold((NkEmId)e))
				nonmanif++;
		}
		const int32 partition = ((fil + bord + manif + nonmanif) == vivantes) ? 1 : 0;
		Put("{0:<34} vivantes={1} fil={2} bord={3} manif={4} nonmanif={5} | partition exacte={6}",
			forme == 0 ? "acces/classes-arete-cube" : "acces/classes-arete-grille", vivantes, fil, bord, manif,
			nonmanif, partition);
	}

	// -- 2. ALLER-RETOUR DEMI-ARETE <-> ARETE --------------------------------
	// `EdgeHedges` rend le cycle radial, `EdgeOfHedge` fait le chemin inverse.
	// Le controle ne porte AUCUN nombre ecrit a la main : pour chaque arete, le
	// nombre de demi-aretes rendues doit valoir son `RadialCount`, et chacune
	// doit renvoyer a l'arete dont elle vient. C'est vrai a 12 aretes comme a
	// 12 000.
	{
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		uint32 aretes = 0, ecartCompte = 0, ecartRetour = 0;
		NkVector<NkEmId> hs;
		for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e) {
			if (!m.edges[e].alive)
				continue;
			aretes++;
			hs.Clear();
			const uint32 n = m.EdgeHedges((NkEmId)e, hs);
			if (n != m.RadialCount((NkEmId)e) || n != (uint32)hs.Size())
				ecartCompte++;
			for (uint32 k = 0; k < (uint32)hs.Size(); ++k)
				if (m.EdgeOfHedge(hs[k]) != (NkEmId)e)
					ecartRetour++;
		}
		Put("{0:<34} aretes={1} ecart compte={2} ecart retour={3} (0 attendu)", "acces/aller-retour-demi-arete", aretes,
			ecartCompte, ecartRetour);
	}

	// -- 3. JUMELLE RADIALE : elle doit REFUSER sur un bord ------------------
	// Le contrat le dit : sur une arete non manifold ou de bord, il n'y a pas
	// d'oppose unique, et en designer un serait un mensonge. Le cas mesure donc
	// les DEUX reponses -- involution sur le cube ferme, refus sur les bords de
	// la grille. Sans le second, une fonction qui rend toujours `twin`
	// passerait.
	{
		MakeCube(v, idx);
		NkEditMesh mc;
		mc.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		mc.RebuildEdges();
		uint32 hCube = 0, involution = 0, memeArete = 0;
		for (uint32 h = 0; h < (uint32)mc.hedges.Size(); ++h) {
			const NkEmId e = mc.EdgeOfHedge((NkEmId)h);
			if (e == NK_EM_INVALID)
				continue;
			hCube++;
			const NkEmId t = mc.RadialTwin((NkEmId)h);
			if (t == NK_EM_INVALID)
				continue;
			if (mc.EdgeOfHedge(t) == e)
				memeArete++;
			if (mc.RadialTwin(t) == (NkEmId)h)
				involution++;
		}
		MakeGrid(3, v, idx);
		NkEditMesh mg;
		mg.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		mg.RebuildEdges();
		uint32 hBord = 0, refus = 0;
		NkVector<NkEmId> hs;
		for (uint32 e = 0; e < (uint32)mg.edges.Size(); ++e) {
			if (!mg.edges[e].alive || !mg.EdgeIsBoundary((NkEmId)e))
				continue;
			hs.Clear();
			mg.EdgeHedges((NkEmId)e, hs);
			for (uint32 k = 0; k < (uint32)hs.Size(); ++k) {
				hBord++;
				if (mg.RadialTwin(hs[k]) == NK_EM_INVALID)
					refus++;
			}
		}
		Put("{0:<34} cube h={1} involution={2} meme arete={3} | grille bord h={4} refus={5}", "acces/jumelle-radiale",
			hCube, involution, memeArete, hBord, refus);
	}

	// -- 4. SELECTION : les deux etats, et la face qui suit ses sommets ------
	{
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		uint32 facesVivantes = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				facesVivantes++;
		m.SelectAll();
		const int32 anyTout = m.AnyVertSelected() ? 1 : 0;
		uint32 selTout = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.FaceIsSelected((NkEmId)f))
				selTout++;
		m.SelectNone();
		const int32 anyRien = m.AnyVertSelected() ? 1 : 0;
		uint32 selRien = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.FaceIsSelected((NkEmId)f))
				selRien++;
		Put("{0:<34} faces={1} | tout: any={2} faces sel={3} | rien: any={4} faces sel={5}",
			"acces/selection-tout-rien", facesVivantes, anyTout, selTout, anyRien, selRien);
	}

	// -- 5. TAMPON DE SELECTION : un RANG qui avance, pas un nombre fige -----
	// Ce qui est verifie est une RELATION -- le compteur ne recule jamais et
	// avance quand la selection change reellement. Le cas resterait juste si le
	// rang de depart changeait.
	{
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		const uint32 n = (uint32)m.verts.Size();
		NkVector<uint8> flags;
		flags.Resize(n);
		for (uint32 i = 0; i < n; ++i)
			flags[i] = 0u;
		const uint32 s0 = m.SelectionStamp();
		flags[0] = 1u;
		m.SetVertSelection(flags.Data(), n);
		const uint32 s1 = m.SelectionStamp();
		flags[1] = 1u;
		m.SetVertSelection(flags.Data(), n);
		const uint32 s2 = m.SelectionStamp();
		// Repousser la MEME selection ne doit rien consommer : c'est ce qui
		// permet a l'editeur de pousser son tableau entier a chaque frame.
		m.SetVertSelection(flags.Data(), n);
		const uint32 s3 = m.SelectionStamp();
		Put("{0:<34} rangs {1}->{2}->{3}->{4} | croit={5} stable sur rappel identique={6}", "acces/tampon-de-selection",
			s0, s1, s2, s3, (s2 > s1 && s1 > s0) ? 1 : 0, (s3 == s2) ? 1 : 0);
	}

	// -- 6. PROPAGATION AUX COINCIDENTS --------------------------------------
	// Le cube de test a ses coins DEDOUBLES (24 sommets pour 8 positions) :
	// selectionner un coin n'en marque qu'une copie sur trois. C'est le defaut
	// que cette methode existe pour reparer, et il n'est mesurable que sur une
	// forme aux coins dedoubles -- d'ou le choix du cube plutot que de la
	// grille.
	{
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		const uint32 n = (uint32)m.verts.Size();
		NkVector<uint8> flags;
		flags.Resize(n);
		for (uint32 i = 0; i < n; ++i)
			flags[i] = 0u;
		flags[0] = 1u;
		m.SetVertSelection(flags.Data(), n);
		uint32 avant = 0;
		for (uint32 i = 0; i < n; ++i)
			if (m.verts[i].sel)
				avant++;
		m.PropagateSelectionToCoincident();
		uint32 apres = 0;
		for (uint32 i = 0; i < n; ++i)
			if (m.verts[i].sel)
				apres++;
		// Toutes les copies retenues doivent occuper la MEME position que la
		// graine : sinon la propagation aurait deborde.
		const NkVec3f graine = m.verts[0].pos;
		uint32 horsPosition = 0;
		for (uint32 i = 0; i < n; ++i) {
			if (!m.verts[i].sel)
				continue;
			const NkVec3f d = m.verts[i].pos - graine;
			if (d.Dot(d) > 1e-8f)
				horsPosition++;
		}
		Put("{0:<34} sommets={1} selection {2}->{3} croit={4} | hors position={5} (0 attendu)",
			"acces/propagation-coincidente", n, avant, apres, (apres > avant) ? 1 : 0, horsPosition);
	}

	// -- 7. OMBRAGE : les TROIS etats, parce que deux ne suffisent pas -------
	// `AnyFaceSmooth` et `AllFacesSmooth` ne se distinguent que sur un maillage
	// MIXTE. Teste seulement en tout-lisse et tout-plat, une implantation qui
	// confondrait les deux passerait.
	{
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		m.SelectAll();
		m.SetShadeSmooth(false);
		const int32 aPlat = m.AnyFaceSmooth() ? 1 : 0, tPlat = m.AllFacesSmooth() ? 1 : 0;
		m.SetShadeSmooth(true);
		const int32 aLisse = m.AnyFaceSmooth() ? 1 : 0, tLisse = m.AllFacesSmooth() ? 1 : 0;
		// Etat MIXTE : on ne remet a plat qu'UNE face, via la selection de ses
		// seuls sommets (une face est selectionnee si tous ses sommets le sont).
		NkVector<NkEmId> boucle;
		NkEmId cible = NK_EM_INVALID;
		for (uint32 f = 0; f < (uint32)m.faces.Size() && cible == NK_EM_INVALID; ++f)
			if (m.faces[f].alive)
				cible = (NkEmId)f;
		m.GetFaceVerts(cible, boucle);
		const uint32 n = (uint32)m.verts.Size();
		NkVector<uint8> flags;
		flags.Resize(n);
		for (uint32 i = 0; i < n; ++i)
			flags[i] = 0u;
		for (uint32 k = 0; k < (uint32)boucle.Size(); ++k)
			flags[boucle[k]] = 1u;
		m.SetVertSelection(flags.Data(), n);
		const int32 change = m.SetShadeSmooth(false, true) ? 1 : 0;
		const int32 aMixte = m.AnyFaceSmooth() ? 1 : 0, tMixte = m.AllFacesSmooth() ? 1 : 0;
		Put("{0:<34} plat any={1} all={2} | lisse any={3} all={4} | mixte change={5} any={6} all={7}",
			"acces/ombrage-trois-etats", aPlat, tPlat, aLisse, tLisse, change, aMixte, tMixte);
	}

	// -- 8. TRIANGULATION OMBREE : identique quand personne ne se dispute ----
	// Le contrat annonce deux regimes. Cube (coins dedoubles) : aucun sommet
	// dispute, sortie STRICTEMENT identique a `Triangulate`. Grille (sommets
	// partages, faces plates) : les coins doivent etre dedoubles, donc la
	// sortie GRANDIT. Le controle porte sur la RELATION entre les deux tailles,
	// pas sur un compte en dur.
	for (int32 forme = 0; forme < 2; ++forme) {
		if (forme == 0)
			MakeCube(v, idx);
		else
			MakeGrid(3, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		m.SelectAll();
		m.SetShadeSmooth(false); // tout plat : c'est le regime qui dedouble
		NkVector<NkVertex3D> pv, sv;
		NkVector<uint32> pi, si;
		NkVector<NkEmId> pf, sf;
		m.Triangulate(pv, pi, pf);
		m.TriangulateShaded(sv, si, sf);
		const int32 memeIdx = (pi.Size() == si.Size()) ? 1 : 0;
		const int32 identique = (pv.Size() == sv.Size() && memeIdx) ? 1 : 0;
		Put("{0:<34} verts={1} plate V={2} ombree V={3} identique={4} | tris idem={5}",
			forme == 0 ? "acces/triangule-ombree-cube" : "acces/triangule-ombree-grille", (uint32)m.verts.Size(),
			(uint32)pv.Size(), (uint32)sv.Size(), identique, memeIdx);
	}

	// -- 9. POIDS PROPORTIONNEL : la courbe, pas un point --------------------
	// Cette fonction est exposee pour que l'editeur DESSINE le cercle avec la
	// meme courbe que celle appliquee : si elle diverge, l'utilisateur voit un
	// rayon et en obtient un autre. On mesure donc ce qui doit valoir pour
	// TOUTES les courbes -- plein au centre, nul hors du rayon, jamais
	// croissante -- plutot que six valeurs en dur.
	{
		const float32 r = 2.f;
		uint32 modes = 0, centrePlein = 0, horsNul = 0, decroissantes = 0;
		char detail[96];
		detail[0] = 0;
		for (int32 fo = 0; fo <= 5; ++fo) {
			modes++;
			const float32 w0 = NkEditMesh::ProportionalWeight(0.f, r, fo);
			const float32 wHors = NkEditMesh::ProportionalWeight(r * 1.5f, r, fo);
			if (w0 > 0.999f && w0 < 1.001f)
				centrePlein++;
			if (wHors > -0.001f && wHors < 0.001f)
				horsNul++;
			bool decroit = true;
			float32 prec = 2.f;
			for (int32 k = 0; k <= 16; ++k) {
				const float32 w = NkEditMesh::ProportionalWeight(r * (float32)k / 16.f, r, fo);
				if (w > prec + 1e-4f)
					decroit = false;
				prec = w;
			}
			if (decroit)
				decroissantes++;
			const float32 mi = NkEditMesh::ProportionalWeight(r * 0.5f, r, fo);
			char un[16];
			snprintf(un, sizeof(un), "%s%.2f", fo ? "/" : "", (double)mi);
			strncat(detail, un, sizeof(detail) - strlen(detail) - 1);
		}
		Put("{0:<34} modes={1} centre plein={2} hors nul={3} decroissantes={4} | w(r/2)={5}",
			"acces/poids-proportionnel", modes, centrePlein, horsNul, decroissantes, detail);
	}

	// -- 10. BOUCLE DE FACES -------------------------------------------------
	// L'anneau des faces TRAVERSEES par une arete. Ce qui est verifiable sans
	// figer un compte : toutes vivantes, toutes distinctes, et sur une grille
	// n x n l'anneau traverse une RANGEE entiere -- donc autant de faces que la
	// grille a de colonnes. Le cas reste juste si quelqu'un change `n`.
	{
		const uint32 n = 4;
		MakeGrid(n, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		// Deux depart : une arete de BORD (0,1) sur la rangee du bas, et une
		// arete INTERIEURE (6,7). L'anneau de faces doit traverser la grille
		// dans les deux cas -- c'est la difference avec la boucle d'ARETES, qui
		// ne progresse qu'a travers des quads et s'arrete donc sur un bord.
		const uint32 dep[2][2] = {{0u, 1u}, {6u, 7u}};
		for (int32 d = 0; d < 2; ++d) {
			NkVector<NkEmId> faces;
			m.GetFaceLoop(dep[d][0], dep[d][1], faces);
			uint32 vivantes = 0, doublons = 0;
			for (uint32 i = 0; i < (uint32)faces.Size(); ++i) {
				if (faces[i] < (NkEmId)m.faces.Size() && m.faces[faces[i]].alive)
					vivantes++;
				for (uint32 j = i + 1; j < (uint32)faces.Size(); ++j)
					if (faces[i] == faces[j])
						doublons++;
			}
			NkVector<uint32> paires;
			m.GetEdgeLoop(dep[d][0], dep[d][1], paires);
			Put("{0:<34} grille={1} faces={2} vivantes={3} doublons={4} rangee entiere={5} | boucle aretes={6}",
				d == 0 ? "acces/boucle-de-faces-bord" : "acces/boucle-de-faces-interieur", n, (uint32)faces.Size(),
				vivantes, doublons, ((uint32)faces.Size() == n) ? 1 : 0, (uint32)(paires.Size() / 2u));
		}
	}

	// -- 11. PILE DE MODIFICATEURS : trouver par identifiant, et DESCENDRE ---
	// `MoveDown` est juge sur son booleen ET sur l'ordre obtenu. Une
	// implantation qui rendrait `true` sans rien deplacer passerait le premier
	// controle seul -- et l'ordre de la pile est un PARAMETRE DE RESULTAT
	// (miroir puis tableau ne donne pas tableau puis miroir).
	{
		NkMeshModifier mir;
		mir.type = NkModifierType::NK_ModifierType_Mirror;
		NkMeshModifier arr;
		arr.type = NkModifierType::NK_ModifierType_Array;
		arr.arrayCount = 3;
		NkModifierStack st;
		const uint32 idMir = st.Add(mir);
		const uint32 idArr = st.Add(arr);
		// Trouver par identifiant : present, absent, et coherent avec l'indice.
		const NkMeshModifier *tMir = st.FindById(idMir);
		const NkMeshModifier *tArr = st.FindById(idArr);
		const NkMeshModifier *tRien = st.FindById(0xFFFFFFFFu);
		const int32 trouve = (tMir && tMir->id == idMir && tArr && tArr->id == idArr) ? 1 : 0;
		const int32 refuseInconnu = (tRien == nullptr) ? 1 : 0;
		// DESCENDRE le premier : booleen, puis ordre reellement echange.
		const int32 okBas = st.MoveDown(0) ? 1 : 0;
		const int32 echange = (st.Count() == 2u && st.modifiers[0].id == idArr && st.modifiers[1].id == idMir) ? 1 : 0;
		// Descendre le DERNIER doit refuser, et ne rien bouger.
		const int32 okFin = st.MoveDown(st.Count() - 1u) ? 1 : 0;
		const int32 intact = (st.Count() == 2u && st.modifiers[0].id == idArr && st.modifiers[1].id == idMir) ? 1 : 0;
		// L'identifiant survit au deplacement, l'indice non.
		const NkMeshModifier *apres = st.FindById(idMir);
		const int32 idStable = (apres && apres->id == idMir && st.IndexOfId(idMir) == 1) ? 1 : 0;
		Put("{0:<34} trouve={1} refus inconnu={2} | bas ok={3} echange={4} | fin ok={5} intact={6} | id stable={7}",
			"acces/pile-trouver-et-descendre", trouve, refuseInconnu, okBas, echange, okFin, intact, idStable);
	}

	// -- 12. ENREGISTREUR DE COMMANDES : empiler, puis REJOUER ---------------
	// C'est la couche de commandes rendue DONNEE -- le socle des modificateurs
	// non destructifs et des donnees d'imitation NKAI. Un rejeu qui rend un
	// compte sans rien appliquer serait le pire des faux verts : la session
	// serait reputee rejouee alors que le maillage n'aurait pas bouge. Le cas
	// exige donc le compte rendu ET le maillage change.
	{
		MakeCube(v, idx);
		NkEditMesh base;
		base.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		base.RebuildEdges();
		uint32 facesAvant = 0;
		for (uint32 f = 0; f < (uint32)base.faces.Size(); ++f)
			if (base.faces[f].alive)
				facesAvant++;

		NkMeshEditCommand c;
		c.op = NkMeshEditOp::NK_MeshEditOp_Subdivide;
		c.subdiv.cuts = 1;
		for (uint32 i = 0; i < (uint32)base.verts.Size(); ++i)
			c.selection.PushBack(i);

		NkMeshEditRecorder rec;
		const uint32 n0 = rec.Count();
		rec.Push(c);
		const uint32 n1 = rec.Count();
		rec.Push(c);
		const uint32 n2 = rec.Count();
		// `At` doit rendre ce qui a ete empile, sinon le rejeu porterait sur
		// autre chose que la session enregistree.
		const int32 relu = (rec.Count() == 2u && rec.At(0).op == NkMeshEditOp::NK_MeshEditOp_Subdivide) ? 1 : 0;

		NkEditMesh cible = base;
		const uint32 applique = rec.ReplayOnto(cible);
		uint32 facesApres = 0;
		for (uint32 f = 0; f < (uint32)cible.faces.Size(); ++f)
			if (cible.faces[f].alive)
				facesApres++;
		Put("{0:<34} count {1}->{2}->{3} relu={4} | applique={5} faces {6}->{7} change={8}", "acces/enregistreur-rejeu",
			n0, n1, n2, relu, applique, facesAvant, facesApres, (facesApres != facesAvant) ? 1 : 0);
	}
}

// -- FUSION DE FACES : DE QUI LA SURVIVANTE HERITE-T-ELLE SON MATERIAU ? -----
// REGLE ARBITREE (2026-08-22) : contributeur DOMINANT PAR L AIRE ; a aire
// egale, INDICE DE MATERIAU LE PLUS BAS.
//
// POURQUOI CETTE BATTERIE NE PEUT PAS SE CONTENTER D UN CAS PAR OPERATION.
// La regle a DEUX criteres, et un cas ou ils sont d accord n en teste aucun :
// sur deux moities d un carre, « la plus grande aire » et « l indice le plus
// bas » designent la meme face, et une implantation qui ferait simplement
// « garder la premiere » passerait. Chaque site de fusion est donc mesure
// DEUX fois, avec les deux criteres EN DESACCORD puis EN EGALITE :
//   - aires INEGALES et le plus petit indice sur la PETITE face -> l aire doit
//     gagner ; « garder la premiere » et « le plus petit indice » echouent ;
//   - aires EGALES et le plus petit indice en SECONDE position -> l indice doit
//     gagner ; « garder la premiere » echoue.
//
// ET LE CAS QUI COMPTE LE PLUS N EST PAS QUI GAGNE, C EST CE QUI SE PERD.
// Quand les faces fusionnees portent des materiaux differents, la fusion perd
// de l information quelle que soit la regle. Ce n est pas a corriger, c est a
// RAPPORTER : chaque ligne porte `perdus`, le nombre de faces source dont le
// materiau n a pas ete retenu. Un zero rassure -- mais un zero ne s invente
// pas, il se compte, et les lignes `perdus=0` de cette batterie voisinent des
// lignes `perdus>0` produites par le MEME compteur.
static void MatFusionBattery() {
	// Quad plan a la carte, triangule en eventail (0,1,2)+(0,2,3) : les deux
	// triangles sont CONSECUTIFS et adjacents, donc candidats a Quadify.
	auto quad = [](NkEditMesh &m, NkVec3f p0, NkVec3f p1, NkVec3f p2, NkVec3f p3, uint16 mA, uint16 mB) {
		NkVector<NkVertex3D> vv;
		NkVector<uint32> ii;
		const NkVec3f ps[4] = {p0, p1, p2, p3};
		for (uint32 k = 0; k < 4; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, -1.f, 0.f};
			t.tangent = {1.f, 0.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vv.PushBack(t);
		}
		const uint32 tri[6] = {0, 1, 2, 0, 2, 3};
		for (uint32 k = 0; k < 6; ++k)
			ii.PushBack(tri[k]);
		// quadify=false : on peint AVANT de fusionner, sinon les deux triangles
		// seraient deja un quad et il n y aurait plus rien a departager.
		m.BuildFromIndexed(vv.Data(), 4u, ii.Data(), 6u, false);
		m.faces[0].material = mA;
		m.faces[1].material = mB;
	};
	auto compte = [](const NkEditMesh &m, uint16 slot) {
		uint32 n = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == slot)
				n++;
		return n;
	};
	auto vivantes = [](const NkEditMesh &m) {
		uint32 n = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				n++;
		return n;
	};
	auto matPremiereVivante = [](const NkEditMesh &m) -> uint32 {
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				return m.faces[f].material;
		return 9999u;
	};

	// -- 1. FaceArea : la mesure sur laquelle repose toute la regle ----------
	// Elle est neuve et publique : si elle ment, la regle designe le mauvais
	// gagnant sans qu aucune autre ligne ne le signale. Verifiee sur des aires
	// CONNUES A LA MAIN (triangles 1,5 et 2,0), et sur le n-gon qu ils forment
	// une fois fusionnes -- 3,5 = la somme, ce qu aucune formule de triangle ne
	// rendrait sur un quad.
	{
		NkEditMesh m;
		quad(m, {0.f, 0.f, 0.f}, {3.f, 0.f, 0.f}, {4.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, 0, 0);
		const float32 a0 = m.FaceArea(0), a1 = m.FaceArea(1);
		m.Quadify();
		const float32 aq = m.FaceArea(0);
		// Face MORTE et index HORS BORNES : deux refus qu aucun cas « normal »
		// n exerce, et sans lesquels une lecture de memoire indeterminee
		// passerait pour une aire.
		Put("{0:<34} tri {1:.4f} + {2:.4f} | ngon {3:.4f} | morte {4:.4f} horsbornes {5:.4f}", "matfus/aire-de-face",
			(double)a0, (double)a1, (double)aq, (double)m.FaceArea(1), (double)m.FaceArea((NkEmId)9999));
	}

	// -- 2. QUADIFY, criteres EN DESACCORD : l aire doit gagner -------------
	// Petite face (1,5) sur le slot 1, grande face (2,0) sur le slot 2.
	// « Indice le plus bas » dirait 1. « Garder la premiere » dirait 1.
	// La regle dit 2. C est la seule ligne qui distingue les trois.
	{
		NkEditMesh m;
		quad(m, {0.f, 0.f, 0.f}, {3.f, 0.f, 0.f}, {4.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, 1, 2);
		const uint32 perdus = m.Quadify();
		Put("{0:<34} faces {1} retenu={2} (2 = la GRANDE, pas l indice bas) perdus={3}", "matfus/quadify-aire-domine",
			vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 3. QUADIFY, aires EGALES : l indice le plus bas tranche ------------
	// Carre coupe en deux : les deux moities ont la MEME aire. Slot 2 en
	// premier, slot 1 en second. « Garder la premiere » dirait 2 ; la regle
	// dit 1. Sans cette ligne, un depart d egalite implicite passerait.
	{
		NkEditMesh m;
		quad(m, {0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {1.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, 2, 1);
		const uint32 perdus = m.Quadify();
		Put("{0:<34} faces {1} retenu={2} (1 = indice bas a aire egale) perdus={3}", "matfus/quadify-egalite-indice",
			vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 4. QUADIFY, materiaux IDENTIQUES : rien ne se perd -----------------
	// Le temoin du compteur. Sans lui, un `perdus` qui compterait les fusions
	// au lieu des pertes rendrait la meme chose que le cas 2 et personne ne le
	// verrait.
	{
		NkEditMesh m;
		quad(m, {0.f, 0.f, 0.f}, {3.f, 0.f, 0.f}, {4.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, 3, 3);
		const uint32 perdus = m.Quadify();
		Put("{0:<34} faces {1} retenu={2} perdus={3} (0 : meme materiau des deux cotes)", "matfus/quadify-sans-perte",
			vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 5. BuildFromIndexed transporte le materiau PAR TRIANGLE ------------
	// Le transport et la fusion sont deux choses : ici quadify=false, donc rien
	// ne fusionne et les deux triangles doivent garder CHACUN le leur.
	{
		NkEditMesh m;
		NkVector<NkVertex3D> vv;
		NkVector<uint32> ii;
		const NkVec3f ps[4] = {{0.f, 0.f, 0.f}, {3.f, 0.f, 0.f}, {4.f, 0.f, 1.f}, {0.f, 0.f, 1.f}};
		for (uint32 k = 0; k < 4; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, -1.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vv.PushBack(t);
		}
		const uint32 tri[6] = {0, 1, 2, 0, 2, 3};
		for (uint32 k = 0; k < 6; ++k)
			ii.PushBack(tri[k]);
		const uint16 tm[2] = {5, 7};
		uint32 perdus = 123u; // valeur SALE : si la fonction ne l ecrit pas, ca se voit
		m.BuildFromIndexed(vv.Data(), 4u, ii.Data(), 6u, false, tm, &perdus);
		Put("{0:<34} slot5={1} slot7={2} slot0={3} perdus={4} (0 : sans fusion rien ne se perd)",
			"matfus/transport-par-triangle", compte(m, 5), compte(m, 7), compte(m, 0), perdus);
	}

	// -- 6. Le meme, quadify=TRUE : le transport puis la fusion s enchainent -
	// Bout en bout : le materiau entre par le parametre et la perte ressort par
	// le compteur, sans que l appelant ait a toucher aux `Face`.
	{
		NkEditMesh m;
		NkVector<NkVertex3D> vv;
		NkVector<uint32> ii;
		const NkVec3f ps[4] = {{0.f, 0.f, 0.f}, {3.f, 0.f, 0.f}, {4.f, 0.f, 1.f}, {0.f, 0.f, 1.f}};
		for (uint32 k = 0; k < 4; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, -1.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vv.PushBack(t);
		}
		const uint32 tri[6] = {0, 1, 2, 0, 2, 3};
		for (uint32 k = 0; k < 6; ++k)
			ii.PushBack(tri[k]);
		const uint16 tm[2] = {1, 2}; // petite=1, grande=2 -> l aire doit gagner
		uint32 perdus = 123u;
		m.BuildFromIndexed(vv.Data(), 4u, ii.Data(), 6u, true, tm, &perdus);
		Put("{0:<34} faces {1} retenu={2} perdus={3}", "matfus/transport-puis-fusion", vivantes(m),
			matPremiereVivante(m), perdus);
	}
}

// -- FUSION DE FACES, SUITE : DISSOLVE (N faces) ET DECIMATION --------------
// Quadify fusionne DEUX faces ; Dissolve en fusionne N. Le passage de 2 a N
// fait apparaitre une question que deux contributeurs ne posaient pas, et
// deux pieges que deux contributeurs ne pouvaient pas contenir.
static void MatFusionNBattery() {
	auto grille = [](NkEditMesh &m, uint32 n) {
		NkVector<NkVertex3D> gv;
		NkVector<uint32> gi;
		MakeGrid(n, gv, gi);
		m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		m.RebuildEdges();
	};
	auto vivantes = [](const NkEditMesh &m) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				k++;
		return k;
	};
	auto matPremiereVivante = [](const NkEditMesh &m) -> uint32 {
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				return m.faces[f].material;
		return 9999u;
	};
	auto toutSelectionner = [](NkEditMesh &m) {
		NkVector<uint8> fl;
		fl.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); ++i)
			fl[i] = 1;
		m.SetVertSelection(fl.Data(), (uint32)fl.Size());
	};
	// Faces vivantes dans leur ordre, pour peindre par rang plutot que par index
	// de table (les faces mortes de Quadify laissent des trous).
	auto rangs = [](const NkEditMesh &m, NkVector<uint32> &out) {
		out.Clear();
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				out.PushBack(f);
	};

	// -- 7. DISSOLVE : la face ENTIEREMENT INTERIEURE compte aussi ----------
	// Grille 3x3 entierement dissoute. La face du CENTRE a ses quatre aretes
	// retirees : elle n apparait sur AUCUN contour. Un calcul qui ne
	// regarderait que les faces parcourues par le contour l ignorerait --
	// et rendrait un resultat parfaitement plausible.
	// FIGURE PIEGEE EXPRES : le centre porte le slot 1, les huit autres portent
	// 5,6,7,8,9,10,11,12. Toutes les aires sont egales, donc l egalite tranche
	// par l indice le plus bas -> 1, qui n existe QUE sur la face interieure.
	// Si le centre etait oublie, la ligne dirait 5 sans avoir l air fausse.
	{
		NkEditMesh m;
		grille(m, 3);
		NkVector<uint32> fr;
		rangs(m, fr);
		// Centre = la face dont le barycentre est le plus proche de l origine.
		uint32 centre = fr.Empty() ? 0u : fr[0];
		float32 best = 1e30f;
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k) {
			NkVector<NkEmId> b;
			m.GetFaceVerts((NkEmId)fr[k], b);
			NkVec3f c{0.f, 0.f, 0.f};
			for (uint32 j = 0; j < (uint32)b.Size(); ++j)
				c = c + m.verts[b[j]].pos;
			if (b.Size())
				c = c * (1.f / (float32)b.Size());
			const float32 d = c.Len();
			if (d < best) {
				best = d;
				centre = fr[k];
			}
		}
		uint16 suivant = 5;
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k)
			m.faces[fr[k]].material = (fr[k] == centre) ? (uint16)1 : suivant++;
		const uint32 avant = vivantes(m);
		toutSelectionner(m);
		NkDissolveParams dp;
		dp.mode = 0; // Verts
		uint32 perdus = 123u;
		const bool ok = m.DissolveSelected(dp, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2}->{3} retenu={4} (1 = la face INTERIEURE) perdus={5}",
			"matfus/dissolve-face-interieure", ok ? 1 : 0, avant, vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 8. DISSOLVE : « la plus grande aire » de QUOI ? -------------------
	// Grille 3x3, toutes les cellules de MEME aire. Cinq portent le slot 2,
	// quatre portent le slot 1.
	//   - lecture « la FACE la plus grande » : toutes egales -> egalite ->
	//     indice le plus bas -> 1 ;
	//   - lecture « la COULEUR qui couvrait le plus » : 5/9 contre 4/9 -> 2.
	// C est la SEULE ligne du banc qui separe les deux lectures de l arbitrage.
	// On retient la couleur (2) : c est ce que la justification ecrite decrit
	// (« la couleur qui couvrait le plus doit rester ») et ce que voit
	// l utilisateur. Ecart signale a l arbitre.
	{
		NkEditMesh m;
		grille(m, 3);
		NkVector<uint32> fr;
		rangs(m, fr);
		// ⚠ ORDRE CHOISI CONTRE LA REGLE, ET C'EST TOUT L'INTERET. La MINORITE
		// (4 cellules) porte le slot 1 et vient EN PREMIER ; la majorite
		// (5 cellules) porte le slot 2 et vient ensuite. Donc :
		//   « garder la premiere »   dirait 1 ;
		//   « l'indice le plus bas » dirait 1 ;
		//   « la couleur dominante » dit  2.
		// Premiere version de ce cas : majorite EN PREMIER — une mutation qui
		// supprimait entierement la comparaison d'aires la laissait VERTE, parce
		// que le bon resultat tombait par accident. Corrige apres l'avoir mesure.
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k)
			m.faces[fr[k]].material = (k < 4u) ? (uint16)1 : (uint16)2;
		const uint32 avant = vivantes(m);
		toutSelectionner(m);
		NkDissolveParams dp;
		dp.mode = 0;
		uint32 perdus = 123u;
		const bool ok = m.DissolveSelected(dp, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2}->{3} retenu={4} (2 = la couleur majoritaire) perdus={5}",
			"matfus/dissolve-couleur-majoritaire", ok ? 1 : 0, avant, vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 9. DISSOLVE : EGALITE PARFAITE -> indice le plus bas --------------
	// Grille 4x4 : huit cellules slot 2 (les premieres), huit slot 1. Aires
	// cumulees rigoureusement egales. « Garder la premiere region rencontree »
	// dirait 2 ; la regle dit 1.
	{
		NkEditMesh m;
		grille(m, 4);
		NkVector<uint32> fr;
		rangs(m, fr);
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k)
			m.faces[fr[k]].material = (k < 8u) ? (uint16)2 : (uint16)1;
		const uint32 avant = vivantes(m);
		toutSelectionner(m);
		NkDissolveParams dp;
		dp.mode = 0;
		uint32 perdus = 123u;
		const bool ok = m.DissolveSelected(dp, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2}->{3} retenu={4} (1 = indice bas a aire egale) perdus={5}",
			"matfus/dissolve-egalite-indice", ok ? 1 : 0, avant, vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 10. DISSOLVE, materiau UNIQUE : rien ne se perd -------------------
	// Temoin du compteur, cote N contributeurs. Sans lui, un `perdus` qui
	// compterait « les faces absorbees » au lieu de « les materiaux perdus »
	// rendrait 15 ici et personne ne verrait la difference.
	{
		NkEditMesh m;
		grille(m, 4);
		NkVector<uint32> fr;
		rangs(m, fr);
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k)
			m.faces[fr[k]].material = 4;
		const uint32 avant = vivantes(m);
		toutSelectionner(m);
		NkDissolveParams dp;
		dp.mode = 0;
		uint32 perdus = 123u;
		const bool ok = m.DissolveSelected(dp, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2}->{3} retenu={4} perdus={5} (0 : une seule couleur)", "matfus/dissolve-sans-perte",
			ok ? 1 : 0, avant, vivantes(m), matPremiereVivante(m), perdus);
	}

	// -- 11. DECIMATION : le materiau est TRANSPORTE ------------------------
	// QEM ne fusionne aucune face -- il en SUPPRIME. Le materiau se transporte
	// donc un pour un, et `facesMaterialChanged` doit valoir 0. C est une
	// MESURE, pas une hypothese : la valeur remonte de BuildFromIndexed, la
	// meme voie qui rend 1 dans matfus/transport-puis-fusion. Un compteur qui
	// ne pourrait que valoir 0 n aurait rien prouve.
	{
		NkEditMesh m;
		grille(m, 4);
		NkVector<uint32> fr;
		rangs(m, fr);
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k)
			m.faces[fr[k]].material = (k < 8u) ? (uint16)1 : (uint16)2;
		NkDecimateParams dp;
		dp.targetRatio = 0.5f;
		NkDecimateStats st;
		const bool ok = NkMeshDecimate::DecimateQEM(m, dp, &st);
		uint32 s1 = 0, s2 = 0, s0 = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
			if (!m.faces[f].alive)
				continue;
			if (m.faces[f].material == 1)
				s1++;
			else if (m.faces[f].material == 2)
				s2++;
			else
				s0++;
		}
		Put("{0:<34} ok={1} tris {2}->{3} slots {4}->{5} | slot1={6} slot2={7} slot0={8} fusions={9}",
			"matfus/decimation-transport", ok ? 1 : 0, st.trisBefore, st.trisAfter, st.matSlotsBefore, st.matSlotsAfter,
			s1, s2, s0, st.facesMaterialChanged);
	}

	// -- 12. DECIMATION : UNE COULEUR PEUT DISPARAITRE ---------------------
	// UNE seule cellule sur seize porte le slot 3, et on decime tres fort.
	// Le transport ne suffit pas a dire que rien n est perdu : les derniers
	// porteurs d un slot peuvent tous etre supprimes, et alors la couleur sort
	// du maillage sans qu aucun compte de faces ne bouge d une facon qui le
	// dise. C est la ligne qui rend `matSlotsAfter` capable d etre PLUS PETIT
	// que `matSlotsBefore` -- sans elle, les deux compteurs pourraient etre
	// egaux par construction et personne ne le saurait.
	{
		NkEditMesh m;
		grille(m, 4);
		NkVector<uint32> fr;
		rangs(m, fr);
		for (uint32 k = 0; k < (uint32)fr.Size(); ++k)
			m.faces[fr[k]].material = (k == 0u) ? (uint16)3 : (uint16)0;
		NkDecimateParams dp;
		dp.targetRatio = 0.1f;
		NkDecimateStats st;
		const bool ok = NkMeshDecimate::DecimateQEM(m, dp, &st);
		uint32 s3 = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == 3)
				s3++;
		Put("{0:<34} ok={1} tris {2}->{3} slots {4}->{5} | slot3 restant={6} fusions={7}",
			"matfus/decimation-couleur-perdue", ok ? 1 : 0, st.trisBefore, st.trisAfter, st.matSlotsBefore,
			st.matSlotsAfter, s3, st.facesMaterialChanged);
	}
}

// -- OMBRAGE PAR FACE : HERITE DE LA MERE, PAR LA MEME TABLE QUE LE MATERIAU --
// ARBITRAGE (2026-08-22) : une face fille herite de sa mere, et la question
// « d ou vient cette face » se resout UNE fois, pour tous les attributs par
// face. D ou l entree unique `NkEditMesh::FaceAttrib`.
//
// CE QUE MESURAIT L ANCIEN TEMOIN, ET POURQUOI IL NE SUFFISAIT PAS.
// `mat/temoin-smooth` figeait `smooth 12 -> 0` en decrivant ce zero comme
// « le comportement existant ». Il l etait -- mais il etait aussi un DEFAUT,
// et le temoin ne pouvait pas faire la difference : il mesurait un maillage
// ENTIEREMENT lisse, ou « tout perdre » et « tout garder » sont les deux
// seules reponses possibles.
//
// LE CAS QUI TRANCHE EST LE MAILLAGE MIXTE. Trois faces lisses, trois plates.
// Une implantation qui poserait `smooth = 1` partout rendrait 24/24 ; une qui
// le poserait a 0 rendrait 0/24 ; seule l heredite rend 12/12. Sans melange,
// les trois se ressemblent.
static void SmoothHeritageBattery() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	auto cube = [&](NkEditMesh &m) {
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
	};
	auto compteLisses = [](const NkEditMesh &m) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].smooth)
				k++;
		return k;
	};
	auto vivantes = [](const NkEditMesh &m) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				k++;
		return k;
	};

	// -- 1. MIXTE : la moitie lisse, la moitie plate -----------------------
	// Trois des six faces du cube passent en lisse, puis subdivision. Chaque
	// face donne quatre filles : on attend 12 lisses sur 24, pas 0 et pas 24.
	{
		NkEditMesh m;
		cube(m);
		uint32 pose = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				m.faces[f].smooth = (pose++ < 3u) ? 1 : 0;
		const uint32 avantL = compteLisses(m), avantF = vivantes(m);
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		Put("{0:<34} lisses {1}/{2} -> {3}/{4} (12/24 : ni tout, ni rien)", "smooth/mixte-subdivision", avantL, avantF,
			compteLisses(m), vivantes(m));
	}

	// -- 2. MIXTE, mais l INVERSE ------------------------------------------
	// Les trois PREMIERES faces plates et les trois suivantes lisses. Une
	// implantation qui lirait le mauvais parent (decalage d une face) rendrait
	// encore 12/24 dans le cas 1 : elle ne se verrait qu ici, ou le motif
	// change de place. On mesure donc quelles faces sont lisses, pas seulement
	// combien.
	{
		NkEditMesh m;
		cube(m);
		uint32 pose = 0;
		NkVector<uint32> mereLisse;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive) {
				const uint8 sm = (pose++ >= 3u) ? 1 : 0;
				m.faces[f].smooth = sm;
				if (sm)
					mereLisse.PushBack(f);
			}
		// Signature de POSITION : somme des centres des faces lisses. Elle
		// distingue « trois faces lisses » de « trois AUTRES faces lisses »,
		// ce qu un compte ne peut pas faire.
		auto signature = [](const NkEditMesh &mm) {
			float32 acc = 0.f;
			for (uint32 f = 0; f < (uint32)mm.faces.Size(); ++f) {
				if (!mm.faces[f].alive || !mm.faces[f].smooth)
					continue;
				NkVector<NkEmId> b;
				mm.GetFaceVerts((NkEmId)f, b);
				NkVec3f c{0.f, 0.f, 0.f};
				for (uint32 j = 0; j < (uint32)b.Size(); ++j)
					c = c + mm.verts[b[j]].pos;
				if (b.Size())
					c = c * (1.f / (float32)b.Size());
				acc += c.x * 1.f + c.y * 10.f + c.z * 100.f;
			}
			return acc;
		};
		const float32 sigAvant = signature(m);
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		Put("{0:<34} lisses {1}/{2} | position avant {3:.4f} apres {4:.4f} (x4 filles)", "smooth/mixte-position",
			compteLisses(m), vivantes(m), (double)sigAvant, (double)signature(m));
	}

	// -- 3. TOUT PLAT reste TOUT PLAT --------------------------------------
	// Le temoin de l autre bord. Sans lui, un transport qui poserait 1 partout
	// passerait les cas 1 et 2 si le hasard des index l arrangeait.
	{
		NkEditMesh m;
		cube(m);
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			m.faces[f].smooth = 0;
		NkSubdivideParams p;
		p.cuts = 1;
		m.SelectNone();
		m.SubdivideSelectedFaces(p);
		Put("{0:<34} lisses {1}/{2} (0 attendu : rien ne s invente)", "smooth/tout-plat-reste-plat", compteLisses(m),
			vivantes(m));
	}

	// -- 4. L OMBRAGE SURVIT AUX AUTRES OPERATIONS AUSSI -------------------
	// La subdivision n est pas un cas particulier : toutes les operations
	// passent par le meme round-trip. Extrusion et triangulation le prouvent
	// sur la MEME figure mixte -- et si l une d elles n empruntait pas ce
	// chemin, elle seule rendrait 0.
	{
		struct Cas {
				const char *nom;
				int32 quoi; // 0 extrusion, 1 triangulation, 2 soudure
		};

		const Cas cs[3] = {{"smooth/survit-extrusion", 0}, {"smooth/survit-inset", 1}, {"smooth/survit-soudure", 2}};
		for (uint32 c = 0; c < 3u; ++c) {
			NkEditMesh m;
			cube(m);
			uint32 pose = 0;
			for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
				if (m.faces[f].alive)
					m.faces[f].smooth = (pose++ < 3u) ? 1 : 0;
			const uint32 avantL = compteLisses(m), avantF = vivantes(m);
			m.SelectAll();
			bool ok = false;
			if (cs[c].quoi == 0) {
				NkExtrudeParams ep;
				ok = m.ExtrudeSelectedFaces(ep);
			} else if (cs[c].quoi == 1) {
				NkInsetParams ip;
				ok = m.InsetSelectedFaces(ip);
			} else {
				NkMergeParams mp;
				mp.mode = NkMergeParams::NK_Mode_By_Distance;
				mp.distance = 0.001f;
				ok = m.MergeSelectedVerts(mp);
			}
			m.RebuildEdges();
			// `ok` est sur la ligne : sans lui, un « ombrage conserve » peut
			// vouloir dire « l operation a ete refusee ».
			Put("{0:<34} ok={1} lisses {2}/{3} -> {4}/{5}", cs[c].nom, ok ? 1 : 0, avantL, avantF, compteLisses(m),
				vivantes(m));
		}
	}
}

// ── MATERIAU DES FACES CREEES SANS MERE : CHANFREIN ET EXTRUSION D ARETES ──
// POURQUOI CETTE BATTERIE EXISTE
// `matfus/` couvre les sites de FUSION, ou la face resultante a des meres et ou
// la question est « laquelle gagne ». Ici la face n a AUCUNE mere : elle nait
// entre des faces existantes. La regle arbitree est la MEME phrase — dominance
// par une mesure, egalite par l indice le plus bas — mais la mesure change :
// c est la LONGUEUR DE CONTOUR PARTAGE avec la voisine, non son aire.
//
// ⚠ CE QUE CETTE BATTERIE DOIT PROUVER EN PREMIER, avant toute question de
// justesse : que `outMaterialChanged` PEUT valoir autre chose que zero. Un
// compteur nul par construction n atteste rien, et on vient d en payer un
// (`facesMaterialChanged`). Le cas `extrusion-arete-interieure` existe pour ca
// et pour rien d autre : si un jour il rend 0, le compteur a cesse de compter.
//
// ⚠ ET LE PIEGE EST ICI STRUCTUREL, pas accidentel : sur un maillage NON SOUDE
// (un cube importe porte 24 sommets pour 8 positions) une arete n a qu UNE face
// incidente. Aucune ambiguite, donc jamais de perte, donc un compteur toujours
// nul — sans qu une seule ligne soit fausse. C est pourquoi les cas ci-dessous
// construisent des maillages SOUDES a la main plutot que de reutiliser `cube()`.
static void MatCreationBattery() {
	auto vivantes = [](const NkEditMesh &m) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				k++;
		return k;
	};
	auto compte = [](const NkEditMesh &m, uint16 slot) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == slot)
				k++;
		return k;
	};
	// La face CREEE est la DERNIERE emise : un compte par slot ne distinguerait
	// pas « la face creee porte 3 » de « une face d origine portait deja 3 ».
	auto matDerniereVivante = [](const NkEditMesh &m) -> uint32 {
		for (uint32 f = (uint32)m.faces.Size(); f-- > 0;)
			if (m.faces[f].alive)
				return m.faces[f].material;
		return 9999u;
	};

	// Deux quads SOUDES partageant l arete (1,4) — la soudure est le point : elle
	// donne a cette arete DEUX faces incidentes, donc une ambiguite a trancher.
	//   3---4---5      f0 = (0,1,4,3)   f1 = (1,2,5,4)
	//   | f0| f1|      arete partagee = (1,4)
	//   0---1---2      `h` > 0 souleve l arete en aretier (chanfrein non degenere)
	auto deuxQuads = [](NkEditMesh &m, uint16 mat0, uint16 mat1, float32 h) {
		const NkVec3f ps[6] = {{0.f, 0.f, 0.f}, {1.f, h, 0.f}, {2.f, 0.f, 0.f},
							   {0.f, 0.f, 1.f}, {1.f, h, 1.f}, {2.f, 0.f, 1.f}};
		NkVertex3D vs[6];
		for (uint32 k = 0; k < 6; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, 1.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vs[k] = t;
		}
		const uint32 fs[3] = {0u, 4u, 8u};
		const uint32 fv[8] = {0u, 1u, 4u, 3u, 1u, 2u, 5u, 4u};
		NkEditMesh::FaceAttrib fa[2];
		fa[0].material = mat0;
		fa[1].material = mat1;
		m.BuildFromPolygons(vs, 6u, fs, 2u, fv, fa);
		m.RebuildEdges();
	};
	auto selVerts = [](NkEditMesh &m, uint32 a, uint32 b) {
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i)
			m.verts[i].sel = (i == a || i == b) ? 1 : 0;
	};

	// -- 0. LE MAILLAGE SOUDE EST BIEN SOUDE --------------------------------
	// Temoin du temoin. Si `BuildFromPolygons` ne partageait pas l arete (1,4),
	// tous les cas suivants mesureraient un bord et rendraient 0 sans mentir.
	// On compte les faces incidentes a (1,4) par les demi-aretes qui la portent.
	{
		NkEditMesh m;
		deuxQuads(m, 5, 3, 0.f);
		uint32 inc = 0;
		for (uint32 hh = 0; hh < (uint32)m.hedges.Size(); ++hh) {
			if (!m.hedges[hh].alive || m.hedges[hh].face == NK_EM_INVALID)
				continue;
			const NkEmId nx = m.hedges[hh].next;
			const uint32 a = m.hedges[hh].origin;
			const uint32 b = (nx == NK_EM_INVALID) ? a : m.hedges[nx].origin;
			if ((a == 1u && b == 4u) || (a == 4u && b == 1u))
				inc++;
		}
		Put("{0:<34} faces={1} incidentes a (1,4)={2} (2 = soude ; 1 = bord, les cas suivants mentiraient)",
			"matcre/temoin-maillage-soude", vivantes(m), inc);
	}

	// -- 1. EXTRUSION d une arete INTERIEURE : LA PERTE EXISTE ---------------
	// ⚠ LE CAS QUI FAIT VIVRE LE COMPTEUR. Arete (1,4) partagee par f0 (slot 5)
	// et f1 (slot 3). Le quad cree touche les deux par le MEME segment, donc les
	// deux longueurs sont egales et l indice le plus bas tranche : 3. La voisine
	// slot 5 n est pas retenue -> perdus = 1, et non zero.
	{
		NkEditMesh m;
		deuxQuads(m, 5, 3, 0.f);
		selVerts(m, 1, 4);
		NkExtrudeParams p;
		p.offset = 0.f;
		uint32 perdus = 123u; // valeur SALE : si la fonction ne l ecrit pas, ca se voit
		const bool ok = m.ExtrudeSelectedEdges(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} creee={3} (3 = indice bas a longueur egale) perdus={4} (1 : PAS zero)",
			"matcre/extrusion-arete-interieure", ok ? 1 : 0, vivantes(m), matDerniereVivante(m), perdus);
	}

	// -- 2. EXTRUSION d une arete de BORD : une seule voisine, rien a perdre --
	// Arete (0,3), incidente a f0 seule. Le quad cree herite de f0 (slot 5) et
	// perdus vaut 0 — non parce que le compteur est mort, mais parce qu il n y
	// avait rien a arbitrer. Le cas 1 est la pour faire la difference.
	{
		NkEditMesh m;
		deuxQuads(m, 5, 3, 0.f);
		selVerts(m, 0, 3);
		NkExtrudeParams p;
		p.offset = 0.f;
		uint32 perdus = 123u;
		const bool ok = m.ExtrudeSelectedEdges(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} creee={3} (5 = l unique voisine) perdus={4} (0 : rien a arbitrer)",
			"matcre/extrusion-arete-bord", ok ? 1 : 0, vivantes(m), matDerniereVivante(m), perdus);
	}

	// -- 3. EXTRUSION, memes materiaux des deux cotes : le TEMOIN ------------
	// Meme topologie qu au cas 1 — deux voisines, donc l arbitrage a bien lieu —
	// mais les deux portent le slot 4. Sans cette ligne, un compteur qui
	// compterait les VOISINES au lieu des PERTES rendrait 1 comme au cas 1 et
	// personne ne verrait la difference.
	{
		NkEditMesh m;
		deuxQuads(m, 4, 4, 0.f);
		selVerts(m, 1, 4);
		NkExtrudeParams p;
		p.offset = 0.f;
		uint32 perdus = 123u;
		const bool ok = m.ExtrudeSelectedEdges(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} creee={3} perdus={4} (0 : deux voisines, une seule couleur)",
			"matcre/extrusion-sans-perte", ok ? 1 : 0, vivantes(m), matDerniereVivante(m), perdus);
	}

	// -- 4. EXTRUSION : les faces d ORIGINE gardent leur materiau ------------
	// La regression que le transport des attributs jusqu a `ToPolygons` a
	// corrigee : sans lui, l operation repeignait TOUT le maillage en slot 0.
	// Un cas qui ne regarderait que la face creee ne l aurait jamais vue.
	{
		NkEditMesh m;
		deuxQuads(m, 5, 3, 0.f);
		selVerts(m, 1, 4);
		NkExtrudeParams p;
		p.offset = 0.f;
		const bool ok = m.ExtrudeSelectedEdges(p, nullptr); // nullptr : le compteur est FACULTATIF
		m.RebuildEdges();
		Put("{0:<34} ok={1} slot5={2} slot3={3} slot0={4} (slot0=0 : les faces d origine pas repeintes)",
			"matcre/extrusion-origine-intacte", ok ? 1 : 0, compte(m, 5), compte(m, 3), compte(m, 0));
	}

	// -- 5. CHANFREIN d une arete entre DEUX MATERIAUX -----------------------
	// Aretier (h=0,5) pour que le chanfrein ne soit pas degenere. L arete (1,4)
	// separe f0 (slot 5) de f1 (slot 3). La bande creee n a pas de mere : elle
	// herite des deux voisines, et la perte doit etre COMPTEE.
	{
		NkEditMesh m;
		deuxQuads(m, 5, 3, 0.5f);
		selVerts(m, 1, 4);
		NkBevelParams p;
		p.offset = 0.15f;
		p.segments = 1;
		uint32 perdus = 123u;
		const bool ok = m.BevelSelected(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} slot5={3} slot3={4} slot0={5} perdus={6}", "matcre/chanfrein-deux-couleurs",
			ok ? 1 : 0, vivantes(m), compte(m, 5), compte(m, 3), compte(m, 0), perdus);
	}

	// -- 6. CHANFREIN, une seule couleur : le TEMOIN -------------------------
	// Meme geometrie, meme nombre de faces creees, mais une seule couleur : la
	// perte doit tomber a 0. Si elle ne tombe pas, le compteur compte des faces
	// creees et non des couleurs perdues.
	{
		NkEditMesh m;
		deuxQuads(m, 4, 4, 0.5f);
		selVerts(m, 1, 4);
		NkBevelParams p;
		p.offset = 0.15f;
		p.segments = 1;
		uint32 perdus = 123u;
		const bool ok = m.BevelSelected(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} slot4={3} slot0={4} perdus={5} (0 : une seule couleur)",
			"matcre/chanfrein-sans-perte", ok ? 1 : 0, vivantes(m), compte(m, 4), compte(m, 0), perdus);
	}

	// -- 7. CHANFREIN A PLUSIEURS SEGMENTS : la bande reste D UNE COULEUR ----
	// Trois segments, donc trois quads dans la bande. Ils doivent porter TOUS le
	// meme slot : seuls le premier et le dernier touchent une voisine, et donner
	// aux autres une couleur « propre » ferait une couture au milieu d un
	// chanfrein. On mesure que slot0 reste vide — c est la ou tomberaient les
	// quads du milieu s ils n heritaient de personne.
	{
		NkEditMesh m;
		deuxQuads(m, 5, 3, 0.5f);
		selVerts(m, 1, 4);
		NkBevelParams p;
		p.offset = 0.15f;
		p.segments = 3;
		uint32 perdus = 123u;
		const bool ok = m.BevelSelected(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} slot5={3} slot3={4} slot0={5} perdus={6} (slot0=0 : pas de couture)",
			"matcre/chanfrein-trois-segments", ok ? 1 : 0, vivantes(m), compte(m, 5), compte(m, 3), compte(m, 0),
			perdus);
	}

	// -- 8. CHANFREIN : LA LONGUEUR DOIT DOMINER L INDICE --------------------
	// ⚠ LE CAS SANS LEQUEL LES SEPT PRECEDENTS NE PROUVENT RIEN DE LA REGLE.
	// Dans tous, le gagnant est AUSSI l indice le plus bas : ils ne distinguent
	// pas « dominance par la longueur » de « toujours le plus petit slot ». Un
	// critere qui ne peut pas departager est aussi vide qu un compteur qui ne
	// peut pas valoir autre chose que zero.
	//
	// Ici les deux criteres sont MIS EN DESACCORD. Le sommet 0 est recule en z,
	// ce qui rend le coin de f0 en v1 AIGU (66 degres) la ou celui de f1 reste
	// DROIT. Un coin plus aigu recule plus loin, donc le contour que la bande
	// partage avec f0 est PLUS COURT que celui qu elle partage avec f1.
	// f0 porte le slot 3, f1 le slot 5 : « indice le plus bas » dirait 3, la
	// regle dit 5. C est la seule ligne du banc qui les separe.
	{
		const NkVec3f ps[6] = {{0.f, 0.f, 0.5f}, {1.f, 0.5f, 0.f}, {2.f, 0.f, 0.f},
							   {0.f, 0.f, 1.f},	 {1.f, 0.5f, 1.f}, {2.f, 0.f, 1.f}};
		NkVertex3D vs[6];
		for (uint32 k = 0; k < 6; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, 1.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vs[k] = t;
		}
		const uint32 fs[3] = {0u, 4u, 8u};
		const uint32 fv[8] = {0u, 1u, 4u, 3u, 1u, 2u, 5u, 4u};
		NkEditMesh::FaceAttrib fa[2];
		fa[0].material = 3; // f0 : coin AIGU en v1 -> contour partage PLUS COURT
		fa[1].material = 5; // f1 : coin DROIT      -> contour partage PLUS LONG
		NkEditMesh m;
		m.BuildFromPolygons(vs, 6u, fs, 2u, fv, fa);
		m.RebuildEdges();
		for (uint32 i = 0; i < (uint32)m.verts.Size(); ++i)
			m.verts[i].sel = (i == 1u || i == 4u) ? 1 : 0;
		NkBevelParams p;
		p.offset = 0.15f;
		p.segments = 1;
		uint32 perdus = 123u;
		const bool ok = m.BevelSelected(p, &perdus);
		m.RebuildEdges();
		// La BANDE est la face creee : slot3=1 signifie qu elle a suivi l indice
		// (regle non appliquee), slot5=2 qu elle a suivi la LONGUEUR.
		Put("{0:<34} ok={1} faces {2} slot3={3} slot5={4} perdus={5} (slot5=2 : la LONGUEUR gagne, pas l indice)",
			"matcre/chanfrein-longueur-domine", ok ? 1 : 0, vivantes(m), compte(m, 3), compte(m, 5), perdus);
	}

	// -- 9. CHANFREIN D UN CUBE ENTIER : les faces de RACCORD aux sommets ----
	// ⚠ LES HUIT CAS PRECEDENTS N EN EXERCENT AUCUNE. Ils chanfreinent une arete
	// dont les DEUX extremites sont sur le bord du maillage : aucun coin ne se
	// ferme, et la branche (c) — la face de raccord au sommet — n a jamais tourne.
	// Elle porte pourtant sa propre regle de ponderation ET son cas degenere
	// documente (les deux aretes du coin chanfreinees -> longueurs toutes nulles,
	// l indice le plus bas tranche). Un chemin non exerce n est pas un chemin sur.
	//
	// Le cube ferme les fait apparaitre : 6 faces + 12 bandes + 8 raccords = 26.
	// Chaque face porte un slot distinct (1 a 6), donc tout raccord arbitre entre
	// trois couleurs differentes et toute bande entre deux : la perte ne peut pas
	// etre nulle, et slot0 doit rester VIDE — c est la que tomberait toute face
	// creee qui n aurait herite de personne.
	{
		NkVector<NkVertex3D> cv;
		NkVector<uint32> ci;
		MakeCube(cv, ci);
		NkEditMesh m;
		m.BuildFromIndexed(cv.Data(), (uint32)cv.Size(), ci.Data(), (uint32)ci.Size(), true);
		m.RebuildEdges();
		uint16 slot = 1;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				m.faces[f].material = slot++;
		const uint32 avant = vivantes(m);
		m.SelectAll();
		NkBevelParams p;
		p.offset = 0.1f;
		p.segments = 1;
		uint32 perdus = 123u;
		const bool ok = m.BevelSelected(p, &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces {2} -> {3} slot0={4} perdus={5} (slot0=0 ; perdus>0 : les coins arbitrent)",
			"matcre/chanfrein-cube-raccords", ok ? 1 : 0, avant, vivantes(m), compte(m, 0), perdus);
	}
}

// ── LE MATERIAU SURVIT-IL AUX MODIFICATEURS ? ───────────────────────────────
// POURQUOI CETTE BATTERIE EXISTE
// ⚠ ELLE NAIT D UN TROU QUE PERSONNE N AVAIT VU, et le trou etait dans le BANC,
// pas dans le code. La famille `matops/` mesure les OPERATIONS D EDITION ; les
// modificateurs n etaient exerces par aucune ligne. Resultat : appliquer un
// Mirror, un Array, un Solidify, un Triangulate ou un Mask **repeignait tout le
// maillage en slot 0**, en silence, et le banc restait vert.
//
// > Une famille de cas qui porte le nom d un domaine (`matops/` = « le materiau
// > survit aux operations ») donne l impression de couvrir ce domaine. Elle ne
// > couvre que ce qu elle exerce.
//
// L HERITAGE EST ICI L IDENTITE, et ce n est pas un raccourci : un modificateur
// qui COPIE (Mirror, Array), DECOUPE (Triangulate), SELECTIONNE (Build, Mask) ou
// DOUBLE (Solidify) ne cree aucune face sans parent. Seule la tranche de bord de
// Solidify est une face neuve, et elle suit la regle des faces sans mere.
//
// CE QUE CHAQUE CAS MESURE : une RELATION, pas un compte fige. « chaque slot
// d origine apparait exactement k fois » reste vrai si la grille change de
// taille ; `faces == 48` ne le resterait pas. Et `slot0` est sur chaque ligne :
// c est la ou tombe toute face qui n a herite de personne.
static void MatModBattery() {
	auto vivantes = [](const NkEditMesh &m) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				k++;
		return k;
	};
	auto compte = [](const NkEditMesh &m, uint16 slot) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == slot)
				k++;
		return k;
	};
	// RELATION : chaque slot de 1 a n apparait-il exactement `k` fois ? Rend 1 si
	// oui. Un seul chiffre a lire, et il ne se perime pas quand la taille change.
	auto chaqueSlotVaut = [&](const NkEditMesh &m, uint16 n, uint32 k) -> uint32 {
		for (uint16 s = 1; s <= n; ++s)
			if (compte(m, s) != k)
				return 0u;
		return 1u;
	};
	// Cube SOUDE, une couleur par face (slots 1..6).
	auto cubePeint = [](NkEditMesh &m) {
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		uint16 s = 1;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				m.faces[f].material = s++;
		m.RebuildEdges();
	};

	// -- 0. TEMOIN : le maillage de depart porte bien six couleurs -----------
	// Sans lui, un « slot0=0 » apres modificateur pourrait vouloir dire que le
	// maillage n avait aucune couleur a perdre.
	{
		NkEditMesh m;
		cubePeint(m);
		Put("{0:<34} faces={1} chaque slot 1..6 une fois={2} slot0={3}", "matmod/temoin-cube-peint", vivantes(m),
			chaqueSlotVaut(m, 6, 1u), compte(m, 0));
	}

	// -- 1. MIRROR : la face miroir est la MEME face, retournee --------------
	{
		NkEditMesh m;
		cubePeint(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Mirror;
		mo.mirrorAxis = 0;
		mo.mirrorMerge = false;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces={1} chaque slot x2={2} slot0={3} (slot0=0 : plus rien n est repeint)", "matmod/miroir",
			vivantes(m), chaqueSlotVaut(m, 6, 2u), compte(m, 0));
	}

	// -- 2. ARRAY : chaque exemplaire est une copie ---------------------------
	{
		NkEditMesh m;
		cubePeint(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Array;
		mo.arrayCount = 3;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces={1} chaque slot x3={2} slot0={3}", "matmod/array", vivantes(m), chaqueSlotVaut(m, 6, 3u),
			compte(m, 0));
	}

	// -- 3. TRIANGULATE, chemin EVENTAIL (minVerts > 3) ----------------------
	// Chaque quad donne deux triangles, tous deux du meme n-gon.
	{
		NkEditMesh m;
		cubePeint(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Triangulate;
		mo.triangulateMinVerts = 4;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces={1} chaque slot x2={2} slot0={3}", "matmod/trianguler-eventail", vivantes(m),
			chaqueSlotVaut(m, 6, 2u), compte(m, 0));
	}

	// -- 4. TRIANGULATE, chemin BuildFromIndexed (minVerts <= 3) -------------
	// ⚠ UN AUTRE CHEMIN, pas une variante de reglage : celui-ci passe par
	// BuildFromIndexed et non par BuildFromPolygons. Le corriger sur un seul des
	// deux aurait laisse la moitie des utilisateurs avec des faces repeintes,
	// selon un reglage qu ils n auraient pas relie au symptome.
	{
		NkEditMesh m;
		cubePeint(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Triangulate;
		mo.triangulateMinVerts = 3;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces={1} chaque slot x2={2} slot0={3}", "matmod/trianguler-indexe", vivantes(m),
			chaqueSlotVaut(m, 6, 2u), compte(m, 0));
	}

	// -- 5. SOLIDIFY sur une surface OUVERTE : coques + tranche de bord ------
	// La grille est ouverte, donc la tranche de bord existe — sur un cube ferme
	// elle n aurait aucune arete de bord et le chemin ne tournerait pas.
	// 16 faces peintes 1..4 -> 16 externes + 16 internes + 16 tranches = 48.
	// Chaque slot passe donc de 4 a 8 (coques) plus sa part de tranche.
	{
		NkEditMesh m;
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(4, v, idx);
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		uint16 s = 1;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive) {
				m.faces[f].material = s;
				s = (uint16)((s % 4u) + 1u);
			}
		m.RebuildEdges();
		const uint32 avant = vivantes(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Solidify;
		mo.solidifyThickness = 0.05f;
		mo.solidifyRim = true;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces {1} -> {2} slot0={3} (slot0=0 : la tranche herite, elle ne retombe pas)",
			"matmod/solidify-bord", avant, vivantes(m), compte(m, 0));
	}

	// -- 6. MASK : ne garde que les faces selectionnees -----------------------
	{
		NkEditMesh m;
		cubePeint(m);
		for (uint32 i = 0; i < m.VertCount(); ++i)
			m.verts[i].sel = 0;
		// Selectionne tous les coins de la premiere face vivante.
		{
			NkVector<NkEmId> loop;
			for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
				if (m.faces[f].alive) {
					m.GetFaceVerts(f, loop);
					break;
				}
			for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
				m.verts[loop[k]].sel = 1;
		}
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Mask;
		mo.maskInvert = false;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces={1} slot1={2} slot0={3} (slot1=1 : la face gardee garde SA couleur)", "matmod/mask",
			vivantes(m), compte(m, 1), compte(m, 0));
	}

	// -- 7. BUILD : ne montre qu une proportion des faces ---------------------
	{
		NkEditMesh m;
		cubePeint(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Build;
		mo.buildRatio = 0.5f;
		mo.Apply(m);
		m.RebuildEdges();
		Put("{0:<34} faces={1} slot0={2} slot1={3} slot2={4} slot3={5}", "matmod/build-proportion", vivantes(m),
			compte(m, 0), compte(m, 1), compte(m, 2), compte(m, 3));
	}

	// -- 8. VIS/REVOLUTION, chemin des BANDES (duplicate=false) --------------
	// ⚠ CE CHEMIN N ETAIT EXERCE PAR AUCUNE LIGNE : `matops/vis-revolution`
	// utilise duplicate=true, qui COPIE des faces (elles ont donc une mere).
	// Les bandes, elles, naissent d une ARETE et n ont pas de mere — c est la
	// seule famille de SpinSelected qui posait la question, et c est justement
	// celle que le banc ne touchait pas. Le commentaire du code le disait, en
	// toutes lettres, et personne n en avait tire la ligne manquante.
	//
	// Deux quads soudes, slots 5 et 3. L arete partagee porte DEUX faces de
	// couleurs differentes : sa bande doit arbitrer, donc perdre — et le
	// compteur doit le dire.
	{
		const NkVec3f ps[6] = {{1.f, 0.f, 0.f}, {2.f, 0.f, 0.f}, {3.f, 0.f, 0.f},
							   {1.f, 0.f, 1.f}, {2.f, 0.f, 1.f}, {3.f, 0.f, 1.f}};
		NkVertex3D vs[6];
		for (uint32 k = 0; k < 6; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, 1.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vs[k] = t;
		}
		const uint32 fs[3] = {0u, 4u, 8u};
		const uint32 fv[8] = {0u, 1u, 4u, 3u, 1u, 2u, 5u, 4u};
		NkEditMesh::FaceAttrib fa[2];
		fa[0].material = 5;
		fa[1].material = 3;
		NkEditMesh m;
		m.BuildFromPolygons(vs, 6u, fs, 2u, fv, fa);
		m.RebuildEdges();
		m.SelectAll();
		NkSpinParams sp;
		sp.axis = {0.f, 0.f, 1.f};
		sp.center = {0.f, 0.f, 0.f};
		sp.angle = 1.5707963f;
		sp.steps = 2;
		sp.duplicate = false;
		uint32 perdus = 123u; // valeur SALE : si la fonction ne l ecrit pas, ca se voit
		const bool ok = m.SpinSelected(sp, NkMat4f::Identity(), &perdus);
		m.RebuildEdges();
		Put("{0:<34} ok={1} faces={2} slot0={3} slot5={4} slot3={5} perdus={6} (perdus>0 : les bandes arbitrent)",
			"matmod/vis-bandes", ok ? 1 : 0, vivantes(m), compte(m, 0), compte(m, 5), compte(m, 3), perdus);
	}
}

// ── COUT DU TRANSPORT DES ATTRIBUTS PAR FACE ────────────────────────────────
// POURQUOI CE N EST PAS DANS LA REFERENCE
// ⚠ UNE DUREE NE PEUT PAS ENTRER DANS `editmesh_baseline.txt` : la reference est
// comparee OCTET POUR OCTET, et deux lancements ne donnent jamais la meme
// milliseconde. La poser dans les lignes mesurees ferait tomber `--check` a
// chaque passage, et le reflexe serait de recopier le nouveau chiffre — donc de
// prendre l habitude de mettre la reference a jour sans la lire.
// Elle vit derriere `--perf`, et elle s IMPRIME au lieu d etre comparee.
//
// CE QU ON MESURE, ET POURQUOI CE DECOUPAGE
// Le travail AJOUTE par le chantier materiau-par-face est exactement deux
// choses : `ToPolygons` remplit une table d attributs en plus, et
// `BuildFromPolygons` la relit. On mesure donc CHACUNE avec et sans, sur le MEME
// maillage, dans le MEME binaire — plutot que de comparer deux binaires, ce qui
// melangerait le cout du transport a tout ce qui a bouge par ailleurs.
//
// ⚠ ET ON MESURE LE BRUIT AVANT DE PARLER D ECART : chaque mesure rend son
// minimum ET son maximum sur N passes. Un ecart plus petit que la dispersion
// d une seule variante ne se lit pas — c est la sixieme facon connue de se
// tromper avec un controle (« mesurer un ecart sans avoir mesure le bruit »).
template <typename F> static void PerfLigne(const char *nom, uint32 passes, F fn) {
	float64 mn = 1e30, mx = 0.0, tot = 0.0;
	for (uint32 r = 0; r < passes; ++r) {
		NkChrono c;
		fn();
		const float64 ms = c.Elapsed().ToMilliseconds();
		if (ms < mn)
			mn = ms;
		if (ms > mx)
			mx = ms;
		tot += ms;
	}
	printf("  %-40s min %8.3f  max %8.3f  moy %8.3f ms   (%u passes)\n", nom, mn, mx, tot / (double)passes, passes);
}

// ── OU PARTENT LES MILLISECONDES DU CHEMIN VIVANT ───────────────────────────
// `ToPolygons` -> `BuildFromPolygons` est traverse par TOUTE operation d edition
// (16 operateurs, 26 appels). C est un AUTRE chemin que celui que chiffre le
// commentaire d ExtrudeSelectedFaces : celui-la porte sur
// `ExtrudeSelectedFacesInPlace`, qui n a AUCUN appelant de production.
// ⚠ CONTROLE POSITIF D ABORD : on imprime le nombre de traversees. Zero
// traversee = la mesure ne porte sur rien, et il faut le voir tout de suite.
static void PerfEntonnoir() {
	const uint32 N = 128u;
	NkVector<NkVertex3D> gv;
	NkVector<uint32> gi;
	MakeGrid(N, gv, gi);
	NkEditMesh src;
	src.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
	printf("\n[perf] ENTONNOIR ToPolygons -> BuildFromPolygons (chemin VIVANT)\n");
	printf("  maillage : grille %ux%u soudee -- %u sommets, %u faces\n", N, N, src.VertCount(),
		   (uint32)src.faces.Size());
	if (!renderer::NkEmBfpPhasesActives()) {
		printf("  ⚠ NK_BFP_PHASES absent : les phases ne sont pas mesurees.\n");
		return;
	}
	// SEPT executions, comme partout ici : la dispersion d une execution unique a
	// ete mesuree a 93 % sur ce code.
	const uint32 P = 7u;

	struct Ligne {
			const char *nom;
			void (*fn)(NkEditMesh &);
	};

	auto selTout = [](NkEditMesh &m) {
		for (uint32 i = 0; i < m.VertCount(); ++i)
			m.verts[i].sel = 1;
	};
	// ⚠ SELECTION LOCALE : c est LE cas ou la localisation pourrait payer. Mesurer
	// la selection globale seule aurait ete un jeu de donnees incapable de produire
	// le cas -- sur une region qui couvre tout, aucune localisation ne peut gagner,
	// par definition. On mesure donc LES DEUX.
	auto selLocale = [](NkEditMesh &m) {
		uint32 pose = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size() && pose < 3u; ++f) {
			if (!m.faces[f].alive)
				continue;
			const NkEmId h0 = m.faces[f].hedge;
			NkEmId h = h0;
			do {
				m.verts[m.hedges[h].origin].sel = 1;
				h = m.hedges[h].next;
			} while (h != h0 && h != NK_EM_INVALID);
			++pose;
		}
	};
	const Ligne lignes[] = {
		{"subdivide (1 passe)",
		 [](NkEditMesh &m) {
			 NkSubdivideParams sp;
			 m.SubdivideSelectedFaces(sp);
		 }},
		{"inset faces",
		 [](NkEditMesh &m) {
			 NkInsetParams ip;
			 ip.thickness = 0.1f;
			 m.InsetSelectedFaces(ip);
		 }},
		{"extrude faces",
		 [](NkEditMesh &m) {
			 NkExtrudeParams ep;
			 ep.offset = 0.1f;
			 m.ExtrudeSelectedFaces(ep);
		 }},
	};
	for (uint32 mode = 0; mode < 2u; ++mode) {
		printf("  -- selection %s --\n", mode == 0 ? "GLOBALE (tout le maillage)" : "LOCALE (3 faces)");
		for (uint32 L = 0; L < (uint32)(sizeof(lignes) / sizeof(lignes[0])); ++L) {
			float64 tot = 0.0, lt = 0.0, re = 0.0, rn = 0.0;
			uint64 trav = 0;
			for (uint32 r = 0; r < P; ++r) {
				NkEditMesh m = src;
				if (mode == 0)
					selTout(m);
				else
					selLocale(m);
				renderer::NkEmBfpPhases &ph = renderer::NkEmBfpPhasesGet();
				const renderer::NkEmBfpPhases av = ph;
				NkChrono c;
				lignes[L].fn(m);
				tot += c.Elapsed().ToMilliseconds();
				lt += ph.msLinkTwins - av.msLinkTwins;
				re += ph.msRebuildEdges - av.msRebuildEdges;
				rn += ph.msRecomputeNormals - av.msRecomputeNormals;
				trav += ph.calls - av.calls;
			}
			const float64 n = (float64)P;
			const float64 phTot = (lt + re + rn) / n;
			printf("  %-22s %2llu traversee(s)/op | total %7.2f ms | LinkTwins %6.2f (%4.1f%%) | "
				   "RebuildEdges %6.2f (%4.1f%%) | Normals %6.2f (%4.1f%%) | reste %6.2f\n",
				   lignes[L].nom, (unsigned long long)(trav / P), tot / n, lt / n, 100.0 * (lt / n) / (tot / n), re / n,
				   100.0 * (re / n) / (tot / n), rn / n, 100.0 * (rn / n) / (tot / n), tot / n - phTot);
		}
	}
}

// ── LES TROIS PASSES DE L ENTONNOIR SONT-ELLES LINEAIRES ? ──────────────────
// La localisation est HORS DE PORTEE pour elles : `BuildFromPolygons` commence
// par `Clear()` et rebatit TOUT depuis la soupe de polygones -- au moment ou ces
// passes tournent, aucune entite n a survecu, donc il n y a aucune region
// << inchangee >> a sauter. Reste l autre levier : leur COMPLEXITE.
// x4 faces doit donner x4 si c est lineaire. Davantage = il y a a gagner sur le
// chemin vivant, sans rien localiser.
static void PerfComplexite() {
	printf("\n[perf] COMPLEXITE DES TROIS PASSES (x4 faces par palier)\n");
	if (!renderer::NkEmBfpPhasesActives()) {
		printf("  ⚠ NK_BFP_PHASES absent.\n");
		return;
	}
	float64 prev[3] = {0.0, 0.0, 0.0};
	for (uint32 nn = 64u; nn <= 256u; nn *= 2u) {
		NkVector<NkVertex3D> gv;
		NkVector<uint32> gi;
		MakeGrid(nn, gv, gi);
		NkEditMesh src;
		src.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		NkVector<NkVertex3D> pv;
		NkVector<uint32> fs, fv;
		src.ToPolygons(pv, fs, fv, nullptr);
		const uint32 P = 7u;
		// ⚠ MIN ET MAX, PAS SEULEMENT LA MOYENNE. Sans la dispersion, un ecart ne se
		// lit pas contre le bruit -- c'est la regle du banc, et une moyenne seule
		// m'aurait fait trancher LinkTwins contre RebuildEdges sur un ecart que rien
		// ne separe du bruit.
		float64 lt = 0.0, re = 0.0, rn = 0.0;
		float64 ltn = 1e30, ltx = 0.0, ren = 1e30, rex = 0.0, rnn = 1e30, rnx = 0.0;
		for (uint32 r = 0; r < P; ++r) {
			NkEditMesh d;
			renderer::NkEmBfpPhases &ph = renderer::NkEmBfpPhasesGet();
			const renderer::NkEmBfpPhases av = ph;
			d.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), (uint32)fs.Size() - 1u, fv.Data());
			const float64 dl = ph.msLinkTwins - av.msLinkTwins;
			const float64 dr = ph.msRebuildEdges - av.msRebuildEdges;
			const float64 dn = ph.msRecomputeNormals - av.msRecomputeNormals;
			lt += dl;
			re += dr;
			rn += dn;
			if (dl < ltn)
				ltn = dl;
			if (dl > ltx)
				ltx = dl;
			if (dr < ren)
				ren = dr;
			if (dr > rex)
				rex = dr;
			if (dn < rnn)
				rnn = dn;
			if (dn > rnx)
				rnx = dn;
		}
		const float64 n = (float64)P, a = lt / n, b = re / n, c = rn / n;
		printf("  %6u faces | LinkTwins moy %7.3f [%7.3f .. %7.3f] | RebuildEdges moy %7.3f "
			   "[%7.3f .. %7.3f] | Normals moy %7.3f [%7.3f .. %7.3f]\n",
			   (uint32)(nn * nn), a, ltn, ltx, b, ren, rex, c, rnn, rnx);
		printf("  %6u faces | LinkTwins %7.3f", (uint32)(nn * nn), a);
		if (prev[0] > 0.0)
			printf(" (x%.2f)", a / prev[0]);
		else
			printf("        ");
		printf(" | RebuildEdges %7.3f", b);
		if (prev[1] > 0.0)
			printf(" (x%.2f)", b / prev[1]);
		else
			printf("        ");
		printf(" | Normals %7.3f", c);
		if (prev[2] > 0.0)
			printf(" (x%.2f)", c / prev[2]);
		printf("\n");
		prev[0] = a;
		prev[1] = b;
		prev[2] = c;
	}
}

// ── LES QUATRE PASSES DU CHEMIN EN PLACE ────────────────────────────────────
// C est le chemin DEBRANCHE, donc zero cout utilisateur aujourd hui. C est aussi
// le SEUL ou la region (`touchees`) existe encore quand les passes tournent :
// l autre est ferme par le `Clear()` de `BuildFromPolygons`. Le rebrancher
// demande qu il devienne plus rapide ; ces quatre passes sont ce qui l en
// empeche.
// ⚠ MIN ET MAX partout : sans dispersion, aucun ecart ne se lit contre le bruit.
static void PerfEnPlace() {
	printf("%c[perf] LES QUATRE PASSES DU CHEMIN EN PLACE (ExtrudeSelectedFacesInPlace)%c", 10, 10);
	if (!renderer::NkEmBfpPhasesActives()) {
		printf("  NK_BFP_PHASES absent.%c", 10);
		return;
	}
	const uint32 N = 128u;
	NkVector<NkVertex3D> gv;
	NkVector<uint32> gi;
	MakeGrid(N, gv, gi);
	NkEditMesh src;
	src.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
	src.RebuildEdges();
	const uint32 P = 7u;
	for (uint32 mode = 0; mode < 2u; ++mode) {
		float64 tt[5] = {0, 0, 0, 0, 0};
		float64 mn[5] = {1e30, 1e30, 1e30, 1e30, 1e30}, mx[5] = {0, 0, 0, 0, 0};
		uint64 loc = 0, app = 0, rien = 0, fait = 0;
		for (uint32 r = 0; r < P; ++r) {
			NkEditMesh m = src;
			if (mode == 0) {
				for (uint32 i = 0; i < m.VertCount(); ++i)
					m.verts[i].sel = 1;
			} else {
				uint32 pose = 0;
				for (uint32 f = 0; f < (uint32)m.faces.Size() && pose < 3u; ++f) {
					if (!m.faces[f].alive)
						continue;
					const NkEmId h0 = m.faces[f].hedge;
					NkEmId h = h0;
					do {
						m.verts[m.hedges[h].origin].sel = 1;
						h = m.hedges[h].next;
					} while (h != h0 && h != NK_EM_INVALID);
					++pose;
				}
			}
			renderer::NkEmIpPhases &ip = renderer::NkEmIpPhasesGet();
			const renderer::NkEmIpPhases av = ip;
			NkExtrudeParams ep;
			ep.offset = 0.1f;
			NkChrono c;
			m.ExtrudeSelectedFacesInPlace(ep);
			const float64 d[5] = {c.Elapsed().ToMilliseconds(), ip.msCompactDead - av.msCompactDead,
								  ip.msVertHedge - av.msVertHedge, ip.msLinkTwins - av.msLinkTwins,
								  ip.msRecomputeNormals - av.msRecomputeNormals};
			for (int32 k = 0; k < 5; ++k) {
				tt[k] += d[k];
				if (d[k] < mn[k])
					mn[k] = d[k];
				if (d[k] > mx[k])
					mx[k] = d[k];
			}
			loc += ip.twinsLocaux - av.twinsLocaux;
			app += ip.calls - av.calls;
			rien += ip.compactNothing - av.compactNothing;
			fait += ip.compactDone - av.compactDone;
		}
		const float64 n = (float64)P;
		printf("  -- selection %s | %llu traversee(s), %llu fois LinkTwinsLocal, "
			   "CompactDead : %llu a vide / %llu reels --%c",
			   mode == 0 ? "GLOBALE" : "LOCALE (3 faces)", (unsigned long long)app, (unsigned long long)loc,
			   (unsigned long long)rien, (unsigned long long)fait, 10);
		static const char *nm[5] = {"TOTAL", "CompactDead", "Vert::hedge", "LinkTwins", "Normals"};
		for (int32 k = 0; k < 5; ++k)
			printf("     %-14s moy %7.3f  [%7.3f .. %7.3f]  %5.1f %%%c", nm[k], tt[k] / n, mn[k], mx[k],
				   (tt[0] > 0.0) ? 100.0 * (tt[k] / tt[0]) : 0.0, 10);
	}
}

static void PerfBattery() {
	// MAILLAGE DE TAILLE REELLE, pas un cube : 128 x 128 = 16 384 quads, 16 641
	// sommets, SOUDES. Un cube a six faces rendrait toute mesure verte — c est le
	// meme piege que le jeu de donnees incapable de produire le cas, applique
	// cette fois a une duree.
	const uint32 N = 128u;
	NkVector<NkVertex3D> gv;
	NkVector<uint32> gi;
	MakeGrid(N, gv, gi);
	NkEditMesh src;
	src.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
	uint16 s = 1;
	for (uint32 f = 0; f < (uint32)src.faces.Size(); ++f)
		if (src.faces[f].alive) {
			src.faces[f].material = s;
			s = (uint16)((s % 8u) + 1u);
		}
	src.RebuildEdges();
	uint32 fcount = 0;
	for (uint32 f = 0; f < (uint32)src.faces.Size(); ++f)
		if (src.faces[f].alive)
			fcount++;
	printf("\n=== COUT DU TRANSPORT DES ATTRIBUTS PAR FACE ===\n");
	printf("  maillage : grille %ux%u soudee -- %u sommets, %u faces, 8 slots\n\n", N, N, src.VertCount(), fcount);

	const uint32 P = 20u;

	// -- 1. ToPolygons : le SEUL surcout a l aller ---------------------------
	printf("  [aller] ToPolygons\n");
	PerfLigne("sans attributs", P, [&]() {
		NkVector<NkVertex3D> pv;
		NkVector<uint32> fs, fv;
		src.ToPolygons(pv, fs, fv);
	});
	PerfLigne("avec attributs", P, [&]() {
		NkVector<NkVertex3D> pv;
		NkVector<uint32> fs, fv;
		NkVector<NkEditMesh::FaceAttrib> fa;
		src.ToPolygons(pv, fs, fv, &fa);
	});

	// -- 2. BuildFromPolygons : le SEUL surcout au retour --------------------
	NkVector<NkVertex3D> pv;
	NkVector<uint32> fs, fv;
	NkVector<NkEditMesh::FaceAttrib> fa;
	src.ToPolygons(pv, fs, fv, &fa);
	const uint32 nfc = (uint32)fs.Size() - 1u;
	printf("\n  [retour] BuildFromPolygons\n");
	PerfLigne("sans attributs", P, [&]() {
		NkEditMesh d;
		d.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), nfc, fv.Data());
	});
	PerfLigne("avec attributs", P, [&]() {
		NkEditMesh d;
		d.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), nfc, fv.Data(), fa.Data());
	});

	// -- 3. LES CINQ MODIFICATEURS CABLES, en absolu -------------------------
	// Le round-trip complet, tel que l utilisateur le declenche. C est le chiffre
	// qui compte pour lui : pas le surcout d une fonction, mais l attente devant
	// l ecran quand il applique un modificateur a un maillage dense.
	printf("\n  [complet] modificateurs sur le maillage ci-dessus\n");

	struct Cas {
			const char *nom;
			NkModifierType t;
	};

	const Cas cs[5] = {{"Mirror", NkModifierType::NK_ModifierType_Mirror},
					   {"Array (x3)", NkModifierType::NK_ModifierType_Array},
					   {"Triangulate", NkModifierType::NK_ModifierType_Triangulate},
					   {"Solidify (+ tranche)", NkModifierType::NK_ModifierType_Solidify},
					   {"Mask", NkModifierType::NK_ModifierType_Mask}};
	for (uint32 c = 0; c < 5u; ++c) {
		NkMeshModifier mo;
		mo.type = cs[c].t;
		mo.arrayCount = 3;
		mo.mirrorMerge = false;
		mo.solidifyRim = true;
		PerfLigne(cs[c].nom, 5u, [&]() {
			NkEditMesh d = src;
			mo.Apply(d);
		});
	}

	// -- 3bis. OU PART LE TEMPS DE SOLIDIFY ET DE TRIANGULATE ---------------
	// Mirror fait le MEME aller-retour (ToPolygons + BuildFromPolygons, attributs
	// compris) et sort MEME plus de faces que Triangulate, en 21 ms. Si Solidify
	// et Triangulate coutent des secondes, ce n est donc pas le transport des
	// attributs qui les coute -- ces deux lignes disent ou ca part vraiment.
	printf("\n  [diagnostic] ou part le temps\n");
	{
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Solidify;
		mo.solidifyRim = false;
		PerfLigne("Solidify SANS tranche de bord", 5u, [&]() {
			NkEditMesh d = src;
			mo.Apply(d);
		});
	}
	PerfLigne("Triangulate() seul (jete si minVerts>3)", 5u, [&]() {
		NkVector<NkVertex3D> tv;
		NkVector<uint32> ti;
		NkVector<NkEmId> tf;
		src.Triangulate(tv, ti, tf);
	});
	PerfLigne("RebuildEdges seul", 5u, [&]() {
		NkEditMesh d = src;
		d.RebuildEdges();
	});

	// -- 3ter. COURBE DE RebuildEdges ---------------------------------------
	// ⚠ ECRIT AVANT LA CORRECTION, et c est le point : sans courbe prise AVANT,
	// on ne peut prouver apres coup qu on a change la CLASSE DE COMPLEXITE et pas
	// seulement gagne une constante. Quatre tailles, chacune x4 de la precedente :
	// le rapport entre deux lignes consecutives EST l exposant.
	//   x4  = lineaire      x16 = quadratique      x22 = pire que quadratique
	printf("\n  [courbe] RebuildEdges -- cote x2 = faces x4 ; le RAPPORT est la mesure\n");
	{
		double prec = 0.0;
		for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
			NkVector<NkVertex3D> qv;
			NkVector<uint32> qi;
			MakeGrid(nn, qv, qi);
			NkEditMesh q;
			q.BuildFromIndexed(qv.Data(), (uint32)qv.Size(), qi.Data(), (uint32)qi.Size(), true);
			double mn = 1e30;
			const uint32 passes = (nn >= 128u) ? 3u : 5u;
			for (uint32 r = 0; r < passes; ++r) {
				NkEditMesh d = q;
				NkChrono c;
				d.RebuildEdges();
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mn)
					mn = ms;
			}
			if (prec > 0.0)
				printf("    %6u faces : %10.3f ms   x%.1f par rapport a la ligne precedente\n", nn * nn, mn, mn / prec);
			else
				printf("    %6u faces : %10.3f ms\n", nn * nn, mn);
			prec = mn;
		}
	}

	// -- 3quater. PROFIL : ou part le temps DANS RebuildEdges ---------------
	// Sonde la moins invasive possible : BuildVertexMerge est PUBLIC, on peut le
	// chronometrer seul sans toucher au moteur. Si la courbe de RebuildEdges est
	// deja toute entiere dans cette ligne, le coupable est trouve sans instrumenter
	// quoi que ce soit.
	printf("\n  [profil] BuildVertexMerge seul (fonction PUBLIQUE, appelee par RebuildEdges)\n");
	{
		double prec = 0.0;
		for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
			NkVector<NkVertex3D> qv;
			NkVector<uint32> qi;
			MakeGrid(nn, qv, qi);
			NkEditMesh q;
			q.BuildFromIndexed(qv.Data(), (uint32)qv.Size(), qi.Data(), (uint32)qi.Size(), true);
			double mn = 1e30;
			for (uint32 r = 0; r < 3u; ++r) {
				NkVector<uint32> canon;
				NkChrono c;
				q.BuildVertexMerge(canon);
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mn)
					mn = ms;
			}
			if (prec > 0.0)
				printf("    %6u sommets : %10.3f ms   x%.1f\n", q.VertCount(), mn, mn / prec);
			else
				printf("    %6u sommets : %10.3f ms\n", q.VertCount(), mn);
			prec = mn;
		}
	}

	// -- 3quinquies. LES DEUX SUSPECTS RESTANTS, ISOLES ---------------------
	// BuildVertexMerge est lineaire, la mise a plat radiale et le cycle disque
	// sont des tris par comptage. Il ne reste que la boucle sur les faces, et
	// dedans deux structures : la table  (SANS Reserve) et le tableau de
	// tableaux . On les exerce SEULES, avec les memes ordres de grandeur.
	printf("\n  [profil] les deux suspects, isoles hors du moteur\n");
	for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
		const uint32 E = nn * nn * 2u; // ordre de grandeur du nombre d aretes
		double mh = 1e30, mv = 1e30;
		for (uint32 r = 0; r < 3u; ++r) {
			{
				NkChrono c;
				NkHashMap<uint64, uint32> seen; // SANS Reserve
				for (uint32 i = 0; i < E; ++i) {
					const uint64 lo = i, hi = i + 1u;
					seen.InsertOrAssign((lo << 32) | hi, i);
				}
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mh)
					mh = ms;
			}
			{
				NkChrono c;
				NkVector<NkVector<NkEmId>> radial;
				for (uint32 i = 0; i < E; ++i) {
					radial.PushBack(NkVector<NkEmId>{});
					radial[i].PushBack((NkEmId)i);
				}
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mv)
					mv = ms;
			}
		}
		double mr = 1e30;
		for (uint32 r = 0; r < 3u; ++r) {
			NkChrono c;
			NkHashMap<uint64, uint32> seen2;
			seen2.Reserve(E); // LA SEULE DIFFERENCE
			for (uint32 i = 0; i < E; ++i) {
				const uint64 lo = i, hi = i + 1u;
				seen2.InsertOrAssign((lo << 32) | hi, i);
			}
			const double ms = c.Elapsed().ToMilliseconds();
			if (ms < mr)
				mr = ms;
		}
		printf("    %7u entrees : sans Reserve %9.3f ms | AVEC Reserve %8.3f ms | NkVector<NkVector> %8.3f ms\n", E, mh,
			   mr, mv);
	}

	// -- 4. LES DEUX OPERATIONS DE CE CHANTIER -------------------------------
	printf("\n  [complet] chanfrein et extrusion d aretes\n");
	PerfLigne("BevelSelected (tout selectionne)", 3u, [&]() {
		NkEditMesh d = src;
		d.SelectAll();
		NkBevelParams bp;
		bp.offset = 0.002f;
		bp.segments = 1;
		uint32 perdus = 0;
		d.BevelSelected(bp, &perdus);
	});
	PerfLigne("ExtrudeSelectedEdges (tout selectionne)", 5u, [&]() {
		NkEditMesh d = src;
		d.SelectAll();
		NkExtrudeParams ep;
		ep.offset = 0.f;
		uint32 perdus = 0;
		d.ExtrudeSelectedEdges(ep, &perdus);
	});
	printf("\n");
}

// ── PORTEE DES OPERATIONS : COMBIEN D ARETES CHACUNE TOUCHE ─────────────────
// POURQUOI CETTE MESURE, ET POURQUOI CE N EST PAS UNE MOYENNE
// Depuis Q73 `RebuildEdges` est lineaire — mais il reconstruit TOUT. La question
// posee est : une extrusion de 3 faces a-t-elle besoin de toucher les 33 000
// aretes d une grille 128x128 ? Une moyenne sur toutes les operations repondrait
// « environ la moitie » et cacherait que la reponse est QUATORZE pour les unes et
// TOUT pour les autres. Chaque operation a donc sa ligne, et celles dont la portee
// est GLOBALE le disent au lieu de se fondre dans un chiffre moyen : elles ne
// gagneront rien a l incrementalite, et il vaut mieux l ecrire que le decouvrir
// apres l avoir cablee.
//
// CE QU EST UNE ARETE « TOUCHEE », ET POURQUOI ON NE COMPARE PAS DES INDICES
// ⚠ `ToPolygons` / `BuildFromPolygons` RENUMEROTENT tout le maillage a chaque
// operation : comparer des paires d indices avant/apres ne comparerait rien du
// tout — les memes aretes porteraient d autres numeros et la mesure rendrait
// « 100 % touchees » pour toute operation, y compris pour celles qui ne changent
// rien. L identite comparee est donc POSITIONNELLE, avec la quantification de
// `BuildVertexMerge` (pas 1e-4, arrondi) : c est deja l identite topologique de
// ce maillage, pas une convention inventee pour la mesure.
//
// Une arete est TOUCHEE si elle est CREEE, SUPPRIMEE, ou si l une de ses
// extremites a BOUGE. C est exactement l ensemble qu une mise a jour
// incrementale aurait a recalculer — ni plus (elle ne recalcule pas ce qui n a
// pas bouge) ni moins (une arete deplacee change de cellule et doit etre revue).
struct CleArete {
		uint64 a, b;
};

static uint64 CleSommetPos(const NkVec3f &p) {
	// MEME quantification que BuildVertexMerge : arrondi (et non plancher), pas
	// 1e-4, 21 bits par axe. Ecrite ici a l identique et non appelee : la mesure
	// ne doit pas dependre d une fonction que la reecriture pourrait changer.
	const float32 inv = 1.f / 1e-4f;
	const int64 qx = (int64)(p.x * inv + (p.x >= 0.f ? 0.5f : -0.5f));
	const int64 qy = (int64)(p.y * inv + (p.y >= 0.f ? 0.5f : -0.5f));
	const int64 qz = (int64)(p.z * inv + (p.z >= 0.f ? 0.5f : -0.5f));
	return ((uint64)(qx & 0x1FFFFF)) | (((uint64)(qy & 0x1FFFFF)) << 21) | (((uint64)(qz & 0x1FFFFF)) << 42);
}

static int CmpCleArete(const void *x, const void *y) {
	const CleArete *u = (const CleArete *)x, *v = (const CleArete *)y;
	if (u->a != v->a)
		return u->a < v->a ? -1 : 1;
	if (u->b != v->b)
		return u->b < v->b ? -1 : 1;
	return 0;
}

// Ensemble TRIE des aretes vivantes, par identite positionnelle. Trie et non
// hache : une collision de hachage ferait fondre deux aretes distinctes en une
// et RABAISSERAIT le compte de touchees — c est-a-dire qu elle rendrait le
// resultat plus flatteur. Le tri est exact.
static void CollecterAretes(const NkEditMesh &m, NkVector<CleArete> &out) {
	out.Clear();
	for (uint32 i = 0; i < (uint32)m.edges.Size(); ++i) {
		const NkEditMesh::Edge &e = m.edges[i];
		if (!e.alive)
			continue;
		if (e.v0 >= (NkEmId)m.verts.Size() || e.v1 >= (NkEmId)m.verts.Size())
			continue;
		uint64 ka = CleSommetPos(m.verts[e.v0].pos), kb = CleSommetPos(m.verts[e.v1].pos);
		if (ka > kb) {
			const uint64 t = ka;
			ka = kb;
			kb = t;
		}
		CleArete c;
		c.a = ka;
		c.b = kb;
		out.PushBack(c);
	}
	if (out.Size() > 1)
		qsort(out.Data(), (size_t)out.Size(), sizeof(CleArete), CmpCleArete);
}

struct Portee {
		uint32 avant = 0, apres = 0, communes = 0, ajoutees = 0, retirees = 0;

		uint32 Touchees() const {
			return ajoutees + retirees;
		}
};

static Portee ComparerAretes(const NkVector<CleArete> &A, const NkVector<CleArete> &B) {
	Portee p;
	p.avant = (uint32)A.Size();
	p.apres = (uint32)B.Size();
	uint32 i = 0, j = 0;
	while (i < (uint32)A.Size() && j < (uint32)B.Size()) {
		const int c = CmpCleArete(&A[i], &B[j]);
		if (c == 0) {
			p.communes++;
			++i;
			++j;
		} else if (c < 0) {
			p.retirees++;
			++i;
		} else {
			p.ajoutees++;
			++j;
		}
	}
	p.retirees += (uint32)A.Size() - i;
	p.ajoutees += (uint32)B.Size() - j;
	return p;
}

// Selectionne au plus `n` faces DEUX A DEUX NON ADJACENTES (aucun sommet commun).
// ⚠ Selectionner « les 3 premieres faces » d une grille en selectionnerait en
// realite davantage : la selection est PAR SOMMET, et deux quads voisins
// partagent deux sommets — le second quad deviendrait selectionne sans que
// personne ne l ait demande. Le compte reellement obtenu est RENDU par la
// fonction et IMPRIME sur chaque ligne : un cas dont la precondition derape ne
// doit pas pouvoir se faire passer pour une mesure.
static uint32 SelectionnerFacesIsolees(NkEditMesh &m, uint32 n, NkVector<uint32> *outFaces = nullptr) {
	// ⚠ ECARTER LES FACES NE SUFFIT PAS, ET LA PREMIERE VERSION LE PROUVAIT.
	// Reserver les sommets des faces choisies empechait bien de choisir une
	// voisine -- mais une face SITUEE ENTRE deux choisies voit ses quatre
	// sommets reserves par elles, et devient selectionnee sans que personne ne
	// l ait demandee. Sur une grille, demander 3 faces en donnait CINQ.
	// La ligne le disait (`sel=5`), et c est tout ce qui l a fait voir.
	// On ECARTE donc les indices, et on VERIFIE : si le compte obtenu n est pas
	// celui demande, on recommence avec un pas plus grand plutot que de rendre
	// un resultat approchant.
	for (uint32 pas = 1u; pas <= 8u; ++pas) {
		m.SelectNone();
		NkVector<uint8> pris;
		pris.Resize((uint32)m.verts.Size());
		for (uint32 i = 0; i < (uint32)pris.Size(); ++i)
			pris[i] = 0;
		NkVector<NkEmId> fv;
		uint32 poses = 0;
		uint32 dernier = 0xFFFFFFFFu;
		for (uint32 f = 0; f < (uint32)m.faces.Size() && poses < n; ++f) {
			if (!m.faces[f].alive)
				continue;
			if (dernier != 0xFFFFFFFFu && f < dernier + pas)
				continue;
			m.GetFaceVerts((NkEmId)f, fv);
			bool libre = true;
			for (uint32 k = 0; k < (uint32)fv.Size(); ++k)
				if (fv[k] < (NkEmId)pris.Size() && pris[fv[k]])
					libre = false;
			if (!libre)
				continue;
			for (uint32 k = 0; k < (uint32)fv.Size(); ++k)
				if (fv[k] < (NkEmId)m.verts.Size()) {
					m.verts[fv[k]].sel = 1;
					pris[fv[k]] = 1;
				}
			dernier = f;
			poses++;
		}
		// Compte REEL de faces selectionnees, pas le nombre demande.
		uint32 sel = 0;
		if (outFaces)
			outFaces->Clear();
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.FaceIsSelected((NkEmId)f)) {
				sel++;
				if (outFaces)
					outFaces->PushBack(f);
			}
		if (sel == n || pas == 8u)
			return sel;
	}
	return 0u;
}

// Applique `op` a une copie de `src`, rend la portee et le temps (minimum sur
// `passes` — le minimum et non la moyenne : une passe ralentie par le systeme
// tirerait la moyenne vers le haut sans rien dire du code).
template <typename F> static void LignePortee(const char *nom, const NkEditMesh &src, uint32 passes, F op) {
	NkVector<CleArete> A, B;
	CollecterAretes(src, A);
	uint32 selFaces = 0;
	double mn = 1e30;
	for (uint32 r = 0; r < passes; ++r) {
		NkEditMesh d = src;
		selFaces = op(d, true); // pose la selection, HORS chronometre
		NkChrono c;
		op(d, false); // l operation seule
		const double ms = c.Elapsed().ToMilliseconds();
		if (ms < mn)
			mn = ms;
		if (r + 1 == passes) {
			d.RebuildEdges(); // l operation laisse `edges` vide (BuildFromPolygons::Clear)
			CollecterAretes(d, B);
		}
	}
	const Portee p = ComparerAretes(A, B);
	const double pct = p.avant ? (100.0 * (double)p.Touchees() / (double)p.avant) : 0.0;
	printf("  %-34s sel=%-6u A %6u -> %6u  touchees %6u (%6.2f %%)  %9.3f ms\n", nom, selFaces, p.avant, p.apres,
		   p.Touchees(), pct, mn);
}

static void PorteeBattery() {
	const uint32 N = 128u;
	NkVector<NkVertex3D> gv;
	NkVector<uint32> gi;
	MakeGrid(N, gv, gi);
	NkEditMesh src;
	src.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
	src.RebuildEdges();
	uint32 fc = 0;
	for (uint32 f = 0; f < (uint32)src.faces.Size(); ++f)
		if (src.faces[f].alive)
			fc++;
	printf("\n=== PORTEE DES OPERATIONS : combien d aretes chacune touche VRAIMENT ===\n");
	printf("  maillage : grille %ux%u soudee -- %u sommets, %u faces, %u aretes\n", N, N, src.VertCount(), fc,
		   src.EdgeCount());
	printf("  touchee = creee, supprimee, ou dont une extremite a bouge (identite POSITIONNELLE)\n\n");

	printf("  -- selection LOCALE : 3 faces isolees sur %u --\n", fc);
	LignePortee("ExtrudeSelectedFaces", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return SelectionnerFacesIsolees(d, 3u);
		NkExtrudeParams ep;
		ep.offset = 0.05f;
		d.ExtrudeSelectedFaces(ep);
		return 0u;
	});
	LignePortee("InsetSelectedFaces", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return SelectionnerFacesIsolees(d, 3u);
		NkInsetParams ip;
		ip.thickness = 0.002f;
		d.InsetSelectedFaces(ip);
		return 0u;
	});
	LignePortee("SubdivideSelectedFaces", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return SelectionnerFacesIsolees(d, 3u);
		NkSubdivideParams sp;
		sp.cuts = 1;
		d.SubdivideSelectedFaces(sp);
		return 0u;
	});
	LignePortee("BevelSelected", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return SelectionnerFacesIsolees(d, 3u);
		NkBevelParams bp;
		bp.offset = 0.001f;
		bp.segments = 1;
		uint32 perdus = 0;
		d.BevelSelected(bp, &perdus);
		return 0u;
	});
	LignePortee("DeleteSelectedFaces", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return SelectionnerFacesIsolees(d, 3u);
		d.DeleteSelectedFaces();
		return 0u;
	});
	LignePortee("MoveSelected (aucune topologie)", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return SelectionnerFacesIsolees(d, 3u);
		d.MoveSelected(NkVec3f{0.f, 0.05f, 0.f});
		return 0u;
	});

	printf("\n  -- selection GLOBALE ou operation de portee GLOBALE --\n");
	LignePortee("ExtrudeSelectedFaces (tout)", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep) {
			d.SelectAll();
			uint32 s = 0;
			for (uint32 f = 0; f < (uint32)d.faces.Size(); ++f)
				if (d.faces[f].alive && d.FaceIsSelected((NkEmId)f))
					s++;
			return s;
		}
		NkExtrudeParams ep;
		ep.offset = 0.05f;
		d.ExtrudeSelectedFaces(ep);
		return 0u;
	});
	LignePortee("SubdivideCatmullClark(1)", src, 1u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return 0u;
		d.SubdivideCatmullClark(1);
		return 0u;
	});
	LignePortee("modificateur Triangulate", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return 0u;
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Triangulate;
		mo.Apply(d);
		return 0u;
	});
	LignePortee("modificateur Mirror", src, 3u, [](NkEditMesh &d, bool prep) -> uint32 {
		if (prep)
			return 0u;
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Mirror;
		mo.mirrorMerge = false;
		mo.Apply(d);
		return 0u;
	});

	// ── LA COURBE QUI FAIT LA DEMONSTRATION ─────────────────────────────────
	// Le nombre d aretes touchees est CONSTANT (3 faces isolees, quelle que soit
	// la grille). Si le temps, lui, suit la taille du MAILLAGE, alors le cout
	// n est pas paye pour le travail demande — et c est cela, et rien d autre,
	// que l incrementalite viendrait supprimer.
	// ⚠ La colonne `touchees` est sur la ligne EXPRES : si elle cessait d etre
	// constante, la courbe ne mesurerait plus ce qu elle pretend mesurer, et rien
	// d autre ne le dirait.
	printf("\n=== LE COUT D UNE EDITION LOCALE SUIT LA TAILLE DU MAILLAGE ===\n");
	printf("  extrusion de 3 faces isolees, grille de cote x2 (donc faces x4)\n\n");
	{
		double prec = 0.0;
		for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
			NkVector<NkVertex3D> qv;
			NkVector<uint32> qi;
			MakeGrid(nn, qv, qi);
			NkEditMesh q;
			q.BuildFromIndexed(qv.Data(), (uint32)qv.Size(), qi.Data(), (uint32)qi.Size(), true);
			q.RebuildEdges();
			NkVector<CleArete> A, B;
			CollecterAretes(q, A);
			double mn = 1e30;
			uint32 sel = 0;
			const uint32 passes = (nn >= 128u) ? 3u : 5u;
			for (uint32 r = 0; r < passes; ++r) {
				NkEditMesh d = q;
				sel = SelectionnerFacesIsolees(d, 3u);
				NkExtrudeParams ep;
				ep.offset = 0.05f;
				NkChrono c;
				d.ExtrudeSelectedFaces(ep);
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mn)
					mn = ms;
				if (r + 1 == passes) {
					d.RebuildEdges();
					CollecterAretes(d, B);
				}
			}
			const Portee p = ComparerAretes(A, B);
			printf("    %6u faces : sel=%u  touchees %4u sur %6u  %9.3f ms", nn * nn, sel, p.Touchees(), p.avant, mn);
			if (prec > 0.0)
				printf("   x%.1f\n", mn / prec);
			else
				printf("\n");
			prec = mn;
		}
	}

	// ── OU PART CE TEMPS ────────────────────────────────────────────────────
	// Le tour complet que fait TOUTE operation d edition : sortir le maillage
	// entier en polygones, le muter, le reconstruire entier, relier les jumelles,
	// recalculer toutes les normales, puis reconstruire toutes les aretes.
	// Les lignes mesurables SEULES le sont ; ce qui reste est le travail propre
	// de l operation, obtenu par DIFFERENCE et annonce comme tel — pas presente
	// comme une mesure directe.
	printf("\n=== OU PART LE TEMPS D UNE EXTRUSION DE 3 FACES SUR 65 536 FACES ===\n");
	{
		NkVector<NkVertex3D> qv;
		NkVector<uint32> qi;
		MakeGrid(256u, qv, qi);
		NkEditMesh q;
		q.BuildFromIndexed(qv.Data(), (uint32)qv.Size(), qi.Data(), (uint32)qi.Size(), true);
		q.RebuildEdges();

		double mTotal = 1e30, mToPoly = 1e30, mBuild = 1e30, mRebuild = 1e30, mNorm = 1e30;
		NkVector<NkVertex3D> pv;
		NkVector<uint32> fs, fv;
		NkVector<NkEditMesh::FaceAttrib> fa;
		q.ToPolygons(pv, fs, fv, &fa);
		const uint32 nfc = (uint32)fs.Size() - 1u;
		for (uint32 r = 0; r < 3u; ++r) {
			{
				NkEditMesh d = q;
				SelectionnerFacesIsolees(d, 3u);
				NkExtrudeParams ep;
				ep.offset = 0.05f;
				NkChrono c;
				d.ExtrudeSelectedFaces(ep);
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mTotal)
					mTotal = ms;
			}
			{
				NkVector<NkVertex3D> a;
				NkVector<uint32> b, cc;
				NkVector<NkEditMesh::FaceAttrib> dd;
				NkChrono c;
				q.ToPolygons(a, b, cc, &dd);
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mToPoly)
					mToPoly = ms;
			}
			{
				NkEditMesh d;
				NkChrono c;
				d.BuildFromPolygons(pv.Data(), (uint32)pv.Size(), fs.Data(), nfc, fv.Data(), fa.Data());
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mBuild)
					mBuild = ms;
			}
			{
				NkEditMesh d = q;
				NkChrono c;
				d.RebuildEdges();
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mRebuild)
					mRebuild = ms;
			}
			{
				NkEditMesh d = q;
				NkChrono c;
				d.RecomputeNormals();
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mNorm)
					mNorm = ms;
			}
		}
		printf("  extrusion complete (3 faces)                  %9.3f ms\n", mTotal);
		printf("    dont ToPolygons (maillage ENTIER)           %9.3f ms\n", mToPoly);
		printf("    dont BuildFromPolygons (maillage ENTIER)    %9.3f ms   (inclut LinkTwins + RecomputeNormals)\n",
			   mBuild);
		printf("      dont RecomputeNormals seul                %9.3f ms\n", mNorm);
		printf("  RebuildEdges, s il etait appele en plus       %9.3f ms\n", mRebuild);
		const double reste = mTotal - mToPoly - mBuild;
		printf("  reste par DIFFERENCE = travail propre de l op %9.3f ms   (pas une mesure directe)\n", reste);
	}
	printf("\n");

	// ── LE SEUL ENDROIT OU LA STRUCTURE SURVIT A L OPERATION ────────────
	// Toutes les operations d edition detruisent et refont le maillage entier
	// (ToPolygons -> BuildFromPolygons). DEUX fonctions font exception : elles
	// travaillent sur la structure EN PLACE, et ce sont donc les seules ou une
	// mise a jour incrementale aurait un sens.
	//   - `AddWireEdge` : les faces et les demi-aretes ne bougent pas, une arete
	//     est ajoutee -- et la fonction appelle pourtant `RebuildEdges` en entier.
	//   - `EdgeBetween` : une simple QUESTION, qui n ecrit rien.
	// ⚠ Ce qui se mesure ici n est pas le cout d UN appel mais sa CROISSANCE
	// avec la taille du maillage. Un editeur en emet un par clic : si le cout
	// d un clic suit le nombre de sommets, tracer k aretes coute k x n, et le
	// cas ne se voit sur aucun cube.
	printf("\n=== LES DEUX SEULES OPERATIONS QUI NE REFONT PAS LE MAILLAGE ===\n");
	printf("  cout de 20 appels, par taille de maillage -- c est la CROISSANCE qui se lit\n\n");
	{
		double pw = 0.0, pq = 0.0;
		for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
			NkVector<NkVertex3D> qv;
			NkVector<uint32> qi;
			MakeGrid(nn, qv, qi);
			NkEditMesh q;
			q.BuildFromIndexed(qv.Data(), (uint32)qv.Size(), qi.Data(), (uint32)qi.Size(), true);
			q.RebuildEdges();
			const uint32 nv = q.VertCount();
			const uint32 K = 20u;
			// DIAGONALES : deux sommets NON deja relies, donc chaque appel cree
			// vraiment une arete. Sans cela `AddWireEdge` sortirait par son chemin
			// « deja presente » et la mesure porterait sur le refus. Le compte
			// CREE est imprime : le jour ou il tombe a 0, la ligne cesse de mesurer
			// ce qu elle annonce, et rien d autre ne le dirait.
			double mw = 1e30;
			uint32 creees = 0;
			for (uint32 r = 0; r < 3u; ++r) {
				NkEditMesh d = q;
				const uint32 avant = d.EdgeCount();
				NkChrono c;
				for (uint32 k = 0; k < K; ++k) {
					const uint32 a = (k * 7u) % nv;
					const uint32 b = (a + nn + 2u) % nv;
					d.AddWireEdge(a, b);
				}
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mw)
					mw = ms;
				creees = d.EdgeCount() - avant;
			}
			double mq = 1e30;
			uint32 trouvees = 0;
			for (uint32 r = 0; r < 3u; ++r) {
				uint32 t = 0;
				NkChrono c;
				for (uint32 k = 0; k < K; ++k) {
					const uint32 a = (k * 7u) % nv;
					if (q.EdgeBetween(a, a + 1u) != NK_EM_INVALID)
						t++;
				}
				const double ms = c.Elapsed().ToMilliseconds();
				if (ms < mq)
					mq = ms;
				trouvees = t;
			}
			printf("    %6u faces (%6u sommets) : AddWireEdge %9.3f ms (creees=%u)", nn * nn, nv, mw, creees);
			if (pw > 0.0)
				printf(" x%.1f", mw / pw);
			printf("   | EdgeBetween %8.3f ms (trouvees=%u)", mq, trouvees);
			if (pq > 0.0)
				printf(" x%.1f", mq / pq);
			printf("\n");
			pw = mw;
			pq = mq;
		}

		// ── LES DEUX CHEMINS D EXTRUSION, EN ALTERNANCE ET NORMALISES ───────────
		// POURQUOI CE BLOC EST PERMANENT
		// L etape 3 localise les passes de remise en etat une par une. Chaque
		// localisation doit etre mesuree CONTRE l ancien chemin -- et la machine a
		// oscille de x1,9 entre deux campagnes du MEME binaire. Lire des
		// millisecondes brutes a donne « x1,10 » puis « x2,3 » sur des binaires
		// identiques.
		// Les deux chemins sont donc mesures DANS LA MEME BOUCLE, en alternance, sur
		// le MEME maillage. Un TEMOIN qui ne passe par aucun des deux est mesure
		// dans la meme boucle : sans lui, un rapport de 1,3 ne dit pas si le code a
		// change ou si la machine a ralenti pendant la campagne.
		printf("\n=== LES DEUX CHEMINS D EXTRUSION, EN ALTERNANCE ===\n");
		printf("  region LOCALE : 3 faces isolees -- le cas de l utilisateur\n");
		printf("    %8s %14s %14s %10s %14s\n", "faces", "soupe (ms)", "en place (ms)", "rapport", "temoin (ms)");
		{
			for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
				NkVector<NkVertex3D> gv;
				NkVector<uint32> gi;
				MakeGrid(nn, gv, gi);
				NkEditMesh m;
				m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
				NkVector<uint32> sel;
				const uint32 nsel = SelectionnerFacesIsolees(m, 3u, &sel);
				NkExtrudeParams ep;
				ep.offset = 0.05f;
				double mSoupe = 1e30, mPlace = 1e30, mTem = 1e30;
				const uint32 passes = (nn >= 128u) ? 5u : 9u;
				for (uint32 r = 0; r < passes; ++r) {
					{
						NkEditMesh d = m;
						NkChrono c;
						d.ExtrudeSelectedFaces(ep);
						const double ms = c.Elapsed().ToMilliseconds();
						if (ms < mSoupe)
							mSoupe = ms;
					}
					{
						NkEditMesh d = m;
						NkChrono c;
						d.ExtrudeSelectedFacesInPlace(ep);
						const double ms = c.Elapsed().ToMilliseconds();
						if (ms < mPlace)
							mPlace = ms;
					}
					{
						NkEditMesh d = m;
						NkChrono c;
						d.RecomputeNormals();
						const double ms = c.Elapsed().ToMilliseconds();
						if (ms < mTem)
							mTem = ms;
					}
				}
				(void)nsel;
				printf("    %8u %14.4f %14.4f %9.2fx %14.4f   (sel %u)\n", nn * nn, mSoupe, mPlace,
					   (mSoupe > 0.0) ? (mPlace / mSoupe) : 0.0, mTem, nsel);
			}
		}
		printf("  region GLOBALE : tout selectionne\n");
		printf("    %8s %14s %14s %10s %14s\n", "faces", "soupe (ms)", "en place (ms)", "rapport", "temoin (ms)");
		{
			for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
				NkVector<NkVertex3D> gv;
				NkVector<uint32> gi;
				MakeGrid(nn, gv, gi);
				NkEditMesh m;
				m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
				m.SelectAll();
				const uint32 nsel = 0u;
				NkExtrudeParams ep;
				ep.offset = 0.05f;
				double mSoupe = 1e30, mPlace = 1e30, mTem = 1e30;
				const uint32 passes = (nn >= 128u) ? 5u : 9u;
				for (uint32 r = 0; r < passes; ++r) {
					{
						NkEditMesh d = m;
						NkChrono c;
						d.ExtrudeSelectedFaces(ep);
						const double ms = c.Elapsed().ToMilliseconds();
						if (ms < mSoupe)
							mSoupe = ms;
					}
					{
						NkEditMesh d = m;
						NkChrono c;
						d.ExtrudeSelectedFacesInPlace(ep);
						const double ms = c.Elapsed().ToMilliseconds();
						if (ms < mPlace)
							mPlace = ms;
					}
					{
						NkEditMesh d = m;
						NkChrono c;
						d.RecomputeNormals();
						const double ms = c.Elapsed().ToMilliseconds();
						if (ms < mTem)
							mTem = ms;
					}
				}
				(void)nsel;
				printf("    %8u %14.4f %14.4f %9.2fx %14.4f   (sel %u)\n", nn * nn, mSoupe, mPlace,
					   (mSoupe > 0.0) ? (mPlace / mSoupe) : 0.0, mTem, nsel);
			}
		}
		printf("\n");
		// ── ATTRIBUTION DE LA CROISSANCE RESIDUELLE D AddWireEdge ───────────
		// J avais laisse la piste ouverte en Q74 : « reallocation amortie de
		// edges/diskPool ». Une piste n est pas une attribution. Elle se verifie
		// par DEUX mesures qui ne peuvent pas etre vraies ensemble :
		//
		//   (a) COMPTE DIRECT des reallocations. `edges.Data()` et
		//       `diskPool.Data()` changent d adresse a chaque fois que le tableau
		//       est reloge. On les releve avant/apres chaque appel. Si la these est
		//       bonne, il y en a une poignee pour 20 appels, PAS une par appel.
		//
		//   (b) COUT PAR APPEL selon le NOMBRE d appels. Une reallocation est un
		//       evenement en O(n) AMORTI sur les appels suivants : passer de 20 a
		//       200 appels doit faire CHUTER le cout unitaire. Un vrai O(n) par
		//       appel, lui, le laisserait PLAT.
		// ⚠ (a) seule ne suffirait pas : compter des relogements ne dit pas ce
		// qu ils coutent. (b) seule ne suffirait pas non plus : une chute du cout
		// unitaire pourrait venir du cache qui se rechauffe. Ensemble, elles
		// tranchent.
		printf("\n=== D OU VIENT LA CROISSANCE RESIDUELLE D AddWireEdge ===\n");
		printf("  la these : relogement de edges/diskPool, en O(n) AMORTI -- pas un cout par appel\n\n");
		{
			for (uint32 nn = 64u; nn <= 256u; nn *= 2u) {
				NkVector<NkVertex3D> qv;
				NkVector<uint32> qi;
				MakeGrid(nn, qv, qi);
				NkEditMesh q;
				q.BuildFromIndexed(qv.Data(), (uint32)qv.Size(), qi.Data(), (uint32)qi.Size(), true);
				q.RebuildEdges();
				const uint32 nv = q.VertCount();
				double totalK[2] = {0.0, 0.0};
				for (uint32 ki = 0; ki < 2u; ++ki) {
					const uint32 K = (ki == 0) ? 20u : 200u;
					double mn = 1e30;
					uint32 relogE = 0, relogD = 0, crees = 0;
					for (uint32 r = 0; r < 3u; ++r) {
						NkEditMesh d = q;
						const uint32 avant = d.EdgeCount();
						const void *pe = (const void *)d.edges.Data();
						// ⚠ `diskPool` N'EXISTE PLUS, ET C'EST LA MESURE ELLE-MEME.
						// Ce banc relevait DEUX relogements : celui de `edges` et celui du
						// reservoir de disques. Le second a disparu avec le reservoir : un
						// cycle chaine n'a rien a reloger. La colonne est conservee et
						// vaudra 0 — non pas parce qu'on a cesse de regarder, mais parce
						// qu'il n'y a plus rien a voir. La retirer ferait croire qu'elle
						// n'avait jamais rien mesure.
						const void *pd = (const void *)d.hedges.Data();
						uint32 re = 0, rd = 0;
						NkChrono c;
						for (uint32 k = 0; k < K; ++k) {
							// Paires TOUTES DIFFERENTES : reutiliser les memes ferait sortir
							// la fonction par son chemin « deja presente », qui ne pousse rien
							// et ne peut donc rien reloger. Le compte `crees` est sur la ligne.
							const uint32 a = (k * 7u) % nv;
							const uint32 b = (a + nn + 2u) % nv;
							d.AddWireEdge(a, b);
						}
						const double ms = c.Elapsed().ToMilliseconds();
						// Les relogements sont RELEVES hors chronometre, apres coup : les
						// compter dedans mesurerait la mesure.
						if ((const void *)d.edges.Data() != pe)
							re = 1;
						if ((const void *)d.hedges.Data() != pd)
							rd = 1; // `hedges` ne grossit pas sur un filaire : attendu 0
						if (ms < mn) {
							mn = ms;
							relogE = re;
							relogD = rd;
						}
						crees = d.EdgeCount() - avant;
					}
					printf("    %6u faces  K=%3u : %8.3f ms total  %8.4f ms/appel  crees=%u  edges reloge=%u  hedges "
						   "reloge=%u\n",
						   nn * nn, K, mn, mn / (double)K, crees, relogE, relogD);
					totalK[ki] = mn;
				}
				// ── LA DECOMPOSITION, RESOLUE ET NON RACONTEE ───────────────────
				// Le MEME relogement unique apparait dans les deux mesures. Donc
				//     total(20) = R + 20.c        total(200) = R + 200.c
				// deux equations, deux inconnues : le cout FIXE (le relogement, en
				// O(n)) et le cout MARGINAL d un appel. Les separer est la seule
				// facon de dire si la fonction est devenue incrementale : un cout
				// marginal qui suivrait la taille du maillage dirait que non, et la
				// moyenne brute -- qui melange les deux -- ne les distingue pas.
				{
					const double c = (totalK[1] - totalK[0]) / 180.0;
					const double R = totalK[0] - 20.0 * c;
					// ⚠ UN MARGINAL NEGATIF N EST PAS UN TEMPS NEGATIF. Il veut dire
					// que 180 appels de plus ne se distinguent pas du bruit entre deux
					// lancements : le cout marginal est SOUS LA RESOLUTION de la
					// difference. C est une conclusion, pas une anomalie -- mais un
					// nombre negatif imprime comme un temps se ferait recopier tel quel
					// dans un rapport, alors on le DIT au lieu de l afficher.
					if (c > 0.0)
						printf("            -> fixe (relogement, O(n)) %8.3f ms | MARGINAL par appel %9.5f ms\n", R, c);
					else
						printf("            -> fixe (relogement, O(n)) %8.3f ms | MARGINAL sous la resolution "
							   "(180 appels de plus ne se distinguent pas du bruit)\n",
							   totalK[0]);
				}
			}
		}
	}
}

// ── TEMOIN DE JUSTESSE DE RebuildEdges ──────────────────────────────────────
// POURQUOI CE TEMOIN EXISTE, ET POURQUOI MAINTENANT
// `RebuildEdges` va etre REECRIT pour sa complexite (cf. --perf : x4 faces
// coutent x22 de temps). Une reconstruction d aretes plus RAPIDE et FAUSSE
// serait invisible jusqu au premier biseau de travers -- et le banc, lui, ne
// mesurait la topologie reconstruite par AUCUNE ligne dediee.
//
// ⚠ DEUX EMPREINTES, ET C EST LE POINT DE CE TEMOIN.
// Une seule empreinte ordonnee ne saurait pas distinguer deux echecs tres
// differents : « la topologie a change » (grave) et « les memes aretes sortent
// dans un autre ordre » (benin, mais qui fait tomber la ligne quand meme).
//   - `ord`   : empreinte de la SUITE (v0,v1,radialCount) -- sensible a l ordre ;
//   - `ens`   : somme des empreintes par arete -- INVARIANTE par reordonnancement.
// Si `ens` tient et que `ord` bouge, la reecriture a seulement change l ordre
// d emission. Si `ens` bouge, elle a change la TOPOLOGIE, et c est un defaut.
// Sans les deux, on ne saurait pas laquelle des deux vient d arriver.
static uint64 EmpreinteMele(uint64 h, uint64 v) {
	h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
	return h;
}

struct SigAretes {
		uint32 aretes = 0, filaires = 0, bords = 0, interieures = 0, nonManifold = 0;
		uint32 radialTotal = 0, diskTotal = 0, hedgesLiees = 0;
		uint64 ord = 0, ens = 0;
};

static SigAretes SignerAretes(const NkEditMesh &m) {
	SigAretes s;
	s.ord = 1469598103934665603ull;
	for (uint32 i = 0; i < (uint32)m.edges.Size(); ++i) {
		const NkEditMesh::Edge &e = m.edges[i];
		if (!e.alive)
			continue;
		s.aretes++;
		if (e.radialCount == 0u)
			s.filaires++;
		else if (e.radialCount == 1u)
			s.bords++;
		else if (e.radialCount == 2u)
			s.interieures++;
		else
			s.nonManifold++;
		s.radialTotal += e.radialCount;
		// L empreinte porte (v0,v1,radialCount) : l identite de l arete ET son
		// nombre d incidences. Deux maillages qui n auraient pas les memes faces
		// autour d une meme arete ne peuvent pas rendre la meme valeur.
		uint64 h = 1469598103934665603ull;
		h = EmpreinteMele(h, (uint64)e.v0);
		h = EmpreinteMele(h, (uint64)e.v1);
		h = EmpreinteMele(h, (uint64)e.radialCount);
		s.ord = EmpreinteMele(s.ord, h);
		s.ens += h; // somme : insensible a l ordre, sensible au contenu
	}
	// ⚠ MESURE NEUTRE VIS-A-VIS DE LA REPRESENTATION, ET C EST DELIBERE.
	// Ceci valait `m.diskPool.Size()` : la taille d un RESERVOIR. Un temoin qui
	// mesure le conteneur au lieu de la chose contenue ne peut pas survivre au
	// changement de conteneur -- et il tomberait alors sans qu on sache si c est
	// la topologie ou le rangement qui a bouge. On compte donc les PAS
	// reellement parcourus dans les cycles disque.
	// Sur les REPRESENTANTS seuls : une copie coincidente ne porte pas son propre
	// disque, elle voit celui de son representant ; sommer sur toutes les copies
	// compterait trois fois le disque d un coin de cube.
	{
		uint32 pas = 0;
		NkVector<NkEmId> inc;
		for (uint32 v = 0; v < m.VertCount(); ++v)
			if (m.VertOwner(v) == v)
				pas += m.VertEdges(v, inc);
		s.diskTotal = pas;
	}
	for (uint32 h = 0; h < (uint32)m.hedges.Size(); ++h)
		if (m.hedges[h].alive && m.hedges[h].edge != NK_EM_INVALID)
			s.hedgesLiees++;
	return s;
}

static void AretesBattery() {
	auto ligne = [](const char *nom, const NkEditMesh &m) {
		const SigAretes s = SignerAretes(m);
		// La partition est sur la ligne : filaires + bords + interieures +
		// nonManifold DOIT valoir `aretes`. Une classe oubliee se verrait ici et
		// nulle part ailleurs.
		const uint32 somme = s.filaires + s.bords + s.interieures + s.nonManifold;
		Put("{0:<34} A={1} fil={2} bord={3} int={4} nonmanif={5} part={6} radial={7} disk={8} hl={9} ord={10} ens={11}",
			nom, s.aretes, s.filaires, s.bords, s.interieures, s.nonManifold, (somme == s.aretes) ? 1u : 0u,
			s.radialTotal, s.diskTotal, s.hedgesLiees, s.ord, s.ens);
	};

	// -- 1. CUBE : sommets DUPLIQUES par face (24 pour 8 positions) ----------
	// C est le cas qui exige l identite soudee : sans elle, 24 aretes au lieu
	// de 12. Le temoin le fige.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		ligne("aretes/cube-soude", m);
	}

	// -- 2. GRILLE OUVERTE : des aretes de BORD, que le cube n a pas ---------
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(4, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		ligne("aretes/grille-bords", m);
	}

	// -- 3. IDEMPOTENCE : reconstruire deux fois ne change RIEN --------------
	// ⚠ Un defaut classique d une reecriture : la deuxieme passe voit un etat
	// deja peuple et double des incidences, ou perd les filaires. Une seule
	// reconstruction ne le montrerait jamais.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(4, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const SigAretes a = SignerAretes(m);
		m.RebuildEdges();
		m.RebuildEdges();
		const SigAretes b = SignerAretes(m);
		Put("{0:<34} A {1} -> {2} ord identique={3} ens identique={4} (1/1 : rejouer ne change rien)",
			"aretes/idempotence", a.aretes, b.aretes, (a.ord == b.ord) ? 1u : 0u, (a.ens == b.ens) ? 1u : 0u);
	}

	// -- 4. ARETE FILAIRE : elle ne se deduit d aucune face ------------------
	// C est toute la raison d etre de la liste `edges` : une reconstruction qui
	// repart des demi-aretes ne peut PAS la retrouver. Si une reecriture oublie
	// de la reinserer, elle disparait sans qu aucune face ne change.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const uint32 avant = (uint32)m.edges.Size();
		for (uint32 i = 0; i < m.VertCount(); ++i)
			m.verts[i].sel = 0;
		// DIAGONALE d une face (sommets 0 et 2) : elle n existe pas apres quadify,
		// donc MakeEdgeFromSelected cree une arete FILAIRE, portee par aucune face.
		// ⚠ La premiere version de ce cas appelait MakeFaceFromSelected et rendait
		// ok=0 : l operation etait REFUSEE, fil valait 0, et la ligne avait pourtant
		// l air de mesurer quelque chose. Un cas dont la precondition echoue ne
		// prouve rien -- c est le `ok` sur la ligne qui l a fait voir.
		m.verts[0].sel = 1;
		m.verts[2].sel = 1;
		const bool ok = m.MakeEdgeFromSelected();
		m.RebuildEdges();
		const SigAretes s = SignerAretes(m);
		Put("{0:<34} ok={1} A {2} -> {3} fil={4} (fil>=1 : le filaire survit au rebuild)", "aretes/filaire-survit",
			ok ? 1 : 0, avant, s.aretes, s.filaires);
	}

	// -- 5. JONCTION EN T : une arete portee par TROIS faces -----------------
	// Le cas que `twin` seul ne sait pas representer. Le cycle radial doit voir
	// les trois ; une reecriture qui n en garderait que deux serait invisible
	// partout ailleurs.
	{
		const NkVec3f ps[8] = {{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {1.f, 0.f, 1.f}, {0.f, 0.f, 1.f},
							   {1.f, 1.f, 0.f}, {1.f, 1.f, 1.f}, {2.f, 0.f, 0.f}, {2.f, 0.f, 1.f}};
		NkVertex3D vs[8];
		for (uint32 k = 0; k < 8; ++k) {
			NkVertex3D t{};
			t.pos = ps[k];
			t.normal = {0.f, 1.f, 0.f};
			t.color = 0xFFFFFFFFu;
			vs[k] = t;
		}
		// Trois quads partageant l arete (1,2).
		const uint32 fs[4] = {0u, 4u, 8u, 12u};
		const uint32 fv[12] = {0u, 1u, 2u, 3u, 1u, 4u, 5u, 2u, 1u, 6u, 7u, 2u};
		NkEditMesh m;
		m.BuildFromPolygons(vs, 8u, fs, 3u, fv);
		m.RebuildEdges();
		ligne("aretes/jonction-T-radial3", m);
	}
}

// ── LES MODIFICATEURS QUE `matmod/` N EXERCAIT PAS ──────────────────────────
// COMMENT LE TROU A ETE TROUVE, ET POURQUOI IL N ETAIT PAS VISIBLE
// `NkModifierType` compte DIX-SEPT types. La famille `matmod/`, ecrite en Q72
// pour combler un trou du meme genre, en exerce SEPT : Mirror, Array,
// Triangulate (ses deux chemins), Solidify, Mask, Build, Screw. Les dix autres
// n avaient aucune ligne.
//
// Q72 avait pourtant tire la lecon exacte : « une famille de cas qui porte le
// nom d un domaine donne l impression de couvrir ce domaine ; elle ne couvre que
// ce qu elle exerce ». Elle a ete appliquee au perimetre trouve ce jour-la, pas
// a l ENUMERATION. Un compte -- 7 sur 17 -- l aurait dit tout de suite ; c est
// pour ca qu il est ecrit ici, et pas la liste des noms.
//
// CINQ des dix restants sont TOPOLOGIQUES (ils creent ou detruisent des faces,
// donc ils peuvent repeindre) : Subsurf, Weld, Bevel, EdgeSplit, Decimate. Ce
// sont ceux-la qui gagnent une ligne.
// QUATRE sont PUREMENT GEOMETRIQUES (Cast, SimpleDeform, Smooth, Wave) : ils
// deplacent des sommets sans toucher aux faces. Leur poser une ligne materiau
// produirait un « rien n a change » qui ne peut pas etre autre chose -- le
// compteur bloque a zero, une fois de plus. Ils ne sont pas oublies, ils sont
// ECARTES, et pour une raison ecrite.
// Le dixieme, SmoothByAngle, ne touche pas le materiau mais l AUTRE moitie de
// `FaceAttrib` : `smooth`. Il a donc sa ligne, sur `smooth` et non sur le slot.
static void MatModRestantsBattery() {
	auto vivantes = [](const NkEditMesh &m) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				k++;
		return k;
	};
	auto compte = [](const NkEditMesh &m, uint16 slot) {
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == slot)
				k++;
		return k;
	};
	// Nombre de slots DISTINCTS encore portes par au moins une face vivante.
	// Une RELATION plutot qu un compte fige : elle ne se perime pas quand le
	// modificateur change le nombre de faces, ce que la moitie d entre eux font.
	auto slotsVivants = [](const NkEditMesh &m) -> uint32 {
		uint8 vus[8] = {0, 0, 0, 0, 0, 0, 0, 0};
		uint32 k = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive) {
				const uint16 s = m.faces[f].material;
				if (s < 8u && !vus[s]) {
					vus[s] = 1;
					k++;
				}
			}
		return k;
	};
	auto cubePeint = [](NkEditMesh &m) {
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		uint16 s = 1;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive)
				m.faces[f].material = s++;
		m.RebuildEdges();
	};
	// ⚠ CHAQUE LIGNE PORTE `agit`. `Apply` rend `void` : il ne DIT pas s il a
	// fait quelque chose. Un modificateur inerte laisserait le cube intact, donc
	// slot0=0 et six slots vivants -- une ligne parfaitement verte qui n aurait
	// rien mesure. `agit` est donc CONSTATE sur le maillage (sommets, faces ou
	// geometrie), pas demande a la fonction.
	auto empreinteGeo = [](const NkEditMesh &m) -> uint64 {
		uint64 h = 1469598103934665603ull;
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			const NkVec3f p = m.verts[i].pos;
			h = EmpreinteMele(h, (uint64)(int64)(p.x * 100000.f));
			h = EmpreinteMele(h, (uint64)(int64)(p.y * 100000.f));
			h = EmpreinteMele(h, (uint64)(int64)(p.z * 100000.f));
		}
		return h;
	};
	auto ligneSur = [&](const char *nom, void (*base)(NkEditMesh &), NkModifierType t,
						void (*regle)(NkMeshModifier &)) {
		NkEditMesh m;
		base(m);
		const uint32 avant = vivantes(m);
		const uint32 vavant = m.VertCount();
		const uint64 gavant = empreinteGeo(m);
		NkMeshModifier mo;
		mo.type = t;
		regle(mo);
		mo.Apply(m);
		m.RebuildEdges();
		const uint32 agit =
			((vivantes(m) != avant) || (m.VertCount() != vavant) || (empreinteGeo(m) != gavant)) ? 1u : 0u;
		Put("{0:<34} agit={1} faces {2} -> {3} sommets {4} -> {5} slots vivants={6} slot0={7}", nom, agit, avant,
			vivantes(m), vavant, m.VertCount(), slotsVivants(m), compte(m, 0));
	};
	auto ligne = [&](const char *nom, NkModifierType t, void (*regle)(NkMeshModifier &)) {
		ligneSur(
			nom,
			+[](NkEditMesh &m) {
				NkVector<NkVertex3D> v;
				NkVector<uint32> idx;
				MakeCube(v, idx);
				m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
				uint16 s = 1;
				for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
					if (m.faces[f].alive)
						m.faces[f].material = s++;
				m.RebuildEdges();
			},
			t, regle);
	};

	ligne("matmod/subsurf", NkModifierType::NK_ModifierType_Subsurf, [](NkMeshModifier &mo) {
		mo.subsurfLevels = 1;
		mo.subsurfSimple = false;
	});
	// WELD : il FUSIONNE des sommets, donc il peut fusionner des faces -- c est le
	// seul des cinq ou une couleur a le droit de disparaitre. `slots vivants` le
	// dira sans qu on ait a fixer d avance lequel gagne.
	ligne("matmod/weld", NkModifierType::NK_ModifierType_Weld, [](NkMeshModifier &mo) {
		// Corps de la fonction locale.
		mo.weldDistance = 0.001f;
	});
	ligne("matmod/bevel", NkModifierType::NK_ModifierType_Bevel, [](NkMeshModifier &mo) {
		mo.bevelWidth = 0.05f;
		mo.bevelSegments = 1;
	});
	ligne("matmod/edgesplit", NkModifierType::NK_ModifierType_Edge_Split, [](NkMeshModifier &mo) {
		// Corps de la fonction locale.
		mo.edgeSplitAngle = 30.f;
	});
	// ⚠ DECIMATE NE TOURNE PAS SUR LE CUBE, ET LA LIGNE ETAIT VERTE QUAND MEME.
	// Ecrite d abord comme les quatre autres, elle rendait `agit=0` : Decimate
	// dissout les aretes QUASI COPLANAIRES, et un cube n en a aucune. Le
	// modificateur ne faisait donc rien -- et la ligne affichait « slots
	// vivants=6 slot0=0 », c est-a-dire un resultat parfait obtenu en ne mesurant
	// rien. C est `agit` qui l a dit, et personne d autre ne l aurait dit.
	// Une grille TRIANGULEE (pas de quadify) est entierement plane : chaque paire
	// de triangles EST le cas.
	ligneSur(
		"matmod/decimate",
		+[](NkEditMesh &m) {
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			MakeGrid(4, v, idx);
			m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), false);
			uint16 s = 1;
			for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
				if (m.faces[f].alive) {
					m.faces[f].material = s;
					s = (uint16)((s % 6u) + 1u);
				}
			m.RebuildEdges();
		},
		NkModifierType::NK_ModifierType_Decimate,
		[](NkMeshModifier &mo) {
			// Corps de la fonction locale.
			mo.decimateAngle = 5.f;
		});

	// -- SmoothByAngle : l AUTRE moitie de FaceAttrib ------------------------
	// Il ne touche pas le slot, il pose `smooth`. Deux seuils, expres : un seuil
	// qui rendrait TOUT lisse ou TOUT franc ne distinguerait pas « il a decide »
	// de « il a tout mis pareil ». Sur un cube, 30 deg doit tout laisser franc et
	// 100 deg tout rendre lisse -- et les deux lignes ensemble prouvent qu il lit
	// bien l angle.
	{
		NkEditMesh m;
		cubePeint(m);
		NkMeshModifier mo;
		mo.type = NkModifierType::NK_ModifierType_Smooth_By_Angle;
		mo.autoSmoothAngle = 30.f;
		mo.Apply(m);
		uint32 lisses30 = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].smooth)
				lisses30++;
		NkEditMesh m2;
		cubePeint(m2);
		NkMeshModifier mo2;
		mo2.type = NkModifierType::NK_ModifierType_Smooth_By_Angle;
		mo2.autoSmoothAngle = 100.f;
		mo2.Apply(m2);
		uint32 lisses100 = 0;
		for (uint32 f = 0; f < (uint32)m2.faces.Size(); ++f)
			if (m2.faces[f].alive && m2.faces[f].smooth)
				lisses100++;
		// Le SLOT est sur la ligne lui aussi : ce modificateur ecrit dans
		// `FaceAttrib`, et une ecriture qui ecraserait la structure entiere
		// emporterait le materiau avec elle sans qu aucun compte de `smooth` ne
		// bouge d un iota.
		// `depart` : combien de faces etaient lisses AVANT. Sans lui, « 0 et 6 »
		// ne distingue pas « il a decide selon l angle » de « il n a rien fait et
		// le cube etait deja comme ca ».
		Put("{0:<34} depart=0 lisses 30deg={1} 100deg={2} depart-different={3} slots vivants={4} slot0={5}",
			"matmod/ombrage-par-angle", lisses30, lisses100, (lisses30 != lisses100) ? 1u : 0u, slotsVivants(m2),
			compte(m2, 0));
	}
}

// ── TEMOIN DE LA MISE A JOUR INCREMENTALE ───────────────────────────────────
// CE QUE CE TEMOIN CONTROLE, ET POURQUOI IL EST LE POINT CENTRAL DU CHANTIER
// `AddWireEdge` ne reconstruit plus la topologie entiere : il ajoute l arete et
// corrige LES DEUX CYCLES DISQUE de ses extremites. Une mise a jour partielle
// FAUSSE est exactement le genre de defaut qui ne se voit pas : le maillage a le
// bon nombre d aretes, l affichage est correct, et le premier biseau qui suivra
// ce disque partira de travers -- des heures plus tard, sans lien apparent.
//
// ⚠ DEUX CONTROLES, PARCE QU AUCUN DES DEUX NE SUFFIT SEUL.
//   `idem`  : etat incremental, puis RebuildEdges() complet dessus. Si la mise a
//             jour partielle a oublie une incidence ou l a rangee au mauvais
//             endroit, la reconstruction complete ne rendra pas la meme chose.
//             ⚠ Mais ce controle est AVEUGLE a une arete FAUSSE : RebuildEdges
//             preserve les filaires, donc il conserverait fidelement une arete
//             que la mise a jour aurait creee entre les mauvais sommets.
//   `plein` : les MEMES ajouts, avec un RebuildEdges() complet APRES CHACUN --
//             c est-a-dire l ancien comportement. Chaque ajout part alors d une
//             structure FRAICHE, la ou `idem` ne reconstruit qu a la fin : une
//             mise a jour qui ne serait fausse qu au deuxieme ajout consecutif
//             s y voit, et pas dans `idem`.
//
// ⚠ CE QUE NI L UN NI L AUTRE NE PROUVE, ET JE PREFERE L ECRIRE QUE LE LAISSER
// CROIRE : les deux chemins passent par le MEME `AddWireEdge`. Si celui-ci
// creait l arete entre les MAUVAIS sommets, les deux la porteraient et les deux
// resteraient verts. C est pourquoi la ligne porte en plus `disques` : le nombre
// de sommets dont le cycle disque a change, compare au nombre ATTENDU deduit des
// paires demandees. Une arete accrochee au mauvais sommet change un disque que
// personne n a demande, et ce compte-la le voit sans passer par une comparaison
// de deux chemins qui partagent le defaut.
//
// TROIS EMPREINTES, pas une :
//   `ord` / `ens` (cf. SigAretes) pour l ensemble des ARETES ;
//   `disq`        pour le contenu des CYCLES DISQUE -- ce que la mise a jour
//                 incrementale touche, et que les deux premieres ne voient pas.
// Sans la troisieme, un disque oublie passerait : le nombre d aretes, lui, serait
// juste.
//
// ⚠ `pas incr=` / `plein=` comptent les PAS des cycles disque des deux cotes, et
// ils doivent etre EGAUX. Ils imprimaient auparavant la taille du reservoir CSR,
// pour rendre visible l espace mort laisse par la mise a jour incrementale. Cet
// espace mort n existe plus : greffer une arete sur un cycle chaine ne deplace
// rien. Ce qui etait un COUT est devenu une affirmation de JUSTESSE.
static uint64 SignerDisques(const NkEditMesh &m) {
	// Somme sur les sommets (donc insensible a l ordre de parcours), mais chaque
	// disque est melange DANS SON ORDRE : deux disques qui portent les memes
	// aretes dans un autre ordre ne sont pas le meme cycle, et c est precisement
	// ce qu une insertion au mauvais endroit produirait.
	// L arete est designee par son IDENTITE (v0, v1), jamais par son indice :
	// un indice ne survivrait pas a une renumerotation et le temoin tomberait
	// pour une raison qui n est pas un defaut.
	uint64 acc = 0;
	NkVector<NkEmId> inc;
	for (uint32 v = 0; v < m.VertCount(); ++v) {
		m.VertEdges(v, inc);
		uint64 h = 1469598103934665603ull;
		h = EmpreinteMele(h, (uint64)v);
		for (uint32 k = 0; k < (uint32)inc.Size(); ++k) {
			const NkEmId e = inc[k];
			if (e >= (NkEmId)m.edges.Size())
				continue;
			h = EmpreinteMele(h, (uint64)m.edges[e].v0);
			h = EmpreinteMele(h, (uint64)m.edges[e].v1);
		}
		acc += h;
	}
	return acc;
}

// Ajoute les `n` paires a une copie de `base`, par les deux chemins, et pose la
// ligne. `paires` : 2*n indices bruts.
static void LigneIncr(const char *nom, const NkEditMesh &base, const uint32 *paires, uint32 n) {
	// (1) chemin INCREMENTAL : ce que fait le moteur aujourd hui.
	NkEditMesh mi = base;
	uint32 crees = 0;
	NkEmId dernier = NK_EM_INVALID;
	// Sommets REPRESENTANTS que les ajouts demandes doivent toucher, et EUX SEULS.
	NkVector<uint8> attenduOwner;
	attenduOwner.Resize(base.VertCount());
	for (uint32 i = 0; i < (uint32)attenduOwner.Size(); ++i)
		attenduOwner[i] = 0;
	for (uint32 k = 0; k < n; ++k) {
		const uint32 avant = (uint32)mi.edges.Size();
		dernier = mi.AddWireEdge(paires[2 * k], paires[2 * k + 1]);
		if ((uint32)mi.edges.Size() > avant) {
			crees++;
			const uint32 oa = base.VertOwner(paires[2 * k]), ob = base.VertOwner(paires[2 * k + 1]);
			if (oa < (uint32)attenduOwner.Size())
				attenduOwner[oa] = 1;
			if (ob < (uint32)attenduOwner.Size())
				attenduOwner[ob] = 1;
		}
	}
	// Sommets dont le DISQUE a change, et sommets dont il DEVAIT changer. Les
	// copies coincidentes comptent : elles voient le disque de leur representant,
	// donc elles changent avec lui.
	uint32 disquesChanges = 0, disquesAttendus = 0;
	{
		NkVector<NkEmId> a0, a1;
		for (uint32 v = 0; v < base.VertCount(); ++v) {
			base.VertEdges(v, a0);
			mi.VertEdges(v, a1);
			bool memes = (a0.Size() == a1.Size());
			for (uint32 k = 0; memes && k < (uint32)a0.Size(); ++k)
				memes = (a0[k] == a1[k]);
			if (!memes)
				disquesChanges++;
			const uint32 o = base.VertOwner(v);
			if (o < (uint32)attenduOwner.Size() && attenduOwner[o])
				disquesAttendus++;
		}
	}
	// (2) chemin PAS A PAS : les memes ajouts, reconstruction COMPLETE apres
	// chacun. C est l ancien comportement, et la seule reference qui voie une
	// arete creee entre les mauvais sommets.
	NkEditMesh mp = base;
	for (uint32 k = 0; k < n; ++k) {
		mp.AddWireEdge(paires[2 * k], paires[2 * k + 1]);
		mp.RebuildEdges();
	}
	// (3) IDEMPOTENCE : la reconstruction complete de l etat incremental.
	NkEditMesh mr = mi;
	mr.RebuildEdges();

	const SigAretes si = SignerAretes(mi), sp = SignerAretes(mp), sr = SignerAretes(mr);
	const uint64 di = SignerDisques(mi), dp = SignerDisques(mp), dr = SignerDisques(mr);

	const uint32 idem = ((si.ord == sr.ord) && (si.ens == sr.ens) && (di == dr)) ? 1u : 0u;
	const uint32 plein = ((si.ord == sp.ord) && (si.ens == sp.ens) && (di == dp)) ? 1u : 0u;

	// ⚠ `crees` EST SUR LA LIGNE : un cas ou aucune arete n est creee rendrait
	// idem=1 et plein=1 sans avoir rien exerce. C est la meme faute que le
	// compteur bloque a zero, appliquee a un controle d egalite.
	// ⚠ `pool incr=` / `plein=` DISPARAISSENT ICI, ET IL FAUT DIRE POURQUOI.
	// Ils imprimaient `diskPool.Size()` des deux cotes, pour rendre visible
	// l espace MORT que la mise a jour incrementale laissait derriere elle (48
	// contre 30 sur le cube). C etait une propriete du RESERVOIR CSR, pas de la
	// topologie : elle n a aucun equivalent dans un cycle chaine, ou brancher une
	// arete ne deplace ni ne perd rien.
	// A la place, le nombre de PAS des cycles disque des deux cotes -- et ils
	// doivent etre EGAUX. Ce n est pas un cout, c est une affirmation de
	// justesse : la mise a jour incrementale a produit exactement les memes
	// cycles que la reconstruction complete.
	Put("{0:<34} crees={1}/{2} A={3} fil={4} idem={5} plein={6} disques {7}/{8} pas incr={9} plein={10}", nom, crees, n,
		si.aretes, si.filaires, idem, plein, disquesChanges, disquesAttendus, si.diskTotal, sp.diskTotal);
}

static void IncrBattery() {
	// -- 1. CUBE : sommets DUPLIQUES par face (24 pour 8 positions) ----------
	// Le cas qui exerce le changement de fond : la tranche de disque n est plus
	// recopiee sur chaque copie coincidente, elle est resolue a la lecture. Si
	// cette resolution etait fausse, un ajout vu depuis une copie ne verrait rien.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		// Trois diagonales de faces : aucune n existe apres quadify, donc les
		// trois sont vraiment CREEES.
		const uint32 pr[6] = {0u, 2u, 4u, 6u, 8u, 10u};
		LigneIncr("incr/cube-trois-diagonales", m, pr, 3u);
	}

	// -- 2. GRILLE : des aretes de BORD, que le cube n a pas -----------------
	// ⚠ En Q73, une demi-correction laissait `cube-soude` et `idempotence` VERTS
	// et ne rougissait que sur la grille. Le jeu de donnees doit contenir la
	// forme qui produit le cas, sinon la mesure est verte pour rien.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(4, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const uint32 pr[8] = {0u, 6u, 6u, 12u, 12u, 18u, 18u, 24u};
		LigneIncr("incr/grille-quatre-diagonales", m, pr, 4u);
	}

	// -- 3. LE DISQUE VU DEPUIS UNE COPIE ------------------------------------
	// LE cas du changement : `diskStart` n est plus ecrit que sur le sommet
	// REPRESENTANT. Un cube porte 24 sommets pour 8 positions ; les copies d un
	// meme coin doivent voir EXACTEMENT le meme disque, avant comme apres un
	// ajout. Si la resolution par `canon` etait absente ou fausse, la copie
	// rendrait un disque VIDE -- et un disque vide ressemble a un sommet isole,
	// pas a un defaut.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		// Les copies d une MEME position : on les trouve par la position, pas par
		// une convention d indices que la construction du cube pourrait changer.
		const NkVec3f p0 = m.verts[0].pos;
		NkVector<uint32> copies;
		for (uint32 i = 0; i < m.VertCount(); ++i) {
			const NkVec3f d = m.verts[i].pos - p0;
			if (d.Len() < 1e-5f)
				copies.PushBack(i);
		}
		NkVector<NkEmId> e0, ek;
		const uint32 avant = m.VertEdges(copies.Empty() ? 0u : copies[0], e0);
		m.AddWireEdge(0u, 2u);							  // diagonale : elle touche le sommet 0
		m.VertEdges(copies.Empty() ? 0u : copies[0], e0); // disque de REFERENCE, apres ajout
		const uint32 apres = (uint32)e0.Size();
		uint32 accord = 0;
		for (uint32 c = 0; c < (uint32)copies.Size(); ++c) {
			m.VertEdges(copies[c], ek);
			// MEME contenu, MEME ORDRE : deux copies d une identite ne sont pas
			// deux sommets qui se ressemblent, c est le meme sommet. Comparer les
			// seules TAILLES laisserait passer un disque melange.
			bool memes = ((uint32)ek.Size() == apres);
			for (uint32 k = 0; memes && k < apres; ++k)
				memes = (ek[k] == e0[k]);
			if (memes)
				accord++;
		}
		Put("{0:<34} copies={1} disque {2} -> {3} (doit croitre de 1) accord={4}/{5}", "incr/disque-vu-depuis-copie",
			(uint32)copies.Size(), avant, apres, accord, (uint32)copies.Size());
	}

	// -- 4. ARETE DEJA PRESENTE ----------------------------------------------
	// La recherche « existe-t-elle deja ? » est passee d un balayage de TOUTES
	// les aretes a un parcours du DISQUE. Elle doit rendre le MEME indice, et ne
	// rien creer. Une recherche qui echouerait creerait un DOUBLON : deux aretes
	// entre les memes sommets, que rien d autre ne signale.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.RebuildEdges();
		const uint32 aretesAvant = m.EdgeCount();
		const NkEmId e1 = m.AddWireEdge(0u, 2u);
		const uint32 apresCreation = m.EdgeCount();
		const NkEmId e2 = m.AddWireEdge(0u, 2u); // MEME arete
		const NkEmId e3 = m.AddWireEdge(2u, 0u); // MEME arete, sens INVERSE
		// Une arete de FACE, elle, existait deja avant tout ajout : la recherche
		// doit la trouver aussi, sinon on creerait un filaire par-dessus un bord.
		const NkEmId e4 = m.AddWireEdge(0u, 1u);
		Put("{0:<34} A {1} -> {2} -> {3} | meme={4} inverse={5} bord-existant-retrouve={6}", "incr/deja-presente",
			aretesAvant, apresCreation, m.EdgeCount(), (e2 == e1) ? 1u : 0u, (e3 == e1) ? 1u : 0u,
			(e4 != NK_EM_INVALID && e4 != e1) ? 1u : 0u);
	}
}

// ═══════════════════════════════════════════════════════════════════════════
// BAC A SABLE — UNE OPERATION EN PLACE SUR DES CYCLES CHAINES
// ═══════════════════════════════════════════════════════════════════════════
// POURQUOI CE PROTOTYPE EXISTE, ET POURQUOI IL NE TOUCHE PAS A NkEditMesh
// La mesure de portee a montre qu une extrusion de 3 faces touche 32 aretes sur
// 33 024 et coute pourtant le maillage entier : toute operation d edition fait
// ToPolygons -> muter -> BuildFromPolygons. La sortie proposee est de faire muter
// les operations EN PLACE, ce qui exige de remplacer les reservoirs CSR
// (`radialPool` / `diskPool`, tranches CONTIGUES) par des cycles CHAINES —
// c est ce que fait Blender, et pour cette raison-la.
//
// ⚠ ON CONNAIT LE CHEMIN, ON NE CONNAIT PAS LE GAIN. Reecrire la moitie de
// NkEditMesh sur une conviction, c est engager des semaines contre un nombre
// qu on n a pas. Ce prototype produit ce nombre, dans un bac a sable, sans
// toucher une ligne du moteur : si le rapport n est pas la, rien n a ete casse.
//
// ET IL MESURE LES DEUX COTES. Un gain BRUT ne decide rien : les cycles chaines
// perdent la localite de cache que les tranches contigues donnent gratuitement —
// exactement ce que le melangeur de hachage a coute en Q73 (10 a 17 % sur les
// chemins deja sains). Le banc mesure donc AUSSI le parcours, sur ce qui va bien
// aujourd hui. C est le gain NET qui decide.
//
// CE QUI EST FIDELE, ET CE QUI NE L EST PAS — dit avant les chiffres :
//   FIDELE   : la structure (boucle BMesh, cycle disque DOUBLEMENT chaine,
//              cycle radial DOUBLEMENT chaine), le rewiring reel de l extrusion
//              (les boucles de la face changent d arete, les faces laterales
//              naissent), et le fait que rien en dehors du voisinage n est lu.
//   PAS FIDELE : pas d attributs par coin (uv, tangente, couleur), pas de
//              materiau, pas de selection, pas d annuler/refaire. Ces choses
//              coutent du temps LINEAIRE dans le chemin actuel (ToPolygons les
//              recopie toutes) et un temps CONSTANT dans le chemin en place —
//              donc les omettre DESAVANTAGE le prototype sur le papier et
//              l avantage en pratique. Le rapport mesure ici est donc une borne
//              BASSE du gain, et je le dis avant de donner le chiffre.
static const uint32 PROTO_INV = 0xFFFFFFFFu;

// Petite table plate uint64 -> uint32, locale au banc : la conversion vers le
// prototype ne doit pas etre plombee par la table chainee, sinon on mesurerait
// le conteneur au lieu de la structure.
struct ProtoMap {
		NkVector<uint64> cle;
		NkVector<uint32> val;
		NkVector<uint8> pris;
		uint32 masque = 0;

		explicit ProtoMap(uint32 hint) {
			uint32 cap = 16u;
			while (cap < (hint + 1u) * 2u)
				cap <<= 1;
			masque = cap - 1u;
			cle.Resize(cap);
			val.Resize(cap);
			pris.Resize(cap);
			for (uint32 i = 0; i < cap; ++i) {
				cle[i] = 0;
				val[i] = 0;
				pris[i] = 0;
			}
		}

		static uint64 Melange(uint64 x) {
			x += 0x9E3779B97F4A7C15ull;
			x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
			x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
			return x ^ (x >> 31);
		}

		uint32 Trouver(uint64 k) const {
			uint32 i = (uint32)(Melange(k) & (uint64)masque);
			while (pris[i]) {
				if (cle[i] == k)
					return val[i];
				i = (i + 1u) & masque;
			}
			return PROTO_INV;
		}

		void Poser(uint64 k, uint32 v) {
			uint32 i = (uint32)(Melange(k) & (uint64)masque);
			while (pris[i]) {
				if (cle[i] == k)
					return;
				i = (i + 1u) & masque;
			}
			cle[i] = k;
			val[i] = v;
			pris[i] = 1;
		}
};

// ── LA STRUCTURE, CALQUEE SUR BMesh ─────────────────────────────────────────
// La difference tient en une phrase : le cycle disque d un sommet et le cycle
// radial d une arete sont des LISTES CHAINEES CIRCULAIRES portees par les
// entites elles-memes, au lieu de tranches contigues dans un reservoir global.
// C est ce qui rend l insertion locale : brancher une arete de plus sur un
// sommet ne deplace rien, la ou une tranche CSR doit etre relogee en entier.
struct ProtoMesh {
		// sommets
		NkVector<NkVec3f> vpos;
		NkVector<uint32> vedge; // une arete incidente, tete du cycle disque
		// aretes
		NkVector<uint32> ev0, ev1;
		NkVector<uint32> edn0, edp0, edn1, edp1; // cycle DISQUE, par extremite
		NkVector<uint32> eloop;					 // une boucle, tete du cycle radial
		// boucles (le BMLoop de Blender : un coin de face)
		NkVector<uint32> lv, le, lf, lnext, lrnext, lrprev;
		// faces
		NkVector<uint32> floop, flen;

		uint32 NbV() const {
			return (uint32)vpos.Size();
		}

		uint32 NbE() const {
			return (uint32)ev0.Size();
		}

		uint32 NbF() const {
			return (uint32)floop.Size();
		}

		uint32 AjouterSommet(const NkVec3f &p) {
			vpos.PushBack(p);
			vedge.PushBack(PROTO_INV);
			return (uint32)vpos.Size() - 1u;
		}

		// ⚠ REFERENCES INTERDITES ICI. Un `uint32 &DNext(...)` serait plus court,
		// mais chaque PushBack peut RELOGER le tableau : la reference designerait
		// alors une adresse liberee. Ce piege est exactement celui deja paye dans
		// DiskAppend cote moteur (lire diskPool pendant qu on le remplit).
		uint32 LireDNext(uint32 e, uint32 v) const {
			return (ev0[e] == v) ? edn0[e] : edn1[e];
		}

		uint32 LireDPrev(uint32 e, uint32 v) const {
			return (ev0[e] == v) ? edp0[e] : edp1[e];
		}

		void EcrireDNext(uint32 e, uint32 v, uint32 x) {
			if (ev0[e] == v)
				edn0[e] = x;
			else
				edn1[e] = x;
		}

		void EcrireDPrev(uint32 e, uint32 v, uint32 x) {
			if (ev0[e] == v)
				edp0[e] = x;
			else
				edp1[e] = x;
		}

		// Branche `e` sur le cycle disque de `v`. AUCUN deplacement, aucune copie :
		// c est toute la these du chantier, en cinq lignes.
		void DisqueBrancher(uint32 v, uint32 e) {
			if (vedge[v] == PROTO_INV) {
				vedge[v] = e;
				EcrireDNext(e, v, e);
				EcrireDPrev(e, v, e);
				return;
			}
			const uint32 a = vedge[v];
			const uint32 b = LireDNext(a, v);
			EcrireDNext(e, v, b);
			EcrireDPrev(e, v, a);
			EcrireDNext(a, v, e);
			EcrireDPrev(b, v, e);
		}

		uint32 AjouterArete(uint32 a, uint32 b) {
			const uint32 e = (uint32)ev0.Size();
			ev0.PushBack(a);
			ev1.PushBack(b);
			edn0.PushBack(PROTO_INV);
			edp0.PushBack(PROTO_INV);
			edn1.PushBack(PROTO_INV);
			edp1.PushBack(PROTO_INV);
			eloop.PushBack(PROTO_INV);
			DisqueBrancher(a, e);
			DisqueBrancher(b, e);
			return e;
		}

		void RadialBrancher(uint32 e, uint32 l) {
			if (eloop[e] == PROTO_INV) {
				eloop[e] = l;
				lrnext[l] = l;
				lrprev[l] = l;
				return;
			}
			const uint32 a = eloop[e], b = lrnext[a];
			lrnext[l] = b;
			lrprev[l] = a;
			lrnext[a] = l;
			lrprev[b] = l;
		}

		// O(1) — c est pour cela que le cycle radial est DOUBLEMENT chaine. Avec un
		// simple chainage il faudrait retrouver le predecesseur, donc parcourir.
		void RadialDebrancher(uint32 e, uint32 l) {
			const uint32 n = lrnext[l], p = lrprev[l];
			if (n == l) {
				eloop[e] = PROTO_INV;
			} else {
				lrnext[p] = n;
				lrprev[n] = p;
				if (eloop[e] == l)
					eloop[e] = n;
			}
			lrnext[l] = PROTO_INV;
			lrprev[l] = PROTO_INV;
		}

		uint32 AjouterBoucle(uint32 v, uint32 e, uint32 f) {
			const uint32 l = (uint32)lv.Size();
			lv.PushBack(v);
			le.PushBack(e);
			lf.PushBack(f);
			lnext.PushBack(PROTO_INV);
			lrnext.PushBack(PROTO_INV);
			lrprev.PushBack(PROTO_INV);
			return l;
		}
};

// ── CONVERSION DEPUIS NkEditMesh ────────────────────────────────────────────
// Mesuree A PART : si la structure chainee devait etre reconstruite a chaque
// operation, elle ne servirait a rien. Le chiffre est donne pour qu on sache ce
// que couterait la bascule, pas pour etre ajoute au cout d une operation.
// ⚠ `mapFace` N EST PAS UN CONFORT. Les indices de face du prototype sont des
// RANGS parmi les faces VIVANTES ; ceux de NkEditMesh comptent aussi les mortes
// (quadify en laisse derriere lui). Extruder « la face 12 » des deux cotes
// extruderait donc deux faces DIFFERENTES -- et les deux mesures seraient
// valides, sur deux operations qui n ont rien a voir.
static void ProtoDepuis(const NkEditMesh &m, ProtoMesh &P, NkVector<uint32> *mapFace = nullptr) {
	P = ProtoMesh{};
	if (mapFace) {
		mapFace->Resize((uint32)m.faces.Size());
		for (uint32 i = 0; i < (uint32)mapFace->Size(); ++i)
			(*mapFace)[i] = PROTO_INV;
	}
	for (uint32 i = 0; i < m.VertCount(); ++i)
		P.AjouterSommet(m.verts[i].pos);
	ProtoMap carte((uint32)m.hedges.Size());
	NkVector<NkEmId> boucle;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
		if (!m.faces[f].alive)
			continue;
		m.GetFaceVerts((NkEmId)f, boucle);
		const uint32 n = (uint32)boucle.Size();
		if (n < 3)
			continue;
		const uint32 fi = (uint32)P.floop.Size();
		if (mapFace)
			(*mapFace)[f] = fi;
		P.floop.PushBack(PROTO_INV);
		P.flen.PushBack(n);
		uint32 premier = PROTO_INV, prec = PROTO_INV;
		for (uint32 k = 0; k < n; ++k) {
			const uint32 a = boucle[k], b = boucle[(k + 1u) % n];
			const uint64 lo = a < b ? a : b, hi = a < b ? b : a;
			const uint64 cle = (lo << 32) | hi;
			uint32 e = carte.Trouver(cle);
			if (e == PROTO_INV) {
				e = P.AjouterArete(a, b);
				carte.Poser(cle, e);
			}
			const uint32 l = P.AjouterBoucle(a, e, fi);
			P.RadialBrancher(e, l);
			if (premier == PROTO_INV)
				premier = l;
			else
				P.lnext[prec] = l;
			prec = l;
		}
		P.lnext[prec] = premier;
		P.floop[fi] = premier;
	}
}

// ── L OPERATION EN PLACE : EXTRUSION D UNE FACE ─────────────────────────────
// La face garde son identite et ses boucles ; ce sont ses boucles qui changent
// de SOMMET et d ARETE. Autour, une bande de faces laterales nait. Rien d autre
// n est lu ni ecrit : ni les 16 000 autres faces, ni les 33 000 autres aretes.
// C est exactement l ensemble que le banc de portee avait mesure a 32 aretes.
static void ProtoExtruderFace(ProtoMesh &P, uint32 f, float32 offset) {
	const uint32 n = P.flen[f];
	if (n < 3)
		return;
	// Boucles, sommets et aretes du contour, dans l ordre du cycle de face.
	NkVector<uint32> L, V, E;
	uint32 l = P.floop[f];
	for (uint32 k = 0; k < n; ++k) {
		L.PushBack(l);
		V.PushBack(P.lv[l]);
		E.PushBack(P.le[l]);
		l = P.lnext[l];
	}
	// Normale : MEME convention que le moteur (cf. NkEmFaceCross) — (p2-p0)x(p1-p0).
	// La prendre a l envers ferait extruder vers l interieur, et le compte de
	// faces serait juste quand meme.
	const NkVec3f p0 = P.vpos[V[0]], p1 = P.vpos[V[1]], p2 = P.vpos[V[2]];
	NkVec3f nr = (p2 - p0).Cross(p1 - p0);
	const float32 ln = nr.Len();
	nr = (ln > 1e-8f) ? nr * (1.f / ln) : NkVec3f{0.f, 1.f, 0.f};
	const NkVec3f d = nr * offset;

	NkVector<uint32> W, T, S;
	for (uint32 k = 0; k < n; ++k)
		W.PushBack(P.AjouterSommet(P.vpos[V[k]] + d));
	for (uint32 k = 0; k < n; ++k)
		T.PushBack(P.AjouterArete(W[k], W[(k + 1u) % n]));
	for (uint32 k = 0; k < n; ++k)
		S.PushBack(P.AjouterArete(V[k], W[k]));

	// La face monte : ses boucles quittent le cycle radial des anciennes aretes
	// et rejoignent celui des nouvelles. UN debranchement et UN branchement par
	// coin, tous deux en O(1) grace au double chainage.
	for (uint32 k = 0; k < n; ++k) {
		P.RadialDebrancher(E[k], L[k]);
		P.lv[L[k]] = W[k];
		P.le[L[k]] = T[k];
		P.RadialBrancher(T[k], L[k]);
	}
	// La bande laterale : un quad par arete du contour.
	for (uint32 k = 0; k < n; ++k) {
		const uint32 k1 = (k + 1u) % n;
		const uint32 g = (uint32)P.floop.Size();
		P.floop.PushBack(PROTO_INV);
		P.flen.PushBack(4u);
		const uint32 m0 = P.AjouterBoucle(V[k], E[k], g);
		const uint32 m1 = P.AjouterBoucle(V[k1], S[k1], g);
		const uint32 m2 = P.AjouterBoucle(W[k1], T[k], g);
		const uint32 m3 = P.AjouterBoucle(W[k], S[k], g);
		P.lnext[m0] = m1;
		P.lnext[m1] = m2;
		P.lnext[m2] = m3;
		P.lnext[m3] = m0;
		P.floop[g] = m0;
		P.RadialBrancher(E[k], m0);
		P.RadialBrancher(S[k1], m1);
		P.RadialBrancher(T[k], m2);
		P.RadialBrancher(S[k], m3);
	}
}

// ── VERIFICATION DE LA STRUCTURE ────────────────────────────────────────────
// ⚠ SANS ELLE, LE PROTOTYPE LE PLUS RAPIDE EST CELUI QUI NE FAIT RIEN. Une
// mesure de temps sur une operation qui laisse la structure incoherente est le
// cas parfait du jeu de donnees incapable de produire le cas : tout est vert et
// tout est faux. On verifie donc que CHAQUE cycle est ferme et de la bonne
// longueur, en le PARCOURANT et en comparant a un comptage independant.
struct ProtoVerdict {
		uint32 disquesOk = 0, disquesTotal = 0;
		uint32 radialsOk = 0, radialsTotal = 0;
		uint32 facesOk = 0, facesTotal = 0;
};

static ProtoVerdict ProtoVerifier(const ProtoMesh &P) {
	ProtoVerdict r;
	// Comptage INDEPENDANT : combien d aretes citent chaque sommet, combien de
	// boucles citent chaque arete. C est la reference, et elle ne passe par aucun
	// chainage — sinon on verifierait le chainage avec lui-meme.
	NkVector<uint32> degV, degE;
	degV.Resize(P.NbV());
	degE.Resize(P.NbE());
	for (uint32 i = 0; i < P.NbV(); ++i)
		degV[i] = 0;
	for (uint32 i = 0; i < P.NbE(); ++i)
		degE[i] = 0;
	for (uint32 e = 0; e < P.NbE(); ++e) {
		degV[P.ev0[e]]++;
		degV[P.ev1[e]]++;
	}
	for (uint32 l = 0; l < (uint32)P.lv.Size(); ++l)
		degE[P.le[l]]++;

	for (uint32 v = 0; v < P.NbV(); ++v) {
		r.disquesTotal++;
		uint32 n = 0;
		if (P.vedge[v] != PROTO_INV) {
			uint32 e = P.vedge[v];
			for (;;) {
				++n;
				if (n > P.NbE() + 4u)
					break; // cycle non ferme : on refuse au lieu de boucler
				e = P.LireDNext(e, v);
				if (e == P.vedge[v])
					break;
			}
		}
		if (n == degV[v])
			r.disquesOk++;
	}
	for (uint32 e = 0; e < P.NbE(); ++e) {
		r.radialsTotal++;
		uint32 n = 0;
		if (P.eloop[e] != PROTO_INV) {
			uint32 l = P.eloop[e];
			for (;;) {
				++n;
				if (n > (uint32)P.lv.Size() + 4u)
					break;
				l = P.lrnext[l];
				if (l == P.eloop[e])
					break;
			}
		}
		if (n == degE[e])
			r.radialsOk++;
	}
	// Cycle de face : ferme, de longueur `flen`, et chaque boucle porte bien SA
	// face. Une boucle restee accrochee a son ancienne face passerait les deux
	// controles precedents sans encombre.
	for (uint32 f = 0; f < P.NbF(); ++f) {
		r.facesTotal++;
		uint32 n = 0;
		bool ok = true;
		uint32 l = P.floop[f];
		if (l == PROTO_INV)
			ok = false;
		while (ok) {
			if (P.lf[l] != f)
				ok = false;
			++n;
			if (n > P.flen[f] + 2u)
				break;
			l = P.lnext[l];
			if (l == P.floop[f])
				break;
		}
		if (ok && n == P.flen[f])
			r.facesOk++;
	}
	return r;
}

// ── LE BANC ─────────────────────────────────────────────────────────────────
static void ProtoBattery() {
	printf("\n");
	printf("===========================================================================\n");
	printf("=== PROTOTYPE : UNE EXTRUSION EN PLACE SUR CYCLES CHAINES               ===\n");
	printf("===========================================================================\n");
	printf("  bac a sable, NkEditMesh n est PAS modifie. Sans attributs par coin ni\n");
	printf("  materiau : le chemin actuel les recopie tous (cout LINEAIRE), le chemin\n");
	printf("  en place non -- les omettre DESAVANTAGE le prototype. Borne BASSE.\n\n");

	// -- 1. JUSTESSE D ABORD ------------------------------------------------
	// Le prototype produit-il la meme chose que le moteur ? Compte de sommets,
	// de faces, d aretes -- et les trois cycles verifies un par un. Un prototype
	// qui ne ferait rien serait imbattable en temps.
	printf("  [justesse] le prototype produit-il la MEME chose que le moteur ?\n");
	{
		NkVector<NkVertex3D> gv;
		NkVector<uint32> gi;
		MakeGrid(16u, gv, gi);
		NkEditMesh m;
		m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
		m.RebuildEdges();
		NkVector<uint32> sel;
		const uint32 nsel = SelectionnerFacesIsolees(m, 3u, &sel);

		ProtoMesh P;
		NkVector<uint32> mapF;
		ProtoDepuis(m, P, &mapF);
		const ProtoVerdict avant = ProtoVerifier(P);
		const uint32 v0 = P.NbV(), e0 = P.NbE(), f0 = P.NbF();
		uint32 traduites = 0;
		for (uint32 k = 0; k < (uint32)sel.Size(); ++k)
			if (mapF[sel[k]] != PROTO_INV) {
				ProtoExtruderFace(P, mapF[sel[k]], 0.05f);
				traduites++;
			}
		const ProtoVerdict apres = ProtoVerifier(P);

		NkEditMesh r = m;
		NkExtrudeParams ep;
		ep.offset = 0.05f;
		r.ExtrudeSelectedFaces(ep);
		r.RebuildEdges();
		uint32 rf = 0;
		for (uint32 f = 0; f < (uint32)r.faces.Size(); ++f)
			if (r.faces[f].alive)
				rf++;

		printf("    selection : %u demandees, %u obtenues, %u extrudees par le prototype (les trois egales)\n", 3u,
			   nsel, traduites);
		printf("    moteur    : V=%u  F=%u  E=%u\n", r.VertCount(), rf, r.EdgeCount());
		printf("    prototype : V=%u  F=%u  E=%u   (depart V=%u F=%u E=%u)\n", P.NbV(), P.NbF(), P.NbE(), v0, f0, e0);
		printf("    MEMES COMPTES = %u\n",
			   (P.NbV() == r.VertCount() && P.NbF() == rf && P.NbE() == r.EdgeCount()) ? 1u : 0u);
		printf("    cycles avant : disques %u/%u  radiaux %u/%u  faces %u/%u\n", avant.disquesOk, avant.disquesTotal,
			   avant.radialsOk, avant.radialsTotal, avant.facesOk, avant.facesTotal);
		printf("    cycles apres : disques %u/%u  radiaux %u/%u  faces %u/%u  (tout doit etre plein)\n",
			   apres.disquesOk, apres.disquesTotal, apres.radialsOk, apres.radialsTotal, apres.facesOk,
			   apres.facesTotal);
	}

	// -- 2. LE GAIN, APPARIE ------------------------------------------------
	// Les deux chemins mesures dans la MEME boucle, en alternance, sur le MEME
	// maillage : c est ce qui a fait la difference entre x4,6 (non apparie) et
	// x2,1 (apparie) sur la table plate.
	// ⚠ LA PREMIERE VERSION DE CETTE MESURE DONNAIT x3 A x5, ET C ETAIT FAUX --
	// pas trop haut : TROP BAS. Extruder 3 faces en place rendait 11 ms sur
	// 65 536 faces, la ou le travail est de 12 sommets et 24 aretes. Ce n est pas
	// l extrusion qui coutait, c est le PREMIER PushBack : quinze tableaux de
	// 500 000 entrees qui doublent de capacite. Exactement ce qui vient d etre
	// attribue sur AddWireEdge -- et j allais le laisser passer une seconde fois,
	// dans l autre sens.
	//
	// On separe donc les deux, par la meme resolution a deux points :
	//     place(k) = R + k.c      avec k = 3 puis k = 30 faces extrudees
	// R  = le relogement, paye UNE fois apres un chargement, jamais ensuite ;
	// c  = le cout REEL d extruder une face, et c est le seul nombre qui decide.
	// Le chemin moteur, lui, n a pas de version chaude : il Clear() et reconstruit
	// a chaque appel, donc il repaie tout a chaque fois. C est precisement la
	// difference qu on cherche a chiffrer.
	// Valeurs de la DERNIERE taille mesuree (65 536 faces), retenues pour le
	// verdict : c est la taille ou la question se pose, pas le cube.
	double vMoteur = 0.0, vParFace = 0.0, vR = 0.0, vCsr = 0.0, vCha = 0.0;
	printf("\n  [gain] extrusion en place -- le relogement SEPARE du travail reel\n");
	printf("    %8s %13s %11s %11s %13s %12s %12s\n", "faces", "moteur(ms)", "place k=3", "place k=grand", "fixe R(ms)",
		   "par face", "conversion");
	{
		for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
			NkVector<NkVertex3D> gv;
			NkVector<uint32> gi;
			MakeGrid(nn, gv, gi);
			NkEditMesh m;
			m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
			m.RebuildEdges();
			ProtoMesh base;
			NkVector<uint32> mapF;
			ProtoDepuis(m, base, &mapF);

			// Deux selections, 3 et 30 faces. ⚠ Les comptes obtenus sont IMPRIMES :
			// si la grille ne pouvait pas fournir 30 faces isolees, la resolution a
			// deux points porterait sur deux k qu on croit connaitre.
			// ⚠ LE GRAND k EST DIMENSIONNE, PAS CHOISI. Avec k=30, la difference
			// entre les deux mesures valait 0,004 ms sur un total de 8 ms a
			// 65 536 faces : SOUS LE BRUIT. La resolution a deux points rendait
			// alors 0,000137 ms par face et un rapport de 71 000 -- un chiffre
			// spectaculaire et vide. Le terme marginal doit peser assez lourd
			// devant le terme fixe pour se lire : on prend donc k proportionnel
			// au maillage.
			NkEditMesh m3 = m, mB = m;
			NkVector<uint32> sel3, selB;
			uint32 kBig = (nn * nn) / 16u;
			if (kBig < 30u)
				kBig = 30u;
			if (kBig > 400u)
				kBig = 400u;
			const uint32 n3 = SelectionnerFacesIsolees(m3, 3u, &sel3);
			const uint32 n30 = SelectionnerFacesIsolees(mB, kBig, &selB);
			NkVector<uint32> &sel30 = selB;
			NkVector<uint32> selP3, selP30;
			for (uint32 k = 0; k < (uint32)sel3.Size(); ++k)
				if (mapF[sel3[k]] != PROTO_INV)
					selP3.PushBack(mapF[sel3[k]]);
			for (uint32 k = 0; k < (uint32)sel30.Size(); ++k)
				if (mapF[sel30[k]] != PROTO_INV)
					selP30.PushBack(mapF[sel30[k]]);

			double mMoteur = 1e30, mP3 = 1e30, mP30 = 1e30, mConv = 1e30;
			const uint32 passes = (nn >= 128u) ? 5u : 9u;
			for (uint32 r = 0; r < passes; ++r) {
				{
					NkEditMesh d = m3;
					NkExtrudeParams ep;
					ep.offset = 0.05f;
					NkChrono c;
					d.ExtrudeSelectedFaces(ep);
					const double ms = c.Elapsed().ToMilliseconds();
					if (ms < mMoteur)
						mMoteur = ms;
				}
				{
					ProtoMesh P = base; // COPIE hors chronometre, comme cote moteur
					NkChrono c;
					for (uint32 k = 0; k < (uint32)selP3.Size(); ++k)
						ProtoExtruderFace(P, selP3[k], 0.05f);
					const double ms = c.Elapsed().ToMilliseconds();
					if (ms < mP3)
						mP3 = ms;
				}
				{
					ProtoMesh P = base;
					NkChrono c;
					for (uint32 k = 0; k < (uint32)selP30.Size(); ++k)
						ProtoExtruderFace(P, selP30[k], 0.05f);
					const double ms = c.Elapsed().ToMilliseconds();
					if (ms < mP30)
						mP30 = ms;
				}
				{
					ProtoMesh P;
					NkChrono c;
					ProtoDepuis(m, P);
					const double ms = c.Elapsed().ToMilliseconds();
					if (ms < mConv)
						mConv = ms;
				}
			}
			const double kk3 = (double)selP3.Size(), kk30 = (double)selP30.Size();
			const double parFace = (kk30 > kk3) ? ((mP30 - mP3) / (kk30 - kk3)) : 0.0;
			const double R = mP3 - kk3 * parFace;
			// ⚠ LISIBLE OU PAS : le terme marginal doit representer au moins 5 %
			// du total mesure, sinon il est du bruit et on le DIT. Un rapport
			// calcule sur un denominateur invisible est le meilleur moyen de sortir
			// un x71000 et d y croire.
			const bool lisible = (mP30 > mP3) && ((mP30 - mP3) > 0.05 * mP3);
			if (lisible)
				printf("    %8u %13.4f %11.4f %11.4f %13.4f %12.6f %12.2f   (sel %u/%u)\n", nn * nn, mMoteur, mP3, mP30,
					   R, parFace, mConv, n3, n30);
			else
				printf("    %8u %13.4f %11.4f %11.4f %13.4f   SOUS LE BRUIT %12.2f   (sel %u/%u)\n", nn * nn, mMoteur,
					   mP3, mP30, R, mConv, n3, n30);
			vMoteur = mMoteur;
			vParFace = lisible ? parFace : 0.0;
			vR = R;
		}
		printf("    -> `par face` est le cout REEL d une extrusion en place ; `fixe R` est\n");
		printf("       paye une fois apres un chargement, le chemin moteur le repaie a CHAQUE appel.\n");
	}

	// -- 3. CE QUE LES CYCLES CHAINES COUTENT SUR CE QUI VA BIEN ------------
	// ⚠ LE GAIN NET EST CE QUI DECIDE. Un chainage perd la localite que la
	// tranche contigue donne gratuitement : parcourir un disque, c est suivre des
	// pointeurs au hasard dans la memoire au lieu de lire quatre entiers cote a
	// cote. On mesure donc LE MEME parcours des deux cotes, et on verifie qu ils
	// comptent la MEME chose -- sinon le plus rapide serait celui qui en fait le
	// moins.
	printf("\n  [contre-mesure] parcours de TOUS les cycles : tranche CSR contre chainage\n");
	printf("    %8s %16s %16s %10s %12s\n", "faces", "moteur (ms)", "proto (ms)", "rapport", "meme total");
	{
		for (uint32 nn = 32u; nn <= 256u; nn *= 2u) {
			NkVector<NkVertex3D> gv;
			NkVector<uint32> gi;
			MakeGrid(nn, gv, gi);
			NkEditMesh m;
			m.BuildFromIndexed(gv.Data(), (uint32)gv.Size(), gi.Data(), (uint32)gi.Size(), true);
			m.RebuildEdges();
			ProtoMesh P;
			ProtoDepuis(m, P);

			double mCsr = 1e30, mCha = 1e30;
			uint64 sCsr = 0, sCha = 0;
			for (uint32 r = 0; r < 5u; ++r) {
				{
					// ⚠ PAR L API PUBLIQUE, ET NON EN LISANT LES RESERVOIRS.
					// Ce bloc lisait `diskPool` et `radialPool` directement. C etait
					// le plus rapide possible -- et c etait INCOMPARABLE avec ce qui
					// suivra la bascule, ou ces reservoirs n existeront plus. Une
					// mesure qui ne peut exister que d un cote ne mesure pas un
					// changement, elle le rend indiscutable par construction.
					// `VertEdges` / `EdgeHedges` existent des deux cotes et sont ce
					// que le vrai code appelle. Le tampon est REUTILISE (Clear garde
					// la capacite) : sinon on mesurerait l allocateur.
					uint64 acc = 0;
					NkVector<NkEmId> tampon;
					NkChrono c;
					for (uint32 v = 0; v < m.VertCount(); ++v) {
						if (m.VertOwner(v) != v)
							continue; // une copie voit le disque de son representant
						m.VertEdges(v, tampon);
						for (uint32 k = 0; k < (uint32)tampon.Size(); ++k)
							acc += (uint64)tampon[k];
					}
					for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e) {
						if (!m.edges[e].alive)
							continue;
						m.EdgeHedges((NkEmId)e, tampon);
						for (uint32 k = 0; k < (uint32)tampon.Size(); ++k)
							acc += (uint64)tampon[k];
					}
					const double ms = c.Elapsed().ToMilliseconds();
					if (ms < mCsr)
						mCsr = ms;
					sCsr = acc;
				}
				{
					uint64 acc = 0;
					NkChrono c;
					for (uint32 v = 0; v < P.NbV(); ++v) {
						uint32 e = P.vedge[v];
						if (e == PROTO_INV)
							continue;
						for (;;) {
							acc += (uint64)e;
							e = P.LireDNext(e, v);
							if (e == P.vedge[v])
								break;
						}
					}
					for (uint32 e = 0; e < P.NbE(); ++e) {
						uint32 l = P.eloop[e];
						if (l == PROTO_INV)
							continue;
						for (;;) {
							acc += (uint64)l;
							l = P.lrnext[l];
							if (l == P.eloop[e])
								break;
						}
					}
					const double ms = c.Elapsed().ToMilliseconds();
					if (ms < mCha)
						mCha = ms;
					sCha = acc;
				}
			}
			// ⚠ Les deux sommes ne peuvent PAS etre egales : elles somment des
			// indices d entites differentes (aretes/demi-aretes contre
			// aretes/boucles). Ce qu on compare, c est le NOMBRE de pas parcourus,
			// qui doit etre identique -- sinon un des deux parcourrait moins.
			(void)sCsr;
			(void)sCha;
			uint32 pasCsr = 0, pasCha = 0;
			{
				NkVector<NkEmId> t;
				for (uint32 v = 0; v < m.VertCount(); ++v)
					if (m.VertOwner(v) == v)
						pasCsr += m.VertEdges(v, t);
			}
			for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e)
				if (m.edges[e].alive)
					pasCsr += m.edges[e].radialCount;
			for (uint32 v = 0; v < P.NbV(); ++v) {
				uint32 e = P.vedge[v];
				if (e == PROTO_INV)
					continue;
				for (;;) {
					pasCha++;
					e = P.LireDNext(e, v);
					if (e == P.vedge[v])
						break;
				}
			}
			for (uint32 e = 0; e < P.NbE(); ++e) {
				uint32 l = P.eloop[e];
				if (l == PROTO_INV)
					continue;
				for (;;) {
					pasCha++;
					l = P.lrnext[l];
					if (l == P.eloop[e])
						break;
				}
			}
			printf("    %8u %16.4f %16.4f %9.2fx %5u/%5u %s\n", nn * nn, mCsr, mCha, (mCsr > 0.0) ? (mCha / mCsr) : 0.0,
				   pasCsr, pasCha, (pasCsr == pasCha) ? "" : " <-- DIFFERENT");
			vCsr = mCsr;
			vCha = mCha;
		}
	}
	// ── LE VERDICT, CALCULE ICI ET NON DANS UN RAPPORT ──────────────────────
	// ⚠ LE GAIN BRUT NE DECIDE PAS. Le chainage fait GAGNER a chaque edition et
	// PERDRE a chaque parcours. Le seul enonce qui tranche est donc : combien de
	// parcours COMPLETS de tous les cycles faudrait-il par edition pour que la
	// structure chainee soit perdante ? Si le nombre est grand, la reponse est
	// evidente ; s il est de 2 ou 3, la reecriture ne vaut pas le risque.
	// Ecrit en code pour qu il se recalcule tout seul le jour ou la machine, le
	// compilateur ou le maillage changent — une conclusion recopiee a la main ne
	// se perime pas bruyamment.
	printf("\n  [verdict] sur 65 536 faces\n");
	{
		const double gainParEdition = vMoteur - 3.0 * vParFace; // 3 faces extrudees
		const double surcoutParParcours = vCha - vCsr;
		if (vParFace > 0.0)
			printf("    une edition de 3 faces : moteur %.3f ms  ->  en place %.5f ms   (x%.0f, regime etabli)\n",
				   vMoteur, 3.0 * vParFace, vMoteur / (3.0 * vParFace));
		else
			printf("    une edition de 3 faces : moteur %.3f ms  ->  en place SOUS LE BRUIT (le cout marginal ne se "
				   "mesure pas a cette taille)\n",
				   vMoteur);
		printf("    la TOUTE PREMIERE apres chargement, relogement compris : %.3f ms   (x%.1f)\n", vR + 3.0 * vParFace,
			   (vR + 3.0 * vParFace > 0.0) ? (vMoteur / (vR + 3.0 * vParFace)) : 0.0);
		printf("    un parcours COMPLET de tous les cycles : CSR %.3f ms -> chaine %.3f ms  (surcout %.3f ms)\n", vCsr,
			   vCha, surcoutParParcours);
		printf("    -> il faudrait %.0f parcours complets PAR EDITION pour que le chainage soit perdant\n",
			   (surcoutParParcours > 0.0) ? (gainParEdition / surcoutParParcours) : 0.0);
		printf("    (et la conversion depuis la structure actuelle coute plus qu une operation :\n");
		printf("     on ne peut pas convertir a la volee, il faut ADOPTER la structure)\n");
	}
	printf("\n");
}

// ── LES DEUX CHEMINS D EXTRUSION DOIVENT DONNER LE MEME MAILLAGE ────────────
// POURQUOI CETTE FAMILLE EXISTE
// `ExtrudeSelectedFacesInPlace` est ecrite, juste, et PAS BRANCHEE : elle est
// aujourd hui plus lente qu elle ne le sera, et la brancher ralentirait
// l editeur (cf. le commentaire dans NkEditMesh.cpp). Un chemin que rien
// n exerce pourrit en silence : les 284 lignes passent toutes par l ancien
// chemin, donc AUCUNE ne dirait qu il vient de se casser.
// ⚠ C est exactement le cas ou une reference verte ne prouve rien du code qui
// nous interesse. Cette famille appelle les DEUX chemins sur les MEMES entrees
// et exige le MEME maillage.
//
// CE QUI EST COMPARE, ET POURQUOI PAS PLUS
//   V, F, E, bord, non-manifold, triangles : la topologie, recalculee par le
//   harnais depuis la liste de faces et les POSITIONS (soudure positionnelle).
//   tailles BRUTES des tableaux `verts` et `faces` : parce que `mat/` les
//   imprime telles quelles, et qu une operation en place qui laisserait des
//   faces mortes derriere elle donnerait un compte different sans qu aucune
//   topologie n ait bouge.
//   slots de materiau et faces lissees : l heritage `FaceAttrib`.
//
// ⚠ L AIRE ET LE CENTRE SONT COMPARES A UNE TOLERANCE, ET C EST OBLIGATOIRE.
// Les deux chemins produisent les memes faces mais PAS DANS LE MEME ORDRE : le
// tour par la soupe reordonne (non selectionnees, puis capuchons, puis parois),
// la version en place garde les faces a leur place et ajoute a la fin.
// L addition flottante n etant pas associative, deux sommes des memes termes
// dans deux ordres differents ne donnent pas les memes derniers bits. Exiger
// l egalite strict e ferait rougir la ligne pour une raison qui n est pas un
// defaut — c est la lecon de Catmull-Clark en Q73, prise a l endroit.
struct EnPlaceMesure {
		Sig sig;
		uint32 arrV = 0, arrF = 0;
		uint32 slotsVivants = 0, lisses = 0;
		uint32 jumelees = 0, reciproques = 0;
		uint64 empreinteJumelles = 0;
};

// ── EMPREINTE DE LA STRUCTURE DE JUMELLES ───────────────────────────────────
// ⚠ POURQUOI CETTE EMPREINTE EXISTE, ET CE QU ELLE PROTEGE.
// `Signature` recalcule V, F, E et le non-manifold depuis la LISTE DE FACES et
// les POSITIONS. Elle ne lit JAMAIS `Hedge::twin`. Une structure de jumelles
// FAUSSE serait donc parfaitement invisible aux 294 lignes -- le maillage aurait
// les bonnes faces, les bons comptes, la bonne geometrie, et tout parcours
// fonde sur les jumelles (boucles d aretes, anneaux de faces, dissolution)
// partirait de travers plus tard, sans lien apparent.
// C est exactement le trou qu il faut boucher AVANT de toucher a `LinkTwins` :
// localiser un appariement sans temoin qui le regarde, c est le rendre faux en
// silence.
//
// L empreinte est POSITIONNELLE et INSENSIBLE A L ORDRE : les deux chemins
// numerotent leurs demi-aretes autrement, donc comparer des indices ne
// comparerait rien. Pour chaque paire jumelee on melange les deux cles de
// position de ses extremites, et on SOMME sur toutes les paires.
// IDENTITE D UNE FACE, independante de sa numerotation : la somme des cles de
// POSITION de ses coins. Somme et non suite : elle survit a la rotation du cycle
// et au sens de parcours, qui different entre les deux chemins sans qu aucun ne
// soit faux. Deux faces occupant exactement les memes positions restent
// indiscernables -- limite assumee, et dite.
static uint64 CleFaceParPositions(const NkEditMesh &m, uint32 f) {
	uint64 acc = 0;
	NkVector<NkEmId> boucle;
	m.GetFaceVerts((NkEmId)f, boucle);
	for (uint32 k = 0; k < (uint32)boucle.Size(); ++k)
		if (boucle[k] < (NkEmId)m.verts.Size())
			acc += EmpreinteMele(1469598103934665603ull, CleSommetPos(m.verts[boucle[k]].pos));
	return acc;
}

static uint64 SignerJumelles(const NkEditMesh &m, uint32 &jumelees, uint32 &reciproques) {
	jumelees = 0;
	reciproques = 0;
	uint64 acc = 0;
	// Precalculee UNE fois : la calculer par demi-arete rendrait le temoin
	// quadratique sur les grands maillages, pour le meme resultat.
	NkVector<uint64> cleFace;
	cleFace.Resize((uint32)m.faces.Size());
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
		cleFace[f] = m.faces[f].alive ? CleFaceParPositions(m, f) : 0ull;
	for (uint32 h = 0; h < (uint32)m.hedges.Size(); ++h) {
		if (!m.hedges[h].alive)
			continue;
		const NkEmId t = m.hedges[h].twin;
		if (t == NK_EM_INVALID || t >= (NkEmId)m.hedges.Size())
			continue;
		jumelees++;
		// `twin(twin(h)) == h` : un appariement qui ne serait pas RECIPROQUE
		// laisserait un parcours revenir sur ses pas au mauvais endroit. Le compte
		// est separe parce que ce defaut-la ne change pas l empreinte.
		if (m.hedges[t].twin == (NkEmId)h)
			reciproques++;
		const NkEmId o = m.hedges[h].origin, d = m.hedges[m.hedges[h].next].origin;
		if (o >= (NkEmId)m.verts.Size() || d >= (NkEmId)m.verts.Size())
			continue;
		uint64 ka = CleSommetPos(m.verts[o].pos), kb = CleSommetPos(m.verts[d].pos);
		if (ka > kb) {
			const uint64 x = ka;
			ka = kb;
			kb = x;
		}
		// ⚠ L IDENTITE DES DEUX FACES ENTRE DANS L EMPREINTE, ET C EST TOUT
		// L INTERET DE CETTE FONCTION.
		// PREMIERE VERSION, FAUSSE : elle melangeait `ka` et `kb`, c est-a-dire
		// les positions des extremites de `h` -- et RIEN DE `t`. Une empreinte des
		// jumelles qui ne regardait pas la jumelle. Elle ne mesurait donc que
		// « quelles demi-aretes ont un partenaire », jamais « qui avec qui », et
		// une mutation qui RE-CROISAIT deux paires (reciprocite conservee, compte
		// conserve, relation fausse) passait INAPERCUE sur les DIX lignes.
		// C est le defaut exact qu une reecriture positionnelle de LinkTwins
		// produirait sur un maillage ou plusieurs demi-aretes occupent la meme
		// position -- c est-a-dire le cas `offset = 0`, le plus difficile.
		const NkEmId fh = m.hedges[h].face, ft = m.hedges[t].face;
		uint64 fa = (fh < (NkEmId)cleFace.Size()) ? cleFace[fh] : 0ull;
		uint64 fb = (ft < (NkEmId)cleFace.Size()) ? cleFace[ft] : 0ull;
		if (fa > fb) {
			const uint64 x = fa;
			fa = fb;
			fb = x;
		}
		uint64 hh = 1469598103934665603ull;
		hh = EmpreinteMele(hh, ka);
		hh = EmpreinteMele(hh, kb);
		hh = EmpreinteMele(hh, fa);
		hh = EmpreinteMele(hh, fb);
		acc += hh; // somme : insensible a l ordre des demi-aretes
	}
	return acc;
}

static EnPlaceMesure MesurerEnPlace(const NkEditMesh &m) {
	EnPlaceMesure r;
	r.sig = Signature(m);
	r.arrV = (uint32)m.verts.Size();
	r.arrF = (uint32)m.faces.Size();
	r.empreinteJumelles = SignerJumelles(m, r.jumelees, r.reciproques);
	uint8 vus[16];
	for (uint32 i = 0; i < 16u; ++i)
		vus[i] = 0;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
		if (!m.faces[f].alive)
			continue;
		const uint16 s = m.faces[f].material;
		if (s < 16u && !vus[s]) {
			vus[s] = 1;
			r.slotsVivants++;
		}
		if (m.faces[f].smooth)
			r.lisses++;
	}
	return r;
}

static void LigneEnPlace(const char *nom, const NkEditMesh &base, const NkExtrudeParams &p) {
	NkEditMesh a = base, b = base;
	const bool oka = a.ExtrudeSelectedFaces(p); // chemin ACTUEL (soupe de polygones)
	// ⚠ `local` EST SUR LA LIGNE, ET C EST OBLIGATOIRE. Le re-appariement local
	// des jumelles retombe SILENCIEUSEMENT sur le chemin global quand il detecte
	// une ambiguite positionnelle. Une condition de repli trop prudente ferait
	// retomber TOUS les cas : le resultat resterait juste, les 295 resteraient
	// vertes, la mesure resterait bonne -- et le chemin qu on vient d ecrire ne
	// servirait jamais, sans que rien ne le dise.
	uint32 local = 0u;
	const bool okb = b.ExtrudeSelectedFacesInPlace(p, &local); // chemin EN PLACE
	const EnPlaceMesure ma = MesurerEnPlace(a), mb = MesurerEnPlace(b);

	auto proche = [](float32 x, float32 y) -> bool {
		const float32 d = (x > y) ? (x - y) : (y - x);
		const float32 e = (x > 0.f ? x : -x) + (y > 0.f ? y : -y);
		return d <= 1e-4f + 1e-5f * e;
	};
	const uint32 topo =
		(ma.sig.verts == mb.sig.verts && ma.sig.faces == mb.sig.faces && ma.sig.edges == mb.sig.edges &&
		 ma.sig.boundary == mb.sig.boundary && ma.sig.nonManifold == mb.sig.nonManifold && ma.sig.tris == mb.sig.tris)
			? 1u
			: 0u;
	const uint32 geo = (proche(ma.sig.area, mb.sig.area) && proche(ma.sig.center.x, mb.sig.center.x) &&
						proche(ma.sig.center.y, mb.sig.center.y) && proche(ma.sig.center.z, mb.sig.center.z))
						   ? 1u
						   : 0u;
	const uint32 tab = (ma.arrV == mb.arrV && ma.arrF == mb.arrF) ? 1u : 0u;
	const uint32 att = (ma.slotsVivants == mb.slotsVivants && ma.lisses == mb.lisses) ? 1u : 0u;
	const uint32 jum =
		(ma.jumelees == mb.jumelees && ma.reciproques == mb.reciproques && ma.empreinteJumelles == mb.empreinteJumelles)
			? 1u
			: 0u;
	// ⚠ `ok` EST SUR LA LIGNE. Deux refus donneraient topo=1 geo=1 tab=1 att=1 :
	// quatre egalites parfaites obtenues en ne faisant rien des deux cotes.
	Put("{0:<34} ok={1}/{2} V={3} F={4} E={5} nonmanif={6} jum={7}/{8} | topo={9} geo={10} tableaux={11} "
		"attributs={12} jumelles={13} local={14}",
		nom, oka ? 1u : 0u, okb ? 1u : 0u, mb.sig.verts, mb.sig.faces, mb.sig.edges, mb.sig.nonManifold, mb.jumelees,
		mb.reciproques, topo, geo, tab, att, jum, local);
}

static void EnPlaceBattery() {
	// -- 1. CUBE, tout selectionne, offset 0 : LE CAS DEGENERE ---------------
	// La nappe extrudee retombe EXACTEMENT sur l originale et la soudure fusionne
	// les deux : `nonmanif=20`. C est le cas ou une implantation « propre »
	// diverge silencieusement d une implantation qui accepte la degenerescence.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.SelectAll();
		LigneEnPlace("enplace/cube-offset0-degenere", m, NkExtrudeParams{});
	}
	// -- 2. GRILLE OUVERTE : une region a BORD, que le cube n a pas ----------
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(4, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.SelectAll();
		LigneEnPlace("enplace/grille-offset0", m, NkExtrudeParams{});
	}
	// -- 3. SPHERE : des n-gons, des poles, une region FERMEE ----------------
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeSphere(16, 16, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.SelectAll();
		LigneEnPlace("enplace/sphere-offset0", m, NkExtrudeParams{});
		// Les TROIS directions : elles empruntent trois calculs de position
		// differents, et une seule ligne n en exercerait qu un.
		NkExtrudeParams r;
		r.offset = 0.1f;
		r.direction = NkExtrudeParams::NK_Direction_Region;
		LigneEnPlace("enplace/sphere-region", m, r);
		NkExtrudeParams an;
		an.offset = 0.1f;
		an.direction = NkExtrudeParams::NK_Direction_Along_Normals;
		LigneEnPlace("enplace/sphere-along-normals", m, an);
		NkExtrudeParams tc;
		tc.offset = 0.5f;
		tc.direction = NkExtrudeParams::NK_Direction_To_Cursor;
		tc.target = {0.f, 1.f, 0.f};
		LigneEnPlace("enplace/sphere-to-cursor", m, tc);
	}
	// -- 4. REGION LOCALE : 3 faces isolees sur une grille dense -------------
	// ⚠ LE CAS QUI COMPTE POUR L UTILISATEUR, et le seul ou region et
	// individual coincident. Les trois precedents extrudent TOUT : ils ne
	// diraient rien d une region dont le CONTOUR est interieur au maillage.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(8, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkVector<uint32> sel;
		const uint32 n = SelectionnerFacesIsolees(m, 3u, &sel);
		NkExtrudeParams p;
		p.offset = 0.05f;
		// Le compte selectionne est sur la ligne suivante via `ok` ; on le pose
		// aussi ici pour qu une selection qui deraperait se voie.
		Put("{0:<34} faces selectionnees={1} (3 attendues)", "enplace/temoin-selection-locale", n);
		LigneEnPlace("enplace/region-locale-3faces", m, p);
	}
	// -- 5. MATERIAU ET OMBRAGE : l heritage doit etre le meme ---------------
	// Une face neuve herite de sa mere. Si un chemin le faisait et pas l autre,
	// la topologie serait identique et l attribut perdu — invisible partout
	// ailleurs.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		uint16 s = 1;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive) {
				m.faces[f].material = s++;
				m.faces[f].smooth = (uint8)(f % 2u);
			}
		m.SelectAll();
		NkExtrudeParams p;
		p.offset = 0.1f;
		LigneEnPlace("enplace/cube-materiau-et-ombrage", m, p);
	}
	// -- 5bis. LE CHEMIN LOCAL, SUR D AUTRES FORMES --------------------------
	// ⚠ UNE SEULE LIGNE PRENAIT `local=1`, ET C EST TROP MINCE.
	// Le re-appariement local des jumelles ne s applique que si la region est
	// petite ET si aucune copie ne se pose sur un sommet preexistant. Sur les dix
	// premieres lignes, une seule remplit les deux conditions : les autres
	// extrudent TOUT (region globale) ou travaillent a `offset = 0`.
	// Un chemin delicat exerce par un seul cas est un chemin dont on ne sait
	// presque rien. Ces lignes le font tourner sur une SPHERE (n-gons, poles,
	// coutures d UV) et sur UNE SEULE face -- la plus petite region possible.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeSphere(16, 16, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkVector<uint32> sel;
		const uint32 n = SelectionnerFacesIsolees(m, 3u, &sel);
		Put("{0:<34} faces selectionnees={1} (3 attendues)", "enplace/temoin-selection-sphere", n);
		NkExtrudeParams pp;
		pp.offset = 0.05f;
		LigneEnPlace("enplace/sphere-region-locale", m, pp);
	}
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeGrid(8, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkVector<uint32> sel;
		const uint32 n = SelectionnerFacesIsolees(m, 1u, &sel);
		Put("{0:<34} faces selectionnees={1} (1 attendue)", "enplace/temoin-selection-une-face", n);
		NkExtrudeParams pp;
		pp.offset = 0.05f;
		LigneEnPlace("enplace/une-seule-face", m, pp);
	}

	// -- 6. ⭐ LE TEMOIN D UN ARBITRAGE QUE PERSONNE N A ENCORE PRIS ---------
	// CE QUE CETTE LIGNE MESURE, ET POURQUOI ELLE EXISTE MAINTENANT
	// Toute operation d edition se termine par un `RecomputeNormals()` GLOBAL :
	// les normales de TOUS les sommets sont remplacees par la moyenne ponderee
	// des faces incidentes. Sur une primitive dont les normales sont
	// ANALYTIQUES -- une sphere UV -- cela remplace la normale exacte par une
	// moyenne de facettes, jusqu a l autre bout du maillage, pour une extrusion
	// de trois faces.
	// Le commentaire de `BuildFromIndexed` s en plaint deja en toutes lettres :
	// « 1040 sommets sur 1089 changeaient au simple fait d entrer en mode
	// edition et d en ressortir ».
	//
	// ⚠ CE N EST PAS UNE OPTIMISATION, C EST UN ARBITRAGE D OMBRAGE, et il n est
	// pas de mon ressort. Localiser `RecomputeNormals` rendrait le comportement
	// meilleur ET CHANGERAIT LE RENDU -- sans qu aucune des 294 autres lignes ne
	// le voie, parce qu aucune ne lit une normale apres une edition.
	//
	// Cette ligne ne prend pas la decision : elle la rend VISIBLE. Elle est verte
	// aujourd hui et elle ROUGIRA le jour ou quelqu un touchera a
	// `RecomputeNormals` -- y compris moi, plus tard, avec l accord de Rodolf.
	// Un arbitrage que personne ne peut voir est un arbitrage que personne ne
	// peut prendre.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeSphere(16, 16, v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		NkVector<uint32> sel;
		const uint32 nsel = SelectionnerFacesIsolees(m, 3u, &sel);
		// Sommets DE LA REGION : les seuls dont il serait normal que la normale
		// bouge. Tous les autres sont « loin », et c est eux que la ligne surveille.
		NkVector<uint8> region;
		region.Resize(m.VertCount());
		for (uint32 i = 0; i < (uint32)region.Size(); ++i)
			region[i] = 0;
		NkVector<NkEmId> boucle;
		for (uint32 k = 0; k < (uint32)sel.Size(); ++k) {
			m.GetFaceVerts((NkEmId)sel[k], boucle);
			for (uint32 j = 0; j < (uint32)boucle.Size(); ++j)
				if (boucle[j] < (NkEmId)region.Size())
					region[boucle[j]] = 1;
		}
		NkVector<NkVec3f> avant;
		for (uint32 i = 0; i < m.VertCount(); ++i)
			avant.PushBack(m.verts[i].normal);
		NkExtrudeParams ep;
		ep.offset = 0.05f;
		const bool ok = m.ExtrudeSelectedFaces(ep);
		uint32 loin = 0, changees = 0;
		for (uint32 i = 0; i < (uint32)avant.Size() && i < m.VertCount(); ++i) {
			if (region[i])
				continue;
			loin++;
			const NkVec3f d = m.verts[i].normal - avant[i];
			if (d.Len() > 1e-6f)
				changees++;
		}
		// ⚠ `loin` ET `changees` SONT TOUS LES DEUX SUR LA LIGNE. `changees=0`
		// pourrait vouloir dire « rien n a bouge » comme « il n y avait aucun
		// sommet loin » -- et le second cas rendrait la ligne verte pour rien.
		Put("{0:<34} ok={1} sel={2} loin={3} normales changees={4} (aujourd hui : TOUTES)",
			"normales/edition-locale-portee", ok ? 1u : 0u, nsel, loin, changees);
	}

	// -- 7. REFUS : aucune selection ------------------------------------------
	// Les deux chemins doivent refuser, et refuser PAREIL. Sans cette ligne,
	// « les deux rendent le meme maillage » serait vrai pour la mauvaise raison
	// le jour ou l un des deux se mettrait a refuser tout le temps.
	{
		NkVector<NkVertex3D> v;
		NkVector<uint32> idx;
		MakeCube(v, idx);
		NkEditMesh m;
		m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
		m.SelectNone();
		LigneEnPlace("enplace/refus-sans-selection", m, NkExtrudeParams{});
	}
}

// ── L'INTENTION DE FACE, MESUREE AU NIVEAU DU MOTEUR (--intention) ───────────
// POURQUOI UN MODE A PART. `--check` compare ligne a ligne a une reference qui
// rougit deja de 8 cas herites (theme, graphe, et trois signatures d'aretes
// imprimees signees puis non signees). Y ajouter des lignes les ferait sortir en
// divergences, et les regenerer absorberait en silence 8 ecarts qui ne sont pas
// les miens. Ce mode imprime ses propres verdicts et n'ecrit rien dans gLines.
//
// CE QU'IL PROUVE. Deux faces OPPOSEES d'un cube ont pour sommets les 8 coins :
// la deduction « tous ses sommets sont retenus » designait les SIX faces, et
// l'operation suivait. Chaque critere est pose deux fois, avec et sans
// l'intention, sur la MEME selection de sommets et dans le MEME binaire -- sans
// quoi on prouverait qu'un chiffre a change, pas ce qui l'a fait changer.
static int32 gIntEchecs = 0;

static void IntVerdict(const char *nom, int32 attendu, int32 mesure) {
	const bool ok = (attendu == mesure);
	printf("[intention] %-52s attendu=%-4d mesure=%-4d %s\n", nom, attendu, mesure, ok ? "VERT" : "ROUGE");
	if (!ok)
		++gIntEchecs;
}

// Pour un attendu qu'on NE SAIT PAS deriver : on exige seulement de ne PAS valoir
// `interdit`, et on imprime la valeur -- plutot que d'ecrire un nombre suppose.
static void IntDifferent(const char *nom, int32 interdit, int32 mesure) {
	const bool ok = (mesure != interdit);
	printf("[intention] %-52s interdit=%-4d mesure=%-4d %s\n", nom, interdit, mesure, ok ? "VERT" : "ROUGE");
	if (!ok)
		++gIntEchecs;
}

static int32 IntFacesVivantes(const NkEditMesh &m) {
	int32 n = 0;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
		if (m.faces[f].alive)
			++n;
	return n;
}

// La face se retrouve par son CENTRE, jamais par un indice suppose : l'ordre des
// faces apres quadrangulation est un detail du moteur, pas un contrat.
static int32 IntFaceParCentre(const NkEditMesh &m, const NkVec3f &c) {
	NkVector<NkEmId> loop;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		if (loop.Size() < 3)
			continue;
		NkVec3f g{0.f, 0.f, 0.f};
		for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
			g = g + m.verts[loop[k]].pos;
		g = g * (1.f / (float32)loop.Size());
		if ((g - c).Len() < 1e-4f)
			return (int32)f;
	}
	return -1;
}

// Selection de SOMMETS des faces designees + propagation aux coincidents : c'est
// exactement ce que fait l'editeur au clic. L'intention n'est posee que si on
// la demande -- c'est la seule difference entre un critere et son negatif.
static void IntPrepare(NkEditMesh &m, const NkVec3f *centres, uint32 n, bool intention) {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
	m.SelectNone();
	NkVector<uint8> vs;
	vs.Resize(m.VertCount());
	for (uint32 i = 0; i < (uint32)vs.Size(); ++i)
		vs[i] = 0;
	NkVector<uint8> fs;
	fs.Resize((uint32)m.faces.Size());
	for (uint32 f = 0; f < (uint32)fs.Size(); ++f)
		fs[f] = 0;
	NkVector<NkEmId> loop;
	for (uint32 j = 0; j < n; ++j) {
		const int32 f = IntFaceParCentre(m, centres[j]);
		if (f < 0) {
			printf("[intention] ECHEC D'INSTRUMENT : face de centre (%.2f,%.2f,%.2f) introuvable\n",
				   (double)centres[j].x, (double)centres[j].y, (double)centres[j].z);
			++gIntEchecs;
			continue;
		}
		fs[(uint32)f] = 1;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
			vs[loop[k]] = 1;
	}
	m.SetVertSelection(vs.Data(), (uint32)vs.Size());
	m.PropagateSelectionToCoincident();
	if (intention)
		m.SetFaceSelection(fs.Data(), (uint32)fs.Size());
}

static int32 IntExtrude(NkEditMesh &m) {
	NkExtrudeParams p;
	p.direction = NkExtrudeParams::NK_Direction_Region;
	p.offset = 0.2f;
	return m.ExtrudeSelectedFaces(p) ? IntFacesVivantes(m) : -1;
}

static int32 IntentionBattery() {
	const NkVec3f PZ{0.f, 0.f, 0.5f}, MZ{0.f, 0.f, -0.5f}, PX{0.5f, 0.f, 0.f};
	const NkVec3f opposees[2] = {PZ, MZ};
	const NkVec3f voisines[2] = {PZ, PX};
	const NkVec3f seulePZ[1] = {PZ};

	// ZERO : le cube a 6 faces vivantes, et chaque face se retrouve par son centre.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false);
		IntVerdict("zero/cube-faces-vivantes", 6, IntFacesVivantes(m));
	}

	// 1. EXTRUDER deux faces OPPOSEES avec l'intention : deux regions disjointes,
	//    4 aretes de bord chacune, donc 4 parois chacune -> 6 + 2x4 = 14.
	int32 extOpp = -1;
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		extOpp = IntExtrude(m);
		IntVerdict("extruder/opposees+intention", 14, extOpp);
	}
	// 1-NEG. La MEME selection de sommets SANS intention : ce que faisait l'ancien
	//    code. Sa valeur n'est PAS derivee -- la region est le cube FERME, sans
	//    arete de bord -- donc on exige seulement qu'elle differe de 14, et on
	//    prouve qu'elle vaut exactement « tout selectionner ».
	int32 extOppSans = -1, extTout = -1;
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false);
		extOppSans = IntExtrude(m);
		IntDifferent("extruder/opposees-SANS-intention (ancien)", 14, extOppSans);
	}
	{
		NkEditMesh m;
		IntPrepare(m, nullptr, 0, false);
		m.SelectAll();
		extTout = IntExtrude(m);
		IntVerdict("extruder/ancien == tout-selectionner", extTout, extOppSans);
	}

	// 2. SUPPRIMER, la seconde operation, dont le resultat ne se confond avec rien :
	//    deux faces retirees -> 4 ; sans intention les six partent -> 0.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		m.DeleteSelectedFaces();
		IntVerdict("supprimer/opposees+intention", 4, IntFacesVivantes(m));
	}
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false);
		m.DeleteSelectedFaces();
		IntVerdict("supprimer/opposees-SANS-intention (ancien)", 0, IntFacesVivantes(m));
	}

	// 3. DEUX FACES VOISINES : le cas qui marchait. Avec ou sans intention, la
	//    deduction et l'intention designent les memes deux faces -> 14 et 14.
	{
		NkEditMesh m;
		IntPrepare(m, voisines, 2, true);
		IntVerdict("extruder/voisines+intention", 14, IntExtrude(m));
	}
	{
		NkEditMesh m;
		IntPrepare(m, voisines, 2, false);
		IntVerdict("extruder/voisines-SANS-intention", 14, IntExtrude(m));
	}

	// 4. L'INTENTION PERIMEE NE DOIT PAS ETRE HONOREE. Posee sur {+Z,-Z}, puis la
	//    selection de sommets change par un autre chemin (+Z seule). La photo ne
	//    colle plus : on retombe sur la deduction -> une face -> 6 + 4 = 10. C'est
	//    la propriete qui justifie la photo plutot qu'une invalidation a la main.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		NkVector<uint8> vs;
		vs.Resize(m.VertCount());
		for (uint32 i = 0; i < (uint32)vs.Size(); ++i)
			vs[i] = 0;
		NkVector<NkEmId> loop;
		const int32 f = IntFaceParCentre(m, seulePZ[0]);
		if (f >= 0) {
			m.GetFaceVerts((NkEmId)f, loop);
			for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
				vs[loop[k]] = 1;
		}
		m.SetVertSelection(vs.Data(), (uint32)vs.Size());
		m.PropagateSelectionToCoincident();
		IntVerdict("extruder/intention-PERIMEE -> deduction", 10, IntExtrude(m));
	}

	// 5. INSERER (individuel). Chaque face choisie devient UNE face interieure et
	//    QUATRE bandes : elle est remplacee par 5. Deux faces -> 6 - 2 + 2x5 = 14.
	//    Sans intention les six sont prises -> 6x5 = 30. Derive de la definition
	//    d'InsetSelectedFaces (« chaque face selectionnee recoit son propre
	//    contour interieur ; la bande relie les 4 cotes »), pas d'une execution.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		NkInsetParams p;
		p.individual = true;
		p.thickness = 0.1f;
		const bool ok = m.InsetSelectedFaces(p);
		IntVerdict("inserer/opposees+intention", 14, ok ? IntFacesVivantes(m) : -1);
	}
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false);
		NkInsetParams p;
		p.individual = true;
		p.thickness = 0.1f;
		const bool ok = m.InsetSelectedFaces(p);
		IntVerdict("inserer/opposees-SANS-intention (ancien)", 30, ok ? IntFacesVivantes(m) : -1);
	}

	// 6. SUBDIVISER (une passe). Chaque face choisie -> 4 quads (centre + milieux
	//    d'arete) ; les faces NON choisies sont recopiees avec leur boucle d'origine.
	//    Deux faces -> 6 - 2 + 2x4 = 12. Sans intention les six -> 6x4 = 24.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		NkSubdivideParams p;
		p.cuts = 1;
		const bool ok = m.SubdivideSelectedFaces(p);
		IntVerdict("subdiviser/opposees+intention", 12, ok ? IntFacesVivantes(m) : -1);
	}
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false);
		NkSubdivideParams p;
		p.cuts = 1;
		const bool ok = m.SubdivideSelectedFaces(p);
		IntVerdict("subdiviser/opposees-SANS-intention (ancien)", 24, ok ? IntFacesVivantes(m) : -1);
	}

	// 7. MATERIAU. La fonction rend elle-meme le nombre de faces affectees : 2 avec
	//    l'intention, 6 sans. Et l'on relit les faces, pour ne pas croire le seul
	//    compteur de retour : un compteur juste sur une affectation fausse existe.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		const int32 n = (int32)m.AssignMaterialToSelectedFaces(1);
		int32 relues = 0;
		for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
			if (m.faces[f].alive && m.faces[f].material == 1)
				++relues;
		IntVerdict("materiau/opposees+intention (retour)", 2, n);
		IntVerdict("materiau/opposees+intention (faces relues)", 2, relues);
	}
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false);
		IntVerdict("materiau/opposees-SANS-intention (ancien)", 6, (int32)m.AssignMaterialToSelectedFaces(1));
	}

	// 8. REJEU .nkmec -- CARACTERISATION D'UN DEFAUT CONNU (R11), PAS UN ATTENDU.
	//    La commande enregistree ne porte que des INDICES DE SOMMETS. Deux faces
	//    opposees d'un cube allument les 24 coins, exactement comme « tout
	//    selectionner » : deux gestes differents, et le journal ne peut pas les
	//    distinguer. Ces verdicts sont VERTS TANT QUE LE DEFAUT EST LA ; ils doivent
	//    BASCULER le jour ou la commande portera l'intention. C'est leur condition
	//    de retrait -- et c'est pour ca qu'ils sont annonces comme tels a l'ecran.
	printf("[intention] -- CARACTERISATION D'UN DEFAUT (R11) : VERT = le defaut est toujours la --\n");
	{
		// La commande telle que Demo3D_ApplyCmd la construit : selection = sommets retenus.
		// ⚠️ LA MUTATION VIT DANS LE MEME BINAIRE. `NK_MEC_SANS_INTENTION=1`
		//    reconstruit la commande d'AVANT -- sommets seuls. Les trois verdicts
		//    doivent alors revenir a 14 / 1 / 30. Sans elle, ce bloc cesserait de
		//    mesurer quoi que ce soit le jour ou le defaut serait leve : un banc
		//    dont tous les cas passent ne mesure plus la limite qu'il documentait.
		const bool sansIntention = []() {
			const char *v = getenv("NK_MEC_SANS_INTENTION");
			return v && v[0] && v[0] != '0';
		}();
		auto commande = [&](const NkEditMesh &src) -> NkMeshEditCommand {
			NkMeshEditCommand c;
			c.op = NkMeshEditOp::NK_MeshEditOp_Extrude;
			c.extrude.individual = false;
			c.extrude.offset = 0.2f;
			for (uint32 i = 0; i < src.VertCount(); ++i)
				if (src.verts[i].sel)
					c.selection.PushBack(i);
			// L'INTENTION DE FACE, telle que l'editeur l'a posee. C'est exactement
			// ce que `Demo3D_ApplyCmd` ecrit desormais : un octet par face, lu dans
			// le maillage et non rededuit -- sinon on enregistrerait la deduction
			// qu'on cherche justement a ne plus subir au rejeu.
			if (!sansIntention) {
				const uint32 fc = (uint32)src.faces.Size();
				bool une = false;
				for (uint32 f = 0; f < fc; ++f)
					if (src.faces[f].alive && src.faces[f].sel) {
						une = true;
						break;
					}
				if (une)
					for (uint32 f = 0; f < fc; ++f)
						c.faceSel.PushBack((uint8)((src.faces[f].alive && src.faces[f].sel) ? 1 : 0));
			}
			return c;
		};
		NkEditMesh srcOpp;
		IntPrepare(srcOpp, opposees, 2, true);
		NkEditMesh srcTout;
		IntPrepare(srcTout, nullptr, 0, false);
		srcTout.SelectAll();
		const NkMeshEditCommand cOpp = commande(srcOpp);
		const NkMeshEditCommand cTout = commande(srcTout);

		// (a) Sur la MEME instance -- le chemin du viseur -- l'intention est encore
		//     la : 14. C'est le temoin que la commande elle-meme n'est pas fautive.
		{
			NkEditMesh live = srcOpp;
			const bool ok = cOpp.Apply(live);
			IntVerdict("rejeu/meme-instance (chemin du viseur)", 14, ok ? IntFacesVivantes(live) : -1);
		}

		// (b) Serialisees : deux gestes differents donnent-ils les MEMES octets ?
		NkMeshEditRecorder rOpp, rTout;
		rOpp.Push(cOpp);
		rTout.Push(cTout);
		NkVector<uint8> bOpp, bTout;
		rOpp.Serialize(bOpp);
		rTout.Serialize(bTout);
		int32 memes = (bOpp.Size() == bTout.Size()) ? 1 : 0;
		for (uint32 k = 0; memes && k < (uint32)bOpp.Size(); ++k)
			if (bOpp[k] != bTout[k])
				memes = 0;
		printf("[intention]   octets : 2 opposees=%u, tout=%u\n", (uint32)bOpp.Size(), (uint32)bTout.Size());
		// ⚠️ L'ATTENDU SUIT LA CONDITION, ET LA CONDITION EST LA MUTATION.
		//    Sans intention de face (l'etat d'avant), deux gestes humains differents
		//    s'ecrivent A L'IDENTIQUE : c'est le defaut, et il valait 1. Avec
		//    l'intention, ils doivent s'ecrire differemment : 0. Un attendu en dur
		//    se serait perime le jour meme de la correction ; celui-ci se derive.
		IntVerdict(sansIntention ? "rejeu/octets(2 opposees) == octets(tout) [DEFAUT, sous mutation]"
								 : "rejeu/octets(2 opposees) != octets(tout)",
				   sansIntention ? 1 : 0, memes);

		// (c) Relu depuis ces octets et rejoue sur un cube NEUF : l'intention n'a
		//     pas survecu au fichier, on retombe sur la deduction -> 30.
		{
			NkMeshEditRecorder lu;
			const bool okLu = lu.Deserialize(bOpp.Data(), (uint32)bOpp.Size());
			NkEditMesh neuf;
			IntPrepare(neuf, nullptr, 0, false);
			const uint32 appliquees = lu.ReplayOnto(neuf);
			printf("[intention]   relu=%d commandes appliquees=%u\n", okLu ? 1 : 0, appliquees);
			printf("[intention]   version relue=%u\n", lu.Version());
			// ⚠️ LE NOMBRE SE DERIVE, IL NE S'OBSERVE PAS. Extruder DEUX faces
			//    opposees d'un cube : 6 - 2 + 2 + 8 = 14. Les 30 d'avant sont
			//    6 - 6 + 6 + 24, c'est-a-dire LES SIX FACES -- le rejeu extrudait
			//    tout, parce que, l'intention absente, il re-deduisait les faces
			//    depuis des sommets qui etaient TOUS allumes. Que ce verdict tombe
			//    sur le MEME 14 que le chemin vivant n'est pas une coincidence
			//    d'attendus : c'est la definition de ce qu'on repare -- le fichier
			//    doit rendre ce que la main a fait.
			IntVerdict(sansIntention ? "rejeu/.nkmec relu, cube neuf == ancien [DEFAUT, sous mutation]"
									 : "rejeu/.nkmec relu, cube neuf rend le geste",
					   sansIntention ? 30 : 14, okLu ? IntFacesVivantes(neuf) : -1);
		}

		// (d) LE CORPUS D'HIER. Un `.nkmec` ecrit AVANT ce jour ne porte aucune
		//     intention de face. Il doit se relire SANS MENTIR : soit avec sa
		//     semantique d'origine ANNONCEE, soit refuse avec son motif -- jamais
		//     relu en silence comme s'il portait le nouveau champ. Sans ce cas, un
		//     format qui change de sens sans changer de version transformerait des
		//     fichiers justes en fichiers faux, et `NKMeshAITest` deserialise deja
		//     ce corpus.
		{
			// ⚠️ C'EST UNE FABRICATION, ET JE L'ECRIS COMME TELLE. Le nouvel
			//    ecrivain ecrit TOUJOURS la version courante : aucun appel d'API ne
			//    peut produire un v9 aujourd'hui. On serialise donc en v10, on
			//    ramene le champ de version a 9 et on retire EXACTEMENT la queue que
			//    le palier v10 ajoute -- 4 octets de compte, puis un octet par face.
			//    Le fichier obtenu est un v9 authentique PAR CONSTRUCTION. Cela ne
			//    vaut que parce qu'il n'y a QU'UNE commande : la queue est alors en
			//    fin de tampon. Avec deux commandes, il faudrait relire le format.
			NkVector<uint8> v9 = bOpp;
			const uint32 queue = 4u + (uint32)cOpp.faceSel.Size();
			const bool taillable = ((uint32)v9.Size() > 12u + queue);
			if (taillable) {
				v9[4] = 9u; // la version, petit-boutiste (EmW::U32)
				v9[5] = 0u;
				v9[6] = 0u;
				v9[7] = 0u;
				v9.Resize((uint32)v9.Size() - queue);
			}
			NkMeshEditRecorder vieux;
			const bool okV9 = taillable && vieux.Deserialize(v9.Data(), (uint32)v9.Size());
			NkEditMesh neuf9;
			IntPrepare(neuf9, nullptr, 0, false);
			const uint32 app9 = okV9 ? vieux.ReplayOnto(neuf9) : 0u;
			printf("[intention]   v9 fabrique : octets=%u relu=%d version=%u appliquees=%u\n", (uint32)v9.Size(),
				   okV9 ? 1 : 0, vieux.Version(), app9);
			// Il se relit, et il se relit AVEC SON SENS D'HIER : la deduction depuis
			// les sommets, donc 30. Lui donner 14 voudrait dire qu'on lui a prete une
			// intention qu'il n'a jamais portee.
			IntVerdict("corpus d'hier/v9 relu, semantique d'origine conservee", 30,
					   okV9 ? IntFacesVivantes(neuf9) : -1);
			// Et il sait le DIRE. Sans ce verdict, un affichage ne pourrait pas
			// distinguer « pas d'intention » de « intention vide », et rejouerait
			// une semantique ancienne en silence.
			IntVerdict("corpus d'hier/la version relue est ANNONCABLE", 9, okV9 ? (int32)vieux.Version() : -1);
		}
	}

	// 9. LE COMPTE D'ARETES APRES UNE EXTRUSION -- le nombre que la barre d'etat affiche.
	//    Derive : chaque face extrudee ajoute 4 aretes de paroi et 4 de capuchon, soit
	//    12 + 2x8 = 28 ; Euler le confirme (16 positions - 28 + 14 = 2). Le modeleur
	//    affiche 12, meme apres avoir glisse les capuchons. Deux causes possibles, qui
	//    peuvent s'additionner : la soudure par POSITION a decalage nul (le modeleur
	//    extrude a zero, comme Blender), et une table d'aretes non reconstruite apres un
	//    simple deplacement. Les CONSTATS ci-dessous les separent.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		NkExtrudeParams p;
		p.direction = NkExtrudeParams::NK_Direction_Region;
		p.offset = 0.2f;
		const bool ok = m.ExtrudeSelectedFaces(p);
		IntVerdict("aretes/extrusion decalage 0.2", 28, ok ? (int32)m.EdgeCount() : -1);
	}
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, true);
		NkExtrudeParams p;
		p.direction = NkExtrudeParams::NK_Direction_Region;
		p.offset = 0.f;
		const bool ok = m.ExtrudeSelectedFaces(p);
		printf("[intention]   CONSTAT aretes/decalage 0 (celui du modeleur)          : %d   faces=%d\n",
			   ok ? (int32)m.EdgeCount() : -1, IntFacesVivantes(m));
		for (uint32 i = 0; i < m.VertCount(); ++i)
			if (m.verts[i].sel)
				m.verts[i].pos.x += 0.3f;
		printf("[intention]   CONSTAT aretes/decalage 0 puis capuchons deplaces     : %d\n", (int32)m.EdgeCount());
		m.RebuildEdges();
		printf("[intention]   CONSTAT aretes/idem, apres RebuildEdges explicite      : %d\n", (int32)m.EdgeCount());
	}

	printf("[intention] %d echec(s)\n", gIntEchecs);
	return gIntEchecs ? 1 : 0;
}

// -- APRES UNE SUPPRESSION, LA SELECTION EST VIDE (--suppression) -------------
// COMPORTEMENT BLENDER, confirme par Rodolf (14/09) : « dans Blender, la
// selection est VIDE apres une suppression ». Chez nous elle SURVIVAIT : les
// quatre faces restantes d'un cube se retrouvaient selectionnees et un SECOND X
// vidait le cube -- 6, puis 4, puis 0. Une frappe de trop detruisait le travail.
//
// POURQUOI AU NIVEAU DU MOTEUR, ET EN CONSOLE. La regle vit dans
// `NkEditMesh::DeleteSelectedFaces`, donc elle vaut pour TOUS les hotes ; posee
// dans un seul appelant, elle aurait ete vraie a un seul endroit. Et elle se
// mesure ici sans fenetre, sans device et SANS AUCUNE INJECTION D'ENTREE.
//
// LE ZERO SE PROUVE EN PREMIER : avant la suppression, les trois compteurs
// rendent AUTRE CHOSE que 0. Sans ce releve, les 0 d'apres pourraient vouloir
// dire que les compteurs ne comptent rien.
//
// LE NEGATIF EST DANS LE MEME BINAIRE : `NK_DEL_KEEPSEL=1` remet l'ancien
// comportement et ne touche a rien d'autre. Les criteres DOIVENT alors rougir ;
// s'ils restent verts, le banc sort 2 et le dit -- ils ne testent rien.
static int32 SupSommetsSel(const NkEditMesh &m) {
	int32 n = 0;
	for (uint32 i = 0; i < m.VertCount(); ++i)
		if (m.verts[i].sel)
			++n;
	return n;
}

// Une arete est « selectionnee » quand ses DEUX extremites le sont : c'est la
// regle du sous-mode ARETE du modeleur. On la refait ici plutot que d'appeler le
// modeleur, qui exige un device.
static int32 SupAretesSel(const NkEditMesh &m) {
	int32 n = 0;
	for (uint32 e = 0; e < (uint32)m.edges.Size(); ++e) {
		const NkEditMesh::Edge &ed = m.edges[e];
		if (!ed.alive)
			continue;
		if ((uint32)ed.v0 < m.VertCount() && (uint32)ed.v1 < m.VertCount() && m.verts[ed.v0].sel && m.verts[ed.v1].sel)
			++n;
	}
	return n;
}

static int32 SupFacesSel(const NkEditMesh &m) {
	int32 n = 0;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f)
		if (m.faces[f].alive && m.faces[f].sel)
			++n;
	return n;
}

static int32 SuppressionBattery() {
	const bool garde = (getenv("NK_DEL_KEEPSEL") != nullptr);
	printf("[suppr] MUTATION NK_DEL_KEEPSEL : %s\n",
		   garde ? "ACTIVE -- les criteres (1) et (2) DOIVENT rougir" : "inactive");
	const NkVec3f PZ{0.f, 0.f, 0.5f}, MZ{0.f, 0.f, -0.5f};
	const NkVec3f opposees[2] = {PZ, MZ};
	const NkVec3f PX3{0.5f, 0.f, 0.f};
	const NkVec3f seulePZ3[1] = {PZ};

	NkEditMesh m;
	IntPrepare(m, opposees, 2, true);

	// (0) LE ZERO D'ABORD : les trois compteurs savent rendre autre chose que 0.
	const int32 v0 = SupSommetsSel(m), e0 = SupAretesSel(m), f0 = SupFacesSel(m);
	printf("[suppr] AVANT : faces vivantes=%d  selV=%d selE=%d selF=%d\n", IntFacesVivantes(m), v0, e0, f0);
	IntDifferent("(0) ZERO : sommets selectionnes AVANT", 0, v0);
	IntDifferent("(0) ZERO : aretes selectionnees AVANT", 0, e0);
	IntDifferent("(0) ZERO : faces selectionnees AVANT", 0, f0);

	// (1) LE PREMIER X : deux faces partent (6 - 2 = 4) et la selection est VIDE
	//     dans les trois sous-modes.
	const bool ok1 = m.DeleteSelectedFaces();
	const int32 fv1 = IntFacesVivantes(m);
	const int32 v1 = SupSommetsSel(m), e1 = SupAretesSel(m), f1 = SupFacesSel(m);
	printf("[suppr] APRES 1er X (rendu=%d) : faces vivantes=%d  selV=%d selE=%d selF=%d\n", ok1 ? 1 : 0, fv1, v1, e1,
		   f1);
	IntVerdict("(1a) le 1er X supprime les deux faces opposees", 4, fv1);
	IntVerdict("(1b) apres le 1er X : sommets selectionnes", 0, v1);
	IntVerdict("(1c) apres le 1er X : aretes selectionnees", 0, e1);
	IntVerdict("(1d) apres le 1er X : faces selectionnees", 0, f1);

	// (2) LE SECOND X NE SUPPRIME PLUS RIEN. C'est LE critere qui porte le defaut
	//     signale par Rodolf : un temoin qui se serait arrete au premier X serait
	//     reste vert. `DeleteSelectedFaces` rend faux quand aucune face n'est prise.
	const bool ok2 = m.DeleteSelectedFaces();
	const int32 fv2 = IntFacesVivantes(m);
	printf("[suppr] APRES 2e X (rendu=%d) : faces vivantes=%d\n", ok2 ? 1 : 0, fv2);
	IntVerdict("(2a) le 2e X ne supprime rien : faces inchangees", fv1, fv2);
	IntVerdict("(2b) le 2e X rend FAUX (rien de selectionne)", 0, ok2 ? 1 : 0);

	// (3) L'INTENTION DE FACE PERIMEE NE DOIT PAS SURVIVRE NON PLUS.
	//     POURQUOI CE CAS EXISTE : sans lui, la ligne qui remet `FaceAttrib::sel` a
	//     zero ne deplacerait AUCUNE mesure -- dans le cas (1), toute face survivante
	//     a deja `sel = 0` par construction, puisque les faces retenues sont
	//     justement celles qu'on supprime. Un correctif qui ne deplace aucune mesure
	//     est indiscernable d'un placebo, et il FERME LE DOSSIER. Il fallait donc le
	//     cas ou une intention PERIMEE survit.
	//     LE MONTAGE : on pose l'intention sur +Z, puis on change la selection de
	//     SOMMETS pour +X SANS reposer l'intention. `RefreshFaceSel` ne fait que
	//     VALIDER (elle ne rededuit rien) : `faceSelOk` passe a faux, la suppression
	//     part sur la deduction et retire +X -- pendant que +Z garde un `sel = 1`
	//     perime, qu'une operation ulterieure relirait.
	{
		NkEditMesh m3;
		IntPrepare(m3, seulePZ3, 1, true);
		const int32 fx = IntFaceParCentre(m3, PX3);
		NkVector<uint8> vs;
		vs.Resize(m3.VertCount());
		for (uint32 i = 0; i < (uint32)vs.Size(); ++i)
			vs[i] = 0;
		if (fx >= 0) {
			NkVector<NkEmId> loop;
			m3.GetFaceVerts((NkEmId)fx, loop);
			for (uint32 k = 0; k < (uint32)loop.Size(); ++k)
				vs[loop[k]] = 1;
		}
		m3.SetVertSelection(vs.Data(), (uint32)vs.Size());
		const int32 avant = SupFacesSel(m3);
		const bool ok3 = m3.DeleteSelectedFaces();
		const int32 fv3 = IntFacesVivantes(m3), f3 = SupFacesSel(m3);
		printf("[suppr] INTENTION PERIMEE : avant selF=%d, apres (rendu=%d) vivantes=%d selF=%d\n", avant, ok3 ? 1 : 0,
			   fv3, f3);
		IntVerdict("(3a) ZERO : l'intention perimee est bien la AVANT", 1, avant);
		IntVerdict("(3b) la deduction retire la seule face +X", 5, fv3);
		IntVerdict("(3c) l'intention de face perimee ne survit pas", 0, f3);
	}

	printf("[suppr] %d echec(s)\n", gIntEchecs);
	if (garde)
		return gIntEchecs > 0 ? 1 : 2;
	return gIntEchecs ? 1 : 0;
}

// -- L'ANNULATION REND L'INTENTION, PAS UNE DEDUCTION (--annulation) ---------
// Mesure du 17/09 : apres un Ctrl+Z, le modeleur rendait SIX faces selectionnees
// la ou l'utilisateur en avait choisi DEUX. Avant de corriger le lecteur, il faut
// prouver que la VALEUR est dans le cliche -- sinon on corrige le mauvais etage.
//
// Le cliche d'annulation est une COPIE COMPLETE de `NkEditMesh`
// (`Demo3D_ApplyCmd` : snapshot = st->editHE). Cette structure porte `faces[].sel`,
// `faceSelSnap`, `faceSelPorte` et `faceSelOk`. Ce banc le VERIFIE, et montre au
// passage que les deux lectures possibles du meme maillage restaure ne donnent pas
// le meme nombre : 2 par l'intention, 6 par la deduction. C'est le choix du
// LECTEUR qui decide, et c'est donc lui qu'il faut corriger.
//
// Les faces sont reperees par leur CENTRE, jamais par un indice : l'ordre des
// faces apres reconstruction est un detail du moteur, pas un contrat.
static bool AnnCentreSel(const NkEditMesh &m, const NkVec3f &c) {
	const int32 f = IntFaceParCentre(m, c);
	return f >= 0 && m.faces[(uint32)f].sel != 0;
}

// LA DEDUCTION, celle que le modeleur appliquait apres l'annulation : une face est
// dite selectionnee quand TOUS ses sommets le sont. On la refait ici pour montrer
// qu'elle ne rend pas la meme chose -- sans elle, « 2 » ne prouverait pas que le
// defaut venait du lecteur.
static int32 AnnFacesParDeduction(const NkEditMesh &m) {
	int32 n = 0;
	NkVector<NkEmId> loop;
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		if (loop.Empty())
			continue;
		bool tous = true;
		for (uint32 k = 0; k < (uint32)loop.Size() && tous; ++k)
			if (!m.verts[loop[k]].sel)
				tous = false;
		if (tous)
			++n;
	}
	return n;
}

static int32 AnnulationBattery() {
	const NkVec3f PZ{0.f, 0.f, 0.5f}, MZ{0.f, 0.f, -0.5f};
	const NkVec3f opposees[2] = {PZ, MZ};

	// (z0) LE ZERO : une copie puis une restauration ne FABRIQUENT aucune
	//      selection. Sans ce cas, le « 2 » plus bas pourrait venir de n'importe ou.
	{
		NkEditMesh m;
		IntPrepare(m, opposees, 2, false); // AUCUNE intention posee
		const NkEditMesh cliche = m;
		NkEditMesh restaure = cliche;
		restaure.RefreshFaceSel();
		printf("[annul] ZERO : sans intention -> selF=%d intentionAJour=%d\n", SupFacesSel(restaure),
			   restaure.FaceSelUpToDate() ? 1 : 0);
		IntVerdict("(z0) sans intention posee, la restauration n'en fabrique pas", 0, SupFacesSel(restaure));
		IntVerdict("(z0) ... et l'intention n'est pas declaree a jour", 0, restaure.FaceSelUpToDate() ? 1 : 0);
	}

	// (a) L'INTENTION EST POSEE, ET ELLE DESIGNE LES DEUX BONNES FACES.
	NkEditMesh m;
	IntPrepare(m, opposees, 2, true);
	printf("[annul] AVANT : faces=%d selF=%d intentionAJour=%d +Z=%d -Z=%d\n", IntFacesVivantes(m), SupFacesSel(m),
		   m.FaceSelUpToDate() ? 1 : 0, AnnCentreSel(m, PZ) ? 1 : 0, AnnCentreSel(m, MZ) ? 1 : 0);
	IntVerdict("(a) 2 faces portent l'intention", 2, SupFacesSel(m));
	IntVerdict("(a) ... et ce sont +Z et -Z", 1, (AnnCentreSel(m, PZ) && AnnCentreSel(m, MZ)) ? 1 : 0);

	// (b) LE CLICHE LA PORTE. Copie, suppression, restauration.
	const NkEditMesh cliche = m;
	const bool sup = m.DeleteSelectedFaces();
	const int32 apresSup = IntFacesVivantes(m);
	NkEditMesh restaure = cliche;
	restaure.RefreshFaceSel();
	const int32 parIntention = SupFacesSel(restaure);
	const int32 parDeduction = AnnFacesParDeduction(restaure);
	printf("[annul] APRES suppression : faces=%d (rendu=%d) ; APRES restauration : faces=%d "
		   "selF(intention)=%d selF(deduction)=%d intentionAJour=%d +Z=%d -Z=%d\n",
		   apresSup, sup ? 1 : 0, IntFacesVivantes(restaure), parIntention, parDeduction,
		   restaure.FaceSelUpToDate() ? 1 : 0, AnnCentreSel(restaure, PZ) ? 1 : 0, AnnCentreSel(restaure, MZ) ? 1 : 0);
	IntVerdict("(b) la restauration rend les 6 faces vivantes", 6, IntFacesVivantes(restaure));
	IntVerdict("(b) le cliche PORTE l'intention : 2 faces", 2, parIntention);
	IntVerdict("(b) ... et ce sont les MEMES : +Z et -Z", 1,
			   (AnnCentreSel(restaure, PZ) && AnnCentreSel(restaure, MZ)) ? 1 : 0);
	IntVerdict("(b) l'intention est declaree A JOUR apres restauration", 1, restaure.FaceSelUpToDate() ? 1 : 0);

	// (c) LE NEGATIF QUI DESIGNE LE COUPABLE : sur le MEME maillage restaure, la
	//     DEDUCTION rend 6. Les deux lectures different, donc ce n'est pas le
	//     cliche qui perd l'information -- c'est le lecteur qui n'en veut pas.
	IntVerdict("(c) la DEDUCTION sur le meme maillage rend 6 (le defaut)", 6, parDeduction);

	printf("[annul] %d echec(s)\n", gIntEchecs);
	return gIntEchecs ? 1 : 0;
}

// -- X NE SUPPRIME PAS LA MEME CHOSE SELON LE SOUS-MODE (--suppr-xe) ---------
// Blender supprime les SOMMETS en mode sommet et les ARETES en mode arete, avec
// tout ce qui s'appuie dessus. Chez nous X passait TOUJOURS par la regle des
// faces (« toutes ses aretes retenues »), donc deux sommets ou deux aretes ne
// supprimaient RIEN -- mesure du 17/09, et c'est ce qui rendait la course de
// bout en bout impossible dans deux sous-modes sur trois.
//
// LES ATTENDUS SONT DERIVES, et ecrits dans le canal (R20) avant ce code :
//   * un cube de la maison a 6 quads, 24 sommets (notre Vert EST un coin) et
//     12 aretes de CAGE, soudee par POSITION ;
//   * un COIN est porte par 3 faces -> supprimer un sommet en laisse 3 ;
//   * une ARETE est portee par 2 faces -> supprimer une arete en laisse 4.
// Les comptes d'ARETES restants ne sont PAS ecrits a la main : un attendu en dur
// se perimerait au premier changement de quadrangulation. Ils sont compares a un
// RECOMPTE INDEPENDANT -- les aretes uniques des faces survivantes -- qui ne
// partage aucune ligne avec `RebuildEdges`.
static int32 XeAretesUniquesDesFaces(const NkEditMesh &m) {
	// Deux instruments sans code commun : celui-ci recompte les paires de sommets
	// CONSECUTIFS des faces vivantes, dedupliquees par POSITION (la cage est
	// soudee par position, pas par indice de sommet).
	struct Paire {
			float32 ax, ay, az, bx, by, bz;
	};

	NkVector<Paire> vues;
	NkVector<NkEmId> loop;
	auto proche = [](float32 a, float32 b) {
		// Corps de la fonction locale.
		return (a - b) < 1e-4f && (b - a) < 1e-4f;
	};
	for (uint32 f = 0; f < (uint32)m.faces.Size(); ++f) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		const uint32 n = (uint32)loop.Size();
		for (uint32 k = 0; k < n; ++k) {
			NkVec3f A = m.verts[loop[k]].pos, B = m.verts[loop[(k + 1u) % n]].pos;
			// ordre canonique, sinon (A,B) et (B,A) compteraient deux fois
			if (B.x < A.x || (proche(B.x, A.x) && (B.y < A.y || (proche(B.y, A.y) && B.z < A.z)))) {
				const NkVec3f t = A;
				A = B;
				B = t;
			}
			bool deja = false;
			for (uint32 u = 0; u < (uint32)vues.Size() && !deja; ++u)
				deja = proche(vues[u].ax, A.x) && proche(vues[u].ay, A.y) && proche(vues[u].az, A.z) &&
					   proche(vues[u].bx, B.x) && proche(vues[u].by, B.y) && proche(vues[u].bz, B.z);
			if (!deja) {
				Paire p{A.x, A.y, A.z, B.x, B.y, B.z};
				vues.PushBack(p);
			}
		}
	}
	return (int32)vues.Size();
}

// Selectionne les sommets d'une face donnee par son centre, puis propage aux
// coincidents -- exactement ce que fait l'editeur au clic. On peut ensuite
// restreindre a un COIN ou a une ARETE de cette face.
static void XePrepare(NkEditMesh &m) {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
	m.SelectNone();
}

// Allume tous les sommets dont la POSITION est l'une de celles donnees (la
// propagation aux coincidents, faite a la main : un coin a trois copies).
static void XeSelPositions(NkEditMesh &m, const NkVec3f *pos, uint32 n) {
	NkVector<uint8> vs;
	vs.Resize(m.VertCount());
	for (uint32 i = 0; i < (uint32)vs.Size(); ++i)
		vs[i] = 0;
	for (uint32 i = 0; i < m.VertCount(); ++i)
		for (uint32 k = 0; k < n; ++k)
			if ((m.verts[i].pos - pos[k]).Len() < 1e-4f)
				vs[i] = 1;
	m.SetVertSelection(vs.Data(), (uint32)vs.Size());
}

static int32 SupprXeBattery() {
	const bool garde = (getenv("NK_DEL_KEEPSEL") != nullptr);
	printf("[xe] MUTATION NK_DEL_KEEPSEL : %s\n", garde ? "ACTIVE" : "inactive");
	// Le cube de MakeCube va de -0.5 a +0.5 : un COIN et une ARETE s'ecrivent donc
	// en clair, et ne sont pas des indices devines.
	const NkVec3f coin{0.5f, 0.5f, 0.5f};
	const NkVec3f areteA{0.5f, 0.5f, 0.5f}, areteB{-0.5f, 0.5f, 0.5f};

	// (z) LE ZERO : rien de selectionne -> les trois modes ne suppriment RIEN et
	//     rendent FAUX. Sans ce cas, « 3 » et « 4 » plus bas pourraient venir d'une
	//     suppression qui part toute seule.
	{
		NkEditMesh m;
		XePrepare(m);
		const bool a = m.DeleteSelectedVerts();
		const bool b = m.DeleteSelectedEdges();
		const bool c = m.DeleteSelectedFaces();
		printf("[xe] ZERO : rien de selectionne -> sommets=%d aretes=%d faces=%d, vivantes=%d\n", a ? 1 : 0, b ? 1 : 0,
			   c ? 1 : 0, IntFacesVivantes(m));
		IntVerdict("(z) sans selection, les 3 modes ne suppriment rien", 0, (a || b || c) ? 1 : 0);
		IntVerdict("(z) ... et le cube est intact", 6, IntFacesVivantes(m));
	}

	// (1) SOMMET : un coin est porte par 3 faces -> il en reste 3.
	{
		NkEditMesh m;
		XePrepare(m);
		XeSelPositions(m, &coin, 1);
		const int32 selAvant = SupSommetsSel(m);
		const bool ok = m.DeleteSelectedVerts();
		const int32 fv = IntFacesVivantes(m);
		const int32 ar = (int32)m.EdgeCount(), arRec = XeAretesUniquesDesFaces(m);
		printf("[xe] SOMMET : %d sommets retenus -> rendu=%d vivantes=%d aretes=%d "
			   "(recompte independant %d) selV=%d selE=%d selF=%d\n",
			   selAvant, ok ? 1 : 0, fv, ar, arRec, SupSommetsSel(m), SupAretesSel(m), SupFacesSel(m));
		IntDifferent("(1) ZERO : le coin etait bien selectionne AVANT", 0, selAvant);
		IntVerdict("(1a) supprimer un SOMMET retire ses 3 faces", 3, fv);
		IntVerdict("(1b) ... et l'operation rend VRAI", 1, ok ? 1 : 0);
		IntVerdict("(1c) les aretes de la cage = le recompte independant", arRec, ar);
		if (!garde) {
			IntVerdict("(1d) la selection est VIDE apres (sommets)", 0, SupSommetsSel(m));
			IntVerdict("(1e) la selection est VIDE apres (aretes)", 0, SupAretesSel(m));
			IntVerdict("(1f) la selection est VIDE apres (faces)", 0, SupFacesSel(m));
		}
	}

	// (2) ARETE : une arete est portee par 2 faces -> il en reste 4.
	{
		NkEditMesh m;
		XePrepare(m);
		const NkVec3f deux[2] = {areteA, areteB};
		XeSelPositions(m, deux, 2);
		const int32 selAvant = SupAretesSel(m);
		const bool ok = m.DeleteSelectedEdges();
		const int32 fv = IntFacesVivantes(m);
		const int32 ar = (int32)m.EdgeCount(), arRec = XeAretesUniquesDesFaces(m);
		printf("[xe] ARETE : %d aretes retenues -> rendu=%d vivantes=%d aretes=%d "
			   "(recompte independant %d) selV=%d selE=%d selF=%d\n",
			   selAvant, ok ? 1 : 0, fv, ar, arRec, SupSommetsSel(m), SupAretesSel(m), SupFacesSel(m));
		IntDifferent("(2) ZERO : l'arete etait bien selectionnee AVANT", 0, selAvant);
		IntVerdict("(2a) supprimer une ARETE retire ses 2 faces", 4, fv);
		IntVerdict("(2b) ... et l'operation rend VRAI", 1, ok ? 1 : 0);
		IntVerdict("(2c) les aretes de la cage = le recompte independant", arRec, ar);
		if (!garde) {
			IntVerdict("(2d) la selection est VIDE apres (sommets)", 0, SupSommetsSel(m));
			IntVerdict("(2e) la selection est VIDE apres (aretes)", 0, SupAretesSel(m));
			IntVerdict("(2f) la selection est VIDE apres (faces)", 0, SupFacesSel(m));
		}
	}

	// (3) LE NEGATIF QUI MONTRE QUE LES TROIS MODES SONT BIEN DISTINCTS.
	//     Sur la MEME selection -- les deux coins d'une arete -- les trois portes
	//     doivent rendre trois resultats DIFFERENTS : le mode FACE ne trouve aucune
	//     face entierement retenue (c'est le defaut d'origine, et il est ici le
	//     comportement correct), le mode ARETE en retire 2, le mode SOMMET en
	//     retire 4 (les 4 faces qui touchent l'un des deux coins).
	//     Sans ce cas, les trois portes pourraient etre trois noms de la meme chose.
	{
		const NkVec3f deux[2] = {areteA, areteB};
		NkEditMesh mf, me, mv;
		XePrepare(mf);
		XeSelPositions(mf, deux, 2);
		const bool okF = mf.DeleteSelectedFaces();
		XePrepare(me);
		XeSelPositions(me, deux, 2);
		(void)me.DeleteSelectedEdges();
		XePrepare(mv);
		XeSelPositions(mv, deux, 2);
		(void)mv.DeleteSelectedVerts();
		printf("[xe] MEME SELECTION, 3 portes : face -> %d (rendu=%d) · arete -> %d · sommet -> %d\n",
			   IntFacesVivantes(mf), okF ? 1 : 0, IntFacesVivantes(me), IntFacesVivantes(mv));
		IntVerdict("(3a) mode FACE : rien a supprimer, cube intact", 6, IntFacesVivantes(mf));
		IntVerdict("(3b) mode ARETE : 2 faces de moins", 4, IntFacesVivantes(me));
		IntVerdict("(3c) mode SOMMET : les 4 faces qui touchent un des 2 coins", 2, IntFacesVivantes(mv));
	}

	printf("[xe] %d echec(s)\n", gIntEchecs);
	return gIntEchecs ? 1 : 0;
}

// =============================================================================
//  --loi-bevel : MESURER LA LOI DE CROISSANCE DE `bevel`
// =============================================================================
//  ⚠️ POURQUOI ICI, ET PAS DANS LE MODELEUR. La boucle d'agent du 20/09 borne
//     ses pas avec un PLAFOND DE FACES, et ce plafond ne sait predire qu'UNE
//     loi : `subdivide`, x4^k (mesure du 17/09). Pour les quatre autres verbes
//     croissants, `NkIaPasSur` applique une regle du quart AVEUGLE, declaree
//     comme hypothese dans son en-tete. `bevel` a ete designe comme le plus
//     gros risque des quatre : le contrat autorise `segments` jusqu'a 16.
//     Or les compteurs du modeleur ne sont lisibles QUE si le VISEUR est en
//     mode Edition, etat qu'aucun crochet n'amorce. Ici, `NkEditMesh` se
//     manipule SANS viseur : la loi devient mesurable.
//
//  ⚠️ IL REND AVANT LES BATTERIES COMPAREES, comme `--intention`, et n'ecrit
//     AUCUNE ligne dans `editmesh_baseline.txt`. Ajouter une ligne a la
//     signature aurait fait rougir `--check` sur un maillage intact : *un banc
//     deja rouge ne protege plus personne.*
//
//  PLAN A DEUX FACTEURS, ECRIT AVANT DE LIRE LES CHIFFRES :
//    - le nombre d'aretes : cube, puis cube subdivise (davantage d'aretes) ;
//    - `segments` : 1, 2, 4, 8, 16. La largeur reste FIXE -- faire varier deux
//      choses a la fois ne rendrait aucune loi.
//  HYPOTHESE A REFUTER : les faces ajoutees valent ~ aretes x segments. Si le
//  rapport n'est pas STABLE sur les dix cas, la loi depend d'autre chose, et il
//  faut le DIRE plutot qu'ajuster une formule sur ses propres points.
static uint32 LoiBevelFacesVivantes(NkEditMesh &m) {
	uint32 n = 0;
	for (uint32 f = 0; f < m.FaceCount(); f++)
		if (m.faces[f].alive)
			++n;
	return n;
}

// ⚠️ LES SOMMETS **SOUDES**, ET LA DISTINCTION N'EST PAS UN DETAIL.
//    `m.VertCount()` rend les EMPLACEMENTS : 24 pour un cube (quatre coins par
//    face), pas 8. Or la loi de bevel a segments=1 s'ecrit `E + V`, et le V qui
//    la verifie est le V SOUDE -- c'est aussi celui que `Demo3DHostStats`
//    publie au modeleur (`Demo3D_VertSoudeCount`), donc celui que `NkIaPasSur`
//    recevra. Se tromper de V ici ferait une loi juste sur un compteur que
//    personne n'utilise.
//    ⚠️ ET J'AVAIS D'ABORD PRIS CE V DANS MA TETE. La loi `E + V` a ete
//       verifiee le 20/09 contre 8 et 26, deux nombres que j'avais DERIVES au
//       lieu de les LIRE. Ils etaient justes -- mais *une reference tiree de
//       l'esprit de celui qui mesure n'est pas une reference*. Cette fonction
//       les fait produire par l'instrument.
static uint32 LoiVertsSoudes(NkEditMesh &m) {
	NkVector<uint32> canon;
	m.BuildVertexMerge(canon);
	NkVector<uint8> vu;
	vu.Resize(m.VertCount());
	for (uint32 i = 0; i < m.VertCount(); i++)
		vu[i] = 0;
	NkVector<NkEmId> loop;
	uint32 n = 0;
	for (uint32 f = 0; f < m.FaceCount(); f++) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		for (uint32 k = 0; k < (uint32)loop.Size(); k++) {
			const uint32 c = canon[(uint32)loop[k]];
			if (!vu[c]) {
				vu[c] = 1;
				++n;
			}
		}
	}
	return n;
}

static int32 LoiBevel() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	printf("# loi de croissance de bevel -- faces VIVANTES avant/apres\n");
	printf("# %-10s %-9s %-7s %-7s %-8s %-9s %-11s %s\n", "maillage", "segments", "E_av", "V_av", "f_avant", "f_apres",
		   "ajoutees", "3*E*s | E+V");
	const int32 segs[5] = {1, 2, 4, 8, 16};
	for (int32 sub = 0; sub <= 1; ++sub) {
		for (int32 si = 0; si < 5; ++si) {
			NkEditMesh m;
			m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
			if (sub) {
				m.SelectAll();
				if (!m.SubdivideSelectedFaces()) {
					printf("  REFUS : la subdivision prealable a echoue\n");
					continue;
				}
			}
			m.SelectAll();
			const uint32 aretes = m.EdgeCount();
			const uint32 soudes = LoiVertsSoudes(m); // LU, plus derive de tete
			const uint32 f0 = LoiBevelFacesVivantes(m);
			NkBevelParams p;
			p.offset = 0.05f; // largeur FIXE : on ne fait varier que `segments`
			p.segments = segs[si];
			const bool ok = m.BevelSelected(p);
			// ⚠️ ON N'IMPRIME PAS DE RATIO QUAND L'OPERATION A ECHOUE : ce serait
			//    un chiffre juste sur une operation qui n'a pas eu lieu.
			if (!ok) {
				printf("  %-10s %-9d %-7u %-7u %-8u %-9s %-11s %s\n", sub ? "cube+sub" : "cube", segs[si], aretes,
					   soudes, f0, "REFUS", "-", "-");
				continue;
			}
			const uint32 f1 = LoiBevelFacesVivantes(m);
			const int32 ajout = (int32)f1 - (int32)f0;
			// LES DEUX LOIS CANDIDATES SONT VERIFIEES PAR L'INSTRUMENT, pas par moi :
			// chaque ligne dit elle-meme laquelle tombe juste.
			const int32 loiArrondi = 3 * (int32)aretes * segs[si];
			const int32 loiPlat = (int32)aretes + (int32)soudes;
			char verdict[32];
			snprintf(verdict, sizeof(verdict), "%s | %s", ajout == loiArrondi ? "OK" : "--",
					 ajout == loiPlat ? "OK" : "--");
			printf("  %-10s %-9d %-7u %-7u %-8u %-9u %-11d %s\n", sub ? "cube+sub" : "cube", segs[si], aretes, soudes,
				   f0, f1, ajout, verdict);
		}
	}
	printf("# Ratio STABLE sur les dix lignes  -> la loi est  aretes x segments.\n");
	printf("# Ratio qui DERIVE                 -> la loi depend d'autre chose, et la regle\n");
	printf("#   du quart doit RESTER dans NkIaPasSur jusqu'a ce qu'on sache de quoi.\n");
	return 0;
}

// =============================================================================
//  --loi-extrude : MESURER LES **DEUX** LOIS DE `extrude`
// =============================================================================
//  ⚠️ DEUX, PARCE QUE `NkExtrudeParams::individual` EST UN INTERRUPTEUR DE
//     TOPOLOGIE, pas un reglage de confort. L'en-tete de `NkEditMesh.h` le dit
//     lui-meme : `individual` « traite chaque face separement au lieu de la
//     region ». Une loi unique mentirait donc au milieu tout en ayant l'air
//     juste aux extremites -- le piege exact que `bevel` avait tendu avec ses
//     deux regimes, et qu'une seule formule aurait manque.
//
//  MEME PROTOCOLE QUE `--loi-bevel`, et c'est voulu : trois maillages (6, 24 et
//  96 faces, par subdivisions successives) x les deux valeurs du drapeau. Six
//  relevés. Il rend AVANT les batteries comparees et n'ecrit RIEN dans la
//  baseline.
//
//  ⚠️ CE QUE CE PROTOCOLE NE PEUT PAS ATTEINDRE, ET IL FAUT LE DIRE AVANT DE
//     LIRE LES CHIFFRES. `SelectAll` sur un maillage FERME donne une region
//     SANS BORD. Or le mode region ne fabrique sa bande que sur les aretes de
//     BORD de la selection. Ce protocole ne mesure donc PAS la loi du mode
//     region dans le cas qui compte -- une selection PARTIELLE, qui a un bord --
//     il en mesure le cas degenere. *Une mesure qui ne peut pas faire varier le
//     facteur decisif n'etablit pas la loi de ce facteur.*

// ── SELECTIONNER **UNE PARTIE** DES FACES ───────────────────────────────────
//  ⚠️ L'INSTRUMENT QUI MANQUAIT, ET TROIS LOIS EN DEPENDENT. Mesurer sur
//     `SelectAll` mesure un CAS PARTICULIER : celui ou la region n'a AUCUN bord
//     (maillage ferme) et ou la somme des valences vaut exactement 2E. Or c'est
//     le bord de la selection qui fait vivre `extrude:0`, et c'est la
//     divergence entre « 2E » et « somme des valences » qui separe les deux
//     lois candidates d'`extrude:1`. Sans selection partielle, les deux
//     s'accordent sur tout le jeu d'epreuve -- et *deux formules qui s'accordent
//     partout ne sont pas la meme loi : le jeu est trop pauvre pour les separer.*
//
//  COMMENT : une face est selectionnee quand TOUS ses sommets le sont
//  (`NkEditMesh::PolyFaceSelected`). On selectionne donc les sommets des `n`
//  premieres faces vivantes -- et comme un sommet est un COIN chez nous (24 pour
//  un cube, pas 8), les emplacements d'une face ne sont partages par aucune
//  autre : la selection est EXACTE, sans debordement sur les voisines.
//
//  Rend la somme des VALENCES des faces prises : c'est la grandeur que la loi
//  candidate met en jeu, et la LIRE ici evite de la deduire apres coup.
// ⚠️ `coincidents` — LA VARIANTE QUI MET L'INSTRUMENT A L'EPREUVE.
//    A false (historique) : on marque les COINS des faces choisies, et eux
//    seuls. A true : on marque aussi tous les coins a la MEME POSITION SOUDEE
//    (`BuildVertexMerge`), c'est-a-dire qu'on designe en identite soudee.
//    La difference n'est pas cosmetique : sur un cube, DEUX faces opposees
//    couvrent les 8 sommets soudes -- donc en variante soudee, choisir deux
//    faces opposees selectionne LES SIX. C'est exactement le +24 qu'`inset`
//    rendait deja, et c'est ce que cette variante doit trancher.
static uint32 LoiSelectionnerFaces(NkEditMesh &m, uint32 n, uint32 *outFacesPrises, bool coincidents = false) {
	m.SelectNone();
	NkVector<NkEmId> loop;
	uint32 prises = 0, valences = 0;
	NkVector<uint32> canon;
	NkVector<uint8> marque;
	if (coincidents) {
		m.BuildVertexMerge(canon);
		marque.Resize(m.VertCount());
		for (uint32 i = 0; i < m.VertCount(); i++)
			marque[i] = 0;
	}
	for (uint32 f = 0; f < m.FaceCount() && prises < n; f++) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		for (uint32 k = 0; k < (uint32)loop.Size(); k++) {
			const uint32 vi = (uint32)loop[k];
			m.verts[vi].sel = 1;
			if (coincidents)
				marque[canon[vi]] = 1;
		}
		valences += (uint32)loop.Size();
		++prises;
	}
	if (coincidents)
		for (uint32 i = 0; i < m.VertCount(); i++)
			if (marque[canon[i]])
				m.verts[i].sel = 1;
	if (outFacesPrises)
		*outFacesPrises = prises;
	return valences;
}

// =============================================================================
//  --loi-inset : `inset`, ET LA CONTRE-EPREUVE DE MA PROPRE LOI D'`extrude`
// =============================================================================
//  ⚠️ CE BANC COMMENCE PAR M'ACCUSER. J'ai livre la loi d'`extrude:1` --
//     « faces ajoutees = somme des valences » -- « etablie sur 8 cas ». Or mes
//     huit maillages etaient TOUT-QUADS, et sur des quads
//         somme des valences == 4 x (nombre de faces selectionnees)
//     Les deux formules sont donc INDISCERNABLES sur tout mon jeu d'epreuve :
//     exactement le defaut que je venais de reprocher a `2 x E`. J'avais ecarte
//     « 4 x F » par un RAISONNEMENT sur les n-gones, jamais par une mesure.
//
//     LE SEPARATEUR : `BuildFromIndexed(..., quadify=false)` rend le MEME cube
//     en 12 TRIANGLES (valence 3). « Somme des valences » predit alors +3 par
//     face, « 4 x F » predit +4. Elles divergent la, et nulle part ailleurs.
//     Attendus ecrits AVANT la mesure : `clbr_INSET_ATTENDUS.md`.
//
//  TROIS AXES, pour que chaque paire de candidates se separe quelque part :
//  topologie (quad / triangule), selection (1, 2, 3, toutes -- partielle
//  D'EMBLEE, jamais `SelectAll` seul), drapeau `individual`. Plus `depth` sur un
//  cas, parce que « la profondeur ne change pas les comptes » est une
//  supposition que je refuse de garder sans l'eprouver.
static void LoiInsetLigne(const char *op, bool triangule, int32 indiv, uint32 nDemande, const NkVector<NkVertex3D> &v,
						  const NkVector<uint32> &idx, float32 depth) {
	NkEditMesh m;
	m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), !triangule);
	uint32 prises = 0;
	const uint32 valences = LoiSelectionnerFaces(m, nDemande == 0u ? 0xFFFFFFFFu : nDemande, &prises);
	const uint32 e0 = m.EdgeCount();
	const uint32 f0 = LoiBevelFacesVivantes(m);
	bool ok = false;
	if (op[0] == 'i') {
		NkInsetParams p;
		p.individual = (indiv != 0);
		p.depth = depth;
		ok = m.InsetSelectedFaces(p);
	} else {
		NkExtrudeParams p;
		p.individual = (indiv != 0);
		ok = m.ExtrudeSelectedFaces(p);
	}
	if (!ok) {
		printf("  %-8s %-10s %-6d %-7u %-9u %-7u %-8u %-9s %s\n", op, triangule ? "triangule" : "quad", indiv, prises,
			   valences, e0, f0, "REFUS", "-");
		return;
	}
	const uint32 f1 = LoiBevelFacesVivantes(m);
	const int32 ajout = (int32)f1 - (int32)f0;
	// LES TROIS CANDIDATES SONT JUGEES PAR L'INSTRUMENT, ligne par ligne : je ne
	// veux pas etre celui qui decide laquelle tombe juste.
	char verdict[48];
	snprintf(verdict, sizeof(verdict), "A:%s C:%s B:%s", ajout == (int32)valences ? "OK" : "--",
			 ajout == 4 * (int32)prises ? "OK" : "--", ajout == 2 * (int32)e0 ? "OK" : "--");
	printf("  %-8s %-10s %-6d %-7u %-9u %-7u %-8u %-9d %s\n", op, triangule ? "triangule" : "quad", indiv, prises,
		   valences, e0, f0, ajout, verdict);
}

// =============================================================================
//  --loi-instrument : EPROUVER L'AIDE DE SELECTION AVANT DE S'EN RESERVIR
// =============================================================================
//  ⚠️ UN DOUTE SUR L'INSTRUMENT RETROAGIT SUR SES MESURES PASSEES, pas
//     seulement sur la prochaine. `inset` traite tout le cube quand on lui
//     designe deux faces ; `extrude`, sur la MEME selection, n'en traite que
//     deux. L'un des deux se trompe -- ou c'est mon aide qui sous-marque.
//     Tant que ce n'est pas tranche, toute loi mesuree avec elle est suspecte,
//     Y COMPRIS celles deja livrees.
//  Attendus et prediction ecrits AVANT : `clbr_INSTRUMENT_ATTENDUS.md`.
//
//  ═══════════════════════════════════════════════════════════════════════════
//  ⚠️⚠️ CE BANC EXERCE LE CHEMIN DE REPLI, ET **PAS** CELUI DE L'APPLICATION.
//  ═══════════════════════════════════════════════════════════════════════════
//  Etabli le 20/09 en LISANT le code, apres avoir publie une conclusion trop
//  large qu'il faut corriger ici meme.
//
//  Les deux operations choisissent leurs faces en DEUX temps :
//    1. l'INTENTION DE FACE, si `RefreshFaceSel()` la declare a jour
//       (`faceSelPorte` pose par `SetFaceSelection`, et selection de sommets
//       inchangee depuis la photo). Les deux lisent alors `fm[f].sel` : elles
//       sont D'ACCORD, et c'est le chemin de l'application.
//    2. le REPLI sinon -- et c'est LA qu'elles divergent :
//         `ExtrudeSelectedFaces` -> `PolyFaceSelected(fv, s, e)` sur les
//            polygones bruts, donc sur les COINS ;
//         `InsetSelectedFaces`   -> `vsel[fv[k]]` sur les polygones SOUDES
//            (`EM_ToWeldedPolygons`), donc sur l'identite soudee.
//       Sur un cube, deux faces opposees couvrent les 8 sommets soudes : le
//       repli soude en designe donc SIX. D'ou le +24.
//
//  ⚠️ CE BANC NE POSE AUCUNE INTENTION DE FACE (il ecrit `verts[].sel` a la
//     main) : il tombe TOUJOURS dans le repli. NKCraft, lui, appelle
//     `SetFaceSelection` -- et le commentaire de `NkDemo3D.cpp` porte, mot pour
//     mot, le defaut que je croyais decouvrir : « Sans cette ligne, l'ecran
//     disait 2 et l'extrusion en prenait 6 ». **Il a deja ete trouve et corrige
//     dans l'application, et ce banc ne l'atteint pas.**
//
//  CE QUI RESTE VRAI : les deux REPLIS se contredisent, et tout appelant qui ne
//  pose pas d'intention de face en herite. CE QUI ETAIT FAUX : en conclure que
//  l'utilisateur voit son cube entier traite. Il ne le voit pas.
static void LoiInstrLigne(const char *op, bool soude, uint32 n, const NkVector<NkVertex3D> &v,
						  const NkVector<uint32> &idx) {
	NkEditMesh m;
	m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
	uint32 prises = 0;
	const uint32 val = LoiSelectionnerFaces(m, n, &prises, soude);
	// COMBIEN DE FACES L'OPERATION VA-T-ELLE REELLEMENT VOIR ? On le compte nous
	// memes, avec la meme regle que le moteur (`PolyFaceSelected` : toutes les
	// aretes du tour selectionnees) -- sinon on lirait le resultat sans savoir
	// sur quoi il a porte.
	uint32 vues = 0;
	NkVector<NkEmId> loop;
	for (uint32 f = 0; f < m.FaceCount(); f++) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		bool toutes = loop.Size() > 0;
		for (uint32 k = 0; k < (uint32)loop.Size() && toutes; k++)
			if (!m.verts[(uint32)loop[k]].sel)
				toutes = false;
		if (toutes)
			++vues;
	}
	const uint32 f0 = LoiBevelFacesVivantes(m);
	bool ok = false;
	if (op[0] == 'i') {
		NkInsetParams p;
		p.individual = true;
		ok = m.InsetSelectedFaces(p);
	} else {
		NkExtrudeParams p;
		p.individual = true;
		ok = m.ExtrudeSelectedFaces(p);
	}
	const uint32 f1 = ok ? LoiBevelFacesVivantes(m) : f0;
	char ajout[24];
	if (ok)
		snprintf(ajout, sizeof(ajout), "%+d", (int)f1 - (int)f0);
	else
		snprintf(ajout, sizeof(ajout), "REFUS");
	printf("  %-8s %-9s %-9u %-9u %-9u %-8u %s\n", op, soude ? "SOUDE" : "coins", prises, vues, val, f0, ajout);
}

static int32 LoiInstrument() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	printf("# l'aide de selection, mise a l'epreuve\n");
	printf("# `vues` = faces que le moteur verra selectionnees (regle PolyFaceSelected)\n");
	printf("# %-8s %-9s %-9s %-9s %-9s %-8s %s\n", "op", "variante", "demandees", "vues", "valences", "f_avant",
		   "ajoutees");
	for (int32 soude = 0; soude <= 1; ++soude) {
		for (uint32 n = 1; n <= 3; ++n) {
			LoiInstrLigne("extrude", soude != 0, n, v, idx);
			LoiInstrLigne("inset", soude != 0, n, v, idx);
		}
	}
	printf("# ⚠️ POINT D'ANCRAGE : les lignes a `demandees=1` doivent rendre `vues=1`\n");
	printf("#   et +4, dans LES DEUX variantes. Si elles bougent, le correctif a\n");
	printf("#   casse autre chose et le reste de la course ne vaut rien.\n");
	// ⚠️ NOMMER LA DIVERGENCE POUR QU'ELLE NE SE FASSE PAS « REPARER ».
	//    La ligne `coins / 2 faces`, ou inset rend +24 et extrude +8, N'EST PAS
	//    UN ECHEC DE CE BANC : c'est le constat qu'il est venu chercher, et il
	//    est ATTENDU tel quel. Sans cette phrase, quelqu'un finira par
	//    « corriger » le banc pour faire coincider les deux colonnes -- et
	//    effacera le seul endroit qui garde la trace du desaccord.
	printf("# ✔ DIVERGENCE DECLAREE, PAS UN ECHEC : en variante `coins`, inset lit\n");
	printf("#   l'identite SOUDEE et extrude lit les COINS. +24 contre +8 sur deux\n");
	printf("#   faces est le resultat ATTENDU de ce banc, pas un defaut a faire\n");
	printf("#   disparaitre. Elle est DORMANTE : l'application pose une intention\n");
	printf("#   de face (SetFaceSelection) et n'emprunte pas ce repli. Les deux\n");
	printf("#   sites portent la meme note dans NkEditMesh.cpp.\n");
	return 0;
}

// =============================================================================
//  --loi-loopcut : LA LOI, SOUS UNE BORNE DE VALIDITE POSEE AVANT
// =============================================================================
//  ⚠️ QUELLE EPREUVE : `LoopCutFromSelectedEdge` part d'une ARETE selectionnee.
//     On marque les deux sommets d'une arete A LA MAIN, sans poser d'intention :
//     c'est le chemin de REPLI. **Aucune conclusion de ce banc ne porte sur ce
//     que voit Rodolf** tant qu'on n'a pas verifie comment NKCraft designe
//     son arete. C'est la faute commise sur `inset` -- un vrai desaccord attribue
//     a un chemin que le produit n'emprunte pas.
//
//  ⚠️ BORNE DE VALIDITE (antecedent : arete degeneree au glissement 0,999, avec
//     V-E+F = -10 et 4 aretes non-manifold). `slide = 0` UNIQUEMENT, et chaque
//     relevé publie **V-E+F** et **NonManifoldEdgeCount()**. Un relevé dont
//     Euler n'est pas 2 (cube ferme, genre 0) ou dont le non-manifold n'est pas
//     0 est ECARTE ET DIT -- jamais moyenne, jamais utilise pour ajuster.
//     Euler juge la topologie SANS attendu dicte par moi : c'est un theoreme.
//
//  ⚠️ ET LE CUBE SEUL NE SEPARE RIEN : une boucle y traverse 4 faces, ce qui
//     rend « n x faces de la boucle », « n x 4 » et parfois « n x F »
//     indiscernables. Le cube SUBDIVISE est au plan d'emblee -- le piege a deja
//     ete paye deux fois aujourd'hui.

// ── LES GRANDEURS DU **SOUS-ENSEMBLE** ──────────────────────────────────────
//  ⚠️ TOUT L'ENJEU DE LA COURSE « REGIME REEL ». Mes cinq lois ont ete mesurees
//     sur `SelectAll`, ou les grandeurs du MAILLAGE et celles de la SELECTION
//     coincident. Elles cessent de coincider des que la selection est partielle
//     -- et c'est le regime dans lequel la garde sert.
//     Une ARETE est selectionnee quand ses DEUX sommets le sont (meme regle que
//     `PolyFaceSelected` pour une face) ; un sommet SOUDE ne compte qu'une fois.
static void LoiSousEnsemble(NkEditMesh &m, uint32 *outF, uint32 *outE, uint32 *outV) {
	NkVector<uint32> canon;
	m.BuildVertexMerge(canon);
	NkVector<NkEmId> loop;
	uint32 nf = 0;
	NkVector<uint8> vvu;
	vvu.Resize(m.VertCount());
	for (uint32 i = 0; i < m.VertCount(); i++)
		vvu[i] = 0;
	NkHashMap<uint64, uint32> aretes;
	for (uint32 f = 0; f < m.FaceCount(); f++) {
		if (!m.faces[f].alive)
			continue;
		loop.Clear();
		m.GetFaceVerts((NkEmId)f, loop);
		const uint32 n = (uint32)loop.Size();
		bool toutes = n > 0;
		for (uint32 k = 0; k < n && toutes; k++)
			if (!m.verts[(uint32)loop[k]].sel)
				toutes = false;
		if (toutes)
			++nf;
		for (uint32 k = 0; k < n; k++) {
			const uint32 a = (uint32)loop[k], b = (uint32)loop[(k + 1) % n];
			if (!m.verts[a].sel || !m.verts[b].sel)
				continue;
			uint32 ca = canon[a], cb = canon[b];
			if (ca > cb) {
				const uint32 t = ca;
				ca = cb;
				cb = t;
			}
			aretes[((uint64)ca << 32) | (uint64)cb] = 1u;
			vvu[ca] = 1;
			vvu[cb] = 1;
		}
	}
	uint32 nv = 0;
	for (uint32 i = 0; i < (uint32)vvu.Size(); i++)
		if (vvu[i])
			++nv;
	if (outF)
		*outF = nf;
	if (outE)
		*outE = (uint32)aretes.Size();
	if (outV)
		*outV = nv;
}

// =============================================================================
//  --loi-regime : LES CINQ LOIS DANS LE REGIME OU ELLES SERVENT
// =============================================================================
//  ⚠️ POURQUOI CETTE COURSE EXISTE. L'application a rendu `subdivide : 6 -> 9`
//     la ou ma loi annoncait 6 -> 24. Elle avait `selection=4` en masque SOMMET,
//     soit UNE face entiere d'un cube -- et 6 - 1 + 4 = 9. Mes lois ne sont pas
//     fausses : elles sont ecrites avec les grandeurs du MAILLAGE alors qu'elles
//     portent sur la SELECTION. Sur `SelectAll` les deux coincident, et c'est
//     tout ce que j'avais mesure.
//  ⚠️ LE NEGATIF DE LA COURSE : `extrude:1` (deja ecrite sur le sous-ensemble)
//     et `loopcut` (pilotee par UNE arete) ne DOIVENT PAS bouger. S'ils se
//     decalent aussi, la these est fausse et il faut chercher ailleurs.
//     *Une course ou tout bouge n'explique rien.*
static int32 LoiRegime() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	printf("# les cinq lois en selection PARTIELLE -- grandeurs du SOUS-ENSEMBLE\n");
	printf("# %-12s %-6s %-6s %-6s %-6s %-8s %-9s %-9s %s\n", "verbe", "n_sel", "Fsel", "Esel", "Vsel", "f_avant",
		   "ajoutees", "attendu", "verdict");
	const uint32 ns[3] = {1u, 2u, 6u};
	for (int32 k = 0; k < 3; ++k) {
		for (int32 op = 0; op < 5; ++op) {
			NkEditMesh m;
			m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
			uint32 prises = 0;
			(void)LoiSelectionnerFaces(m, ns[k], &prises);
			uint32 fs = 0, es = 0, vs = 0;
			LoiSousEnsemble(m, &fs, &es, &vs);
			const uint32 f0 = LoiBevelFacesVivantes(m);
			bool ok = false;
			const char *nom = "?";
			int32 attendu = 0;
			if (op == 0) { // subdivide : 3 x Fsel (une face devient quatre)
				nom = "subdivide";
				attendu = 3 * (int32)fs;
				ok = m.SubdivideSelectedFaces();
			} else if (op == 1) { // bevel s=1 : Esel + Vsel
				nom = "bevel:s1";
				attendu = (int32)es + (int32)vs;
				NkBevelParams p;
				p.offset = 0.05f;
				p.segments = 1;
				ok = m.BevelSelected(p);
			} else if (op == 2) { // bevel s=4 : 3 x Esel x s
				nom = "bevel:s4";
				attendu = 3 * (int32)es * 4;
				NkBevelParams p;
				p.offset = 0.05f;
				p.segments = 4;
				ok = m.BevelSelected(p);
			} else if (op == 3) { // extrude:1 : valences des faces selectionnees
				nom = "extrude:1";
				attendu = 4 * (int32)fs; // quads : valence 4
				NkExtrudeParams p;
				p.individual = true;
				ok = m.ExtrudeSelectedFaces(p);
			} else { // loopcut : pilote par UNE arete, independant de n_sel
				nom = "loopcut:1";
				attendu = 4; // boucle du cube = 4 faces, n=1
				NkLoopCutParams p;
				p.cuts = 1;
				p.slide = 0.f;
				ok = m.LoopCutFromSelectedEdge(p);
			}
			if (!ok) {
				printf("  %-12s %-6u %-6u %-6u %-6u %-8u %-9s %-9d %s\n", nom, prises, fs, es, vs, f0, "REFUS", attendu,
					   "-");
				continue;
			}
			const uint32 f1 = LoiBevelFacesVivantes(m);
			const int32 ajout = (int32)f1 - (int32)f0;
			printf("  %-12s %-6u %-6u %-6u %-6u %-8u %-9d %-9d %s\n", nom, prises, fs, es, vs, f0, ajout, attendu,
				   ajout == attendu ? "OK" : "ECART");
		}
	}
	printf("# ⚠️ `extrude:1` et `loopcut` sont le NEGATIF : ils ne doivent PAS se\n");
	printf("#   decaler. S'ils se decalent aussi, la these « les lois du maillage\n");
	printf("#   passent au sous-ensemble » est fausse et il faut chercher ailleurs.\n");
	return 0;
}

static int32 LoiLoopcut() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	printf("# loi de loopcut -- slide=0, et chaque releve publie sa validite\n");
	printf("# %-10s %-6s %-7s %-7s %-7s %-8s %-9s %-7s %-9s %s\n", "maillage", "cuts", "V_av", "E_av", "F_av",
		   "F_apres", "ajoutees", "Euler", "nonmanif", "valide");
	for (int32 sub = 0; sub <= 1; ++sub) {
		const int32 cuts[4] = {1, 2, 3, 5};
		for (int32 k = 0; k < 4; ++k) {
			NkEditMesh m;
			m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
			if (sub) {
				m.SelectAll();
				if (!m.SubdivideSelectedFaces())
					continue;
			}
			// UNE SEULE ARETE : les deux sommets du premier tour de la face 0.
			m.SelectNone();
			NkVector<NkEmId> loop;
			m.GetFaceVerts((NkEmId)0, loop);
			if (loop.Size() < 2)
				continue;
			m.verts[(uint32)loop[0]].sel = 1;
			m.verts[(uint32)loop[1]].sel = 1;
			const uint32 v0 = LoiVertsSoudes(m), e0 = m.EdgeCount(), f0 = LoiBevelFacesVivantes(m);
			NkLoopCutParams p;
			p.cuts = cuts[k];
			p.slide = 0.f; // BORNE DE VALIDITE : jamais autre chose ici
			const bool ok = m.LoopCutFromSelectedEdge(p);
			if (!ok) {
				printf("  %-10s %-6d %-7u %-7u %-7u %-8s %-9s %-7s %-9s %s\n", sub ? "cube+sub" : "cube", cuts[k], v0,
					   e0, f0, "REFUS", "-", "-", "-", "-");
				continue;
			}
			const uint32 v1 = LoiVertsSoudes(m), e1 = m.EdgeCount(), f1 = LoiBevelFacesVivantes(m);
			const int32 euler = (int32)v1 - (int32)e1 + (int32)f1;
			const uint32 nm = m.NonManifoldEdgeCount();
			const bool valide = (euler == 2) && (nm == 0u);
			printf("  %-10s %-6d %-7u %-7u %-7u %-8u %-9d %-7d %-9u %s\n", sub ? "cube+sub" : "cube", cuts[k], v0, e0,
				   f0, f1, (int)f1 - (int)f0, euler, nm, valide ? "oui" : "NON -> ECARTE");
		}
	}
	printf("# ⚠️ Tout relevé marque ECARTE ne compte pas : il mesure une\n");
	printf("#   degenerescence, pas la loi. Il est DIT, jamais moyenne.\n");
	printf("# ⚠️ Et « faces de la boucle » n'est PAS une grandeur que l'hote publie :\n");
	printf("#   une loi juste ecrite avec elle serait INUTILISABLE pour la garde.\n");
	return 0;
}

static int32 LoiInset() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	printf("# inset, et la CONTRE-EPREUVE d'extrude sur maillage TRIANGULE\n");
	printf("# A = somme des valences | C = 4 x nb faces | B = 2 x E\n");
	printf("# %-8s %-10s %-6s %-7s %-9s %-7s %-8s %-9s %s\n", "op", "topo", "indiv", "n_faces", "valences", "E_av",
		   "f_avant", "ajoutees", "verdicts");
	const uint32 ns[4] = {1u, 2u, 3u, 0u}; // 0 = toutes les faces
	for (int32 tri = 0; tri <= 1; ++tri)
		for (int32 indiv = 1; indiv >= 0; --indiv)
			for (int32 k = 0; k < 4; ++k)
				LoiInsetLigne("inset", tri != 0, indiv, ns[k], v, idx, 0.f);
	printf("# -- LA CONTRE-EPREUVE : extrude:1 sur les memes topologies --\n");
	for (int32 tri = 0; tri <= 1; ++tri)
		for (int32 k = 0; k < 4; ++k)
			LoiInsetLigne("extrude", tri != 0, 1, ns[k], v, idx, 0.f);
	printf("# -- `depth` change-t-il les COMPTES ? (supposition mise a l'epreuve) --\n");
	LoiInsetLigne("inset", false, 1, 1u, v, idx, 0.f);
	LoiInsetLigne("inset", false, 1, 1u, v, idx, 0.5f);
	printf("# Si A est OK partout et C fausse sur `triangule` : la loi est la somme\n");
	printf("#   des valences, et ma livraison d'extrude tient. Si C gagne sur\n");
	printf("#   triangule : j'ai livre une conviction, et je dois la corriger.\n");
	return 0;
}

static int32 LoiExtrude() {
	NkVector<NkVertex3D> v;
	NkVector<uint32> idx;
	MakeCube(v, idx);
	printf("# lois de croissance de extrude -- faces VIVANTES avant/apres\n");
	printf("# %-10s %-11s %-7s %-7s %-7s %-8s %-9s %s\n", "maillage", "individual", "F_av", "E_av", "V_av", "F_apres",
		   "ajoutees", "ajoutees/F_av");
	for (int32 indiv = 0; indiv <= 1; ++indiv) {
		for (int32 sub = 0; sub <= 2; ++sub) {
			const char *nom = (sub == 0) ? "cube" : (sub == 1) ? "cube+sub" : "cube+sub2";
			NkEditMesh m;
			m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
			bool prealableOk = true;
			for (int32 k = 0; k < sub && prealableOk; ++k) {
				m.SelectAll();
				prealableOk = m.SubdivideSelectedFaces();
			}
			if (!prealableOk) {
				printf("  REFUS : la subdivision prealable a echoue (%s)\n", nom);
				continue;
			}
			m.SelectAll();
			// MEME COMPTEUR QUE bevel : une source, deux lecteurs.
			const uint32 f0 = LoiBevelFacesVivantes(m);
			const uint32 e0 = m.EdgeCount();
			const uint32 v0 = m.VertCount();
			NkExtrudeParams p;
			p.individual = (indiv != 0);
			const bool ok = m.ExtrudeSelectedFaces(p);
			if (!ok) {
				printf("  %-10s %-11d %-7u %-7u %-7u %-8s %-9s %s\n", nom, indiv, f0, e0, v0, "REFUS", "-", "-");
				continue;
			}
			const uint32 f1 = LoiBevelFacesVivantes(m);
			const double ratio = f0 > 0 ? ((double)f1 - (double)f0) / (double)f0 : 0.0;
			printf("  %-10s %-11d %-7u %-7u %-7u %-8u %-9d %.3f\n", nom, indiv, f0, e0, v0, f1, (int)f1 - (int)f0,
				   ratio);
		}
	}
	printf("# Ratio STABLE dans une colonne `individual` -> loi proportionnelle a F.\n");
	printf("# ⚠️ Le mode region (individual=0) est mesure ICI SANS BORD de selection :\n");
	printf("#   ce n'est pas son cas d'usage, et le chiffre ne doit pas voyager sans\n");
	printf("#   cette condition.\n");

	// ═══════════════════════════════════════════════════════════════════════
	//  LE CAS QUI SEPARE : SELECTION **PARTIELLE**
	// ═══════════════════════════════════════════════════════════════════════
	//  ⚠️ C'EST LA SEULE EPREUVE QUI DISTINGUE LES DEUX LOIS CANDIDATES
	//     d'`extrude:1`. Sur `SelectAll` d'un maillage ferme, `2 x E` et
	//     « somme des valences » donnent le MEME nombre -- elles sont
	//     indiscernables. Ici la selection ne prend que `n` faces : la somme des
	//     valences suit `n`, `2E` ne bouge pas. **Le desaccord est le verdict.**
	//     Jusqu'a present j'avais la bonne des deux PAR RAISONNEMENT ; cette
	//     section la met a l'epreuve.
	printf("\n# extrude sur selection PARTIELLE -- le cas qui SEPARE, et celui qui\n");
	printf("# rend enfin le mode REGION mesurable (une region partielle A un bord).\n");
	printf("# %-6s %-10s %-7s %-9s %-7s %-8s %-9s %-11s %s\n", "indiv", "maillage", "n_faces", "valences", "E_av",
		   "f_avant", "f_apres", "ajoutees", "valences | 2*E");
	for (int32 indiv = 1; indiv >= 0; --indiv) {
		for (int32 sub = 0; sub <= 1; ++sub) {
			const uint32 ns[4] = {1u, 2u, 3u, 6u};
			for (int32 k = 0; k < 4; ++k) {
				NkEditMesh m;
				m.BuildFromIndexed(v.Data(), (uint32)v.Size(), idx.Data(), (uint32)idx.Size(), true);
				if (sub) {
					m.SelectAll();
					if (!m.SubdivideSelectedFaces())
						continue;
				}
				uint32 prises = 0;
				const uint32 valences = LoiSelectionnerFaces(m, ns[k], &prises);
				const uint32 e0 = m.EdgeCount();
				const uint32 f0 = LoiBevelFacesVivantes(m);
				NkExtrudeParams p;
				p.individual = (indiv != 0);
				const bool ok = m.ExtrudeSelectedFaces(p);
				if (!ok) {
					printf("  %-6d %-10s %-7u %-9u %-7u %-8u %-9s %-11s %s\n", indiv, sub ? "cube+sub" : "cube", prises,
						   valences, e0, f0, "REFUS", "-", "-");
					continue;
				}
				const uint32 f1 = LoiBevelFacesVivantes(m);
				const int32 ajout = (int32)f1 - (int32)f0;
				char verdict[32];
				snprintf(verdict, sizeof(verdict), "%s | %s", ajout == (int32)valences ? "OK" : "--",
						 ajout == 2 * (int32)e0 ? "OK" : "--");
				printf("  %-6d %-10s %-7u %-9u %-7u %-8u %-9u %-11d %s\n", indiv, sub ? "cube+sub" : "cube", prises,
					   valences, e0, f0, f1, ajout, verdict);
			}
		}
	}
	printf("# Si « valences » gagne et « 2*E » perd : la loi est la somme des valences,\n");
	printf("#   et `2E` n'en est que la valeur au cas TOUT-SELECTIONNE -- donc une\n");
	printf("#   SURESTIMATION sur selection partielle, ce qui est le bon sens pour une\n");
	printf("#   garde. Si les deux perdent, aucune des deux n'est la loi.\n");
	return 0;
}

int main(int argc, char **argv) {
	// ANCRE : resolue AVANT toute mesure (cf. Applications/Common/NkBenchRoot.h).
	// C'est elle qui porte les ressources ET la reference (cf. CheminRessource).
	NkBenchRootInit(argc, argv);
	if (!NkBenchRootFound()) {
		// Pas de repli : un banc qui ne sait pas ou est le depot mesurerait des
		// fichiers absents et le dirait comme s'il mesurait le moteur.
		NkLog::Instance().Error("ECHEC : racine du depot introuvable (marqueur 'Nkentseu.jenga') ni depuis le "
								"repertoire courant ni depuis {0}",
								NkBenchArgv0());
		return 3;
	}

	// Les bancs du lot P1 (NkBenchVolumes.h) : des modes a part, qui ne posent AUCUNE ligne dans la signature,
	// donc `--check` reste octet pour octet ce qu'il etait.
	for (int32 i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "--volumes-implicites") == 0) {
			return NkBenchImplicitVolumeRun();
		}
		if (strcmp(argv[i], "--tube-anneaux") == 0) {
			return NkBenchRingTubeRun();
		}
		if (strcmp(argv[i], "--mannequin") == 0) {
			return NkBenchMannequinExport(i + 1 < argc ? argv[i + 1] : nullptr, i + 2 < argc ? argv[i + 2] : nullptr);
		}
	}

	for (int32 i = 1; i < argc; ++i)
		if (strcmp(argv[i], "--famille-obj") == 0)
			return FamilleVersObj(argc, argv);
	for (int32 i = 1; i < argc; ++i)
		if (strcmp(argv[i], "--famille-balayage") == 0)
			return FamilleBalayage(argc, argv);

	bool baseline = false, check = false, perf = false, intention = false;
	bool suppression = false;
	bool annulation = false;
	bool supprXe = false;
	bool loiBevel = false;
	bool loiExtrude = false;
	bool loiInset = false;
	bool loiInstr = false;
	bool loiLoopcut = false;
	bool loiRegime = false;
	for (int32 i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--loi-bevel") == 0)
			loiBevel = true;
		else if (strcmp(argv[i], "--loi-extrude") == 0)
			loiExtrude = true;
		else if (strcmp(argv[i], "--loi-inset") == 0)
			loiInset = true;
		else if (strcmp(argv[i], "--loi-instrument") == 0)
			loiInstr = true;
		else if (strcmp(argv[i], "--loi-loopcut") == 0)
			loiLoopcut = true;
		else if (strcmp(argv[i], "--loi-regime") == 0)
			loiRegime = true;
		else if (strcmp(argv[i], "--baseline") == 0)
			baseline = true;
		else if (strcmp(argv[i], "--check") == 0)
			check = true;
		else if (strcmp(argv[i], "--perf") == 0)
			perf = true;
		else if (strcmp(argv[i], "--intention") == 0)
			intention = true;
		else if (strcmp(argv[i], "--suppression") == 0)
			suppression = true;
		else if (strcmp(argv[i], "--annulation") == 0)
			annulation = true;
		else if (strcmp(argv[i], "--suppr-xe") == 0)
			supprXe = true;
	}
	// ⚠️ AVANT LES BATTERIES COMPAREES, comme `--intention` : cette mesure ne
	//    pose AUCUNE ligne dans la signature, donc `--check` reste octet pour
	//    octet ce qu'il etait.
	if (loiBevel)
		return LoiBevel();
	if (loiExtrude)
		return LoiExtrude();
	if (loiInset)
		return LoiInset();
	if (loiInstr)
		return LoiInstrument();
	if (loiLoopcut)
		return LoiLoopcut();
	if (loiRegime)
		return LoiRegime();
	// --intention rend AVANT les batteries comparees : il ne pose aucune ligne dans
	// gLines, donc ne peut ni perimer ni masquer la reference de --check.
	if (intention)
		return IntentionBattery();
	// MEME RAISON QUE --intention : cette batterie n'ecrit aucune ligne dans
	// `gLines`, donc elle ne peut ni perimer ni masquer la reference de --check.
	if (suppression)
		return SuppressionBattery();
	if (annulation)
		return AnnulationBattery();
	if (supprXe)
		return SupprXeBattery();

	Battery();
	WireBattery();
	MergeBattery();
	ExtrudeBattery();
	Lot5Battery();
	// AJOUTEE EN FIN : les 52 lignes precedentes gardent leur numero, donc une
	// divergence ancienne reste comparable ligne a ligne avec l'ancienne reference.
	SelOrderBattery();
	Bmesh2Battery();
	SnapBattery();
	CatmullBattery();
	ModStackBattery();
	ModsBattery();
	ShortcutBattery();
	AnalysisBattery();
	GraphBattery();
	GraphIOBattery();
	GraphDocBattery();
	GraphIfaceBattery();
	DecimateBattery();
	RetopoBattery();
	ThemeBattery();
	// AJOUTEE EN FIN, pour la meme raison que SelOrderBattery : les lignes
	// precedentes gardent leur numero, donc la reference reste comparable.
	LinkedBattery();
	// AJOUTEE EN FIN, meme raison : les 169 lignes precedentes gardent leur
	// numero, donc `--check` compare toujours l'ancien perimetre a l'identique.
	MaterialBattery();
	// AJOUTEE EN FIN, meme raison : les 181 lignes precedentes gardent leur numero.
	HistoryBattery();
	// AJOUTEE EN FIN, meme raison : les 188 lignes precedentes gardent leur numero.
	SixOpsBattery();
	// AJOUTEE EN FIN, meme raison : les 195 lignes precedentes gardent leur numero.
	WindingBattery();
	// AJOUTEE EN FIN, meme raison : les 196 lignes precedentes gardent leur numero.
	MatSurvieBattery();
	// AJOUTEE EN FIN, meme raison : les 208 lignes precedentes gardent leur numero.
	LoadersBattery();
	// AJOUTEE EN FIN, meme raison : les 217 lignes precedentes gardent leur numero.
	AccessBattery();
	// AJOUTEE EN FIN, meme raison : les 232 lignes precedentes gardent leur numero.
	MatFusionBattery();
	MatFusionNBattery();
	SmoothHeritageBattery();
	// AJOUTEE EN FIN, meme raison : les 250 lignes precedentes gardent leur numero.
	MatCreationBattery();
	// AJOUTEE EN FIN, meme raison : les 260 lignes precedentes gardent leur numero.
	MatModBattery();
	// AJOUTEE EN FIN, meme raison : les 269 lignes precedentes gardent leur numero.
	AretesBattery();
	// AJOUTEE EN FIN, meme raison : les 274 lignes precedentes gardent leur numero.
	IncrBattery();
	// AJOUTEE EN FIN, meme raison : les 278 lignes precedentes gardent leur numero.
	MatModRestantsBattery();
	// AJOUTEE EN FIN, meme raison : les 284 lignes precedentes gardent leur numero.
	EnPlaceBattery();
	// AJOUTEE EN FIN, meme raison : les lignes precedentes gardent leur numero.
	SweepBattery();
	// AJOUTEE EN FIN, meme raison : les lignes precedentes gardent leur numero.
	FamillesBattery();

	// ⚠ HORS REFERENCE, et volontairement : une duree ne peut pas etre comparee
	// octet pour octet. --perf IMPRIME, il ne pose aucune ligne comparee par --check.
	if (perf) {
		PerfBattery();
		PerfEntonnoir();
		PerfComplexite();
		PerfEnPlace();
		PorteeBattery();
		ProtoBattery();
	}

	// La reference vit A COTE DES SOURCES DU BANC, pas dans le repertoire de
	// lancement : sinon `--baseline` depuis deux endroits ecrit deux references
	// differentes, et `--check` compare a celle qu'il trouve.
	const NkString refPath = CheminRessource("Applications/NKEditMeshHarness/editmesh_baseline.txt");
	const char *path = refPath.Data();
	if (baseline) {
		FILE *f = fopen(path, "wb");
		if (!f) {
			printf("ECHEC : impossible d'ecrire %s\n", path);
			return 2;
		}
		for (int32 i = 0; i < gLineCount; i++)
			fprintf(f, "%s\n", gLines[i]);
		fclose(f);
		printf("reference ecrite : %s (%d lignes)\n", path, gLineCount);
		return 0;
	}

	if (check) {
		FILE *f = fopen(path, "rb");
		if (!f) {
			printf("ECHEC : %s introuvable — lancer d'abord --baseline\n", path);
			return 2;
		}
		char line[256];
		int32 i = 0, diff = 0;
		while (fgets(line, sizeof(line), f)) {
			size_t L = strlen(line);
			while (L && (line[L - 1] == '\n' || line[L - 1] == '\r'))
				line[--L] = 0;
			if (i >= gLineCount) {
				printf("MANQUANT  %s\n", line);
				diff++;
			} else if (strcmp(line, gLines[i]) != 0) {
				printf("DIVERGENCE\n  reference : %s\n  courant   : %s\n", line, gLines[i]);
				diff++;
			}
			i++;
		}
		fclose(f);
		for (; i < gLineCount; i++) {
			printf("EN TROP   %s\n", gLines[i]);
			diff++;
		}
		if (diff == 0)
			printf("CONFORME : %d cas, aucune divergence.\n", gLineCount);
		else
			printf("%d DIVERGENCE(S) sur %d cas.\n", diff, gLineCount);
		return diff ? 1 : 0;
	}

	for (int32 i = 0; i < gLineCount; i++)
		printf("%s\n", gLines[i]);
	printf("-- %d cas --\n", gLineCount);
	return gFail;
}
