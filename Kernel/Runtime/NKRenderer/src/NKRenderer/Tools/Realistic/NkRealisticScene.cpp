// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkRealisticScene.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
#include "NKRenderer/Tools/Realistic/NkRealisticScene.h"
#include "NKRenderer/Core/NkLightLaw.h"
#include "NKRenderer/Tools/Realistic/NkAppliedLight.h"
#include "NKRenderer/Tools/Realistic/NkLiveLight.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelProbes.h"
#include "NKRenderer/NkRenderer.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkUtils.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {
		namespace {
			/// la mutation demandee (contre-epreuve) ; relue a chaque appel : le banc la change
			bool Mute(const char *name) {
				const char *m = env::GetEnvVar("NK_SCENE_REALISTE_MUTATION");
				return m && NkString(m) == name;
			}

			// ── UNE SEULE DESCRIPTION DU FICHIER, pour ecrire, relire et prendre l'empreinte ──
			struct NkSceneBand {
					enum Mode { NK_Mode_Write, NK_Mode_Read, NK_Mode_Fingerprint };

					Mode mode = NK_Mode_Write;
					NkVector<nk_uint8> *output = nullptr;
					const nk_uint8 *source = nullptr;
					usize size = 0, head = 0;
					uint64 h = 1469598103934665603ull;
					bool bon = true;

					void Bytes(void *p, usize n) {
						if (!bon || n == 0)
							return;
						const nk_uint8 *o = (const nk_uint8 *)p;
						if (mode == NK_Mode_Write) {
							const usize d = output->Size();
							output->Resize(d + n);
							memory::NkCopy(output->Data() + d, p, n);
						} else if (mode == NK_Mode_Read) {
							if (n > size - head) {
								bon = false;
								return;
							}
							memory::NkCopy(p, source + head, n);
							head += n;
						} else
							for (usize i = 0; i < n; ++i)
								h = (h ^ o[i]) * 1099511628211ull;
					}

					template <typename T> void V(T &v) {
						Bytes(&v, sizeof(T));
					}

					void B(bool &b) {
						nk_uint8 o = b ? 1u : 0u;
						V(o);
						b = o != 0u;
					}

					/// une suite de valeurs brutes, sa longueur d'abord (refusee si le fichier ne peut pas la porter)
					template <typename T> void Suffix(NkVector<T> &v) {
						uint32 n = (uint32)v.Size();
						V(n);
						if (mode == NK_Mode_Read) {
							if (!bon || (usize)n * sizeof(T) > size - head) {
								bon = false;
								return;
							}
							v.Resize(n);
						}
						Bytes(v.Data(), (usize)n * sizeof(T));
					}
			};

			void Header(NkSceneBand &b, uint32 magie) {
				uint32 m = magie, version = 1u, ts = (uint32)sizeof(NkVertex3D), tl = (uint32)sizeof(NkLightDesc);
				b.V(m);
				b.V(version);
				b.V(ts);
				b.V(tl);
				if (b.mode == NkSceneBand::NK_Mode_Read && (m != magie || version != 1u || ts != (uint32)sizeof(NkVertex3D) ||
													 tl != (uint32)sizeof(NkLightDesc)))
					b.bon = false; // un autre fichier, ou une autre version du moteur : refuse
			}

			void DescribeMaterial(NkSceneBand &b, NkRrMaterial &m) {
				for (int32 c = 0; c < 5; ++c)
					b.Bytes(m.maps[c], sizeof(m.maps[c]));
				b.V(m.type);
				b.Bytes(m.albedo, sizeof(m.albedo));
				b.V(m.alpha);
				b.V(m.rugosite);
				b.V(m.metal);
				b.V(m.vernis);
				b.V(m.vernisRugosite);
				b.V(m.diffusion);
				b.V(m.normalStrength);
				b.V(m.forceEmissif);
				b.Bytes(m.emissif, sizeof(m.emissif));
				b.V(m.parallaxe);
				b.V(m.anisotropie);
				b.V(m.lustre);
				b.V(m.shadow);
				b.B(m.waterTwoPasses);
				for (int32 c = 0; c < 5; ++c)
					m.maps[c][sizeof(m.maps[c]) - 1] = 0;
			}

			void DescribeScene(NkSceneBand &b, NkRrPreparedScene &s) {
				Header(b, 0x52504B4Eu); // « NKPR »
				b.Bytes(s.batMn, sizeof(s.batMn));
				b.Bytes(s.batMx, sizeof(s.batMx));
				NkRrGrid &g = s.grid;
				b.B(g.active);
				b.Bytes(g.mn, sizeof(g.mn));
				b.Bytes(g.mx, sizeof(g.mx));
				b.Bytes(g.res, sizeof(g.res));
				b.V(g.shadowStep);
				b.V(g.levels);
				b.V(g.scale);
				b.V(g.filter);
				b.B(g.coverage);
				b.V(g.rebonds);
				b.V(g.intensite);
				b.Bytes(g.ciel, sizeof(g.ciel));
				b.Suffix(g.luminaires);
				uint32 n = (uint32)s.pieces.Size();
				b.V(n);
				if (b.mode == NkSceneBand::NK_Mode_Read) {
					if (!b.bon ||
						(usize)n * sizeof(NkRrMaterial) / 2u > b.size) { // un nombre que le fichier ne peut pas porter
						b.bon = false;
						return;
					}
					s.pieces.Resize(n);
				}
				for (uint32 i = 0; i < n && b.bon; ++i) {
					NkRrPiece &m = s.pieces[i];
					b.Bytes(m.name, sizeof(m.name));
					m.name[sizeof(m.name) - 1] = 0;
					b.Bytes(m.mn, sizeof(m.mn));
					b.Bytes(m.mx, sizeof(m.mx));
					b.B(m.excluded);
					DescribeMaterial(b, m.matiere);
					b.V(m.opacity);
					b.Bytes(m.mean, sizeof(m.mean));
					b.B(m.foliage);
					b.B(m.pergola);
					b.Suffix(m.vertices);
					b.Suffix(m.indices);
					if (b.mode == NkSceneBand::NK_Mode_Read)
						for (usize k = 0; k < m.indices.Size() && b.bon; ++k)
							b.bon = m.indices[k] < (uint32)m.vertices.Size();
				}
			}

			void DescribeView(NkSceneBand &b, NkRrView &v) {
				Header(b, 0x55564B4Eu); // « NKVU »
				b.Bytes(v.eye, sizeof(v.eye));
				b.Bytes(v.target, sizeof(v.target));
				b.Bytes(v.top, sizeof(v.top));
				b.V(v.fovY);
				b.V(v.aspect);
				b.V(v.pres);
				b.V(v.loin);
				b.V(v.time);
				b.Suffix(v.lumieres);
			}

			template <typename T, typename F> bool ReadBack(const char *path, T &t, F describe) {
				if (!path || !path[0] || !NkFile::Exists(path))
					return false;
				const NkVector<nk_uint8> f = NkFile::ReadAllBytes(path);
				NkSceneBand b;
				b.mode = NkSceneBand::NK_Mode_Read;
				b.source = f.Data();
				b.size = f.Size();
				describe(b, t);
				return b.bon && b.head == b.size; // un octet de trop ou de moins : refuse
			}
		} // namespace

		// ── LA MATIERE ──
		// (deplace de NKCraft, Viewport/NkDemo3D.cpp, HostMatRebuildEngine : les memes appels, dans le meme ordre)
		NkMaterial *NkRrMaterialCreate(NkRenderer *r, const NkRrMaterial &m, NkTexHandle *textures) {
			NkMaterialSystem *ms = r ? r->GetMaterials() : nullptr;
			NkMaterial *e = ms ? NkMaterial::Create(ms, (NkMaterialType)m.type) : nullptr;
			if (!e)
				return nullptr;
			const NkVec3f alb{m.albedo[0], m.albedo[1], m.albedo[2]};
			e->SetAlbedo(alb, m.alpha)->SetRoughness(m.rugosite)->SetMetallic(m.metal);
			e->SetClearcoat(m.vernis, m.vernisRugosite)->SetSubsurface(m.diffusion, alb);
			// un emissif sans teinte emet sa couleur
			const bool isNull = m.emissif[0] <= 0.001f && m.emissif[1] <= 0.001f && m.emissif[2] <= 0.001f;
			const bool sienne = isNull && m.type == (int32)NkMaterialType::NK_MaterialType_Emissive;
			e->SetEmissive(sienne ? alb : NkVec3f{m.emissif[0], m.emissif[1], m.emissif[2]}, m.forceEmissif);
			e->SetParallaxScale(m.parallaxe);
			e->SetTransShadowMode((uint32)m.shadow);
			for (int32 c = 0; c < 5; ++c) {
				if (!m.maps[c][0])
					continue;
				NkTexHandle t;
				if (NkTextureLibrary *tl = r->GetTextures()) {
					NkLoadOptions o;
					o.srgb =
						c == 0 || c == 3; // la couleur et l'emissif ; une normale ou une rugosite est deja lineaire
					t = tl->Load(NkString(m.maps[c]), o);
				}
				if (!t.IsValid()) {
					NkPrintfOutput("[scene-realiste] texture introuvable : %s\n", m.maps[c]);
					continue;
				}
				if (textures)
					textures[c] = t;
				switch (c) {
					case 0:
						e->SetAlbedoMap(t);
						break;
					case 1:
						e->SetNormalMap(t, m.normalStrength);
						break;
					case 2:
						e->SetORMMap(t);
						break;
					case 3:
						e->SetEmissiveMap(t);
						break;
					default:
						e->SetTexture("height", t);
						e->SetParallaxScale(m.parallaxe);
						break;
				}
			}
			if (m.waterTwoPasses)
				e->SetWaterTwoPasses(true);
			e->SetAnisotropy(m.anisotropie)->SetSheen(m.lustre);
			return e;
		}

		// (deplace de NKCraft, HostMatSlotToDC)
		void NkRrDrawMaterial(const NkRrMaterial &m, NkDrawCall3D &dc) {
			dc.tint = {m.albedo[0], m.albedo[1], m.albedo[2]};
			dc.alpha = m.alpha; // il route le dessin vers la file transparente
			dc.metallic = m.metal;
			dc.roughness = Mute("matiere") ? m.metal : m.rugosite;
			dc.clearcoat = m.vernis;
			dc.clearcoatRough = m.vernisRugosite;
			dc.subsurface = m.diffusion;
			dc.subsurfaceColor = dc.tint;
			// (01/01/2027) LE FEUILLAGE porte sa couleur dans l'instance (foliage.frag.nksl : texture x albedo de l'instance x
			// teinte de l'appel), au contraire du PBR qui ne lit que la teinte. La teinte repetait donc l'albedo : la
			// couleur des feuilles sortait au CARRE (0,14 de bleu devenait 0,02), deux fois trop sombre et trop saturee.
			if (m.type == (int32)NkMaterialType::NK_MaterialType_Foliage && !Mute("feuillage_teinte"))
				dc.tint = {1.f, 1.f, 1.f};
			// (01/01/2027) LE VERRE, L'EMISSIF, LE TISSU ET L'UNI font de meme (texture x albedo de l'instance x teinte) : leur
			// couleur aussi sortait au carre. Contre-epreuve : la mutation « teinte_double ».
			const bool carriesColor = m.type == (int32)NkMaterialType::NK_MaterialType_Glass
									  || m.type == (int32)NkMaterialType::NK_MaterialType_Emissive
									  || m.type == (int32)NkMaterialType::NK_MaterialType_Cloth
									  || m.type == (int32)NkMaterialType::NK_MaterialType_Unlit;
			if (carriesColor && !Mute("teinte_double"))
				dc.tint = {1.f, 1.f, 1.f};
		}

		// ── LES MORCEAUX ──
		void NkRrLocalPiece(const NkRrPiece &m, NkVector<NkVertex3D> &l, float32 *c) {
			for (int32 q = 0; q < 3; ++q)
				c[q] = 0.5f * (m.mn[q] + m.mx[q]);
			l.Resize(m.vertices.Size());
			for (usize k = 0; k < l.Size(); ++k) {
				l[k] = m.vertices[k];
				l[k].pos = {m.vertices[k].pos.x - c[0], m.vertices[k].pos.y - c[1], m.vertices[k].pos.z - c[2]};
			}
		}

		void NkRrSurfacePieces(NkRrPiece *m, usize n, NkVector<NkRrSurface> &s) {
			s.Clear();
			s.Resize(n);
			for (usize i = 0; i < n; ++i) {
				NkRrPiece &o = m[Mute("ordre") ? n - 1u - i : i];
				s[i].vertices = &o.vertices;
				s[i].indices = &o.indices;
				s[i].excluded = o.excluded || o.indices.Empty();
				for (int32 q = 0; q < 3; ++q) {
					s[i].mn[q] = o.mn[q];
					s[i].mx[q] = o.mx[q];
				}
			}
		}

		// ── LA GRILLE VOXEL ── (deplace de NKCraft, NkRealisteRebatirGI : les memes nombres)
		void NkRrGridPlace(const float32 *mn, const float32 *mx, NkRrGrid &g) {
			const float32 margin = 1.5f;
			g.mn[0] = mn[0] - margin;
			g.mn[1] = mn[1] - 0.5f;
			g.mn[2] = mn[2] - margin;
			g.mx[0] = mx[0] + margin;
			g.mx[1] = mx[1] + 1.0f;
			g.mx[2] = mx[2] + margin;
			// des voxels d'environ 20 cm (l'epaisseur d'un mur), multiples de 8, 256 au plus
			for (int32 q = 0; q < 3; ++q) {
				int32 n = (int32)((g.mx[q] - g.mn[q]) / (Mute("grille") ? 0.40f : 0.20f)) + 1;
				n = ((n + 7) / 8) * 8;
				g.res[q] = (uint32)(n < 16 ? 16 : (n > 256 ? 256 : n));
			}
			// le trajet d'ombre de l'injection couvre la diagonale de la grille
			const float32 dx = g.mx[0] - g.mn[0], dy = g.mx[1] - g.mn[1], dz = g.mx[2] - g.mn[2];
			const float32 vs = dx / (float32)g.res[0];
			g.shadowStep = (uint32)(math::NkSqrt(dx * dx + dy * dy + dz * dz) / (vs * 1.25f)) + 1u;
		}

		void NkRrGridTriangle(NkVoxelAOSystem *v, const NkVertex3D &a, const NkVertex3D &b, const NkVertex3D &c,
								const float32 *mean, float32 opacity, bool foliage, bool pergola) {
			const uint32 col = a.color;
			v->RegisterTriangle(a.pos, c.pos, b.pos,
								math::NkVec3f{(float32)(col & 0xFFu) / 255.f * mean[0],
											  (float32)((col >> 8) & 0xFFu) / 255.f * mean[1],
											  (float32)((col >> 16) & 0xFFu) / 255.f * mean[2]},
								opacity, foliage, pergola);
		}

		bool NkRrGridOpen(NkRenderer *r, const NkRrGrid &g) {
			NkVoxelAOSystem *v = r ? r->GetVoxelAO() : nullptr;
			if (!v)
				return false;
			v->Clear();
			v->SetLevels(g.levels, g.scale);
			if (!v->Reconfigure({g.mn[0], g.mn[1], g.mn[2]}, {g.mx[0], g.mx[1], g.mx[2]}, g.res[0], g.res[1], g.res[2],
								g.shadowStep))
				return false;
			if (r->GetRender3D())
				r->GetRender3D()->SetVoxelAO(v); // la texture a pu etre recreee
			return true;
		}

		void NkRrGridInject(NkRenderer *r, const NkRrGrid &g, const NkVector<NkLightDesc> &lumieres) {
			NkVoxelAOSystem *v = r ? r->GetVoxelAO() : nullptr;
			if (!v)
				return;
			v->SetFilter(g.filter);
			v->SetCoverage(g.coverage);
			v->SetRebonds(g.rebonds);
			v->Build();
			NkVector<NkLightDesc> li = lumieres;
			NkLightsAddLuminaires(g.luminaires, li);
			v->SetGIIntensity(g.intensite);
			const bool ciel = g.ciel[0] > 0.f || g.ciel[1] > 0.f || g.ciel[2] > 0.f;
			v->SetCielInjecte(math::NkVec3f{g.ciel[0], g.ciel[1], g.ciel[2]}, ciel ? 16u : 0u);
			v->InjectLighting(li);
		}

		bool NkRrGridFill(NkRenderer *r, const NkRrGrid &g, const NkRrPiece *m, usize n,
						  const NkVector<NkLightDesc> &lumieres) {
			if (!g.active || !NkRrGridOpen(r, g))
				return false;
			for (usize i = 0; i < n; ++i)
				for (usize k = 0; k + 2 < m[i].indices.Size(); k += 3)
					NkRrGridTriangle(r->GetVoxelAO(), m[i].vertices[m[i].indices[k]],
									   m[i].vertices[m[i].indices[k + 1]], m[i].vertices[m[i].indices[k + 2]], m[i].mean,
									   m[i].opacity, m[i].foliage, m[i].pergola);
			NkRrGridInject(r, g, lumieres);
			return true;
		}

		bool NkRrGridProbes(NkRenderer *r, const NkRrGrid &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrPrecomputeApplied &p) {
			// (21/12/2026) la meme cuisson que le suivi de la lumiere (NkLiveLight.h), ici d'une traite
			NkRrProbesRequest d;
			if (!NkRrRequestProbes(r, g, bmn, bmx, lumieres, d))
				return false;
			NkVxSummary b;
			const bool cuite = NkRrProbesBake(*r->GetVoxelAO(), d, p.volume, b);
			p.mode = 0.f; // celui par defaut
			const bool posee = cuite && NkRrApplyPrecompute(r, p);
			// (22/12/2026) ... et les sondes de reflet (NkVxSettings::reflets) : nombre, cote, rayons, duree
			NkPrintfOutput(
				"[rendu-realiste] SONDES DE LA GRILLE : %s%s ; %dx%dx%d au pas de %.2f m (%d eteinte(s)), %u face(s), "
				"sol dehors "
				"%.3f ; ciel %s ; faces %.0f ms, rebonds %.0f ms, sondes %.0f ms ; sondes de reflet %d (demandees %d), "
				"%dx%d texels, "
				"%.1f M rayons, %.0f ms\n",
				posee ? "liees" : "REFUSEES", d.settings.radianceUnique ? " (MUTATION : une radiance par case)" : "",
				(int)d.place.nx, (int)d.place.ny, (int)d.place.nz, (double)d.place.pas, (int)b.sondes.eteintes,
				(unsigned)b.faces, (double)b.groundOutside[1], d.cielImage ? "de l'image" : "constant", b.msFaces,
				b.msRebonds, b.msSondes, (int)b.reflets, (int)d.settings.reflets, (int)b.reflectionsSide,
				(int)b.reflectionsSide, (double)b.reflectionRays * 1e-6, b.msReflets);
			return posee;
		}

		// ── LES FICHIERS ──
		void NkRrPreparedPath(const char *scene, char *dst, usize cap) {
			if (!dst || cap == 0)
				return;
			dst[0] = 0;
			if (!scene)
				return;
			usize n = 0, point = 0;
			for (; scene[n]; ++n) {
				if (scene[n] == '.')
					point = n;
				else if (scene[n] == '/' || scene[n] == '\\')
					point = 0;
			}
			const usize base = point > 0 ? point : n;
			if (base + 8u > cap)
				return;
			memory::NkCopy(dst, scene, base);
			memory::NkCopy(dst + base, ".nkprep", 8u);
		}

		bool NkRrPreparedWrite(const char *path, const NkRrPreparedScene &s) {
			NkVector<nk_uint8> f;
			NkSceneBand b;
			b.output = &f;
			DescribeScene(b, const_cast<NkRrPreparedScene &>(s)); // ecrire ne change rien a la scene
			return path && path[0] && NkFile::WriteAllBytes(path, f);
		}

		bool NkRrPreparedRead(const char *path, NkRrPreparedScene &s) {
			s = NkRrPreparedScene{};
			if (!ReadBack(path, s, DescribeScene)) {
				s = NkRrPreparedScene{};
				return false;
			}
			if (Mute("sommet") && !s.pieces.Empty() && !s.pieces[0].vertices.Empty())
				s.pieces[0].vertices[0].pos.x += 0.25f;
			return true;
		}

		uint64 NkRrPreparedFingerprint(const NkRrPreparedScene &s) {
			NkSceneBand b;
			b.mode = NkSceneBand::NK_Mode_Fingerprint;
			DescribeScene(b, const_cast<NkRrPreparedScene &>(s));
			return b.h;
		}

		bool NkRrViewWrite(const char *path, const NkRrView &v) {
			NkVector<nk_uint8> f;
			NkSceneBand b;
			b.output = &f;
			DescribeView(b, const_cast<NkRrView &>(v));
			return path && path[0] && NkFile::WriteAllBytes(path, f);
		}

		bool NkRrViewRead(const char *path, NkRrView &v) {
			v = NkRrView{};
			return ReadBack(path, v, DescribeView);
		}

		// ── LE BANC ──
		int32 NkRrRealisticSceneBench(const char *folder) {
			int32 failures = 0;
			auto reported = [&failures](const char *what, bool ok) {
				NkPrintfOutput("[banc-scene-realiste] %s : %s\n", what, ok ? "VERT" : "ROUGE");
				failures += ok ? 0 : 1;
			};
			// une piece de trois morceaux : un sol, un mur, une vitre
			NkRrPreparedScene s;
			s.pieces.Resize(3);
			for (usize i = 0; i < 3; ++i) {
				NkRrPiece &m = s.pieces[i];
				(void)NkSnprintf(m.name, sizeof(m.name), "morceau_%u", (unsigned)i);
				const float32 t = 2.f + (float32)i;
				const float32 p[4][3] = {
					{0.f, 0.f, 0.f}, {t, 0.f, 0.f}, {t, i ? t : 0.f, i ? 0.f : t}, {0.f, i ? t : 0.f, i ? 0.f : t}};
				const uint32 q[6] = {0, 1, 2, 0, 2, 3};
				for (uint32 k = 0; k < 6; ++k) {
					NkVertex3D v{};
					v.pos = {p[q[k]][0], p[q[k]][1], p[q[k]][2]};
					v.normal = {0.f, i ? 0.f : 1.f, i ? 1.f : 0.f};
					v.color = 0xFF8040C0u + (uint32)i;
					m.vertices.PushBack(v);
					m.indices.PushBack(k);
					const float32 w[3] = {v.pos.x, v.pos.y, v.pos.z};
					for (int32 a = 0; a < 3; ++a) {
						m.mn[a] = w[a] < m.mn[a] ? w[a] : m.mn[a];
						m.mx[a] = w[a] > m.mx[a] ? w[a] : m.mx[a];
					}
				}
				m.excluded = i == 2;
				m.matiere.rugosite = 0.3f + 0.1f * (float32)i;
				m.matiere.type = i == 2 ? 5 : 0;
				m.matiere.alpha = i == 2 ? 0.18f : 1.f;
				m.matiere.waterTwoPasses = i == 2;
				(void)NkSnprintf(m.matiere.maps[0], sizeof(m.matiere.maps[0]), "cartes/%u.png", (unsigned)i);
			}
			s.batMx[0] = s.batMx[1] = s.batMx[2] = 4.f;
			s.grid.active = true;
			NkRrGridPlace(s.batMn, s.batMx, s.grid);
			reported("la grille voxel : 40 x 32 x 40, des voxels de 17,5 cm",
					 s.grid.res[0] == 40u && s.grid.res[1] == 32u && s.grid.res[2] == 40u);
			NkLightDesc lampe;
			lampe.type = NkLightType::NK_LightType_Point;
			lampe.position = {1.f, 2.f, 1.f};
			s.grid.luminaires.PushBack(lampe);

			char ch[600];
			(void)NkSnprintf(ch, sizeof(ch), "%s/banc_scene.nkprep", folder && folder[0] ? folder : ".");
			NkRrPreparedScene t;
			reported("la scene preparee s'ecrit", NkRrPreparedWrite(ch, s));
			reported("elle se relit", NkRrPreparedRead(ch, t));
			reported("la scene relue porte la meme empreinte",
					 NkRrPreparedFingerprint(s) == NkRrPreparedFingerprint(t));
			// tronquee d'un octet : refusee, et la scene rendue est vide
			NkVector<nk_uint8> f = NkFile::ReadAllBytes(ch);
			if (!f.Empty())
				f.Resize(f.Size() - 1u);
			(void)NkFile::WriteAllBytes(ch, f);
			NkRrPreparedScene u;
			reported("un fichier tronque est refuse", !NkRrPreparedRead(ch, u) && u.pieces.Empty());

			// les surfaces dans l'ordre des morceaux : LE MEME PLACEMENT que la scene d'origine
			NkRrPiece *mt = t.pieces.Data();
			NkVector<NkRrSurface> a;
			NkRrSurfacePieces(mt, t.pieces.Size(), a);
			reported("les surfaces suivent l'ordre des morceaux", a.Size() == 3 && a[0].vertices == &mt[0].vertices &&
																	  a[2].excluded && !a[0].excluded &&
																	  a[2].indices == &mt[2].indices);
			NkVector<NkVertex3D> l;
			float32 c[3];
			NkRrLocalPiece(s.pieces[1], l, c);
			reported("les sommets locaux entourent le centre",
					 l.Size() == 6 && l[0].pos.x == -1.5f && c[0] == 1.5f && c[1] == 1.5f);

			NkDrawCall3D dc;
			NkRrDrawMaterial(s.pieces[2].matiere, dc);
			reported("l'appel de dessin porte la matiere",
					 dc.roughness == s.pieces[2].matiere.rugosite && dc.alpha == 0.18f);

			NkRrView v, w;
			v.eye[1] = 1.5f;
			v.fovY = 73.7f;
			v.lumieres.PushBack(lampe);
			(void)NkSnprintf(ch, sizeof(ch), "%s/banc_vue.nkvue", folder && folder[0] ? folder : ".");
			reported("la vue s'ecrit et se relit", NkRrViewWrite(ch, v) && NkRrViewRead(ch, w) && w.eye[1] == 1.5f &&
													   w.fovY == 73.7f && w.lumieres.Size() == 1 &&
													   w.lumieres[0].position.y == 2.f);
			NkPrintfOutput("[banc-scene-realiste] %d echec(s) -> %s\n", (int)failures,
						   failures == 0 ? "VERT" : "ROUGE");
			return failures;
		}
	} // namespace renderer
} // namespace nkentseu
