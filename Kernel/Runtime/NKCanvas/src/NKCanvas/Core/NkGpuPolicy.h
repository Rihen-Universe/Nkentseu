// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKGPUPOLICY_H__
#define __NKENTSEU_NKCANVAS_NKGPUPOLICY_H__
/**
 * @file NkGpuPolicy.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le choix de la carte graphique, partagé par les backends.
 * @ingroup CanvasModule
 */
// NkGpuPolicy.h - Cross-platform GPU selection policy utilities
#include "NkContextDesc.h"

namespace nkentseu {

	/**
	 * @class NkGpuPolicy
	 * @brief Le choix de la carte graphique, partagé par les backends : indications posées avant la création du
	 *        contexte, correspondance entre fabricant et identifiant PCI, noms lisibles pour le journal. Sous Windows,
	 *        le fichier .cpp exporte aussi NvOptimusEnablement et AmdPowerXpressRequestHighPerformance, qui demandent
	 *        la carte dédiée sur les portables à deux cartes.
	 * @ingroup CanvasModule
	 */
	class NkGpuPolicy final {
		public:
			// Apply process-level hints before creating the graphics context.
			// For OpenGL this is best-effort and platform/driver dependent.
			/**
			 * @fn ApplyPreContext
			 * @brief Journalise l'API, la préférence et le fabricant demandés ; puis, pour OpenGL, OpenGL ES et WebGL
			 *        seulement, et si desc.gpu.enableOpenGLPlatformHints est vrai, pose les indications du système.
			 *        Sous Linux, ce sont des variables d'environnement (DRI_PRIME, et sous X11
			 *        __NV_PRIME_RENDER_OFFLOAD et __GLX_VENDOR_LIBRARY_NAME), posées seulement si elles sont absentes ;
			 *        ailleurs, la fonction ne fait que journaliser. Un adapterIndex donné à OpenGL n'est pas respecté
			 *        (avertissement).
			 * @param desc La description du contexte qui va être créé (api et réglages gpu).
			 */
			static void ApplyPreContext(const NkContextDesc &desc);

			// Helper for backend-specific adapter filtering (DXGI/Vulkan PCI IDs).
			/**
			 * @fn MatchesVendorPciId
			 * @brief Dit si un identifiant de fabricant PCI (DXGI, Vulkan) correspond au fabricant voulu.
			 * @param pciVendorId L'identifiant PCI du fabricant (par exemple 0x10DE pour Nvidia ; AMD accepte 0x1002 et
			 *                    0x1022).
			 * @param vendor Le fabricant voulu ; NK_GpuVendor_Any accepte tout.
			 * @return Vrai si l'identifiant correspond, toujours vrai pour NK_GpuVendor_Any ; faux pour une valeur
			 *        inconnue.
			 */
			static bool MatchesVendorPciId(uint32 pciVendorId, NkGpuVendor vendor);

			/**
			 * @fn PreferenceName
			 * @brief Le nom lisible d'une préférence de carte, pour le journal.
			 * @param preference La préférence à nommer.
			 * @return « Default », « LowPower », « HighPerformance », ou « Unknown » ; une chaîne statique.
			 */
			static const char *PreferenceName(NkGpuPreference preference);
			/**
			 * @fn VendorName
			 * @brief Le nom lisible d'un fabricant, pour le journal.
			 * @param vendor Le fabricant à nommer.
			 * @return « Any », « Nvidia », « AMD », « Intel », « Apple », « Qualcomm », « ARM », « Microsoft », ou «
			 *         Unknown » ; une chaîne statique.
			 */
			static const char *VendorName(NkGpuVendor vendor);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKGPUPOLICY_H__
