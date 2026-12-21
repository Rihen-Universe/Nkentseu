// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkSceneRealiste.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
#include "NKRenderer/Tools/Realiste/NkSceneRealiste.h"
#include "NKRenderer/Tools/Realiste/NkLumiereAppliquee.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelSondes.h"
#include "NKRenderer/NkRenderer.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkUtils.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {
		namespace {
			/// la mutation demandee (contre-epreuve) ; relue a chaque appel : le banc la change
			bool Mute(const char *nom) {
				const char *m = env::GetEnvVar("NK_SCENE_REALISTE_MUTATION");
				return m && NkString(m) == nom;
			}

			// ── UNE SEULE DESCRIPTION DU FICHIER, pour ecrire, relire et prendre l'empreinte ──
			struct Bande {
					enum Mode { Ecrire, Lire, Empreinte };
					Mode mode = Ecrire;
					NkVector<nk_uint8> *sortie = nullptr;
					const nk_uint8 *source = nullptr;
					usize taille = 0, tete = 0;
					uint64 h = 1469598103934665603ull;
					bool bon = true;
					void Octets(void *p, usize n) {
						if (!bon || n == 0)
							return;
						const nk_uint8 *o = (const nk_uint8 *)p;
						if (mode == Ecrire) {
							const usize d = sortie->Size();
							sortie->Resize(d + n);
							memory::NkCopy(sortie->Data() + d, p, n);
						} else if (mode == Lire) {
							if (n > taille - tete) {
								bon = false;
								return;
							}
							memory::NkCopy(p, source + tete, n);
							tete += n;
						} else
							for (usize i = 0; i < n; ++i)
								h = (h ^ o[i]) * 1099511628211ull;
					}
					template <typename T> void V(T &v) {
						Octets(&v, sizeof(T));
					}
					void B(bool &b) {
						nk_uint8 o = b ? 1u : 0u;
						V(o);
						b = o != 0u;
					}
					/// une suite de valeurs brutes, sa longueur d'abord (refusee si le fichier ne peut pas la porter)
					template <typename T> void Suite(NkVector<T> &v) {
						uint32 n = (uint32)v.Size();
						V(n);
						if (mode == Lire) {
							if (!bon || (usize)n * sizeof(T) > taille - tete) {
								bon = false;
								return;
							}
							v.Resize(n);
						}
						Octets(v.Data(), (usize)n * sizeof(T));
					}
			};
			void Entete(Bande &b, uint32 magie) {
				uint32 m = magie, version = 1u, ts = (uint32)sizeof(NkVertex3D), tl = (uint32)sizeof(NkLightDesc);
				b.V(m);
				b.V(version);
				b.V(ts);
				b.V(tl);
				if (b.mode == Bande::Lire &&
					(m != magie || version != 1u || ts != (uint32)sizeof(NkVertex3D) || tl != (uint32)sizeof(NkLightDesc)))
					b.bon = false; // un autre fichier, ou une autre version du moteur : refuse
			}
			void DecrireMatiere(Bande &b, NkRrMatiere &m) {
				for (int32 c = 0; c < 5; ++c)
					b.Octets(m.cartes[c], sizeof(m.cartes[c]));
				b.V(m.type);
				b.Octets(m.albedo, sizeof(m.albedo));
				b.V(m.alpha);
				b.V(m.rugosite);
				b.V(m.metal);
				b.V(m.vernis);
				b.V(m.vernisRugosite);
				b.V(m.diffusion);
				b.V(m.forceNormale);
				b.V(m.forceEmissif);
				b.Octets(m.emissif, sizeof(m.emissif));
				b.V(m.parallaxe);
				b.V(m.anisotropie);
				b.V(m.lustre);
				b.V(m.ombre);
				b.B(m.eauDeuxPasses);
				for (int32 c = 0; c < 5; ++c)
					m.cartes[c][sizeof(m.cartes[c]) - 1] = 0;
			}
			void DecrireScene(Bande &b, NkRrScenePreparee &s) {
				Entete(b, 0x52504B4Eu); // « NKPR »
				b.Octets(s.batMn, sizeof(s.batMn));
				b.Octets(s.batMx, sizeof(s.batMx));
				NkRrGrille &g = s.grille;
				b.B(g.active);
				b.Octets(g.mn, sizeof(g.mn));
				b.Octets(g.mx, sizeof(g.mx));
				b.Octets(g.res, sizeof(g.res));
				b.V(g.pasOmbre);
				b.V(g.niveaux);
				b.V(g.echelle);
				b.V(g.filtre);
				b.B(g.couverture);
				b.V(g.rebonds);
				b.V(g.intensite);
				b.Octets(g.ciel, sizeof(g.ciel));
				b.Suite(g.luminaires);
				uint32 n = (uint32)s.morceaux.Size();
				b.V(n);
				if (b.mode == Bande::Lire) {
					if (!b.bon || (usize)n * sizeof(NkRrMatiere) / 2u > b.taille) { // un nombre que le fichier ne peut pas porter
						b.bon = false;
						return;
					}
					s.morceaux.Resize(n);
				}
				for (uint32 i = 0; i < n && b.bon; ++i) {
					NkRrMorceau &m = s.morceaux[i];
					b.Octets(m.nom, sizeof(m.nom));
					m.nom[sizeof(m.nom) - 1] = 0;
					b.Octets(m.mn, sizeof(m.mn));
					b.Octets(m.mx, sizeof(m.mx));
					b.B(m.exclu);
					DecrireMatiere(b, m.matiere);
					b.V(m.opacite);
					b.Octets(m.moyenne, sizeof(m.moyenne));
					b.B(m.feuillage);
					b.B(m.pergola);
					b.Suite(m.sommets);
					b.Suite(m.indices);
					if (b.mode == Bande::Lire)
						for (usize k = 0; k < m.indices.Size() && b.bon; ++k)
							b.bon = m.indices[k] < (uint32)m.sommets.Size();
				}
			}
			void DecrireVue(Bande &b, NkRrVue &v) {
				Entete(b, 0x55564B4Eu); // « NKVU »
				b.Octets(v.oeil, sizeof(v.oeil));
				b.Octets(v.cible, sizeof(v.cible));
				b.Octets(v.haut, sizeof(v.haut));
				b.V(v.fovY);
				b.V(v.aspect);
				b.V(v.pres);
				b.V(v.loin);
				b.V(v.temps);
				b.Suite(v.lumieres);
			}
			template <typename T, typename F> bool Relire(const char *chemin, T &t, F decrire) {
				if (!chemin || !chemin[0] || !NkFile::Exists(chemin))
					return false;
				const NkVector<nk_uint8> f = NkFile::ReadAllBytes(chemin);
				Bande b;
				b.mode = Bande::Lire;
				b.source = f.Data();
				b.taille = f.Size();
				decrire(b, t);
				return b.bon && b.tete == b.taille; // un octet de trop ou de moins : refuse
			}
		} // namespace

		// ── LA MATIERE ──
		// (deplace de NKCraft, Viewport/NkDemo3D.cpp, HostMatRebuildEngine : les memes appels, dans le meme ordre)
		NkMaterial *NkRrMatiereCreer(NkRenderer *r, const NkRrMatiere &m, NkTexHandle *textures) {
			NkMaterialSystem *ms = r ? r->GetMaterials() : nullptr;
			NkMaterial *e = ms ? NkMaterial::Create(ms, (NkMaterialType)m.type) : nullptr;
			if (!e)
				return nullptr;
			const NkVec3f alb{m.albedo[0], m.albedo[1], m.albedo[2]};
			e->SetAlbedo(alb, m.alpha)->SetRoughness(m.rugosite)->SetMetallic(m.metal);
			e->SetClearcoat(m.vernis, m.vernisRugosite)->SetSubsurface(m.diffusion, alb);
			// un emissif sans teinte emet sa couleur
			const bool nul = m.emissif[0] <= 0.001f && m.emissif[1] <= 0.001f && m.emissif[2] <= 0.001f;
			const bool sienne = nul && m.type == (int32)NkMaterialType::NK_EMISSIVE;
			e->SetEmissive(sienne ? alb : NkVec3f{m.emissif[0], m.emissif[1], m.emissif[2]}, m.forceEmissif);
			e->SetParallaxScale(m.parallaxe);
			e->SetTransShadowMode((uint32)m.ombre);
			for (int32 c = 0; c < 5; ++c) {
				if (!m.cartes[c][0])
					continue;
				NkTexHandle t;
				if (NkTextureLibrary *tl = r->GetTextures()) {
					NkLoadOptions o;
					o.srgb = c == 0 || c == 3; // la couleur et l'emissif ; une normale ou une rugosite est deja lineaire
					t = tl->Load(NkString(m.cartes[c]), o);
				}
				if (!t.IsValid()) {
					NkPrintfSortie("[scene-realiste] texture introuvable : %s\n", m.cartes[c]);
					continue;
				}
				if (textures)
					textures[c] = t;
				switch (c) {
					case 0: e->SetAlbedoMap(t); break;
					case 1: e->SetNormalMap(t, m.forceNormale); break;
					case 2: e->SetORMMap(t); break;
					case 3: e->SetEmissiveMap(t); break;
					default:
						e->SetTexture("height", t);
						e->SetParallaxScale(m.parallaxe);
						break;
				}
			}
			if (m.eauDeuxPasses)
				e->SetEauDeuxPasses(true);
			e->SetAnisotropy(m.anisotropie)->SetSheen(m.lustre);
			return e;
		}
		// (deplace de NKCraft, HostMatSlotToDC)
		void NkRrMatiereDessin(const NkRrMatiere &m, NkDrawCall3D &dc) {
			dc.tint = {m.albedo[0], m.albedo[1], m.albedo[2]};
			dc.alpha = m.alpha; // il route le dessin vers la file transparente
			dc.metallic = m.metal;
			dc.roughness = Mute("matiere") ? m.metal : m.rugosite;
			dc.clearcoat = m.vernis;
			dc.clearcoatRough = m.vernisRugosite;
			dc.subsurface = m.diffusion;
			dc.subsurfaceColor = dc.tint;
		}

		// ── LES MORCEAUX ──
		void NkRrMorceauLocal(const NkRrMorceau &m, NkVector<NkVertex3D> &l, float32 *c) {
			for (int32 q = 0; q < 3; ++q)
				c[q] = 0.5f * (m.mn[q] + m.mx[q]);
			l.Resize(m.sommets.Size());
			for (usize k = 0; k < l.Size(); ++k) {
				l[k] = m.sommets[k];
				l[k].pos = {m.sommets[k].pos.x - c[0], m.sommets[k].pos.y - c[1], m.sommets[k].pos.z - c[2]};
			}
		}
		void NkRrMorceauxSurfaces(NkRrMorceau *m, usize n, NkVector<NkRrSurface> &s) {
			s.Clear();
			s.Resize(n);
			for (usize i = 0; i < n; ++i) {
				NkRrMorceau &o = m[Mute("ordre") ? n - 1u - i : i];
				s[i].sommets = &o.sommets;
				s[i].indices = &o.indices;
				s[i].exclu = o.exclu || o.indices.Empty();
				for (int32 q = 0; q < 3; ++q) {
					s[i].mn[q] = o.mn[q];
					s[i].mx[q] = o.mx[q];
				}
			}
		}

		// ── LA GRILLE VOXEL ── (deplace de NKCraft, NkRealisteRebatirGI : les memes nombres)
		void NkRrGrillePlacer(const float32 *mn, const float32 *mx, NkRrGrille &g) {
			const float32 marge = 1.5f;
			g.mn[0] = mn[0] - marge;
			g.mn[1] = mn[1] - 0.5f;
			g.mn[2] = mn[2] - marge;
			g.mx[0] = mx[0] + marge;
			g.mx[1] = mx[1] + 1.0f;
			g.mx[2] = mx[2] + marge;
			// des voxels d'environ 20 cm (l'epaisseur d'un mur), multiples de 8, 256 au plus
			for (int32 q = 0; q < 3; ++q) {
				int32 n = (int32)((g.mx[q] - g.mn[q]) / (Mute("grille") ? 0.40f : 0.20f)) + 1;
				n = ((n + 7) / 8) * 8;
				g.res[q] = (uint32)(n < 16 ? 16 : (n > 256 ? 256 : n));
			}
			// le trajet d'ombre de l'injection couvre la diagonale de la grille
			const float32 dx = g.mx[0] - g.mn[0], dy = g.mx[1] - g.mn[1], dz = g.mx[2] - g.mn[2];
			const float32 vs = dx / (float32)g.res[0];
			g.pasOmbre = (uint32)(math::NkSqrt(dx * dx + dy * dy + dz * dz) / (vs * 1.25f)) + 1u;
		}
		void NkRrGrilleTriangle(NkVoxelAOSystem *v, const NkVertex3D &a, const NkVertex3D &b, const NkVertex3D &c,
								const float32 *moyenne, float32 opacite, bool feuillage, bool pergola) {
			const uint32 col = a.color;
			v->RegisterTriangle(a.pos, c.pos, b.pos,
								math::NkVec3f{(float32)(col & 0xFFu) / 255.f * moyenne[0],
											  (float32)((col >> 8) & 0xFFu) / 255.f * moyenne[1],
											  (float32)((col >> 16) & 0xFFu) / 255.f * moyenne[2]},
								opacite, feuillage, pergola);
		}
		bool NkRrGrilleOuvrir(NkRenderer *r, const NkRrGrille &g) {
			NkVoxelAOSystem *v = r ? r->GetVoxelAO() : nullptr;
			if (!v)
				return false;
			v->Clear();
			v->SetNiveaux(g.niveaux, g.echelle);
			if (!v->Reconfigure({g.mn[0], g.mn[1], g.mn[2]}, {g.mx[0], g.mx[1], g.mx[2]}, g.res[0], g.res[1], g.res[2], g.pasOmbre))
				return false;
			if (r->GetRender3D())
				r->GetRender3D()->SetVoxelAO(v); // la texture a pu etre recreee
			return true;
		}
		void NkRrGrilleInjecter(NkRenderer *r, const NkRrGrille &g, const NkVector<NkLightDesc> &lumieres) {
			NkVoxelAOSystem *v = r ? r->GetVoxelAO() : nullptr;
			if (!v)
				return;
			v->SetFiltre(g.filtre);
			v->SetCouverture(g.couverture);
			v->SetRebonds(g.rebonds);
			v->Build();
			NkVector<NkLightDesc> li = lumieres;
			for (usize k = 0; k < g.luminaires.Size(); ++k)
				li.PushBack(g.luminaires[k]);
			v->SetGIIntensity(g.intensite);
			const bool ciel = g.ciel[0] > 0.f || g.ciel[1] > 0.f || g.ciel[2] > 0.f;
			v->SetCielInjecte(math::NkVec3f{g.ciel[0], g.ciel[1], g.ciel[2]}, ciel ? 16u : 0u);
			v->InjectLighting(li);
		}
		bool NkRrGrilleRemplir(NkRenderer *r, const NkRrGrille &g, const NkRrMorceau *m, usize n, const NkVector<NkLightDesc> &lumieres) {
			if (!g.active || !NkRrGrilleOuvrir(r, g))
				return false;
			for (usize i = 0; i < n; ++i)
				for (usize k = 0; k + 2 < m[i].indices.Size(); k += 3)
					NkRrGrilleTriangle(r->GetVoxelAO(), m[i].sommets[m[i].indices[k]], m[i].sommets[m[i].indices[k + 1]],
									   m[i].sommets[m[i].indices[k + 2]], m[i].moyenne, m[i].opacite, m[i].feuillage, m[i].pergola);
			NkRrGrilleInjecter(r, g, lumieres);
			return true;
		}
		bool NkRrSondesDeGrille(NkRenderer *r, const NkRrGrille &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrPrecalculApplique &p) {
			const char *choix = env::GetEnvVar("NK_SONDES_GRILLE");
			const NkVoxelAOSystem *v = r ? r->GetVoxelAO() : nullptr;
			if (!v || !g.active || (choix && choix[0] == '0'))
				return false;
			const float32 vs = (g.mx[0] - g.mn[0]) / (float32)(g.res[0] > 0u ? g.res[0] : 1u);
			// une sonde pour deux cases au plus serre : en deca, deux sondes voisines liraient les memes faces
			NkSdGrille sondes;
			if (!NkRrPlacerGrilleSondes(bmn, bmx, math::NkMax(0.40f, 2.f * vs), kNkLaBudgetSondes, sondes))
				return false;
			NkVector<NkLightDesc> li = lumieres;
			for (usize k = 0; k < g.luminaires.Size(); ++k)
				li.PushBack(g.luminaires[k]);
			for (usize k = 0; k < li.Size(); ++k)
				li[k].intensity *= g.intensite;
			NkVxReglages reg;
			reg.radianceUnique = choix && NkString(choix) == "unique";
			// LE CIEL : celui de l'image, par direction, dans les unites ou le nuanceur l'emploie (cube x force x teinte de l'IBL).
			// `g.ciel` est la constante des cones, environ le tiers du vrai ciel : elle ne sert que faute de mieux.
			NkVxCiel ciel;
			ciel.constante = {g.ciel[0] * g.intensite, g.ciel[1] * g.intensite, g.ciel[2] * g.intensite};
			const NkRender3D *r3 = r->GetRender3D();
			if (r3 && r3->GetIBLUseEnv() && r3->GetIBLStrength() > 0.f && r3->GetSkyParams().model == NkSkyModel::NK_SKY_HOSEK) {
				const NkSkyParams &sp = r3->GetSkyParams();
				const math::NkVec3f teinte = r3->GetIBLColor();
				ciel.l = 128;
				ciel.h = 64;
				NkHosekCielTable(sp, 1.f, ciel.l, ciel.h, ciel.table);
				for (int32 j = 0; j < ciel.h; ++j)
					for (int32 i = 0; i < ciel.l; ++i) {
						const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)ciel.h, ph = 6.28318531f * ((float32)i + 0.5f) / (float32)ciel.l;
						float32 *t = ciel.table.Data() + ((usize)j * (usize)ciel.l + (usize)i) * 3u;
						const math::NkVec3f c = NkSkyNuages({t[0], t[1], t[2]}, math::NkSin(th) * math::NkCos(ph), math::NkCos(th),
															math::NkSin(th) * math::NkSin(ph), sp);
						t[0] = c.x * teinte.x * r3->GetIBLStrength() * g.intensite;
						t[1] = c.y * teinte.y * r3->GetIBLStrength() * g.intensite;
						t[2] = c.z * teinte.z * r3->GetIBLStrength() * g.intensite;
					}
			}
			NkVxBilan b;
			const bool cuite = NkVxSondesCuire(*v, li, ciel, sondes, reg, p.volume, &b);
			p.mode = 0.f; // celui par defaut
			const bool posee = cuite && NkRrAppliquerPrecalcul(r, p);
			NkPrintfSortie("[rendu-realiste] SONDES DE LA GRILLE : %s%s ; %dx%dx%d au pas de %.2f m (%d eteinte(s)), %u face(s), sol dehors "
						   "%.3f ; ciel %s ; faces %.0f ms, rebonds %.0f ms, sondes %.0f ms\n",
						   posee ? "liees" : "REFUSEES", reg.radianceUnique ? " (MUTATION : une radiance par case)" : "", (int)sondes.nx,
						   (int)sondes.ny, (int)sondes.nz, (double)sondes.pas, (int)b.sondes.eteintes, (unsigned)b.faces, (double)b.solDehors[1],
						   ciel.l > 0 ? "de l'image" : "constant", b.msFaces, b.msRebonds, b.msSondes);
			return posee;
		}

		// ── LES FICHIERS ──
		void NkRrPrepareeChemin(const char *scene, char *dst, usize cap) {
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
		bool NkRrPrepareeEcrire(const char *chemin, const NkRrScenePreparee &s) {
			NkVector<nk_uint8> f;
			Bande b;
			b.sortie = &f;
			DecrireScene(b, const_cast<NkRrScenePreparee &>(s)); // ecrire ne change rien a la scene
			return chemin && chemin[0] && NkFile::WriteAllBytes(chemin, f);
		}
		bool NkRrPrepareeLire(const char *chemin, NkRrScenePreparee &s) {
			s = NkRrScenePreparee{};
			if (!Relire(chemin, s, DecrireScene)) {
				s = NkRrScenePreparee{};
				return false;
			}
			if (Mute("sommet") && !s.morceaux.Empty() && !s.morceaux[0].sommets.Empty())
				s.morceaux[0].sommets[0].pos.x += 0.25f;
			return true;
		}
		uint64 NkRrPrepareeEmpreinte(const NkRrScenePreparee &s) {
			Bande b;
			b.mode = Bande::Empreinte;
			DecrireScene(b, const_cast<NkRrScenePreparee &>(s));
			return b.h;
		}
		bool NkRrVueEcrire(const char *chemin, const NkRrVue &v) {
			NkVector<nk_uint8> f;
			Bande b;
			b.sortie = &f;
			DecrireVue(b, const_cast<NkRrVue &>(v));
			return chemin && chemin[0] && NkFile::WriteAllBytes(chemin, f);
		}
		bool NkRrVueLire(const char *chemin, NkRrVue &v) {
			v = NkRrVue{};
			return Relire(chemin, v, DecrireVue);
		}

		// ── LE BANC ──
		int32 NkRrBancSceneRealiste(const char *dossier) {
			int32 echecs = 0;
			auto dit = [&echecs](const char *quoi, bool ok) {
				NkPrintfSortie("[banc-scene-realiste] %s : %s\n", quoi, ok ? "VERT" : "ROUGE");
				echecs += ok ? 0 : 1;
			};
			// une piece de trois morceaux : un sol, un mur, une vitre
			NkRrScenePreparee s;
			s.morceaux.Resize(3);
			for (usize i = 0; i < 3; ++i) {
				NkRrMorceau &m = s.morceaux[i];
				(void)NkSnprintf(m.nom, sizeof(m.nom), "morceau_%u", (unsigned)i);
				const float32 t = 2.f + (float32)i;
				const float32 p[4][3] = {{0.f, 0.f, 0.f}, {t, 0.f, 0.f}, {t, i ? t : 0.f, i ? 0.f : t}, {0.f, i ? t : 0.f, i ? 0.f : t}};
				const uint32 q[6] = {0, 1, 2, 0, 2, 3};
				for (uint32 k = 0; k < 6; ++k) {
					NkVertex3D v{};
					v.pos = {p[q[k]][0], p[q[k]][1], p[q[k]][2]};
					v.normal = {0.f, i ? 0.f : 1.f, i ? 1.f : 0.f};
					v.color = 0xFF8040C0u + (uint32)i;
					m.sommets.PushBack(v);
					m.indices.PushBack(k);
					const float32 w[3] = {v.pos.x, v.pos.y, v.pos.z};
					for (int32 a = 0; a < 3; ++a) {
						m.mn[a] = w[a] < m.mn[a] ? w[a] : m.mn[a];
						m.mx[a] = w[a] > m.mx[a] ? w[a] : m.mx[a];
					}
				}
				m.exclu = i == 2;
				m.matiere.rugosite = 0.3f + 0.1f * (float32)i;
				m.matiere.type = i == 2 ? 5 : 0;
				m.matiere.alpha = i == 2 ? 0.18f : 1.f;
				m.matiere.eauDeuxPasses = i == 2;
				(void)NkSnprintf(m.matiere.cartes[0], sizeof(m.matiere.cartes[0]), "cartes/%u.png", (unsigned)i);
			}
			s.batMx[0] = s.batMx[1] = s.batMx[2] = 4.f;
			s.grille.active = true;
			NkRrGrillePlacer(s.batMn, s.batMx, s.grille);
			dit("la grille voxel : 40 x 32 x 40, des voxels de 17,5 cm",
				s.grille.res[0] == 40u && s.grille.res[1] == 32u && s.grille.res[2] == 40u);
			NkLightDesc lampe;
			lampe.type = NkLightType::NK_POINT;
			lampe.position = {1.f, 2.f, 1.f};
			s.grille.luminaires.PushBack(lampe);

			char ch[600];
			(void)NkSnprintf(ch, sizeof(ch), "%s/banc_scene.nkprep", dossier && dossier[0] ? dossier : ".");
			NkRrScenePreparee t;
			dit("la scene preparee s'ecrit", NkRrPrepareeEcrire(ch, s));
			dit("elle se relit", NkRrPrepareeLire(ch, t));
			dit("la scene relue porte la meme empreinte", NkRrPrepareeEmpreinte(s) == NkRrPrepareeEmpreinte(t));
			// tronquee d'un octet : refusee, et la scene rendue est vide
			NkVector<nk_uint8> f = NkFile::ReadAllBytes(ch);
			if (!f.Empty())
				f.Resize(f.Size() - 1u);
			(void)NkFile::WriteAllBytes(ch, f);
			NkRrScenePreparee u;
			dit("un fichier tronque est refuse", !NkRrPrepareeLire(ch, u) && u.morceaux.Empty());

			// les surfaces dans l'ordre des morceaux : LE MEME PLACEMENT que la scene d'origine
			NkRrMorceau *mt = t.morceaux.Data();
			NkVector<NkRrSurface> a;
			NkRrMorceauxSurfaces(mt, t.morceaux.Size(), a);
			dit("les surfaces suivent l'ordre des morceaux",
				a.Size() == 3 && a[0].sommets == &mt[0].sommets && a[2].exclu && !a[0].exclu && a[2].indices == &mt[2].indices);
			NkVector<NkVertex3D> l;
			float32 c[3];
			NkRrMorceauLocal(s.morceaux[1], l, c);
			dit("les sommets locaux entourent le centre", l.Size() == 6 && l[0].pos.x == -1.5f && c[0] == 1.5f && c[1] == 1.5f);

			NkDrawCall3D dc;
			NkRrMatiereDessin(s.morceaux[2].matiere, dc);
			dit("l'appel de dessin porte la matiere", dc.roughness == s.morceaux[2].matiere.rugosite && dc.alpha == 0.18f);

			NkRrVue v, w;
			v.oeil[1] = 1.5f;
			v.fovY = 73.7f;
			v.lumieres.PushBack(lampe);
			(void)NkSnprintf(ch, sizeof(ch), "%s/banc_vue.nkvue", dossier && dossier[0] ? dossier : ".");
			dit("la vue s'ecrit et se relit", NkRrVueEcrire(ch, v) && NkRrVueLire(ch, w) && w.oeil[1] == 1.5f && w.fovY == 73.7f &&
												  w.lumieres.Size() == 1 && w.lumieres[0].position.y == 2.f);
			NkPrintfSortie("[banc-scene-realiste] %d echec(s) -> %s\n", (int)echecs, echecs == 0 ? "VERT" : "ROUGE");
			return echecs;
		}
	} // namespace renderer
} // namespace nkentseu
