/**
 * @file NkBenchImplicitThickness.cpp
 * @brief Le banc de l'épaississement des volumes implicites (NK_ImplicitOperation_Thicken) : une couche de vêtement.
 * @details Appelé par `--volumes-implicites` (NkBenchImplicitVolumeRun). Formes SYNTHÉTIQUES seulement : une sphère
 *          de rayon R épaissie de e dans une région (un loft large le long de z, au-dessus de z = 0,1), avec un
 *          passage doux de largeur w au bord de la région. Critères :
 *            - epaisseur/couche : au-dessus du passage, les sommets sont à R + e du centre ; en dessous, à R ; au bord
 *              de la région, à R + e / 2 (le milieu du passage doux) ; la surface reste une variété fermée alors que
 *              la couche (3 cases) dépasse la marge de la grille (2 cases) : les bornes la comptent ;
 *            - epaisseur/amincie : la même avec e < 0 (une couche qui retire, comme un col qui découvre le cou).
 *          Contre-épreuve : NK_IMPLICIT_MUTE=9 (épaississement ignoré) doit rougir les deux.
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

	const uint32 NK_THICKNESS_DETAIL_MAX = 256u;

	/** @brief Les compteurs du banc appelant, le temps d'un passage. */
	int32 *nkThicknessChecks = nullptr;
	int32 *nkThicknessFailures = nullptr;

	/** @brief Note un critère dans les compteurs de l'appelant et l'affiche avec sa mesure. */
	void Check(bool ok, const char *name, const char *detail) {
		++*nkThicknessChecks;
		if (!ok) {
			++*nkThicknessFailures;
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

	/**
	 * @brief Une sphère de rayon `radius` au centre, épaissie de `thickness` dans le loft-région z dans [0,1 ; 1].
	 * @param width La largeur du passage doux au bord de la région (le fondu de l'épaississement).
	 */
	NkImplicitVolume ThickenedSphere(float32 radius, float32 thickness, float32 width) {
		NkImplicitVolume volume;
		NkImplicitPrimitive sphere;
		sphere.shape = NkImplicitShape::NK_ImplicitShape_Ellipsoid;
		sphere.halfAxes = V3(radius, radius, radius);
		sphere.region = 1u;
		volume.primitives.PushBack(sphere);
		NkImplicitLoftSection low;
		low.position = 0.1f;
		low.halfWidth = 1.f;
		low.frontDepth = 1.f;
		low.backDepth = 1.f;
		NkImplicitLoftSection high = low;
		high.position = 1.f;
		volume.loftSections.PushBack(low);
		volume.loftSections.PushBack(high);
		NkImplicitPrimitive layer;
		layer.shape = NkImplicitShape::NK_ImplicitShape_Loft;
		layer.operation = NkImplicitOperation::NK_ImplicitOperation_Thicken;
		layer.sectionFirst = 0u;
		layer.sectionCount = 2u;
		layer.exponent = 2.f;
		layer.blend = width;
		layer.thickness = thickness;
		volume.primitives.PushBack(layer);
		return volume;
	}

	/**
	 * @brief Maille la sphère épaissie et juge ses trois zones : dans la région, hors d'elle, à son bord.
	 * @param name Le nom du critère.
	 * @param thickness L'épaississement (négatif : amincissement).
	 */
	void CheckLayer(const char *name, float32 thickness) {
		const float32 cellSize = 0.01f;
		const float32 radius = 0.3f;
		const float32 width = 0.04f;
		const float32 border = 0.1f;
		const NkImplicitVolume volume = ThickenedSphere(radius, thickness, width);
		NkImplicitMeshParams params;
		params.cellSize = cellSize;
		NkImplicitMesh mesh;
		char why[NK_THICKNESS_DETAIL_MAX] = {0};
		char detail[NK_THICKNESS_DETAIL_MAX];
		if (!NkImplicitBuildMesh(volume, params, mesh, why, NK_THICKNESS_DETAIL_MAX)) {
			NkSnprintf(detail, sizeof(detail), "refus inattendu : %s", why);
			Check(false, name, detail);
			return;
		}
		float32 worstInside = 0.f;
		float32 worstOutside = 0.f;
		float32 borderSum = 0.f;
		uint32 borderCount = 0u;
		for (usize v = 0u; v < mesh.positions.Size(); ++v) {
			const NkVec3f &p = mesh.positions[v];
			const float32 r = math::NkSqrt(p.x * p.x + p.y * p.y + p.z * p.z);
			if (p.z > border + width) {
				worstInside = Abs(r - (radius + thickness)) > worstInside ? Abs(r - (radius + thickness)) : worstInside;
			} else if (p.z < border - width) {
				worstOutside = Abs(r - radius) > worstOutside ? Abs(r - radius) : worstOutside;
			} else if (Abs(p.z - border) < 0.25f * cellSize) {
				borderSum += r - radius;
				++borderCount;
			}
		}
		const float32 borderMean = borderCount > 0u ? borderSum / (float32)borderCount : 0.f;
		NkEditMesh edit;
		const bool poured = NkImplicitMeshToEditMesh(mesh, edit);
		const NkMeshStats stats = NkMeshAnalysis::Analyze(edit, 1e-6f);
		const bool closed = poured && stats.IsClosed() && stats.IsManifold();
		NkSnprintf(detail, sizeof(detail),
				   "e %.3f : dedans %.5f, dehors %.5f (bornes h/10), bord %.5f pour e/2 = %.5f (%u sommets), fermée %s",
				   (double)thickness, (double)worstInside, (double)worstOutside, (double)borderMean,
				   (double)(0.5f * thickness), borderCount, closed ? "oui" : "non");
		const bool ok = worstInside < 0.1f * cellSize && worstOutside < 0.1f * cellSize && borderCount > 0u &&
						Abs(borderMean - 0.5f * thickness) < 0.125f * Abs(thickness) && closed;
		Check(ok, name, detail);
	}

} // namespace

void NkBenchImplicitThicknessRun(nkentseu::int32 &checks, nkentseu::int32 &failures) {
	nkThicknessChecks = &checks;
	nkThicknessFailures = &failures;
	NkPrintfOutput("épaississement : une couche dans une région, avec son passage doux\n");
	// Trois cases d'épaisseur : plus que la marge de deux cases de la grille.
	CheckLayer("epaisseur/couche", 0.03f);
	CheckLayer("epaisseur/amincie", -0.03f);
	nkThicknessChecks = nullptr;
	nkThicknessFailures = nullptr;
}
