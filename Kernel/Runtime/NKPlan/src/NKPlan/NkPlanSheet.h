/**
 * @file NkPlanSheet.h
 * @brief En-tête INTERNE du module : la feuille A3 à la charte Rihen (repère, textes, cotes, usages, cadre et
 *        cartouche), partagée par le dessin des niveaux et par les façades et les coupes. Les autres modules ne l'incluent
 *        pas : leur porte est NkPlanDrawing.h.
 * @note Tout est en entiers : les longueurs réelles en dix-millièmes de mètre, la feuille en centièmes de millimètre.
 *       Son histoire : Docs/reference/fr/NKPlan/NkPlanSheet.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANSHEET_H__
#define __NKENTSEU_NKPLAN_NKPLANSHEET_H__

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {
		namespace sheet {

			// La feuille, en centièmes de millimètre.

			/** @brief Largeur de la feuille A3 paysage : 420 mm, en centièmes de millimètre. */
			inline constexpr nk_int64 kW = 42000;

			/** @brief Hauteur de la feuille A3 paysage : 297 mm, en centièmes de millimètre. */
			inline constexpr nk_int64 kH = 29700;

			/** @brief Bord gauche de la zone du plan (les cotes sont à gauche et en bas), en centièmes de millimètre.
			 */
			inline constexpr nk_int64 kZx0 = 3800;

			/** @brief Bord droit de la zone du plan, en centièmes de millimètre. */
			inline constexpr nk_int64 kZx1 = 28000;

			/** @brief Bord haut de la zone du plan, en centièmes de millimètre. */
			inline constexpr nk_int64 kZy0 = 3400;

			/** @brief Bord bas de la zone du plan, en centièmes de millimètre. */
			inline constexpr nk_int64 kZy1 = 25000;

			/** @brief Bord gauche de la colonne de droite (légende, surfaces), en centièmes de millimètre. */
			inline constexpr nk_int64 kColumn = 30000;

			/** @brief Les échelles permises, du plus grand au plus petit dessin : 1:n pour chaque n. */
			inline constexpr nk_int64 kScales[] = {50, 75, 100, 125, 150, 200, 250, 500, 1000};

			/**
			 * @fn DivRound
			 * @brief La division entière arrondie au plus proche, la moitié loin de zéro.
			 * @param a Le dividende.
			 * @param b Le diviseur, strictement positif.
			 * @return a / b arrondi.
			 */
			inline nk_int64 DivRound(nk_int64 a, nk_int64 b) {
				return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b);
			}

			/**
			 * @fn IntText
			 * @brief Un entier écrit en texte (« 12 », « -3 »).
			 * @param v L'entier.
			 * @return Son texte.
			 */
			inline NkString IntText(nk_int64 v) {
				return NkPlanNumberText(v * NK_PLAN_UNITS_PER_METER);
			}

			/**
			 * @fn C
			 * @brief Une coordonnée de la feuille en millimètres, pour un attribut SVG : « 123.45 », « 7.5 », « 12 ».
			 * @param c La coordonnée, en centièmes de millimètre.
			 * @return Son texte, zéros de fin retirés.
			 */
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

			/**
			 * @fn Meters
			 * @brief Une longueur réelle en mètres à deux décimales, à la française (« 4,85 »).
			 * @param u La longueur, en unités du plan (0,1 mm).
			 * @return Son texte, arrondi au centimètre.
			 */
			inline NkString Meters(nk_int64 u) {
				const nk_int64 cm = DivRound(u < 0 ? -u : u, 100);
				NkString s = u < 0 ? NkString("-") : NkString();
				s.Append(IntText(cm / 100));
				s.Append(',');
				s.Append(static_cast<char>('0' + static_cast<int>((cm % 100) / 10)));
				s.Append(static_cast<char>('0' + static_cast<int>(cm % 10)));
				return s;
			}

			/**
			 * @fn M2Attribute
			 * @brief Une surface en m² à quatre décimales, avec un point (l'attribut data-surface, comme le prototype).
			 * @param quarters La surface, en quarts (positive).
			 * @return Son texte, arrondi au dix-millième de m².
			 */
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

			/**
			 * @fn Xml
			 * @brief Échappe un texte pour le XML (SVG, HTML) : &, <, > et le guillemet.
			 * @param t Le texte.
			 * @return Le texte échappé.
			 */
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

			/**
			 * @fn Lines
			 * @brief Les lignes d'un nom écrit sur plusieurs lignes (« Salle\nd'eau »).
			 * @param t Le nom.
			 * @param L Vidé, puis rempli d'une chaîne par ligne (au moins une).
			 */
			inline void Lines(const NkString &t, NkVector<NkString> &L) {
				L.Clear();
				NkString current;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i) {
					if (p[i] == '\n') {
						L.PushBack(current);
						current = NkString();
					} else
						current.Append(p[i]);
				}
				L.PushBack(current);
			}

			/**
			 * @fn SingleLine
			 * @brief Un nom sur une seule ligne : chaque retour à la ligne devient une espace.
			 * @param t Le nom.
			 * @return Le nom sur une ligne.
			 */
			inline NkString SingleLine(const NkString &t) {
				NkString o;
				const char *p = t.CStr();
				for (nk_size i = 0; i < t.Length(); ++i)
					o.Append(p[i] == '\n' ? ' ' : p[i]);
				return o;
			}

			// Les usages : le nom affiché, la couleur du sol et son motif, par type de pièce.

			/**
			 * @struct NkSheetUsage
			 * @brief L'usage d'un type de pièce sur la feuille (chaînes statiques, jamais libérées).
			 */
			struct NkSheetUsage {
					const char *type;		///< le type de pièce, tel qu'il s'écrit dans le plan
					const char *name;		///< le nom de l'usage dans la légende
					const char *background; ///< la couleur du sol (« #RRGGBB »)
					const char *pattern;	///< le motif du sol (« lames », « carreaux », « hachures »), nul : aucun
			};

			/** @brief La table des usages connus, un par type de pièce (la légende suit l'ordre des pièces, pas
			 * celui-ci). */
			inline constexpr NkSheetUsage kUses[] = {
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
			/** @brief L'usage d'un type de pièce inconnu : gris, sans nom, sans motif. */
			inline constexpr NkSheetUsage kOther = {"", "", "#ECECEC", nullptr};

			/**
			 * @fn UsageOf
			 * @brief L'usage d'un type de pièce.
			 * @param type Le type, tel qu'il s'écrit dans le plan.
			 * @return Son usage dans kUses ; kOther (gris, sans nom) pour un type inconnu.
			 */
			inline const NkSheetUsage &UsageOf(const NkString &type) {
				for (const NkSheetUsage &u : kUses)
					if (type == u.type)
						return u;
				return kOther;
			}

			// La feuille et son repère.

			/**
			 * @struct NkSheet
			 * @brief Une feuille SVG en cours d'écriture, et son repère : un point réel (unités du plan, y vers le
			 * nord) devient un point de la feuille (centièmes de millimètre, y vers le bas) à l'échelle 1:scale.
			 */
			struct NkSheet {
					NkString o; ///< le texte SVG écrit jusqu'ici
					nk_int64 scale = 100, ox = 0,
							 oy = 0; ///< le dénominateur de l'échelle ; l'origine réelle sur la feuille

					/**
					 * @fn X
					 * @brief Un x réel sur la feuille.
					 * @param u Le x, en unités du plan.
					 * @return Le x de la feuille, en centièmes de millimètre.
					 */
					nk_int64 X(nk_int64 u) const {
						return ox + DivRound(u * 10, scale);
					}

					/**
					 * @fn Y
					 * @brief Un y réel sur la feuille (le y de la feuille descend).
					 * @param u Le y, en unités du plan.
					 * @return Le y de la feuille, en centièmes de millimètre.
					 */
					nk_int64 Y(nk_int64 u) const {
						return oy - DivRound(u * 10, scale);
					}

					/**
					 * @fn L
					 * @brief Une longueur réelle sur la feuille.
					 * @param u La longueur, en unités du plan.
					 * @return La longueur sur la feuille, en centièmes de millimètre.
					 */
					nk_int64 L(nk_int64 u) const {
						return DivRound(u * 10, scale);
					}

					/**
					 * @fn RectF
					 * @brief Écrit un rectangle donné en coordonnées de la feuille.
					 * @param x          Son coin haut gauche, en centièmes de millimètre.
					 * @param y          Idem.
					 * @param w          Sa largeur, en centièmes de millimètre.
					 * @param h          Sa hauteur, idem.
					 * @param background Sa couleur de remplissage (« #RRGGBB », « none »).
					 * @param extra      Des attributs SVG ajoutés tels quels (commencer par une espace).
					 */
					void RectF(nk_int64 x, nk_int64 y, nk_int64 w, nk_int64 h, const char *background,
							   const char *extra = "") {
						o += NkString("<rect x=\"") + C(x) + "\" y=\"" + C(y) + "\" width=\"" + C(w) + "\" height=\"" +
							 C(h) + "\" fill=\"" + background + "\"" + extra + "/>\n";
					}

					/**
					 * @fn Rect
					 * @brief Écrit un rectangle réel.
					 * @param r          Le rectangle, en unités du plan.
					 * @param background Sa couleur de remplissage.
					 * @param extra      Des attributs SVG ajoutés tels quels.
					 */
					void Rect(const NkPlanRect &r, const char *background, const char *extra = "") {
						RectF(X(r.x0), Y(r.y1), L(r.x1 - r.x0), L(r.y1 - r.y0), background, extra);
					}

					/**
					 * @fn PolyF
					 * @brief Écrit un polygone donné en coordonnées de la feuille.
					 * @param xy         Les coordonnées à la suite : x0, y0, x1, y1... (centièmes de millimètre).
					 * @param background Sa couleur de remplissage.
					 * @param extra      Des attributs SVG ajoutés tels quels.
					 */
					void PolyF(const NkVector<nk_int64> &xy, const char *background, const char *extra = "") {
						o += "<polygon points=\"";
						for (nk_size i = 0; i + 1 < xy.Size(); i += 2) {
							if (i)
								o += " ";
							o += C(xy[i]) + "," + C(xy[i + 1]);
						}
						o += NkString("\" fill=\"") + background + "\"" + extra + "/>\n";
					}

					/**
					 * @fn PolyHalfUnits
					 * @brief Écrit un polygone réel donné en demi-unités (les contours des formes).
					 * @param p          Ses sommets, en demi-unités du plan.
					 * @param background Sa couleur de remplissage.
					 * @param extra      Des attributs SVG ajoutés tels quels.
					 */
					void PolyHalfUnits(const NkVector<NkPlanPoint> &p, const char *background, const char *extra = "") {
						NkVector<nk_int64> xy;
						for (nk_size i = 0; i < p.Size(); ++i) {
							xy.PushBack(ox + DivRound(p[i].x * 10, 2 * scale));
							xy.PushBack(oy - DivRound(p[i].y * 10, 2 * scale));
						}
						PolyF(xy, background, extra);
					}

					/**
					 * @fn LineF
					 * @brief Écrit un trait donné en coordonnées de la feuille.
					 * @param x1    Son premier bout, en centièmes de millimètre.
					 * @param y1    Idem.
					 * @param x2    Son second bout, en centièmes de millimètre.
					 * @param y2    Idem.
					 * @param c     Sa couleur (« #RRGGBB »).
					 * @param e     Son épaisseur, en millimètres, en texte (« 0.25 »).
					 * @param extra Des attributs SVG ajoutés tels quels.
					 */
					void LineF(nk_int64 x1, nk_int64 y1, nk_int64 x2, nk_int64 y2, const char *c, const char *e,
							   const char *extra = "") {
						o += NkString("<line x1=\"") + C(x1) + "\" y1=\"" + C(y1) + "\" x2=\"" + C(x2) + "\" y2=\"" +
							 C(y2) + "\" stroke=\"" + c + "\" stroke-width=\"" + e + "\"" + extra + "/>\n";
					}

					/**
					 * @fn TextF
					 * @brief Écrit un texte en coordonnées de la feuille (échappé pour le XML).
					 * @param x        Son point d'ancrage, en centièmes de millimètre.
					 * @param y        Idem (la ligne de base).
					 * @param t        Le texte.
					 * @param h        Sa taille, en millimètres, en texte (« 2.4 »).
					 * @param c        Sa couleur.
					 * @param anchor   Son ancrage SVG : « start », « middle » ou « end ».
					 * @param bold     Vrai pour le gras.
					 * @param halo     Vrai pour un liseré blanc qui le détache du dessin.
					 * @param vertical Vrai pour l'écrire de bas en haut (tourné de -90 degrés autour de l'ancrage).
					 * @param extra    Des attributs SVG ajoutés tels quels.
					 */
					void TextF(nk_int64 x, nk_int64 y, const NkString &t, const char *h, const char *c = "#1E1E1E",
							   const char *anchor = "start", bool bold = false, bool halo = false,
							   bool vertical = false, const char *extra = "") {
						o +=
							NkString("<text x=\"") + C(x) + "\" y=\"" + C(y) + "\" font-size=\"" + h + "\" fill=\"" +
							c + "\" text-anchor=\"" + anchor + "\"" + (bold ? " font-weight=\"700\"" : "") +
							(halo ? " stroke=\"#fff\" stroke-width=\"0.8\" paint-order=\"stroke\" "
									"stroke-linejoin=\"round\""
								  : "") +
							(vertical ? NkString(" transform=\"rotate(-90 ") + C(x) + " " + C(y) + ")\"" : NkString()) +
							extra + ">" + Xml(t) + "</text>\n";
					}

					/**
					 * @fn DimensionF
					 * @brief Écrit une cote horizontale ou verticale en coordonnées de la feuille : le trait, deux
					 * traits obliques aux bouts et le texte au milieu.
					 * @param a          Le premier bout, le long de la cote, en centièmes de millimètre.
					 * @param b          Le second bout.
					 * @param pos        La ligne de la cote (le y d'une cote horizontale, le x d'une verticale).
					 * @param horizontal Vrai pour une cote le long de x.
					 * @param text       Le texte écrit sur la cote.
					 */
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

			/**
			 * @fn Sort
			 * @brief Trie des entiers par ordre croissant et retire les doublons.
			 * @param v Les entiers, triés et dédoublonnés en place.
			 */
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

			/**
			 * @fn ShapeExtent
			 * @brief Le rectangle qui contient une forme : son cercle entier pour un arc, le toit avec son débord,
			 * l'escalier tournant à son rayon extérieur.
			 * @param f La forme (une salle polygonale a au moins un sommet).
			 * @return Le rectangle, en unités du plan.
			 */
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
					case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: // (FORMES-2) le débord, ou la demi-épaisseur des
																	   // murs : moins de 1 mm à 1/100
						return NkPlanRect{f.rect.x0 - f.overhang, f.rect.y0 - f.overhang, f.rect.x1 + f.overhang,
										  f.rect.y1 + f.overhang};
					case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair:
						r = f.r2;
						break;
					default:
						break;
				}
				return NkPlanRect{f.cx - r, f.cy - r, f.cx + r, f.cy + r};
			}

			/**
			 * @fn Box
			 * @brief Le rectangle englobant d'un niveau : ses pièces et ses formes.
			 * @param n  Le niveau.
			 * @param bb Reçoit le rectangle, en unités du plan.
			 * @return Faux si le niveau n'a ni pièce ni forme ; « bb » n'est alors pas touché.
			 */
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

			/**
			 * @fn In
			 * @brief La pièce qui contient un point.
			 * @param n Le niveau.
			 * @param x Le x du point, en unités du plan.
			 * @param y Son y.
			 * @return L'identifiant de la première pièce dont un rectangle contient strictement le point, ou « dehors
			 * ».
			 */
			inline NkString In(const NkPlanLevel &n, nk_int64 x, nk_int64 y) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
						const NkPlanRect &r = n.rooms[i].rects[k];
						if (r.x0 < x && x < r.x1 && r.y0 < y && y < r.y1)
							return n.rooms[i].id;
					}
				return NkString("dehors");
			}

			/**
			 * @fn Point
			 * @brief Un point réel le long d'un mur, donné par sa ligne et sa position le long du mur.
			 * @param s   L'orientation du mur.
			 * @param pos La ligne du mur (x d'un mur vertical, y d'un mur horizontal), en unités du plan.
			 * @param t   La position le long du mur, en unités.
			 * @param x   Reçoit le x du point.
			 * @param y   Reçoit son y.
			 */
			inline void Point(NkPlanOrientation s, nk_int64 pos, nk_int64 t, nk_int64 &x, nk_int64 &y) {
				if (s == NkPlanOrientation::NK_PlanOrientation_V) {
					x = pos;
					y = t;
				} else {
					x = t;
					y = pos;
				}
			}

			/** @brief Les motifs de sol (lames, carreaux, hachures), en SVG, à mettre une fois dans les <defs> de la
			 * feuille. */
			inline constexpr const char *kPatterns =
				"<pattern id=\"lames\" width=\"6\" height=\"1.4\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 1.4H6M3 "
				"0V0.7M0 0.7V1.4\" "
				"stroke=\"#000\" stroke-opacity=\"0.13\" stroke-width=\"0.12\" fill=\"none\"/></pattern>\n"
				"<pattern id=\"carreaux\" width=\"3\" height=\"3\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 0H3M0 "
				"0V3\" "
				"stroke=\"#000\" stroke-opacity=\"0.12\" stroke-width=\"0.12\" fill=\"none\"/></pattern>\n"
				"<pattern id=\"hachures\" width=\"2\" height=\"2\" patternUnits=\"userSpaceOnUse\"><path d=\"M0 2L2 "
				"0\" "
				"stroke=\"#000\" stroke-opacity=\"0.28\" stroke-width=\"0.15\" fill=\"none\"/></pattern>\n";

			/**
			 * @fn FrameAndTitleBlock
			 * @brief Écrit ce qui est commun à toutes les feuilles du dossier (niveaux, façades, coupes) : le cadre, le
			 * titre et son sous-titre, le nord (si le plan a un terrain), l'échelle graphique de 5 m et le cartouche
			 * « RIHEN · NKPlan » avec le numéro de la page.
			 * @param f            La feuille, son échelle déjà choisie ; le SVG s'ajoute à f.o.
			 * @param doc          Le plan (titre, état, date, nord).
			 * @param buildingName Le nom écrit dans le cartouche quand le plan n'a pas de titre.
			 * @param subtitle     Le sous-titre de la feuille.
			 * @param number       Le numéro de la page dans le dossier.
			 * @param total        Le nombre de pages du dossier.
			 */
			inline void FrameAndTitleBlock(NkSheet &f, const NkPlanDocument &doc, const NkString &buildingName,
										   const NkString &subtitle, nk_int32 number, nk_int32 total) {
				NkString &o = f.o;
				o += "<rect x=\"7\" y=\"7\" width=\"406\" height=\"283\" fill=\"none\" stroke=\"#1E1E1E\" "
					 "stroke-width=\"0.4\"/>\n";
				f.TextF(1300, 1750, doc.title.Empty() ? NkString("Plan") : doc.title, "6", "#0A4F57", "start", true);
				f.TextF(1300, 2350, subtitle, "3", "#444");
				if (doc.hasTerrain)
					o += NkString("<g transform=\"translate(394 23) rotate(-") + NkPlanNumberText(doc.terrain.north) +
						 ")\"><circle r=\"9\" fill=\"#fff\" stroke=\"#1E1E1E\" stroke-width=\"0.25\"/>"
						 "<polygon points=\"0,-8.2 -2.88,4.05 0,1.8\" fill=\"#1E1E1E\"/>"
						 "<polygon points=\"0,-8.2 2.88,4.05 0,1.8\" fill=\"#fff\" stroke=\"#1E1E1E\" "
						 "stroke-width=\"0.25\"/>"
						 "<text y=\"-10\" font-size=\"4\" font-weight=\"700\" text-anchor=\"middle\">N</text></g>\n";
				const nk_int64 u = DivRound(100000, f.scale); // 1 m à l'échelle, en centièmes de mm
				for (nk_int64 k = 0; k < 5; ++k)
					f.RectF(1600 + k * u, 27400, u, 160, k % 2 == 0 ? "#1E1E1E" : "#fff",
							" stroke=\"#1E1E1E\" stroke-width=\"0.18\"");
				f.TextF(1600, 27300, "0", "2.3");
				f.TextF(1600 + 5 * u, 27300, "5 m", "2.3", "#1E1E1E", "middle");
				const nk_int64 cx = kW - 700 - 12800, cy = kH - 700 - 2500;
				f.RectF(cx, cy, 12800, 2500, "#fff", " stroke=\"#1E1E1E\" stroke-width=\"0.4\"");
				f.LineF(cx + 10000, cy, cx + 10000, kH - 700, "#1E1E1E", "0.3");
				f.TextF(cx + 300, cy + 550, "RIHEN · NKPlan", "3.4", "#1E1E1E", "start", true);
				f.TextF(cx + 300, cy + 1000, doc.title.Empty() ? buildingName : doc.title, "2.7");
				f.TextF(cx + 300, cy + 1450,
						(doc.status.Empty() ? NkString("ESQUISSE") : doc.status) +
							(doc.date.Empty() ? NkString() : NkString(" du ") + doc.date) +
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

#endif // __NKENTSEU_NKPLAN_NKPLANSHEET_H__
