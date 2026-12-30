/**
 * @file NkBenchImplicitVolume.cpp
 * @brief Le banc des volumes implicites (NkImplicitVolume) et le mannequin de contrôle en capsules.
 * @details Modes `--volumes-implicites` et `--mannequin` du harnais. Toutes les formes sont SYNTHÉTIQUES (le
 *          mannequin est un gabarit neutre, lu dans la recette `mannequin_p1.txt`, tiré d'aucune planche). Chaque
 * critère affiche OK ou ROUGE avec sa mesure ; le code rendu est 1 dès qu'un critère est rouge.
 *
 *          Le banc doit pouvoir échouer : NK_IMPLICIT_MUTE=1 (reprojection coupée) doit rougir l'écart à la sphère
 *          (au-delà de h / 4) ; NK_IMPLICIT_MUTE=2 (fondu nul) doit rougir le col (il retombe au cercle d'intersection
 *          des deux sphères, une arête vive) ; NK_IMPLICIT_MUTE=3 (soustraction ignorée) doit rougir la zone creusée
 *          de l'orbite.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkBenchVolumes.h"

#include "NKRenderer/Mesh/NkImplicitVolume.h"
#include "NKRenderer/Mesh/NkMeshAnalysis.h"

#include "NKFileSystem/NkFile.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/String/NkStringView.h"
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

	/** @brief Maille une forme avec des réglages donnés ; affiche le refus et rend faux s'il y en a un. */
	bool BuildWith(const char *label, const NkImplicitVolume &volume, const NkImplicitMeshParams &params,
				   NkImplicitMesh &mesh) {
		const float32 cellSize = params.cellSize;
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

	/** @brief Maille une forme au pas donné, réglages par défaut. */
	bool Build(const char *label, const NkImplicitVolume &volume, float32 cellSize, NkImplicitMesh &mesh) {
		NkImplicitMeshParams params;
		params.cellSize = cellSize;
		return BuildWith(label, volume, params, mesh);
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
		// La ZONE creusée : tous les sommets du côté x > 0 à moins de 0,25 de l'axe. Le fondu (0,1) n'agit qu'au
		// bord du creux (au-delà de 0,25 de l'axe) : dans la zone, la surface EST la sphère de 0,4 centrée en x = 1.
		// Un seul sommet sur l'axe ne jugeait que le fond ; la zone juge la forme du creux, sur des dizaines de
		// sommets, et un creux absent la laisse sur la sphère de rayon 1 (écart de 0,2 à 0,4).
		float32 worstGap = 0.f;
		float32 deepest = 2.f;
		uint32 count = 0u;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			if (p.x > 0.f && p.y * p.y + p.z * p.z < 0.0625f) {
				const float32 dx = p.x - 1.f;
				const float32 gap = Abs(math::NkSqrt(dx * dx + p.y * p.y + p.z * p.z) - 0.4f);
				worstGap = gap > worstGap ? gap : worstGap;
				deepest = p.x < deepest ? p.x : deepest;
				++count;
			}
		}
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(
			detail, sizeof(detail),
			"%u sommets dans la zone (au moins 40 attendus), pire écart à la sphère creusée %.5f (borne h/10 = %.5f), "
			"fond à x = %.4f (attendu 0.6000)",
			count, (double)worstGap, (double)(cellSize * 0.1f), (double)deepest);
		Check(count >= 40u && worstGap < cellSize * 0.1f && Abs(deepest - 0.6f) < cellSize * 0.2f,
			  "orbite/zone-creusee", detail);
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

	/** @brief Une section de loft centrée sur l'axe. */
	NkImplicitLoftSection Section(float32 position, float32 halfWidth, float32 front, float32 back) {
		NkImplicitLoftSection section;
		section.position = position;
		section.halfWidth = halfWidth;
		section.frontDepth = front;
		section.backDepth = back;
		return section;
	}

	/** @brief Ajoute un loft le long de z (repère du monde) : ses sections dans la table, puis son volume. */
	void AddLoft(NkImplicitVolume &volume, const NkImplicitLoftSection *sections, uint32 count, float32 exponent,
				 float32 blend, uint32 region) {
		NkImplicitPrimitive loft;
		loft.shape = NkImplicitShape::NK_ImplicitShape_Loft;
		loft.sectionFirst = (uint32)volume.loftSections.Size();
		loft.sectionCount = count;
		loft.exponent = exponent;
		loft.blend = blend;
		loft.region = region;
		for (uint32 i = 0u; i < count; ++i) {
			volume.loftSections.PushBack(sections[i]);
		}
		volume.primitives.PushBack(loft);
	}

	/**
	 * @brief Le loft : un tube de sections mesurées.
	 * @details Cylindre (rayon constant), profondeur avant et arrière différentes, profil linéaire sur un pas
	 *          irrégulier (l'interpolation d'Hermite doit le rendre exactement), superellipse d'exposant 4, refus.
	 */
	void BenchLoft() {
		const float32 cellSize = 0.03f;
		const float32 middle = 0.6f - 2.f * cellSize;
		char detail[NK_BENCH_DETAIL_MAX];

		// 1. Le cylindre de rayon 0,3, fermé aux deux bouts par des sections qui se resserrent (comme un crâne ou un
		//    tronc) : surface fermée, et au milieu chaque sommet est à 0,3 de l'axe. Les sections doublées à +-0,5 et
		//    +-0,55 donnent une pente nulle : le milieu reste un vrai cylindre.
		{
			const NkImplicitLoftSection sections[6] = {
				Section(-0.7f, 0.02f, 0.02f, 0.02f), Section(-0.55f, 0.3f, 0.3f, 0.3f), Section(-0.5f, 0.3f, 0.3f, 0.3f),
				Section(0.5f, 0.3f, 0.3f, 0.3f),	 Section(0.55f, 0.3f, 0.3f, 0.3f),	Section(0.7f, 0.02f, 0.02f, 0.02f)};
			NkImplicitVolume volume;
			AddLoft(volume, sections, 6u, 2.f, 0.f, 5u);
			NkImplicitMesh mesh;
			if (Build("loft-cylindre", volume, cellSize, mesh)) {
				CheckClosedSurface("loft-cylindre", volume, mesh);
				float32 worst = 0.f;
				uint32 measured = 0u;
				for (usize v = 0u; v < mesh.positions.Size(); ++v) {
					const NkVec3f &p = mesh.positions[v];
					if (Abs(p.z) > 0.5f - 2.f * cellSize) {
						continue;
					}
					++measured;
					const float32 gap = Abs(math::NkSqrt(p.x * p.x + p.y * p.y) - 0.3f);
					worst = gap > worst ? gap : worst;
				}
				NkSnprintf(detail, sizeof(detail), "%u sommets du milieu, plus grand écart au rayon 0,3 : %.6f (borne h/10)",
						   measured, (double)worst);
				Check(measured > 100u && worst < 0.1f * cellSize, "loft-cylindre/rayon", detail);
			}
		}

		// 2. Plus profond derrière que devant : l'avant à 0,2, l'arrière à 0,4, la largeur à 0,3.
		{
			const NkImplicitLoftSection sections[3] = {Section(-0.6f, 0.3f, 0.2f, 0.4f), Section(0.f, 0.3f, 0.2f, 0.4f),
													   Section(0.6f, 0.3f, 0.2f, 0.4f)};
			NkImplicitVolume volume;
			AddLoft(volume, sections, 3u, 2.f, 0.f, 5u);
			NkImplicitMesh mesh;
			if (Build("loft-avant-arriere", volume, cellSize, mesh)) {
				float32 lowY = 0.f;
				float32 highY = 0.f;
				float32 highX = 0.f;
				for (usize v = 0u; v < mesh.positions.Size(); ++v) {
					const NkVec3f &p = mesh.positions[v];
					if (Abs(p.z) > middle) {
						continue;
					}
					lowY = p.y < lowY ? p.y : lowY;
					highY = p.y > highY ? p.y : highY;
					highX = p.x > highX ? p.x : highX;
				}
				NkSnprintf(detail, sizeof(detail), "avant %.4f (attendu -0,2), arrière %.4f (0,4), largeur %.4f (0,3)",
						   (double)lowY, (double)highY, (double)highX);
				Check(Abs(lowY + 0.2f) < 0.1f * cellSize && Abs(highY - 0.4f) < 0.1f * cellSize &&
						  Abs(highX - 0.3f) < 0.1f * cellSize,
					  "loft-avant-arriere/profondeurs", detail);
			}
		}

		// 3. Un profil linéaire r = 0,3 + 0,2 z, sur des sections à pas irrégulier : Hermite le rend exactement.
		{
			const NkImplicitLoftSection sections[3] = {Section(-0.6f, 0.18f, 0.18f, 0.18f),
													   Section(-0.1f, 0.28f, 0.28f, 0.28f),
													   Section(0.6f, 0.42f, 0.42f, 0.42f)};
			NkImplicitVolume volume;
			AddLoft(volume, sections, 3u, 2.f, 0.f, 5u);
			NkImplicitMesh mesh;
			if (Build("loft-profil", volume, cellSize, mesh)) {
				float32 worst = 0.f;
				for (usize v = 0u; v < mesh.positions.Size(); ++v) {
					const NkVec3f &p = mesh.positions[v];
					if (Abs(p.z) > middle) {
						continue;
					}
					const float32 gap = Abs(math::NkSqrt(p.x * p.x + p.y * p.y) - (0.3f + 0.2f * p.z));
					worst = gap > worst ? gap : worst;
				}
				NkSnprintf(detail, sizeof(detail), "plus grand écart au profil linéaire %.6f (borne h/10)", (double)worst);
				Check(worst < 0.1f * cellSize, "loft-profil/lineaire-exact", detail);
			}
		}

		// 4. La superellipse d'exposant 4 : sur la diagonale, le bord est à 0,3 * 2^(1/4) de l'axe (0,3 pour une ellipse).
		{
			const NkImplicitLoftSection sections[2] = {Section(-0.6f, 0.3f, 0.3f, 0.3f), Section(0.6f, 0.3f, 0.3f, 0.3f)};
			NkImplicitVolume volume;
			AddLoft(volume, sections, 2u, 4.f, 0.f, 5u);
			NkImplicitMesh mesh;
			if (Build("loft-superellipse", volume, cellSize, mesh)) {
				float32 diagonal = 0.f;
				float32 side = 0.f;
				for (usize v = 0u; v < mesh.positions.Size(); ++v) {
					const NkVec3f &p = mesh.positions[v];
					if (Abs(p.z) > middle) {
						continue;
					}
					const float32 along = (p.x + p.y) * 0.70710678f;
					diagonal = along > diagonal ? along : diagonal;
					side = p.x > side ? p.x : side;
				}
				const float32 expected = 0.3f * 1.18920712f;
				NkSnprintf(detail, sizeof(detail), "diagonale %.4f (attendu %.4f), côté %.4f (0,3)", (double)diagonal,
						   (double)expected, (double)side);
				Check(Abs(diagonal - expected) < 0.1f * cellSize && Abs(side - 0.3f) < 0.1f * cellSize,
					  "loft-superellipse/coins", detail);
			}
		}

		// 5. Les refus d'un loft mal formé.
		{
			NkImplicitMesh mesh;
			NkImplicitMeshParams params;
			params.cellSize = cellSize;
			char why[NK_BENCH_DETAIL_MAX];
			uint32 refused = 0u;
			uint32 named = 0u;
			const uint32 cases = 5u;
			const NkImplicitLoftSection good[2] = {Section(-0.5f, 0.3f, 0.3f, 0.3f), Section(0.5f, 0.3f, 0.3f, 0.3f)};
			for (uint32 c = 0u; c < cases; ++c) {
				NkImplicitVolume volume;
				AddLoft(volume, good, 2u, 2.f, 0.f, 5u);
				if (c == 0u) {
					volume.primitives[0].sectionCount = 1u;
				} else if (c == 1u) {
					volume.loftSections[1].position = -0.5f;
				} else if (c == 2u) {
					volume.loftSections[0].halfWidth = 0.f;
				} else if (c == 3u) {
					volume.primitives[0].exponent = 0.5f;
				} else {
					volume.primitives[0].sectionFirst = 1u;
				}
				why[0] = 0;
				refused += NkImplicitBuildMesh(volume, params, mesh, why, NK_BENCH_DETAIL_MAX) ? 0u : 1u;
				named += why[0] != 0 ? 1u : 0u;
			}
			NkSnprintf(detail, sizeof(detail), "%u refus sur %u lofts mal formés, %u raisons écrites", refused, cases,
					   named);
			Check(refused == cases && named == cases, "loft/refus", detail);
		}
	}

	/**
	 * @brief L'écart des volumes lointains ne change rien : même maillage au bit près avec et sans.
	 * @details Une forme de vingt-quatre volumes (un loft, des sphères, des capsules, des ellipsoïdes plats, une
	 *          soustraction), maillée deux fois.
	 */
	void BenchCulling() {
		const float32 cellSize = 0.02f;
		NkImplicitVolume volume;
		const NkImplicitLoftSection sections[3] = {Section(-0.4f, 0.12f, 0.08f, 0.1f), Section(0.f, 0.16f, 0.1f, 0.12f),
												   Section(0.4f, 0.1f, 0.07f, 0.09f)};
		AddLoft(volume, sections, 3u, 2.5f, 0.f, 1u);
		for (uint32 i = 0u; i < 20u; ++i) {
			const float32 angle = 0.3141593f * (float32)i;
			const float32 c = math::NkCos(angle);
			const float32 s = math::NkSin(angle);
			NkImplicitPrimitive primitive;
			primitive.region = 2u + (i % 3u);
			primitive.blend = 0.01f * (float32)(i % 4u);
			if (i % 3u == 0u) {
				primitive = Sphere(V3(0.22f * c, 0.15f * s, -0.35f + 0.035f * (float32)i), 0.05f,
								   NkImplicitOperation::NK_ImplicitOperation_Union, 0.02f, 2u);
			} else if (i % 3u == 1u) {
				primitive.shape = NkImplicitShape::NK_ImplicitShape_Capsule;
				primitive.a = V3(0.15f * c, 0.1f * s, -0.3f + 0.03f * (float32)i);
				primitive.b = V3(0.32f * c, 0.2f * s, -0.25f + 0.03f * (float32)i);
				primitive.radiusA = 0.03f;
				primitive.radiusB = 0.02f;
			} else {
				primitive.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
				primitive.a = V3(0.2f * c, 0.13f * s, -0.32f + 0.032f * (float32)i);
				primitive.halfAxes = V3(0.012f, 0.06f, 0.04f);
				primitive.axes[0] = V3(c, s, 0.f);
				primitive.axes[1] = V3(-s, c, 0.f);
			}
			volume.primitives.PushBack(primitive);
		}
		volume.primitives.PushBack(
			Sphere(V3(0.f, -0.11f, 0.1f), 0.05f, NkImplicitOperation::NK_ImplicitOperation_Subtract, 0.01f, 0u));
		volume.primitives.PushBack(
			Sphere(V3(0.f, 0.f, 0.1f), 0.6f, NkImplicitOperation::NK_ImplicitOperation_Intersect, 0.f, 0u));

		NkImplicitMeshParams params;
		params.cellSize = cellSize;
		char why[NK_BENCH_DETAIL_MAX] = {0};
		NkImplicitMesh culled;
		NkImplicitMesh full;
		const bool builtCulled = NkImplicitBuildMesh(volume, params, culled, why, NK_BENCH_DETAIL_MAX);
		params.cullFarPrimitives = false;
		const bool builtFull = NkImplicitBuildMesh(volume, params, full, why, NK_BENCH_DETAIL_MAX);
		uint32 movedVertices = 0u;
		uint32 otherRegions = 0u;
		uint32 otherIndices = 0u;
		const bool sameCounts = builtCulled && builtFull && culled.positions.Size() == full.positions.Size() &&
								culled.quads.Size() == full.quads.Size();
		if (sameCounts) {
			for (usize v = 0u; v < full.positions.Size(); ++v) {
				const NkVec3f &a = culled.positions[v];
				const NkVec3f &b = full.positions[v];
				movedVertices += (a.x != b.x || a.y != b.y || a.z != b.z) ? 1u : 0u;
				otherRegions += culled.regions[v] != full.regions[v] ? 1u : 0u;
			}
			for (usize q = 0u; q < full.quads.Size(); ++q) {
				otherIndices += culled.quads[q] != full.quads[q] ? 1u : 0u;
			}
		}
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "%u volumes ; %u et %u sommets ; %u sommets déplacés, %u régions et %u indices différents (attendu 0)",
				   (uint32)volume.primitives.Size(), (uint32)culled.positions.Size(), (uint32)full.positions.Size(),
				   movedVertices, otherRegions, otherIndices);
		Check(sameCounts && movedVertices == 0u && otherRegions == 0u && otherIndices == 0u, "ecart/meme-maillage-au-bit",
			  detail);
	}

	/** @brief Les faces retournées d'un maillage (normale contre le gradient du champ en son centre). */
	uint32 CountFlipped(const NkImplicitVolume &volume, const NkImplicitMesh &mesh) {
		uint32 flipped = 0u;
		const uint32 faces = (uint32)(mesh.quads.Size() / 4u);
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
			flipped += (normal.x * gradient.x + normal.y * gradient.y + normal.z * gradient.z > 0.f) ? 0u : 1u;
		}
		return flipped;
	}

	/**
	 * @brief Une coupelle : une paroi creusée dans un ellipsoïde (comme un pavillon d'oreille), au bord fin.
	 * @details Banc de couverture : le maillage d'une paroi creusée reste orienté et sur f = 0. Il ne départage pas
	 *          les deux départs du sommet (centre de la case ou point moyen, NkImplicitMeshParams::massPointStart) :
	 *          les deux y passent. Ses contre-épreuves sont celles du maillage (1 coupe la reprojection, 3 ignore le
	 *          creux).
	 */
	void BenchThinWall() {
		const float32 cellSize = 0.03f;
		NkImplicitVolume volume;
		NkImplicitPrimitive shell;
		shell.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		shell.a = V3(0.f, 0.f, 0.f);
		shell.halfAxes = V3(0.065f, 0.29f, 0.33f);
		shell.region = 1u;
		NkImplicitPrimitive hollow = shell;
		hollow.operation = NkImplicitOperation::NK_ImplicitOperation_Subtract;
		hollow.a = V3(0.065f, -0.02f, 0.f);
		hollow.halfAxes = V3(0.06f, 0.185f, 0.22f);
		hollow.blend = 0.04f;
		hollow.region = 0u;
		volume.primitives.PushBack(shell);
		volume.primitives.PushBack(hollow);
		NkImplicitMesh mesh;
		if (!Build("coupelle", volume, cellSize, mesh)) {
			return;
		}
		const uint32 flipped = CountFlipped(volume, mesh);
		const uint32 faces = (uint32)(mesh.quads.Size() / 4u);
		const float32 worstField = WorstField(volume, mesh);
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "%u faces retournées sur %u, plus grand |f| %.6f (borne h/100 = %.6f)",
				   flipped, faces, (double)worstField, (double)(0.01f * cellSize));
		Check(flipped == 0u && worstField < 0.01f * cellSize, "coupelle/paroi-mince", detail);

		// Le départ au point moyen (réglage éteint par défaut) : un maillage aussi juste, et bien branché (il diffère
		// du départ au centre ; la contre-épreuve 1, qui impose le centre, le rend identique).
		NkImplicitMeshParams params;
		params.cellSize = cellSize;
		params.massPointStart = true;
		NkImplicitMesh massMesh;
		if (!BuildWith("coupelle-point-moyen", volume, params, massMesh)) {
			return;
		}
		const uint32 massFlipped = CountFlipped(volume, massMesh);
		const float32 massWorst = WorstField(volume, massMesh);
		uint32 moved = 0u;
		if (massMesh.positions.Size() == mesh.positions.Size()) {
			for (usize v = 0u; v < mesh.positions.Size(); ++v) {
				const NkVec3f &a = mesh.positions[v];
				const NkVec3f &b = massMesh.positions[v];
				moved += (a.x != b.x || a.y != b.y || a.z != b.z) ? 1u : 0u;
			}
		} else {
			moved = (uint32)massMesh.positions.Size();
		}
		NkSnprintf(detail, sizeof(detail), "%u faces retournées, |f| %.6f, %u sommets autres qu'au départ centre",
				   massFlipped, (double)massWorst, moved);
		Check(massFlipped == 0u && massWorst < 0.01f * cellSize && moved > 0u, "coupelle/depart-point-moyen", detail);
	}

	/**
	 * @brief La région d'un globe posé dans une orbite creusée : celle du globe, pas celle du crâne.
	 * @details Une grande sphère (région 1), une orbite creusée sur son flanc, puis un globe (région 2) uni dans
	 *          l'orbite. Sur la partie visible du globe, le crâne est négatif (le point est dans le crâne creusé) :
	 *          la règle du plus enfoncé donnait la région 1 ; celle du volume qui fait la surface donne la 2.
	 */
	void BenchSocketRegion() {
		const float32 cellSize = 0.04f;
		NkImplicitVolume volume;
		volume.primitives.PushBack(
			Sphere(V3(0.f, 0.f, 0.f), 1.f, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 1u));
		volume.primitives.PushBack(
			Sphere(V3(1.f, 0.f, 0.f), 0.4f, NkImplicitOperation::NK_ImplicitOperation_Subtract, 0.f, 0u));
		volume.primitives.PushBack(
			Sphere(V3(0.75f, 0.f, 0.f), 0.3f, NkImplicitOperation::NK_ImplicitOperation_Union, 0.f, 2u));
		NkImplicitMesh mesh;
		if (!Build("globe-orbite", volume, cellSize, mesh)) {
			return;
		}
		uint32 onGlobe = 0u;
		uint32 globeWrong = 0u;
		uint32 skull = 0u;
		uint32 skullWrong = 0u;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			const float32 dx = p.x - 0.75f;
			const float32 toGlobe = Abs(math::NkSqrt(dx * dx + p.y * p.y + p.z * p.z) - 0.3f);
			const float32 inSkull = math::NkSqrt(p.x * p.x + p.y * p.y + p.z * p.z) - 1.f;
			if (toGlobe < 1e-3f && inSkull < -0.01f) {
				++onGlobe;
				globeWrong += mesh.regions[v] != 2u ? 1u : 0u;
			} else if (p.x < 0.3f) {
				++skull;
				skullWrong += mesh.regions[v] != 1u ? 1u : 0u;
			}
		}
		char detail[NK_BENCH_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "globe dans l'orbite : %u sommets, %u hors de la région 2 ; crâne : %u sommets, %u hors de la région 1",
				   onGlobe, globeWrong, skull, skullWrong);
		Check(onGlobe >= 20u && globeWrong == 0u && skull >= 100u && skullWrong == 0u, "globe-orbite/regions", detail);
	}

	/**
	 * @brief Le bourrelet d'une articulation : deux capsules qui se suivent, du même rayon R au point commun.
	 * @details Sans fondu, aucun bourrelet (R au point commun) ; avec un fondu k, un anneau de R + k / 4 : c'est la loi
	 *          qui faisait le coude et le genou du mannequin. La contre-épreuve 2 (fondus nuls) fait tomber la seconde.
	 */
	void BenchJoint() {
		const float32 cellSize = 0.02f;
		const float32 radius = 0.2f;
		const float32 blends[2] = {0.f, 0.2f};
		for (uint32 c = 0u; c < 2u; ++c) {
			NkImplicitVolume volume;
			NkImplicitPrimitive upper;
			upper.shape = NkImplicitShape::NK_ImplicitShape_Capsule;
			upper.a = V3(0.f, -0.5f, 0.f);
			upper.b = V3(0.f, 0.f, 0.f);
			upper.radiusA = radius;
			upper.radiusB = radius;
			upper.region = 1u;
			NkImplicitPrimitive lower = upper;
			lower.a = V3(0.f, 0.f, 0.f);
			lower.b = V3(0.f, 0.5f, 0.f);
			lower.blend = blends[c];
			lower.region = 2u;
			volume.primitives.PushBack(upper);
			volume.primitives.PushBack(lower);
			NkImplicitMesh mesh;
			if (!Build(c == 0u ? "articulation-sans-fondu" : "articulation-fondue", volume, cellSize, mesh)) {
				continue;
			}
			float32 widest = 0.f;
			for (usize v = 0u; v < mesh.positions.Size(); ++v) {
				const NkVec3f &p = mesh.positions[v];
				if (Abs(p.y) > 2.f * cellSize) {
					continue;
				}
				const float32 r = math::NkSqrt(p.x * p.x + p.z * p.z);
				widest = r > widest ? r : widest;
			}
			const float32 expected = radius + 0.25f * blends[c];
			char detail[NK_BENCH_DETAIL_MAX];
			NkSnprintf(detail, sizeof(detail), "fondu %.2f : rayon à l'articulation %.4f (attendu R + k/4 = %.4f)",
					   (double)blends[c], (double)widest, (double)expected);
			Check(Abs(widest - expected) < 0.1f * cellSize,
				  c == 0u ? "articulation/sans-bourrelet" : "articulation/bourrelet-k-sur-4", detail);
		}
	}

	/** @brief Lit le mot suivant de la ligne [cursor, end) ; rend faux quand la ligne est finie. */
	bool NextWord(const char *text, usize end, usize &cursor, NkStringView &word) {
		while (cursor < end && (text[cursor] == ' ' || text[cursor] == '\t' || text[cursor] == '\r')) {
			++cursor;
		}
		if (cursor >= end) {
			return false;
		}
		const usize start = cursor;
		while (cursor < end && text[cursor] != ' ' && text[cursor] != '\t' && text[cursor] != '\r') {
			++cursor;
		}
		word = NkStringView(text + start, cursor - start);
		return true;
	}

	/** @brief Vrai si le mot est exactement le littéral. */
	bool WordIs(const NkStringView &word, const char *literal) {
		usize length = 0u;
		while (literal[length] != 0) {
			++length;
		}
		if (word.Length() != length) {
			return false;
		}
		for (usize i = 0u; i < length; ++i) {
			if (word.Data()[i] != literal[i]) {
				return false;
			}
		}
		return true;
	}

	/** @brief Lit `count` nombres à la suite sur la ligne ; rend faux s'il en manque un ou si l'un est mal écrit. */
	bool NextNumbers(const char *text, usize end, usize &cursor, float32 *values, uint32 count) {
		for (uint32 i = 0u; i < count; ++i) {
			NkStringView word;
			if (!NextWord(text, end, cursor, word) || !string::NkParseFloat(word, values[i])) {
				return false;
			}
		}
		return true;
	}

	/**
	 * @brief Lit une RECETTE de volumes : la table de paramètres d'une forme, en texte.
	 * @details Une ligne par volume ; `#` ouvre un commentaire ; les longueurs sont en mètres.
	 *            pas h
	 *            [miroir] ellipsoide OP cx cy cz rx ry rz fondu region
	 *            [miroir] capsule    OP ax ay az bx by bz rayonA rayonB fondu region
	 *            [miroir] loft       OP ox oy oz exposant fondu region [repere ...]
	 *                     section t cx cy demiLargeur avant arriere      (au moins deux, t croissant)
	 *                     fin
	 *            plafond N                                               (nœuds de grille au plus)
	 *            placement centre|moyen|quadrique                        (départ des sommets ; défaut : centre)
	 *            detente n                                               (passes de détente ; défaut : 2)
	 *            nappes 0|1                                              (un sommet par nappe ; défaut : 1)
	 *            reprise 0|1                                             (faces retournées reprises ; défaut : 1)
	 *            grains 0|1                                              (grains isolés effacés ; défaut : 1)
	 *          OP vaut `+` (unir), `-` (creuser), `&` (intersecter) ou `^` (épaissir : le volume est la région d'une
	 *          couche, son fondu la largeur du passage doux, et la ligne finit par `epaisseur e`, e < 0 amincit).
	 *          `miroir` pose le volume deux fois, la seconde avec x opposé. Un ellipsoïde ou un loft peut finir par
	 *          `repere ux uy uz vx vy vz wx wy wz` (ses trois axes ; par défaut ceux du monde) : pour le loft, la
	 *          largeur suit u, la profondeur v (l'avant du côté négatif), la longueur w. Un loft peut aussi finir par
	 *          `arrondi debut|fin|deux` : ce bout se ferme en pointe ronde (NkImplicitPrimitive::roundLastEnd).
	 *          L'ordre des lignes est l'ordre d'application.
	 * @return false avec la ligne fautive dans `why`.
	 */
	bool ReadRecipe(const NkString &text, NkImplicitVolume &volume, NkImplicitMeshParams &params, char *why,
					uint32 cap) {
		const char *data = text.CStr();
		const usize size = text.Length();
		usize lineStart = 0u;
		uint32 lineNumber = 0u;
		// Un loft se lit sur plusieurs lignes : son volume attend `fin` pour entrer dans la forme.
		bool loftOpen = false;
		bool loftMirrored = false;
		NkImplicitPrimitive loft;
		while (lineStart < size) {
			usize lineEnd = lineStart;
			while (lineEnd < size && data[lineEnd] != '\n') {
				++lineEnd;
			}
			++lineNumber;
			usize cursor = lineStart;
			lineStart = lineEnd + 1u;
			NkStringView word;
			if (!NextWord(data, lineEnd, cursor, word) || word.Data()[0] == '#') {
				continue;
			}
			if (loftOpen) {
				if (WordIs(word, "section")) {
					float32 s[6];
					if (!NextNumbers(data, lineEnd, cursor, s, 6u)) {
						NkSnprintf(why, (usize)cap, "ligne %u : `section` attend 6 nombres", lineNumber);
						return false;
					}
					NkImplicitLoftSection section;
					section.position = s[0];
					section.centerX = s[1];
					section.centerY = s[2];
					section.halfWidth = s[3];
					section.frontDepth = s[4];
					section.backDepth = s[5];
					volume.loftSections.PushBack(section);
					continue;
				}
				if (!WordIs(word, "fin")) {
					NkSnprintf(why, (usize)cap, "ligne %u : `section` ou `fin` attendu dans un loft", lineNumber);
					return false;
				}
				loftOpen = false;
				loft.sectionCount = (uint32)volume.loftSections.Size() - loft.sectionFirst;
				volume.primitives.PushBack(loft);
				if (loftMirrored) {
					loft.a.x = -loft.a.x;
					for (uint32 axis = 0u; axis < 3u; ++axis) {
						loft.axes[axis].x = -loft.axes[axis].x;
					}
					volume.primitives.PushBack(loft);
				}
				continue;
			}
			if (WordIs(word, "pas")) {
				if (!NextNumbers(data, lineEnd, cursor, &params.cellSize, 1u)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `pas` attend un nombre", lineNumber);
					return false;
				}
				continue;
			}
			if (WordIs(word, "plafond")) {
				float32 nodes = 0.f;
				if (!NextNumbers(data, lineEnd, cursor, &nodes, 1u) || !(nodes >= 1.f) || !(nodes < 4.0e9f)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `plafond` attend un nombre de nœuds", lineNumber);
					return false;
				}
				params.maxGridNodes = (uint32)nodes;
				continue;
			}
			if (WordIs(word, "placement")) {
				NkStringView start;
				if (!NextWord(data, lineEnd, cursor, start)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `placement` attend centre, moyen ou quadrique", lineNumber);
					return false;
				}
				params.massPointStart = WordIs(start, "moyen");
				params.quadricStart = WordIs(start, "quadrique");
				if (!params.massPointStart && !params.quadricStart && !WordIs(start, "centre")) {
					NkSnprintf(why, (usize)cap, "ligne %u : placement inconnu (centre, moyen ou quadrique)",
							   lineNumber);
					return false;
				}
				continue;
			}
			if (WordIs(word, "detente")) {
				float32 passes = 0.f;
				if (!NextNumbers(data, lineEnd, cursor, &passes, 1u) || !(passes >= 0.f) || !(passes < 100.f)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `detente` attend un nombre de passes (0 à 99)", lineNumber);
					return false;
				}
				params.relaxPasses = (uint32)passes;
				continue;
			}
			if (WordIs(word, "nappes")) {
				float32 split = 0.f;
				if (!NextNumbers(data, lineEnd, cursor, &split, 1u) || (split != 0.f && split != 1.f)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `nappes` attend 0 ou 1", lineNumber);
					return false;
				}
				params.splitSheets = split == 1.f;
				continue;
			}
			if (WordIs(word, "reprise")) {
				float32 repair = 0.f;
				if (!NextNumbers(data, lineEnd, cursor, &repair, 1u) || (repair != 0.f && repair != 1.f)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `reprise` attend 0 ou 1", lineNumber);
					return false;
				}
				params.repairFlips = repair == 1.f;
				continue;
			}
			if (WordIs(word, "grains")) {
				float32 drop = 0.f;
				if (!NextNumbers(data, lineEnd, cursor, &drop, 1u) || (drop != 0.f && drop != 1.f)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `grains` attend 0 ou 1", lineNumber);
					return false;
				}
				params.dropIsolatedNodes = drop == 1.f;
				continue;
			}
			bool mirrored = false;
			if (WordIs(word, "miroir")) {
				mirrored = true;
				if (!NextWord(data, lineEnd, cursor, word)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `miroir` sans volume", lineNumber);
					return false;
				}
			}
			NkImplicitPrimitive primitive;
			const bool isEllipsoid = WordIs(word, "ellipsoide");
			const bool isLoft = WordIs(word, "loft");
			if (!isEllipsoid && !isLoft && !WordIs(word, "capsule")) {
				NkSnprintf(why, (usize)cap, "ligne %u : volume inconnu (ellipsoide, capsule ou loft attendu)",
						   lineNumber);
				return false;
			}
			NkStringView operation;
			if (!NextWord(data, lineEnd, cursor, operation) || operation.Length() != 1u) {
				NkSnprintf(why, (usize)cap, "ligne %u : opération attendue (+, -, & ou ^)", lineNumber);
				return false;
			}
			if (operation.Data()[0] == '+') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Union;
			} else if (operation.Data()[0] == '-') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Subtract;
			} else if (operation.Data()[0] == '&') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Intersect;
			} else if (operation.Data()[0] == '^') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Thicken;
			} else {
				NkSnprintf(why, (usize)cap, "ligne %u : opération inconnue (+, -, & ou ^)", lineNumber);
				return false;
			}
			float32 n[10];
			const uint32 expected = isEllipsoid ? 8u : (isLoft ? 6u : 10u);
			if (!NextNumbers(data, lineEnd, cursor, n, expected)) {
				NkSnprintf(why, (usize)cap, "ligne %u : %u nombres attendus", lineNumber, expected);
				return false;
			}
			if (isEllipsoid) {
				primitive.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
				primitive.a = V3(n[0], n[1], n[2]);
				primitive.halfAxes = V3(n[3], n[4], n[5]);
				primitive.blend = n[6];
				primitive.region = (uint32)n[7];
			} else if (isLoft) {
				primitive.shape = NkImplicitShape::NK_ImplicitShape_Loft;
				primitive.a = V3(n[0], n[1], n[2]);
				primitive.exponent = n[3];
				primitive.blend = n[4];
				primitive.region = (uint32)n[5];
			} else {
				primitive.shape = NkImplicitShape::NK_ImplicitShape_Capsule;
				primitive.a = V3(n[0], n[1], n[2]);
				primitive.b = V3(n[3], n[4], n[5]);
				primitive.radiusA = n[6];
				primitive.radiusB = n[7];
				primitive.blend = n[8];
				primitive.region = (uint32)n[9];
			}
			// En fin de ligne : le repère (ellipsoïde tourné, loft couché) et l'épaisseur (couche `^`), dans l'ordre
			// voulu.
			bool thicknessRead = false;
			NkStringView trailing;
			while (NextWord(data, lineEnd, cursor, trailing) && trailing.Data()[0] != '#') {
				if (WordIs(trailing, "epaisseur")) {
					if (!NextNumbers(data, lineEnd, cursor, &primitive.thickness, 1u)) {
						NkSnprintf(why, (usize)cap, "ligne %u : `epaisseur` attend un nombre", lineNumber);
						return false;
					}
					thicknessRead = true;
					continue;
				}
				if (isLoft && WordIs(trailing, "arrondi")) {
					NkStringView ends;
					const bool named = NextWord(data, lineEnd, cursor, ends);
					const bool both = named && WordIs(ends, "deux");
					primitive.roundFirstEnd = named && (both || WordIs(ends, "debut"));
					primitive.roundLastEnd = named && (both || WordIs(ends, "fin"));
					if (!primitive.roundFirstEnd && !primitive.roundLastEnd) {
						NkSnprintf(why, (usize)cap, "ligne %u : `arrondi` attend debut, fin ou deux", lineNumber);
						return false;
					}
					continue;
				}
				float32 frame[9];
				if ((isEllipsoid || isLoft) && WordIs(trailing, "repere") &&
					NextNumbers(data, lineEnd, cursor, frame, 9u)) {
					for (uint32 axis = 0u; axis < 3u; ++axis) {
						primitive.axes[axis] = V3(frame[axis * 3u], frame[axis * 3u + 1u], frame[axis * 3u + 2u]);
					}
					continue;
				}
				NkSnprintf(why, (usize)cap,
						   "ligne %u : en fin de ligne, `repere` et 9 nombres (ellipsoïde, loft), `arrondi` (loft) ou "
						   "`epaisseur e`",
						   lineNumber);
				return false;
			}
			if ((primitive.operation == NkImplicitOperation::NK_ImplicitOperation_Thicken) != thicknessRead) {
				NkSnprintf(why, (usize)cap, "ligne %u : `epaisseur e` va avec l'opération `^`, et seulement elle",
						   lineNumber);
				return false;
			}
			if (isLoft) {
				loftOpen = true;
				loftMirrored = mirrored;
				loft = primitive;
				loft.sectionFirst = (uint32)volume.loftSections.Size();
				continue;
			}
			volume.primitives.PushBack(primitive);
			if (mirrored) {
				primitive.a.x = -primitive.a.x;
				primitive.b.x = -primitive.b.x;
				for (uint32 axis = 0u; axis < 3u; ++axis) {
					primitive.axes[axis].x = -primitive.axes[axis].x;
				}
				volume.primitives.PushBack(primitive);
			}
		}
		if (loftOpen) {
			NkSnprintf(why, (usize)cap, "fin de recette : un loft sans `fin`");
			return false;
		}
		return true;
	}

} // namespace

