// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkDX11Renderer2D.cpp — DirectX 11 2D renderer
// Uses a single VS/PS pair with one CB for the projection matrix.
// Dynamic VB/IB — re-mapped with D3D11_MAP_WRITE_DISCARD each frame.
// =============================================================================
#include "NkDX11Renderer2D.h"
#if defined(NKENTSEU_PLATFORM_WINDOWS)

#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKCanvas/Renderer/Resources/NkTextureBackend.h"
#include "NKCanvas/Renderer/Resources/NkShaderBackend.h"
#include "NKCanvas/Renderer/Targets/NkRenderTextureBackend.h"
#include "NKCanvas/Core/NkNativeContextAccess.h"
#include "NkDirectXContextData.h"
#include "NKLogger/NkLog.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NkAllocator.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

#define NK_DX11_2D_LOG(...) logger.Infof("[NkDX11-2D] " __VA_ARGS__)
#define NK_DX11_2D_ERR(...) logger.Errorf("[NkDX11-2D] " __VA_ARGS__)
#define NK_DX11_2D_CHECK(hr, msg)                                                                                      \
	do {                                                                                                               \
		if (FAILED(hr)) {                                                                                              \
			NK_DX11_2D_ERR(msg " 0x%08X", (unsigned)(hr));                                                             \
			return false;                                                                                              \
		}                                                                                                              \
	} while (0)

namespace nkentseu {
	namespace renderer {

		// ── HLSL ─────────────────────────────────────────────────────────────────────
		static const char *kDX11_2D_HLSL = R"(
        cbuffer CB0 : register(b0) { float4x4 u_Projection; };

        struct VSIn  { float2 pos : POSITION; float2 uv : TEXCOORD0; float4 col : COLOR; };
        struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; float4 col : COLOR; };

        VSOut VS(VSIn v) {
            VSOut o;
            o.pos = mul(u_Projection, float4(v.pos, 0.f, 1.f));
            o.uv  = v.uv;
            o.col = v.col;
            return o;
        }

        Texture2D    t_Texture : register(t0);
        SamplerState s_Sampler : register(s0);

