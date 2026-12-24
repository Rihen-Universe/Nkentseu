#pragma once
// NkGpuPolicy.h - Cross-platform GPU selection policy utilities
#include "NkContextDesc.h"

namespace nkentseu {

	/**
	 * @brief À ÉCRIRE
	 */
	class NkGpuPolicy final {
		public:
			// Apply process-level hints before creating the graphics context.
			// For OpenGL this is best-effort and platform/driver dependent.
			/**
			 * @brief À ÉCRIRE
			 * @param desc À ÉCRIRE
			 */
			static void ApplyPreContext(const NkContextDesc &desc);

			// Helper for backend-specific adapter filtering (DXGI/Vulkan PCI IDs).
			/**
			 * @brief À ÉCRIRE
			 * @param pciVendorId À ÉCRIRE
			 * @param vendor À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static bool MatchesVendorPciId(uint32 pciVendorId, NkGpuVendor vendor);

			/**
			 * @brief À ÉCRIRE
			 * @param preference À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static const char *PreferenceName(NkGpuPreference preference);
			/**
			 * @brief À ÉCRIRE
			 * @param vendor À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static const char *VendorName(NkGpuVendor vendor);
	};

} // namespace nkentseu