nkentseu::int32 NkBenchMannequinExport(const char *recipePath, const char *objPath) {
	nkFailures = 0;
	nkChecks = 0;
	NkPrintfOutput("mannequin de contrôle : une recette de volumes fondus, maillée en quads\n");
	char detail[NK_BENCH_DETAIL_MAX];
	char why[NK_BENCH_DETAIL_MAX] = {0};
	NkImplicitVolume volume;
	NkImplicitMeshParams params;
	// Le pas d'une recette qui n'en donne pas.
	params.cellSize = 0.008f;
	bool read = false;
	if (recipePath && objPath) {
		const NkString text = NkFile::ReadAllText(recipePath);
		read = text.Length() > 0u && ReadRecipe(text, volume, params, why, NK_BENCH_DETAIL_MAX);
	}
	const float32 cellSize = params.cellSize;
	const char *start = params.quadricStart ? "quadrique" : (params.massPointStart ? "moyen" : "centre");
	NkSnprintf(detail, sizeof(detail),
			   "%u volumes, %u sections de loft, pas %.4f, départ %s, détente %u, nappes %u, reprise %u, grains %u %s",
			   (uint32)volume.primitives.Size(), (uint32)volume.loftSections.Size(), (double)cellSize, start,
			   params.relaxPasses, params.splitSheets ? 1u : 0u, params.repairFlips ? 1u : 0u,
			   params.dropIsolatedNodes ? 1u : 0u, why);
	Check(read && volume.primitives.Size() > 0u, "mannequin/recette-lue", detail);
	NkImplicitMesh mesh;
	if (!read || !BuildWith("mannequin", volume, params, mesh)) {
		NkPrintfOutput("usage : --mannequin <recette.txt> <sortie.obj>\n");
		NkFflushAll();
		return 1;
	}
	CheckClosedSurface("mannequin", volume, mesh);
	const float32 worstField = WorstField(volume, mesh);
	NkSnprintf(detail, sizeof(detail), "plus grand |f| %.7f (borne 1e-4)", (double)worstField);
	Check(worstField < 1e-4f, "mannequin/sur-f-egale-0", detail);

	// Chaque soustraction doit avoir creusé : des sommets du maillage reposent SUR le volume soustrait. Sa distance
	// se lit en le posant seul dans une forme (le premier volume d'une liste est toujours une union).
	uint32 subtractions = 0u;
	uint32 carved = 0u;
	uint32 fewest = 0xFFFFFFFFu;
	for (usize i = 1u; i < volume.primitives.Size(); ++i) {
		if (volume.primitives[i].operation != NkImplicitOperation::NK_ImplicitOperation_Subtract) {
			continue;
		}
		++subtractions;
		NkImplicitVolume alone;
		alone.primitives.PushBack(volume.primitives[i]);
		// Un loft désigne ses sections par leur indice dans la table : la table le suit.
		if (volume.primitives[i].shape == NkImplicitShape::NK_ImplicitShape_Loft) {
			alone.loftSections = volume.loftSections;
		}
		uint32 onIt = 0u;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			if (Abs(NkImplicitEvaluate(alone, mesh.positions[v])) < 0.1f * cellSize) {
				++onIt;
			}
		}
		carved += onIt >= 6u ? 1u : 0u;
		fewest = onIt < fewest ? onIt : fewest;
	}
	NkSnprintf(detail, sizeof(detail),
			   "%u soustractions sur %u ont creusé (au moins 6 sommets chacune ; la moins servie : %u)", carved,
			   subtractions, subtractions > 0u ? fewest : 0u);
	Check(carved == subtractions, "mannequin/soustractions-creusees", detail);

	bool written = false;
	NkFile file;
	if (file.Open(objPath, NkFileMode::NK_FileMode_Write_Binary)) {
		char line[128];
		bool ok = true;
		for (usize v = 0u; ok && v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			const int length =
				NkSnprintf(line, sizeof(line), "v %.6f %.6f %.6f\n", (double)p.x, (double)p.y, (double)p.z);
			ok = length > 0 && file.Write(line, (usize)length) == (usize)length;
		}
		// Les faces se rangent par région (`usemtl region_<n>`) : un visualiseur peint chaque pièce sans rien
		// redessiner. La région d'une face est celle que portent le plus de ses quatre sommets (la première à égalité).
		const usize faceCount = mesh.quads.Size() / 4u;
		NkVector<uint32> faceRegion;
		faceRegion.Resize(faceCount);
		uint32 highestRegion = 0u;
		for (usize f = 0u; f < faceCount; ++f) {
			uint32 best = mesh.regions[mesh.quads[f * 4u]];
			uint32 bestVotes = 0u;
			for (uint32 k = 0u; k < 4u; ++k) {
				const uint32 candidate = mesh.regions[mesh.quads[f * 4u + k]];
				uint32 votes = 0u;
				for (uint32 j = 0u; j < 4u; ++j) {
					votes += mesh.regions[mesh.quads[f * 4u + j]] == candidate ? 1u : 0u;
				}
				if (votes > bestVotes) {
					best = candidate;
					bestVotes = votes;
				}
			}
			faceRegion[f] = best;
			highestRegion = best > highestRegion ? best : highestRegion;
		}
		NkVector<uint32> regionFaces;
		regionFaces.Resize((usize)highestRegion + 1u);
		for (usize r = 0u; r <= (usize)highestRegion; ++r) {
			regionFaces[r] = 0u;
		}
		for (usize f = 0u; f < faceCount; ++f) {
			++regionFaces[faceRegion[f]];
		}
		for (uint32 r = 0u; ok && r <= highestRegion; ++r) {
			if (regionFaces[r] == 0u) {
				continue;
			}
			const int header = NkSnprintf(line, sizeof(line), "usemtl region_%u\n", r);
			ok = header > 0 && file.Write(line, (usize)header) == (usize)header;
			for (usize f = 0u; ok && f < faceCount; ++f) {
				if (faceRegion[f] != r) {
					continue;
				}
				const int length = NkSnprintf(line, sizeof(line), "f %u %u %u %u\n", mesh.quads[f * 4u] + 1u,
											  mesh.quads[f * 4u + 1u] + 1u, mesh.quads[f * 4u + 2u] + 1u,
											  mesh.quads[f * 4u + 3u] + 1u);
				ok = length > 0 && file.Write(line, (usize)length) == (usize)length;
			}
		}
		// Où sont les faces retournées (normale contre le gradient du champ en leur centre) : une ligne de commentaire
		// chacune, que les visualiseurs ignorent et que les instruments de mesure relisent.
		for (usize f = 0u; ok && f < faceCount; ++f) {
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
			if (normal.x * gradient.x + normal.y * gradient.y + normal.z * gradient.z > 0.f) {
				continue;
			}
			const int length = NkSnprintf(line, sizeof(line), "# retournee %.6f %.6f %.6f\n", (double)center.x,
										  (double)center.y, (double)center.z);
			ok = length > 0 && file.Write(line, (usize)length) == (usize)length;
		}
		// Une écriture n'est réussie qu'une fois la fermeture réussie.
		written = file.Close() && ok;
	}
	Check(written, "mannequin/fichier-ecrit", objPath);
	NkPrintfOutput("%d critères, %d rouges\n", nkChecks, nkFailures);
	NkFflushAll();
	return nkFailures == 0 ? 0 : 1;
}

nkentseu::int32 NkBenchImplicitVolumeRun() {
	nkFailures = 0;
	nkChecks = 0;
	NkPrintfOutput("volumes implicites : NkImplicitVolume fondu et maillé en quads, sur des formes synthétiques\n");
	BenchSphere();
	BenchNeck();
	BenchSocket();
	BenchLens();
	BenchCapsule();
	BenchRefusals();
	BenchLoft();
	BenchCulling();
	BenchJoint();
	BenchSocketRegion();
	BenchThinWall();
	NkBenchImplicitPlacementRun(nkChecks, nkFailures);
	NkBenchImplicitThicknessRun(nkChecks, nkFailures);
	NkBenchImplicitSheetsRun(nkChecks, nkFailures);
	NkPrintfOutput("%d critères, %d rouges\n", nkChecks, nkFailures);
	NkFflushAll();
	return nkFailures == 0 ? 0 : 1;
}
