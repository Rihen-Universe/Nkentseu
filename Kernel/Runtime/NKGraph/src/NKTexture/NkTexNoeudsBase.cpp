// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexNoeudsBase.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES ELEMENTS DE BASE (16/12/2026, Rodolf : « des element de tel sorte que en modifant les paramettre on aboutis a ca ») :
// peu de noeuds, tres reglables, qui menent a presque tous les motifs. Les motifs prets restent a cote.
// Un SEMEUR pose des elements ; pour chacun il tire une place, une taille, un angle, et il lit les images branchees sur ses
// reglages au CENTRE de l'element (Vue::Au). Ses sorties : le masque, la hauteur, un gris par element, et la position
// DANS l'element (en largeur, en hauteur), avec quoi un autre noeud peut dessiner a l'interieur.
// Regles du fichier : voir NkTexInterne.h.

#include "NKTexture/NkTexInterne.h"

namespace nkentseu {
	namespace textures {

		using namespace texcalcul;

		namespace {
			using G = NkTexGenre;
			constexpr float32 kTour = 2.f * kPi;

			// ── CE QUE LES SEMEURS PARTAGENT ───────────────────────────────────────────
			enum Forme { NK_BOMBE = 0, NK_DISQUE, NK_CARRE, NK_PAVE, NK_FUSEAU };
			/// Les formes qu'un semeur sait poser sans rien recevoir. (x, y) de -1 a 1.
			float32 Toute(int32 forme, float32 x, float32 y) {
				const float32 ax = Absolu(x), ay = Absolu(y), d = x * x + y * y;
				switch (forme) {
					case NK_DISQUE: return d < 1.f ? 1.f : 0.f;
					case NK_CARRE: return 1.f;
					case NK_PAVE: { // un coussin : le dessus plat, les bords arrondis
						const float32 q = Borne((1.f - (ax > ay ? ax : ay)) * 4.f, 0.f, 1.f);
						return math::NkSqrt(q * (2.f - q));
					}
					case NK_FUSEAU: {
						const float32 w = 1.f - y * y, q = w > 0.001f ? x / w : 2.f;
						return q * q < 1.f ? math::NkSqrt((1.f - q * q) * w) : 0.f;
					}
					default: return d < 1.f ? math::NkSqrt(1.f - d) : 0.f;
				}
			}
			struct Element {
					float32 cx = 0.f, cy = 0.f;	  ///< son centre, en tuiles (non replie)
					float32 w = 0.f, h = 0.f;	  ///< sa largeur et sa hauteur, en tuiles
					float32 angle = 0.f;		  ///< en radians
					float32 identite = 0.f, haut = 1.f, ordre = 0.f;
					int32 entree = -1; ///< l'image a poser, ou -1 : la forme du noeud
			};
			enum Empiler { NK_HAUT = 0, NK_HASARD, NK_RANGEE, NK_AJOUTER };
			/// Pose un element en (u, v) et garde celui du dessus. `s` : hauteur (la vignette du noeud), masque, identite, position x, position y.
			void Poser(const Vue &e, const Element &m, float32 u, float32 v, int32 forme, int32 empiler, float32 pencher, float32 *s, float32 &ordre) {
				if (m.w <= 1e-5f || m.h <= 1e-5f)
					return;
				const float32 dx = u - m.cx, dy = v - m.cy, c = math::NkCos(m.angle), z = math::NkSin(m.angle);
				const float32 x = 2.f * (dx * c + dy * z) / m.w, y = 2.f * (dy * c - dx * z) / m.h;
				if (x <= -1.f || x >= 1.f || y <= -1.f || y >= 1.f)
					return;
				const float32 q = m.entree < 0 ? Toute(forme, x, y) : Borne(e.LireGris((uint32)m.entree, 0.5f + 0.5f * x, 0.5f + 0.5f * y), 0.f, 1.f);
				if (q <= 0.004f)
					return;
				const float32 h = q * m.haut * (1.f + pencher * y) / (1.f + Absolu(pencher)), o = empiler == NK_HASARD || empiler == NK_RANGEE ? m.ordre : h;
				const float32 plein = Marche(0.f, 0.1f, q);
				if (empiler == NK_AJOUTER)
					s[0] = Borne(s[0] + h, 0.f, 1.f);
				s[1] = plein > s[1] ? plein : s[1];
				if (o <= ordre)
					return;
				ordre = o;
				if (empiler != NK_AJOUTER)
					s[0] = h;
				s[2] = m.identite;
				s[3] = 0.5f + 0.5f * x;
				s[4] = 0.5f + 0.5f * y;
			}
			/// Les images branchees parmi les trois premieres entrees.
			int32 Branchees(const Vue &e, int32 *rang) {
				int32 n = 0;
				for (int32 k = 0; k < 3; ++k)
					if (e.in[k])
						rang[n++] = k;
				return n;
			}

