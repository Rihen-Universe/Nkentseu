/**
 * @file NkBenchImplicitPlacement.cpp
 * @brief Le banc du départ des sommets du maillage des volumes implicites : centre, point moyen, erreur quadratique.
 * @details Appelé par `--volumes-implicites` (NkBenchImplicitVolumeRun). Toutes les formes sont SYNTHÉTIQUES.
 *          Critères :
 *            - lentille/arete-vive : l'intersection de deux sphères a un bord vif (un cercle). Sans détente, le départ
 *              par erreur quadratique (NkImplicitMeshParams::quadricStart) pose les sommets SUR ce bord, là où le
 *              centre et le point moyen le chanfreinent. Mesure : par secteur d'angle autour de l'axe, ce qui manque
 *              au sommet le plus éloigné de l'axe pour atteindre le rayon du bord. NK_IMPLICIT_MUTE=7 (normales
 *              ignorées : le sommet reste au point moyen) doit le rougir.
 *            - depart-dans-sa-case : sans reprojection ni détente, chaque départ est dans SA case (la n-ième case
 *              traversée, dans l'ordre de la grille). NK_IMPLICIT_MUTE=8 (borne à la case retirée) doit le rougir.
 *          Mesures sans verdict (lignes MESURE) : les faces retournées des départs sur une gélule en loft dont les
 *          bouts se ferment sur une section plus petite qu'une case, pour plusieurs calages de la grille, et sur la
 *          coupelle (paroi fine). Elles disent si le réglage gagne partout ; tant qu'il ne gagne pas, il reste éteint.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkBenchVolumes.h"

#include "NKRenderer/Mesh/NkImplicitVolume.h"

#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	const uint32 NK_PLACEMENT_DETAIL_MAX = 256u;

	/** @brief Le nombre de secteurs d'angle autour de l'axe de la lentille (chacun voit deux sommets du bord ou plus).
	 */
	const uint32 NK_PLACEMENT_RIM_SECTORS = 24u;

	/** @brief Les compteurs du banc appelant, le temps d'un passage. */
	int32 *nkPlacementChecks = nullptr;
	int32 *nkPlacementFailures = nullptr;

	/** @brief Le départ d'un sommet demandé au maillage. */
	enum class NkPlacementStart : uint32 {
		NK_PlacementStart_Center = 0,	 ///< Le centre de la case (le défaut).
		NK_PlacementStart_MassPoint = 1, ///< Le point moyen des zéros des arêtes de la case.
		NK_PlacementStart_Quadric = 2	 ///< Le minimum de l'erreur quadratique des plans tangents de ces zéros.
	};

	/** @brief Note un critère dans les compteurs de l'appelant et l'affiche avec sa mesure. */
	void Check(bool ok, const char *name, const char *detail) {
		++*nkPlacementChecks;
		if (!ok) {
			++*nkPlacementFailures;
		}
		NkPrintfOutput("%-6s %-40s %s\n", ok ? "OK" : "ROUGE", name, detail);
	}

	NkVec3f V3(float32 x, float32 y, float32 z) {
		NkVec3f v;
		v.x = x;
		v.y = y;
		v.z = z;
		return v;
	}

	/** @brief Les réglages d'un maillage : pas, départ, détente ; la reprojection reste celle du défaut. */
	NkImplicitMeshParams Params(float32 cellSize, NkPlacementStart start, uint32 relaxPasses) {
		NkImplicitMeshParams params;
		params.cellSize = cellSize;
		params.relaxPasses = relaxPasses;
		params.massPointStart = start == NkPlacementStart::NK_PlacementStart_MassPoint;
		params.quadricStart = start == NkPlacementStart::NK_PlacementStart_Quadric;
		return params;
	}

	/** @brief Maille une forme ; un refus est un critère rouge (avec sa raison), et rend faux. */
	bool Mesh(const char *label, const NkImplicitVolume &volume, const NkImplicitMeshParams &params,
			  NkImplicitMesh &mesh) {
		char why[NK_PLACEMENT_DETAIL_MAX] = {0};
		if (NkImplicitBuildMesh(volume, params, mesh, why, NK_PLACEMENT_DETAIL_MAX)) {
			return true;
		}
		char name[NK_PLACEMENT_DETAIL_MAX];
		NkSnprintf(name, sizeof(name), "%s/maillage", label);
		Check(false, name, why);
		return false;
	}

	/** @brief Une sphère, écrite comme un ellipsoïde aux trois demi-axes égaux (sa distance est alors exacte). */
	NkImplicitPrimitive Sphere(const NkVec3f &center, float32 radius, NkImplicitOperation operation) {
		NkImplicitPrimitive primitive;
		primitive.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		primitive.operation = operation;
		primitive.a = center;
		primitive.halfAxes = V3(radius, radius, radius);
		primitive.region = 1u;
		return primitive;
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

	/** @brief La lentille : l'intersection de deux sphères de rayon 0,5 centrées en x = -0,3 et x = +0,3. */
	NkImplicitVolume Lens() {
		NkImplicitVolume volume;
		volume.primitives.PushBack(Sphere(V3(-0.3f, 0.f, 0.f), 0.5f, NkImplicitOperation::NK_ImplicitOperation_Union));
		volume.primitives.PushBack(
			Sphere(V3(0.3f, 0.f, 0.f), 0.5f, NkImplicitOperation::NK_ImplicitOperation_Intersect));
		return volume;
	}

	/**
	 * @brief Ce qui manque en moyenne aux sommets pour atteindre le bord vif de la lentille.
	 * @details Le bord est le cercle x = 0 de rayon 0,4 autour de l'axe x ; c'est là que la lentille s'éloigne le
	 *          plus de l'axe. Dans chaque secteur d'angle, le sommet le plus loin de l'axe est donc le plus près du
	 *          bord : son manque est 0,4 moins sa distance à l'axe. Un bord chanfreiné manque d'une fraction de case.
	 * @return Le manque moyen sur les secteurs, en unités monde (un secteur vide compte un manque de 0,4).
	 */
	float32 RimGap(const NkImplicitMesh &mesh) {
		const float32 rimRadius = 0.4f;
		const float32 twoPi = 6.28318530718f;
		float32 farthest[NK_PLACEMENT_RIM_SECTORS];
		for (uint32 s = 0u; s < NK_PLACEMENT_RIM_SECTORS; ++s) {
			farthest[s] = 0.f;
		}
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			const float32 radial = math::NkSqrt(p.y * p.y + p.z * p.z);
			float32 angle = math::NkAtan2(p.z, p.y);
			if (angle < 0.f) {
				angle += twoPi;
			}
			uint32 sector = (uint32)(angle / twoPi * (float32)NK_PLACEMENT_RIM_SECTORS);
			sector = sector < NK_PLACEMENT_RIM_SECTORS ? sector : NK_PLACEMENT_RIM_SECTORS - 1u;
			farthest[sector] = radial > farthest[sector] ? radial : farthest[sector];
		}
		float32 gap = 0.f;
		for (uint32 s = 0u; s < NK_PLACEMENT_RIM_SECTORS; ++s) {
			gap += rimRadius - farthest[s];
		}
		return gap / (float32)NK_PLACEMENT_RIM_SECTORS;
	}

	/**
	 * @brief Le bord vif de la lentille : le départ par erreur quadratique s'y pose, le centre et le point moyen non.
	 * @details Sans détente (elle arrondirait le bord pour les trois), reprojection gardée. Critère : le manque du
	 *          départ quadratique est sous la moitié du plus petit des deux autres.
	 */
	void BenchLensRim() {
		const float32 cellSize = 0.05f;
		const NkImplicitVolume volume = Lens();
		NkImplicitMesh center;
		NkImplicitMesh mass;
		NkImplicitMesh quadric;
		NkImplicitMesh relaxed;
		if (!Mesh("lentille-centre", volume, Params(cellSize, NkPlacementStart::NK_PlacementStart_Center, 0u),
				  center) ||
			!Mesh("lentille-point-moyen", volume, Params(cellSize, NkPlacementStart::NK_PlacementStart_MassPoint, 0u),
				  mass) ||
			!Mesh("lentille-quadrique", volume, Params(cellSize, NkPlacementStart::NK_PlacementStart_Quadric, 0u),
				  quadric) ||
			!Mesh("lentille-quadrique-detente", volume,
				  Params(cellSize, NkPlacementStart::NK_PlacementStart_Quadric, 2u), relaxed)) {
			return;
		}
		const float32 centerGap = RimGap(center);
		const float32 massGap = RimGap(mass);
		const float32 quadricGap = RimGap(quadric);
		const float32 relaxedGap = RimGap(relaxed);
		const float32 best = centerGap < massGap ? centerGap : massGap;
		char detail[NK_PLACEMENT_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail),
				   "manque au bord (h = %.3f) : quadrique %.5f ; centre %.5f ; point moyen %.5f (borne : moitié du "
				   "meilleur)",
				   (double)cellSize, (double)quadricGap, (double)centerGap, (double)massGap);
		Check(quadricGap < 0.5f * best, "lentille/arete-vive", detail);
		NkPrintfOutput("MESURE lentille : avec deux passes de détente, le départ quadrique manque le bord de %.5f\n",
					   (double)relaxedGap);
	}

	/**
	 * @brief Les départs sont dans leur case : la n-ième case traversée de la grille porte le n-ième sommet.
	 * @details La grille se refait ici comme le maillage la fait (bornes de la forme, deux cases de marge, valeurs
	 *          aux nœuds), puis chaque départ (sans reprojection ni détente) est comparé à la boîte de sa case.
	 * @return Le nombre de départs hors de leur case ; `cells` reçoit le nombre de cases traversées.
	 */
	uint32 CountOutsideOwnCell(const NkImplicitVolume &volume, const NkImplicitMesh &mesh, float32 h, uint32 &cells) {
		cells = 0u;
		NkVec3f low;
		NkVec3f high;
		if (!NkImplicitBounds(volume, low, high)) {
			return (uint32)mesh.positions.Size();
		}
		low = V3(low.x - 2.f * h, low.y - 2.f * h, low.z - 2.f * h);
		high = V3(high.x + 2.f * h, high.y + 2.f * h, high.z + 2.f * h);
		const uint32 nx = (uint32)((high.x - low.x) / h) + 1u;
		const uint32 ny = (uint32)((high.y - low.y) / h) + 1u;
		const uint32 nz = (uint32)((high.z - low.z) / h) + 1u;
		const float32 tolerance = 1e-5f * h;
		uint32 outside = 0u;
		for (uint32 k = 0u; k < nz; ++k) {
			for (uint32 j = 0u; j < ny; ++j) {
				for (uint32 i = 0u; i < nx; ++i) {
					uint32 inside = 0u;
					for (uint32 corner = 0u; corner < 8u; ++corner) {
						const NkVec3f node = V3(low.x + h * (float32)(i + (corner & 1u)),
												low.y + h * (float32)(j + ((corner >> 1u) & 1u)),
												low.z + h * (float32)(k + ((corner >> 2u) & 1u)));
						inside += NkImplicitEvaluate(volume, node) < 0.f ? 1u : 0u;
					}
					if (inside == 0u || inside == 8u) {
						continue;
					}
					if ((usize)cells < mesh.positions.Size()) {
						const NkVec3f &p = mesh.positions[cells];
						const NkVec3f cellLow =
							V3(low.x + h * (float32)i, low.y + h * (float32)j, low.z + h * (float32)k);
						const bool within = p.x >= cellLow.x - tolerance && p.x <= cellLow.x + h + tolerance &&
											p.y >= cellLow.y - tolerance && p.y <= cellLow.y + h + tolerance &&
											p.z >= cellLow.z - tolerance && p.z <= cellLow.z + h + tolerance;
						outside += within ? 0u : 1u;
					}
					++cells;
				}
			}
		}
		return outside;
	}

	/**
	 * @brief Une gélule en loft le long de z, de 0,4 à 0,6, dont les bouts se ferment sur une section de 2,5 mm (plus
	 *        petite qu'une case de 3 mm), plus une petite sphère fixe sous elle qui tient le bas de la grille.
	 * @param shift Le décalage de la gélule le long de z : il change le calage de la grille sur ses bouts.
	 */
	NkImplicitVolume Capsule(float32 shift) {
		const float32 table[13][3] = {
			{0.400f, 0.002500f, 0.004000f}, {0.402f, 0.009950f, 0.015920f}, {0.407f, 0.018378f, 0.029405f},
			{0.415f, 0.026339f, 0.042143f}, {0.430f, 0.035707f, 0.057131f}, {0.460f, 0.045826f, 0.073321f},
			{0.500f, 0.050000f, 0.080000f}, {0.540f, 0.045826f, 0.073321f}, {0.570f, 0.035707f, 0.057131f},
			{0.585f, 0.026339f, 0.042143f}, {0.593f, 0.018378f, 0.029405f}, {0.598f, 0.009950f, 0.015920f},
			{0.600f, 0.002500f, 0.004000f}};
		NkImplicitVolume volume;
		NkImplicitPrimitive loft;
		loft.shape = NkImplicitShape::NK_ImplicitShape_Loft;
		loft.a = V3(0.f, 0.f, shift);
		loft.exponent = 2.f;
		loft.region = 1u;
		loft.sectionFirst = 0u;
		loft.sectionCount = 13u;
		for (uint32 i = 0u; i < 13u; ++i) {
			NkImplicitLoftSection section;
			section.position = table[i][0];
			section.halfWidth = table[i][1];
			section.frontDepth = table[i][2];
			section.backDepth = table[i][1];
			volume.loftSections.PushBack(section);
		}
		volume.primitives.PushBack(loft);
		volume.primitives.PushBack(
			Sphere(V3(0.f, 0.f, 0.3015f), 0.02f, NkImplicitOperation::NK_ImplicitOperation_Union));
		return volume;
	}

	/** @brief Les départs restent dans leur case, sur la lentille et la gélule (sans reprojection ni détente). */
	void BenchStartInsideCell() {
		uint32 outside = 0u;
		uint32 cells = 0u;
		uint32 vertices = 0u;
		const NkImplicitVolume shapes[2] = {Lens(), Capsule(0.f)};
		const float32 steps[2] = {0.05f, 0.003f};
		for (uint32 s = 0u; s < 2u; ++s) {
			NkImplicitMeshParams params = Params(steps[s], NkPlacementStart::NK_PlacementStart_Quadric, 0u);
			params.projectionSteps = 0u;
			NkImplicitMesh mesh;
			if (!Mesh("depart-dans-sa-case", shapes[s], params, mesh)) {
				return;
			}
			uint32 shapeCells = 0u;
			outside += CountOutsideOwnCell(shapes[s], mesh, steps[s], shapeCells);
			cells += shapeCells;
			vertices += (uint32)mesh.positions.Size();
		}
		char detail[NK_PLACEMENT_DETAIL_MAX];
		NkSnprintf(detail, sizeof(detail), "%u départs hors de leur case sur %u (%u cases traversées refaites)",
				   outside, vertices, cells);
		Check(outside == 0u && cells == vertices, "placement/depart-dans-sa-case", detail);
	}

	/** @brief Les faces retournées des départs sur la gélule, pour six calages de la grille (mesure sans verdict). */
	void MeasureCapsule() {
		const float32 cellSize = 0.003f;
		// Les trois départs, avec la détente du défaut (2 passes) puis sans détente.
		uint32 totals[6] = {0u, 0u, 0u, 0u, 0u, 0u};
		for (uint32 c = 0u; c < 6u; ++c) {
			const float32 shift = 0.0005f * (float32)c;
			const NkImplicitVolume volume = Capsule(shift);
			uint32 flipped[6] = {0u, 0u, 0u, 0u, 0u, 0u};
			for (uint32 p = 0u; p < 6u; ++p) {
				const NkImplicitMeshParams params = Params(cellSize, (NkPlacementStart)(p % 3u), p < 3u ? 2u : 0u);
				NkImplicitMesh mesh;
				if (!Mesh("gelule", volume, params, mesh)) {
					return;
				}
				flipped[p] = CountFlipped(volume, mesh);
				totals[p] += flipped[p];
			}
			NkPrintfOutput("MESURE gelule calage %.1f mm : faces retournées, avec détente centre %u, point moyen %u, "
						   "quadrique %u ; sans détente %u, %u, %u\n",
						   (double)(shift * 1000.f), flipped[0], flipped[1], flipped[2], flipped[3], flipped[4],
						   flipped[5]);
		}
		NkPrintfOutput("MESURE gelule total des six calages : avec détente centre %u, point moyen %u, quadrique %u ; "
					   "sans détente %u, %u, %u\n",
					   totals[0], totals[1], totals[2], totals[3], totals[4], totals[5]);
	}

	/** @brief La coupelle du banc des volumes (paroi fine creusée) : faces retournées et |f| des départs (mesure). */
	void MeasureThinWall() {
		const float32 cellSize = 0.03f;
		NkImplicitVolume volume;
		NkImplicitPrimitive shell;
		shell.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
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
		uint32 flipped[3] = {0u, 0u, 0u};
		for (uint32 p = 0u; p < 3u; ++p) {
			NkImplicitMesh mesh;
			if (!Mesh("coupelle", volume, Params(cellSize, (NkPlacementStart)p, 2u), mesh)) {
				return;
			}
			flipped[p] = CountFlipped(volume, mesh);
		}
		NkPrintfOutput("MESURE coupelle : faces retournées centre %u, point moyen %u, quadrique %u\n", flipped[0],
					   flipped[1], flipped[2]);
	}

} // namespace

void NkBenchImplicitPlacementRun(nkentseu::int32 &checks, nkentseu::int32 &failures) {
	nkPlacementChecks = &checks;
	nkPlacementFailures = &failures;
	NkPrintfOutput("placement des sommets : centre, point moyen, erreur quadratique\n");
	BenchLensRim();
	BenchStartInsideCell();
	MeasureCapsule();
	MeasureThinWall();
	nkPlacementChecks = nullptr;
	nkPlacementFailures = nullptr;
}
