// =============================================================================
// NkOffscreenTarget.cpp  — NKRenderer v4.0
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include "NkOffscreenTarget.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKImage/Core/NkImage.h" // Capture -> NkImage::Save (multi-format)
#include "NKPlatform/NkEnv.h"	  // (24/12/2026) NK_FUITE_COMMANDES, la contre-epreuve de ReleaseCommands
#include <cstring>

namespace nkentseu {
	namespace renderer {

		// ── LES TAMPONS DE COMMANDES TRANSITOIRES SONT RENDUS (24/12/2026) ──────────
		// L'effacement d'une cible neuve (Init) et chaque relecture (ReadbackPixels) creent un tampon de
		// commandes pour UN envoi. Il n'etait jamais detruit : sous DX11, un contexte differe perdu par cible
		// creee et par relecture (l'export d'image de NKCraft fait les deux a chaque image). On attend le GPU
		// (l'envoi peut encore etre en vol sous Vulkan ou DX12), puis on le detruit.
		// NK_FUITE_COMMANDES=1 : l'ancien chemin (le tampon abandonne), pour la contre-epreuve du banc
		// Applications/NKCraft/tools/banc_fuite_sortie.py.
		static void ReleaseCommands(NkIDevice *device, NkICommandBuffer *&cmd) {
			static const bool sAbandonner = env::GetEnvVar("NK_FUITE_COMMANDES") != nullptr;
			if (!cmd || !device || sAbandonner)
				return;
			device->WaitIdle();
			device->DestroyCommandBuffer(cmd);
		}

		bool NkOffscreenTarget::Init(NkIDevice *d, NkTextureLibrary *t, const NkOffscreenDesc &desc) {
			mDevice = d;
			mTexLib = t;
			mDesc = desc;

			NkGPUFormat colorFmt = desc.hdr ? NkGPUFormat::NK_GPUFormat_RGBA16_Float : desc.colorFmt;

			// Créer color target
			mColor = mTexLib->CreateRenderTarget(desc.width, desc.height, colorFmt, false, desc.readable,
												 desc.name + "_Color");
			if (!mColor.IsValid())
				return false;

			// Créer depth target si nécessaire
			if (desc.hasDepth) {
				mDepth = mTexLib->CreateRenderTarget(desc.width, desc.height, desc.depthFmt, true, desc.readable,
													 desc.name + "_Depth");
			}

			// Render pass
			NkRenderPassDesc rpd;
			rpd.AddColor(NkAttachmentDesc::Color(colorFmt));
			if (desc.hasDepth)
				rpd.SetDepth(NkAttachmentDesc::Depth(desc.depthFmt));
			mRP = mDevice->CreateRenderPass(rpd);

			// Framebuffer
			NkFramebufferDesc fbd;
			fbd.width = desc.width;
			fbd.height = desc.height;
			fbd.renderPass = mRP;
			fbd.colorAttachments.PushBack(mTexLib->GetRHIHandle(mColor));
			if (desc.hasDepth)
				fbd.depthAttachment = mTexLib->GetRHIHandle(mDepth);
			fbd.debugName = desc.name.CStr();
			mFBO = mDevice->CreateFramebuffer(fbd);

			// Readback buffer (staging CPU) si demandé. Taille = pitch ALIGNÉ 256 ×
			// hauteur : DX12 écrit ses lignes avec un RowPitch aligné sur
			// D3D12_TEXTURE_DATA_PITCH_ALIGNMENT (256) — un buffer « tight »
			// (width*4) débordait dès que width*4 n'est pas multiple de 256.
			// Superset inoffensif pour les autres backends (écriture tight).
			if (desc.readback) {
				const uint32 alignedPitch = (desc.width * 4u + 255u) & ~255u;
				NkBufferDesc bd;
				bd.sizeBytes = (uint64)alignedPitch * desc.height; // RGBA8
				bd.type = NkBufferType::NK_BufferType_Staging;
				bd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
				mReadBuf = mDevice->CreateBuffer(bd);
			}

			mValid = true;

			// ── LA CIBLE NEUVE EST EFFACEE AVANT TOUT USAGE ─────────────────
			// Une texture fraichement creee contient de la MEMOIRE GPU RECYCLEE.
			// Tant que rien n'y a ete rendu, la relire ramene ce que le pilote y
			// avait laisse -- concretement, des morceaux d'AUTRES APPLICATIONS.
			// Constate sur NKCraft : des images d'un enregistrement video
			// laissaient voir une fenetre tierce, alors meme qu'elle etait
			// DERRIERE la fenetre capturee -- preuve qu'il ne s'agissait pas
			// d'une capture d'ecran mais bien de memoire non initialisee.
			//
			// Ce n'est pas qu'un defaut visuel : une video ou une capture
			// publiee pourrait contenir le contenu d'une autre fenetre. On
			// efface donc a la creation -- et donc aussi apres chaque
			// redimensionnement, puisque Resize passe par Shutdown + Init.
			// Cout : une passe vide, une seule fois par cible.
			if (mFBO.IsValid() && mRP.IsValid()) {
				if (NkICommandBuffer *cmd = mDevice->CreateCommandBuffer()) {
					if (cmd->Begin()) {
						cmd->SetClearColor(0.f, 0.f, 0.f, 0.f);
						if (cmd->BeginRenderPass(mRP, mFBO, NkRect2D{0, 0, (int32)desc.width, (int32)desc.height}))
							cmd->EndRenderPass();
						cmd->End();
						mDevice->Submit(&cmd, 1);
					}
					// (24/12/2026) Le tampon de commandes transitoire est RENDU, une fois le GPU passe (il etait
					// abandonne : un contexte differe perdu par cible creee sous DX11). Voir ReleaseCommands.
					ReleaseCommands(mDevice, cmd);
				}
			}
			return true;
		}

