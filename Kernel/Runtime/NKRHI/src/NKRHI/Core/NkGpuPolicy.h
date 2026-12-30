// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKGPUPOLICY_H__
#define __NKENTSEU_NKRHI_NKGPUPOLICY_H__
/**
 * @file NkGpuPolicy.h
 * @brief Politique de choix de la carte graphique, commune à toutes les plateformes.
 * @ingroup RHIModule
 */
// NkGpuPolicy.h - Cross-platform GPU selection policy utilities
#include "NkContextDesc.h"

namespace nkentseu {

	/**
	 * @class NkGpuPolicy
	 * @brief Outils statiques du choix de la carte graphique (préférence, fabricant).
	 */
	class NkGpuPolicy final {
		public:
			// Apply process-level hints before creating the graphics device/context.
			/**
			 * @fn ApplyPreContext
			 * @brief Applique les consignes de choix au niveau du processus, avant la création du contexte.
			 * @param desc Description du contexte (préférence de carte, fabricant voulu).
			 */
			static void ApplyPreContext(const NkContextDesc &desc);

			// Helper for backend-specific adapter filtering (DXGI/Vulkan PCI IDs).
			/**
			 * @fn MatchesVendorPciId
			 * @brief Dit si un identifiant PCI de fabricant correspond au fabricant voulu (filtrage DXGI ou Vulkan).
			 * @param pciVendorId Identifiant PCI du fabricant de la carte.
			 * @param vendor      Fabricant voulu.
			 * @return Vrai si la carte convient.
			 */
			static bool MatchesVendorPciId(uint32 pciVendorId, NkGpuVendor vendor);

			/**
			 * @fn PreferenceName
			 * @brief Donne le nom lisible d'une préférence de carte.
			 * @param preference Préférence.
			 * @return Une chaîne constante.
			 */
			static const char *PreferenceName(NkGpuPreference preference);
			/**
			 * @fn VendorName
			 * @brief Donne le nom lisible d'un fabricant.
			 * @param vendor Fabricant.
			 * @return Une chaîne constante.
			 */
			static const char *VendorName(NkGpuVendor vendor);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKGPUPOLICY_H__
