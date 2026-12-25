#pragma once
/**
 * @file NkTraceurGPU.h
 * @brief Le traceur de chemins sur la carte graphique : la même image que NkTraceurChemins, sur la même scène
 *        préparée.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTraceurGPU.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE TRACEUR DE CHEMINS SUR LA CARTE GRAPHIQUE (10/11/2026, rendu-realiste)
// =============================================================================
//  Rodolf (09/11) : « pourquoi le notre n'est pas calcule sur la carte graphique ?
//  on doit pouvoir choisir si on fait le rendu sur la carte graphique ou le
//  processeur. » Ce module rend la MEME image que NkTraceurChemins (processeur) :
//  la meme scene preparee (NkTcEmpaqueter : le meme BVH, les memes matieres, les
//  memes cartes, les memes sources), le meme algorithme ecrit en nuanceur de calcul
//  NkSL (chemin, NEE soleil + RIS, GGX, verre, roulette russe, ecretage), et la
//  meme fin (NkTcFinaliserSommes : le meme debruiteur, la meme exposition).
//  Seul le tirage aleatoire differe (PCG 32 bits par echantillon) : les deux images
//  se rejoignent a convergence. Trois tampons : la scene (vec4), les cartes (uint),
//  la sortie (vec4) -- DX11 n'a que huit vues UAV.
//  Le lancer de rayons materiel (DXR, Vulkan RT) viendra quand le dorsal l'offrira.
// =============================================================================

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/PathTracer/NkTraceurChemins.h"

namespace nkentseu {
	class NkIDevice;
	namespace renderer {

		/// Rend une vue sur la carte graphique (la scene doit etre preparee par NkTcPreparer).
		/// `mutation` : CONTRE-EPREUVE du banc (le nuanceur ne teste plus les ombres). Rend faux et
		/// ecrit pourquoi si le device n'a pas de calcul ou si le nuanceur est refuse.
		bool NkTcRendreGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcReglages &r, const char *png, NkTcStats *stats,
						   bool mutation = false);

		/// (15/11/2026) Libere la PREPARATION GARDEE (NK_TRACEUR_GARDER=1 : nuanceur, tampons, dispositif RTX et
		/// structures d'acceleration gardes d'une vue a l'autre sur la meme scene). L'appelant la libere a la fin de sa
		/// liste et avant de preparer une autre scene ; sans la variable, rien n'est garde et l'appel ne fait rien.
		void NkTcLibererGPU();
		/// (17/11/2026, rendu-realiste-2) LES SOMMES BRUTES de `r.spp` echantillons (4 sections de L x H vec4, comme
		/// NkTcFinaliserSommes les lit), sans fin d'image ni journal par appel : la vue progressive (mode « Realiste » de
		/// NKCraft) les ajoute d'un appel a l'autre et finit elle-meme (NkTcFinaliserSommesRGBA). Avec
		/// `r.garderPreparation`, le nuanceur et les tampons restent d'un appel a l'autre ; `r.graineImage` doit changer a
		/// chaque appel (sinon les memes echantillons reviennent). `*spp` : les echantillons faits.
		bool NkTcSommesGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcReglages &r, NkVector<float32> &o4, int32 *spp);

		/// (19/11/2026, temps-reel-realiste-9) ETAPE 5, BRIQUE 3 : LES RAYONS DES SONDES SUR LA CARTE, sur un dispositif Vulkan
		/// sans fenetre A LUI (le fil de la cuisson ne touche jamais celui de l'image ; le lancer materiel s'il existe). `m`
		/// sondes d'origines `orig3` (m x 3), `n` rayons chacune dans `dirs` (m x n x 3, sonde par sonde), une graine par
		/// sonde ; la meme sortie que NkTcRayonsSonde, sonde par sonde (rad3 : m x n x 3 ; dist et dos : m x n). Le nuanceur :
		/// traceur_chemins.comp.nksl (inchange, lu tel quel) + traceur_sondes.comp.nksl. La scene preparee (NkTcPreparer ou
		/// NkTcPoserLumieres) est televersee au premier appel apres NkTcSondesGPUFinir. Faux (la raison ecrite une fois) :
		/// l'appelant retombe sur le processeur. La signature de NkSdReglages::rayonsLot.
		bool NkTcSondesGPU(const float32 *orig3, int32 m, const float32 *dirs, int32 n, const uint64 *graines, float32 dmax,
						   const NkTcReglages &r, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rayons);
		/// (19/11/2026, temps-reel-realiste-10) BRIQUE 3, SUITE : LE LOT ENTIER SUR LA CARTE -- les directions (la spirale de
		/// Fibonacci tournee par `sonde8` : origine, dmax, quaternion par sonde), les rayons et la REDUCTION en texels.
		/// Sortie : `texels8` = m x kSdTexels^2 x 8 flottants (irradiance rgb, part du ciel ou -1 si la sonde est eteinte ;
		/// moyenne, moyenne du carre de la distance, part du ciel de la sphere, 1), dans l'ordre des texels de NkSdCuire.
		/// La signature de NkSdReglages::lotCarte. Faux : l'appelant fait ce lot (et la suite) autrement.
		bool NkTcSondesLotGPU(const float32 *sonde8, const uint64 *graines, int32 m, int32 n, float32 seuilDos, bool mutation,
							  const NkTcReglages &r, float32 *texels8, uint64 *rayons);
		/// La fin d'une cuisson (son chrono au journal) : la scene televersee RESTE ; la cuisson suivante n'en reecrit que les
		/// lumieres et le ciel (geometrie, cartes et BLAS gardees), sauf si NkTcSondesGPUOublier a ete appele entre-temps.
		void NkTcSondesGPUFinir();
		/// La geometrie, les matieres ou les cartes ont change (NkTcPreparer) : la scene de la carte tombe, la prochaine
		/// cuisson la televerse en entier. Le dispositif et le nuanceur restent.
		void NkTcSondesGPUOublier();

	} // namespace renderer
} // namespace nkentseu
