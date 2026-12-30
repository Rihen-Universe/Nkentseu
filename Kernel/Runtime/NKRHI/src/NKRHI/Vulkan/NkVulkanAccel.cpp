// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkVulkanAccel.cpp — (13/11/2026, plan RTX etape 1) LES STRUCTURES D'ACCELERATION du lancer de rayons materiel
// (VK_KHR_acceleration_structure) : BLAS de triangles, TLAS d'instances, construites sur la carte et attendues.
// Actives seulement si NkVulkanDesc.rayTracing est demande ET que la carte les a (CreateLogicalDevice) ; sinon
// chaque appel repond comme NkIDevice : « non pris en charge » (poignee nulle, taille et adresse 0).
// Le plan : PLAN_RTX_NKSL.md, hors du depot (etape 1).
// =============================================================================
#ifdef NK_RHI_VK_ENABLED
#include "NkVulkanDevice.h"
#include "NKLogger/NkLog.h"
#include "NKPlatform/NkEnv.h"

#define NK_VKA_LOG(...) logger_src.Infof("[NkRHI_VK] " __VA_ARGS__)
#define NK_VKA_ERR(...) logger_src.Errorf("[NkRHI_VK][ERR] " __VA_ARGS__)

namespace nkentseu {

	namespace {
		bool SameName(const char *a, const char *b) {
			if (!a || !b)
				return false;
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}
	} // namespace

	// les trois extensions et une carte en Vulkan 1.2 au moins
	bool NkVulkanDevice::AdapterHasRTExtensions() const {
		if (mPhysicalDevice == VK_NULL_HANDLE)
			return false;
		VkPhysicalDeviceProperties props{};
		vkGetPhysicalDeviceProperties(mPhysicalDevice, &props);
		if (props.apiVersion < VK_API_VERSION_1_2)
			return false;
		uint32 n = 0;
		vkEnumerateDeviceExtensionProperties(mPhysicalDevice, nullptr, &n, nullptr);
		NkVector<VkExtensionProperties> exts(n);
		vkEnumerateDeviceExtensionProperties(mPhysicalDevice, nullptr, &n, exts.Data());
		const char *wantedValues[3] = {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
									   VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME};
		for (uint32 k = 0; k < 3; ++k) {
			bool view = false;
			for (uint32 e = 0; e < n && !view; ++e)
				view = SameName(exts[e].extensionName, wantedValues[k]);
			if (!view)
				return false;
		}
		return true;
	}

