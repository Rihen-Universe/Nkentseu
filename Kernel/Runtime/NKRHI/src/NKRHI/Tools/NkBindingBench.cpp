// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkBindingBench.cpp — (02/12/2026) le banc des liaisons orphelines (voir l'en-tete). Aucune fenetre : les
// dispositifs sont crees sans surface ; la seule suite de commandes soumise ouvre une passe de 64 x 64 et lie un jeu.
// =============================================================================
#include "NKRHI/Tools/NkBindingBench.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkOrphanBindings.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKCore/Text/NkOutput.h"
#include "NKPlatform/NkPlatformDetect.h"

#ifdef NK_RHI_DX11_ENABLED
#include "NKRHI/DirectX11/NkDirectX11Device.h"
#endif
#ifdef NK_RHI_DX12_ENABLED
#include "NKRHI/DirectX12/NkDirectX12Device.h"
#endif
#if defined(NK_RHI_VK_ENABLED) && !defined(NKENTSEU_PLATFORM_IOS) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
#include "NKRHI/Vulkan/NkVulkanDevice.h"
#define NK_BENCH_BINDINGS_VK 1
#endif

namespace nkentseu {

	namespace {

		struct NkBindingBenchObjects {
				NkTextureHandle tex;
				NkTextureHandle target;
				NkBufferHandle ubo;
				NkSamplerHandle ech;
				NkDescSetHandle disposition;
				NkDescSetHandle set;
				NkFramebufferHandle fb;
		};

		const char *ApiName(NkGraphicsApi api) {
			switch (api) {
				case NkGraphicsApi::NK_GraphicsApi_DX11:
					return "DX11";
				case NkGraphicsApi::NK_GraphicsApi_DX12:
					return "DX12";
				case NkGraphicsApi::NK_GraphicsApi_Vulkan:
					return "Vulkan";
				default:
					return "?";
			}
		}

		// Le compte des liaisons orphelines du dispositif (0 pour un dorsal que ce banc ne connait pas).
		uint64 Orphans(NkIDevice *dev, NkGraphicsApi api) {
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX11)
				return static_cast<NkDirectX11Device *>(dev)->OrphanBindings();
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX12)
				return static_cast<NkDirectX12Device *>(dev)->OrphanBindings();
#endif
#ifdef NK_BENCH_BINDINGS_VK
			if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan)
				return static_cast<NkVulkanDevice *>(dev)->OrphanBindings();
#endif
			(void)dev;
			(void)api;
			return 0;
		}

		// Ce que le dorsal dit du jeu et du framebuffer, PAR LA MEME FONCTION que celle que ses liaisons appellent :
		// vrai = sain (rien de detruit n'y est lie). deadTex, deadUbo : les identifiants d'avant la destruction (DX12).
		// oldView : le pointeur de la vue DX11 d'avant (compare, jamais dereference).
		bool SetIsHealthy(NkIDevice *dev, NkGraphicsApi api, const NkBindingBenchObjects &o, uint64 deadTex,
						  uint64 deadUbo, uintptr oldView) {
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX11) {
				auto *d = static_cast<NkDirectX11Device *>(dev);
				const NkDX11DescSet *js =
					d->GetDescSet(o.set.id); // verifie le jeu (la meme porte que BindDescriptorSet)
				if (!js)
					return false;
				for (uint32 i = 0; i < js->count; ++i) {
					const auto &s = js->slots[i];
					if (s.slot == 1 && oldView != 0 && reinterpret_cast<uintptr>(s.srv) == oldView)
						return false; // l'ancien pointeur est encore la : il serait relu
					if (s.slot == 1 && oldView != 0 && s.srv != nullptr)
						return false;
					if (s.slot == 0 && deadUbo != 0 && s.buf != nullptr)
						return false;
				}
				return true;
			}
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX12) {
				auto *d = static_cast<NkDirectX12Device *>(dev);
				if (deadTex == 0)
					return d->SrvBoundTexture(o.tex.id) != UINT_MAX;
				// detruits : l'indice doit etre celui du descripteur nul, jamais « rien » (le bloc garderait l'ancien)
				return d->SrvBoundTexture(deadTex) != UINT_MAX && d->CbvBoundBuffer(deadUbo) != UINT_MAX;
			}
