// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkTextureLibrary.cpp  — NKRenderer v5.0
// =============================================================================
#include "NkTextureLibrary.h"
#include "NkResources.h"
#include "NkTextureAsset.h"
#include "NkTextureCache.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h" // (23/10) env::GetEnvVar pour la contre-epreuve srgb-ignore, sans std::getenv
#include "NKTime/NkChrono.h"

#include <cstdlib> // getenv : NK_TEX_FORMAT
#include "NKImage/NKImage.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include <cmath>
#include <cstring>

namespace nkentseu {
	namespace renderer {

		NkTextureLibrary::~NkTextureLibrary() {
			Shutdown();
		}

		// =====================================================================
		// Lifecycle
		// =====================================================================
		NkRResult NkTextureLibrary::Init(NkIDevice *device, NkResources *resources) {
			if (!device) {
				NkRSetLastError(NkRResult::NK_RResult_Err_Invalid_Device, "NkTextureLibrary::Init device==nullptr");
				return NkRResult::NK_RResult_Err_Invalid_Device;
			}
			mDevice = device;
			mResources = resources;

			// Defaults : si NkResources est dispo, on enveloppe ses textures et samplers ;
			// sinon on cree des fallback locaux.
			NkSamplerHandle defaultSampler{};
			if (mResources && mResources->IsReady()) {
				defaultSampler = mResources->GetSamplerLinearRepeat();
				// ownsSampler=false : les samplers appartiennent a NkResources
				// ownsTexture=false : les textures default appartiennent a NkResources
				//                    (sinon double-free au shutdown).
				mWhite = WrapRHI(mResources->GetWhiteTex(), defaultSampler, 1, 1, 1, "White1x1", false, false);
				mBlack = WrapRHI(mResources->GetBlackTex(), defaultSampler, 1, 1, 1, "Black1x1", false, false);
				mNormal = WrapRHI(mResources->GetNormalTex(), defaultSampler, 1, 1, 1, "Normal1x1", false, false);
				mError = WrapRHI(mResources->GetMagentaTex(), defaultSampler, 1, 1, 1, "Error1x1", false, false);
			} else {
				// Fallback : creer des 1x1 en interne
				NkSamplerDesc sd = NkSamplerDesc::Linear();
				sd.addressU = sd.addressV = sd.addressW = NkAddressMode::NK_AddressMode_Repeat;
				NkSamplerHandle s = mDevice->CreateSampler(sd);
				if (!s.IsValid()) {
					NkRSetLastError(NkRResult::NK_RResult_Err_Out_Of_Memory,
									"NkTextureLibrary fallback sampler failed");
					return NkRResult::NK_RResult_Err_Out_Of_Memory;
				}

				auto Make1x1 = [&](uint8 r, uint8 g, uint8 b, uint8 a, const char *name) {
					uint8 px[4] = {r, g, b, a};
					NkTextureDesc d = NkTextureDesc::Tex2D(1, 1, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, 1);
					d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
					d.usage = NkResourceUsage::NK_ResourceUsage_Default;
					d.initialData = px;
					d.debugName = name;
					NkTextureHandle rhi = mDevice->CreateTexture(d);
					return WrapRHI(rhi, s, 1, 1, 1, name, false);
				};
				mWhite = Make1x1(255, 255, 255, 255, "White1x1");
				mBlack = Make1x1(0, 0, 0, 255, "Black1x1");
				mNormal = Make1x1(128, 128, 255, 255, "Normal1x1");
				mError = Make1x1(255, 0, 255, 255, "Error1x1");

				// Le sampler appartient a la lib (a detruire au shutdown)
				// -> on le memorise dans une entry orpheline. Plus simple :
				//    chaque entry a son propre sampler (ownsSampler flag).
				// Pour cette branche fallback, on owne le sampler via les 4 entries.
				// NB: Release detruira le sampler 4 fois — race possible.
				// Solution : marquer ownsSampler=true sur la premiere seulement.
				if (auto *eW = mTextures.Find(mWhite.id))
					eW->ownsSampler = true;
			}
			return NkRResult::NK_RResult_OK;
		}

		void NkTextureLibrary::Shutdown() {
			ReleaseAll();
		}

		void NkTextureLibrary::SetCustomLoader(NkImageLoaderFn load, NkImageFreeFn free, void *user) {
			mCustomLoad = load;
			mCustomFree = free;
			mCustomUser = user;
		}

		// =====================================================================
		// Helpers internes
		// =====================================================================
		NkTexHandle NkTextureLibrary::AllocHandle() {
			return {mNextId++};
		}

		NkTexHandle NkTextureLibrary::WrapRHI(NkTextureHandle rhi, NkSamplerHandle sampler, uint32 w, uint32 h,
											  uint32 mips, const NkString &dbgName, bool ownsSampler, bool ownsTexture,
											  NkGPUFormat dbgFormat) {
			if (!rhi.IsValid())
				return NkTexHandle::Null();
			NkTexHandle out = AllocHandle();
			TexEntry e;
			e.rhi = rhi;
			e.sampler = sampler;
			e.path = dbgName;
			e.width = w;
			e.height = h;
			e.mipLevels = mips;
			e.refCount = 1;
			e.ownsTexture = ownsTexture;
			e.ownsSampler = ownsSampler;
			e.bytes = (dbgFormat == NkGPUFormat::NK_GPUFormat_Undefined) ? EstimateBytes(w, h, mips, 4)
																		 : StringBytes(dbgFormat, w, h, mips);
			mTotalBytes += e.bytes;
			mTextures.Insert(out.id, e);
			return out;
		}

