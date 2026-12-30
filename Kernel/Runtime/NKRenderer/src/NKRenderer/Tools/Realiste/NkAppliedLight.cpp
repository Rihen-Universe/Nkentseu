// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAppliedLight.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (21/12/2026) l'application de la lumiere precalculee, deplacee de NKCraft (NkRealisticRender.cpp :
// PlacerGrilleSondes, PlacerCarteLumiere, CheminCarteCle, CuireCarteLumiere, CuireSondesReflet, ModeSondes) ; le
// fichier de la lumiere entiere ; le chargement d'une scene. Voir NkAppliedLight.h.
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/Realiste/NkAppliedLight.h"
#include "NKRenderer/Tools/PathTracer/NkTracerGPU.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/NkRenderer.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkUtils.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			/// NK_LUMIERE_APPLIQUEE_MUTATION=<etape> : la contre-epreuve du banc (relue a chaque appel : le banc la
			/// croise)
			bool Mutation(const char *etape) {
				const char *m = env::GetEnvVar("NK_LUMIERE_APPLIQUEE_MUTATION");
				if (!m)
					return false;
				usize i = 0;
				while (m[i] && m[i] == etape[i])
					++i;
				return m[i] == 0 && etape[i] == 0;
			}

			usize Length(const char *s) {
				usize n = 0;
				while (s && s[n])
					++n;
				return n;
			}

			bool FinitPar(const char *s, usize n, const char *end) {
				const usize f = Length(end);
				if (n < f)
					return false;
				for (usize i = 0; i < f; ++i)
					if (s[n - f + i] != end[i])
						return false;
				return true;
			}

			constexpr uint32 kLaMagie = 0x504C4B4Eu; // « NKLP »
			constexpr uint32 kLaVersion = 1u;

			struct theHeader {
					uint32 magie = kLaMagie, version = kLaVersion;
					uint64 disposition = 0;
					float32 middle[3] = {0.f, 0.f, 0.f};
					float32 origine[3] = {0.f, 0.f, 0.f};
					float32 pas = 1.f;
					float32 mode = 0.f;
					int32 nx = 0, ny = 0, nz = 0;
					int32 W = 0, H = 0, D = 0;
					int32 reflets = 0;
					int32 reserve = 0;
			};

			/// au millimetre : deux applications ne passent pas par les memes multiplications
			bool Nearby(const float32 *a, const float32 *b, float32 tol) {
				return math::NkFabs(a[0] - b[0]) <= tol && math::NkFabs(a[1] - b[1]) <= tol &&
					   math::NkFabs(a[2] - b[2]) <= tol;
			}
		} // namespace

		// ── LE MODE ──────────────────────────────────────────────────────────────────────────────────────────────────
		float32 NkRrModeDesSondes(const NkRrProbeChoice &c) {
			if (Mutation("mode"))
				return 2.f;
			return (!c.visibilite ? 3.f : (!c.fade ? 4.f : (!c.reflets ? 5.f : 2.f))) +
				   (!c.aoFade ? 0.25f : (!c.loi ? 0.f : 0.125f));
		}

		// ── LE PLACEMENT ─────────────────────────────────────────────────────────────────────────────────────────────
		bool NkRrPlacerGrilleSondes(const float32 *bmn, const float32 *bmx, float32 pas, int32 budget, NkSdGrid &g) {
			if (!(bmn[0] < bmx[0]))
				return false;
			const bool withoutMargin = Mutation("marge");
			const float32 m = withoutMargin ? 0.f : 1.f, bas = withoutMargin ? 0.f : 0.25f,
						  top = withoutMargin ? 0.f : 0.5f;
			const float32 mn[3] = {bmn[0] - m, bmn[1] - bas, bmn[2] - m};
			const float32 mx[3] = {bmx[0] + m, bmx[1] + top, bmx[2] + m};
			return NkSdPlacer(mn, mx, pas, budget, g);
		}

		void NkRrSeparerSommets(NkVector<NkVertex3D> &sommets, NkVector<uint32> &indices) {
			NkVector<NkVertex3D> s;
			s.Reserve(indices.Size());
			for (usize i = 0; i < indices.Size(); ++i)
				s.PushBack(sommets[indices[i]]);
			for (usize i = 0; i < indices.Size(); ++i)
				indices[i] = (uint32)i;
			sommets = s;
		}

		bool NkRrPlaceLightMap(NkRrSurface *s, usize n, const NkSdGrid &g, const NkClSettings &r, NkClAtlas &a,
							   NkRrPlacementSummary &b) {
			b = NkRrPlacementSummary{};
			a = NkClAtlas{};
			const NkElapsedTime t0 = NkChrono::Now();
			const int32 smallSide = math::NkMin(g.nx, g.nz) * kSdTile;
			// deux rectangles par ligne de tranche : une face plus longue est coupee
			const float32 side = r.texel * (float32)(smallSide / 2 - 1);
			const bool withoutCut = Mutation("coupe");
			const usize nYeux = r.yeux.Size() / 3u;
			NkVector<NkClMesh> m;
			m.Resize(n);
			for (usize i = 0; i < n; ++i) {
				NkRrSurface &f = s[i];
				m[i].excluded = f.excluded || !f.sommets || !f.indices || f.indices->Empty();
				// (09/12/2026) des triangles bien plus petits que leur texel (l'ecorce d'un arbre du jardin, vu a
				// douze metres) : une carte n'y porterait qu'un point par face, et des centaines de milliers de
				// rectangles. Les sondes.
				if (!m[i].excluded) {
					float32 d2 = 1e30f;
					for (usize k = 0; k < nYeux; ++k) {
						float32 v2 = 0.f;
						for (usize q = 0; q < 3u; ++q) {
							const float32 o = r.yeux[k * 3u + q];
							const float32 h = math::NkMax(math::NkMax(f.mn[q] - o, o - f.mx[q]), 0.f);
							v2 += h * h;
						}
						d2 = math::NkMin(d2, v2);
					}
					const float32 tx = r.parMetre > 0.f && nYeux > 0u
										   ? math::NkMin(math::NkMax(math::NkSqrt(d2) * r.parMetre, r.texel),
														 math::NkMax(r.texelMax, r.texel))
										   : r.texel;
					const NkVector<NkVertex3D> &so = *f.sommets;
					const NkVector<uint32> &ix = *f.indices;
					float64 aire = 0.0;
					for (usize k = 0; k + 2u < ix.Size(); k += 3u) {
						const NkVec3f A = so[ix[k]].pos, B = so[ix[k + 1u]].pos, C = so[ix[k + 2u]].pos;
						const NkVec3f u = {B.x - A.x, B.y - A.y, B.z - A.z}, v = {C.x - A.x, C.y - A.y, C.z - A.z};
						const NkVec3f x = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
						aire += 0.5 * (float64)math::NkSqrt(x.x * x.x + x.y * x.y + x.z * x.z);
					}
					const float64 side2 =
						aire / (float64)math::NkMax(ix.Size() / 3u, (usize)1u); // l'aire moyenne d'un triangle
					m[i].excluded = side2 < 0.25 * (float64)tx * (float64)tx && ix.Size() > 30000u;
				}
				f.excluded = m[i].excluded;
				if (m[i].excluded) {
					++b.exclus;
					continue;
				}
				if (!withoutCut)
					b.ajoutes += NkClDiviser(*f.sommets, *f.indices, side);
				m[i].sommets = f.sommets->Data();
				m[i].nSommets = f.sommets->Size();
				m[i].indices = f.indices->Data();
				m[i].nIndices = f.indices->Size();
			}
			b.place = NkClPlacer(g, m.Data(), m.Size(), r, a);
			b.ms = (NkChrono::Now() - t0).ToMilliseconds();
			return b.place;
		}

		// ── LA CUISSON OU LE FICHIER ─────────────────────────────────────────────────────────────────────────────────
		bool NkRrKeyPath(const char *name, uint64 key, const char *suffixe, char *output, usize size) {
			if (size == 0u)
				return false;
			output[0] = 0;
			if (!name || !name[0] || key == 0u)
				return false;
			const usize n = Length(name);
			const usize base = (n > 5u && FinitPar(name, n, ".nkcl")) ? n - 5u : n;
			char queue[64] = {0};
			const int32 q =
				NkSnprintf(queue, sizeof(queue), ".%016llx.nkcl%s", (unsigned long long)key, suffixe ? suffixe : "");
			if (q <= 0 || (usize)q >= sizeof(queue) || base + (usize)q >= size)
				return false;
			for (usize i = 0; i < base; ++i)
				output[i] = name[i];
			for (usize i = 0; i <= (usize)q; ++i)
				output[base + i] = queue[i];
			return true;
		}

		bool NkRrBakeLightMap(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &rg, bool graphicsCard,
							  const char *name, uint64 key, bool refaire, NkSdVolume &v, threading::NkThreadPool *group,
							  NkRrBakeSummary &b) {
			b = NkRrBakeSummary{};
			if (!a.Pret())
				return false;
			// (09/12/2026) d'abord le fichier qui porte la cle, puis l'ancien nom (relu seulement)
			const bool hasKey = NkRrKeyPath(name, key, "", b.file, sizeof(b.file));
			if (!refaire && hasKey && NkClRelire(b.file, key, a, v)) {
				b.origine = NkRrOrigin::NK_RrOrigin_Reread;
				return true;
			}
			if (!refaire && key != 0u && name && NkClRelire(name, key, a, v)) {
				b.origine = NkRrOrigin::NK_RrOrigin_Reread_Old;
				(void)NkSnprintf(b.file, sizeof(b.file), "%s", name);
				return true;
			}
			const bool ok = NkClBake(a, r, rg, graphicsCard ? &NkTcSondesGPU : nullptr, v, &b.map, group);
			b.origine = ok ? NkRrOrigin::NK_RrOrigin_Baked : NkRrOrigin::NK_RrOrigin_Refused;
			// (09/12/2026) ecrite sous le nom qui porte la cle, jamais sous l'ancien nom (qu'une autre
			// liste, d'une autre cle, a pu ecrire)
			b.gardee = ok && hasKey && NkClWrite(b.file, key, a, v);
			return ok;
		}

		bool NkRrBakeReflectionProbes(const NkSrSettings &r, const NkSdSettings &rg, bool graphicsCard,
									  const char *name, uint64 key, bool refaire, NkSdVolume &v,
									  threading::NkThreadPool *group, NkRrBakeSummary &b) {
			b = NkRrBakeSummary{};
			if (r.energie && key != 0u) // (15/12/2026) une autre cuisson : une autre cle pour son fichier
				key ^= 0x9E3779B97F4A7C15ull;
			(void)NkRrKeyPath(name, key, ".reflets", b.file, sizeof(b.file));
			if (!refaire && b.file[0] && NkSrRelire(b.file, key, r, v)) {
				b.origine = NkRrOrigin::NK_RrOrigin_Reread;
				return true;
			}
			char old[544] = {0};
			if (key != 0u && name && name[0])
				(void)NkSnprintf(old, sizeof(old), "%s.reflets", name);
			if (!refaire && old[0] && NkSrRelire(old, key, r, v)) {
				b.origine = NkRrOrigin::NK_RrOrigin_Reread_Old;
				(void)NkSnprintf(b.file, sizeof(b.file), "%s", old);
				return true;
			}
			const bool ok = NkSrBake(r, rg, graphicsCard ? &NkTcSondesGPU : nullptr, v, &b.reflets, group);
			b.origine = ok ? NkRrOrigin::NK_RrOrigin_Baked : NkRrOrigin::NK_RrOrigin_Refused;
			b.gardee = ok && b.file[0] && NkSrWrite(b.file, key, r, v);
			return ok;
		}

		// ── L'APPLICATION AU RENDU ───────────────────────────────────────────────────────────────────────────────────
		bool NkRrAppliquerPrecalcul(NkRenderer *r, NkRrPrecomputeApplied &p) {
			if (p.volume.texels.Empty())
				return false;
			if (p.mode < 1.5f)
				p.mode = NkRrModeDesSondes();
			p.appliquee = NkRrMonterSondes(r, p.volume.grille, p.volume, p.mode, p.gpu);
			return p.appliquee;
		}

		void NkRrRemovePrecompute(NkRenderer *r, NkRrPrecomputeApplied *p) {
			if (r && r->GetRender3D() && r->GetRender3D()->SondesActives())
				r->GetRender3D()->SetSondes(NkTextureHandle{}, NkSamplerHandle{}, math::NkVec4f{0.f, 0.f, 0.f, 1.f},
											math::NkVec4f{0.f, 0.f, 0.f, 0.f});
			if (p)
				p->appliquee = false;
		}

		// ── LE FICHIER DE LA LUMIERE ENTIERE ─────────────────────────────────────────────────────────────────────────
		NkRrFingerprint NkRrAtlasFingerprint(const NkClAtlas &a) {
			NkRrFingerprint e;
			if (!a.Pret())
				return e;
			uint64 h = 0xCBF29CE484222325ull; // FNV-1a, par entier
			auto mele = [&h](int32 v) {
				for (int32 k = 0; k < 4; ++k) {
					h ^= (uint64)(((uint32)v >> (8 * k)) & 0xFFu);
					h *= 0x100000001B3ull;
				}
			};
			mele(a.W);
			mele(a.H);
			mele(a.base);
			mele(a.tranches);
			mele((int32)a.rects.Size());
			for (usize i = 0; i < a.rects.Size(); ++i) {
				mele(a.rects[i].x);
				mele(a.rects[i].y);
				mele(a.rects[i].slice);
				mele(a.rects[i].nu);
				mele(a.rects[i].nv);
			}
			const usize n = a.pos.Size() / 3u;
			mele((int32)n);
			e.disposition = h ? h : 1u;
			float64 m[3] = {0.0, 0.0, 0.0};
			for (usize i = 0; i < n; ++i)
				for (usize q = 0; q < 3u; ++q)
					m[q] += (float64)a.pos[i * 3u + q];
			for (usize q = 0; q < 3u && n > 0u; ++q)
				e.middle[q] = (float32)(m[q] / (float64)n);
			return e;
		}

		const char *NkRrReadName(NkRrRead l) {
			switch (l) {
				case NkRrRead::NK_RrRead_Done:
					return "lue";
				case NkRrRead::NK_RrRead_Missing:
					return "absente";
				case NkRrRead::NK_RrRead_Foreign:
					return "pas un fichier de lumiere (ou une autre version)";
				case NkRrRead::NK_RrRead_Truncated:
					return "tronquee";
				case NkRrRead::NK_RrRead_Other_Scene:
					return "celle d'autres surfaces : a refaire";
				case NkRrRead::NK_RrRead_No_Reflections: // (24/12/2026)
					return "sans les sondes de reflet que le bloc demande : a recuire";
			}
			return "?";
		}

		// (24/12/2026) voir l'en-tete : un fichier sans aucune sonde de reflet, quand le bloc en demande, est refuse
		NkRrRead NkRrReadByReflections(NkRrRead l, int32 demandees, int32 inFile) {
			if (l == NkRrRead::NK_RrRead_Done && demandees > 0 && inFile <= 0 && !Mutation("reflets"))
				return NkRrRead::NK_RrRead_No_Reflections;
			return l;
		}

		void NkRrFullLightPath(const char *mapPath, char *dst, usize cap) {
			if (!dst || cap == 0u)
				return;
			dst[0] = 0;
			usize n = Length(mapPath);
			if (n == 0u)
				return;
			if (FinitPar(mapPath, n, ".nkcl"))
				n -= 5u;
			else if (FinitPar(mapPath, n, ".nkscene"))
				n -= 8u;
			if (n + 6u > cap)
				return;
			for (usize i = 0; i < n; ++i)
				dst[i] = mapPath[i];
			const char ext[6] = {'.', 'n', 'k', 'l', 'p', 0};
			for (usize i = 0; i < 6u; ++i)
				dst[n + i] = ext[i];
		}

		bool NkRrWriteLight(const char *path, const NkClAtlas &a, const NkSdVolume &v, float32 mode) {
			const usize bytes = (usize)v.W * (usize)v.H * (usize)v.D * 4u * sizeof(uint16);
			if (!path || !path[0] || bytes == 0u || v.texels.Size() * sizeof(uint16) != bytes)
				return false;
			const NkRrFingerprint emp = NkRrAtlasFingerprint(a);
			theHeader e;
			e.disposition = emp.disposition;
			for (int32 q = 0; q < 3; ++q) {
				e.middle[q] = emp.middle[q];
				e.origine[q] = v.grille.origine[q];
			}
			e.pas = v.grille.pas;
			e.mode = mode;
			e.nx = v.grille.nx;
			e.ny = v.grille.ny;
			e.nz = v.grille.nz;
			e.W = v.W;
			e.H = v.H;
			e.D = v.D;
			e.reflets = v.reflets;
			NkVector<nk_uint8> f;
			f.Resize(sizeof(theHeader) + bytes);
			memory::NkCopy(f.Data(), &e, sizeof(theHeader));
			memory::NkCopy(f.Data() + sizeof(theHeader), v.texels.Data(), bytes);
			return NkFile::WriteAllBytes(path, f);
		}

		NkRrRead NkRrRelireLumiere(const char *path, const NkClAtlas &a, const NkSdGrid &g, NkRrPrecomputeApplied &p) {
			if (!path || !path[0] || !NkFile::Exists(path))
				return NkRrRead::NK_RrRead_Missing;
			const NkVector<nk_uint8> f = NkFile::ReadAllBytes(path);
			theHeader e;
			if (f.Size() < sizeof(theHeader))
				return NkRrRead::NK_RrRead_Foreign;
			memory::NkCopy(&e, f.Data(), sizeof(theHeader));
			if (e.magie != kLaMagie || e.version != kLaVersion)
				return NkRrRead::NK_RrRead_Foreign;
			if (e.W <= 0 || e.H <= 0 || e.D <= 0 || e.W > 2048 || e.H > 2048 || e.D > 2048)
				return NkRrRead::NK_RrRead_Truncated;
			const usize bytes = (usize)e.W * (usize)e.H * (usize)e.D * 4u * sizeof(uint16);
			if (f.Size() != sizeof(theHeader) + bytes)
				return NkRrRead::NK_RrRead_Truncated;
			const NkRrFingerprint emp = NkRrAtlasFingerprint(a);
			const int32 tranches = a.Pret() ? a.tranches : 0;
			const bool sameOnes = e.disposition == emp.disposition && Nearby(e.middle, emp.middle, 1e-3f) &&
								  e.nx == g.nx && e.ny == g.ny && e.nz == g.nz && Nearby(e.origine, g.origine, 1e-3f) &&
								  math::NkFabs(e.pas - g.pas) <= 1e-4f && e.D == 2 * g.ny + tranches + 2 * e.reflets;
			if (!sameOnes && !Mutation("empreinte"))
				return NkRrRead::NK_RrRead_Other_Scene;
			NkSdVolume &v = p.volume;
			for (int32 q = 0; q < 3; ++q)
				v.grille.origine[q] = e.origine[q];
			v.grille.pas = e.pas;
			v.grille.nx = e.nx;
			v.grille.ny = e.ny;
			v.grille.nz = e.nz;
			v.W = e.W;
			v.H = e.H;
			v.D = e.D;
			v.reflets = e.reflets;
			v.texels.Resize(bytes / sizeof(uint16));
			memory::NkCopy(v.texels.Data(), f.Data() + sizeof(theHeader), bytes);
			p.mode = e.mode;
			return NkRrRead::NK_RrRead_Done;
		}

		// ── LE CHARGEMENT D'UNE SCENE ────────────────────────────────────────────────────────────────────────────────
		bool NkRrChargerLumierePrecalculee(const char *scenePath, NkRrSurface *s, usize n, const float32 *bmn,
										   const float32 *bmx, NkRrPrecomputeApplied &p, NkRrLoadSummary &b) {
			b = NkRrLoadSummary{};
			NkRrBakedLight block;
			(void)NkRrReadPrecomputedLightFile(scenePath, block);
			b.block = block.present;
			b.active = block.present && block.active;
			if (!b.active)
				return false; // le temps reel pur : rien n'est place, rien ne change
			NkRrPrecomputeSettings reg;
			NkRrQualitySettings(block, reg);
			NkClSettings map;
			NkSrSettings reflets;
			NkRrSetPrecompute(reg, map, reflets);
			NkSdGrid g;
			if (!NkRrPlacerGrilleSondes(bmn, bmx, reg.pasSondes, kNkLaBudgetSondes, g))
				return false;
			NkClAtlas atlas;
			b.place = NkRrPlaceLightMap(s, n, g, map, atlas, b.placement);
			char mapName[512] = {0};
			NkRrPrecomputedMapPath(block, scenePath, mapName, sizeof(mapName));
			NkRrFullLightPath(mapName, b.file, sizeof(b.file));
			b.reading = NkRrRelireLumiere(b.file, atlas, g, p);
			// (24/12/2026) les sondes de reflet que la qualite du bloc demande (NkRrReadByReflections)
			b.reading = NkRrReadByReflections(b.reading, reg.reflets, p.volume.reflets);
			if (b.reading == NkRrRead::NK_RrRead_Done)
				return true;
			// les surfaces gardent des uv2 qui ne menent nulle part : sans sondes liees, le nuanceur ne les lit pas ;
			// mais une lumiere d'ailleurs, liee plus tard, les lirait de travers
			for (usize i = 0; i < n; ++i)
				if (s[i].sommets)
					for (usize k = 0; k < s[i].sommets->Size(); ++k)
						(*s[i].sommets)[k].uv2 = NkVec2f{0.f, 0.f};
			return false;
		}

		// ── LE BANC ──────────────────────────────────────────────────────────────────────────────────────────────────
		namespace {
			/// un quadrilatere (a, a + u, a + u + v, a + v), deux triangles, sommets separes
			void Quad(NkVector<NkVertex3D> &s, NkVector<uint32> &ix, NkVec3f a, NkVec3f u, NkVec3f v, NkVec3f nn) {
				const NkVec3f c[4] = {a,
									  {a.x + u.x, a.y + u.y, a.z + u.z},
									  {a.x + u.x + v.x, a.y + u.y + v.y, a.z + u.z + v.z},
									  {a.x + v.x, a.y + v.y, a.z + v.z}};
				const int32 order[6] = {0, 1, 2, 0, 2, 3};
				for (int32 k = 0; k < 6; ++k) {
					NkVertex3D p = NkVertex3D{};
					p.pos = c[order[k]];
					p.normal = nn;
					ix.PushBack((uint32)s.Size());
					s.PushBack(p);
				}
			}

			struct BenchPiece {
					NkVector<NkVertex3D> s[4];
					NkVector<uint32> i[4];
					NkRrSurface f[4];
					float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {6.f, 3.f, 5.f};

					/// `ecart` : le bruit d'arrondi d'une autre application ; `grand` : une autre scene (un mur plus
					/// long)
					void Set(float32 deviation, float32 grand) {
						mx[0] = 6.f + grand;
						const float32 e = deviation;
						Quad(s[0], i[0], {e, 0.f, 0.f}, {6.f + grand, 0.f, 0.f}, {0.f, 0.f, 5.f},
							 {0.f, 1.f, 0.f}); // sol
						Quad(s[1], i[1], {0.f, e, 0.f}, {6.f + grand, 0.f, 0.f}, {0.f, 3.f, 0.f},
							 {0.f, 0.f, 1.f}); // mur
						Quad(s[2], i[2], {1.f, 1.f, e}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f},
							 {0.f, 0.f, 1.f});			 // verre (exclu)
						for (int32 k = 0; k < 6000; ++k) // une ecorce : des triangles d'un millimetre
							Quad(s[3], i[3], {2.f + 0.001f * (float32)(k % 100), 0.001f * (float32)(k / 100), 2.f},
								 {0.001f, 0.f, 0.f}, {0.f, 0.001f, 0.f}, {0.f, 0.f, 1.f});
						for (int32 k = 0; k < 4; ++k) {
							f[k].sommets = &s[k];
							f[k].indices = &i[k];
							for (int32 q = 0; q < 3; ++q) {
								f[k].mn[q] = mn[q];
								f[k].mx[q] = mx[q];
							}
						}
						f[2].excluded = true;
					}

					int32 WithUv2(int32 k) const {
						int32 n = 0;
						for (usize q = 0; q < s[k].Size(); ++q)
							n += s[k][q].uv2.y > 0.f ? 1 : 0;
						return n;
					}
			};
		} // namespace

		int32 NkRrBancLumiereAppliquee() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what) {
				NkPrintfOutput("[lumiere-appliquee-banc] %-86s : %s\n", what, ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			const char *mute = env::GetEnvVar("NK_LUMIERE_APPLIQUEE_MUTATION");
			NkPrintfOutput("[lumiere-appliquee-banc] mutation : %s\n", mute ? mute : "aucune");

			// 1. le mode : les valeurs que pbr.frag et NkSondes.glsli lisent (celles de NKCraft avant le deplacement)
			{
				NkRrProbeChoice c;
				bool ok = NkRrModeDesSondes(c) == 2.125f;
				c.visibilite = false;
				ok = ok && NkRrModeDesSondes(c) == 3.125f;
				c = NkRrProbeChoice{};
				c.fade = false;
				ok = ok && NkRrModeDesSondes(c) == 4.125f;
				c = NkRrProbeChoice{};
				c.reflets = false;
				ok = ok && NkRrModeDesSondes(c) == 5.125f;
				c = NkRrProbeChoice{};
				c.loi = false;
				ok = ok && NkRrModeDesSondes(c) == 2.f;
				c.aoFade = false;
				ok = ok && NkRrModeDesSondes(c) == 2.25f;
				verdict(ok, "le mode des sondes : 2,125 par defaut, 3 / 4 / 5 et les fractions des contre-epreuves");
			}
			// 2. la grille : la marge de 1 m autour, 0,25 m sous le sol, 0,5 m au-dessus
			BenchPiece a;
			a.Set(0.f, 0.f);
			NkSdGrid g, expectedValue;
			{
				const float32 mn[3] = {-1.f, -0.25f, -1.f}, mx[3] = {7.f, 3.5f, 6.f};
				const bool ok = NkRrPlacerGrilleSondes(a.mn, a.mx, 0.5f, kNkLaBudgetSondes, g) &&
								NkSdPlacer(mn, mx, 0.5f, kNkLaBudgetSondes, expectedValue) &&
								g.nx == expectedValue.nx && g.ny == expectedValue.ny && g.nz == expectedValue.nz &&
								Nearby(g.origine, expectedValue.origine, 0.f) && g.pas == expectedValue.pas;
				const float32 isEmpty[3] = {1.f, 0.f, 0.f}, aussi[3] = {1.f, 0.f, 0.f};
				NkSdGrid nothing;
				verdict(ok && !NkRrPlacerGrilleSondes(isEmpty, aussi, 0.5f, 100, nothing),
						"la grille des sondes : la boite et sa marge ; une boite vide est refusee");
			}
			// 3. le placement
			NkClSettings rc;
			rc.texel = 0.03f;
			NkClAtlas at;
			NkRrPlacementSummary bp;
			const bool place = NkRrPlaceLightMap(a.f, 4u, g, rc, at, bp);
			verdict(place && at.Pret() && at.base == 2 * g.ny && a.WithUv2(0) == (int32)a.s[0].Size() &&
						a.WithUv2(1) == (int32)a.s[1].Size(),
					"le sol et le mur portent la carte (uv2 de chaque sommet), rangee apres les sondes");
			verdict(bp.ajoutes > 0u, "une face plus longue qu'une demi-tranche est coupee");
			verdict(bp.exclus == 2 && a.WithUv2(2) == 0 && a.WithUv2(3) == 0 && a.f[3].excluded,
					"le verre (exclu par l'application) et l'ecorce (triangles d'un millimetre) gardent les sondes");
			// 4. le chemin a cle
			{
				char c[64] = {0};
				bool ok = NkRrKeyPath("x/p.nkcl", 0x1Aull, ".reflets", c, sizeof(c));
				ok = ok && FinitPar(c, Length(c), "x/p.000000000000001a.nkcl.reflets") && Length(c) == 33u;
				verdict(ok && !NkRrKeyPath("x/p.nkcl", 0u, "", c, sizeof(c)) &&
							!NkRrKeyPath("x/p.nkcl", 1u, "", c, 12u),
						"le fichier sous sa cle ; sans cle ou sans place : refuse");
				NkRrFullLightPath("x/p.nkcl", c, sizeof(c));
				verdict(FinitPar(c, Length(c), "x/p.nklp") && Length(c) == 8u,
						"la lumiere entiere a cote de la carte (.nklp)");
			}
			// 5. l'aller-retour du fichier, sur un volume de motif connu
			const char *tmp = env::GetEnvVar("TEMP");
			char base[300] = {0}, nklp[320] = {0}, scene[320] = {0};
			(void)NkSnprintf(base, sizeof(base), "%s/nk_banc_lumiere_appliquee", tmp ? tmp : ".");
			(void)NkSnprintf(nklp, sizeof(nklp), "%s.nklp", base);
			(void)NkSnprintf(scene, sizeof(scene), "%s.nkscene", base);
			NkSdVolume v;
			v.grille = g;
			v.W = g.nx * kSdTile;
			v.H = g.nz * kSdTile;
			v.reflets = 3;
			v.D = 2 * g.ny + at.tranches + 2 * v.reflets;
			v.texels.Resize((usize)v.W * (usize)v.H * (usize)v.D * 4u);
			for (usize k = 0; k < v.texels.Size(); ++k)
				v.texels[k] = (uint16)((k * 2654435761u) >> 7);
			NkRrPrecomputeApplied p;
			{
				const bool written = NkRrWriteLight(nklp, at, v, 2.125f);
				const NkRrRead l = NkRrRelireLumiere(nklp, at, g, p);
				usize wrong = p.volume.texels.Size() == v.texels.Size() ? 0u : 1u;
				for (usize k = 0; wrong == 0u && k < v.texels.Size(); ++k)
					wrong += p.volume.texels[k] != v.texels[k] ? 1u : 0u;
				verdict(written && l == NkRrRead::NK_RrRead_Done && wrong == 0u && p.mode == 2.125f &&
							p.volume.reflets == 3 && p.volume.D == v.D &&
							Nearby(p.volume.grille.origine, g.origine, 0.f),
						"la lumiere entiere relue : volume a l'octet, grille, reflets et mode");
			}
			{
				// la MEME scene chargee par une autre application : 0,01 mm d'arrondi
				BenchPiece other;
				other.Set(1e-5f, 0.f);
				NkClAtlas at2;
				NkRrPlacementSummary bp2;
				(void)NkRrPlaceLightMap(other.f, 4u, g, rc, at2, bp2);
				int32 uv = other.s[0].Size() == a.s[0].Size() ? 0 : 1;
				for (usize k = 0; uv == 0 && k < a.s[0].Size(); ++k)
					uv += (other.s[0][k].uv2.x != a.s[0][k].uv2.x || other.s[0][k].uv2.y != a.s[0][k].uv2.y) ? 1 : 0;
				verdict(uv == 0 && NkRrRelireLumiere(nklp, at2, g, p) == NkRrRead::NK_RrRead_Done,
						"la meme scene dans une autre application (arrondis) : memes uv2, fichier accepte");
				// une AUTRE scene : le mur plus long d'un demi-metre
				BenchPiece loin;
				loin.Set(0.f, 0.5f);
				NkSdGrid g3;
				NkClAtlas at3;
				(void)NkRrPlacerGrilleSondes(loin.mn, loin.mx, 0.5f, kNkLaBudgetSondes, g3);
				(void)NkRrPlaceLightMap(loin.f, 4u, g3, rc, at3, bp2);
				NkRrPrecomputeApplied q;
				verdict(NkRrRelireLumiere(nklp, at3, g3, q) == NkRrRead::NK_RrRead_Other_Scene &&
							q.volume.texels.Empty(),
						"le fichier d'une autre scene est refuse, rien n'est pose");
			}
			{
				NkRrPrecomputeApplied q;
				char court[340] = {0}, wrong[340] = {0};
				(void)NkSnprintf(court, sizeof(court), "%s_court.nklp", base);
				(void)NkSnprintf(wrong, sizeof(wrong), "%s_faux.nklp", base);
				NkVector<nk_uint8> f = NkFile::ReadAllBytes(nklp);
				f.Resize(f.Size() - 8u);
				(void)NkFile::WriteAllBytes(court, f);
				f[0] = 0;
				(void)NkFile::WriteAllBytes(wrong, f);
				verdict(NkRrRelireLumiere(court, at, g, q) == NkRrRead::NK_RrRead_Truncated &&
							NkRrRelireLumiere(wrong, at, g, q) == NkRrRead::NK_RrRead_Foreign &&
							NkRrRelireLumiere("x/pas_de_fichier.nklp", at, g, q) == NkRrRead::NK_RrRead_Missing,
						"un fichier tronque, etranger ou absent : chacun son nom");
				(void)NkFile::Delete(court);
				(void)NkFile::Delete(wrong);
			}
			// 6. le chargement d'une scene, comme un jeu : le bloc, le placement, le fichier
			{
				NkRrBakedLight block;
				block.active = true;
				block.texel = 0.03f;
				char text[1024] = {0};
				(void)NkRrWritePrecomputedLight(block, false, text, sizeof(text));
				(void)NkFile::WriteAllText(scene, text);
				BenchPiece set;
				set.Set(0.f, 0.f);
				NkRrPrecomputeApplied q;
				NkRrLoadSummary bc;
				const bool ok = NkRrChargerLumierePrecalculee(scene, set.f, 4u, set.mn, set.mx, q, bc);
				verdict(ok && bc.active && bc.place && q.mode == 2.125f && set.WithUv2(0) == (int32)set.s[0].Size() &&
							q.volume.texels.Size() == v.texels.Size(),
						"une scene au bloc actif : placee et relue sans traceur");
				// (24/12/2026) LE FICHIER SANS SONDES DE REFLET alors que la qualite du bloc en demande
				// (normale) : refuse (SansReflets), le temps reel pur, les uv2 remis a zero ; « reflets 0 » au bloc :
				// accepte.
				{
					NkSdVolume v0 = v;
					v0.reflets = 0;
					v0.D = 2 * g.ny + at.tranches;
					v0.texels.Resize((usize)v0.W * (usize)v0.H * (usize)v0.D * 4u);
					const bool written0 = NkRrWriteLight(nklp, at, v0, 2.125f);
					BenchPiece without;
					without.Set(0.f, 0.f);
					NkRrPrecomputeApplied q0;
					NkRrLoadSummary b0;
					const bool taken =
						NkRrChargerLumierePrecalculee(scene, without.f, 4u, without.mn, without.mx, q0, b0);
					NkRrBakedLight block0 = block;
					block0.reflets = 0;
					char text0[1024] = {0};
					(void)NkRrWritePrecomputedLight(block0, false, text0, sizeof(text0));
					(void)NkFile::WriteAllText(scene, text0);
					BenchPiece without2;
					without2.Set(0.f, 0.f);
					NkRrPrecomputeApplied q1;
					NkRrLoadSummary b1;
					const bool taken0 =
						NkRrChargerLumierePrecalculee(scene, without2.f, 4u, without2.mn, without2.mx, q1, b1);
					verdict(written0 && !taken && b0.reading == NkRrRead::NK_RrRead_No_Reflections &&
								without.WithUv2(0) == 0 && taken0 && b1.reading == NkRrRead::NK_RrRead_Done &&
								q1.volume.reflets == 0,
							"un fichier SANS sondes de reflet que la qualite demande : refuse ; « reflets 0 » au bloc "
							": accepte");
					(void)NkFile::WriteAllText(scene, text); // le bloc d'avant, et le fichier d'avant, pour la suite
					(void)NkRrWriteLight(nklp, at, v, 2.125f);
				}
				block.active = false;
				(void)NkRrWritePrecomputedLight(block, false, text, sizeof(text));
				(void)NkFile::WriteAllText(scene, text);
				BenchPiece pur;
				pur.Set(0.f, 0.f);
				NkRrPrecomputeApplied r;
				verdict(!NkRrChargerLumierePrecalculee(scene, pur.f, 4u, pur.mn, pur.mx, r, bc) && !bc.active &&
							pur.s[0].Size() == 6u && pur.WithUv2(0) == 0 && r.volume.texels.Empty(),
						"une scene au bloc eteint : le temps reel pur, pas un sommet touche");
			}
			(void)NkFile::Delete(nklp);
			(void)NkFile::Delete(scene);
			NkPrintfOutput("[lumiere-appliquee-banc] %d echec(s) : %s\n", (int)failures,
						   failures == 0 ? "VERT" : "ROUGE");
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
