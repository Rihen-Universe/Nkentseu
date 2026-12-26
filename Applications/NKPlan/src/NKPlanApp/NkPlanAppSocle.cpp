// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppSocle.cpp — le socle de design à l'écran (voir NkPlanAppSocle.h). (25/12/2026)
// =============================================================================
#include "NKPlanApp/NkPlanAppSocle.h"
#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace planapp {

		using nkgui::NkColor;
		using nkgui::NkRect;
		using nkgui::NkVec2;

		// ── LA PALETTE (SOCLE § 4 ; les mêmes valeurs que les maquettes, socle.css) ───────────────────────────────────
		NkPlanPalette NkPlanPaletteSombre() noexcept {
			NkPlanPalette p;
			p.page = {20, 20, 20, 255};
			p.panneau = {27, 27, 27, 255};
			p.carte = {33, 33, 33, 255};
			p.eleve = {43, 43, 43, 255};
			p.saisie = {16, 16, 16, 255};
			p.bord = {51, 51, 51, 255};
			p.texte = {232, 232, 232, 255};
			p.discret = {160, 160, 160, 255};
			p.inactif = {106, 106, 106, 255};
			p.accent = {17, 119, 209, 255};
			p.accentTexte = {90, 169, 240, 255};
			p.accentDoux = {17, 119, 209, 46};
			p.surAccent = {255, 255, 255, 255};
			p.ok = {63, 178, 127, 255};
			p.attention = {242, 152, 14, 255};
			p.erreur = {229, 72, 77, 255};
			p.info = {77, 163, 255, 255};
			p.ia = {167, 139, 250, 255};
			p.okDoux = {63, 178, 127, 41};
			p.attentionDoux = {242, 152, 14, 41};
			p.erreurDoux = {229, 72, 77, 41};
			p.infoDoux = {77, 163, 255, 41};
			p.iaDoux = {167, 139, 250, 38};
			p.neutreDoux = {255, 255, 255, 18};
			p.claire = false;
			return p;
		}

		NkPlanPalette NkPlanPaletteClaire() noexcept {
			NkPlanPalette p;
			p.page = {244, 245, 247, 255};
			p.panneau = {255, 255, 255, 255};
			p.carte = {255, 255, 255, 255};
			p.eleve = {237, 239, 242, 255};
			p.saisie = {255, 255, 255, 255};
			p.bord = {218, 221, 226, 255};
			p.texte = {26, 28, 32, 255};
			p.discret = {94, 99, 107, 255};
			p.inactif = {163, 168, 176, 255};
			p.accent = {11, 99, 181, 255};
			p.accentTexte = {11, 99, 181, 255};
			p.accentDoux = {11, 99, 181, 26};
			p.surAccent = {255, 255, 255, 255};
			p.ok = {30, 142, 90, 255};
			p.attention = {184, 110, 0, 255};
			p.erreur = {201, 37, 43, 255};
			p.info = {26, 111, 209, 255};
			p.ia = {124, 92, 219, 255};
			p.okDoux = {30, 142, 90, 26};
			p.attentionDoux = {184, 110, 0, 31};
			p.erreurDoux = {201, 37, 43, 26};
			p.infoDoux = {26, 111, 209, 26};
			p.iaDoux = {124, 92, 219, 26};
			p.neutreDoux = {0, 0, 0, 13};
			p.claire = true;
			return p;
		}

		NkColor NkPlanMelange(const NkColor &c, const NkColor &d, float32 t) noexcept {
			const auto m = [t](nk_uint8 a, nk_uint8 b) {
				const float32 v = static_cast<float32>(a) + (static_cast<float32>(b) - static_cast<float32>(a)) * t;
				return static_cast<nk_uint8>(v < 0.f ? 0.f : (v > 255.f ? 255.f : v + 0.5f));
			};
			return NkColor{m(c.r, d.r), m(c.g, d.g), m(c.b, d.b), m(c.a, d.a)};
		}

		NkColor NkPlanAlpha(const NkColor &c, nk_uint8 a) noexcept {
			return NkColor{c.r, c.g, c.b, a};
		}

		// ── LES POLICES ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {
			struct NkPlanPoliceRole {
					const char *graisse;
					float32 px;
					float32 ligne;
			};
			const NkPlanPoliceRole kRoles[static_cast<nk_size>(NkPlanTypo::NK_PlanTypo_Nombre)] = {
				{"Medium", 12.f, 16.f},	  {"Regular", 13.f, 18.f}, {"Medium", 13.f, 18.f},	 {"SemiBold", 13.f, 18.f}, {"Regular", 14.f, 20.f},
				{"Medium", 14.f, 20.f},	  {"SemiBold", 16.f, 24.f}, {"SemiBold", 20.f, 28.f}, {"SemiBold", 28.f, 32.f}, {"SemiBold", 40.f, 44.f}};
			constexpr nk_size kNbRoles = static_cast<nk_size>(NkPlanTypo::NK_PlanTypo_Nombre);
			nkgui::NkGuiFont sPolices[kNbRoles];
			bool sPrises[kNbRoles] = {};
			bool sChargees = false;
			const nkgui::NkGuiFont *sRepli = nullptr;
			float32 sRepliPx = 14.f;
			constexpr nk_uint32 kTexBase = 0x4E4B5000u; ///< « NKP » + le rang : distincts des autres polices

			struct NkPlanPoliceVue {
					const nkgui::NkGuiFont *f = nullptr;
					float32 ech = 1.f;
			};
			NkPlanPoliceVue Police(NkPlanTypo t) {
				const nk_size k = static_cast<nk_size>(t) < kNbRoles ? static_cast<nk_size>(t) : 0;
				NkPlanPoliceVue v;
				if (sPrises[k]) {
					v.f = &sPolices[k];
					v.ech = 1.f;
				} else if (sRepli && sRepli->Valid()) {
					v.f = sRepli;
					v.ech = kRoles[k].px / (sRepliPx > 1.f ? sRepliPx : 14.f);
				}
				return v;
			}
		} // namespace

		nk_int32 NkPlanSoclePolices(const nkgui::NkGuiFont *repli, float32 repliPx, NkPlanTeleverser t, void *u) noexcept {
			sRepli = repli;
			sRepliPx = repliPx;
			if (sChargees) {
				nk_int32 n = 0;
				for (nk_size k = 0; k < kNbRoles; ++k)
					n += sPrises[k] ? 1 : 0;
				return n;
			}
			sChargees = true;
			// contre-épreuve d'un banc : les polices du socle absentes, le repli mis à l'échelle partout
			const char *m = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
			if (m != nullptr && NkString(m) == "polices_absentes")
				return 0;
			nk_int32 n = 0;
			for (nk_size k = 0; k < kNbRoles; ++k) {
				const NkString chemin = NkString::Format("Resources/Fonts/newfonts/Inter_18pt-%s.ttf", kRoles[k].graisse);
				sPolices[k].texId = kTexBase + static_cast<nk_uint32>(k);
				if (!sPolices[k].LoadFromFile(chemin.CStr(), kRoles[k].px, false) || !sPolices[k].Valid())
					continue;
				if (t != nullptr && !t(u, sPolices[k]))
					continue;
				sPrises[k] = true;
				++n;
			}
			return n;
		}

		bool NkPlanSoclePolicesPrises() noexcept {
			for (nk_size k = 0; k < kNbRoles; ++k)
				if (!sPrises[k])
					return false;
			return true;
		}

		float32 NkPlanInterligne(NkPlanTypo t) noexcept {
			const nk_size k = static_cast<nk_size>(t) < kNbRoles ? static_cast<nk_size>(t) : 0;
			return kRoles[k].ligne;
		}

		float32 NkPlanTexteLargeur(NkPlanTypo t, const char *s) noexcept {
			const NkPlanPoliceVue v = Police(t);
			if (!v.f || !s)
				return 0.f;
			return v.f->MeasureWidth(s) * v.ech;
		}

		float32 NkPlanTexte(nkgui::NkGuiDrawList &dl, NkPlanTypo t, float32 x, float32 y, const char *s, const NkColor &c, int align,
							float32 maxW) noexcept {
			const NkPlanPoliceVue v = Police(t);
			if (!v.f || !s || !*s)
				return 0.f;
			const char *texte = s;
			char abrege[512];
			float32 w = v.f->MeasureWidth(s) * v.ech;
			if (maxW > 0.f && w > maxW) {
				// le plus long début (à une frontière de caractère UTF-8) qui tient avec « … »
				const char *ell = "\xE2\x80\xA6";
				float32 wEll = v.f->MeasureWidth(ell) * v.ech;
				if (wEll <= 0.f) {
					ell = "...";
					wEll = v.f->MeasureWidth(ell) * v.ech;
				}
				nk_size fin = 0, i = 0;
				while (s[i] && i + 4 < sizeof(abrege)) {
					nk_size j = i + 1;
					while (s[j] && (static_cast<nk_uint8>(s[j]) & 0xC0u) == 0x80u)
						++j;
					if (v.f->MeasureWidth(s, s + j) * v.ech + wEll > maxW)
						break;
					fin = j;
					i = j;
				}
				nk_size k = 0;
				for (; k < fin; ++k)
					abrege[k] = s[k];
				for (const char *e = ell; *e && k + 1 < sizeof(abrege); ++e)
					abrege[k++] = *e;
				abrege[k] = '\0';
				texte = abrege;
				w = v.f->MeasureWidth(texte) * v.ech;
			}
			float32 x0 = x;
			if (align == 1)
				x0 = x - w * 0.5f;
			else if (align == 2)
				x0 = x - w;
			const float32 asc = v.f->Ascent() * v.ech, desc = math::NkFabs(v.f->Descent()) * v.ech;
			const float32 ligne = NkPlanInterligne(t);
			const float32 base = math::NkFloor(y + (ligne - (asc + desc)) * 0.5f + asc + 0.5f);
			x0 = math::NkFloor(x0 + 0.5f);
			if (v.ech > 0.999f && v.ech < 1.001f)
				dl.AddText(v.f->Face(), v.f->TexId(), NkVec2{x0, base}, texte, c);
			else
				dl.AddTextScaled(v.f->Face(), v.f->TexId(), NkVec2{x0, base}, texte, c, v.ech);
			return w;
		}

		// ── LES ICÔNES (les chemins des maquettes, boîte de 24 ; R x y w h r : rectangle, O cx cy r : cercle) ────────
		namespace {
			struct NkPlanIconeDef {
					const char *nom;
					const char *chemin;
			};
			const NkPlanIconeDef kIcones[] = {
				{"fleche", "M6 3l12 9-5.5 1.2L16 20l-2.6 1.1-3-6.6L6 18z"},
				{"piece", "R4 5 16 14 1 M4 12h6v7"},
				{"mur", "M4 18L20 6 M6 20.5L22 8.5"},
				{"porte", "M5 20h14 M7 20V6 M7 6a14 14 0 0 1 12 14"},
				{"fenetre", "R4 9 16 6 1 M4 12h16 M12 9v6"},
				{"cote", "M4 8v8M20 8v8 M4 12h16 M7 9.5L4 12l3 2.5M17 9.5l3 2.5-3 2.5"},
				{"gomme", "M14 4l6 6-9 9H6l-3-3z M9 9l6 6 M11 19h9"},
				{"texte", "M5 6h14M12 6v13"},
				{"annuler", "M9 14L4 9l5-5 M4 9h10.5a5.5 5.5 0 0 1 0 11H11"},
				{"retablir", "M15 14l5-5-5-5 M20 9H9.5a5.5 5.5 0 0 0 0 11H13"},
				{"niveaux", "M12 4l9 4.5-9 4.5-9-4.5z M3 13l9 4.5 9-4.5"},
				{"cube", "M12 3l8 4.5v9L12 21l-8-4.5v-9z M4 7.5L12 12l8-4.5M12 12v9"},
				{"plan", "R4 4 16 16 1 M4 11h9v9M13 4v7"},
				{"ville", "M3 20h18 R5 9 5 11 0 R12 4 7 16 0 M14.5 8h2M14.5 11h2M14.5 14h2"},
				{"quartier", "R3 3 7 7 1 R14 3 7 7 1 R3 14 7 7 1 R14 14 7 7 1"},
				{"parcelle", "M4 6l7-2 9 3-1 12-11 1-5-6z O11 12 1.5"},
				{"maison", "M4 11l8-7 8 7 M6 9.5V20h12V9.5 M10 20v-6h4v6"},
				{"pieceSeule", "R5 5 14 14 1 M9 19v-3h3"},
				{"regles", "M9 6h11M9 12h11M9 18h11 M3.5 6l1.5 1.5L7.5 5M3.5 12l1.5 1.5 2.5-2.5M3.5 18l1.5 1.5 2.5-2.5"},
				{"plus", "M12 5v14M5 12h14"},
				{"moins", "M5 12h14"},
				{"plein", "R5 5 14 14 1"},
				{"fermer", "M6 6l12 12M18 6L6 18"},
				{"chevron", "M9 6l6 6-6 6"},
				{"bas", "M6 9l6 6 6-6"},
				{"coche", "M5 12.5l4.5 4.5L19 7.5"},
				{"alerte", "M12 4l9 16H3z M12 10v4M12 17v.5"},
				{"ia", "M12 3l1.8 4.7L18.5 9.5l-4.7 1.8L12 16l-1.8-4.7L5.5 9.5l4.7-1.8z M18.5 15l.9 2.1 2.1.9-2.1.9-.9 2.1-.9-2.1-2.1-.9 2.1-.9z"},
				{"recadrer", "M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5"},
				{"aimant", "M6 4v8a6 6 0 0 0 12 0V4 M6 8h4M14 8h4 M10 4v8a2 2 0 0 0 4 0V4"},
				{"exporter", "M12 15V4M8 8l4-4 4 4 M5 13v6h14v-6"},
				{"oeil", "M2.5 12C5 7.5 8 5.5 12 5.5S19 7.5 21.5 12C19 16.5 16 18.5 12 18.5S5 16.5 2.5 12z O12 12 3"},
				{"sens", "M4 9h14l-3-3M20 15H6l3 3"},
				{"escalier", "M4 20h4v-4h4v-4h4V8h4"},
				{"envoyer", "M4 12l16-8-6 16-2.5-6.5z"},
				{"souris", "R7 3 10 18 5 M12 7v3"},
				{"recherche", "O11 11 6 M20 20l-4.5-4.5"},
			};

			struct NkPlanTrace {
					nkgui::NkGuiDrawList *dl = nullptr;
					NkColor c{255, 255, 255, 255};
					float32 t = 1.5f, ox = 0.f, oy = 0.f, k = 1.f;
					NkVec2 pts[192];
					nk_int32 n = 0;
					void Point(float32 x, float32 y) {
						if (n < 192)
							pts[n++] = NkVec2{ox + x * k, oy + y * k};
					}
					void Fin(bool ferme) {
						if (n >= 2)
							dl->AddPolyline(pts, n, c, t, ferme);
						n = 0;
					}
			};

			bool Chiffre(char c) {
				return c >= '0' && c <= '9';
			}

			bool Nombre(const char *&p, float32 &v) {
				while (*p == ' ' || *p == ',')
					++p;
				const char *debut = p;
				bool neg = false;
				if (*p == '-' || *p == '+') {
					neg = *p == '-';
					++p;
				}
				if (!Chiffre(*p) && !(*p == '.' && Chiffre(p[1]))) {
					p = debut;
					return false;
				}
				float32 e = 0.f;
				while (Chiffre(*p))
					e = e * 10.f + static_cast<float32>(*p++ - '0');
				if (*p == '.') {
					++p;
					float32 f = 0.1f;
					while (Chiffre(*p)) {
						e += static_cast<float32>(*p++ - '0') * f;
						f *= 0.1f;
					}
				}
				v = neg ? -e : e;
				return true;
			}

			// L'arc d'un chemin (forme « extrémités » vers « centre », sans rotation d'axe), échantillonné en points.
			void Arc(NkPlanTrace &tr, float32 x1, float32 y1, float32 rx, float32 ry, bool grand, bool sens, float32 x2, float32 y2) {
				rx = math::NkFabs(rx);
				ry = math::NkFabs(ry);
				if (rx < 1e-4f || ry < 1e-4f) {
					tr.Point(x2, y2);
					return;
				}
				const float32 xp = (x1 - x2) * 0.5f, yp = (y1 - y2) * 0.5f;
				const float32 l = (xp * xp) / (rx * rx) + (yp * yp) / (ry * ry);
				if (l > 1.f) {
					const float32 r = math::NkSqrt(l);
					rx *= r;
					ry *= r;
				}
				const float32 num = rx * rx * ry * ry - rx * rx * yp * yp - ry * ry * xp * xp;
				const float32 den = rx * rx * yp * yp + ry * ry * xp * xp;
				float32 coef = den > 1e-9f && num > 0.f ? math::NkSqrt(num / den) : 0.f;
				if (grand == sens)
					coef = -coef;
				const float32 cxp = coef * (rx * yp / ry), cyp = coef * (-(ry * xp / rx));
				const float32 cx = cxp + (x1 + x2) * 0.5f, cy = cyp + (y1 + y2) * 0.5f;
				const float32 a1 = math::NkAtan2((yp - cyp) / ry, (xp - cxp) / rx);
				const float32 a2 = math::NkAtan2((-yp - cyp) / ry, (-xp - cxp) / rx);
				float32 d = a2 - a1;
				const float32 pi = 3.14159265f;
				if (!sens && d > 0.f)
					d -= 2.f * pi;
				else if (sens && d < 0.f)
					d += 2.f * pi;
				nk_int32 segs = static_cast<nk_int32>(math::NkFabs(d) / (pi / 12.f)) + 1;
				if (segs < 4)
					segs = 4;
				for (nk_int32 i = 1; i <= segs; ++i) {
					const float32 a = a1 + d * static_cast<float32>(i) / static_cast<float32>(segs);
					tr.Point(cx + rx * math::NkCos(a), cy + ry * math::NkSin(a));
				}
			}

			void Cubique(NkPlanTrace &tr, float32 x0, float32 y0, float32 x1, float32 y1, float32 x2, float32 y2, float32 x3, float32 y3) {
				for (nk_int32 i = 1; i <= 10; ++i) {
					const float32 t = static_cast<float32>(i) / 10.f, u = 1.f - t;
					tr.Point(u * u * u * x0 + 3.f * u * u * t * x1 + 3.f * u * t * t * x2 + t * t * t * x3,
							 u * u * u * y0 + 3.f * u * u * t * y1 + 3.f * u * t * t * y2 + t * t * t * y3);
				}
			}

			void Chemin(NkPlanTrace &tr, const char *p) {
				char cmd = 0;
				float32 cx = 0.f, cy = 0.f, sx = 0.f, sy = 0.f, ctlx = 0.f, ctly = 0.f;
				bool ctl = false;
				while (*p) {
					while (*p == ' ' || *p == ',')
						++p;
					if (!*p)
						break;
					if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z'))
						cmd = *p++;
					const bool rel = cmd >= 'a' && cmd <= 'z';
					const float32 bx = rel ? cx : 0.f, by = rel ? cy : 0.f;
					float32 a = 0.f, b = 0.f, c = 0.f, d = 0.f, e = 0.f, f = 0.f, g = 0.f;
					switch (cmd) {
						case 'M':
						case 'm':
							if (!Nombre(p, a) || !Nombre(p, b))
								return;
							tr.Fin(false);
							cx = sx = bx + a;
							cy = sy = by + b;
							tr.Point(cx, cy);
							cmd = rel ? 'l' : 'L'; // les paires qui suivent sont des lignes
							ctl = false;
							break;
						case 'L':
						case 'l':
							if (!Nombre(p, a) || !Nombre(p, b))
								return;
							cx = bx + a;
							cy = by + b;
							tr.Point(cx, cy);
							ctl = false;
							break;
						case 'H':
						case 'h':
							if (!Nombre(p, a))
								return;
							cx = bx + a;
							tr.Point(cx, cy);
							ctl = false;
							break;
						case 'V':
						case 'v':
							if (!Nombre(p, a))
								return;
							cy = by + a;
							tr.Point(cx, cy);
							ctl = false;
							break;
						case 'Z':
						case 'z':
							tr.Fin(true);
							cx = sx;
							cy = sy;
							tr.Point(cx, cy);
							cmd = 0;
							ctl = false;
							break;
						case 'A':
						case 'a':
							if (!Nombre(p, a) || !Nombre(p, b) || !Nombre(p, c) || !Nombre(p, d) || !Nombre(p, e) || !Nombre(p, f) || !Nombre(p, g))
								return;
							Arc(tr, cx, cy, a, b, d > 0.5f, e > 0.5f, bx + f, by + g);
							cx = bx + f;
							cy = by + g;
							ctl = false;
							break;
						case 'C':
						case 'c':
							if (!Nombre(p, a) || !Nombre(p, b) || !Nombre(p, c) || !Nombre(p, d) || !Nombre(p, e) || !Nombre(p, f))
								return;
							Cubique(tr, cx, cy, bx + a, by + b, bx + c, by + d, bx + e, by + f);
							ctlx = bx + c;
							ctly = by + d;
							ctl = true;
							cx = bx + e;
							cy = by + f;
							break;
						case 'S':
						case 's': {
							if (!Nombre(p, c) || !Nombre(p, d) || !Nombre(p, e) || !Nombre(p, f))
								return;
							const float32 x1 = ctl ? 2.f * cx - ctlx : cx, y1 = ctl ? 2.f * cy - ctly : cy;
							Cubique(tr, cx, cy, x1, y1, bx + c, by + d, bx + e, by + f);
							ctlx = bx + c;
							ctly = by + d;
							ctl = true;
							cx = bx + e;
							cy = by + f;
							break;
						}
						case 'R': {
							if (!Nombre(p, a) || !Nombre(p, b) || !Nombre(p, c) || !Nombre(p, d) || !Nombre(p, e))
								return;
							tr.Fin(false);
							const float32 h = tr.t * 0.5f;
							tr.dl->AddRect(NkRect{tr.ox + a * tr.k - h, tr.oy + b * tr.k - h, c * tr.k + tr.t, d * tr.k + tr.t}, tr.c, tr.t, e * tr.k + h);
							break;
						}
						case 'O':
							if (!Nombre(p, a) || !Nombre(p, b) || !Nombre(p, c))
								return;
							tr.Fin(false);
							tr.dl->AddCircle(NkVec2{tr.ox + a * tr.k, tr.oy + b * tr.k}, c * tr.k, tr.c, tr.t);
							break;
						default:
							return; // commande inconnue : on s'arrête là plutôt que de boucler
					}
				}
				tr.Fin(false);
			}
		} // namespace

		bool NkPlanIcone(nkgui::NkGuiDrawList &dl, const char *nom, const NkRect &boite, const NkColor &c, float32 trait) noexcept {
			if (!nom)
				return false;
			for (const NkPlanIconeDef &d : kIcones) {
				nk_size i = 0;
				while (d.nom[i] && d.nom[i] == nom[i])
					++i;
				if (d.nom[i] != nom[i])
					continue;
				NkPlanTrace tr;
				tr.dl = &dl;
				tr.c = c;
				tr.t = trait;
				tr.k = boite.w / 24.f;
				tr.ox = boite.x;
				tr.oy = boite.y;
				Chemin(tr, d.chemin);
				return true;
			}
			return false;
		}

		// ── LES COMPOSANTS ────────────────────────────────────────────────────────────────────────────────────────
		namespace {
			NkColor Survol(const NkPlanPalette &p, const NkColor &fond, bool survol, bool tenu) {
				if (tenu)
					return NkPlanMelange(fond, NkColor{0, 0, 0, fond.a}, 0.06f);
				if (survol)
					return NkPlanMelange(fond, p.claire ? NkColor{0, 0, 0, fond.a} : NkColor{255, 255, 255, fond.a}, 0.06f);
				return fond;
			}
		} // namespace

		bool NkPlanZone(NkPlanSocle &s, const char *id, const NkRect &r, bool *survol) noexcept {
			bool hov = false, tenu = false;
			const bool clic = s.ui->ButtonBehavior(s.ui->GetId(id), r, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &tenu);
			if (survol)
				*survol = hov;
			s.Cible(id, r);
			return clic;
		}

		float32 NkPlanBoutonLargeur(const char *libelle, bool icone) noexcept {
			const float32 w = (libelle && *libelle) ? NkPlanTexteLargeur(NkPlanTypo::NK_PlanTypo_Libelle, libelle) : 0.f;
			return NkPlanEspace::E3 * 2.f + w + (icone ? (w > 0.f ? 16.f + NkPlanEspace::E2 : 16.f) : 0.f);
		}

		bool NkPlanBouton(NkPlanSocle &s, const char *id, const NkRect &r, const char *libelle, NkPlanGenre g, const char *icone, bool actif) noexcept {
			const NkPlanPalette &p = *s.p;
			bool hov = false, tenu = false, clic = false;
			if (actif)
				clic = s.ui->ButtonBehavior(s.ui->GetId(id), r, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &tenu);
			s.Cible(id, r);
			nkgui::NkGuiDrawList &dl = s.DL();
			NkColor texte = p.texte;
			switch (g) {
				case NkPlanGenre::NK_PlanGenre_Primaire:
					dl.AddRectFilled(r, Survol(p, actif ? p.accent : p.eleve, hov, tenu), NkPlanRayon::Md);
					texte = actif ? p.surAccent : p.inactif;
					break;
				case NkPlanGenre::NK_PlanGenre_Secondaire:
					dl.AddRectFilled(r, Survol(p, p.eleve, hov, tenu), NkPlanRayon::Md);
					dl.AddRect(r, p.bord, 1.f, NkPlanRayon::Md);
					break;
				case NkPlanGenre::NK_PlanGenre_Discret:
					if (hov)
						dl.AddRectFilled(r, p.neutreDoux, NkPlanRayon::Md);
					break;
				case NkPlanGenre::NK_PlanGenre_Danger:
					if (hov)
						dl.AddRectFilled(r, p.erreurDoux, NkPlanRayon::Md);
					dl.AddRect(r, NkPlanAlpha(p.erreur, 115), 1.f, NkPlanRayon::Md);
					texte = p.erreur;
					break;
			}
			if (!actif && g != NkPlanGenre::NK_PlanGenre_Primaire)
				texte = p.inactif;
			const bool aTexte = libelle && *libelle;
			const float32 wt = aTexte ? NkPlanTexteLargeur(NkPlanTypo::NK_PlanTypo_Libelle, libelle) : 0.f;
			const float32 wi = icone ? 16.f : 0.f;
			const float32 ecart = (icone && aTexte) ? NkPlanEspace::E2 : 0.f;
			float32 x = r.x + (r.w - (wt + wi + ecart)) * 0.5f;
			if (icone) {
				NkPlanIcone(dl, icone, NkRect{math::NkFloor(x + 0.5f), math::NkFloor(r.y + (r.h - 16.f) * 0.5f + 0.5f), 16.f, 16.f}, texte);
				x += wi + ecart;
			}
			if (aTexte)
				NkPlanTexte(dl, NkPlanTypo::NK_PlanTypo_Libelle, x, r.y + (r.h - 20.f) * 0.5f, libelle, texte, 0, r.w - NkPlanEspace::E3);
			return clic;
		}

		bool NkPlanBoutonIcone(NkPlanSocle &s, const char *id, const NkRect &r, const char *icone, bool choisi, float32 tailleIcone) noexcept {
			const NkPlanPalette &p = *s.p;
			bool hov = false, tenu = false;
			const bool clic = s.ui->ButtonBehavior(s.ui->GetId(id), r, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &tenu);
			s.Cible(id, r);
			nkgui::NkGuiDrawList &dl = s.DL();
			if (choisi) {
				dl.AddRectFilled(r, p.accentDoux, NkPlanRayon::Lg - 2.f);
				dl.AddRect(r, p.accent, 1.f, NkPlanRayon::Lg - 2.f);
			} else if (hov) {
				dl.AddRectFilled(r, p.neutreDoux, NkPlanRayon::Lg - 2.f);
			}
			const NkColor c = choisi ? p.accentTexte : (hov ? p.texte : p.discret);
			NkPlanIcone(dl, icone, NkRect{math::NkFloor(r.x + (r.w - tailleIcone) * 0.5f + 0.5f), math::NkFloor(r.y + (r.h - tailleIcone) * 0.5f + 0.5f), tailleIcone, tailleIcone}, c);
			return clic;
		}

		float32 NkPlanPastilleLargeur(const char *mot, bool point) noexcept {
			return NkPlanEspace::E2 * 2.f + (point ? 8.f + 6.f : 0.f) + NkPlanTexteLargeur(NkPlanTypo::NK_PlanTypo_Legende, mot);
		}

		float32 NkPlanPastille(NkPlanSocle &s, float32 x, float32 y, NkPlanTon ton, const char *mot, bool point) noexcept {
			const NkPlanPalette &p = *s.p;
			NkColor fg = p.discret, bg = p.neutreDoux;
			switch (ton) {
				case NkPlanTon::NK_PlanTon_Info:
					fg = p.info;
					bg = p.infoDoux;
					break;
				case NkPlanTon::NK_PlanTon_Ok:
					fg = p.ok;
					bg = p.okDoux;
					break;
				case NkPlanTon::NK_PlanTon_Attention:
					fg = p.attention;
					bg = p.attentionDoux;
					break;
				case NkPlanTon::NK_PlanTon_Erreur:
					fg = p.erreur;
					bg = p.erreurDoux;
					break;
				case NkPlanTon::NK_PlanTon_Ia:
					fg = p.ia;
					bg = p.iaDoux;
					break;
				default:
					break;
			}
			const float32 w = NkPlanPastilleLargeur(mot, point);
			nkgui::NkGuiDrawList &dl = s.DL();
			dl.AddRectFilled(NkRect{x, y, w, 22.f}, bg, NkPlanRayon::Sm);
			float32 tx = x + NkPlanEspace::E2;
			if (point) {
				dl.AddCircleFilled(NkVec2{tx + 4.f, y + 11.f}, 4.f, fg);
				tx += 14.f;
			}
			NkPlanTexte(dl, NkPlanTypo::NK_PlanTypo_Legende, tx, y + 3.f, mot, fg);
			return w;
		}

		bool NkPlanSegment(NkPlanSocle &s, const char *id, const NkRect &r, const char *const *options, nk_int32 n, nk_int32 &choisi) noexcept {
			if (n <= 0)
				return false;
			const NkPlanPalette &p = *s.p;
			nkgui::NkGuiDrawList &dl = s.DL();
			dl.AddRectFilled(r, p.claire ? p.eleve : p.saisie, NkPlanRayon::Md);
			if (!p.claire)
				dl.AddRect(r, p.bord, 1.f, NkPlanRayon::Md);
			const float32 w = (r.w - 4.f - 2.f * static_cast<float32>(n - 1)) / static_cast<float32>(n);
			bool change = false;
			for (nk_int32 k = 0; k < n; ++k) {
				const NkRect o{r.x + 2.f + static_cast<float32>(k) * (w + 2.f), r.y + 2.f, w, r.h - 4.f};
				const NkString nom = NkString::Format("%s.%d", id, static_cast<int>(k));
				bool hov = false;
				if (NkPlanZone(s, nom.CStr(), o, &hov) && choisi != k) {
					choisi = k;
					change = true;
				}
				if (k == choisi) {
					dl.AddRectFilled(o, p.claire ? p.carte : p.eleve, NkPlanRayon::Sm);
					dl.AddRect(o, p.bord, 1.f, NkPlanRayon::Sm);
				}
				NkPlanTexte(dl, NkPlanTypo::NK_PlanTypo_PetitMoyen, o.x + o.w * 0.5f, o.y + (o.h - 18.f) * 0.5f, options[k],
							k == choisi ? p.texte : (hov ? p.texte : p.discret), 1, o.w - 4.f);
			}
			return change;
		}

		float32 NkPlanPuceLargeur(const char *mot) noexcept {
			return NkPlanEspace::E3 * 2.f + NkPlanTexteLargeur(NkPlanTypo::NK_PlanTypo_PetitMoyen, mot);
		}

		bool NkPlanPuce(NkPlanSocle &s, const char *id, float32 x, float32 y, const char *mot, bool choisie, float32 *largeur) noexcept {
			const NkPlanPalette &p = *s.p;
			const float32 w = NkPlanPuceLargeur(mot);
			if (largeur)
				*largeur = w;
			const NkRect r{x, y, w, 28.f};
			bool hov = false;
			const bool clic = NkPlanZone(s, id, r, &hov);
			nkgui::NkGuiDrawList &dl = s.DL();
			if (choisie) {
				dl.AddRectFilled(r, p.accentDoux, 14.f);
			} else {
				if (hov)
					dl.AddRectFilled(r, p.neutreDoux, 14.f);
				dl.AddRect(r, p.bord, 1.f, 14.f);
			}
			NkPlanTexte(dl, NkPlanTypo::NK_PlanTypo_PetitMoyen, x + NkPlanEspace::E3, y + 5.f, mot, choisie ? p.accentTexte : p.discret);
			return clic;
		}

		void NkPlanCarte(NkPlanSocle &s, const NkRect &r, float32 rayon) noexcept {
			nkgui::NkGuiDrawList &dl = s.DL();
			dl.AddRectFilled(r, s.p->carte, rayon);
			dl.AddRect(r, s.p->bord, 1.f, rayon);
		}

		void NkPlanFlottant(NkPlanSocle &s, const NkRect &r, float32 rayon) noexcept {
			nkgui::NkGuiDrawList &dl = s.DL();
			// l'ombre : trois voiles qui s'élargissent vers le bas (une ombre seulement pour ce qui flotte, SOCLE § 5)
			const nk_uint8 a = s.p->claire ? 10 : 28;
			for (int i = 3; i >= 1; --i) {
				const float32 e = static_cast<float32>(i) * 3.f;
				dl.AddRectFilled(NkRect{r.x - e * 0.5f, r.y + e * 0.6f, r.w + e, r.h + e * 0.6f}, NkColor{0, 0, 0, a}, rayon + e * 0.5f);
			}
			dl.AddRectFilled(r, s.p->claire ? s.p->carte : s.p->panneau, rayon);
			dl.AddRect(r, s.p->bord, 1.f, rayon);
		}

		void NkPlanBulle(NkPlanSocle &s, float32 x, float32 y, const char *texte, const char *touche) noexcept {
			nkgui::NkGuiDrawList &dl = s.DL();
			const float32 wt = NkPlanTexteLargeur(NkPlanTypo::NK_PlanTypo_Legende, texte);
			const float32 wk = touche ? NkPlanTexteLargeur(NkPlanTypo::NK_PlanTypo_Legende, touche) + 12.f : 0.f;
			const float32 w = NkPlanEspace::E2 * 2.f + wt + (touche ? NkPlanEspace::E2 + wk : 0.f);
			const NkRect r{x, y, w, 28.f};
			dl.AddRectFilled(NkRect{r.x, r.y + 2.f, r.w, r.h}, NkColor{0, 0, 0, 40}, NkPlanRayon::Md);
			dl.AddRectFilled(r, NkColor{43, 43, 43, 245}, NkPlanRayon::Md);
			NkPlanTexte(dl, NkPlanTypo::NK_PlanTypo_Legende, x + NkPlanEspace::E2, y + 6.f, texte, NkColor{255, 255, 255, 255});
			if (touche) {
				const NkRect k{x + NkPlanEspace::E2 + wt + NkPlanEspace::E2, y + 5.f, wk, 18.f};
				dl.AddRectFilled(k, NkColor{255, 255, 255, 36}, NkPlanRayon::Sm);
				NkPlanTexte(dl, NkPlanTypo::NK_PlanTypo_Legende, k.x + k.w * 0.5f, y + 6.f, touche, NkColor{255, 255, 255, 255}, 1);
			}
		}

		void NkPlanFiletH(NkPlanSocle &s, float32 x, float32 y, float32 w) noexcept {
			s.DL().AddRectFilled(NkRect{x, y, w, 1.f}, s.p->bord);
		}

		void NkPlanFiletV(NkPlanSocle &s, float32 x, float32 y, float32 h) noexcept {
			s.DL().AddRectFilled(NkRect{x, y, 1.f, h}, s.p->bord);
		}

	} // namespace planapp
} // namespace nkentseu