		uint64 NkTextureLibrary::StringBytes(NkGPUFormat format, uint32 w, uint32 h, uint32 mips, uint32 layers) {
			uint64 total = 0;
			uint32 cw = w, ch = h;
			for (uint32 m = 0; m < mips; m++) {
				total += NkFormatImageSize(format, cw, ch);
				if (cw > 1)
					cw >>= 1;
				if (ch > 1)
					ch >>= 1;
			}
			return total * layers;
		}

		uint64 NkTextureLibrary::EstimateBytes(uint32 w, uint32 h, uint32 mips, uint32 bpp, uint32 layers) {
			uint64 total = 0;
			uint32 cw = w, ch = h;
			for (uint32 m = 0; m < mips; m++) {
				total += (uint64)cw * ch * bpp;
				if (cw > 1)
					cw >>= 1;
				if (ch > 1)
					ch >>= 1;
			}
			return total * layers;
		}

		NkSamplerHandle NkTextureLibrary::PickSampler(const NkLoadOptions &opts) const {
			if (!mResources || !mResources->IsReady())
				return NkSamplerHandle{};
			if (opts.useAnisotropic && !opts.useClampEdge)
				return mResources->GetSamplerAnisotropic16();
			if (opts.useClampEdge)
				return mResources->GetSamplerLinearClamp();
			return mResources->GetSamplerLinearRepeat();
		}

		// =====================================================================
		// NKImage backend
		// =====================================================================
		// Conversion HDR : NK_ImagePixelFormat_RGB96_F (3 floats / pixel, stride aligne 4) ->
		// NK_ImagePixelFormat_RGBA128_F equivalent (4 floats / pixel pack, alpha=1). Necessaire
		// car NkImage::Convert() ne sait pas convertir les formats HDR (il
		// travaille en uint8). On effectue donc la conversion manuellement.
		static void HdrRgb96fToRgba128fPacked(const float32 *src, uint32 srcStrideF32, float32 *dst, uint32 w,
											  uint32 h) {
			for (uint32 y = 0; y < h; ++y) {
				const float32 *sr = src + (uint64)y * srcStrideF32;
				float32 *dr = dst + (uint64)y * w * 4;
				for (uint32 x = 0; x < w; ++x) {
					dr[x * 4 + 0] = sr[x * 3 + 0];
					dr[x * 4 + 1] = sr[x * 3 + 1];
					dr[x * 4 + 2] = sr[x * 3 + 2];
					dr[x * 4 + 3] = 1.f;
				}
			}
		}

		bool NkTextureLibrary::LoadWithNKImage(const NkString &path, NkImageData &out) {
			if (mCustomLoad) {
				return mCustomLoad(path.CStr(), &out, mCustomUser);
			}
			// Phase H : on charge sans forcer le nombre de canaux (desired=0)
			// pour que NkImage retourne le format natif du fichier. Cela evite
			// les bugs de conversion sur HDR (ConvertChannels travaille en
			// uint8 et ne supporte pas les formats float). On convertit ensuite
			// manuellement vers RGBA8 ou RGBA32F selon le besoin.
			NkImage img;
			if (!img.Load(path.CStr(), 0))
				return false;

			out.width = (uint32)img.Width();
			out.height = (uint32)img.Height();
			out.channels = 4;
			out.isHDR = img.IsHDR();

			const uint64 npx = (uint64)out.width * out.height;
			if (out.isHDR) {
				// RGB96F (3 floats packed avec align stride) ou RGBA128F.
				// Sortie : RGBA128F densement packe (4 floats / pixel).
				out.hdrPixels = (float32 *)memory::NkAlloc((nk_size)(npx * 4 * sizeof(float32)));
				if (img.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F) {
					// src stride en bytes, on le convertit en floats (stride/4).
					const uint32 srcStrideF = (uint32)(img.Stride() / sizeof(float32));
					HdrRgb96fToRgba128fPacked(reinterpret_cast<const float32 *>(img.Pixels()), srcStrideF,
											  out.hdrPixels, out.width, out.height);
				} else {
					// RGBA128F deja : copie directe (memcpy en bytes).
					memcpy(out.hdrPixels, img.Pixels(), npx * 4 * sizeof(float32));
				}
			} else {
				// LDR : on veut RGBA8 dense. Si le fichier n'est pas RGBA on
				// fait la conversion via NkImage::Convert(NK_ImagePixelFormat_RGBA32) puis on
				// extrait les pixels denses (en respectant le stride).
				NkImage rgba; // reste invalide si aucune conversion n'est necessaire
				if (img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32) {
					rgba = img.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
				}
				// Une reference, pas un pointeur : les deux candidats sont des
				// valeurs, et plus rien ne distingue « tas » de « pile ».
				const NkImage &src = rgba.IsValid() ? rgba : img;

				out.pixels = (uint8 *)memory::NkAlloc((nk_size)(npx * 4));
				const uint32 srcStride = (uint32)src.Stride();
				if (srcStride == out.width * 4) {
					memcpy(out.pixels, src.Pixels(), npx * 4);
				} else {
					// Stride aligne : copie ligne par ligne.
					for (uint32 y = 0; y < out.height; ++y) {
						memcpy(out.pixels + (uint64)y * out.width * 4, src.Pixels() + (uint64)y * srcStride,
							   out.width * 4);
					}
				}
				// `rgba` libere ses pixels toute seule en sortant de la portee.
			}
			// Les destructeurs de `img` et `rgba` liberent les pixels a la sortie
			// de scope. Il n'y a plus de Free() ni d'instance du tas.
			return true;
		}