#endif
#ifdef NK_BENCH_BINDINGS_VK
			if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan)
				return static_cast<NkVulkanDevice *>(dev)->SetUsable(o.set.id);
#endif
			(void)dev;
			(void)api;
			(void)o;
			(void)deadTex;
			(void)deadUbo;
			(void)oldView;
			return false;
		}

		bool FramebufferSain(NkIDevice *dev, NkGraphicsApi api, const NkBindingBenchObjects &o) {
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX11) {
				const NkDX11Framebuffer *f = static_cast<NkDirectX11Device *>(dev)->GetFBO(o.fb.id);
				return f && f->rtvCount == 1 && f->rtvs[0] != nullptr;
			}
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX12)
				return static_cast<NkDirectX12Device *>(dev)->FramebufferUsable(o.fb.id);
#endif
#ifdef NK_BENCH_BINDINGS_VK
			if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan)
				return static_cast<NkVulkanDevice *>(dev)->FramebufferUsable(o.fb.id);
#endif
			(void)dev;
			(void)api;
			(void)o;
			return false;
		}

		// La vraie suite de commandes : ouvrir la passe, lier le jeu (si demande), fermer, soumettre, attendre.
		// Rend ce que BeginRenderPass a rendu.
		bool Passe(NkIDevice *dev, const NkBindingBenchObjects &o, bool bindSet) {
			NkICommandBuffer *cb = dev->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
			if (!cb)
				return false;
			cb->Begin();
			NkRect2D zone;
			zone.x = 0;
			zone.y = 0;
			zone.width = 64;
			zone.height = 64;
			const bool isOpen = cb->BeginRenderPass(NkRenderPassHandle{}, o.fb, zone);
			if (bindSet)
				cb->BindDescriptorSet(o.set, 0);
			cb->EndRenderPass();
			cb->End();
			dev->Submit(&cb, 1);
			dev->WaitIdle();
			dev->DestroyCommandBuffer(cb);
			return isOpen;
		}

	} // namespace

	uint64 NkRhiLiveObjects(NkIDevice *dev) {
		if (!dev)
			return 0;
		const NkGraphicsApi api = dev->GetApi();
#ifdef NK_RHI_DX11_ENABLED
		if (api == NkGraphicsApi::NK_GraphicsApi_DX11)
			return static_cast<NkDirectX11Device *>(dev)->LiveObjects();
#endif
#ifdef NK_RHI_DX12_ENABLED
		if (api == NkGraphicsApi::NK_GraphicsApi_DX12)
			return static_cast<NkDirectX12Device *>(dev)->LiveObjects();
#endif
#ifdef NK_BENCH_BINDINGS_VK
		if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan)
			return static_cast<NkVulkanDevice *>(dev)->LiveObjects();