	bool NkVulkanDevice::LoadRTFunctions() {
		mVkCreateAS =
			(PFN_vkCreateAccelerationStructureKHR)vkGetDeviceProcAddr(mDevice, "vkCreateAccelerationStructureKHR");
		mVkDestroyAS =
			(PFN_vkDestroyAccelerationStructureKHR)vkGetDeviceProcAddr(mDevice, "vkDestroyAccelerationStructureKHR");
		mVkASSizes = (PFN_vkGetAccelerationStructureBuildSizesKHR)vkGetDeviceProcAddr(
			mDevice, "vkGetAccelerationStructureBuildSizesKHR");
		mVkCmdBuildAS = (PFN_vkCmdBuildAccelerationStructuresKHR)vkGetDeviceProcAddr(
			mDevice, "vkCmdBuildAccelerationStructuresKHR");
		mVkASAddress = (PFN_vkGetAccelerationStructureDeviceAddressKHR)vkGetDeviceProcAddr(
			mDevice, "vkGetAccelerationStructureDeviceAddressKHR");
		mVkBufferAddress = (PFN_vkGetBufferDeviceAddress)vkGetDeviceProcAddr(mDevice, "vkGetBufferDeviceAddress");
		// l'alignement des tampons de travail (scratch) de la construction
		VkPhysicalDeviceAccelerationStructurePropertiesKHR pas{
			VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
		VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
		p2.pNext = &pas;
		auto pProps2 =
			(PFN_vkGetPhysicalDeviceProperties2)vkGetInstanceProcAddr(mInstance, "vkGetPhysicalDeviceProperties2");
		if (pProps2) {
			pProps2(mPhysicalDevice, &p2);
			if (pas.minAccelerationStructureScratchOffsetAlignment > 0)
				mRtAlignScratch = pas.minAccelerationStructureScratchOffsetAlignment;
		}
		return mVkCreateAS && mVkDestroyAS && mVkASSizes && mVkCmdBuildAS && mVkASAddress && mVkBufferAddress;
	}

	// un tampon dont la carte connait l'ADRESSE (bufferDeviceAddress) ; `visible` : memoire ecrite par le processeur
	bool NkVulkanDevice::CreateBufferRT(uint64 size, VkBufferUsageFlags usage, bool visible, VkBuffer &b,
										VkDeviceMemory &m, void **map) {
		b = VK_NULL_HANDLE;
		m = VK_NULL_HANDLE;
		VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		bci.size = size > 0 ? size : 16u;
		bci.usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
		bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		if (vkCreateBuffer(mDevice, &bci, nullptr, &b) != VK_SUCCESS)
			return false;
		VkMemoryRequirements req{};
		vkGetBufferMemoryRequirements(mDevice, b, &req);
		VkMemoryAllocateFlagsInfo fl{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
		fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
		VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
		mai.pNext = &fl;
		mai.allocationSize = req.size;
		mai.memoryTypeIndex = FindMemoryType(
			req.memoryTypeBits, visible ? (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
										: VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		if (vkAllocateMemory(mDevice, &mai, nullptr, &m) != VK_SUCCESS) {
			vkDestroyBuffer(mDevice, b, nullptr);
			b = VK_NULL_HANDLE;
			return false;
		}
		vkBindBufferMemory(mDevice, b, m, 0);
		if (map) {
			*map = nullptr;
			if (visible)
				vkMapMemory(mDevice, m, 0, req.size, 0, map);
		}
		return true;
	}

	void NkVulkanDevice::DestroyBufferRT(VkBuffer &b, VkDeviceMemory &m) {
		if (b != VK_NULL_HANDLE)
			vkDestroyBuffer(mDevice, b, nullptr);
		if (m != VK_NULL_HANDLE)
			vkFreeMemory(mDevice, m, nullptr);
		b = VK_NULL_HANDLE;
		m = VK_NULL_HANDLE;
	}

	uint64 NkVulkanDevice::BufferAddressRT(VkBuffer b) const {
		VkBufferDeviceAddressInfo ai{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
		ai.buffer = b;
		return (uint64)mVkBufferAddress(mDevice, &ai);
	}

	// la construction commune : tailles, stockage, structure, tampon de travail, commande unique ATTENDUE
	NkAccelStructHandle NkVulkanDevice::BuildAS(bool top, const VkAccelerationStructureGeometryKHR &geo,
												uint32 primitives, const char *name) {
		VkAccelerationStructureBuildGeometryInfoKHR bi{
			VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
		bi.type = top ? VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR : VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
		bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		bi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		bi.geometryCount = 1;
		bi.pGeometries = &geo;
		VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
		mVkASSizes(mDevice, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &primitives, &sizes);
		if (sizes.accelerationStructureSize == 0) {
			NK_VKA_ERR("RTX : taille de structure nulle (%s)\n", name ? name : "?");
			return NkAccelStructHandle::Null();
		}
		NkVkAccel a;
		a.top = top;
		a.size = (uint64)sizes.accelerationStructureSize;
		if (!CreateBufferRT(a.size, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, false, a.buffer, a.memory,
							nullptr)) {
			NK_VKA_ERR("RTX : stockage de la structure refuse (%llu octets)\n", (unsigned long long)a.size);
			return NkAccelStructHandle::Null();
		}
		VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
		ci.buffer = a.buffer;
		ci.size = sizes.accelerationStructureSize;
		ci.type = bi.type;
		if (mVkCreateAS(mDevice, &ci, nullptr, &a.as) != VK_SUCCESS) {
			DestroyBufferRT(a.buffer, a.memory);
			NK_VKA_ERR("RTX : vkCreateAccelerationStructureKHR refuse\n");
			return NkAccelStructHandle::Null();
		}
		// le tampon de travail, aligne a la main (l'adresse, pas seulement le decalage)
		VkBuffer scratch = VK_NULL_HANDLE;
		VkDeviceMemory scratchMemory = VK_NULL_HANDLE;
		const uint64 al = mRtAlignScratch;
		if (!CreateBufferRT((uint64)sizes.buildScratchSize + al, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false, scratch,
							scratchMemory, nullptr)) {
			mVkDestroyAS(mDevice, a.as, nullptr);
			DestroyBufferRT(a.buffer, a.memory);
			NK_VKA_ERR("RTX : tampon de travail refuse (%llu octets)\n", (unsigned long long)sizes.buildScratchSize);
			return NkAccelStructHandle::Null();
		}
		const uint64 scratchAddress = (BufferAddressRT(scratch) + al - 1u) / al * al;
		bi.dstAccelerationStructure = a.as;
		bi.scratchData.deviceAddress = scratchAddress;
		VkAccelerationStructureBuildRangeInfoKHR range{};
		range.primitiveCount = primitives;
		const VkAccelerationStructureBuildRangeInfoKHR *pRange = &range;
		VkCommandBuffer cmd = BeginOneShot();
		mVkCmdBuildAS(cmd, 1, &bi, &pRange);
		EndOneShot(cmd); // soumet et ATTEND la file : la structure est prete au retour
		DestroyBufferRT(scratch, scratchMemory);
		VkAccelerationStructureDeviceAddressInfoKHR ai{
			VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
		ai.accelerationStructure = a.as;
		a.address = (uint64)mVkASAddress(mDevice, &ai);
		const uint64 id = NextId();
		mAccels[id] = a;
		NK_VKA_LOG("RTX : %s construite (%s) : %u primitive(s), %llu octets, travail %llu octets\n",
				   top ? "TLAS" : "BLAS", name ? name : "sans nom", (unsigned)primitives, (unsigned long long)a.size,
				   (unsigned long long)sizes.buildScratchSize);
		return NkAccelStructHandle{id};
	}

	NkAccelStructHandle NkVulkanDevice::CreateBottomLevelAS(const NkBlasDesc &desc) {
		if (!mRtActive || !desc.positions || desc.vertexCount == 0 || !desc.indices || desc.indexCount < 3 ||
			desc.strideBytes < 12u)
			return NkAccelStructHandle::Null();
		threading::NkScopedLockMutex lock(mMutex);
		// les entrees de la construction, copiees en memoire visible (positions serrees a 12 octets)
		const uint64 sizeV = (uint64)desc.vertexCount * 12u, sizeI = (uint64)desc.indexCount * 4u;
		VkBuffer bv = VK_NULL_HANDLE, bix = VK_NULL_HANDLE;
		VkDeviceMemory mv = VK_NULL_HANDLE, mi = VK_NULL_HANDLE;
		void *pv = nullptr;
		void *pi = nullptr;
		const VkBufferUsageFlags entry = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
		if (!CreateBufferRT(sizeV, entry, true, bv, mv, &pv) || !CreateBufferRT(sizeI, entry, true, bix, mi, &pi) ||
			!pv || !pi) {
			DestroyBufferRT(bv, mv);
			DestroyBufferRT(bix, mi);
			NK_VKA_ERR("RTX : tampons d'entree de la BLAS refuses\n");
			return NkAccelStructHandle::Null();
		}
		float32 *dv = (float32 *)pv;
		const uint8 *src = (const uint8 *)desc.positions;
		for (uint32 v = 0; v < desc.vertexCount; ++v) {
			const float32 *p = (const float32 *)(src + (uint64)v * desc.strideBytes);
			dv[v * 3u] = p[0];
			dv[v * 3u + 1u] = p[1];
			dv[v * 3u + 2u] = p[2];
		}
		uint32 *di = (uint32 *)pi;
		for (uint32 i = 0; i < desc.indexCount; ++i)
			di[i] = desc.indices[i];
		VkAccelerationStructureGeometryKHR geo{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
		geo.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
		geo.flags = desc.opaque ? VK_GEOMETRY_OPAQUE_BIT_KHR : 0u;
		VkAccelerationStructureGeometryTrianglesDataKHR &tri = geo.geometry.triangles;
		tri.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
		tri.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
		tri.vertexData.deviceAddress = BufferAddressRT(bv);
		tri.vertexStride = 12u;
		tri.maxVertex = desc.vertexCount - 1u;
		tri.indexType = VK_INDEX_TYPE_UINT32;
		tri.indexData.deviceAddress = BufferAddressRT(bix);
		const NkAccelStructHandle h = BuildAS(false, geo, desc.indexCount / 3u, desc.debugName);
		DestroyBufferRT(bv, mv);
		DestroyBufferRT(bix, mi);
		return h;
	}

	NkAccelStructHandle NkVulkanDevice::CreateTopLevelAS(const NkTlasDesc &desc) {
		if (!mRtActive || !desc.instances || desc.instanceCount == 0)
			return NkAccelStructHandle::Null();
		threading::NkScopedLockMutex lock(mMutex);
		// NK_RTX_MUTATION=1 : la contre-epreuve du banc -- la transformation est recopiee TRANSPOSEE (colonnes pour
		// lignes)
		static const bool mutation = env::GetEnvVar("NK_RTX_MUTATION") != nullptr;
		VkBuffer bi = VK_NULL_HANDLE;
		VkDeviceMemory mi = VK_NULL_HANDLE;
		void *pi = nullptr;
		if (!CreateBufferRT((uint64)desc.instanceCount * sizeof(VkAccelerationStructureInstanceKHR),
							VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR, true, bi, mi, &pi) ||
			!pi) {
			DestroyBufferRT(bi, mi);
			NK_VKA_ERR("RTX : tampon des instances refuse\n");
			return NkAccelStructHandle::Null();
		}
		VkAccelerationStructureInstanceKHR *inst = (VkAccelerationStructureInstanceKHR *)pi;
		for (uint32 k = 0; k < desc.instanceCount; ++k) {
			const NkTlasInstance &s = desc.instances[k];
			auto bit = mAccels.Find(s.blas.id);
			if (!bit || bit->top) {
				DestroyBufferRT(bi, mi);
				NK_VKA_ERR("RTX : instance %u sans BLAS valide\n", (unsigned)k);
				return NkAccelStructHandle::Null();
			}
			VkAccelerationStructureInstanceKHR v{};
			for (uint32 r = 0; r < 3; ++r)
				for (uint32 c = 0; c < 4; ++c)
					v.transform.matrix[r][c] = (mutation && c < 3) ? s.transform[c * 4 + r] : s.transform[r * 4 + c];
			v.instanceCustomIndex = s.instanceId & 0xFFFFFFu;
			v.mask = s.mask;
			v.instanceShaderBindingTableRecordOffset = 0;
			v.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
			v.accelerationStructureReference = bit->address;
			inst[k] = v;
		}
		VkAccelerationStructureGeometryKHR geo{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
		geo.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
		geo.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
		geo.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
		geo.geometry.instances.arrayOfPointers = VK_FALSE;
		geo.geometry.instances.data.deviceAddress = BufferAddressRT(bi);
		const NkAccelStructHandle h = BuildAS(true, geo, desc.instanceCount, desc.debugName);
		DestroyBufferRT(bi, mi);
		return h;
	}

	void NkVulkanDevice::DestroyAccelStruct(NkAccelStructHandle &handle) {
		if (handle.IsValid() && mRtActive) {
			threading::NkScopedLockMutex lock(mMutex);
			auto it = mAccels.Find(handle.id);
			if (it) {
				vkDeviceWaitIdle(mDevice); // une commande en vol peut encore la lire
				mVkDestroyAS(mDevice, it->as, nullptr);
				DestroyBufferRT(it->buffer, it->memory);
				mAccels.Erase(handle.id);
			}
		}
		handle = NkAccelStructHandle::Null();
	}

	uint64 NkVulkanDevice::GetAccelStructSize(NkAccelStructHandle handle) const {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mAccels.Find(handle.id);
		return it ? it->size : 0u;
	}

	uint64 NkVulkanDevice::GetAccelStructDeviceAddress(NkAccelStructHandle handle) const {
		threading::NkScopedLockMutex lock(mMutex);
		auto it = mAccels.Find(handle.id);
		return it ? it->address : 0u;
	}

	// a l'arret du dispositif (mMutex non pris : Shutdown)
	void NkVulkanDevice::DestroyAccels() {
		if (!mRtActive)
			return;
		for (auto &[id, a] : mAccels) {
			(void)id;
			if (a.as != VK_NULL_HANDLE)
				mVkDestroyAS(mDevice, a.as, nullptr);
			DestroyBufferRT(a.buffer, a.memory);
		}
		mAccels.Clear();
	}

} // namespace nkentseu

#endif // NK_RHI_VK_ENABLED