		void NkTextureLibrary::FreeImageData(NkImageData &d) {
			if (mCustomFree) {
				mCustomFree(&d, mCustomUser);
			} else {
				if (d.pixels) {
					memory::NkFree(d.pixels);
					d.pixels = nullptr;
				}
				if (d.hdrPixels) {
					memory::NkFree(d.hdrPixels);
					d.hdrPixels = nullptr;
				}
			}
		}

		// =====================================================================
		// Upload helpers
		// =====================================================================
		NkTexHandle NkTextureLibrary::UploadColorTexture(const uint8 *rgba, uint32 w, uint32 h, bool srgb, bool genMips,
														 NkSamplerHandle sampler, const char *debugName) {
			if (!rgba || w == 0 || h == 0)
				return NkTexHandle::Null();

			// Calcul du nombre de mips
			uint32 mips = 1;
			if (genMips) {
				uint32 cw = w, ch = h;
				while (cw > 1 || ch > 1) {
					if (cw > 1)
						cw >>= 1;
					if (ch > 1)
						ch >>= 1;
					mips++;
				}
			}

			NkTextureDesc d;
			d.type = NkTextureType::NK_TextureType_Tex_2D;
			d.format = srgb ? NkGPUFormat::NK_GPUFormat_RGBA8_SRGB : NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
			d.width = w;
			d.height = h;
			d.depth = 1;
			d.arrayLayers = 1;
			d.mipLevels = mips;
			d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.initialData = rgba;
			d.rowPitch = w * 4;
			d.debugName = debugName;

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			// CreateTexture genere deja la mip chain quand initialData est fourni
			// (cf. NkVulkanDevice.cpp ~895-915, NkOpenglDevice equivalent). Re-appeler
			// GenerateMipmaps ici provoque une 2e generation sur des layouts deja en
			// SHADER_READ_ONLY_OPTIMAL -> erreurs de validation Vulkan (mips UNDEFINED
			// attendaient TRANSFER_DST_OPTIMAL).

			return WrapRHI(rhi, sampler, w, h, mips, debugName, false);
		}

		NkTexHandle NkTextureLibrary::UploadHDRTexture(const float32 *rgbaF, uint32 w, uint32 h,
													   NkSamplerHandle sampler, const char *debugName) {
			if (!rgbaF || w == 0 || h == 0)
				return NkTexHandle::Null();

			NkTextureDesc d;
			d.type = NkTextureType::NK_TextureType_Tex_2D;
			d.format = NkGPUFormat::NK_GPUFormat_RGBA32_Float;
			d.width = w;
			d.height = h;
			d.depth = 1;
			d.arrayLayers = 1;
			d.mipLevels = 1;
			d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.initialData = rgbaF;
			d.rowPitch = w * 16; // 4 floats * 4 bytes
			d.debugName = debugName;

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			return WrapRHI(rhi, sampler, w, h, 1, debugName, false);
		}

		NkTexHandle NkTextureLibrary::UploadCubemap(const uint8 *faces[6], uint32 w, uint32 h, bool srgb,
													NkSamplerHandle sampler, const char *debugName) {
			for (int i = 0; i < 6; i++)
				if (!faces[i])
					return NkTexHandle::Null();
			if (w != h)
				return NkTexHandle::Null(); // cubemap doit etre carre

			NkTextureDesc d;
			d.type = NkTextureType::NK_TextureType_Cube;
			d.format = srgb ? NkGPUFormat::NK_GPUFormat_RGBA8_SRGB : NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
			d.width = w;
			d.height = h;
			d.depth = 1;
			d.arrayLayers = 6;
			d.mipLevels = 1;
			d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.initialData = nullptr; // upload face-par-face apres
			d.debugName = debugName;

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			// Upload des 6 faces
			for (uint32 f = 0; f < 6; f++) {
				mDevice->WriteTextureRegion(rhi, faces[f], 0, 0, 0, w, h, 1, 0, f, // mipLevel=0, layer=f
											w * 4);
			}

			NkTexHandle out = WrapRHI(rhi, sampler, w, h, 1, debugName, false);
			if (auto *e = mTextures.Find(out.id)) {
				e->isCube = true;
				e->bytes = EstimateBytes(w, h, 1, 4, 6);
			}
			return out;
		}

		// =====================================================================
		// Public Load API
		// =====================================================================
		// Taille d'un fichier, pour que « combien de Mo lus » soit un chiffre et
		// pas une estimation.
		static nk_uint64 FileSizeBytes(const NkString &path) noexcept {
			NkFile f;
			if (!f.Open(path.CStr(), NkFileMode::NK_FileMode_Read_Binary))
				return 0u;
			const nk_uint64 n = nk_uint64(f.Size());
			f.Close();
			return n;
		}