#endif
		(void)api;
		return 0;
	}

	int32 NkRhiErrorBench() {
		int32 failures = 0;
		const bool mutation = NkRhiSubmitMutation();
		NkPrintfOutput("[erreurs-banc] contre-epreuve NK_RHI_SOUMISSION_MUTATION : %s\n",
					   mutation ? "POSEE (le retour est ignore : le banc doit rougir)" : "absente");
		const NkGraphicsApi apis[3] = {NkGraphicsApi::NK_GraphicsApi_DX11, NkGraphicsApi::NK_GraphicsApi_DX12,
									   NkGraphicsApi::NK_GraphicsApi_Vulkan};
		for (uint32 a = 0; a < 3; ++a) {
			const NkGraphicsApi api = apis[a];
			const char *name = ApiName(api);
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[erreurs-banc] %-6s %-62s mesure %.6g attendu %.6g : %s\n", name, what, mesure,
							   expected, ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			NkDeviceInitInfo init;
			init.api = api;
			init.context.api = api;
			init.width = 64;
			init.height = 64;
			NkIDevice *dev = NkDeviceFactory::CreateForApi(api, init);
			if (!dev || !dev->IsValid()) {
				verdict(false, "dispositif sans fenetre : creation", 0.0, 1.0);
				if (dev)
					NkDeviceFactory::Destroy(dev);
				continue;
			}
			// (1) les limites du Dispatch
			const NkDeviceCaps &caps = dev->GetCaps();
			NkPrintfOutput("[erreurs-banc] %-6s maxComputeWorkGroupCount = %u x %u x %u\n", name,
						   (unsigned)caps.maxComputeWorkGroupCountX, (unsigned)caps.maxComputeWorkGroupCountY,
						   (unsigned)caps.maxComputeWorkGroupCountZ);
			const bool limits = caps.maxComputeWorkGroupCountX >= 65535 && caps.maxComputeWorkGroupCountY >= 65535 &&
								caps.maxComputeWorkGroupCountZ >= 65535;
			verdict(limits, "maxComputeWorkGroupCount >= 65535 par axe", (float64)caps.maxComputeWorkGroupCountX,
					65535.0);
			// (2) neuf, puis une vraie soumission vide : aucune erreur
			verdict(dev->GetDeviceError() == NkIDevice::NkDeviceError::NK_DeviceError_None, "neuf : aucune erreur",
					(float64)(uint32)dev->GetDeviceError(), 0.0);
			NkICommandBuffer *cb = dev->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
			if (cb) {
				cb->Begin();
				cb->End();
				dev->Submit(&cb, 1);
				dev->WaitIdle();
				dev->DestroyCommandBuffer(cb);
			}
			verdict(dev->GetDeviceError() == NkIDevice::NkDeviceError::NK_DeviceError_None,
					"soumission vide reelle : aucune erreur (pas de fausse alarme)",
					(float64)(uint32)dev->GetDeviceError(), 0.0);
#ifdef NK_BENCH_BINDINGS_VK
			// (02/12/2026) LES ENVOIS INTERNES de Vulkan : chacun passe son retour par CheckResult (le releve
			// NK_RHI_RETOURS_LUS=1, pose par bancs23.sh pour ce banc ; sans lui, ces lignes ne sont pas ecrites). Une
			// ecriture de tampon de sommets (EndOneShot), une barriere attendue (WaitFence, IsFenceSignaled), WaitIdle.
			if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan && NkRhiReadbackLogging()) {
				auto *vk = static_cast<NkVulkanDevice *>(dev);
				NkBufferHandle buffer = dev->CreateBuffer(NkBufferDesc::Vertex(256));
				uint8 bytes[256] = {};
				for (uint32 i = 0; i < 256u; ++i)
					bytes[i] = (uint8)i;
				const bool written = buffer.IsValid() && dev->WriteBuffer(buffer, bytes, 256u, 0u);
				NkFenceHandle barrier = dev->CreateFence(true);
				const bool expectedValue = barrier.IsValid() && dev->WaitFence(barrier, 1000000000ull);
				const bool signaled = barrier.IsValid() && dev->IsFenceSignaled(barrier);
				dev->WaitIdle();
				if (barrier.IsValid())
					dev->DestroyFence(barrier);
				if (buffer.IsValid())
					dev->DestroyBuffer(buffer);
				verdict(written && expectedValue && signaled, "envois internes faits (tampon, barriere)",
						(written && expectedValue && signaled) ? 1.0 : 0.0, 1.0);
				const char *const calls[6] = {
					"vkQueueSubmit (Submit)",	   "vkQueueSubmit (EndOneShot)",		 "vkQueueWaitIdle (EndOneShot)",
					"vkWaitForFences (WaitFence)", "vkGetFenceStatus (IsFenceSignaled)", "vkDeviceWaitIdle (WaitIdle)"};
				char what[96];
				for (uint32 k = 0; k < 6u; ++k) {
					// « retour lu : <appel> », sans la bibliotheque du C
					uint32 n = 0;
					for (const char *s = "retour lu : "; *s && n + 1 < sizeof(what); ++s)
						what[n++] = *s;
					for (const char *s = calls[k]; *s && n + 1 < sizeof(what); ++s)
						what[n++] = *s;
					what[n] = 0;
					const bool lu = vk->ReadbackRead(calls[k]);
					verdict(lu, what, lu ? 1.0 : 0.0, 1.0);
				}
				verdict(dev->GetDeviceError() == NkIDevice::NkDeviceError::NK_DeviceError_None,
						"envois internes reels : aucune erreur (pas de fausse alarme)",
						(float64)(uint32)dev->GetDeviceError(), 0.0);
			}
#endif
			// (3) un retour d'echec par le meme chemin que la soumission
			bool simulated = false;
#ifdef NK_RHI_DX11_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX11) {
				static_cast<NkDirectX11Device *>(dev)->BenchSimulateReadback("Present (banc)",
																			 DXGI_ERROR_DEVICE_REMOVED);
				static_cast<NkDirectX11Device *>(dev)->BenchSimulateReadback("second (banc)", E_OUTOFMEMORY);
				simulated = true;
			}
