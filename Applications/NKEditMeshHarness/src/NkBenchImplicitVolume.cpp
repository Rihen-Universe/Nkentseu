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
	 *          OP vaut `+` (unir), `-` (creuser) ou `&` (intersecter). `miroir` pose le volume deux fois, la seconde
	 *          avec x opposé. L'ordre des lignes est l'ordre d'application.
	 * @return false avec la ligne fautive dans `why`.
	 */
	bool ReadRecipe(const NkString &text, NkImplicitVolume &volume, float32 &cellSize, char *why, uint32 cap) {
		const char *data = text.CStr();
		const usize size = text.Length();
		usize lineStart = 0u;
		uint32 lineNumber = 0u;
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
			if (WordIs(word, "pas")) {
				if (!NextNumbers(data, lineEnd, cursor, &cellSize, 1u)) {
					NkSnprintf(why, (usize)cap, "ligne %u : `pas` attend un nombre", lineNumber);
					return false;
				}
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
			if (!isEllipsoid && !WordIs(word, "capsule")) {
				NkSnprintf(why, (usize)cap, "ligne %u : volume inconnu (ellipsoide ou capsule attendu)", lineNumber);
				return false;
			}
			NkStringView operation;
			if (!NextWord(data, lineEnd, cursor, operation) || operation.Length() != 1u) {
				NkSnprintf(why, (usize)cap, "ligne %u : opération attendue (+, - ou &)", lineNumber);
				return false;
			}
			if (operation.Data()[0] == '+') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Union;
			} else if (operation.Data()[0] == '-') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Subtract;
			} else if (operation.Data()[0] == '&') {
				primitive.operation = NkImplicitOperation::NK_ImplicitOperation_Intersect;
			} else {
				NkSnprintf(why, (usize)cap, "ligne %u : opération inconnue (+, - ou &)", lineNumber);
				return false;
			}
			float32 n[10];
			const uint32 expected = isEllipsoid ? 8u : 10u;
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
			} else {
				primitive.shape = NkImplicitShape::NK_ImplicitShape_Capsule;
				primitive.a = V3(n[0], n[1], n[2]);
				primitive.b = V3(n[3], n[4], n[5]);
				primitive.radiusA = n[6];
				primitive.radiusB = n[7];
				primitive.blend = n[8];
				primitive.region = (uint32)n[9];
			}
			volume.primitives.PushBack(primitive);
			if (mirrored) {
				primitive.a.x = -primitive.a.x;
				primitive.b.x = -primitive.b.x;
				volume.primitives.PushBack(primitive);
			}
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
	float32 cellSize = 0.008f;
	bool read = false;
	if (recipePath && objPath) {
		const NkString text = NkFile::ReadAllText(recipePath);
		read = text.Length() > 0u && ReadRecipe(text, volume, cellSize, why, NK_BENCH_DETAIL_MAX);
	}
	NkSnprintf(detail, sizeof(detail), "%u volumes, pas %.4f %s", (uint32)volume.primitives.Size(), (double)cellSize,
			   why);
	Check(read && volume.primitives.Size() > 0u, "mannequin/recette-lue", detail);
	NkImplicitMesh mesh;
	if (!read || !Build("mannequin", volume, cellSize, mesh)) {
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
		for (usize f = 0u; ok && f < mesh.quads.Size() / 4u; ++f) {
			const int length =
				NkSnprintf(line, sizeof(line), "f %u %u %u %u\n", mesh.quads[f * 4u] + 1u, mesh.quads[f * 4u + 1u] + 1u,
						   mesh.quads[f * 4u + 2u] + 1u, mesh.quads[f * 4u + 3u] + 1u);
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
	NkPrintfOutput("%d critères, %d rouges\n", nkChecks, nkFailures);
	NkFflushAll();
	return nkFailures == 0 ? 0 : 1;
}