		NkTexHandle NkTextureLibrary::Load(const NkString &path, const NkLoadOptions &opts) {
			if (path.Empty()) {
				NkRSetLastError(NkRResult::NK_RResult_Err_IO, "NkTextureLibrary::Load empty path");
				return mError;
			}

			// Cache hit : on incrémente le ref-count et on rend le meme handle.
			auto *cached = mPathCache.Find(path);
			if (cached) {
				if (auto *e = mTextures.Find(cached->id)) {
					e->refCount++;
					return *cached;
				}
			}

			// -- CUISSON PARESSEUSE --------------------------------------
			// L'actif cuit est un DERIVE : il vit dans `Build/Cache/Assets/`,
			// nomme par l'empreinte du CONTENU de la source melangee aux options
			// de cuisson. Source modifiee ou option changee -> autre nom -> autre
			// fichier -> recuisson. Il n'existe donc pas d'etat « actif perime » :
			// un actif perime n'est pas invalide, il est introuvable.
			NkTexOvenSettings bakeSettings = SettingsFromOptions(opts);
			// NK_TEX_FORMAT=raw : forcer le BRUT partout. Le defaut est AUTO (le
			// four regarde l'image et decide) ; cet interrupteur existe pour
			// comparer, et pour le jour ou une compression abimerait quelque chose
			// qu'on n'a pas su detecter.
			{
				static const bool s_bruteForce = [] {
					const char *v = std::getenv("NK_TEX_FORMAT");
					return v && v[0] == 'r' && v[1] == 'a' && v[2] == 'w';
				}();
				if (s_bruteForce)
					bakeSettings.compression = NK_TexFormatCode_Unknown;
			}

			// 🔴 CE QUE LE DORSAL ACCEPTE, DEMANDE AU DORSAL.
			// `NkDeviceCaps::textureCompressionBC` existe depuis toujours et
			// personne ne le lisait — c'etait l'une des trois capacites annoncees
			// que ce lot reprochait au depot. Sans cette lecture, le moteur cuit
			// en BC1 pour un dorsal qui refuse les blocs (le logiciel), obtient un
			// handle nul, retombe sur le codec, et RECOMMENCE au lancement
			// suivant : un cache qui ne sert jamais et qui coute a chaque fois.
			if (bakeSettings.compression == NK_TexFormatCode_Auto && mDevice && !mDevice->GetCaps().textureCompressionBC) {
				static bool s_reported = false;
				if (!s_reported) {
					s_reported = true;
					logger.Info("[NkTextureCache] ce dorsal n'annonce pas la compression BC : les actifs seront "
								"cuits en BRUT. Ce message ne sera pas repete.\n");
				}
				bakeSettings.compression = NK_TexFormatCode_Unknown;
			}

			nk_uint64 fingerprint = 0u;
			NkString bakedPath;
			if (NkTextureCache::Active()) {
				fingerprint = NkTextureCache::Fingerprint(path.CStr(), bakeSettings);
				if (fingerprint != 0u) {
					bakedPath = NkTextureCache::Path(fingerprint);
					if (NkTextureCache::Existe(bakedPath)) {
						// LECTURE = tout ce que fait `LoadBaked` MOINS ce que
						// `CreateFromBaked` a compte comme televersement pendant
						// CET appel. Sans la soustraction, les deux postes se
						// compteraient deux fois et leur somme ne voudrait rien
						// dire.
						const float64 uploadBefore = NkTextureCache::MsTeleversement();
						NkChrono chronoCuit;
						NkTexHandle cuit = NkTextureAssetIO::LoadBaked(bakedPath, this, &opts);
						const float64 totalCuit = chronoCuit.Elapsed().ToMilliseconds();
						const float64 televPendant = NkTextureCache::MsTeleversement() - uploadBefore;
						NkTextureCache::AddReadMs(totalCuit - televPendant, FileSizeBytes(bakedPath));
						if (cuit.IsValid()) {
							NkTextureCache::CountHit();
							mPathCache.Insert(path, cuit);
							if (auto *e = mTextures.Find(cuit.id))
								e->path = path;
							return cuit;
						}
						// L'actif existe mais ne se lit pas : on le DIT et on
						// decode. Un cache abime qui rendrait la texture d'erreur
						// serait pire que pas de cache du tout.
						logger.Warn("[NkTextureLibrary] actif cuit illisible, retour au codec : {0}\n",
									bakedPath.CStr());
					}
				}
			}

			NkImageData img{};
			NkChrono chronoDecodage;
			if (!LoadWithNKImage(path, img)) {
				// Message de log plus clair (path inclus). Le fallback est le
				// magenta marker qui rend immediatement visible le probleme.
				logger.Error("[NkTextureLibrary] Echec chargement texture : {0}\n", path.CStr());
				NkRSetLastError(NkRResult::NK_RResult_Err_IO, "NkTextureLibrary::Load decode error");
				return mError;
			}

			// Le decodage inclut la lecture du fichier source : `NkImage::Load`
			// fait les deux, et les separer demanderait d'ouvrir le codec. On le
			// DIT plutot que de laisser croire a un decodage pur.
			NkTextureCache::AddDecodeMs(chronoDecodage.Elapsed().ToMilliseconds());
			NkTextureCache::AddReadMs(0.0, FileSizeBytes(path));

			NkSamplerHandle samp = PickSampler(opts);
			const char *dbg = opts.debugName ? opts.debugName : path.CStr();

			NkChrono chronoUpload;
			NkTexHandle out;
			if (img.isHDR) {
				// HDR : srgb force a false (les float HDR sont deja lineaires).
				out = UploadHDRTexture(img.hdrPixels, img.width, img.height, samp, dbg);
			} else {
				out = UploadColorTexture(img.pixels, img.width, img.height, opts.srgb, opts.genMipmaps, samp, dbg);
			}
			NkTextureCache::AddUploadMs(chronoUpload.Elapsed().ToMilliseconds());
			// Le manque se paie UNE fois : on cuit MAINTENANT, depuis les pixels
			// deja decodes — jamais un second decodage — puis on libere.
			if (out.IsValid() && fingerprint != 0u && !bakedPath.Empty())
				BakeIntoCache(path, bakedPath, img, bakeSettings);

			FreeImageData(img);

			if (out.IsValid()) {
				mPathCache.Insert(path, out);
				if (auto *e = mTextures.Find(out.id))
					e->path = path;
				logger.Info("[NkTextureLibrary] Texture chargee : {0} ({1}x{2}{3})\n", path.CStr(), img.width,
							img.height, img.isHDR ? " HDR" : (opts.srgb ? " sRGB" : " UNORM"));
			}
			return out;
		}