		void NkOffscreenTarget::Shutdown() {
			if (!mValid)
				return;
			if (mFBO.IsValid())
				mDevice->DestroyFramebuffer(mFBO);
			if (mRP.IsValid())
				mDevice->DestroyRenderPass(mRP);
			if (mReadBuf.IsValid())
				mDevice->DestroyBuffer(mReadBuf);
			if (mColor.IsValid())
				mTexLib->Release(mColor);
			if (mDepth.IsValid())
				mTexLib->Release(mDepth);
			mValid = false;
		}

		void NkOffscreenTarget::BeginCapture(NkICommandBuffer *cmd, bool clearColor, NkVec4f cc, bool clearDepth) {
			if (!mValid || mCapturing)
				return;

			// Transition UNDEFINED → RENDER_TARGET (oldLayout invariant) : a la 1re
			// frame l'image vient d'etre creee en UNDEFINED, et a partir de la 2e
			// frame elle est en SHADER_READ — utiliser UNDEFINED ici fait que le
			// driver discard le contenu (recreer via clearColor du BeginRenderPass
			// qui suit, OK). Si on utilisait SHADER_READ comme oldLayout, la
			// 1re frame echouait silencieusement et le tracker validation gardait
			// l'image en COLOR_ATTACHMENT au Submit (-> "expects SHADER_READ_ONLY").
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mColor), NkResourceState::NK_ResourceState_Undefined,
								NkResourceState::NK_ResourceState_Render_Target);

			if (clearColor)
				cmd->SetClearColor(cc.x, cc.y, cc.z, cc.w);
			if (clearDepth)
				cmd->SetClearDepth(1.0f);
			cmd->BeginRenderPass(mRP, mFBO, NkRect2D(0, 0, (int32)mDesc.width, (int32)mDesc.height));

			cmd->SetViewport(NkViewport(0.f, 0.f, (float32)mDesc.width, (float32)mDesc.height));
			cmd->SetScissor(NkRect2D(0, 0, (int32)mDesc.width, (int32)mDesc.height));

