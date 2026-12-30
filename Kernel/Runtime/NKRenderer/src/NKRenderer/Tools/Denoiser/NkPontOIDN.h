#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPONTOIDN_H__
#define __NKENTSEU_NKRENDERER_NKPONTOIDN_H__
/**
 * @file NkPontOIDN.h
 * @brief Le pont vers Intel Open Image Denoise, utilisé en attendant notre propre débruiteur.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Denoiser/NkPontOIDN.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE PONT VERS INTEL OPEN IMAGE DENOISE (24/11/2026, agent oidn)
// =============================================================================
//  Rodolf (18/11) : « tant qu'on n'a pas developpe le notre, on peut utiliser ce
//  qui existe, mais en memoire qu'on devra concevoir le notre ». OIDN (Apache 2.0,
//  github.com/RenderKit/oidn, 2.5.1) est CHARGE A L'EXECUTION (LoadLibrary) : la
//  construction ne voit ni son en-tete ni sa bibliotheque ; l'API C est redeclaree
//  ici, valeurs relues dans oidn.h 2.5.1. Absent : faux et la raison.
//  INTERNE : seul NkDenoiserSystem.cpp l'inclut (le moteur ne voit que
//  NkDenoiserSystem::DebruiterImage).
// =============================================================================

#include "NKRenderer/Tools/Denoiser/NkDenoiserSystem.h"

namespace nkentseu {
	namespace renderer {
		namespace oidnbridge {

			/**
			 * @brief Charge la bibliotheque (une seule tentative par processus).
			 * @param reason Reçoit la raison si elle manque.
			 * @return Faux si la bibliothèque manque.
			 */
			bool Charger(const char **reason);
			/**
			 * @brief Le filtre RT sur une image en memoire (voir NkDenoiseImage).
			 * @param img L'image à débruiter.
			 * @param summary Reçoit le bilan du passage, et `bilan->raison` en cas d'échec.
			 * @return Faux : rien d'ecrit, la raison est dans `bilan->raison`.
			 */
			bool Debruiter(const NkDenoiseImage &img, NkDenoiseSummary *summary);
			/**
			 * @brief Rend le peripherique, les filtres et les tampons gardes.
			 */
			void Release();

		} // namespace oidnbridge
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPONTOIDN_H__