		NkTexHandle NkTextureLibrary::LoadHDR(const NkString &path, const NkLoadOptions &opts) {
			// HDR : par defaut srgb=false (deja en lineaire), genMips=opt
			NkLoadOptions o = opts;
			o.srgb = false;
			return Load(path, o);
		}

		NkTexHandle NkTextureLibrary::LoadCubemap(const NkString paths[6], const NkLoadOptions &opts) {
			// Charge les 6 faces
			NkImageData faces[6]{};
			uint32 W = 0, H = 0;
			for (int i = 0; i < 6; i++) {
				if (!LoadWithNKImage(paths[i], faces[i])) {
					for (int j = 0; j < i; j++)
						FreeImageData(faces[j]);
					NkRSetLastError(NkRResult::NK_RResult_Err_IO, "NkTextureLibrary::LoadCubemap face missing");
					return mError;
				}
				if (i == 0) {
					W = faces[i].width;
					H = faces[i].height;
				} else if (faces[i].width != W || faces[i].height != H) {
					// Toutes les faces doivent etre de meme taille
					for (int j = 0; j <= i; j++)
						FreeImageData(faces[j]);
					NkRSetLastError(NkRResult::NK_RResult_Err_Bad_Format,
									"NkTextureLibrary::LoadCubemap faces de taille differente");
					return mError;
				}
			}

			const uint8 *facesPtr[6] = {faces[0].pixels, faces[1].pixels, faces[2].pixels,
										faces[3].pixels, faces[4].pixels, faces[5].pixels};
			NkSamplerHandle samp =
				mResources && mResources->IsReady() ? mResources->GetSamplerCubemap() : PickSampler(opts);
			const char *dbg = opts.debugName ? opts.debugName : "Cubemap";
			NkTexHandle out = UploadCubemap(facesPtr, W, H, opts.srgb, samp, dbg);

			for (int i = 0; i < 6; i++)
				FreeImageData(faces[i]);
			return out;
		}

		// =====================================================================
		// Manuel
		// =====================================================================
		NkTexHandle NkTextureLibrary::Create(const NkTextureCreateDesc &desc) {
			NkTextureDesc d;
			d.type = desc.isCubemap ? NkTextureType::NK_TextureType_Cube : NkTextureType::NK_TextureType_Tex_2D;
			// (16/10/2026, agent rendu) `srgb` ETAIT DECLARE ET LU PAR PERSONNE : le pont
			// glTF/FBX (NkGLTFMaterialBridge::UploadImage) et le streaming le posent pour
			// les albedos, mais le format restait RGBA8_UNORM -- l'echantillonneur rendait
			// les valeurs sRGB telles quelles, et les nuanceurs (qui supposent la couleur
			// delinearisee, cf. skin.frag : « PAS de pow ») eclairaient du sRGB comme du
			// lineaire : textures delavees, peau terne. Decouvert le 16/10 a 12 h 55 : la
			// couleur de reference de la peau, lue sur la texture en lineaire, ne
			// retrouvait pas la couleur du nuanceur. Un format explicite (autre que
			// RGBA8_UNORM) est garde tel quel.
			// CONTRE-EPREUVE (banc de la peau de PV3DE) : NK_RENDU_MUTATION=srgb-ignore remet
			// le defaut (le drapeau ignore), pour photographier l'« avant ».
			static int ignoreSrgb = -1;
			if (ignoreSrgb < 0) {
				// (23/10) sans std::getenv ni std::strcmp (garde std) : comparaison caractère par caractère
				const char *m = nkentseu::env::GetEnvVar("NK_RENDU_MUTATION");
				const char *wanted = "srgb-ignore";
				int32 k = 0;
				while (m != nullptr && m[k] != '\0' && m[k] == wanted[k]) {
					++k;
				}
				ignoreSrgb = (m != nullptr && m[k] == '\0' && wanted[k] == '\0') ? 1 : 0;
			}
			d.format = (desc.srgb && desc.format == NkGPUFormat::NK_GPUFormat_RGBA8_Unorm && ignoreSrgb == 0)
						   ? NkGPUFormat::NK_GPUFormat_RGBA8_SRGB
						   : desc.format;
			d.width = desc.width;
			d.height = desc.height;
			d.depth = desc.depth;
			d.arrayLayers = desc.isCubemap ? 6 : 1;
			d.mipLevels = desc.mipLevels > 0 ? desc.mipLevels : 1;
			d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.initialData = desc.pixels;
			d.rowPitch = desc.width * 4;
			d.debugName = desc.debugName;

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			if (desc.genMips && d.mipLevels > 1)
				mDevice->GenerateMipmaps(rhi, NkFilter::NK_Filter_Linear);

			NkSamplerHandle samp =
				mResources && mResources->IsReady() ? mResources->GetSamplerLinearRepeat() : NkSamplerHandle{};
			return WrapRHI(rhi, samp, desc.width, desc.height, d.mipLevels, desc.debugName ? desc.debugName : "Manual",
						   false);
		}

