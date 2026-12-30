// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsApercu.cpp
 * @brief L'apercu des meches sur le processeur : voir NkCsApercu.h. Trois etapes par vue :
 *        1. le corps en tampon de profondeur (projection orthographique cadree sur la tete) ;
 *        2. les meches triees de l'arriere vers l'avant, chaque echantillon depose sur quatre pixels (poids
 * bilineaires) ;
 *        3. le passage en sRGB et l'ecriture PPM.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsApercu.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsMeches.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoText.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// (26/12, essais du lot 4) vrai si `mot` est l'un des mots de `liste`, separes par « + » (nullptr : faux).
			[[maybe_unused]] bool EssaiMot(const char *liste, const char *mot) { // (26/12 vers 20h) plus appelee
				if (!liste || !mot)
					return false;
				const char *p = liste;
				while (*p) {
					const char *q = mot, *r = p;
					while (*q && *r == *q) {
						++q;
						++r;
					}
					if (!*q && (*r == 0 || *r == '+'))
						return true;
					while (*p && *p != '+')
						++p;
					if (*p == '+')
						++p;
				}
				return false;
			}

			uint32 LireEntier(const char *s, uint32 defaut) {
				if (!s || !*s)
					return defaut;
				uint32 v = 0u;
				for (; *s >= '0' && *s <= '9'; ++s)
					v = v * 10u + (uint32)(*s - '0');
				return v > 0u ? v : defaut;
			}

			float32 Borner(float32 v, float32 a, float32 b) {
				return v < a ? a : (v > b ? b : v);
			}

			// ── les meches lues (format .nkmeches v1, voir NkCsMeches.h) ───────────────────────────────────────
			// (25/12) Le lecteur a ete deplace dans NkCsMeches.cpp (NkCsLireMeches, NkCsMechesLues) : les cartes (lot
			// 2) lisent le meme fichier, et deux lecteurs ne doivent pas diverger. Les noms locaux restent pour ne rien
			// changer ici.
			using Meches = NkCsMechesLues;

			bool LireMeches(const char *chemin, Meches &m) {
				return NkCsLireMeches(chemin, m);
			}

			// ── la camera orthographique d'une vue ─────────────────────────────────────────────────────────────
			struct Vue {
					NkCsV3 droite, haut, versCamera; ///< le repere de l'ecran (versCamera : de la scene vers l'oeil)
					NkCsV3 centre;					 ///< le point de la scene au centre de l'image
					float32 demiHauteur = 0.f;		 ///< metres, la moitie de la hauteur cadree
					/// (26/12, garde H19 du scintillement) decalage de toute la scene a l'ecran, en pixels, vers la
					/// droite et vers le bas (NK_CS_APERCU_DECALAGE ; 0 : l'apercu d'avant, au bit)
					float32 decalage = 0.f;
			};

			/// Le personnage regarde +Z, Y en haut : sa gauche est +X.
			Vue FaireVue(int32 quelle, const NkCsMaillage &corps) {
				Vue v;
				v.haut = NkCsV3(0.f, 1.f, 0.f);
				if (quelle == 0) { // face
					v.versCamera = NkCsV3(0.f, 0.f, 1.f);
					v.droite = NkCsV3(1.f, 0.f, 0.f);
				} else if (quelle == 1) { // profil : la camera a la gauche du personnage
					v.versCamera = NkCsV3(1.f, 0.f, 0.f);
					v.droite = NkCsV3(0.f, 0.f, -1.f);
				} else { // dos
					v.versCamera = NkCsV3(0.f, 0.f, -1.f);
					v.droite = NkCsV3(-1.f, 0.f, 0.f);
				}
				// le cadre : les 34 cm du haut du corps (la tete et le cou), plus 4 cm au-dessus pour les cheveux
				// (26/12 22h30, critere H21 b ecrit avant le code) les 4 cm coupent le haut d'un afro (meches de la
				// crepue a 10,6 cm au-dessus du crane) : NK_CS_APERCU_HAUT donne la marge au-dessus du crane, en metres
				// (absent : 4 cm, l'apercu d'avant au bit). La contre-epreuve « cadre_ignore » l'ignore. Ligne d'avant
				// :
				//   const float32 haut = corps.bmax.y + 0.04f;
				float32 marge = 0.04f;
				{
					const char *mh = env::GetEnvVar("NK_CS_APERCU_HAUT");
					const char *mu = env::GetEnvVar("NK_CS_MODELE_MUTATION");
					float64 x = 0.0;
					if (mh && *mh && !(mu && Egal(mu, "cadre_ignore")) && geometry::text::Real(mh, x) && x > 0.0 &&
						x < 1.0)
						marge = (float32)x;
				}
				const float32 haut = corps.bmax.y + marge;
				const float32 bas = corps.bmax.y - 0.34f;
				v.demiHauteur = 0.5f * (haut - bas);
				v.centre = NkCsV3(0.5f * (corps.bmin.x + corps.bmax.x), 0.5f * (haut + bas), 0.f);
				// le centre en profondeur : la tete (moyenne des sommets du cadre)
				float32 sx = 0.f, sz = 0.f;
				uint32 nb = 0u;
				for (usize i = 0u; i < corps.p.Size(); ++i)
					if (corps.p[i].y > corps.bmax.y - 0.25f) {
						sx += corps.p[i].x;
						sz += corps.p[i].z;
						++nb;
					}
				if (nb > 0u) {
					v.centre.x = sx / (float32)nb;
					v.centre.z = sz / (float32)nb;
				}
				return v;
			}

			// ── une image lineaire et son tampon de profondeur ─────────────────────────────────────────────────
			struct Image {
					uint32 l = 0u, h = 0u;
					NkVector<float32> rgb;	///< lineaire
					NkVector<float32> prof; ///< profondeur vers la camera (plus grand = plus pres) ; -1e30 : vide

					void Preparer(uint32 L, uint32 H) {
						l = L;
						h = H;
						rgb.Resize((usize)L * H * 3u);
						prof.Resize((usize)L * H);
						for (uint32 y = 0u; y < H; ++y)
							for (uint32 x = 0u; x < L; ++x) {
								// un fond gris doux, un peu plus clair en haut
								const float32 g = 0.16f + 0.06f * (1.f - (float32)y / (float32)H);
								const usize i = (usize)y * L + x;
								rgb[3u * i] = g;
								rgb[3u * i + 1u] = g;
								rgb[3u * i + 2u] = g * 1.05f;
								prof[i] = -1e30f;
							}
					}
			};

			struct Projete {
					float32 x, y, z; ///< pixels, et profondeur vers la camera (metres)
			};

			Projete Projeter(const Vue &v, const NkCsV3 &p, float32 echelle, uint32 l, uint32 h) {
				const NkCsV3 d = p - v.centre;
				Projete r;
				r.x = 0.5f * (float32)l + NkCsDot(d, v.droite) * echelle;
				r.y = 0.5f * (float32)h - NkCsDot(d, v.haut) * echelle;
				if (v.decalage != 0.f) { // (26/12, H19) sans decalage, les memes operations qu'avant
					r.x += v.decalage;
					r.y += v.decalage;
				}
				r.z = NkCsDot(d, v.versCamera);
				return r;
			}

			/// 1. le corps : triangles en tampon de profondeur, argile eclairee par une lumiere liee a la camera.
			void PeindreCorps(Image &im, const Vue &v, const NkCsMaillage &c, float32 echelle) {
				NkVector<Projete> pr;
				pr.Resize(c.p.Size());
				for (usize i = 0u; i < c.p.Size(); ++i)
					pr[i] = Projeter(v, c.p[i], echelle, im.l, im.h);
				const NkCsV3 lumiere = NkCsNorme(v.versCamera * 0.8f + v.haut * 0.45f + v.droite * (-0.35f));
				const float32 argile[3] = {0.55f, 0.50f, 0.46f};
				for (usize t = 0u; t + 2u < c.tri.Size(); t += 3u) {
					const uint32 ia = c.tri[t], ib = c.tri[t + 1u], ic = c.tri[t + 2u];
					const Projete &a = pr[ia], &b = pr[ib], &d = pr[ic];
					const float32 aire = (b.x - a.x) * (d.y - a.y) - (b.y - a.y) * (d.x - a.x);
					if (aire > -1e-9f && aire < 1e-9f)
						continue;
					int32 x0 = (int32)math::NkFloor(a.x < b.x ? (a.x < d.x ? a.x : d.x) : (b.x < d.x ? b.x : d.x));
					int32 x1 = (int32)math::NkCeil(a.x > b.x ? (a.x > d.x ? a.x : d.x) : (b.x > d.x ? b.x : d.x));
					int32 y0 = (int32)math::NkFloor(a.y < b.y ? (a.y < d.y ? a.y : d.y) : (b.y < d.y ? b.y : d.y));
					int32 y1 = (int32)math::NkCeil(a.y > b.y ? (a.y > d.y ? a.y : d.y) : (b.y > d.y ? b.y : d.y));
					x0 = x0 < 0 ? 0 : x0;
					y0 = y0 < 0 ? 0 : y0;
					x1 = x1 > (int32)im.l - 1 ? (int32)im.l - 1 : x1;
					y1 = y1 > (int32)im.h - 1 ? (int32)im.h - 1 : y1;
					const float32 inv = 1.f / aire;
					for (int32 y = y0; y <= y1; ++y)
						for (int32 x = x0; x <= x1; ++x) {
							const float32 px = (float32)x + 0.5f, py = (float32)y + 0.5f;
							const float32 w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) * inv;
							const float32 w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) * inv;
							const float32 w2 = 1.f - w0 - w1;
							if (w0 < 0.f || w1 < 0.f || w2 < 0.f)
								continue;
							const float32 z = w0 * a.z + w1 * b.z + w2 * d.z;
							const usize i = (usize)y * im.l + (usize)x;
							if (z <= im.prof[i])
								continue;
							im.prof[i] = z;
							NkCsV3 n = c.n[ia] * w0 + c.n[ib] * w1 + c.n[ic] * w2;
							n = NkCsNorme(n, v.versCamera);
							if (NkCsDot(n, v.versCamera) <
								0.f) // une face vue de dos (pli, interieur) : sa normale retournee
								n = n * -1.f;
							const float32 lam = Borner(NkCsDot(n, lumiere), 0.f, 1.f);
							const float32 e = 0.18f + 0.82f * lam;
							for (uint32 k = 0u; k < 3u; ++k)
								im.rgb[3u * i + k] = argile[k] * e;
						}
				}
			}

			/// Depose `a` (couverture) de la couleur `col` autour de (x, y), reparti sur quatre pixels ; teste la
			/// profondeur.
			void Deposer(Image &im, float32 x, float32 y, float32 z, float32 a, const float32 col[3]) {
				const float32 fx = x - 0.5f, fy = y - 0.5f;
				const int32 x0 = (int32)math::NkFloor(fx), y0 = (int32)math::NkFloor(fy);
				const float32 tx = fx - (float32)x0, ty = fy - (float32)y0;
				const float32 w[4] = {(1.f - tx) * (1.f - ty), tx * (1.f - ty), (1.f - tx) * ty, tx * ty};
				const int32 dx[4] = {0, 1, 0, 1}, dy[4] = {0, 0, 1, 1};
				for (uint32 k = 0u; k < 4u; ++k) {
					const int32 px = x0 + dx[k], py = y0 + dy[k];
					if (px < 0 || py < 0 || px >= (int32)im.l || py >= (int32)im.h)
						continue;
					const usize i = (usize)py * im.l + (usize)px;
					if (z < im.prof[i] - 0.0005f) // derriere la peau (marge d'un demi-millimetre)
						continue;
					const float32 b = Borner(a * w[k], 0.f, 1.f);
					for (uint32 c = 0u; c < 3u; ++c)
						im.rgb[3u * i + c] = im.rgb[3u * i + c] * (1.f - b) + col[c] * b;
				}
			}

			/// 2. les meches : de l'arriere vers l'avant (tri par seaux de profondeur moyenne), Kajiya et Kay.
			void PeindreMeches(Image &im, const Vue &v, const Meches &m, float32 echelle) {
				if (m.n == 0u)
					return;
				const float32 metresParPixel = 1.f / echelle;
				// la profondeur moyenne de chaque meche, puis un tri par seaux (4096 seaux, stable)
				NkVector<float32> prof;
				prof.Resize(m.n);
				float32 pmin = 1e30f, pmax = -1e30f;
				for (uint32 i = 0u; i < m.n; ++i) {
					float32 s = 0.f;
					for (uint32 j = 0u; j < m.nb[i]; ++j) {
						const float32 *q = &m.pts[3u * (m.debut[i] + j)];
						s += NkCsDot(NkCsV3(q[0], q[1], q[2]) - v.centre, v.versCamera);
					}
					prof[i] = m.nb[i] > 0u ? s / (float32)m.nb[i] : 0.f;
					pmin = prof[i] < pmin ? prof[i] : pmin;
					pmax = prof[i] > pmax ? prof[i] : pmax;
				}
				const uint32 kSeaux = 4096u;
				NkVector<uint32> compte;
				compte.Resize(kSeaux + 1u);
				for (uint32 k = 0u; k <= kSeaux; ++k)
					compte[k] = 0u;
				const float32 etendue = pmax - pmin > 1e-9f ? pmax - pmin : 1.f;
				NkVector<uint32> seau;
				seau.Resize(m.n);
				for (uint32 i = 0u; i < m.n; ++i) {
					uint32 s = (uint32)((prof[i] - pmin) / etendue * (float32)(kSeaux - 1u));
					s = s >= kSeaux ? kSeaux - 1u : s;
					seau[i] = s;
					++compte[s + 1u];
				}
				for (uint32 k = 0u; k < kSeaux; ++k)
					compte[k + 1u] += compte[k];
				NkVector<uint32> ordre;
				ordre.Resize(m.n);
				for (uint32 i = 0u; i < m.n; ++i)
					ordre[compte[seau[i]]++] = i;

				const NkCsV3 lumiere = NkCsNorme(v.versCamera * 0.8f + v.haut * 0.45f + v.droite * (-0.35f));
				const NkCsV3 demi = NkCsNorme(lumiere + v.versCamera);
				for (uint32 r = 0u; r < m.n; ++r) {
					const uint32 i = ordre[r];
					const uint32 nbp = m.nb[i];
					if (nbp < 2u)
						continue;
					const float32 epaisseur = m.attr[4u * i];
					const float32 base[3] = {m.attr[4u * i + 1u], m.attr[4u * i + 2u], m.attr[4u * i + 3u]};
					for (uint32 j = 0u; j + 1u < nbp; ++j) {
						const float32 *qa = &m.pts[3u * (m.debut[i] + j)];
						const float32 *qb = &m.pts[3u * (m.debut[i] + j + 1u)];
						const NkCsV3 A(qa[0], qa[1], qa[2]), B(qb[0], qb[1], qb[2]);
						const NkCsV3 T = NkCsNorme(B - A);
						// Kajiya et Kay : le diffus suit le sinus tangente-lumiere, le reflet le sinus
						// tangente-demi-vecteur
						const float32 tl = NkCsDot(T, lumiere), th = NkCsDot(T, demi);
						const float32 diffus = math::NkSqrt(Borner(1.f - tl * tl, 0.f, 1.f));
						const float32 reflet = math::NkPow(math::NkSqrt(Borner(1.f - th * th, 0.f, 1.f)), 60.f);
						// la position le long de la meche : la racine plus sombre (ombre des voisines), la pointe
						// effilee
						const float32 t = (float32)j / (float32)(nbp - 1u);
						const float32 racine = 0.45f + 0.55f * Borner(t / 0.15f, 0.f, 1.f);
						const float32 largeur = epaisseur * (1.f - 0.6f * t);
						float32 col[3];
						for (uint32 k = 0u; k < 3u; ++k)
							col[k] = (base[k] * (0.22f + 0.78f * diffus) + 0.10f * reflet) * racine;
						const Projete pa = Projeter(v, A, echelle, im.l, im.h);
						const Projete pb = Projeter(v, B, echelle, im.l, im.h);
						const float32 lx = pb.x - pa.x, ly = pb.y - pa.y;
						const float32 lpx = math::NkSqrt(lx * lx + ly * ly);
						const uint32 nEch = (uint32)(lpx * 2.f) + 1u; // un echantillon par demi-pixel
						// la couverture d'un echantillon : la largeur de la meche en pixels, divisee par les deux
						// echantillons qui tombent dans chaque pixel traverse
						const float32 a = Borner(largeur / metresParPixel, 0.f, 1.f) * 0.5f;
						for (uint32 e = 0u; e < nEch; ++e) {
							const float32 u = ((float32)e + 0.5f) / (float32)nEch;
							Deposer(im, pa.x + lx * u, pa.y + ly * u, pa.z + (pb.z - pa.z) * u, a, col);
						}
					}
				}
			}

			uint8 VersSrgb(float32 c) {
				c = Borner(c, 0.f, 1.f);
				const float32 s = c <= 0.0031308f ? 12.92f * c : 1.055f * math::NkPow(c, 1.f / 2.4f) - 0.055f;
				return (uint8)(s * 255.f + 0.5f);
			}

			// ── (25/12, lot 2) les cartes : l'OBJ de --cartes et son atlas, en coupe alpha ─────────────────────────
			struct Cartes {
					NkCsMaillage geo;	  ///< sommets et triangles (les quads en eventail)
					NkVector<float32> uv; ///< u, v par sommet (--cartes ecrit les vt dans l'ordre des v)
					uint32 A = 0u;		  ///< cote de l'atlas (carre)
					NkVector<uint8> rgb, alpha;
			};

			bool FinitPar(const char *s, const char *fin) {
				usize ls = 0u, lf = 0u;
				while (s[ls])
					++ls;
				while (fin[lf])
					++lf;
				return ls >= lf && Egal(s + ls - lf, fin);
			}

			/// Lit une image PNM binaire carree (P6 : 3 canaux, P5 : 1) de valeur maximale 255.
			bool LirePnm(const char *chemin, char magie, uint32 canaux, uint32 &cote, NkVector<uint8> &d) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return false;
				const nk_int64 taille = f.GetSize();
				NkVector<uint8> o;
				o.Resize((usize)(taille > 0 ? taille : 0));
				const usize lu = taille > 0 ? f.Read(o.Data(), (usize)taille) : 0u;
				f.Close();
				if (lu != o.Size() || lu < 8u || o[0] != 'P' || o[1] != (uint8)magie)
					return false;
				usize i = 2u;
				uint32 champs[3] = {0u, 0u, 0u};
				for (uint32 k = 0u; k < 3u; ++k) {
					while (i < lu && (o[i] == ' ' || o[i] == '\n' || o[i] == '\r' || o[i] == '\t'))
						++i;
					while (i < lu && o[i] >= '0' && o[i] <= '9')
						champs[k] = champs[k] * 10u + (uint32)(o[i++] - '0');
				}
				++i; // un seul blanc avant les octets
				if (champs[0] == 0u || champs[0] != champs[1] || champs[2] != 255u ||
					lu - i != (usize)champs[0] * champs[1] * canaux)
					return false;
				cote = champs[0];
				d.Resize(lu - i);
				for (usize k = 0u; k < d.Size(); ++k)
					d[k] = o[i + k];
				return true;
			}

			bool LireCartes(const char *chemin, Cartes &c) {
				if (!c.geo.Charger(chemin))
					return false;
				NkFile fe(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!fe.IsOpen())
					return false;
				NkString t = fe.ReadAll();
				fe.Close();
				geometry::text::NkLines L(t.Data(), t.Length());
				char j[geometry::text::kTokens][geometry::text::kTokenSize];
				uint32 nj = 0u;
				while (L.Next(j, nj)) {
					if (nj < 3u || !geometry::text::Equal(j[0], "vt"))
						continue;
					float64 u = 0.0, v = 0.0;
					if (!geometry::text::Real(j[1], u) || !geometry::text::Real(j[2], v))
						return false;
					c.uv.PushBack((float32)u);
					c.uv.PushBack((float32)v);
				}
				if (c.uv.Size() != c.geo.p.Size() * 2u)
					return false;
				char base[512], chemins[2][600];
				usize l = 0u;
				while (chemin[l] && l + 1u < sizeof(base)) {
					base[l] = chemin[l];
					++l;
				}
				base[l > 4u ? l - 4u : l] = 0; // sans « .obj »
				NkSnprintf(chemins[0], sizeof(chemins[0]), "%s_atlas.ppm", base);
				NkSnprintf(chemins[1], sizeof(chemins[1]), "%s_atlas_alpha.pgm", base);
				uint32 cA = 0u;
				return LirePnm(chemins[0], '6', 3u, c.A, c.rgb) && LirePnm(chemins[1], '5', 1u, cA, c.alpha) &&
					   cA == c.A;
			}

			/// Les cartes texturees, en tampon de profondeur, coupees la ou l'atlas n'a trace aucune meche ; eclairage
			/// de Lambert des deux faces (la lumiere de PeindreCorps). L'atlas porte des couleurs sRGB.
			void PeindreCartes(Image &im, const Vue &v, const Cartes &c, float32 echelle) {
				float32 lin[256];
				for (uint32 k = 0u; k < 256u; ++k) {
					const float32 s = (float32)k / 255.f;
					lin[k] = s <= 0.04045f ? s / 12.92f : math::NkPow((s + 0.055f) / 1.055f, 2.4f);
				}
				NkVector<Projete> pr;
				pr.Resize(c.geo.p.Size());
				for (usize i = 0u; i < c.geo.p.Size(); ++i)
					pr[i] = Projeter(v, c.geo.p[i], echelle, im.l, im.h);
				const NkCsV3 lumiere = NkCsNorme(v.versCamera * 0.8f + v.haut * 0.45f + v.droite * (-0.35f));
				for (usize t = 0u; t + 2u < c.geo.tri.Size(); t += 3u) {
					const uint32 ia = c.geo.tri[t], ib = c.geo.tri[t + 1u], ic = c.geo.tri[t + 2u];
					const Projete &a = pr[ia], &b = pr[ib], &d = pr[ic];
					const float32 aire = (b.x - a.x) * (d.y - a.y) - (b.y - a.y) * (d.x - a.x);
					if (aire > -1e-9f && aire < 1e-9f)
						continue;
					NkCsV3 n = NkCsNorme(NkCsCross(c.geo.p[ib] - c.geo.p[ia], c.geo.p[ic] - c.geo.p[ia]), v.versCamera);
					if (NkCsDot(n, v.versCamera) < 0.f)
						n = n * -1.f;
					const float32 e = 0.35f + 0.65f * Borner(NkCsDot(n, lumiere), 0.f, 1.f);
					int32 x0 = (int32)math::NkFloor(a.x < b.x ? (a.x < d.x ? a.x : d.x) : (b.x < d.x ? b.x : d.x));
					int32 x1 = (int32)math::NkCeil(a.x > b.x ? (a.x > d.x ? a.x : d.x) : (b.x > d.x ? b.x : d.x));
					int32 y0 = (int32)math::NkFloor(a.y < b.y ? (a.y < d.y ? a.y : d.y) : (b.y < d.y ? b.y : d.y));
					int32 y1 = (int32)math::NkCeil(a.y > b.y ? (a.y > d.y ? a.y : d.y) : (b.y > d.y ? b.y : d.y));
					x0 = x0 < 0 ? 0 : x0;
					y0 = y0 < 0 ? 0 : y0;
					x1 = x1 > (int32)im.l - 1 ? (int32)im.l - 1 : x1;
					y1 = y1 > (int32)im.h - 1 ? (int32)im.h - 1 : y1;
					const float32 inv = 1.f / aire;
					for (int32 y = y0; y <= y1; ++y)
						for (int32 x = x0; x <= x1; ++x) {
							const float32 px = (float32)x + 0.5f, py = (float32)y + 0.5f;
							const float32 w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) * inv;
							const float32 w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) * inv;
							const float32 w2 = 1.f - w0 - w1;
							if (w0 < 0.f || w1 < 0.f || w2 < 0.f)
								continue;
							const float32 z = w0 * a.z + w1 * b.z + w2 * d.z;
							const usize i = (usize)y * im.l + (usize)x;
							if (z <= im.prof[i])
								continue;
							const float32 u = w0 * c.uv[2u * ia] + w1 * c.uv[2u * ib] + w2 * c.uv[2u * ic];
							const float32 vv =
								w0 * c.uv[2u * ia + 1u] + w1 * c.uv[2u * ib + 1u] + w2 * c.uv[2u * ic + 1u];
							int32 tx = (int32)(u * (float32)c.A), ty = (int32)((1.f - vv) * (float32)c.A);
							tx = tx < 0 ? 0 : (tx > (int32)c.A - 1 ? (int32)c.A - 1 : tx);
							ty = ty < 0 ? 0 : (ty > (int32)c.A - 1 ? (int32)c.A - 1 : ty);
							const usize o = (usize)ty * c.A + (usize)tx;
							if (c.alpha[o] == 0u) // aucune meche tracee ici
								continue;
							im.prof[i] = z;
							for (uint32 k = 0u; k < 3u; ++k)
								im.rgb[3u * i + k] = lin[c.rgb[3u * o + k]] * e;
						}
				}
			}

			// ── (25/12, lot 4) la forme modelisee : son OBJ, avec la direction des cheveux en « # t » ───────────────
			struct FormeLue {
					NkVector<NkCsV3> p, n, t;
					NkVector<uint32> tri;
					NkVector<float32> uv; ///< (25/12) les « vt », deux par sommet ; vide si absents
					uint32 A = 0u;		  ///< cote de l'atlas des meches cuites (0 : aucun, la couleur unie)
					NkVector<uint8> rgb;  ///< l'atlas, sRGB
					NkVector<uint8> dir;  ///< (25/12) la carte des directions (128 + 127 d), meme cote ; vide : aucune
					/// (26/12, le voile) la couverture des meches cuites (0 a 255), meme cote ; non vide : la coque est
					/// semi-transparente et n'ecrit pas la profondeur
					NkVector<uint8> alpha;
					/// (26/12, essai « forme_alpha ») l'opacite de la forme opaque (0 a 255), meme cote ; vide : opaque
					NkVector<uint8> opacite;
					// (26/12 23h30, H21 c, la « coque de verre ») le voile : r = e / R, l'epaisseur de la couche de
					// meches rapportee au rayon de la chevelure (voir RapportCouche, en commentaire) ; 0 : la
					// couverture d'une surface. (23h36, essais20 : RETIRE, la couverture le long du trajet rend le bord
					// PLUS opaque et plus large, H21 c de 3,5 a 6,6 px, H19/H20/H21 a rouges ; le contour de la forme
					// depassait deja celui des meches, -2,1 px de face : le sens etait faux.) Ligne essayee :
					//   float32 corde = 0.f;
					// (27/12 01h25, ESSAI : la couverture le long du trajet, reprise AVEC la couverture cuite en aire,
					// 2,4 fois plus faible au voile que celle d'avant ; sous NK_CS_APERCU_ESSAI_CORDE, A RETIRER avant
					// la livraison) 01h50 : RETIRE (voir AireCoque). Ligne essayee :
					//   float32 corde = 0.f;
					/// (27/12, decision du coordinateur) les AILETTES de la crepue (« <forme>_ailettes.obj », voir
					/// FaireAilettes dans NkCsModele.cpp) : semi-transparentes comme le voile, mais sans fondu de bord
					/// ni zone de tubes, et leur couverture multipliee par clamp((n.v - 0,85) / 0,15) : elles ne se
					/// montrent qu'au contour
					bool ailettes = false;
					/// (27/12 03h15, H24) l'histogramme des spires de la crepue (ligne « # spires » de la forme, voir
					/// HistogrammeSpires dans NkCsModele.cpp) : 16 classes de |t.r| ; absent ailleurs. (03h40 : le
					/// reflet des spires n'est pas retenu, le modeleur n'ecrit plus la ligne ; la lecture reste, sans
					/// effet)
					float32 spires[16] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
										  0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
					bool avecSpires = false;
			};

			/// Les reels d'une ligne de texte apres son mot-cle (au plus `cap`).
			uint32 Reels(const char *l, uint32 saute, float32 *out, uint32 cap) {
				uint32 n = 0u, mot = 0u;
				while (*l && n < cap) {
					while (*l == ' ' || *l == '\t')
						++l;
					if (!*l || *l == '\r' || *l == '\n')
						break;
					char tok[64];
					uint32 k = 0u;
					while (*l && *l != ' ' && *l != '\t' && *l != '\r' && *l != '\n' && k + 1u < sizeof(tok))
						tok[k++] = *l++;
					tok[k] = 0;
					if (mot++ < saute)
						continue;
					float64 x = 0.0;
					if (!geometry::text::Real(tok, x))
						return n;
					out[n++] = (float32)x;
				}
				return n;
			}

			bool LireForme(const char *chemin, FormeLue &f) {
				NkFile fe(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!fe.IsOpen())
					return false;
				NkString t = fe.ReadAll();
				fe.Close();
				const char *s = t.Data();
				const usize n = t.Length();
				usize i = 0u;
				char l[256];
				while (i < n) {
					usize k = 0u;
					while (i < n && s[i] != '\n') {
						if (k + 1u < sizeof(l))
							l[k++] = s[i];
						++i;
					}
					++i;
					l[k] = 0;
					float32 r[3];
					if (l[0] == 'v' && l[1] == ' ' && Reels(l, 1u, r, 3u) == 3u)
						f.p.PushBack(NkCsV3(r[0], r[1], r[2]));
					else if (l[0] == 'v' && l[1] == 'n' && Reels(l, 1u, r, 3u) == 3u)
						f.n.PushBack(NkCsV3(r[0], r[1], r[2]));
					else if (l[0] == 'v' && l[1] == 't' && Reels(l, 1u, r, 2u) == 2u) {
						f.uv.PushBack(r[0]);
						f.uv.PushBack(r[1]);
					} else if (l[0] == '#' && l[1] == ' ' && l[2] == 't' && Reels(l, 2u, r, 3u) == 3u)
						f.t.PushBack(NkCsV3(r[0], r[1], r[2]));
					// (27/12 03h15, H24) « # spires h0 ... h15 » : l'histogramme des spires de la crepue
					else if (l[0] == '#' && l[1] == ' ' && l[2] == 's' && l[3] == 'p' && l[4] == 'i' && l[5] == 'r' &&
							 l[6] == 'e' && l[7] == 's' && l[8] == ' ')
						f.avecSpires = Reels(l, 2u, f.spires, 16u) == 16u;
					else if (l[0] == 'f' && l[1] == ' ') {
						// « f a/a/a b/b/b c/c/c » : le premier nombre de chaque coin
						const char *c = l + 1;
						uint32 coins = 0u, idx[3] = {0u, 0u, 0u};
						while (*c && coins < 3u) {
							while (*c == ' ')
								++c;
							uint32 v = 0u;
							bool chiffre = false;
							while (*c >= '0' && *c <= '9') {
								v = v * 10u + (uint32)(*c++ - '0');
								chiffre = true;
							}
							while (*c && *c != ' ')
								++c;
							if (chiffre)
								idx[coins++] = v - 1u;
						}
						if (coins == 3u)
							for (uint32 q = 0u; q < 3u; ++q)
								f.tri.PushBack(idx[q]);
					}
				}
				if (f.p.Size() == 0u || f.n.Size() != f.p.Size() || f.t.Size() != f.p.Size())
					return false;
				for (usize q = 0u; q < f.tri.Size(); ++q)
					if (f.tri[q] >= f.p.Size())
						return false;
				// (25/12) l'atlas des meches cuites, facultatif : « <forme sans .obj>_atlas.ppm » ; un fichier vide (la
				// contre-epreuve sans_texture) ou des uv absents laissent la couleur unie
				if (f.uv.Size() == f.p.Size() * 2u) {
					char base[512], cheminAtlas[600];
					usize l2 = 0u;
					while (chemin[l2] && l2 + 1u < sizeof(base)) {
						base[l2] = chemin[l2];
						++l2;
					}
					base[l2 > 4u ? l2 - 4u : l2] = 0;
					NkSnprintf(cheminAtlas, sizeof(cheminAtlas), "%s_atlas.ppm", base);
					if (!LirePnm(cheminAtlas, '6', 3u, f.A, f.rgb))
						f.A = 0u;
					// (25/12, 22h29) la carte des directions, facultative, du meme cote que l'atlas
					NkSnprintf(cheminAtlas, sizeof(cheminAtlas), "%s_direction.ppm", base);
					uint32 cd = 0u;
					if (f.A == 0u || !LirePnm(cheminAtlas, '6', 3u, cd, f.dir) || cd != f.A)
						f.dir.Clear();
				}
				return true;
			}

			/// (26/12, essai « reflet_moyen » : la crepue et la bouclee noires a cote de leurs meches) le reflet moyen
			/// de meches dont la direction moyenne fait l'angle alpha avec le demi-vecteur et dont la coherence (la
			/// longueur de la moyenne de leurs directions unitaires) vaut c : E[sinus^60] sous une loi de von
			/// Mises-Fisher autour de la direction moyenne. Table de 17 coherences (0 a 1) x 33 cosinus (0 a 1),
			/// echantillonnee sans hasard (inverse de la repartition en cos(phi), 64 x 32 points) ; c = 1 : le reflet
			/// d'une meche, sinus(alpha)^60.
			struct TableReflet {
					static constexpr uint32 kC = 17u, kA = 33u;
					float32 v[kC * kA];
			};

			/// La concentration k de von Mises-Fisher (sphere) dont la longueur moyenne coth k - 1/k vaut c
			/// (bissection).
			float32 KappaDeCoherence(float32 c) {
				if (c <= 1e-4f)
					return 0.f;
				float32 lo = 0.f, hi = 5000.f;
				for (uint32 it = 0u; it < 60u; ++it) {
					const float32 k = 0.5f * (lo + hi);
					float32 a;
					if (k < 1e-3f)
						a = k / 3.f;
					else if (k > 20.f)
						a = 1.f - 1.f / k;
					else {
						const float32 e2 = math::NkExp(2.f * k);
						a = (e2 + 1.f) / (e2 - 1.f) - 1.f / k;
					}
					if (a < c)
						lo = k;
					else
						hi = k;
				}
				return 0.5f * (lo + hi);
			}

			void PreparerTableReflet(TableReflet &t) {
				const uint32 nQ = 64u, nPsi = 32u;
				const float32 deuxPi = 6.28318530718f;
				for (uint32 ic = 0u; ic < TableReflet::kC; ++ic) {
					const float32 c = (float32)ic / (float32)(TableReflet::kC - 1u);
					const float32 kappa = KappaDeCoherence(c);
					for (uint32 ia = 0u; ia < TableReflet::kA; ++ia) {
						const float32 ca = (float32)ia / (float32)(TableReflet::kA - 1u);
						const float32 sa = math::NkSqrt(Borner(1.f - ca * ca, 0.f, 1.f));
						if (ic + 1u == TableReflet::kC) {
							t.v[ic * TableReflet::kA + ia] = math::NkPow(sa, 60.f);
							continue;
						}
						float32 somme = 0.f;
						for (uint32 q = 0u; q < nQ; ++q) {
							const float32 uq = ((float32)q + 0.5f) / (float32)nQ;
							// s = 1 - cos(phi), de densite proportionnelle a exp(-k s) sur [0, 2]
							const float32 s = kappa > 1e-4f
												  ? -math::NkLog(1.f - uq * (1.f - math::NkExp(-2.f * kappa))) / kappa
												  : 2.f * uq;
							const float32 cp = Borner(1.f - s, -1.f, 1.f);
							const float32 sp = math::NkSqrt(Borner(1.f - cp * cp, 0.f, 1.f));
							for (uint32 j = 0u; j < nPsi; ++j) {
								const float32 psi = deuxPi * ((float32)j + 0.5f) / (float32)nPsi;
								const float32 th = sp * math::NkCos(psi) * sa + cp * ca;
								somme += math::NkPow(Borner(1.f - th * th, 0.f, 1.f), 30.f);
							}
						}
						t.v[ic * TableReflet::kA + ia] = somme / (float32)(nQ * nPsi);
					}
				}
			}

			/// E[sinus^60] lue dans la table (bilineaire), pour la coherence c et le cosinus direction moyenne -
			/// demi-vecteur.
			float32 LireReflet(const TableReflet &t, float32 c, float32 cosA) {
				const float32 fc = Borner(c, 0.f, 1.f) * (float32)(TableReflet::kC - 1u);
				const float32 fa = Borner(cosA < 0.f ? -cosA : cosA, 0.f, 1.f) * (float32)(TableReflet::kA - 1u);
				uint32 ic = (uint32)fc, ia = (uint32)fa;
				ic = ic > TableReflet::kC - 2u ? TableReflet::kC - 2u : ic;
				ia = ia > TableReflet::kA - 2u ? TableReflet::kA - 2u : ia;
				const float32 tc = fc - (float32)ic, ta = fa - (float32)ia;
				const float32 *r0 = &t.v[ic * TableReflet::kA], *r1 = &t.v[(ic + 1u) * TableReflet::kA];
				return (1.f - tc) * ((1.f - ta) * r0[ia] + ta * r0[ia + 1u]) +
					   tc * ((1.f - ta) * r1[ia] + ta * r1[ia + 1u]);
			}

			// (27/12 03h40, essais e6 et e7 de createur-9) LE REFLET DES SPIRES, NON RETENU, garde en commentaire : il
			// rend l'interieur de la crepue moins noir (H24 0,86/0,92/0,87 contre 0,89/0,76/0,82 ; H13 b vert) mais
			// plus LISSE (H17 de profil 0,370 contre 0,630) et, a l'oeil, pas moins « bonnet » ; surtout, sa loi est
			// fausse en angle : il eclaire le centre ou les meches pointent vers la camera, la ou les meches, elles,
			// sont SOMBRES (on y voit leurs racines, entre elles) et claires a la peripherie. Code essaye (TableSpires,
			// PreparerTableSpires, LireSpires) :
			/*
			/// (27/12 03h15, H24 : l'interieur de la crepue noir) LE REFLET DES SPIRES : E[sinus^60] quand les
			tangentes
			/// font avec l'axe de la meche (la direction cuite) l'angle dont le cosinus suit l'histogramme `spires` de
			la
			/// forme (16 classes, 4 points par classe), l'azimut autour de l'axe uniforme (32 points) ; 33 cosinus
			/// axe - demi-vecteur de 0 a 1. Les meches crepues n'ont pas leurs tangentes serrees autour de l'axe (ce
			que
			/// suppose le vMF de TableReflet) mais sur un cone large autour de lui : de face (axe radial), 0,168 contre
			/// 0,085 a 0,13 pour le vMF de coherence 0,56.
			struct TableSpires {
				static constexpr uint32 kA = 33u;
				float32 v[kA];
			};

			void PreparerTableSpires(TableSpires &t, const float32 spires[16]) {
				const float32 deuxPi = 6.28318530718f;
				for (uint32 ia = 0u; ia < TableSpires::kA; ++ia) {
					const float32 ca = (float32)ia / (float32)(TableSpires::kA - 1u);
					const float32 sa = math::NkSqrt(Borner(1.f - ca * ca, 0.f, 1.f));
					float32 somme = 0.f;
					for (uint32 b = 0u; b < 16u; ++b)
						for (uint32 q = 0u; q < 4u; ++q) {
							const float32 ct = ((float32)b + ((float32)q + 0.5f) / 4.f) / 16.f;
							const float32 st = math::NkSqrt(Borner(1.f - ct * ct, 0.f, 1.f));
							for (uint32 j = 0u; j < 32u; ++j) {
								const float32 psi = deuxPi * ((float32)j + 0.5f) / 32.f;
								const float32 th = st * math::NkCos(psi) * sa + ct * ca;
								somme += spires[b] * 0.25f / 32.f * math::NkPow(Borner(1.f - th * th, 0.f, 1.f), 30.f);
							}
						}
					t.v[ia] = somme;
				}
			}

			/// E[sinus^60] des spires lue dans la table (lineaire), pour le cosinus axe - demi-vecteur.
			float32 LireSpires(const TableSpires &t, float32 cosA) {
				const float32 fa = Borner(cosA < 0.f ? -cosA : cosA, 0.f, 1.f) * (float32)(TableSpires::kA - 1u);
				uint32 ia = (uint32)fa;
				ia = ia > TableSpires::kA - 2u ? TableSpires::kA - 2u : ia;
				const float32 ta = fa - (float32)ia;
				return (1.f - ta) * t.v[ia] + ta * t.v[ia + 1u];
			}
			*/

			/// (26/12 vers 19h55, essai « bord_doux », planche_essai5 : un liseré gris uni au bord de l'ondulee et de
			/// la crepue, qui est le voile seul, de couverture presque egale jusqu'a son bord net) le facteur de bord
			/// de chaque sommet d'une coque : 0 sur son bord ouvert (une arete d'un seul triangle), 1 ailleurs ;
			/// interpole dans les triangles, il eteint le voile sur la derniere rangee de triangles. Les sommets
			/// dedoubles de la couture du dos (meme position, uv decalees) bordent aussi une arete d'un seul triangle :
			/// un sommet de bord qui a un jumeau de bord a la meme position n'est pas un bord.
			void BordsCoque(const FormeLue &f, NkVector<float32> &fac) {
				const usize nv = f.p.Size();
				fac.Clear();
				fac.Resize(nv, 1.f);
				NkVector<uint32> debut, voisins;
				debut.Resize(nv + 1u, 0u);
				for (usize t = 0u; t + 2u < f.tri.Size(); t += 3u)
					for (uint32 e = 0u; e < 3u; ++e)
						debut[f.tri[t + e] + 1u] += 2u;
				for (usize s = 0u; s < nv; ++s)
					debut[s + 1u] += debut[s];
				voisins.Resize(debut[nv], 0u);
				{
					NkVector<uint32> pos = debut;
					for (usize t = 0u; t + 2u < f.tri.Size(); t += 3u)
						for (uint32 e = 0u; e < 3u; ++e) {
							const uint32 a = f.tri[t + e];
							voisins[pos[a]++] = f.tri[t + (e + 1u) % 3u];
							voisins[pos[a]++] = f.tri[t + (e + 2u) % 3u];
						}
				}
				// une arete interieure est vue par deux triangles : son autre sommet figure deux fois dans la liste
				NkVector<uint32> bord;
				for (usize s = 0u; s < nv; ++s) {
					bool estBord = false;
					for (uint32 e = debut[s]; e < debut[s + 1u] && !estBord; ++e) {
						uint32 nb = 0u;
						for (uint32 g = debut[s]; g < debut[s + 1u]; ++g)
							nb += voisins[g] == voisins[e] ? 1u : 0u;
						estBord = nb < 2u;
					}
					if (estBord)
						bord.PushBack((uint32)s);
				}
				for (usize i = 0u; i < bord.Size(); ++i) {
					bool jumeau = false;
					for (usize j = 0u; j < bord.Size() && !jumeau; ++j) {
						if (i == j)
							continue;
						const NkCsV3 d = f.p[bord[i]] - f.p[bord[j]];
						jumeau = NkCsDot(d, d) < 1e-10f;
					}
					if (!jumeau)
						fac[bord[i]] = 0.f;
				}
			}

			/// (26/12 23h30, H21 c, la « coque de verre ») r = e / R pour le voile : la couche de meches entre le voile
			/// et la forme opaque, rapportee au rayon de la chevelure, d'une sphere dont la forme est la sphere rentree
			/// : aire du coeur / aire du voile = (1 - r)^2. Les tubes des nattes (u >= 0,5) ne comptent pas ; r borne a
			/// [0,02 ; 0,6]. (23h36, essais20 : RETIRE, voir FormeLue::corde ; mesure : crepue 0,088, ondulee et
			/// bouclee 0,052, raide 0,043.) Code essaye :
			//   float32 AireCoque(const FormeLue &f) {
			//       float64 s = 0.0;
			//       const bool avecUv = f.uv.Size() == f.p.Size() * 2u;
			//       for (usize t = 0u; t + 2u < f.tri.Size(); t += 3u) {
			//           const uint32 a = f.tri[t], b = f.tri[t + 1u], c = f.tri[t + 2u];
			//           if (avecUv && (f.uv[2u * a] >= 0.5f || f.uv[2u * b] >= 0.5f || f.uv[2u * c] >= 0.5f))
			//               continue;
			//           s += 0.5 * (float64)NkCsLong(NkCsCross(f.p[b] - f.p[a], f.p[c] - f.p[a]));
			//       }
			//       return (float32)s;
			//   }
			//   float32 RapportCouche(const FormeLue &coeur, const FormeLue &voile) {
			//       const float32 ac = AireCoque(coeur), av = AireCoque(voile);
			//       if (av <= 1e-12f || ac <= 0.f)
			//           return 0.f;
			//       return Borner(1.f - math::NkSqrt(ac / av), 0.02f, 0.6f);
			//   }
			// (27/12 01h25, ESSAI corde, voir FormeLue::corde) le meme code, actif le temps de l'essai ; 01h50 : RETIRE
			// (essai e8 : avec la couverture cuite en aire, H23 0,19/0,21, H21 a 0,25 et H21 c 5,4 px, pas mieux que
			// c23 ; le liseré de verre restait, voir les ailettes)

			/// La forme : Lambert des deux faces, et un reflet etire le long des cheveux (Kajiya et Kay : le reflet
			/// suit le sinus de l'angle entre la direction des cheveux et le demi-vecteur).
			/// (26/12, anticrenelage de la forme) `echTexture` : les echantillons de texture par cote de pixel (3 :
			/// l'apercu d'avant, 3 x 3 lectures au centre du pixel couvert ; 1 : une lecture par pixel, pour le rendu 3
			/// x).
			void PeindreForme(Image &im, const Vue &v, const FormeLue &f, float32 echelle, const float32 base[3],
							  uint32 echTexture) {
				float32 lin[256];
				for (uint32 k = 0u; k < 256u; ++k) {
					const float32 s = (float32)k / 255.f;
					lin[k] = s <= 0.04045f ? s / 12.92f : math::NkPow((s + 0.055f) / 1.055f, 2.4f);
				}
				const bool texture = f.A > 0u && f.uv.Size() == f.p.Size() * 2u;
				// (26/12) l'ombrage des meches pour la forme opaque texturee (pas le voile, pas la forme unie) ; la
				// contre-epreuve « plastique » (H18) garde l'ancien lobe
				const char *mutation = env::GetEnvVar("NK_CS_MODELE_MUTATION");
				// (26/12 18h, essais des plaques brillantes, H18) NK_CS_MODELE_ESSAI : « lobe_meches » (ou «
				// brute_et_lobe ») donne a la forme opaque le reflet etroit d'une meche (0,10 sinus^60), sans l'ombrage
				// doux a deux lobes (26/12 vers 20h, decision du coordinateur : NK_CS_MODELE_ESSAI retire ; les
				// reglages qui verdissent deviennent le defaut, chacun avec sa contre-epreuve ; les essais ecartes en
				// commentaire) Lignes d'avant :
				//   const char *essai = env::GetEnvVar("NK_CS_MODELE_ESSAI");
				// (18h) les essais se combinent par « + » ; « bilineaire » lit l'atlas, les directions et la couverture
				// entre les quatre texels voisins au lieu du plus proche
				//   const bool lobeMeches = EssaiMot(essai, "lobe_meches") || EssaiMot(essai, "brute_et_lobe");
				//   const bool ombrageMeches =
				//       texture && f.alpha.Size() == 0u && !(mutation && Egal(mutation, "plastique")) && !lobeMeches;
				const bool ombrageMeches =
					texture && f.alpha.Size() == 0u && !(mutation && Egal(mutation, "plastique"));
				const bool scintille = mutation && Egal(mutation, "scintille"); // (26/12, garde H19)
				// (26/12, decision du coordinateur) la lecture bilineaire devient le defaut ; la contre-epreuve «
				// scintille » retire tout ce que H19 garde, donc aussi le bilineaire (le texel le plus proche). Ligne
				// d'avant :
				//   const bool bilineaire = EssaiMot(essai, "bilineaire");
				const bool bilineaire = !scintille;
				// (26/12 18h20, contre-epreuve de H17 sur l'ondulee, ecrite avant le rejeu) « uni » : la forme et le
				// voile d'une seule couleur plate (`base`), sans eclairage ni reflet ; les particules ne changent pas
				const bool uni = mutation && Egal(mutation, "uni");
				// (26/12, essai « reflet_moyen ») la forme opaque prend le reflet moyen des meches (TableReflet) au
				// lieu de l'ombrage doux a deux lobes (26/12 vers 20h) le DEFAUT ; la contre-epreuve « deux_lobes »
				// redonne les deux lobes doux. Ligne d'avant :
				//   const bool refletMoyen = EssaiMot(essai, "reflet_moyen") && ombrageMeches;
				// (26/12 vers 20h45, essais11, ecrit avant le rejeu) la coque d'une coiffure a nattes, reconnue a ses
				// tubes (un uv u >= 0,5, voir kCsUEtendue), garde les deux lobes doux : ses meches tressees sont tres
				// coherentes, le reflet moyen y redevient le reflet etroit sinus^60, qui change d'un rang de tresse a
				// l'autre (H19 des nattes collees de face 1,465 avec les deux lobes, 1,518 avec le reflet moyen). La
				// contre-epreuve « nattes_reflet_moyen » leur redonne le reflet moyen. Ligne d'avant :
				//   const bool refletMoyen = !(mutation && Egal(mutation, "deux_lobes")) && ombrageMeches;
				bool formeNattes = false;
				if (texture)
					for (uint32 k = 0u; k < f.uv.Size() && !formeNattes; k += 2u)
						formeNattes = f.uv[k] >= 0.5f;
				const bool refletMoyen = !(mutation && Egal(mutation, "deux_lobes")) && ombrageMeches &&
										 (!formeNattes || (mutation && Egal(mutation, "nattes_reflet_moyen")));
				// (26/12, essai « voile_moyen ») le voile aussi : sa coherence lue dans ses directions (non lissees),
				// et le reflet moyen au lieu du reflet etroit d'une meche par texel (les paillettes, et le
				// scintillement de H19) (26/12 19h20, essais « voile_m25 », « voile_m50 », « voile_m75 ») le voile mele
				// le reflet moyen (25, 50 ou 75 %) et le reflet etroit de sa meche : voile_moyen seul apaisait H19 mais
				// faisait perdre H17 (ondulee) (26/12 vers 20h) voile_m50 devient le DEFAUT (la moitie du reflet moyen)
				// ; la contre-epreuve « voile_etroit » redonne le seul reflet etroit, et « scintille » aussi (precision
				// ecrite avant le rejeu : elle retire tout ce que H19 garde). Lignes d'avant :
				//   if (f.alpha.Size() > 0u)
				//       partMoyenVoile = EssaiMot(essai, "voile_moyen") ? 1.f : EssaiMot(essai, "voile_m75") ? 0.75f
				//                      : EssaiMot(essai, "voile_m50") ? 0.5f : EssaiMot(essai, "voile_m25") ? 0.25f :
				//                      0.f;
				float32 partMoyenVoile = 0.f;
				if (f.alpha.Size() > 0u && !scintille && !(mutation && Egal(mutation, "voile_etroit")))
					partMoyenVoile = 0.5f;
				const bool voileMoyen = partMoyenVoile > 0.f;
				// (26/12 19h20, essai « sans_lam ») le reflet moyen sans l'ombrage de forme (0,6 + 0,4 lam) : les
				// meches n'en ont pas, et le cote oppose a la lumiere faisait les taches sombres de H13 b (26/12 vers
				// 20h15, essais6 : sans_lam ne verdit aucun critere rouge sans lui, et pousse H18 de la raide de profil
				// de 0,124 a 0,167) ECARTE, comme les autres essais ; l'ombrage reste. Lignes d'avant :
				//   const float32 refletLam1 = EssaiMot(essai, "sans_lam") ? 1.f : 0.f;
				//   const float32 refletLam1 = (mutation && Egal(mutation, "avec_lam")) ? 0.f : 1.f;
				const float32 refletLam1 = 0.f;
				// (26/12 vers 19h55, essai « bord_doux ») le voile s'eteint vers son bord ouvert (BordsCoque) et vers
				// sa silhouette (n.v sous 0,4) : son bord devient progressif au lieu d'un liseré uni a bord net (26/12
				// vers 20h) le DEFAUT ; la contre-epreuve « bord_net » le retire. Ligne d'avant :
				//   const bool bordDoux = EssaiMot(essai, "bord_doux") && f.alpha.Size() > 0u;
				// (27/12, les ailettes) sans fondu de bord : leurs sommets, tous au bord d'un quadrilatere,
				// s'eteindraient (et BordsCoque, quadratique en sommets de bord, y passerait des minutes). Ligne
				// d'avant :
				//   const bool bordDoux = f.alpha.Size() > 0u && !(mutation && Egal(mutation, "bord_net"));
				const bool bordDoux = f.alpha.Size() > 0u && !f.ailettes && !(mutation && Egal(mutation, "bord_net"));
				// (27/12 00h10, critere H23 ecrit avant le code : la « coque de verre » de la crepue, un coeur opaque a
				// bord net puis une bande grise translucide a facettes ; a une meme distance du fond la forme melait
				// des pixels du coeur, a ~ 0,9, et du voile seul, a ~ 0,15) la BANDE NUAGE du voile : la ou il se
				// presente de biais, le rayon traverse la couche de meches en dehors du coeur ; sa couverture devient 1
				// - (1 - a)(1 - b), b = D x bosse(n.v) x facteur du bord ouvert, bosse = (n.v / k)^2 jusqu'a k (une
				// rampe lineaire en pixels depuis la silhouette du voile, comme les pointes des meches), puis
				// decroissante jusqu'a 0 en k + fin (sur le coeur, le voile garde sa couverture cuite). Calculee par
				// pixel, pas par texel (H19). La contre-epreuve « sans_nuage » la retire. ESSAI de reglage
				// NK_CS_APERCU_NUAGE_K, _D, _F (A RETIRER avant la livraison). (27/12 00h20, essais e1 : PIRE, H21 c
				// 12,3 px, H23 0,16 et 0,19, H20 rouge : la bande revele l'etendue vraie du voile, bien au-dela des
				// meches visibles) RETIREE avec son essai ; code essaye :
				//   const bool nuage = bordDoux && !(mutation && Egal(mutation, "sans_nuage"));
				//   float32 nuageK = 0.45f, nuageD = 0.9f, nuageFin = 0.3f; (lus dans NK_CS_APERCU_NUAGE_K, _D, _F)
				// (27/12 00h50, essai e4 RETIRE : le voile garde seulement ou n.v >= nc, frange delta, lus dans
				// NK_CS_APERCU_ESSAI_NC et _DELTA ; nc 0,41 : la bande pale reste au bas des cotes, ou le voile pend
				// sous le coeur vu de face, H23 inchange). Code essaye :
				//   float32 essaiNc = 0.f, essaiDelta = 0.1f;
				// (27/12 01h25, ESSAI corde) r = e / R du voile, lu par ApercuCommun quand NK_CS_APERCU_ESSAI_CORDE est
				// la ; 01h50 : RETIRE (voir AireCoque). Ligne essayee :
				//   const float32 rCorde = bordDoux ? f.corde : 0.f;
				// (27/12 01h40, ESSAI ailettes sous NK_CS_APERCU_ESSAI_AILETTES = k, les ailettes du prototype
				// c8/ailettes_proto.py dans les texels u >= 0,5 du voile) 01h50 : REMPLACE par les ailettes du modeleur
				// (FormeLue::ailettes) et leur fondu fixe, k = 0,85 (essais f6 : 0,7 laissait voir une grille dedans).
				// LE MOTEUR DE JEU DOIT APPLIQUER LE MEME FONDU : couverture x clamp((n.v - 0,85) / 0,15, 0, 1), n la
				// normale de l'ailette (les deux faces), v vers la camera. La contre-epreuve « ailettes_sans_fondu » le
				// coupe : les ailettes se voient alors de face.
				constexpr float32 FONDU_AILETTES = 0.85f;
				const bool fonduAilettes = f.ailettes && !(mutation && Egal(mutation, "ailettes_sans_fondu"));
				// (26/12 23h30, H21 c rouge, la « coque de verre ») r = e / R du voile (0 : l'extinction n.v / 0,35
				// d'avant, que garde la contre-epreuve « voile_surface » ; « bord_net » retire les deux) ; 23h36 :
				// RETIRE (voir FormeLue::corde). Ligne essayee :
				//   const float32 rCorde = bordDoux && !(mutation && Egal(mutation, "voile_surface")) ? f.corde : 0.f;
				// (26/12 22h30, critere H21 a ecrit avant le code : l'afro vaporeux, decision du coordinateur) le bord
				// de la forme INTERIEURE se fond la ou elle se presente de biais : sa couverture est multipliee par
				// (n.v / k)^2, bornee a 1. Pres d'une silhouette de rayon R, a x pixels du bord, n.v vaut environ
				// racine(2 x / R) : la couverture monte alors en ligne droite sur W = R k^2 / 2 pixels, comme celle des
				// meches (rampe de 10 a 16 pixels sur la crepue). La largeur suit le desordre des meches cuites la : k
				// = K (1 - c), c la coherence lue dans la carte des directions (crepue c ~ 0,57, raide c ~ 1 : bord
				// net). Les tubes des nattes et le voile ne changent pas. La contre-epreuve « coeur_net » le retire.
				// (26/12 vers 22h55, essais13 et essais15) K = 0,8 : H21 a vert sur les trois vues de la crepue (1,15 :
				// profil 0,208 ; 0,9 : profil 0,201). L'essai de reglage NK_CS_APERCU_FONDU est RETIRE ; lignes d'avant
				// :
				//   float32 fonduK = 1.15f;
				//   { const char *fk = env::GetEnvVar("NK_CS_APERCU_FONDU"); float64 x = 0.0;
				//     if (fk && *fk && geometry::texte::Reel(fk, x) && x >= 0.0 && x < 10.0) fonduK = (float32)x; }
				// (27/12, DECISION DU COORDINATEUR apres le banc 20, qui refuse c16 : rond_gras/ondulee H19 et quatre
				// contre-epreuves aveugles) le fondu est RETIRE : fonduK = 0, plus de fondu sur aucune coiffure (le
				// code ci-dessous reste, inactif). L'essai NK_CS_APERCU_ESSAI_K (27/12 00h40) est retire aussi. Lignes
				// d'avant :
				//   float32 fonduK = 0.8f;
				//   if (mutation && Egal(mutation, "coeur_net"))
				//       fonduK = 0.f;
				// (la contre-epreuve « coeur_net » n'a donc plus d'effet : elle est egale au defaut)
				const float32 fonduK = 0.f;
				// (26/12 vers 23h35, banc 19 : H19 de la crepue rouge, 1,45 a 1,87 ; essais17 : c'est le fondu qui
				// scintille) la coherence lue texel par texel (0,42 a 0,72 sur la crepue) rendait la couverture
				// bruitee, et ce bruit change avec un demi-pixel. Le fondu prend maintenant UNE coherence par forme :
				// la moyenne de la carte des directions (le desordre de la coiffure). Ligne d'avant (dans la boucle des
				// echantillons) :
				//   const float32 q = Borner(ndv / (fonduK * (1.f - coh)), 0.f, 1.f);
				float32 kFondu = 0.f;
				if (fonduK > 0.f && f.alpha.Size() == 0u && texture && f.dir.Size() == f.rgb.Size()) {
					float64 sc = 0.0;
					uint32 nc = 0u;
					for (usize it = 0u; it + 2u < f.dir.Size(); it += 3u) {
						const NkCsV3 dd(((float32)f.dir[it] - 128.f) / 127.f, ((float32)f.dir[it + 1u] - 128.f) / 127.f,
										((float32)f.dir[it + 2u] - 128.f) / 127.f);
						if (NkCsDot(dd, dd) <= 0.25f)
							continue;
						sc += (float64)Borner((NkCsLong(dd) - 0.55f) / 0.45f, 0.f, 1.f);
						++nc;
					}
					if (nc > 0u)
						kFondu = fonduK * (1.f - (float32)(sc / (float64)nc));
				}
				// (26/12 vers 23h25, essais18 : avec une seule coherence, le bord devient lisse et regulier, une coque
				// de verre) la coherence LOCALE de chaque sommet : la moyenne de la carte des directions sur une
				// fenetre de
				// +/- 3 texels en u et +/- 9 en v autour de son uv (environ 1,4 x 0,6 cm sur la crepue : l'echelle
				// d'une touffe), interpolee entre les sommets : le bord varie d'une touffe a l'autre, sans bruit d'un
				// texel a l'autre (H19). Une coiffure raide (kFondu sous 0,05) n'a pas de fondu.
				NkVector<float32> kSommet;
				if (kFondu > 0.05f) {
					kSommet.Resize(f.p.Size(), kFondu);
					for (usize s = 0u; s < f.p.Size(); ++s) {
						const int32 cx = (int32)(f.uv[2u * s] * (float32)f.A),
									cy = (int32)(f.uv[2u * s + 1u] * (float32)f.A);
						float32 sl = 0.f;
						uint32 nl = 0u;
						for (int32 yy = cy - 9; yy <= cy + 9; ++yy)
							for (int32 xx = cx - 3; xx <= cx + 3; ++xx) {
								if (xx < 0 || yy < 0 || xx >= (int32)f.A || yy >= (int32)f.A)
									continue;
								const usize it = ((usize)yy * f.A + (usize)xx) * 3u;
								const NkCsV3 dd(((float32)f.dir[it] - 128.f) / 127.f,
												((float32)f.dir[it + 1u] - 128.f) / 127.f,
												((float32)f.dir[it + 2u] - 128.f) / 127.f);
								if (NkCsDot(dd, dd) <= 0.25f)
									continue;
								sl += Borner((NkCsLong(dd) - 0.55f) / 0.45f, 0.f, 1.f);
								++nl;
							}
						if (nl > 0u)
							kSommet[s] = fonduK * (1.f - sl / (float32)nl);
					}
				}
				NkVector<float32> facBord;
				if (bordDoux)
					BordsCoque(f, facBord);
				TableReflet tableReflet;
				if (refletMoyen || voileMoyen)
					PreparerTableReflet(tableReflet);
				// (27/12 03h15, H24) la crepue (sa forme porte ses spires) prenait le reflet des spires au lieu du vMF
				// ; la contre-epreuve « reflet_vmf » gardait le vMF. (03h40 : NON RETENU, voir TableSpires.) Lignes
				// essayees :
				//   const bool refletSpires = refletMoyen && f.avecSpires && !(mutation && Egal(mutation,
				//   "reflet_vmf")); TableSpires tableSpires; if (refletSpires)
				//       PreparerTableSpires(tableSpires, f.spires);
				// (27/12 03h30, ESSAI NK_CS_APERCU_ESSAI_OMBRE, RETIRE a 03h40 : la crepue sans l'ombrage de forme du
				// reflet, 0,6 + 0,4 lam ; e7 : H24 0,97/0,82/0,87 avec le vMF, a l'oeil la meme forme) ligne essayee :
				//   const bool essaiSansOmbre = f.avecSpires && env::GetEnvVar("NK_CS_APERCU_ESSAI_OMBRE") != nullptr;
				NkVector<Projete> pr;
				pr.Resize(f.p.Size());
				for (usize i = 0u; i < f.p.Size(); ++i)
					pr[i] = Projeter(v, f.p[i], echelle, im.l, im.h);
				const NkCsV3 lumiere = NkCsNorme(v.versCamera * 0.8f + v.haut * 0.45f + v.droite * (-0.35f));
				const NkCsV3 demi = NkCsNorme(lumiere + v.versCamera);
				for (usize t = 0u; t + 2u < f.tri.Size(); t += 3u) {
					const uint32 ia = f.tri[t], ib = f.tri[t + 1u], ic = f.tri[t + 2u];
					const Projete &a = pr[ia], &b = pr[ib], &d = pr[ic];
					const float32 aire = (b.x - a.x) * (d.y - a.y) - (b.y - a.y) * (d.x - a.x);
					if (aire > -1e-9f && aire < 1e-9f)
						continue;
					int32 x0 = (int32)math::NkFloor(a.x < b.x ? (a.x < d.x ? a.x : d.x) : (b.x < d.x ? b.x : d.x));
					int32 x1 = (int32)math::NkCeil(a.x > b.x ? (a.x > d.x ? a.x : d.x) : (b.x > d.x ? b.x : d.x));
					int32 y0 = (int32)math::NkFloor(a.y < b.y ? (a.y < d.y ? a.y : d.y) : (b.y < d.y ? b.y : d.y));
					int32 y1 = (int32)math::NkCeil(a.y > b.y ? (a.y > d.y ? a.y : d.y) : (b.y > d.y ? b.y : d.y));
					x0 = x0 < 0 ? 0 : x0;
					y0 = y0 < 0 ? 0 : y0;
					x1 = x1 > (int32)im.l - 1 ? (int32)im.l - 1 : x1;
					y1 = y1 > (int32)im.h - 1 ? (int32)im.h - 1 : y1;
					const float32 inv = 1.f / aire;
					for (int32 y = y0; y <= y1; ++y)
						for (int32 x = x0; x <= x1; ++x) {
							const float32 px = (float32)x + 0.5f, py = (float32)y + 0.5f;
							const float32 w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) * inv;
							const float32 w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) * inv;
							const float32 w2 = 1.f - w0 - w1;
							if (w0 < 0.f || w1 < 0.f || w2 < 0.f)
								continue;
							const float32 z = w0 * a.z + w1 * b.z + w2 * d.z;
							const usize i = (usize)y * im.l + (usize)x;
							if (z <= im.prof[i])
								continue;
							// (26/12) la profondeur n'est ecrite qu'a la fin, si l'echantillonnage couvre le pixel
							NkCsV3 n = NkCsNorme(f.n[ia] * w0 + f.n[ib] * w1 + f.n[ic] * w2, v.versCamera);
							if (NkCsDot(n, v.versCamera) < 0.f)
								n = n * -1.f;
							const float32 ndv = NkCsDot(n, v.versCamera);
							const NkCsV3 tg = NkCsNorme(f.t[ia] * w0 + f.t[ib] * w1 + f.t[ic] * w2, v.haut);
							// (26/12, essai « bord_doux ») l'attenuation du voile pres de son bord et de sa silhouette
							// (vers 20h15) seuil 0,35 au lieu de 0,4 : le rayon visuel qui frole le voile sans toucher
							// la forme traverse une corde de 2 R n.v, la couche des meches au-dessus de la forme une
							// epaisseur e ; les deux s'egalent vers n.v = racine(e / R), environ 0,35 (e 1,5 cm, R 12
							// cm) (26/12 23h30, H21 c, la « coque de verre ») l'alpha cuit est la couverture de la
							// couche vue de face ; vue de biais, le rayon la traverse sur m epaisseurs, et couvre 1 -
							// (1 - a)^m. Sphere de rayon R, couche e, r = e / R : sur le coeur m = (n.v - racine(n.v^2
							// - 2r + r^2)) / r (1 de face) ; hors du coeur, la demi-corde m = n.v / r par nappe (les
							// deux nappes sont peintes) : 0 a la silhouette, au plus pres du coeur le plus long trajet.
							// Remplace l'extinction n.v / 0,35 (gardee sous « voile_surface ») ; le bord ouvert reste.
							// (23h36, essais20 : RETIRE, voir FormeLue::corde ; la ligne d'avant est revenue.) Lignes
							// essayees :
							//   const float32 facB = bordDoux ? facBord[ia] * w0 + facBord[ib] * w1 + facBord[ic] * w2
							//   : 1.f; const float32 attBord = !bordDoux ? 1.f : (rCorde > 0.f ? facB : facB *
							//   Borner(ndv / 0.35f, 0.f, 1.f)); float32 mCorde = 1.f; if (rCorde > 0.f) {
							//       const float32 c2 = 2.f * rCorde - rCorde * rCorde, n2 = ndv * ndv;
							//       mCorde = n2 > c2 ? (ndv - math::NkSqrt(n2 - c2)) / rCorde : ndv / rCorde;
							//       mCorde = Borner(mCorde, 0.f, 16.f);
							//   }
							// (27/12 01h25, ESSAI corde) les lignes essayees ci-dessus, reprises quand rCorde > 0 ;
							// 01h50 : RETIRE, la ligne d'avant revient (et, pour les ailettes, leur fondu au contour)
							const float32 attBord =
								bordDoux
									? (facBord[ia] * w0 + facBord[ib] * w1 + facBord[ic] * w2) *
										  Borner(ndv / 0.35f, 0.f, 1.f)
									: (fonduAilettes ? Borner((ndv - FONDU_AILETTES) / (1.f - FONDU_AILETTES), 0.f, 1.f)
													 : 1.f);
							// (27/12 00h10, H23) la bande nuage du voile a ce pixel, et (00h50) l'essai nc : RETIRES
							// (voir plus haut, `nuage`) ; code essaye :
							//   float32 bNuage = 0.f;
							//   if (nuage && nuageD > 0.f) {
							//       const float32 facB = facBord[ia] * w0 + facBord[ib] * w1 + facBord[ic] * w2;
							//       float32 bosse = 1.f;
							//       if (ndv <= nuageK) { const float32 q = ndv / nuageK; bosse = q * q; }
							//       else if (nuageFin > 0.f) bosse = Borner(1.f - (ndv - nuageK) / nuageFin, 0.f, 1.f);
							//       bNuage = nuageD * bosse * facB;
							//   }
							//   float32 garde = 1.f;
							//   if (bordDoux && essaiNc > 0.f) garde = Borner((ndv - (essaiNc - essaiDelta)) /
							//   essaiDelta, 0.f, 1.f);
							// (25/12, planche modele3 : reflet en taches, 0,22 ici contre 0,10 aux meches) les
							// constantes des meches (diffus 0,22 + 0,78, reflet 0,10) ; le diffus mele le sinus
							// tangente-lumiere des meches et un Lambert enveloppe (n.l + 0,5) / 1,5 : la forme n'est
							// que l'enveloppe des meches. Lignes d'avant : lam = Borner(n.l, 0, 1) ; reflet = 0,22
							// sinus^60 (0,3 + 0,7 lam) ; rgb = base (0,25 + 0,75 lam) + reflet
							const float32 lam = Borner((NkCsDot(n, lumiere) + 0.5f) / 1.5f, 0.f, 1.f);
							// (25/12, 22h29) avec l'atlas : 3 x 3 echantillons par pixel, chacun avec la couleur de son
							// texel et, si la carte des directions en porte une, la direction de la meche cuite la (le
							// reflet suit alors chaque meche, comme chez les meches) ; sans atlas, un seul echantillon
							// au centre et la tangente des sommets (comme avant)
							// (26/12, garde H19) la contre-epreuve « scintille » : un seul echantillon, au centre du
							// pixel (26/12, anticrenelage) `echTexture` remplace le 3 ; ligne d'avant :
							//   const uint32 cote = texture && !scintille ? 3u : 1u;
							const uint32 cote = texture && !scintille && echTexture > 1u ? echTexture : 1u;
							float32 acc[3] = {0.f, 0.f, 0.f}, couvre = 0.f;
							for (uint32 sy = 0u; sy < cote; ++sy)
								for (uint32 sx = 0u; sx < cote; ++sx) {
									NkCsV3 tgs = tg;
									float32 coh = 1.f; // (26/12) la coherence des meches cuites la (1 : sans carte)
									float32 poidsEch =
										1.f;			   // (26/12) la couverture du texel (le voile), 1 pour la forme
									bool zoneTube = false; // (26/12) texel des tubes des nattes (u >= 0,5)
									float32 coul[3] = {base[0], base[1], base[2]};
									if (texture) {
										// (26/12, anticrenelage) des positions regulieres pour tout `cote` (3 : les
										// memes qu'avant) ; lignes d'avant :
										//   const float32 qx = cote == 3u ? px + ((float32)sx - 1.f) / 3.f : px;
										//   const float32 qy = cote == 3u ? py + ((float32)sy - 1.f) / 3.f : py;
										const float32 qx =
											cote > 1u ? px + ((float32)sx + 0.5f) / (float32)cote - 0.5f : px;
										const float32 qy =
											cote > 1u ? py + ((float32)sy + 0.5f) / (float32)cote - 0.5f : py;
										float32 s0 = ((b.x - qx) * (d.y - qy) - (b.y - qy) * (d.x - qx)) * inv;
										float32 s1 = ((d.x - qx) * (a.y - qy) - (d.y - qy) * (a.x - qx)) * inv;
										float32 s2 = 1.f - s0 - s1;
										s0 = s0 < 0.f ? 0.f : s0;
										s1 = s1 < 0.f ? 0.f : s1;
										s2 = s2 < 0.f ? 0.f : s2;
										const float32 st = s0 + s1 + s2 > 1e-9f ? s0 + s1 + s2 : 1.f;
										s0 /= st;
										s1 /= st;
										s2 /= st;
										const float32 u = f.uv[2u * ia] * s0 + f.uv[2u * ib] * s1 + f.uv[2u * ic] * s2;
										// (27/12) les ailettes occupent tout leur atlas : pas de zone de tubes. Ligne
										// d'avant :
										//   zoneTube = u >= 0.5f;
										zoneTube = u >= 0.5f && !f.ailettes;
										const float32 w =
											f.uv[2u * ia + 1u] * s0 + f.uv[2u * ib + 1u] * s1 + f.uv[2u * ic + 1u] * s2;
										int32 tx = (int32)(u * (float32)f.A), ty = (int32)(w * (float32)f.A);
										tx = tx < 0 ? 0 : (tx > (int32)f.A - 1 ? (int32)f.A - 1 : tx);
										ty = ty < 0 ? 0 : (ty > (int32)f.A - 1 ? (int32)f.A - 1 : ty);
										const usize it = ((usize)ty * f.A + (usize)tx) * 3u;
										for (uint32 k = 0u; k < 3u; ++k)
											coul[k] = lin[f.rgb[it + k]];
										// (26/12 18h, essai « bilineaire », garde H19) la couleur, la direction et la
										// couverture lues entre les quatre texels voisins : le champ devient continu,
										// le reflet ne saute plus d'un texel a l'autre quand l'image glisse d'un
										// demi-pixel
										float32 alphaBil = -1.f;
										if (bilineaire) {
											const float32 fx = u * (float32)f.A - 0.5f, fy = w * (float32)f.A - 0.5f;
											const int32 tx0 = (int32)math::NkFloor(fx), ty0 = (int32)math::NkFloor(fy);
											const float32 ax = fx - (float32)tx0, ay = fy - (float32)ty0;
											usize iq[4];
											const float32 wq[4] = {(1.f - ax) * (1.f - ay), ax * (1.f - ay),
																   (1.f - ax) * ay, ax * ay};
											for (uint32 q = 0u; q < 4u; ++q) {
												int32 xx = tx0 + (int32)(q & 1u), yy = ty0 + (int32)(q >> 1u);
												xx = xx < 0 ? 0 : (xx > (int32)f.A - 1 ? (int32)f.A - 1 : xx);
												yy = yy < 0 ? 0 : (yy > (int32)f.A - 1 ? (int32)f.A - 1 : yy);
												iq[q] = ((usize)yy * f.A + (usize)xx) * 3u;
											}
											for (uint32 k = 0u; k < 3u; ++k)
												coul[k] = wq[0] * lin[f.rgb[iq[0] + k]] +
														  wq[1] * lin[f.rgb[iq[1] + k]] +
														  wq[2] * lin[f.rgb[iq[2] + k]] + wq[3] * lin[f.rgb[iq[3] + k]];
											if (f.dir.Size() == f.rgb.Size()) {
												// les directions sans signe : alignees sur la premiere valide avant la
												// somme
												NkCsV3 s(0.f, 0.f, 0.f), ref(0.f, 0.f, 0.f);
												float32 ws = 0.f;
												for (uint32 q = 0u; q < 4u; ++q) {
													const NkCsV3 dq(((float32)f.dir[iq[q]] - 128.f) / 127.f,
																	((float32)f.dir[iq[q] + 1u] - 128.f) / 127.f,
																	((float32)f.dir[iq[q] + 2u] - 128.f) / 127.f);
													if (NkCsDot(dq, dq) <= 0.25f)
														continue;
													if (ws == 0.f)
														ref = dq;
													s += (NkCsDot(dq, ref) < 0.f ? dq * -1.f : dq) * wq[q];
													ws += wq[q];
												}
												if (ws > 0.f && NkCsDot(s, s) > 0.f) {
													tgs = NkCsNorme(s, tg);
													// (vers 20h, essai « lobe_meches » retire) condition d'avant :
													//   (f.alpha.Size() > 0u && !voileMoyen) || lobeMeches
													coh = (f.alpha.Size() > 0u && !voileMoyen)
															  ? 1.f
															  : Borner((NkCsLong(s) / ws - 0.55f) / 0.45f, 0.f, 1.f);
												}
											}
											if (f.alpha.Size() * 3u == f.rgb.Size())
												alphaBil = (wq[0] * (float32)f.alpha[iq[0] / 3u] +
															wq[1] * (float32)f.alpha[iq[1] / 3u] +
															wq[2] * (float32)f.alpha[iq[2] / 3u] +
															wq[3] * (float32)f.alpha[iq[3] / 3u]) /
														   255.f;
										}
										if (!bilineaire && f.dir.Size() == f.rgb.Size()) {
											const NkCsV3 dd(((float32)f.dir[it] - 128.f) / 127.f,
															((float32)f.dir[it + 1u] - 128.f) / 127.f,
															((float32)f.dir[it + 2u] - 128.f) / 127.f);
											if (NkCsDot(dd, dd) > 0.25f) {
												tgs = NkCsNorme(dd, tg);
												// (26/12, voile3 : l'interieur reste uni) le voile garde le reflet
												// etroit de chaque meche (c = 1) : ses texels sont des meches, pas une
												// moyenne ; la forme opaque, dessous, garde le lobe elargi par la
												// coherence (vers 20h, essai « lobe_meches » retire) condition d'avant
												// :
												//   (f.alpha.Size() > 0u && !voileMoyen) || lobeMeches
												coh = (f.alpha.Size() > 0u && !voileMoyen)
														  ? 1.f
														  : Borner((NkCsLong(dd) - 0.55f) / 0.45f, 0.f, 1.f);
											}
										}
										// (26/12, remarque 2 : l'afro sans bord vaporeux) le bord de la forme, la ou
										// elle se presente de biais (n.v faible), se clairseme texel par texel : un
										// texel couvre si n.v >= largeur x son tirage ; la largeur suit le desordre des
										// meches cuites la, 0,15 + 0,35 (1 - c) : nette sur des cheveux raides,
										// vaporeuse sur des crepus (26/12 16h07, accord du coordinateur) RETIRE : le
										// voile fait maintenant le bord ; ce hasard par texel fabriquait du detail et
										// du flou sans meche, et rendait aveugles les contre-epreuves sans_detail (H12)
										// et sans_voile (H16). Code d'avant :
										//   uint32 hs = (uint32)(it / 3u) * 2654435761u; hs ^= hs >> 15;
										//   const float32 tirage = (float32)(hs & 0xFFFFu) / 65535.f;
										//   if (ndv < (0.15f + 0.35f * (1.f - coh)) * tirage) continue;
										(void)ndv;
										// (26/12, le voile) un echantillon ne couvre que la part de son texel couverte
										// de meches
										if (f.alpha.Size() * 3u == f.rgb.Size()) {
											poidsEch = alphaBil >= 0.f ? alphaBil : (float32)f.alpha[it / 3u] / 255.f;
											// (26/12 23h30, H21 c) la couverture le long du trajet (23h36 : RETIRE) :
											//   if (rCorde > 0.f)
											//       poidsEch = 1.f - math::NkPow(Borner(1.f - poidsEch, 0.f, 1.f),
											//       mCorde);
											// (27/12 01h25, ESSAI corde : la reprise des deux lignes ci-dessus ; 01h50
											// : RETIREE)
											poidsEch *= attBord; // (26/12, essai « bord_doux » ; 27/12 : et le fondu
																 // des ailettes)
											// (27/12 01h40, ESSAI ailettes, 01h50 : REMPLACE par le fondu dans attBord)
											// ligne essayee :
											//   if (zoneTube && essaiAilettes > 0.f) poidsEch *= Borner((ndv -
											//   essaiAilettes) / (1.f - essaiAilettes), 0.f, 1.f);
											// (27/12 00h10 et 00h50, RETIRES) la bande nuage et l'essai nc ; lignes
											// essayees :
											//   if (bNuage > 0.f) poidsEch = 1.f - (1.f - poidsEch) * (1.f - bNuage);
											//   poidsEch *= garde;
											if (poidsEch <= 0.f)
												continue;
											// (26/12 vers 20h15, essais6 : H19 des nattes collees de face 1,3 -> 3,5
											// avec l'opacite) les tubes des nattes restent opaques : leurs texels ne
											// recoivent que les traits du dessus de la tresse, l'opacite y faisait des
											// trous qui scintillent. Ligne d'avant :
											//   } else if (f.opacite.Size() * 3u == f.rgb.Size()) {
										} else if (f.opacite.Size() * 3u == f.rgb.Size() && !zoneTube) {
											// (26/12, essai « forme_alpha ») l'opacite de la forme, lue comme la
											// couverture du voile
											float32 op = (float32)f.opacite[it / 3u] / 255.f;
											if (bilineaire) {
												const float32 fx = u * (float32)f.A - 0.5f,
															  fy = w * (float32)f.A - 0.5f;
												const int32 tx0 = (int32)math::NkFloor(fx),
															ty0 = (int32)math::NkFloor(fy);
												const float32 ax = fx - (float32)tx0, ay = fy - (float32)ty0;
												op = 0.f;
												for (uint32 q = 0u; q < 4u; ++q) {
													int32 xx = tx0 + (int32)(q & 1u), yy = ty0 + (int32)(q >> 1u);
													xx = xx < 0 ? 0 : (xx > (int32)f.A - 1 ? (int32)f.A - 1 : xx);
													yy = yy < 0 ? 0 : (yy > (int32)f.A - 1 ? (int32)f.A - 1 : yy);
													const float32 wq =
														((q & 1u) ? ax : 1.f - ax) * ((q >> 1u) ? ay : 1.f - ay);
													op += wq * (float32)f.opacite[(usize)yy * f.A + (usize)xx] / 255.f;
												}
											}
											poidsEch = op;
											if (poidsEch <= 0.f)
												continue;
										}
									}
									// (26/12 22h30, H21 a) le fondu du bord de la forme interieure (voir fonduK plus
									// haut) (vers 23h35) condition d'avant : fonduK > 0.f && f.alpha.Size() == 0u &&
									// !zoneTube && coh < 1.f (k sous 0,05 : une coiffure raide, c moyen ~ 0,95 ou plus
									// ; le fondu y tiendrait dans un pixel, il est omis et la raide reste au bit) (vers
									// 23h25) k interpole entre les coherences locales des sommets ; ligne d'avant :
									//   const float32 q = Borner(ndv / kFondu, 0.f, 1.f);
									if (kFondu > 0.05f && !zoneTube && kSommet.Size() == f.p.Size()) {
										const float32 kLoc = kSommet[ia] * w0 + kSommet[ib] * w1 + kSommet[ic] * w2;
										const float32 q = kLoc > 1e-3f ? Borner(ndv / kLoc, 0.f, 1.f) : 1.f;
										poidsEch *= q * q;
										if (poidsEch <= 0.f)
											continue;
									}
									couvre += poidsEch;
									if (uni) { // (26/12 18h20, contre-epreuve « uni ») la couleur plate, sans eclairage
										for (uint32 k = 0u; k < 3u; ++k)
											acc[k] += base[k] * poidsEch;
										continue;
									}
									const float32 tl = NkCsDot(tgs, lumiere);
									const float32 kk = math::NkSqrt(Borner(1.f - tl * tl, 0.f, 1.f));
									// (25/12, planche modele4 : taches sombres dans la coque) le diffus penche vers le
									// sinus des meches (0,25 Lambert + 0,75 sinus), comme chez les meches dont la forme
									// est l'enveloppe ; ligne d'avant : diffus = 0,5 lam + 0,5 kk
									const float32 diffus = 0.25f * lam + 0.75f * kk;
									const float32 th = NkCsDot(tgs, demi);
									const float32 sinus = math::NkSqrt(Borner(1.f - th * th, 0.f, 1.f));
									// (26/12, planche modele7 : taches noires) le reflet d'une meche (sinus^60, large
									// d'environ 1/racine(60) radian) moyenne sur des meches ecartees de s (s^2 = 2 (1 -
									// c)) : un lobe plus large, d'exposant 1 / (1/60 + s^2), plus bas d'autant (son
									// aire reste) ; c = 1 redonne 0,10 sinus^60. Ligne d'avant : reflet = 0,10 sinus^60
									// (0,3 + 0,7 lam)
									const float32 expo = 1.f / (1.f / 60.f + 2.f * (1.f - coh));
									// (26/12, banc_modele9 : H13 b 0,14 a 0,41 sur des cheveux que seul le reflet
									// eclaire) le reflet des meches ne depend pas de l'orientation de la forme (0,10
									// sinus^60 chez elles) : l'ombrage de forme y pese moins, 0,6 + 0,4 lam ; avant :
									// 0,3 + 0,7 lam
									const float32 reflet = 0.10f * math::NkSqrt(expo / 60.f) *
														   math::NkPow(sinus, expo) * (0.6f + 0.4f * lam);
									// (26/12, planche modele10 : l'interieur brille comme une surface dure ; critere
									// H18 ecrit avant) la forme opaque, sous le voile, prend l'ombrage des meches :
									// deux reflets decales le long de leur direction (la tangente penchee vers la
									// normale), l'un blanc (la surface), l'autre teinte par la couleur des meches (la
									// lumiere qui les traverse), faibles et larges. Le voile garde son reflet etroit ;
									// la contre-epreuve « plastique » garde l'ancien lobe (la ligne « reflet »
									// ci-dessus)
									float32 refletRgb[3] = {reflet, reflet, reflet};
									// (26/12, planche modele11 : les nattes avaient perdu leurs chevrons) les tubes
									// gardent le reflet etroit des meches tressees : l'ombrage doux ne vaut que pour la
									// coque
									if ((refletMoyen || voileMoyen) && !zoneTube) {
										const float32 ombre = refletLam1 > 0.f ? 1.f : 0.6f + 0.4f * lam;
										// (27/12 03h15, H24, NON RETENU a 03h40) le reflet des spires de la crepue ;
										// ligne essayee :
										//   float32 rm = refletSpires ? 0.10f * LireSpires(tableSpires, NkCsDot(tgs,
										//   demi)) * ombre
										//                             : 0.10f * LireReflet(tableReflet, coh,
										//                             NkCsDot(tgs, demi)) * ombre;
										float32 rm = 0.10f * LireReflet(tableReflet, coh, NkCsDot(tgs, demi)) * ombre;
										if (voileMoyen && partMoyenVoile < 1.f) // (19h20) le melange du voile
											rm = partMoyenVoile * rm + (1.f - partMoyenVoile) * 0.10f *
																		   math::NkPow(sinus, 60.f) *
																		   (0.6f + 0.4f * lam);
										refletRgb[0] = refletRgb[1] = refletRgb[2] = rm;
									} else if (ombrageMeches && !zoneTube) {
										const NkCsV3 tBlanc = NkCsNorme(tgs + n * 0.10f, tgs);
										const NkCsV3 tTeinte = NkCsNorme(tgs - n * 0.15f, tgs);
										const float32 hb = NkCsDot(tBlanc, demi), ht = NkCsDot(tTeinte, demi);
										const float32 sb =
											math::NkPow(math::NkSqrt(Borner(1.f - hb * hb, 0.f, 1.f)), 20.f);
										const float32 st =
											math::NkPow(math::NkSqrt(Borner(1.f - ht * ht, 0.f, 1.f)), 8.f);
										for (uint32 k = 0u; k < 3u; ++k)
											refletRgb[k] = (0.035f * sb + 0.05f * st * math::NkSqrt(coul[k])) *
														   (0.6f + 0.4f * lam);
									}
									for (uint32 k = 0u; k < 3u; ++k)
										acc[k] += (coul[k] * (0.22f + 0.78f * diffus) + refletRgb[k]) * poidsEch;
								}
							// les echantillons non couverts laissent voir ce qui etait la (fond, corps, forme deja
							// peinte)
							if (couvre <= 0.f)
								continue;
							const float32 nEch = (float32)(cote * cote);
							for (uint32 k = 0u; k < 3u; ++k)
								im.rgb[3u * i + k] = acc[k] / nEch + (1.f - couvre / nEch) * im.rgb[3u * i + k];
							// (26/12) le voile, semi-transparent, n'ecrit pas la profondeur (ses deux nappes se
							// superposent au bord, la forme et les particules restent derriere ou devant lui)
							if (couvre >= 0.5f * nEch && f.alpha.Size() == 0u)
								im.prof[i] = z;
						}
				}
			}

			/// (26/12, decision du coordinateur, garde H19) l'anticrenelage de la forme seule : la forme et son voile
			/// peints sur une image trois fois plus grande (une lecture de texture par pixel fin), puis reduits par la
			/// moyenne de chaque bloc 3 x 3. Le pixel fin du centre d'un bloc voit le point du centre du pixel
			/// d'origine, aux memes positions que les 3 x 3 lectures d'avant : l'interieur reste le meme, seul le bord
			/// devient progressif. Le corps garde son rendu d'origine (le fond des pixels fins est la couleur du pixel
			/// d'origine ; sa profondeur fine ne sert qu'a cacher la forme) ; un bloc que la forme n'a pas touche garde
			/// son pixel au bit, et les particules, peintes apres a la taille d'origine, lisent la profondeur du pixel
			/// fin du centre.
			void PeindreFormeAnticrenelee(Image &im, const Vue &v, const NkCsMaillage &corps, const FormeLue &forme,
										  const FormeLue *voile, float32 echelle, const float32 base[3],
										  const FormeLue *ailettes = nullptr) { // (27/12) les ailettes en dernier
				const uint32 S = 3u;
				Image fin;
				fin.Preparer(im.l * S, im.h * S);
				Vue vf = v;
				vf.decalage = v.decalage * (float32)S;
				PeindreCorps(fin, vf, corps, echelle * (float32)S);
				NkVector<float32> profCorps;
				profCorps.Resize(fin.prof.Size());
				for (usize i = 0u; i < fin.prof.Size(); ++i)
					profCorps[i] = fin.prof[i];
				for (uint32 y = 0u; y < fin.h; ++y)
					for (uint32 x = 0u; x < fin.l; ++x) {
						const usize i = (usize)y * fin.l + x, j = (usize)(y / S) * im.l + (x / S);
						for (uint32 k = 0u; k < 3u; ++k)
							fin.rgb[3u * i + k] = im.rgb[3u * j + k];
					}
				// (26/12, essai « tex2 », H19 de l'interieur) 2 x 2 lectures de texture par pixel fin (36 par pixel)
				// (vers 20h, NK_CS_MODELE_ESSAI retire : tex2 ne baissait H19 que d'environ 10 %) ligne d'avant :
				//   const uint32 ech = EssaiMot(env::GetEnvVar("NK_CS_MODELE_ESSAI"), "tex2") ? 2u : 1u;
				const uint32 ech = 1u;
				PeindreForme(fin, vf, forme, echelle * (float32)S, base, ech);
				if (voile)
					PeindreForme(fin, vf, *voile, echelle * (float32)S, base, ech);
				if (ailettes) // (27/12) comme le voile : semi-transparentes, sans ecrire la profondeur
					PeindreForme(fin, vf, *ailettes, echelle * (float32)S, base, ech);
				for (uint32 y = 0u; y < im.h; ++y)
					for (uint32 x = 0u; x < im.l; ++x) {
						const usize j = (usize)y * im.l + x;
						float32 acc[3] = {0.f, 0.f, 0.f};
						bool touche = false;
						for (uint32 sy = 0u; sy < S; ++sy)
							for (uint32 sx = 0u; sx < S; ++sx) {
								const usize i = (usize)(y * S + sy) * fin.l + (x * S + sx);
								for (uint32 k = 0u; k < 3u; ++k) {
									acc[k] += fin.rgb[3u * i + k];
									touche = touche || fin.rgb[3u * i + k] != im.rgb[3u * j + k];
								}
							}
						if (touche)
							for (uint32 k = 0u; k < 3u; ++k)
								im.rgb[3u * j + k] = acc[k] / (float32)(S * S);
						const usize c = (usize)(y * S + S / 2u) * fin.l + (x * S + S / 2u);
						if (fin.prof[c] != profCorps[c]) // la forme opaque a ecrit sa profondeur au centre du bloc
							im.prof[j] = fin.prof[c];
					}
			}

		} // namespace

		/// (25/12, lot 4) le corps commun des apercus : meches ou cartes (`mechesChemin`), et la forme modelisee
		/// (`formeChemin`, nullptr : aucune), peinte avant les meches (ses particules).
		static int32 ApercuCommun(const char *corpsChemin, const char *mechesChemin, const char *formeChemin,
								  const char *sortie, const char *vue, const char *tailleTexte) {
			NkCsMaillage corps;
			if (!corps.Charger(corpsChemin)) {
				NkPrintfOutput("[apercu] ECHEC : corps %s illisible\n", corpsChemin);
				return 2;
			}
			corps.Normales();
			Meches m;
			// (25/12, lot 2) un .obj a la place des meches : les cartes de --cartes et leur atlas
			Cartes cartes;
			const bool sontCartes = mechesChemin && FinitPar(mechesChemin, ".obj");
			if (sontCartes && !LireCartes(mechesChemin, cartes)) {
				NkPrintfOutput("[apercu] ECHEC : cartes %s ou leur atlas illisibles\n", mechesChemin);
				return 2;
			}
			if (!sontCartes && mechesChemin && !Egal(mechesChemin, "-") && !LireMeches(mechesChemin, m)) {
				NkPrintfOutput("[apercu] ECHEC : meches %s illisibles\n", mechesChemin);
				return 2;
			}
			// (25/12, lot 4) la forme modelisee, et sa couleur : la moyenne de celle de ses particules
			FormeLue forme;
			if (formeChemin && !LireForme(formeChemin, forme)) {
				NkPrintfOutput("[apercu] ECHEC : forme %s illisible\n", formeChemin);
				return 2;
			}
			// (26/12, decision du coordinateur) le voile de la forme, s'il existe : « <forme sans .obj>_voile.obj »,
			// son atlas et ses directions (lus par LireForme), sa couverture « _voile_alpha.pgm » ; sans couverture
			// lisible, pas de voile (il serait opaque)
			FormeLue voile, ailettes; // (27/12) et les ailettes de la crepue
			bool avecVoile = false, avecAilettes = false;
			if (formeChemin && FinitPar(formeChemin, ".obj")) {
				char baseV[512], cheminV[600];
				usize l = 0u;
				while (formeChemin[l] && l + 1u < sizeof(baseV)) {
					baseV[l] = formeChemin[l];
					++l;
				}
				baseV[l > 4u ? l - 4u : l] = 0;
				// (26/12, essai « forme_alpha ») l'opacite de la forme, « <forme sans .obj>_opacite.pgm »
				// (26/12 vers 20h) le DEFAUT ; ignoree sous les contre-epreuves « opaque » et « uni » (precision ecrite
				// avant le rejeu : la forme d'une couleur plate est aussi d'une opacite pleine, sinon la peau vue au
				// travers fait l'etendue de H17). Ligne d'avant :
				//   if (EssaiMot(env::GetEnvVar("NK_CS_MODELE_ESSAI"), "forme_alpha") && forme.A > 0u) {
				const char *mutationOp = env::GetEnvVar("NK_CS_MODELE_MUTATION");
				const bool sansOpacite = mutationOp && (Egal(mutationOp, "opaque") || Egal(mutationOp, "uni"));
				if (!sansOpacite && forme.A > 0u) {
					NkSnprintf(cheminV, sizeof(cheminV), "%s_opacite.pgm", baseV);
					uint32 co = 0u;
					if (!LirePnm(cheminV, '5', 1u, co, forme.opacite) || co != forme.A)
						forme.opacite.Clear();
				}
				NkSnprintf(cheminV, sizeof(cheminV), "%s_voile.obj", baseV);
				avecVoile = LireForme(cheminV, voile) && voile.tri.Size() > 0u && voile.A > 0u;
				if (avecVoile) {
					NkSnprintf(cheminV, sizeof(cheminV), "%s_voile_alpha.pgm", baseV);
					uint32 ca = 0u;
					avecVoile = LirePnm(cheminV, '5', 1u, ca, voile.alpha) && ca == voile.A;
				}
				// (26/12 23h30, H21 c) la couche de meches que le voile represente (23h36 : RETIRE, voir
				// FormeLue::corde) :
				//   if (avecVoile)
				//       voile.corde = RapportCouche(forme, voile);
				// (27/12 01h25, ESSAI corde, reprise sous NK_CS_APERCU_ESSAI_CORDE ; 01h50 : RETIRE, voir AireCoque)
				// (27/12, decision du coordinateur) les ailettes de la crepue, si elles existent : « <forme sans .obj>
				// _ailettes.obj », leur atlas (lu par LireForme) et leur couverture « _ailettes_alpha.pgm » ; sans
				// couverture lisible, pas d'ailettes (elles seraient des plaques opaques)
				NkSnprintf(cheminV, sizeof(cheminV), "%s_ailettes.obj", baseV);
				avecAilettes = LireForme(cheminV, ailettes) && ailettes.tri.Size() > 0u && ailettes.A > 0u;
				if (avecAilettes) {
					NkSnprintf(cheminV, sizeof(cheminV), "%s_ailettes_alpha.pgm", baseV);
					uint32 ca = 0u;
					avecAilettes = LirePnm(cheminV, '5', 1u, ca, ailettes.alpha) && ca == ailettes.A;
					ailettes.ailettes = true;
				}
			}
			float32 base[3] = {0.05f, 0.03f, 0.02f};
			if (m.n > 0u) {
				base[0] = base[1] = base[2] = 0.f;
				for (uint32 i = 0u; i < m.n; ++i)
					for (uint32 k = 0u; k < 3u; ++k)
						base[k] += m.attr[4u * (usize)i + 1u + k] / (float32)m.n;
			}
			int32 vues[3] = {0, 0, 0};
			uint32 nbVues = 1u;
			if (Egal(vue, "face"))
				vues[0] = 0;
			else if (Egal(vue, "profil"))
				vues[0] = 1;
			else if (Egal(vue, "dos"))
				vues[0] = 2;
			else if (Egal(vue, "trois")) {
				vues[0] = 0;
				vues[1] = 1;
				vues[2] = 2;
				nbVues = 3u;
			} else {
				NkPrintfOutput("[apercu] ECHEC : vue %s inconnue (face, profil, dos, trois)\n", vue);
				return 2;
			}
			const uint32 cote = LireEntier(tailleTexte, 512u);
			Image finale;
			finale.Preparer(cote * nbVues, cote);
			// (26/12, garde H19) le decalage d'un demi-pixel du banc du scintillement ; absent : aucun decalage
			float32 decalage = 0.f;
			{
				const char *dt = env::GetEnvVar("NK_CS_APERCU_DECALAGE");
				float64 x = 0.0;
				if (dt && *dt && geometry::text::Real(dt, x))
					decalage = (float32)x;
			}
			// (26/12, garde H19) la contre-epreuve « scintille » : l'apercu de la forme sans le rendu 3 x
			const char *mutationA = env::GetEnvVar("NK_CS_MODELE_MUTATION");
			const bool scintille = mutationA && Egal(mutationA, "scintille");
			for (uint32 k = 0u; k < nbVues; ++k) {
				Vue v = FaireVue(vues[k], corps);
				v.decalage = decalage;
				const float32 echelle = 0.5f * (float32)cote / v.demiHauteur; // pixels par metre
				Image im;
				im.Preparer(cote, cote);
				PeindreCorps(im, v, corps, echelle);
				// (26/12, decision du coordinateur, garde H19) la forme et son voile anticreneles (rendu 3 x, reduit) ;
				// la contre-epreuve « scintille » garde l'apercu d'avant, sans rendu 3 x (un echantillon au centre).
				// Lignes d'avant :
				//   if (formeChemin)
				//       PeindreForme(im, v, forme, echelle, base);
				//   if (avecVoile) // (26/12) par-dessus la forme, semi-transparent
				//       PeindreForme(im, v, voile, echelle, base);
				if (formeChemin && !scintille)
					PeindreFormeAnticrenelee(im, v, corps, forme, avecVoile ? &voile : nullptr, echelle, base,
											 avecAilettes ? &ailettes : nullptr);
				else if (formeChemin) {
					PeindreForme(im, v, forme, echelle, base, 3u);
					if (avecVoile) // (26/12) par-dessus la forme, semi-transparent
						PeindreForme(im, v, voile, echelle, base, 3u);
					if (avecAilettes) // (27/12) puis les ailettes
						PeindreForme(im, v, ailettes, echelle, base, 3u);
				}
				PeindreMeches(im, v, m, echelle);
				if (sontCartes)
					PeindreCartes(im, v, cartes, echelle);
				for (uint32 y = 0u; y < cote; ++y)
					for (uint32 x = 0u; x < cote; ++x)
						for (uint32 c = 0u; c < 3u; ++c)
							finale.rgb[3u * ((usize)y * finale.l + k * cote + x) + c] =
								im.rgb[3u * ((usize)y * cote + x) + c];
			}
			// 3. l'ecriture PPM (P6, sRGB)
			char entete[64];
			const int32 ne = NkSnprintf(entete, sizeof(entete), "P6\n%u %u\n255\n", finale.l, finale.h);
			NkVector<uint8> o;
			o.Resize((usize)ne + (usize)finale.l * finale.h * 3u);
			for (int32 i = 0; i < ne; ++i)
				o[(usize)i] = (uint8)entete[i];
			for (usize i = 0u; i < (usize)finale.l * finale.h * 3u; ++i)
				o[(usize)ne + i] = VersSrgb(finale.rgb[i]);
			NkFile f(sortie, NkFileMode::NK_FileMode_Write_Binary);
			if (!f.IsOpen() || f.Write(o.Data(), o.Size()) != o.Size()) {
				NkPrintfOutput("[apercu] ECHEC : %s non ecrit\n", sortie);
				return 2;
			}
			f.Close();
			NkPrintfOutput("[apercu] %s : %u x %u, %u meches, %u triangles du corps\n", sortie, finale.l, finale.h, m.n,
						   (uint32)(corps.tri.Size() / 3u));
			return 0;
		}

		int32 NkCsApercuCommande(const char *corpsChemin, const char *mechesChemin, const char *sortie, const char *vue,
								 const char *tailleTexte) {
			return ApercuCommun(corpsChemin, mechesChemin, nullptr, sortie, vue, tailleTexte);
		}

		int32 NkCsApercuModeleCommande(const char *corpsChemin, const char *formeChemin, const char *particules,
									   const char *sortie, const char *vue, const char *tailleTexte) {
			return ApercuCommun(corpsChemin, particules, formeChemin, sortie, vue, tailleTexte);
		}

	} // namespace studio
} // namespace nkentseu
