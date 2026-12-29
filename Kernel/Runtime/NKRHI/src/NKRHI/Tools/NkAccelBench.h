// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkAccelBench.h — (13/11/2026, plan RTX etape 1) le banc des structures d'acceleration du RHI.
// =============================================================================
/**
 * @file NkAccelBench.h
 * @brief Le banc des structures d'accélération (BLAS, TLAS) du RHI et de rayQuery dans NkSL.
 * @ingroup RHIModule
 */
#pragma once
#include "NKCore/NkTypes.h"

namespace nkentseu {

	/**
	 * @fn NkRhiBancAccel
	 * @brief Le banc des structures d'accélération (BLAS, TLAS) : un dispositif Vulkan SANS fenêtre qui les
	 *        demande, une BLAS (un carré de deux triangles) et une TLAS de deux instances (translation, rotation,
	 *        échelle non uniforme), des rayons lancés par rayQuery dans un nuanceur de calcul, comparés
	 *        à l'intersection exacte calculée au processeur (instance touchée et distance). Puis le « non pris en
	 *        charge » : Vulkan sans la demande, et le dorsal logiciel.
	 * @return Le nombre d'échecs (0 = vert).
	 * @note Contre-épreuve : NK_RTX_MUTATION=1 (transformation des instances transposée). (étape 2) Avant :
	 *       rayQuery DANS NkSL -- le GLSL Vulkan, le SPIR-V 1.4 (capacité RayQueryKHR), le refus clair des 7 autres
	 *       cibles, un témoin sans rayQuery qui compile partout ; puis le même programme NkSL tiré sur la carte.
	 *       Contre-épreuves : NK_NKSL_RQ_MUTATION=constante (impact « triangle » écrit « aucun ») et =refus (aucun
	 *       refus). NKCraft : NK_REALISTE=banc_rtx.
	 */
	int32 NkRhiBancAccel();

} // namespace nkentseu
