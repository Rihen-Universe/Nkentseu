// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsApercu.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'apercu des meches sur le processeur : voir NkCsApercu.h. Trois etapes par vue :
//   1. le corps en tampon de profondeur (projection orthographique cadree sur la tete) ;
//   2. les meches triees de l'arriere vers l'avant, chaque echantillon depose sur quatre pixels (poids bilineaires) ;
//   3. le passage en sRGB et l'ecriture PPM.
// -----------------------------------------------------------------------------
#include "NKCsCreateur/NkCsApercu.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsMeches.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoTexte.h"
#include "NKMath/NkFunctions.h"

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
			// (25/12) Le lecteur a ete deplace dans NkCsMeches.cpp (NkCsLireMeches, NkCsMechesLues) : les cartes (lot 2) lisent
			// le meme fichier, et deux lecteurs ne doivent pas diverger. Les noms locaux restent pour ne rien changer ici.
			using Meches = NkCsMechesLues;
			bool LireMeches(const char *chemin, Meches &m) { return NkCsLireMeches(chemin, m); }

			// ── la camera orthographique d'une vue ─────────────────────────────────────────────────────────────
			struct Vue {
				NkCsV3 droite, haut, versCamera; ///< le repere de l'ecran (versCamera : de la scene vers l'oeil)
				NkCsV3 centre;					 ///< le point de la scene au centre de l'image
				float32 demiHauteur = 0.f;		 ///< metres, la moitie de la hauteur cadree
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
				const float32 haut = corps.bmax.y + 0.04f;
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
				NkVector<float32> rgb;	 ///< lineaire
				NkVector<float32> prof;	 ///< profondeur vers la camera (plus grand = plus pres) ; -1e30 : vide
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
							if (NkCsDot(n, v.versCamera) < 0.f) // une face vue de dos (pli, interieur) : sa normale retournee
								n = n * -1.f;
							const float32 lam = Borner(NkCsDot(n, lumiere), 0.f, 1.f);
							const float32 e = 0.18f + 0.82f * lam;
							for (uint32 k = 0u; k < 3u; ++k)
								im.rgb[3u * i + k] = argile[k] * e;
						}
				}
			}

			/// Depose `a` (couverture) de la couleur `col` autour de (x, y), reparti sur quatre pixels ; teste la profondeur.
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
						// Kajiya et Kay : le diffus suit le sinus tangente-lumiere, le reflet le sinus tangente-demi-vecteur
						const float32 tl = NkCsDot(T, lumiere), th = NkCsDot(T, demi);
						const float32 diffus = math::NkSqrt(Borner(1.f - tl * tl, 0.f, 1.f));
						const float32 reflet = math::NkPow(math::NkSqrt(Borner(1.f - th * th, 0.f, 1.f)), 60.f);
						// la position le long de la meche : la racine plus sombre (ombre des voisines), la pointe effilee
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
				NkFile f(chemin, NkFileMode::NK_READ_BINARY);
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
				NkFile fe(chemin, NkFileMode::NK_READ_BINARY);
				if (!fe.IsOpen())
					return false;
				NkString t = fe.ReadAll();
				fe.Close();
				geometry::texte::Lignes L(t.Data(), t.Length());
				char j[geometry::texte::kJetons][geometry::texte::kTailleJeton];
				uint32 nj = 0u;
				while (L.Suivante(j, nj)) {
					if (nj < 3u || !geometry::texte::Egal(j[0], "vt"))
						continue;
					float64 u = 0.0, v = 0.0;
					if (!geometry::texte::Reel(j[1], u) || !geometry::texte::Reel(j[2], v))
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
				return LirePnm(chemins[0], '6', 3u, c.A, c.rgb) && LirePnm(chemins[1], '5', 1u, cA, c.alpha) && cA == c.A;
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
							const float32 vv = w0 * c.uv[2u * ia + 1u] + w1 * c.uv[2u * ib + 1u] + w2 * c.uv[2u * ic + 1u];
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

		} // namespace

		int32 NkCsApercuCommande(const char *corpsChemin, const char *mechesChemin, const char *sortie, const char *vue,
								 const char *tailleTexte) {
			NkCsMaillage corps;
			if (!corps.Charger(corpsChemin)) {
				NkPrintfSortie("[apercu] ECHEC : corps %s illisible\n", corpsChemin);
				return 2;
			}
			corps.Normales();
			Meches m;
			// (25/12, lot 2) un .obj a la place des meches : les cartes de --cartes et leur atlas
			Cartes cartes;
			const bool sontCartes = mechesChemin && FinitPar(mechesChemin, ".obj");
			if (sontCartes && !LireCartes(mechesChemin, cartes)) {
				NkPrintfSortie("[apercu] ECHEC : cartes %s ou leur atlas illisibles\n", mechesChemin);
				return 2;
			}
			if (!sontCartes && mechesChemin && !Egal(mechesChemin, "-") && !LireMeches(mechesChemin, m)) {
				NkPrintfSortie("[apercu] ECHEC : meches %s illisibles\n", mechesChemin);
				return 2;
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
				NkPrintfSortie("[apercu] ECHEC : vue %s inconnue (face, profil, dos, trois)\n", vue);
				return 2;
			}
			const uint32 cote = LireEntier(tailleTexte, 512u);
			Image finale;
			finale.Preparer(cote * nbVues, cote);
			for (uint32 k = 0u; k < nbVues; ++k) {
				const Vue v = FaireVue(vues[k], corps);
				const float32 echelle = 0.5f * (float32)cote / v.demiHauteur; // pixels par metre
				Image im;
				im.Preparer(cote, cote);
				PeindreCorps(im, v, corps, echelle);
				PeindreMeches(im, v, m, echelle);
				if (sontCartes)
					PeindreCartes(im, v, cartes, echelle);
				for (uint32 y = 0u; y < cote; ++y)
					for (uint32 x = 0u; x < cote; ++x)
						for (uint32 c = 0u; c < 3u; ++c)
							finale.rgb[3u * ((usize)y * finale.l + k * cote + x) + c] = im.rgb[3u * ((usize)y * cote + x) + c];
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
			NkFile f(sortie, NkFileMode::NK_WRITE_BINARY);
			if (!f.IsOpen() || f.Write(o.Data(), o.Size()) != o.Size()) {
				NkPrintfSortie("[apercu] ECHEC : %s non ecrit\n", sortie);
				return 2;
			}
			f.Close();
			NkPrintfSortie("[apercu] %s : %u x %u, %u meches, %u triangles du corps\n", sortie, finale.l, finale.h, m.n,
						   (uint32)(corps.tri.Size() / 3u));
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
