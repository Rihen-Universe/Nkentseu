/**
 * @file NkBenchImplicitSheets.cpp
 * @brief Le banc des nappes d'une case, des bouts de loft arrondis et des grains isolés (NkImplicitVolume) : moins
 *        de faces retournées là où la surface est plus fine qu'une case ou se referme en dôme presque plat.
 * @details Appelé par `--volumes-implicites` (NkBenchImplicitVolumeRun). Formes SYNTHÉTIQUES seulement, chacune
 *          maillée à plusieurs calages de la grille (une petite sphère d'appui, loin, fixe le coin bas de la grille ;
 *          la forme glisse d'une fraction de case) :
 *            - nappes/fente-fine : une sphère creusée d'une fente inclinée plus fine qu'une case (comme une bouche
 *              ou le coin d'une paupière) ; un sommet par nappe (NkImplicitMeshParams::splitSheets) contre un seul
 *              par case, dans le même binaire ;
 *            - bout-arrondi/dome : un loft en dôme de sphère dont la dernière section est petite (le sommet d'un
 *              crâne), coiffé à plat ou arrondi (NkImplicitPrimitive::roundLastEnd), dans le même binaire ;
 *            - grains/isoles : une sphère et des grains plus petits que deux cases, effacés ou gardés
 *              (NkImplicitMeshParams::dropIsolatedNodes), dans le même binaire.
 *          Les deux premières formes passent aussi la reprise des faces retournées (NkImplicitMeshParams::repairFlips),
 *          et l'ancien maillage (un sommet par case, rien de repris) sert de négatif dans le même binaire. Sous la
 *          résolution (le bord d'une fente qui tend vers zéro), des défauts restent : les critères tiennent le gain
 *          mesuré, le reste est écrit dans leur détail.
 *          Les mesures de chaque calage s'affichent en lignes MESURE ; les critères portent sur leurs totaux.
 *          Contre-épreuves : NK_IMPLICIT_MUTE=10 (un sommet par case), 11 (bouts coiffés à plat), 12 (rien de
 *          repris) et 13 (grains gardés) doivent chacune rougir au moins un des trois critères.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkBenchVolumes.h"

#include "NKRenderer/Mesh/NkImplicitVolume.h"
#include "NKRenderer/Mesh/NkMeshAnalysis.h"

#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	const uint32 NK_SHEETS_DETAIL_MAX = 256u;

	/** @brief Le nombre de calages de la grille essayés par forme. */
	const uint32 NK_SHEETS_SHIFTS = 4u;

	/** @brief Les compteurs du banc appelant, le temps d'un passage. */
	int32 *nkSheetsChecks = nullptr;
	int32 *nkSheetsFailures = nullptr;

	/** @brief Note un critère dans les compteurs de l'appelant et l'affiche avec sa mesure. */
	void Check(bool ok, const char *name, const char *detail) {
		++*nkSheetsChecks;
		if (!ok) {
			++*nkSheetsFailures;
		}
		NkPrintfOutput("%-6s %-40s %s\n", ok ? "OK" : "ROUGE", name, detail);
	}

	float32 Abs(float32 x) {
		return x < 0.f ? -x : x;
	}

	float32 Max(float32 a, float32 b) {
		return a > b ? a : b;
	}

	NkVec3f V3(float32 x, float32 y, float32 z) {
		NkVec3f v;
		v.x = x;
		v.y = y;
		v.z = z;
		return v;
	}

	/** @brief Ce qu'un maillage a de faux : faces retournées, arêtes non variétés, plus grand |f| aux sommets. */
	struct NkSheetsDefects {
			/** @brief Vrai si le maillage a été fait. */
			bool built = false;
			/** @brief Les faces dont la normale va contre le gradient du champ en leur centre. */
			uint32 flipped = 0u;
			/** @brief Les arêtes portées par plus de deux faces. */
			uint32 nonManifold = 0u;
			/** @brief Le plus grand |f| aux sommets. */
			float32 worstField = 0.f;
	};

	/** @brief Maille une forme et compte ses défauts. */
	NkSheetsDefects Measure(const NkImplicitVolume &volume, const NkImplicitMeshParams &params) {
		NkSheetsDefects defects;
		NkImplicitMesh mesh;
		char why[NK_SHEETS_DETAIL_MAX] = {0};
		defects.built = NkImplicitBuildMesh(volume, params, mesh, why, NK_SHEETS_DETAIL_MAX);
		if (!defects.built) {
			NkPrintfOutput("       refus inattendu : %s\n", why);
			return defects;
		}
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
			defects.flipped += (normal.x * gradient.x + normal.y * gradient.y + normal.z * gradient.z > 0.f) ? 0u : 1u;
		}
		NkEditMesh edit;
		if (NkImplicitMeshToEditMesh(mesh, edit)) {
			defects.nonManifold = NkMeshAnalysis::Analyze(edit, 1e-6f).nonManifoldEdges;
		}
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const float32 value = Abs(NkImplicitEvaluate(volume, mesh.positions[v]));
			defects.worstField = value > defects.worstField ? value : defects.worstField;
		}
		return defects;
	}

	/** @brief La petite sphère d'appui, loin sous la forme : elle fixe le coin bas de la grille. */
	NkImplicitPrimitive Anchor(const NkVec3f &low) {
		NkImplicitPrimitive anchor;
		anchor.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		anchor.a = V3(low.x + 0.02f, low.y + 0.02f, low.z + 0.02f);
		anchor.halfAxes = V3(0.02f, 0.02f, 0.02f);
		anchor.region = 9u;
		return anchor;
	}

	/** @brief Le décalage de la forme au calage s : des fractions de case différentes sur chaque axe. */
	NkVec3f Shift(uint32 s, float32 h) {
		const float32 t = (float32)s / (float32)NK_SHEETS_SHIFTS;
		return V3(0.37f * t * h, 0.61f * t * h, t * h);
	}

	/**
	 * @brief Une sphère de rayon 0,3 creusée d'une fente inclinée d'épaisseur 0,7 case, ouverte sur son avant.
	 * @param shift Le décalage de la forme (le calage de la grille).
	 * @param h Le pas de la grille.
	 */
	NkImplicitVolume ThinSlit(const NkVec3f &shift, float32 h) {
		NkImplicitVolume volume;
		volume.primitives.PushBack(Anchor(V3(-0.55f, -0.55f, -0.55f)));
		NkImplicitPrimitive ball;
		ball.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		ball.a = shift;
		ball.halfAxes = V3(0.3f, 0.3f, 0.3f);
		ball.region = 1u;
		volume.primitives.PushBack(ball);
		// La fente : tournée de 25 degrés autour de x puis de 15 degrés autour de z.
		const float32 ax = 25.f * 0.0174532925f;
		const float32 az = 15.f * 0.0174532925f;
		const float32 cx = math::NkCos(ax);
		const float32 sx = math::NkSin(ax);
		const float32 cz = math::NkCos(az);
		const float32 sz = math::NkSin(az);
		NkImplicitPrimitive slit;
		slit.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		slit.operation = NkImplicitOperation::NK_ImplicitOperation_Subtract;
		slit.a = V3(shift.x, shift.y - 0.3f, shift.z);
		slit.halfAxes = V3(0.2f, 0.22f, 0.35f * h);
		// Les colonnes de Rz Rx : les axes du repère de la fente.
		slit.axes[0] = V3(cz, sz, 0.f);
		slit.axes[1] = V3(-sz * cx, cz * cx, sx);
		slit.axes[2] = V3(sz * sx, -cz * sx, cx);
		slit.region = 0u;
		volume.primitives.PushBack(slit);
		return volume;
	}

	/**
	 * @brief Un dôme de sphère (rayon 75 mm) en loft, tronqué au sommet sur une section de 5 mm : le sommet d'un
	 * crâne. Les sections suivent la sphère ; l'avant vaut 1,2 fois la largeur, l'arrière 1,4 fois.
	 * @param shift Le décalage de la forme (le calage de la grille).
	 * @param rounded Vrai pour arrondir le bout du sommet (NkImplicitPrimitive::roundLastEnd).
	 */
	NkImplicitVolume Dome(const NkVec3f &shift, bool rounded) {
		NkImplicitVolume volume;
		volume.primitives.PushBack(Anchor(V3(-0.13f, -0.14f, -0.03f)));
		// Profondeurs sous le sommet, en mm ; la sphère passe par 5 mm de demi-largeur au sommet tronqué.
		const float32 depths[8] = {75.f, 40.f, 20.f, 10.f, 6.f, 3.5f, 1.2f, 0.f};
		const float32 radius = 75.f;
		const float32 cut = 0.17f;
		for (uint32 s = 0u; s < 8u; ++s) {
			const float32 t = depths[s] + cut;
			const float32 width = math::NkSqrt(2.f * radius * t - t * t) * 0.001f;
			NkImplicitLoftSection section;
			section.position = (75.f - depths[s]) * 0.001f;
			section.halfWidth = width;
			section.frontDepth = 1.2f * width;
			section.backDepth = 1.4f * width;
			volume.loftSections.PushBack(section);
		}
		NkImplicitPrimitive dome;
		dome.shape = NkImplicitShape::NK_ImplicitShape_Loft;
		dome.a = shift;
		dome.exponent = 2.35f;
		dome.sectionFirst = 0u;
		dome.sectionCount = 8u;
		dome.roundLastEnd = rounded;
		dome.region = 1u;
		volume.primitives.PushBack(dome);
		return volume;
	}

	/** @brief Ajoute les défauts d'un calage au total d'une variante. */
	void Accumulate(NkSheetsDefects &total, const NkSheetsDefects &one) {
		total.built = total.built && one.built;
		total.flipped += one.flipped;
		total.nonManifold += one.nonManifold;
		total.worstField = Max(total.worstField, one.worstField);
	}

	/** @brief Les réglages d'une variante : nappes séparées ou non, faces retournées reprises ou non. */
	NkImplicitMeshParams Variant(float32 h, bool split, bool repair) {
		NkImplicitMeshParams params;
		params.cellSize = h;
		params.splitSheets = split;
		params.repairFlips = repair;
		return params;
	}

	/**
	 * @brief Une sphère de rayon 0,2 et, à côté, huit grains de rayon 0,45 case : quel que soit le calage, au moins
	 * un contient un nœud de la grille, et aucun n'en contient deux (un grain isolé, sous la résolution).
	 */
	NkImplicitVolume Specks(const NkVec3f &shift, float32 h) {
		NkImplicitVolume volume;
		volume.primitives.PushBack(Anchor(V3(-0.55f, -0.55f, -0.55f)));
		NkImplicitPrimitive ball;
		ball.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		ball.a = shift;
		ball.halfAxes = V3(0.2f, 0.2f, 0.2f);
		ball.region = 1u;
		volume.primitives.PushBack(ball);
		for (uint32 n = 0u; n < 8u; ++n) {
			// Trois cases entre deux grains (le même calage sur x), puis une demi-case ou non sur chaque axe : l'un
			// des huit est toujours à moins de 0,433 case d'un nœud, donc le contient (rayon 0,45 case).
			NkImplicitPrimitive speck;
			speck.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
			speck.a = V3(shift.x - 0.36f + 3.f * h * (float32)n + 0.5f * h * (float32)(n & 1u),
						 shift.y + 0.35f + 0.5f * h * (float32)((n >> 1u) & 1u),
						 shift.z + 0.5f * h * (float32)((n >> 2u) & 1u));
			speck.halfAxes = V3(0.45f * h, 0.45f * h, 0.45f * h);
			speck.region = 2u;
			volume.primitives.PushBack(speck);
		}
		return volume;
	}

	/**
	 * @brief grains/isoles : un grain plus petit que la grille disparaît (réglages par défaut) ; gardé (les grains
	 * isolés conservés), il fait sa propre composante de six faces. Euler du tout : 2, la sphère seule (l'appui, de
	 * rayon 0,67 case, est lui aussi un grain : il s'efface ; il ne sert qu'à caler la grille par les bornes).
	 */
	void BenchSpecks() {
		const float32 h = 0.03f;
		int32 eulerDrop = 0;
		int32 eulerKeep = 0;
		bool built = true;
		float32 worst = 0.f;
		for (uint32 s = 0u; s < NK_SHEETS_SHIFTS; ++s) {
			const NkImplicitVolume volume = Specks(Shift(s, h), h);
			NkImplicitMeshParams drop = Variant(h, true, true);
			NkImplicitMeshParams keep = drop;
			keep.dropIsolatedNodes = false;
			NkImplicitMesh a;
			NkImplicitMesh b;
			char why[NK_SHEETS_DETAIL_MAX] = {0};
			NkEditMesh ea;
			NkEditMesh eb;
			const bool ok = NkImplicitBuildMesh(volume, drop, a, why, NK_SHEETS_DETAIL_MAX) &&
							NkImplicitBuildMesh(volume, keep, b, why, NK_SHEETS_DETAIL_MAX) &&
							NkImplicitMeshToEditMesh(a, ea) && NkImplicitMeshToEditMesh(b, eb);
			if (!ok) {
				NkPrintfOutput("       refus inattendu : %s\n", why);
				built = false;
				continue;
			}
			const int32 da = NkMeshAnalysis::Analyze(ea, 1e-6f).euler;
			const int32 db = NkMeshAnalysis::Analyze(eb, 1e-6f).euler;
			eulerDrop += da;
			eulerKeep += db;
			for (usize v = 0u; v < a.positions.Size(); ++v) {
				worst = Max(worst, Abs(NkImplicitEvaluate(volume, a.positions[v])));
			}
			NkPrintfOutput("MESURE grains/isoles calage %u : Euler %d (grains effacés), %d (gardés)\n", s, (int)da,
						   (int)db);
		}
		char detail[NK_SHEETS_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "Euler cumulé sur %u calages : %d (attendu %d), grains gardés %d (plus grand) ; |f| %.6f (borne h/10)",
				   NK_SHEETS_SHIFTS, (int)eulerDrop, (int)(2 * NK_SHEETS_SHIFTS), (int)eulerKeep, (double)worst);
		Check(built && eulerDrop == (int32)(2u * NK_SHEETS_SHIFTS) && eulerKeep > eulerDrop && worst < 0.1f * h,
			  "grains/isoles", detail);
	}

	/**
	 * @brief nappes/fente-fine : le maillage par défaut (un sommet par nappe, faces retournées reprises) contre
	 * l'ancien (un sommet par case, rien de repris), dans le même binaire, à quatre calages.
	 */
	void BenchThinSlit() {
		const float32 h = 0.03f;
		NkSheetsDefects current;
		NkSheetsDefects splitOnly;
		NkSheetsDefects repairOnly;
		NkSheetsDefects former;
		current.built = splitOnly.built = repairOnly.built = former.built = true;
		for (uint32 s = 0u; s < NK_SHEETS_SHIFTS; ++s) {
			const NkImplicitVolume volume = ThinSlit(Shift(s, h), h);
			const NkSheetsDefects a = Measure(volume, Variant(h, true, true));
			const NkSheetsDefects b = Measure(volume, Variant(h, true, false));
			const NkSheetsDefects c = Measure(volume, Variant(h, false, true));
			const NkSheetsDefects d = Measure(volume, Variant(h, false, false));
			Accumulate(current, a);
			Accumulate(splitOnly, b);
			Accumulate(repairOnly, c);
			Accumulate(former, d);
			NkPrintfOutput("MESURE nappes/fente-fine calage %u (retournées / non variétés) : défaut %u / %u, |f| %.6f ; "
						   "nappes seules %u / %u ; reprise seule %u / %u ; ancien %u / %u\n",
						   s, a.flipped, a.nonManifold, (double)a.worstField, b.flipped, b.nonManifold, c.flipped,
						   c.nonManifold, d.flipped, d.nonManifold);
		}
		char detail[NK_SHEETS_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "défaut : %u retournées, %u non variétés, |f| %.6f (borne h/10) ; ancien : %u, %u", current.flipped,
				   current.nonManifold, (double)current.worstField, former.flipped, former.nonManifold);
		// La fente est plus fine qu'une case et son bord tend vers zéro : sous la résolution, des défauts restent
		// (mesuré : 60 retournées et 7 non variétés au total, contre 96 et 21). Le critère tient ce qui est gagné :
		// les arêtes non variétés au moins divisées par deux (un sommet par nappe) et les retournées par 1,5 (la
		// reprise). NK_IMPLICIT_MUTE=10 rend 21 non variétés, 12 rend 92 retournées : chacune le rougit.
		Check(current.built && former.built && 2u * current.nonManifold <= former.nonManifold &&
				  3u * current.flipped <= 2u * former.flipped && former.flipped + former.nonManifold > 0u,
			  "nappes/fente-fine", detail);
	}

	/**
	 * @brief bout-arrondi/dome : le sommet arrondi (réglages par défaut) contre la coiffe plate, avec et sans la
	 * reprise des faces retournées, à quatre calages, au pas de 2 mm.
	 */
	void BenchRoundEnd() {
		const float32 h = 0.002f;
		NkSheetsDefects rounded;
		NkSheetsDefects flatRepaired;
		NkSheetsDefects flatFormer;
		rounded.built = flatRepaired.built = flatFormer.built = true;
		for (uint32 s = 0u; s < NK_SHEETS_SHIFTS; ++s) {
			const NkSheetsDefects a = Measure(Dome(Shift(s, h), true), Variant(h, true, true));
			const NkSheetsDefects b = Measure(Dome(Shift(s, h), false), Variant(h, true, true));
			const NkSheetsDefects c = Measure(Dome(Shift(s, h), false), Variant(h, false, false));
			Accumulate(rounded, a);
			Accumulate(flatRepaired, b);
			Accumulate(flatFormer, c);
			NkPrintfOutput("MESURE bout-arrondi/dome calage %u (retournées / non variétés / |f|) : arrondi %u / %u / "
						   "%.6f ; coiffe plate reprise %u / %u / %.6f ; coiffe plate ancienne %u / %u / %.6f\n",
						   s, a.flipped, a.nonManifold, (double)a.worstField, b.flipped, b.nonManifold,
						   (double)b.worstField, c.flipped, c.nonManifold, (double)c.worstField);
		}
		char detail[NK_SHEETS_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "arrondi : %u retournées, %u non variétés, |f| %.6f (borne h/10) ; coiffe plate ancienne : %u, |f| "
				   "%.6f",
				   rounded.flipped, rounded.nonManifold, (double)rounded.worstField, flatFormer.flipped,
				   (double)flatFormer.worstField);
		// Mesuré : arrondi 6 retournées, 13 non variétés et |f| 0,25 mm au total des quatre calages, contre 111
		// retournées et |f| 5,9 mm pour la coiffe plate ancienne. Le critère : retournées divisées par dix, |f| sous
		// h/5. NK_IMPLICIT_MUTE=11 (coiffe plate) rend |f| 3,6 mm, 12 (pas de reprise) 73 retournées : chacune le
		// rougit. Les non variétés qui restent ne sont pas encore localisées (voir l'état du chantier).
		Check(rounded.built && flatFormer.built && 10u * rounded.flipped <= flatFormer.flipped &&
				  rounded.worstField < 0.2f * h && flatFormer.flipped > 0u,
			  "bout-arrondi/dome", detail);
	}

} // namespace

void NkBenchImplicitSheetsRun(nkentseu::int32 &checks, nkentseu::int32 &failures) {
	nkSheetsChecks = &checks;
	nkSheetsFailures = &failures;
	BenchThinSlit();
	BenchRoundEnd();
	BenchSpecks();
	nkSheetsChecks = nullptr;
	nkSheetsFailures = nullptr;
}