        float4 PS(VSOut v) : SV_TARGET {
            return t_Texture.Sample(s_Sampler, v.uv) * v.col;
        }
        )";

		// ── Registry globale des textures DX11 ───────────────────────────────────────
		// Les callbacks de la dispatch table sont des `static` sans `this` ; on stocke
		// donc device/context capturés à l'init + une table des textures vivantes.
		// L'ID exposé à NkTexture est 1-based (0 = invalide), il indexe directement
		// `entries[id - 1]`. Les slots libérés restent à nullptr (table append-only
		// simple ; pas de free-list — suffisant pour A.7).
		struct NkDX11TextureEntry {
				ID3D11Texture2D *texture = nullptr;
				ID3D11ShaderResourceView *srv = nullptr;
				ID3D11SamplerState *sampler = nullptr;
				NkTextureFilter filter = NkTextureFilter::NK_TextureFilter_Linear;
				NkTextureWrap wrap = NkTextureWrap::NK_TextureWrap_Clamp;
				uint32 width = 0;
				uint32 height = 0;
		};

		static struct {
				ID3D11Device *device = nullptr;
				ID3D11DeviceContext *context = nullptr;
				NkVector<NkDX11TextureEntry *> entries; // index = id - 1
		} gDX11Registry;

		// ── Render-texture registry (FBO offscreen). Une entry contient le
		// Tex2D + RTV pour le rendu, et reutilise une entry du registry texture
		// (entries[colorTexId-1]) pour exposer l'image en sampler downstream.
		struct NkDX11RTEntry {
				ID3D11Texture2D *tex = nullptr;
				ID3D11RenderTargetView *rtv = nullptr;
				uint32 colorTextureId = 0; // index dans gDX11Registry.entries
				uint32 width = 0;
				uint32 height = 0;
		};

		static struct {
				NkVector<NkDX11RTEntry *> entries;
				// Sauvegarde du RTV/DSV courant lors d'un Bind, pour pouvoir restorer.
				ID3D11RenderTargetView *savedRTV = nullptr;
				ID3D11DepthStencilView *savedDSV = nullptr;
				// RTV offscreen actuellement lie (nullptr = back buffer). Clear() cible
				// ce RTV quand une offscreen est active.
				ID3D11RenderTargetView *currentRTV = nullptr;
		} gDX11RTRegistry;

		// Recupere l'entry render-texture depuis un handle 1-based (nullptr sinon).
		static NkDX11RTEntry *DX11_GetRT(nkentseu::uint32 handle) {
			if (handle == 0 || handle > gDX11RTRegistry.entries.Size())
				return nullptr;
			return gDX11RTRegistry.entries[handle - 1];
		}

		// Recupere l'entry depuis un ID 1-based (nullptr si invalide).
		static NkDX11TextureEntry *DX11_GetEntry(uint32 id) {
			if (id == 0 || id > gDX11Registry.entries.Size())
				return nullptr;
			return gDX11Registry.entries[id - 1];
		}

		// Construit (ou reconstruit) le sampler d'une entry depuis filter/wrap.
		static void DX11_RebuildSampler(NkDX11TextureEntry *e) {
			if (!e || !gDX11Registry.device)
				return;
			if (e->sampler) {
				e->sampler->Release();
				e->sampler = nullptr;
			}

			D3D11_SAMPLER_DESC sd{};
			sd.Filter = (e->filter == NkTextureFilter::NK_TextureFilter_Nearest) ? D3D11_FILTER_MIN_MAG_MIP_POINT
																				 : D3D11_FILTER_MIN_MAG_MIP_LINEAR;
			D3D11_TEXTURE_ADDRESS_MODE addr = D3D11_TEXTURE_ADDRESS_CLAMP;
			if (e->wrap == NkTextureWrap::NK_TextureWrap_Repeat)
				addr = D3D11_TEXTURE_ADDRESS_WRAP;
			else if (e->wrap == NkTextureWrap::NK_TextureWrap_Mirror_Repeat)
				addr = D3D11_TEXTURE_ADDRESS_MIRROR;
			sd.AddressU = sd.AddressV = sd.AddressW = addr;
			sd.MinLOD = 0.f;
			// « au plus proche » ignore les niveaux reduits : le pixel art reste net (sans niveaux : sans effet)
			sd.MaxLOD = (e->filter == NkTextureFilter::NK_TextureFilter_Nearest) ? 0.f : D3D11_FLOAT32_MAX;
			gDX11Registry.device->CreateSamplerState(&sd, &e->sampler);
		}

		// =============================================================================
		// Callbacks dispatch table NkTexture
		// =============================================================================
		// Creation commune : `n` niveaux (n = 1 : le chemin d'avant, inchange), niv[l] = pixels du niveau l.
		static uint32 DX11_CreateTextureN(uint32 w, uint32 h, uint32 n, const uint8 *const *level) {
			if (!gDX11Registry.device || w == 0 || h == 0 || n == 0 || n > 16u)
				return 0;
			const uint8 *rgba = level[0];

			D3D11_TEXTURE2D_DESC td{};
			td.Width = w;
			td.Height = h;
			td.MipLevels = n;
			td.ArraySize = 1;
			td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			td.SampleDesc.Count = 1;
			td.Usage = D3D11_USAGE_DEFAULT;
			td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

			D3D11_SUBRESOURCE_DATA init[16]{};
			for (uint32 l = 0; l < n; ++l) {
				uint32 lw = w >> l, lh = h >> l;
				(void)lh;
				if (lw == 0)
					lw = 1;
				init[l].pSysMem = level[l];
				init[l].SysMemPitch = lw * 4;
			}

			ID3D11Texture2D *tex = nullptr;
			HRESULT hr = gDX11Registry.device->CreateTexture2D(&td, rgba ? init : nullptr, &tex);
			if (FAILED(hr) || !tex)
				return 0;

			D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
			sd.Format = td.Format;
			sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			sd.Texture2D.MostDetailedMip = 0;
			sd.Texture2D.MipLevels = n;

			ID3D11ShaderResourceView *srv = nullptr;
			hr = gDX11Registry.device->CreateShaderResourceView(tex, &sd, &srv);
			if (FAILED(hr) || !srv) {
				tex->Release();
				return 0;
			}

			NkDX11TextureEntry *e = nkentseu::memory::NkGetDefaultAllocator().New<NkDX11TextureEntry>();
			e->texture = tex;
			e->srv = srv;
			e->width = w;
			e->height = h;
			e->filter = NkTextureFilter::NK_TextureFilter_Linear;
			e->wrap = NkTextureWrap::NK_TextureWrap_Clamp;
			DX11_RebuildSampler(e);

			gDX11Registry.entries.PushBack(e);
			return (uint32)gDX11Registry.entries.Size(); // ID 1-based
		}

		uint32 NkDX11Renderer2D::CreateDX11Texture(uint32 w, uint32 h, const uint8 *rgba) {
			const uint8 *level[1] = {rgba};
			return DX11_CreateTextureN(w, h, 1u, level);
		}

		// Texture avec niveaux reduits (NkTextureBackend::CreateMips).
		static uint32 DX11_CreateTextureMips(uint32 w, uint32 h, uint32 n, const uint8 *const *level) {
			return DX11_CreateTextureN(w, h, n, level);
		}

		void NkDX11Renderer2D::UpdateDX11Texture(uint32 id, uint32 x, uint32 y, uint32 w, uint32 h, const uint8 *rgba) {
			NkDX11TextureEntry *e = DX11_GetEntry(id);
			if (!e || !e->texture || !gDX11Registry.context || !rgba)
				return;
			if (w == 0 || h == 0)
				return;

			D3D11_BOX box{};
			box.left = x;
			box.top = y;
			box.front = 0;
			box.right = x + w;
			box.bottom = y + h;
			box.back = 1;

			gDX11Registry.context->UpdateSubresource(e->texture, 0, &box, rgba, w * 4, 0);
		}

		void NkDX11Renderer2D::DeleteDX11Texture(uint32 id) {
			NkDX11TextureEntry *e = DX11_GetEntry(id);
			if (!e)
				return;
			if (e->sampler) {
				e->sampler->Release();
				e->sampler = nullptr;
			}
			if (e->srv) {
				e->srv->Release();
				e->srv = nullptr;
			}
			if (e->texture) {
				e->texture->Release();
				e->texture = nullptr;
			}
			nkentseu::memory::NkGetDefaultAllocator().Delete(e);
			gDX11Registry.entries[id - 1] = nullptr;
		}

		void NkDX11Renderer2D::SetDX11TextureFilter(uint32 id, NkTextureFilter f) {
			NkDX11TextureEntry *e = DX11_GetEntry(id);
			if (!e)
				return;
			e->filter = f;
			DX11_RebuildSampler(e);
		}

		void NkDX11Renderer2D::SetDX11TextureWrap(uint32 id, NkTextureWrap w) {
			NkDX11TextureEntry *e = DX11_GetEntry(id);
			if (!e)
				return;
			e->wrap = w;
			DX11_RebuildSampler(e);
		}

		// =============================================================================
		bool NkDX11Renderer2D::Initialize(NkIGraphicsContext *ctx) {
			if (mIsValid)
				return false;
			if (!ctx || ctx->GetApi() != NkGraphicsApi::NK_GraphicsApi_DX11) {
				NK_DX11_2D_ERR("Requires a DX11 graphics context");
				return false;
			}
			mCtx = ctx;

			NkDX11ContextData *d = NkNativeContext::DX11(ctx);
			if (!d || !d->device || !d->context) {
				NK_DX11_2D_ERR("Invalid DX11 context data");
				return false;
			}
			mDevice = d->device;
			mDevCtx = d->context;

			if (!CreateShaders())
				return false;
			if (!CreateBuffers())
				return false;
			if (!CreateStates())
				return false;
			if (!CreateWhiteTexture())
				return false;

			NkContextInfo info = ctx->GetInfo();
			const uint32 W = info.windowWidth > 0 ? info.windowWidth : 800;
			const uint32 H = info.windowHeight > 0 ? info.windowHeight : 600;
			mDefaultView.center = {W * 0.5f, H * 0.5f};
			mDefaultView.size = {(float)W, (float)H};
			mCurrentView = mDefaultView;
			mViewport = {0, 0, (int32)W, (int32)H};

			float proj[16];
			mCurrentView.ToProjectionMatrix(proj);
			UploadProjection(proj);

			// ── Enregistrement dispatch table NkTexture (cf NkTextureBackend.h) ──
			// Capture device/context dans la registry globale puis publie les 5
			// callbacks statiques. NkTexture::Create/Update/Destroy/SetFilter/
			// SetWrap utilisera ces helpers pour gerer ses textures DX11.
			gDX11Registry.device = mDevice.Get();
			gDX11Registry.context = mDevCtx.Get();
			{
				NkTextureBackend backend{};
				backend.Create = &NkDX11Renderer2D::CreateDX11Texture;
				backend.CreateMips = &DX11_CreateTextureMips; //
				backend.Update = &NkDX11Renderer2D::UpdateDX11Texture;
				backend.Destroy = &NkDX11Renderer2D::DeleteDX11Texture;
				backend.SetFilter = &NkDX11Renderer2D::SetDX11TextureFilter;
				backend.SetWrap = &NkDX11Renderer2D::SetDX11TextureWrap;
				NkTextureSetBackend(backend);
			}

			// NkShader sur DX11 : compile HLSL via D3DCompile + CreatePixel/
			// VertexShader. La switch shader user / shader engine se fait en
			// OMSet*/PSSet* dans SubmitBatches. Implementation differee — stub
			// installe pour preserver la consistance API.
			NkShaderInstallUnsupportedBackend("DX11");
			// ── Dispatch NkRenderTexture (offscreen RTV+SRV) ──────────────────────
			{
				NkRenderTextureBackend rtb{};
				rtb.Create = &NkDX11Renderer2D::CreateDX11RenderTexture;
				rtb.Destroy = &NkDX11Renderer2D::DestroyDX11RenderTexture;
				rtb.Bind = &NkDX11Renderer2D::BindDX11RenderTexture;
				rtb.Unbind = &NkDX11Renderer2D::UnbindDX11RenderTexture;
				rtb.GetColorTextureGPUId = &NkDX11Renderer2D::GetDX11RenderTextureColorId;
				NkRenderTextureSetBackend(rtb);
			}

			mIsValid = true;
			NK_DX11_2D_LOG("Initialized");
			return true;
		}

		// =============================================================================
		bool NkDX11Renderer2D::CreateShaders() {
			ComPtr<ID3DBlob> vsBlob, psBlob, errBlob;
			HRESULT hr = D3DCompile(kDX11_2D_HLSL, strlen(kDX11_2D_HLSL), nullptr, nullptr, nullptr, "VS", "vs_4_0", 0,
									0, &vsBlob, &errBlob);
			if (FAILED(hr)) {
				NK_DX11_2D_ERR("VS compile: %s", errBlob ? (char *)errBlob->GetBufferPointer() : "?");
				return false;
			}
			hr = D3DCompile(kDX11_2D_HLSL, strlen(kDX11_2D_HLSL), nullptr, nullptr, nullptr, "PS", "ps_4_0", 0, 0,
							&psBlob, &errBlob);
			if (FAILED(hr)) {
				NK_DX11_2D_ERR("PS compile: %s", errBlob ? (char *)errBlob->GetBufferPointer() : "?");
				return false;
			}

			NK_DX11_2D_CHECK(
				mDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &mVS),
				"CreateVertexShader");
			NK_DX11_2D_CHECK(
				mDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &mPS),
				"CreatePixelShader");

			D3D11_INPUT_ELEMENT_DESC layout[] = {
				{"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
				{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
				{"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
			};
			NK_DX11_2D_CHECK(mDevice->CreateInputLayout(layout, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
														&mInputLayout),
							 "CreateInputLayout");
			return true;
		}

		// =============================================================================
		bool NkDX11Renderer2D::CreateBuffers() {
			// Dynamic vertex buffer
			D3D11_BUFFER_DESC vbd{};
			vbd.ByteWidth = kMaxVertices * (UINT)sizeof(NkVertex2D);
			vbd.Usage = D3D11_USAGE_DYNAMIC;
			vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
			vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
			NK_DX11_2D_CHECK(mDevice->CreateBuffer(&vbd, nullptr, &mVB), "CreateVB");

			// Dynamic index buffer
			D3D11_BUFFER_DESC ibd{};
			ibd.ByteWidth = kMaxIndices * (UINT)sizeof(uint32);
			ibd.Usage = D3D11_USAGE_DYNAMIC;
			ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
			ibd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
			NK_DX11_2D_CHECK(mDevice->CreateBuffer(&ibd, nullptr, &mIB), "CreateIB");

			// Constant buffer for projection matrix
			D3D11_BUFFER_DESC cbd{};
			cbd.ByteWidth = 64; // 4x4 float
			cbd.Usage = D3D11_USAGE_DYNAMIC;
			cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
			NK_DX11_2D_CHECK(mDevice->CreateBuffer(&cbd, nullptr, &mCBProj), "CreateCB");
			return true;
		}

		// =============================================================================
		bool NkDX11Renderer2D::CreateStates() {
			// Blend states
			auto MakeBlend = [&](D3D11_BLEND src, D3D11_BLEND dst, D3D11_BLEND srcA, D3D11_BLEND dstA,
								 ComPtr<ID3D11BlendState> &out) -> bool {
				D3D11_BLEND_DESC bd{};
				bd.RenderTarget[0].BlendEnable = TRUE;
				bd.RenderTarget[0].SrcBlend = src;
				bd.RenderTarget[0].DestBlend = dst;
				bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
				bd.RenderTarget[0].SrcBlendAlpha = srcA;
				bd.RenderTarget[0].DestBlendAlpha = dstA;
				bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
				bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
				return SUCCEEDED(mDevice->CreateBlendState(&bd, &out));
			};
			MakeBlend(D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA,
					  mBlendAlpha);
			MakeBlend(D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_ONE, mBlendAdd);
			MakeBlend(D3D11_BLEND_DEST_COLOR, D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, mBlendMul);
			// 2026-09-04 : les quatre modes exacts de plus (l'operation en parametre)
			auto MakeBlendOp = [&](D3D11_BLEND src, D3D11_BLEND dst, D3D11_BLEND_OP op,
								   ComPtr<ID3D11BlendState> &out) -> bool {
				D3D11_BLEND_DESC bd{};
				bd.RenderTarget[0].BlendEnable = TRUE;
				bd.RenderTarget[0].SrcBlend = src;
				bd.RenderTarget[0].DestBlend = dst;
				bd.RenderTarget[0].BlendOp = op;
				bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
				bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
				bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
				bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
				return SUCCEEDED(mDevice->CreateBlendState(&bd, &out));
			};
			MakeBlendOp(D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_COLOR, D3D11_BLEND_OP_ADD, mBlendScreen);
			MakeBlendOp(D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_MIN, mBlendDarken);
			MakeBlendOp(D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_MAX, mBlendLighten);
			MakeBlendOp(D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, mBlendPlus);

			D3D11_BLEND_DESC bdn{}; // no blend
			bdn.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
			mDevice->CreateBlendState(&bdn, &mBlendNone);

			// Rasterizer (no culling, no depth clip for 2D)
			D3D11_RASTERIZER_DESC rd{};
			rd.FillMode = D3D11_FILL_SOLID;
			rd.CullMode = D3D11_CULL_NONE;
			// Scissor toujours active : on fournit un rect plein-viewport quand il n'y
			// a pas de clip, ou le rect de clip quand il y en a un (cf. SubmitBatches).
			rd.ScissorEnable = TRUE;
			rd.DepthClipEnable = FALSE;
			mDevice->CreateRasterizerState(&rd, &mRasterState);

			// Depth stencil (no depth test for 2D)
			D3D11_DEPTH_STENCIL_DESC dsd{};
			dsd.DepthEnable = FALSE;
			dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
			mDevice->CreateDepthStencilState(&dsd, &mDSSState);

			// Samplers
			D3D11_SAMPLER_DESC sd{};
			sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
			sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
			mDevice->CreateSamplerState(&sd, &mSamplerLinear);
			sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
			mDevice->CreateSamplerState(&sd, &mSamplerNearest);

			return true;
		}

		// =============================================================================
		bool NkDX11Renderer2D::CreateWhiteTexture() {
			D3D11_TEXTURE2D_DESC td{};
			td.Width = td.Height = 1;
			td.MipLevels = td.ArraySize = 1;
			td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			td.SampleDesc.Count = 1;
			td.Usage = D3D11_USAGE_IMMUTABLE;
			td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			const uint32 white = 0xFFFFFFFFu;
			D3D11_SUBRESOURCE_DATA init{&white, 4, 4};
			NK_DX11_2D_CHECK(mDevice->CreateTexture2D(&td, &init, &mWhiteTex), "CreateWhiteTex");
			NK_DX11_2D_CHECK(mDevice->CreateShaderResourceView(mWhiteTex.Get(), nullptr, &mWhiteSRV), "CreateWhiteSRV");
			return true;
		}

		// =============================================================================
		void NkDX11Renderer2D::Shutdown() {
			if (!mIsValid)
				return;

			// Desenregistre la dispatch table (NkTexture::Destroy ulterieurs no-op)
			// et libere toutes les textures restantes dans la registry globale.
			{
				NkTextureBackend empty{};
				NkTextureSetBackend(empty);
			}
			for (usize i = 0; i < gDX11Registry.entries.Size(); ++i) {
				NkDX11TextureEntry *e = gDX11Registry.entries[i];
				if (!e)
					continue;
				if (e->sampler) {
					e->sampler->Release();
					e->sampler = nullptr;
				}
				if (e->srv) {
					e->srv->Release();
					e->srv = nullptr;
				}
				if (e->texture) {
					e->texture->Release();
					e->texture = nullptr;
				}
				nkentseu::memory::NkGetDefaultAllocator().Delete(e);
				gDX11Registry.entries[i] = nullptr;
			}
			gDX11Registry.entries.Clear();
			gDX11Registry.device = nullptr;
			gDX11Registry.context = nullptr;

			mWhiteSRV.Reset();
			mWhiteTex.Reset();
			mSamplerNearest.Reset();
			mSamplerLinear.Reset();
			mDSSState.Reset();
			mRasterState.Reset();
			mBlendNone.Reset();
			mBlendMul.Reset();
			mBlendAdd.Reset();
			mBlendAlpha.Reset();
			mCBProj.Reset();
			mIB.Reset();
			mVB.Reset();
			mInputLayout.Reset();
			mPS.Reset();
			mVS.Reset();
			mIsValid = false;
			NK_DX11_2D_LOG("Shutdown");
		}

		// =============================================================================
		void NkDX11Renderer2D::Clear(const NkColor2D &col) {
			NkDX11ContextData *d = NkNativeContext::DX11(mCtx);
			if (!d || !d->context)
				return;
			math::NkColorF cf = col.ToColorF();
			float fc[4] = {cf.r, cf.g, cf.b, cf.a};
			// Si une render-texture offscreen est liee, on clear SA RTV ; sinon le back buffer.
			ID3D11RenderTargetView *rtv = gDX11RTRegistry.currentRTV ? gDX11RTRegistry.currentRTV : d->rtv.Get();
			if (rtv)
				d->context->ClearRenderTargetView(rtv, fc);
		}

		// =============================================================================
		void NkDX11Renderer2D::ApplyBlendMode(NkBlendMode mode) {
			if (mode == mLastBlend)
				return;
			mLastBlend = mode;
			const float factor[4] = {0, 0, 0, 0};
			switch (mode) {
				case NkBlendMode::NK_BlendMode_Alpha:
					mDevCtx->OMSetBlendState(mBlendAlpha.Get(), factor, 0xFFFFFFFF);
					break;
				case NkBlendMode::NK_BlendMode_Add:
					mDevCtx->OMSetBlendState(mBlendAdd.Get(), factor, 0xFFFFFFFF);
					break;
				case NkBlendMode::NK_BlendMode_Multiply:
					mDevCtx->OMSetBlendState(mBlendMul.Get(), factor, 0xFFFFFFFF);
					break;
				case NkBlendMode::NK_BlendMode_Screen:
					mDevCtx->OMSetBlendState(mBlendScreen.Get(), factor, 0xFFFFFFFF);
					break;
				case NkBlendMode::NK_BlendMode_Darken:
					mDevCtx->OMSetBlendState(mBlendDarken.Get(), factor, 0xFFFFFFFF);
					break;
				case NkBlendMode::NK_BlendMode_Lighten:
					mDevCtx->OMSetBlendState(mBlendLighten.Get(), factor, 0xFFFFFFFF);
					break;
				case NkBlendMode::NK_BlendMode_Plus_Lighter:
					mDevCtx->OMSetBlendState(mBlendPlus.Get(), factor, 0xFFFFFFFF);
					break;
				default:
					mDevCtx->OMSetBlendState(mBlendNone.Get(), factor, 0xFFFFFFFF);
					break;
			}
		}

		// =============================================================================
		void NkDX11Renderer2D::BeginBackend() {
			// Bind la RTV du contexte comme cible de rendu active. Sans ca, les
			// drawcalls n'ont aucune cible liee -> invisibles (alors que Clear, via
			// ClearRenderTargetView, efface bien le fond car il cible la RTV
			// directement sans la binder). C'etait LA cause du "background OK mais
			// drawcalls invisibles" en DX11. DSV null : le 2D desactive le depth.
			if (NkDX11ContextData *d = NkNativeContext::DX11(mCtx)) {
				if (d->context && d->rtv) {
					ID3D11RenderTargetView *rtvs[] = {d->rtv.Get()};
					d->context->OMSetRenderTargets(1, rtvs, nullptr);
				}
			}
			mDevCtx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
			mDevCtx->IASetInputLayout(mInputLayout.Get());
			mDevCtx->VSSetShader(mVS.Get(), nullptr, 0);
			mDevCtx->PSSetShader(mPS.Get(), nullptr, 0);
			mDevCtx->RSSetState(mRasterState.Get());
			mDevCtx->OMSetDepthStencilState(mDSSState.Get(), 0);
			ID3D11Buffer *cbs[] = {mCBProj.Get()};
			mDevCtx->VSSetConstantBuffers(0, 1, cbs);
			ID3D11SamplerState *samp[] = {mSamplerLinear.Get()};
			mDevCtx->PSSetSamplers(0, 1, samp);
			mLastBlend = NkBlendMode::NK_BlendMode_None;
			ApplyBlendMode(NkBlendMode::NK_BlendMode_Alpha);
		}

		// =============================================================================
		void NkDX11Renderer2D::EndBackend() {
		}

		// =============================================================================
		void NkDX11Renderer2D::SubmitBatches(const NkBatchGroup *groups, uint32 groupCount, const NkVertex2D *verts,
											 uint32 vCount, const uint32 *idx, uint32 iCount) {
			if (!mIsValid || !vCount || !iCount)
				return;

			// (21/12/2026) LES ENVOIS SE SUIVENT DANS LE MEME TAMPON (WRITE_NO_OVERWRITE) ; un tampon neuf (DISCARD)
			// seulement quand il est plein. Avant, CHAQUE envoi, fut-il de six sommets, demandait au pilote un tampon
			// neuf de 5,2 Mo et un autre de 1,6 Mo : a 519 envois par image, 25 ms de la salle de NKAgency.
			// NK_ENVOI_AVANT & 2 : l'ancien chemin, pour comparer dans le meme binaire.
			static const bool newEachTime = [] {
				const char *e = getenv("NK_ENVOI_AVANT");
				return e && ((e[0] - '0') & 2) != 0;
			}();
			if (newEachTime || mPosVB + vCount > kMaxVertices || mPosIB + iCount > kMaxIndices) {
				mPosVB = 0;
				mPosIB = 0;
				++mStats.newBuffers;
			}
			const uint32 firstVertex = mPosVB, firstIndex = mPosIB;

			// Upload vertices
			{
				D3D11_MAPPED_SUBRESOURCE m{};
				if (FAILED(mDevCtx->Map(mVB.Get(), 0,
										firstVertex == 0 ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE, 0,
										&m)))
					return;
				memcpy(static_cast<NkVertex2D *>(m.pData) + firstVertex, verts, vCount * sizeof(NkVertex2D));
				mDevCtx->Unmap(mVB.Get(), 0);
			}

			// Upload indices
			{
				D3D11_MAPPED_SUBRESOURCE m{};
				if (FAILED(mDevCtx->Map(
						mIB.Get(), 0, firstIndex == 0 ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE, 0, &m)))
					return;
				memcpy(static_cast<uint32 *>(m.pData) + firstIndex, idx, iCount * sizeof(uint32));
				mDevCtx->Unmap(mIB.Get(), 0);
			}
			mPosVB += vCount;
			mPosIB += iCount;

			UINT stride = (UINT)sizeof(NkVertex2D), off = 0;
			ID3D11Buffer *vbs[] = {mVB.Get()};
			mDevCtx->IASetVertexBuffers(0, 1, vbs, &stride, &off);
			mDevCtx->IASetIndexBuffer(mIB.Get(), DXGI_FORMAT_R32_UINT, 0);

			// Set viewport
			D3D11_VIEWPORT vp{};
			vp.TopLeftX = (float)mViewport.left;
			vp.TopLeftY = (float)mViewport.top;
			vp.Width = (float)mViewport.width;
			vp.Height = (float)mViewport.height;
			vp.MinDepth = 0.f;
			vp.MaxDepth = 1.f;
			mDevCtx->RSSetViewports(1, &vp);

			// Scissor (rasterizer state a ScissorEnable=TRUE) : clip si actif, sinon
			// plein viewport. D3D11_RECT = {left, top, right, bottom}, origine haut-gauche.
			D3D11_RECT sc{};
			if (mHasClip) {
				sc.left = (LONG)mClipRect.x;
				sc.top = (LONG)mClipRect.y;
				sc.right = (LONG)(mClipRect.x + mClipRect.width);
				sc.bottom = (LONG)(mClipRect.y + mClipRect.height);
			} else {
				sc.left = (LONG)mViewport.left;
				sc.top = (LONG)mViewport.top;
				sc.right = (LONG)(mViewport.left + mViewport.width);
				sc.bottom = (LONG)(mViewport.top + mViewport.height);
			}
			mDevCtx->RSSetScissorRects(1, &sc);

			for (uint32 g = 0; g < groupCount; ++g) {
				const auto &group = groups[g];
				ApplyBlendMode(group.blendMode);

				// Resolution texture : ID 1-based stocke dans mGPUId par NkTexture
				// -> entry registry (SRV + sampler dedie). Fallback sur les SRV/
				// sampler par defaut (white tex + linear clamp) si aucune.
				ID3D11ShaderResourceView *srv = mWhiteSRV.Get();
				ID3D11SamplerState *sampler = mSamplerLinear.Get();
				if (group.texture) {
					NkDX11TextureEntry *e = DX11_GetEntry(group.texture->GetGPUId());
					if (e) {
						if (e->srv)
							srv = e->srv;
						if (e->sampler)
							sampler = e->sampler;
					} else if (group.texture->GetHandle()) {
						// Compat : un caller externe a injecte directement un SRV.
						srv = static_cast<ID3D11ShaderResourceView *>(group.texture->GetHandle());
					}
				}
				mDevCtx->PSSetShaderResources(0, 1, &srv);
				mDevCtx->PSSetSamplers(0, 1, &sampler);
				mDevCtx->DrawIndexed((UINT)group.indexCount, firstIndex + group.indexStart, (INT)firstVertex);
			}
		}

		// =============================================================================
		void NkDX11Renderer2D::UploadProjection(const float32 proj[16]) {
			if (!mCBProj)
				return;
			D3D11_MAPPED_SUBRESOURCE m{};
			mDevCtx->Map(mCBProj.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
			memcpy(m.pData, proj, 64);
			mDevCtx->Unmap(mCBProj.Get(), 0);
		}

		// =============================================================================
		// Dispatch NkRenderTexture (offscreen) — RTV pour dessiner, SRV/entry texture
		// pour sampler le resultat. Contexte immediat : Bind = OMSetRenderTargets.
		// =============================================================================
		uint32 NkDX11Renderer2D::CreateDX11RenderTexture(uint32 w, uint32 h) {
			if (!gDX11Registry.device || w == 0 || h == 0)
				return 0;
			D3D11_TEXTURE2D_DESC td{};
			td.Width = w;
			td.Height = h;
			td.MipLevels = 1;
			td.ArraySize = 1;
			td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			td.SampleDesc.Count = 1;
			td.Usage = D3D11_USAGE_DEFAULT;
			td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
			ID3D11Texture2D *tex = nullptr;
			if (FAILED(gDX11Registry.device->CreateTexture2D(&td, nullptr, &tex)) || !tex)
				return 0;
			ID3D11RenderTargetView *rtv = nullptr;
			if (FAILED(gDX11Registry.device->CreateRenderTargetView(tex, nullptr, &rtv))) {
				tex->Release();
				return 0;
			}
			D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
			sd.Format = td.Format;
			sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			sd.Texture2D.MostDetailedMip = 0;
			sd.Texture2D.MipLevels = 1;
			ID3D11ShaderResourceView *srv = nullptr;
			if (FAILED(gDX11Registry.device->CreateShaderResourceView(tex, &sd, &srv))) {
				rtv->Release();
				tex->Release();
				return 0;
			}
			// Entry texture pour exposer le resultat au sampler (chemin GetGPUId normal).
			NkDX11TextureEntry *te = nkentseu::memory::NkGetDefaultAllocator().New<NkDX11TextureEntry>();
			te->texture = tex;
			te->srv = srv;
			te->width = w;
			te->height = h;
			te->filter = NkTextureFilter::NK_TextureFilter_Linear;
			te->wrap = NkTextureWrap::NK_TextureWrap_Clamp;
			DX11_RebuildSampler(te);
			gDX11Registry.entries.PushBack(te);
			const uint32 colorId = (uint32)gDX11Registry.entries.Size(); // 1-based
			NkDX11RTEntry *rt = nkentseu::memory::NkGetDefaultAllocator().New<NkDX11RTEntry>();
			rt->tex = tex; // possede par l'entry texture (release via DeleteDX11Texture)
			rt->rtv = rtv; // possede par l'entry RT
			rt->colorTextureId = colorId;
			rt->width = w;
			rt->height = h;
			gDX11RTRegistry.entries.PushBack(rt);
			return (uint32)gDX11RTRegistry.entries.Size(); // handle 1-based
		}

		void NkDX11Renderer2D::DestroyDX11RenderTexture(uint32 handle) {
			NkDX11RTEntry *rt = DX11_GetRT(handle);
			if (!rt)
				return;
			if (rt->rtv) {
				rt->rtv->Release();
				rt->rtv = nullptr;
			}
			// L'entry texture (tex + srv + sampler) est liberee via DeleteDX11Texture.
			DeleteDX11Texture(rt->colorTextureId);
			nkentseu::memory::NkGetDefaultAllocator().Delete(rt);
			gDX11RTRegistry.entries[handle - 1] = nullptr;
		}

		void NkDX11Renderer2D::BindDX11RenderTexture(uint32 handle) {
			NkDX11RTEntry *rt = DX11_GetRT(handle);
			if (!rt || !rt->rtv || !gDX11Registry.context)
				return;
			// Sauvegarde la cible courante (back buffer) pour restaurer au Unbind.
			gDX11Registry.context->OMGetRenderTargets(1, &gDX11RTRegistry.savedRTV, &gDX11RTRegistry.savedDSV);
			ID3D11RenderTargetView *rtvs[] = {rt->rtv};
			gDX11Registry.context->OMSetRenderTargets(1, rtvs, nullptr);
			gDX11RTRegistry.currentRTV = rt->rtv;
		}

		void NkDX11Renderer2D::UnbindDX11RenderTexture() {
			if (!gDX11Registry.context)
				return;
			ID3D11RenderTargetView *rtvs[] = {gDX11RTRegistry.savedRTV};
			gDX11Registry.context->OMSetRenderTargets(1, rtvs, gDX11RTRegistry.savedDSV);
			if (gDX11RTRegistry.savedRTV) {
				gDX11RTRegistry.savedRTV->Release();
				gDX11RTRegistry.savedRTV = nullptr;
			}
			if (gDX11RTRegistry.savedDSV) {
				gDX11RTRegistry.savedDSV->Release();
				gDX11RTRegistry.savedDSV = nullptr;
			}
			gDX11RTRegistry.currentRTV = nullptr;
		}

		uint32 NkDX11Renderer2D::GetDX11RenderTextureColorId(uint32 handle) {
			NkDX11RTEntry *rt = DX11_GetRT(handle);
			return rt ? rt->colorTextureId : 0;
		}

	} // namespace renderer
} // namespace nkentseu
#endif // WINDOWS