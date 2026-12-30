#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKTRACERGPU_H__
#define __NKENTSEU_NKRENDERER_NKTRACERGPU_H__
/**
 * @file NkTracerGPU.h
 * @brief Le traceur de chemins sur la carte graphique : la même image que NkTraceurChemins, sur la même scène
 *        préparée.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTracerGPU.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE TRACEUR DE CHEMINS SUR LA CARTE GRAPHIQUE (10/11/2026)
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
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"

namespace nkentseu {
	class NkIDevice;

	namespace renderer {

		/**
		 * @brief Rend une vue sur la carte graphique (la scene doit etre preparee par NkTcPreparer).
		 * @param device Le device de calcul.
		 * @param cam La caméra.
		 * @param r Les réglages du traceur.
		 * @param png Le chemin de l'image écrite.
		 * @param stats Reçoit le compte rendu.
		 * @param mutation CONTRE-EPREUVE du banc (le nuanceur ne teste plus les ombres).
		 * @return Faux, la raison écrite, si le device n'a pas de calcul, si le nuanceur, le pipeline ou un
		 *         tampon est refusé, ou si la scène ne s'empaquette pas.
		 */
		bool NkTcRendreGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcSettings &r, const char *png,
						   NkTcStats *stats, bool mutation = false);

		/**
		 * @brief (15/11/2026) Libere la PREPARATION GARDEE (NK_TRACEUR_GARDER=1 : nuanceur, tampons, dispositif
		 *        RTX et structures d'acceleration gardes d'une vue a l'autre sur la meme scene).
		 *
		 * L'appelant la libere a la fin de sa liste et avant de preparer une autre scene ; sans la variable, rien
		 * n'est garde et l'appel ne fait rien.
		 */
		void NkTcReleaseGPU();
		/**
		 * @brief (17/11/2026) LES SOMMES BRUTES de `r.spp` echantillons (4 sections de L x H
		 *        vec4, comme NkTcFinaliserSommes les lit), sans fin d'image ni journal par appel.
		 *
		 * La vue progressive (mode « Realiste » de NKCraft) les ajoute d'un appel a l'autre et finit elle-meme
		 * (NkTcFinaliserSommesRGBA). Avec `r.garderPreparation`, le nuanceur et les tampons restent d'un appel a
		 * l'autre ; `r.graineImage` doit changer a chaque appel (sinon les memes echantillons reviennent).
		 * @param device Le device de calcul.
		 * @param cam La caméra.
		 * @param r Les réglages du traceur.
		 * @param o4 Reçoit les sommes.
		 * @param spp Reçoit les echantillons faits.
		 * @return Faux dans les mêmes cas que NkTcRendreGPU.
		 */
		bool NkTcSommesGPU(NkIDevice *device, const NkTcCamera &cam, const NkTcSettings &r, NkVector<float32> &o4,
						   int32 *spp);

		/**
		 * @brief (19/11/2026) ETAPE 5, BRIQUE 3 : LES RAYONS DES SONDES SUR LA CARTE, sur
		 *        un dispositif Vulkan sans fenetre A LUI.
		 *
		 * Le fil de la cuisson ne touche jamais celui de l'image ; le lancer materiel s'il existe. La meme sortie
		 * que NkTcProbeRays, sonde par sonde. Le nuanceur : traceur_chemins.comp.nksl (inchange, lu tel quel)
		 * + traceur_sondes.comp.nksl. La scene preparee (NkTcPreparer ou NkTcSetLights) est televersee au
		 * premier appel apres NkTcGPUProbesFinish. La signature de NkSdSettings::rayonsLot.
		 * @param orig3 Les origines des `m` sondes (m x 3).
		 * @param m Le nombre de sondes.
		 * @param dirs Les `n` directions de chaque sonde (m x n x 3, sonde par sonde).
		 * @param n Le nombre de rayons par sonde.
		 * @param graines Une graine par sonde.
		 * @param dmax La distance maximale d'un rayon.
		 * @param r Les réglages du traceur.
		 * @param rad3 Reçoit la radiance (m x n x 3).
		 * @param dist Reçoit la distance (m x n).
		 * @param dos Reçoit le côté touché (m x n).
		 * @param rays Reçoit le nombre de rayons lancés.
		 * @return Faux (la raison ecrite une fois) : l'appelant retombe sur le processeur.
		 */
		bool NkTcSondesGPU(const float32 *orig3, int32 m, const float32 *dirs, int32 n, const uint64 *graines,
						   float32 dmax, const NkTcSettings &r, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rays);
		/**
		 * @brief (19/11/2026) BRIQUE 3, SUITE : LE LOT ENTIER SUR LA CARTE -- les
		 *        directions, les rayons et la REDUCTION en texels.
		 *
		 * Les directions : la spirale de Fibonacci tournee par `sonde8`. La signature de NkSdSettings::lotCarte.
		 * @param sonde8 Par sonde : origine, dmax, quaternion.
		 * @param graines Une graine par sonde.
		 * @param m Le nombre de sondes.
		 * @param n Le nombre de rayons par sonde.
		 * @param backThreshold Le seuil de la part de rayons qui touchent un dos, au-delà duquel la sonde s'éteint.
		 * @param mutation La contre-épreuve du banc.
		 * @param r Les réglages du traceur.
		 * @param texels8 Reçoit m x kSdTexels^2 x 8 flottants (irradiance rgb, part du ciel ou -1 si la sonde est
		 *        eteinte ; moyenne, moyenne du carre de la distance, part du ciel de la sphere, 1), dans l'ordre
		 *        des texels de NkSdBake.
		 * @param rays Reçoit le nombre de rayons lancés.
		 * @return Faux : l'appelant fait ce lot (et la suite) autrement.
		 */
		bool NkTcSondesLotGPU(const float32 *sonde8, const uint64 *graines, int32 m, int32 n, float32 backThreshold,
							  bool mutation, const NkTcSettings &r, float32 *texels8, uint64 *rays);
		/**
		 * @brief La fin d'une cuisson (son chrono au journal) : la scene televersee RESTE.
		 *
		 * La cuisson suivante n'en reecrit que les lumieres et le ciel (geometrie, cartes et BLAS gardees), sauf
		 * si NkTcSondesGPUOublier a ete appele entre-temps.
		 */
		void NkTcGPUProbesFinish();
		/**
		 * @brief La geometrie, les matieres ou les cartes ont change (NkTcPreparer) : la scene de la carte tombe,
		 *        la prochaine cuisson la televerse en entier. Le dispositif et le nuanceur restent.
		 */
		void NkTcSondesGPUOublier();

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKTRACERGPU_H__
