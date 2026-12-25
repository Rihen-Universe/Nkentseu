// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkVoxelAOSystem.cpp — NKRenderer v5.0
// =============================================================================
#include "NkVoxelAOSystem.h"
#include "NKRenderer/Core/NkLoiLumiere.h" // (21/12/2026) une seule loi pour l'image directe et le rebond
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h" // NkSqrt / NkCos (pas de <math.h> : regle projet)
#include "NKTime/NkChrono.h"	// mesure du cout de la re-voxelisation / injection
#include "NKMemory/NkFunction.h" // (09/11/2026) memory::NkSet
#include "NKThreading/NkThreadPool.h" // (18/11/2026, trr8) l'injection en parallele
#include "NKCore/Text/NkOutput.h"		 // (cour-temps-reel-41) NkPrintfOutput : le N de « P » jusqu'au journal
#include "NKPlatform/NkEnv.h"			 // (cour-temps-reel-41) env::GetEnvVar pour NK_VOXEL_COUV_AXES (garde std)
#include <cstring>
#include <cmath>
#include <cstdlib> // getenv / atof (overrides de diagnostic NK_*)

namespace nkentseu {
	namespace renderer {

		NkVoxelAOSystem::~NkVoxelAOSystem() {
			Shutdown();
		}

		bool NkVoxelAOSystem::Init(NkIDevice *device, const NkVoxelAOConfig &cfg) {
			mDevice = device;
			mCfg = cfg;
			mCfgInit = cfg; // (09/11/2026) ResetBounds y revient
			if (!mDevice)
				return false;

			// Crée la texture 3D RGBA8_UNORM (4 bytes / voxel). R = opacity,
			// G/B/A inutilisés. RGBA8 est universellement supporté en sample 3D
			// sur tous les GPU desktop/mobile (vs R8_UNORM 3D qui requiert
			// VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT specifique). Coût mémoire :
			// 64x32x64*4 = 512KB (acceptable).
			NkTextureDesc td = NkTextureDesc::Tex3D(mCfg.resX, mCfg.resY, mCfg.resZ, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
			td.debugName = "VoxelAO";
			mVoxelTex = mDevice->CreateTexture(td);
			if (!mVoxelTex.IsValid()) {
				logger.Errorf("[NkVoxelAOSystem] CreateTexture 3D R8 echec (%ux%ux%u)\n", mCfg.resX, mCfg.resY,
							  mCfg.resZ);
				return false;
			}

			// Sampler linear clamp pour cone tracing (interpolation entre voxels).
			mVoxelSampler = mDevice->CreateSampler(NkSamplerDesc::Clamp());

			// Init clear : remplit le grid avec des zeros (pas d'AO par defaut)
			// afin que le sample retourne 0 et le PBR shader ne soit pas perturbe
			// tant que l'app n'a pas appele Build() avec ses occluders.
			// RGBA8 -> 4 bytes par voxel.
			const uint32 totalVoxels = mCfg.resX * mCfg.resY * mCfg.resZ;
			NkVector<uint8> zeros;
			zeros.Resize(totalVoxels * 4);
			memset(zeros.Data(), 0, totalVoxels * 4);
			mDevice->WriteTexture(mVoxelTex, zeros.Data());

			logger.Info("[NkVoxelAOSystem] Init OK : {0}x{1}x{2} R8 ({3} KB)\n", mCfg.resX, mCfg.resY, mCfg.resZ,
						(mCfg.resX * mCfg.resY * mCfg.resZ) / 1024);
			return true;
		}

		void NkVoxelAOSystem::Shutdown() {
			Attendre();
			if (mVoxelSampler.IsValid()) {
				mDevice->DestroySampler(mVoxelSampler);
				mVoxelSampler = {};
			}
			if (mVoxelTex.IsValid()) {
				mDevice->DestroyTexture(mVoxelTex);
				mVoxelTex = {};
			}
			mOccluders.Clear();
			mDirty = true;
		}

		// (02/12/2026, noge-rendu-7) LA PLAGE DE VOXELS D'UNE BOÎTE, pour une grille donnée : le corps de
		// WorldToVoxelRange DÉPLACÉ ici, statique, pour que VoxeliserOccludeur (et son banc) s'en servent sans grille
		// vivante. L'arithmétique est la même ; `std::floor` devient `math::NkFloor` (règle du dépôt, sans la
		// bibliothèque standard ; les deux rendent l'entier inférieur exact). Ajouts de robustesse, sans effet sur une
		// entrée finie dans une grille non vide : une résolution nulle ou une borne non finie rendent false, et
		// l'indice est borné à +-1e9 avant la conversion en entier.
		static bool PlageVoxels(const NkVoxelAOConfig &cfg, const math::NkVec3f &mn, const math::NkVec3f &mx,
								uint32 &vMinX, uint32 &vMinY, uint32 &vMinZ, uint32 &vMaxX, uint32 &vMaxY,
								uint32 &vMaxZ) noexcept {
			// Map world AABB -> voxel indices [0, res-1].
			math::NkVec3f size = cfg.maxBounds - cfg.minBounds;
			if (size.x <= 1e-5f || size.y <= 1e-5f || size.z <= 1e-5f)
				return false;
			if (cfg.resX == 0u || cfg.resY == 0u || cfg.resZ == 0u)
				return false;
			// fini : x - x vaut 0 ; faux pour l'infini et NaN
			if (!(mn.x - mn.x == 0.f && mn.y - mn.y == 0.f && mn.z - mn.z == 0.f && mx.x - mx.x == 0.f &&
				  mx.y - mx.y == 0.f && mx.z - mx.z == 0.f))
				return false;

			auto toVoxel = [&](float32 worldComp, float32 minB, float32 sizeB, uint32 res) -> int32 {
				float32 t = (worldComp - minB) / sizeB;
				float32 f = math::NkFloor(t * (float32)res);
				if (f > 1e9f)
					f = 1e9f;
				if (f < -1e9f)
					f = -1e9f;
				return (int32)f;
			};

			int32 ix0 = toVoxel(mn.x, cfg.minBounds.x, size.x, cfg.resX);
			int32 iy0 = toVoxel(mn.y, cfg.minBounds.y, size.y, cfg.resY);
			int32 iz0 = toVoxel(mn.z, cfg.minBounds.z, size.z, cfg.resZ);
			int32 ix1 = toVoxel(mx.x, cfg.minBounds.x, size.x, cfg.resX);
			int32 iy1 = toVoxel(mx.y, cfg.minBounds.y, size.y, cfg.resY);
			int32 iz1 = toVoxel(mx.z, cfg.minBounds.z, size.z, cfg.resZ);

			// Clamp aux bornes du voxel grid + reject si totalement hors grid.
			if (ix1 < 0 || iy1 < 0 || iz1 < 0)
				return false;
			if (ix0 >= (int32)cfg.resX || iy0 >= (int32)cfg.resY || iz0 >= (int32)cfg.resZ)
				return false;

			vMinX = (uint32)NkMax(0, ix0);
			vMinY = (uint32)NkMax(0, iy0);
			vMinZ = (uint32)NkMax(0, iz0);
			vMaxX = (uint32)NkMin((int32)cfg.resX - 1, ix1);
			vMaxY = (uint32)NkMin((int32)cfg.resY - 1, iy1);
			vMaxZ = (uint32)NkMin((int32)cfg.resZ - 1, iz1);
			return true;
		}

		bool NkVoxelAOSystem::WorldToVoxelRange(const math::NkVec3f &mn, const math::NkVec3f &mx, uint32 &vMinX,
												uint32 &vMinY, uint32 &vMinZ, uint32 &vMaxX, uint32 &vMaxY,
												uint32 &vMaxZ) const {
			// (02/12/2026, noge-rendu-7) le corps est dans PlageVoxels (ci-dessus), avec la grille de ce système
			return PlageVoxels(mCfg, mn, mx, vMinX, vMinY, vMinZ, vMaxX, vMaxY, vMaxZ);
		}

		// (02/12/2026, noge-rendu-7) voir NkVoxelAOSystem.h
		float32 NkVoxelAOSystem::OpaciteAuPoint(const NkVoxelOccluder &o, const math::NkVec3f &p) noexcept {
			if (!(o.opacity > 0.f))
				return 0.f; // nulle, négative ou NaN
			const float32 op = o.opacity < 1.f ? o.opacity : 1.f;
			if (o.forme != NK_VoxelForme_Ellipsoide) {
				const bool dedans = p.x >= o.minWorld.x && p.x <= o.maxWorld.x && p.y >= o.minWorld.y &&
									p.y <= o.maxWorld.y && p.z >= o.minWorld.z && p.z <= o.maxWorld.z; // faux pour NaN
				return dedans ? op : 0.f;
			}
			const float32 rx = 0.5f * (o.maxWorld.x - o.minWorld.x);
			const float32 ry = 0.5f * (o.maxWorld.y - o.minWorld.y);
			const float32 rz = 0.5f * (o.maxWorld.z - o.minWorld.z);
			if (!(rx > 1e-6f) || !(ry > 1e-6f) || !(rz > 1e-6f))
				return 0.f; // retournée, plate ou NaN
			const float32 dx = (p.x - (o.minWorld.x + rx)) / rx;
			const float32 dy = (p.y - (o.minWorld.y + ry)) / ry;
			const float32 dz = (p.z - (o.minWorld.z + rz)) / rz;
			const float32 r2 = dx * dx + dy * dy + dz * dz;
			if (!(r2 < 1.f))
				return 0.f; // dehors, infini ou NaN
			float32 doux = o.bordDoux;
			if (!(doux > 1e-3f))
				doux = 1e-3f; // nul, négatif ou NaN : un bord net
			if (doux > 1.f)
				doux = 1.f;
			const float32 f = (1.f - math::NkSqrt(r2)) / doux;
			return f < 1.f ? op * f : op;
		}

		// (02/12/2026, noge-rendu-7) voir NkVoxelAOSystem.h. Le corps de la boucle des occludeurs de Build, DÉPLACÉ ici
		// (même arithmétique pour la boîte), plus la forme ellipsoïde.
		uint32 NkVoxelAOSystem::VoxeliserOccludeur(const NkVoxelOccluder &occ, const NkVoxelAOConfig &cfg, uint8 *opacite,
												   uint8 *albedoRGB) noexcept {
			if (opacite == nullptr || albedoRGB == nullptr)
				return 0u;
			uint32 vx0, vy0, vz0, vx1, vy1, vz1;
			if (!PlageVoxels(cfg, occ.minWorld, occ.maxWorld, vx0, vy0, vz0, vx1, vy1, vz1))
				return 0u;
			// un octet depuis [0, 1] : NaN et négatif donnent 0 (NkClamp laissait passer NaN vers la conversion)
			auto octet = [](float32 v) -> uint8 {
				return (uint8)(v >= 0.f ? (v <= 1.f ? v * 255.f : 255.f) : 0.f);
			};
			const uint8 op = octet(occ.opacity);
			const uint8 ar = octet(occ.albedo.x);
			const uint8 ag = octet(occ.albedo.y);
			const uint8 ab = octet(occ.albedo.z);
			const bool ellipsoide = occ.forme == NK_VoxelForme_Ellipsoide;
			const math::NkVec3f taille = cfg.maxBounds - cfg.minBounds;
			uint32 marques = 0u, touches = 0u;
			auto ecrire = [&](uint32 vi, uint8 o) {
				if (o > opacite[vi]) {
					if (opacite[vi] == 0)
						marques++;
					opacite[vi] = o;
					albedoRGB[vi * 3 + 0] = ar;
					albedoRGB[vi * 3 + 1] = ag;
					albedoRGB[vi * 3 + 2] = ab;
				}
			};
			for (uint32 z = vz0; z <= vz1; z++) {
				for (uint32 y = vy0; y <= vy1; y++) {
					uint32 rowStart = (z * cfg.resY + y) * cfg.resX;
					for (uint32 x = vx0; x <= vx1; x++) {
						uint8 o = op;
						if (ellipsoide) {
							const math::NkVec3f c{cfg.minBounds.x + (((float32)x + 0.5f) / (float32)cfg.resX) * taille.x,
												  cfg.minBounds.y + (((float32)y + 0.5f) / (float32)cfg.resY) * taille.y,
												  cfg.minBounds.z + (((float32)z + 0.5f) / (float32)cfg.resZ) * taille.z};
							o = octet(OpaciteAuPoint(occ, c));
							if (o == 0u)
								continue;
							++touches;
						}
						ecrire(rowStart + x, o);
					}
				}
			}
			// l'ellipsoïde plus petit que l'écart des centres : le voxel de son centre, au prorata de son volume
			if (ellipsoide && touches == 0u) {
				const float32 rx = 0.5f * (occ.maxWorld.x - occ.minWorld.x);
				const float32 ry = 0.5f * (occ.maxWorld.y - occ.minWorld.y);
				const float32 rz = 0.5f * (occ.maxWorld.z - occ.minWorld.z);
				const math::NkVec3f c{occ.minWorld.x + rx, occ.minWorld.y + ry, occ.minWorld.z + rz};
				uint32 cx0, cy0, cz0, cx1, cy1, cz1;
				if (rx > 0.f && ry > 0.f && rz > 0.f && PlageVoxels(cfg, c, c, cx0, cy0, cz0, cx1, cy1, cz1)) {
					const float32 volVoxel = (taille.x / (float32)cfg.resX) * (taille.y / (float32)cfg.resY) *
											 (taille.z / (float32)cfg.resZ);
					const float32 part = 4.18879020f * rx * ry * rz / volVoxel; // 4/3 pi r³ sur le voxel
					const float32 opv = OpaciteAuPoint(occ, c) * (part < 1.f ? part : 1.f);
					const uint8 o = octet(opv);
					if (o > 0u)
						ecrire((cz0 * cfg.resY + cy0) * cfg.resX + cx0, o);
				}
			}
			return marques;
		}

		bool NkVoxelAOSystem::Build() {
			Attendre();
			if (!mDevice || !mVoxelTex.IsValid())
				return false;
			// L'opacite et l'albedo sont conserves en RAM : l'injection GI doit
			// pouvoir recalculer la radiance sans re-voxeliser (cf. header).
			const uint32 totalVoxels = mCfg.resX * mCfg.resY * mCfg.resZ;
			mOpacity.Resize(totalVoxels);
			mAlbedoRGB.Resize(totalVoxels * 3);
			mUpload.Resize(totalVoxels * 4);
			memset(mOpacity.Data(), 0, totalVoxels);
			memset(mAlbedoRGB.Data(), 0, totalVoxels * 3);
			memset(mUpload.Data(), 0, totalVoxels * 4);
			mHasGI = false;
			mLastLights.Clear();
			mTriNormal.Clear(); // (09/11/2026) refaite par VoxelizeTriangles s'il y a des triangles

			if (mOccluders.Empty() && mTris.Empty()) {
				// GRILLE VIDE = ETAT LEGITIME (occlusion coupee au panneau, scene
				// nue) : une INFO une seule fois, pas un avertissement par rebuild
				// (le journal de Rihen s'en remplissait, 11 aout).
				static bool sSaidEmpty = false;
				if (!sSaidEmpty) {
					sSaidEmpty = true;
					logger.Info("[NkVoxelAOSystem] Build : aucun occluder (grille vide)\n");
				}
				Televerser(mUpload); // (cour-temps-reel-5) la grille, ou l'atlas de ses niveaux
				mDirty = false;
				return true;
			}

			// CPU bake : pour chaque occluder, marque les voxels intersected
			// avec opacity max (un voxel touché par 2 occluders = max des deux).
			// L'albedo suit l'occluder le plus opaque : c'est lui qui domine la
			// couleur du rebond dans ce voxel.
			const NkElapsedTime tBuild0 = NkChrono::Now();
			uint32 voxelsMarked = 0;
			// (02/12/2026, noge-rendu-7) le corps de cette boucle est DÉPLACÉ dans VoxeliserOccludeur (statique, même
			// arithmétique pour la boîte ; la forme ellipsoïde en plus), pour que le banc --banc=couronnes de NkIleDemo le
			// juge sans GPU.
			for (uint32 oi = 0; oi < mOccluders.Size(); oi++)
				voxelsMarked += VoxeliserOccludeur(mOccluders[oi], mCfg, mOpacity.Data(), mAlbedoRGB.Data());

			// (09/11/2026) puis les triangles, voxel par voxel traverse.
			if (!mTris.Empty())
				voxelsMarked += VoxelizeTriangles();

			// Upload sans radiance (a = opacite, rgb = 0) : tant qu'aucune lumiere
			// n'a ete injectee, le GI est neutre et seul l'AO opere.
			for (uint32 vi = 0; vi < totalVoxels; vi++)
				mUpload[vi * 4 + 3] = mOpacity[vi];
			if (mFiltre > 0)
				Filtrer(mUpload); // (09/11/2026) opt-in, voir SetFiltre
			Televerser(mUpload); // (cour-temps-reel-5) la grille, ou l'atlas de ses niveaux
			mDirty = false;

			mLastBuildMs = (float32)(NkChrono::Now() - tBuild0).ToMilliseconds();
			logger.Info("[NkVoxelAOSystem] Build OK : {0} occluders -> {1} voxels marques (sur {2})\n",
						mOccluders.Size(), voxelsMarked, totalVoxels);
			return true;
		}

		// =====================================================================
		// GI à un rebond — injection CPU
		// =====================================================================
		math::NkVec3f NkVoxelAOSystem::VoxelCenterWorld(uint32 x, uint32 y, uint32 z) const {
			const math::NkVec3f size = mCfg.maxBounds - mCfg.minBounds;
			return math::NkVec3f{mCfg.minBounds.x + (((float32)x + 0.5f) / (float32)mCfg.resX) * size.x,
								 mCfg.minBounds.y + (((float32)y + 0.5f) / (float32)mCfg.resY) * size.y,
								 mCfg.minBounds.z + (((float32)z + 0.5f) / (float32)mCfg.resZ) * size.z};
		}

		float32 NkVoxelAOSystem::OpacityAtWorld(const math::NkVec3f &p) const {
			const math::NkVec3f size = mCfg.maxBounds - mCfg.minBounds;
			if (size.x <= 1e-5f || size.y <= 1e-5f || size.z <= 1e-5f)
				return 0.f;
			const float32 tx = (p.x - mCfg.minBounds.x) / size.x;
			const float32 ty = (p.y - mCfg.minBounds.y) / size.y;
			const float32 tz = (p.z - mCfg.minBounds.z) / size.z;
			if (tx < 0.f || tx >= 1.f || ty < 0.f || ty >= 1.f || tz < 0.f || tz >= 1.f)
				return 0.f;
			const uint32 x = (uint32)(tx * (float32)mCfg.resX);
			const uint32 y = (uint32)(ty * (float32)mCfg.resY);
			const uint32 z = (uint32)(tz * (float32)mCfg.resZ);
			const uint32 vi = (z * mCfg.resY + y) * mCfg.resX + x;
			if (vi >= mOpacity.Size())
				return 0.f;
			return (float32)mOpacity[vi] / 255.f;
		}

		// (02/12/2026, noge-rendu-4) LE MIROIR CPU DU NUANCEUR (voir l'en-tete) : NkComputeVoxelGIPosees et
		// NkVoxelConeTraceGIPosees de Include/NkVoxelAO.glsli, l'occlusion seule. La lecture trilineaire suit la
		// convention des echantillonneurs (centres des texels en (i + 0,5) / res, bord bloque).
		float32 NkVoxelAOSystem::OcclusionConesCPU(const math::NkVec3f &p, const math::NkVec3f &n) const {
			const uint32 total = mCfg.resX * mCfg.resY * mCfg.resZ;
			const math::NkVec3f size = mCfg.maxBounds - mCfg.minBounds;
			if (!mBoundsCustom || total == 0u || mOpacity.Size() != total || size.x <= 1e-5f || size.y <= 1e-5f ||
				size.z <= 1e-5f)
				return 1.f;
			auto lire = [&](int32 ix, int32 iy, int32 iz) -> float32 {
				ix = ix < 0 ? 0 : (ix >= (int32)mCfg.resX ? (int32)mCfg.resX - 1 : ix);
				iy = iy < 0 ? 0 : (iy >= (int32)mCfg.resY ? (int32)mCfg.resY - 1 : iy);
				iz = iz < 0 ? 0 : (iz >= (int32)mCfg.resZ ? (int32)mCfg.resZ - 1 : iz);
				return (float32)mOpacity[((uint32)iz * mCfg.resY + (uint32)iy) * mCfg.resX + (uint32)ix] / 255.f;
			};
			auto trilineaire = [&](float32 u, float32 v, float32 w) -> float32 {
				const float32 x = u * (float32)mCfg.resX - 0.5f, y = v * (float32)mCfg.resY - 0.5f,
							  z = w * (float32)mCfg.resZ - 0.5f;
				const float32 fx0 = math::NkFloor(x), fy0 = math::NkFloor(y), fz0 = math::NkFloor(z);
				const int32 x0 = (int32)fx0, y0 = (int32)fy0, z0 = (int32)fz0;
				const float32 ax = x - fx0, ay = y - fy0, az = z - fz0;
				const float32 c00 = lire(x0, y0, z0) * (1.f - ax) + lire(x0 + 1, y0, z0) * ax;
				const float32 c10 = lire(x0, y0 + 1, z0) * (1.f - ax) + lire(x0 + 1, y0 + 1, z0) * ax;
				const float32 c01 = lire(x0, y0, z0 + 1) * (1.f - ax) + lire(x0 + 1, y0, z0 + 1) * ax;
				const float32 c11 = lire(x0, y0 + 1, z0 + 1) * (1.f - ax) + lire(x0 + 1, y0 + 1, z0 + 1) * ax;
				const float32 c0 = c00 * (1.f - ay) + c10 * ay, c1 = c01 * (1.f - ay) + c11 * ay;
				return c0 * (1.f - az) + c1 * az;
			};
			auto unitaire = [](const math::NkVec3f &a) -> math::NkVec3f {
				const float32 l = math::NkSqrt(a.x * a.x + a.y * a.y + a.z * a.z);
				return l > 1e-20f ? math::NkVec3f{a.x / l, a.y / l, a.z / l} : math::NkVec3f{0.f, 1.f, 0.f};
			};
			const float32 vsx = size.x / (float32)mCfg.resX;
			const float32 vs = vsx > 0.02f ? vsx : 0.02f;
			// la base tangente du nuanceur : T = normalize(cross(Y, N)) si |N.y| < 0,99, sinon X ; B = normalize(cross(N, T))
			const float32 absNy = n.y < 0.f ? -n.y : n.y;
			const math::NkVec3f T = absNy < 0.99f ? unitaire(math::NkVec3f{n.z, 0.f, -n.x}) : math::NkVec3f{1.f, 0.f, 0.f};
			const math::NkVec3f B = unitaire(math::NkVec3f{n.y * T.z - n.z * T.y, n.z * T.x - n.x * T.z,
														  n.x * T.y - n.y * T.x});
			const math::NkVec3f o{p.x + n.x * 3.f * vs, p.y + n.y * 3.f * vs, p.z + n.z * 3.f * vs};
			const math::NkVec3f dirs[4] = {
				n, unitaire(math::NkVec3f{T.x * 0.866f + n.x * 0.5f, T.y * 0.866f + n.y * 0.5f, T.z * 0.866f + n.z * 0.5f}),
				unitaire(math::NkVec3f{T.x * -0.433f + n.x * 0.5f + B.x * 0.75f, T.y * -0.433f + n.y * 0.5f + B.y * 0.75f,
									   T.z * -0.433f + n.z * 0.5f + B.z * 0.75f}),
				unitaire(math::NkVec3f{T.x * -0.433f + n.x * 0.5f - B.x * 0.75f, T.y * -0.433f + n.y * 0.5f - B.y * 0.75f,
									   T.z * -0.433f + n.z * 0.5f - B.z * 0.75f})};
			float32 somme = 0.f;
			for (int32 c = 0; c < 4; ++c) {
				const math::NkVec3f &d = dirs[c];
				float32 occ = 0.f, t = vs;
				for (int32 i = 0; i < 16; ++i) {
					const float32 u = (o.x + d.x * t - mCfg.minBounds.x) / size.x;
					const float32 v = (o.y + d.y * t - mCfg.minBounds.y) / size.y;
					const float32 w = (o.z + d.z * t - mCfg.minBounds.z) / size.z;
					if (u < 0.f || v < 0.f || w < 0.f || u > 1.f || v > 1.f || w > 1.f)
						break;
					occ = occ + trilineaire(u, v, w) * (1.f - occ);
					if (occ > 0.98f)
						break;
					const float32 pas = t * 0.3f;
					t += pas < vs ? vs : (pas > 2.f * vs ? 2.f * vs : pas);
				}
				somme += occ;
			}
			const float32 a = somme * 0.25f;
			return 1.f - (a < 0.f ? 0.f : (a > 1.f ? 1.f : a));
		}

		// Normale approchee = -gradient de l'opacite. Une voxelisation par AABB ne
		// porte aucune normale de surface ; le gradient de l'occupation pointe vers
		// l'interieur de la matiere, donc son oppose approche la normale sortante.
		// C'est ce qui permet un terme N.L credible pour l'injection.
		math::NkVec3f NkVoxelAOSystem::VoxelGradientNormal(uint32 x, uint32 y, uint32 z) const {
			auto op = [&](int32 ix, int32 iy, int32 iz) -> float32 {
				if (ix < 0 || iy < 0 || iz < 0)
					return 0.f;
				if (ix >= (int32)mCfg.resX || iy >= (int32)mCfg.resY || iz >= (int32)mCfg.resZ)
					return 0.f;
				const uint32 vi = ((uint32)iz * mCfg.resY + (uint32)iy) * mCfg.resX + (uint32)ix;
				return (float32)mOpacity[vi] / 255.f;
			};
			const int32 ix = (int32)x, iy = (int32)y, iz = (int32)z;
			math::NkVec3f g{op(ix + 1, iy, iz) - op(ix - 1, iy, iz), op(ix, iy + 1, iz) - op(ix, iy - 1, iz),
							op(ix, iy, iz + 1) - op(ix, iy, iz - 1)};
			const float32 len = math::NkSqrt(g.x * g.x + g.y * g.y + g.z * g.z);
			if (len < 1e-4f)
				return math::NkVec3f{0.f, 1.f, 0.f}; // voxel interieur : on suppose vers le haut
			return math::NkVec3f{-g.x / len, -g.y / len, -g.z / len};
		}

		float32 NkVoxelAOSystem::VisibilityTowards(const math::NkVec3f &from, const math::NkVec3f &toLight,
												   float32 maxDist) const {
			const uint32 steps = mCfg.giShadowSteps;
			if (steps == 0)
				return 1.f;
			const math::NkVec3f size = mCfg.maxBounds - mCfg.minBounds;
			// Pas de l'ordre d'un voxel : plus fin ne change rien a cette resolution,
			// plus grossier laisse passer la lumiere a travers un mur mince.
			const float32 voxel = size.x / (float32)mCfg.resX;
			const float32 stepLen = voxel * 1.25f;
			float32 blocked = 0.f;
			for (uint32 i = 1; i <= steps; i++) {
				const float32 t = stepLen * (float32)i;
				if (t > maxDist)
					break;
				const math::NkVec3f p{from.x + toLight.x * t, from.y + toLight.y * t, from.z + toLight.z * t};
				const float32 o = OpacityAtWorld(p);
				blocked = blocked + o * (1.f - blocked); // Beer's law discret
				if (blocked > 0.99f)
					break;
			}
			return 1.f - NkClamp(blocked, 0.f, 1.f);
		}

		// (21/12/2026, rendu-tr-socle-22) le sens, l'attenuation et la distance d'une lumiere vue de `c` : le texte de
		// ComputeVoxelRadiance, DEPLACE tel quel, pour que NkVoxelSondes l'appelle aussi (une seule loi). Faux : elle
		// n'eclaire pas ce point.
		bool NkVoxelAOSystem::VersLumiere(const NkLightDesc &L, const math::NkVec3f &c, math::NkVec3f &toLight, float32 &atten,
										  float32 &dist, float32 dMin) {
			toLight = math::NkVec3f{0.f, 0.f, 0.f};
			atten = 1.f;
			dist = 1e9f;
			if (L.type == NkLightType::NK_LightType_Directional) {
				const float32 dl =
					math::NkSqrt(L.direction.x * L.direction.x + L.direction.y * L.direction.y +
								 L.direction.z * L.direction.z);
				if (dl < 1e-5f)
					return false;
				toLight = math::NkVec3f{-L.direction.x / dl, -L.direction.y / dl, -L.direction.z / dl};
			} else {
				math::NkVec3f d{L.position.x - c.x, L.position.y - c.y, L.position.z - c.z};
				dist = math::NkSqrt(d.x * d.x + d.y * d.y + d.z * d.z);
				if (dist < 1e-4f)
					return false;
				toLight = math::NkVec3f{d.x / dist, d.y / dist, d.z / dist};
				// (21/12/2026, rendu-tr-socle-25) LA LOI DE LA LAMPE (NkLoiLumiere.h), celle de l'image directe. Avant, ici, une
				// troisieme : (1-d/portee)^2/(1+d^2) quelle que soit la loi, et des watts jamais convertis. `atten` porte aussi la
				// conversion : l'appelant multiplie par L.intensity. NK_LAMPE_REBOND=avant : la contre-epreuve.
				static const bool sAvant = env::GetEnvVar("NK_LAMPE_REBOND") != nullptr;
				NkLightDesc avant;
				if (sAvant) {
					avant = L;
					avant.attenuationMode = kNkLoiLuminaire;
				}
				const NkLightDesc &loi = sAvant ? avant : L;
				atten = NkLumiereAttenuation(loi, dist, dMin);
				if (loi.attenuationMode == kNkLoiPhysique && L.intensity > 0.f)
					atten *= NkLumiereIntensite(loi) / L.intensity;
				if (L.type == NkLightType::NK_LightType_Area && !sAvant) {
					const float32 dl = math::NkSqrt(L.direction.x * L.direction.x + L.direction.y * L.direction.y +
													L.direction.z * L.direction.z);
					const float32 c1 = -(toLight.x * L.direction.x + toLight.y * L.direction.y + toLight.z * L.direction.z);
					atten *= NkLumierePanneau(L, dl > 1e-5f ? c1 / dl : 0.f);
				}
				if (L.type == NkLightType::NK_LightType_Spot) {
					const float32 dl = math::NkSqrt(L.direction.x * L.direction.x +
													L.direction.y * L.direction.y +
													L.direction.z * L.direction.z);
					if (dl < 1e-5f)
						return false;
					// cos entre l'axe du spot et la direction voxel->lumiere
					// inversee : hors du cone exterieur, aucune contribution.
					const float32 cosA = -(toLight.x * (L.direction.x / dl) + toLight.y * (L.direction.y / dl) +
										   toLight.z * (L.direction.z / dl));
					const float32 cosOuter = math::NkCos(L.outerAngle * 3.14159265f / 180.f);
					const float32 cosInner = math::NkCos(L.innerAngle * 3.14159265f / 180.f);
					if (cosA <= cosOuter)
						return false;
					const float32 denom = (cosInner - cosOuter) > 1e-4f ? (cosInner - cosOuter) : 1e-4f;
					atten *= NkClamp((cosA - cosOuter) / denom, 0.f, 1.f);
				}
			}
			return true;
		}

		math::NkVec3f NkVoxelAOSystem::ComputeVoxelRadiance(const math::NkVec3f &c, const math::NkVec3f &n,
														   const math::NkVec3f &albedo,
														   const NkVector<NkLightDesc> &lights) const {
			math::NkVec3f irradiance{0.f, 0.f, 0.f};
			for (uint32 li = 0; li < lights.Size(); li++) {
				const NkLightDesc &L = lights[li];
				math::NkVec3f toLight{0.f, 0.f, 0.f};
				float32 atten = 1.f;
				float32 dist = 1e9f;
				if (!VersLumiere(L, c, toLight, atten, dist, 0.4f * (mCfg.maxBounds.x - mCfg.minBounds.x) / (float32)(mCfg.resX > 0u ? mCfg.resX : 1u)))
					continue;
				if (atten <= 1e-5f)
					continue;

				const float32 ndotl = n.x * toLight.x + n.y * toLight.y + n.z * toLight.z;
				if (ndotl <= 0.f)
					continue;

				// Visibilite : sans elle, l'indirect eclairerait aussi les faces
				// cachees et le GI perdrait tout contraste.
				const math::NkVec3f orig{c.x + n.x * 0.05f, c.y + n.y * 0.05f, c.z + n.z * 0.05f};
				const float32 vis = VisibilityTowards(orig, toLight, dist);
				if (vis <= 1e-4f)
					continue;

				const float32 k = L.intensity * atten * ndotl * vis;
				irradiance.x += L.color.x * k;
				irradiance.y += L.color.y * k;
				irradiance.z += L.color.z * k;
			}

			// Radiance reemise par une surface lambertienne : albedo/pi x irradiance.
			const float32 invPi = 1.f / 3.14159265f;
			return math::NkVec3f{albedo.x * irradiance.x * invPi, albedo.y * irradiance.y * invPi,
								 albedo.z * irradiance.z * invPi};
		}

		bool NkVoxelAOSystem::InjectLighting(const NkVector<NkLightDesc> &lights) {
			Attendre(); // (21/12/2026, rendu-tr-socle-23) un calcul en fond (NkLumiereVive) tient ces tampons
			if (!mDevice || !mVoxelTex.IsValid() || !InjecterCalcul(lights))
				return false;
			mDevice->WriteTexture(mVoxelTex, TexelsCalcules().Data());
			return true;
		}

		threading::NkThreadPool &NkVoxelAOSystem::Groupe() const {
			return mGroupe ? *mGroupe : threading::NkThreadPool::GetGlobal();
		}
		usize NkVoxelAOSystem::OctetsTranche() const noexcept {
			return (usize)(mCfg.niveaux > 0u ? 2u : 1u) * mCfg.resX * mCfg.resY * 4u;
		}
		bool NkVoxelAOSystem::TeleverserTranches(uint32 z0, uint32 nb) {
			const NkVector<uint8> &t = TexelsCalcules();
			if (!mDevice || !mVoxelTex.IsValid() || z0 >= mCfg.resZ || t.Size() != OctetsTranche() * mCfg.resZ)
				return false;
			const uint32 n = z0 + nb > mCfg.resZ ? mCfg.resZ - z0 : nb;
			return mDevice->WriteTextureRegionAsync(mVoxelTex, t.Data() + OctetsTranche() * z0, 0, 0, z0, mCfg.niveaux > 0u ? 2u * mCfg.resX : mCfg.resX, mCfg.resY, n, 0, 0, 0);
		}

		bool NkVoxelAOSystem::InjecterCalcul(const NkVector<NkLightDesc> &lights) {
			const uint32 totalVoxels = mCfg.resX * mCfg.resY * mCfg.resZ;
			if (mOpacity.Size() != totalVoxels) {
				logger.Warnf("[NkVoxelAOSystem] InjectLighting sans Build() prealable\n");
				return false;
			}
			if (mUpload.Size() != totalVoxels * 4)
				mUpload.Resize(totalVoxels * 4);

			const NkElapsedTime tInj0 = NkChrono::Now();
			const float32 scale = mCfg.giScale > 1e-3f ? mCfg.giScale : 1e-3f;
			// (18/11/2026, temps-reel-realiste-8) L'INJECTION EN PARALLELE, par tranche z : chaque voxel n'ecrit que ses 4 octets
			// et les fonctions qu'il appelle sont const ; le resultat est le meme au bit. Elle arretait le fil de l'image
			// ~2,2 s a chaque reconstruction (1,69 M voxels sur un fil). NK_VOXEL_INJECTION_SERIE=1 : un fil (contre-epreuve).
			static const bool sSerie = getenv("NK_VOXEL_INJECTION_SERIE") != nullptr;
			NkVector<uint32> litTranche;
			litTranche.Resize(mCfg.resZ);
			auto tranche = [&](nk_size zz) {
				const uint32 z = (uint32)zz;
				uint32 lit = 0;
				for (uint32 y = 0; y < mCfg.resY; y++) {
					for (uint32 x = 0; x < mCfg.resX; x++) {
						const uint32 vi = (z * mCfg.resY + y) * mCfg.resX + x;
						const uint8 op = mOpacity[vi];
						mUpload[vi * 4 + 3] = op;
						if (op == 0) {
							mUpload[vi * 4 + 0] = 0;
							mUpload[vi * 4 + 1] = 0;
							mUpload[vi * 4 + 2] = 0;
							continue;
						}
						const math::NkVec3f albedo{(float32)mAlbedoRGB[vi * 3 + 0] / 255.f,
												   (float32)mAlbedoRGB[vi * 3 + 1] / 255.f,
												   (float32)mAlbedoRGB[vi * 3 + 2] / 255.f};
						const math::NkVec3f c = VoxelCenterWorld(x, y, z);
						math::NkVec3f n = VoxelGradientNormal(x, y, z);
						// (09/11/2026) la normale des triangles, si elle existe et ne
						// s'annule pas (un mur mince vu des deux cotes garde le gradient).
						if (mTriNormal.Size() == totalVoxels * 3) {
							const float32 tx = mTriNormal[vi * 3 + 0], ty = mTriNormal[vi * 3 + 1],
										  tz = mTriNormal[vi * 3 + 2];
							const float32 tl = math::NkSqrt(tx * tx + ty * ty + tz * tz);
							if (tl > 0.3f)
								n = math::NkVec3f{tx / tl, ty / tl, tz / tl};
						}
						math::NkVec3f rad = ComputeVoxelRadiance(c, n, albedo, lights);
						// (09/11/2026) le ciel vu par ce voxel (opt-in, SetCielInjecte) :
						// radiance reemise = albedo/pi x (pi x L x part visible) = albedo x L x part.
						if (mCielRayons > 0) {
							const float32 part = CielVisible(c, n);
							rad.x += albedo.x * mCielRad.x * part;
							rad.y += albedo.y * mCielRad.y * part;
							rad.z += albedo.z * mCielRad.z * part;
						}
						// L'intensite est appliquee ICI et non dans le shader : le
						// PBR n'a alors aucun uniform de GI a recevoir (registres DX
						// contraints), et couper le GI revient a injecter zero.
						rad.x *= mGIIntensity;
						rad.y *= mGIIntensity;
						rad.z *= mGIIntensity;
						// Premultiplication par l'opacite : le shader accumule
						// directement rgb en front-to-back (convention Crassin).
						const float32 a = (float32)op / 255.f;
						const uint8 r = (uint8)NkClamp(rad.x * a / scale * 255.f, 0.f, 255.f);
						const uint8 g = (uint8)NkClamp(rad.y * a / scale * 255.f, 0.f, 255.f);
						const uint8 b = (uint8)NkClamp(rad.z * a / scale * 255.f, 0.f, 255.f);
						mUpload[vi * 4 + 0] = r;
						mUpload[vi * 4 + 1] = g;
						mUpload[vi * 4 + 2] = b;
						if (r || g || b)
							lit++;
					}
				}
				litTranche[z] = lit;
			};
			if (sSerie) {
				for (uint32 z = 0; z < mCfg.resZ; z++)
					tranche((nk_size)z);
			} else {
				threading::NkThreadPool &pool = Groupe();
				pool.ParallelFor((nk_size)mCfg.resZ, tranche, (nk_size)1);
				pool.Join();
			}
			uint32 lit = 0;
			for (uint32 z = 0; z < mCfg.resZ; z++)
				lit += litTranche[z];

			// Sonde de diagnostic : NK_GI_DEBUG_FILL remplit TOUTE la grille d'une
			// radiance uniforme (et d'une opacité franche). Si le rendu ne bouge
			// pas sous cette sonde, le défaut est dans la LECTURE du shader, pas
			// dans l'injection ni dans la couverture des cônes — c'est le test qui
			// sépare les deux moitiés de la chaîne.
			{
				const char *dbg = getenv("NK_GI_DEBUG_FILL");
				if (dbg && dbg[0] && dbg[0] != '0') {
					const uint8 v = (uint8)NkClamp((float32)atof(dbg) * 255.f, 0.f, 255.f);
					for (uint32 i = 0; i < totalVoxels; i++) {
						mUpload[i * 4 + 0] = v;
						mUpload[i * 4 + 1] = 0;
						mUpload[i * 4 + 2] = 0;
						mUpload[i * 4 + 3] = 0;
					}
					// ⚠ `Warnf` = famille printf : `%u`, pas `{0}` (la valeur était perdue).
					logger.Warnf("[NkVoxelAOSystem] NK_GI_DEBUG_FILL actif : grille saturee R=%u\n", (uint32)v);
				}
			}

			if (mFiltre > 0)
				Filtrer(mUpload); // (09/11/2026) opt-in, voir SetFiltre
			mLastInjectMs = (float32)(NkChrono::Now() - tInj0).ToMilliseconds();
			// (06/12/2026, cour-temps-reel-7) le rebond multiple (SetRebonds) ; 0 (le defaut) : rien, au bit
			Rebondir();
			// (21/12/2026, rendu-tr-socle-23) avant : Televerser(mUpload) ici ; l'atlas des niveaux se construit, l'appelant televerse
			if (mCfg.niveaux > 0u && !ConstruireAtlas(mUpload, true))
				return false;
			mHasGI = true;
			mLastLights = lights;

			// Les 5 premiers recalculs sont loggés AVEC leur coût : c'est ce chiffre
			// qui dit si l'indirect peut suivre une géométrie qui bouge.
			static int sLogged = 0;
			if (sLogged++ < 5)
				logger.Info("[NkVoxelAOSystem] GI inject : {0} lumieres -> {1} voxels emetteurs (scale={2}, "
							"shadowSteps={3}) | bake {4} ms + injection {5} ms\n",
							lights.Size(), lit, mCfg.giScale, mCfg.giShadowSteps, mLastBuildMs, mLastInjectMs);
			return true;
		}

		bool NkVoxelAOSystem::MemeLumiere(const NkLightDesc &a, const NkLightDesc &b) {
			// Comparaison sur ce qui influe REELLEMENT sur l'injection : type,
			// transform, couleur, intensite, portee, cone. Le reste (ombres, cookie)
			// ne change pas la radiance calculee ici.
			auto near3 = [](const math::NkVec3f &u, const math::NkVec3f &v) -> bool {
				const float32 e = 1e-4f;
				return (u.x - v.x) * (u.x - v.x) + (u.y - v.y) * (u.y - v.y) + (u.z - v.z) * (u.z - v.z) < e * e;
			};
			auto near1 = [](float32 u, float32 v) -> bool {
				const float32 d = u - v;
				return (d < 0.f ? -d : d) < 1e-4f;
			};
			// (23/12/2026, nogee-materiaux-1) UNE DIRECTIONNELLE N'A PAS DE POSITION : seule sa direction compte. Avant, la
			// position comparée tenait l'entité « Soleil » de Nogee clouée à celle de la description (déplacée, elle faisait
			// tomber la lumière précalculée sans rien changer à l'éclairage). Contre-épreuve NK_MEME_LUMIERE_POSITION=1 :
			// la comparaison d'avant.
			//     return a.type == b.type && a.attenuationMode == b.attenuationMode && near3(a.position, b.position) && ...
			static const bool sPositionToujours = env::GetEnvVar("NK_MEME_LUMIERE_POSITION") != nullptr;
			const bool sansPosition = a.type == NkLightType::NK_LightType_Directional && !sPositionToujours;
			return a.type == b.type && a.attenuationMode == b.attenuationMode && (sansPosition || near3(a.position, b.position)) &&
				   near3(a.direction, b.direction) && near3(a.color, b.color) &&
				   near1(a.intensity, b.intensity) && near1(a.range, b.range) && near1(a.innerAngle, b.innerAngle) &&
				   near1(a.outerAngle, b.outerAngle);
		}
		bool NkVoxelAOSystem::MemesLumieres(const NkVector<NkLightDesc> &avant, const NkVector<NkLightDesc> &lights) {
			if (avant.Size() != lights.Size())
				return false;
			for (usize i = 0; i < lights.Size(); ++i)
				if (!MemeLumiere(avant[i], lights[i]))
					return false;
			return true;
		}

		bool NkVoxelAOSystem::InjectLightingIfDirty(const NkVector<NkLightDesc> &lights) {
			const bool same = mHasGI && MemesLumieres(mLastLights, lights);
			if (same)
				return false;
			return InjectLighting(lights);
		}

		// =====================================================================
		// (09/11/2026, rendu-realiste) BORNES REGLABLES ET VOXELISATION PAR TRIANGLE
		// =====================================================================
		bool NkVoxelAOSystem::ApplyConfig(const NkVoxelAOConfig &cfg) {
			if (!mDevice)
				return false;
			if (cfg.resX == 0 || cfg.resY == 0 || cfg.resZ == 0)
				return false;
			// (cour-temps-reel-5) les niveaux changent la largeur de la texture (l'atlas) : elle se recree aussi
			const bool resChange = cfg.resX != mCfg.resX || cfg.resY != mCfg.resY || cfg.resZ != mCfg.resZ ||
								   LargeurTexture(cfg) != LargeurTexture(mCfg);
			if (resChange || !mVoxelTex.IsValid()) {
				if (mVoxelTex.IsValid()) {
					mDevice->DestroyTexture(mVoxelTex);
					mVoxelTex = {};
				}
				NkTextureDesc td =
					NkTextureDesc::Tex3D(LargeurTexture(cfg), cfg.resY, cfg.resZ, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
				td.debugName = "VoxelAO";
				mVoxelTex = mDevice->CreateTexture(td);
				if (!mVoxelTex.IsValid()) {
					logger.Errorf("[NkVoxelAOSystem] Reconfigure : texture 3D refusee (%ux%ux%u)\n", cfg.resX, cfg.resY,
								  cfg.resZ);
					return false;
				}
				const uint32 total = LargeurTexture(cfg) * cfg.resY * cfg.resZ; // (cour-temps-reel-5) l'atlas entier
				NkVector<uint8> zeros;
				zeros.Resize(total * 4);
				memory::NkSet(zeros.Data(), 0, total * 4);
				mDevice->WriteTexture(mVoxelTex, zeros.Data());
			}
			mCfg = cfg;
			mAtlas.Clear();
			mOpacity.Clear();
			mAlbedoRGB.Clear();
			mUpload.Clear();
			mTriNormal.Clear();
			mLastLights.Clear();
			mHasGI = false;
			mDirty = true;
			return true;
		}

		bool NkVoxelAOSystem::Reconfigure(const math::NkVec3f &mn, const math::NkVec3f &mx, uint32 resX, uint32 resY,
										  uint32 resZ, uint32 giShadowSteps) {
			Attendre();
			if (mx.x - mn.x <= 1e-3f || mx.y - mn.y <= 1e-3f || mx.z - mn.z <= 1e-3f)
				return false;
			NkVoxelAOConfig c = mCfg;
			c.minBounds = mn;
			c.maxBounds = mx;
			c.resX = resX;
			c.resY = resY;
			c.resZ = resZ;
			c.giShadowSteps = giShadowSteps;
			// (cour-temps-reel-5) les cones a niveaux voulus (SetNiveaux) : autant de niveaux que les resolutions se
			// divisent par deux ; sans niveaux, l'echelle de la radiance d'origine (celle du chemin d'avant, au bit)
			uint32 n = mNiveauxVoulus > 4u ? 4u : mNiveauxVoulus;
			while (n > 0u && ((resX | resY | resZ) & ((1u << n) - 1u)) != 0u)
				--n;
			c.niveaux = n;
			c.giScale = n > 0u ? (mEchelleVoulue > 2.f ? mEchelleVoulue : 2.f) : mCfgInit.giScale;
			if (!ApplyConfig(c))
				return false;
			mBoundsCustom = true;
			logger.Info("[NkVoxelAOSystem] Reconfigure : [{0},{1},{2}]..[{3},{4},{5}] en {6}x{7}x{8}, ombre {9} pas\n", mn.x,
						mn.y, mn.z, mx.x, mx.y, mx.z, resX, resY, resZ, giShadowSteps);
			return true;
		}

		// (03/12/2026, cour-temps-reel-5) LES NIVEAUX DE LA GRILLE, POUR DES CONES. La grille d'avant n'avait qu'une
		// resolution : un « cone » n'y etait qu'un rayon, l'opacite y est binaire (un voxel touche est plein) et dilatee
		// d'un voxel contre les murs sautes ; une lame de pergola, une feuille, un pied de chaise y devenaient des blocs
		// de 60 cm, et la cour s'eteignait (banc g5 : sol Y 0,59 du traceur contre 1,02 sans la grille, 7 625 noirs
		// exacts). Ici l'atlas porte la grille (x de 0 a resX) puis ses niveaux reduits de moitie, ranges a la suite le
		// long de x (le niveau k commence a 2 resX (1 - 2^-k)). Une cellule de niveau k+1 resume ses huit enfants :
		// - l'opacite : pour chaque axe, la moyenne des quatre colonnes de deux enfants composees (1 - (1-a)(1-b)), puis
		//   le MAXIMUM des trois axes : un mur d'un voxel reste opaque vu de face (sa colonne le traverse), une lame
		//   isolee ne bouche que la part de la cellule qu'elle couvre ;
		// - la radiance (premultipliee) : la couleur moyenne des enfants occupes, a cette opacite.
		void NkVoxelAOSystem::Televerser(const NkVector<uint8> &grille) {
			if (mCfg.niveaux == 0u) {
				mDevice->WriteTexture(mVoxelTex, grille.Data()); // le chemin d'avant, au bit
				return;
			}
			// (06/12/2026, cour-temps-reel-7) l'atlas se construit a part (ConstruireAtlas, le calcul d'avant tel quel) : le
			// rebond multiple le relit entre deux passes sans le televerser
			if (!ConstruireAtlas(grille))
				return;
			mDevice->WriteTexture(mVoxelTex, mAtlas.Data());
		}

		bool NkVoxelAOSystem::ConstruireAtlas(const NkVector<uint8> &grille, bool enFils) {
			const uint32 rx = mCfg.resX, ry = mCfg.resY, rz = mCfg.resZ, W = 2u * rx;
			if (grille.Size() != (usize)rx * ry * rz * 4u)
				return false;
			mAtlas.Resize((usize)W * ry * rz * 4u);
			// (06/12/2026, cour-temps-reel-9) enFils : chaque tranche z (la mise a zero de sa rangee, la copie du niveau 0,
			// puis chaque niveau) dans un fil ; un niveau attend le precedent (Join). Le calcul de chaque texel est le meme.
			threading::NkThreadPool *pool = enFils ? &Groupe() : nullptr;
			auto parTranches = [&](uint32 n, const auto &f) {
				if (pool) {
					pool->ParallelFor((nk_size)n, [&](nk_size zz) { f((uint32)zz); }, (nk_size)1);
					pool->Join();
				} else
					for (uint32 z = 0; z < n; ++z)
						f(z);
			};
			if (pool)
				parTranches(rz, [&](uint32 z) {
					memory::NkSet(&mAtlas[((usize)z * ry * W) * 4u], 0, (usize)ry * W * 4u);
					for (uint32 y = 0; y < ry; ++y)
						memory::NkCopy(&mAtlas[((usize)(z * ry + y) * W) * 4u], &grille[((usize)(z * ry + y) * rx) * 4u],
									   (usize)rx * 4u);
				});
			else {
				memory::NkSet(mAtlas.Data(), 0, mAtlas.Size());
				for (uint32 z = 0; z < rz; ++z)
					for (uint32 y = 0; y < ry; ++y)
						memory::NkCopy(&mAtlas[((usize)(z * ry + y) * W) * 4u], &grille[((usize)(z * ry + y) * rx) * 4u],
									   (usize)rx * 4u);
			}
			uint32 ox = 0, lx = rx, ly = ry, lz = rz;
			for (uint32 k = 1; k <= mCfg.niveaux; ++k) {
				const uint32 px = lx / 2u, py = ly / 2u, pz = lz / 2u, oxn = ox + lx;
				if (px == 0u || py == 0u || pz == 0u)
					break;
				parTranches(pz, [&](uint32 z) {
					for (uint32 y = 0; y < py; ++y)
						for (uint32 x = 0; x < px; ++x) {
							float32 a[8];
							float32 somme[3] = {0.f, 0.f, 0.f};
							float32 sa = 0.f;
							for (uint32 e = 0; e < 8u; ++e) { // e = i + 2 j + 4 k (i le long de x)
								const usize s = ((usize)((2u * z + (e >> 2)) * ry + (2u * y + ((e >> 1) & 1u))) * W + ox +
												 2u * x + (e & 1u)) * 4u;
								a[e] = (float32)mAtlas[s + 3] / 255.f;
								sa += a[e];
								for (uint32 c = 0; c < 3u; ++c)
									somme[c] += (float32)mAtlas[s + c];
							}
							auto comp = [](float32 u, float32 v) { return 1.f - (1.f - u) * (1.f - v); };
							const float32 ax = 0.25f * (comp(a[0], a[1]) + comp(a[2], a[3]) + comp(a[4], a[5]) + comp(a[6], a[7]));
							const float32 ay = 0.25f * (comp(a[0], a[2]) + comp(a[1], a[3]) + comp(a[4], a[6]) + comp(a[5], a[7]));
							const float32 az = 0.25f * (comp(a[0], a[4]) + comp(a[1], a[5]) + comp(a[2], a[6]) + comp(a[3], a[7]));
							const float32 A = ax > ay ? (ax > az ? ax : az) : (ay > az ? ay : az);
							const float32 f = sa > 1e-6f ? A / sa : 0.f; // la moyenne des enfants (somme / 8) x A / (sa / 8)
							const usize d = ((usize)(z * ry + y) * W + oxn + x) * 4u;
							for (uint32 c = 0; c < 3u; ++c)
								mAtlas[d + c] = (uint8)NkClamp(somme[c] * f + 0.5f, 0.f, 255.f);
							mAtlas[d + 3] = (uint8)NkClamp(A * 255.f + 0.5f, 0.f, 255.f);
						}
				});
				ox = oxn;
				lx = px;
				ly = py;
				lz = pz;
			}
			return true;
		}

		// (06/12/2026, cour-temps-reel-7) LE REBOND MULTIPLE (SetRebonds, voir l'en-tete). Les cones sont ceux de
		// NkComputeVoxelGINiveaux (Include/NkVoxelAO.glsli), refaits ici au processeur sur l'atlas : memes six directions
		// et poids, meme pas, meme cellule, meme filtrage trilineaire (centres des texels, bords serres comme
		// NkSamplerDesc::Clamp). Le depart est la surface du voxel (son centre avance d'un demi-voxel selon la normale de
		// l'injection), puis 1,5 voxel comme dans le shader. La radiance relue est en octets de l'atlas : albedo x opacite
		// x somme(poids x cone) s'ajoute telle quelle a l'octet direct (l'echelle giScale du shader et celle du stockage
		// s'annulent). Seuls les voxels de surface (un des six voisins vide, ou le bord de la grille) recoivent :
		// l'interieur d'un mur ne voit rien et ne doit pas eclaircir les niveaux. L'opacite ne change pas (ni l'AO ni
		// l'occultation). Une passe lit l'atlas de la precedente (Jacobi) ; NK_VOXEL_INJECTION_SERIE=1 : un fil.
		void NkVoxelAOSystem::Rebondir() {
			mLastRebondsMs = 0.f;
			mRebondsEmpreinte = 0; // (cour-temps-reel-9)
			mRebondsAtlasMs = 0.f;
			mRebondsVoxels = 0;
			const uint32 rx = mCfg.resX, ry = mCfg.resY, rz = mCfg.resZ;
			const uint32 W = 2u * rx;
			const usize total = (usize)rx * ry * rz;
			if (mRebonds == 0u || mCfg.niveaux == 0u || mUpload.Size() != total * 4u || mAlbedoRGB.Size() != total * 3u ||
				mOpacity.Size() != total)
				return;
			const NkElapsedTime t0 = NkChrono::Now();
			// le premier rebond (l'injection) : le terme source de chaque passe
			NkVector<uint8> direct;
			direct.Resize(mUpload.Size());
			memory::NkCopy(direct.Data(), mUpload.Data(), mUpload.Size());
			const math::NkVec3f mn = mCfg.minBounds;
			const float32 ex = mCfg.maxBounds.x - mn.x;
			const float32 ey = mCfg.maxBounds.y - mn.y;
			const float32 ez = mCfg.maxBounds.z - mn.z;
			const float32 vsx = ex / (float32)rx;
			const float32 vs = vsx > 0.02f ? vsx : 0.02f; // uCam.voxelMin.w, borne comme le shader
			const float32 hx = 0.25f / (float32)rx;		 // un demi-texel de l'atlas (largeur 2 resX)
			const float32 o = 1.5f * vs;
			const bool triN = mTriNormal.Size() == total * 3u;
			// un echantillon trilineaire de l'atlas (coordonnees de texture dans [0, 1]) ; s en octets (rgb et a)
			auto texel = [&](float32 u, float32 v, float32 w, float32 s[4]) {
				const float32 fx = u * (float32)W - 0.5f;
				const float32 fy = v * (float32)ry - 0.5f;
				const float32 fz = w * (float32)rz - 0.5f;
				const float32 bx = math::NkFloor(fx);
				const float32 by = math::NkFloor(fy);
				const float32 bz = math::NkFloor(fz);
				const float32 tx = fx - bx;
				const float32 ty = fy - by;
				const float32 tz = fz - bz;
				for (uint32 c = 0; c < 4u; ++c)
					s[c] = 0.f;
				for (uint32 e = 0; e < 8u; ++e) {
					int32 xi = (int32)bx + (int32)(e & 1u);
					int32 yi = (int32)by + (int32)((e >> 1) & 1u);
					int32 zi = (int32)bz + (int32)(e >> 2);
					xi = xi < 0 ? 0 : (xi > (int32)W - 1 ? (int32)W - 1 : xi);
					yi = yi < 0 ? 0 : (yi > (int32)ry - 1 ? (int32)ry - 1 : yi);
					zi = zi < 0 ? 0 : (zi > (int32)rz - 1 ? (int32)rz - 1 : zi);
					const float32 p = ((e & 1u) ? tx : 1.f - tx) * (((e >> 1) & 1u) ? ty : 1.f - ty) * ((e >> 2) ? tz : 1.f - tz);
					const usize q = ((usize)((usize)zi * ry + (usize)yi) * W + (usize)xi) * 4u;
					for (uint32 c = 0; c < 4u; ++c)
						s[c] += p * (float32)mAtlas[q + c];
				}
			};
			// NkVoxelNiveau, puis NkVoxelNiveaux (le melange de deux niveaux)
			auto niveau = [&](const float32 uv[3], uint32 n, float32 s[4]) {
				const float32 e = 1.f / (float32)(1u << n);
				float32 x = uv[0] * 0.5f * e;
				x = x > hx ? x : hx;
				x = x < 0.5f * e - hx ? x : 0.5f * e - hx;
				texel((1.f - e) + x, uv[1] * e, uv[2] * e, s);
			};
			auto niveaux = [&](const float32 uv[3], float32 lv, float32 s[4]) {
				const float32 n0 = math::NkFloor(lv);
				niveau(uv, (uint32)n0, s);
				const float32 f = lv - n0;
				if (f > 0.01f) {
					float32 s2[4];
					niveau(uv, (uint32)n0 + 1u, s2);
					for (uint32 c = 0; c < 4u; ++c)
						s[c] += (s2[c] - s[c]) * f;
				}
			};
			// NkVoxelConeNiveaux : la radiance (octets) dans rad, l'occlusion en retour
			auto cone = [&](const math::NkVec3f &P, const math::NkVec3f &d, float32 cosN, float32 rad[3]) {
				for (uint32 c = 0; c < 3u; ++c)
					rad[c] = 0.f;
				float32 occ = 0.f;
				float32 t = 0.5f * vs;
				for (int32 i = 0; i < 16; ++i) {
					if (t > 32.f * vs)
						break;
					const float32 uv[3] = {(P.x + d.x * t - mn.x) / ex, (P.y + d.y * t - mn.y) / ey, (P.z + d.z * t - mn.z) / ez};
					if (uv[0] < 0.f || uv[1] < 0.f || uv[2] < 0.f || uv[0] > 1.f || uv[1] > 1.f || uv[2] > 1.f)
						break;
					float32 dd = 1.1547f * t;
					const float32 dc = 0.5f * (o + t * cosN);
					dd = dc < dd ? dc : dd;
					dd = dd > vs ? dd : vs;
					float32 lv = math::NkLog2(dd / vs);
					lv = lv < 0.f ? 0.f : (lv > 3.f ? 3.f : lv);
					const float32 cell = vs * math::NkPow(2.f, lv);
					float32 pas = 0.4f * t;
					pas = pas > 0.5f * vs ? pas : 0.5f * vs;
					pas = pas < 1.5f * cell ? pas : 1.5f * cell;
					float32 s[4];
					niveaux(uv, lv, s);
					const float32 sa = s[3] / 255.f;
					const float32 reste = 1.f - sa;
					const float32 a = reste > 0.f ? 1.f - math::NkPow(reste, pas / cell) : 1.f;
					if (sa > 0.002f) {
						const float32 k = (1.f - occ) * a / sa;
						for (uint32 c = 0; c < 3u; ++c)
							rad[c] += k * s[c];
					}
					occ += a * (1.f - occ);
					if (occ > 0.98f)
						break;
					t += pas;
				}
				return occ;
			};
			// (06/12/2026, cour-temps-reel-9) LE CHEMIN RAPIDE DU MEME CALCUL (banc t : le rebond sous 1 500 ms, au bit).
			// 1) Les pas d'un cone (t, niveau, cellule, pas) ne dependent que de t, du cosinus (1 ou 0,5), de vs et de o :
			//    calcules UNE fois par cosinus, avec les memes expressions dans le meme ordre (plus de log2 ni de 2^lv par pas).
			// 2) L'opacite d'abord : la couleur ne compte que si sa > 0,002 (la condition de `cone`) ; lue seulement alors.
			// 3) Une opacite nulle donne reste = 1 et a = 1 - pow(1, y) = 0 exactement (pow(1, y) = 1 en C) : occ ne bouge
			//    pas, la puissance est sautee. Le resultat est celui de `cone`, au bit (l'empreinte le prouve).
			// NK_VOXEL_REBONDS_ANCIEN=1 : `cone` et l'atlas en un fil (le calcul de cour-temps-reel-7, la reference) ;
			// NK_VOXEL_REBONDS_MUTATION=1 : le chemin rapide perd la couleur d'un echantillon sur deux (la contre-epreuve).
			static const bool sAncien = getenv("NK_VOXEL_REBONDS_ANCIEN") != nullptr;
			static const bool sMutation = getenv("NK_VOXEL_REBONDS_MUTATION") != nullptr;
			// 4) (2e jet) LES PLANS : l'opacite seule (un octet par texel, 9 Mo au lieu des 36 de l'atlas) et le bloc vide (un
			//    octet dit si les huit prises d'une base ont toutes une opacite nulle) : un echantillon dans le vide ne lit plus
			//    qu'un octet. Construits a chaque passe apres l'atlas, en fils. NK_VOXEL_REBONDS_SANS_PLANS=1 : sans (le 1er jet).
			static const bool sPlans = getenv("NK_VOXEL_REBONDS_SANS_PLANS") == nullptr;
			struct PasCone {
				float32 t, lv, cell, expo, f;
				uint32 n0;
			};
			PasCone pas1[16], pas05[16];
			uint32 nPas1 = 0, nPas05 = 0;
			auto preparerPas = [&](float32 cosN, PasCone *tab, uint32 &nb) {
				nb = 0;
				float32 t = 0.5f * vs;
				for (int32 i = 0; i < 16; ++i) {
					if (t > 32.f * vs)
						break;
					float32 dd = 1.1547f * t;
					const float32 dc = 0.5f * (o + t * cosN);
					dd = dc < dd ? dc : dd;
					dd = dd > vs ? dd : vs;
					float32 lv = math::NkLog2(dd / vs);
					lv = lv < 0.f ? 0.f : (lv > 3.f ? 3.f : lv);
					const float32 cell = vs * math::NkPow(2.f, lv);
					float32 pas = 0.4f * t;
					pas = pas > 0.5f * vs ? pas : 0.5f * vs;
					pas = pas < 1.5f * cell ? pas : 1.5f * cell;
					const float32 n0 = math::NkFloor(lv);
					tab[nb] = PasCone{t, lv, cell, pas / cell, lv - n0, (uint32)n0};
					++nb;
					t += pas;
				}
			};
			preparerPas(1.f, pas1, nPas1);
			preparerPas(0.5f, pas05, nPas05);
			// les huit prises trilineaires d'un niveau (indices et poids de `texel`, dans le meme ordre) ; en deux temps :
			// la BASE (le texel de coin et les fractions), puis, si le bloc n'est pas vide, les poids et les indices
			struct Base {
				int32 bx, by, bz;
				float32 tx, ty, tz;
			};
			struct Prises {
				usize q[8];
				float32 p[8];
			};
			auto base = [&](const float32 uv[3], uint32 n, Base &b) {
				const float32 e = 1.f / (float32)(1u << n);
				float32 x = uv[0] * 0.5f * e;
				x = x > hx ? x : hx;
				x = x < 0.5f * e - hx ? x : 0.5f * e - hx;
				const float32 u = (1.f - e) + x, v = uv[1] * e, w = uv[2] * e;
				const float32 fx = u * (float32)W - 0.5f;
				const float32 fy = v * (float32)ry - 0.5f;
				const float32 fz = w * (float32)rz - 0.5f;
				const float32 bx = math::NkFloor(fx);
				const float32 by = math::NkFloor(fy);
				const float32 bz = math::NkFloor(fz);
				b.tx = fx - bx;
				b.ty = fy - by;
				b.tz = fz - bz;
				b.bx = (int32)bx;
				b.by = (int32)by;
				b.bz = (int32)bz;
			};
			// le bloc 2x2x2 de base b est-il vide ? (le plan est pris a max(b, 0) : il couvre {b, b+1} serres)
			auto blocVide = [&](const Base &b) {
				const int32 x = b.bx < 0 ? 0 : (b.bx > (int32)W - 1 ? (int32)W - 1 : b.bx);
				const int32 y = b.by < 0 ? 0 : (b.by > (int32)ry - 1 ? (int32)ry - 1 : b.by);
				const int32 z = b.bz < 0 ? 0 : (b.bz > (int32)rz - 1 ? (int32)rz - 1 : b.bz);
				return mPlanVide[(usize)((usize)z * ry + (usize)y) * W + (usize)x] != 0;
			};
			auto prises = [&](const Base &b, Prises &pr) {
				const float32 tx = b.tx, ty = b.ty, tz = b.tz;
				for (uint32 k = 0; k < 8u; ++k) {
					int32 xi = b.bx + (int32)(k & 1u);
					int32 yi = b.by + (int32)((k >> 1) & 1u);
					int32 zi = b.bz + (int32)(k >> 2);
					xi = xi < 0 ? 0 : (xi > (int32)W - 1 ? (int32)W - 1 : xi);
					yi = yi < 0 ? 0 : (yi > (int32)ry - 1 ? (int32)ry - 1 : yi);
					zi = zi < 0 ? 0 : (zi > (int32)rz - 1 ? (int32)rz - 1 : zi);
					pr.p[k] = ((k & 1u) ? tx : 1.f - tx) * (((k >> 1) & 1u) ? ty : 1.f - ty) * ((k >> 2) ? tz : 1.f - tz);
					pr.q[k] = (usize)((usize)zi * ry + (usize)yi) * W + (usize)xi; // l'indice du texel (x 4 dans l'atlas)
				}
			};
			auto canal = [&](const Prises &pr, uint32 c) {
				float32 s = 0.f;
				for (uint32 k = 0; k < 8u; ++k)
					s += pr.p[k] * (float32)mAtlas[pr.q[k] * 4u + c];
				return s;
			};
			// l'opacite par son plan (les memes octets que mAtlas[.. + 3], la meme somme)
			auto canalA = [&](const Prises &pr) {
				float32 s = 0.f;
				for (uint32 k = 0; k < 8u; ++k)
					s += pr.p[k] * (float32)mPlanAlpha[pr.q[k]];
				return s;
			};
			auto coneRapide = [&](const math::NkVec3f &P, const math::NkVec3f &d, const PasCone *tab, uint32 nb,
								  float32 rad[3]) {
				for (uint32 c = 0; c < 3u; ++c)
					rad[c] = 0.f;
				float32 occ = 0.f;
				for (uint32 i = 0; i < nb; ++i) {
					const PasCone &pc = tab[i];
					const float32 t = pc.t;
					const float32 uv[3] = {(P.x + d.x * t - mn.x) / ex, (P.y + d.y * t - mn.y) / ey, (P.z + d.z * t - mn.z) / ez};
					if (uv[0] < 0.f || uv[1] < 0.f || uv[2] < 0.f || uv[0] > 1.f || uv[1] > 1.f || uv[2] > 1.f)
						break;
					Base b0, b1{};
					base(uv, pc.n0, b0);
					const bool deux = pc.f > 0.01f;
					if (deux)
						base(uv, pc.n0 + 1u, b1);
					// les blocs vides : l'opacite vaut 0 exactement (s3 = 0 + (0 - 0) f), comme plus bas
					if (sPlans && blocVide(b0) && (!deux || blocVide(b1)))
						continue;
					Prises p0, p1;
					prises(b0, p0);
					if (deux)
						prises(b1, p1);
					float32 s3 = sPlans ? canalA(p0) : canal(p0, 3u);
					if (deux)
						s3 += ((sPlans ? canalA(p1) : canal(p1, 3u)) - s3) * pc.f;
					if (s3 == 0.f)
						continue; // a = 0 : occ ne bouge pas (voir plus haut) ; t avance avec le tableau
					const float32 sa = s3 / 255.f;
					const float32 reste = 1.f - sa;
					const float32 a = reste > 0.f ? 1.f - math::NkPow(reste, pc.expo) : 1.f;
					if (sa > 0.002f && !(sMutation && (i & 1u))) {
						const float32 k = (1.f - occ) * a / sa;
						for (uint32 c = 0; c < 3u; ++c) {
							float32 s = canal(p0, c);
							if (deux)
								s += (canal(p1, c) - s) * pc.f;
							rad[c] += k * s;
						}
					}
					occ += a * (1.f - occ);
					if (occ > 0.98f)
						break;
				}
				return occ;
			};
			auto coneChoisi = [&](const math::NkVec3f &P, const math::NkVec3f &d, float32 cosN, float32 rad[3]) {
				if (sAncien)
					return cone(P, d, cosN, rad);
				return cosN > 0.75f ? coneRapide(P, d, pas1, nPas1, rad) : coneRapide(P, d, pas05, nPas05, rad);
			};
			static const bool sSerie = getenv("NK_VOXEL_INJECTION_SERIE") != nullptr;
			NkVector<uint32> surfTranche;
			surfTranche.Resize(rz);
			for (uint32 z = 0; z < rz; z++)
				surfTranche[z] = 0;
			for (uint32 passe = 0; passe < mRebonds; ++passe) {
				const NkElapsedTime tA = NkChrono::Now(); // (cour-temps-reel-9) la part de l'atlas et des plans
				if (!ConstruireAtlas(mUpload, !sAncien)) // (cour-temps-reel-9) en fils, sauf l ancien calcul
					break;
				if (!sAncien && sPlans) {
					// (cour-temps-reel-9) les plans (voir plus haut), tranche z par tranche z en fils
					const usize nt = (usize)W * ry * rz;
					mPlanAlpha.Resize(nt);
					mPlanVide.Resize(nt);
					threading::NkThreadPool &poolP = Groupe();
					poolP.ParallelFor((nk_size)rz, [&](nk_size zz) {
						const usize z0 = (usize)zz;
						for (usize i = z0 * ry * W; i < (z0 + 1) * ry * W; ++i)
							mPlanAlpha[i] = mAtlas[i * 4u + 3u];
					}, (nk_size)1);
					poolP.Join();
					poolP.ParallelFor((nk_size)rz, [&](nk_size zz) {
						const uint32 z = (uint32)zz, z1 = z + 1u < rz ? z + 1u : z;
						for (uint32 y = 0; y < ry; ++y) {
							const uint32 y1 = y + 1u < ry ? y + 1u : y;
							for (uint32 x = 0; x < W; ++x) {
								const uint32 x1 = x + 1u < W ? x + 1u : x;
								const usize a00 = ((usize)z * ry + y) * W, a01 = ((usize)z * ry + y1) * W;
								const usize a10 = ((usize)z1 * ry + y) * W, a11 = ((usize)z1 * ry + y1) * W;
								const uint32 o = (uint32)mPlanAlpha[a00 + x] | (uint32)mPlanAlpha[a00 + x1] |
												 (uint32)mPlanAlpha[a01 + x] | (uint32)mPlanAlpha[a01 + x1] |
												 (uint32)mPlanAlpha[a10 + x] | (uint32)mPlanAlpha[a10 + x1] |
												 (uint32)mPlanAlpha[a11 + x] | (uint32)mPlanAlpha[a11 + x1];
								mPlanVide[a00 + x] = (uint8)(o == 0u ? 1u : 0u);
							}
						}
					}, (nk_size)1);
					poolP.Join();
				}
				mRebondsAtlasMs += (float32)(NkChrono::Now() - tA).ToMilliseconds();
				auto tranche = [&](nk_size zz) {
					const uint32 z = (uint32)zz;
					uint32 nb = 0;
					for (uint32 y = 0; y < ry; y++) {
						for (uint32 x = 0; x < rx; x++) {
							const usize vi = ((usize)z * ry + y) * rx + x;
							const uint8 op = mOpacity[vi];
							if (op == 0)
								continue;
							bool surface = x == 0 || y == 0 || z == 0 || x + 1 == rx || y + 1 == ry || z + 1 == rz;
							if (!surface)
								surface = mOpacity[vi - 1] == 0 || mOpacity[vi + 1] == 0 || mOpacity[vi - rx] == 0 ||
										  mOpacity[vi + rx] == 0 || mOpacity[vi - (usize)rx * ry] == 0 ||
										  mOpacity[vi + (usize)rx * ry] == 0;
							if (!surface)
								continue;
							nb++;
							// la normale de l'injection (InjectLighting)
							math::NkVec3f n = VoxelGradientNormal(x, y, z);
							if (triN) {
								const float32 nx = mTriNormal[vi * 3 + 0];
								const float32 ny = mTriNormal[vi * 3 + 1];
								const float32 nz = mTriNormal[vi * 3 + 2];
								const float32 nl = math::NkSqrt(nx * nx + ny * ny + nz * nz);
								if (nl > 0.3f)
									n = math::NkVec3f{nx / nl, ny / nl, nz / nl};
							}
							// le repere des cones (NkComputeVoxelGINiveaux)
							math::NkVec3f T{1.f, 0.f, 0.f};
							if (n.y < 0.99f && n.y > -0.99f) {
								const float32 tl = math::NkSqrt(n.z * n.z + n.x * n.x);
								if (tl > 1e-6f)
									T = math::NkVec3f{n.z / tl, 0.f, -n.x / tl};
							}
							math::NkVec3f B{n.y * T.z - n.z * T.y, n.z * T.x - n.x * T.z, n.x * T.y - n.y * T.x};
							const float32 bl = math::NkSqrt(B.x * B.x + B.y * B.y + B.z * B.z);
							if (bl > 1e-6f)
								B = math::NkVec3f{B.x / bl, B.y / bl, B.z / bl};
							const math::NkVec3f c = VoxelCenterWorld(x, y, z);
							const float32 dep = 0.5f * vs + o;
							const math::NkVec3f P{c.x + n.x * dep, c.y + n.y * dep, c.z + n.z * dep};
							static const float32 kT[5] = {0.8660f, 0.2676f, -0.7006f, -0.7006f, 0.2676f};
							static const float32 kB[5] = {0.f, 0.8236f, 0.5090f, -0.5090f, -0.8236f};
							float32 G[3] = {0.f, 0.f, 0.f};
							float32 r[3];
							coneChoisi(P, n, 1.f, r); // (cour-temps-reel-9) le chemin rapide, ou cone (ANCIEN)
							for (uint32 k = 0; k < 3u; ++k)
								G[k] += 0.25f * r[k];
							for (uint32 j = 0; j < 5u; ++j) {
								math::NkVec3f d{n.x * 0.5f + T.x * kT[j] + B.x * kB[j], n.y * 0.5f + T.y * kT[j] + B.y * kB[j],
												n.z * 0.5f + T.z * kT[j] + B.z * kB[j]};
								const float32 dl = math::NkSqrt(d.x * d.x + d.y * d.y + d.z * d.z);
								d = math::NkVec3f{d.x / dl, d.y / dl, d.z / dl};
								coneChoisi(P, d, 0.5f, r);
								for (uint32 k = 0; k < 3u; ++k)
									G[k] += 0.15f * r[k];
							}
							const float32 a = (float32)op / 255.f;
							for (uint32 k = 0; k < 3u; ++k) {
								const float32 alb = (float32)mAlbedoRGB[vi * 3 + k] / 255.f;
								const float32 v = (float32)direct[vi * 4 + k] + alb * a * G[k] + 0.5f;
								mUpload[vi * 4 + k] = (uint8)NkClamp(v, 0.f, 255.f);
							}
						}
					}
					surfTranche[z] = nb;
				};
				if (sSerie) {
					for (uint32 z = 0; z < rz; z++)
						tranche((nk_size)z);
				} else {
					threading::NkThreadPool &pool = Groupe();
					pool.ParallelFor((nk_size)rz, tranche, (nk_size)1);
					pool.Join();
				}
			}
			uint32 nb = 0;
			for (uint32 z = 0; z < rz; z++)
				nb += surfTranche[z];
			mRebondsVoxels = nb;
			mLastRebondsMs = (float32)(NkChrono::Now() - t0).ToMilliseconds();
			// (06/12/2026, cour-temps-reel-9) l'empreinte de la grille rebondie (FNV-1a 32 bits), hors du chronometre
			uint32 h = 2166136261u;
			for (usize i = 0; i < mUpload.Size(); ++i) {
				h ^= (uint32)mUpload[i];
				h *= 16777619u;
			}
			mRebondsEmpreinte = h;
		}

		// La part du ciel vue depuis un voxel : `mCielRayons` directions reparties en
		// cosinus autour de la normale (suite de Hammersley, rayon r = sqrt(u), angle
		// 2 pi v : la densite est proportionnelle au cosinus, la moyenne des visibilites
		// est donc directement la part de l'irradiance). Un rayon voit le ciel s'il sort
		// de la grille en montant sans s'etre accumule plus de 90 % d'opacite ; vers le
		// bas, il trouverait le sol hors de la grille : compte comme sombre.
		float32 NkVoxelAOSystem::CielVisible(const math::NkVec3f &c, const math::NkVec3f &n) const {
			const math::NkVec3f size = mCfg.maxBounds - mCfg.minBounds;
			const float32 vs = size.x / (float32)mCfg.resX;
			const float32 pas = vs * 1.5f;
			// base orthonormee autour de n
			const math::NkVec3f ax = (n.y < 0.9f && n.y > -0.9f) ? math::NkVec3f{0.f, 1.f, 0.f} : math::NkVec3f{1.f, 0.f, 0.f};
			math::NkVec3f t{ax.y * n.z - ax.z * n.y, ax.z * n.x - ax.x * n.z, ax.x * n.y - ax.y * n.x};
			const float32 tl = math::NkSqrt(t.x * t.x + t.y * t.y + t.z * t.z);
			t = math::NkVec3f{t.x / tl, t.y / tl, t.z / tl};
			const math::NkVec3f b{n.y * t.z - n.z * t.y, n.z * t.x - n.x * t.z, n.x * t.y - n.y * t.x};
			const uint32 K = mCielRayons;
			uint32 vus = 0;
			const uint32 pasMax = (uint32)(math::NkSqrt(size.x * size.x + size.y * size.y + size.z * size.z) / pas) + 2u;
			for (uint32 k = 0; k < K; ++k) {
				// Hammersley : u = (k + 0,5) / K, v = inverse binaire de k
				uint32 bits = k;
				bits = (bits << 16u) | (bits >> 16u);
				bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
				bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
				bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
				bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
				const float32 u = ((float32)k + 0.5f) / (float32)K;
				const float32 v = (float32)bits * 2.3283064365386963e-10f;
				const float32 r = math::NkSqrt(u), phi = 6.2831853f * v;
				const float32 lx = r * math::NkCos(phi), ly = r * math::NkSin(phi);
				const float32 lz = math::NkSqrt(1.f - u > 0.f ? 1.f - u : 0.f);
				const math::NkVec3f d{t.x * lx + b.x * ly + n.x * lz, t.y * lx + b.y * ly + n.y * lz,
									  t.z * lx + b.z * ly + n.z * lz};
				float32 bloque = 0.f;
				bool sorti = false;
				for (uint32 i = 2; i < pasMax; ++i) {
					const float32 s = pas * (float32)i;
					const math::NkVec3f p{c.x + d.x * s, c.y + d.y * s, c.z + d.z * s};
					if (p.x < mCfg.minBounds.x || p.y < mCfg.minBounds.y || p.z < mCfg.minBounds.z ||
						p.x >= mCfg.maxBounds.x || p.y >= mCfg.maxBounds.y || p.z >= mCfg.maxBounds.z) {
						sorti = true;
						break;
					}
					const float32 o = OpacityAtWorld(p);
					bloque = bloque + o * (1.f - bloque);
					if (bloque > 0.9f)
						break;
				}
				if (sorti && d.y > 0.f && bloque <= 0.9f)
					++vus;
			}
			return (float32)vus / (float32)K;
		}

		// Flou en boite separable (trois passes X, Y, Z ; somme glissante), rayon mFiltre,
		// bords en repli sur le dernier voxel. Sur rgba8, arrondi au plus proche.
		void NkVoxelAOSystem::Filtrer(NkVector<uint8> &rgba) const {
			const uint32 rx = mCfg.resX, ry = mCfg.resY, rz = mCfg.resZ;
			const int32 r = (int32)mFiltre;
			if (r <= 0 || rgba.Size() != (usize)rx * ry * rz * 4)
				return;
			const uint32 nMax = rx > ry ? (rx > rz ? rx : rz) : (ry > rz ? ry : rz);
			NkVector<uint32> ligne;
			ligne.Resize((usize)nMax * 4);
			const uint32 diam = (uint32)(2 * r + 1);
			// une passe le long d'un axe : n voxels, pas `pas` (en voxels) entre deux voisins
			auto passe = [&](uint32 base, uint32 n, uint32 pas) {
				for (uint32 i = 0; i < n; ++i)
					for (uint32 c = 0; c < 4; ++c)
						ligne[i * 4 + c] = rgba[(base + i * pas) * 4 + c];
				// L'OPACITE (a) se DILATE (maximum sur la fenetre) : une moyenne diviserait
				// un mur d'un voxel par trois et le rendrait translucide -- la lumiere
				// passerait. La radiance (rgb), elle, se moyenne.
				for (uint32 i = 0; i < n; ++i) {
					uint32 m = 0;
					for (int32 k = -r; k <= r; ++k) {
						const int32 j = (int32)i + k;
						if (j < 0 || j >= (int32)n)
							continue;
						const uint32 v = ligne[(uint32)j * 4 + 3];
						if (v > m)
							m = v;
					}
					rgba[(base + i * pas) * 4 + 3] = (uint8)m;
				}
				for (uint32 c = 0; c < 3; ++c) {
					uint32 somme = 0;
					for (int32 k = -r; k <= r; ++k) {
						const int32 j = k < 0 ? 0 : (k >= (int32)n ? (int32)n - 1 : k);
						somme += ligne[(uint32)j * 4 + c];
					}
					for (uint32 i = 0; i < n; ++i) {
						rgba[(base + i * pas) * 4 + c] = (uint8)((somme + diam / 2) / diam);
						const int32 sortant = (int32)i - r, entrant = (int32)i + r + 1;
						const int32 js = sortant < 0 ? 0 : (sortant >= (int32)n ? (int32)n - 1 : sortant);
						const int32 je = entrant < 0 ? 0 : (entrant >= (int32)n ? (int32)n - 1 : entrant);
						somme = somme - ligne[(uint32)js * 4 + c] + ligne[(uint32)je * 4 + c];
					}
				}
			};
			for (uint32 z = 0; z < rz; ++z)
				for (uint32 y = 0; y < ry; ++y)
					passe((z * ry + y) * rx, rx, 1u);
			for (uint32 z = 0; z < rz; ++z)
				for (uint32 x = 0; x < rx; ++x)
					passe(z * ry * rx + x, ry, rx);
			for (uint32 y = 0; y < ry; ++y)
				for (uint32 x = 0; x < rx; ++x)
					passe(y * rx + x, rz, rx * ry);
		}

		bool NkVoxelAOSystem::ResetBounds() {
			Attendre();
			if (!mBoundsCustom)
				return true;
			if (!ApplyConfig(mCfgInit))
				return false;
			mBoundsCustom = false;
			return true;
		}

		void NkVoxelAOSystem::RegisterTriangle(const math::NkVec3f &a, const math::NkVec3f &b, const math::NkVec3f &c,
											   const math::NkVec3f &albedo, float32 opacity, bool deuxSens, bool ancienneCouv) {
			NkVoxelTri t;
			t.a = a;
			t.b = b;
			t.c = c;
			t.albedo = albedo;
			t.opacity = opacity;
			t.deuxSens = deuxSens; // (cour-temps-reel-39) lu seulement par « F »
			t.ancienneCouv = ancienneCouv; // (cour-temps-reel-40) lu seulement par « P »
			mTris.PushBack(t);
			mDirty = true;
		}

		namespace {
			// RECOUVREMENT TRIANGLE-BOITE (Akenine-Moller, « Fast 3D Triangle-Box
			// Overlap Testing », JGT 2001) : 13 axes separateurs -- les 3 axes de la
			// boite, la normale du triangle, et les 9 produits aretes x axes. La boite
			// est centree a l'origine (sommets deja translates), demi-tailles h.
			inline float32 VxMin3(float32 a, float32 b, float32 c) {
				return a < b ? (a < c ? a : c) : (b < c ? b : c);
			}
			inline float32 VxMax3(float32 a, float32 b, float32 c) {
				return a > b ? (a > c ? a : c) : (b > c ? b : c);
			}
			inline float32 VxAbs(float32 x) {
				return x < 0.f ? -x : x;
			}
			bool VxAxeSepare(const math::NkVec3f &ax, const math::NkVec3f &v0, const math::NkVec3f &v1,
							 const math::NkVec3f &v2, const math::NkVec3f &h) {
				const float32 p0 = ax.x * v0.x + ax.y * v0.y + ax.z * v0.z;
				const float32 p1 = ax.x * v1.x + ax.y * v1.y + ax.z * v1.z;
				const float32 p2 = ax.x * v2.x + ax.y * v2.y + ax.z * v2.z;
				const float32 r = h.x * VxAbs(ax.x) + h.y * VxAbs(ax.y) + h.z * VxAbs(ax.z);
				return VxMin3(p0, p1, p2) > r || VxMax3(p0, p1, p2) < -r;
			}
			bool VxTriBoite(const math::NkVec3f &v0, const math::NkVec3f &v1, const math::NkVec3f &v2,
							const math::NkVec3f &h, const math::NkVec3f &n) {
				// axes de la boite
				if (VxMin3(v0.x, v1.x, v2.x) > h.x || VxMax3(v0.x, v1.x, v2.x) < -h.x)
					return false;
				if (VxMin3(v0.y, v1.y, v2.y) > h.y || VxMax3(v0.y, v1.y, v2.y) < -h.y)
					return false;
				if (VxMin3(v0.z, v1.z, v2.z) > h.z || VxMax3(v0.z, v1.z, v2.z) < -h.z)
					return false;
				// plan du triangle
				const float32 d = n.x * v0.x + n.y * v0.y + n.z * v0.z;
				const float32 r = h.x * VxAbs(n.x) + h.y * VxAbs(n.y) + h.z * VxAbs(n.z);
				if (VxAbs(d) > r)
					return false;
				// 9 produits aretes x axes
				const math::NkVec3f e[3] = {{v1.x - v0.x, v1.y - v0.y, v1.z - v0.z},
											{v2.x - v1.x, v2.y - v1.y, v2.z - v1.z},
											{v0.x - v2.x, v0.y - v2.y, v0.z - v2.z}};
				for (int32 i = 0; i < 3; ++i) {
					const math::NkVec3f &E = e[i];
					const math::NkVec3f axes[3] = {{0.f, -E.z, E.y}, {E.z, 0.f, -E.x}, {-E.y, E.x, 0.f}};
					for (int32 k = 0; k < 3; ++k)
						if (VxAxeSepare(axes[k], v0, v1, v2, h))
							return false;
				}
				return true;
			}
		} // namespace

		uint32 NkVoxelAOSystem::VoxelizeTriangles() {
			const uint32 total = mCfg.resX * mCfg.resY * mCfg.resZ;
			if (mOpacity.Size() != total)
				return 0;
			mTriNormal.Resize(total * 3);
			memory::NkSet(mTriNormal.Data(), 0, sizeof(float32) * total * 3);
			const math::NkVec3f size = mCfg.maxBounds - mCfg.minBounds;
			const math::NkVec3f vs{size.x / (float32)mCfg.resX, size.y / (float32)mCfg.resY, size.z / (float32)mCfg.resZ};
			const math::NkVec3f h{vs.x * 0.5f, vs.y * 0.5f, vs.z * 0.5f};
			uint32 marques = 0;
			// (cour-temps-reel-6) la couverture : ses deux sommes par voxel, a zero ; sans elle, rien n'est alloue
			uint32 echantillonnes = 0;
			if (mCouverture) {
				mCouvPlus.Resize(total);
				mCouvMoins.Resize(total);
				memory::NkSet(mCouvPlus.Data(), 0, sizeof(float32) * total);
				memory::NkSet(mCouvMoins.Data(), 0, sizeof(float32) * total);
			}
			// (08/12/2026, cour-temps-reel-37) LA COUVERTURE PAR AXE (NK_VOXEL_COUV_AXES=1). Les deux sommes ci-dessus melent
			// les axes : la face +x et la face +z d'un pied de chaise vont dans la meme somme « plus » (un pied de 3 cm y vaut
			// 2 x 0,15 = 0,30 de son voxel de 20 cm, et un barreau qui le croise y ajoute sa part). Ici, six sommes (x+, x-,
			// y+, y-, z+, z-) : chaque echantillon ajoute a CHAQUE axe la part projetee de sa face (|n_a| / face_a), et
			// l'opacite est la plus grande des six (la part du voxel que l'objet cache vraiment, vu de face) : un plateau de
			// 3 cm couvre son voxel en y (1), un pied de 3 cm n'en cache que 0,15 en x et en z. « K » (la contre-epreuve) :
			// les memes six sommes recombinees comme avant (plus = x+ + y+ + z+) : doit rendre le temoin. Sans la variable :
			// rien n'est alloue, le chemin d'avant au bit.
			// (08/12/2026, cour-temps-reel-38) « D » (AXE DOMINANT SEUL, couvAxes 3) : les six sommes separees, mais chaque
			// echantillon n'ajoute qu'a l'axe et au sens de sa normale dominante (sans les composantes mineures des triangles
			// penches) ; opacite = la plus grande des six, comme « 1 ». Sert a dire si les pixels que « 1 » eloigne du
			// traceur viennent des triangles penches. Les faces alignees sur les axes rendent la meme chose qu'avec « 1 ».
			// const char *vAxes = getenv("NK_VOXEL_COUV_AXES"); // (avant -41 : la garde std comptait cette ligne neuve)
			const char *vAxes = env::GetEnvVar("NK_VOXEL_COUV_AXES"); // (cour-temps-reel-41) meme contrat : nullptr si absente
			// const int32 couvAxes = (!mCouverture || vAxes == nullptr || vAxes[0] == 0) ? 0 : (vAxes[0] == 'K' ? 2 : 1); // (avant -38)
			// (08/12/2026, cour-temps-reel-39) « F » (couvAxes 4) : comme « 1 », mais un triangle marque deuxSens (une
			// feuille : une seule face, ouverte) ajoute sa part de chaque axe aux DEUX sens de cet axe. Avec « 1 », un
			// nuage de feuilles d'orientations melees partage sa surface entre x+ et x- ; la plus grande des six sommes
			// n'en garde qu'une moitie et le feuillage devient trop transparent (-38 : 94 % des pixels que « 1 » eloigne
			// du traceur sont trop clairs, 85 % sous la pergola). Un objet ferme (pied, plateau) n'est pas marque : ses
			// deux faces opposees remplissent deja les deux sens. Rien d'autre ne change (normales, albedo, plus/moins).
			// const int32 couvAxes = (!mCouverture || vAxes == nullptr || vAxes[0] == 0)
			//						   ? 0
			//						   : (vAxes[0] == 'K' ? 2 : (vAxes[0] == 'D' ? 3 : 1)); // (avant -39)
			// (08/12/2026, cour-temps-reel-40) « P » (couvAxes 5) : comme « 1 », mais un voxel couvert par un triangle marque
			// ancienneCouv (la pergola, -39 : plus transparente sous « 1 », elle laisserait trop de lumiere dessous) garde
			// l'ancien calcul, le plus grand des deux sens (plus, moins) ; tous les autres, la plus grande des six sommes.
			// const int32 couvAxes =
			//	(!mCouverture || vAxes == nullptr || vAxes[0] == 0)
			//		? 0
			//		: (vAxes[0] == 'K' ? 2 : (vAxes[0] == 'D' ? 3 : (vAxes[0] == 'F' ? 4 : 1))); // (avant -40)
			// const int32 couvAxes =
			//	(!mCouverture || vAxes == nullptr || vAxes[0] == 0)
			//		? 0
			//		: (vAxes[0] == 'K' ? 2 : (vAxes[0] == 'D' ? 3 : (vAxes[0] == 'F' ? 4 : (vAxes[0] == 'P' ? 5 : 1)))); // (avant -44)
			// (08/12/2026, cour-temps-reel-44, decision du coordinateur) « P » (5) devient le DEFAUT de la couverture :
			// variable absente ou vide -> 5. Mesure (-40, -41, -43) : tirets du parquet de la cour 1,90 -> 1,30 fois le
			// traceur (seuil 1,45), 0,13 % de pixels eloignes de plus de 4 niveaux, ecart moyen 15,779 -> 15,727 ;
			// le bruit de l'ancien chemin C est prouve sur 8 courses. Une valeur explicite rejoue l'ancien chemin
			// (« A » ou « 0 » : couvAxes 0, retour en arriere et contre-epreuve) ou les autres (K, D, F, 1, P).
			const int32 couvAxes =
				!mCouverture
					? 0
					: ((vAxes == nullptr || vAxes[0] == 0)
						   ? 5
						   : ((vAxes[0] == 'A' || vAxes[0] == '0')
								  ? 0
								  : (vAxes[0] == 'K' ? 2 : (vAxes[0] == 'D' ? 3 : (vAxes[0] == 'F' ? 4 : (vAxes[0] == 'P' ? 5 : 1))))));
			NkVector<float32> couv6;
			if (couvAxes != 0) {
				couv6.Resize(total * 6u);
				memory::NkSet(couv6.Data(), 0, sizeof(float32) * total * 6u);
			}
			NkVector<uint8> ancienne; // (cour-temps-reel-40) « P » : 1 = ce voxel garde l'ancien calcul
			if (couvAxes == 5) {
				ancienne.Resize(total);
				memory::NkSet(ancienne.Data(), 0, total);
			}
			for (uint32 ti = 0; ti < mTris.Size(); ++ti) {
				const NkVoxelTri &T = mTris[ti];
				math::NkVec3f mn{VxMin3(T.a.x, T.b.x, T.c.x), VxMin3(T.a.y, T.b.y, T.c.y), VxMin3(T.a.z, T.b.z, T.c.z)};
				math::NkVec3f mx{VxMax3(T.a.x, T.b.x, T.c.x), VxMax3(T.a.y, T.b.y, T.c.y), VxMax3(T.a.z, T.b.z, T.c.z)};
				uint32 x0, y0, z0, x1, y1, z1;
				if (!WorldToVoxelRange(mn, mx, x0, y0, z0, x1, y1, z1))
					continue;
				const math::NkVec3f e0{T.b.x - T.a.x, T.b.y - T.a.y, T.b.z - T.a.z};
				const math::NkVec3f e1{T.c.x - T.a.x, T.c.y - T.a.y, T.c.z - T.a.z};
				math::NkVec3f n{e0.y * e1.z - e0.z * e1.y, e0.z * e1.x - e0.x * e1.z, e0.x * e1.y - e0.y * e1.x};
				const float32 nl = math::NkSqrt(n.x * n.x + n.y * n.y + n.z * n.z);
				if (nl < 1e-12f)
					continue; // triangle degenere : aucune surface
				const math::NkVec3f nu{n.x / nl, n.y / nl, n.z / nl};
				const uint8 op = (uint8)NkClamp(T.opacity * 255.f, 0.f, 255.f);
				const uint8 ar = (uint8)NkClamp(T.albedo.x * 255.f, 0.f, 255.f);
				const uint8 ag = (uint8)NkClamp(T.albedo.y * 255.f, 0.f, 255.f);
				const uint8 ab = (uint8)NkClamp(T.albedo.z * 255.f, 0.f, 255.f);
				// (03/12/2026, cour-temps-reel-6) LA COUVERTURE (SetCouverture) : un petit triangle (pas plus de deux
				// voxels sur deux axes au moins) est echantillonne au quart de voxel (N x N sous-triangles, un echantillon
				// au centre de chacun) ; chaque voxel recoit la part de sa face qu'il couvre, sommee par sens de la normale
				// dominante (mCouvPlus, mCouvMoins ; l'opacite finale, apres la boucle, est le plus grand des deux sens).
				// L'albedo du voxel reste celui du triangle qui le couvre le plus (mOpacity tient ce maximum pendant la
				// boucle, comme le chemin plein). Les grands triangles prennent le chemin plein ci-dessous.
				// (1er essai, banc c 18:51 : « petit » se lisait sur la boite du triangle -- les ventelles de la pergola, de
				// biais sur 23 m, y depassaient deux voxels en x ET en z et prenaient le chemin plein ; la couche restait a
				// 255.) « Petit » se lit sur la HAUTEUR du triangle (2 x aire / plus grand cote) : un ruban fin, une feuille,
				// une lame sont echantillonnes ; un mur, un sol (hauteur de plus de deux voxels) restent pleins.
				const math::NkVec3f e2{T.c.x - T.b.x, T.c.y - T.b.y, T.c.z - T.b.z};
				const float32 l0 = math::NkSqrt(e0.x * e0.x + e0.y * e0.y + e0.z * e0.z);
				const float32 l1 = math::NkSqrt(e1.x * e1.x + e1.y * e1.y + e1.z * e1.z);
				const float32 l2 = math::NkSqrt(e2.x * e2.x + e2.y * e2.y + e2.z * e2.z);
				const float32 lmax = VxMax3(l0, l1, l2);
				if (mCouverture && nl / lmax < 2.f * VxMin3(vs.x, vs.y, vs.z)) {
					{
						const float32 ax = VxAbs(nu.x), ay = VxAbs(nu.y), az = VxAbs(nu.z);
						float32 nd = ax, face = vs.y * vs.z, sens = nu.x; // la composante dominante et la face qui lui fait face
						uint32 aDom = 0; // (cour-temps-reel-38) l'axe dominant, pour « D »
						if (ay >= nd) {
							nd = ay;
							face = vs.x * vs.z;
							sens = nu.y;
							aDom = 1;
						}
						if (az >= nd) {
							nd = az;
							face = vs.x * vs.y;
							sens = nu.z;
							aDom = 2;
						}
						NkVector<float32> &somme = sens >= 0.f ? mCouvPlus : mCouvMoins;
						const float32 pasE = 0.25f * VxMin3(vs.x, vs.y, vs.z);
						int32 N = (int32)(lmax / pasE) + 1;
						N = N > 256 ? 256 : N;
						const float32 inv = 1.f / (float32)N;
						// la part de face d'un echantillon : (aire / N^2) x composante dominante / face, x l'opacite du triangle
						const float32 part = (0.5f * nl * inv * inv) * nd / face * (T.opacity > 0.f ? T.opacity : 0.f);
						uint32 lvi[64];
						float32 lcov[64];
						int32 nloc = 0;
						// (cour-temps-reel-37) la part de chaque axe rapportee a celle de l'axe dominant : (|n_a| / face_a) / (nd / face)
						const float32 rAx[3] = {VxAbs(nu.x) / (vs.y * vs.z) * face / nd, VxAbs(nu.y) / (vs.x * vs.z) * face / nd,
												VxAbs(nu.z) / (vs.x * vs.y) * face / nd};
						const uint32 sAx[3] = {nu.x < 0.f ? 1u : 0u, nu.y < 0.f ? 1u : 0u, nu.z < 0.f ? 1u : 0u};
						auto vider = [&]() {
							for (int32 k = 0; k < nloc; ++k) {
								const uint32 vi = lvi[k];
								const float32 cv = lcov[k];
								somme[vi] += cv;
								if (couvAxes == 3) // (cour-temps-reel-38) « D » : l'axe dominant seul (rAx[aDom] vaut 1)
									couv6[vi * 6u + 2u * aDom + sAx[aDom]] += cv;
								else if (couvAxes == 4 && T.deuxSens) // (cour-temps-reel-39) « F » : une feuille, les deux sens
									for (uint32 a = 0; a < 3u; ++a) {
										couv6[vi * 6u + 2u * a + 0u] += cv * rAx[a];
										couv6[vi * 6u + 2u * a + 1u] += cv * rAx[a];
									}
								else if (couvAxes != 0) // (cour-temps-reel-37) les six sommes (« F » hors feuilles aussi, -39)
									for (uint32 a = 0; a < 3u; ++a)
										couv6[vi * 6u + 2u * a + sAx[a]] += cv * rAx[a];
								if (couvAxes == 5 && T.ancienneCouv) // (cour-temps-reel-40) « P » : ce voxel garde l'ancien calcul
									ancienne[vi] = 1u;
								const uint8 o = (uint8)(cv < 1.f ? cv * 255.f + 0.5f : 255.f);
								if (o > mOpacity[vi]) {
									if (mOpacity[vi] == 0)
										++marques;
									mOpacity[vi] = o;
									mAlbedoRGB[vi * 3 + 0] = ar;
									mAlbedoRGB[vi * 3 + 1] = ag;
									mAlbedoRGB[vi * 3 + 2] = ab;
								}
								if (op >= 128) { // la normale, ponderee par la couverture
									const float32 w = cv < 1.f ? cv : 1.f;
									mTriNormal[vi * 3 + 0] += nu.x * w;
									mTriNormal[vi * 3 + 1] += nu.y * w;
									mTriNormal[vi * 3 + 2] += nu.z * w;
								}
							}
							nloc = 0;
						};
						for (int32 i = 0; i < N; ++i)
							for (int32 j = 0; j < N - i; ++j)
								for (int32 s2 = 0; s2 < 2; ++s2) {
									if (s2 == 1 && i + j >= N - 1)
										continue; // le sous-triangle « bas » n'existe que sous la diagonale
									const float32 u = ((float32)i + (s2 ? 0.6666667f : 0.3333333f)) * inv;
									const float32 v = ((float32)j + (s2 ? 0.6666667f : 0.3333333f)) * inv;
									const float32 fx = (T.a.x + e0.x * u + e1.x * v - mCfg.minBounds.x) / vs.x;
									const float32 fy = (T.a.y + e0.y * u + e1.y * v - mCfg.minBounds.y) / vs.y;
									const float32 fz = (T.a.z + e0.z * u + e1.z * v - mCfg.minBounds.z) / vs.z;
									if (!(fx >= 0.f && fy >= 0.f && fz >= 0.f))
										continue; // hors de la grille (ou NaN)
									const uint32 ix = (uint32)fx, iy = (uint32)fy, iz = (uint32)fz;
									if (ix >= mCfg.resX || iy >= mCfg.resY || iz >= mCfg.resZ)
										continue;
									const uint32 vi = (iz * mCfg.resY + iy) * mCfg.resX + ix;
									int32 k = 0;
									while (k < nloc && lvi[k] != vi)
										++k;
									if (k == nloc) {
										if (nloc == 64) {
											vider();
											k = 0;
										}
										lvi[nloc] = vi;
										lcov[nloc] = 0.f;
										++nloc;
									}
									lcov[k] += part;
								}
						vider();
						++echantillonnes;
						continue;
					}
				}
				for (uint32 z = z0; z <= z1; ++z)
					for (uint32 y = y0; y <= y1; ++y)
						for (uint32 x = x0; x <= x1; ++x) {
							const math::NkVec3f c{mCfg.minBounds.x + ((float32)x + 0.5f) * vs.x,
												  mCfg.minBounds.y + ((float32)y + 0.5f) * vs.y,
												  mCfg.minBounds.z + ((float32)z + 0.5f) * vs.z};
							const math::NkVec3f v0{T.a.x - c.x, T.a.y - c.y, T.a.z - c.z};
							const math::NkVec3f v1{T.b.x - c.x, T.b.y - c.y, T.b.z - c.z};
							const math::NkVec3f v2{T.c.x - c.x, T.c.y - c.y, T.c.z - c.z};
							if (!VxTriBoite(v0, v1, v2, h, n))
								continue;
							const uint32 vi = (z * mCfg.resY + y) * mCfg.resX + x;
							if (op > mOpacity[vi]) {
								if (mOpacity[vi] == 0)
									++marques;
								mOpacity[vi] = op;
								mAlbedoRGB[vi * 3 + 0] = ar;
								mAlbedoRGB[vi * 3 + 1] = ag;
								mAlbedoRGB[vi * 3 + 2] = ab;
							}
							// la normale ne compte que pour les surfaces opaques
							if (op >= 128) {
								mTriNormal[vi * 3 + 0] += nu.x;
								mTriNormal[vi * 3 + 1] += nu.y;
								mTriNormal[vi * 3 + 2] += nu.z;
							}
						}
			}
			// (cour-temps-reel-6) la couverture : l'opacite d'un voxel est le plus grand des deux sens (jamais moins que le
			// chemin plein ni que le triangle qui le couvre le plus, deja dans mOpacity)
			if (mCouverture) {
				uint32 nAncienne = 0; // (cour-temps-reel-40) « P » : les voxels qui gardent l'ancien calcul
				for (uint32 vi = 0; vi < total; ++vi) {
					// const float32 c = mCouvPlus[vi] > mCouvMoins[vi] ? mCouvPlus[vi] : mCouvMoins[vi]; // (avant -37, const)
					float32 c = mCouvPlus[vi] > mCouvMoins[vi] ? mCouvPlus[vi] : mCouvMoins[vi];
					// if (couvAxes == 1) { // (avant -38)
					// if (couvAxes == 1 || couvAxes == 3) { // (avant -39)
					// if (couvAxes == 1 || couvAxes == 3 || couvAxes == 4) { // (avant -40)
					if (couvAxes == 5 && ancienne[vi] != 0u) // (cour-temps-reel-40) « P » : la pergola garde c (plus, moins)
						++nAncienne;
					else if (couvAxes == 1 || couvAxes == 3 || couvAxes == 4 || couvAxes == 5) { // la plus grande des six (« D » -38, « F » -39, « P » -40)
						const float32 *s6 = couv6.Data() + (usize)vi * 6u;
						c = s6[0];
						for (uint32 a = 1; a < 6u; ++a)
							c = s6[a] > c ? s6[a] : c;
					} else if (couvAxes == 2) { // (cour-temps-reel-37) « K » : les six recombinees comme avant
						const float32 *s6 = couv6.Data() + (usize)vi * 6u;
						const float32 cp = s6[0] + s6[2] + s6[4];
						const float32 cm = s6[1] + s6[3] + s6[5];
						c = cp > cm ? cp : cm;
					}
					if (!(c > 0.f))
						continue;
					const uint8 o = (uint8)(c < 1.f ? c * 255.f + 0.5f : 255.f);
					if (o > mOpacity[vi])
						mOpacity[vi] = o;
				}
				mCouvPlus.Clear();
				mCouvMoins.Clear();
				logger.Info("[NkVoxelAOSystem] couverture : {0} petits triangles echantillonnes\n", echantillonnes);
				if (couvAxes == 5) {
					logger.Info("[NkVoxelAOSystem] couverture P : {0} voxels gardent l'ancien calcul\n", nAncienne);
					// (cour-temps-reel-41) le logger n'arrive pas au journal de la course : la meme ligne sur la sortie
					NkPrintfOutput("[NkVoxelAOSystem] couverture P : %u voxels gardent l'ancien calcul\n", (unsigned)nAncienne);
				}
			}
			mCouvTriangles = echantillonnes;
			logger.Info("[NkVoxelAOSystem] {0} triangles voxelises -> {1} voxels neufs\n", (uint32)mTris.Size(), marques);
			return marques;
		}

	} // namespace renderer
} // namespace nkentseu
