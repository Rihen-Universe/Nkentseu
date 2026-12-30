/**
 * @file NkBenchRingTube.cpp
 * @brief Le banc du tube d'anneaux (NkRingTube) : topologie, orientation, adresses, table qui régénère, refus.
 * @details Mode `--tube-anneaux` du harnais. Toutes les données sont SYNTHÉTIQUES (un fuseau décrit par une table
 *          écrite ici). Chaque critère affiche OK ou ROUGE avec sa mesure ; le code rendu est 1 dès qu'un critère
 *          est rouge.
 *
 *          Le banc doit pouvoir échouer : lancé avec NK_RINGTUBE_MUTE=1, 2 ou 3 (voir NkRingTube.h), il doit
 *          rougir sur l'orientation des bandes, sur la coiffe de fin, puis sur la table qui régénère.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkBenchVolumes.h"

#include "NKRenderer/Mesh/NkRingTube.h"
#include "NKRenderer/Mesh/NkMeshAnalysis.h"

#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	const uint32 NK_BENCH_ROWS = 9u;
	const uint32 NK_BENCH_SEGMENTS = 16u;
	const uint32 NK_BENCH_DETAIL_MAX = 256u;

	int32 nkFailures = 0;
	int32 nkChecks = 0;

	/** @brief Note un critère et l'affiche avec sa mesure. */
	void Check(bool ok, const char *name, const char *detail) {
		++nkChecks;
		if (!ok) {
			++nkFailures;
		}
		NkPrintfOutput("%-6s %-46s %s\n", ok ? "OK" : "ROUGE", name, detail);
	}

	float32 Abs(float32 x) {
		return x < 0.f ? -x : x;
	}

	float32 Distance(const NkVec3f &a, const NkVec3f &b) {
		const float32 dx = a.x - b.x;
		const float32 dy = a.y - b.y;
		const float32 dz = a.z - b.z;
		return math::NkSqrt(dx * dx + dy * dy + dz * dz);
	}

	/** @brief La table synthétique : un fuseau de 9 tranches, plus large que profond, renflé au milieu. */
	void FillTable(NkRingTableRow *rows) {
		const float32 halfWidths[NK_BENCH_ROWS] = {0.10f, 0.16f, 0.20f, 0.22f, 0.21f, 0.19f, 0.17f, 0.13f, 0.08f};
		const float32 halfDepths[NK_BENCH_ROWS] = {0.08f, 0.11f, 0.13f, 0.14f, 0.13f, 0.12f, 0.10f, 0.09f, 0.06f};
		for (uint32 i = 0u; i < NK_BENCH_ROWS; ++i) {
			rows[i].station = 0.125f * (float32)i;
			rows[i].halfWidth = halfWidths[i];
			rows[i].halfDepth = halfDepths[i];
			rows[i].offsetWidth = 0.f;
			rows[i].offsetDepth = 0.01f * (float32)i;
			rows[i].exponent = 2.5f;
		}
	}

	/** @brief Construit le tube d'une table dans un repère ; rend faux et affiche le refus s'il y en a un. */
	bool BuildFromTable(const NkRingTableRow *rows, const NkRingTableFrame &frame, const NkRingTubeParams &params,
						NkVector<NkRingSection> &sections, NkRingTubeMesh &mesh) {
		char why[NK_BENCH_DETAIL_MAX] = {0};
		if (!NkRingTubeSectionsFromTable(rows, NK_BENCH_ROWS, frame, sections, why, NK_BENCH_DETAIL_MAX)) {
			NkPrintfOutput("       table refusée : %s\n", why);
			return false;
		}
		if (!NkRingTubeBuild(&sections[0], (uint32)sections.Size(), params, mesh, why, NK_BENCH_DETAIL_MAX)) {
			NkPrintfOutput("       tube refusé : %s\n", why);
			return false;
		}
		return true;
	}

	/** @brief Tube fermé : quads, variété fermée, Euler 2, comptes attendus, aucune face retournée. */
	void BenchClosed(const char *label, const NkRingTableFrame &frame) {
		NkRingTableRow rows[NK_BENCH_ROWS];
		FillTable(rows);
		NkRingTubeParams params;
		params.segments = NK_BENCH_SEGMENTS;
		params.capStart = NkRingTubeCap::NK_RingTubeCap_Grid;
		params.capEnd = NkRingTubeCap::NK_RingTubeCap_Grid;
		params.capBulge = 0.02f;
		NkVector<NkRingSection> sections;
		NkRingTubeMesh mesh;
		char name[NK_BENCH_DETAIL_MAX];
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(name, sizeof(name), "%s/construction", label);
		const bool built = BuildFromTable(rows, frame, params, sections, mesh);
		Check(built, name, built ? "tube construit" : "refus inattendu");
		if (!built) {
			return;
		}

		// 16 segments : une coiffe de 4 x 4 cases, donc 9 sommets intérieurs et 16 quads par bout.
		const uint32 expectedVertices = NK_BENCH_ROWS * NK_BENCH_SEGMENTS + 2u * 9u;
		const uint32 expectedFaces = (NK_BENCH_ROWS - 1u) * NK_BENCH_SEGMENTS + 2u * 16u;
		const uint32 vertices = (uint32)mesh.positions.Size();
		const uint32 faces = (uint32)mesh.faceRing.Size();
		NkSnprintf(name, sizeof(name), "%s/comptes", label);
		NkSnprintf(detail, sizeof(detail), "%u sommets (attendu %u), %u quads (attendu %u)", vertices, expectedVertices,
				   faces, expectedFaces);
		Check(vertices == expectedVertices && faces == expectedFaces, name, detail);

		NkEditMesh edit;
		const bool poured = NkRingTubeToEditMesh(mesh, edit);
		const NkMeshStats stats = NkMeshAnalysis::Analyze(edit);
		NkSnprintf(name, sizeof(name), "%s/quads", label);
		NkSnprintf(detail, sizeof(detail), "%u quads, %u triangles, %u n-gones sur %u faces", stats.quads, stats.tris,
				   stats.ngons, stats.faces);
		Check(poured && stats.quads == expectedFaces && stats.tris == 0u && stats.ngons == 0u, name, detail);

		NkSnprintf(name, sizeof(name), "%s/variete-fermee", label);
		NkSnprintf(detail, sizeof(detail), "%u arêtes de bord, %u arêtes non variétés, %u faces dégénérées",
				   stats.boundaryEdges, stats.nonManifoldEdges, stats.degenerateFaces);
		Check(stats.IsClosed() && stats.IsManifold() && stats.degenerateFaces == 0u, name, detail);

		const int32 euler = (int32)stats.verts - (int32)stats.edges + (int32)stats.faces;
		NkSnprintf(name, sizeof(name), "%s/euler", label);
		NkSnprintf(detail, sizeof(detail), "S - A + F = %u - %u + %u = %d (attendu 2)", stats.verts, stats.edges,
				   stats.faces, euler);
		Check(euler == 2, name, detail);

		uint32 flippedBands = 0u;
		uint32 flippedStart = 0u;
		uint32 flippedEnd = 0u;
		{
			// Le compte par famille : une face retournée se compte en retirant sa famille du maillage jugé.
			const uint32 flipped = NkRingTubeCountFlippedFaces(mesh, &sections[0], (uint32)sections.Size());
			NkRingTubeMesh probe = mesh;
			for (uint32 pass = 0u; pass < 3u; ++pass) {
				probe.quads.Clear();
				probe.faceRing.Clear();
				for (uint32 f = 0u; f < faces; ++f) {
					const uint32 mark = mesh.faceRing[f];
					const uint32 family =
						mark == NK_RING_TUBE_FACE_CAP_START ? 1u : (mark == NK_RING_TUBE_FACE_CAP_END ? 2u : 0u);
					if (family != pass) {
						continue;
					}
					for (uint32 k = 0u; k < 4u; ++k) {
						probe.quads.PushBack(mesh.quads[f * 4u + k]);
					}
					probe.faceRing.PushBack(mark);
				}
				const uint32 count = NkRingTubeCountFlippedFaces(probe, &sections[0], (uint32)sections.Size());
				if (pass == 0u) {
					flippedBands = count;
				} else if (pass == 1u) {
					flippedStart = count;
				} else {
					flippedEnd = count;
				}
			}
			NkSnprintf(name, sizeof(name), "%s/aucune-face-retournee", label);
			NkSnprintf(detail, sizeof(detail), "%u retournées (bandes %u, coiffe de début %u, coiffe de fin %u)",
					   flipped, flippedBands, flippedStart, flippedEnd);
			Check(flipped == 0u && flippedBands + flippedStart + flippedEnd == 0u, name, detail);
		}

		// Le bombé : les sommets d'anneau ne bougent pas, le centre de la coiffe sort de 0,02.
		const uint32 centerStart = NK_BENCH_ROWS * NK_BENCH_SEGMENTS + 4u;
		const NkVec3f ringCenter = sections[0].center;
		const NkVec3f axis = frame.axis;
		const NkVec3f &dome = mesh.positions[centerStart];
		const float32 height =
			-((dome.x - ringCenter.x) * axis.x + (dome.y - ringCenter.y) * axis.y + (dome.z - ringCenter.z) * axis.z);
		NkSnprintf(name, sizeof(name), "%s/coiffe-bombee", label);
		NkSnprintf(detail, sizeof(detail), "centre de la coiffe de début sorti de %.4f (attendu 0.0200)",
				   (double)height);
		Check(Abs(height - 0.02f) < 2e-4f, name, detail);
	}

	/** @brief Tube ouvert : deux bords de `segments` arêtes, rien d'autre d'ouvert. */
	void BenchOpen() {
		NkRingTableRow rows[NK_BENCH_ROWS];
		FillTable(rows);
		NkRingTubeParams params;
		params.segments = 12u;
		NkRingTableFrame frame;
		NkVector<NkRingSection> sections;
		NkRingTubeMesh mesh;
		char detail[NK_BENCH_DETAIL_MAX];
		if (!BuildFromTable(rows, frame, params, sections, mesh)) {
			Check(false, "ouvert/construction", "refus inattendu");
			return;
		}
		NkEditMesh edit;
		NkRingTubeToEditMesh(mesh, edit);
		const NkMeshStats stats = NkMeshAnalysis::Analyze(edit);
		const uint32 flipped = NkRingTubeCountFlippedFaces(mesh, &sections[0], (uint32)sections.Size());
		NkSnprintf(detail, sizeof(detail), "%u arêtes de bord (attendu 24), %u quads sur %u faces, %u retournées",
				   stats.boundaryEdges, stats.quads, stats.faces, flipped);
		Check(stats.boundaryEdges == 24u && stats.quads == stats.faces && stats.IsManifold() && flipped == 0u,
			  "ouvert/deux-bords", detail);
	}

	/** @brief L'adresse (anneau, segment) et la section : chaque sommet d'anneau est sur sa superellipse. */
	void BenchAddresses() {
		NkRingTableRow rows[NK_BENCH_ROWS];
		FillTable(rows);
		NkRingTubeParams params;
		params.segments = NK_BENCH_SEGMENTS;
		NkRingTableFrame frame;
		NkVector<NkRingSection> sections;
		NkRingTubeMesh mesh;
		char detail[NK_BENCH_DETAIL_MAX];
		if (!BuildFromTable(rows, frame, params, sections, mesh)) {
			Check(false, "adresses/construction", "refus inattendu");
			return;
		}
		float32 worst = 0.f;
		uint32 wrongRing = 0u;
		for (uint32 i = 0u; i < NK_BENCH_ROWS; ++i) {
			for (uint32 j = 0u; j < NK_BENCH_SEGMENTS; ++j) {
				const uint32 index = i * NK_BENCH_SEGMENTS + j;
				const NkVec3f &p = mesh.positions[index];
				if (mesh.vertexRing[index] != i) {
					++wrongRing;
				}
				// Repère par défaut : la largeur est x, la profondeur z, l'axe y.
				const float32 x = Abs(p.x - rows[i].offsetWidth) / rows[i].halfWidth;
				const float32 z = Abs(p.z - rows[i].offsetDepth) / rows[i].halfDepth;
				const float32 implicit = math::NkPow(x, rows[i].exponent) + math::NkPow(z, rows[i].exponent);
				const float32 gap = Abs(implicit - 1.f) + Abs(p.y - rows[i].station);
				if (gap > worst) {
					worst = gap;
				}
			}
		}
		NkSnprintf(detail, sizeof(detail), "pire écart à la superellipse %.6f (borne 0.0005), %u anneaux faux",
				   (double)worst, wrongRing);
		Check(worst < 5e-4f && wrongRing == 0u, "adresses/sommet-sur-sa-section", detail);
	}

	/** @brief La table qui régénère : une zone élargie de 10 %, seuls ses anneaux bougent, la topologie reste. */
	void BenchRegenerate() {
		NkRingTableRow rows[NK_BENCH_ROWS];
		FillTable(rows);
		NkRingTubeParams params;
		params.segments = NK_BENCH_SEGMENTS;
		params.capStart = NkRingTubeCap::NK_RingTubeCap_Grid;
		params.capEnd = NkRingTubeCap::NK_RingTubeCap_Grid;
		NkRingTableFrame frame;
		NkVector<NkRingSection> sections;
		NkRingTubeMesh before;
		NkRingTubeMesh after;
		char detail[NK_BENCH_DETAIL_MAX];
		if (!BuildFromTable(rows, frame, params, sections, before)) {
			Check(false, "table/construction", "refus inattendu");
			return;
		}
		// La zone : les tranches 2, 3 et 4 (stations 0,25 à 0,50), largeur seule.
		const uint32 touched = NkRingTableScaleZone(rows, NK_BENCH_ROWS, 0.25f, 0.50f, 1.10f, 1.f);
		if (!BuildFromTable(rows, frame, params, sections, after)) {
			Check(false, "table/regeneration", "refus inattendu");
			return;
		}
		bool sameTopology =
			before.quads.Size() == after.quads.Size() && before.positions.Size() == after.positions.Size();
		for (usize k = 0u; sameTopology && k < before.quads.Size(); ++k) {
			sameTopology = before.quads[k] == after.quads[k];
		}
		NkSnprintf(detail, sizeof(detail), "%u quads et %u sommets avant comme après",
				   (uint32)(before.quads.Size() / 4u), (uint32)before.positions.Size());
		Check(sameTopology, "table/topologie-inchangee", detail);
		if (!sameTopology) {
			return;
		}

		float32 movedOutside = 0.f;
		float32 movedInside = 0.f;
		float32 depthDrift = 0.f;
		for (usize v = 0u; v < before.positions.Size(); ++v) {
			const uint32 ring = before.vertexRing[v];
			const float32 move = Distance(before.positions[v], after.positions[v]);
			const bool inZone = ring >= 2u && ring <= 4u;
			if (inZone) {
				movedInside = move > movedInside ? move : movedInside;
				const float32 drift = Abs(before.positions[v].z - after.positions[v].z);
				depthDrift = drift > depthDrift ? drift : depthDrift;
			} else {
				movedOutside = move > movedOutside ? move : movedOutside;
			}
		}
		// La plus grande demi-largeur de la zone est 0,22 : le segment 0 (posé sur l'axe de largeur) avance de 0,022.
		NkSnprintf(detail, sizeof(detail),
				   "%u lignes touchées (attendu 3), plus grand déplacement %.5f (attendu 0.02200)", touched,
				   (double)movedInside);
		Check(touched == 3u && Abs(movedInside - 0.022f) < 1e-5f, "table/la-zone-suit", detail);
		NkSnprintf(detail, sizeof(detail), "hors zone %.7f, profondeur de la zone %.7f (attendu 0 les deux)",
				   (double)movedOutside, (double)depthDrift);
		Check(movedOutside == 0.f && depthDrift < 1e-7f, "table/seule-la-zone-bouge", detail);
	}

	/** @brief Les refus : chaque entrée fausse est refusée, avec une raison écrite. */
	void BenchRefusals() {
		NkRingTableRow rows[NK_BENCH_ROWS];
		NkRingTableFrame frame;
		NkVector<NkRingSection> sections;
		NkRingTubeMesh mesh;
		NkRingTubeParams params;
		char why[NK_BENCH_DETAIL_MAX];
		uint32 refused = 0u;
		uint32 named = 0u;
		const uint32 cases = 6u;

		FillTable(rows);
		NkRingTubeSectionsFromTable(rows, NK_BENCH_ROWS, frame, sections, why, NK_BENCH_DETAIL_MAX);

		// 1. Un seul anneau.
		why[0] = 0;
		params.segments = 12u;
		refused += NkRingTubeBuild(&sections[0], 1u, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		// 2. Une coiffe avec un nombre impair de segments.
		why[0] = 0;
		params.segments = 7u;
		params.capEnd = NkRingTubeCap::NK_RingTubeCap_Grid;
		refused += NkRingTubeBuild(&sections[0], NK_BENCH_ROWS, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		// 3. Un rayon nul.
		why[0] = 0;
		params.segments = 12u;
		params.capEnd = NkRingTubeCap::NK_RingTubeCap_Open;
		const float32 kept = sections[3].radiusU;
		sections[3].radiusU = 0.f;
		refused += NkRingTubeBuild(&sections[0], NK_BENCH_ROWS, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		sections[3].radiusU = kept;
		// 4. Un anneau retourné (ses deux axes échangés) au milieu des autres.
		why[0] = 0;
		const NkVec3f keptU = sections[5].axisU;
		sections[5].axisU = sections[5].axisV;
		sections[5].axisV = keptU;
		refused += NkRingTubeBuild(&sections[0], NK_BENCH_ROWS, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		sections[5].axisV = sections[5].axisU;
		sections[5].axisU = keptU;
		// 5. Deux centres confondus.
		why[0] = 0;
		const NkVec3f keptCenter = sections[6].center;
		sections[6].center = sections[5].center;
		refused += NkRingTubeBuild(&sections[0], NK_BENCH_ROWS, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		sections[6].center = keptCenter;
		// 6. Une table dont une station recule.
		why[0] = 0;
		rows[4].station = rows[3].station;
		refused +=
			NkRingTubeSectionsFromTable(rows, NK_BENCH_ROWS, frame, sections, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;

		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "%u refus sur %u entrées fausses, %u raisons écrites", refused, cases,
				   named);
		Check(refused == cases && named == cases, "refus/entrees-fausses", detail);

		// Le témoin : la même table, remise juste, passe.
		FillTable(rows);
		const bool accepted = BuildFromTable(rows, frame, params, sections, mesh);
		Check(accepted, "refus/la-table-juste-passe", accepted ? "acceptée" : "refusée à tort");
	}

} // namespace

nkentseu::int32 NkBenchRingTubeRun() {
	nkFailures = 0;
	nkChecks = 0;
	NkPrintfOutput("tube d'anneaux : NkRingTube en quads, sur des tables synthétiques\n");

	// Repère par défaut : largeur x, profondeur z, axe y. Largeur x profondeur = -y : repère INDIRECT.
	NkRingTableFrame indirect;
	BenchClosed("ferme-indirect", indirect);

	// Le même fuseau, largeur et profondeur échangées de sens : repère DIRECT, et pièce inclinée dans le monde.
	NkRingTableFrame direct;
	direct.origin.x = 0.3f;
	direct.origin.y = -0.2f;
	direct.origin.z = 0.1f;
	direct.axis.x = 0.6f;
	direct.axis.y = 0.8f;
	direct.axis.z = 0.f;
	direct.width.x = 0.f;
	direct.width.y = 0.f;
	direct.width.z = 1.f;
	direct.depth.x = 0.8f;
	direct.depth.y = -0.6f;
	direct.depth.z = 0.f;
	BenchClosed("ferme-direct", direct);

	BenchOpen();
	BenchAddresses();
	BenchRegenerate();
	BenchRefusals();

	NkPrintfOutput("%d critères, %d rouges\n", nkChecks, nkFailures);
	NkFflushAll();
	return nkFailures == 0 ? 0 : 1;
}
