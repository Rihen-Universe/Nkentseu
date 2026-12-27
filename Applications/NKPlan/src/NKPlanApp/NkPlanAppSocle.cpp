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
		NkPlanPalette NkPlanDarkPalette() noexcept {
			NkPlanPalette p;
			p.page = {20, 20, 20, 255};
			p.panneau = {27, 27, 27, 255};
			p.card = {33, 33, 33, 255};
			p.eleve = {43, 43, 43, 255};
			p.input = {16, 16, 16, 255};
			p.edge = {51, 51, 51, 255};
			p.text = {232, 232, 232, 255};
			p.subtle = {160, 160, 160, 255};
			p.inactive = {106, 106, 106, 255};
			p.accent = {17, 119, 209, 255};
			p.accentText = {90, 169, 240, 255};
			p.softAccent = {17, 119, 209, 46};
			p.surAccent = {255, 255, 255, 255};
			p.ok = {63, 178, 127, 255};
			p.attention = {242, 152, 14, 255};
			p.error = {229, 72, 77, 255};
			p.info = {77, 163, 255, 255};
			p.ia = {167, 139, 250, 255};
			p.okSoft = {63, 178, 127, 41};
			p.softAttention = {242, 152, 14, 41};
			p.softError = {229, 72, 77, 41};
			p.softInfo = {77, 163, 255, 41};
			p.aiSoft = {167, 139, 250, 38};
			p.softNeutral = {255, 255, 255, 18};
			p.light = false;
			return p;
		}

		NkPlanPalette NkPlanLightPalette() noexcept {
			NkPlanPalette p;
			p.page = {244, 245, 247, 255};
			p.panneau = {255, 255, 255, 255};
			p.card = {255, 255, 255, 255};
			p.eleve = {237, 239, 242, 255};
			p.input = {255, 255, 255, 255};
			p.edge = {218, 221, 226, 255};
			p.text = {26, 28, 32, 255};
			p.subtle = {94, 99, 107, 255};
			p.inactive = {163, 168, 176, 255};
			p.accent = {11, 99, 181, 255};
			p.accentText = {11, 99, 181, 255};
			p.softAccent = {11, 99, 181, 26};
			p.surAccent = {255, 255, 255, 255};
			p.ok = {30, 142, 90, 255};
			p.attention = {184, 110, 0, 255};
			p.error = {201, 37, 43, 255};
			p.info = {26, 111, 209, 255};
			p.ia = {124, 92, 219, 255};
			p.okSoft = {30, 142, 90, 26};
			p.softAttention = {184, 110, 0, 31};
			p.softError = {201, 37, 43, 26};
			p.softInfo = {26, 111, 209, 26};
			p.aiSoft = {124, 92, 219, 26};
			p.softNeutral = {0, 0, 0, 13};
			p.light = true;
			return p;
		}

		NkColor NkPlanBlend(const NkColor &c, const NkColor &d, float32 t) noexcept {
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
			struct NkPlanFontRole {
					const char *weight;
					float32 px;
					float32 line;
			};
			const NkPlanFontRole kRoles[static_cast<nk_size>(NkPlanTextStyle::NK_PlanTextStyle_Number)] = {
				{"Medium", 12.f, 16.f},	  {"Regular", 13.f, 18.f}, {"Medium", 13.f, 18.f},	 {"SemiBold", 13.f, 18.f}, {"Regular", 14.f, 20.f},
				{"Medium", 14.f, 20.f},	  {"SemiBold", 16.f, 24.f}, {"SemiBold", 20.f, 28.f}, {"SemiBold", 28.f, 32.f}, {"SemiBold", 40.f, 44.f}};
			constexpr nk_size kRoleCount = static_cast<nk_size>(NkPlanTextStyle::NK_PlanTextStyle_Number);
			nkgui::NkGuiFont sFonts[kRoleCount];
			bool sLoaded[kRoleCount] = {};
			bool sFontsReady = false;
			const nkgui::NkGuiFont *sFallback = nullptr;
			float32 sFallbackPx = 14.f;
			constexpr nk_uint32 kTexBase = 0x4E4B5000u; ///< « NKP » + le rang : distincts des autres polices

			struct NkPlanFontView {
					const nkgui::NkGuiFont *f = nullptr;
					float32 ech = 1.f;
			};
			NkPlanFontView Font(NkPlanTextStyle t) {
				const nk_size k = static_cast<nk_size>(t) < kRoleCount ? static_cast<nk_size>(t) : 0;
				NkPlanFontView v;
				if (sLoaded[k]) {
					v.f = &sFonts[k];
					v.ech = 1.f;
				} else if (sFallback && sFallback->Valid()) {
					v.f = sFallback;
					v.ech = kRoles[k].px / (sFallbackPx > 1.f ? sFallbackPx : 14.f);
				}
				return v;
			}
		} // namespace

		nk_int32 NkPlanBaseFonts(const nkgui::NkGuiFont *fallback, float32 fallbackPx, NkPlanUpload t, void *u) noexcept {
			sFallback = fallback;
			sFallbackPx = fallbackPx;
			if (sFontsReady) {
				nk_int32 n = 0;
				for (nk_size k = 0; k < kRoleCount; ++k)
					n += sLoaded[k] ? 1 : 0;
				return n;
			}
			sFontsReady = true;
			// contre-épreuve d'un banc : les polices du socle absentes, le repli mis à l'échelle partout
			const char *m = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
			if (m != nullptr && NkString(m) == "polices_absentes")
				return 0;
			nk_int32 n = 0;
			for (nk_size k = 0; k < kRoleCount; ++k) {
				const NkString path = NkString::Format("Resources/Fonts/newfonts/Inter_18pt-%s.ttf", kRoles[k].weight);
				sFonts[k].texId = kTexBase + static_cast<nk_uint32>(k);
				if (!sFonts[k].LoadFromFile(path.CStr(), kRoles[k].px, false) || !sFonts[k].Valid())
					continue;
				if (t != nullptr && !t(u, sFonts[k]))
					continue;
				sLoaded[k] = true;
				++n;
			}
			return n;
		}

		bool NkPlanBaseFontsLoaded() noexcept {
			for (nk_size k = 0; k < kRoleCount; ++k)
				if (!sLoaded[k])
					return false;
			return true;
		}

		float32 NkPlanLeading(NkPlanTextStyle t) noexcept {
			const nk_size k = static_cast<nk_size>(t) < kRoleCount ? static_cast<nk_size>(t) : 0;
			return kRoles[k].line;
		}

		float32 NkPlanTextWidth(NkPlanTextStyle t, const char *s) noexcept {
			const NkPlanFontView v = Font(t);
			if (!v.f || !s)
				return 0.f;
			return v.f->MeasureWidth(s) * v.ech;
		}

		float32 NkPlanText(nkgui::NkGuiDrawList &dl, NkPlanTextStyle t, float32 x, float32 y, const char *s, const NkColor &c, int align,
							float32 maxW) noexcept {
			const NkPlanFontView v = Font(t);
			if (!v.f || !s || !*s)
				return 0.f;
			const char *text = s;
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
				nk_size end = 0, i = 0;
				while (s[i] && i + 4 < sizeof(abrege)) {
					nk_size j = i + 1;
					while (s[j] && (static_cast<nk_uint8>(s[j]) & 0xC0u) == 0x80u)
						++j;
					if (v.f->MeasureWidth(s, s + j) * v.ech + wEll > maxW)
						break;
					end = j;
					i = j;
				}
				nk_size k = 0;
				for (; k < end; ++k)
					abrege[k] = s[k];
				for (const char *e = ell; *e && k + 1 < sizeof(abrege); ++e)
					abrege[k++] = *e;
				abrege[k] = '\0';
				text = abrege;
				w = v.f->MeasureWidth(text) * v.ech;
			}
			float32 x0 = x;
			if (align == 1)
				x0 = x - w * 0.5f;
			else if (align == 2)
				x0 = x - w;
			const float32 asc = v.f->Ascent() * v.ech, desc = math::NkFabs(v.f->Descent()) * v.ech;
			const float32 line = NkPlanLeading(t);
			const float32 base = math::NkFloor(y + (line - (asc + desc)) * 0.5f + asc + 0.5f);
			x0 = math::NkFloor(x0 + 0.5f);
			if (v.ech > 0.999f && v.ech < 1.001f)
				dl.AddText(v.f->Face(), v.f->TexId(), NkVec2{x0, base}, text, c);
			else
				dl.AddTextScaled(v.f->Face(), v.f->TexId(), NkVec2{x0, base}, text, c, v.ech);
			return w;
		}

		// ── LES ICÔNES (les chemins des maquettes, boîte de 24 ; R x y w h r : rectangle, O cx cy r : cercle) ────────
		namespace {
			struct NkPlanIconDef {
					const char *name;
					const char *path;
			};
			const NkPlanIconDef kIcons[] = {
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
					void End(bool closed) {
						if (n >= 2)
							dl->AddPolyline(pts, n, c, t, closed);
						n = 0;
					}
			};

			bool Chiffre(char c) {
				return c >= '0' && c <= '9';
			}

			bool Count(const char *&p, float32 &v) {
				while (*p == ' ' || *p == ',')
					++p;
				const char *start = p;
				bool neg = false;
				if (*p == '-' || *p == '+') {
					neg = *p == '-';
					++p;
				}
				if (!Chiffre(*p) && !(*p == '.' && Chiffre(p[1]))) {
					p = start;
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
			void Arc(NkPlanTrace &tr, float32 x1, float32 y1, float32 rx, float32 ry, bool large, bool orientation, float32 x2, float32 y2) {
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
				if (large == orientation)
					coef = -coef;
				const float32 cxp = coef * (rx * yp / ry), cyp = coef * (-(ry * xp / rx));
				const float32 cx = cxp + (x1 + x2) * 0.5f, cy = cyp + (y1 + y2) * 0.5f;
				const float32 a1 = math::NkAtan2((yp - cyp) / ry, (xp - cxp) / rx);
				const float32 a2 = math::NkAtan2((-yp - cyp) / ry, (-xp - cxp) / rx);
				float32 d = a2 - a1;
				const float32 pi = 3.14159265f;
				if (!orientation && d > 0.f)
					d -= 2.f * pi;
				else if (orientation && d < 0.f)
					d += 2.f * pi;
				nk_int32 segs = static_cast<nk_int32>(math::NkFabs(d) / (pi / 12.f)) + 1;
				if (segs < 4)
					segs = 4;
				for (nk_int32 i = 1; i <= segs; ++i) {
					const float32 a = a1 + d * static_cast<float32>(i) / static_cast<float32>(segs);
					tr.Point(cx + rx * math::NkCos(a), cy + ry * math::NkSin(a));
				}
			}

			void Cubic(NkPlanTrace &tr, float32 x0, float32 y0, float32 x1, float32 y1, float32 x2, float32 y2, float32 x3, float32 y3) {
				for (nk_int32 i = 1; i <= 10; ++i) {
					const float32 t = static_cast<float32>(i) / 10.f, u = 1.f - t;
					tr.Point(u * u * u * x0 + 3.f * u * u * t * x1 + 3.f * u * t * t * x2 + t * t * t * x3,
							 u * u * u * y0 + 3.f * u * u * t * y1 + 3.f * u * t * t * y2 + t * t * t * y3);
				}
			}

			void Path(NkPlanTrace &tr, const char *p) {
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
							if (!Count(p, a) || !Count(p, b))
								return;
							tr.End(false);
							cx = sx = bx + a;
							cy = sy = by + b;
							tr.Point(cx, cy);
							cmd = rel ? 'l' : 'L'; // les paires qui suivent sont des lignes
							ctl = false;
							break;
						case 'L':
						case 'l':
							if (!Count(p, a) || !Count(p, b))
								return;
							cx = bx + a;
							cy = by + b;
							tr.Point(cx, cy);
							ctl = false;
							break;
						case 'H':
						case 'h':
							if (!Count(p, a))
								return;
							cx = bx + a;
							tr.Point(cx, cy);
							ctl = false;
							break;
						case 'V':
						case 'v':
							if (!Count(p, a))
								return;
							cy = by + a;
							tr.Point(cx, cy);
							ctl = false;
							break;
						case 'Z':
						case 'z':
							tr.End(true);
							cx = sx;
							cy = sy;
							tr.Point(cx, cy);
							cmd = 0;
							ctl = false;
							break;
						case 'A':
						case 'a':
							if (!Count(p, a) || !Count(p, b) || !Count(p, c) || !Count(p, d) || !Count(p, e) || !Count(p, f) || !Count(p, g))
								return;
							Arc(tr, cx, cy, a, b, d > 0.5f, e > 0.5f, bx + f, by + g);
							cx = bx + f;
							cy = by + g;
							ctl = false;
							break;
						case 'C':
						case 'c':
							if (!Count(p, a) || !Count(p, b) || !Count(p, c) || !Count(p, d) || !Count(p, e) || !Count(p, f))
								return;
							Cubic(tr, cx, cy, bx + a, by + b, bx + c, by + d, bx + e, by + f);
							ctlx = bx + c;
							ctly = by + d;
							ctl = true;
							cx = bx + e;
							cy = by + f;
							break;
						case 'S':
						case 's': {
							if (!Count(p, c) || !Count(p, d) || !Count(p, e) || !Count(p, f))
								return;
							const float32 x1 = ctl ? 2.f * cx - ctlx : cx, y1 = ctl ? 2.f * cy - ctly : cy;
							Cubic(tr, cx, cy, x1, y1, bx + c, by + d, bx + e, by + f);
							ctlx = bx + c;
							ctly = by + d;
							ctl = true;
							cx = bx + e;
							cy = by + f;
							break;
						}
						case 'R': {
							if (!Count(p, a) || !Count(p, b) || !Count(p, c) || !Count(p, d) || !Count(p, e))
								return;
							tr.End(false);
							const float32 h = tr.t * 0.5f;
							tr.dl->AddRect(NkRect{tr.ox + a * tr.k - h, tr.oy + b * tr.k - h, c * tr.k + tr.t, d * tr.k + tr.t}, tr.c, tr.t, e * tr.k + h);
							break;
						}
						case 'O':
							if (!Count(p, a) || !Count(p, b) || !Count(p, c))
								return;
							tr.End(false);
							tr.dl->AddCircle(NkVec2{tr.ox + a * tr.k, tr.oy + b * tr.k}, c * tr.k, tr.c, tr.t);
							break;
						default:
							return; // commande inconnue : on s'arrête là plutôt que de boucler
					}
				}
				tr.End(false);
			}
		} // namespace

		bool NkPlanIcon(nkgui::NkGuiDrawList &dl, const char *name, const NkRect &box, const NkColor &c, float32 stroke) noexcept {
			if (!name)
				return false;
			for (const NkPlanIconDef &d : kIcons) {
				nk_size i = 0;
				while (d.name[i] && d.name[i] == name[i])
					++i;
				if (d.name[i] != name[i])
					continue;
				NkPlanTrace tr;
				tr.dl = &dl;
				tr.c = c;
				tr.t = stroke;
				tr.k = box.w / 24.f;
				tr.ox = box.x;
				tr.oy = box.y;
				Path(tr, d.path);
				return true;
			}
			return false;
		}

		// ── LES COMPOSANTS ────────────────────────────────────────────────────────────────────────────────────────
		namespace {
			NkColor Hover(const NkPlanPalette &p, const NkColor &background, bool hover, bool held) {
				if (held)
					return NkPlanBlend(background, NkColor{0, 0, 0, background.a}, 0.06f);
				if (hover)
					return NkPlanBlend(background, p.light ? NkColor{0, 0, 0, background.a} : NkColor{255, 255, 255, background.a}, 0.06f);
				return background;
			}
		} // namespace

		bool NkPlanZone(NkPlanBase &s, const char *id, const NkRect &r, bool *hover) noexcept {
			bool hov = false, held = false;
			const bool click = s.ui->ButtonBehavior(s.ui->GetId(id), r, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			if (hover)
				*hover = hov;
			s.Target(id, r);
			return click;
		}

		float32 NkPlanButtonWidth(const char *label, bool icon) noexcept {
			const float32 w = (label && *label) ? NkPlanTextWidth(NkPlanTextStyle::NK_PlanTextStyle_Label, label) : 0.f;
			return NkPlanSpace::E3 * 2.f + w + (icon ? (w > 0.f ? 16.f + NkPlanSpace::E2 : 16.f) : 0.f);
		}

		bool NkPlanButton(NkPlanBase &s, const char *id, const NkRect &r, const char *label, NkPlanKind g, const char *icon, bool active) noexcept {
			const NkPlanPalette &p = *s.p;
			bool hov = false, held = false, click = false;
			if (active)
				click = s.ui->ButtonBehavior(s.ui->GetId(id), r, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			s.Target(id, r);
			nkgui::NkGuiDrawList &dl = s.DL();
			NkColor text = p.text;
			switch (g) {
				case NkPlanKind::NK_PlanKind_Primary:
					dl.AddRectFilled(r, Hover(p, active ? p.accent : p.eleve, hov, held), NkPlanRadius::Md);
					text = active ? p.surAccent : p.inactive;
					break;
				case NkPlanKind::NK_PlanKind_Secondary:
					dl.AddRectFilled(r, Hover(p, p.eleve, hov, held), NkPlanRadius::Md);
					dl.AddRect(r, p.edge, 1.f, NkPlanRadius::Md);
					break;
				case NkPlanKind::NK_PlanKind_Subtle:
					if (hov)
						dl.AddRectFilled(r, p.softNeutral, NkPlanRadius::Md);
					break;
				case NkPlanKind::NK_PlanKind_Danger:
					if (hov)
						dl.AddRectFilled(r, p.softError, NkPlanRadius::Md);
					dl.AddRect(r, NkPlanAlpha(p.error, 115), 1.f, NkPlanRadius::Md);
					text = p.error;
					break;
			}
			if (!active && g != NkPlanKind::NK_PlanKind_Primary)
				text = p.inactive;
			const bool hasText = label && *label;
			const float32 wt = hasText ? NkPlanTextWidth(NkPlanTextStyle::NK_PlanTextStyle_Label, label) : 0.f;
			const float32 wi = icon ? 16.f : 0.f;
			const float32 gap = (icon && hasText) ? NkPlanSpace::E2 : 0.f;
			float32 x = r.x + (r.w - (wt + wi + gap)) * 0.5f;
			if (icon) {
				NkPlanIcon(dl, icon, NkRect{math::NkFloor(x + 0.5f), math::NkFloor(r.y + (r.h - 16.f) * 0.5f + 0.5f), 16.f, 16.f}, text);
				x += wi + gap;
			}
			if (hasText)
				NkPlanText(dl, NkPlanTextStyle::NK_PlanTextStyle_Label, x, r.y + (r.h - 20.f) * 0.5f, label, text, 0, r.w - NkPlanSpace::E3);
			return click;
		}

		bool NkPlanButtonIcon(NkPlanBase &s, const char *id, const NkRect &r, const char *icon, bool chosen, float32 iconSize) noexcept {
			const NkPlanPalette &p = *s.p;
			bool hov = false, held = false;
			const bool click = s.ui->ButtonBehavior(s.ui->GetId(id), r, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &hov, &held);
			s.Target(id, r);
			nkgui::NkGuiDrawList &dl = s.DL();
			if (chosen) {
				dl.AddRectFilled(r, p.softAccent, NkPlanRadius::Lg - 2.f);
				dl.AddRect(r, p.accent, 1.f, NkPlanRadius::Lg - 2.f);
			} else if (hov) {
				dl.AddRectFilled(r, p.softNeutral, NkPlanRadius::Lg - 2.f);
			}
			const NkColor c = chosen ? p.accentText : (hov ? p.text : p.subtle);
			NkPlanIcon(dl, icon, NkRect{math::NkFloor(r.x + (r.w - iconSize) * 0.5f + 0.5f), math::NkFloor(r.y + (r.h - iconSize) * 0.5f + 0.5f), iconSize, iconSize}, c);
			return click;
		}

		float32 NkPlanBadgeWidth(const char *word, bool point) noexcept {
			return NkPlanSpace::E2 * 2.f + (point ? 8.f + 6.f : 0.f) + NkPlanTextWidth(NkPlanTextStyle::NK_PlanTextStyle_Caption, word);
		}

		float32 NkPlanBadge(NkPlanBase &s, float32 x, float32 y, NkPlanTone tone, const char *word, bool point) noexcept {
			const NkPlanPalette &p = *s.p;
			NkColor fg = p.subtle, bg = p.softNeutral;
			switch (tone) {
				case NkPlanTone::NK_PlanTone_Info:
					fg = p.info;
					bg = p.softInfo;
					break;
				case NkPlanTone::NK_PlanTone_Ok:
					fg = p.ok;
					bg = p.okSoft;
					break;
				case NkPlanTone::NK_PlanTone_Attention:
					fg = p.attention;
					bg = p.softAttention;
					break;
				case NkPlanTone::NK_PlanTone_Error:
					fg = p.error;
					bg = p.softError;
					break;
				case NkPlanTone::NK_PlanTone_Ai:
					fg = p.ia;
					bg = p.aiSoft;
					break;
				default:
					break;
			}
			const float32 w = NkPlanBadgeWidth(word, point);
			nkgui::NkGuiDrawList &dl = s.DL();
			dl.AddRectFilled(NkRect{x, y, w, 22.f}, bg, NkPlanRadius::Sm);
			float32 tx = x + NkPlanSpace::E2;
			if (point) {
				dl.AddCircleFilled(NkVec2{tx + 4.f, y + 11.f}, 4.f, fg);
				tx += 14.f;
			}
			NkPlanText(dl, NkPlanTextStyle::NK_PlanTextStyle_Caption, tx, y + 3.f, word, fg);
			return w;
		}

		bool NkPlanSegment(NkPlanBase &s, const char *id, const NkRect &r, const char *const *options, nk_int32 n, nk_int32 &chosen) noexcept {
			if (n <= 0)
				return false;
			const NkPlanPalette &p = *s.p;
			nkgui::NkGuiDrawList &dl = s.DL();
			dl.AddRectFilled(r, p.light ? p.eleve : p.input, NkPlanRadius::Md);
			if (!p.light)
				dl.AddRect(r, p.edge, 1.f, NkPlanRadius::Md);
			const float32 w = (r.w - 4.f - 2.f * static_cast<float32>(n - 1)) / static_cast<float32>(n);
			bool change = false;
			for (nk_int32 k = 0; k < n; ++k) {
				const NkRect o{r.x + 2.f + static_cast<float32>(k) * (w + 2.f), r.y + 2.f, w, r.h - 4.f};
				const NkString name = NkString::Format("%s.%d", id, static_cast<int>(k));
				bool hov = false;
				if (NkPlanZone(s, name.CStr(), o, &hov) && chosen != k) {
					chosen = k;
					change = true;
				}
				if (k == chosen) {
					dl.AddRectFilled(o, p.light ? p.card : p.eleve, NkPlanRadius::Sm);
					dl.AddRect(o, p.edge, 1.f, NkPlanRadius::Sm);
				}
				NkPlanText(dl, NkPlanTextStyle::NK_PlanTextStyle_SmallMedium, o.x + o.w * 0.5f, o.y + (o.h - 18.f) * 0.5f, options[k],
							k == chosen ? p.text : (hov ? p.text : p.subtle), 1, o.w - 4.f);
			}
			return change;
		}

		float32 NkPlanChipWidth(const char *word) noexcept {
			return NkPlanSpace::E3 * 2.f + NkPlanTextWidth(NkPlanTextStyle::NK_PlanTextStyle_SmallMedium, word);
		}

		bool NkPlanChip(NkPlanBase &s, const char *id, float32 x, float32 y, const char *word, bool chosen, float32 *width) noexcept {
			const NkPlanPalette &p = *s.p;
			const float32 w = NkPlanChipWidth(word);
			if (width)
				*width = w;
			const NkRect r{x, y, w, 28.f};
			bool hov = false;
			const bool click = NkPlanZone(s, id, r, &hov);
			nkgui::NkGuiDrawList &dl = s.DL();
			if (chosen) {
				dl.AddRectFilled(r, p.softAccent, 14.f);
			} else {
				if (hov)
					dl.AddRectFilled(r, p.softNeutral, 14.f);
				dl.AddRect(r, p.edge, 1.f, 14.f);
			}
			NkPlanText(dl, NkPlanTextStyle::NK_PlanTextStyle_SmallMedium, x + NkPlanSpace::E3, y + 5.f, word, chosen ? p.accentText : p.subtle);
			return click;
		}

		void NkPlanCard(NkPlanBase &s, const NkRect &r, float32 radius) noexcept {
			nkgui::NkGuiDrawList &dl = s.DL();
			dl.AddRectFilled(r, s.p->card, radius);
			dl.AddRect(r, s.p->edge, 1.f, radius);
		}

		void NkPlanFloatingPanel(NkPlanBase &s, const NkRect &r, float32 radius) noexcept {
			nkgui::NkGuiDrawList &dl = s.DL();
			// l'ombre : trois voiles qui s'élargissent vers le bas (une ombre seulement pour ce qui flotte, SOCLE § 5)
			const nk_uint8 a = s.p->light ? 10 : 28;
			for (int i = 3; i >= 1; --i) {
				const float32 e = static_cast<float32>(i) * 3.f;
				dl.AddRectFilled(NkRect{r.x - e * 0.5f, r.y + e * 0.6f, r.w + e, r.h + e * 0.6f}, NkColor{0, 0, 0, a}, radius + e * 0.5f);
			}
			dl.AddRectFilled(r, s.p->light ? s.p->card : s.p->panneau, radius);
			dl.AddRect(r, s.p->edge, 1.f, radius);
		}

		void NkPlanBulle(NkPlanBase &s, float32 x, float32 y, const char *text, const char *key) noexcept {
			nkgui::NkGuiDrawList &dl = s.DL();
			const float32 wt = NkPlanTextWidth(NkPlanTextStyle::NK_PlanTextStyle_Caption, text);
			const float32 wk = key ? NkPlanTextWidth(NkPlanTextStyle::NK_PlanTextStyle_Caption, key) + 12.f : 0.f;
			const float32 w = NkPlanSpace::E2 * 2.f + wt + (key ? NkPlanSpace::E2 + wk : 0.f);
			const NkRect r{x, y, w, 28.f};
			dl.AddRectFilled(NkRect{r.x, r.y + 2.f, r.w, r.h}, NkColor{0, 0, 0, 40}, NkPlanRadius::Md);
			dl.AddRectFilled(r, NkColor{43, 43, 43, 245}, NkPlanRadius::Md);
			NkPlanText(dl, NkPlanTextStyle::NK_PlanTextStyle_Caption, x + NkPlanSpace::E2, y + 6.f, text, NkColor{255, 255, 255, 255});
			if (key) {
				const NkRect k{x + NkPlanSpace::E2 + wt + NkPlanSpace::E2, y + 5.f, wk, 18.f};
				dl.AddRectFilled(k, NkColor{255, 255, 255, 36}, NkPlanRadius::Sm);
				NkPlanText(dl, NkPlanTextStyle::NK_PlanTextStyle_Caption, k.x + k.w * 0.5f, y + 6.f, key, NkColor{255, 255, 255, 255}, 1);
			}
		}

		void NkPlanRuleH(NkPlanBase &s, float32 x, float32 y, float32 w) noexcept {
			s.DL().AddRectFilled(NkRect{x, y, w, 1.f}, s.p->edge);
		}

		void NkPlanRuleV(NkPlanBase &s, float32 x, float32 y, float32 h) noexcept {
			s.DL().AddRectFilled(NkRect{x, y, 1.f, h}, s.p->edge);
		}

	} // namespace planapp
} // namespace nkentseu