			mCapturing = true;
		}

		void NkOffscreenTarget::EndCapture(NkICommandBuffer *cmd) {
			if (!mCapturing)
				return;
			cmd->EndRenderPass();

			// Transition color → SHADER_READ (pour l'utiliser comme texture)
			cmd->TextureBarrier(mTexLib->GetRHIHandle(mColor), NkResourceState::NK_ResourceState_Render_Target,
								NkResourceState::NK_ResourceState_Shader_Read);
			mCapturing = false;
		}

		bool NkOffscreenTarget::ReadbackPixels(uint8 *dst, uint32 rowPitch) {
			if (!mValid || !mReadBuf.IsValid() || !dst)
				return false;

			// Copie GPU : texture couleur -> staging buffer (readback) via une commande
			// transitoire. SANS ça le staging reste vide (le CopyTextureToBuffer manquait
			// -> Capture lisait du vide). Implémenté sur TOUS les backends : Vulkan, DX12,
			// OpenGL, Metal, Software, et DX11 (émulé via staging texture + transfert au Execute).
			NkTextureHandle colorRHI = mTexLib->GetRHIHandle(mColor);
			NkICommandBuffer *cmd = mDevice->CreateCommandBuffer();
			if (cmd && cmd->Begin()) {
				cmd->TextureBarrier(colorRHI, NkResourceState::NK_ResourceState_Shader_Read,
									NkResourceState::NK_ResourceState_Transfer_Src);
				NkBufferTextureCopyRegion region{};
				region.width = mDesc.width;
				region.height = mDesc.height;
				region.depth = 1;
				region.bufferRowPitch = 0; // tight packed (width*4)
				cmd->CopyTextureToBuffer(colorRHI, mReadBuf, region);
				cmd->TextureBarrier(colorRHI, NkResourceState::NK_ResourceState_Transfer_Src,
									NkResourceState::NK_ResourceState_Shader_Read);
				cmd->End();
				mDevice->Submit(&cmd, 1);
			}

			mDevice->WaitIdle();
			// (24/12/2026) le tampon transitoire est rendu (il etait abandonne a chaque relecture) ; le GPU vient
			// d'etre attendu ci-dessus, la seconde attente de ReleaseCommands ne coute rien.
			if (cmd)
				ReleaseCommands(mDevice, cmd);

			// Map staging buffer → copier vers dst.
			// OpenGL : origine framebuffer en BAS-gauche → le readback livre les
			// lignes bottom-up ; on les inverse pour une image top-down (comme
			// les autres backends et les formats de fichier image).
			// LA REGLE EST ECRITE UNE FOIS, dans NkOffscreenTarget.h. Elle etait
			// ici en dur, et une seconde fois dans NkFrameCapture -- deux copies
			// qu'un troisieme consommateur (l'affichage) ne pouvait pas trouver.
			const bool flipY = NkOffscreenStoredIsBottomUp(mDevice->GetApi());
			// DX12 écrit ses lignes au pitch ALIGNÉ 256 dans le staging (exigence
			// D3D12) ; les autres backends écrivent tight (width*4).
			const bool isDX12 = mDevice->GetApi() == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12;
			const uint32 srcPitch = isDX12 ? ((mDesc.width * 4u + 255u) & ~255u) : mDesc.width * 4u;
			uint32 rp = (rowPitch > 0) ? rowPitch : mDesc.width * 4;
			NkMappedMemory mapped = mDevice->MapBuffer(mReadBuf);
			if (!mapped.IsValid())
				return false;
			for (uint32 row = 0; row < mDesc.height; row++) {
				const uint32 srcRow = flipY ? (mDesc.height - 1 - row) : row;
				memcpy(dst + row * rp, (uint8 *)mapped.ptr + (uint64)srcRow * srcPitch, mDesc.width * 4);
			}
			mDevice->UnmapBuffer(mReadBuf);
			return true;
		}

		bool NkOffscreenTarget::Resize(uint32 w, uint32 h) {
			if (w == mDesc.width && h == mDesc.height)
				return true;
			NkOffscreenDesc d = mDesc;
			d.width = w;
			d.height = h;
			Shutdown();
			return Init(mDevice, mTexLib, d);
		}

		// Capture NKRHI : readback du color attachment -> NkImage -> fichier.
		// Pendant de NkRenderTarget::Capture (NKCanvas). Exige readback=true + LDR.
		bool NkOffscreenTarget::Capture(const char *path) {
			if (!mValid || !path || !*path)
				return false;
			if (!mDesc.readback || mDesc.hdr)
				return false; // besoin d'un readback LDR RGBA8
			const uint32 w = mDesc.width, h = mDesc.height;
			NkImage img;
			if (!img.Create(w, h, math::NkColor(0, 0, 0, 255), 4))
				return false;
			if (!ReadbackPixels(img.Pixels(), w * 4u))
				return false; // RGBA8 jointif
			return img.Save(path);
		}

	} // namespace renderer
} // namespace nkentseu
