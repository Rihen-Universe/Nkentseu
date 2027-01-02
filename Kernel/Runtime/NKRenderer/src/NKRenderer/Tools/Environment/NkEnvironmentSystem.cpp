/**
 * @file NkEnvironmentSystem.cpp
 * @brief NKRenderer v5.0
 * @details D.2d : IBL prefiltering CPU au startup avec cache disque.
 *            - BRDF LUT 256x256 RG8     : split-sum integration (Karis 2013) via Hammersley
 *            - Irradiance cubemap 32x32 : convolution cos-weighted hemisphere (Lambert)
 *            - Prefilter cubemap 128x128 (5 mips) : importance sampling GGX par roughness
 *
 *          Cache disque (nk_ibl_cache.bin par defaut) : premiere execution ~0.5-2s, suivantes <50ms.
 *          Invalidation automatique si les parametres sky ou les tailles changent (hash FNV-32).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Core/NkRendererResourcePath.h"
#include "NkEnvironmentSystem.h"
#include "NKRenderer/Tools/Environment/NkCloudField.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKThreading/NkThreadPool.h"
#include "NKLogger/NkLog.h"
#include "NKFileSystem/NkPath.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"		   // Phase N v0 : lire le .hdr pour LoadFromHDR
#include "NKImage/Core/NkImage.h"		   // Phase N v0 : type NkImage
#include "NKImage/Codecs/HDR/NkHDRCodec.h" // Phase N v0 : decoder Radiance .hdr
#include "NkIBLCompute.h"				   // Phase N v1 : convolutions GPU (compute)
#include "NKTime/NkChrono.h"			   // timings GPU vs CPU
#include "NKCore/Text/NkOutput.h"		   // (18/11/2026) le chrono du ciel procedural, sur la sortie
#include "NKThreading/NkThread.h"		   // (18/11/2026) le ciel hors du fil de l'image
#include "NKCore/NkAtomic.h"
#include "NKMemory/NkUtils.h"
#include "NKPlatform/NkEnv.h" // (08/12/2026) NK_EAU23_INSTRUMENT, la variable de banc de l'instrument
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace nkentseu {
	namespace renderer {

		// ── Cache disque IBL ─────────────────────────────────────────────────────
		// Format : magic(4) + version(4) + hash(4) + irrSize(4) + prefSize(4)
		//        + prefMips(4) + lutSize(4)
		//        + LUT data (lutSize*lutSize*2)
		//        + Irr data (6 * irrSize*irrSize*4)
		//        + Pref data (sum_mip 6*(prefSize>>mip)^2*4)
		static constexpr uint32 kIBLMagic = 0x4E4B4942u; // 'NKIB'
		static constexpr uint32 kIBLVersion = 2u;
		// (08/12/2026) irradiance et prefiltre en demi-flottants (NK_IBL_DEMI_FLOTTANT=1, 8 octets par
		// texel) : un en-tete distinct ET une cle distincte (IBLHalfKey). Les fichiers RGBA8 d'avant gardent leur nom
		// et leur en-tete : ils restent valables, au bit. Un fichier demi n'est jamais lu comme des octets, ni
		// l'inverse. (14/12/2026, rendu-tr-socle, A1) la table (A, B) d'un fichier demi passe en RG16F (4 octets par
		// texel au lieu de 2) : la version change, un fichier demi d'avant (table RG8) est refuse puis refait. Avant :
		// 0x80000002u.
		static constexpr uint32 kIBLHalfVersion = 0x80000003u;

		// les octets d'un texel de la table (A, B) : RG16F avec les cubes en demi (8 octets par texel), RG8 sinon
		static uint32 IBLLutBytes(uint32 texelBytes) {
			return texelBytes == 8u ? 4u : 2u;
		}

		static uint32 IBLHalfKey(uint32 h, bool half) {
			return half ? (h ^ 0x44454D49u) * 0x01000193u : h; // 'DEMI'
		}

		static uint32 IBLVersionFor(uint32 texelBytes) {
			return texelBytes == 8u ? kIBLHalfVersion : kIBLVersion;
		}

		static uint32 IBLHash(const NkVec3f &sky, const NkVec3f &hor, const NkVec3f &gnd, uint32 irrSz, uint32 prefSz,
							  uint32 prefM, uint32 lutSz) {
			uint32 h = 0x811c9dc5u;
			auto mix = [&](uint32 v) {
				// Mélange la valeur dans l'empreinte.
				h = (h ^ v) * 0x01000193u;
			};
			uint32 b;
			auto mf = [&](float v) {
				memcpy(&b, &v, 4);
				mix(b);
			};
			mf(sky.x);
			mf(sky.y);
			mf(sky.z);
			mf(hor.x);
			mf(hor.y);
			mf(hor.z);
			mf(gnd.x);
			mf(gnd.y);
			mf(gnd.z);
			mix(irrSz);
			mix(prefSz);
			mix(prefM);
			mix(lutSz);
			mix(kIBLVersion);
			return h;
		}

		// Hash du ciel COMPLET. Tout parametre qui change l'image DOIT entrer
		// ici : le cache disque est indexe par ce nombre, et un parametre oublie
		// ferait resservir un ciel perime en silence : le pire des defauts,
		// puisque le reglage semble simplement « sans effet ».
		static uint32 IBLHashSky(const NkSkyParams &P, uint32 irrSz, uint32 prefSz, uint32 prefM, uint32 lutSz) {
			uint32 h = IBLHash(P.skyTop, P.horizon, P.ground, irrSz, prefSz, prefM, lutSz);
			auto mix = [&](uint32 v) {
				// Mélange la valeur dans l'empreinte.
				h = (h ^ v) * 0x01000193u;
			};
			uint32 b;
			auto mf = [&](float v) {
				memcpy(&b, &v, 4);
				mix(b);
			};
			mix((uint32)P.model);
			mf(P.sunDirection.x);
			mf(P.sunDirection.y);
			mf(P.sunDirection.z);
			mf(P.turbidity);
			mix(P.sunDisc ? 1u : 0u);
			mf(P.sunIntensity);
			mf(P.sunColor.x);
			mf(P.sunColor.y);
			mf(P.sunColor.z);
			mix(P.clouds ? 1u : 0u);
			mf(P.cloudCoverage);
			mf(P.cloudDensity);
			mf(P.cloudScale);
			mf(P.cloudColor.x);
			mf(P.cloudColor.y);
			mf(P.cloudColor.z);
			// La temperature de l'etoile change TOUT le ciel alien : l'oublier
			// servirait l'eclairage d'une autre etoile depuis le cache.
			mf(P.alienTempK);
			// (03/12/2026) l'echelle de stockage change les octets des cubes : dans la cle, SEULEMENT
			// hors de 1 (les caches d'avant restent valables, au bit)
			if (P.storageScale != 1.f)
				mf(P.storageScale);
			// (06/12/2026) le sol eclaire change le bas des cubes : dans la cle, SEULEMENT s'il est
			// demande (les caches d'avant restent valables, au bit)
			if (P.solEclaire) {
				mf(1.f);
				mf(P.solEclairementSoleil);
			}
			return h;
		}

		static NkPath IBLCachePath(const char *dir, uint32 hash) {
			char buf[64];
			nkentseu::NkSnprintf(buf, sizeof(buf), "nk_ibl_%08x.bin", hash);
			NkPath cacheDir;
			if (dir && dir[0]) {
				cacheDir = NkPath(dir) / "ibl";
			} else {
				// (24/12/2026) NkRendererCacheDir (sous Android : HOME/cache). AVANT :
				// NkPath::GetExecutableDirectory() / "cache" / "ibl" (sous Android, non inscriptible).
				cacheDir = NkPath(NkRendererCacheDir()) / "ibl";
			}
			NkDirectory::CreateRecursive(cacheDir);
			return cacheDir / buf;
		}

		// Charge le cache et uploade directement sur le device.
		// Retourne true si le cache est valide et a ete uploade.
		static bool TryLoadIBLCache(const NkPath &path, uint32 hash, NkIDevice *device, NkTextureHandle brdfLUT,
									NkTextureHandle irr, NkTextureHandle pref, uint32 irrSz, uint32 prefSz,
									uint32 prefM, uint32 lutSz, uint32 texelBytes) {
			FILE *f = fopen(path.CStr(), "rb");
			if (!f) {
				logger.Info("[IBL] Cache miss (fichier absent) : {0}\n", path.CStr());
				return false;
			}

			uint32 hdr[7];
			if (fread(hdr, 4, 7, f) != 7) {
				fclose(f);
				return false;
			}
			// la version dit le format : 4 octets par texel (kIBLVersion) ou 8 (kIBLHalfVersion)
			if (hdr[0] != kIBLMagic || hdr[1] != IBLVersionFor(texelBytes) || hdr[2] != hash || hdr[3] != irrSz ||
				hdr[4] != prefSz || hdr[5] != prefM || hdr[6] != lutSz) {
				logger.Info("[IBL] Cache invalide (hash ou tailles differentes) : {0}\n", path.CStr());
				logger.Info("[IBL]   magic={0:#x} ver={1} hash={2:#x} irr={3} pref={4} mips={5} lut={6}\n", hdr[0],
							hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], hdr[6]);
				fclose(f);
				return false;
			}

			// LUT
			{
				std::vector<uint8_t> buf(lutSz * lutSz * IBLLutBytes(texelBytes)); // (rendu-tr-socle, A1) etait * 2
				if (fread(buf.data(), 1, buf.size(), f) != buf.size()) {
					fclose(f);
					return false;
				}
				device->WriteTexture(brdfLUT, buf.data());
			}
			// Irradiance (6 faces)
			for (uint32 face = 0; face < 6; face++) {
				std::vector<uint8_t> buf(irrSz * irrSz * texelBytes); // etait * 4
				if (fread(buf.data(), 1, buf.size(), f) != buf.size()) {
					fclose(f);
					return false;
				}
				device->WriteTextureRegion(irr, buf.data(), 0, 0, 0, irrSz, irrSz, 1, 0, face);
			}
			// Prefilter (mips x 6 faces)
			for (uint32 mip = 0; mip < prefM; mip++) {
				uint32 mipSz = prefSz >> mip;
				if (mipSz < 1)
					mipSz = 1;
				for (uint32 face = 0; face < 6; face++) {
					std::vector<uint8_t> buf(mipSz * mipSz * texelBytes); // etait * 4
					if (fread(buf.data(), 1, buf.size(), f) != buf.size()) {
						fclose(f);
						return false;
					}
					device->WriteTextureRegion(pref, buf.data(), 0, 0, 0, mipSz, mipSz, 1, mip, face);
				}
			}
			fclose(f);
			logger.Info("[IBL] Cache charge (hit) : {0}\n", path.CStr());
			return true;
		}

		static void SaveIBLCache(const NkPath &path, uint32 hash, uint32 irrSz, uint32 prefSz, uint32 prefM,
								 uint32 lutSz, const uint8_t *lutData, const std::vector<std::vector<uint8_t>> &irrData,
								 const std::vector<std::vector<std::vector<uint8_t>>> &prefData, uint32 texelBytes) {
			// les tampons portent deja leur taille (4 ou 8 octets par texel) : seul l'en-tete change
			FILE *f = fopen(path.CStr(), "wb");
			if (!f) {
				// ⚠ `Errorf` = famille printf : `%s`, pas `{0}` (le chemin était perdu).
				logger.Errorf("[IBL] Impossible d'ecrire le cache : %s (verifier les droits d'ecriture)\n",
							  path.CStr());
				return;
			}
			uint32 hdr[7] = {kIBLMagic, IBLVersionFor(texelBytes), hash, irrSz, prefSz, prefM, lutSz};
			fwrite(hdr, 4, 7, f);
			fwrite(lutData, 1, lutSz * lutSz * IBLLutBytes(texelBytes), f); // (rendu-tr-socle, A1) etait * 2
			for (uint32 face = 0; face < 6; face++)
				fwrite(irrData[face].data(), 1, irrData[face].size(), f);
			for (uint32 mip = 0; mip < prefM; mip++)
				for (uint32 face = 0; face < 6; face++)
					fwrite(prefData[mip][face].data(), 1, prefData[mip][face].size(), f);
			fclose(f);
			logger.Info("[IBL] Cache sauvegarde : {0}\n", path.CStr());
		}

		// ── Helpers cubemap directions (convention OpenGL / Vulkan-equivalente) ──
		// Reconstruit la direction 3D normalisee depuis (face, u, v ∈ [-1,1]).
		static inline void CubemapFaceUVToDir(uint32 face, float u, float v, float &dx, float &dy, float &dz) {
			switch (face) {
				case 0:
					dx = 1.f;
					dy = -v;
					dz = -u;
					break; // +X
				case 1:
					dx = -1.f;
					dy = -v;
					dz = u;
					break; // -X
				case 2:
					dx = u;
					dy = 1.f;
					dz = v;
					break; // +Y (sky)
				case 3:
					dx = u;
					dy = -1.f;
					dz = -v;
					break; // -Y (ground)
				case 4:
					dx = u;
					dy = -v;
					dz = 1.f;
					break; // +Z
				case 5:
					dx = -u;
					dy = -v;
					dz = -1.f;
					break; // -Z
				default:
					dx = 0.f;
					dy = 1.f;
					dz = 0.f;
					break;
			}
			float l = math::NkSqrt(dx * dx + dy * dy + dz * dz);
			if (l > 1e-6f) {
				dx /= l;
				dy /= l;
				dz /= l;
			}
		}

		// ── Sample HDR equirect (Phase N v0) ────────────────────────────────────
		// Mappe une direction monde (dx,dy,dz) -> UV equirect [0,1] -> pixel
		// RGB96F dans l'image HDR. Nearest neighbor (bilinear future v1).
		// Convention : Y = up, X = "vers l'observateur" a phi=0, atan2 sur (dz, dx).
		static inline NkVec3f SampleEquirect(float dx, float dy, float dz, const NkImage &hdr) {
			// Spherical coords : phi = atan2(dz, dx) in [-π, π], theta = asin(dy)
			const float invPI = 0.31830988618379f;
			const float inv2PI = 0.15915494309189f;
			float phi = std::atan2(dz, dx);
			float theta = math::NkAsin(NkClamp(dy, -1.f, 1.f));
			float u = phi * inv2PI + 0.5f;
			float v = 0.5f - theta * invPI;

			const int32 w = hdr.Width();
			const int32 h = hdr.Height();
			if (w <= 0 || h <= 0 || !hdr.Pixels())
				return {0.f, 0.f, 0.f};

			// Nearest neighbor : px=floor(u*w), py=floor(v*h), clamp.
			int32 px = (int32)(u * (float)w);
			int32 py = (int32)(v * (float)h);
			if (px < 0)
				px = 0;
			else if (px >= w)
				px = w - 1;
			if (py < 0)
				py = 0;
			else if (py >= h)
				py = h - 1;

			const NkImagePixelFormat fmt = hdr.Format();
			const uint8 *row = hdr.RowPtr(py);
			if (fmt == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F) {
				const float *p = (const float *)row + (size_t)px * 3;
				return {p[0], p[1], p[2]};
			} else if (fmt == NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F) {
				const float *p = (const float *)row + (size_t)px * 4;
				return {p[0], p[1], p[2]};
			}
			return {0.f, 0.f, 0.f};
		}

		// ── Sky gradient procedural (notre "environment input") ─────────────────
		// Gradient ciel haut -> horizon -> sol selon dir.y.
		static inline NkVec3f SampleSkyGradient(float dx, float dy, float /*dz*/, const NkVec3f &skyTop,
												const NkVec3f &horizon, const NkVec3f &ground) {
			(void)dx;
			float t = dy; // [-1, 1]
			NkVec3f c;
			if (t >= 0.f) {
				c.x = horizon.x * (1.f - t) + skyTop.x * t;
				c.y = horizon.y * (1.f - t) + skyTop.y * t;
				c.z = horizon.z * (1.f - t) + skyTop.z * t;
			} else {
				float k = -t;
				c.x = horizon.x * (1.f - k) + ground.x * k;
				c.y = horizon.y * (1.f - k) + ground.y * k;
				c.z = horizon.z * (1.f - k) + ground.z * k;
			}
			return c;
		}

		static inline float NkSkyClamp(float v, float a, float b) {
			return v < a ? a : (v > b ? b : v);
		}

		// ── CIEL PHYSIQUE : Preetham, Shirley & Smits (1999) ────────────────────
		// « A Practical Analytic Model for Daylight ». Modele ANALYTIQUE de
		// diffusion atmospherique : pas de simulation, une formule fermee. Il
		// donne le bleu profond au zenith, le blanchiment vers l'horizon et les
		// teintes chaudes au couchant SANS qu'on ait a les regler : elles sortent
		// de la position du soleil et de la turbidite de l'air.
		//
		// Fonction de Perez : F(theta, gamma) = (1 + A e^(B/cos theta))
		//                                     * (1 + C e^(D gamma) + E cos^2 gamma)
		//   theta = angle zenithal du rayon, gamma = angle rayon-soleil.
		// Les cinq coefficients sont affines en turbidite, un jeu par canal
		// (Y luminance, x et y chromaticite CIE).
		static inline float NkPerez(float cosTheta, float gamma, float cosGamma, const float c[5]) {
			const float ct = cosTheta < 0.01f ? 0.01f : cosTheta; // pole du modele a theta=90
			const float a = 1.f + c[0] * math::NkExp(c[1] / ct);
			const float b = 1.f + c[2] * math::NkExp(c[3] * gamma) + c[4] * cosGamma * cosGamma;
			return a * b;
		}

		// CIE xyY -> RGB lineaire (primaires sRGB, blanc D65).
		static inline NkVec3f NkxyYToRGB(float x, float y, float Y) {
			if (y < 1e-4f)
				return {0.f, 0.f, 0.f};
			const float X = x * (Y / y);
			const float Z = (1.f - x - y) * (Y / y);
			const float r = 3.2406f * X - 1.5372f * Y - 0.4986f * Z;
			const float g = -0.9689f * X + 1.8758f * Y + 0.0415f * Z;
			const float b = 0.0557f * X - 0.2040f * Y + 1.0570f * Z;
			return {r < 0.f ? 0.f : r, g < 0.f ? 0.f : g, b < 0.f ? 0.f : b};
		}

		static NkVec3f SampleSkyPhysical(float dx, float dy, float dz, const NkSkyParams &P) {
			// Direction VERS le soleil = oppose de sa direction de propagation
			// (meme convention que NkLightDesc::direction, cf. l'en-tete).
			float sx = -P.sunDirection.x, sy = -P.sunDirection.y, sz = -P.sunDirection.z;
			const float sl = math::NkSqrt(sx * sx + sy * sy + sz * sz);
			if (sl > 1e-6f) {
				sx /= sl;
				sy /= sl;
				sz /= sl;
			} else {
				sx = 0.f;
				sy = 1.f;
				sz = 0.f;
			}

			const float T = NkSkyClamp(P.turbidity, 1.f, 10.f);
			const float cosTheta = dy;
			const float cosThetaS = NkSkyClamp(sy, -1.f, 1.f);
			const float thetaS = math::NkAcos(cosThetaS);
			const float cosGamma = NkSkyClamp(dx * sx + dy * sy + dz * sz, -1.f, 1.f);
			const float gamma = math::NkAcos(cosGamma);

			const float cY[5] = {0.1787f * T - 1.4630f, -0.3554f * T + 0.4275f, -0.0227f * T + 5.3251f,
								 0.1206f * T - 2.5771f, -0.0670f * T + 0.3703f};
			const float cx[5] = {-0.0193f * T - 0.2592f, -0.0665f * T + 0.0008f, -0.0004f * T + 0.2125f,
								 -0.0641f * T - 0.8989f, -0.0033f * T + 0.0452f};
			const float cy[5] = {-0.0167f * T - 0.2608f, -0.0950f * T + 0.0092f, -0.0079f * T + 0.2102f,
								 -0.0441f * T - 1.6537f, -0.0109f * T + 0.0529f};

			const float t2 = thetaS * thetaS, t3 = t2 * thetaS;
			const float chi = (4.f / 9.f - T / 120.f) * (3.14159265f - 2.f * thetaS);
			float Yz = (4.0453f * T - 4.9710f) * math::NkTan(chi) - 0.2155f * T + 2.4192f;
			if (Yz < 0.f)
				Yz = 0.f;
			const float xz = T * T * (0.00166f * t3 - 0.00375f * t2 + 0.00209f * thetaS) +
							 T * (-0.02903f * t3 + 0.06377f * t2 - 0.03202f * thetaS + 0.00394f) +
							 (0.11693f * t3 - 0.21196f * t2 + 0.06052f * thetaS + 0.25886f);
			const float yz = T * T * (0.00275f * t3 - 0.00610f * t2 + 0.00317f * thetaS) +
							 T * (-0.04214f * t3 + 0.08970f * t2 - 0.04153f * thetaS + 0.00516f) +
							 (0.15346f * t3 - 0.26756f * t2 + 0.06670f * thetaS + 0.26688f);

			// Normalisation par la valeur au zenith (theta = 0, gamma = thetaS).
			const float dY = NkPerez(1.f, thetaS, cosThetaS, cY);
			const float dXx = NkPerez(1.f, thetaS, cosThetaS, cx);
			const float dYy = NkPerez(1.f, thetaS, cosThetaS, cy);
			const float ct = cosTheta < 0.f ? 0.f : cosTheta;
			const float Yv = Yz * NkPerez(ct, gamma, cosGamma, cY) / (dY < 1e-4f ? 1e-4f : dY);
			const float xv = xz * NkPerez(ct, gamma, cosGamma, cx) / (dXx < 1e-4f ? 1e-4f : dXx);
			const float yv = yz * NkPerez(ct, gamma, cosGamma, cy) / (dYy < 1e-4f ? 1e-4f : dYy);

			// Yz est en kcd/m2 : sans remise a l'echelle le ciel sature tout. Le
			// facteur ci-dessous amene un ciel clair de turbidite 2,5 autour de
			// 1,0 au zenith, ce qui se marie avec le reste du rendu.
			const float kScale = 0.06f;
			NkVec3f c = NkxyYToRGB(xv, yv, Yv * kScale * P.sunIntensity);

			// DISQUE SOLAIRE. Sans lui le ciel physique n'a aucune source
			// visible, ce qui saute aux yeux des qu'on regarde vers le soleil.
			// Rayon apparent reel ~0,27 deg ; on l'elargit un peu et on adoucit
			// le bord, sinon a la resolution de la cubemap il crenele.
			if (P.sunDisc && cosTheta > -0.05f && gamma < 0.030f) {
				float k = 1.f - NkSkyClamp((gamma - 0.009f) / (0.030f - 0.009f), 0.f, 1.f);
				k = k * k;
				const float s = 12.f * P.sunIntensity * k;
				c.x += s;
				// La TEINTE choisie s'applique ICI, sur le disque. La legere derive
				// vers le chaud (0,97 / 0,90) reste : c'est la couleur propre d'un
				// soleil vu a travers l'atmosphere ; la teinte vient par-dessus.
				c.x += s * P.sunColor.x;
				c.y += s * 0.97f * P.sunColor.y;
				c.z += s * 0.90f * P.sunColor.z;
			}

			// SOUS L'HORIZON le modele n'est pas defini (le terme e^(B/cos theta)
			// diverge). On y pose la couleur de sol, avec un fondu court pour
			// eviter une couture nette a l'horizon exact.
			if (dy < 0.f) {
				const float k = NkSkyClamp(-dy / 0.10f, 0.f, 1.f);
				c.x = c.x * (1.f - k) + P.ground.x * k;
				c.y = c.y * (1.f - k) + P.ground.y * k;
				c.z = c.z * (1.f - k) + P.ground.z * k;
			}
			return c;
		}

		// ── NUAGES PROCEDURAUX ──────────────────────────────────────────────────
		// Bruit de valeur + fBm. Le hachage est ENTIER et deterministe : le meme
		// ciel doit se regenerer a l'identique d'une session a l'autre, sans quoi
		// le cache disque servirait une image differente de celle qu'on vient de
		// calculer.
		static inline float NkSkyHash3(int32 x, int32 y, int32 z) {
			uint32 n = (uint32)(x * 374761393) + (uint32)(y * 668265263) + (uint32)(z * 1274126177);
			n = (n ^ (n >> 13)) * 1274126177u;
			n = n ^ (n >> 16);
			return (float)(n & 0x00FFFFFFu) / (float)0x00FFFFFF;
		}

		static inline float NkSkyValueNoise(float x, float y, float z) {
			const float fx = std::floor(x), fy = std::floor(y), fz = std::floor(z);
			const int32 ix = (int32)fx, iy = (int32)fy, iz = (int32)fz;
			float tx = x - fx, ty = y - fy, tz = z - fz;
			// Lissage de Hermite : sans lui les cellules du bruit se voient.
			tx = tx * tx * (3.f - 2.f * tx);
			ty = ty * ty * (3.f - 2.f * ty);
			tz = tz * tz * (3.f - 2.f * tz);
			auto L = [](float a, float b, float t) {
				// Interpolation linéaire.
				return a + (b - a) * t;
			};
			const float c000 = NkSkyHash3(ix, iy, iz), c100 = NkSkyHash3(ix + 1, iy, iz);
			const float c010 = NkSkyHash3(ix, iy + 1, iz), c110 = NkSkyHash3(ix + 1, iy + 1, iz);
			const float c001 = NkSkyHash3(ix, iy, iz + 1), c101 = NkSkyHash3(ix + 1, iy, iz + 1);
			const float c011 = NkSkyHash3(ix, iy + 1, iz + 1), c111 = NkSkyHash3(ix + 1, iy + 1, iz + 1);
			return L(L(L(c000, c100, tx), L(c010, c110, tx), ty), L(L(c001, c101, tx), L(c011, c111, tx), ty), tz);
		}

		static inline float NkSkyFbm(float x, float y, float z, int32 octaves) {
			float sum = 0.f, amp = 0.5f, norm = 0.f;
			for (int32 i = 0; i < octaves; i++) {
				sum += amp * NkSkyValueNoise(x, y, z);
				norm += amp;
				x *= 2.02f;
				y *= 2.02f;
				z *= 2.02f;
				amp *= 0.5f;
			}
			return norm > 0.f ? sum / norm : 0.f;
		}

		static inline NkVec3f ApplyClouds(NkVec3f sky, float dx, float dy, float dz, const NkSkyParams &P) {
			if (!P.clouds || dy <= 0.001f)
				return sky; // pas de nuage sous l'horizon
			// PROJECTION SUR UN PLAN a altitude constante : diviser par dy fait
			// que les nuages s'ecrasent et s'etirent en approchant de l'horizon,
			// comme dans la realite. Sans cette division ils garderaient la meme
			// taille apparente partout, et le ciel ressemblerait a une boule
			// texturee plutot qu'a une voute.
			const float s = P.cloudScale <= 0.f ? 1.f : P.cloudScale;
			const float inv = 1.f / (dy < 0.05f ? 0.05f : dy);
			const float px = dx * inv * s;
			const float pz = dz * inv * s;
			const float n = NkSkyFbm(px, pz, 0.5f, 5);

			// La COUVERTURE est un SEUIL sur le bruit, pas une opacite : a 0 il
			// ne reste rien, a 1 le ciel est plein. C'est ce qui donne des nuages
			// qui naissent et grossissent, au lieu d'un voile uniforme qui se
			// contenterait de foncer.
			const float cov = NkSkyClamp(P.cloudCoverage, 0.f, 1.f);
			if (cov <= 0.f)
				return sky;
			float d = (n - (1.f - cov)) / (cov < 1e-3f ? 1e-3f : cov);
			d = NkSkyClamp(d, 0.f, 1.f);
			d *= (P.cloudDensity < 0.f ? 0.f : P.cloudDensity);
			d *= NkSkyClamp(dy / 0.12f, 0.f, 1.f); // la projection degenere a l'horizon
			d = NkSkyClamp(d, 0.f, 1.f);

			// Les nuages sont ECLAIRES par le ciel qu'ils masquent : on melange
			// vers leur couleur propre ponderee par la luminosite locale du ciel.
			// Un blanc pur sur un ciel sombre trahirait le collage.
			const float lit = NkSkyClamp((sky.x + sky.y + sky.z) * 0.5f, 0.25f, 1.5f);
			const NkVec3f cc{P.cloudColor.x * lit, P.cloudColor.y * lit, P.cloudColor.z * lit};
			return {sky.x + (cc.x - sky.x) * d, sky.y + (cc.y - sky.y) * d, sky.z + (cc.z - sky.z) * d};
		}

		// ── HOSEK-WILKIE : cuisson des tables officielles ───────────────────────
		// Les tables (BSD 3-clauses, Lukas Hosek & Alexander Wilkie 2012-2013)
		// sont incluses TELLES QUELLES : copie verifiee par empreinte SHA-256
		// depuis la distribution officielle 1.4a. Le namespace evite de deverser
		// six tableaux globaux dans l'unite de compilation.
		// La cuisson est ADAPTEE de ArHosekSkyModel.c (meme licence) : Bezier
		// quintique sur l'elevation^(1/3), melange lineaire sur la partie
		// fractionnaire de la turbidite et sur l'albedo.
		// Le .inl est le ArHosekSkyModel.c OFFICIEL, verbatim (SHA-256 verifiee) :
		// il inclut lui-meme les QUATRE jeux de donnees (spectral, CIEXYZ, RGB)
		// et porte, en plus de la cuisson RGB, les fonctions « Alien World »
		// soleils d'autres temperatures. Un seul point d'entree pour tout Hosek.
		namespace hosekfull {
#include "ArHosekSkyModel.inl"
		}
		namespace hosekdata = hosekfull;

		namespace {
			// Un point de controle de Bezier quintique : m[i], m[i+stride], ...
			double NkHosekBezier(const double *m, int32 i, int32 stride, double t) {
				const double u = 1.0 - t;
				return u * u * u * u * u * m[i] + 5.0 * u * u * u * u * t * m[i + stride] +
					   10.0 * u * u * u * t * t * m[i + 2 * stride] + 10.0 * u * u * t * t * t * m[i + 3 * stride] +
					   5.0 * u * t * t * t * t * m[i + 4 * stride] + t * t * t * t * t * m[i + 5 * stride];
			}
		} // namespace

		void NkHosekCookRGB(float32 turbidity, const NkVec3f &albedo, float32 sunElevRad, NkHosekSkyCoeffs &out) {
			double T = turbidity < 1.f ? 1.0 : (turbidity > 10.f ? 10.0 : (double)turbidity);
			int32 it = (int32)T;
			double rem = T - (double)it;
			double elev = sunElevRad < 0.f ? 0.0 : (double)sunElevRad;
			// La table est parametree en elevation^(1/3) : c'est le choix des
			// auteurs, pas le notre : il densifie les echantillons pres de
			// l'horizon, la ou le ciel change le plus vite.
			double se = math::NkPow(elev / (3.14159265358979 / 2.0), 1.0 / 3.0);
			if (se > 1.0)
				se = 1.0;
			const double alb[3] = {(double)albedo.x, (double)albedo.y, (double)albedo.z};

			for (int32 ch = 0; ch < 3; ch++) {
				const double *ds = hosekdata::datasetsRGB[ch];
				const double *rd = hosekdata::datasetsRGBRad[ch];
				const double a = alb[ch] < 0.0 ? 0.0 : (alb[ch] > 1.0 ? 1.0 : alb[ch]);
				for (int32 i = 0; i < 9; i++) {
					// Quatre blocs : (albedo 0 / 1) x (turbidite basse / haute).
					double v = (1.0 - a) * (1.0 - rem) * NkHosekBezier(ds + 9 * 6 * (it - 1), i, 9, se) +
							   a * (1.0 - rem) * NkHosekBezier(ds + 9 * 6 * 10 + 9 * 6 * (it - 1), i, 9, se);
					if (it < 10) {
						v += (1.0 - a) * rem * NkHosekBezier(ds + 9 * 6 * it, i, 9, se) +
							 a * rem * NkHosekBezier(ds + 9 * 6 * 10 + 9 * 6 * it, i, 9, se);
					}
					((float32 *)&out.coef[i].x)[ch] = (float32)v;
				}
				double r = (1.0 - a) * (1.0 - rem) * NkHosekBezier(rd + 6 * (it - 1), 0, 1, se) +
						   a * (1.0 - rem) * NkHosekBezier(rd + 6 * 10 + 6 * (it - 1), 0, 1, se);
				if (it < 10) {
					r += (1.0 - a) * rem * NkHosekBezier(rd + 6 * it, 0, 1, se) +
						 a * rem * NkHosekBezier(rd + 6 * 10 + 6 * it, 0, 1, se);
				}
				((float32 *)&out.radiance.x)[ch] = (float32)r;
			}
		}

		NkVec3f NkHosekEvalRGB(const NkHosekSkyCoeffs &c, float32 cosTheta, float32 gamma) {
			// Formule etendue de Perez (9 coefficients), identique au shader
			// les deux DOIVENT rester d'accord, c'est la condition pour que la
			// normalisation calculee ici vaille pour l'image rendue la-bas.
			const float32 ct = cosTheta < 0.f ? 0.f : cosTheta;
			const float32 cg = math::NkCos(gamma);
			NkVec3f res;
			for (int32 ch = 0; ch < 3; ch++) {
				const float32 A = ((const float32 *)&c.coef[0].x)[ch];
				const float32 B = ((const float32 *)&c.coef[1].x)[ch];
				const float32 C = ((const float32 *)&c.coef[2].x)[ch];
				const float32 D = ((const float32 *)&c.coef[3].x)[ch];
				const float32 E = ((const float32 *)&c.coef[4].x)[ch];
				const float32 F = ((const float32 *)&c.coef[5].x)[ch];
				const float32 G = ((const float32 *)&c.coef[6].x)[ch];
				const float32 H = ((const float32 *)&c.coef[7].x)[ch];
				const float32 I = ((const float32 *)&c.coef[8].x)[ch];
				const float32 expM = math::NkExp(E * gamma);
				const float32 rayM = cg * cg;
				const float32 mieM = (1.f + rayM) / math::NkPow(1.f + I * I - 2.f * I * cg, 1.5f);
				const float32 zen = math::NkSqrt(ct);
				const float32 v =
					(1.f + A * math::NkExp(B / (ct + 0.01f))) * (C + D * expM + F * rayM + G * mieM + H * zen);
				((float32 *)&res.x)[ch] = v * ((const float32 *)&c.radiance.x)[ch];
			}
			return res;
		}

		// (10/11/2026) le ciel Hosek-Wilkie tel que le montre le nuanceur (voir l'en-tete). La cuisson
		// reprend NkRender3D (bloc « HOSEK-WILKIE : cuisson par image ») : les deux doivent rester
		// d'accord.
		void NkHosekSkyPrepare(const NkSkyParams &P, NkHosekSky &c) {
			NkVec3f s = {-P.sunDirection.x, -P.sunDirection.y, -P.sunDirection.z};
			const float32 sl = math::NkSqrt(s.x * s.x + s.y * s.y + s.z * s.z);
			if (sl > 1e-6f)
				s = {s.x / sl, s.y / sl, s.z / sl};
			else
				s = {0.f, 1.f, 0.f};
			c.towardSun = s;
			c.sol = P.ground;
			const float32 elev = math::NkAsin(s.y < -1.f ? -1.f : (s.y > 1.f ? 1.f : s.y));
			NkHosekCookRGB(P.turbidity, P.ground, elev < 0.0087f ? 0.0087f : elev, c.cur);
			const float32 kRefElev = 0.82f;
			NkHosekSkyCoeffs ref;
			NkHosekCookRGB(P.turbidity, P.ground, kRefElev, ref);
			const NkVec3f zr = NkHosekEvalRGB(ref, 1.f, 1.5707963f - kRefElev);
			const float32 refLuminance = 0.2126f * zr.x + 0.7152f * zr.y + 0.0722f * zr.z;
			c.scale = P.sunIntensity / (refLuminance > 1e-6f ? refLuminance : 1e-6f);
			c.fade = elev > 0.f ? 1.f : (elev < -0.14f ? 0.f : 1.f + elev / 0.14f);
			// (06/12/2026) NkSkyParams::solEclaire : le sol sous l'horizon est un sol lambertien
			// eclaire. E ciel horizontal = somme de L(dir) x cos(theta) x dOmega sur la demi-sphere du haut (8 x 16
			// directions, au milieu de chaque case ; L au-dessus de l'horizon ne lit pas c.sol), plus le soleil.
			if (P.solEclaire) {
				const int32 kTh = 8, kPh = 16;
				const float32 dTh = 1.5707963f / (float32)kTh, dPh = 6.2831853f / (float32)kPh;
				float32 e[3] = {0.f, 0.f, 0.f};
				for (int32 j = 0; j < kTh; ++j) {
					const float32 th = dTh * ((float32)j + 0.5f);
					const float32 st = math::NkSin(th), ct = math::NkCos(th);
					const float32 w = ct * st * dTh * dPh;
					for (int32 i = 0; i < kPh; ++i) {
						const float32 ph = dPh * ((float32)i + 0.5f);
						const NkVec3f l = NkHosekCielEval(c, st * math::NkCos(ph), ct, st * math::NkSin(ph));
						e[0] += l.x * w;
						e[1] += l.y * w;
						e[2] += l.z * w;
					}
				}
				const float32 sinS = s.y > 0.f ? s.y : 0.f;
				const float32 es = (P.solEclairementSoleil > 0.f ? P.solEclairementSoleil : 0.f) * sinS;
				const float32 invPi = 0.31830989f;
				c.sol = {P.ground.x * (e[0] + es * P.sunColor.x) * invPi,
						 P.ground.y * (e[1] + es * P.sunColor.y) * invPi,
						 P.ground.z * (e[2] + es * P.sunColor.z) * invPi};
			}
		}

		NkVec3f NkHosekCielEval(const NkHosekSky &c, float32 dx, float32 dy, float32 dz) {
			float32 cg = dx * c.towardSun.x + dy * c.towardSun.y + dz * c.towardSun.z;
			cg = cg < -1.f ? -1.f : (cg > 1.f ? 1.f : cg);
			const NkVec3f h = NkHosekEvalRGB(c.cur, dy, math::NkAcos(cg));
			const float32 k = c.scale * c.fade;
			NkVec3f r = {h.x * k, h.y * k, h.z * k};
			if (dy < 0.f) { // sous l'horizon : la couleur du sol, en 0,1 de hauteur (comme le nuanceur)
				const float32 t = -dy / 0.10f > 1.f ? 1.f : -dy / 0.10f;
				r = {r.x + (c.sol.x - r.x) * t, r.y + (c.sol.y - r.y) * t, r.z + (c.sol.z - r.z) * t};
			}
			return r;
		}

		void NkHosekCielTable(const NkSkyParams &P, float32 factor, int32 W, int32 H, NkVector<float32> &rgb) {
			NkHosekSky c;
			NkHosekSkyPrepare(P, c);
			rgb.Resize((usize)W * (usize)H * 3u);
			for (int32 j = 0; j < H; ++j) {
				const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)H;
				const float32 st = math::NkSin(th), ct = math::NkCos(th);
				for (int32 i = 0; i < W; ++i) {
					const float32 ph = 6.28318531f * ((float32)i + 0.5f) / (float32)W;
					const NkVec3f r = NkHosekCielEval(c, st * math::NkCos(ph), ct, st * math::NkSin(ph));
					const usize o = ((usize)j * (usize)W + (usize)i) * 3u;
					rgb[o] = r.x * factor;
					rgb[o + 1] = r.y * factor;
					rgb[o + 2] = r.z * factor;
				}
			}
		}

		// (13/11/2026) la couche de nuages, exposee pour le traceur : la MEME fonction que SampleSkyModel
		NkVec3f NkSkyNuages(NkVec3f ciel, float32 dx, float32 dy, float32 dz, const NkSkyParams &P) {
			return ApplyClouds(ciel, dx, dy, dz, P);
		}

		void NkSkyRadianceSamples(const NkSkyParams &sky, const NkVec3f *directions, uint32 count, NkVec3f *radiance) {
			// Le disque n'est pas du ciel : au zénith, il fausserait la moyenne.
			NkSkyParams bare = sky;
			bare.sunDisc = false;
			const bool gradient = sky.model == NkSkyModel::NK_SkyModel_Gradient;
			const bool physical = sky.model == NkSkyModel::NK_SkyModel_Physical;
			// Les modèles cuits en table (Prague, Alien) et l'atmosphère se lisent par Hosek : même échelle, même soleil.
			NkHosekSky measured;
			if (!gradient && !physical)
				NkHosekSkyPrepare(bare, measured);
			for (uint32 i = 0; i < count; ++i) {
				const NkVec3f &d = directions[i];
				radiance[i] = gradient	 ? SampleSkyGradient(d.x, d.y, d.z, sky.skyTop, sky.horizon, sky.ground)
							  : physical ? SampleSkyPhysical(d.x, d.y, d.z, bare)
										 : NkHosekCielEval(measured, d.x, d.y, d.z);
			}
		}

		// ── MODELE DE PRAGUE : code officiel VERBATIM + liaison ─────────────────
		// « A Fitted Radiance and Attenuation Model for Realistic Atmospheres »
		// (SIGGRAPH 2021), variante sol/XYZ. BSD 3-clauses : voir
		// ArPragueSkyModelGroundXYZ_LICENSE.txt et THIRD_PARTY_LICENSES.md.
		//
		// Le .inl est la copie A L'OCTET PRES du .c officiel (SHA-256 verifiee) :
		// on ne le modifie JAMAIS. Il vit dans son propre namespace et gere sa
		// memoire lui-meme : ses malloc/free sont apparies A L'INTERIEUR du
		// fichier, il n'y a donc aucun melange d'allocateurs avec NKMemory.
		// Les en-tetes C qu'il inclut sont deja charges au sommet de ce fichier :
		// leurs gardes font que l'inclusion interne ne redeclare rien dans le
		// namespace.
		namespace praguedata {
#include "ArPragueSkyModelGroundXYZ.inl"
		}

		namespace {
			praguedata::ArPragueSkyModelGroundState *sPragueState = nullptr;
			bool sPragueTried = false;	// echec de chargement : ne pas retenter en boucle
			float32 sPragueScale = 1.f; // normalisation d'exposition (cf. NkPragueEnsure)

			// ── TABLE INTERMEDIAIRE (azimut x theta) ────────────────────────
			// L'evaluation officielle interpole des splines dans 18 Mo de
			// donnees : la laisser dans la boucle de cuisson, c'etait des
			// MILLIONS d'appels (cubemap + convolutions d'irradiance et de
			// reflets) : la regeneration prenait un temps serieux, constate par
			// Rihen. On evalue donc le modele UNE fois dans cette table
			// (8 192 directions), et la cuisson lit en bilineaire : le ciel est
			// lisse, la perte est invisible, la regeneration redevient du meme
			// ordre que les modeles analytiques.
			// Statique : 96 Ko, pas d'allocation, regle NKMemory respectee par
			// absence d'allocation plutot que par allocation bien rangee.
			constexpr int32 kPragueLutW = 128; // azimut, 0..2pi (boucle)
			constexpr int32 kPragueLutH = 64;  // theta, 0..pi (borne)
			NkVec3f sPragueLut[kPragueLutW * kPragueLutH];

			// XYZ (CIE) -> RGB lineaire, primaires sRGB / blanc D65 : la meme
			// matrice que NkxyYToRGB plus haut, appliquee a un triplet XYZ direct.
			NkVec3f NkPragueXYZToRGB(double cx, double cy, double cz) {
				NkVec3f c;
				c.x = (float32)(3.2406 * cx - 1.5372 * cy - 0.4986 * cz);
				c.y = (float32)(-0.9689 * cx + 1.8758 * cy + 0.0415 * cz);
				c.z = (float32)(0.0557 * cx - 0.2040 * cy + 1.0570 * cz);
				if (c.x < 0.f)
					c.x = 0.f;
				if (c.y < 0.f)
					c.y = 0.f;
				if (c.z < 0.f)
					c.z = 0.f;
				return c;
			}

			// Parametres du modele deduits des NOTRES : rien de nouveau a regler.
			void NkPragueParams(const NkSkyParams &P, double &elev, double &azim, double &vis, double &alb) {
				float32 tx = -P.sunDirection.x, ty = -P.sunDirection.y, tz = -P.sunDirection.z;
				const float32 sl = math::NkSqrt(tx * tx + ty * ty + tz * tz);
				if (sl > 1e-6f) {
					tx /= sl;
					ty /= sl;
					tz /= sl;
				} else {
					tx = 0.f;
					ty = 1.f;
					tz = 0.f;
				}
				elev = (double)math::NkAsin(ty < -1.f ? -1.f : (ty > 1.f ? 1.f : ty));
				// Le modele est defini de -4,2 a +90 degres : c'est justement son
				// interet : les couchants MESURES.
				if (elev < -0.0733)
					elev = -0.0733;
				if (elev > 1.5707)
					elev = 1.5707;
				// Le repere du modele met Z vers le haut, le notre Y : l'azimut se
				// lit donc sur (x, z).
				azim = (double)math::NkAtan2(tz, tx);
				// Visibilite depuis la turbidite : formule DONNEE par les auteurs
				// dans leur en-tete : pas de reglage de plus dans le panneau.
				const float64 T = P.turbidity < 1.f ? 1.0 : (P.turbidity > 10.f ? 10.0 : (float64)P.turbidity);
				vis = 7487.0 * math::NkExp(-3.41 * T) + 117.1 * math::NkExp(-0.4768 * T);
				if (vis < 20.0)
					vis = 20.0;
				if (vis > 131.8)
					vis = 131.8;
				// Albedo scalaire = luminance du sol de la scene, comme Hosek.
				const double a = 0.2126 * P.ground.x + 0.7152 * P.ground.y + 0.0722 * P.ground.z;
				alb = a < 0.0 ? 0.0 : (a > 1.0 ? 1.0 : a);
			}
		} // namespace

		// Charge le jeu de donnees (une seule fois) et regle la configuration.
		// Rend faux si le fichier manque : l'appelant retombe sur le degrade.
		static bool NkPragueEnsure(const NkSkyParams &P) {
			if (!sPragueState) {
				if (sPragueTried)
					return false;
				sPragueTried = true;
				// Chemin suivant la regle du depot (lancement depuis la racine).
				// Le code officiel lit par le CRT (fopen) : suffisant sur les
				// plateformes de bureau ; le passage par NkFile viendra avec les
				// plateformes a assets empaquetes : meme reserve que ReadFile.
				// (2026-10-01) RESOLU : repertoire courant, puis la racine trouvee en
				// remontant depuis l'executable (NkRendererResourcePath.h).
				const NkString praguePath = NkRendererResolvePath("Resources/NKRenderer/Sky/SkyModelDataset.dat");
				const char *path = praguePath.CStr();
				sPragueState = praguedata::arpragueskymodelground_state_alloc_init(path, 0.5, 60.0, 0.3);
				if (!sPragueState) {
					logger.Errorf("[NkEnvironmentSystem] Prague : jeu de donnees introuvable (%s)\n", path);
					return false;
				}
				logger.Info("[NkEnvironmentSystem] Prague : jeu de donnees charge ({0})\n", NkString(path));
			}
			double elev, azim, vis, alb;
			NkPragueParams(P, elev, azim, vis, alb);
			(void)azim;
			// La configuration vit DANS l'etat public du modele.
			sPragueState->visibility = vis;
			sPragueState->albedo = alb;
			// ── Normalisation SANS OEIL, comme Hosek : luminance (canal Y du
			// XYZ) au zenith pour une elevation de REFERENCE fixe (47 deg).
			// L'exposition des cinq modeles reste comparable, et le cycle du
			// jour garde sa dynamique : la reference ne bouge pas, le ciel
			// courant varie autour.
			sPragueState->elevation = 0.82;
			double vd[3] = {0.0, 0.0, 1.0};
			double up[3] = {0.0, 0.0, 1.0};
			double th = 0.0, ga = 0.0, sh = 0.0;
			praguedata::arpragueskymodelground_compute_angles(0.82, 0.0, vd, up, &th, &ga, &sh);
			const double refLuminance = praguedata::arpragueskymodelground_sky_radiance(sPragueState, th, ga, sh, 1);
			sPragueScale = (float32)((double)P.sunIntensity / (refLuminance > 1e-9 ? refLuminance : 1e-9));
			// Sous le domaine natif du modele (-4,2 deg), fondu vers la nuit sur
			// ~8 degres : un soleil a -12 deg doit donner la nuit, pas un
			// crepuscule fige a la limite du jeu de donnees.
			{
				float32 tx2 = -P.sunDirection.x, ty2 = -P.sunDirection.y, tz2 = -P.sunDirection.z;
				const float32 sl2 = math::NkSqrt(tx2 * tx2 + ty2 * ty2 + tz2 * tz2);
				const float32 tyn = sl2 > 1e-6f ? ty2 / sl2 : 1.f;
				const double trueElev = (double)math::NkAsin(tyn < -1.f ? -1.f : (tyn > 1.f ? 1.f : tyn));
				if (trueElev < -0.0733) {
					const double fade = trueElev < -0.2133 ? 0.0 : 1.0 + (trueElev + 0.0733) / 0.14;
					sPragueScale *= (float32)fade;
				}
			}
			sPragueState->elevation = elev; // retour a la configuration demandee

			// ── Remplissage de la table (la SEULE passe d'evaluation lourde) ─
			for (int32 j = 0; j < kPragueLutH; j++) {
				const double theta = (((double)j + 0.5) / (double)kPragueLutH) * 3.14159265358979;
				const double st = math::NkSin((float64)theta);
				const double ct = math::NkCos((float64)theta);
				for (int32 i = 0; i < kPragueLutW; i++) {
					const double phi = (((double)i + 0.5) / (double)kPragueLutW) * 6.28318530717959;
					// Direction dans le repere du modele (Z vers le haut).
					double vd2[3] = {st * math::NkCos((float64)phi), st * math::NkSin((float64)phi), ct};
					double t2 = 0.0, g2 = 0.0, s2 = 0.0;
					praguedata::arpragueskymodelground_compute_angles(elev, azim, vd2, up, &t2, &g2, &s2);
					const double rx = praguedata::arpragueskymodelground_sky_radiance(sPragueState, t2, g2, s2, 0);
					const double ry = praguedata::arpragueskymodelground_sky_radiance(sPragueState, t2, g2, s2, 1);
					const double rz = praguedata::arpragueskymodelground_sky_radiance(sPragueState, t2, g2, s2, 2);
					sPragueLut[j * kPragueLutW + i] = NkPragueXYZToRGB(rx, ry, rz);
				}
			}
			logger.Info("[NkEnvironmentSystem] Prague : table cuite (elev {0} deg, lumRef {1})\n",
						(float32)(elev * 57.2957795), (float32)refLuminance);
			return true;
		}

		// Lecture BILINEAIRE d'une table azimut x theta (partagee entre les
		// modeles CUITS : Prague et soleil alien). Toute la cuisson passe par
		// la : des millions d'appels, d'ou les tables.
		static NkVec3f NkSkyLutSample(const NkVec3f *lut, float32 scale, float dx, float dy, float dz);

		// Echantillon du ciel de Prague dans NOTRE repere (Y vers le haut).
		static NkVec3f NkPragueSample(float dx, float dy, float dz, const NkSkyParams &P) {
			if (!sPragueState)
				return SampleSkyGradient(dx, dy, dz, P.skyTop, P.horizon, P.ground);
			return NkSkyLutSample(sPragueLut, sPragueScale, dx, dy, dz);
		}

		static NkVec3f NkSkyLutSample(const NkVec3f *lut, float32 scale, float dx, float dy, float dz) {
			float32 phi = math::NkAtan2(dz, dx);
			if (phi < 0.f)
				phi += 6.2831853f;
			const float32 cy = dy < -1.f ? -1.f : (dy > 1.f ? 1.f : dy);
			const float32 theta = math::NkAcos(cy);
			// Coordonnees de grille : l'azimut BOUCLE, theta se borne.
			float32 fu = phi / 6.2831853f * (float32)kPragueLutW - 0.5f;
			float32 fv = theta / 3.14159265f * (float32)kPragueLutH - 0.5f;
			if (fu < 0.f)
				fu += (float32)kPragueLutW;
			if (fv < 0.f)
				fv = 0.f;
			if (fv > (float32)(kPragueLutH - 1))
				fv = (float32)(kPragueLutH - 1);
			const int32 u0 = (int32)fu % kPragueLutW;
			const int32 u1 = (u0 + 1) % kPragueLutW;
			const int32 v0 = (int32)fv;
			const int32 v1 = v0 + 1 < kPragueLutH ? v0 + 1 : v0;
			const float32 tu = fu - (float32)(int32)fu;
			const float32 tv = fv - (float32)v0;
			// LA table recue en parametre : PAS sPragueLut en dur : ce sampler
			// sert aussi au soleil alien, qui lisait la table de Prague (jamais
			// cuite => zeros => ciel noir, seul le disque du shader survivait).
			const NkVec3f &a = lut[v0 * kPragueLutW + u0];
			const NkVec3f &b = lut[v0 * kPragueLutW + u1];
			const NkVec3f &c0 = lut[v1 * kPragueLutW + u0];
			const NkVec3f &d = lut[v1 * kPragueLutW + u1];
			NkVec3f r;
			r.x = ((a.x * (1.f - tu) + b.x * tu) * (1.f - tv) + (c0.x * (1.f - tu) + d.x * tu) * tv) * scale;
			r.y = ((a.y * (1.f - tu) + b.y * tu) * (1.f - tv) + (c0.y * (1.f - tu) + d.y * tu) * tv) * scale;
			r.z = ((a.z * (1.f - tu) + b.z * tu) * (1.f - tv) + (c0.z * (1.f - tu) + d.z * tu) * tv) * scale;
			return r;
		}

		// ── SOLEIL ALIEN : Hosek SPECTRAL + corps noir ──────────────────────────
		// La fonctionnalite « Alien World » du code officiel : la cuisson RGB ne
		// sait pas changer d'etoile, mais la cuisson SPECTRALE (11 bandes,
		// 320..720 nm) accepte une temperature de surface : le spectre du soleil
		// est remplace par un corps noir a cette temperature, et TOUT le ciel en
		// decoule (un soleil de 3 000 K rougit le ciel entier, pas seulement son
		// disque). C'est la science-fiction demandee par Rihen, appuyee sur le
		// meme modele mesure que le reste.
		namespace {
			// CIE 1931 (observateur 2 degres), echantillonnee aux 11 bandes du
			// modele. Donnees de REFERENCE du standard : verifiees par le test
			// de la sonde : un soleil a 5 778 K (le notre) doit redonner un ciel
			// terrestre, et la teinte doit glisser continument vers le rouge a
			// 3 000 K, vers le bleu a 15 000 K.
			const float64 kCieX[11] = {0.0,	   0.0001, 0.0143, 0.3483, 0.0956, 0.0633,
									   0.5945, 1.0622, 0.4479, 0.0468, 0.0029};
			const float64 kCieY[11] = {0.0,	   0.0,	   0.0004, 0.0230, 0.1390, 0.7100,
									   0.9950, 0.6310, 0.1750, 0.0170, 0.0010};
			const float64 kCieZ[11] = {0.0, 0.0006, 0.0679, 1.7471, 0.8130, 0.0782, 0.0039, 0.0008, 0.0, 0.0, 0.0};
			NkVec3f sAlienLut[kPragueLutW * kPragueLutH];
			float32 sAlienScale = 1.f;

			// XYZ d'une direction du ciel alien : radiance spectrale integree
			// contre les courbes CIE.
			void NkAlienEvalXYZ(hosekfull::ArHosekSkyModelState *st, double theta, double gamma, double out[3]) {
				out[0] = out[1] = out[2] = 0.0;
				for (int32 w = 0; w < 11; ++w) {
					const double r = hosekfull::arhosekskymodel_radiance(st, theta, gamma, 320.0 + 40.0 * w);
					out[0] += r * kCieX[w];
					out[1] += r * kCieY[w];
					out[2] += r * kCieZ[w];
				}
			}
		} // namespace

		// Recuit la table du ciel alien. Les etats sont alloues et liberes ICI :
		// la cuisson spectrale est une formule (pas les splines de Prague), tout
		// tient en quelques millisecondes.
		static bool NkAlienBake(const NkSkyParams &P) {
			float32 tx = -P.sunDirection.x, ty = -P.sunDirection.y, tz = -P.sunDirection.z;
			const float32 sl = math::NkSqrt(tx * tx + ty * ty + tz * tz);
			if (sl > 1e-6f) {
				tx /= sl;
				ty /= sl;
				tz /= sl;
			} else {
				tx = 0.f;
				ty = 1.f;
				tz = 0.f;
			}
			const double trueElev = (double)math::NkAsin(ty < -1.f ? -1.f : (ty > 1.f ? 1.f : ty));
			// Comme Hosek RGB : pas defini sous l'horizon, on cuit au ras, et le
			// FONDU CREPUSCULAIRE ci-dessous fait la nuit. Sans lui, un soleil a
			// -10 degres laissait un crepuscule fige au lieu de s'eteindre
			// (constate par Rihen : il testait la temperature dans un ciel a 4 %
			// de luminosite, ou aucune teinte n'est perceptible).
			double elev = trueElev;
			if (elev < 0.0087)
				elev = 0.0087;
			if (elev > 1.5707)
				elev = 1.5707;
			const double T = P.turbidity < 1.f ? 1.0 : (P.turbidity > 10.f ? 10.0 : (double)P.turbidity);
			double alb = 0.2126 * P.ground.x + 0.7152 * P.ground.y + 0.0722 * P.ground.z;
			alb = alb < 0.0 ? 0.0 : (alb > 1.0 ? 1.0 : alb);
			const double tempK =
				P.alienTempK < 1000.f ? 1000.0 : (P.alienTempK > 30000.f ? 30000.0 : (double)P.alienTempK);

			// Les DEUX etats sont cuits a intensite 1 : la Puissance est portee
			// par la normalisation. La passer aussi au modele la compterait deux
			// fois. Et la reference partage la TEMPERATURE : changer d'etoile
			// change la TEINTE du monde, pas son exposition : c'est le controle
			// artistique voulu pour un film.
			hosekfull::ArHosekSkyModelState *cur =
				hosekfull::arhosekskymodelstate_alienworld_alloc_init(elev, 1.0, tempK, T, alb);
			hosekfull::ArHosekSkyModelState *ref =
				hosekfull::arhosekskymodelstate_alienworld_alloc_init(0.82, 1.0, tempK, T, alb);
			if (!cur || !ref) {
				if (cur)
					hosekfull::arhosekskymodelstate_free(cur);
				if (ref)
					hosekfull::arhosekskymodelstate_free(ref);
				return false;
			}
			double rz[3];
			NkAlienEvalXYZ(ref, 0.0, 1.5707963 - 0.82, rz);
			sAlienScale = (float32)((double)P.sunIntensity / (rz[1] > 1e-9 ? rz[1] : 1e-9));
			// Fondu vers la nuit sur ~8 degres sous l'horizon, comme Hosek.
			if (trueElev < 0.0) {
				const double fade = trueElev < -0.14 ? 0.0 : 1.0 + trueElev / 0.14;
				sAlienScale *= (float32)fade;
			}

			const double sunTheta = 1.5707963 - elev;
			(void)sunTheta;
			for (int32 j = 0; j < kPragueLutH; j++) {
				const double theta = (((double)j + 0.5) / (double)kPragueLutH) * 3.14159265358979;
				const double stheta = math::NkSin((float64)theta);
				const double ctheta = math::NkCos((float64)theta);
				for (int32 i = 0; i < kPragueLutW; i++) {
					const double phi = (((double)i + 0.5) / (double)kPragueLutW) * 6.28318530717959;
					// Direction dans NOTRE repere (Y vers le haut) : le modele
					// spectral n'a pas besoin d'azimut absolu, seulement de
					// l'angle au soleil.
					const double ddx = stheta * math::NkCos((float64)phi);
					const double ddy = ctheta;
					const double ddz = stheta * math::NkSin((float64)phi);
					NkVec3f cell;
					if (ddy <= 0.0) {
						// Sous l'horizon : la couleur de sol, RANGEE SANS
						// l'echelle pour que la lecture (x scale) la restitue.
						cell.x = P.ground.x / (sAlienScale > 1e-9f ? sAlienScale : 1e-9f);
						cell.y = P.ground.y / (sAlienScale > 1e-9f ? sAlienScale : 1e-9f);
						cell.z = P.ground.z / (sAlienScale > 1e-9f ? sAlienScale : 1e-9f);
					} else {
						const double cg = ddx * (double)tx + ddy * (double)ty + ddz * (double)tz;
						const double gamma = math::NkAcos((float32)(cg < -1.0 ? -1.0 : (cg > 1.0 ? 1.0 : cg)));
						double xyz[3];
						NkAlienEvalXYZ(cur, theta > 1.5707 ? 1.5707 : theta, gamma, xyz);
						cell = NkPragueXYZToRGB(xyz[0], xyz[1], xyz[2]);
					}
					sAlienLut[j * kPragueLutW + i] = cell;
				}
			}
			hosekfull::arhosekskymodelstate_free(cur);
			hosekfull::arhosekskymodelstate_free(ref);
			logger.Info("[NkEnvironmentSystem] Soleil alien cuit : {0} K, elevation {1} deg\n", (float32)tempK,
						(float32)(elev * 57.2957795));
			return true;
		}

		// Point d'entree UNIQUE du ciel procedural : modele de base puis nuages.
		// Les quatre sites d'echantillonnage (cubemap visible, irradiance et les
		// deux du prefilter) passent par ici : sans quoi le ciel qu'on VOIT et
		// celui qui ECLAIRE finiraient par diverger.
		// (10/11/2026) HOSEK : la cubemap d'eclairage retombait sur le DEGRADE (seul PHYSICAL etait
		// traite ici) pendant que le nuanceur du ciel montrait Hosek -- le ciel vu et le ciel qui
		// eclaire divergeaient, exactement ce que ce point d'entree devait empecher. Cuit une fois
		// par LoadProceduralEx, lu ici en lecture seule par les fils.
		static NkHosekSky sHosekIBL;

		// (01/01/2027) LE CIEL SOUS LES NUAGES EN VOLUME : une table du ciel entier, nuages et sol assombri compris, lue à la
		// place du modèle par toute l'ambiance. Vide sans nuage : le modèle d'avant, au bit. Écrite avant le premier
		// échantillon (BakeCloudedSky), comme sHosekIBL.
		struct CloudedSky {
				static constexpr uint32 kWidth = 256u;
				static constexpr uint32 kHeight = 128u;
				bool active = false;
				NkVector<NkVec3f> texels;
				NkCloudSceneLight light;
		};

		static CloudedSky sClouded;

		static NkVec3f ReadCloudedSky(float32 dx, float32 dy, float32 dz) {
			const float32 h = dy < -1.f ? -1.f : (dy > 1.f ? 1.f : dy);
			const float32 v = math::NkAcos(h) / 3.14159265f * static_cast<float32>(CloudedSky::kHeight) - 0.5f;
			const float32 around = math::NkAtan2(dz, dx) / 6.28318531f;
			const float32 u = (around < 0.f ? around + 1.f : around) * static_cast<float32>(CloudedSky::kWidth) - 0.5f +
							  static_cast<float32>(CloudedSky::kWidth);
			const int32 row = static_cast<int32>(math::NkFloor(v));
			const uint32 column = static_cast<uint32>(u);
			const float32 tu = u - static_cast<float32>(column);
			const float32 tv = v - static_cast<float32>(row);
			const int32 last = static_cast<int32>(CloudedSky::kHeight) - 1;
			const uint32 y0 = static_cast<uint32>(row < 0 ? 0 : row);
			const uint32 y1 = static_cast<uint32>(row + 1 > last ? last : row + 1);
			const uint32 x0 = column % CloudedSky::kWidth;
			const uint32 x1 = (column + 1u) % CloudedSky::kWidth;
			const NkVec3f *t = sClouded.texels.Data();
			const NkVec3f &a = t[y0 * CloudedSky::kWidth + x0];
			const NkVec3f &b = t[y0 * CloudedSky::kWidth + x1];
			const NkVec3f &c = t[y1 * CloudedSky::kWidth + x0];
			const NkVec3f &d = t[y1 * CloudedSky::kWidth + x1];
			const float32 wa = (1.f - tu) * (1.f - tv);
			const float32 wb = tu * (1.f - tv);
			const float32 wc = (1.f - tu) * tv;
			const float32 wd = tu * tv;
			return {a.x * wa + b.x * wb + c.x * wc + d.x * wd, a.y * wa + b.y * wb + c.y * wc + d.y * wd,
					a.z * wa + b.z * wb + c.z * wc + d.z * wd};
		}

		static inline NkVec3f SampleBareSky(float dx, float dy, float dz, const NkSkyParams &P) {
			if (P.model == NkSkyModel::NK_SkyModel_Hosek)
				return ApplyClouds(NkHosekCielEval(sHosekIBL, dx, dy, dz), dx, dy, dz, P);
			// PRAGUE et ALIEN : mesures, cuits SANS meler les nuages, ils
			// restent une surcouche du shader, donc ANIMES par-dessus. Prix
			// assume : les reflets miroirs de ces modeles n'ont pas de nuages.
			if (P.model == NkSkyModel::NK_SkyModel_Prague)
				return NkPragueSample(dx, dy, dz, P);
			if (P.model == NkSkyModel::NK_SkyModel_Alien)
				return NkSkyLutSample(sAlienLut, sAlienScale, dx, dy, dz);
			const NkVec3f c = (P.model == NkSkyModel::NK_SkyModel_Physical)
								  ? SampleSkyPhysical(dx, dy, dz, P)
								  : SampleSkyGradient(dx, dy, dz, P.skyTop, P.horizon, P.ground);
			return ApplyClouds(c, dx, dy, dz, P);
		}

		static inline NkVec3f SampleSkyModel(float dx, float dy, float dz, const NkSkyParams &P) {
			return sClouded.active ? ReadCloudedSky(dx, dy, dz) : SampleBareSky(dx, dy, dz, P);
		}

		/// Remplit sClouded : le modèle de ciel vu à travers le champ de nuages, et le sol éclairé d'autant moins.
		static void BakeCloudedSky(const NkSkyParams &P, const NkCloudField &field, threading::NkThreadPool &pool) {
			constexpr uint32 kW = CloudedSky::kWidth;
			constexpr uint32 kH = CloudedSky::kHeight;
			NkSkyParams bare = P;
			bare.clouds = false; // la couche plate ne se superpose pas aux volumes, comme à l'écran
			sClouded.texels.Resize(kW * kH);
			NkVector<NkVec3f> before; // le ciel dégagé
			before.Resize(kW * kH);
			auto direction = [](uint32 x, uint32 y) {
				const float32 theta = 3.14159265f * (static_cast<float32>(y) + 0.5f) / static_cast<float32>(kH);
				const float32 phi = 6.28318531f * (static_cast<float32>(x) + 0.5f) / static_cast<float32>(kW);
				const float32 s = math::NkSin(theta);
				return NkVec3f{s * math::NkCos(phi), math::NkCos(theta), s * math::NkSin(phi)};
			};
			pool.ParallelFor(
				kH / 2u,
				[&](nk_size row) {
					const uint32 y = static_cast<uint32>(row);
					for (uint32 x = 0; x < kW; ++x) {
						const NkVec3f d = direction(x, y);
						const NkVec3f sky = SampleBareSky(d.x, d.y, d.z, bare);
						const NkVec4f clouds = field.March(d);
						before[y * kW + x] = sky;
						sClouded.texels[y * kW + x] = {sky.x * clouds.w + clouds.x, sky.y * clouds.w + clouds.y,
													   sky.z * clouds.w + clouds.z};
					}
				},
				1);
			pool.Join();
			// Ce que le sol reçoit, dégagé puis sous les nuages ; et le ciel bas, pour la brume.
			auto gray = [](const NkVec3f &c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; };
			float32 clearSky = 0.f;
			float32 cloudySky = 0.f;
			NkVec3f clearLow = {0.f, 0.f, 0.f};
			NkVec3f cloudyLow = {0.f, 0.f, 0.f};
			const float32 cell = (3.14159265f / static_cast<float32>(kH)) * (6.28318531f / static_cast<float32>(kW));
			for (uint32 y = 0; y < kH / 2u; ++y) {
				const float32 theta = 3.14159265f * (static_cast<float32>(y) + 0.5f) / static_cast<float32>(kH);
				const float32 weight = math::NkCos(theta) * math::NkSin(theta) * cell;
				const bool low = y + 5u >= kH / 2u; // les sept derniers degrés
				for (uint32 x = 0; x < kW; ++x) {
					const NkVec3f &a = before[y * kW + x];
					const NkVec3f &b = sClouded.texels[y * kW + x];
					clearSky += gray(a) * weight;
					cloudySky += gray(b) * weight;
					if (low) {
						clearLow = {clearLow.x + a.x, clearLow.y + a.y, clearLow.z + a.z};
						cloudyLow = {cloudyLow.x + b.x, cloudyLow.y + b.y, cloudyLow.z + b.z};
					}
				}
			}
			NkCloudSceneLight &light = sClouded.light;
			light.known = true;
			light.sunPass = field.SunPass();
			const float32 sun = field.SunOnGround();
			light.groundRatio = (cloudySky + sun * light.sunPass) / (clearSky + sun + 1e-6f);
			light.hazeRatio = {cloudyLow.x / (clearLow.x + 1e-6f), cloudyLow.y / (clearLow.y + 1e-6f),
							   cloudyLow.z / (clearLow.z + 1e-6f)};
			// Sous l'horizon : le ciel bas qui s'efface en six degrés, puis le sol assombri.
			const NkVec3f soil = SampleBareSky(0.f, -1.f, 0.f, bare);
			const float32 k = light.groundRatio;
			for (uint32 y = kH / 2u; y < kH; ++y)
				for (uint32 x = 0; x < kW; ++x) {
					const float32 down = -direction(x, y).y / 0.10f;
					const float32 t = down > 1.f ? 1.f : down;
					const NkVec3f &edge = sClouded.texels[(kH / 2u - 1u) * kW + x];
					sClouded.texels[y * kW + x] = {edge.x + (soil.x * k - edge.x) * t, edge.y + (soil.y * k - edge.y) * t,
												   edge.z + (soil.z * k - edge.z) * t};
				}
			sClouded.active = true;
		}

		// ── Hammersley sequence (low-discrepancy 2D) ────────────────────────────
		// Van der Corput radical inverse base 2.
		static inline float RadicalInverseVdC(uint32 bits) {
			bits = (bits << 16u) | (bits >> 16u);
			bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
			bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
			bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
			bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
			return float(bits) * 2.3283064365386963e-10f;
		}

		static inline void Hammersley(uint32 i, uint32 N, float &x, float &y) {
			x = float(i) / float(N);
			y = RadicalInverseVdC(i);
		}

		// ── Construction d'un repere TBN orthonorme depuis N ─────────────────────
		static inline void BuildTBN(float Nx, float Ny, float Nz, float &Tx, float &Ty, float &Tz, float &Bx, float &By,
									float &Bz) {
			float ax = math::NkAbs(Ny) < 0.999f ? 0.f : 1.f;
			float ay = math::NkAbs(Ny) < 0.999f ? 1.f : 0.f;
			float az = 0.f;
			// T = normalize(cross(up, N))
			Tx = ay * Nz - az * Ny;
			Ty = az * Nx - ax * Nz;
			Tz = ax * Ny - ay * Nx;
			float l = math::NkSqrt(Tx * Tx + Ty * Ty + Tz * Tz);
			if (l > 1e-6f) {
				Tx /= l;
				Ty /= l;
				Tz /= l;
			}
			// B = cross(N, T)
			Bx = Ny * Tz - Nz * Ty;
			By = Nz * Tx - Nx * Tz;
			Bz = Nx * Ty - Ny * Tx;
		}

		// ── Importance sample GGX dans le repere de N ───────────────────────────
		// xi ∈ [0,1)^2, retourne la half-vector H en world space.
		static inline void ImportanceSampleGGX(float xiX, float xiY, float roughness, float Nx, float Ny, float Nz,
											   float &Hx, float &Hy, float &Hz) {
			float a = roughness * roughness;
			float phi = 6.28318530718f * xiX;
			float cosTheta = math::NkSqrt((1.f - xiY) / (1.f + (a * a - 1.f) * xiY));
			float sinTheta = math::NkSqrt(math::NkMax(0.f, 1.f - cosTheta * cosTheta));

			float lx = sinTheta * math::NkCos(phi);
			float ly = sinTheta * math::NkSin(phi);
			float lz = cosTheta;

			// World-space via TBN
			float Tx, Ty, Tz, Bx, By, Bz;
			BuildTBN(Nx, Ny, Nz, Tx, Ty, Tz, Bx, By, Bz);
			Hx = Tx * lx + Bx * ly + Nx * lz;
			Hy = Ty * lx + By * ly + Ny * lz;
			Hz = Tz * lx + Bz * ly + Nz * lz;
			float l = math::NkSqrt(Hx * Hx + Hy * Hy + Hz * Hz);
			if (l > 1e-6f) {
				Hx /= l;
				Hy /= l;
				Hz /= l;
			}
		}

		// ── G_Smith pour BRDF LUT (Karis variation k=a/2) ───────────────────────
		static inline float GSchlick(float cosT, float k) {
			return cosT / (cosT * (1.f - k) + k);
		}

		static inline float GSmithIBL(float NoV, float NoL, float roughness) {
			float a = roughness;
			float k = (a * a) / 2.f;
			return GSchlick(NoV, k) * GSchlick(NoL, k);
		}

		// ── Integrate split-sum BRDF (Karis 2013) ───────────────────────────────
		// Retourne (scale, bias) avec F0_scale = 1-(1-VoH)^5*(1-Fc) etc.
		static inline void IntegrateBRDF(float NoV, float roughness, uint32 numSamples, float &outScale,
										 float &outBias) {
			// V dans le plan XZ avec V.z = NoV (frame ou N=Z).
			float Vx = math::NkSqrt(math::NkMax(0.f, 1.f - NoV * NoV));
			float Vy = 0.f;
			float Vz = NoV;

			float A = 0.f, B = 0.f;
			for (uint32 i = 0; i < numSamples; i++) {
				float xiX, xiY;
				Hammersley(i, numSamples, xiX, xiY);
				float Hx, Hy, Hz;
				ImportanceSampleGGX(xiX, xiY, roughness, 0.f, 0.f, 1.f, Hx, Hy, Hz);

				// L = reflect(-V, H) = 2*(V·H)*H - V
				float VoH = Vx * Hx + Vy * Hy + Vz * Hz;
				float Lx = 2.f * VoH * Hx - Vx;
				float Ly = 2.f * VoH * Hy - Vy;
				float Lz = 2.f * VoH * Hz - Vz;

				float NoL = math::NkMax(Lz, 0.f);
				float NoH = math::NkMax(Hz, 0.f);
				VoH = math::NkMax(VoH, 0.f);

				if (NoL > 0.f) {
					float G = GSmithIBL(NoV, NoL, roughness);
					float G_Vis = (G * VoH) / math::NkMax(NoH * NoV, 1e-6f);
					float Fc = math::NkPow(1.f - VoH, 5.f);
					A += (1.f - Fc) * G_Vis;
					B += Fc * G_Vis;
				}
			}
			outScale = A / float(numSamples);
			outBias = B / float(numSamples);
		}

		// (09/12/2026) LA TABLE (A, B) DU TRACEUR : la meme integrale que IntegrateBRDF, avec l'ombrage
		// que le traceur de chemins prend (NkPathTracerCore.cpp G1 : Smith SEPARABLE exact, a2 = rugosite^4) au lieu de
		// l'approximation de Karis (k = a/2), qui le sous-estime au rasant (G1 exact 0,775 contre 0,667 a rugosite 0,5,
		// n.v 0,2). 256 echantillons : a 1 % de 16 384 (outils/table_ab.py, mesures/c_echantillons.txt).
		static inline float G1SmithExact(float c, float a2) {
			return 2.f * c / (c + math::NkSqrt(a2 + (1.f - a2) * c * c) + 1e-12f);
		}

		static inline void IntegrateTracerBRDF(float NoV, float roughness, uint32 numSamples, float &outScale,
											   float &outBias) {
			const float Vx = math::NkSqrt(math::NkMax(0.f, 1.f - NoV * NoV));
			const float Vz = NoV;
			const float a2 = (roughness * roughness) * (roughness * roughness);
			float A = 0.f;
			float B = 0.f;
			for (uint32 i = 0; i < numSamples; i++) {
				float xiX, xiY;
				Hammersley(i, numSamples, xiX, xiY);
				float Hx, Hy, Hz;
				ImportanceSampleGGX(xiX, xiY, roughness, 0.f, 0.f, 1.f, Hx, Hy, Hz);
				float VoH = Vx * Hx + Vz * Hz;
				const float Lz = 2.f * VoH * Hz - Vz;
				const float NoL = math::NkMax(Lz, 0.f);
				const float NoH = math::NkMax(Hz, 0.f);
				VoH = math::NkMax(VoH, 0.f);
				if (NoL > 0.f) {
					const float G = G1SmithExact(NoV, a2) * G1SmithExact(NoL, a2);
					const float G_Vis = (G * VoH) / math::NkMax(NoH * NoV, 1e-6f);
					const float Fc = math::NkPow(1.f - VoH, 5.f);
					A += (1.f - Fc) * G_Vis;
					B += Fc * G_Vis;
				}
			}
			outScale = A / float(numSamples);
			outBias = B / float(numSamples);
		}

		// la table entiere (x = n.v, y = rugosite, comme celle d'avant), en octets ARRONDIS (la table d'avant tronque)
		static void FillTracerBrdfTable(uint8 *data, uint32 size, ::nkentseu::threading::NkThreadPool &pool) {
			pool.ParallelFor(
				size,
				[&](nk_size yi) {
					const uint32 y = (uint32)yi;
					const float roughness = (float(y) + 0.5f) / float(size);
					for (uint32 x = 0; x < size; x++) {
						const float NoV = (float(x) + 0.5f) / float(size);
						float A = 0.f;
						float B = 0.f;
						IntegrateTracerBRDF(NoV, roughness, 256u, A, B);
						const uint32 idx = (y * size + x) * 2u;
						data[idx + 0] = (uint8)(NkClamp(A, 0.f, 1.f) * 255.f + 0.5f);
						data[idx + 1] = (uint8)(NkClamp(B, 0.f, 1.f) * 255.f + 0.5f);
					}
				},
				/*grainSize=*/8);
			pool.Join();
		}

		// la cle du cache disque : sans la table du traceur, celle d'avant
		static uint32 IBLTableKey(uint32 h, bool tracer) {
			return tracer ? (h ^ 0x54524143u) * 0x01000193u : h; // 'TRAC'
		}

		// (14/12/2026, rendu-tr-socle, D2 + A1) LA TABLE (A, B) EN RG16F, 1024 ECHANTILLONS, pour les deux modeles (G
		// de Karis,
		// k = rugosite^2 / 2 : la table par defaut ; G1 de Smith exact : la table du traceur). Mesure D2
		// (scripts table_d2.py et table_d2b.py et leurs releves de mesures, gardes hors du depot)
		// : en octets, F0 A + B perdait jusqu'a 18,3 % (defaut : 32 echantillons, octets tronques) et gagnait 8,2 %
		// (traceur : octets arrondis) pour n.v > 0,2 ; en demi-flottants a 1024 echantillons l'ecart tombe a 0,54 /
		// 0,62 % (n.v 0,3 a 0,9), autant qu'une table en flottants 32 bits : ce reste est la lecture (bilineaire 256 x
		// 256), plus le stockage. Le nombre d'echantillons suit le Cookbook (3D Graphics Rendering Cookbook, Packt
		// 2021, data/shaders/chapter06/VK01_BRDF_LUT.comp, licence MIT ; le nombre seul, aucun code repris). LE CALCUL
		// PAR LIGNE : a rugosite fixee, les demi-vecteurs H ne dependent pas de n.v ; ils se posent une fois par ligne
		// (cosinus, sinus, racines) et la boucle de chaque texel ne fait plus que des produits (la table d'avant
		// refaisait le repere et les fonctions transcendantes a chaque echantillon : 2 s pour 256 echantillons, journal
		// hbNc). H est pose dans le repere canonique (Hx = sin t cos phi, Hz = cos t), comme la reference Python
		// (table_d2.py) : le banc compare au texel.
		static constexpr uint32 kHalfLutSamples = 1024u;
		static uint16 NkIBLFloatToHalf(float32 f);
		static bool NkIBLHalfFor(NkIDevice *device);

		static void FillHalfBrdfTable(uint16 *data, uint32 size, bool smithExact,
									  ::nkentseu::threading::NkThreadPool &pool) {
			pool.ParallelFor(
				size,
				[&](nk_size yi) {
					const uint32 y = (uint32)yi;
					const float rug = (float(y) + 0.5f) / float(size);
					const float a = rug * rug;
					const float a2 = a * a;
					const float k = a / 2.f; // G de Karis : k = rugosite^2 / 2 (comme GSmithIBL)
					float hx[kHalfLutSamples];
					float hz[kHalfLutSamples];
					for (uint32 i = 0; i < kHalfLutSamples; i++) {
						float xiX, xiY;
						Hammersley(i, kHalfLutSamples, xiX, xiY);
						const float phi = 6.28318530718f * xiX;
						const float ct = math::NkSqrt((1.f - xiY) / (1.f + (a2 - 1.f) * xiY));
						const float st = math::NkSqrt(math::NkMax(0.f, 1.f - ct * ct));
						hx[i] = st * math::NkCos(phi);
						hz[i] = ct;
					}
					for (uint32 x = 0; x < size; x++) {
						const float NoV = (float(x) + 0.5f) / float(size);
						const float Vx = math::NkSqrt(math::NkMax(0.f, 1.f - NoV * NoV));
						const float gV = smithExact ? G1SmithExact(NoV, a2) : GSchlick(NoV, k);
						float A = 0.f;
						float B = 0.f;
						for (uint32 i = 0; i < kHalfLutSamples; i++) {
							float VoH = Vx * hx[i] + NoV * hz[i];
							const float NoL = 2.f * VoH * hz[i] - NoV;
							if (NoL > 0.f) {
								VoH = math::NkMax(VoH, 0.f);
								const float gL = smithExact ? G1SmithExact(NoL, a2) : GSchlick(NoL, k);
								const float G_Vis = (gV * gL * VoH) / math::NkMax(hz[i] * NoV, 1e-6f);
								const float u = 1.f - VoH;
								const float u2 = u * u;
								const float Fc = u2 * u2 * u;
								A += (1.f - Fc) * G_Vis;
								B += Fc * G_Vis;
							}
						}
						const uint32 idx = (y * size + x) * 2u;
						data[idx + 0] = NkIBLFloatToHalf(A / float(kHalfLutSamples));
						data[idx + 1] = NkIBLFloatToHalf(B / float(kHalfLutSamples));
					}
				},
				/*grainSize=*/8);
			pool.Join();
		}

		// les octets d'un texel de la table pour ce dispositif : 4 (RG16F) sous le contrat demi, 2 (RG8) sinon
		static uint32 NkLutBytesFor(NkIDevice *device) {
			return NkIBLHalfFor(device) ? 4u : 2u;
		}

		// (rendu-tr-socle, D2) NK_LUT_VIDAGE=<chemin> : la table telle qu'elle part vers la carte (octets bruts, x =
		// n.v, y = rugosite), pour le banc (outils\lut_banc.py : comparaison au texel avec la reference Python).
		// Absente : rien.
		static void VidangerLut(const uint8 *data, usize bytes) {
			static const char *const sPath = env::GetEnvVar("NK_LUT_VIDAGE");
			if (sPath == nullptr || sPath[0] == 0)
				return;
			NkVector<nk_uint8> copy;
			copy.Resize(bytes);
			memory::NkMemCopy(copy.Data(), data, bytes);
			const bool ok = NkFile::WriteAllBytes(sPath, copy);
			NkPrintfOutput("[environnement] NK_LUT_VIDAGE : %u octets -> %s (%s)\n", (unsigned)bytes, sPath,
						   ok ? "ecrit" : "ECHEC");
		}

		void NkEnvironmentSystem::SetTracerBrdfTable(bool tracer) {
			if (tracer == mTracerBrdfTable)
				return;
			mTracerBrdfTable = tracer;
			if (!mBrdfLUT.IsValid() || !mDevice)
				return;
			const uint32 lutSize = mCfg.brdfLUTSize > 0 ? mCfg.brdfLUTSize : 256;
			// (rendu-tr-socle, A1) 4 octets par texel (RG16F) sous le contrat demi, 2 (RG8) sinon ; etait * 2u partout
			const usize lutBytes = (usize)NkLutBytesFor(mDevice);
			if (!tracer) {
				// retour a la table d'avant : celle qu'on garde si elle est la, sinon au prochain ciel
				if (mLutFaite && !mTracerKeptLut && mKeptLut.Size() == (usize)lutSize * lutSize * lutBytes)
					mDevice->WriteTexture(mBrdfLUT, mKeptLut.Data());
				return;
			}
			NkVector<uint8> table;
			table.Resize((usize)lutSize * lutSize * lutBytes);
			const NkElapsedTime tLut0 = NkChrono::Now();
			if (lutBytes == 4u)
				FillHalfBrdfTable(reinterpret_cast<uint16 *>(table.Data()), lutSize, true,
								  ::nkentseu::threading::NkThreadPool::GetGlobal());
			else
				FillTracerBrdfTable(table.Data(), lutSize, ::nkentseu::threading::NkThreadPool::GetGlobal());
			VidangerLut(table.Data(), table.Size());
			mDevice->WriteTexture(mBrdfLUT, table.Data());
			NkPrintfOutput("[environnement] TABLE BRDF DU TRACEUR (Smith separable exact, %u echantillons, %s) ecrite "
						   "en %.1f ms\n",
						   lutBytes == 4u ? kHalfLutSamples : 256u, lutBytes == 4u ? "RG16F" : "RG8",
						   (NkChrono::Now() - tLut0).ToMilliseconds());
		}

		NkEnvironmentSystem::~NkEnvironmentSystem() {
			Shutdown();
		}

		// (08/12/2026) LES CUBES D'IBL EN DEMI-FLOTTANTS, derriere NK_IBL_DEMI_FLOTTANT=1 (variable de
		// banc ; absente, rien ne change au bit). En RGBA8, l'irradiance et le prefiltre gardaient au plus 1 / ech = 4
		// x la force du soleil (ech = 0,25 / force, NkRenduRealiste) : l'aureole d'un ciel de Hosek (trouble 6, soleil
		// a 58 deg) monte a ~8 x force, le temps reel l'ecretait a 9,72 (ETAT_cour-temps-reel-28, etape 2b). En RGBA16F
		// : ni borne ni perte (precision relative 1/2048) ; l'echelle ech est gardee (Render3D la divise deja de la
		// force de l'IBL). Le format est lu par DX11, DX12, Vulkan et OpenGL (leurs tables) ; tout autre dorsal reste
		// en RGBA8 (repli annonce). (14/12/2026, rendu-tr-socle, A1 : UN SEUL CONTRAT DE COULEUR) LES DEMI-FLOTTANTS
		// DEVIENNENT LE DEFAUT. Mesure M1 (banc de rendu hors du depot) : sous un ciel HDR
		// uniforme de 1, la sphere metal de rugosite 0,5 lisait 0,433 en octets (Reinhard x / (1 + x) jamais inverse)
		// contre 0,876 en demi, pour 0,886-0,893 attendus (split-sum exact sous un ciel uniforme). Avec le contrat
		// vient la table (A, B) en RG16F (NkLutDemiPour). NK_IBL_OCTETS=1 : le contrat d'avant (cubes RGBA8, table
		// RG8), au bit : la contre-epreuve. NK_IBL_DEMI_FLOTTANT=1 reste accepte (c'est le defaut). Avant : 	static
		// const char *const sV = env::GetEnvVar("NK_IBL_DEMI_FLOTTANT"); 	return sV != nullptr && sV[0] == '1';
		static bool NkIBLHalfRequested() {
			static const char *const sO = env::GetEnvVar("NK_IBL_OCTETS");
			return !(sO != nullptr && sO[0] == '1');
		}

		// La variable d'abord : absente, le dispositif n'est meme pas interroge (rien ne change, pas meme un appel).
		static bool NkIBLHalfFor(NkIDevice *device) {
			if (!NkIBLHalfRequested() || device == nullptr)
				return false;
			const NkGraphicsApi api = device->GetApi();
			return api == NkGraphicsApi::NK_GraphicsApi_DX11 || api == NkGraphicsApi::NK_GraphicsApi_DX12 ||
				   api == NkGraphicsApi::NK_GraphicsApi_Vulkan || api == NkGraphicsApi::NK_GraphicsApi_OpenGL;
		}

		// Arrondi au plus proche (au pair en cas d'egalite), sous-normaux compris ; au-dela de 65504 : l'infini.
		static uint16 NkIBLFloatToHalf(float32 f) {
			union {
					float32 f;
					uint32 u;
			} c;

			c.f = f;
			const uint32 x = c.u;
			const uint32 sign = (x >> 16) & 0x8000u;
			const uint32 eRaw = (x >> 23) & 0xFFu;
			uint32 m = x & 0x7FFFFFu;
			if (eRaw == 0xFFu)
				return (uint16)(sign | 0x7C00u | (m != 0u ? 0x200u : 0u));
			const int32 e = (int32)eRaw - 127 + 15;
			if (e >= 31)
				return (uint16)(sign | 0x7C00u);
			if (e <= 0) {
				if (e < -10)
					return (uint16)sign;
				m |= 0x800000u;
				const uint32 dec = (uint32)(14 - e);
				uint32 r = m >> dec;
				const uint32 remaining = m & ((1u << dec) - 1u);
				const uint32 moitie = 1u << (dec - 1u);
				if (remaining > moitie || (remaining == moitie && (r & 1u) != 0u))
					r++;
				return (uint16)(sign | r);
			}
			uint32 h = sign | ((uint32)e << 10) | (m >> 13);
			const uint32 remaining = m & 0x1FFFu;
			if (remaining > 0x1000u || (remaining == 0x1000u && (h & 1u) != 0u))
				h++; // une retenue passe dans l'exposant : c'est le bon arrondi
			return (uint16)h;
		}

		static float32 NkIBLHalfToFloat(uint16 h) {
			const uint32 e = ((uint32)h >> 10) & 0x1Fu;
			const uint32 m = (uint32)h & 0x3FFu;

			union {
					uint32 u;
					float32 f;
			} c;

			if (e == 0u) {
				c.f = (float32)m * (1.f / 16777216.f);
				c.u |= ((uint32)h & 0x8000u) << 16;
			} else {
				c.u = (((uint32)h & 0x8000u) << 16) | ((e == 31u ? 255u : e + 112u) << 23) | (m << 13);
			}
			return c.f;
		}

		// (08/12/2026) LoadFromHDR en demi : la radiance d'un .hdr (le soleil) peut depasser 65504, que
		// NkIBLFloatToHalf rend infinie (inf, puis NaN au filtrage) ; elle est bornee a 65504 ; un NaN ou un negatif ->
		// 0. Seul LoadFromHDR l'appelle : le ciel procedural garde ses valeurs au bit.
		static float32 NkIBLClampHalf(float32 v) {
			if (v > 65504.f)
				return 65504.f;
			return v > 0.f ? v : 0.f;
		}

		// Un texel RGB (alpha 1) : en octets bornes (l'expression d'avant, au bit) ou en demi-flottants sans borne.
		static void NkIBLWriteTexel(uint8 *buf, usize texel, float32 r, float32 g, float32 b, float32 ech, bool half) {
			if (half) {
				uint16 *d = reinterpret_cast<uint16 *>(buf) + texel * 4u;
				d[0] = NkIBLFloatToHalf(r * ech);
				d[1] = NkIBLFloatToHalf(g * ech);
				d[2] = NkIBLFloatToHalf(b * ech);
				d[3] = (uint16)0x3C00u; // 1,0
				return;
			}
			uint8 *o = buf + texel * 4u;
			o[0] = (uint8)(NkClamp(r * ech, 0.f, 1.f) * 255.f);
			o[1] = (uint8)(NkClamp(g * ech, 0.f, 1.f) * 255.f);
			o[2] = (uint8)(NkClamp(b * ech, 0.f, 1.f) * 255.f);
			o[3] = 255;
		}

		bool NkEnvironmentSystem::Init(NkIDevice *device, const NkEnvironmentConfig &cfg) {
			mDevice = device;
			mCfg = cfg;

			// ── Cree les textures GPU avec leurs tailles finales ────────────────
			const uint32 irrSize = mCfg.irradianceSize > 0 ? mCfg.irradianceSize : 32;
			const uint32 prefSize = mCfg.prefilterSize > 0 ? mCfg.prefilterSize : 128;
			const uint32 prefMips = mCfg.prefilterMips > 0 ? mCfg.prefilterMips : 5;
			const uint32 lutSize = mCfg.brdfLUTSize > 0 ? mCfg.brdfLUTSize : 256;
			// NK_IBL_DEMI_FLOTTANT=1 : irradiance et prefiltre en RGBA16F (voir NkIBLHalfFor)
			const bool half29 = NkIBLHalfFor(mDevice);
			const NkGPUFormat fmtIBL =
				half29 ? NkGPUFormat::NK_GPUFormat_RGBA16_Float : NkGPUFormat::NK_GPUFormat_RGBA8_Unorm;
			// (rendu-tr-socle, A1) le contrat se dit toujours (il est le defaut) ; NK_IBL_OCTETS=1 : celui d'avant
			if (NkIBLHalfRequested())
				NkPrintfOutput(
					"[environnement] CONTRAT DE COULEUR : %s\n",
					half29 ? "irradiance et prefiltre en demi-flottants (RGBA16F), sans borne ; table (A, B) en RG16F"
						   : "REPLI : dorsal hors DX11/DX12/Vulkan/OpenGL, cubes en RGBA8 bornes, table en RG8");
			else
				NkPrintfOutput(
					"[environnement] CONTRAT DE COULEUR : NK_IBL_OCTETS=1, celui d'avant (cubes RGBA8, table RG8)\n");

			{
				auto td = NkTextureDesc::Cubemap(irrSize, fmtIBL, 1);
				td.debugName = "EnvIrradiance";
				mIrradiance = mDevice->CreateTexture(td);
			}
			{
				auto td = NkTextureDesc::Cubemap(prefSize, fmtIBL, prefMips);
				td.debugName = "EnvPrefilter";
				mPrefilter = mDevice->CreateTexture(td);
			}
			{
				// (rendu-tr-socle, A1 + D2) RG16F sous le contrat demi (voir FillHalfBrdfTable) ; etait
				// NK_GPUFormat_RG8_Unorm
				auto td = NkTextureDesc::Tex2D(
					lutSize, lutSize,
					half29 ? NkGPUFormat::NK_GPUFormat_RG16_Float : NkGPUFormat::NK_GPUFormat_RG8_Unorm, 1);
				td.debugName = "BRDFLUT";
				mBrdfLUT = mDevice->CreateTexture(td);
			}
			// Phase N v1 : cubemap dedie skybox HDR brut (RGBA32F, mip 0).
			// Format full-float pour preserver les valeurs > 1.0 (sans
			// Reinhard tonemap) : c'est ce qui rend le sky HDR "vivant".
			{
				auto td = NkTextureDesc::Cubemap(prefSize, NkGPUFormat::NK_GPUFormat_RGBA32_Float, 1);
				td.debugName = "SkyEnvCube";
				mSkyEnvCube = mDevice->CreateTexture(td);
			}

			mEnvSampler = mDevice->CreateSampler(NkSamplerDesc::Clamp());
			mLutSampler = mDevice->CreateSampler(NkSamplerDesc::Clamp());

			// Phase N v0 : dispatch selon la source choisie par l'app.
			//   PROCEDURAL : gradient sky parametrable (default, retro-compat)
			//   HDR_FILE   : charge un .hdr equirect 360 depuis cfg.hdrPath
			//   NONE       : pas d'auto-load, l'app appellera Load*() manuellement
			switch (mCfg.source) {
				case NkEnvSource::NK_EnvSource_Procedural:
					LoadProcedural(mCfg.skyTop, mCfg.horizon, mCfg.ground);
					break;
				case NkEnvSource::NK_EnvSource_HDR_File:
					if (!mCfg.hdrPath.Empty()) {
						if (!LoadFromHDR(mCfg.hdrPath)) {
							// Fallback procedural si echec du chargement
							logger.Warnf("[NkEnvironmentSystem] HDR load failed (%s), "
										 "fallback procedural sky\n",
										 mCfg.hdrPath.CStr());
							LoadProcedural(mCfg.skyTop, mCfg.horizon, mCfg.ground);
						}
					} else {
						logger.Warnf("[NkEnvironmentSystem] source=HDR_FILE mais hdrPath vide, "
									 "fallback procedural sky\n");
						LoadProcedural(mCfg.skyTop, mCfg.horizon, mCfg.ground);
					}
					break;
				case NkEnvSource::NK_EnvSource_None:
					// L'app appellera LoadProcedural ou LoadFromHDR plus tard.
					// Les textures restent vides (valeur GPU par defaut = noir).
					break;
			}

			return mIrradiance.IsValid() && mPrefilter.IsValid() && mBrdfLUT.IsValid();
		}

		// Ancienne signature CONSERVEE : elle se ramene au modele degrade, donc
		// tous les appels existants produisent exactement le meme ciel qu'avant.
		void NkEnvironmentSystem::LoadProcedural(const NkVec3f &skyTop, const NkVec3f &horizon, const NkVec3f &ground) {
			NkSkyParams p;
			p.model = NkSkyModel::NK_SkyModel_Gradient;
			p.skyTop = skyTop;
			p.horizon = horizon;
			p.ground = ground;
			LoadProceduralEx(p);
		}

		bool NkEnvironmentSystem::RefreshBakedSkyVisual(const NkSkyParams &P) {
			WaitIBL(false); // les tables du ciel sont partagees avec le calcul de fond
			// MODELES CUITS EN QUASI TEMPS REEL (Prague, soleil alien). Mesure a
			// la sonde : recuire la table de Prague coute ~11 ms, celle du ciel
			// alien moins encore (formule, pas splines) ; reecrire la cubemap
			// visible ~2 ms de lectures bilineaires. Ce qui rendait la
			// regeneration longue n'a jamais ete le modele : c'etaient les
			// convolutions d'eclairage : qui restent sur la regeneration
			// complete. Le ciel peut donc suivre le soleil en continu,
			// l'eclairage rattrape sur demande.
			if (!mDevice || !mSkyEnvCube.IsValid())
				return false;
			if (P.model == NkSkyModel::NK_SkyModel_Prague) {
				if (!NkPragueEnsure(P))
					return false;
			} else if (P.model == NkSkyModel::NK_SkyModel_Alien) {
				if (!NkAlienBake(P))
					return false;
			} else {
				return false;
			}

			const uint32 prefSize = mCfg.prefilterSize > 0 ? mCfg.prefilterSize : 128;
			auto &pool = ::nkentseu::threading::NkThreadPool::GetGlobal();
			std::vector<std::vector<float>> skyData(6);
			auto skyFaceWork = [&](uint32 face) {
				auto &buf = skyData[face];
				buf.assign(prefSize * prefSize * 4, 0.f);
				for (uint32 y = 0; y < prefSize; y++) {
					for (uint32 x = 0; x < prefSize; x++) {
						float u = ((float)x + 0.5f) / (float)prefSize * 2.f - 1.f;
						float v = ((float)y + 0.5f) / (float)prefSize * 2.f - 1.f;
						float Nx, Ny, Nz;
						CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
						const NkVec3f s = SampleBareSky(Nx, Ny, Nz, P);
						uint32 idx = (y * prefSize + x) * 4;
						buf[idx + 0] = s.x;
						buf[idx + 1] = s.y;
						buf[idx + 2] = s.z;
						buf[idx + 3] = 1.f;
					}
				}
			};
			pool.ParallelFor(
				6,
				[&](nk_size f) {
					// Une face du cube par tâche.
					skyFaceWork((uint32)f);
				},
				1);
			pool.Join();
			for (uint32 f = 0; f < 6; f++)
				mDevice->WriteTextureRegion(mSkyEnvCube, skyData[f].data(), 0, 0, 0, prefSize, prefSize, 1, 0, f);
			return true;
		}

		// (18/11/2026) LE CIEL HORS DU FIL DE L'IMAGE (critere S, Tests\temps_reel_realiste\listes\
		// critere_s_ciel_suit_soleil.txt). Un soleil qui bouge refaisait ici, a chaque image, le ciel et son IBL (~850 ms).
		struct NkEnvironmentSystem::NkIBLDeferred {
				struct Writing {
						NkTextureHandle t;
						uint32 w = 0, h = 0, mip = 0, face = 0;
						bool whole = false;
						NkVector<uint8> bytes;
				};

				threading::NkThread thread;
				NkAtomic<int32> state; // 0 libre, 1 en calcul, 2 fini (a envoyer)
				NkSkyParams P, pending;
				CloudRequest clouds; // les nuages de ce calcul
				NkCloudSceneLight light; // leur effet sur la scène, rendu public à la fin de l'envoi
				bool aWaiting = false;
				NkVector<Writing> writes;
				NkElapsedTime tRequest, tEnd;
				usize submit = 0; // (19/11) les ecritures deja envoyees (l'envoi par tranches)
				int32 tranches = 0;
				float64 msSubmit = 0.0, msMaxSubmit = 0.0;

				NkIBLDeferred() {
					state.Store(0);
				}
		};

		// (19/11/2026) le ciel de fond SOUS le fil de l'image : ses fils en priorite basse
		// (NK_FOND_PRIORITE_NORMALE=1 : la contre-epreuve, la priorite d'avant)
		static bool BackgroundNormalPriority() {
			static const bool s = getenv("NK_FOND_PRIORITE_NORMALE") != nullptr;
			return s;
		}

		static threading::NkThreadPool &PoolIBL() { // son propre groupe : le global sert au fil de l'image
			static threading::NkThreadPool sPool(6u);
			static bool sPose = false;
			if (!sPose) {
				sPose = true;
				if (!BackgroundNormalPriority())
					sPool.SetWorkerPriority(-1);
			}
			return sPool;
		}

		void NkEnvironmentSystem::WriteIBL(NkTextureHandle t, const void *data, uint32 w, uint32 h, uint32 mip,
										   uint32 face, usize bytes, bool whole) {
			if (!mDeferredWrite || !mDeferred) {
				if (whole)
					mDevice->WriteTexture(t, data);
				else
					mDevice->WriteTextureRegion(t, data, 0, 0, 0, w, h, 1, mip, face);
				return;
			}
			mDeferred->writes.PushBack(NkIBLDeferred::Writing{});
			NkIBLDeferred::Writing &e = mDeferred->writes[mDeferred->writes.Size() - 1u];
			e.t = t;
			e.w = w;
			e.h = h;
			e.mip = mip;
			e.face = face;
			e.whole = whole;
			e.bytes.Resize(bytes);
			memory::NkMemCopy(e.bytes.Data(), data, bytes);
		}

		void NkEnvironmentSystem::LaunchIBL(const NkSkyParams &P) {
			NkIBLDeferred &d = *mDeferred;
			d.P = P;
			d.clouds = mClouds;
			d.writes.Clear();
			d.tRequest = NkChrono::Now();
			d.state.Store(1);
			d.thread = threading::NkThread([this](void *) {
				mDeferredWrite = true;
				ComputeProceduralIBL(mDeferred->P, mDeferred->clouds);
				mDeferred->light = sClouded.light;
				mDeferredWrite = false;
				mDeferred->tEnd = NkChrono::Now();
				mDeferred->state.Store(2);
			});
			if (!BackgroundNormalPriority())
				d.thread.SetPriority(-1); //
		}

		// (19/11) L'ENVOI PAR TRANCHES : chaque ecriture de texture coute de 1,5 a 25 ms sur le fil de l'image
		// (mesure z7 : 48 ecritures, 71 a 1133 ms d'un bloc) ; `tout` faux : des ecritures jusqu'a NK_IBL_BUDGET_MS (4
		// ms par defaut, une au moins), la suite a l'image suivante (le ciel visible part le premier, puis
		// l'irradiance, puis le prefiltre).
		void NkEnvironmentSystem::UploadIBL(bool all) {
			NkIBLDeferred &d = *mDeferred;
			if (d.thread.Joinable())
				d.thread.Join();
			static float64 sBudget = -1.0;
			if (sBudget < 0.0) {
				sBudget = 4.0;
				if (const char *b = getenv("NK_IBL_BUDGET_MS"))
					sBudget = atof(b);
			}
			const NkElapsedTime t0 = NkChrono::Now();
			while (d.submit < d.writes.Size()) {
				const NkIBLDeferred::Writing &e = d.writes[d.submit];
				++d.submit;
				if (e.t.IsValid()) {
					// (19/11) sans attendre la carte (une ecriture attendait jusqu'a 65 ms : serie z8)
					if (e.whole)
						mDevice->WriteTexture(e.t, e.bytes.Data());
					else
						mDevice->WriteTextureRegionAsync(e.t, e.bytes.Data(), 0, 0, 0, e.w, e.h, 1, e.mip, e.face);
				}
				if (!all && (NkChrono::Now() - t0).ToMilliseconds() >= sBudget)
					break;
			}
			const float64 ms = (NkChrono::Now() - t0).ToMilliseconds();
			d.msSubmit += ms;
			if (ms > d.msMaxSubmit)
				d.msMaxSubmit = ms;
			++d.tranches;
			if (d.submit < d.writes.Size())
				return; // la suite a l'image suivante
			// (03/12/2026) les cubes de ce ciel sont tous sur la carte : leur echelle devient la bonne
			mStorageScale = d.P.storageScale > 0.f ? d.P.storageScale : 1.f;
			NkSceneCloudLight() = d.light;
			NkPrintfOutput(
				"[environnement] ciel de fond envoye : %d ecriture(s) en %d tranche(s), calcul %.0f ms, envoi %.1f ms "
				"(tranche la plus longue %.1f ms), retard %.0f ms (demande -> envoi)%s\n",
				(int)d.writes.Size(), (int)d.tranches, (d.tEnd - d.tRequest).ToMilliseconds(), d.msSubmit,
				d.msMaxSubmit, (NkChrono::Now() - d.tRequest).ToMilliseconds(), d.aWaiting ? " ; un autre attend" : "");
			d.writes.Clear();
			d.submit = 0;
			d.tranches = 0;
			d.msSubmit = 0.0;
			d.msMaxSubmit = 0.0;
			d.state.Store(0);
		}

		void NkEnvironmentSystem::WaitIBL(bool forgetPending) {
			if (!mDeferred)
				return;
			if (mDeferred->state.Load() != 0)
				UploadIBL(true);
			if (forgetPending)
				mDeferred->aWaiting = false;
		}

		void NkEnvironmentSystem::Pump() {
			mPompe = true; // (19/11) l'application pompe : le ciel de fond devient possible
			if (!mDeferred || !mDevice)
				return;
			NkIBLDeferred &d = *mDeferred;
			if (d.state.Load() == 2)
				UploadIBL(false);
			if (d.state.Load() == 0 && d.aWaiting) {
				d.aWaiting = false;
				LaunchIBL(d.pending);
			}
		}

		void NkEnvironmentSystem::FollowClouds(const NkCloudVolume &volume, float32 time, const NkVec3f &eye) {
			if (!mDevice || !mLastSkyKnown)
				return;
			const bool active = volume.Active() && NkCloudField::Ready();
			if (!active && !mClouds.active)
				return; // jamais de nuage : le chemin d'avant
			bool changed = active != mClouds.active;
			if (active && !changed) {
				const NkCloudVolume &o = mClouds.volume;
				changed = o.density != volume.density || o.coverage != volume.coverage || o.altitude != volume.altitude ||
						  o.thickness != volume.thickness || o.scale != volume.scale ||
						  o.windSpeed != volume.windSpeed || o.windHeading != volume.windHeading ||
						  o.tint.x != volume.tint.x || o.tint.y != volume.tint.y || o.tint.z != volume.tint.z;
				const float32 elapsed = (time + volume.timeOffset) - (mClouds.time + o.timeOffset);
				const float32 dx = eye.x - mClouds.eye.x;
				const float32 dz = eye.z - mClouds.eye.z;
				const bool moved = elapsed > kCloudSkySeconds || elapsed < -kCloudSkySeconds ||
								   dx * dx + dz * dz > 400.f * 400.f;
				// Un calcul en cours n'est pas relancé par le seul temps qui passe.
				changed = changed || (moved && (!mDeferred || mDeferred->state.Load() == 0));
			}
			if (!changed)
				return;
			mClouds.volume = volume;
			mClouds.time = time;
			mClouds.eye = eye;
			mClouds.active = active;
			const NkSkyParams sky = mLastSky;
			LoadProceduralEx(sky);
		}

		void NkEnvironmentSystem::LoadProceduralEx(const NkSkyParams &P) {
			if (!mDevice)
				return;
			mLastSky = P;
			mLastSkyKnown = true;
			static const bool sSynchronous = getenv("NK_IBL_SYNCHRONE") != nullptr;
			// le premier ciel, la contre-epreuve, ou une application qui n'appelle pas Pump() (19/11 : NKCraft rejoue
			// le debut d'image sans NkRendererImpl::BeginFrame ; ses ciels de fond n'etaient jamais envoyes) : sur ce
			// fil, comme avant
			if (sSynchronous || !mFirstIBL || !mPompe) {
				WaitIBL(true);
				ComputeProceduralIBL(P, mClouds);
				NkSceneCloudLight() = sClouded.light;
				mFirstIBL = true;
				return;
			}
			if (!mDeferred)
				mDeferred = new NkIBLDeferred();
			if (mDeferred->state.Load() != 0) { // un calcul tourne : celui-ci attend (le dernier demande gagne)
				mDeferred->pending = P;
				mDeferred->aWaiting = true;
				return;
			}
			LaunchIBL(P);
		}

		void NkEnvironmentSystem::ComputeProceduralIBL(const NkSkyParams &P, const CloudRequest &clouds) {
			if (!mDevice)
				return;
			// (18/11/2026) LE CHRONO de chaque morceau (un soleil qui bouge refait tout ceci a chaque
			// image : ~670 ms mesures sur la vitrine) ; une ligne par appel sur la sortie. Mesure seule.
			const NkElapsedTime tC0 = NkChrono::Now();
			NkElapsedTime tC1 = tC0, tC2 = tC0, tC3 = tC0, tC4 = tC0, tC5 = tC0, tC6 = tC0;
			// (03/12/2026) L'ECHELLE DE STOCKAGE (NkSkyParams::storageScale) : les cubes 8 bits stockent
			// la valeur x ech (x 1 : les memes octets qu'avant, au bit). Sur ce fil (synchrone), les cubes sont ecrits
			// ici meme : leur echelle devient celle de la carte ; en fond, a la fin de l'envoi (UploadIBL).
			const float ech = P.storageScale > 0.f ? P.storageScale : 1.f;
			if (!mDeferredWrite)
				mStorageScale = ech;
			// Alias locaux : le corps ci-dessous n'a pas change de forme, seuls
			// les points d'echantillonnage passent desormais par SampleSkyModel.
			const NkVec3f &skyTop = P.skyTop;
			const NkVec3f &horizon = P.horizon;
			const NkVec3f &ground = P.ground;
			// PRAGUE / ALIEN : preparer la table AVANT le premier echantillon.
			// En cas d'echec, le sampler retombe sur le degrade : la cuisson
			// aboutit quand meme.
			if (P.model == NkSkyModel::NK_SkyModel_Prague)
				NkPragueEnsure(P);
			if (P.model == NkSkyModel::NK_SkyModel_Alien)
				NkAlienBake(P);
			if (P.model == NkSkyModel::NK_SkyModel_Hosek)
				NkHosekSkyPrepare(P, sHosekIBL);
			// (08/12/2026) INSTRUMENT DE BANC, pas un correctif : sous la seule variable de banc
			// NK_EAU23_INSTRUMENT=<dossier>, chaque calcul de l'IBL ecrit la table lat-long 256 x 128 (convention de
			// NkHosekCielTable) de ce que lit le mip 0 du prefiltre (meme expression, meme troncature 8 bits), ramenee
			// a la radiance (/ ech), et son NkSkyParams (ETAT_cour-temps-reel-23, etape 1). Variable absente : rien ne
			// change.
			if (const char *folder23 = env::GetEnvVar("NK_EAU23_INSTRUMENT")) {
				static int32 sN23 = 0;
				const int32 n23 = sN23++;
				constexpr int32 kW23 = 256, kH23 = 128;
				NkVector<nk_uint8> bytes23;
				bytes23.Resize((usize)kW23 * (usize)kH23 * 3u * sizeof(float32));
				float32 *t23 = (float32 *)bytes23.Data();
				for (int32 j = 0; j < kH23; ++j) {
					const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)kH23;
					const float32 st = math::NkSin(th), ct = math::NkCos(th);
					for (int32 i = 0; i < kW23; ++i) {
						const float32 ph = 6.28318531f * ((float32)i + 0.5f) / (float32)kW23;
						const NkVec3f s = SampleSkyModel(st * math::NkCos(ph), ct, st * math::NkSin(ph), P);
						const usize o = ((usize)j * (usize)kW23 + (usize)i) * 3u;
						if (NkIBLHalfFor(mDevice)) { // ce que lit le cube en demi-flottants
							t23[o] = NkIBLHalfToFloat(NkIBLFloatToHalf(s.x * ech)) / ech;
							t23[o + 1] = NkIBLHalfToFloat(NkIBLFloatToHalf(s.y * ech)) / ech;
							t23[o + 2] = NkIBLHalfToFloat(NkIBLFloatToHalf(s.z * ech)) / ech;
							continue;
						}
						t23[o] = (float32)(uint8_t)(NkClamp(s.x * ech, 0.f, 1.f) * 255.f) / 255.f / ech;
						t23[o + 1] = (float32)(uint8_t)(NkClamp(s.y * ech, 0.f, 1.f) * 255.f) / 255.f / ech;
						t23[o + 2] = (float32)(uint8_t)(NkClamp(s.z * ech, 0.f, 1.f) * 255.f) / 255.f / ech;
					}
				}
				char path23[600];
				nkentseu::NkSnprintf(path23, sizeof(path23), "%s/ciel_rt23_%d.f32", folder23, (int)n23);
				const bool ok23 = NkFile::WriteAllBytes(path23, bytes23);
				NkPrintfOutput(
					"[eau23] IBL %d : modele %d, vers le soleil %.5f %.5f %.5f, trouble %.3f, soleil %.4f, nuages %d, "
					"sol eclaire %d, ech %.6f, differe %d -> %s : %s\n",
					(int)n23, (int)P.model, (double)-P.sunDirection.x, (double)-P.sunDirection.y,
					(double)-P.sunDirection.z, (double)P.turbidity, (double)P.sunIntensity, P.clouds ? 1 : 0,
					P.solEclaire ? 1 : 0, (double)ech, mDeferredWrite ? 1 : 0, path23, ok23 ? "ecrite" : "ECHEC");
				// (08/12) meme instrument : l'albedo de sol (P.ground) que recoit Hosek pour CE cube
				NkPrintfOutput("[eau24] IBL %d : sol (P.ground, albedo de Hosek) %.5f %.5f %.5f\n", (int)n23,
							   (double)P.ground.x, (double)P.ground.y, (double)P.ground.z);
			}
			tC1 = NkChrono::Now();
			(void)skyTop;
			(void)horizon;
			(void)ground;

			const uint32 irrSize = mCfg.irradianceSize > 0 ? mCfg.irradianceSize : 32;
			const uint32 prefSize = mCfg.prefilterSize > 0 ? mCfg.prefilterSize : 128;
			const uint32 prefMips = mCfg.prefilterMips > 0 ? mCfg.prefilterMips : 5;
			const uint32 lutSize = mCfg.brdfLUTSize > 0 ? mCfg.brdfLUTSize : 256;

			auto &pool = mDeferredWrite
							 ? PoolIBL()
							 : ::nkentseu::threading::NkThreadPool::GetGlobal(); // le fond a son groupe

			// Les nuages en volume : la table du ciel couvert, avant le premier échantillon.
			sClouded.active = false;
			sClouded.light = NkCloudSceneLight{};
			if (clouds.active) {
				NkCloudField field;
				field.Prepare(clouds.volume, P, clouds.time, clouds.eye);
				BakeCloudedSky(P, field, pool);
			}
			// Prague et l'astre étranger sont MONTRÉS par ce cube : les volumes s'y posent à l'écran, pas deux fois.
			const bool cubeShown =
				P.model == NkSkyModel::NK_SkyModel_Prague || P.model == NkSkyModel::NK_SkyModel_Alien;
			const bool cloudsInCube = sClouded.active && !cubeShown;

			// ── Phase N v1 : skybox cubemap procedural (gradient direct) ────
			// En mode PROCEDURAL on n'a pas de "vrai HDR" : on sample le
			// gradient sky directement sans tonemap (les valeurs sont deja
			// dans [0,1]). Genere TOUJOURS avant le cache check IBL.
			if (mSkyEnvCube.IsValid()) {
				std::vector<std::vector<float>> skyData(6);
				auto skyFaceWork = [&](uint32 face) {
					auto &buf = skyData[face];
					buf.assign(prefSize * prefSize * 4, 0.f);
					for (uint32 y = 0; y < prefSize; y++) {
						for (uint32 x = 0; x < prefSize; x++) {
							float u = ((float)x + 0.5f) / (float)prefSize * 2.f - 1.f;
							float v = ((float)y + 0.5f) / (float)prefSize * 2.f - 1.f;
							float Nx, Ny, Nz;
							CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
							NkVec3f s = cloudsInCube ? ReadCloudedSky(Nx, Ny, Nz) : SampleBareSky(Nx, Ny, Nz, P);
							uint32 idx = (y * prefSize + x) * 4;
							buf[idx + 0] = s.x;
							buf[idx + 1] = s.y;
							buf[idx + 2] = s.z;
							buf[idx + 3] = 1.f;
						}
					}
				};
				pool.ParallelFor(
					6,
					[&](nk_size f) {
						// Une face du cube par tâche.
						skyFaceWork((uint32)f);
					},
					1);
				pool.Join();
				for (uint32 f = 0; f < 6; f++)
					WriteIBL(mSkyEnvCube, skyData[f].data(), prefSize, prefSize, 0, f,
							 (usize)prefSize * prefSize * 4u * sizeof(float), false);
			}

			// ── Cache disque ────────────────────────────────────────────────────
			tC2 = NkChrono::Now();
			uint32 hash = IBLHashSky(P, irrSize, prefSize, prefMips, lutSize);
			// cubes en demi-flottants : le cache disque (en octets RGBA8) n'est ni lu ni ecrit
			const bool half29 = NkIBLHalfFor(mDevice);
			const usize texelBytes29 = half29 ? 8u : 4u;
			// (08/12/2026) le cache disque accepte les demi-flottants : cle et en-tete distincts (IBLHalfKey,
			// kIBLHalfVersion), tampons de 8 octets par texel. Sans la variable, la cle et le fichier sont ceux
			// d'avant, au bit. Avant : if (mCfg.enableCache && !mDeferredWrite && !demi29) -- le cache etait saute sous
			// la variable.
			hash = IBLHalfKey(hash, half29);
			hash = IBLTableKey(hash, mTracerBrdfTable); // sans la table du traceur : la cle d'avant
			if (mCfg.enableCache && !mDeferredWrite && !clouds.active) { // pas de cache disque pour un ciel de fond, ni couvert
				auto path = IBLCachePath(mCfg.cacheDir, hash);
				if (TryLoadIBLCache(path, hash, mDevice, mBrdfLUT, mIrradiance, mPrefilter, irrSize, prefSize, prefMips,
									lutSize, (uint32)texelBytes29)) {
					NkPrintfOutput("[environnement] ciel procedural %.1f ms (Hosek %.1f, cube %.1f, cache LU %.1f)\n",
								   (NkChrono::Now() - tC0).ToMilliseconds(), (tC1 - tC0).ToMilliseconds(),
								   (tC2 - tC1).ToMilliseconds(), (NkChrono::Now() - tC2).ToMilliseconds());
					return; // charge depuis cache : aucun calcul CPU
				}
			}
			tC3 = NkChrono::Now();

			// ── BRDF LUT ────────────────────────────────────────────────────────
			// 32 samples suffisent pour un gradient sky sans hautes frequences.
			// (rendu-tr-socle, A1) etait lutSize * lutSize * 2 : 4 octets par texel (RG16F) sous le contrat demi
			const uint32 lutBytes = NkLutBytesFor(mDevice);
			std::vector<uint8_t> lutData(lutSize * lutSize * lutBytes);
			// (18/11/2026) la LUT ne depend pas du ciel : deja ecrite a cette taille, elle n'est ni recalculee ni
			// reecrite (ses octets sont gardes pour le cache disque) ; NK_IBL_SYNCHRONE=1 la recalcule (contre-epreuve)
			static const bool sLutEveryTime = getenv("NK_IBL_SYNCHRONE") != nullptr;
			// const bool keptLut = !sLutEveryTime && mLutFaite && mLutSize == lutSize && mKeptLut.Size() ==
			// lutData.size(); la table gardee doit etre celle qu'on demande (la table du traceur ou celle d'avant)
			const bool keptLut = !sLutEveryTime && mLutFaite && mLutSize == lutSize &&
								   mKeptLut.Size() == lutData.size() && mTracerKeptLut == mTracerBrdfTable;
			if (keptLut)
				memory::NkMemCopy(lutData.data(), mKeptLut.Data(), mKeptLut.Size());
			if (mBrdfLUT.IsValid() && !keptLut && mTracerBrdfTable) {
				// la table du traceur (SetTracerBrdfTable)
				if (lutBytes == 4u) // (rendu-tr-socle, A1) RG16F, 1024 echantillons
					FillHalfBrdfTable(reinterpret_cast<uint16 *>(lutData.data()), lutSize, true, pool);
				else
					FillTracerBrdfTable(lutData.data(), lutSize, pool);
				VidangerLut(lutData.data(), lutData.size());
				WriteIBL(mBrdfLUT, lutData.data(), lutSize, lutSize, 0, 0, lutData.size(), true);
				mKeptLut.Resize(lutData.size());
				memory::NkMemCopy(mKeptLut.Data(), lutData.data(), lutData.size());
				mLutSize = lutSize;
				mLutFaite = true;
				mTracerKeptLut = true;
			} else if (mBrdfLUT.IsValid() && !keptLut && lutBytes == 4u) {
				// (rendu-tr-socle, A1 + D2) la table par defaut en RG16F, 1024 echantillons (FillHalfBrdfTable)
				FillHalfBrdfTable(reinterpret_cast<uint16 *>(lutData.data()), lutSize, false, pool);
				VidangerLut(lutData.data(), lutData.size());
				WriteIBL(mBrdfLUT, lutData.data(), lutSize, lutSize, 0, 0, lutData.size(), true);
				mKeptLut.Resize(lutData.size());
				memory::NkMemCopy(mKeptLut.Data(), lutData.data(), lutData.size());
				mLutSize = lutSize;
				mLutFaite = true;
				mTracerKeptLut = false;
			} else if (mBrdfLUT.IsValid() && !keptLut) {
				const uint32 N = 32;
				pool.ParallelFor(
					lutSize,
					[&](nk_size yi) {
						uint32 y = (uint32)yi;
						float roughness = (float(y) + 0.5f) / float(lutSize);
						for (uint32 x = 0; x < lutSize; x++) {
							float NoV = (float(x) + 0.5f) / float(lutSize);
							float A = 0.f, B = 0.f;
							IntegrateBRDF(NoV, roughness, N, A, B);
							uint32 idx = (y * lutSize + x) * 2;
							lutData[idx + 0] = uint8_t(NkClamp(A, 0.f, 1.f) * 255.f);
							lutData[idx + 1] = uint8_t(NkClamp(B, 0.f, 1.f) * 255.f);
						}
					},
					/*grainSize=*/8);
				pool.Join();
				WriteIBL(mBrdfLUT, lutData.data(), lutSize, lutSize, 0, 0, lutData.size(), true);
				mKeptLut.Resize(lutData.size());
				memory::NkMemCopy(mKeptLut.Data(), lutData.data(), lutData.size());
				mLutSize = lutSize;
				mLutFaite = true;
				mTracerKeptLut = false; //
			}
			tC4 = NkChrono::Now();

			// ── Irradiance convolution ──────────────────────────────────────────
			// 4 strates × 16 azimuts = 64 samples : suffisant pour ciel gradient.
			std::vector<std::vector<uint8_t>> irrData(6);
			if (mIrradiance.IsValid()) {
				auto irrFaceWork = [&](uint32 face) {
					auto &buf = irrData[face];
					buf.assign(irrSize * irrSize * texelBytes29, 0);
					const float kPI = 3.14159265358979f;
					const uint32 nTheta = 4;
					const uint32 nPhi = 16;
					const float dTheta = 0.5f * kPI / float(nTheta);
					const float dPhi = 2.0f * kPI / float(nPhi);

					for (uint32 y = 0; y < irrSize; y++) {
						for (uint32 x = 0; x < irrSize; x++) {
							float u = ((float)x + 0.5f) / (float)irrSize * 2.f - 1.f;
							float v = ((float)y + 0.5f) / (float)irrSize * 2.f - 1.f;
							float Nx, Ny, Nz;
							CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
							float Tx, Ty, Tz, Bx, By, Bz;
							BuildTBN(Nx, Ny, Nz, Tx, Ty, Tz, Bx, By, Bz);
							float Cx = 0.f, Cy = 0.f, Cz = 0.f;
							uint32 nSamp = 0;
							for (uint32 ti = 0; ti < nTheta; ti++) {
								float theta = (float(ti) + 0.5f) * dTheta;
								float sT = math::NkSin(theta), cT = math::NkCos(theta);
								for (uint32 pi = 0; pi < nPhi; pi++) {
									float phi = (float(pi) + 0.5f) * dPhi;
									float sP = math::NkSin(phi), cP = math::NkCos(phi);
									float lx = sT * cP, ly = sT * sP, lz = cT;
									float Wx = Tx * lx + Bx * ly + Nx * lz;
									float Wy = Ty * lx + By * ly + Ny * lz;
									float Wz = Tz * lx + Bz * ly + Nz * lz;
									NkVec3f s = SampleSkyModel(Wx, Wy, Wz, P);
									float w = cT * sT;
									Cx += s.x * w;
									Cy += s.y * w;
									Cz += s.z * w;
									nSamp++;
								}
							}
							float scale = kPI / float(nSamp);
							Cx *= scale;
							Cy *= scale;
							Cz *= scale;
							// octets bornes (au bit, l'expression d'avant) ou demi-flottants sans borne
							NkIBLWriteTexel(buf.data(), (usize)y * irrSize + x, Cx, Cy, Cz, ech, half29);
						}
					}
				};
				pool.ParallelFor(
					6,
					[&](nk_size f) {
						// Une face du cube par tâche.
						irrFaceWork((uint32)f);
					},
					1);
				pool.Join();
				for (uint32 f = 0; f < 6; f++)
					WriteIBL(mIrradiance, irrData[f].data(), irrSize, irrSize, 0, f, irrData[f].size(), false);
				// (03/12/2026) le temoin de l'ecretage : les canaux d'irradiance satures (255)
				// en demi-flottants : le maximum stocke (x 1 / ech, en unites du ciel), rien n'est ecrete
				int32 satures = 0, channels = 0;
				float32 maxHalf29 = 0.f;
				for (uint32 f = 0; f < 6; f++)
					for (usize i = 0; i + 3 < irrData[f].size() / (texelBytes29 / 4u); i += 4) {
						for (usize c = 0; c < 3; ++c) {
							if (half29)
								maxHalf29 = math::NkMax(maxHalf29, NkIBLHalfToFloat(reinterpret_cast<const uint16 *>(
																	   irrData[f].data())[i + c]));
							else
								satures += irrData[f][i + c] == 255 ? 1 : 0;
						}
						channels += 3;
					}
				if (half29)
					NkPrintfOutput(
						"[environnement] IBL : echelle de stockage %.6f ; irradiance en demi-flottants : maximum %.4f "
						"(x 1/ech = %.3f) sur %d canaux, aucun ecretage\n",
						(double)ech, (double)maxHalf29, (double)(maxHalf29 / ech), (int)channels);
				else
					NkPrintfOutput("[environnement] IBL : echelle de stockage %.6f ; irradiance : %d canal(aux) "
								   "ecrete(s) sur %d\n",
								   (double)ech, (int)satures, (int)channels);
			}

			tC5 = NkChrono::Now();
			// ── Prefilter GGX par mip ───────────────────────────────────────────
			// 16 samples : qualite correcte pour ciel sans hautes frequences.
			std::vector<std::vector<std::vector<uint8_t>>> prefData(prefMips, std::vector<std::vector<uint8_t>>(6));
			if (mPrefilter.IsValid()) {
				const uint32 numSamples = 16;
				for (uint32 mip = 0; mip < prefMips; mip++) {
					uint32 mipSize = prefSize >> mip;
					if (mipSize < 1)
						mipSize = 1;
					float roughness = (prefMips > 1) ? float(mip) / float(prefMips - 1) : 0.f;
					auto &mipBufs = prefData[mip];

					auto prefFaceWork = [&](uint32 face) {
						auto &buf = mipBufs[face];
						buf.assign(mipSize * mipSize * texelBytes29, 0); // 8 octets en demi-flottants
						for (uint32 y = 0; y < mipSize; y++) {
							for (uint32 x = 0; x < mipSize; x++) {
								float u = ((float)x + 0.5f) / (float)mipSize * 2.f - 1.f;
								float v = ((float)y + 0.5f) / (float)mipSize * 2.f - 1.f;
								float Nx, Ny, Nz;
								CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
								float Vx = Nx, Vy = Ny, Vz = Nz;
								if (roughness < 1e-3f) {
									NkVec3f s = SampleSkyModel(Nx, Ny, Nz, P);
									NkIBLWriteTexel(buf.data(), (usize)y * mipSize + x, s.x, s.y, s.z, ech, half29);
									continue;
								}
								float Cx = 0.f, Cy = 0.f, Cz = 0.f, sumW = 0.f;
								for (uint32 i = 0; i < numSamples; i++) {
									float xiX, xiY;
									Hammersley(i, numSamples, xiX, xiY);
									float Hx, Hy, Hz;
									ImportanceSampleGGX(xiX, xiY, roughness, Nx, Ny, Nz, Hx, Hy, Hz);
									float VoH = Vx * Hx + Vy * Hy + Vz * Hz;
									float Lx = 2.f * VoH * Hx - Vx;
									float Ly = 2.f * VoH * Hy - Vy;
									float Lz = 2.f * VoH * Hz - Vz;
									float NoL = math::NkMax(Nx * Lx + Ny * Ly + Nz * Lz, 0.f);
									if (NoL > 0.f) {
										NkVec3f s = SampleSkyModel(Lx, Ly, Lz, P);
										Cx += s.x * NoL;
										Cy += s.y * NoL;
										Cz += s.z * NoL;
										sumW += NoL;
									}
								}
								float inv = (sumW > 1e-6f) ? 1.f / sumW : 0.f;
								Cx *= inv;
								Cy *= inv;
								Cz *= inv;
								NkIBLWriteTexel(buf.data(), (usize)y * mipSize + x, Cx, Cy, Cz, ech, half29); //
							}
						}
					};
					pool.ParallelFor(
						6,
						[&](nk_size f) {
							// Une face du cube par tâche.
							prefFaceWork((uint32)f);
						},
						1);
					pool.Join();
					for (uint32 f = 0; f < 6; f++)
						WriteIBL(mPrefilter, mipBufs[f].data(), mipSize, mipSize, mip, f, mipBufs[f].size(), false);
				}
			}
			tC6 = NkChrono::Now();

			// ── Sauvegarde du cache pour les prochains lancements ───────────────
			// pas de cache disque en demi-flottants (son format est en octets RGBA8)
			// il les accepte desormais (cle et en-tete distincts) ; avant : ... && !demi29)
			if (mCfg.enableCache && !mDeferredWrite && !clouds.active) { // un fichier par soleil : pas pour un ciel de fond
				auto path = IBLCachePath(mCfg.cacheDir, hash);
				SaveIBLCache(path, hash, irrSize, prefSize, prefMips, lutSize, lutData.data(), irrData, prefData,
							 (uint32)texelBytes29);
			}
			NkPrintfOutput("[environnement] ciel procedural %.1f ms (Hosek %.1f, cube %.1f, cache %.1f, LUT BRDF %.1f, "
						   "irradiance %.1f, "
						   "prefiltre %.1f, sauvegarde %.1f)\n",
						   (NkChrono::Now() - tC0).ToMilliseconds(), (tC1 - tC0).ToMilliseconds(),
						   (tC2 - tC1).ToMilliseconds(), (tC3 - tC2).ToMilliseconds(), (tC4 - tC3).ToMilliseconds(),
						   (tC5 - tC4).ToMilliseconds(), (tC6 - tC5).ToMilliseconds(),
						   (NkChrono::Now() - tC6).ToMilliseconds());
		}

		// ── Phase N v0 : LoadFromHDR ────────────────────────────────────────
		// Charge un .hdr equirect 360 et l'utilise comme source pour les
		// convolutions irradiance + prefilter. CPU-side (future v1 = compute
		// shader GPU). Hash de cache = path + tailles config (pas le mtime
		// pour cette v0 : clear cache manuel si on swap le .hdr).
		bool NkEnvironmentSystem::LoadFromHDR(const NkString &path) {
			// (08/12/2026) REPLI EXPLICITE : sous NK_IBL_DEMI_FLOTTANT=1 les cubes sont en RGBA16F, et ce
			// chemin (octets RGBA8, noyaux GPU, cache disque) n'est pas converti : il refuse au lieu d'ecrire des
			// octets dans des demi-flottants (un faux signal). La variable ne vise que le ciel procedural. (08/12/2026)
			// le refus est REMPLACE (garde en commentaire) : sous la variable, ce chemin stocke la RADIANCE BRUTE
			// lineaire, sans Reinhard, comme le traceur lit son ciel (table float32 lineaire lue telle quelle,
			// NkPathTracerCore.cpp) ; le noyau GPU (octets Reinhard) est evite ; le cache a sa cle demi. Sans la
			// variable, rien ne change au bit (les expressions d'avant, a l'identique). if (NkIBLHalfFor(mDevice)) {
			// 	NkPrintfOutput("[environnement] NK_IBL_DEMI_FLOTTANT : LoadFromHDR '%s' REFUSE (chemin en octets non
			// converti)\n", 				   path.CStr()); 	return false;
			// }
			const bool halfHdr = NkIBLHalfFor(mDevice);
			if (halfHdr)
				NkPrintfOutput("[environnement] LoadFromHDR en demi (radiance brute) : '%s'\n", path.CStr());
			if (!mDevice)
				return false;
			mLastSkyKnown = false;
			mClouds.active = false;
			NkSceneCloudLight() = NkCloudSceneLight{};
			WaitIBL(true); // une image HDR remplace le ciel de fond (et celui qui attendait)
			if (path.Empty()) {
				logger.Warnf("[NkEnvironmentSystem] LoadFromHDR : path vide\n");
				return false;
			}

			// Lire les bytes du fichier
			auto bytes = NkFile::ReadAllBytes(path.CStr());
			if (bytes.Empty()) {
				logger.Warnf("[NkEnvironmentSystem] LoadFromHDR : impossible de lire '%s'\n", path.CStr());
				return false;
			}

			// Decode HDR (Radiance RGBE) -> NkImage RGB96F
			// NkImage est un TYPE VALEUR : `hdr` possede ses pixels et les libere
			// toute seule a la sortie de la fonction, y compris sur les retours
			// anticipes ci-dessous. L'echec se lit sur IsValid(), plus sur nullptr.
			NkImage hdr = NkHDRCodec::Decode(bytes.Data(), bytes.Size());
			if (!hdr.IsValid()) {
				logger.Warnf("[NkEnvironmentSystem] LoadFromHDR : decode HDR echoue '%s'\n", path.CStr());
				return false;
			}
			if (!hdr.IsHDR()) {
				logger.Warnf("[NkEnvironmentSystem] LoadFromHDR : format non-HDR '%s' (format=%d)\n", path.CStr(),
							 (int)hdr.Format());
				return false;
			}
			logger.Infof("[NkEnvironmentSystem] LoadFromHDR : '%s' (%dx%d, %s)\n", path.CStr(), hdr.Width(),
						 hdr.Height(),
						 hdr.Format() == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F ? "RGB96F" : "RGBA128F");

			const uint32 irrSize = mCfg.irradianceSize > 0 ? mCfg.irradianceSize : 32;
			const uint32 prefSize = mCfg.prefilterSize > 0 ? mCfg.prefilterSize : 128;
			const uint32 prefMips = mCfg.prefilterMips > 0 ? mCfg.prefilterMips : 5;
			const uint32 lutSize = mCfg.brdfLUTSize > 0 ? mCfg.brdfLUTSize : 256;

			// ── Cache disque : hash sur path + tailles (pas le contenu) ─────
			// Suffit pour eviter de re-calculer si on relance avec le meme
			// HDR + memes tailles. Pour invalider, clear le fichier manuellement.
			uint32 hash = 0x811c9dc5u;
			auto mix = [&](uint32 v) {
				// Mélange la valeur dans l'empreinte.
				hash = (hash ^ v) * 0x01000193u;
			};
			for (uint32 i = 0; i < path.Size(); ++i)
				mix((uint32)(uint8)path[i]);
			mix(irrSize);
			mix(prefSize);
			mix(prefMips);
			mix(lutSize);
			mix(kIBLVersion);
			mix(0x48445201u);							 // marker "HDR1" pour ne pas collisionner avec LoadProcedural
			hash = IBLHalfKey(hash, halfHdr);			 // sans la variable : la cle d'avant
			hash = IBLTableKey(hash, mTracerBrdfTable);	 // sans la table du traceur : la cle d'avant
			const uint32 texelBytes = halfHdr ? 8u : 4u; // RGBA16F sous la variable, RGBA8 sinon

			auto &pool = ::nkentseu::threading::NkThreadPool::GetGlobal();

			// ── Phase N v1 : skybox cubemap HDR brut (sans Reinhard) ────────
			// Genere TOUJOURS (avant le cache check IBL) car ce cubemap n'est
			// pas serialise dans nk_ibl_*.bin (regeneration ~10ms, negligeable).
			// Mirror direct du HDR equirect sur les 6 faces du cube en RGBA32F.
			if (mSkyEnvCube.IsValid()) {
				std::vector<std::vector<float>> skyData(6);
				auto skyFaceWork = [&](uint32 face) {
					auto &buf = skyData[face];
					buf.assign(prefSize * prefSize * 4, 0.f);
					for (uint32 y = 0; y < prefSize; y++) {
						for (uint32 x = 0; x < prefSize; x++) {
							float u = ((float)x + 0.5f) / (float)prefSize * 2.f - 1.f;
							float v = ((float)y + 0.5f) / (float)prefSize * 2.f - 1.f;
							float Nx, Ny, Nz;
							CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
							NkVec3f s = SampleEquirect(Nx, Ny, Nz, hdr);
							uint32 idx = (y * prefSize + x) * 4;
							buf[idx + 0] = s.x;
							buf[idx + 1] = s.y;
							buf[idx + 2] = s.z;
							buf[idx + 3] = 1.f;
						}
					}
				};
				pool.ParallelFor(
					6,
					[&](nk_size f) {
						// Une face du cube par tâche.
						skyFaceWork((uint32)f);
					},
					1);
				pool.Join();
				for (uint32 f = 0; f < 6; f++)
					mDevice->WriteTextureRegion(mSkyEnvCube, skyData[f].data(), 0, 0, 0, prefSize, prefSize, 1, 0, f);
			}

			// (14/12/2026, rendu-tr-socle, A1 : deux encodages meles) UN HDR ECRIT SES CUBES SANS ECHELLE DE STOCKAGE,
			// qu'ils viennent du calcul ou du cache disque. La remise a 1 ne se faisait qu'apres l'irradiance calculee
			// : un HDR lu du cache gardait l'echelle du ciel de Hosek d'avant (0,0417 pour un soleil de force 6), et le
			// temps reel multipliait son IBL par 24 (mesure M1, ETAT_rendu-tr-socle : spheres a plus de 7 sous un ciel
			// de 1). La remise a 1 plus bas est gardee. NK_HDR_ECHELLE_AVANT=1 : le defaut d'avant (la contre-epreuve).
			{
				static const bool sScaleBefore = env::GetEnvVar("NK_HDR_ECHELLE_AVANT") != nullptr;
				if (!sScaleBefore)
					mStorageScale = 1.f;
			}
			if (mCfg.enableCache) {
				auto cpath = IBLCachePath(mCfg.cacheDir, hash);
				// 4 octets par texel : sous NK_IBL_DEMI_FLOTTANT=1 ce chemin refuse plus haut (repli de -29)
				// le refus est leve : 8 octets par texel sous la variable (texelBytes)
				if (TryLoadIBLCache(cpath, hash, mDevice, mBrdfLUT, mIrradiance, mPrefilter, irrSize, prefSize,
									prefMips, lutSize, texelBytes)) {
					// `hdr` se libere toute seule en sortant de la portee.
					return true;
				}
			}

			// ── BRDF LUT (identique a LoadProcedural : universel) ───────────
			// (rendu-tr-socle, A1) etait lutSize * lutSize * 2 : 4 octets par texel (RG16F) sous le contrat demi
			const uint32 lutBytes = NkLutBytesFor(mDevice);
			std::vector<uint8_t> lutData(lutSize * lutSize * lutBytes);
			// (rendu-tr-socle, A1 + D2) sous le contrat demi : la table gardee si elle est la (elle ne depend pas du
			// ciel), sinon FillHalfBrdfTable (1024 echantillons, RG16F), gardee a son tour. Le contrat d'avant
			// (NK_IBL_OCTETS=1) la recalcule comme avant, au bit et au meme cout (les deux branches d'apres).
			const bool keptLutHdr = lutBytes == 4u && mBrdfLUT.IsValid() && mLutFaite && mLutSize == lutSize &&
									  mKeptLut.Size() == lutData.size() && mTracerKeptLut == mTracerBrdfTable;
			if (keptLutHdr) {
				memory::NkMemCopy(lutData.data(), mKeptLut.Data(), mKeptLut.Size());
				mDevice->WriteTexture(mBrdfLUT, lutData.data());
			} else if (mBrdfLUT.IsValid() && lutBytes == 4u) {
				FillHalfBrdfTable(reinterpret_cast<uint16 *>(lutData.data()), lutSize, mTracerBrdfTable, pool);
				VidangerLut(lutData.data(), lutData.size());
				mDevice->WriteTexture(mBrdfLUT, lutData.data());
				mKeptLut.Resize(lutData.size());
				memory::NkMemCopy(mKeptLut.Data(), lutData.data(), lutData.size());
				mLutSize = lutSize;
				mLutFaite = true;
				mTracerKeptLut = mTracerBrdfTable;
			} else if (mBrdfLUT.IsValid() && mTracerBrdfTable) {
				// la table du traceur (SetTracerBrdfTable)
				FillTracerBrdfTable(lutData.data(), lutSize, pool);
				mDevice->WriteTexture(mBrdfLUT, lutData.data());
			} else if (mBrdfLUT.IsValid()) {
				const uint32 N = 32;
				pool.ParallelFor(
					lutSize,
					[&](nk_size yi) {
						uint32 y = (uint32)yi;
						float roughness = (float(y) + 0.5f) / float(lutSize);
						for (uint32 x = 0; x < lutSize; x++) {
							float NoV = (float(x) + 0.5f) / float(lutSize);
							float A = 0.f, B = 0.f;
							IntegrateBRDF(NoV, roughness, N, A, B);
							uint32 idx = (y * lutSize + x) * 2;
							lutData[idx + 0] = uint8_t(NkClamp(A, 0.f, 1.f) * 255.f);
							lutData[idx + 1] = uint8_t(NkClamp(B, 0.f, 1.f) * 255.f);
						}
					},
					/*grainSize=*/8);
				pool.Join();
				mDevice->WriteTexture(mBrdfLUT, lutData.data());
			}

			// ── Phase N v1 : convolutions sur GPU (compute) ─────────────────
			// Remplit les MÊMES buffers que le chemin CPU (packing RGBA8
			// identique) → upload et cache disque inchangés. Sur le moindre
			// échec (backend sans compute, kernel KO), gpuDone reste false et
			// les blocs CPU ci-dessous s'exécutent comme avant.
			std::vector<std::vector<uint8_t>> irrData(6);
			std::vector<std::vector<std::vector<uint8_t>>> prefData(prefMips, std::vector<std::vector<uint8_t>>(6));
			bool gpuDone = false;

			const char *envGpu = std::getenv("NK_IBL_GPU");
			// DX11 : NK_IBL_VERIFY montre maxDiff=175/255 sur ~0.8% des texels
			// (fxc cs_5_0 ; GL/VK/DX12 sont a 5/255 pres) : comme le resultat
			// alimente le cache disque, DX11 reste sur le CPU par defaut.
			// NK_IBL_GPU=1 force le GPU (debug), NK_IBL_GPU=0 force le CPU.
			const bool dx11 = mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_DX11;
			const bool envForceOn = envGpu != nullptr && envGpu[0] == '1';
			const bool envForceOff = envGpu != nullptr && envGpu[0] == '0';
			// && !halfHdr : le noyau NkIBLCompute sort des octets Reinhard ; sous la variable, le CPU
			const bool wantGpu = mCfg.gpuConvolution && !envForceOff && (!dx11 || envForceOn) &&
								 mIrradiance.IsValid() && mPrefilter.IsValid() && !halfHdr;
			if (wantGpu) {
				const float64 tGpu0 = ::nkentseu::NkChrono::Now().nanoseconds;

				// Equirect → RGBA float32 contigu (SSBO source du kernel).
				const uint32 hw = (uint32)hdr.Width();
				const uint32 hh = (uint32)hdr.Height();
				const NkImagePixelFormat hfmt = hdr.Format();
				std::vector<float> rgba((size_t)hw * hh * 4, 0.f);
				for (uint32 yy = 0; yy < hh; ++yy) {
					const uint8 *row = hdr.RowPtr((int32)yy);
					float *dst = rgba.data() + (size_t)yy * hw * 4;
					if (hfmt == NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F) {
						const float *s = (const float *)row;
						for (uint32 xx = 0; xx < hw; ++xx) {
							dst[xx * 4 + 0] = s[xx * 3 + 0];
							dst[xx * 4 + 1] = s[xx * 3 + 1];
							dst[xx * 4 + 2] = s[xx * 3 + 2];
							dst[xx * 4 + 3] = 1.f;
						}
					} else { // NK_ImagePixelFormat_RGBA128_F (garanti par le check format plus haut)
						std::memcpy(dst, row, (size_t)hw * 4 * sizeof(float));
					}
				}

				NkIBLCompute gpu;
				const bool gpuInit = gpu.Init(mDevice);
				const float64 tCompile = ::nkentseu::NkChrono::Now().nanoseconds;
				if (gpuInit && gpu.UploadHDR(rgba.data(), hw, hh)) {
					bool ok = true;

					uint8_t *irrPtr[6];
					for (uint32 f = 0; f < 6; ++f) {
						irrData[f].assign((size_t)irrSize * irrSize * 4, 0);
						irrPtr[f] = irrData[f].data();
					}
					ok = gpu.ConvolveIrradiance(irrSize, irrPtr);

					for (uint32 mip = 0; ok && mip < prefMips; ++mip) {
						uint32 mipSize = prefSize >> mip;
						if (mipSize < 1)
							mipSize = 1;
						const float roughness = (prefMips > 1) ? float(mip) / float(prefMips - 1) : 0.f;
						uint8_t *prefPtr[6];
						for (uint32 f = 0; f < 6; ++f) {
							prefData[mip][f].assign((size_t)mipSize * mipSize * 4, 0);
							prefPtr[f] = prefData[mip][f].data();
						}
						ok = gpu.PrefilterMip(mipSize, roughness, /*numSamples=*/32, prefPtr);
					}

					if (ok) {
						gpuDone = true;
						const float64 now = ::nkentseu::NkChrono::Now().nanoseconds;
						const float64 compileMs = (tCompile - tGpu0) / 1.0e6;
						const float64 convMs = (now - tCompile) / 1.0e6;
						logger.Infof("[IBL] Convolutions GPU : %.1f ms (compile kernels %.1f ms one-shot + "
									 "convolution %.1f ms) — irr %ux%u + prefilter %ux%u x%u mips\n",
									 compileMs + convMs, compileMs, convMs, irrSize, irrSize, prefSize, prefSize,
									 prefMips);
					} else {
						logger.Warnf("[IBL] Convolution GPU echouee — fallback CPU\n");
					}
				}
			}

			// NK_IBL_VERIFY=1 : garde une copie du resultat GPU, force le
			// recalcul CPU ci-dessous, puis loggue l'ecart max (validation
			// numerique headless, backend par backend).
			std::vector<std::vector<uint8_t>> irrGpuCopy;
			std::vector<std::vector<std::vector<uint8_t>>> prefGpuCopy;
			const char *envVerify = std::getenv("NK_IBL_VERIFY");
			const bool verify = gpuDone && envVerify != nullptr && envVerify[0] == '1';
			if (verify) {
				irrGpuCopy = irrData;
				prefGpuCopy = prefData;
				gpuDone = false; // ré-exécute le CPU dans irrData/prefData
			}

			// ── Irradiance convolution (CPU, fallback / verify) ─────────────
			// Lambert weighted hemisphere, 4 strates × 16 azimuts = 64 samples
			const float64 tCpu0 = ::nkentseu::NkChrono::Now().nanoseconds;
			if (mIrradiance.IsValid() && !gpuDone) {
				auto irrFaceWork = [&](uint32 face) {
					auto &buf = irrData[face];
					buf.assign(irrSize * irrSize * texelBytes, 0); // 4 sans la variable
					const float kPI = 3.14159265358979f;
					const uint32 nTheta = 4;
					const uint32 nPhi = 16;
					const float dTheta = 0.5f * kPI / float(nTheta);
					const float dPhi = 2.0f * kPI / float(nPhi);
					for (uint32 y = 0; y < irrSize; y++) {
						for (uint32 x = 0; x < irrSize; x++) {
							float u = ((float)x + 0.5f) / (float)irrSize * 2.f - 1.f;
							float v = ((float)y + 0.5f) / (float)irrSize * 2.f - 1.f;
							float Nx, Ny, Nz;
							CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
							float Tx, Ty, Tz, Bx, By, Bz;
							BuildTBN(Nx, Ny, Nz, Tx, Ty, Tz, Bx, By, Bz);
							float Cx = 0.f, Cy = 0.f, Cz = 0.f;
							uint32 nSamp = 0;
							for (uint32 ti = 0; ti < nTheta; ti++) {
								float theta = (float(ti) + 0.5f) * dTheta;
								float sT = math::NkSin(theta), cT = math::NkCos(theta);
								for (uint32 pi = 0; pi < nPhi; pi++) {
									float phi = (float(pi) + 0.5f) * dPhi;
									float sP = math::NkSin(phi), cP = math::NkCos(phi);
									float lx = sT * cP, ly = sT * sP, lz = cT;
									float Wx = Tx * lx + Bx * ly + Nx * lz;
									float Wy = Ty * lx + By * ly + Ny * lz;
									float Wz = Tz * lx + Bz * ly + Nz * lz;
									NkVec3f s = SampleEquirect(Wx, Wy, Wz, hdr);
									float w = cT * sT;
									Cx += s.x * w;
									Cy += s.y * w;
									Cz += s.z * w;
									nSamp++;
								}
							}
							float scale = kPI / float(nSamp);
							Cx *= scale;
							Cy *= scale;
							Cz *= scale;
							if (halfHdr) { // la radiance brute, sans Reinhard
								NkIBLWriteTexel(buf.data(), (usize)y * irrSize + x, NkIBLClampHalf(Cx),
												NkIBLClampHalf(Cy), NkIBLClampHalf(Cz), 1.f, true);
								continue;
							}
							// Clamp + tonemap simple Reinhard pour eviter saturation
							// (HDR vrai a des valeurs > 1.0 qui clamperaient en blanc).
							Cx = Cx / (1.f + Cx);
							Cy = Cy / (1.f + Cy);
							Cz = Cz / (1.f + Cz);
							uint32 idx = (y * irrSize + x) * 4;
							buf[idx + 0] = (uint8_t)(NkClamp(Cx, 0.f, 1.f) * 255.f);
							buf[idx + 1] = (uint8_t)(NkClamp(Cy, 0.f, 1.f) * 255.f);
							buf[idx + 2] = (uint8_t)(NkClamp(Cz, 0.f, 1.f) * 255.f);
							buf[idx + 3] = 255;
						}
					}
				};
				pool.ParallelFor(
					6,
					[&](nk_size f) {
						// Une face du cube par tâche.
						irrFaceWork((uint32)f);
					},
					1);
				pool.Join();
			}
			if (mIrradiance.IsValid()) {
				for (uint32 f = 0; f < 6; f++)
					mDevice->WriteTextureRegion(mIrradiance, irrData[f].data(), 0, 0, 0, irrSize, irrSize, 1, 0, f);
			}
			mStorageScale = 1.f; // (03/12/2026) un HDR ecrit ses cubes sans echelle de stockage

			// ── Prefilter GGX par mip (CPU, fallback / verify) ──────────────
			// 32 samples : qualite correcte pour HDR a hautes frequences (vs
			// 16 pour gradient procedural). Garde le mip 0 mirror du HDR.
			if (mPrefilter.IsValid() && !gpuDone) {
				const uint32 numSamples = 32;
				for (uint32 mip = 0; mip < prefMips; mip++) {
					uint32 mipSize = prefSize >> mip;
					if (mipSize < 1)
						mipSize = 1;
					float roughness = (prefMips > 1) ? float(mip) / float(prefMips - 1) : 0.f;
					auto &mipBufs = prefData[mip];

					auto prefFaceWork = [&](uint32 face) {
						auto &buf = mipBufs[face];
						buf.assign(mipSize * mipSize * texelBytes, 0); // 4 sans la variable
						for (uint32 y = 0; y < mipSize; y++) {
							for (uint32 x = 0; x < mipSize; x++) {
								float u = ((float)x + 0.5f) / (float)mipSize * 2.f - 1.f;
								float v = ((float)y + 0.5f) / (float)mipSize * 2.f - 1.f;
								float Nx, Ny, Nz;
								CubemapFaceUVToDir(face, u, v, Nx, Ny, Nz);
								float Vx = Nx, Vy = Ny, Vz = Nz;
								if (roughness < 1e-3f) {
									NkVec3f s = SampleEquirect(Nx, Ny, Nz, hdr);
									if (halfHdr) { // la radiance brute, sans Reinhard
										NkIBLWriteTexel(buf.data(), (usize)y * mipSize + x, NkIBLClampHalf(s.x),
														NkIBLClampHalf(s.y), NkIBLClampHalf(s.z), 1.f, true);
										continue;
									}
									s.x = s.x / (1.f + s.x);
									s.y = s.y / (1.f + s.y);
									s.z = s.z / (1.f + s.z);
									uint32 idx = (y * mipSize + x) * 4;
									buf[idx + 0] = (uint8_t)(NkClamp(s.x, 0.f, 1.f) * 255.f);
									buf[idx + 1] = (uint8_t)(NkClamp(s.y, 0.f, 1.f) * 255.f);
									buf[idx + 2] = (uint8_t)(NkClamp(s.z, 0.f, 1.f) * 255.f);
									buf[idx + 3] = 255;
									continue;
								}
								float Cx = 0.f, Cy = 0.f, Cz = 0.f, sumW = 0.f;
								for (uint32 i = 0; i < numSamples; i++) {
									float xiX, xiY;
									Hammersley(i, numSamples, xiX, xiY);
									float Hx, Hy, Hz;
									ImportanceSampleGGX(xiX, xiY, roughness, Nx, Ny, Nz, Hx, Hy, Hz);
									float VoH = Vx * Hx + Vy * Hy + Vz * Hz;
									float Lx = 2.f * VoH * Hx - Vx;
									float Ly = 2.f * VoH * Hy - Vy;
									float Lz = 2.f * VoH * Hz - Vz;
									float NoL = math::NkMax(Nx * Lx + Ny * Ly + Nz * Lz, 0.f);
									if (NoL > 0.f) {
										NkVec3f s = SampleEquirect(Lx, Ly, Lz, hdr);
										Cx += s.x * NoL;
										Cy += s.y * NoL;
										Cz += s.z * NoL;
										sumW += NoL;
									}
								}
								float inv = (sumW > 1e-6f) ? 1.f / sumW : 0.f;
								Cx *= inv;
								Cy *= inv;
								Cz *= inv;
								if (halfHdr) { // la radiance brute, sans Reinhard
									NkIBLWriteTexel(buf.data(), (usize)y * mipSize + x, NkIBLClampHalf(Cx),
													NkIBLClampHalf(Cy), NkIBLClampHalf(Cz), 1.f, true);
									continue;
								}
								// Reinhard tonemap
								Cx = Cx / (1.f + Cx);
								Cy = Cy / (1.f + Cy);
								Cz = Cz / (1.f + Cz);
								uint32 idx = (y * mipSize + x) * 4;
								buf[idx + 0] = (uint8_t)(NkClamp(Cx, 0.f, 1.f) * 255.f);
								buf[idx + 1] = (uint8_t)(NkClamp(Cy, 0.f, 1.f) * 255.f);
								buf[idx + 2] = (uint8_t)(NkClamp(Cz, 0.f, 1.f) * 255.f);
								buf[idx + 3] = 255;
							}
						}
					};
					pool.ParallelFor(
						6,
						[&](nk_size f) {
							// Une face du cube par tâche.
							prefFaceWork((uint32)f);
						},
						1);
					pool.Join();
				}
			}
			if (mPrefilter.IsValid()) {
				for (uint32 mip = 0; mip < prefMips; mip++) {
					uint32 mipSize = prefSize >> mip;
					if (mipSize < 1)
						mipSize = 1;
					for (uint32 f = 0; f < 6; f++)
						mDevice->WriteTextureRegion(mPrefilter, prefData[mip][f].data(), 0, 0, 0, mipSize, mipSize, 1,
													mip, f);
				}
			}

			if (!gpuDone) {
				const float64 cpuMs = (::nkentseu::NkChrono::Now().nanoseconds - tCpu0) / 1.0e6;
				logger.Infof("[IBL] Convolutions CPU : %.1f ms\n", cpuMs);
			}

			// ── NK_IBL_VERIFY=1 : ecart GPU vs CPU (octets RGBA8) ───────────
			if (verify) {
				uint32 maxDiff = 0;
				uint64 nDiff = 0;
				uint64 nTotal = 0;
				auto compare = [&](const std::vector<uint8_t> &a, const std::vector<uint8_t> &b) {
					const size_t n = a.size() < b.size() ? a.size() : b.size();
					for (size_t i = 0; i < n; ++i) {
						const uint32 d = (uint32)(a[i] > b[i] ? a[i] - b[i] : b[i] - a[i]);
						if (d > maxDiff)
							maxDiff = d;
						if (d != 0)
							++nDiff;
						++nTotal;
					}
				};
				for (uint32 f = 0; f < 6; ++f)
					compare(irrGpuCopy[f], irrData[f]);
				for (uint32 mip = 0; mip < prefMips; ++mip)
					for (uint32 f = 0; f < 6; ++f)
						compare(prefGpuCopy[mip][f], prefData[mip][f]);
				logger.Infof("[IBL] VERIFY GPU vs CPU : maxDiff=%u/255, octets differents=%llu/%llu (%.3f%%)\n",
							 maxDiff, (unsigned long long)nDiff, (unsigned long long)nTotal,
							 nTotal ? 100.0 * (float64)nDiff / (float64)nTotal : 0.0);
			}

			// ── Sauvegarde du cache ─────────────────────────────────────────
			// Note v1 : mSkyEnvCube n'est PAS dans le cache (genere avant le
			// cache check, regenere a chaque boot ~10ms negligeable).
			if (mCfg.enableCache) {
				auto cpath = IBLCachePath(mCfg.cacheDir, hash);
				// texelBytes : 8 sous la variable (le refus de -29 est leve), 4 sinon
				SaveIBLCache(cpath, hash, irrSize, prefSize, prefMips, lutSize, lutData.data(), irrData, prefData,
							 texelBytes); // octets : sous la variable ce chemin refuse plus haut
			}

			// `hdr` se libere toute seule en sortant de la portee.
			return true;
		}

		void NkEnvironmentSystem::Shutdown() {
			if (mDeferred) { // le calcul de fond se termine avant que ses textures disparaissent
				if (mDeferred->thread.Joinable())
					mDeferred->thread.Join();
				delete mDeferred;
				mDeferred = nullptr;
			}
			mFirstIBL = false;
			mLutFaite = false;
			if (mLutSampler.IsValid()) {
				mDevice->DestroySampler(mLutSampler);
				mLutSampler = {};
			}
			if (mEnvSampler.IsValid()) {
				mDevice->DestroySampler(mEnvSampler);
				mEnvSampler = {};
			}
			if (mBrdfLUT.IsValid()) {
				mDevice->DestroyTexture(mBrdfLUT);
				mBrdfLUT = {};
			}
			if (mSkyEnvCube.IsValid()) {
				mDevice->DestroyTexture(mSkyEnvCube);
				mSkyEnvCube = {};
			}
			if (mPrefilter.IsValid()) {
				mDevice->DestroyTexture(mPrefilter);
				mPrefilter = {};
			}
			if (mIrradiance.IsValid()) {
				mDevice->DestroyTexture(mIrradiance);
				mIrradiance = {};
			}
		}

	} // namespace renderer
} // namespace nkentseu
