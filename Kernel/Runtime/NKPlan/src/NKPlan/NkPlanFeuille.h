// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanFeuille.h — EN-TÊTE INTERNE du module : la feuille A3 à la charte Rihen (repère, textes, cotes,
// usages, cadre et cartouche), partagée par le dessin des niveaux (NkPlanDessin.cpp) et par les façades et les
// coupes (NkPlanElevations.cpp). Les autres modules ne l'incluent pas : leur porte est NkPlanDessin.h.
// Déplacé le 23/12/2026 depuis l'espace anonyme de NkPlanDessin.cpp (des fonctions « inline » dans l'espace
// nkentseu::plan::feuille), sans changer un octet des feuilles : les dossiers HTML de la maison inventée, de
// l'appartement meublé et des deux plans relus hors dépôt ont la même empreinte avant et après le déplacement.
// Tout est en entiers : les longueurs réelles en dix-millièmes de mètre, la feuille en centièmes de millimètre.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {
		namespace feuille {
			// ---------------- la feuille (centièmes de mm)
			inline constexpr nk_int64 kW = 42000, kH = 29700;			  // A3 paysage
			inline constexpr nk_int64 kZx0 = 3800, kZx1 = 28000;		  // la zone du plan (les cotes à gauche et en bas)
			inline constexpr nk_int64 kZy0 = 3400, kZy1 = 25000;
			inline constexpr nk_int64 kColonne = 30000;				  // la colonne de droite : légende, surfaces
			inline constexpr nk_int64 kEchelles[] = {50, 75, 100, 125, 150, 200, 250, 500, 1000};

			inline nk_int64 DivArr(nk_int64 a, nk_int64 b) {
				return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b);
			}

			inline NkString Ent(nk_int64 v) {
				return NkPlanNombreTexte(v * NK_PLAN_PAR_METRE);
			}

			/// Des centièmes de mm en mm : « 123.45 », « 7.5 », « 12 ».
			inline NkString C(nk_int64 c) {
				const bool neg = c < 0;
				const nk_int64 a = neg ? -c : c;
				NkString s;
				if (neg)
					s.Append('-');
				s.Append(Ent(a / 100));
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
			inline NkString Metres(nk_int64 u) {
				const nk_int64 cm = DivArr(u < 0 ? -u : u, 100);
				NkString s = u < 0 ? NkString("-") : NkString();
				s.Append(Ent(cm / 100));
				s.Append(',');
				s.Append(static_cast<char>('0' + static_cast<int>((cm % 100) / 10)));
				s.Append(static_cast<char>('0' + static_cast<int>(cm % 10)));
				return s;
			}

			/// Des quarts en m² à quatre décimales, point décimal (l'attribut data-surface, comme le prototype).
			inline NkString M2Attribut(nk_int64 quarts) {
				const nk_int64 dm = DivArr(quarts, 40000); // 1e-4 m² = 40 000 quarts
				NkString s;
				s.Append(Ent(dm / 10000));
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
			inline void Lignes(const NkString &t, NkVector<NkString> &L) {
				L.Clear();
				NkString cour;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i) {
					if (p[i] == '\n') {
						L.PushBack(cour);
						cour = NkString();
					} else
						cour.Append(p[i]);
				}
				L.PushBack(cour);
			}

			inline NkString SurUneLigne(const NkString &t) {
				NkString o;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i)
					o.Append(p[i] == '\n' ? ' ' : p[i]);
				return o;
			}

			// ---------------- les usages : nom, couleur du sol, motif
			struct Usage {
				const char *type, *nom, *fond, *motif;
			};
			inline constexpr Usage kUsages[] = {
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
			inline constexpr Usage kAutre = {"", "", "#ECECEC", nullptr};

			inline const Usage &UsageDe(const NkString &type) {
				for (const Usage &u : kUsages)
					if (type == u.type)
						return u;
				return kAutre;
			}

			// ---------------- la feuille et son repère
			struct Feuille {
				NkString o;
				nk_int64 ech = 100, ox = 0, oy = 0;
				nk_int64 X(nk_int64 u) const {
					return ox + DivArr(u * 10, ech);
				}
				nk_int64 Y(nk_int64 u) const {
					return oy - DivArr(u * 10, ech);
				}
				nk_int64 L(nk_int64 u) const {
					return DivArr(u * 10, ech);
				}
				void RectF(nk_int64 x, nk_int64 y, nk_int64 w, nk_int64 h, const char *fond, const char *extra = "") {
					o += NkString("<rect x=\"") + C(x) + "\" y=\"" + C(y) + "\" width=\"" + C(w) + "\" height=\"" + C(h) +
						 "\" fill=\"" + fond + "\"" + extra + "/>\n";
				}
				/// Un rectangle réel (unités).
				void Rect(const NkPlanRect &r, const char *fond, const char *extra = "") {
					RectF(X(r.x0), Y(r.y1), L(r.x1 - r.x0), L(r.y1 - r.y0), fond, extra);
				}
				/// (version 3) Un polygone en coordonnées de FEUILLE : xy = x0, y0, x1, y1...
				void PolyF(const NkVector<nk_int64> &xy, const char *fond, const char *extra = "") {
					o += "<polygon points=\"";
					for (nk_size i = 0; i + 1 < xy.Size(); i += 2) {
						if (i)
							o += " ";
						o += C(xy[i]) + "," + C(xy[i + 1]);
					}
					o += NkString("\" fill=\"") + fond + "\"" + extra + "/>\n";
				}
				/// (version 3) Un polygone réel en DEMI-unités (les contours des formes).
				void PolyDemi(const NkVector<NkPlanPoint> &p, const char *fond, const char *extra = "") {
					NkVector<nk_int64> xy;
					for (nk_size i = 0; i < p.Size(); ++i) {
						xy.PushBack(ox + DivArr(p[i].x * 10, 2 * ech));
						xy.PushBack(oy - DivArr(p[i].y * 10, 2 * ech));
					}
					PolyF(xy, fond, extra);
				}
				void LigneF(nk_int64 x1, nk_int64 y1, nk_int64 x2, nk_int64 y2, const char *c, const char *e,
							const char *extra = "") {
					o += NkString("<line x1=\"") + C(x1) + "\" y1=\"" + C(y1) + "\" x2=\"" + C(x2) + "\" y2=\"" + C(y2) +
						 "\" stroke=\"" + c + "\" stroke-width=\"" + e + "\"" + extra + "/>\n";
				}
				void TexteF(nk_int64 x, nk_int64 y, const NkString &t, const char *h, const char *c = "#1E1E1E",
							const char *ancre = "start", bool gras = false, bool halo = false, bool vertical = false,
							const char *extra = "") {
					o += NkString("<text x=\"") + C(x) + "\" y=\"" + C(y) + "\" font-size=\"" + h + "\" fill=\"" + c +
						 "\" text-anchor=\"" + ancre + "\"" + (gras ? " font-weight=\"700\"" : "") +
						 (halo ? " stroke=\"#fff\" stroke-width=\"0.8\" paint-order=\"stroke\" stroke-linejoin=\"round\"" : "") +
						 (vertical ? NkString(" transform=\"rotate(-90 ") + C(x) + " " + C(y) + ")\"" : NkString()) + extra +
						 ">" + Xml(t) + "</text>\n";
				}
				/// Une cote horizontale (axe x) ou verticale, en coordonnées de FEUILLE : de a à b, sur la ligne « pos ».
				void CoteF(nk_int64 a, nk_int64 b, nk_int64 pos, bool horizontale, const NkString &texte) {
					const nk_int64 d = 80; // le trait oblique : 0,8 mm de part et d'autre
					if (horizontale) {
						LigneF(a, pos, b, pos, "#6E6E6E", "0.13");
						LigneF(a - d, pos + d, a + d, pos - d, "#1E1E1E", "0.25");
						LigneF(b - d, pos + d, b + d, pos - d, "#1E1E1E", "0.25");
						TexteF((a + b) / 2, pos - 80, texte, "2", "#333", "middle");
					} else {
						LigneF(pos, a, pos, b, "#6E6E6E", "0.13");
						LigneF(pos - d, a + d, pos + d, a - d, "#1E1E1E", "0.25");
						LigneF(pos - d, b + d, pos + d, b - d, "#1E1E1E", "0.25");
						TexteF(pos - 80, (a + b) / 2, texte, "2", "#333", "middle", false, false, true);
					}
				}
			};

			inline void Trier(NkVector<nk_int64> &v) {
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
			inline NkPlanRect EtendueForme(const NkPlanForme &f) {
				nk_int64 r = f.r;
				switch (f.genre) {
					case NkPlanGenreForme::NK_SALLE_POLY: {
						NkPlanRect b{f.points[0].x, f.points[0].y, f.points[0].x, f.points[0].y};
						for (nk_size i = 1; i < f.points.Size(); ++i) {
							b.x0 = f.points[i].x < b.x0 ? f.points[i].x : b.x0;
							b.y0 = f.points[i].y < b.y0 ? f.points[i].y : b.y0;
							b.x1 = f.points[i].x > b.x1 ? f.points[i].x : b.x1;
							b.y1 = f.points[i].y > b.y1 ? f.points[i].y : b.y1;
						}
						return b;
					}
					case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
					case NkPlanGenreForme::NK_TOIT_QUATRE_PANS:
					case NkPlanGenreForme::NK_TOIT_VOUTE: // (FORMES-2) le débord, ou la demi-épaisseur des murs : moins de 1 mm à 1/100
						return NkPlanRect{f.rect.x0 - f.debord, f.rect.y0 - f.debord, f.rect.x1 + f.debord, f.rect.y1 + f.debord};
					case NkPlanGenreForme::NK_ESCALIER_TOURNANT:
						r = f.r2;
						break;
					default:
						break;
				}
				return NkPlanRect{f.cx - r, f.cy - r, f.cx + r, f.cy + r};
			}

			inline bool Boite(const NkPlanNiveau &n, NkPlanRect &bb) {
				bool premier = true;
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
						const NkPlanRect &r = n.pieces[i].rects[k];
						if (premier) {
							bb = r;
							premier = false;
						} else {
							bb.x0 = r.x0 < bb.x0 ? r.x0 : bb.x0;
							bb.y0 = r.y0 < bb.y0 ? r.y0 : bb.y0;
							bb.x1 = r.x1 > bb.x1 ? r.x1 : bb.x1;
							bb.y1 = r.y1 > bb.y1 ? r.y1 : bb.y1;
						}
					}
				// (version 3) les formes du niveau aussi
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanRect r = EtendueForme(n.formes[i]);
					if (premier) {
						bb = r;
						premier = false;
					} else {
						bb.x0 = r.x0 < bb.x0 ? r.x0 : bb.x0;
						bb.y0 = r.y0 < bb.y0 ? r.y0 : bb.y0;
						bb.x1 = r.x1 > bb.x1 ? r.x1 : bb.x1;
						bb.y1 = r.y1 > bb.y1 ? r.y1 : bb.y1;
					}
				}
				return !premier;
			}

			/// La pièce qui contient le point (strictement), ou « dehors ».
			inline NkString Dans(const NkPlanNiveau &n, nk_int64 x, nk_int64 y) {
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
						const NkPlanRect &r = n.pieces[i].rects[k];
						if (r.x0 < x && x < r.x1 && r.y0 < y && y < r.y1)
							return n.pieces[i].id;
					}
				return NkString("dehors");
			}

			/// Un point réel le long d'un mur : « le » sur la ligne (pos), « t » le long du mur. Rend (x, y).
			inline void Point(NkPlanSens s, nk_int64 pos, nk_int64 t, nk_int64 &x, nk_int64 &y) {
				if (s == NkPlanSens::NK_V) {
					x = pos;
					y = t;
				} else {
					x = t;
					y = pos;
				}
			}

			inline constexpr const char *kMotifs =
				"<pattern id=\"lames\" width=\"6\" height=\"1.4\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 1.4H6M3 0V0.7M0 0.7V1.4\" "
				"stroke=\"#000\" stroke-opacity=\"0.13\" stroke-width=\"0.12\" fill=\"none\"/></pattern>\n"
				"<pattern id=\"carreaux\" width=\"3\" height=\"3\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 0H3M0 0V3\" "
				"stroke=\"#000\" stroke-opacity=\"0.12\" stroke-width=\"0.12\" fill=\"none\"/></pattern>\n"
				"<pattern id=\"hachures\" width=\"2\" height=\"2\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 2L2 0\" "
				"stroke=\"#000\" stroke-opacity=\"0.28\" stroke-width=\"0.15\" fill=\"none\"/></pattern>\n";

			/// Le cadre, le titre et son sous-titre, le nord (si le plan a un terrain), l'échelle graphique de 5 m (à
			/// l'échelle de la feuille) et le cartouche « RIHEN · NKPlan » avec la page « numero/total ». Commun à
			/// toutes les feuilles du dossier (niveaux, façades, coupes).
			inline void CadreEtCartouche(Feuille &f, const NkPlanDocument &doc, const NkString &nomBatiment,
										 const NkString &sousTitre, nk_int32 numero, nk_int32 total) {
				NkString &o = f.o;
				o += "<rect x=\"7\" y=\"7\" width=\"406\" height=\"283\" fill=\"none\" stroke=\"#1E1E1E\" stroke-width=\"0.4\"/>\n";
				f.TexteF(1300, 1750, doc.titre.Empty() ? NkString("Plan") : doc.titre, "6", "#0A4F57", "start", true);
				f.TexteF(1300, 2350, sousTitre, "3", "#444");
				if (doc.aTerrain)
					o += NkString("<g transform=\"translate(394 23) rotate(-") + NkPlanNombreTexte(doc.terrain.nord) +
						 ")\"><circle r=\"9\" fill=\"#fff\" stroke=\"#1E1E1E\" stroke-width=\"0.25\"/>"
						 "<polygon points=\"0,-8.2 -2.88,4.05 0,1.8\" fill=\"#1E1E1E\"/>"
						 "<polygon points=\"0,-8.2 2.88,4.05 0,1.8\" fill=\"#fff\" stroke=\"#1E1E1E\" stroke-width=\"0.25\"/>"
						 "<text y=\"-10\" font-size=\"4\" font-weight=\"700\" text-anchor=\"middle\">N</text></g>\n";
				const nk_int64 u = DivArr(100000, f.ech); // 1 m à l'échelle, en centièmes de mm
				for (nk_int64 k = 0; k < 5; ++k)
					f.RectF(1600 + k * u, 27400, u, 160, k % 2 == 0 ? "#1E1E1E" : "#fff", " stroke=\"#1E1E1E\" stroke-width=\"0.18\"");
				f.TexteF(1600, 27300, "0", "2.3");
				f.TexteF(1600 + 5 * u, 27300, "5 m", "2.3", "#1E1E1E", "middle");
				const nk_int64 cx = kW - 700 - 12800, cy = kH - 700 - 2500;
				f.RectF(cx, cy, 12800, 2500, "#fff", " stroke=\"#1E1E1E\" stroke-width=\"0.4\"");
				f.LigneF(cx + 10000, cy, cx + 10000, kH - 700, "#1E1E1E", "0.3");
				f.TexteF(cx + 300, cy + 550, "RIHEN · NKPlan", "3.4", "#1E1E1E", "start", true);
				f.TexteF(cx + 300, cy + 1000, doc.titre.Empty() ? nomBatiment : doc.titre, "2.7");
				f.TexteF(cx + 300, cy + 1450,
						 (doc.etat.Empty() ? NkString("ESQUISSE") : doc.etat) + (doc.date.Empty() ? NkString() : NkString(" du ") + doc.date) +
							 ", pas un plan d'exécution.",
						 "2.5", "#B8392B", "start", true);
				f.TexteF(cx + 300, cy + 1830, "Architecte, étude de sol et ingénieur structure nécessaires", "2.3");
				f.TexteF(cx + 300, cy + 2170, "avant de construire.", "2.3");
				f.TexteF(cx + 11400, cy + 1100, Ent(numero) + "/" + Ent(total), "6", "#0A4F57", "middle", true);
				f.TexteF(cx + 11400, cy + 1700, NkString("Échelle 1:") + Ent(f.ech), "2.6", "#1E1E1E", "middle");
				f.TexteF(cx + 11400, cy + 2100, "A3", "2.4", "#1E1E1E", "middle");
			}

		} // namespace feuille
	} // namespace plan
} // namespace nkentseu