			bool Semeur(const Vue &e, float32, NkTexImage *o, NkString &) {
				enum { COL, RAN, DEC, DEC_A, ESP, ESP_A, TAI, TAI_A, LAR, HAU, PRO_A, ROT, ROT_A, ALT, DES, PRE, REL_A, PEN, FOR, CHO, EMP, GRA };
				const int32 C = e.Entier(COL), R = e.Entier(RAN), forme = e.Entier(FOR), choix = e.Entier(CHO), emp = e.Entier(EMP);
				const uint32 g = e.Graine(GRA);
				int32 rang[3] = {};
				const int32 nb = Branchees(e, rang);
				// jusqu'ou un element deborde de sa case : on ne cherche que la
				const float32 wm = e.AuPlus(TAI) * e.AuPlus(LAR) * (1.f + 0.5f * e.AuPlus(PRO_A)) / (float32)C, hm = e.AuPlus(TAI) * e.AuPlus(HAU) * (1.f + 0.5f * e.AuPlus(PRO_A)) / (float32)R;
				const float32 bouge = 0.5f * e.AuPlus(DES), loin = 0.5f * math::NkSqrt(wm * wm + hm * hm);
				const bool droit = e.AuPlus(ROT) == 0.f && !e.pim[ROT] && e.AuPlus(ROT_A) == 0.f && e.r[ALT] == 0.f && !e.pim[ALT];
				const int32 kx = (int32)Borne((droit ? 0.5f * wm : loin) * (float32)C + bouge + 0.5f, 0.f, 6.f), ky = (int32)Borne((droit ? 0.5f * hm : loin) * (float32)R + bouge + 0.5f, 0.f, 6.f);
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 ordre = -1e30f;
					const int32 j0 = Plancher(v * (float32)R);
					for (int32 j = j0 - ky; j <= j0 + ky; ++j) {
						const int32 b = Mod(j, R);
						const float32 rang_v = ((float32)j + 0.5f) / (float32)R, dec = e.Au(DEC, 0.5f, rang_v) * (float32)(b & 1) + e.Au(DEC_A, 0.5f, rang_v) * Alea(b, 3, g + 1u);
						const int32 i0 = Plancher(u * (float32)C - dec);
						for (int32 i = i0 - kx; i <= i0 + kx; ++i) {
							const int32 a = Mod(i, C);
							Element m;
							m.cx = ((float32)i + 0.5f + dec) / (float32)C;
							m.cy = rang_v;
							if (Alea(a, b, g + 2u) >= e.Au(PRE, m.cx, m.cy))
								continue;
							const float32 px = m.cx, py = m.cy; // les images se lisent a sa place sur la grille
							const float32 t = e.Au(TAI, px, py) * (1.f - e.Au(TAI_A, px, py) * Alea(a, b, g + 3u));
							const float32 q = e.Au(PRO_A, px, py) * (Alea(a, b, g + 4u) - 0.5f), jeu = e.Au(ESP, px, py) * (1.f + e.Au(ESP_A, px, py) * (2.f * Alea(a, b, g + 5u) - 1.f));
							m.w = t * e.Au(LAR, px, py) * (1.f + q) / (float32)C - jeu;
							m.h = t * e.Au(HAU, px, py) * (1.f - q) / (float32)R - jeu;
							m.angle = kPi / 180.f * (e.Au(ROT, px, py) + e.Au(ROT_A, px, py) * (2.f * Alea(a, b, g + 6u) - 1.f) + e.Au(ALT, px, py) * (float32)((a + b) & 1));
							const float32 des = e.Au(DES, px, py);
							m.cx += des * (Alea(a, b, g + 7u) - 0.5f) / (float32)C;
							m.cy += des * (Alea(a, b, g + 8u) - 0.5f) / (float32)R;
							m.identite = Alea(a, b, g);
							m.haut = 1.f - e.Au(REL_A, px, py) * Alea(a, b, g + 9u);
							m.ordre = emp == NK_RANGEE ? 1e-3f * (float32)i - (float32)j : Alea(a, b, g + 10u); // celle du haut couvre celle du bas
							if (nb) {
								const int32 qui = choix == 1 ? a : choix == 2 ? b : choix == 3 ? a + b : (int32)(Alea(a, b, g + 11u) * (float32)nb);
								m.entree = rang[qui % nb];
							}
							Poser(e, m, u, v, forme, emp, e.Au(PEN, px, py), s, ordre);
						}
					}
				});
				return true;
			}

