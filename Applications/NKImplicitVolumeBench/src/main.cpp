/**
 * @file main.cpp
 * @brief Le banc des volumes implicites (NkImplicitVolume) : sphère, col fondu, orbite creusée, lentille, capsule.
 * @details Toutes les formes sont SYNTHÉTIQUES. Chaque critère affiche OK ou ROUGE avec sa mesure ; le code de
 *          sortie est 1 dès qu'un critère est rouge.
 *
 *          Le banc doit pouvoir échouer : NK_IMPLICIT_MUTE=1 (reprojection coupée) doit rougir l'écart à la sphère
 *          (au-delà de h / 4) ; NK_IMPLICIT_MUTE=2 (fondu nul) doit rougir le col (il retombe au cercle d'intersection
 *          des deux sphères, une arête vive).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Mesh/NkImplicitVolume.h"
#include "NKRenderer/Mesh/NkMeshAnalysis.h"

#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	const uint32 NK_BENCH_DETAIL_MAX = 256u;

	int32 nkFailures = 0;
	int32 nkChecks = 0;

	/** @brief Note un critère et l'affiche avec sa mesure. */
	void Check(bool ok, const char *name, const char *detail) {
		++nkChecks;
		if (!ok) {
			++nkFailures;
		}
		NkPrintfOutput("%-6s %-40s %s\n", ok ? "OK" : "ROUGE", name, detail);
	}

	float32 Abs(float32 x) {
		return x < 0.f ? -x : x;
	}

	NkVec3f V3(float32 x, float32 y, float32 z) {
		NkVec3f v;
		v.x = x;
		v.y = y;
		v.z = z;
		return v;
	}

	/** @brief Une sphère, écrite comme un ellipsoïde aux trois demi-axes égaux (sa distance est alors exacte). */
	NkImplicitPrimitive Sphere(const NkVec3f &center, float32 radius, NkImplicitOperation operation, float32 blend,
							   uint32 region) {
		NkImplicitPrimitive primitive;
		primitive.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		primitive.operation = operation;
		primitive.a = center;
		primitive.halfAxes = V3(radius, radius, radius);
		primitive.blend = blend;
		primitive.region = region;
		return primitive;
	}

	/** @brief Maille une forme ; affiche le refus et rend faux s'il y en a un. */
	bool Build(const char *label, const NkImplicitVolume &volume, float32 cellSize, NkImplicitMesh &mesh) {
		NkImplicitMeshParams params;
		params.cellSize = cellSize;
		char why[NK_BENCH_DETAIL_MAX] = {0};
		char name[NK_BENCH_DETAIL_MAX];
		NkSnprintf(name, sizeof(name), "%s/maillage", label);
		const bool built = NkImplicitBuildMesh(volume, params, mesh, why, NK_BENCH_DETAIL_MAX);
		char detail[NK_BENCH_DETAIL_MAX];
		if (built) {
			NkSnprintf(detail, sizeof(detail), "%u sommets, %u quads au pas %.3f", (uint32)mesh.positions.Size(),
					   (uint32)(mesh.quads.Size() / 4u), (double)cellSize);
		} else {
			NkSnprintf(detail, sizeof(detail), "refus inattendu : %s", why);
		}
		Check(built, name, detail);
		return built;
	}

	/** @brief La topologie d'une surface fermée : 100 % de quads, variété fermée, Euler 2, aucune face retournée. */
	void CheckClosedSurface(const char *label, const NkImplicitVolume &volume, const NkImplicitMesh &mesh) {
		char name[NK_BENCH_DETAIL_MAX];
		char detail[NK_BENCH_DETAIL_MAX];
		NkEditMesh edit;
		const bool poured = NkImplicitMeshToEditMesh(mesh, edit);
		const NkMeshStats stats = NkMeshAnalysis::Analyze(edit, 1e-6f);
		const uint32 faces = (uint32)(mesh.quads.Size() / 4u);
		NkSnprintf(name, sizeof(name), "%s/quads", label);
		NkSnprintf(detail, sizeof(detail), "%u quads, %u triangles, %u n-gones sur %u faces", stats.quads, stats.tris,
				   stats.ngons, stats.faces);
		Check(poured && stats.quads == faces && stats.tris == 0u && stats.ngons == 0u, name, detail);

		NkSnprintf(name, sizeof(name), "%s/variete-fermee", label);
		NkSnprintf(detail, sizeof(detail), "%u arêtes de bord, %u arêtes non variétés", stats.boundaryEdges,
				   stats.nonManifoldEdges);
		Check(stats.IsClosed() && stats.IsManifold(), name, detail);

		const int32 euler = (int32)stats.verts - (int32)stats.edges + (int32)stats.faces;
		NkSnprintf(name, sizeof(name), "%s/euler", label);
		NkSnprintf(detail, sizeof(detail), "S - A + F = %u - %u + %u = %d (attendu 2)", stats.verts, stats.edges,
				   stats.faces, euler);
		Check(euler == 2, name, detail);

		// Une face regarde dehors si sa normale suit le gradient du champ en son centre.
		uint32 flipped = 0u;
		for (uint32 f = 0u; f < faces; ++f) {
			const NkVec3f &p0 = mesh.positions[mesh.quads[f * 4u + 0u]];
			const NkVec3f &p1 = mesh.positions[mesh.quads[f * 4u + 1u]];
			const NkVec3f &p2 = mesh.positions[mesh.quads[f * 4u + 2u]];
			const NkVec3f &p3 = mesh.positions[mesh.quads[f * 4u + 3u]];
			const NkVec3f d0 = V3(p2.x - p0.x, p2.y - p0.y, p2.z - p0.z);
			const NkVec3f d1 = V3(p3.x - p1.x, p3.y - p1.y, p3.z - p1.z);
			const NkVec3f normal = V3(d0.y * d1.z - d0.z * d1.y, d0.z * d1.x - d0.x * d1.z, d0.x * d1.y - d0.y * d1.x);
			const NkVec3f center = V3((p0.x + p1.x + p2.x + p3.x) * 0.25f, (p0.y + p1.y + p2.y + p3.y) * 0.25f,
									  (p0.z + p1.z + p2.z + p3.z) * 0.25f);
			const NkVec3f gradient = NkImplicitGradient(volume, center, mesh.cellSize * 0.01f);
			if (!(normal.x * gradient.x + normal.y * gradient.y + normal.z * gradient.z > 0.f)) {
				++flipped;
			}
		}
		NkSnprintf(name, sizeof(name), "%s/aucune-face-retournee", label);
		NkSnprintf(detail, sizeof(detail), "%u faces retournées sur %u", flipped, faces);
		Check(flipped == 0u, name, detail);
	}

	/** @brief Le plus grand |f| aux sommets. */
	float32 WorstField(const NkImplicitVolume &volume, const NkImplicitMesh &mesh) {
		float32 worst = 0.f;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const float32 value = Abs(NkImplicitEvaluate(volume, mesh.positions[v]));
			worst = value > worst ? value : worst;
		}
		return worst;
	}

	/** @brief La sphère de rayon R au pas h : topologie, |f| < 1e-4 R, écart à la sphère exacte < h / 10. */
	void BenchSphere() {
		const float32 radius = 1.f;
		const float32 cellSize = 0.1f;
		NkImplicitVolume volume;
		volume.primitives.PushBack(
			Sphere(V3(0.05f, -0.03f, 0.02f), radius, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 1u));
		NkImplicitMesh mesh;
		if (!Build("sphere", volume, cellSize, mesh)) {
			return;
		}
		CheckClosedSurface("sphere", volume, mesh);
		char detail[NK_BENCH_DETAIL_MAX];
		const float32 worstField = WorstField(volume, mesh);
		float32 worstGap = 0.f;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			const float32 dx = p.x - 0.05f;
			const float32 dy = p.y + 0.03f;
			const float32 dz = p.z - 0.02f;
			const float32 gap = Abs(math::NkSqrt(dx * dx + dy * dy + dz * dz) - radius);
			worstGap = gap > worstGap ? gap : worstGap;
		}
		NkSnprintf(detail, sizeof(detail), "plus grand |f| %.7f (borne 1e-4 R = %.7f)", (double)worstField,
				   (double)(1e-4f * radius));
		Check(worstField < 1e-4f * radius, "sphere/sur-f-egale-0", detail);
		NkSnprintf(detail, sizeof(detail), "plus grand écart à la sphère exacte %.6f (borne h/10 = %.6f, h/4 = %.6f)",
				   (double)worstGap, (double)(cellSize * 0.1f), (double)(cellSize * 0.25f));
		Check(worstGap < cellSize * 0.1f, "sphere/ecart-a-la-sphere-exacte", detail);
	}

	/** @brief Deux sphères fondues : le col suit la loi sqrt((R + k/4)^2 - D^2/4), et chaque moitié garde sa région. */
	void BenchNeck() {
		const float32 radius = 0.5f;
		const float32 half = 0.4f;
		const float32 blend = 0.3f;
		const float32 cellSize = 0.05f;
		NkImplicitVolume volume;
		volume.primitives.PushBack(
			Sphere(V3(-half, 0.f, 0.f), radius, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 1u));
		volume.primitives.PushBack(
			Sphere(V3(half, 0.f, 0.f), radius, NkImplicitOperation::NK_ImplicitOperation_Union, blend, 2u));
		NkImplicitMesh mesh;
		if (!Build("col", volume, cellSize, mesh)) {
			return;
		}
		CheckClosedSurface("col", volume, mesh);

		// Le col se lit sur les sommets de la tranche médiane : leur distance à l'axe des centres.
		float32 sum = 0.f;
		uint32 count = 0u;
		uint32 wrongRegion = 0u;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			if (Abs(p.x) < 0.6f * cellSize) {
				sum += math::NkSqrt(p.y * p.y + p.z * p.z);
				++count;
			}
			if ((p.x < -0.1f && mesh.regions[v] != 1u) || (p.x > 0.1f && mesh.regions[v] != 2u)) {
				++wrongRegion;
			}
		}
		const float32 measured = count > 0u ? sum / (float32)count : 0.f;
		const float32 law = math::NkSqrt((radius + blend * 0.25f) * (radius + blend * 0.25f) - half * half);
		const float32 sharp = math::NkSqrt(radius * radius - half * half);
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "col mesuré %.4f sur %u sommets, loi du fondu %.4f, arête vive %.4f (borne h/10 = %.4f)",
				   (double)measured, count, (double)law, (double)sharp, (double)(cellSize * 0.1f));
		Check(count > 0u && Abs(measured - law) < cellSize * 0.1f, "col/loi-du-fondu", detail);
		NkSnprintf(detail, sizeof(detail), "%u sommets de la mauvaise région sur %u", wrongRegion,
				   (uint32)mesh.positions.Size());
		Check(wrongRegion == 0u, "col/regions", detail);
	}

	/** @brief Une orbite creusée dans une sphère : la surface reste fermée, et le fond du creux est où il doit être. */
	void BenchSocket() {
		const float32 cellSize = 0.05f;
		NkImplicitVolume volume;
		volume.primitives.PushBack(
			Sphere(V3(0.f, 0.f, 0.f), 1.f, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 1u));
		volume.primitives.PushBack(
			Sphere(V3(1.f, 0.f, 0.f), 0.4f, NkImplicitOperation::NK_ImplicitOperation_Subtract, 0.1f, 0u));
		NkImplicitMesh mesh;
		if (!Build("orbite", volume, cellSize, mesh)) {
			return;
		}
		CheckClosedSurface("orbite", volume, mesh);
		// Le fond du creux, sur l'axe : la sphère de 1 moins la sphère de 0,4 centrée en x = 1 laisse x = 0,6.
		float32 deepest = 0.f;
		uint32 count = 0u;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			if (p.x > 0.f && p.y * p.y + p.z * p.z < 0.5625f * cellSize * cellSize) {
				deepest += p.x;
				++count;
			}
		}
		const float32 measured = count > 0u ? deepest / (float32)count : 0.f;
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "fond du creux à x = %.4f sur %u sommets (attendu 0.6000, borne h/5 = %.4f)",
				   (double)measured, count, (double)(cellSize * 0.2f));
		Check(count > 0u && Abs(measured - 0.6f) < cellSize * 0.2f, "orbite/fond-du-creux", detail);
		const float32 worstField = WorstField(volume, mesh);
		NkSnprintf(detail, sizeof(detail), "plus grand |f| %.7f (borne 1e-4)", (double)worstField);
		Check(worstField < 1e-4f, "orbite/sur-f-egale-0", detail);
	}

	/** @brief L'intersection de deux sphères : une lentille fermée, de la bonne épaisseur. */
	void BenchLens() {
		const float32 cellSize = 0.04f;
		NkImplicitVolume volume;
		volume.primitives.PushBack(
			Sphere(V3(-0.3f, 0.f, 0.f), 0.5f, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 1u));
		volume.primitives.PushBack(
			Sphere(V3(0.3f, 0.f, 0.f), 0.5f, NkImplicitOperation::NK_ImplicitOperation_Intersect, 0.05f, 1u));
		NkImplicitMesh mesh;
		if (!Build("lentille", volume, cellSize, mesh)) {
			return;
		}
		CheckClosedSurface("lentille", volume, mesh);
		float32 farthest = 0.f;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			farthest = Abs(mesh.positions[v].x) > farthest ? Abs(mesh.positions[v].x) : farthest;
		}
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "demi-épaisseur %.4f (attendu 0.2000, borne h/5 = %.4f)", (double)farthest,
				   (double)(cellSize * 0.2f));
		Check(Abs(farthest - 0.2f) < cellSize * 0.2f, "lentille/epaisseur", detail);
	}

	/** @brief Une capsule dont le rayon varie, inclinée dans le monde : fermée, sur f = 0. */
	void BenchCapsule() {
		const float32 cellSize = 0.03f;
		NkImplicitPrimitive capsule;
		capsule.shape = NkImplicitShape::NK_ImplicitShape_Capsule;
		capsule.a = V3(-0.2f, 0.1f, 0.f);
		capsule.b = V3(0.3f, 0.6f, 0.25f);
		capsule.radiusA = 0.16f;
		capsule.radiusB = 0.09f;
		capsule.region = 7u;
		NkImplicitVolume volume;
		volume.primitives.PushBack(capsule);
		NkImplicitMesh mesh;
		if (!Build("capsule", volume, cellSize, mesh)) {
			return;
		}
		CheckClosedSurface("capsule", volume, mesh);
		const float32 worstField = WorstField(volume, mesh);
		uint32 wrongRegion = 0u;
		for (usize v = 0u; v < mesh.regions.Size(); ++v) {
			wrongRegion += mesh.regions[v] != 7u ? 1u : 0u;
		}
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "plus grand |f| %.7f (borne 1e-4), %u sommets hors de la région 7",
				   (double)worstField, wrongRegion);
		Check(worstField < 1e-4f && wrongRegion == 0u, "capsule/sur-f-egale-0", detail);
	}

	/** @brief Les refus : chaque entrée fausse est refusée, avec une raison écrite. */
	void BenchRefusals() {
		NkImplicitMesh mesh;
		NkImplicitMeshParams params;
		char why[NK_BENCH_DETAIL_MAX];
		uint32 refused = 0u;
		uint32 named = 0u;
		const uint32 cases = 4u;

		// 1. Une forme vide.
		NkImplicitVolume empty;
		why[0] = 0;
		refused += NkImplicitBuildMesh(empty, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		// 2. Un demi-axe nul.
		NkImplicitVolume flat;
		flat.primitives.PushBack(
			Sphere(V3(0.f, 0.f, 0.f), 1.f, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 0u));
		flat.primitives[0].halfAxes.y = 0.f;
		why[0] = 0;
		refused += NkImplicitBuildMesh(flat, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		// 3. Un pas nul.
		NkImplicitVolume ball;
		ball.primitives.PushBack(
			Sphere(V3(0.f, 0.f, 0.f), 1.f, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 0u));
		params.cellSize = 0.f;
		why[0] = 0;
		refused += NkImplicitBuildMesh(ball, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;
		// 4. Une grille au-delà du plafond.
		params.cellSize = 0.01f;
		params.maxGridNodes = 100000u;
		why[0] = 0;
		refused += NkImplicitBuildMesh(ball, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
		named += why[0] != 0 ? 1u : 0u;

		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "%u refus sur %u entrées fausses, %u raisons écrites", refused, cases,
				   named);
		Check(refused == cases && named == cases, "refus/entrees-fausses", detail);
	}

} // namespace

int main(int, char **) {
	NkPrintfOutput("NKImplicitVolumeBench : volumes fondus maillés en quads, sur des formes synthétiques\n");
	BenchSphere();
	BenchNeck();
	BenchSocket();
	BenchLens();
	BenchCapsule();
	BenchRefusals();
	NkPrintfOutput("%d critères, %d rouges\n", nkChecks, nkFailures);
	NkFflushAll();
	return nkFailures == 0 ? 0 : 1;
}