		// =====================================================================
		// Cuisson d'un manque de cache
		// =====================================================================
		void NkTextureLibrary::BakeIntoCache(const NkString &source, const NkString &bakedPath, const NkImageData &img,
											 const NkTexOvenSettings &settings) {
			// `LoadWithNKImage` rend TOUJOURS du RGBA dense : RGBA8 en LDR, RGBA128F
			// en HDR. Le four n'a donc pas a redecouvrir le format.
			const nk_uint8 *pixels = img.isHDR ? reinterpret_cast<const nk_uint8 *>(img.hdrPixels)
											   : static_cast<const nk_uint8 *>(img.pixels);
			const NkImagePixelFormat fmt = img.isHDR ? NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F
													 : NkImagePixelFormat::NK_ImagePixelFormat_RGBA32;
			if (!pixels || img.width == 0 || img.height == 0) {
				NkTextureCache::CountRefusal();
				return;
			}

			// En HDR le chemin de televersement d'aujourd'hui ne pose qu'un seul
			// niveau (`UploadHDRTexture`, mipLevels = 1) : l'actif doit dire la MEME
			// chose, sinon le cache changerait le rendu au lieu de l'accelerer.
			NkTexOvenSettings r = settings;
			if (img.isHDR) {
				r.sRGB = false;
				r.generateMips = false;
			}

			NkVector<nk_uint8> payload;
			NkString err;
			if (!NkTextureOven::BakeFromPixels(pixels, img.width, img.height, fmt, 0u, r, payload, &err)) {
				static bool s_refusalReported = false;
				if (!s_refusalReported) {
					s_refusalReported = true;
					logger.Warn("[NkTextureCache] « {0} » n'est pas cuisinable ({1}) : cette famille restera decodee a "
								"chaque chargement. Ce message ne sera pas repete.\n",
								source.CStr(), err.CStr());
				}
				NkTextureCache::CountRefusal();
				return;
			}
			NkTextureCache::RecordDecision(NkTextureOven::LastDecision());
			if (NkTextureCache::Write(bakedPath, payload.Data(), payload.Size(), source)) {
				NkTextureCache::CompterManque();
				// UNE LIGNE PAR CUISSON : c'est ce qui manquait. Sans elle, la
				// premiere course est lente et personne ne sait pourquoi.
				logger.Info("[NkTextureCache] cuit : {0} -> {1} ({2}, {3} Mo)\n", source.CStr(),
							NkTextureOven::LastDecision().CStr(), bakedPath.CStr(), double(payload.Size()) / 1048576.0);
			} else {
				NkTextureCache::CountRefusal();
			}
		}

		// =====================================================================
		// Actif deja cuit — televersement sans decodage
		// =====================================================================
		NkGPUFormat NkTextureLibrary::GpuFormatFromCode(uint32 code) {
			switch (code) {
				case NK_TexFormatCode_R8_Unorm:
					return NkGPUFormat::NK_GPUFormat_R8_Unorm;
				case NK_TexFormatCode_RG8_Unorm:
					return NkGPUFormat::NK_GPUFormat_RG8_Unorm;
				case NK_TexFormatCode_RGBA8_Unorm:
					return NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
				case NK_TexFormatCode_RGBA8_SRGB:
					return NkGPUFormat::NK_GPUFormat_RGBA8_SRGB;
				case NK_TexFormatCode_RGB32_Float:
					return NkGPUFormat::NK_GPUFormat_RGB32_Float;
				case NK_TexFormatCode_RGBA32_Float:
					return NkGPUFormat::NK_GPUFormat_RGBA32_Float;
				// Formats par blocs LIVRES : le RHI sait les televerser depuis le
				// 2026-09-05 (arithmetique de blocs dans les quatre dorsaux).
				case NK_TexFormatCode_BC1_RGB_Unorm:
					return NkGPUFormat::NK_GPUFormat_BC1_RGB_Unorm;
				case NK_TexFormatCode_BC1_RGB_SRGB:
					return NkGPUFormat::NK_GPUFormat_BC1_RGB_SRGB;
				default:
					// Y compris NKTEXFMT_RGB8_* (aucun format GPU a 3 octets) et
					// TOUS les codes par blocs : `NkFormatBytesPerPixel` rend 0
					// pour eux, donc le pas de ligne et la taille de televersement
					// seraient nuls. Le refus est ici, pas plus loin.
					return NkGPUFormat::NK_GPUFormat_Undefined;
			}
		}