			bool SemeurCercle(const Vue &e, float32, NkTexImage *o, NkString &) {
				enum { NOM, ANN, RAY, TAI, TAI_A, LAR, HAU, ROT, ROT_A, SUI, DEC, PRE, REP, FOR, EMP, GRA };
				const int32 N = e.Entier(NOM), A = e.Entier(ANN), rep = e.Entier(REP), forme = e.Entier(FOR), emp = e.Entier(EMP);
				const uint32 g = e.Graine(GRA);
				const bool suivre = e.Entier(SUI) == 0;
				int32 rang[3] = {};
				const int32 nb = Branchees(e, rang);
				const float32 wm = e.AuPlus(TAI) * e.AuPlus(LAR), hm = e.AuPlus(TAI) * e.AuPlus(HAU), loin = 0.5f * math::NkSqrt(wm * wm + hm * hm);
				const int32 bord = e.AuPlus(RAY) + loin > 0.5f ? 1 : 0; // elle deborde de sa case : ses voisines aussi
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 ordre = -1e30f;
					const float32 x = u * (float32)rep, y = v * (float32)rep;
					const int32 x0 = Plancher(x), y0 = Plancher(y);
					for (int32 j = y0 - bord; j <= y0 + bord; ++j)
						for (int32 i = x0 - bord; i <= x0 + bord; ++i) {
							const int32 ca = Mod(i, rep), cb = Mod(j, rep);
							const float32 ox = (float32)i + 0.5f, oy = (float32)j + 0.5f, dx = x - ox, dy = y - oy;
							const float32 d = math::NkSqrt(dx * dx + dy * dy), tour = math::NkAtan2(dx, -dy) / kTour * (float32)N;
							for (int32 r = 0; r < A; ++r) {
								const float32 ray = e.Au(RAY, ox / (float32)rep, oy / (float32)rep) * (float32)(r + 1) / (float32)A, dec = e.Au(DEC, ox / (float32)rep, oy / (float32)rep) * (float32)r;
								if (Absolu(d - ray) > loin)
									continue;
								// les voisins d'angle qui peuvent toucher ce point
								int32 k = ray > loin ? (int32)(loin / ray * 1.6f / kTour * (float32)N) + 1 : N;
								k = 2 * k + 1 > N ? N / 2 : k;
								const int32 n0 = Plancher(tour - dec + 0.5f), n1 = n0 - k, n2 = 2 * k + 1 > N ? n1 + N - 1 : n0 + k;
								for (int32 n = n1; n <= n2; ++n) {
									const int32 a = ModVrai(n, N) + 101 * ca, b = r + 37 * cb;
									const float32 t = kTour * ((float32)n + dec) / (float32)N;
									Element m;
									m.cx = ox + ray * math::NkSin(t);
									m.cy = oy - ray * math::NkCos(t);
									const float32 px = m.cx / (float32)rep, py = m.cy / (float32)rep;
									if (Alea(a, b, g + 2u) >= e.Au(PRE, px, py))
										continue;
									const float32 q = e.Au(TAI, px, py) * (1.f - e.Au(TAI_A, px, py) * Alea(a, b, g + 3u));
									m.w = q * e.Au(LAR, px, py);
									m.h = q * e.Au(HAU, px, py);
									m.angle = (suivre ? t : 0.f) + kPi / 180.f * (e.Au(ROT, px, py) + e.Au(ROT_A, px, py) * (2.f * Alea(a, b, g + 6u) - 1.f));
									m.identite = Alea(a, b, g);
									m.ordre = emp == NK_RANGEE ? -(float32)r : Alea(a, b, g + 10u);
									if (nb)
										m.entree = rang[(r + ModVrai(n, N)) % nb];
									Poser(e, m, x, y, forme, emp, 0.f, s, ordre);
								}
							}
						}
				});
				return true;
			}

			bool SemeurTrait(const Vue &e, float32, NkTexImage *o, NkString &) {
				enum { LIG, NOM, TRA, AMP, FOI, DEP, TAI, TAI_A, LAR, HAU, ROT, ROT_A, SUI, PRE, FOR, EMP, GRA };
				const int32 L = e.Entier(LIG), N = e.Entier(NOM), trait = e.Entier(TRA), forme = e.Entier(FOR), emp = e.Entier(EMP), fois = e.Entier(FOI);
				const uint32 g = e.Graine(GRA);
				const bool suivre = e.Entier(SUI) == 0;
				const float32 ampPlus = trait == 1 ? 0.f : e.AuPlus(AMP); // vague, droit, zigzag
				int32 rang[3] = {};
				const int32 nb = Branchees(e, rang);
				const float32 wm = e.AuPlus(TAI) * e.AuPlus(LAR), hm = e.AuPlus(TAI) * e.AuPlus(HAU), loin = 0.5f * math::NkSqrt(wm * wm + hm * hm);
				const int32 kx = (int32)(loin * (float32)N) + 1, ky = (int32)((loin + ampPlus) * (float32)L + 0.5f);
				auto Trait = [&](float32 t) { // de -1 a 1 : la vague, ou le zigzag
					return trait == 0 ? math::NkSin(kTour * t) : 4.f * Absolu(Frac(t - 0.25f) - 0.5f) - 1.f;
				};
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 ordre = -1e30f;
					const int32 j0 = Plancher(v * (float32)L), i0 = Plancher(u * (float32)N);
					for (int32 j = j0 - ky; j <= j0 + ky; ++j)
						for (int32 i = i0 - kx; i <= i0 + kx; ++i) {
							const int32 a = Mod(i, N), b = Mod(j, L);
							Element m;
							m.cx = ((float32)i + 0.5f) / (float32)N;
							const float32 ligne = ((float32)j + 0.5f) / (float32)L, amp = trait == 1 ? 0.f : e.Au(AMP, m.cx, ligne); // lus sur la ligne au repos
							const float32 t = (float32)fois * m.cx + e.Au(DEP, 0.5f, ligne) * (float32)b;
							m.cy = ligne + amp * Trait(t);
							if (Absolu(v - m.cy) > loin || Alea(a, b, g + 2u) >= e.Au(PRE, m.cx, m.cy))
								continue;
							const float32 px = m.cx, py = m.cy, q = e.Au(TAI, px, py) * (1.f - e.Au(TAI_A, px, py) * Alea(a, b, g + 3u));
							m.w = q * e.Au(LAR, px, py);
							m.h = q * e.Au(HAU, px, py);
							const float32 pente = amp * (Trait(t + 0.01f * (float32)fois) - Trait(t - 0.01f * (float32)fois)) / 0.02f;
							m.angle = (suivre ? math::NkAtan2(pente, 1.f) : 0.f) + kPi / 180.f * (e.Au(ROT, px, py) + e.Au(ROT_A, px, py) * (2.f * Alea(a, b, g + 6u) - 1.f));
							m.identite = Alea(a, b, g);
							m.ordre = emp == NK_RANGEE ? (float32)i : Alea(a, b, g + 10u);
							if (nb)
								m.entree = rang[a % nb];
							Poser(e, m, u, v, forme, emp, 0.f, s, ordre);
						}
				});
				return true;
			}

			/// SANS GRILLE : on lance les elements un a un, du plus gros au plus petit, et on garde ceux qui ne touchent personne.
			/// Tout se decide en fractions de tuile : le meme semis a toutes les tailles.
			bool SemeurLibre(const Vue &e, float32, NkTexImage *o, NkString &) {
				enum { NOM, TAI, PET, ESP, REC, LAR, HAU, ROT, ROT_A, PRE, REL_A, PEN, FOR, EMP, GRA };
				const int32 N = e.Entier(NOM), forme = e.Entier(FOR), emp = e.Entier(EMP);
				const uint32 g = e.Graine(GRA);
				int32 rang[3] = {};
				const int32 nb = Branchees(e, rang);
				NkVector<Element> el;
				NkVector<float32> ray; // le rayon qu'il defend
				el.Reserve((usize)N);
				ray.Reserve((usize)N);
				int32 lance = 0;
				for (int32 n = 0; n < N; ++n)
					for (int32 essai = 0; essai < 30; ++essai) {
						const int32 k = lance++;
						Element m;
						m.cx = Alea(k, 1, g);
						m.cy = Alea(k, 2, g);
						const float32 px = m.cx, py = m.cy;
						if (Alea(k, 3, g) >= e.Au(PRE, px, py))
							continue;
						const float32 t = e.Au(TAI, px, py) * (1.f - 0.95f * e.Au(PET, px, py) * math::NkSqrt((float32)n / (float32)N));
						m.w = t * e.Au(LAR, px, py);
						m.h = t * e.Au(HAU, px, py);
						const float32 grand = m.w > m.h ? m.w : m.h;
						const bool coins = !nb && (forme == NK_CARRE || forme == NK_PAVE);
						const float32 r = 0.5f * (coins ? math::NkSqrt(m.w * m.w + m.h * m.h) : grand), part = 1.f - e.Au(REC, px, py), jeu = e.Au(ESP, px, py);
						bool libre = true;
						for (usize q = 0; libre && q < el.Size(); ++q) { // la tuile suivante compte
							const float32 dx = Absolu(m.cx - el[q].cx), dy = Absolu(m.cy - el[q].cy), x = dx > 0.5f ? 1.f - dx : dx, y = dy > 0.5f ? 1.f - dy : dy, d = (r + ray[q]) * part + jeu;
							libre = x * x + y * y >= d * d;
						}
						if (!libre)
							continue;
						m.angle = kPi / 180.f * (e.Au(ROT, px, py) + e.Au(ROT_A, px, py) * (2.f * Alea(k, 4, g) - 1.f));
						m.identite = Alea(k, 5, g);
						m.haut = 1.f - e.Au(REL_A, px, py) * Alea(k, 6, g);
						m.ordre = emp == NK_RANGEE ? -m.cy : Alea(k, 7, g);
						if (nb)
							m.entree = rang[(int32)(Alea(k, 8, g) * (float32)nb) % nb];
						el.PushBack(m);
						ray.PushBack(r);
						break;
					}
				// par case, ceux qui peuvent la toucher
				constexpr int32 K = 32;
				auto Cases = [&](const Element &m, const auto &f) {
					const float32 r = 0.5f * math::NkSqrt(m.w * m.w + m.h * m.h);
					const int32 x0 = Plancher((m.cx - r) * (float32)K), y0 = Plancher((m.cy - r) * (float32)K);
					int32 x1 = Plancher((m.cx + r) * (float32)K), y1 = Plancher((m.cy + r) * (float32)K);
					x1 = x1 > x0 + K - 1 ? x0 + K - 1 : x1;
					y1 = y1 > y0 + K - 1 ? y0 + K - 1 : y1;
					for (int32 j = y0; j <= y1; ++j)
						for (int32 i = x0; i <= x1; ++i)
							f((usize)(ModVrai(j, K) * K + ModVrai(i, K)));
				};
				NkVector<int32> debut, liste;
				debut.Resize((usize)(K * K + 1), 0);
				for (usize q = 0; q < el.Size(); ++q)
					Cases(el[q], [&](usize c) { ++debut[c + 1u]; });
				for (usize c = 0; c < (usize)(K * K); ++c)
					debut[c + 1u] += debut[c];
				liste.Resize((usize)debut[(usize)(K * K)] + 1u, 0);
				NkVector<int32> place;
				place.Resize((usize)(K * K), 0);
				for (usize q = 0; q < el.Size(); ++q)
					Cases(el[q], [&](usize c) { liste[(usize)(debut[c] + place[c]++)] = (int32)q; });
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					float32 ordre = -1e30f;
					const usize c = (usize)(Plancher(v * (float32)K) * K + Plancher(u * (float32)K));
					for (int32 q = debut[c]; q < debut[c + 1u]; ++q) {
						Element m = el[(usize)liste[(usize)q]];
						const float32 pen = e.Au(PEN, m.cx, m.cy);
						if (!gNonPeriodique) { // sa copie la plus proche
							m.cx += math::NkFloor(u - m.cx + 0.5f);
							m.cy += math::NkFloor(v - m.cy + 0.5f);
						}
						Poser(e, m, u, v, forme, emp, pen, s, ordre);
					}
				});
				return true;
			}

			/// Plusieurs reliefs poses les uns sur les autres : en chaque point, le plus haut se voit.
			bool EmpilerReliefs(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 doux = e.r[0], contact = e.r[1];
				const int32 T = e.taille;
				for (uint32 k = 1; k < 5u; ++k)
					o[k].Creer(T, T, 1);
				ParPixel(o[0], T, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const usize i = (usize)(y * T + x);
					float32 h = e.in[0] ? e.Gris(0, x, y) : 0.f, m[3] = {0.f, 0.f, 0.f}, joint = 1.f;
					for (uint32 k = 1; k < 4u; ++k) {
						if (!e.in[k])
							continue;
						const float32 q = e.Gris(k, x, y) + e.r[1u + k], d = q - h, a = Marche(-doux, doux, d), c = Borne(Absolu(d) / contact, 0.f, 1.f);
						h = Melange(h, q, a);
						for (uint32 j = 0; j < k - 1u; ++j)
							m[j] *= 1.f - a;
						m[k - 1u] = a;
						joint = Melange(joint, 1.f, a); // un joint recouvert disparait
						joint = c < joint ? c : joint;
					}
					p[0] = Borne(h, 0.f, 1.f);
					for (uint32 k = 0; k < 3u; ++k)
						o[k + 1u].px[i] = m[k];
					o[4].px[i] = joint;
				});
				return true;
			}

			// ── LES FORMES ET L'ESPACE ─────────────────────────────────────────────────
			bool FormeReglable(const Vue &e, float32, NkTexImage *o, NkString &) {
				enum { GEN, LAR, HAU, ARR, COT, EPA, OUV, ROT, BOR, PRO };
				const int32 genre = e.Entier(GEN), profil = e.Entier(PRO);
				const float32 w = 0.5f * e.r[LAR], h = 0.5f * e.r[HAU], a = e.r[ROT] * kPi / 180.f, c = math::NkCos(a), z = math::NkSin(a);
				const float32 petit = w < h ? w : h, rond = e.r[ARR] * petit, ouvert = 0.5f * e.r[OUV] * kPi / 180.f, bord = e.r[BOR] * petit + 0.002f;
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 dx = u - 0.5f, dy = v - 0.5f, x = dx * c + dy * z, y = dy * c - dx * z;
					float32 d; // la distance au bord, negative dedans
					if (genre == 0) { // du carre au disque
						const float32 qx = Absolu(x) - w + rond, qy = Absolu(y) - h + rond, mx = qx > 0.f ? qx : 0.f, my = qy > 0.f ? qy : 0.f, q = qx > qy ? qx : qy;
						d = math::NkSqrt(mx * mx + my * my) + (q < 0.f ? q : 0.f) - rond;
					} else if (genre == 1) { // polygone, aux coins arrondis
						const float32 pas = kTour / e.r[COT], r = math::NkSqrt(x * x + y * y * (w * w) / (h * h));
						float32 t = math::NkAtan2(x, -y * w / h);
						t -= pas * math::NkFloor(t / pas + 0.5f); // 0 a la pointe la plus proche
						const float32 ap = (w - rond) * math::NkCos(0.5f * pas), demi = (w - rond) * math::NkSin(0.5f * pas), at = 0.5f * pas - Absolu(t);
						const float32 n = r * math::NkCos(at) - ap, l = r * math::NkSin(at), hors = l > demi ? l - demi : 0.f;
						d = (n > 0.f || hors > 0.f ? math::NkSqrt((n > 0.f ? n * n : 0.f) + hors * hors) : n) - rond;
					} else { // un arc ; ouvert a 360 : un anneau
						const float32 r = math::NkSqrt(x * x + y * y), t = Absolu(math::NkAtan2(x, -y)), ep = 0.5f * e.r[EPA] * petit, R = petit - ep;
						if (t <= ouvert || ouvert >= kPi - 1e-4f)
							d = Absolu(r - R) - ep;
						else { // ses bouts sont ronds
							const float32 bx = Absolu(x) - R * math::NkSin(ouvert), by = -y - R * math::NkCos(ouvert);
							d = math::NkSqrt(bx * bx + by * by) - ep;
						}
					}
					const float32 t = Borne(-d / bord, 0.f, 1.f);
					s[1] = Marche(0.f, 0.004f, -d);
					s[0] = profil == 1 ? math::NkSqrt(t * (2.f - t)) : profil == 2 ? t * t : profil == 3 ? Marche(0.f, 1.f, t) : t;
					s[2] = Borne(0.5f - d, 0.f, 1.f);
				});
				return true;
			}

			bool Coordonnees(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 n = e.r[0] + (gNonPeriodique ? 0.37f : 0.f), m = e.r[1], tourne = e.r[3] / 360.f;
				const bool retour = e.Entier(2) == 0;
				ParPixelGris(e, o, [&](float32 u, float32 v, float32 *s) {
					const float32 x = Frac(u * n), y = Frac(v * m), dx = x - 0.5f, dy = y - 0.5f;
					const float32 a = Frac(math::NkAtan2(dx, -dy) / kTour + tourne + 1.f); // 0 en haut, dans le sens d'une montre
					s[0] = retour ? 1.f - Absolu(2.f * x - 1.f) : x;
					s[1] = retour ? 1.f - Absolu(2.f * y - 1.f) : y;
					s[2] = Borne(2.f * math::NkSqrt(dx * dx + dy * dy), 0.f, 1.f);
					s[3] = retour ? 1.f - Absolu(2.f * Frac(2.f * a) - 1.f) : a; // aller et retour deux fois par tour : les quatre bords se valent
				});
				return true;
			}

			bool Plier(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0);
				const float32 fois = e.r[1] + (gNonPeriodique ? 0.37f : 0.f), force = e.r[2], phase = e.r[4];
				const bool debout = e.Entier(3) == 1;
				ParPixelComme(e, o[0], [&](int32, int32, float32 u, float32 v, float32 *p, int32 n) {
					float32 a = debout ? v : u, b = debout ? u : v; // on deplace `a`, en avancant le long de `b`
					if (genre == 0)
						a += 0.25f * force * math::NkSin(kTour * (fois * b + phase));
					else if (genre == 1)
						a += 0.25f * force * (4.f * Absolu(Frac(fois * b + phase + 0.25f) - 0.5f) - 1.f);
					else if (genre == 2) // aller, puis retour
						a = 0.5f * (1.f - Absolu(2.f * Frac(fois * a + phase) - 1.f));
					else if (genre == 3) // en biais, d'un nombre entier de tuiles
						a += fois * b + phase;
					else { // l'image s'enroule autour du centre, ou s'y tord
						const float32 dx = u - 0.5f, dy = v - 0.5f, d = math::NkSqrt(dx * dx + dy * dy);
						float32 t = math::NkAtan2(dy, dx) / kTour;
						if (genre == 4) {
							a = d < 0.5f ? fois * t + phase : phase; // hors du disque : un fond uni, sans couture
							b = d < 0.5f ? force * d * 2.f : force;
						} else {
							const float32 k = d < 0.5f ? 1.f - 2.f * d : 0.f;
							t += force * k * k;
							a = 0.5f + d * math::NkCos(kTour * t);
							b = 0.5f + d * math::NkSin(kTour * t);
						}
						for (int32 q = 0; q < n; ++q)
							p[q] = e.Lire(0, a, b, q);
						return;
					}
					for (int32 q = 0; q < n; ++q)
						p[q] = debout ? e.Lire(0, b, a, q) : e.Lire(0, a, b, q);
				});
				return true;
			}