#endif
#ifdef NK_RHI_DX12_ENABLED
			if (api == NkGraphicsApi::NK_GraphicsApi_DX12) {
				static_cast<NkDirectX12Device *>(dev)->BenchSimulateReadback("Present (banc)",
																			 DXGI_ERROR_DEVICE_REMOVED);
				static_cast<NkDirectX12Device *>(dev)->BenchSimulateReadback("second (banc)", E_OUTOFMEMORY);
				simulated = true;
			}
#endif
#ifdef NK_BENCH_BINDINGS_VK
			if (api == NkGraphicsApi::NK_GraphicsApi_Vulkan) {
				static_cast<NkVulkanDevice *>(dev)->BenchSimulateReadback("vkQueueSubmit (banc)", VK_ERROR_DEVICE_LOST);
				static_cast<NkVulkanDevice *>(dev)->BenchSimulateReadback("second (banc)",
																		  VK_ERROR_OUT_OF_DEVICE_MEMORY);
				simulated = true;
			}
#endif
			if (simulated) {
				const char *t = dev->GetDeviceErrorText();
				NkPrintfOutput("[erreurs-banc] %-6s texte : « %s »\n", name, t);
				verdict(dev->GetDeviceError() == NkIDevice::NkDeviceError::NK_DeviceError_Device_Lost,
						"retour d'echec : « peripherique perdu », la premiere gardee",
						(float64)(uint32)dev->GetDeviceError(), 1.0);
				// le texte nomme l'appel (« (banc) ») et l'erreur
				bool call = false;
				for (const char *p = t; p && *p && !call; ++p)
					call = p[0] == '(' && p[1] == 'b' && p[2] == 'a' && p[3] == 'n' && p[4] == 'c';
				verdict(t && t[0] == 'p' && call, "le texte nomme l'erreur et l'appel",
						(t && t[0] == 'p' && call) ? 1.0 : 0.0, 1.0);
			}
			dev->WaitIdle();
			NkDeviceFactory::Destroy(dev);
		}
		NkPrintfOutput("[erreurs-banc] FIN : %d echec(s)\n", (int)failures);
		return failures;
	}

	int32 NkRhiBindingBench() {
		int32 failures = 0;
		const bool mutation = NkRhiBindingMutation();
		NkPrintfOutput("[liaisons-banc] contre-epreuve NK_RHI_LIAISONS_MUTATION : %s\n",
					   mutation ? "POSEE (la verification des dorsaux est coupee : le banc doit rougir)" : "absente");
		const NkGraphicsApi apis[3] = {NkGraphicsApi::NK_GraphicsApi_DX11, NkGraphicsApi::NK_GraphicsApi_DX12,
									   NkGraphicsApi::NK_GraphicsApi_Vulkan};
		for (uint32 a = 0; a < 3; ++a) {
			const NkGraphicsApi api = apis[a];
			const char *name = ApiName(api);
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[liaisons-banc] %-6s %-62s mesure %.6g attendu %.6g : %s\n", name, what, mesure,
							   expected, ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};

			NkDeviceInitInfo init;
			init.api = api;
			init.context.api = api;
			init.width = 64;
			init.height = 64;
			NkIDevice *dev = NkDeviceFactory::CreateForApi(api, init);
			if (!dev || !dev->IsValid()) {
				verdict(false, "dispositif sans fenetre : creation", 0.0, 1.0);
				if (dev)
					NkDeviceFactory::Destroy(dev);
				continue;
			}

			// Les objets : une texture et un tampon dans le jeu, une cible dans le framebuffer.
			NkBindingBenchObjects o;
			o.tex = dev->CreateTexture(NkTextureDesc::Tex2D(4, 4, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
			o.target = dev->CreateTexture(NkTextureDesc::RenderTarget(64, 64, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm));
			o.ubo = dev->CreateBuffer(NkBufferDesc::Uniform(256));
			o.ech = dev->CreateSampler(NkSamplerDesc{});
			NkDescriptorSetLayoutDesc ld;
			ld.Add(0, NkDescriptorType::NK_DescriptorType_Uniform_Buffer)
				.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler);
			o.disposition = dev->CreateDescriptorSetLayout(ld);
			o.set = dev->AllocateDescriptorSet(o.disposition);
			NkDescriptorWrite ecr[2];
			ecr[0].set = o.set;
			ecr[0].binding = 0;
			ecr[0].type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
			ecr[0].buffer = o.ubo;
			ecr[0].bufferRange = 256;
			ecr[1].set = o.set;
			ecr[1].binding = 1;
			ecr[1].type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
			ecr[1].texture = o.tex;
			ecr[1].sampler = o.ech;
			dev->UpdateDescriptorSets(ecr, 2);
			NkFramebufferDesc fd;
			fd.colorAttachments.PushBack(o.target);
			fd.width = 64;
			fd.height = 64;
			o.fb = dev->CreateFramebuffer(fd);
			const bool objects = o.tex.IsValid() && o.target.IsValid() && o.ubo.IsValid() && o.ech.IsValid() &&
								 o.disposition.IsValid() && o.set.IsValid() && o.fb.IsValid();
			verdict(objects, "objets crees (texture, cible, tampon, echantillonneur, jeu, fb)", objects ? 1.0 : 0.0,
					1.0);

			if (objects) {
				// 1. Le temoin : tout vivant. Vulkan ne lie pas le jeu ici (aucun pipeline : la liaison d'un jeu sain
				//    demande une disposition de pipeline) ; DX11 le lie (sa liaison n'en demande pas).
				const uint64 start = Orphans(dev, api);
				const bool controlSet = SetIsHealthy(dev, api, o, 0, 0, 0);
				const bool fbT = FramebufferSain(dev, api, o);
				verdict(controlSet && fbT, "temoin, tout vivant : jeu et framebuffer sains",
						(controlSet && fbT) ? 1.0 : 0.0, 1.0);
				const bool passeT = Passe(dev, o, api == NkGraphicsApi::NK_GraphicsApi_DX11);
				verdict(passeT, "temoin : la passe s'ouvre", passeT ? 1.0 : 0.0, 1.0);
				verdict(Orphans(dev, api) == start, "temoin : aucune liaison orpheline comptee",
						(float64)(Orphans(dev, api) - start), 0.0);

				// 2. On DETRUIT la texture, le tampon et la cible, encore lies.
				uintptr oldView = 1; // DX11 : le pointeur de la vue d'avant (1 = « a verifier » ailleurs)
#ifdef NK_RHI_DX11_ENABLED
				if (api == NkGraphicsApi::NK_GraphicsApi_DX11) {
					const NkDX11DescSet *js = static_cast<NkDirectX11Device *>(dev)->GetDescSet(o.set.id);
					for (uint32 i = 0; js && i < js->count; ++i)
						if (js->slots[i].slot == 1)
							oldView = reinterpret_cast<uintptr>(js->slots[i].srv);
				}
#endif
				const uint64 deadTex = o.tex.id;
				const uint64 deadUbo = o.ubo.id;
				dev->DestroyTexture(o.tex);
				dev->DestroyBuffer(o.ubo);
				dev->DestroyTexture(o.target);

				// 3. Le dorsal doit le voir AVANT toute liaison.
				//    DX11 et DX12 : « sain » = la liaison est nettoyee (vue retiree, descripteur nul) ; Vulkan : « sain
				//    » = le jeu serait lie, donc il doit etre REFUSE.
				const bool seenSet = (api == NkGraphicsApi::NK_GraphicsApi_Vulkan)
										 ? !SetIsHealthy(dev, api, o, deadTex, deadUbo, 0)
										 : SetIsHealthy(dev, api, o, deadTex, deadUbo, oldView);
				const bool fbVu = !FramebufferSain(dev, api, o);
				verdict(seenSet, "detruits encore lies : le jeu ne relit plus l'ancienne vue", seenSet ? 1.0 : 0.0,
						1.0);
				verdict(fbVu, "detruits encore lies : le framebuffer ne relit plus la cible", fbVu ? 1.0 : 0.0, 1.0);
				const uint64 after = Orphans(dev, api) - start;
				verdict(after >= 2, "les liaisons orphelines sont comptees (jeu et framebuffer)", (float64)after, 2.0);

				// 4. Seulement si le dorsal l'a vu : la vraie suite de commandes. DX11 ouvre la passe sans la cible
				//    (vue retiree) et lie le jeu sans la texture ; DX12 et Vulkan refusent la passe, Vulkan refuse le
				//    jeu.
				if (seenSet && fbVu) {
					const bool passeA = Passe(dev, o, api != NkGraphicsApi::NK_GraphicsApi_DX12);
					const bool expected = (api == NkGraphicsApi::NK_GraphicsApi_DX11);
					verdict(passeA == expected, "apres : la passe (DX11 ouverte sans la cible, sinon refusee)",
							passeA ? 1.0 : 0.0, expected ? 1.0 : 0.0);
					verdict(true, "apres : la suite de commandes soumise et attendue sans plantage", 1.0, 1.0);
				} else {
					NkPrintfOutput(
						"[liaisons-banc] %-6s verification ABSENTE : ARRET avant toute liaison (jamais de lecture "
						"d'une vue liberee)\n",
						name);
				}
			}

			if (o.set.IsValid())
				dev->FreeDescriptorSet(o.set);
			if (o.disposition.IsValid())
				dev->DestroyDescriptorSetLayout(o.disposition);
			if (o.fb.IsValid())
				dev->DestroyFramebuffer(o.fb);
			if (o.ech.IsValid())
				dev->DestroySampler(o.ech);
			if (o.tex.IsValid())
				dev->DestroyTexture(o.tex);
			if (o.target.IsValid())
				dev->DestroyTexture(o.target);
			if (o.ubo.IsValid())
				dev->DestroyBuffer(o.ubo);
			dev->WaitIdle();
			NkDeviceFactory::Destroy(dev);
		}
		NkPrintfOutput("[liaisons-banc] FIN : %d echec(s)\n", (int)failures);
		return failures;
	}

	// (02/12/2026) le banc de l'effacement des tampons : voir NkBindingBench.h
	int32 NkRhiClearBench() {
		int32 failures = 0;
		NkPrintfOutput("[effacement-banc] contre-epreuve NK_RHI_EFFACEMENT_MUTATION : %s\n",
					   NkRhiClearMutation() ? "POSEE (DX11 et DX12 n'effacent rien : le banc doit rougir)" : "absente");
		const NkGraphicsApi apis[3] = {NkGraphicsApi::NK_GraphicsApi_DX11, NkGraphicsApi::NK_GraphicsApi_DX12,
									   NkGraphicsApi::NK_GraphicsApi_Vulkan};
		for (uint32 a = 0; a < 3; ++a) {
			const NkGraphicsApi api = apis[a];
			const char *name = ApiName(api);
			// DX11 compte aussi : il a sa surcharge (ClearUnorderedAccessViewUint). Avant : rapporte
			// seulement. const bool compte = api != NkGraphicsApi::NK_GraphicsApi_DX11;
			const bool count = true;
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[effacement-banc] %-6s %-58s mesure %.6g attendu %.6g : %s\n", name, what, mesure,
							   expected, ok ? "VERT" : (count ? "ROUGE" : "NON PRIS EN CHARGE (rapporte)"));
				if (!ok && count)
					++failures;
			};
			NkDeviceInitInfo init;
			init.api = api;
			init.context.api = api;
			init.width = 64;
			init.height = 64;
			NkIDevice *dev = NkDeviceFactory::CreateForApi(api, init);
			if (!dev || !dev->IsValid()) {
				verdict(false, "dispositif sans fenetre : creation", 0.0, 1.0);
				if (dev)
					NkDeviceFactory::Destroy(dev);
				continue;
			}
			const uint32 n = 64u;
			uint32 pattern[64], readBack[64];
			for (uint32 i = 0; i < n; ++i)
				pattern[i] = 0xDEADBEEFu;
			NkBufferHandle buffer = dev->CreateBuffer(NkBufferDesc::Storage(n * 4u));
			// une passe : ecrire le motif, enregistrer l'effacement, soumettre, attendre, relire (ReadBuffer : la copie
			// par un tampon de relecture est celle du dorsal ; une relecture DX12 ne peut pas avoir de vue UAV)
			auto passe = [&](uint32 value, uint64 off, uint64 size) -> bool {
				for (uint32 i = 0; i < n; ++i)
					readBack[i] = 0x0BADF00Du;
				if (!dev->WriteBuffer(buffer, pattern, n * 4u))
					return false;
				NkICommandBuffer *cb = dev->CreateCommandBuffer(NkCommandBufferType::NK_CommandBufferType_Graphics);
				if (!cb)
					return false;
				cb->Begin();
				cb->ClearBuffer(buffer, value, off, size);
				cb->End();
				dev->Submit(&cb, 1);
				dev->WaitIdle();
				dev->DestroyCommandBuffer(cb);
				return dev->ReadBuffer(buffer, readBack, n * 4u);
			};
			bool ok = buffer.IsValid();
			verdict(ok, "tampons de stockage crees", ok ? 1 : 0, 1);
			if (ok) {
				// (1) le tout, a zero
				const bool p1 = passe(0u, 0u, UINT64_MAX);
				uint32 zeros = 0;
				for (uint32 i = 0; i < n; ++i)
					zeros += readBack[i] == 0u ? 1u : 0u;
				verdict(p1 && zeros == n, "efface en entier : 64 mots a zero", (float64)zeros, (float64)n);
				// (2) une plage du milieu : les mots 4 a 11 a 0x12345678, les autres gardent le motif
				const bool p2 = passe(0x12345678u, 16u, 32u);
				uint32 correct = 0;
				for (uint32 i = 0; i < n; ++i)
					correct += readBack[i] == ((i >= 4u && i < 12u) ? 0x12345678u : 0xDEADBEEFu) ? 1u : 0u;
				verdict(p2 && correct == n, "plage [16, 48) a 0x12345678, le reste intact", (float64)correct,
						(float64)n);
				// (3) un refus (offset non multiple de 4) : rien ne change
				const bool p3 = passe(0u, 2u, 8u);
				uint32 intact = 0;
				for (uint32 i = 0; i < n; ++i)
					intact += readBack[i] == 0xDEADBEEFu ? 1u : 0u;
				verdict(p3 && intact == n, "offset 2 (refuse) : le tampon intact", (float64)intact, (float64)n);
				// (4) aucune erreur du peripherique apres tout cela
				verdict(dev->GetDeviceError() == NkIDevice::NkDeviceError::NK_DeviceError_None,
						"aucune erreur du peripherique", (float64)(uint32)dev->GetDeviceError(), 0.0);
			}
			if (buffer.IsValid())
				dev->DestroyBuffer(buffer);
			NkDeviceFactory::Destroy(dev);
		}
		NkPrintfOutput("[effacement-banc] FIN : %d echec(s)\n", (int)failures);
		return failures;
	}

} // namespace nkentseu
