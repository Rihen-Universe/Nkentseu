// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumiereAppliquee.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (21/12/2026, rendu-tr-socle-17) l'application de la lumiere precalculee, deplacee de NKCraft (NkRenduRealiste.cpp :
// PlacerGrilleSondes, PlacerCarteLumiere, CheminCarteCle, CuireCarteLumiere, CuireSondesReflet, ModeSondes) ; le fichier de la
// lumiere entiere ; le chargement d'une scene. Voir NkLumiereAppliquee.h.
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/Realiste/NkLumiereAppliquee.h"
#include "NKRenderer/Tools/PathTracer/NkTraceurGPU.h"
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
			/// NK_LUMIERE_APPLIQUEE_MUTATION=<etape> : la contre-epreuve du banc (relue a chaque appel : le banc la croise)
			bool Mutation(const char *etape) {
				const char *m = env::GetEnvVar("NK_LUMIERE_APPLIQUEE_MUTATION");
				if (!m)
					return false;
				usize i = 0;
				while (m[i] && m[i] == etape[i])
					++i;
				return m[i] == 0 && etape[i] == 0;
			}
			usize Longueur(const char *s) {
				usize n = 0;
				while (s && s[n])
					++n;
				return n;
			}
			bool FinitPar(const char *s, usize n, const char *fin) {
				const usize f = Longueur(fin);
				if (n < f)
					return false;
				for (usize i = 0; i < f; ++i)
					if (s[n - f + i] != fin[i])
						return false;
				return true;
			}

			constexpr uint32 kLaMagie = 0x504C4B4Eu; // « NKLP »
			constexpr uint32 kLaVersion = 1u;
			struct LaEntete {
					uint32 magie = kLaMagie, version = kLaVersion;
					uint64 disposition = 0;
					float32 milieu[3] = {0.f, 0.f, 0.f};
					float32 origine[3] = {0.f, 0.f, 0.f};
					float32 pas = 1.f;
					float32 mode = 0.f;
					int32 nx = 0, ny = 0, nz = 0;
					int32 W = 0, H = 0, D = 0;
					int32 reflets = 0;
					int32 reserve = 0;
			};
			/// au millimetre : deux applications ne passent pas par les memes multiplications
			bool Proche(const float32 *a, const float32 *b, float32 tol) {
				return math::NkFabs(a[0] - b[0]) <= tol && math::NkFabs(a[1] - b[1]) <= tol && math::NkFabs(a[2] - b[2]) <= tol;
			}
		} // namespace

		// ── LE MODE ──────────────────────────────────────────────────────────────────────────────────────────────────
		float32 NkRrModeDesSondes(const NkRrChoixSondes &c) {
			if (Mutation("mode"))
				return 2.f;
			return (!c.visibilite ? 3.f : (!c.fondu ? 4.f : (!c.reflets ? 5.f : 2.f))) + (!c.fonduAo ? 0.25f : (!c.loi ? 0.f : 0.125f));
		}

		// ── LE PLACEMENT ─────────────────────────────────────────────────────────────────────────────────────────────
		bool NkRrPlacerGrilleSondes(const float32 *bmn, const float32 *bmx, float32 pas, int32 budget, NkSdGrille &g) {
			if (!(bmn[0] < bmx[0]))
				return false;
			const bool sansMarge = Mutation("marge");
			const float32 m = sansMarge ? 0.f : 1.f, bas = sansMarge ? 0.f : 0.25f, haut = sansMarge ? 0.f : 0.5f;
			const float32 mn[3] = {bmn[0] - m, bmn[1] - bas, bmn[2] - m};
			const float32 mx[3] = {bmx[0] + m, bmx[1] + haut, bmx[2] + m};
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

		bool NkRrPlacerCarteLumiere(NkRrSurface *s, usize n, const NkSdGrille &g, const NkClReglages &r, NkClAtlas &a,
									NkRrBilanPlacement &b) {
			b = NkRrBilanPlacement{};
			a = NkClAtlas{};
			const NkElapsedTime t0 = NkChrono::Now();
			const int32 petitCote = math::NkMin(g.nx, g.nz) * kSdTuile;
			// deux rectangles par ligne de tranche : une face plus longue est coupee
			const float32 cote = r.texel * (float32)(petitCote / 2 - 1);
			const bool sansCoupe = Mutation("coupe");
			const usize nYeux = r.yeux.Size() / 3u;
			NkVector<NkClMaillage> m;
			m.Resize(n);
			for (usize i = 0; i < n; ++i) {
				NkRrSurface &f = s[i];
				m[i].exclu = f.exclu || !f.sommets || !f.indices || f.indices->Empty();
				// (09/12/2026, hall-temps-reel-4) des triangles bien plus petits que leur texel (l'ecorce d'un arbre du jardin, vu a
				// douze metres) : une carte n'y porterait qu'un point par face, et des centaines de milliers de rectangles. Les sondes.
				if (!m[i].exclu) {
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
										   ? math::NkMin(math::NkMax(math::NkSqrt(d2) * r.parMetre, r.texel), math::NkMax(r.texelMax, r.texel))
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
					const float64 cote2 = aire / (float64)math::NkMax(ix.Size() / 3u, (usize)1u); // l'aire moyenne d'un triangle
					m[i].exclu = cote2 < 0.25 * (float64)tx * (float64)tx && ix.Size() > 30000u;
				}
				f.exclu = m[i].exclu;
				if (m[i].exclu) {
					++b.exclus;
					continue;
				}
				if (!sansCoupe)
					b.ajoutes += NkClDiviser(*f.sommets, *f.indices, cote);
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
		bool NkRrCheminCle(const char *nom, uint64 cle, const char *suffixe, char *sortie, usize taille) {
			if (taille == 0u)
				return false;
			sortie[0] = 0;
			if (!nom || !nom[0] || cle == 0u)
				return false;
			const usize n = Longueur(nom);
			const usize base = (n > 5u && FinitPar(nom, n, ".nkcl")) ? n - 5u : n;
			char queue[64] = {0};
			const int32 q = NkSnprintf(queue, sizeof(queue), ".%016llx.nkcl%s", (unsigned long long)cle, suffixe ? suffixe : "");
			if (q <= 0 || (usize)q >= sizeof(queue) || base + (usize)q >= taille)
				return false;
			for (usize i = 0; i < base; ++i)
				sortie[i] = nom[i];
			for (usize i = 0; i <= (usize)q; ++i)
				sortie[base + i] = queue[i];
			return true;
		}

		bool NkRrCuireCarteLumiere(const NkClAtlas &a, const NkClReglages &r, const NkSdReglages &rg, bool carteGraphique,
								   const char *nom, uint64 cle, bool refaire, NkSdVolume &v, threading::NkThreadPool *groupe,
								   NkRrBilanCuisson &b) {
			b = NkRrBilanCuisson{};
			if (!a.Pret())
				return false;
			// (09/12/2026, hall-temps-reel-13) d'abord le fichier qui porte la cle, puis l'ancien nom (relu seulement)
			const bool aCle = NkRrCheminCle(nom, cle, "", b.fichier, sizeof(b.fichier));
			if (!refaire && aCle && NkClRelire(b.fichier, cle, a, v)) {
				b.origine = NkRrOrigine::NK_RrOrigine_Relue;
				return true;
			}
			if (!refaire && cle != 0u && nom && NkClRelire(nom, cle, a, v)) {
				b.origine = NkRrOrigine::NK_RrOrigine_Relue_Ancien;
				(void)NkSnprintf(b.fichier, sizeof(b.fichier), "%s", nom);
				return true;
			}
			const bool ok = NkClCuire(a, r, rg, carteGraphique ? &NkTcSondesGPU : nullptr, v, &b.carte, groupe);
			b.origine = ok ? NkRrOrigine::NK_RrOrigine_Cuite : NkRrOrigine::NK_RrOrigine_Refusee;
			// (09/12/2026, hall-temps-reel-13) ecrite sous le nom qui porte la cle, jamais sous l'ancien nom (qu'une autre
			// liste, d'une autre cle, a pu ecrire)
			b.gardee = ok && aCle && NkClEcrire(b.fichier, cle, a, v);
			return ok;
		}

		bool NkRrCuireSondesReflet(const NkSrReglages &r, const NkSdReglages &rg, bool carteGraphique, const char *nom, uint64 cle,
								   bool refaire, NkSdVolume &v, threading::NkThreadPool *groupe, NkRrBilanCuisson &b) {
			b = NkRrBilanCuisson{};
			if (r.energie && cle != 0u) // (15/12/2026) une autre cuisson : une autre cle pour son fichier
				cle ^= 0x9E3779B97F4A7C15ull;
			(void)NkRrCheminCle(nom, cle, ".reflets", b.fichier, sizeof(b.fichier));
			if (!refaire && b.fichier[0] && NkSrRelire(b.fichier, cle, r, v)) {
				b.origine = NkRrOrigine::NK_RrOrigine_Relue;
				return true;
			}
			char ancien[544] = {0};
			if (cle != 0u && nom && nom[0])
				(void)NkSnprintf(ancien, sizeof(ancien), "%s.reflets", nom);
			if (!refaire && ancien[0] && NkSrRelire(ancien, cle, r, v)) {
				b.origine = NkRrOrigine::NK_RrOrigine_Relue_Ancien;
				(void)NkSnprintf(b.fichier, sizeof(b.fichier), "%s", ancien);
				return true;
			}
			const bool ok = NkSrCuire(r, rg, carteGraphique ? &NkTcSondesGPU : nullptr, v, &b.reflets, groupe);
			b.origine = ok ? NkRrOrigine::NK_RrOrigine_Cuite : NkRrOrigine::NK_RrOrigine_Refusee;
			b.gardee = ok && b.fichier[0] && NkSrEcrire(b.fichier, cle, r, v);
			return ok;
		}

		// ── L'APPLICATION AU RENDU ───────────────────────────────────────────────────────────────────────────────────
		bool NkRrAppliquerPrecalcul(NkRenderer *r, NkRrPrecalculApplique &p) {
			if (p.volume.texels.Empty())
				return false;
			if (p.mode < 1.5f)
				p.mode = NkRrModeDesSondes();
			p.appliquee = NkRrMonterSondes(r, p.volume.grille, p.volume, p.mode, p.gpu);
			return p.appliquee;
		}

		void NkRrRetirerPrecalcul(NkRenderer *r, NkRrPrecalculApplique *p) {
			if (r && r->GetRender3D() && r->GetRender3D()->SondesActives())
				r->GetRender3D()->SetSondes(NkTextureHandle{}, NkSamplerHandle{}, math::NkVec4f{0.f, 0.f, 0.f, 1.f},
											math::NkVec4f{0.f, 0.f, 0.f, 0.f});
			if (p)
				p->appliquee = false;
		}

		// ── LE FICHIER DE LA LUMIERE ENTIERE ─────────────────────────────────────────────────────────────────────────
		NkRrEmpreinte NkRrEmpreinteAtlas(const NkClAtlas &a) {
			NkRrEmpreinte e;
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
				mele(a.rects[i].tranche);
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
				e.milieu[q] = (float32)(m[q] / (float64)n);
			return e;
		}

		const char *NkRrNomLecture(NkRrLecture l) {
			switch (l) {
				case NkRrLecture::NK_RrLecture_Lue:
					return "lue";
				case NkRrLecture::NK_RrLecture_Absente:
					return "absente";
				case NkRrLecture::NK_RrLecture_Etrangere:
					return "pas un fichier de lumiere (ou une autre version)";
				case NkRrLecture::NK_RrLecture_Tronquee:
					return "tronquee";
				case NkRrLecture::NK_RrLecture_Autre_Scene:
					return "celle d'autres surfaces : a refaire";
				case NkRrLecture::NK_RrLecture_Sans_Reflets: // (24/12/2026, rendu-tr-socle-37)
					return "sans les sondes de reflet que le bloc demande : a recuire";
			}
			return "?";
		}

		// (24/12/2026, rendu-tr-socle-37) voir l'en-tete : un fichier sans aucune sonde de reflet, quand le bloc en demande, est refuse
		NkRrLecture NkRrLectureSelonReflets(NkRrLecture l, int32 demandees, int32 dansFichier) {
			if (l == NkRrLecture::NK_RrLecture_Lue && demandees > 0 && dansFichier <= 0 && !Mutation("reflets"))
				return NkRrLecture::NK_RrLecture_Sans_Reflets;
			return l;
		}

		void NkRrCheminLumiereEntiere(const char *cheminCarte, char *dst, usize cap) {
			if (!dst || cap == 0u)
				return;
			dst[0] = 0;
			usize n = Longueur(cheminCarte);
			if (n == 0u)
				return;
			if (FinitPar(cheminCarte, n, ".nkcl"))
				n -= 5u;
			else if (FinitPar(cheminCarte, n, ".nkscene"))
				n -= 8u;
			if (n + 6u > cap)
				return;
			for (usize i = 0; i < n; ++i)
				dst[i] = cheminCarte[i];
			const char ext[6] = {'.', 'n', 'k', 'l', 'p', 0};
			for (usize i = 0; i < 6u; ++i)
				dst[n + i] = ext[i];
		}

		bool NkRrEcrireLumiere(const char *chemin, const NkClAtlas &a, const NkSdVolume &v, float32 mode) {
			const usize octets = (usize)v.W * (usize)v.H * (usize)v.D * 4u * sizeof(uint16);
			if (!chemin || !chemin[0] || octets == 0u || v.texels.Size() * sizeof(uint16) != octets)
				return false;
			const NkRrEmpreinte emp = NkRrEmpreinteAtlas(a);
			LaEntete e;
			e.disposition = emp.disposition;
			for (int32 q = 0; q < 3; ++q) {
				e.milieu[q] = emp.milieu[q];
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
			f.Resize(sizeof(LaEntete) + octets);
			memory::NkCopy(f.Data(), &e, sizeof(LaEntete));
			memory::NkCopy(f.Data() + sizeof(LaEntete), v.texels.Data(), octets);
			return NkFile::WriteAllBytes(chemin, f);
		}

		NkRrLecture NkRrRelireLumiere(const char *chemin, const NkClAtlas &a, const NkSdGrille &g, NkRrPrecalculApplique &p) {
			if (!chemin || !chemin[0] || !NkFile::Exists(chemin))
				return NkRrLecture::NK_RrLecture_Absente;
			const NkVector<nk_uint8> f = NkFile::ReadAllBytes(chemin);
			LaEntete e;
			if (f.Size() < sizeof(LaEntete))
				return NkRrLecture::NK_RrLecture_Etrangere;
			memory::NkCopy(&e, f.Data(), sizeof(LaEntete));
			if (e.magie != kLaMagie || e.version != kLaVersion)
				return NkRrLecture::NK_RrLecture_Etrangere;
			if (e.W <= 0 || e.H <= 0 || e.D <= 0 || e.W > 2048 || e.H > 2048 || e.D > 2048)
				return NkRrLecture::NK_RrLecture_Tronquee;
			const usize octets = (usize)e.W * (usize)e.H * (usize)e.D * 4u * sizeof(uint16);
			if (f.Size() != sizeof(LaEntete) + octets)
				return NkRrLecture::NK_RrLecture_Tronquee;
			const NkRrEmpreinte emp = NkRrEmpreinteAtlas(a);
			const int32 tranches = a.Pret() ? a.tranches : 0;
			const bool memes = e.disposition == emp.disposition && Proche(e.milieu, emp.milieu, 1e-3f) && e.nx == g.nx && e.ny == g.ny &&
							   e.nz == g.nz && Proche(e.origine, g.origine, 1e-3f) && math::NkFabs(e.pas - g.pas) <= 1e-4f &&
							   e.D == 2 * g.ny + tranches + 2 * e.reflets;
			if (!memes && !Mutation("empreinte"))
				return NkRrLecture::NK_RrLecture_Autre_Scene;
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
			v.texels.Resize(octets / sizeof(uint16));
			memory::NkCopy(v.texels.Data(), f.Data() + sizeof(LaEntete), octets);
			p.mode = e.mode;
			return NkRrLecture::NK_RrLecture_Lue;
		}

		// ── LE CHARGEMENT D'UNE SCENE ────────────────────────────────────────────────────────────────────────────────
		bool NkRrChargerLumierePrecalculee(const char *cheminScene, NkRrSurface *s, usize n, const float32 *bmn, const float32 *bmx,
										   NkRrPrecalculApplique &p, NkRrBilanChargement &b) {
			b = NkRrBilanChargement{};
			NkRrLumierePrecalculee bloc;
			(void)NkRrLireLumierePrecalculeeFichier(cheminScene, bloc);
			b.bloc = bloc.present;
			b.actif = bloc.present && bloc.actif;
			if (!b.actif)
				return false; // le temps reel pur : rien n'est place, rien ne change
			NkRrReglagesPrecalcul reg;
			NkRrReglagesDeLaQualite(bloc, reg);
			NkClReglages carte;
			NkSrReglages reflets;
			NkRrPoserPrecalcul(reg, carte, reflets);
			NkSdGrille g;
			if (!NkRrPlacerGrilleSondes(bmn, bmx, reg.pasSondes, kNkLaBudgetSondes, g))
				return false;
			NkClAtlas atlas;
			b.place = NkRrPlacerCarteLumiere(s, n, g, carte, atlas, b.placement);
			char nomCarte[512] = {0};
			NkRrCheminCartePrecalculee(bloc, cheminScene, nomCarte, sizeof(nomCarte));
			NkRrCheminLumiereEntiere(nomCarte, b.fichier, sizeof(b.fichier));
			b.lecture = NkRrRelireLumiere(b.fichier, atlas, g, p);
			// (24/12/2026, rendu-tr-socle-37) les sondes de reflet que la qualite du bloc demande (NkRrLectureSelonReflets)
			b.lecture = NkRrLectureSelonReflets(b.lecture, reg.reflets, p.volume.reflets);
			if (b.lecture == NkRrLecture::NK_RrLecture_Lue)
				return true;
			// les surfaces gardent des uv2 qui ne menent nulle part : sans sondes liees, le nuanceur ne les lit pas ; mais une
			// lumiere d'ailleurs, liee plus tard, les lirait de travers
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
				const NkVec3f c[4] = {a, {a.x + u.x, a.y + u.y, a.z + u.z}, {a.x + u.x + v.x, a.y + u.y + v.y, a.z + u.z + v.z},
									  {a.x + v.x, a.y + v.y, a.z + v.z}};
				const int32 ordre[6] = {0, 1, 2, 0, 2, 3};
				for (int32 k = 0; k < 6; ++k) {
					NkVertex3D p = NkVertex3D{};
					p.pos = c[ordre[k]];
					p.normal = nn;
					ix.PushBack((uint32)s.Size());
					s.PushBack(p);
				}
			}
			struct PieceBanc {
					NkVector<NkVertex3D> s[4];
					NkVector<uint32> i[4];
					NkRrSurface f[4];
					float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {6.f, 3.f, 5.f};
					/// `ecart` : le bruit d'arrondi d'une autre application ; `grand` : une autre scene (un mur plus long)
					void Poser(float32 ecart, float32 grand) {
						mx[0] = 6.f + grand;
						const float32 e = ecart;
						Quad(s[0], i[0], {e, 0.f, 0.f}, {6.f + grand, 0.f, 0.f}, {0.f, 0.f, 5.f}, {0.f, 1.f, 0.f}); // sol
						Quad(s[1], i[1], {0.f, e, 0.f}, {6.f + grand, 0.f, 0.f}, {0.f, 3.f, 0.f}, {0.f, 0.f, 1.f}); // mur
						Quad(s[2], i[2], {1.f, 1.f, e}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f});			// verre (exclu)
						for (int32 k = 0; k < 6000; ++k) // une ecorce : des triangles d'un millimetre
							Quad(s[3], i[3], {2.f + 0.001f * (float32)(k % 100), 0.001f * (float32)(k / 100), 2.f}, {0.001f, 0.f, 0.f},
								 {0.f, 0.001f, 0.f}, {0.f, 0.f, 1.f});
						for (int32 k = 0; k < 4; ++k) {
							f[k].sommets = &s[k];
							f[k].indices = &i[k];
							for (int32 q = 0; q < 3; ++q) {
								f[k].mn[q] = mn[q];
								f[k].mx[q] = mx[q];
							}
						}
						f[2].exclu = true;
					}
					int32 AvecUv2(int32 k) const {
						int32 n = 0;
						for (usize q = 0; q < s[k].Size(); ++q)
							n += s[k][q].uv2.y > 0.f ? 1 : 0;
						return n;
					}
			};
		} // namespace

		int32 NkRrBancLumiereAppliquee() {
			int32 echecs = 0;
			auto verdict = [&](bool ok, const char *quoi) {
				NkPrintfOutput("[lumiere-appliquee-banc] %-86s : %s\n", quoi, ok ? "VERT" : "ROUGE");
				if (!ok)
					++echecs;
			};
			const char *mute = env::GetEnvVar("NK_LUMIERE_APPLIQUEE_MUTATION");
			NkPrintfOutput("[lumiere-appliquee-banc] mutation : %s\n", mute ? mute : "aucune");

			// 1. le mode : les valeurs que pbr.frag et NkSondes.glsli lisent (celles de NKCraft avant le deplacement)
			{
				NkRrChoixSondes c;
				bool ok = NkRrModeDesSondes(c) == 2.125f;
				c.visibilite = false;
				ok = ok && NkRrModeDesSondes(c) == 3.125f;
				c = NkRrChoixSondes{};
				c.fondu = false;
				ok = ok && NkRrModeDesSondes(c) == 4.125f;
				c = NkRrChoixSondes{};
				c.reflets = false;
				ok = ok && NkRrModeDesSondes(c) == 5.125f;
				c = NkRrChoixSondes{};
				c.loi = false;
				ok = ok && NkRrModeDesSondes(c) == 2.f;
				c.fonduAo = false;
				ok = ok && NkRrModeDesSondes(c) == 2.25f;
				verdict(ok, "le mode des sondes : 2,125 par defaut, 3 / 4 / 5 et les fractions des contre-epreuves");
			}
			// 2. la grille : la marge de 1 m autour, 0,25 m sous le sol, 0,5 m au-dessus
			PieceBanc a;
			a.Poser(0.f, 0.f);
			NkSdGrille g, attendue;
			{
				const float32 mn[3] = {-1.f, -0.25f, -1.f}, mx[3] = {7.f, 3.5f, 6.f};
				const bool ok = NkRrPlacerGrilleSondes(a.mn, a.mx, 0.5f, kNkLaBudgetSondes, g) &&
								NkSdPlacer(mn, mx, 0.5f, kNkLaBudgetSondes, attendue) && g.nx == attendue.nx && g.ny == attendue.ny &&
								g.nz == attendue.nz && Proche(g.origine, attendue.origine, 0.f) && g.pas == attendue.pas;
				const float32 vide[3] = {1.f, 0.f, 0.f}, aussi[3] = {1.f, 0.f, 0.f};
				NkSdGrille rien;
				verdict(ok && !NkRrPlacerGrilleSondes(vide, aussi, 0.5f, 100, rien), "la grille des sondes : la boite et sa marge ; une boite vide est refusee");
			}
			// 3. le placement
			NkClReglages rc;
			rc.texel = 0.03f;
			NkClAtlas at;
			NkRrBilanPlacement bp;
			const bool place = NkRrPlacerCarteLumiere(a.f, 4u, g, rc, at, bp);
			verdict(place && at.Pret() && at.base == 2 * g.ny && a.AvecUv2(0) == (int32)a.s[0].Size() && a.AvecUv2(1) == (int32)a.s[1].Size(),
					"le sol et le mur portent la carte (uv2 de chaque sommet), rangee apres les sondes");
			verdict(bp.ajoutes > 0u, "une face plus longue qu'une demi-tranche est coupee");
			verdict(bp.exclus == 2 && a.AvecUv2(2) == 0 && a.AvecUv2(3) == 0 && a.f[3].exclu,
					"le verre (exclu par l'application) et l'ecorce (triangles d'un millimetre) gardent les sondes");
			// 4. le chemin a cle
			{
				char c[64] = {0};
				bool ok = NkRrCheminCle("x/p.nkcl", 0x1Aull, ".reflets", c, sizeof(c));
				ok = ok && FinitPar(c, Longueur(c), "x/p.000000000000001a.nkcl.reflets") && Longueur(c) == 33u;
				verdict(ok && !NkRrCheminCle("x/p.nkcl", 0u, "", c, sizeof(c)) && !NkRrCheminCle("x/p.nkcl", 1u, "", c, 12u),
						"le fichier sous sa cle ; sans cle ou sans place : refuse");
				NkRrCheminLumiereEntiere("x/p.nkcl", c, sizeof(c));
				verdict(FinitPar(c, Longueur(c), "x/p.nklp") && Longueur(c) == 8u, "la lumiere entiere a cote de la carte (.nklp)");
			}
			// 5. l'aller-retour du fichier, sur un volume de motif connu
			const char *tmp = env::GetEnvVar("TEMP");
			char base[300] = {0}, nklp[320] = {0}, scene[320] = {0};
			(void)NkSnprintf(base, sizeof(base), "%s/nk_banc_lumiere_appliquee", tmp ? tmp : ".");
			(void)NkSnprintf(nklp, sizeof(nklp), "%s.nklp", base);
			(void)NkSnprintf(scene, sizeof(scene), "%s.nkscene", base);
			NkSdVolume v;
			v.grille = g;
			v.W = g.nx * kSdTuile;
			v.H = g.nz * kSdTuile;
			v.reflets = 3;
			v.D = 2 * g.ny + at.tranches + 2 * v.reflets;
			v.texels.Resize((usize)v.W * (usize)v.H * (usize)v.D * 4u);
			for (usize k = 0; k < v.texels.Size(); ++k)
				v.texels[k] = (uint16)((k * 2654435761u) >> 7);
			NkRrPrecalculApplique p;
			{
				const bool ecrit = NkRrEcrireLumiere(nklp, at, v, 2.125f);
				const NkRrLecture l = NkRrRelireLumiere(nklp, at, g, p);
				usize faux = p.volume.texels.Size() == v.texels.Size() ? 0u : 1u;
				for (usize k = 0; faux == 0u && k < v.texels.Size(); ++k)
					faux += p.volume.texels[k] != v.texels[k] ? 1u : 0u;
				verdict(ecrit && l == NkRrLecture::NK_RrLecture_Lue && faux == 0u && p.mode == 2.125f && p.volume.reflets == 3 && p.volume.D == v.D &&
							Proche(p.volume.grille.origine, g.origine, 0.f),
						"la lumiere entiere relue : volume a l'octet, grille, reflets et mode");
			}
			{
				// la MEME scene chargee par une autre application : 0,01 mm d'arrondi
				PieceBanc autre;
				autre.Poser(1e-5f, 0.f);
				NkClAtlas at2;
				NkRrBilanPlacement bp2;
				(void)NkRrPlacerCarteLumiere(autre.f, 4u, g, rc, at2, bp2);
				int32 uv = autre.s[0].Size() == a.s[0].Size() ? 0 : 1;
				for (usize k = 0; uv == 0 && k < a.s[0].Size(); ++k)
					uv += (autre.s[0][k].uv2.x != a.s[0][k].uv2.x || autre.s[0][k].uv2.y != a.s[0][k].uv2.y) ? 1 : 0;
				verdict(uv == 0 && NkRrRelireLumiere(nklp, at2, g, p) == NkRrLecture::NK_RrLecture_Lue,
						"la meme scene dans une autre application (arrondis) : memes uv2, fichier accepte");
				// une AUTRE scene : le mur plus long d'un demi-metre
				PieceBanc loin;
				loin.Poser(0.f, 0.5f);
				NkSdGrille g3;
				NkClAtlas at3;
				(void)NkRrPlacerGrilleSondes(loin.mn, loin.mx, 0.5f, kNkLaBudgetSondes, g3);
				(void)NkRrPlacerCarteLumiere(loin.f, 4u, g3, rc, at3, bp2);
				NkRrPrecalculApplique q;
				verdict(NkRrRelireLumiere(nklp, at3, g3, q) == NkRrLecture::NK_RrLecture_Autre_Scene && q.volume.texels.Empty(),
						"le fichier d'une autre scene est refuse, rien n'est pose");
			}
			{
				NkRrPrecalculApplique q;
				char court[340] = {0}, faux[340] = {0};
				(void)NkSnprintf(court, sizeof(court), "%s_court.nklp", base);
				(void)NkSnprintf(faux, sizeof(faux), "%s_faux.nklp", base);
				NkVector<nk_uint8> f = NkFile::ReadAllBytes(nklp);
				f.Resize(f.Size() - 8u);
				(void)NkFile::WriteAllBytes(court, f);
				f[0] = 0;
				(void)NkFile::WriteAllBytes(faux, f);
				verdict(NkRrRelireLumiere(court, at, g, q) == NkRrLecture::NK_RrLecture_Tronquee && NkRrRelireLumiere(faux, at, g, q) == NkRrLecture::NK_RrLecture_Etrangere &&
							NkRrRelireLumiere("x/pas_de_fichier.nklp", at, g, q) == NkRrLecture::NK_RrLecture_Absente,
						"un fichier tronque, etranger ou absent : chacun son nom");
				(void)NkFile::Delete(court);
				(void)NkFile::Delete(faux);
			}
			// 6. le chargement d'une scene, comme un jeu : le bloc, le placement, le fichier
			{
				NkRrLumierePrecalculee bloc;
				bloc.actif = true;
				bloc.texel = 0.03f;
				char texte[1024] = {0};
				(void)NkRrEcrireLumierePrecalculee(bloc, false, texte, sizeof(texte));
				(void)NkFile::WriteAllText(scene, texte);
				PieceBanc jeu;
				jeu.Poser(0.f, 0.f);
				NkRrPrecalculApplique q;
				NkRrBilanChargement bc;
				const bool ok = NkRrChargerLumierePrecalculee(scene, jeu.f, 4u, jeu.mn, jeu.mx, q, bc);
				verdict(ok && bc.actif && bc.place && q.mode == 2.125f && jeu.AvecUv2(0) == (int32)jeu.s[0].Size() &&
							q.volume.texels.Size() == v.texels.Size(),
						"une scene au bloc actif : placee et relue sans traceur");
				// (24/12/2026, rendu-tr-socle-37) LE FICHIER SANS SONDES DE REFLET alors que la qualite du bloc en demande
				// (normale) : refuse (SansReflets), le temps reel pur, les uv2 remis a zero ; « reflets 0 » au bloc : accepte.
				{
					NkSdVolume v0 = v;
					v0.reflets = 0;
					v0.D = 2 * g.ny + at.tranches;
					v0.texels.Resize((usize)v0.W * (usize)v0.H * (usize)v0.D * 4u);
					const bool ecrit0 = NkRrEcrireLumiere(nklp, at, v0, 2.125f);
					PieceBanc sans;
					sans.Poser(0.f, 0.f);
					NkRrPrecalculApplique q0;
					NkRrBilanChargement b0;
					const bool pris = NkRrChargerLumierePrecalculee(scene, sans.f, 4u, sans.mn, sans.mx, q0, b0);
					NkRrLumierePrecalculee bloc0 = bloc;
					bloc0.reflets = 0;
					char texte0[1024] = {0};
					(void)NkRrEcrireLumierePrecalculee(bloc0, false, texte0, sizeof(texte0));
					(void)NkFile::WriteAllText(scene, texte0);
					PieceBanc sans2;
					sans2.Poser(0.f, 0.f);
					NkRrPrecalculApplique q1;
					NkRrBilanChargement b1;
					const bool pris0 = NkRrChargerLumierePrecalculee(scene, sans2.f, 4u, sans2.mn, sans2.mx, q1, b1);
					verdict(ecrit0 && !pris && b0.lecture == NkRrLecture::NK_RrLecture_Sans_Reflets && sans.AvecUv2(0) == 0 && pris0 &&
								b1.lecture == NkRrLecture::NK_RrLecture_Lue && q1.volume.reflets == 0,
							"un fichier SANS sondes de reflet que la qualite demande : refuse ; « reflets 0 » au bloc : accepte");
					(void)NkFile::WriteAllText(scene, texte); // le bloc d'avant, et le fichier d'avant, pour la suite
					(void)NkRrEcrireLumiere(nklp, at, v, 2.125f);
				}
				bloc.actif = false;
				(void)NkRrEcrireLumierePrecalculee(bloc, false, texte, sizeof(texte));
				(void)NkFile::WriteAllText(scene, texte);
				PieceBanc pur;
				pur.Poser(0.f, 0.f);
				NkRrPrecalculApplique r;
				verdict(!NkRrChargerLumierePrecalculee(scene, pur.f, 4u, pur.mn, pur.mx, r, bc) && !bc.actif && pur.s[0].Size() == 6u &&
							pur.AvecUv2(0) == 0 && r.volume.texels.Empty(),
						"une scene au bloc eteint : le temps reel pur, pas un sommet touche");
			}
			(void)NkFile::Delete(nklp);
			(void)NkFile::Delete(scene);
			NkPrintfOutput("[lumiere-appliquee-banc] %d echec(s) : %s\n", (int)echecs, echecs == 0 ? "VERT" : "ROUGE");
			return echecs;
		}

	} // namespace renderer
} // namespace nkentseu
