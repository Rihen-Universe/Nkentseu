// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanSheet.h — EN-TÊTE INTERNE du module : la feuille A3 à la charte Rihen (repère, textes, cotes,
// usages, cadre et cartouche), partagée par le dessin des niveaux (NkPlanDrawing.cpp) et par les façades et les
// coupes (NkPlanElevations.cpp). Les autres modules ne l'incluent pas : leur porte est NkPlanDrawing.h.
// Déplacé le 23/12/2026 depuis l'espace anonyme de NkPlanDrawing.cpp (des fonctions « inline » dans l'espace
// nkentseu::plan::feuille), sans changer un octet des feuilles : les dossiers HTML de la maison inventée, de
// l'appartement meublé et des deux plans relus hors dépôt ont la même empreinte avant et après le déplacement.
// Tout est en entiers : les longueurs réelles en dix-millièmes de mètre, la feuille en centièmes de millimètre.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {
		namespace sheet {
			// ---------------- la feuille (centièmes de mm)
			inline constexpr nk_int64 kW = 42000, kH = 29700;			  // A3 paysage
			inline constexpr nk_int64 kZx0 = 3800, kZx1 = 28000;		  // la zone du plan (les cotes à gauche et en bas)
			inline constexpr nk_int64 kZy0 = 3400, kZy1 = 25000;
			inline constexpr nk_int64 kColumn = 30000;				  // la colonne de droite : légende, surfaces
			inline constexpr nk_int64 kScales[] = {50, 75, 100, 125, 150, 200, 250, 500, 1000};

			inline nk_int64 DivRound(nk_int64 a, nk_int64 b) {
				return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b);
			}

			inline NkString IntText(nk_int64 v) {
				return NkPlanNumberText(v * NK_PLAN_UNITS_PER_METER);
			}

			/// Des centièmes de mm en mm : « 123.45 », « 7.5 », « 12 ».
			inline NkString C(nk_int64 c) {
				const bool neg = c < 0;
				const nk_int64 a = neg ? -c : c;
				NkString s;
				if (neg)
					s.Append('-');
				s.Append(IntText(a / 100));
				const nk_int64 f = a % 100;
				if (f) {
					s.Append('.');
					s.Append(static_cast<char>('0' + static_cast<int>(f / 10)));
					if (f % 10)
						s.Append(static_cast<char>('0' + static_cast<int>(f % 10)));
				}
				return s;
			}

			/// Une longueur réelle en mètres à deux décimales, à la française (« 4,85 »).
			inline NkString Meters(nk_int64 u) {
				const nk_int64 cm = DivRound(u < 0 ? -u : u, 100);
				NkString s = u < 0 ? NkString("-") : NkString();
				s.Append(IntText(cm / 100));
				s.Append(',');
				s.Append(static_cast<char>('0' + static_cast<int>((cm % 100) / 10)));
				s.Append(static_cast<char>('0' + static_cast<int>(cm % 10)));
				return s;
			}

			/// Des quarts en m² à quatre décimales, point décimal (l'attribut data-surface, comme le prototype).
			inline NkString M2Attribute(nk_int64 quarters) {
				const nk_int64 dm = DivRound(quarters, 40000); // 1e-4 m² = 40 000 quarts
				NkString s;
				s.Append(IntText(dm / 10000));
				s.Append('.');
				const nk_int64 f = dm % 10000;
				s.Append(static_cast<char>('0' + static_cast<int>(f / 1000)));
				s.Append(static_cast<char>('0' + static_cast<int>((f / 100) % 10)));
				s.Append(static_cast<char>('0' + static_cast<int>((f / 10) % 10)));
				s.Append(static_cast<char>('0' + static_cast<int>(f % 10)));
				return s;
			}

			inline NkString Xml(const NkString &t) {
				NkString o;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i) {
					const char c = p[i];
					if (c == '&')
						o.Append("&amp;");
					else if (c == '<')
						o.Append("&lt;");
					else if (c == '>')
						o.Append("&gt;");
					else if (c == '"')
						o.Append("&quot;");
					else
						o.Append(c);
				}
				return o;
			}

			/// Les lignes d'un nom (« Salle\nd'eau »).
			inline void Lines(const NkString &t, NkVector<NkString> &L) {
				L.Clear();
				NkString courtyard;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i) {
					if (p[i] == '\n') {
						L.PushBack(courtyard);
						courtyard = NkString();
					} else
						courtyard.Append(p[i]);
				}
				L.PushBack(courtyard);
			}

			inline NkString SingleLine(const NkString &t) {
				NkString o;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i)
					o.Append(p[i] == '\n' ? ' ' : p[i]);
				return o;
			}

			// ---------------- les usages : nom, couleur du sol, motif
			struct Usage {
				const char *type, *name, *background, *pattern;
			};
			inline constexpr Usage kUses[] = {
				{"chambre", "Chambre", "#E8D3A9", "lames"},
				{"sejour", "Séjour", "#F2E4C9", "carreaux"},
				{"cuisine", "Cuisine", "#E9B996", "carreaux"},
				{"eau", "Pièce d'eau", "#BFE0EA", "carreaux"},
				{"circ", "Circulation", "#E5E1D8", nullptr},
				{"escalier", "Escalier", "#CDA67A", "lames"},
				{"bureau", "Bureau", "#D5E6CB", nullptr},
				{"studio", "Studio", "#D9E8C4", "lames"},
				{"dressing", "Dressing", "#DED5EA", nullptr},
				{"magasin", "Rangement", "#DCD6EA", nullptr},
				{"tech", "Technique", "#D2D2CF", nullptr},
				{"gaine", "Gaine", "#C4C4C0", "hachures"},
				{"garage", "Garage", "#C8CDD3", nullptr},
				{"cinema", "Cinéma", "#CF9494", nullptr},
				{"cine", "Cinéma", "#CF9494", nullptr},
				{"sport", "Sport", "#A9D4C4", nullptr},
				{"sale", "Salle", "#E6D9C2", "carreaux"},
				{"public", "Accueil du public", "#E9DCC8", "carreaux"},
				{"terrasse", "Terrasse", "#CBB89B", "lames"},
				{"loggia", "Loggia", "#C9B79E", "lames"},
				{"porche", "Porche", "#D3C3A8", nullptr},
				{"galerie", "Galerie", "#D6CDB8", "lames"},
				{"plante", "Jardinière", "#A9CB8C", "hachures"},
				{"cuisine_ext", "Cuisine extérieure", "#D9A07E", "carreaux"},
				{"escalier_ext", "Escalier extérieur", "#C7B79D", "lames"},
				{"vide", "Vide", "#FFFFFF", "hachures"},
			};
			inline constexpr Usage kOther = {"", "", "#ECECEC", nullptr};

			inline const Usage &UsageOf(const NkString &type) {
				for (const Usage &u : kUses)
					if (type == u.type)
						return u;
				return kOther;
			}

			// ---------------- la feuille et son repère
			struct Sheet {
				NkString o;
				nk_int64 scale = 100, ox = 0, oy = 0;
				nk_int64 X(nk_int64 u) const {
					return ox + DivRound(u * 10, scale);
				}
				nk_int64 Y(nk_int64 u) const {
					return oy - DivRound(u * 10, scale);
				}
				nk_int64 L(nk_int64 u) const {
					return DivRound(u * 10, scale);
				}
				void RectF(nk_int64 x, nk_int64 y, nk_int64 w, nk_int64 h, const char *background, const char *extra = "") {
					o += NkString("<rect x=\"") + C(x) + "\" y=\"" + C(y) + "\" width=\"" + C(w) + "\" height=\"" + C(h) +
						 "\" fill=\"" + background + "\"" + extra + "/>\n";
				}
				/// Un rectangle réel (unités).
				void Rect(const NkPlanRect &r, const char *background, const char *extra = "") {
					RectF(X(r.x0), Y(r.y1), L(r.x1 - r.x0), L(r.y1 - r.y0), background, extra);
				}
				/// (version 3) Un polygone en coordonnées de FEUILLE : xy = x0, y0, x1, y1...
				void PolyF(const NkVector<nk_int64> &xy, const char *background, const char *extra = "") {
					o += "<polygon points=\"";
					for (nk_size i = 0; i + 1 < xy.Size(); i += 2) {
						if (i)
							o += " ";
						o += C(xy[i]) + "," + C(xy[i + 1]);
					}
					o += NkString("\" fill=\"") + background + "\"" + extra + "/>\n";
				}
				/// (version 3) Un polygone réel en DEMI-unités (les contours des formes).
				void PolyHalfUnits(const NkVector<NkPlanPoint> &p, const char *background, const char *extra = "") {
					NkVector<nk_int64> xy;
					for (nk_size i = 0; i < p.Size(); ++i) {
						xy.PushBack(ox + DivRound(p[i].x * 10, 2 * scale));
						xy.PushBack(oy - DivRound(p[i].y * 10, 2 * scale));
					}
					PolyF(xy, background, extra);
				}
				void LineF(nk_int64 x1, nk_int64 y1, nk_int64 x2, nk_int64 y2, const char *c, const char *e,
							const char *extra = "") {
					o += NkString("<line x1=\"") + C(x1) + "\" y1=\"" + C(y1) + "\" x2=\"" + C(x2) + "\" y2=\"" + C(y2) +
						 "\" stroke=\"" + c + "\" stroke-width=\"" + e + "\"" + extra + "/>\n";
				}
				void TextF(nk_int64 x, nk_int64 y, const NkString &t, const char *h, const char *c = "#1E1E1E",
							const char *anchor = "start", bool bold = false, bool halo = false, bool vertical = false,
							const char *extra = "") {
					o += NkString("<text x=\"") + C(x) + "\" y=\"" + C(y) + "\" font-size=\"" + h + "\" fill=\"" + c +
						 "\" text-anchor=\"" + anchor + "\"" + (bold ? " font-weight=\"700\"" : "") +
						 (halo ? " stroke=\"#fff\" stroke-width=\"0.8\" paint-order=\"stroke\" stroke-linejoin=\"round\"" : "") +
						 (vertical ? NkString(" transform=\"rotate(-90 ") + C(x) + " " + C(y) + ")\"" : NkString()) + extra +
						 ">" + Xml(t) + "</text>\n";
				}
				/// Une cote horizontale (axe x) ou verticale, en coordonnées de FEUILLE : de a à b, sur la ligne « pos ».
				void DimensionF(nk_int64 a, nk_int64 b, nk_int64 pos, bool horizontal, const NkString &text) {
					const nk_int64 d = 80; // le trait oblique : 0,8 mm de part et d'autre
					if (horizontal) {
						LineF(a, pos, b, pos, "#6E6E6E", "0.13");
						LineF(a - d, pos + d, a + d, pos - d, "#1E1E1E", "0.25");
						LineF(b - d, pos + d, b + d, pos - d, "#1E1E1E", "0.25");
						TextF((a + b) / 2, pos - 80, text, "2", "#333", "middle");
					} else {
						LineF(pos, a, pos, b, "#6E6E6E", "0.13");
						LineF(pos - d, a + d, pos + d, a - d, "#1E1E1E", "0.25");
						LineF(pos - d, b + d, pos + d, b - d, "#1E1E1E", "0.25");
						TextF(pos - 80, (a + b) / 2, text, "2", "#333", "middle", false, false, true);
					}
				}
			};

			inline void Sort(NkVector<nk_int64> &v) {
				for (nk_size i = 1; i < v.Size(); ++i) {
					const nk_int64 x = v[i];
					nk_size j = i;
					while (j > 0 && v[j - 1] > x) {
						v[j] = v[j - 1];
						--j;
					}
					v[j] = x;
				}
				nk_size k = 0;
				for (nk_size i = 0; i < v.Size(); ++i)
					if (k == 0 || v[k - 1] != v[i])
						v[k++] = v[i];
				v.Resize(k);
			}

			/// (version 3) Le rectangle (unités) qui contient une forme : son cercle entier pour un arc, le toit avec son
			/// débord, l'escalier tournant à son rayon extérieur.
			inline NkPlanRect ShapeExtent(const NkPlanShape &f) {
				nk_int64 r = f.r;
				switch (f.kind) {
					case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall: {
						NkPlanRect b{f.points[0].x, f.points[0].y, f.points[0].x, f.points[0].y};
						for (nk_size i = 1; i < f.points.Size(); ++i) {
							b.x0 = f.points[i].x < b.x0 ? f.points[i].x : b.x0;
							b.y0 = f.points[i].y < b.y0 ? f.points[i].y : b.y0;
							b.x1 = f.points[i].x > b.x1 ? f.points[i].x : b.x1;
							b.y1 = f.points[i].y > b.y1 ? f.points[i].y : b.y1;
						}
						return b;
					}
					case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
					case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof:
					case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: // (FORMES-2) le débord, ou la demi-épaisseur des murs : moins de 1 mm à 1/100
						return NkPlanRect{f.rect.x0 - f.overhang, f.rect.y0 - f.overhang, f.rect.x1 + f.overhang, f.rect.y1 + f.overhang};
					case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair:
						r = f.r2;
						break;
					default:
						break;
				}
				return NkPlanRect{f.cx - r, f.cy - r, f.cx + r, f.cy + r};
			}

			inline bool Box(const NkPlanLevel &n, NkPlanRect &bb) {
				bool first = true;
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
						const NkPlanRect &r = n.rooms[i].rects[k];
						if (first) {
							bb = r;
							first = false;
						} else {
							bb.x0 = r.x0 < bb.x0 ? r.x0 : bb.x0;
							bb.y0 = r.y0 < bb.y0 ? r.y0 : bb.y0;
							bb.x1 = r.x1 > bb.x1 ? r.x1 : bb.x1;
							bb.y1 = r.y1 > bb.y1 ? r.y1 : bb.y1;
						}
					}
				// (version 3) les formes du niveau aussi
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					const NkPlanRect r = ShapeExtent(n.shapes[i]);
					if (first) {
						bb = r;
						first = false;
					} else {
						bb.x0 = r.x0 < bb.x0 ? r.x0 : bb.x0;
						bb.y0 = r.y0 < bb.y0 ? r.y0 : bb.y0;
						bb.x1 = r.x1 > bb.x1 ? r.x1 : bb.x1;
						bb.y1 = r.y1 > bb.y1 ? r.y1 : bb.y1;
					}
				}
				return !first;
			}

			/// La pièce qui contient le point (strictement), ou « dehors ».
			inline NkString In(const NkPlanLevel &n, nk_int64 x, nk_int64 y) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
						const NkPlanRect &r = n.rooms[i].rects[k];
						if (r.x0 < x && x < r.x1 && r.y0 < y && y < r.y1)
							return n.rooms[i].id;
					}
				return NkString("dehors");
			}

			/// Un point réel le long d'un mur : « le » sur la ligne (pos), « t » le long du mur. Rend (x, y).
			inline void Point(NkPlanOrientation s, nk_int64 pos, nk_int64 t, nk_int64 &x, nk_int64 &y) {
				if (s == NkPlanOrientation::NK_PlanOrientation_V) {
					x = pos;
					y = t;
				} else {
					x = t;
					y = pos;
				}
			}

			inline constexpr const char *kPatterns =
				"<pattern id=\"lames\" width=\"6\" height=\"1.4\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 1.4H6M3 0V0.7M0 0.7V1.4\" "
				"stroke=\"#000\" stroke-opacity=\"0.13\" stroke-width=\"0.12\" fill=\"none\"/></pattern>\n"
				"<pattern id=\"carreaux\" width=\"3\" height=\"3\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 0H3M0 0V3\" "
				"stroke=\"#000\" stroke-opacity=\"0.12\" stroke-width=\"0.12\" fill=\"none\"/></pattern>\n"
				"<pattern id=\"hachures\" width=\"2\" height=\"2\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 2L2 0\" "
				"stroke=\"#000\" stroke-opacity=\"0.28\" stroke-width=\"0.15\" fill=\"none\"/></pattern>\n";

			/// Le cadre, le titre et son sous-titre, le nord (si le plan a un terrain), l'échelle graphique de 5 m (à
			/// l'échelle de la feuille) et le cartouche « RIHEN · NKPlan » avec la page « numero/total ». Commun à
			/// toutes les feuilles du dossier (niveaux, façades, coupes).
			inline void FrameAndTitleBlock(Sheet &f, const NkPlanDocument &doc, const NkString &nameBuilding,
										 const NkString &underTitle, nk_int32 number, nk_int32 total) {
				NkString &o = f.o;
				o += "<rect x=\"7\" y=\"7\" width=\"406\" height=\"283\" fill=\"none\" stroke=\"#1E1E1E\" stroke-width=\"0.4\"/>\n";
				f.TextF(1300, 1750, doc.title.Empty() ? NkString("Plan") : doc.title, "6", "#0A4F57", "start", true);
				f.TextF(1300, 2350, underTitle, "3", "#444");
				if (doc.aTerrain)
					o += NkString("<g transform=\"translate(394 23) rotate(-") + NkPlanNumberText(doc.terrain.north) +
						 ")\"><circle r=\"9\" fill=\"#fff\" stroke=\"#1E1E1E\" stroke-width=\"0.25\"/>"
						 "<polygon points=\"0,-8.2 -2.88,4.05 0,1.8\" fill=\"#1E1E1E\"/>"
						 "<polygon points=\"0,-8.2 2.88,4.05 0,1.8\" fill=\"#fff\" stroke=\"#1E1E1E\" stroke-width=\"0.25\"/>"
						 "<text y=\"-10\" font-size=\"4\" font-weight=\"700\" text-anchor=\"middle\">N</text></g>\n";
				const nk_int64 u = DivRound(100000, f.scale); // 1 m à l'échelle, en centièmes de mm
				for (nk_int64 k = 0; k < 5; ++k)
					f.RectF(1600 + k * u, 27400, u, 160, k % 2 == 0 ? "#1E1E1E" : "#fff", " stroke=\"#1E1E1E\" stroke-width=\"0.18\"");
				f.TextF(1600, 27300, "0", "2.3");
				f.TextF(1600 + 5 * u, 27300, "5 m", "2.3", "#1E1E1E", "middle");
				const nk_int64 cx = kW - 700 - 12800, cy = kH - 700 - 2500;
				f.RectF(cx, cy, 12800, 2500, "#fff", " stroke=\"#1E1E1E\" stroke-width=\"0.4\"");
				f.LineF(cx + 10000, cy, cx + 10000, kH - 700, "#1E1E1E", "0.3");
				f.TextF(cx + 300, cy + 550, "RIHEN · NKPlan", "3.4", "#1E1E1E", "start", true);
				f.TextF(cx + 300, cy + 1000, doc.title.Empty() ? nameBuilding : doc.title, "2.7");
				f.TextF(cx + 300, cy + 1450,
						 (doc.status.Empty() ? NkString("ESQUISSE") : doc.status) + (doc.date.Empty() ? NkString() : NkString(" du ") + doc.date) +
							 ", pas un plan d'exécution.",
						 "2.5", "#B8392B", "start", true);
				f.TextF(cx + 300, cy + 1830, "Architecte, étude de sol et ingénieur structure nécessaires", "2.3");
				f.TextF(cx + 300, cy + 2170, "avant de construire.", "2.3");
				f.TextF(cx + 11400, cy + 1100, IntText(number) + "/" + IntText(total), "6", "#0A4F57", "middle", true);
				f.TextF(cx + 11400, cy + 1700, NkString("Échelle 1:") + IntText(f.scale), "2.6", "#1E1E1E", "middle");
				f.TextF(cx + 11400, cy + 2100, "A3", "2.4", "#1E1E1E", "middle");
			}

		} // namespace sheet
	} // namespace plan
} // namespace nkentseu