		NkTexHandle NkTextureLibrary::CreateFromBaked(const NkTexView &view, const NkLoadOptions &opts) {
			if (!mDevice)
				return NkTexHandle::Null();
			if (view.levels.Size() == 0 || view.width == 0 || view.height == 0) {
				logger.Error("[NkTextureLibrary] actif cuit vide\n");
				return NkTexHandle::Null();
			}

			const NkGPUFormat fmt = GpuFormatFromCode(view.formatCode);
			if (fmt == NkGPUFormat::NK_GPUFormat_Undefined) {
				logger.Error("[NkTextureLibrary] actif cuit : format {0} non televersable par ce RHI\n",
							 NkTexFormatName(view.formatCode));
				return NkTexHandle::Null();
			}

			const uint32 mips = view.mipCount > 0 ? view.mipCount : 1u;
			const bool cube = view.IsCubemap();

			NkTextureDesc d;
			d.type = cube ? NkTextureType::NK_TextureType_Cube : NkTextureType::NK_TextureType_Tex_2D;
			d.format = fmt;
			d.width = view.width;
			d.height = view.height;
			d.depth = 1;
			d.arrayLayers = cube ? 6u : view.arrayLayers;
			d.mipLevels = mips;
			d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.initialData = nullptr; // VOIR l'en-tete : surtout pas les pixels ici
			d.rowPitch = view.levels[0].rowPitch;
			d.debugName = opts.debugName ? opts.debugName : "BakedTexture";

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			// Chaque niveau, tel quel. L'ordre du fichier est mip 0..N-1 pour la
			// couche 0, puis la couche 1, etc.
			NkChrono writeTimer;
			uint64 bytes = 0;
			for (nk_size i = 0; i < view.levels.Size(); ++i) {
				const NkTexLevelView &n = view.levels[i];
				const uint32 mip = uint32(i % nk_size(mips));
				const uint32 layer = uint32(i / nk_size(mips));
				if (!mDevice->WriteTextureRegion(rhi, n.data, 0, 0, 0, n.width, n.height, 1, mip, layer, n.rowPitch)) {
					logger.Error("[NkTextureLibrary] actif cuit : televersement du niveau {0} refuse\n", mip);
					mDevice->DestroyTexture(rhi);
					return NkTexHandle::Null();
				}
				bytes += n.size;
			}

			NkTextureCache::AddUploadMs(writeTimer.Elapsed().ToMilliseconds());

			NkLoadOptions o = opts;
			o.useClampEdge = (view.addressMode == NK_TexAddressMode_Clamp);
			NkSamplerHandle samp = PickSampler(o);
			NkTexHandle out = WrapRHI(rhi, samp, view.width, view.height, mips, d.debugName, false, true, fmt);
			if (out.IsValid()) {
				logger.Info("[NkTextureLibrary] actif cuit televerse SANS decodage : {0}x{1}, {2} niveaux, {3} o\n",
							view.width, view.height, mips, (unsigned long long)bytes);
			}
			return out;
		}

		NkTexHandle NkTextureLibrary::CreateRenderTarget(uint32 w, uint32 h, NkGPUFormat format, bool depth,
														 bool readable, const NkString &name) {
			NkTextureDesc d;
			d.type = NkTextureType::NK_TextureType_Tex_2D;
			d.format = format;
			d.width = w;
			d.height = h;
			d.depth = 1;
			d.arrayLayers = 1;
			d.mipLevels = 1;
			if (depth) {
				d.bindFlags = NkBindFlags::NK_BindFlags_Depth_Stencil;
				if (readable)
					d.bindFlags = d.bindFlags | NkBindFlags::NK_BindFlags_Shader_Resource;
			} else {
				d.bindFlags = NkBindFlags::NK_BindFlags_Render_Target;
				if (readable)
					d.bindFlags = d.bindFlags | NkBindFlags::NK_BindFlags_Shader_Resource;
			}
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.debugName = name.CStr();

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			NkSamplerHandle samp =
				mResources && mResources->IsReady() ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			NkTexHandle out = WrapRHI(rhi, samp, w, h, 1, name, false);
			if (auto *e = mTextures.Find(out.id))
				e->isRT = true;
			return out;
		}

		// =====================================================================
		// Update / Release
		// =====================================================================
		bool NkTextureLibrary::Update(NkTexHandle h, const void *data, uint32 rowPitch, uint32 mipLevel, uint32 layer) {
			auto *e = mTextures.Find(h.id);
			if (!e)
				return false;
			if (mipLevel == 0 && layer == 0) {
				return mDevice->WriteTexture(e->rhi, data, rowPitch);
			}
			return mDevice->WriteTextureRegion(e->rhi, data, 0, 0, 0, e->width >> mipLevel, e->height >> mipLevel, 1,
											   mipLevel, layer, rowPitch);
		}

