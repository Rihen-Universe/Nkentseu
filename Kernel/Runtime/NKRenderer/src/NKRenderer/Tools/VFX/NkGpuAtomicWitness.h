#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKGPUATOMICWITNESS_H__
#define __NKENTSEU_NKRENDERER_NKGPUATOMICWITNESS_H__
/**
 * @file NkGpuAtomicWitness.h
 * @brief Le témoin des opérations atomiques sur tampon de NkSL : N invocations, un compteur qui doit valoir N.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkGpuAtomicWitness.h — le TÉMOIN des atomiques sur tampon de NkSL (2026-09-05).
// Un noyau NkSL fait `atomicAdd(C.c[0], 1u)` depuis N invocations : le compteur doit
// valoir exactement N sur le device courant (GL, Vulkan ; DX/Metal si le banc les
// atteint). La MUTATION remplace l'atomique par `C.c[0] = C.c[0] + 1u` : le compte doit
// être faux -- un banc qui ne peut pas rougir n'est pas un banc. Second témoin :
// `atomicMax(C.c[1], i)` doit valoir N - 1.
// Pourquoi ici (NKRenderer/Tools/VFX) et pas dans la suite de NkSL : NkSL n'a pas de
// device ; NkSLComputeCheck vérifie le TEXTE sur six cibles, ce témoin vérifie le COMPTE.
// =============================================================================
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Le résultat du témoin des atomiques : a-t-il tourné, et les deux compteurs qu'il a lus.
		 */
		struct NkGpuAtomicResult {
				bool ran = false;	  // le noyau a compilé et tourné
				uint32 add = 0;		  // compteur atomicAdd (attendu : invocations)
				uint32 max = 0;		  // compteur atomicMax (attendu : invocations - 1)
				const char *why = ""; // pourquoi ça n'a pas tourné
		};

		// mutation = true : `+=` ordinaire à la place de atomicAdd (le compte doit être faux).
		/**
		 * @brief Lance un noyau NkSL de `invocations` invocations qui incrémentent un compteur atomique.
		 * @param device Le device sur lequel le noyau tourne.
		 * @param invocations Le nombre d'invocations, donc la valeur attendue du compteur.
		 * @param mutation true : un `+=` ordinaire remplace atomicAdd (contre-épreuve : le compte doit être faux).
		 * @return Les compteurs lus, ou la raison pour laquelle le noyau n'a pas tourné.
		 */
		NkGpuAtomicResult NkGpuAtomicWitness(NkIDevice *device, uint32 invocations, bool mutation);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKGPUATOMICWITNESS_H__
