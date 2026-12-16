// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexRegard.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Regarder une matiere : ses mesures, ses mots, son image (voir NkTexRegard.h).

#include "NKTexture/NkTexRegard.h"

#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		namespace {
			constexpr int32 kCote = 128; ///< les mesures de motif et de couleur se font a cette taille

			struct Lab {
					float32 l = 0.f, a = 0.f, b = 0.f;
			};
			Lab VersLab(const float32 c[3]) {
				const float32 r = c[0] < 0.f ? 0.f : c[0], v = c[1] < 0.f ? 0.f : c[1], b = c[2] < 0.f ? 0.f : c[2];
				const float32 x = (0.4124f * r + 0.3576f * v + 0.1805f * b) / 0.9505f;
				const float32 y = 0.2126f * r + 0.7152f * v + 0.0722f * b;
				const float32 z = (0.0193f * r + 0.1192f * v + 0.9505f * b) / 1.089f;
				auto F = [](float32 t) { return t > 0.008856f ? math::NkCbrt(t) : 7.787f * t + 16.f / 116.f; };
				const float32 fx = F(x), fy = F(y), fz = F(z);
				return {116.f * fy - 16.f, 500.f * (fx - fy), 200.f * (fy - fz)};
			}
			float32 Ecart(const Lab &p, const Lab &q) {
				const float32 d = p.l - q.l, e = p.a - q.a, f = p.b - q.b;
				return math::NkSqrt(d * d + e * e + f * f);
			}
			/// L'image ramenee a kCote x kCote, en moyennant : un canal (gris) ou trois.
			void Reduire(const NkTexImage &im, NkVector<float32> &out, int32 canaux) {
				out.Resize((usize)(kCote * kCote * canaux), 0.f);
				for (int32 y = 0; y < kCote; ++y)
					for (int32 x = 0; x < kCote; ++x) {
						const int32 x0 = x * im.w / kCote, y0 = y * im.h / kCote;
						int32 x1 = (x + 1) * im.w / kCote, y1 = (y + 1) * im.h / kCote;
						x1 = x1 > x0 ? x1 : x0 + 1;
						y1 = y1 > y0 ? y1 : y0 + 1;
						for (int32 k = 0; k < canaux; ++k) {
							float32 s = 0.f;
							for (int32 j = y0; j < y1; ++j)
								for (int32 i = x0; i < x1; ++i)
									s += canaux == 1 ? im.Gris(i, j) : im.Canal(i, j, k);
							out[(usize)((y * kCote + x) * canaux + k)] = s / (float32)((x1 - x0) * (y1 - y0));
						}
					}
			}
			/// L'autocorrelation le long d'un axe : le premier vrai sommet apres la descente donne le pas du motif ;
			/// `grain` : le decalage ou l'image ne se ressemble plus qu'a moitie.
			int32 Pas(const NkVector<float32> &v, bool vertical, float32 &grain) {
				float64 moy = 0.0, var = 0.0;
				for (usize i = 0; i < v.Size(); ++i)
					moy += v[i];
				moy /= (float64)v.Size();
				for (usize i = 0; i < v.Size(); ++i)
					var += ((float64)v[i] - moy) * ((float64)v[i] - moy);
				grain = 0.f;
				if (var < 1e-9)
					return 0;
				float32 r[kCote / 2 + 2] = {};
				for (int32 d = 0; d <= kCote / 2 + 1; ++d) {
					float64 s = 0.0;
					for (int32 y = 0; y < kCote; ++y)
						for (int32 x = 0; x < kCote; ++x) {
							const int32 x2 = vertical ? x : (x + d) % kCote, y2 = vertical ? (y + d) % kCote : y;
							s += ((float64)v[(usize)(y * kCote + x)] - moy) * ((float64)v[(usize)(y2 * kCote + x2)] - moy);
						}
					r[d] = (float32)(s / var);
				}
				int32 bas = 0;
				for (int32 d = 1; d <= kCote / 2 && !bas; ++d) {
					if (grain == 0.f && r[d] < 0.5f)
						grain = (float32)(2 * d) / (float32)kCote;
					if (r[d] > r[d - 1] && r[d - 1] < 0.6f) // la descente est finie
						bas = d;
				}
				if (grain == 0.f)
					grain = 1.f;
				if (!bas)
					return 0;
				float32 haut = 0.f;
				for (int32 d = bas; d <= kCote / 2; ++d)
					haut = r[d] > haut ? r[d] : haut;
				if (haut < 0.3f || haut - r[bas - 1] < 0.15f)
					return 0;
				for (int32 d = bas; d <= kCote / 2; ++d) // le PREMIER sommet presque aussi haut que le meilleur
					if (r[d] > 0.85f * haut && r[d] >= r[d - 1] && r[d] >= r[d + 1])
						return (int32)((float32)kCote / (float32)d + 0.5f);
				return 0;
			}
			void Phrase(NkString &o, const char *format, ...) {
				char b[320];
				va_list a;
				va_start(a, format);
				NkVsnprintf(b, sizeof(b), format, a);
				va_end(a);
				o.Append(b);
			}
			const char *Clarte(float32 l) {
				return l < 14.f ? "très sombre" : l < 34.f ? "sombre" : l < 60.f ? "moyenne" : l < 80.f ? "claire" : "très claire";
			}
			const char *Surface(float32 r) {
				return r < 0.2f ? "très brillante" : r < 0.4f ? "brillante" : r < 0.6f ? "satinée" : r < 0.8f ? "plutôt mate" : "mate";
			}
			const char *Relief(float32 p) {
				return p < 0.015f ? "plat" : p < 0.07f ? "léger" : p < 0.2f ? "net" : "fort";
			}
		} // namespace

		NkString NkTexNomCouleur(const float32 lin[3]) {
			// les valeurs sont celles des commandes (NkTexLireCouleur) : un mot dit ici se relit tel quel
			static const char *const kNoms[][2] = {{"noir", "noir"}, {"blanc", "blanc"}, {"gris", "gris"}, {"gris_clair", "gris clair"}, {"gris_fonce", "gris foncé"}, {"rouge", "rouge"}, {"rouge_fonce", "rouge foncé"}, {"bordeaux", "bordeaux"}, {"brique", "rouge brique"}, {"rose", "rose"}, {"orange", "orange"}, {"rouille", "rouille"}, {"jaune", "jaune"}, {"ocre", "ocre"}, {"beige", "beige"}, {"creme", "crème"}, {"brun", "brun"}, {"brun_fonce", "brun foncé"}, {"brun_clair", "brun clair"}, {"vert", "vert"}, {"vert_fonce", "vert foncé"}, {"vert_clair", "vert clair"}, {"olive", "vert olive"}, {"turquoise", "turquoise"}, {"bleu", "bleu"}, {"bleu_clair", "bleu clair"}, {"bleu_nuit", "bleu nuit"}, {"bleu_canard", "bleu canard"}, {"violet", "violet"}, {"mauve", "mauve"}, {"aubergine", "aubergine"}, {"taupe", "taupe"}, {"saumon", "saumon"}};
			const Lab p = VersLab(lin);
			float32 mieux = 1e9f;
			const char *nom = "gris";
			for (const auto &k : kNoms) {
				float32 c[3];
				if (!NkTexLireCouleur(k[0], c))
					continue;
				const float32 d = Ecart(p, VersLab(c));
				if (d < mieux) {
					mieux = d;
					nom = k[1];
				}
			}
			return NkString(nom);
		}

		void NkTexMesurer(const NkTexCartes &c, NkTexMesures &m) {
			m = NkTexMesures();
			if (!c.couleur.Valide())
				return;
			NkVector<float32> rvb, l, h;
			Reduire(c.couleur, rvb, 3);
			const int32 n = kCote * kCote;
			NkVector<Lab> lab;
			lab.Resize((usize)n);
			l.Resize((usize)n, 0.f);
			float64 s = 0.0, s2 = 0.0, moyen[3] = {};
			for (int32 i = 0; i < n; ++i) {
				lab[(usize)i] = VersLab(&rvb[(usize)i * 3u]);
				l[(usize)i] = lab[(usize)i].l;
				s += l[(usize)i];
				s2 += (float64)l[(usize)i] * (float64)l[(usize)i];
				for (int32 k = 0; k < 3; ++k)
					moyen[k] += rvb[(usize)(i * 3 + k)];
			}
			m.clarte = (float32)(s / n);
			const float64 v = s2 / n - (s / n) * (s / n);
			m.contraste = (float32)math::NkSqrt(v > 0.0 ? v : 0.0);
			for (int32 k = 0; k < 3; ++k)
				m.moyen[k] = (float32)(moyen[k] / n);

			// Les dominantes : quatre groupes, partis de clartes reparties ; toujours les memes pour la meme image.
			constexpr int32 K = 4;
			Lab centre[K];
			float32 mn = 1e9f, mx = -1e9f;
			for (int32 i = 0; i < n; ++i) {
				mn = l[(usize)i] < mn ? l[(usize)i] : mn;
				mx = l[(usize)i] > mx ? l[(usize)i] : mx;
			}
			for (int32 k = 0; k < K; ++k) {
				const float32 voulue = mn + (mx - mn) * ((float32)k + 0.5f) / (float32)K;
				float32 mieux = 1e9f;
				for (int32 i = 0; i < n; i += 3)
					if (math::NkAbs(l[(usize)i] - voulue) < mieux) {
						mieux = math::NkAbs(l[(usize)i] - voulue);
						centre[k] = lab[(usize)i];
					}
			}
			float64 somme[K][3] = {};
			int32 compte[K] = {};
			for (int32 tour = 0; tour < 8; ++tour) {
				float64 sl[K][3] = {};
				for (int32 k = 0; k < K; ++k) {
					compte[k] = 0;
					somme[k][0] = somme[k][1] = somme[k][2] = 0.0;
				}
				for (int32 i = 0; i < n; ++i) {
					int32 q = 0;
					float32 mieux = 1e9f;
					for (int32 k = 0; k < K; ++k) {
						const float32 d = Ecart(lab[(usize)i], centre[k]);
						if (d < mieux) {
							mieux = d;
							q = k;
						}
					}
					++compte[q];
					sl[q][0] += lab[(usize)i].l;
					sl[q][1] += lab[(usize)i].a;
					sl[q][2] += lab[(usize)i].b;
					for (int32 k = 0; k < 3; ++k)
						somme[q][k] += rvb[(usize)(i * 3 + k)];
				}
				for (int32 k = 0; k < K; ++k)
					if (compte[k])
						centre[k] = {(float32)(sl[k][0] / compte[k]), (float32)(sl[k][1] / compte[k]), (float32)(sl[k][2] / compte[k])};
			}
			for (int32 k = 0; k < K; ++k) // deux groupes que l'oeil confond n'en font qu'un
				for (int32 q = k + 1; q < K; ++q)
					if (compte[k] && compte[q] && Ecart(centre[k], centre[q]) < 9.f) {
						for (int32 i = 0; i < 3; ++i)
							somme[k][i] += somme[q][i];
						compte[k] += compte[q];
						compte[q] = 0;
					}
			for (int32 tour = 0; tour < K; ++tour) {
				int32 q = -1;
				for (int32 k = 0; k < K; ++k)
					if (compte[k] && (q < 0 || compte[k] > compte[q]))
						q = k;
				if (q < 0 || (float32)compte[q] < 0.03f * (float32)n)
					break;
				NkTexDominante d;
				for (int32 i = 0; i < 3; ++i)
					d.lin[i] = (float32)(somme[q][i] / compte[q]);
				d.part = (float32)compte[q] / (float32)n;
				m.couleurs.PushBack(d);
				compte[q] = 0;
			}

			// La surface et le relief, sur les cartes entieres
			const int32 N = c.orm.w * c.orm.h;
			float64 r = 0.0, r2 = 0.0, me = 0.0, pe = 0.0;
			for (int32 i = 0; i < N; ++i) {
				const float32 q = c.orm.px[(usize)(i * 3 + 1)];
				r += q;
				r2 += (float64)q * (float64)q;
				me += c.orm.px[(usize)(i * 3 + 2)];
			}
			for (int32 i = 0; i < c.normale.w * c.normale.h; ++i) {
				const float32 nx = c.normale.px[(usize)(i * 3)] * 2.f - 1.f, ny = c.normale.px[(usize)(i * 3 + 1)] * 2.f - 1.f;
				pe += math::NkSqrt(nx * nx + ny * ny);
			}
			if (N > 0) {
				m.rugosite = (float32)(r / N);
				const float64 vr = r2 / N - (r / N) * (r / N);
				m.rugositeEcart = (float32)math::NkSqrt(vr > 0.0 ? vr : 0.0);
				m.metal = (float32)(me / N);
			}
			if (c.normale.Valide())
				m.pente = (float32)(pe / (float64)(c.normale.w * c.normale.h));

			// Le motif : sur la clarte ; sur la hauteur quand la couleur est unie
			float32 gx = 0.f, gy = 0.f;
			if (m.contraste >= 1.f) {
				m.motifsX = Pas(l, false, gx);
				m.motifsY = Pas(l, true, gy);
			}
			if (!m.motifsX && !m.motifsY && m.pente > 0.015f && c.hauteur.Valide()) {
				float32 hx = 0.f, hy = 0.f;
				Reduire(c.hauteur, h, 1);
				m.motifsX = Pas(h, false, hx);
				m.motifsY = Pas(h, true, hy);
				gx = gx > 0.f ? gx : hx;
				gy = gy > 0.f ? gy : hy;
			}
			m.grain = gx < gy || gy == 0.f ? gx : gy;
			m.raccord = NkTexRaccord(c.couleur);
		}

		void NkTexDireMesures(const NkTexMesures &m, NkString &o) {
			o.Append("Couleurs : ");
			for (usize i = 0; i < m.couleurs.Size(); ++i)
				Phrase(o, "%s%s %s (%d %%)", i ? ", " : "", NkTexNomCouleur(m.couleurs[i].lin).CStr(), NkTexEcrireCouleur(m.couleurs[i].lin).CStr(), (int)(m.couleurs[i].part * 100.f + 0.5f));
			Phrase(o, ". Clarté %s (%d sur 100), contraste %s.", Clarte(m.clarte), (int)(m.clarte + 0.5f), m.contraste < 1.5f ? "nul : une couleur unie" : m.contraste < 5.f ? "faible" : m.contraste < 14.f ? "moyen" : "fort");
			if (m.motifsX > 1 && m.motifsY > 1)
				Phrase(o, " Motif : environ %d éléments sur la largeur, %d sur la hauteur.", (int)m.motifsX, (int)m.motifsY);
			else if (m.motifsX > 1 || m.motifsY > 1)
				Phrase(o, " Motif : des bandes, environ %d sur la %s.", (int)(m.motifsX > 1 ? m.motifsX : m.motifsY), m.motifsX > 1 ? "largeur" : "hauteur");
			else if (m.contraste >= 1.5f)
				Phrase(o, " Motif : sans pas régulier, des taches %s (%d %% de la largeur).", m.grain < 0.04f ? "très fines" : m.grain < 0.1f ? "fines" : m.grain < 0.25f ? "moyennes" : "larges", (int)(m.grain * 100.f + 0.5f));
			Phrase(o, " Surface %s (rugosité %.2f%s)%s.", Surface(m.rugosite), (double)m.rugosite, m.rugositeEcart > 0.12f ? ", très variable d'un endroit à l'autre" : "", m.metal > 0.6f ? ", en métal" : m.metal > 0.1f ? ", en partie métallique" : "");
			Phrase(o, " Relief %s.%s", Relief(m.pente), m.raccord < 2.f ? " Pas de couture." : " ATTENTION : une couture se voit au bord de la tuile.");
		}

		float32 NkTexDireChangement(const NkTexCartes &avant, const NkTexMesures &ma, const NkTexCartes &apres, const NkTexMesures &mp, NkString &o) {
			NkVector<float32> a, b;
			Reduire(avant.couleur, a, 3);
			Reduire(apres.couleur, b, 3);
			int32 change = 0;
			Lab da, db;
			const float32 n = (float32)(kCote * kCote);
			for (int32 i = 0; i < kCote * kCote; ++i) {
				const Lab p = VersLab(&a[(usize)i * 3u]), q = VersLab(&b[(usize)i * 3u]);
				change += Ecart(p, q) > 4.f ? 1 : 0;
				da = {da.l + p.l / n, da.a + p.a / n, da.b + p.b / n};
				db = {db.l + q.l / n, db.a + q.a / n, db.b + q.b / n};
			}
			const float32 part = (float32)change / n;
			NkString dits;
			auto Dit = [&](const char *t) {
				dits.Append(dits.Empty() ? "" : ", ");
				dits.Append(t);
			};
			const float32 dl = db.l - da.l, dA = db.a - da.a, dB = db.b - da.b;
			if (math::NkAbs(dl) > 2.f)
				Dit(dl > 0.f ? (dl > 12.f ? "bien plus claire" : "plus claire") : (dl < -12.f ? "bien plus sombre" : "plus sombre"));
			if (dA > 3.f)
				Dit("plus rouge");
			if (dA < -3.f)
				Dit("plus verte");
			if (dB > 4.f)
				Dit("plus jaune, plus chaude");
			if (dB < -4.f)
				Dit("plus bleue, plus froide");
			if (math::NkAbs(mp.contraste - ma.contraste) > 2.f)
				Dit(mp.contraste > ma.contraste ? "plus contrastée" : "plus unie");
			if (math::NkAbs(mp.rugosite - ma.rugosite) > 0.03f)
				Dit(mp.rugosite > ma.rugosite ? "plus mate" : "plus brillante");
			if (math::NkAbs(mp.metal - ma.metal) > 0.05f)
				Dit(mp.metal > ma.metal ? "plus métallique" : "moins métallique");
			if (mp.pente > ma.pente * 1.15f + 0.004f)
				Dit("plus de relief");
			if (ma.pente > mp.pente * 1.15f + 0.004f)
				Dit("moins de relief");
			const int32 xa = ma.motifsX > ma.motifsY ? ma.motifsX : ma.motifsY, xb = mp.motifsX > mp.motifsY ? mp.motifsX : mp.motifsY;
			if (xa > 1 && xb > 1 && (xb * 4 > xa * 5 || xa * 4 > xb * 5))
				Dit(xb > xa ? "motif plus petit" : "motif plus gros");
			if (part < 0.005f && dits.Empty())
				o.Append("rien de visible n'a changé");
			else {
				Phrase(o, "%d %% de l'image a changé", (int)(part * 100.f + 0.5f));
				if (!dits.Empty()) {
					o.Append(" : ");
					o.Append(dits);
				}
			}
			o.Append(".");
			return part;
		}

		bool NkTexPlanche(const NkTexCartes &c, const NkTexCartes *avant, int32 cote, NkTexImage &out) {
			const NkTexCartes *rangs[2] = {avant ? avant : &c, &c};
			const int32 rangees = avant ? 2 : 1;
			out.Creer(cote * 2 + 4, cote * rangees + (rangees - 1) * 4, 3);
			for (usize i = 0; i < out.px.Size(); ++i)
				out.px[i] = 1.f;
			for (int32 r = 0; r < rangees; ++r) {
				NkTexImage boule, plat;
				if (!NkTexBoule(*rangs[r], cote, 3.f, boule) || !NkTexRepete(rangs[r]->couleur, cote, 1, plat))
					return false;
				for (int32 y = 0; y < cote; ++y)
					for (int32 x = 0; x < cote * 2; ++x)
						for (int32 k = 0; k < 3; ++k) {
							const float32 v = x < cote ? plat.Canal(x, y, k) : boule.Canal(x - cote, y, k);
							out.px[(usize)(((y + r * (cote + 4)) * out.w + x + (x < cote ? 0 : 4)) * 3 + k)] = NkTexVersSRGB(v < 0.f ? 0.f : v > 1.f ? 1.f : v);
						}
			}
			return true;
		}

		bool NkTexPngBase64(const NkTexImage &im, NkString &out) {
			out = NkString();
			if (!im.Valide())
				return false;
			NkImage o = NkImage::Create((uint32)im.w, (uint32)im.h, 4, 0u);
			if (!o.IsValid())
				return false;
			for (int32 y = 0; y < im.h; ++y) {
				uint8 *l = o.RowPtr(y);
				for (int32 x = 0; x < im.w; ++x) {
					for (int32 k = 0; k < 3; ++k) {
						const float32 v = im.Canal(x, y, k);
						l[x * 4 + k] = (uint8)(int32)((v < 0.f ? 0.f : v > 1.f ? 1.f : v) * 255.f + 0.5f);
					}
					l[x * 4 + 3] = 255;
				}
			}
			uint8 *octets = nullptr;
			usize taille = 0;
			if (!o.EncodePNG(octets, taille) || !octets)
				return false;
			out = encoding::base64::NkEncode(octets, taille);
			memory::NkFree(octets);
			return !out.Empty();
		}

	} // namespace textures
} // namespace nkentseu