#define NK_GRAINE {"graine", G::NK_ENTIER, 0.f, 99999.f, 1.f, nullptr, "une autre graine, un autre tirage"}
#define NK_FORMES {{"forme_1", false, 0.f, true}, {"forme_2", false, 0.f, true}, {"forme_3", false, 0.f, true}}, 0, {{"hauteur"}, {"masque"}, {"identite"}, {"position_x"}, {"position_y"}}, 0
#define NK_SEULE {"forme", G::NK_CHOIX, 0.f, 1.f, 0.f, "bombe|disque|carre|pave|fuseau", "ce qui est posé quand aucune image n'est branchée"}
#define NK_EMPILER {"empiler", G::NK_CHOIX, 0.f, 1.f, 0.f, "haut|hasard|rangee|ajouter", "qui passe dessus : le plus haut, au hasard, la rangée du haut (tuiles, écailles), ou tout s'ajoute"}
			const NkTexNature kBase[] = {
				{"semeur", "Semeur en grille", "Base", "Pose une forme dans chaque case d'une grille : tout se règle, tout a son hasard, et chaque réglage peut lire une image.", "tile_sampler|tile_generator|semer_en_grille|grille|tuiles|semeur_grille", NK_FORMES,
				 {{"colonnes", G::NK_ENTIER, 1.f, 128.f, 6.f, nullptr, "éléments sur la largeur"}, {"rangees", G::NK_ENTIER, 1.f, 128.f, 6.f, nullptr, "éléments sur la hauteur"},
				  {"decalage", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "décale une rangée sur deux : 0.5 en quinconce"}, {"decalage_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "décale chaque rangée au hasard"},
				  {"espacement", G::NK_REEL, 0.f, 0.2f, 0.f, nullptr, "le vide entre deux éléments, le même en largeur et en hauteur : un joint"}, {"espacement_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "un vide inégal"},
				  {"taille", G::NK_REEL, 0.f, 4.f, 0.9f, nullptr, "1 remplit sa case ; plus : les éléments se chevauchent"}, {"taille_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "certains plus petits"},
				  {"largeur", G::NK_REEL, 0.02f, 4.f, 1.f, nullptr, "proportion en largeur"}, {"hauteur", G::NK_REEL, 0.02f, 4.f, 1.f, nullptr, "proportion en hauteur"}, {"proportion_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "des larges, des étroits"},
				  {"rotation", G::NK_REEL, -180.f, 180.f, 0.f, nullptr, "en degrés"}, {"rotation_alea", G::NK_REEL, 0.f, 180.f, 0.f, nullptr, "de combien chacun tourne au hasard, en degrés"}, {"alterner", G::NK_REEL, -180.f, 180.f, 0.f, nullptr, "un élément sur deux tourne de plus : 90 croise, pour tresser"},
				  {"desordre", G::NK_REEL, 0.f, 2.f, 0.f, nullptr, "chacun s'écarte de sa place"}, {"presence", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "part des cases garnies"}, {"relief_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "certains plus bas"},
				  {"pencher", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "relève le bas (positif) ou le haut : écailles, ardoises, mailles"}, NK_SEULE, {"choix", G::NK_CHOIX, 0.f, 1.f, 0.f, "hasard|colonnes|rangees|damier", "plusieurs formes branchées : comment elles se partagent les cases"}, NK_EMPILER, NK_GRAINE}, 0, Semeur, false, true},
				{"semeur_cercle", "Semeur en cercle", "Base", "Pose une forme en couronnes autour d'un centre : pétales, rivets, perles, rayons, mandala.", "circular_array|splatter_circular|couronne|petales|radial|semer_en_cercle", NK_FORMES,
				 {{"nombre", G::NK_ENTIER, 1.f, 128.f, 10.f, nullptr, "éléments sur un tour"}, {"couronnes", G::NK_ENTIER, 1.f, 16.f, 1.f, nullptr, "cercles l'un dans l'autre"}, {"rayon", G::NK_REEL, 0.f, 1.f, 0.32f, nullptr, "du centre à la couronne du dehors"},
				  {"taille", G::NK_REEL, 0.f, 2.f, 0.18f, nullptr, "taille d'un élément"}, {"taille_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "certains plus petits"}, {"largeur", G::NK_REEL, 0.02f, 4.f, 1.f, nullptr, "proportion en largeur"}, {"hauteur", G::NK_REEL, 0.02f, 4.f, 1.f, nullptr, "proportion en hauteur, vers le dehors"},
				  {"rotation", G::NK_REEL, -180.f, 180.f, 0.f, nullptr, "en degrés"}, {"rotation_alea", G::NK_REEL, 0.f, 180.f, 0.f, nullptr, "de combien chacun tourne au hasard"}, {"suivre", G::NK_CHOIX, 0.f, 1.f, 0.f, "oui|non", "chacun regarde vers le dehors, ou tous restent droits"},
				  {"decalage", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "d'une couronne à l'autre : 0.5 en quinconce"}, {"presence", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "part des places garnies"}, {"repeter", G::NK_ENTIER, 1.f, 32.f, 1.f, nullptr, "combien de ces rosaces sur la largeur"}, NK_SEULE, NK_EMPILER, NK_GRAINE}, 0, SemeurCercle, false, true},
				{"semeur_trait", "Semeur le long d'un trait", "Base", "Aligne une forme le long de lignes droites, de vagues ou de zigzags : couture, chaîne, perles, tresse.", "path_scatter|couture|chaine|perles|alignement|semer_sur_un_trait", NK_FORMES,
				 {{"lignes", G::NK_ENTIER, 1.f, 64.f, 4.f, nullptr, "traits sur la hauteur"}, {"nombre", G::NK_ENTIER, 1.f, 256.f, 24.f, nullptr, "éléments le long d'un trait"}, {"trait", G::NK_CHOIX, 0.f, 1.f, 0.f, "vague|droit|zigzag", "la forme du trait"},
				  {"creux", G::NK_REEL, 0.f, 0.5f, 0.06f, nullptr, "de combien il monte et descend"}, {"vagues", G::NK_ENTIER, 1.f, 64.f, 2.f, nullptr, "vagues ou zigzags sur la largeur"}, {"dephasage", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "décale chaque trait par rapport au précédent"},
				  {"taille", G::NK_REEL, 0.f, 1.f, 0.05f, nullptr, "taille d'un élément"}, {"taille_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "certains plus petits"}, {"largeur", G::NK_REEL, 0.02f, 4.f, 1.f, nullptr, "proportion le long du trait"}, {"hauteur", G::NK_REEL, 0.02f, 4.f, 1.f, nullptr, "proportion en travers"},
				  {"rotation", G::NK_REEL, -180.f, 180.f, 0.f, nullptr, "en degrés"}, {"rotation_alea", G::NK_REEL, 0.f, 180.f, 0.f, nullptr, "de combien chacun tourne au hasard"}, {"suivre", G::NK_CHOIX, 0.f, 1.f, 0.f, "oui|non", "chacun suit le trait, ou tous restent droits"}, {"presence", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "part des places garnies"}, NK_SEULE, NK_EMPILER, NK_GRAINE}, 0, SemeurTrait, false, true},
				{"semeur_libre", "Semeur libre", "Base", "Éparpille une forme sans grille et sans que rien ne se touche : galets, perles, rivets, gouttes. Une image sur « presence » dit où il y en a.", "poisson|scatter_free|eparpiller|galets|semer_au_hasard|blue_noise", NK_FORMES,
				 {{"nombre", G::NK_ENTIER, 1.f, 1000.f, 120.f, nullptr, "combien on essaie d'en poser ; quand la place manque, il y en a moins"}, {"taille", G::NK_REEL, 0.005f, 0.5f, 0.14f, nullptr, "taille des plus gros, en fraction de la tuile"},
				  {"petits", G::NK_REEL, 0.f, 1.f, 0.8f, nullptr, "0 tous pareils, 1 de plus en plus petits : ils bouchent les trous"}, {"espacement", G::NK_REEL, 0.f, 0.1f, 0.004f, nullptr, "le vide gardé entre deux éléments"},
				  {"recouvrir", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "0 ils ne se touchent jamais, 1 ils se posent n'importe où"}, {"largeur", G::NK_REEL, 0.02f, 1.f, 1.f, nullptr, "proportion en largeur"}, {"hauteur", G::NK_REEL, 0.02f, 1.f, 1.f, nullptr, "proportion en hauteur"},
				  {"rotation", G::NK_REEL, -180.f, 180.f, 0.f, nullptr, "en degrés"}, {"rotation_alea", G::NK_REEL, 0.f, 180.f, 180.f, nullptr, "de combien chacun tourne au hasard"}, {"presence", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "0 jamais, 1 partout ; une image branchée ici dit où il y en a"},
				  {"relief_alea", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "certains plus bas"}, {"pencher", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "relève le bas (positif) ou le haut"}, NK_SEULE, NK_EMPILER, NK_GRAINE}, 0, SemeurLibre, false, true},
				{"empiler", "Empiler des reliefs", "Base", "Pose jusqu'à quatre reliefs les uns sur les autres : le plus haut se voit, et un masque par couche sert à la colorer.", "stack|height_stack|couches|superposer_reliefs|layers", {{"relief_1", false, 0.f}, {"relief_2", false, 0.f}, {"relief_3", false, 0.f, true}, {"relief_4", false, 0.f, true}}, 0,
				 {{"hauteur"}, {"masque_2"}, {"masque_3"}, {"masque_4"}, {"contact"}}, 0,
				 {{"douceur", G::NK_REEL, 0.f, 1.f, 0.03f, nullptr, "bord net ou fondu entre deux couches"}, {"contact", G::NK_REEL, 0.001f, 1.f, 0.1f, nullptr, "largeur de l'ombre là où deux couches se touchent"}, {"monter_2", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "monte ou descend la deuxième couche"},
				  {"monter_3", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "monte ou descend la troisième"}, {"monter_4", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "monte ou descend la quatrième"}}, 0, EmpilerReliefs},
				{"forme_reglable", "Forme réglable", "Base", "Une seule forme qui va du carré au disque, du triangle au polygone, du trait à l'anneau, avec le bord de ton choix.", "shape_mapper|rectangle_arrondi|capsule|arc|trait|anneau_reglable", {}, 0, {{"hauteur"}, {"masque"}, {"distance"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "rectangle|polygone|arc", "le point de départ"}, {"largeur", G::NK_REEL, 0.01f, 1.f, 0.8f, nullptr, "en fraction de la tuile"}, {"hauteur", G::NK_REEL, 0.01f, 1.f, 0.8f, nullptr, "en fraction de la tuile ; très petite : un trait"},
				  {"arrondi", G::NK_REEL, 0.f, 1.f, 0.2f, nullptr, "0 des coins vifs, 1 tout rond"}, {"cotes", G::NK_ENTIER, 3.f, 24.f, 6.f, nullptr, "polygone : combien de côtés"}, {"epaisseur", G::NK_REEL, 0.01f, 1.f, 0.3f, nullptr, "arc : grosseur du trait"},
				  {"ouverture", G::NK_REEL, 1.f, 360.f, 240.f, nullptr, "arc : 360 donne un anneau"}, {"rotation", G::NK_REEL, -180.f, 180.f, 0.f, nullptr, "en degrés"}, {"bord", G::NK_REEL, 0.f, 1.f, 0.4f, nullptr, "largeur de la pente du bord"}, {"profil", G::NK_CHOIX, 0.f, 1.f, 0.f, "droit|rond|creuse|doux", "la coupe du bord"}}, 0, FormeReglable},
				{"coordonnees", "Coordonnées", "Base", "Où se trouve chaque point : sa place en largeur, en hauteur, sa distance au centre, son angle. La matière première de tes calculs.", "uv|position|texture_coordinate|coordinates|xy|polaire", {}, 0, {{"x"}, {"y"}, {"rayon"}, {"angle"}}, 0,
				 {{"repeter_x", G::NK_ENTIER, 1.f, 128.f, 1.f, nullptr, "combien de fois sur la largeur"}, {"repeter_y", G::NK_ENTIER, 1.f, 128.f, 1.f, nullptr, "combien de fois sur la hauteur"},
				  {"aller_retour", G::NK_CHOIX, 0.f, 1.f, 0.f, "oui|non", "oui : monte puis redescend, sans couture ; non : monte, puis repart de zéro"}, {"tourner", G::NK_REEL, -360.f, 360.f, 0.f, nullptr, "l'angle de départ, en degrés"}}, 0, Coordonnees},
				{"plier", "Plier l'espace", "Base", "Tord la feuille avant d'y dessiner : vague, zigzag, miroir, biais, enroulé autour d'un centre, torsion.", "bend|onduler|polar|cartesian_to_polar|enrouler_autour|tordre|incliner|shear|skew|pencher|diagonale", {{"entree", true, 0.5f}}, 0, {{"sortie", true}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "vague|zigzag|miroir|biais|enrouler|torsion", "la façon de plier"}, {"fois", G::NK_ENTIER, 1.f, 64.f, 2.f, nullptr, "vagues, plis ou tours sur la tuile"}, {"force", G::NK_REEL, 0.f, 4.f, 0.4f, nullptr, "de combien"},
				  {"sens", G::NK_CHOIX, 0.f, 1.f, 0.f, "couche|debout", "on déplace en largeur, ou en hauteur"}, {"phase", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "où commence le pli"}}, 0, Plier},
			};
#undef NK_GRAINE
#undef NK_FORMES
#undef NK_SEULE
#undef NK_EMPILER
		} // namespace

		const NkTexNature *NkTexNoeudsBase(uint32 &n) {
			n = (uint32)(sizeof(kBase) / sizeof(kBase[0]));
			return kBase;
		}

	} // namespace textures
} // namespace nkentseu