		void NkTextureLibrary::Release(NkTexHandle &h) {
			auto *e = mTextures.Find(h.id);
			if (!e)
				return;
			if (--e->refCount == 0) {
				if (e->ownsTexture && e->rhi.IsValid())
					mDevice->DestroyTexture(e->rhi);
				if (e->ownsSampler && e->sampler.IsValid())
					mDevice->DestroySampler(e->sampler);
				if (!e->path.Empty())
					mPathCache.Erase(e->path);
				mTotalBytes -= e->bytes;
				mTextures.Erase(h.id);
			}
			h = NkTexHandle::Null();
		}

		void NkTextureLibrary::ReleaseAll() {
			for (auto &[id, e] : mTextures) {
				if (e.ownsTexture && e.rhi.IsValid())
					mDevice->DestroyTexture(e.rhi);
				if (e.ownsSampler && e.sampler.IsValid())
					mDevice->DestroySampler(e.sampler);
			}
			mTextures.Clear();
			mPathCache.Clear();
			mTotalBytes = 0;
		}

		// =====================================================================
		// Acces RHI
		// =====================================================================
		NkTextureHandle NkTextureLibrary::GetRHIHandle(NkTexHandle h) const {
			auto *e = mTextures.Find(h.id);
			return e ? e->rhi : NkTextureHandle{};
		}

		NkSamplerHandle NkTextureLibrary::GetRHISampler(NkTexHandle h) const {
			auto *e = mTextures.Find(h.id);
			return e ? e->sampler : NkSamplerHandle{};
		}

		bool NkTextureLibrary::HasMipmaps(NkTexHandle h) const {
			auto *e = mTextures.Find(h.id);
			return e ? (e->mipLevels > 1) : false;
		}

		// =====================================================================
		// BRDF LUT (Cook-Torrance split-sum, calcul Hammersley + GGX)
		// Cache : calcule au premier appel.
		// =====================================================================
		NkTexHandle NkTextureLibrary::GetBRDFLUT() {
			if (mBRDFLUT.IsValid())
				return mBRDFLUT;
			mBRDFLUT = CreateBRDFLUT();
			return mBRDFLUT;
		}

		NkTexHandle NkTextureLibrary::CreateBRDFLUT() {
			const uint32 SZ = 256;
			NkVector<uint16> lut;
			lut.Resize(SZ * SZ * 2);

			for (uint32 y = 0; y < SZ; y++) {
				float32 NdotV = (y + 0.5f) / SZ;
				for (uint32 x = 0; x < SZ; x++) {
					float32 rough = (x + 0.5f) / SZ;
					float32 A = 0.f, B = 0.f;
					const uint32 SAMPLES = 1024;
					for (uint32 i = 0; i < SAMPLES; i++) {
						// Hammersley sequence (Van der Corput radical inverse base 2)
						uint32 bits = i;
						bits = (bits << 16u) | (bits >> 16u);
						bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
						bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
						bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
						bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
						float32 xi = (float32)bits * 2.3283064365386963e-10f;
						float32 phi = 2.f * 3.14159265f * (float32)i / (float32)SAMPLES;
						// GGX importance sample
						float32 a = rough * rough;
						float32 cosT = sqrtf((1.f - xi) / (1.f + (a * a - 1.f) * xi));
						float32 sinT = sqrtf(1.f - cosT * cosT);
						float32 Hx = sinT * cosf(phi);
						float32 Hz = cosT;
						float32 VdH = NdotV * Hz + sqrtf(1.f - NdotV * NdotV) * Hx;
						float32 NdH = Hz;
						float32 NdL = 2.f * VdH * Hz - NdotV;
						if (NdL > 0.f) {
							float32 k = rough * rough / 2.f;
							float32 G = (NdotV / (NdotV * (1.f - k) + k)) * (NdL / (NdL * (1.f - k) + k));
							float32 GVis = G * VdH / (NdH * NdotV + 1e-7f);
							float32 Fc = powf(1.f - VdH, 5.f);
							A += (1.f - Fc) * GVis;
							B += Fc * GVis;
						}
					}
					A /= SAMPLES;
					B /= SAMPLES;
					lut[(y * SZ + x) * 2 + 0] = (uint16)(A * 65535.f);
					lut[(y * SZ + x) * 2 + 1] = (uint16)(B * 65535.f);
				}
			}

			NkTextureDesc d;
			d.type = NkTextureType::NK_TextureType_Tex_2D;
			d.format = NkGPUFormat::NK_GPUFormat_RG16_Float;
			d.width = SZ;
			d.height = SZ;
			d.depth = 1;
			d.arrayLayers = 1;
			d.mipLevels = 1;
			d.bindFlags = NkBindFlags::NK_BindFlags_Shader_Resource;
			d.usage = NkResourceUsage::NK_ResourceUsage_Default;
			d.initialData = lut.Data();
			d.rowPitch = SZ * 4; // 2x uint16 par texel = 4 bytes
			d.debugName = "BRDFLUT";

			NkTextureHandle rhi = mDevice->CreateTexture(d);
			if (!rhi.IsValid())
				return NkTexHandle::Null();

			NkSamplerHandle samp =
				mResources && mResources->IsReady() ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			return WrapRHI(rhi, samp, SZ, SZ, 1, "BRDFLUT", false);
		}

	} // namespace renderer
} // namespace nkentseu
