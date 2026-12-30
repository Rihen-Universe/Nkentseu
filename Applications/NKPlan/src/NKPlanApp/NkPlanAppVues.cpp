// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppVues.cpp — le plan 2D et le volume 3D de la fenêtre NKPlan (voir l'en-tête).
// Repère du plan : x vers l'est, y vers le nord, z vers le haut ; tout ce qui vient du cœur est en demi-unités
// (0,05 mm). L'écran a son y vers le bas : on le retourne à la projection.
// =============================================================================
#include "NKPlanApp/NkPlanAppVues.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanShapes.h"
#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h" // (26/12) NK_PLAN_SONDE : les points des faces du volume pour la sonde

namespace nkentseu {
	namespace planapp {

		using nkgui::NkColor;
		using nkgui::NkRect;
		using nkgui::NkVec2;

		NkString NkPlanAppMeters(nk_int64 units) {
			// au centimètre le plus proche (une unité = 0,1 mm : 100 unités par centimètre)
			const bool neg = units < 0;
			const nk_int64 a = neg ? -units : units;
			const nk_int64 cm = (a + 50) / 100;
			return NkString::Format("%s%lld,%02lld", neg ? "-" : "", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
		}

		namespace {

			// ── le pinceau : la liste de dessin, et l'empreinte de tout ce qui y passe ──────────────────────────────
			struct Pinceau {
					nkgui::NkGuiDrawList &dl;
					NkPlanAppFingerprint &fingerprint;
					const nkgui::NkGuiFont *font;

					void Tint(const NkColor &c) {
						fingerprint.Byte(c.r);
						fingerprint.Byte(c.g);
						fingerprint.Byte(c.b);
						fingerprint.Byte(c.a);
					}
					void Rect(const NkRect &r, const NkColor &c) {
						dl.AddRectFilled(r, c);
						++fingerprint.primitives;
						fingerprint.Real(r.x);
						fingerprint.Real(r.y);
						fingerprint.Real(r.w);
						fingerprint.Real(r.h);
						Tint(c);
					}
					void Poly(const NkVec2 *p, nk_int32 n, const NkColor &c) {
						if (n < 3)
							return;
						dl.AddConvexPolyFilled(p, n, c);
						++fingerprint.primitives;
						for (nk_int32 i = 0; i < n; ++i) {
							fingerprint.Real(p[i].x);
							fingerprint.Real(p[i].y);
						}
						Tint(c);
					}
					void Contour(const NkVec2 *p, nk_int32 n, const NkColor &c, float32 ep) {
						if (n < 2)
							return;
						dl.AddPolyline(p, n, c, ep, true);
						++fingerprint.primitives;
						for (nk_int32 i = 0; i < n; ++i) {
							fingerprint.Real(p[i].x);
							fingerprint.Real(p[i].y);
						}
						Tint(c);
					}
					void Stroke(const NkVec2 &a, const NkVec2 &b, const NkColor &c, float32 ep) {
						dl.AddLine(a, b, c, ep);
						++fingerprint.primitives;
						fingerprint.Real(a.x);
						fingerprint.Real(a.y);
						fingerprint.Real(b.x);
						fingerprint.Real(b.y);
						Tint(c);
					}
					float32 Width(const char *s) const {
						return (font && font->Valid()) ? font->MeasureWidth(s) : 0.f;
					}
					float32 Height() const {
						return (font && font->Valid()) ? font->LineHeight() : 14.f;
					}
					/// Un texte ; (x, y) : le haut, à gauche (alignement 0), au milieu (1) ou à droite (2).
					void Text(float32 x, float32 y, const NkString &s, const NkColor &c, int alignment = 0) {
						if (!font || !font->Valid() || s.Empty())
							return;
						const float32 w = font->MeasureWidth(s.CStr());
						const float32 x0 = alignment == 1 ? x - w * 0.5f : (alignment == 2 ? x - w : x);
						dl.AddText(font->Face(), font->TexId(), NkVec2{x0, y + font->Ascent()}, s.CStr(), c);
						++fingerprint.primitives;
						fingerprint.Real(x0);
						fingerprint.Real(y);
						fingerprint.Text(s.CStr());
						Tint(c);
					}
					/// Un texte qui monte (lu de bas en haut), centré sur (x, y), sa ligne de pied à x.
					void VerticalText(float32 x, float32 y, const NkString &s, const NkColor &c) {
						if (!font || !font->Valid() || s.Empty())
							return;
						const float32 w = font->MeasureWidth(s.CStr());
						const NkVec2 foot{x, y + w * 0.5f};
						dl.AddTextRotated(font->Face(), font->TexId(), foot, s.CStr(), c, -90.f, foot);
						++fingerprint.primitives;
						fingerprint.Real(foot.x);
						fingerprint.Real(foot.y);
						fingerprint.Text(s.CStr());
						Tint(c);
					}
			};

			NkColor Mul(const NkColor &c, float32 k) {
				auto f = [k](nk_uint8 v) {
					const float32 r = static_cast<float32>(v) * k;
					return static_cast<nk_uint8>(r > 255.f ? 255.f : (r < 0.f ? 0.f : r));
				};
				return NkColor{f(c.r), f(c.g), f(c.b), c.a};
			}

			/// La teinte du sol d'une pièce, selon son type (une palette d'architecte, claire).
			NkColor RoomTint(const NkString &type, bool open) {
				if (open)
					return NkColor{226, 236, 214, 255};
				struct T {
						const char *type;
						NkColor c;
				};
				static const T kT[] = {
					{"sejour", {243, 232, 209, 255}},	 {"salon", {243, 232, 209, 255}},	 {"cuisine", {246, 226, 198, 255}},
					{"chambre", {226, 236, 246, 255}},	 {"bureau", {233, 229, 243, 255}},	 {"sdb", {218, 238, 240, 255}},
					{"douche", {218, 238, 240, 255}},	 {"wc", {218, 238, 240, 255}},		 {"buanderie", {222, 236, 236, 255}},
					{"circ", {238, 238, 233, 255}},		 {"couloir", {238, 238, 233, 255}},	 {"hall", {238, 238, 233, 255}},
					{"entree", {238, 238, 233, 255}},	 {"escalier", {232, 232, 232, 255}}, {"garage", {229, 229, 229, 255}},
					{"magasin", {236, 231, 223, 255}},	 {"tech", {236, 231, 223, 255}},	 {"rangement", {236, 231, 223, 255}},
				};
				for (const T &x : kT)
					if (type == x.type)
						return x.c;
				return NkColor{241, 238, 232, 255};
			}

			/// La teinte d'une boîte ou d'un solide de la maquette, selon son genre.
			NkColor KindTint(plan::NkPlanBoxKind g) {
				switch (g) {
					case plan::NkPlanBoxKind::NK_PlanBoxKind_Floor:
						return NkColor{188, 184, 176, 255};
					case plan::NkPlanBoxKind::NK_PlanBoxKind_Ceiling:
						return NkColor{232, 232, 228, 255};
					case plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery:
						return NkColor{139, 104, 74, 255};
					case plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing:
						return NkColor{116, 168, 214, 150};
					case plan::NkPlanBoxKind::NK_PlanBoxKind_Step:
						return NkColor{204, 199, 190, 255};
					case plan::NkPlanBoxKind::NK_PlanBoxKind_Roofing:
						return NkColor{172, 92, 66, 255};
					default:
						return NkColor{228, 221, 207, 255}; // murs, murets, linteaux et allèges, colonnes
				}
			}

			bool IsWall(plan::NkPlanBoxKind g) {
				return g == plan::NkPlanBoxKind::NK_PlanBoxKind_Wall || g == plan::NkPlanBoxKind::NK_PlanBoxKind_Low_Wall || g == plan::NkPlanBoxKind::NK_PlanBoxKind_Around_Opening ||
					   g == plan::NkPlanBoxKind::NK_PlanBoxKind_Column;
			}

			void SortUnique(NkVector<nk_int64> &v) {
				for (nk_size i = 1; i < v.Size(); ++i) {
					const nk_int64 x = v[i];
					nk_size j = i;
					while (j > 0 && v[j - 1] > x) {
						v[j] = v[j - 1];
						--j;
					}
					v[j] = x;
				}
				nk_size n = 0;
				for (nk_size i = 0; i < v.Size(); ++i)
					if (n == 0 || v[i] != v[n - 1])
						v[n++] = v[i];
				v.Resize(n);
			}

			/// La coupe d'un solide convexe par le plan horizontal z = « coupe » (demi-unités) : un polygone convexe (vide
			/// si le plan ne le traverse pas). Les points où les arêtes franchissent le plan, puis leur enveloppe.
			void Section(const plan::NkPlanSolid &s, nk_int64 cutZ, NkVector<NkVec2> &output) {
				output.Clear();
				NkVector<double> px, py;
				for (nk_size i = 0; i < s.faces.Size();) {
					const nk_int32 n = s.faces[i];
					for (nk_int32 k = 0; k < n; ++k) {
						const plan::NkPlanVertex3 &a = s.vertices[static_cast<nk_size>(s.faces[i + 1 + static_cast<nk_size>(k)])];
						const plan::NkPlanVertex3 &b = s.vertices[static_cast<nk_size>(s.faces[i + 1 + static_cast<nk_size>((k + 1) % n)])];
						if ((a.z < cutZ) != (b.z < cutZ)) {
							const double t = static_cast<double>(cutZ - a.z) / static_cast<double>(b.z - a.z);
							px.PushBack(static_cast<double>(a.x) + t * static_cast<double>(b.x - a.x));
							py.PushBack(static_cast<double>(a.y) + t * static_cast<double>(b.y - a.y));
						}
					}
					i += 1 + static_cast<nk_size>(n);
				}
				if (px.Size() < 3)
					return;
				// l'enveloppe convexe (chaîne monotone d'Andrew), points triés par x puis y
				for (nk_size i = 1; i < px.Size(); ++i) {
					const double x = px[i], y = py[i];
					nk_size j = i;
					while (j > 0 && (px[j - 1] > x || (px[j - 1] == x && py[j - 1] > y))) {
						px[j] = px[j - 1];
						py[j] = py[j - 1];
						--j;
					}
					px[j] = x;
					py[j] = y;
				}
				const nk_size n = px.Size();
				NkVector<nk_size> h;
				h.Resize(2 * n);
				nk_size k = 0;
				auto turns = [&](nk_size o, nk_size a, nk_size b) {
					return (px[a] - px[o]) * (py[b] - py[o]) - (py[a] - py[o]) * (px[b] - px[o]);
				};
				for (nk_size i = 0; i < n; ++i) {
					while (k >= 2 && turns(h[k - 2], h[k - 1], i) <= 0.0)
						--k;
					h[k++] = i;
				}
				for (nk_size i = n - 1, t = k + 1; i-- > 0;) {
					while (k >= t && turns(h[k - 2], h[k - 1], i) <= 0.0)
						--k;
					h[k++] = i;
				}
				for (nk_size i = 0; i + 1 < k; ++i)
					output.PushBack(NkVec2{static_cast<float32>(px[h[i]]), static_cast<float32>(py[h[i]])});
			}

			/// Une chaîne de cotes horizontale (à l'ordonnée écran « y ») ou verticale (à l'abscisse « x »), entre des
			/// positions en demi-unités ; « P » mène du plan à l'écran.
			template <class Projeter>
			void Chain(Pinceau &p, const NkVector<nk_int64> &pos, bool horizontal, float32 line, Projeter P, const NkColor &c,
						NkVector<NkRect> &texts) { // (26/12, lot 5) « textes » : la place de chaque cote écrite
				if (pos.Size() < 2)
					return;
				const float32 tic = 4.f;
				const NkVec2 a = horizontal ? NkVec2{P(static_cast<double>(pos[0]), 0.0).x, line} : NkVec2{line, P(0.0, static_cast<double>(pos[0])).y};
				const NkVec2 z = horizontal ? NkVec2{P(static_cast<double>(pos[pos.Size() - 1]), 0.0).x, line}
											 : NkVec2{line, P(0.0, static_cast<double>(pos[pos.Size() - 1])).y};
				p.Stroke(a, z, c, 1.f);
				for (nk_size i = 0; i < pos.Size(); ++i) {
					const NkVec2 m = horizontal ? NkVec2{P(static_cast<double>(pos[i]), 0.0).x, line} : NkVec2{line, P(0.0, static_cast<double>(pos[i])).y};
					p.Stroke(NkVec2{m.x - tic, m.y + tic}, NkVec2{m.x + tic, m.y - tic}, c, 1.2f); // le tic à 45°
					if (i + 1 >= pos.Size())
						continue;
					const NkVec2 n = horizontal ? NkVec2{P(static_cast<double>(pos[i + 1]), 0.0).x, line}
												 : NkVec2{line, P(0.0, static_cast<double>(pos[i + 1])).y};
					const NkString txt = NkPlanAppMeters((pos[i + 1] - pos[i]) / 2);
					const float32 place = horizontal ? (n.x - m.x) : (m.y - n.y);
					if (place < p.Width(txt.CStr()) + 6.f)
						continue; // trop serré à cette échelle : la cote d'ensemble la dit
					const float32 lt = p.Width(txt.CStr()), lh = p.Height();
					if (horizontal) {
						p.Text((m.x + n.x) * 0.5f, line - p.Height() - 1.f, txt, c, 1);
						texts.PushBack(NkRect{(m.x + n.x) * 0.5f - lt * 0.5f, line - lh - 1.f, lt, lh});
					} else {
						p.VerticalText(line - 3.f, (m.y + n.y) * 0.5f, txt, c);
						texts.PushBack(NkRect{line - 3.f - lh, (m.y + n.y) * 0.5f - lt * 0.5f, lh, lt});
					}
				}
			}

			// ── LE NIVEAU ────────────────────────────────────────────────────────────────────────────────────────
			void DrawLevel(Pinceau &p, const NkRect &z, NkPlanAppState &e, const NkPlanAppTints &t) {
				const NkColor paper{246, 245, 241, 255}, ink{40, 40, 40, 255}, soft{110, 110, 110, 255}, dimension{60, 72, 92, 255};
				p.Rect(z, paper);
				const plan::NkPlanLevel *n = NkPlanAppLevel(e);
				const nk_int32 rank = NkPlanAppLevelRank(e);
				if (!n) {
					p.Text(z.x + z.w * 0.5f, z.y + z.h * 0.5f, NkString("Aucun niveau : ouvrez un plan (.nkplan)"), soft, 1);
					return;
				}
				// l'étendue (demi-unités) : les pièces, les salles au nu extérieur, les murs du niveau
				bool first = true;
				nk_int64 X0 = 0, X1 = 0, Y0 = 0, Y1 = 0;
				auto extend = [&](nk_int64 x, nk_int64 y) {
					if (first) {
						X0 = X1 = x;
						Y0 = Y1 = y;
						first = false;
						return;
					}
					X0 = x < X0 ? x : X0;
					X1 = x > X1 ? x : X1;
					Y0 = y < Y0 ? y : Y0;
					Y1 = y > Y1 ? y : Y1;
				};
				for (nk_size i = 0; i < n->rooms.Size(); ++i)
					for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
						const plan::NkPlanRect &r = n->rooms[i].rects[k];
						extend(2 * r.x0, 2 * r.y0);
						extend(2 * r.x1, 2 * r.y1);
					}
				NkVector<NkVector<plan::NkPlanPoint>> salles; // leur sol (nu intérieur), pour la teinte
				NkVector<nk_size> hallRanks;
				for (nk_size i = 0; i < n->shapes.Size(); ++i) {
					const plan::NkPlanShape &fo = n->shapes[i];
					if (fo.kind != plan::NkPlanShapeKind::NK_PlanShapeKind_Round_Hall && fo.kind != plan::NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
						continue;
					NkVector<plan::NkPlanPoint> c;
					plan::NkPlanShapeOutline(fo, -plan::NkPlanShapeThickness(e.doc, fo), c);
					for (nk_size k = 0; k < c.Size(); ++k)
						extend(c[k].x, c[k].y);
					NkVector<plan::NkPlanPoint> floor;
					plan::NkPlanShapeFloor(e.doc, fo, floor);
					salles.PushBack(floor);
					hallRanks.PushBack(i);
				}
				for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.model.boxes[i];
					if (b.level == rank && IsWall(b.kind)) {
						extend(b.x0, b.y0);
						extend(b.x1, b.y1);
					}
				}
				if (first || X1 <= X0 || Y1 <= Y0) {
					p.Text(z.x + z.w * 0.5f, z.y + z.h * 0.5f, NkString("Ce niveau est vide"), soft, 1);
					return;
				}
				// la mise à l'échelle : le niveau entier dans la zone, marges pour les cotes, puis le zoom et le déplacement
				// (25/12, dispositions) sans tête ni pied (la disposition les écrit ailleurs), la feuille les rend au plan.
				// Avant : const float32 marge = 64.f, tete = 46.f, pied = 30.f;
				// Puis : tete = t.noHeader ? 0.f : 46.f, pied = t.noFooter ? 0.f : 30.f (sans les retraits des cartes) ;
				// lw = z.w - 2.f * marge et cx = z.x + z.w * 0.5f + e.panX (sans retrait à gauche)
				const float32 margin = 64.f, head = (t.noHeader ? 0.f : 46.f) + t.topIndent, foot = (t.noFooter ? 0.f : 30.f) + t.bottomIndent;
				const float32 lw = z.w - 2.f * margin - t.leftIndent, lh = z.h - 2.f * margin - head - foot;
				if (lw < 20.f || lh < 20.f)
					return;
				const double sx = static_cast<double>(lw) / static_cast<double>(X1 - X0), sy = static_cast<double>(lh) / static_cast<double>(Y1 - Y0);
				// (25/12, dispositions) Avant : s = (sx < sy ? sx : sy) * e.zoom2D (l'ampleur vaut 1 par défaut)
				const double s = (sx < sy ? sx : sy) * static_cast<double>(e.zoom2D) * static_cast<double>(t.ampleur);
				const double cx = static_cast<double>(z.x + t.leftIndent + (z.w - t.leftIndent) * 0.5f + e.panX), cy = static_cast<double>(z.y + head + (z.h - head - foot) * 0.5f + e.panY);
				const double mx = static_cast<double>(X0 + X1) * 0.5, my = static_cast<double>(Y0 + Y1) * 0.5;
				auto P = [=](double xd, double yd) {
					return NkVec2{static_cast<float32>(cx + (xd - mx) * s), static_cast<float32>(cy - (yd - my) * s)};
				};
				// (24/12) le cadrage, gardé pour la souris et la sonde de l'image suivante (la même formule que P)
				e.cadrage.valid = true;
				e.cadrage.s = s;
				e.cadrage.cx = cx;
				e.cadrage.cy = cy;
				e.cadrage.mx = mx;
				e.cadrage.my = my;
				// (25/12, dispositions) la grille d'un mètre (20 000 demi-unités), plus marquée tous les 5 m, sous les sols
				if (t.grid && s > 0.0) {
					const double m = 20000.0;
					const double xa = mx + (static_cast<double>(z.x) - cx) / s, xb = mx + (static_cast<double>(z.x + z.w) - cx) / s;
					const double yb = my + (cy - static_cast<double>(z.y)) / s, ya = my + (cy - static_cast<double>(z.y + z.h)) / s;
					const nk_int64 ka = static_cast<nk_int64>(xa / m) - 1, kb = static_cast<nk_int64>(xb / m) + 1;
					const nk_int64 la = static_cast<nk_int64>(ya / m) - 1, lb = static_cast<nk_int64>(yb / m) + 1;
					if (kb - ka < 400 && lb - la < 400) {
						const NkColor end{240, 238, 232, 255}, strong{226, 223, 215, 255};
						for (nk_int64 k = ka; k <= kb; ++k) {
							const float32 gx = P(static_cast<double>(k) * m, 0.0).x;
							if (gx > z.x && gx < z.x + z.w)
								p.Stroke(NkVec2{gx, z.y}, NkVec2{gx, z.y + z.h}, (k % 5 == 0) ? strong : end, 1.f);
						}
						for (nk_int64 l = la; l <= lb; ++l) {
							const float32 gy = P(0.0, static_cast<double>(l) * m).y;
							if (gy > z.y && gy < z.y + z.h)
								p.Stroke(NkVec2{z.x, gy}, NkVec2{z.x + z.w, gy}, (l % 5 == 0) ? strong : end, 1.f);
						}
					}
				}
				auto R = [&](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) { // un rectangle (demi-unités) à l'écran
					const NkVec2 a = P(static_cast<double>(x0), static_cast<double>(y1)), b = P(static_cast<double>(x1), static_cast<double>(y0));
					return NkRect{a.x, a.y, b.x - a.x, b.y - a.y};
				};
				auto PolyHalf = [&](const NkVector<plan::NkPlanPoint> &c, const NkColor &col) {
					NkVector<NkVec2> v;
					for (nk_size k = 0; k < c.Size(); ++k)
						v.PushBack(P(static_cast<double>(c[k].x), static_cast<double>(c[k].y)));
					p.Poly(v.Data(), static_cast<nk_int32>(v.Size()), col);
				};
				p.dl.PushClipRect(z);
				// 1. les sols : pièces, puis salles
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					const NkColor c = RoomTint(q.type, plan::NkPlanIsOpenType(e.doc, q.type));
					for (nk_size k = 0; k < q.rects.Size(); ++k)
						p.Rect(R(2 * q.rects[k].x0, 2 * q.rects[k].y0, 2 * q.rects[k].x1, 2 * q.rects[k].y1), c);
				}
				for (nk_size i = 0; i < salles.Size(); ++i) {
					const plan::NkPlanShape &fo = n->shapes[hallRanks[i]];
					PolyHalf(salles[i], RoomTint(fo.type, plan::NkPlanIsOpenType(e.doc, fo.type)));
				}
				// 2. les marches du niveau sous la coupe (leurs contours), puis ce que coupe le plan à 1,20 m : murs en
				// noir, menuiseries en bois, vitrages en bleu ; les solides par leur section
				const nk_int64 cutZ = 2 * (n->z + 12000);
				const NkColor stepTint{150, 150, 150, 255};
				for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.model.boxes[i];
					if (b.level != rank || b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Step || b.z1 > cutZ)
						continue;
					const NkRect r = R(b.x0, b.y0, b.x1, b.y1);
					const NkVec2 c4[4] = {{r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h}};
					p.Contour(c4, 4, stepTint, 1.f);
				}
				for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.model.boxes[i];
					if (b.level != rank || b.z0 > cutZ || b.z1 <= cutZ)
						continue;
					NkColor c;
					if (IsWall(b.kind))
						c = NkColor{44, 44, 44, 255};
					else if (b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery)
						c = NkColor{139, 104, 74, 255};
					else if (b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing)
						c = NkColor{74, 134, 197, 255};
					else
						continue;
					p.Rect(R(b.x0, b.y0, b.x1, b.y1), c);
				}
				NkVector<NkVec2> sec;
				// (26/12) les marches et les noyaux coupés (l'escalier tournant), en pixels : les étiquettes s'en écartent
				NkVector<NkRect> stairs;
				for (nk_size i = 0; i < e.model.solids.Size(); ++i) {
					const plan::NkPlanSolid &so = e.model.solids[i];
					if (so.level != rank)
						continue;
					Section(so, cutZ, sec);
					if (sec.Size() < 3)
						continue;
					if (so.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Step || so.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Column) {
						float32 ex0 = 0.f, ey0 = 0.f, ex1 = 0.f, ey1 = 0.f;
						for (nk_size k = 0; k < sec.Size(); ++k) {
							const NkVec2 q = P(static_cast<double>(sec[k].x), static_cast<double>(sec[k].y));
							ex0 = (k == 0 || q.x < ex0) ? q.x : ex0;
							ey0 = (k == 0 || q.y < ey0) ? q.y : ey0;
							ex1 = (k == 0 || q.x > ex1) ? q.x : ex1;
							ey1 = (k == 0 || q.y > ey1) ? q.y : ey1;
						}
						stairs.PushBack(NkRect{ex0, ey0, ex1 - ex0, ey1 - ey0});
					}
					const NkColor c = IsWall(so.kind) ? NkColor{44, 44, 44, 255}
													   : (so.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing ? NkColor{74, 134, 197, 255}
																										  : (so.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery ? NkColor{139, 104, 74, 255}
																																							   : NkColor{120, 120, 120, 255}));
					for (nk_size k = 0; k < sec.Size(); ++k)
						sec[k] = P(static_cast<double>(sec[k].x), static_cast<double>(sec[k].y));
					p.Poly(sec.Data(), static_cast<nk_int32>(sec.Size()), c);
				}
				// 3. les noms et les surfaces nettes (celles du cœur), au milieu du plus grand rectangle de chaque pièce
				NkVector<nk_int64> S;
				plan::NkPlanSurfaces(e.doc, *n, S);
				const float32 lh2 = p.Height();
				// (26/12) L'ÉTIQUETTE (nom, surface) NE SE POSE PLUS SUR L'ESCALIER DE LA PIÈCE : la flèche de l'escalier
				// tournant couvrait « Tour » (capture du banc 15). Le bloc des deux lignes, centré en m, est comparé à
				// l'enveloppe des marches et noyaux coupés qui tombent dans la pièce (« dans », en pixels) ; s'il la touche,
				// il passe sous elle, ou au-dessus, pourvu qu'il reste dans la pièce ; sinon il reste au milieu. Une pièce
				// sans escalier tournant garde son étiquette au milieu. Contre-épreuve : « etiquette_sur_escalier ».
				e.labels.Clear();
				auto Overlaps = [](const NkRect &a, const NkRect &b) {
					return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
				};
				auto Contains = [](const NkRect &a, const NkRect &b) {
					return b.x >= a.x && b.y >= a.y && b.x + b.w <= a.x + a.w && b.y + b.h <= a.y + a.h;
				};
				auto Label = [&](const NkString &name, const NkString &surface, const NkVec2 &m, const NkRect &in) {
					const float32 l1 = p.Width(name.CStr()), l2 = p.Width(surface.CStr());
					const float32 half = (l1 > l2 ? l1 : l2) * 0.5f + 2.f;
					auto Block = [&](float32 cy) { return NkRect{m.x - half, cy - lh2 - 2.f, 2.f * half, 2.f * lh2 + 5.f}; };
					float32 cy = m.y;
					bool moved = false;
					bool aEnv = false;
					NkRect env{0.f, 0.f, 0.f, 0.f};
					for (nk_size k = 0; k < stairs.Size(); ++k) {
						if (!Overlaps(stairs[k], in))
							continue;
						if (!aEnv) {
							env = stairs[k];
							aEnv = true;
							continue;
						}
						const float32 x1 = env.x + env.w > stairs[k].x + stairs[k].w ? env.x + env.w : stairs[k].x + stairs[k].w;
						const float32 y1 = env.y + env.h > stairs[k].y + stairs[k].h ? env.y + env.h : stairs[k].y + stairs[k].h;
						env.x = env.x < stairs[k].x ? env.x : stairs[k].x;
						env.y = env.y < stairs[k].y ? env.y : stairs[k].y;
						env.w = x1 - env.x;
						env.h = y1 - env.y;
					}
					if (aEnv && !NkPlanAppLabelOnStair() && Overlaps(Block(cy), env)) {
						const float32 below = env.y + env.h + lh2 + 4.f, above = env.y - lh2 - 5.f;
						if (Contains(in, Block(below))) {
							cy = below;
							moved = true;
						} else if (Contains(in, Block(above))) {
							cy = above;
							moved = true;
						}
					}
					p.Text(m.x, cy - lh2, name, ink, 1);
					p.Text(m.x, cy + 1.f, surface, NkColor{10, 79, 87, 255}, 1);
					const NkRect b = Block(cy);
					NkPlanAppLabel labelItem;
					labelItem.name = name;
					labelItem.x0 = b.x;
					labelItem.y0 = b.y;
					labelItem.x1 = b.x + b.w;
					labelItem.y1 = b.y + b.h;
					labelItem.moved = moved;
					e.labels.PushBack(labelItem);
				};
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					if (q.nameHidden || q.name.Empty() || q.rects.Size() == 0)
						continue;
					nk_size g = 0;
					for (nk_size k = 1; k < q.rects.Size(); ++k)
						if ((q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0) > (q.rects[g].x1 - q.rects[g].x0) * (q.rects[g].y1 - q.rects[g].y0))
							g = k;
					const plan::NkPlanRect &r = q.rects[g];
					const NkVec2 m = q.hasLabel ? P(static_cast<double>(2 * q.label.x), static_cast<double>(2 * q.label.y))
												  : P(static_cast<double>(r.x0 + r.x1), static_cast<double>(r.y0 + r.y1));
					const float32 roomWidth = static_cast<float32>(static_cast<double>(2 * (r.x1 - r.x0)) * s);
					if (roomWidth < p.Width(q.name.CStr()) * 0.6f)
						continue; // illisible à cette échelle : on zoome
					// (26/12) par Etiqueter (l'escalier évité) ; avant :
					//   p.Texte(m.x, m.y - lh2, q.name, encre, 1);
					//   if (i < S.Size())
					//       p.Texte(m.x, m.y + 1.f, plan::NkPlanQuartersFr(S[i]) + " m²", NkColor{10, 79, 87, 255}, 1);
					Label(q.name, i < S.Size() ? plan::NkPlanQuartersFr(S[i]) + " m²" : NkString(), m, R(2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1));
				}
				for (nk_size i = 0; i < salles.Size(); ++i) {
					const plan::NkPlanShape &fo = n->shapes[hallRanks[i]];
					if (fo.nameHidden || fo.name.Empty())
						continue;
					double sxm = 0.0, sym = 0.0;
					for (nk_size k = 0; k < salles[i].Size(); ++k) {
						sxm += static_cast<double>(salles[i][k].x);
						sym += static_cast<double>(salles[i][k].y);
					}
					const double count = static_cast<double>(salles[i].Size() > 0 ? salles[i].Size() : 1);
					const NkVec2 m = P(sxm / count, sym / count);
					const double a = plan::NkPlanAreaHalfUnits(salles[i]);
					const nk_int64 q = plan::NkPlanRound((a < 0.0 ? -a : a) * static_cast<double>(plan::NK_PLAN_QUARTERS_PER_M2));
					// (26/12) par Etiqueter, dans l'enveloppe de la salle en pixels (l'escalier tournant évité) ; avant :
					//   p.Texte(m.x, m.y - lh2, fo.name, encre, 1);
					//   p.Texte(m.x, m.y + 1.f, plan::NkPlanQuartersFr(q) + " m²", NkColor{10, 79, 87, 255}, 1);
					float32 sx0 = m.x, sy0 = m.y, sx1 = m.x, sy1 = m.y;
					for (nk_size k = 0; k < salles[i].Size(); ++k) {
						const NkVec2 c = P(static_cast<double>(salles[i][k].x), static_cast<double>(salles[i][k].y));
						sx0 = c.x < sx0 ? c.x : sx0;
						sy0 = c.y < sy0 ? c.y : sy0;
						sx1 = c.x > sx1 ? c.x : sx1;
						sy1 = c.y > sy1 ? c.y : sy1;
					}
					Label(fo.name, plan::NkPlanQuartersFr(q) + " m²", m, NkRect{sx0, sy0, sx1 - sx0, sy1 - sy0});
				}
				// (24/12) 3 bis. le mur sous la souris (surligné), et le mur tenu à sa place d'arrivée, avec le
				// déplacement écrit à côté : rien ne change dans le document avant le relâchement
				// (26/12, lot 4) LES ÉTIQUETTES DU CURSEUR (mesures, accrochage, refus) : retenues ici et peintes après les
				// cotes et le pied, sur leur fond de papier ; avant, chacune était peinte sur place et les cotes passaient
				// par-dessus (l'étiquette « guide » mêlée à la cote totale)
				struct CursorLabel {
						float32 x = 0.f, y = 0.f;
						NkString text;
						NkColor ink;
				};
				NkVector<CursorLabel> cursor;
				auto AtCursor = [&](float32 x, float32 y, const NkString &s, const NkColor &c) {
					CursorLabel ec;
					ec.x = x;
					ec.y = y;
					ec.text = s;
					ec.ink = c;
					cursor.PushBack(ec);
				};
				const NkPlanAppWall &mv = e.wallDrag ? e.saisi : e.hover;
				if (mv.found) {
					const bool vert = mv.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const nk_int64 pos = 2 * (mv.pos + (e.wallDrag ? e.wallDelta : 0));
					const NkVec2 a = vert ? P(static_cast<double>(pos), static_cast<double>(2 * mv.de)) : P(static_cast<double>(2 * mv.de), static_cast<double>(pos));
					const NkVec2 b = vert ? P(static_cast<double>(pos), static_cast<double>(2 * mv.a)) : P(static_cast<double>(2 * mv.a), static_cast<double>(pos));
					// (25/12, lot 3) sous un fantôme, le mur visé reste fin (2 px) : le fantôme se voit par-dessus (banc 12 :
					// le fantôme admis, de la même teinte et presque de la même épaisseur, se perdait dans le mur surligné).
					// Avant : p.Trait(a, b, t.accent, e.wallDrag ? 5.f : 4.f);
					p.Stroke(a, b, t.accent, e.wallDrag ? 5.f : (e.ghost ? 2.f : 4.f));
					if (e.wallDrag) {
						NkString d = (e.wallDelta > 0 ? NkString("+") : NkString()) + NkPlanAppMeters(e.wallDelta) + " m";
						if (!e.wallInput.Empty())
							d += NkString(" (tapé : ") + e.wallInput + ")";
						// (24/12) l'étiquette du côté OÙ VA le mur (elle chevauchait le mur d'origine, capture
						// pendant_souris.png du banc 3), sur un fond de papier pour rester lisible par-dessus les traits,
						// près d'un BOUT du mur et non au milieu (au milieu, elle couvrait la surface de la pièce, banc 4)
						const float32 lt = p.Width(d.CStr());
						const bool towardMinus = e.wallDelta < 0;
						const float32 top = a.y < b.y ? a.y : b.y, left = a.x < b.x ? a.x : b.x;
						const float32 tx = vert ? (towardMinus ? a.x - 10.f - lt : a.x + 10.f) : left + 10.f;
						const float32 ty = vert ? top + 8.f : (towardMinus ? a.y + 8.f : a.y - lh2 - 8.f);
						AtCursor(tx, ty, d, t.accent);
					}
				}
				// (26/12, lot 6) les hauteurs particulières, écrites au milieu de leur mur
				for (nk_size i = 0; i < n->wallHeights.Size(); ++i) {
					const plan::NkPlanWallHeight &h = n->wallHeights[i];
					const bool vh = h.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double ph = 2.0 * static_cast<double>(h.pos), mh = static_cast<double>(h.from + h.to);
					const NkVec2 c = vh ? P(ph, mh) : P(mh, ph);
					const NkString s = NkString("h ") + NkPlanAppMeters(h.h);
					const float32 lt = p.Width(s.CStr());
					p.Rect(NkRect{c.x - lt * 0.5f - 3.f, c.y - lh2 * 0.5f - 1.f, lt + 6.f, lh2 + 2.f}, NkColor{246, 245, 241, 235});
					p.Text(c.x, c.y - lh2 * 0.5f, s, NkColor{200, 90, 40, 255}, 1);
				}
				// (26/12, lot 5) le mur choisi, et la distance qu'on tape pour le doubler
				if (e.chosenWall && !e.wallDrag) {
					const bool vc = e.chosen.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double pc = 2.0 * static_cast<double>(e.chosen.pos), c0 = 2.0 * static_cast<double>(e.chosen.de), c1 = 2.0 * static_cast<double>(e.chosen.a);
					const NkVec2 a = vc ? P(pc, c0) : P(c0, pc), b = vc ? P(pc, c1) : P(c1, pc);
					p.Stroke(a, b, t.accent, 5.f);
					if (!e.doubleInput.Empty())
						AtCursor((a.x + b.x) * 0.5f + 10.f, (a.y + b.y) * 0.5f - lh2 * 0.5f, NkString("doubler à ") + e.doubleInput + " m", t.accent);
				}
				// (27/12, lot 10) le mur dont la VUE DE FACE est ouverte : un trait violet sur toute sa longueur, et une flèche venue du
				// côté d'où on le regarde (de 0,90 m à 0,25 m du mur, en son milieu), « vue de face » écrit à son pied
				e.elev.strokePlan = false;
				if (e.elev.open && e.elev.building == e.building && e.elev.level == e.level) {
					const NkPlanAppWall &me = e.elev.wall;
					const bool ve = me.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double pe = 2.0 * static_cast<double>(me.pos), e0 = 2.0 * static_cast<double>(me.de), e1 = 2.0 * static_cast<double>(me.a);
					const NkVec2 a = ve ? P(pe, e0) : P(e0, pe), b = ve ? P(pe, e1) : P(e1, pe);
					const NkColor violet{120, 70, 180, 255};
					p.Stroke(a, b, violet, 4.f);
					const double middle = (e0 + e1) * 0.5, c = static_cast<double>(e.elev.dimension);
					const NkVec2 q0 = ve ? P(pe + c * 18000.0, middle) : P(middle, pe + c * 18000.0);
					const NkVec2 q1 = ve ? P(pe + c * 5000.0, middle) : P(middle, pe + c * 5000.0);
					const float32 fdx = q1.x - q0.x, fdy = q1.y - q0.y, fl = math::NkSqrt(fdx * fdx + fdy * fdy);
					if (fl >= 4.f) {
						const float32 ux = fdx / fl, uy = fdy / fl;
						p.Stroke(q0, q1, violet, 2.5f);
						p.Stroke(q1, NkVec2{q1.x - ux * 8.f - uy * 5.f, q1.y - uy * 8.f + ux * 5.f}, violet, 2.5f);
						p.Stroke(q1, NkVec2{q1.x - ux * 8.f + uy * 5.f, q1.y - uy * 8.f - ux * 5.f}, violet, 2.5f);
						// à la queue de la flèche, du côté opposé au mur (essai 10a, elevation.bmp : écrit du côté du mur, sur le palier)
						// avant : AtCursor(q0.x + (ux < 0.f ? -10.f - p.Largeur("vue de face") : 8.f), q0.y + (uy < 0.f ? 4.f : -lh2 - 4.f), ...)
						const float32 le = p.Width("vue de face");
						const bool horizontalArrow = ux * ux > uy * uy;
						const float32 ex = horizontalArrow ? (ux < 0.f ? q0.x + 6.f : q0.x - 6.f - le) : q0.x + 6.f;
						const float32 ey = horizontalArrow ? q0.y - lh2 - 4.f : (uy < 0.f ? q0.y + 4.f : q0.y - lh2 - 4.f);
						AtCursor(ex, ey, NkString("vue de face"), violet);
					}
					e.elev.strokePlan = true;
				}
				// (24/12, lot 2) 3 ter. la pièce tenue : son contour à sa place d'arrivée, et le déplacement écrit
				// au-dessus de son coin haut gauche (fond de papier) ; rien ne change dans le document avant le relâchement
				if (e.roomDrag && e.roomInput < n->rooms.Size()) {
					const plan::NkPlanRoom &q = n->rooms[e.roomInput];
					float32 top = 1.0e9f, left = 1.0e9f;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const plan::NkPlanRect &r = q.rects[k];
						const NkVec2 hg = P(static_cast<double>(2 * (r.x0 + e.deltaPX)), static_cast<double>(2 * (r.y1 + e.deltaPY)));
						const NkVec2 bd = P(static_cast<double>(2 * (r.x1 + e.deltaPX)), static_cast<double>(2 * (r.y0 + e.deltaPY)));
						p.Stroke(hg, NkVec2{bd.x, hg.y}, t.accent, 3.f);
						p.Stroke(NkVec2{bd.x, hg.y}, bd, t.accent, 3.f);
						p.Stroke(bd, NkVec2{hg.x, bd.y}, t.accent, 3.f);
						p.Stroke(NkVec2{hg.x, bd.y}, hg, t.accent, 3.f);
						top = hg.y < top ? hg.y : top;
						left = hg.x < left ? hg.x : left;
					}
					if (q.rects.Size() > 0) {
						const NkString d = NkString("x ") + (e.deltaPX > 0 ? NkString("+") : NkString()) + NkPlanAppMeters(e.deltaPX) + " m · y " +
										   (e.deltaPY > 0 ? NkString("+") : NkString()) + NkPlanAppMeters(e.deltaPY) + " m";
						const float32 lt = p.Width(d.CStr());
						// (24/12) gardée dans la vue : près du bord droit, elle sortait du cadre (capture pendant_piece du banc 7)
						const float32 txMax = z.x + z.w - 8.f - lt, tyMin = z.y + 6.f;
						const float32 tx = left < txMax ? left : txMax;
						const float32 ty = top - lh2 - 8.f > tyMin ? top - lh2 - 8.f : tyMin;
						AtCursor(tx, ty, d, t.accent);
					}
				}
				// (24/12, lot 2) la porte ou la fenêtre que la gomme retirerait au clic, surlignée sur sa largeur
				if (e.hoveredOpening.found) {
					const NkPlanAppOpening &o = e.hoveredOpening;
					const bool okDoor = o.door && o.index < n->doors.Size(), okWindow = !o.door && o.index < n->windows.Size();
					if (okDoor || okWindow) {
						const plan::NkPlanOrientation se = okDoor ? n->doors[o.index].orientation : n->windows[o.index].orientation;
						const nk_int64 po = okDoor ? n->doors[o.index].pos : n->windows[o.index].pos;
						const nk_int64 ce = okDoor ? n->doors[o.index].center : n->windows[o.index].center;
						const nk_int64 la = okDoor ? n->doors[o.index].width : n->windows[o.index].width;
						const bool vert = se == plan::NkPlanOrientation::NK_PlanOrientation_V;
						const double d0 = static_cast<double>(2 * ce - la), d1 = static_cast<double>(2 * ce + la), pp = static_cast<double>(2 * po);
						p.Stroke(vert ? P(pp, d0) : P(d0, pp), vert ? P(pp, d1) : P(d1, pp), t.accent, 7.f);
					}
				}
				// (25/12, lot 3) la pièce que la gomme retirerait au clic : son contour surligné ; et le rectangle d'une
				// pièce en cours de tracé (outil Pièce), avec ses mesures écrites au-dessus
				auto Contour = [&](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1, float32 ep) {
					const NkVec2 hg = P(static_cast<double>(2 * x0), static_cast<double>(2 * y1)), bd = P(static_cast<double>(2 * x1), static_cast<double>(2 * y0));
					p.Stroke(hg, NkVec2{bd.x, hg.y}, t.accent, ep);
					p.Stroke(NkVec2{bd.x, hg.y}, bd, t.accent, ep);
					p.Stroke(bd, NkVec2{hg.x, bd.y}, t.accent, ep);
					p.Stroke(NkVec2{hg.x, bd.y}, hg, t.accent, ep);
					return hg;
				};
				if (e.hoveredRoom >= 0 && static_cast<nk_size>(e.hoveredRoom) < n->rooms.Size()) {
					const plan::NkPlanRoom &q = n->rooms[static_cast<nk_size>(e.hoveredRoom)];
					for (nk_size k = 0; k < q.rects.Size(); ++k)
						(void)Contour(q.rects[k].x0, q.rects[k].y0, q.rects[k].x1, q.rects[k].y1, 5.f);
				}
				if (e.traceRoom) {
					const nk_int64 x0 = e.traceX0 < e.traceX1 ? e.traceX0 : e.traceX1, x1 = e.traceX0 < e.traceX1 ? e.traceX1 : e.traceX0;
					const nk_int64 y0 = e.traceY0 < e.traceY1 ? e.traceY0 : e.traceY1, y1 = e.traceY0 < e.traceY1 ? e.traceY1 : e.traceY0;
					const NkVec2 hg = Contour(x0, y0, x1, y1, 3.f);
					// (26/12, lot 4) la cote en direct, avec ce qui est tapé ou figé, et la dimension qu'on tape
					auto Dimension = [&](nk_int32 axis, nk_int64 l) {
						NkString s = NkPlanAppMeters(l) + " m";
						if (!e.traceInput[axis].Empty())
							s += NkString(" (tapé : ") + e.traceInput[axis] + ")";
						else if (e.axisLocked && e.movedAxis == axis)
							s += " (figé)";
						else if (e.traceField == axis && e.traceField == 1)
							s += " (à taper)";
						return s;
					};
					const NkString d = Dimension(0, x1 - x0) + " × " + Dimension(1, y1 - y0);
					const float32 lt = p.Width(d.CStr());
					const float32 txMax = z.x + z.w - 8.f - lt, tyMin = z.y + 6.f;
					const float32 tx = hg.x < txMax ? hg.x : txMax;
					const float32 ty = hg.y - lh2 - 8.f > tyMin ? hg.y - lh2 - 8.f : tyMin;
					AtCursor(tx, ty, d, t.accent);
				}
				// (26/12, lot 2) LE REPÈRE DE L'ACCROCHAGE (outil Pièce) : carré vert sur une extrémité de mur, triangle sur un
				// milieu, croix sur la grille, diagonale en pointillé depuis le premier coin à 45° ; le mot à côté
				if (e.tool == NkPlanAppTool::NK_PlanAppTool_Room && e.snap != NkPlanAppSnap::NK_PlanAppSnap_None) {
					const NkVec2 a = P(static_cast<double>(2 * e.snapX), static_cast<double>(2 * e.snapY));
					const NkColor vertA{34, 139, 84, 255}, gray{90, 90, 90, 255};
					const char *word = "";
					switch (e.snap) {
						case NkPlanAppSnap::NK_PlanAppSnap_Endpoint: {
							p.Rect(NkRect{a.x - 5.f, a.y - 5.f, 10.f, 10.f}, vertA);
							word = "extrémité";
							break;
						}
						case NkPlanAppSnap::NK_PlanAppSnap_Middle: {
							const NkVec2 sort[3] = {{a.x, a.y - 7.f}, {a.x + 6.f, a.y + 5.f}, {a.x - 6.f, a.y + 5.f}};
							p.Poly(sort, 3, NkColor{0, 150, 170, 255});
							word = "milieu";
							break;
						}
						case NkPlanAppSnap::NK_PlanAppSnap_Grid: {
							p.Stroke(NkVec2{a.x - 6.f, a.y - 6.f}, NkVec2{a.x + 6.f, a.y + 6.f}, gray, 2.f);
							p.Stroke(NkVec2{a.x - 6.f, a.y + 6.f}, NkVec2{a.x + 6.f, a.y - 6.f}, gray, 2.f);
							word = "grille";
							break;
						}
						case NkPlanAppSnap::NK_PlanAppSnap_Diagonal: {
							const NkVec2 o = P(static_cast<double>(2 * e.traceX0), static_cast<double>(2 * e.traceY0));
							const float32 lx = a.x - o.x, ly = a.y - o.y;
							for (nk_int32 q = 0; q < 12; q += 2) // un pointillé de six traits
								p.Stroke(NkVec2{o.x + lx * static_cast<float32>(q) / 12.f, o.y + ly * static_cast<float32>(q) / 12.f},
										NkVec2{o.x + lx * static_cast<float32>(q + 1) / 12.f, o.y + ly * static_cast<float32>(q + 1) / 12.f}, t.accent, 2.f);
							word = "45°";
							break;
						}
						case NkPlanAppSnap::NK_PlanAppSnap_Guide: {
							// (26/12, lot 3) les lignes de guidage en pointillé, du point du mur au point calé, et un losange
							auto dashed = [&](const NkVec2 &u0, const NkVec2 &u1) {
								const float32 lx = u1.x - u0.x, ly = u1.y - u0.y;
								const float32 l = math::NkSqrt(lx * lx + ly * ly);
								const nk_int32 count = l > 10.f ? static_cast<nk_int32>(l / 10.f) : 1;
								for (nk_int32 q = 0; q < count; ++q) {
									const float32 t0 = static_cast<float32>(q) / static_cast<float32>(count), t1 = t0 + 0.6f / static_cast<float32>(count);
									p.Stroke(NkVec2{u0.x + lx * t0, u0.y + ly * t0}, NkVec2{u0.x + lx * t1, u0.y + ly * t1}, NkColor{200, 90, 40, 255}, 1.5f);
								}
							};
							if (e.guideX)
								dashed(P(static_cast<double>(2 * e.guideXPos), static_cast<double>(2 * e.guideXDe)), a);
							if (e.guideY)
								dashed(P(static_cast<double>(2 * e.guideYDe), static_cast<double>(2 * e.guideYPos)), a);
							const NkVec2 los[4] = {{a.x, a.y - 6.f}, {a.x + 6.f, a.y}, {a.x, a.y + 6.f}, {a.x - 6.f, a.y}};
							p.Poly(los, 4, NkColor{200, 90, 40, 255});
							word = e.guideX && e.guideY ? "guides" : "guide";
							break;
						}
						default:
							break;
					}
					AtCursor(a.x + 13.f, a.y + 8.f, NkString(word), NkColor{30, 30, 30, 255});
				}
				// (26/12, lot 3) le mur glissé calé sur un mur parallèle : leur ligne commune en pointillé, sur l'étendue des deux
				if (e.wallDrag && e.guideWall) {
					const bool vm = e.saisi.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double pp = 2.0 * static_cast<double>(e.guideWallPos), d0 = 2.0 * static_cast<double>(e.guideWallFrom),
								 d1 = 2.0 * static_cast<double>(e.guideWallTo);
					const NkVec2 u0 = vm ? P(pp, d0) : P(d0, pp), u1 = vm ? P(pp, d1) : P(d1, pp);
					const float32 lx = u1.x - u0.x, ly = u1.y - u0.y;
					const float32 l = math::NkSqrt(lx * lx + ly * ly);
					const nk_int32 count = l > 10.f ? static_cast<nk_int32>(l / 10.f) : 1;
					for (nk_int32 q = 0; q < count; ++q) {
						const float32 t0 = static_cast<float32>(q) / static_cast<float32>(count), t1 = t0 + 0.6f / static_cast<float32>(count);
						p.Stroke(NkVec2{u0.x + lx * t0, u0.y + ly * t0}, NkVec2{u0.x + lx * t1, u0.y + ly * t1}, NkColor{200, 90, 40, 255}, 1.5f);
					}
				}
				// (25/12, lot 3) le fantôme de la porte ou de la fenêtre sous la souris : sur sa largeur, à sa place ; teinte
				// de l'accent si le clic la poserait, rouge sinon, avec le refus écrit au-dessus
				e.dashesPlan = 0; // (27/12, lot 9) les tirets de l'axe de la fenêtre en colonne, comptés ci-dessous
				if (e.ghost) {
					const bool doorF = e.tool == NkPlanAppTool::NK_PlanAppTool_Door;
					const nk_int64 la = doorF ? NK_PLAN_APP_DOOR_WIDTH : NK_PLAN_APP_WINDOW_WIDTH;
					const bool vertF = e.wallGhost.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double d0 = static_cast<double>(2 * e.ghostAlong - la), d1 = static_cast<double>(2 * e.ghostAlong + la);
					const double pp = static_cast<double>(2 * e.wallGhost.pos);
					// vert si le clic la poserait, rouge sinon (l'accent se confondait avec le mur surligné)
					const NkColor cf = e.allowedGhost ? NkColor{34, 139, 84, 255} : NkColor{196, 64, 52, 255};
					const NkVec2 f0 = vertF ? P(pp, d0) : P(d0, pp), f1 = vertF ? P(pp, d1) : P(d1, pp);
					p.Stroke(f0, f1, cf, 7.f);
					// (27/12, lot 9) LA FENÊTRE EN COLONNE : calée sur l'axe d'une fenêtre de l'étage voisin, l'axe est montré en
					// pointillé violet, perpendiculaire au mur (1,20 m de chaque côté), avec le nom court de cet étage côté dehors
					const plan::NkPlanBuilding *bc = e.building >= 0 && static_cast<nk_size>(e.building) < e.doc.buildings.Size()
														 ? &e.doc.buildings[static_cast<nk_size>(e.building)]
														 : nullptr;
					if (e.columnPlan.found && bc && e.columnPlan.level >= 0 && static_cast<nk_size>(e.columnPlan.level) < bc->levels.Size()) {
						const NkColor violet{120, 70, 180, 255};
						const double ax = static_cast<double>(2 * e.ghostAlong);
						const NkVec2 a0 = vertF ? P(pp - 24000.0, ax) : P(ax, pp - 24000.0), a1 = vertF ? P(pp + 24000.0, ax) : P(ax, pp + 24000.0);
						const float32 dxA = a1.x - a0.x, dyA = a1.y - a0.y;
						const float32 lA = math::NkSqrt(dxA * dxA + dyA * dyA);
						const nk_int32 tickCountA = lA > 10.f ? static_cast<nk_int32>(lA / 10.f) : 1;
						for (nk_int32 q = 0; q < tickCountA; ++q) {
							const float32 t0 = static_cast<float32>(q) / static_cast<float32>(tickCountA), t1 = t0 + 0.6f / static_cast<float32>(tickCountA);
							p.Stroke(NkVec2{a0.x + dxA * t0, a0.y + dyA * t0}, NkVec2{a0.x + dxA * t1, a0.y + dyA * t1}, violet, 1.5f);
						}
						e.dashesPlan += tickCountA;
						// l'étiquette au bout côté DEDANS (celui qui va vers le milieu du niveau) : dehors, elle tombait sur la chaîne
						// des cotes (essai 9a, colonne_2d.png : « axe : Rez » sur la cote de 18,70) ; à côté du bout d'un axe vertical,
						// au-dessus du bout d'un axe horizontal
						plan::NkPlanRect box;
						bool towardPlus = true;
						if (NkPlanAppLevelBox(*n, box)) {
							const nk_int64 middle = vertF ? box.x0 + box.x1 : box.y0 + box.y1; // demi-unités
							towardPlus = 2 * e.wallGhost.pos < middle;
						}
						const NkVec2 bout = towardPlus ? a1 : a0;
						const NkString axis = NkString("axe : ") + bc->levels[static_cast<nk_size>(e.columnPlan.level)].shortName;
						if (vertF)
							AtCursor(bout.x - p.Width(axis.CStr()) * 0.5f, bout.y - lh2 - 6.f, axis, violet);
						else
							AtCursor(bout.x + 8.f, bout.y - lh2 * 0.5f, axis, violet);
					}
					if (!e.allowedGhost && !e.ghostReason.Empty()) {
						const float32 lt = p.Width(e.ghostReason.CStr());
						const float32 txMax = z.x + z.w - 8.f - lt, tyMin = z.y + 6.f;
						const float32 gx = f0.x < f1.x ? f0.x : f1.x, gy = f0.y < f1.y ? f0.y : f1.y;
						const float32 tx = gx < txMax ? gx : txMax;
						const float32 ty = gy - lh2 - 10.f > tyMin ? gy - lh2 - 10.f : tyMin;
						AtCursor(tx, ty, e.ghostReason, cf);
					}
				}
				p.dl.PopClipRect();
				// 4. les cotes : la chaîne des pièces et celle de l'ensemble (nu extérieur), en bas puis à gauche
				NkVector<nk_int64> xs, ys;
				for (nk_size i = 0; i < n->rooms.Size(); ++i)
					for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
						xs.PushBack(2 * n->rooms[i].rects[k].x0);
						xs.PushBack(2 * n->rooms[i].rects[k].x1);
						ys.PushBack(2 * n->rooms[i].rects[k].y0);
						ys.PushBack(2 * n->rooms[i].rects[k].y1);
					}
				SortUnique(xs);
				SortUnique(ys);
				NkVector<nk_int64> ensX, ensY;
				ensX.PushBack(X0);
				ensX.PushBack(X1);
				ensY.PushBack(Y0);
				ensY.PushBack(Y1);
				const float32 bottom = P(0.0, static_cast<double>(Y0)).y, left = P(static_cast<double>(X0), 0.0).x;
				NkVector<NkRect> dimensionTexts;
				Chain(p, xs, true, bottom + 24.f, P, dimension, dimensionTexts);
				Chain(p, ensX, true, bottom + 46.f, P, dimension, dimensionTexts);
				Chain(p, ys, false, left - 24.f, P, dimension, dimensionTexts);
				Chain(p, ensY, false, left - 46.f, P, dimension, dimensionTexts);
				// 5. la tête et le pied de la feuille
				const plan::NkPlanBuilding &bt = e.doc.buildings[static_cast<nk_size>(e.building)];
				// (25/12, dispositions) la tête et le pied se taisent quand la disposition les écrit ailleurs
				if (!t.noHeader) {
					p.Text(z.x + 14.f, z.y + 8.f, e.doc.title.Empty() ? NkString("Plan sans titre") : e.doc.title, ink);
					p.Text(z.x + 14.f, z.y + 8.f + lh2 + 2.f,
							bt.name + " · " + n->name + " · sol à " + NkPlanAppMeters(n->z) + " m · hauteur " + NkPlanAppMeters(n->h) + " m · coupe à 1,20 m", soft);
				}
				NkString footerText = NkString("Emprise au sol : ") + plan::NkPlanQuartersFr(e.totalFootprint) + " m²";
				if (e.doc.hasTerrain)
					footerText += NkString(" · CES : ") + NkPlanAppMeters(e.ces);
				footerText += e.rulesOk ? NkString(" · règles des pièces : vérifiées") : NkString(" · règles des pièces : à revoir");
				if (!t.noFooter)
					p.Text(z.x + 14.f, z.y + z.h - lh2 - 8.f, footerText, ink);
				// (26/12, lot 4) les étiquettes du curseur, au-dessus de tout
				// (26/12, lot 5) et à côté des cotes : une étiquette qui mordrait sur une cote écrite descend juste dessous (au
				// bas de la vue, elle monte au-dessus). Contre-épreuve « etiquette_sur_cote ».
				auto Mord = [&](const NkRect &r, NkRect &gene) {
					for (nk_size k = 0; k < dimensionTexts.Size(); ++k) {
						const NkRect &o = dimensionTexts[k];
						if (r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h) {
							gene = o;
							return true;
						}
					}
					return false;
				};
				e.cursorCount = static_cast<nk_int32>(cursor.Size());
				e.cursorOverlapCount = 0;
				for (nk_size i = 0; i < cursor.Size(); ++i) {
					const CursorLabel &ec = cursor[i];
					NkRect r{ec.x - 4.f, ec.y - 2.f, p.Width(ec.text.CStr()) + 8.f, lh2 + 4.f}, gene{0.f, 0.f, 0.f, 0.f};
					const float32 y0 = r.y;
					for (nk_int32 q = 0; q < 8 && !NkPlanAppLabelOnDimension() && Mord(r, gene); ++q)
						r.y = gene.y + gene.h + 1.f;
					if (r.y + r.h > z.y + z.h) {
						r.y = y0;
						for (nk_int32 q = 0; q < 8 && Mord(r, gene); ++q)
							r.y = gene.y - r.h - 1.f;
					}
					if (Mord(r, gene))
						++e.cursorOverlapCount;
					p.Rect(r, NkColor{246, 245, 241, 250});
					p.Text(r.x + 4.f, r.y + 2.f, ec.text, ec.ink);
				}
			}

			// ── LE PLAN DE MASSE ─────────────────────────────────────────────────────────────────────────────────
			// (25/12, dispositions) les teintes passent aussi au plan de masse (sa tête et son pied). Avant :
			//   void DrawMass(Pinceau &p, const NkRect &z, NkPlanAppState &e) {
			void DrawMass(Pinceau &p, const NkRect &z, NkPlanAppState &e, const NkPlanAppTints &t) {
				const NkColor paper{246, 245, 241, 255}, ink{40, 40, 40, 255}, soft{110, 110, 110, 255}, dimension{60, 72, 92, 255};
				p.Rect(z, paper);
				const plan::NkPlanTerrain &tr = e.doc.terrain;
				const NkString side4 = tr.streetSide.Empty() ? NkString("sud") : tr.streetSide;
				const bool rueX = side4 == "sud" || side4 == "nord";
				const nk_int64 rDe = tr.hasStreetSegment ? tr.streetFrom : 0, rA = tr.hasStreetSegment ? tr.streetTo : (rueX ? tr.width : tr.depth);
				// l'étendue (demi-unités) : le terrain et sa rue
				const nk_int64 X0 = side4 == "ouest" ? -2 * tr.street : 0, X1 = side4 == "est" ? 2 * (tr.width + tr.street) : 2 * tr.width;
				const nk_int64 Y0 = side4 == "sud" ? -2 * tr.street : 0, Y1 = side4 == "nord" ? 2 * (tr.depth + tr.street) : 2 * tr.depth;
				// (25/12, dispositions) Avant : const float32 marge = 64.f, tete = 46.f, pied = 30.f;
				// Puis : tete = t.noHeader ? 0.f : 46.f, pied = t.noFooter ? 0.f : 30.f (sans les retraits des cartes) ;
				// lw = z.w - 2.f * marge et cx = z.x + z.w * 0.5f + e.panX (sans retrait à gauche)
				const float32 margin = 64.f, head = (t.noHeader ? 0.f : 46.f) + t.topIndent, foot = (t.noFooter ? 0.f : 30.f) + t.bottomIndent;
				const float32 lw = z.w - 2.f * margin - t.leftIndent, lh = z.h - 2.f * margin - head - foot;
				if (lw < 20.f || lh < 20.f || X1 <= X0 || Y1 <= Y0)
					return;
				const double sx = static_cast<double>(lw) / static_cast<double>(X1 - X0), sy = static_cast<double>(lh) / static_cast<double>(Y1 - Y0);
				// (25/12, dispositions) Avant : s = (sx < sy ? sx : sy) * e.zoom2D (l'ampleur vaut 1 par défaut)
				const double s = (sx < sy ? sx : sy) * static_cast<double>(e.zoom2D) * static_cast<double>(t.ampleur);
				const double cx = static_cast<double>(z.x + t.leftIndent + (z.w - t.leftIndent) * 0.5f + e.panX), cy = static_cast<double>(z.y + head + (z.h - head - foot) * 0.5f + e.panY);
				const double mx = static_cast<double>(X0 + X1) * 0.5, my = static_cast<double>(Y0 + Y1) * 0.5;
				auto P = [=](double xd, double yd) {
					return NkVec2{static_cast<float32>(cx + (xd - mx) * s), static_cast<float32>(cy - (yd - my) * s)};
				};
				auto R = [&](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
					const NkVec2 a = P(static_cast<double>(x0), static_cast<double>(y1)), b = P(static_cast<double>(x1), static_cast<double>(y0));
					return NkRect{a.x, a.y, b.x - a.x, b.y - a.y};
				};
				p.dl.PushClipRect(z);
				// la rue, puis le terrain et sa limite
				if (tr.street > 0) {
					const NkRect rr = side4 == "sud"	? R(2 * rDe, -2 * tr.street, 2 * rA, 0)
									  : side4 == "nord" ? R(2 * rDe, 2 * tr.depth, 2 * rA, 2 * (tr.depth + tr.street))
									  : side4 == "ouest" ? R(-2 * tr.street, 2 * rDe, 0, 2 * rA)
														 : R(2 * tr.width, 2 * rDe, 2 * (tr.width + tr.street), 2 * rA);
					p.Rect(rr, NkColor{214, 214, 210, 255});
					const NkString txt = NkString("Rue (") + NkPlanAppMeters(tr.street) + " m)";
					if (rueX)
						p.Text(rr.x + rr.w * 0.5f, rr.y + rr.h * 0.5f - p.Height() * 0.5f, txt, soft, 1);
					else
						p.VerticalText(rr.x + rr.w * 0.5f + p.Height() * 0.3f, rr.y + rr.h * 0.5f, txt, soft);
				}
				const NkRect terrain = R(0, 0, 2 * tr.width, 2 * tr.depth);
				p.Rect(terrain, NkColor{231, 239, 221, 255});
				const NkVec2 t4[4] = {{terrain.x, terrain.y}, {terrain.x + terrain.w, terrain.y}, {terrain.x + terrain.w, terrain.y + terrain.h}, {terrain.x, terrain.y + terrain.h}};
				p.Contour(t4, 4, NkColor{40, 40, 40, 255}, 1.5f);
				// chaque bâtiment : son contour au nu extérieur (sombre), ses pièces et salles à l'axe, son nom
				for (nk_size ie = 0; ie < e.emprises.Size(); ++ie) {
					const plan::NkPlanBuildingFootprint &eb = e.emprises[ie];
					NkVector<NkVec2> v;
					for (nk_size i = 0; i < eb.wallFace.Size(); ++i) {
						v.Clear();
						for (nk_size k = 0; k < eb.wallFace[i].Size(); ++k)
							v.PushBack(P(static_cast<double>(eb.wallFace[i][k].x), static_cast<double>(eb.wallFace[i][k].y)));
						p.Poly(v.Data(), static_cast<nk_int32>(v.Size()), NkColor{111, 120, 130, 255});
					}
					double best = -1.0;
					NkVec2 center{0.f, 0.f};
					for (nk_size i = 0; i < eb.axis.Size(); ++i) {
						v.Clear();
						for (nk_size k = 0; k < eb.axis[i].Size(); ++k)
							v.PushBack(P(static_cast<double>(eb.axis[i][k].x), static_cast<double>(eb.axis[i][k].y)));
						p.Poly(v.Data(), static_cast<nk_int32>(v.Size()), NkColor{163, 172, 182, 255});
						p.Contour(v.Data(), static_cast<nk_int32>(v.Size()), NkColor{74, 79, 85, 255}, 1.f);
						const double a = plan::NkPlanAreaHalfUnits(eb.axis[i]);
						if ((a < 0.0 ? -a : a) > best) {
							best = a < 0.0 ? -a : a;
							float32 gx = 0.f, gy = 0.f;
							for (nk_size k = 0; k < v.Size(); ++k)
								gx += v[k].x, gy += v[k].y;
							center = NkVec2{gx / static_cast<float32>(v.Size()), gy / static_cast<float32>(v.Size())};
						}
					}
					p.Text(center.x, center.y - p.Height() * 0.5f, e.doc.buildings[eb.building].name, ink, 1);
				}
				p.dl.PopClipRect();
				// les cotes du terrain
				NkVector<nk_int64> lx, ly;
				lx.PushBack(0);
				lx.PushBack(2 * tr.width);
				ly.PushBack(0);
				ly.PushBack(2 * tr.depth);
				const float32 bottom = P(0.0, static_cast<double>(Y0)).y, left = P(static_cast<double>(X0), 0.0).x;
				NkVector<NkRect> noLabel; // le plan de masse n'a pas d'étiquette au curseur
				Chain(p, lx, true, bottom + 26.f, P, dimension, noLabel);
				Chain(p, ly, false, left - 26.f, P, dimension, noLabel);
				const float32 lh2 = p.Height();
				// (25/12, dispositions) la tête et le pied se taisent quand la disposition les écrit ailleurs
				if (!t.noHeader) {
					p.Text(z.x + 14.f, z.y + 8.f, e.doc.title.Empty() ? NkString("Plan sans titre") : e.doc.title, ink);
					p.Text(z.x + 14.f, z.y + 8.f + lh2 + 2.f, NkString("Plan de masse · rue côté ") + side4, soft);
				}
				const nk_int64 aireTerrain = 4 * tr.width * tr.depth;
				if (!t.noFooter)
					p.Text(z.x + 14.f, z.y + z.h - lh2 - 8.f,
							NkString("Terrain : ") + NkPlanAppMeters(tr.width) + " × " + NkPlanAppMeters(tr.depth) + " m = " + plan::NkPlanQuartersFr(aireTerrain) +
								" m² · emprise au sol (nu extérieur) : " + plan::NkPlanQuartersFr(e.totalFootprint) + " m² · CES : " + NkPlanAppMeters(e.ces),
							ink);
			}

			// ── LE VOLUME : les facettes de la maquette, gardées tant que le document ne change pas ─────────────────
			struct Facette {
					nk_int32 start = 0, count = 0; ///< ses sommets dans Cache3D::xyz (trois réels chacun)
					float32 nx = 0.f, ny = 0.f, nz = 1.f;
					float32 cx = 0.f, cy = 0.f, cz = 0.f;
					NkColor tint{200, 200, 200, 255};
					bool glass = false;
			};
			struct Cache3D {
					nk_int32 revision = -1;
					NkVector<float32> xyz;
					NkVector<Facette> facettes;
					float32 bx0 = 0.f, by0 = 0.f, bz0 = 0.f, bx1 = 1.f, by1 = 1.f, bz1 = 1.f;
					bool empty = true;
			};
			Cache3D &LeCache() {
				static Cache3D c;
				return c;
			}

			void AddFacet(Cache3D &c, const float32 *pts, nk_int32 n, const NkColor &tint, bool glass) {
				Facette f;
				f.start = static_cast<nk_int32>(c.xyz.Size() / 3);
				f.count = n;
				float32 nx = 0.f, ny = 0.f, nz = 0.f, sx = 0.f, sy = 0.f, sz = 0.f;
				for (nk_int32 i = 0; i < n; ++i) { // la normale de Newell, robuste sur un polygone plan
					const float32 *a = pts + 3 * i, *b = pts + 3 * ((i + 1) % n);
					nx += (a[1] - b[1]) * (a[2] + b[2]);
					ny += (a[2] - b[2]) * (a[0] + b[0]);
					nz += (a[0] - b[0]) * (a[1] + b[1]);
					sx += a[0];
					sy += a[1];
					sz += a[2];
					c.xyz.PushBack(a[0]);
					c.xyz.PushBack(a[1]);
					c.xyz.PushBack(a[2]);
					if (c.empty) {
						c.bx0 = c.bx1 = a[0];
						c.by0 = c.by1 = a[1];
						c.bz0 = c.bz1 = a[2];
						c.empty = false;
					}
					c.bx0 = a[0] < c.bx0 ? a[0] : c.bx0;
					c.bx1 = a[0] > c.bx1 ? a[0] : c.bx1;
					c.by0 = a[1] < c.by0 ? a[1] : c.by0;
					c.by1 = a[1] > c.by1 ? a[1] : c.by1;
					c.bz0 = a[2] < c.bz0 ? a[2] : c.bz0;
					c.bz1 = a[2] > c.bz1 ? a[2] : c.bz1;
				}
				const float32 l = math::NkSqrt(nx * nx + ny * ny + nz * nz);
				if (l < 1e-9f) {
					c.xyz.Resize(static_cast<nk_size>(f.start) * 3); // dégénérée : retirée
					return;
				}
				f.nx = nx / l;
				f.ny = ny / l;
				f.nz = nz / l;
				f.cx = sx / static_cast<float32>(n);
				f.cy = sy / static_cast<float32>(n);
				f.cz = sz / static_cast<float32>(n);
				f.tint = tint;
				f.glass = glass;
				c.facettes.PushBack(f);
			}

			void Reconstruire3D(Cache3D &c, const plan::NkPlanModel &m) {
				c.xyz.Clear();
				c.facettes.Clear();
				c.empty = true;
				const float32 k = 1.f / 20000.f; // demi-unités -> mètres
				for (nk_size i = 0; i < m.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = m.boxes[i];
					if (b.x1 <= b.x0 || b.y1 <= b.y0 || b.z1 <= b.z0)
						continue;
					const float32 x0 = static_cast<float32>(b.x0) * k, y0 = static_cast<float32>(b.y0) * k, z0 = static_cast<float32>(b.z0) * k;
					const float32 x1 = static_cast<float32>(b.x1) * k, y1 = static_cast<float32>(b.y1) * k, z1 = static_cast<float32>(b.z1) * k;
					const NkColor tg = KindTint(b.kind);
					const bool glass = b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing;
					// six faces, chacune dans le sens trigonométrique vue du dehors
					const float32 f[6][12] = {
						{x0, y0, z0, x0, y1, z0, x1, y1, z0, x1, y0, z0}, // dessous
						{x0, y0, z1, x1, y0, z1, x1, y1, z1, x0, y1, z1}, // dessus
						{x0, y0, z0, x1, y0, z0, x1, y0, z1, x0, y0, z1}, // sud
						{x1, y1, z0, x0, y1, z0, x0, y1, z1, x1, y1, z1}, // nord
						{x0, y1, z0, x0, y0, z0, x0, y0, z1, x0, y1, z1}, // ouest
						{x1, y0, z0, x1, y1, z0, x1, y1, z1, x1, y0, z1}, // est
					};
					for (int q = 0; q < 6; ++q)
						AddFacet(c, f[q], 4, tg, glass);
				}
				NkVector<float32> pts;
				for (nk_size i = 0; i < m.solids.Size(); ++i) {
					const plan::NkPlanSolid &s = m.solids[i];
					const NkColor tg = KindTint(s.kind);
					const bool glass = s.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing;
					for (nk_size j = 0; j < s.faces.Size();) {
						const nk_int32 n = s.faces[j];
						pts.Clear();
						for (nk_int32 q = 0; q < n; ++q) {
							const plan::NkPlanVertex3 &v = s.vertices[static_cast<nk_size>(s.faces[j + 1 + static_cast<nk_size>(q)])];
							pts.PushBack(static_cast<float32>(v.x) * k);
							pts.PushBack(static_cast<float32>(v.y) * k);
							pts.PushBack(static_cast<float32>(v.z) * k);
						}
						if (n >= 3)
							AddFacet(c, pts.Data(), n, tg, glass);
						j += 1 + static_cast<nk_size>(n);
					}
				}
			}

			/// Trie « ordre » par clé croissante (tas : des milliers de facettes à chaque image).
			void SortByKey(NkVector<nk_int32> &order, const NkVector<float32> &key) {
				const nk_size n = order.Size();
				auto descendre = [&](nk_size i, nk_size end) {
					for (;;) {
						nk_size g = 2 * i + 1;
						if (g >= end)
							return;
						if (g + 1 < end && key[static_cast<nk_size>(order[g + 1])] > key[static_cast<nk_size>(order[g])])
							++g;
						if (!(key[static_cast<nk_size>(order[g])] > key[static_cast<nk_size>(order[i])]))
							return;
						const nk_int32 t = order[i];
						order[i] = order[g];
						order[g] = t;
						i = g;
					}
				};
				for (nk_size i = n / 2; i-- > 0;)
					descendre(i, n);
				for (nk_size end = n; end > 1; --end) {
					const nk_int32 t = order[0];
					order[0] = order[end - 1];
					order[end - 1] = t;
					descendre(0, end - 1);
				}
			}

			/// (24/12, lot 2) LE PAS DE LA SOURIS SUIT LE ZOOM : le plus petit des pas usuels (5 cm, 10 cm, 25 cm,
			/// 50 cm, 1 m), au moins « minimum », qui mesure 2 px à l'écran. Au pas fixe de 5 cm, un pixel valait plus d'un pas
			/// dès 20 px par mètre (la vue d'un niveau étalé) : la valeur arrondie sautait d'un pas selon le demi-pixel, la
			/// souris ne pouvait pas viser 0,50 m. À 2 px le pas, l'erreur d'un demi-pixel reste sous le demi-pas.
			nk_int64 MouseStep(const NkPlanAppCadrage &c, nk_int64 minimum) {
				static const nk_int64 kStep[] = {500, 1000, 2500, 5000, 10000};
				for (nk_size k = 0; k < sizeof(kStep) / sizeof(kStep[0]); ++k)
					if (kStep[k] >= minimum && static_cast<double>(kStep[k]) * 2.0 * c.s >= 2.0)
						return kStep[k];
				return 10000;
			}
			/// Des pixels de l'écran en unités du plan, arrondies au pas (le cadrage : s pixels par demi-unité).
			nk_int64 PixelsInUnits(double px, const NkPlanAppCadrage &c, nk_int64 step) {
				const double units = px / c.s * 0.5;
				return plan::NkPlanRound(units / static_cast<double>(step)) * step;
			}
			/// (25/12, lot 3) Le centre visé le long d'un mur (unités, au pas des ouvertures) : y pour un mur vertical, x
			/// sinon. Le clic et le fantôme le lisent ici tous les deux.
			nk_int64 AimedCenter(const NkPlanAppCadrage &c, const NkPlanAppWall &m, float32 sx, float32 sy) {
				const double le = m.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? c.my - (static_cast<double>(sy) - c.cy) / c.s : c.mx + (static_cast<double>(sx) - c.cx) / c.s;
				const nk_int64 step = MouseStep(c, NK_PLAN_APP_OPENING_STEP);
				return plan::NkPlanRound(le * 0.5 / static_cast<double>(step)) * step;
			}
			/// (25/12, lot 3) Un point de l'écran en unités du plan, chaque coordonnée arrondie au pas.
			void PointInUnits(float32 x, float32 y, const NkPlanAppCadrage &c, nk_int64 step, nk_int64 &ux, nk_int64 &uy) {
				const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
				ux = plan::NkPlanRound(xd * 0.5 / static_cast<double>(step)) * step;
				uy = plan::NkPlanRound(yd * 0.5 / static_cast<double>(step)) * step;
			}
			/// (26/12, lot 2) L'ACCROCHAGE MAGNÉTIQUE d'un coin du tracé (outil Pièce), en unités. Dans cet ordre : à moins de
			/// 10 px, une EXTRÉMITÉ de mur (un coin de pièce du niveau montré), sinon le MILIEU d'un mur (d'un bord de pièce) ;
			/// le second coin, à 45° du premier (un carré) ; la GRILLE de 0,50 m. La diagonale et la grille n'attirent qu'à
			/// min(10 px, 0,10 m) : de loin, la grille couvrirait tout le plan et le pas de 5 cm deviendrait inatteignable.
			/// Sinon, le pas de la souris. Contre-épreuve « accrochage_debranche ».
			NkPlanAppSnap Snap(NkPlanAppState &e, float32 sx, float32 sy, bool second, nk_int64 &ux, nk_int64 &uy) {
				const NkPlanAppCadrage &c = e.cadrage;
				e.guideX = e.guideY = false; // (lot 3) les lignes de guidage de ce point, posées plus bas
				PointInUnits(sx, sy, c, MouseStep(c, NK_PLAN_APP_WALL_STEP), ux, uy);
				const plan::NkPlanLevel *n = NkPlanAppLevel(e);
				if (NkPlanAppSnappingUnplugged() || !n || !c.valid || c.s <= 0.0)
					return NkPlanAppSnap::NK_PlanAppSnap_None;
				// la souris en unités, sans arrondi ; un écart en unités vaut 2 × s pixels
				const double rx = (c.mx + (static_cast<double>(sx) - c.cx) / c.s) * 0.5, ry = (c.my - (static_cast<double>(sy) - c.cy) / c.s) * 0.5;
				const double pxPerUnit = 2.0 * c.s, radius = 10.0;
				const double endRadius = radius < 1000.0 * pxPerUnit ? radius : 1000.0 * pxPerUnit;
				for (nk_int32 pass = 0; pass < 2; ++pass) { // 0 : les extrémités ; 1 : les milieux
					double best = radius * radius;
					bool found = false;
					nk_int64 bx = 0, by = 0;
					for (nk_size i = 0; i < n->rooms.Size(); ++i)
						for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &r = n->rooms[i].rects[k];
							const nk_int64 mxr = (r.x0 + r.x1) / 2, myr = (r.y0 + r.y1) / 2;
							const nk_int64 cx4[4] = {pass == 0 ? r.x0 : mxr, pass == 0 ? r.x1 : r.x1, pass == 0 ? r.x1 : mxr, pass == 0 ? r.x0 : r.x0};
							const nk_int64 cy4[4] = {pass == 0 ? r.y0 : r.y0, pass == 0 ? r.y0 : myr, pass == 0 ? r.y1 : r.y1, pass == 0 ? r.y1 : myr};
							for (nk_int32 q = 0; q < 4; ++q) {
								const double dx = (static_cast<double>(cx4[q]) - rx) * pxPerUnit, dy = (static_cast<double>(cy4[q]) - ry) * pxPerUnit;
								if (dx * dx + dy * dy < best) {
									best = dx * dx + dy * dy;
									bx = cx4[q];
									by = cy4[q];
									found = true;
								}
							}
						}
					if (found) {
						ux = bx;
						uy = by;
						return pass == 0 ? NkPlanAppSnap::NK_PlanAppSnap_Endpoint : NkPlanAppSnap::NK_PlanAppSnap_Middle;
					}
				}
				// (26/12, lot 3) LES LIGNES DE GUIDAGE : à moins de 10 px du prolongement d'un bord de pièce (x d'un bord
				// vertical, y d'un bord horizontal) ou de la perpendiculaire par le milieu d'un bord, la coordonnée s'y cale ; un x
				// et un y venus de deux murs se combinent (l'intersection des deux guides). Le pointillé part du point du mur le
				// plus proche. Après les extrémités, les milieux et le carré à 45° (l'intention du carré est explicite ; au banc,
				// une ligne de guidage à 0,33 m volait le carré du lot 2), avant la grille. Contre-épreuve « guides_debranches ».
				bool square = false;
				if (second) {
					const double dx = rx - static_cast<double>(e.traceX0), dy = ry - static_cast<double>(e.traceY0);
					const double adx = dx < 0.0 ? -dx : dx, ady = dy < 0.0 ? -dy : dy;
					square = (adx > ady ? adx - ady : ady - adx) * pxPerUnit < endRadius && adx + ady > 2.0 * static_cast<double>(NK_PLAN_APP_WALL_STEP);
				}
				if (!NkPlanAppGuidesUnplugged() && !square) {
					double bdx = radius, bdy = radius;
					for (nk_size i = 0; i < n->rooms.Size(); ++i)
						for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &r = n->rooms[i].rects[k];
							const nk_int64 xs[3] = {r.x0, r.x1, (r.x0 + r.x1) / 2}, ys[3] = {r.y0, r.y1, (r.y0 + r.y1) / 2};
							for (nk_int32 q = 0; q < 3; ++q) {
								const double dx = (static_cast<double>(xs[q]) - rx) * pxPerUnit, dy = (static_cast<double>(ys[q]) - ry) * pxPerUnit;
								if ((dx < 0.0 ? -dx : dx) < bdx) {
									bdx = dx < 0.0 ? -dx : dx;
									e.guideX = true;
									e.guideXPos = xs[q];
									e.guideXDe = ry < static_cast<double>(r.y0) ? r.y0 : (ry > static_cast<double>(r.y1) ? r.y1 : plan::NkPlanRound(ry));
								}
								if ((dy < 0.0 ? -dy : dy) < bdy) {
									bdy = dy < 0.0 ? -dy : dy;
									e.guideY = true;
									e.guideYPos = ys[q];
									e.guideYDe = rx < static_cast<double>(r.x0) ? r.x0 : (rx > static_cast<double>(r.x1) ? r.x1 : plan::NkPlanRound(rx));
								}
							}
						}
					if (e.guideX || e.guideY) {
						if (e.guideX)
							ux = e.guideXPos;
						if (e.guideY)
							uy = e.guideYPos;
						return NkPlanAppSnap::NK_PlanAppSnap_Guide;
					}
				}
				if (second) { // à 45° du premier coin : |dx| = |dy|, au pas de 5 cm
					const double dx = rx - static_cast<double>(e.traceX0), dy = ry - static_cast<double>(e.traceY0);
					const double adx = dx < 0.0 ? -dx : dx, ady = dy < 0.0 ? -dy : dy;
					const double gap = (adx > ady ? adx - ady : ady - adx) * pxPerUnit;
					if (gap < endRadius && adx + ady > 2.0 * static_cast<double>(NK_PLAN_APP_WALL_STEP)) {
						const nk_int64 d = plan::NkPlanRound((adx + ady) * 0.5 / static_cast<double>(NK_PLAN_APP_WALL_STEP)) * NK_PLAN_APP_WALL_STEP;
						ux = e.traceX0 + (dx < 0.0 ? -d : d);
						uy = e.traceY0 + (dy < 0.0 ? -d : d);
						return NkPlanAppSnap::NK_PlanAppSnap_Diagonal;
					}
				}
				const nk_int64 mesh = 5000; // la grille de 0,50 m
				const nk_int64 gx = plan::NkPlanRound(rx / static_cast<double>(mesh)) * mesh, gy = plan::NkPlanRound(ry / static_cast<double>(mesh)) * mesh;
				const double ex = (static_cast<double>(gx) - rx) * pxPerUnit, ey = (static_cast<double>(gy) - ry) * pxPerUnit;
				if ((ex < 0.0 ? -ex : ex) < endRadius && (ey < 0.0 ? -ey : ey) < endRadius) {
					ux = gx;
					uy = gy;
					return NkPlanAppSnap::NK_PlanAppSnap_Grid;
				}
				return NkPlanAppSnap::NK_PlanAppSnap_None;
			}
			/// « -0.5 », « +1 », « 2,25 » : des mètres signés ; faux si le texte n'est pas un nombre.
			bool LireMetres(const NkString &s, double &v) {
				v = 0.0;
				nk_size i = 0;
				bool minus = false;
				if (i < s.Length() && (s[i] == '+' || s[i] == '-')) {
					minus = s[i] == '-';
					++i;
				}
				if (i >= s.Length())
					return false;
				double f = 0.0;
				bool after = false;
				for (; i < s.Length(); ++i) {
					const char ch = s[i];
					if (ch >= '0' && ch <= '9') {
						if (after) {
							f *= 0.1;
							v += static_cast<double>(ch - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(ch - '0');
						}
					} else if ((ch == '.' || ch == ',') && !after) {
						after = true;
						f = 1.0;
					} else {
						return false;
					}
				}
				if (minus)
					v = -v;
				return true;
			}
			/// (26/12, lot 4) Les touches de l'image ajoutées à la longueur tapée : chiffres, virgule (ou point), un moins en
			/// tête si « signe » ; Retour arrière efface.
			void InputMeters(const nkgui::NkGuiContext &ui, NkString &s, bool signe) {
				for (nk_int32 q = 0; q < ui.input.charCount; ++q) {
					const nk_uint32 cp = ui.input.chars[q];
					if ((cp >= '0' && cp <= '9') || cp == ',' || cp == '.' || (signe && cp == '-' && s.Empty()))
						s += static_cast<char>(cp == '.' ? ',' : cp);
				}
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Backspace) && !s.Empty())
					s = s.SubStr(0, s.Length() - 1);
			}
			/// (26/12, lot 4) La longueur tapée en unités ; faux si elle est vide ou n'est pas un nombre.
			bool InputInUnits(const NkString &s, nk_int64 &u) {
				double m = 0.0;
				if (!LireMetres(s, m))
					return false;
				u = plan::NkPlanRound(m * 10000.0);
				return true;
			}
			/// (26/12, lot 4) LE TRACÉ PAR LA LONGUEUR, après l'accrochage du second coin : Maj fige la première dimension
			/// bougée, puis la largeur et la profondeur tapées remplacent celles de la souris, dans le sens du geste (exactes).
			void FitTrace(const nkgui::NkGuiContext &ui, NkPlanAppState &e) {
				const nk_int64 sx1 = e.traceX1, sy1 = e.traceY1; // le coin sous la souris (accroché)
				const float32 dx = ui.input.mousePos.x - e.tracePressX, dy = ui.input.mousePos.y - e.tracePressY;
				const float32 adx = dx < 0.f ? -dx : dx, ady = dy < 0.f ? -dy : dy;
				if (e.movedAxis < 0 && (adx > 3.f || ady > 3.f))
					e.movedAxis = adx >= ady ? 0 : 1;
				if (ui.input.shiftDown && e.movedAxis >= 0 && !NkPlanAppUpdateIgnored()) {
					if (!e.axisLocked) { // à l'appui de Maj : la valeur qu'on voyait à l'image d'avant
						e.axisLocked = true;
						e.axisValue = e.movedAxis == 0 ? e.snapX : e.snapY;
					}
					(e.movedAxis == 0 ? e.traceX1 : e.traceY1) = e.axisValue;
				} else {
					e.axisLocked = false;
				}
				nk_int64 u = 0;
				if (!NkPlanAppTraceInputIgnored()) {
					if (InputInUnits(e.traceInput[0], u))
						e.traceX1 = e.traceX0 + (ui.input.mousePos.x < e.tracePressX ? -u : u);
					if (InputInUnits(e.traceInput[1], u))
						e.traceY1 = e.traceY0 + (ui.input.mousePos.y > e.tracePressY ? -u : u);
				}
				// le repère et les guides ne montrent pas un calage que le coin ne suit plus
				if (e.traceX1 != sx1)
					e.guideX = false;
				if (e.traceY1 != sy1)
					e.guideY = false;
				if ((e.traceX1 != sx1 || e.traceY1 != sy1) && !e.guideX && !e.guideY)
					e.snap = NkPlanAppSnap::NK_PlanAppSnap_None;
			}

		} // namespace

		void NkPlanAppDrawPlan(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppState &e, const NkPlanAppTints &t, NkPlanAppFingerprint &fingerprint) {
			fingerprint.Remettre();
			Pinceau p{ui.DL(), fingerprint, ui.font};
			// la souris : molette = zoom autour du centre, glisser = déplacer (seulement si le geste commence dans la vue)
			// (24/12) SAUF SUR UN MUR : l'appui à 6 px d'un bord de pièce saisit ce mur ; le glisser le promène au
			// pas de 5 cm (surligné, le déplacement écrit) ; le relâchement l'applique par la porte NkPlanAppMoveWall
			// (pièces voisines, portes, fenêtres et cotes suivent ; la maquette 3D est refaite). Le cadrage lu ici est celui
			// de l'image précédente, posé par le dessin du niveau.
			// (24/12, lot 2) L'OUTIL CHOISI au panneau : Sélection (un mur glissé comme avant ; l'appui DANS une
			// pièce, loin de ses murs, la saisit tout entière : elle se promène au pas de la souris, et le relâchement
			// l'applique par NkPlanAppMoveRoom) ; Porte et Fenêtre (le clic sur un mur y pose une porte de 0,90 m ou
			// une fenêtre de 1,20 m, centrée au pas de 10 cm au moins) ; Gomme (le clic sur une porte ou une fenêtre la
			// retire). Ailleurs, l'appui déplace la vue, quel que soit l'outil.
			const bool inside = ui.InputHits(zone);
			const bool levelShown = !(e.mass && e.doc.hasTerrain);
			const float32 sx = ui.input.mousePos.x, sy = ui.input.mousePos.y;
			const NkPlanAppTool tool = e.tool;
			// (26/12) l'outil Pousser-tirer agit sur le volume ; sur le plan, il fait comme Sélection
			const bool selection = tool == NkPlanAppTool::NK_PlanAppTool_Selection || tool == NkPlanAppTool::NK_PlanAppTool_Push,
					   eraser = tool == NkPlanAppTool::NK_PlanAppTool_Eraser;
			// (25/12, lot 3) l'outil Pièce : l'appui hors des pièces commence un rectangle, le relâchement l'ajoute
			const bool roomTool = tool == NkPlanAppTool::NK_PlanAppTool_Room;
			const bool opening = tool == NkPlanAppTool::NK_PlanAppTool_Door || tool == NkPlanAppTool::NK_PlanAppTool_Window;
			e.hover = NkPlanAppWall();
			e.hoveredOpening = NkPlanAppOpening();
			// (26/12, lot 5) LE MUR CHOISI : la distance se tape tant que la souris est sur le plan (un champ du panneau
			// garde ses chiffres), Entrée le double, Échap le lâche
			if (e.chosenWall && (tool != NkPlanAppTool::NK_PlanAppTool_Selection || !levelShown || e.chosenRevision != e.revision ||
								e.chosenBuilding != e.building || e.chosenLevel != e.level))
				e.chosenWall = false;
			if (e.chosenWall && inside && !e.wallDrag) {
				InputMeters(ui, e.doubleInput, false);
				nk_int64 u = 0;
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					e.chosenWall = false;
				} else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter) && !NkPlanAppTraceInputIgnored() && InputInUnits(e.doubleInput, u)) {
					const NkPlanAppWall m = e.chosen;
					e.chosenWall = !NkPlanAppDoubleWall(e, m, u); // refusé : le mur reste choisi, la distance est à retaper
					e.doubleInput = NkString();
				}
			}
			e.hoveredRoom = -1;
			if (levelShown && inside && !e.wallDrag && !e.roomDrag && !e.drag2D && !e.traceRoom) {
				// (25/12, lot 3) la gomme vise une ouverture, sinon la pièce sous la souris ; l'outil Pièce ne vise rien.
				// Avant : if (gomme) ouverture ; else mur (l'outil Pièce aurait surligné les murs).
				if (eraser) {
					// une pièce n'est visée que loin de ses murs : un clic de gomme sur un mur sans ouverture ne retire
					// rien (le banc « outil_debranche » a vu l'escalier retiré par un clic sur son mur est)
					NkPlanAppWall wall;
					if (!NkPlanAppOpeningUnderPoint(e, sx, sy, e.hoveredOpening) && !NkPlanAppWallUnderPoint(e, sx, sy, wall))
						e.hoveredRoom = NkPlanAppRoomUnderPoint(e, sx, sy);
				} else if (!roomTool) {
					(void)NkPlanAppWallUnderPoint(e, sx, sy, e.hover);
				}
			}
			// (25/12, lot 3) le FANTÔME : avec Porte ou Fenêtre, le mur visé montre l'ouverture que le clic poserait, à sa
			// place exacte, et dit si elle serait acceptée (les mêmes règles que la pose, NkPlanAppOpeningAllowed)
			e.ghost = false;
			e.allowedGhost = false;
			e.ghostReason = NkString();
			e.columnPlan = NkPlanAppColumn(); // (27/12, lot 9) la fenêtre en colonne du fantôme, recalculée ci-dessous
			// après une pose, la pause dure tant que la souris reste à 3 px du clic (défaut vu dans le banc 12 : la porte
			// à peine posée était jugée par le fantôme, « Refusé » rouge écrit dessus)
			if (e.ghostInPause) {
				const float32 ddx = sx - e.pauseX, ddy = sy - e.pauseY;
				if (ddx * ddx + ddy * ddy > 9.f || !opening)
					e.ghostInPause = false;
			}
			if (opening && e.hover.found && e.cadrage.valid && e.cadrage.s > 0.0 && !NkPlanAppGhostUnplugged() && !e.ghostInPause) {
				e.ghost = true;
				e.wallGhost = e.hover;
				e.ghostAlong = AimedCenter(e.cadrage, e.hover, sx, sy);
				// (27/12, lot 9) une fenêtre se cale sur l'axe d'une fenêtre de l'étage voisin, avant d'être jugée
				if (tool == NkPlanAppTool::NK_PlanAppTool_Window)
					(void)NkPlanAppSnapToColumn(e, e.hover.orientation, e.hover.pos, e.ghostAlong, &e.columnPlan);
				e.allowedGhost = NkPlanAppOpeningAllowed(e, tool == NkPlanAppTool::NK_PlanAppTool_Door, e.hover.orientation, e.hover.pos, e.ghostAlong, &e.ghostReason);
			}
			if (ui.input.mouseClicked[0] && inside) {
				e.chosenWall = false; // (26/12, lot 5) un appui sur le plan lâche le mur choisi (le relâchement peut le reprendre)
				const nk_int32 room = (levelShown && selection && !e.hover.found) ? NkPlanAppRoomUnderPoint(e, sx, sy) : -1;
				if (selection && e.hover.found) {
					e.wallDrag = true;
					e.wallInput = NkString();
					e.saisi = e.hover;
					e.startX = sx;
					e.startY = sy;
					e.wallDelta = 0;
				} else if (room >= 0) {
					e.roomDrag = true;
					e.roomInput = static_cast<nk_size>(room);
					e.startX = sx;
					e.startY = sy;
					e.deltaPX = e.deltaPY = 0;
				// (25/12, lot 3) seuls Porte et Fenêtre posent une ouverture ; avant : « !selection && !gomme »
				// } else if (!selection && !gomme && e.survol.trouve && e.cadrage.valide && e.cadrage.s > 0.0) {
				} else if (opening && e.hover.found && e.cadrage.valid && e.cadrage.s > 0.0) {
					// le long du mur, la coordonnée visée (unités), arrondie au pas : y pour un mur vertical, x sinon
					// (25/12, lot 3) par AimedCenter, que le fantôme lit aussi ; avant, le calcul était écrit ici :
					//   const double le = sens V ? c.my - (sy - c.cy) / c.s : c.mx + (sx - c.cx) / c.s;
					//   const nk_int64 pas = MouseStep(c, NK_PLAN_APP_OPENING_STEP);
					//   const nk_int64 l = plan::NkPlanRound(le * 0.5 / pas) * pas;
					// (27/12, lot 9) l n'est plus const : une fenêtre se cale comme son fantôme. Avant :
					//   const nk_int64 l = AimedCenter(e.cadrage, e.survol, sx, sy);
					nk_int64 l = AimedCenter(e.cadrage, e.hover, sx, sy);
					if (tool == NkPlanAppTool::NK_PlanAppTool_Window)
						(void)NkPlanAppSnapToColumn(e, e.hover.orientation, e.hover.pos, l, nullptr);
					const NkPlanAppWall m = e.hover;
					if (!NkPlanAppGhostWithoutPause()) {
						e.ghostInPause = true; // le fantôme se tait jusqu'au prochain mouvement de la souris
						e.pauseX = sx;
						e.pauseY = sy;
					}
					if (tool == NkPlanAppTool::NK_PlanAppTool_Door)
						(void)NkPlanAppAddDoor(e, m.orientation, m.pos, l);
					else
						(void)NkPlanAppAddWindow(e, m.orientation, m.pos, l);
				} else if (eraser && e.hoveredOpening.found) {
					const NkPlanAppOpening o = e.hoveredOpening;
					e.hoveredOpening = NkPlanAppOpening(); // l'indice ne vaut plus rien après le retrait
					(void)NkPlanAppRemoveOpening(e, o);
				} else if (eraser && e.hoveredRoom >= 0) {
					// (25/12, lot 3) la gomme dans une pièce, loin de ses ouvertures : la pièce est retirée
					const nk_size q = static_cast<nk_size>(e.hoveredRoom);
					e.hoveredRoom = -1; // le rang ne vaut plus rien après le retrait
					(void)NkPlanAppRemoveRoom(e, q);
				} else if (roomTool && levelShown && e.cadrage.valid && e.cadrage.s > 0.0 && NkPlanAppRoomUnderPoint(e, sx, sy) < 0) {
					// (25/12, lot 3) l'outil Pièce hors des pièces : un rectangle commence, au pas de la souris
					e.traceRoom = true;
					// (26/12, lot 2) le premier coin accroche (extrémité, milieu, grille) ; avant :
					//   PointInUnits(sx, sy, e.cadrage, MouseStep(e.cadrage, NK_PLAN_APP_WALL_STEP), e.traceX0, e.traceY0);
					e.snap = Snap(e, sx, sy, false, e.traceX0, e.traceY0);
					e.snapX = e.traceX0;
					e.snapY = e.traceY0;
					// (26/12, lot 4) un tracé neuf : rien de tapé, rien de figé
					e.traceInput[0] = e.traceInput[1] = NkString();
					e.traceField = 0;
					e.movedAxis = -1;
					e.axisLocked = false;
					e.tracePressX = sx;
					e.tracePressY = sy;
					e.traceX1 = e.traceX0;
					e.traceY1 = e.traceY0;
				} else {
					e.drag2D = true;
				}
			}
			// (26/12, lot 5) LE DOUBLE-CLIC de l'outil Pièce dans une zone vide fermée par des murs : une pièce la remplit
			if (roomTool && inside && levelShown && ui.input.mouseDoubleClicked[0] && e.cadrage.valid && e.cadrage.s > 0.0 &&
				NkPlanAppRoomUnderPoint(e, sx, sy) < 0) {
				nk_int64 ux = 0, uy = 0;
				PointInUnits(sx, sy, e.cadrage, 1, ux, uy);
				e.traceRoom = false; // l'appui du double-clic avait commencé un rectangle vide
				(void)NkPlanAppFillEmpty(e, ux, uy);
			}
			// (27/12, lot 10) LE DOUBLE-CLIC SUR UN MUR (outil Sélection) ouvre sa VUE DE FACE : un mur extérieur se regarde du
			// dehors, un mur intérieur du côté où l'on a cliqué. L'appui du double-clic avait saisi le mur : il est lâché.
			if (tool == NkPlanAppTool::NK_PlanAppTool_Selection && inside && levelShown && ui.input.mouseDoubleClicked[0] && e.hover.found &&
				e.cadrage.valid && e.cadrage.s > 0.0) {
				nk_int64 ux = 0, uy = 0;
				PointInUnits(sx, sy, e.cadrage, 1, ux, uy);
				const nk_int64 dimension = e.hover.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? ux - e.hover.pos : uy - e.hover.pos;
				if (NkPlanAppOpenElevation(e, e.hover, dimension < 0 ? -1 : 1, "plan")) {
					e.wallDrag = false;
					e.wallDelta = 0;
				}
			}
			// (26/12, lot 2) le second coin accroche aussi (et à 45° du premier) ; sans tracé, l'outil Pièce montre déjà ce
			// qu'accrocherait un appui. Avant :
			//   if (e.traceRoom && e.cadrage.valide && e.cadrage.s > 0.0)
			//       PointInUnits(sx, sy, e.cadrage, MouseStep(e.cadrage, NK_PLAN_APP_WALL_STEP), e.traceX1, e.traceY1);
			if (e.traceRoom && e.cadrage.valid && e.cadrage.s > 0.0) {
				// (26/12, lot 4) la longueur tapée : « ; », Tab ou Entrée passent de la largeur à la profondeur ; Entrée sur la
				// profondeur ajoute la pièce ; Échap abandonne
				bool next = false;
				for (nk_int32 q = 0; q < ui.input.charCount; ++q)
					next = next || ui.input.chars[q] == ';';
				InputMeters(ui, e.traceInput[e.traceField], false);
				const bool input = ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter);
				bool validate = false;
				if (next)
					e.traceField = 1;
				else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Tab))
					e.traceField = 1 - e.traceField;
				else if (input && e.traceField == 1)
					validate = true;
				else if (input && !e.traceInput[0].Empty())
					e.traceField = 1;
				e.snap = Snap(e, sx, sy, true, e.traceX1, e.traceY1);
				FitTrace(ui, e);
				e.snapX = e.traceX1;
				e.snapY = e.traceY1;
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					e.traceRoom = false;
					e.message = "Tracé abandonné.";
				} else if (validate) {
					const nk_int64 x0 = e.traceX0, y0 = e.traceY0, x1 = e.traceX1, y1 = e.traceY1;
					e.traceRoom = false;
					if (x0 != x1 && y0 != y1)
						(void)NkPlanAppAddRoom(e, x0, y0, x1, y1);
				}
			} else if (roomTool && inside && levelShown && e.cadrage.valid && e.cadrage.s > 0.0) {
				e.snap = Snap(e, sx, sy, false, e.snapX, e.snapY);
			} else {
				e.snap = NkPlanAppSnap::NK_PlanAppSnap_None;
			}
			if (e.wallDrag && e.cadrage.valid && e.cadrage.s > 0.0) {
				// l'écran en unités : un pixel vaut 1 / s demi-unités ; l'axe y de l'écran descend, celui du plan monte
				// (24/12, lot 2) au pas de la souris (5 cm, plus gros si le zoom le demande), plus au pas fixe :
				//   const double pas = static_cast<double>(NK_PLAN_APP_WALL_STEP);
				//   e.wallDelta = plan::NkPlanRound(unites / pas) * NK_PLAN_APP_WALL_STEP;
				const double px = e.saisi.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? static_cast<double>(sx - e.startX) : -static_cast<double>(sy - e.startY);
				e.wallDelta = PixelsInUnits(px, e.cadrage, MouseStep(e.cadrage, NK_PLAN_APP_WALL_STEP));
				// (26/12, lot 3) PARALLÈLE : le mur glissé se cale à moins de 10 px sur la ligne d'un autre mur de même orientation
				// (un bord de pièce), et la ligne en pointillé le montre ; le déplacement appliqué est alors exact.
				// Contre-épreuve « guides_debranches ».
				e.guideWall = false;
				const plan::NkPlanLevel *nv = NkPlanAppLevel(e);
				// (26/12, lot 6) seulement une fois le mur glissé (3 px) : un clic sur un mur à moins de 10 px d'un parallèle le
				// déplaçait au lieu de le choisir
				const float32 gx = sx - e.startX, gy = sy - e.startY;
				if (!NkPlanAppGuidesUnplugged() && nv && gx * gx + gy * gy >= 9.f) {
					const bool vm = e.saisi.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double raw = static_cast<double>(e.saisi.pos) + px / (2.0 * e.cadrage.s); // la position visée, en unités
					double best = 10.0;
					for (nk_size i = 0; i < nv->rooms.Size(); ++i)
						for (nk_size k = 0; k < nv->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &r = nv->rooms[i].rects[k];
							const nk_int64 lines[2] = {vm ? r.x0 : r.y0, vm ? r.x1 : r.y1};
							for (nk_int32 q = 0; q < 2; ++q) {
								if (lines[q] == e.saisi.pos)
									continue;
								const double d = (static_cast<double>(lines[q]) - raw) * 2.0 * e.cadrage.s;
								if ((d < 0.0 ? -d : d) < best) {
									best = d < 0.0 ? -d : d;
									e.guideWall = true;
									e.guideWallPos = lines[q];
									const nk_int64 r0 = vm ? r.y0 : r.x0, r1 = vm ? r.y1 : r.x1;
									e.guideWallFrom = r0 < e.saisi.de ? r0 : e.saisi.de;
									e.guideWallTo = r1 > e.saisi.a ? r1 : e.saisi.a;
								}
							}
						}
					if (e.guideWall)
						e.wallDelta = e.guideWallPos - e.saisi.pos;
				}
				// (26/12, lot 4) la longueur tapée pendant le glisser : exacte, dans le sens du geste ou signée ; Entrée
				// l'applique, Échap abandonne
				InputMeters(ui, e.wallInput, true);
				nk_int64 u = 0;
				if (!NkPlanAppTraceInputIgnored() && InputInUnits(e.wallInput, u)) {
					e.wallDelta = e.wallInput.CStr()[0] == '-' ? u : (px < 0.0 ? -u : u);
					e.guideWall = false;
				}
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					e.wallDrag = false;
					e.wallDelta = 0;
					e.message = "Déplacement du mur abandonné.";
				} else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter) && !e.wallInput.Empty() && e.wallDelta != 0) {
					const NkPlanAppWall m = e.saisi;
					const nk_int64 d = e.wallDelta;
					e.wallDrag = false;
					e.guideWall = false;
					e.wallDelta = 0;
					(void)NkPlanAppMoveWall(e, m, d);
				}
			} else {
				e.guideWall = false;
			}
			if (e.roomDrag && e.cadrage.valid && e.cadrage.s > 0.0) {
				const nk_int64 step = MouseStep(e.cadrage, NK_PLAN_APP_WALL_STEP);
				e.deltaPX = PixelsInUnits(static_cast<double>(sx - e.startX), e.cadrage, step);
				e.deltaPY = PixelsInUnits(-static_cast<double>(sy - e.startY), e.cadrage, step);
			}
			if (!ui.input.mouseDown[0]) {
				// (26/12, lot 5) un mur cliqué sans être glissé est CHOISI
				const float32 bx = sx - e.startX, by = sy - e.startY;
				if (e.wallDrag && e.wallDelta == 0 && bx * bx + by * by < 9.f && tool == NkPlanAppTool::NK_PlanAppTool_Selection) {
					e.chosenWall = true;
					e.chosen = e.saisi;
					e.chosenRevision = e.revision;
					e.chosenBuilding = e.building;
					e.chosenLevel = e.level;
					e.doubleInput = NkString();
				}
				if (e.wallDrag && e.wallDelta != 0) {
					const NkPlanAppWall m = e.saisi;
					const nk_int64 d = e.wallDelta;
					e.wallDrag = false; // avant la porte : la reconstruction recadre, plus rien n'est tenu
					(void)NkPlanAppMoveWall(e, m, d);
				}
				if (e.roomDrag && (e.deltaPX != 0 || e.deltaPY != 0)) {
					const nk_size q = e.roomInput;
					const nk_int64 dx = e.deltaPX, dy = e.deltaPY;
					e.roomDrag = false;
					(void)NkPlanAppMoveRoom(e, q, dx, dy);
				}
				if (e.traceRoom) {
					// (25/12, lot 3) le rectangle tracé devient une pièce (les refus sont dits par la porte)
					const nk_int64 x0 = e.traceX0, y0 = e.traceY0, x1 = e.traceX1, y1 = e.traceY1;
					e.traceRoom = false;
					if (x0 != x1 && y0 != y1)
						(void)NkPlanAppAddRoom(e, x0, y0, x1, y1);
				}
				e.wallDrag = false;
				e.wallDelta = 0;
				e.roomDrag = false;
				e.deltaPX = e.deltaPY = 0;
				e.drag2D = false;
			}
			if (e.drag2D) {
				e.panX += ui.input.mouseDelta.x;
				e.panY += ui.input.mouseDelta.y;
			}
			if (inside && ui.input.wheel != 0.f) {
				const float32 k = ui.input.wheel > 0.f ? 1.15f : 1.f / 1.15f;
				e.zoom2D = e.zoom2D * k < 0.2f ? 0.2f : (e.zoom2D * k > 20.f ? 20.f : e.zoom2D * k);
				e.panX *= k;
				e.panY *= k;
			}
			e.cadrage.valid = false; // le dessin du niveau le repose ; le plan de masse ne se vise pas à la souris
			if (!levelShown)
				DrawMass(p, zone, e, t); // (25/12, dispositions) avant : DrawMass(p, zone, e);
			else
				DrawLevel(p, zone, e, t);
		}

		bool NkPlanAppWallUnderPoint(const NkPlanAppState &e, float32 x, float32 y, NkPlanAppWall &m) {
			m = NkPlanAppWall();
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !c.valid || c.s <= 0.0)
				return false;
			// le point de l'écran dans le plan (demi-unités), puis le bord de pièce le plus proche à 6 px près
			const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
			const double tolerance = 6.0 / c.s;
			double best = tolerance;
			bool found = false;
			plan::NkPlanOrientation orientation = plan::NkPlanOrientation::NK_PlanOrientation_V;
			nk_int64 pos = 0, de = 0, a = 0;
			for (nk_size i = 0; i < n->rooms.Size(); ++i)
				for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
					const plan::NkPlanRect &r = n->rooms[i].rects[k];
					const double x0 = static_cast<double>(2 * r.x0), x1 = static_cast<double>(2 * r.x1);
					const double y0 = static_cast<double>(2 * r.y0), y1 = static_cast<double>(2 * r.y1);
					// les deux bords verticaux (x constant), puis les deux horizontaux
					for (int dimension = 0; dimension < 2; ++dimension) {
						const double bx = dimension == 0 ? x0 : x1;
						const double d = bx > xd ? bx - xd : xd - bx;
						if (yd >= y0 - tolerance && yd <= y1 + tolerance && d < best) {
							best = d;
							found = true;
							orientation = plan::NkPlanOrientation::NK_PlanOrientation_V;
							pos = dimension == 0 ? r.x0 : r.x1;
							de = r.y0;
							a = r.y1;
						}
						const double by = dimension == 0 ? y0 : y1;
						const double dh = by > yd ? by - yd : yd - by;
						if (xd >= x0 - tolerance && xd <= x1 + tolerance && dh < best) {
							best = dh;
							found = true;
							orientation = plan::NkPlanOrientation::NK_PlanOrientation_H;
							pos = dimension == 0 ? r.y0 : r.y1;
							de = r.x0;
							a = r.x1;
						}
					}
				}
			return found && NkPlanAppExtendWall(*n, orientation, pos, de, a, m);
		}

		nk_int32 NkPlanAppRoomUnderPoint(const NkPlanAppState &e, float32 x, float32 y) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !c.valid || c.s <= 0.0)
				return -1;
			const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
			for (nk_size i = 0; i < n->rooms.Size(); ++i)
				for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
					const plan::NkPlanRect &r = n->rooms[i].rects[k];
					if (xd > static_cast<double>(2 * r.x0) && xd < static_cast<double>(2 * r.x1) && yd > static_cast<double>(2 * r.y0) &&
						yd < static_cast<double>(2 * r.y1))
						return static_cast<nk_int32>(i);
				}
			return -1;
		}

		bool NkPlanAppOpeningUnderPoint(const NkPlanAppState &e, float32 x, float32 y, NkPlanAppOpening &o) {
			o = NkPlanAppOpening();
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !c.valid || c.s <= 0.0)
				return false;
			const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
			double best = 6.0 / c.s; // 6 px, en demi-unités
			// la distance du point au segment de l'ouverture (l'axe du mur sur sa largeur), en demi-unités
			auto distance = [&](plan::NkPlanOrientation se, nk_int64 po, nk_int64 ce, nk_int64 la) {
				const bool vert = se == plan::NkPlanOrientation::NK_PlanOrientation_V;
				const double travers = vert ? xd - static_cast<double>(2 * po) : yd - static_cast<double>(2 * po);
				const double le = vert ? yd : xd, d0 = static_cast<double>(2 * ce - la), d1 = static_cast<double>(2 * ce + la);
				const double outside = le < d0 ? d0 - le : (le > d1 ? le - d1 : 0.0);
				const double t2 = travers < 0.0 ? -travers : travers;
				return t2 > outside ? t2 : outside; // la plus grande des deux : une boîte autour du segment, assez pour viser
			};
			for (nk_size i = 0; i < n->doors.Size(); ++i) {
				const plan::NkPlanDoor &p = n->doors[i];
				const double d = distance(p.orientation, p.pos, p.center, p.width);
				if (d < best) {
					best = d;
					o.found = true;
					o.door = true;
					o.index = i;
				}
			}
			for (nk_size i = 0; i < n->windows.Size(); ++i) {
				const plan::NkPlanWindow &f = n->windows[i];
				const double d = distance(f.orientation, f.pos, f.center, f.width);
				if (d < best) {
					best = d;
					o.found = true;
					o.door = false;
					o.index = i;
				}
			}
			return o.found;
		}

		bool NkPlanAppPointNomme(const NkPlanAppState &e, const char *name, float32 &x, float32 &y) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !name || !c.valid || c.s <= 0.0)
				return false;
			// « <pièce>.<côté>[+|-<mètres>] »
			const NkString all(name);
			nk_size point = all.Length(), signe = all.Length();
			for (nk_size i = 0; i < all.Length(); ++i) {
				if (all[i] == '.' && point == all.Length())
					point = i;
				else if ((all[i] == '+' || all[i] == '-') && point < all.Length() && signe == all.Length())
					signe = i;
			}
			if (point == all.Length())
				return false;
			// (24/12, lot 2) « <pièce>.centre[/x<±m>][/y<±m>] » : le centre de son premier rectangle, décalé
			const NkString rest = all.SubStr(point + 1);
			if (rest.Length() >= 6 && rest.SubStr(0, 6) == "centre") {
				double dxm = 0.0, dym = 0.0;
				nk_size i = 6;
				while (i < rest.Length()) {
					if (rest[i] != '/' || i + 2 >= rest.Length())
						return false;
					const char axis = rest[i + 1];
					nk_size j = i + 2;
					while (j < rest.Length() && rest[j] != '/')
						++j;
					double v = 0.0;
					if ((axis != 'x' && axis != 'y') || !LireMetres(rest.SubStr(i + 2, j - i - 2), v))
						return false;
					if (axis == 'x')
						dxm = v;
					else
						dym = v;
					i = j;
				}
				const NkString idc = all.SubStr(0, point);
				for (nk_size k = 0; k < n->rooms.Size(); ++k) {
					const plan::NkPlanRoom &q = n->rooms[k];
					if (!(q.id == idc) || q.rects.Size() == 0)
						continue;
					const plan::NkPlanRect &r = q.rects[0];
					const double xd = static_cast<double>(r.x0 + r.x1), yd = static_cast<double>(r.y0 + r.y1); // demi-unités
					const double ex = c.cx + (xd - c.mx) * c.s, ey = c.cy - (yd - c.my) * c.s;
					const double rx = static_cast<double>(plan::NkPlanRound(ex)), ry = static_cast<double>(plan::NkPlanRound(ey));
					const double k2 = static_cast<double>(plan::NK_PLAN_UNITS_PER_METER) * 2.0 * c.s; // pixels par mètre
					x = static_cast<float32>(rx + static_cast<double>(plan::NkPlanRound(dxm * k2))) + 0.25f;
					y = static_cast<float32>(ry - static_cast<double>(plan::NkPlanRound(dym * k2))) + 0.25f;
					return true;
				}
				return false;
			}
			const NkString id = all.SubStr(0, point), dimension = all.SubStr(point + 1, signe - point - 1);
			double offset = 0.0; // mètres
			if (signe < all.Length()) {
				// le nombre écrit après le signe (chiffres, et un point ou une virgule décimale)
				double v = 0.0, f = 0.0;
				bool after = false;
				for (nk_size i = signe + 1; i < all.Length(); ++i) {
					const char ch = all[i];
					if (ch >= '0' && ch <= '9') {
						if (after) {
							f *= 0.1;
							v += static_cast<double>(ch - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(ch - '0');
						}
					} else if ((ch == '.' || ch == ',') && !after) {
						after = true;
						f = 1.0;
					} else {
						return false;
					}
				}
				offset = all[signe] == '-' ? -v : v;
			}
			for (nk_size i = 0; i < n->rooms.Size(); ++i) {
				const plan::NkPlanRoom &q = n->rooms[i];
				if (!(q.id == id) || q.rects.Size() == 0)
					continue;
				const plan::NkPlanRect &r = q.rects[0];
				double xd = 0.0, yd = 0.0;
				bool vertical = true;
				if (dimension == "est" || dimension == "ouest") {
					xd = static_cast<double>(2 * (dimension == "est" ? r.x1 : r.x0));
					yd = static_cast<double>(r.y0 + r.y1);
				} else if (dimension == "nord" || dimension == "sud") {
					vertical = false;
					xd = static_cast<double>(r.x0 + r.x1);
					yd = static_cast<double>(2 * (dimension == "nord" ? r.y1 : r.y0));
				} else {
					return false;
				}
				// le départ, arrondi au pixel ; le décalage, en pixels entiers ajoutés au départ arrondi
				const double ex = c.cx + (xd - c.mx) * c.s, ey = c.cy - (yd - c.my) * c.s;
				const double rx = static_cast<double>(plan::NkPlanRound(ex)), ry = static_cast<double>(plan::NkPlanRound(ey));
				const double dpx = static_cast<double>(plan::NkPlanRound(offset * static_cast<double>(plan::NK_PLAN_UNITS_PER_METER) * 2.0 * c.s));
				x = static_cast<float32>(vertical ? rx + dpx : rx) + 0.25f; // un quart de pixel : la troncature du script garde l'entier
				y = static_cast<float32>(vertical ? ry : ry - dpx) + 0.25f;
				return true;
			}
			return false;
		}

		bool NkPlanAppProjeter(const NkPlanAppCamera3D &c, float32 x, float32 y, float32 z, float32 &sx, float32 &sy) {
			// (26/12, lot 8) le calcul de « projeter » du dessin du volume, sorti pour la sonde : un seul site
			if (!c.valid)
				return false;
			const float32 vx = x - c.ex, vy = y - c.ey, vz = z - c.ez;
			const float32 zc = vx * c.fx + vy * c.fy + vz * c.fz;
			if (zc < 0.05f)
				return false;
			sx = c.ox + (vx * c.rx + vy * c.ry + vz * c.rz) / zc * c.focal;
			sy = c.oy - (vx * c.ux + vy * c.uy + vz * c.uz) / zc * c.focal;
			return true;
		}

		bool NkPlanAppWallPointToScreen(const NkPlanAppState &e, plan::NkPlanOrientation orientation, nk_int64 pos, double u, double z, float32 &sx, float32 &sy) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!e.camera.valid || !n)
				return false;
			const bool vert = orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			const float32 k = 1.f / 20000.f; // demi-unités -> mètres
			const float32 posM = static_cast<float32>(pos) / 10000.f, uM = static_cast<float32>(u);
			const float32 eye = vert ? e.camera.ex : e.camera.ey;
			// la face tournée vers l'œil : celle d'une boîte de mur du niveau qui coupe la ligne à cet endroit (au-dessus ou
			// au-dessous d'une ouverture, c'est l'allège ou le linteau : la même face)
			float32 face = eye > posM ? posM + 0.1f : posM - 0.1f;
			const nk_int32 rank = NkPlanAppLevelRank(e);
			for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
				const plan::NkPlanBox &b = e.model.boxes[i];
				if (b.level != rank || (b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Wall && b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Around_Opening))
					continue;
				const float32 lo = static_cast<float32>(vert ? b.x0 : b.y0) * k, hi = static_cast<float32>(vert ? b.x1 : b.y1) * k;
				const float32 l0 = static_cast<float32>(vert ? b.y0 : b.x0) * k, l1 = static_cast<float32>(vert ? b.y1 : b.x1) * k;
				if (lo <= posM && posM <= hi && l0 <= uM && uM <= l1) {
					face = eye > hi ? hi : lo;
					break;
				}
			}
			const float32 zm = static_cast<float32>(n->z) / 10000.f + static_cast<float32>(z);
			return vert ? NkPlanAppProjeter(e.camera, face, uM, zm, sx, sy) : NkPlanAppProjeter(e.camera, uM, face, zm, sx, sy);
		}

		// (27/12, lot 10) L'ÉLÉVATION D'UN MUR, dessinée à la fin de ce fichier
		static void DrawElevation(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppState &e, const NkPlanAppTints &t);
		static void DrawVolumeIn(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppState &e, const NkPlanAppTints &t, NkPlanAppFingerprint &fingerprint);

		void NkPlanAppDrawVolume(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppState &e, const NkPlanAppTints &t, NkPlanAppFingerprint &fingerprint) {
			// (27/12, lot 10) une élévation ouverte prend le haut de la zone du volume (56 %), le volume garde le bas : le plan, la
			// vue de face et le volume se voient ensemble. Le mur suit d'abord le document et le niveau montré.
			if (NkPlanAppFollowElevation(e) && zone.h > 120.f) {
				const float32 hh = static_cast<float32>(static_cast<nk_int32>(zone.h * 0.56f));
				const NkRect top{zone.x, zone.y, zone.w, hh - 3.f}, bottom{zone.x, zone.y + hh + 3.f, zone.w, zone.h - hh - 3.f};
				e.elev.vx = bottom.x, e.elev.vy = bottom.y, e.elev.vw = bottom.w, e.elev.vh = bottom.h;
				DrawElevation(ui, top, e, t);
				DrawVolumeIn(ui, bottom, e, t, fingerprint);
				return;
			}
			e.elev.frame = false;
			DrawVolumeIn(ui, zone, e, t, fingerprint);
		}

		// (27/12, lot 10) le corps d'avant de NkPlanAppDrawVolume, dans la zone qu'on lui donne (toute la zone du volume, ou
		// le bas quand une élévation est ouverte)
		static void DrawVolumeIn(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppState &e, const NkPlanAppTints &t, NkPlanAppFingerprint &fingerprint) {
			fingerprint.Remettre();
			e.camera.valid = false; // (26/12, lot 8) posée plus bas, si le volume est dessiné
			Pinceau p{ui.DL(), fingerprint, ui.font};
			p.Rect(zone, Mul(t.panneau, 0.82f));
			Cache3D &c = LeCache();
			if (c.revision != e.revision) {
				Reconstruire3D(c, e.model);
				c.revision = e.revision;
			}
			if (c.empty || zone.w < 20.f || zone.h < 20.f) {
				p.Text(zone.x + zone.w * 0.5f, zone.y + zone.h * 0.5f, NkString("Aucun volume"), t.softText, 1);
				return;
			}
			// la souris : glisser = tourner autour du volume, molette = rapprocher
			const bool inside = ui.InputHits(zone);
			// (26/12) LA POIGNÉE de la hauteur du niveau montré : un appui à 9 px d'elle la saisit, et ce glisser ne tourne pas
			// la caméra ; le glisser vertical change la hauteur au pas de 5 cm (montrée à côté, rien ne change dans le
			// document) ; le relâchement l'applique par la même porte que le panneau (NkPlanAppSetLevelHeight : les
			// niveaux au-dessus suivent, une entrée d'annulation). Sa place et son échelle sont celles du dessin précédent,
			// comme le cadrage du plan. Contre-épreuves : « poignee_debranchee », « poignee_sans_pas ».
			{
				const float32 mx = ui.input.mousePos.x, my = ui.input.mousePos.y;
				const float32 ddx = mx - e.handleX, ddy = my - e.handleY;
				e.hoveredHandle = e.validHandle && inside && !e.mass && ddx * ddx + ddy * ddy <= 81.f;
				if (ui.input.mouseClicked[0] && e.hoveredHandle && !NkPlanAppHandleUnplugged()) {
					if (const plan::NkPlanLevel *n = NkPlanAppLevel(e)) {
						e.heightDrag = true;
						e.heightStartX = mx;
						e.heightStartY = my;
						e.heightBefore = n->h;
						e.deltaHeight = 0;
					}
				}
				if (e.heightDrag) {
					if (e.handlePxPerM > 0.f && e.handleGain > 0.f) {
						// le déplacement de la souris projeté sur la verticale de la poignée à l'écran, en mètres (au gain du geste)
						// avant (banc 20) : / (ppm × ppm), soit un mètre par ppm pixels, 6,8 px de loin
						const double meters = (static_cast<double>(mx - e.heightStartX) * e.handleVX + static_cast<double>(my - e.heightStartY) * e.handleVY) /
											  (static_cast<double>(e.handlePxPerM) * e.handleGain);
						nk_int64 d = plan::NkPlanRound(meters * 10000.0);
						if (!NkPlanAppHandleWithoutStep())
							d = plan::NkPlanRound(static_cast<double>(d) / 500.0) * 500;
						if (e.heightBefore + d < 20000)
							d = 20000 - e.heightBefore;
						if (e.heightBefore + d > 80000)
							d = 80000 - e.heightBefore;
						e.deltaHeight = d;
					}
					if (!ui.input.mouseDown[0]) {
						if (e.deltaHeight != 0)
							(void)NkPlanAppSetLevelHeight(e, static_cast<nk_size>(e.building), static_cast<nk_size>(e.level), e.heightBefore + e.deltaHeight);
						e.heightDrag = false;
						e.deltaHeight = 0;
					}
				}
			}
			// (26/12) LE POUSSER-TIRER (outil Pousser-tirer) : un appui sur la face désignée à l'image précédente (hors de la
			// poignée) commence le geste, et ce glisser ne tourne pas la caméra ; un appui dans le vide tourne comme avant.
			const bool pushTool = e.tool == NkPlanAppTool::NK_PlanAppTool_Push;
			if (pushTool && ui.input.mouseClicked[0] && inside && !e.heightDrag && !e.push &&
				e.hoveredFace.kind != NkPlanAppFaceKind::NK_PlanAppFace_None) {
				e.push = true;
				e.heldFace = e.hoveredFace;
				e.pushStartX = ui.input.mousePos.x;
				e.pushStartY = ui.input.mousePos.y;
				e.pushDelta = 0;
				e.pushInput = NkString();
				e.pushGain = 0.f; // la normale à l'écran et le gain : plus bas, avec la caméra de cette image
			}
			// (26/12, lot 8) L'OUVERTURE TRACÉE SUR UN MUR (outils Porte et Fenêtre) : un appui sur la face de mur désignée à
			// l'image précédente commence le rectangle (son coin est repris plus bas, avec la caméra de cette image), et ce
			// glisser ne tourne pas la caméra ; un appui ailleurs tourne comme avant. Un autre outil, ou le plan de masse, lâche
			// le tracé.
			const bool openingTool = e.tool == NkPlanAppTool::NK_PlanAppTool_Door || e.tool == NkPlanAppTool::NK_PlanAppTool_Window;
			if (!openingTool || e.mass)
				e.traceWall = false;
			const bool wallPress = openingTool && ui.input.mouseClicked[0] && inside && !e.heightDrag && !e.traceWall && e.aimedWall && !e.mass;
			// avant (26/12) : if (ui.input.mouseClicked[0] && dedans) e.drag3D = true;
			// puis (26/12, poignée) : if (ui.input.mouseClicked[0] && dedans && !e.heightDrag) e.drag3D = true;
			// puis (26/12, pousser-tirer) : if (ui.input.mouseClicked[0] && dedans && !e.heightDrag && !e.pousse) e.drag3D = true;
			if (ui.input.mouseClicked[0] && inside && !e.heightDrag && !e.push && !wallPress && !e.traceWall)
				e.drag3D = true;
			if (!ui.input.mouseDown[0])
				e.drag3D = false;
			if (e.drag3D) {
				e.yaw -= ui.input.mouseDelta.x * 0.01f;
				e.tangage += ui.input.mouseDelta.y * 0.01f;
			}
			e.tangage = e.tangage < 0.05f ? 0.05f : (e.tangage > 1.5f ? 1.5f : e.tangage);
			const float32 dx = c.bx1 - c.bx0, dy = c.by1 - c.by0, dz = c.bz1 - c.bz0;
			const float32 diag = math::NkSqrt(dx * dx + dy * dy + dz * dz);
			if (e.distance <= 0.f)
				e.distance = diag * 1.35f;
			if (inside && ui.input.wheel != 0.f)
				e.distance *= ui.input.wheel > 0.f ? 1.f / 1.12f : 1.12f;
			e.distance = e.distance < diag * 0.3f ? diag * 0.3f : (e.distance > diag * 6.f ? diag * 6.f : e.distance);
			// la caméra : elle regarde le centre du volume
			const float32 cxm = (c.bx0 + c.bx1) * 0.5f, cym = (c.by0 + c.by1) * 0.5f, czm = (c.bz0 + c.bz1) * 0.35f;
			const float32 ct = math::NkCos(e.tangage), st = math::NkSin(e.tangage);
			const float32 ex = cxm + e.distance * ct * math::NkCos(e.yaw), ey = cym + e.distance * ct * math::NkSin(e.yaw), ez = czm + e.distance * st;
			float32 fx = cxm - ex, fy = cym - ey, fz = czm - ez;
			const float32 lf = math::NkSqrt(fx * fx + fy * fy + fz * fz);
			fx /= lf, fy /= lf, fz /= lf;
			float32 rx = fy, ry = -fx, rz = 0.f; // droite = avant × haut (0, 0, 1)
			const float32 lr = math::NkSqrt(rx * rx + ry * ry);
			rx /= lr, ry /= lr;
			const float32 ux = ry * fz - rz * fy, uy = rz * fx - rx * fz, uz = rx * fy - ry * fx;
			const float32 focal = 0.5f * (zone.w < zone.h ? zone.w : zone.h) / 0.4663f; // champ de 50°
			const float32 ox = zone.x + zone.w * 0.5f, oy = zone.y + zone.h * 0.5f;
			bool derriere = false;
			// (26/12, lot 8) la caméra gardée dans l'état (la sonde projette un point d'un mur par elle), et projeter() passe par
			// NkPlanAppProjeter, le même calcul. Avant, le corps de projeter() était ici :
			//   const float32 vx = x - ex, vy = y - ey, vz = z - ez; const float32 zc = vx * fx + vy * fy + vz * fz;
			//   if (zc < 0.05f) { derriere = true; return NkVec2{0.f, 0.f}; }
			//   return NkVec2{ox + (vx * rx + vy * ry + vz * rz) / zc * focale, oy - (vx * ux + vy * uy + vz * uz) / zc * focale};
			{
				NkPlanAppCamera3D &cam = e.camera;
				cam.ex = ex, cam.ey = ey, cam.ez = ez;
				cam.fx = fx, cam.fy = fy, cam.fz = fz;
				cam.rx = rx, cam.ry = ry, cam.rz = rz;
				cam.ux = ux, cam.uy = uy, cam.uz = uz;
				cam.focal = focal, cam.ox = ox, cam.oy = oy;
				cam.valid = true;
			}
			auto projeter = [&](float32 x, float32 y, float32 z) {
				float32 sx = 0.f, sy = 0.f;
				if (!NkPlanAppProjeter(e.camera, x, y, z, sx, sy)) {
					derriere = true;
					return NkVec2{0.f, 0.f};
				}
				return NkVec2{sx, sy};
			};
			p.dl.PushClipRect(zone);
			// (26/12) LE POUSSER-TIRER, avec la caméra de cette image : le rayon de la souris ; la normale d'une face à l'écran
			auto radius = [&](float32 sx, float32 sy, float32 o[3], float32 d[3]) {
				o[0] = ex;
				o[1] = ey;
				o[2] = ez;
				const float32 a = (sx - ox) / focal, bb = -(sy - oy) / focal;
				d[0] = fx + a * rx + bb * ux;
				d[1] = fy + a * ry + bb * uy;
				d[2] = fz + a * rz + bb * uz;
			};
			// (27/12, lot 10) LE DOUBLE-CLIC sur la face d'un mur du niveau montré (outil Sélection) ouvre sa VUE DE FACE, regardée
			// du dehors (un mur extérieur) ou du côté de cette face (un mur intérieur). Le plan de masse n'en a pas.
			if (e.tool == NkPlanAppTool::NK_PlanAppTool_Selection && inside && ui.input.mouseDoubleClicked[0] && !e.mass && !e.heightDrag) {
				float32 o[3], d[3];
				radius(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				const NkPlanAppFace f = NkPlanAppFaceUnderRay(e, o, d);
				if (f.kind == NkPlanAppFaceKind::NK_PlanAppFace_Wall && f.axis < 2 && NkPlanAppOpenElevation(e, f.wall, f.signe, "volume"))
					e.drag3D = false; // l'appui du double-clic ne fait pas tourner la caméra
			}
			auto screenNormal = [&](const NkPlanAppFace &f, float32 &vx, float32 &vy) -> bool { // un mètre de normale, au milieu
				float32 c[3] = {0.f, 0.f, 0.f};
				for (nk_int32 q = 0; q < 4; ++q)
					for (nk_int32 kk = 0; kk < 3; ++kk)
						c[kk] += f.corners[q * 3 + kk] * 0.25f;
				float32 c2[3] = {c[0], c[1], c[2]};
				c2[f.axis] += static_cast<float32>(f.signe);
				derriere = false;
				const NkVec2 a = projeter(c[0], c[1], c[2]), b2 = projeter(c2[0], c2[1], c2[2]);
				if (derriere)
					return false;
				vx = b2.x - a.x;
				vy = b2.y - a.y;
				return true;
			};
			if (e.push) {
				if (e.pushGain <= 0.f) { // au premier tour du geste : la normale à l'écran (unitaire) et le gain
					float32 vx = 0.f, vy = 0.f;
					const float32 l = screenNormal(e.heldFace, vx, vy) ? math::NkSqrt(vx * vx + vy * vy) : 0.f;
					e.pushVX = l > 0.f ? vx / l : 0.f;
					e.pushVY = l > 0.f ? vy / l : -1.f;
					e.pushGain = l > 37.f ? l : 37.f;
				}
				// la longueur tapée pendant le geste : chiffres, virgule (ou point), un moins en tête ; Retour arrière efface
				for (nk_int32 q = 0; q < ui.input.charCount; ++q) {
					const nk_uint32 cp = ui.input.chars[q];
					if ((cp >= '0' && cp <= '9') || cp == ',' || cp == '.' || (cp == '-' && e.pushInput.Empty()))
						e.pushInput += static_cast<char>(cp == '.' ? ',' : cp);
				}
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Backspace) && !e.pushInput.Empty())
					e.pushInput = e.pushInput.SubStr(0, e.pushInput.Length() - 1);
				const double meters = (static_cast<double>(ui.input.mousePos.x - e.pushStartX) * e.pushVX +
									   static_cast<double>(ui.input.mousePos.y - e.pushStartY) * e.pushVY) /
									  static_cast<double>(e.pushGain);
				e.pushDelta = plan::NkPlanRound(meters * 10000.0 / 500.0) * 500;
				bool end = false, apply = false;
				nk_int64 value = e.pushDelta;
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					end = true;
					e.message = "Pousser-tirer abandonné.";
				} else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter) && !e.pushInput.Empty() && !NkPlanAppInputIgnored()) {
					// la longueur tapée, en mètres : dans le sens du geste (vers la normale s'il n'a pas bougé), ou signée
					double v = 0.0, fr = 0.1;
					bool comma = false;
					for (nk_size q = 0; q < e.pushInput.Length(); ++q) {
						const char ch = e.pushInput.CStr()[q];
						if (ch == ',')
							comma = true;
						else if (ch >= '0' && ch <= '9') {
							if (comma) {
								v += (ch - '0') * fr;
								fr *= 0.1;
							} else
								v = v * 10.0 + (ch - '0');
						}
					}
					const nk_int64 u = plan::NkPlanRound(v * 10000.0);
					value = e.pushInput.CStr()[0] == '-' ? -u : (e.pushDelta < 0 ? -u : u);
					end = apply = true;
				} else if (!ui.input.mouseDown[0]) {
					end = true;
					apply = e.pushDelta != 0;
				}
				if (end) {
					if (apply) {
						NkString reason;
						if (NkPlanAppPush(e, e.heldFace, value, &reason)) {
							if (e.heldFace.kind != NkPlanAppFaceKind::NK_PlanAppFace_Wall) // le mur écrit déjà son message
								e.message = NkString("Poussé de ") + (value > 0 ? "+" : "") + NkPlanAppMeters(value) + " m.";
						} else {
							e.message = reason.Empty() ? NkString("Refusé.") : reason;
						}
					}
					e.push = false;
					e.pushDelta = 0;
					e.pushInput = NkString();
					e.pushGain = 0.f;
					e.heldFace = NkPlanAppFace();
				}
			}
			// (26/12, lot 8) L'OUVERTURE TRACÉE SUR UN MUR, avec la caméra de cette image. Le point d'un rayon sur le plan d'une
			// face de mur : u le long du mur, z au-dessus du sol du niveau, au pas de 5 cm (unités).
			const plan::NkPlanLevel *nTrace = NkPlanAppLevel(e);
			auto pointSurPlan = [&](float32 sx, float32 sy, nk_int32 axis, float32 plan0, nk_int64 &u, nk_int64 &z) -> bool {
				if (!nTrace || axis < 0 || axis > 1)
					return false;
				float32 o[3], d[3];
				radius(sx, sy, o, d);
				if (d[axis] > -1e-6f && d[axis] < 1e-6f)
					return false;
				const float32 tt = (plan0 - o[axis]) / d[axis];
				if (tt <= 0.f)
					return false;
				const double pu = static_cast<double>(o[1 - axis] + d[1 - axis] * tt), pz = static_cast<double>(o[2] + d[2] * tt);
				u = plan::NkPlanRound(pu * 10000.0 / static_cast<double>(NK_PLAN_APP_WALL_STEP)) * NK_PLAN_APP_WALL_STEP;
				z = plan::NkPlanRound((pz * 10000.0 - static_cast<double>(nTrace->z)) / static_cast<double>(NK_PLAN_APP_WALL_STEP)) * NK_PLAN_APP_WALL_STEP;
				return true;
			};
			// les mesures du rectangle tenu : centre et largeur le long du mur ; allège et hauteur d'une fenêtre (une porte : du
			// sol à 2,10 m, le format ne dit pas sa hauteur)
			const bool doorTrace = e.tool == NkPlanAppTool::NK_PlanAppTool_Door;
			// (27/12, lot 10) le calcul est passé dans NkPlanAppMeasureTrace, que l'élévation lit aussi (un seul site). Avant, ici :
			//   const nk_int64 u0 = min(e.traceWallU0, e.traceWallU1), u1 = max(...) ; z0, z1 de même ; centre = (u0 + u1) / 2;
			//   // (27/12, lot 9) une fenêtre tracée se cale sur l'axe d'une fenêtre de l'étage voisin (la largeur tracée est gardée) :
			//   // le dessin et la pose au relâchement lisent tous deux ce centre
			//   e.columnTrace = NkPlanAppColumn();
			//   if (!doorTrace) (void)NkPlanAppSnapToColumn(e, e.openingWall.sens, e.openingWall.pos, centre, &e.columnTrace);
			//   largeur = u1 - u0; allege = doorTrace ? 0 : z0; hauteur = doorTrace ? plan::NK_PLAN_PORTE_HAUTEUR : z1 - z0;
			auto mesuresTrace = [&](nk_int64 &center, nk_int64 &width, nk_int64 &sill, nk_int64 &height) {
				NkPlanAppMeasureTrace(e, doorTrace, e.openingWall.orientation, e.openingWall.pos, e.traceWallU0, e.traceWallZ0, e.traceWallU1, e.traceWallZ1, center, width, sill,
									  height, &e.columnTrace);
			};
			// un tracé de moins de 0,20 m (un clic sans glisser) ne pose rien (27/12, lot 10 : par NkPlanAppTraceTooSmall ; avant, ici :
			//   return largeur < 2000 || (!doorTrace && hauteur < 2000);)
			auto traceTooSmall = [&](nk_int64 width, nk_int64 height) { return NkPlanAppTraceTooSmall(doorTrace, width, height); };
			if (wallPress) {
				float32 o[3], d[3];
				radius(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				const NkPlanAppFace f = NkPlanAppFaceUnderRay(e, o, d);
				nk_int64 u = 0, z = 0;
				if (f.kind == NkPlanAppFaceKind::NK_PlanAppFace_Wall && f.axis < 2 &&
					pointSurPlan(ui.input.mousePos.x, ui.input.mousePos.y, f.axis, f.corners[f.axis], u, z)) {
					e.traceWall = true;
					e.openingWall = f.wall;
					e.openingWallAxis = f.axis;
					e.openingWallPlan = f.corners[f.axis];
					e.traceWallU0 = e.traceWallU1 = u;
					e.traceWallZ0 = e.traceWallZ1 = z;
				}
			}
			if (e.traceWall) {
				nk_int64 u = 0, z = 0;
				if (!nTrace) {
					e.traceWall = false;
				} else {
					if (pointSurPlan(ui.input.mousePos.x, ui.input.mousePos.y, e.openingWallAxis, e.openingWallPlan, u, z)) {
						e.traceWallU1 = u;
						e.traceWallZ1 = z;
					}
					if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
						e.traceWall = false;
						e.message = "Tracé abandonné.";
					} else if (!ui.input.mouseDown[0]) {
						e.traceWall = false;
						nk_int64 center = 0, width = 0, sill = 0, height = 0;
						mesuresTrace(center, width, sill, height);
						NkString reason;
						if (traceTooSmall(width, height))
							e.message = "Tracé trop petit : rien n'est posé (appuyer sur le mur, glisser, relâcher).";
						else if (!NkPlanAppAddTracedOpening(e, doorTrace, e.openingWall.orientation, e.openingWall.pos, center, width, sill, height, &reason))
							e.message = reason.Empty() ? NkString("Refusé.") : reason;
						nTrace = NkPlanAppLevel(e); // le document a pu changer : on ne garde pas un pointeur de niveau au-delà
					}
				}
			}
			// le mur sous la souris (hors tracé, hors poignée, hors rotation)
			if (openingTool && !e.traceWall && inside && !e.hoveredHandle && !e.drag3D && !e.heightDrag && !e.mass && nTrace) {
				float32 o[3], d[3];
				radius(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				const NkPlanAppFace f = NkPlanAppFaceUnderRay(e, o, d);
				e.aimedWall = f.kind == NkPlanAppFaceKind::NK_PlanAppFace_Wall && f.axis < 2 &&
							pointSurPlan(ui.input.mousePos.x, ui.input.mousePos.y, f.axis, f.corners[f.axis], e.aimedWallU, e.aimedWallZ);
				if (e.aimedWall) {
					e.openingWall = f.wall;
					e.openingWallAxis = f.axis;
					e.openingWallPlan = f.corners[f.axis];
				}
			} else if (!e.traceWall) {
				e.aimedWall = false;
			}
			// la face sous la souris (hors geste, hors poignée)
			if (pushTool && !e.push && inside && !e.hoveredHandle && !e.drag3D && !e.heightDrag) {
				float32 o[3], d[3];
				radius(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				e.hoveredFace = NkPlanAppFaceUnderRay(e, o, d);
			} else if (!e.push) {
				e.hoveredFace = NkPlanAppFace();
			}
			// pour la sonde (NK_PLAN_SONDE) : un point de chaque genre de face poussable, quand la caméra a changé
			{
				static const bool probe = []() {
					const char *v = env::GetEnvVar("NK_PLAN_SONDE");
					return v != nullptr && *v != '\0';
				}();
				if (probe && (e.pointsRevision != e.revision || e.keyPoints[0] != e.yaw || e.keyPoints[1] != e.tangage || e.keyPoints[2] != e.distance ||
							  e.keyPoints[3] != zone.x + zone.w * 1000.f)) {
					e.pointsRevision = e.revision;
					e.keyPoints[0] = e.yaw;
					e.keyPoints[1] = e.tangage;
					e.keyPoints[2] = e.distance;
					e.keyPoints[3] = zone.x + zone.w * 1000.f;
					float32 sx[8] = {}, sy[8] = {};
					nk_int32 count[8] = {};
					NkVector<NkVec2> pts[8]; // (26/12, lot 6) 8 genres ; avant : 7
					for (float32 yy = zone.y + 6.f; yy < zone.y + zone.h - 6.f; yy += 10.f)
						for (float32 xx = zone.x + 6.f; xx < zone.x + zone.w - 6.f; xx += 10.f) {
							float32 o[3], d[3];
							radius(xx, yy, o, d);
							const NkPlanAppFace f = NkPlanAppFaceUnderRay(e, o, d);
							const nk_int32 g = static_cast<nk_int32>(f.kind);
							if (g <= 0 || g >= 8)
								continue;
							sx[g] += xx;
							sy[g] += yy;
							++count[g];
							pts[g].PushBack(NkVec2{xx, yy});
						}
					// (26/12, lot 6) le haut d'un mur (0,20 m de large) passe entre les points de la grille : on le vise aussi sur
					// sa ligne, au dixième près
					const plan::NkPlanLevel *nm = NkPlanAppLevel(e);
					for (nk_size i = 0; nm && i < nm->wallHeights.Size(); ++i) {
						const plan::NkPlanWallHeight &h = nm->wallHeights[i];
						for (nk_int32 k = 1; k < 10; ++k) {
							const float32 le = static_cast<float32>(h.from + (h.to - h.from) * k / 10) / 10000.f, tr = static_cast<float32>(h.pos) / 10000.f;
							const bool vert = h.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
							derriere = false;
							const NkVec2 q = projeter(vert ? tr : le, vert ? le : tr, static_cast<float32>(nm->z + h.h) / 10000.f);
							if (derriere || q.x < zone.x || q.x >= zone.x + zone.w || q.y < zone.y || q.y >= zone.y + zone.h)
								continue;
							float32 o[3], d[3];
							radius(q.x, q.y, o, d);
							if (NkPlanAppFaceUnderRay(e, o, d).kind != NkPlanAppFaceKind::NK_PlanAppFace_WallTop)
								continue;
							sx[7] += q.x;
							sy[7] += q.y;
							++count[7];
							pts[7].PushBack(q);
						}
					}
					for (nk_int32 g = 0; g < 8; ++g) {
						e.pointsFaces[g] = NkPlanAppPointFace();
						if (count[g] == 0)
							continue;
						const float32 mxg = sx[g] / static_cast<float32>(count[g]), myg = sy[g] / static_cast<float32>(count[g]);
						nk_size best = 0;
						float32 bd = 1e30f;
						for (nk_size q = 0; q < pts[g].Size(); ++q) {
							const float32 ddx = pts[g][q].x - mxg, ddy = pts[g][q].y - myg;
							if (ddx * ddx + ddy * ddy < bd) {
								bd = ddx * ddx + ddy * ddy;
								best = q;
							}
						}
						float32 o[3], d[3], vx = 0.f, vy = 0.f;
						radius(pts[g][best].x, pts[g][best].y, o, d);
						const NkPlanAppFace f = NkPlanAppFaceUnderRay(e, o, d);
						if (!screenNormal(f, vx, vy))
							continue;
						const float32 l = math::NkSqrt(vx * vx + vy * vy);
						NkPlanAppPointFace &pf = e.pointsFaces[g];
						pf.found = l > 0.f;
						pf.x = pts[g][best].x;
						pf.y = pts[g][best].y;
						pf.vx = l > 0.f ? vx / l : 0.f;
						pf.vy = l > 0.f ? vy / l : 0.f;
						pf.gain = l > 37.f ? l : 37.f;
					}
				}
			}
			// le sol : le terrain (et sa rue) s'il y en a un, sinon un dallage autour du volume
			{
				float32 g0x = c.bx0 - dx * 0.4f, g0y = c.by0 - dy * 0.4f, g1x = c.bx1 + dx * 0.4f, g1y = c.by1 + dy * 0.4f;
				NkColor floorTint{198, 202, 192, 255};
				if (e.doc.hasTerrain) {
					g0x = 0.f, g0y = 0.f;
					g1x = static_cast<float32>(e.doc.terrain.width) / 10000.f;
					g1y = static_cast<float32>(e.doc.terrain.depth) / 10000.f;
					floorTint = NkColor{190, 208, 172, 255};
				}
				derriere = false;
				const NkVec2 s4[4] = {projeter(g0x, g0y, 0.f), projeter(g1x, g0y, 0.f), projeter(g1x, g1y, 0.f), projeter(g0x, g1y, 0.f)};
				if (!derriere)
					p.Poly(s4, 4, floorTint);
			}
			// les facettes tournées vers la caméra, projetées, triées du fond vers l'avant, ombrées par un soleil fixe
			const float32 lx = 0.45f, ly = -0.6f, lz = 0.66f, ll = math::NkSqrt(lx * lx + ly * ly + lz * lz);
			NkVector<NkVec2> screen;
			NkVector<nk_int32> order, start;
			NkVector<float32> depth;
			for (nk_size i = 0; i < c.facettes.Size(); ++i) {
				const Facette &f = c.facettes[i];
				if ((ex - f.cx) * f.nx + (ey - f.cy) * f.ny + (ez - f.cz) * f.nz <= 0.f && !f.glass)
					continue;
				derriere = false;
				const nk_int32 d0 = static_cast<nk_int32>(screen.Size());
				for (nk_int32 k = 0; k < f.count; ++k) {
					const nk_size v = static_cast<nk_size>(f.start + k) * 3;
					screen.PushBack(projeter(c.xyz[v], c.xyz[v + 1], c.xyz[v + 2]));
				}
				if (derriere) {
					screen.Resize(static_cast<nk_size>(d0));
					continue;
				}
				const float32 qx = f.cx - ex, qy = f.cy - ey, qz = f.cz - ez;
				order.PushBack(static_cast<nk_int32>(i));
				start.PushBack(d0);
				depth.PushBack(qx * qx + qy * qy + qz * qz);
			}
			NkVector<nk_int32> rank;
			for (nk_size i = 0; i < order.Size(); ++i)
				rank.PushBack(static_cast<nk_int32>(i));
			SortByKey(rank, depth);
			for (nk_size r = rank.Size(); r-- > 0;) { // du plus loin au plus proche
				const nk_size j = static_cast<nk_size>(rank[r]);
				const Facette &f = c.facettes[static_cast<nk_size>(order[j])];
				float32 lum = (f.nx * lx + f.ny * ly + f.nz * lz) / ll;
				lum = 0.6f + 0.4f * (lum > 0.f ? lum : 0.f);
				const NkColor tint = Mul(f.tint, lum);
				const NkVec2 *pts = screen.Data() + start[j];
				p.Poly(pts, f.count, tint);
				if (!f.glass)
					p.Contour(pts, f.count, NkColor{60, 56, 50, 70}, 1.f);
			}
			// (26/12) LE POUSSER-TIRER, dessiné : la face désignée (contour), ou la face tenue à sa place d'arrivée avec la cote
			// (ou la longueur tapée) ; une face qui ne se pousse pas dit pourquoi
			if (pushTool) {
				const NkPlanAppFace &f = e.push ? e.heldFace : e.hoveredFace;
				const bool pushable = f.kind != NkPlanAppFaceKind::NK_PlanAppFace_None;
				if (pushable || !f.reason.Empty()) {
					const float32 dm = e.push ? static_cast<float32>(e.pushDelta) / 10000.f : 0.f;
					NkVec2 q4[4];
					derriere = false;
					float32 mx4 = 0.f, my4 = 0.f;
					for (nk_int32 q = 0; q < 4; ++q) {
						float32 v3[3] = {f.corners[q * 3], f.corners[q * 3 + 1], f.corners[q * 3 + 2]};
						v3[f.axis] += static_cast<float32>(f.signe) * dm;
						q4[q] = projeter(v3[0], v3[1], v3[2]);
						mx4 += q4[q].x * 0.25f;
						my4 += q4[q].y * 0.25f;
					}
					if (!derriere) {
						if (pushable) {
							p.Poly(q4, 4, NkColor{t.accent.r, t.accent.g, t.accent.b, 70});
							p.Contour(q4, 4, t.accent, 2.5f);
						}
						const char *nameFace = "";
						switch (f.kind) {
							case NkPlanAppFaceKind::NK_PlanAppFace_Wall: nameFace = "Mur"; break;
							case NkPlanAppFaceKind::NK_PlanAppFace_Ceiling: nameFace = "Plafond"; break;
							case NkPlanAppFaceKind::NK_PlanAppFace_Floor: nameFace = "Sol"; break;
							case NkPlanAppFaceKind::NK_PlanAppFace_OpeningSide: nameFace = "Bord de l'ouverture"; break;
							case NkPlanAppFaceKind::NK_PlanAppFace_OpeningTop: nameFace = "Haut de la fenêtre"; break;
							case NkPlanAppFaceKind::NK_PlanAppFace_OpeningBottom: nameFace = "Bas de la fenêtre"; break;
							case NkPlanAppFaceKind::NK_PlanAppFace_WallTop: nameFace = "Haut du mur"; break;
							default: break;
						}
						NkString s;
						if (e.push)
							s = e.pushInput.Empty() ? NkString(nameFace) + " : " + (e.pushDelta > 0 ? "+" : "") + NkPlanAppMeters(e.pushDelta) + " m"
													   : NkString("Longueur : ") + e.pushInput + " m (Entrée)";
						else
							s = pushable ? NkString(nameFace) + " : glisser pour pousser ou tirer, ou taper une longueur" : f.reason;
						const float32 lt = p.Width(s.CStr()), lh2 = p.Height();
						const NkRect textBackground{mx4 + 12.f, my4 - lh2 - 10.f, lt + 10.f, lh2 + 6.f};
						p.Rect(textBackground, NkColor{255, 255, 255, 230});
						p.Text(textBackground.x + 5.f, textBackground.y + 3.f, s, pushable ? NkColor{30, 30, 30, 255} : NkColor{150, 60, 50, 255});
					}
				}
			}
			// (26/12, lot 8) L'OUVERTURE TRACÉE, dessinée. Sous la souris : une croix sur le mur et où elle est (depuis le bout
			// du mur, au-dessus du sol). Tenue : le rectangle dans le plan du mur (vert s'il serait posé, rouge sinon, le refus
			// écrit) et ses cotes en direct : jusqu'aux deux bouts du mur et la largeur (une chaîne au-dessus de l'ouverture),
			// l'allège et la hauteur (à droite). La sonde compte les cotes dessinées (contre-épreuve « cotes_trace_absentes »).
			e.dimensionsTraceCount = 0;
			e.dashesTrace = 0; // (27/12, lot 9) les tirets du repère de la fenêtre en colonne
			for (nk_int32 q = 0; q < 5; ++q)
				e.dimensionsTrace[q] = 0;
			if (openingTool && nTrace && (e.traceWall || e.aimedWall)) {
				const float32 zFloor = static_cast<float32>(nTrace->z) / 10000.f;
				auto pointWall = [&](nk_int64 u, nk_int64 z) {
					const float32 um = static_cast<float32>(u) / 10000.f, zm = zFloor + static_cast<float32>(z) / 10000.f;
					return e.openingWallAxis == 0 ? projeter(e.openingWallPlan, um, zm) : projeter(um, e.openingWallPlan, zm);
				};
				auto label = [&](float32 x, float32 y, const NkString &s, const NkColor &c) {
					const float32 lt = p.Width(s.CStr()), lh2 = p.Height();
					const NkRect r{x - lt * 0.5f - 4.f, y - lh2 * 0.5f - 2.f, lt + 8.f, lh2 + 4.f};
					p.Rect(r, NkColor{255, 255, 255, 230});
					p.Text(r.x + 4.f, r.y + 2.f, s, c);
				};
				const NkColor dimensionTint{40, 70, 150, 255};
				derriere = false;
				if (e.traceWall) {
					nk_int64 center = 0, width = 0, sill = 0, height = 0;
					mesuresTrace(center, width, sill, height);
					const nk_int64 u0 = center - width / 2, u1 = center + width / 2, z0 = sill, z1 = sill + height;
					NkString refusal;
					const bool tooSmall = traceTooSmall(width, height);
					const bool allowed =
						!tooSmall && NkPlanAppTracedOpeningAllowed(e, doorTrace, e.openingWall.orientation, e.openingWall.pos, center, width, sill, height, &refusal);
					const NkColor cr = allowed ? NkColor{34, 139, 84, 255} : NkColor{196, 64, 52, 255};
					const NkVec2 q4[4] = {pointWall(u0, z0), pointWall(u1, z0), pointWall(u1, z1), pointWall(u0, z1)};
					if (!derriere) {
						p.Poly(q4, 4, NkColor{cr.r, cr.g, cr.b, 70});
						p.Contour(q4, 4, cr, 2.5f);
						// (27/12, lot 9) LA FENÊTRE EN COLONNE : calé sur l'axe d'une fenêtre de l'étage voisin, un pointillé violet
						// vertical sur le mur, de l'axe de cette fenêtre (son milieu en hauteur) au milieu du rectangle tracé
						const plan::NkPlanBuilding *bc = e.building >= 0 && static_cast<nk_size>(e.building) < e.doc.buildings.Size()
															 ? &e.doc.buildings[static_cast<nk_size>(e.building)]
															 : nullptr;
						const plan::NkPlanLevel *nv = bc && e.columnTrace.found && e.columnTrace.level >= 0 &&
																static_cast<nk_size>(e.columnTrace.level) < bc->levels.Size()
															? &bc->levels[static_cast<nk_size>(e.columnTrace.level)]
															: nullptr;
						if (nv && e.columnTrace.window < nv->windows.Size()) {
							const plan::NkPlanWindow &fv = nv->windows[e.columnTrace.window];
							const nk_int64 zv = nv->z + fv.sill + fv.height / 2 - nTrace->z; // au-dessus du sol du niveau montré (négatif : dessous)
							derriere = false;
							const NkVec2 a0 = pointWall(center, zv), a1 = pointWall(center, (z0 + z1) / 2);
							const float32 dxT = a1.x - a0.x, dyT = a1.y - a0.y;
							const float32 lT = math::NkSqrt(dxT * dxT + dyT * dyT);
							if (!derriere && lT >= 1.f) {
								const NkColor violet{120, 70, 180, 255};
								const nk_int32 tickCountT = lT > 10.f ? static_cast<nk_int32>(lT / 10.f) : 1;
								for (nk_int32 q = 0; q < tickCountT; ++q) {
									const float32 t0 = static_cast<float32>(q) / static_cast<float32>(tickCountT), t1 = t0 + 0.6f / static_cast<float32>(tickCountT);
									p.Stroke(NkVec2{a0.x + dxT * t0, a0.y + dyT * t0}, NkVec2{a0.x + dxT * t1, a0.y + dyT * t1}, violet, 2.f);
								}
								e.dashesTrace += tickCountT;
								label(a0.x, a0.y, NkString("axe : ") + nv->shortName, violet);
							}
						}
						if (!NkPlanAppTraceDimensionsMissing()) {
							// une cote : le trait, deux traits d'arrêt, la valeur au milieu (rien pour une longueur nulle)
							auto dimension = [&](nk_int64 ua, nk_int64 za, nk_int64 ub, nk_int64 zb, nk_int64 value, nk_int32 sideRank) {
								if (value <= 0)
									return;
								derriere = false;
								const NkVec2 a = pointWall(ua, za), b = pointWall(ub, zb);
								const float32 lx = b.x - a.x, ly = b.y - a.y, ll = math::NkSqrt(lx * lx + ly * ly);
								if (derriere || ll < 1.f)
									return;
								const float32 nx = -ly / ll * 4.f, ny = lx / ll * 4.f;
								p.Stroke(a, b, dimensionTint, 1.5f);
								p.Stroke(NkVec2{a.x - nx, a.y - ny}, NkVec2{a.x + nx, a.y + ny}, dimensionTint, 1.5f);
								p.Stroke(NkVec2{b.x - nx, b.y - ny}, NkVec2{b.x + nx, b.y + ny}, dimensionTint, 1.5f);
								label((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, NkPlanAppMeters(value), dimensionTint);
								e.dimensionsTrace[sideRank] = value;
								++e.dimensionsTraceCount;
							};
							const nk_int64 zc = z1 + 3000, uc = u1 + 3000; // la chaîne 0,30 m au-dessus, les hauteurs 0,30 m à droite
							dimension(e.openingWall.de, zc, u0, zc, u0 - e.openingWall.de, 0);
							dimension(u1, zc, e.openingWall.a, zc, e.openingWall.a - u1, 1);
							if (!doorTrace)
								dimension(uc, 0, uc, z0, z0, 2);
							dimension(u0, zc, u1, zc, width, 3);
							dimension(uc, z0, uc, z1, height, 4);
						}
						NkString s;
						if (tooSmall)
							s = "Tracé trop petit : glisser sur le mur";
						else if (!allowed)
							s = refusal;
						else if (doorTrace)
							s = NkString("Porte ") + NkPlanAppMeters(width) + " m × " + NkPlanAppMeters(height) + " m : relâcher pour la poser";
						else
							s = NkString("Fenêtre ") + NkPlanAppMeters(width) + " m × " + NkPlanAppMeters(height) + " m, allège " + NkPlanAppMeters(sill) +
								" m : relâcher pour la poser";
						float32 gx = q4[0].x, gy = q4[0].y;
						for (nk_int32 q = 1; q < 4; ++q) {
							gx = q4[q].x < gx ? q4[q].x : gx;
							gy = q4[q].y < gy ? q4[q].y : gy;
						}
						const float32 lt = p.Width(s.CStr()), lh2 = p.Height();
						const float32 tx = gx + lt + 14.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : gx;
						const NkRect textBackground{tx, gy - lh2 - 44.f, lt + 10.f, lh2 + 6.f};
						p.Rect(textBackground, NkColor{255, 255, 255, 230});
						p.Text(textBackground.x + 5.f, textBackground.y + 3.f, s, allowed ? NkColor{30, 30, 30, 255} : cr);
					}
				} else {
					const NkVec2 c0 = pointWall(e.aimedWallU, e.aimedWallZ);
					if (!derriere) {
						p.Stroke(NkVec2{c0.x - 7.f, c0.y}, NkVec2{c0.x + 7.f, c0.y}, t.accent, 2.f);
						p.Stroke(NkVec2{c0.x, c0.y - 7.f}, NkVec2{c0.x, c0.y + 7.f}, t.accent, 2.f);
						const NkString s = NkString(doorTrace ? "Porte" : "Fenêtre") + " : appuyer puis glisser sur le mur (à " +
										   NkPlanAppMeters(e.aimedWallU - e.openingWall.de) + " m du bout, " + NkPlanAppMeters(e.aimedWallZ) + " m du sol)";
						const float32 lt = p.Width(s.CStr()), lh2 = p.Height();
						const float32 tx = c0.x + 12.f + lt + 10.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : c0.x + 12.f;
						const NkRect textBackground{tx, c0.y - lh2 - 16.f, lt + 10.f, lh2 + 6.f};
						p.Rect(textBackground, NkColor{255, 255, 255, 230});
						p.Text(textBackground.x + 5.f, textBackground.y + 3.f, s, NkColor{30, 30, 30, 255});
					}
				}
			}
			// (26/12) la POIGNÉE de la hauteur du niveau montré : au-dessus du milieu de ses murs, en haut de leur hauteur ;
			// tenue, elle monte ou descend du changement en cours, la hauteur écrite à côté. Sa place et son échelle (pixels
			// par mètre vertical) servent au geste de l'image suivante.
			e.validHandle = false;
			{
				const nk_int32 rankN = NkPlanAppLevelRank(e);
				float32 wx0 = 0.f, wy0 = 0.f, wx1 = 0.f, wy1 = 0.f, wz1 = 0.f;
				bool hasWall = false;
				const float32 k = 1.f / 20000.f; // demi-unités -> mètres
				for (nk_size i = 0; !e.mass && i < e.model.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.model.boxes[i];
					if (b.level != rankN || b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Wall)
						continue;
					const float32 x0 = static_cast<float32>(b.x0) * k, y0 = static_cast<float32>(b.y0) * k, x1 = static_cast<float32>(b.x1) * k,
								  y1 = static_cast<float32>(b.y1) * k, z1 = static_cast<float32>(b.z1) * k;
					wx0 = (!hasWall || x0 < wx0) ? x0 : wx0;
					wy0 = (!hasWall || y0 < wy0) ? y0 : wy0;
					wx1 = (!hasWall || x1 > wx1) ? x1 : wx1;
					wy1 = (!hasWall || y1 > wy1) ? y1 : wy1;
					wz1 = (!hasWall || z1 > wz1) ? z1 : wz1;
					hasWall = true;
				}
				if (hasWall) {
					derriere = false;
					const NkVec2 T = projeter((wx0 + wx1) * 0.5f, (wy0 + wy1) * 0.5f, wz1);
					const NkVec2 U = projeter((wx0 + wx1) * 0.5f, (wy0 + wy1) * 0.5f, wz1 + 1.f);
					const float32 vx = U.x - T.x, vy = U.y - T.y;
					const float32 ppm = math::NkSqrt(vx * vx + vy * vy);
					if (!derriere && ppm > 1.f && T.x >= zone.x && T.x <= zone.x + zone.w && T.y >= zone.y && T.y <= zone.y + zone.h) {
						e.validHandle = true;
						e.handleX = T.x;
						e.handleY = T.y;
						e.handlePxPerM = ppm;
						e.handleVX = vx;
						e.handleVY = vy;
						// le gain du geste : au moins 37 px par mètre, pour que le pas de 5 cm vaille près de 2 px même de loin
						// (37 plutôt qu'un compte rond : un pixel n'est pas une fraction exacte du pas, si bien qu'un oubli de
						// l'arrondi au pas se voit toujours au banc)
						e.handleGain = ppm > 37.f ? ppm : 37.f;
						// tenue, elle suit la souris le long de sa verticale (au gain du geste)
						const float32 m = e.heightDrag ? static_cast<float32>(e.deltaHeight) / 10000.f * e.handleGain / ppm : 0.f;
						const NkVec2 P{T.x + vx * m, T.y + vy * m};
						const NkColor background{255, 255, 255, 255};
						if (e.heightDrag)
							p.Stroke(T, P, t.accent, 2.f);
						const float32 radius = (e.hoveredHandle || e.heightDrag) ? 8.f : 6.f;
						NkVec2 disk[16];
						for (nk_int32 q = 0; q < 16; ++q) {
							const float32 a = static_cast<float32>(q) * 6.2831853f / 16.f;
							disk[q] = NkVec2{P.x + radius * math::NkCos(a), P.y + radius * math::NkSin(a)};
						}
						p.Poly(disk, 16, t.accent);
						p.Contour(disk, 16, background, 1.5f);
						// les deux flèches : la poignée monte et descend
						const NkVec2 top[3] = {{P.x, P.y - radius - 9.f}, {P.x - 5.f, P.y - radius - 3.f}, {P.x + 5.f, P.y - radius - 3.f}};
						const NkVec2 bottom[3] = {{P.x, P.y + radius + 9.f}, {P.x + 5.f, P.y + radius + 3.f}, {P.x - 5.f, P.y + radius + 3.f}};
						p.Poly(top, 3, t.accent);
						p.Poly(bottom, 3, t.accent);
						if (e.hoveredHandle || e.heightDrag) {
							const plan::NkPlanLevel *n = NkPlanAppLevel(e);
							const nk_int64 h0 = e.heightDrag ? e.heightBefore : (n ? n->h : 0);
							const NkString s = e.heightDrag && e.deltaHeight != 0
												   ? NkString("Hauteur : ") + NkPlanAppMeters(h0) + " m, puis " + NkPlanAppMeters(h0 + e.deltaHeight) + " m"
												   : NkString("Hauteur du niveau : ") + NkPlanAppMeters(h0) + " m (glisser)";
							const float32 lt = p.Width(s.CStr()), lh2 = p.Height();
							const NkRect textBackground{P.x + radius + 8.f, P.y - lh2 * 0.5f - 3.f, lt + 10.f, lh2 + 6.f};
							p.Rect(textBackground, NkColor{255, 255, 255, 230});
							p.Text(textBackground.x + 5.f, textBackground.y + 3.f, s, NkColor{30, 30, 30, 255});
						}
					}
				}
			}
			p.dl.PopClipRect();
			const float32 lh = p.Height();
			// (25/12, dispositions) la tête et le pied se taisent quand la disposition les écrit ailleurs
			if (!t.noHeader)
				p.Text(zone.x + 12.f, zone.y + 8.f, NkString("Volume"), t.text);
			if (!t.noFooter)
				p.Text(zone.x + 12.f, zone.y + zone.h - lh - 8.f,
						NkString::Format("%d boîtes · %d solides · acrotères %.2f m³ · glisser : tourner · molette : rapprocher",
										 static_cast<int>(e.model.boxes.Size()), static_cast<int>(e.solides), e.volumeAcrotere),
						t.softText);
		}

		// ── (27/12, lot 10) L'ÉLÉVATION D'UN MUR ────────────────────────────────────────────────────────────────────────
		// La vue de face du mur e.elev.mur du niveau montré, à plat et à l'échelle (un seul facteur pour la longueur et la
		// hauteur), regardée depuis le côté e.elev.cote. L'axe horizontal suit la caméra du volume (droite = avant × haut) :
		// l'élévation n'est pas le miroir de ce que le volume montre du même côté. On y voit les boîtes de la maquette sur ce
		// mur (la même maquette que le volume : murs, menuiseries, vitrages), le sol et le plafond du niveau, les portes et
		// fenêtres du document, les pièces derrière le mur, la longueur et la hauteur cotées, et en pointillé violet les axes des
		// fenêtres des niveaux voisins (le repère de la colonne, lot 9). Outils Porte et Fenêtre : appuyer, glisser, relâcher
		// trace une ouverture au pas de 5 cm, par les mêmes fonctions que sur la face d'un mur du volume (lot 8) : les mêmes
		// mesures (NkPlanAppMeasureTrace, calage en colonne compris), les mêmes refus, la même pose ; Échap abandonne.
		namespace {
			NkPlanAppFingerprint &ElevFingerprint() {
				static NkPlanAppFingerprint fingerprint;
				return fingerprint;
			}
		} // namespace

		const NkPlanAppFingerprint &NkPlanAppElevationFingerprint() {
			return ElevFingerprint();
		}

		bool NkPlanAppPointElevation(const NkPlanAppState &e, double u, double z, float32 &sx, float32 &sy) {
			const NkPlanAppElevation &v = e.elev;
			if (!v.open || !v.frame || v.s <= 0.0)
				return false;
			const double uu = u * 10000.0, zz = z * 10000.0;
			const double d = v.right > 0 ? uu - static_cast<double>(v.wall.de) : static_cast<double>(v.wall.a) - uu;
			sx = v.x0 + static_cast<float32>(d * v.s);
			sy = v.yFloor - static_cast<float32>(zz * v.s);
			return true;
		}

		static void DrawElevation(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppState &e, const NkPlanAppTints &t) {
			NkPlanAppFingerprint &fingerprint = ElevFingerprint();
			fingerprint.Remettre();
			Pinceau p{ui.DL(), fingerprint, ui.font};
			NkPlanAppElevation &v = e.elev;
			v.zx = zone.x, v.zy = zone.y, v.zw = zone.w, v.zh = zone.h;
			v.frame = false;
			v.aimed = false;
			v.openings = v.marks = v.dashes = v.dimensionCount = 0;
			for (nk_int32 q = 0; q < 5; ++q)
				v.dimensions[q] = 0;
			const NkColor paper{246, 245, 241, 255}, ink{40, 40, 46, 255}, soft{125, 122, 115, 255}, violet{120, 70, 180, 255};
			const NkColor dimensionTint{40, 70, 150, 255};
			p.Rect(zone, paper);
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n || v.wall.a <= v.wall.de)
				return;
			p.dl.PushClipRect(zone);
			const float32 lh = p.Height();
			const bool inside = ui.InputHits(zone);
			const float32 mx = ui.input.mousePos.x, my = ui.input.mousePos.y;
			const bool vert = v.wall.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			const nk_int64 de = v.wall.de, a = v.wall.a;
			auto label = [&](float32 x, float32 y, const NkString &s, const NkColor &c) { // centrée sur (x, y), fond blanc
				const float32 lt = p.Width(s.CStr());
				const NkRect r{x - lt * 0.5f - 3.f, y - lh * 0.5f - 1.f, lt + 6.f, lh + 2.f};
				p.Rect(r, NkColor{255, 255, 255, 230});
				p.Text(r.x + 3.f, r.y + 1.f, s, c);
			};

			// L'EN-TÊTE : le titre, et le bouton « Fermer » (un appui dessus puis le relâchement dessus ferment la vue)
			const float32 head = lh + 12.f;
			p.Rect(NkRect{zone.x, zone.y, zone.w, head}, NkColor{232, 230, 224, 255});
			const char *face = vert ? (v.dimension > 0 ? "est" : "ouest") : (v.dimension > 0 ? "nord" : "sud");
			p.Text(zone.x + 10.f, zone.y + 6.f,
					NkString("Vue de face · face ") + face + " · " + (n->shortName.Empty() ? n->name : n->shortName) + " · " + NkPlanAppMeters(a - de) + " m × " +
						NkPlanAppMeters(n->h) + " m",
					ink);
			const NkString closeLabel("Fermer");
			const float32 bw = p.Width(closeLabel.CStr()) + 18.f, bh = lh + 4.f;
			v.closeX = zone.x + zone.w - bw - 6.f, v.closeY = zone.y + 4.f, v.closeW = bw, v.closeH = bh;
			const bool onClose = inside && mx >= v.closeX && mx <= v.closeX + bw && my >= v.closeY && my <= v.closeY + bh;
			p.Rect(NkRect{v.closeX, v.closeY, bw, bh}, onClose ? NkColor{210, 205, 196, 255} : paper);
			p.Text(v.closeX + 9.f, v.closeY + 2.f, closeLabel, ink);
			if (ui.input.mouseClicked[0] && onClose)
				v.closeHeld = true;
			if (!ui.input.mouseDown[0] && v.closeHeld) {
				v.closeHeld = false;
				if (onClose) {
					p.dl.PopClipRect();
					NkPlanAppCloseElevation(e);
					e.message = "Vue de face fermée.";
					return;
				}
			}

			// LE CADRAGE : la longueur du mur et le haut dessiné (le niveau, ou une boîte de ce mur plus haute, plus 0,60 m pour la
			// chaîne de cotes et un tracé qui dépasse) tiennent dans la zone, au même facteur ; les marges portent les cotes et les noms
			const nk_int32 rank = NkPlanAppLevelRank(e);
			const nk_int64 axis2 = 2 * v.wall.pos; // demi-unités, comme les boîtes
			auto onThisWall = [&](const plan::NkPlanBox &b) {
				using G = plan::NkPlanBoxKind;
				const nk_int64 n0 = vert ? b.x0 : b.y0, n1 = vert ? b.x1 : b.y1, l0 = vert ? b.y0 : b.x0, l1 = vert ? b.y1 : b.x1;
				if (b.level != rank || n0 < axis2 - 4000 || n1 > axis2 + 4000 || l1 < 2 * (de - 3000) || l0 > 2 * (a + 3000))
					return false; // pas dans l'épaisseur de ce mur (0,20 m de part et d'autre de l'axe), ou loin de ses bouts
				return b.kind == G::NK_PlanBoxKind_Wall || b.kind == G::NK_PlanBoxKind_Low_Wall || b.kind == G::NK_PlanBoxKind_Around_Opening || b.kind == G::NK_PlanBoxKind_Joinery ||
					   b.kind == G::NK_PlanBoxKind_Glazing;
			};
			nk_int64 drawingTop = n->h;
			for (nk_size i = 0; i < e.model.boxes.Size(); ++i)
				if (onThisWall(e.model.boxes[i])) {
					const nk_int64 zt = (e.model.boxes[i].z1 + 1) / 2 - n->z;
					drawingTop = zt > drawingTop ? zt : drawingTop;
				}
			// avant l'essai 10a : v.zMax = drawingTop + 6000 et marginH = tete + 28 (les étiquettes des axes, de la hauteur du niveau
			// et du tracé logeaient dans ces 0,60 m, et se couvraient) ; maintenant trois bandes de texte au-dessus du dessin, en pixels :
			// le texte du tracé sous l'en-tête, les étiquettes des axes, « hauteur du niveau »
			v.zMax = drawingTop + 1500;
			const nk_int64 L = a - de;
			const float32 marginG = 76.f, marginD = 40.f, marginH = head + 3.f * lh + 26.f, marginB = 3.f * lh + 34.f; // marginG 64 avant l'essai 10a (« sol » y loge)
			const double aw = static_cast<double>(zone.w - marginG - marginD), ah = static_cast<double>(zone.h - marginH - marginB);
			if (aw < 40.0 || ah < 40.0) {
				p.Text(zone.x + 10.f, zone.y + head + 8.f, NkString("Vue de face : la zone est trop petite."), soft);
				p.dl.PopClipRect();
				return;
			}
			const double sL = aw / static_cast<double>(L), sZ = ah / static_cast<double>(v.zMax);
			v.s = sL < sZ ? sL : sZ;
			// la droite de l'écran est celle de la caméra du volume qui regarderait ce mur depuis ce côté : avant = -cote le long de
			// la normale, droite = avant × haut (le calcul de la caméra du volume) ; un mur vertical du plan (normale x) : u = y croît
			// vers la droite vu de l'est ; un mur horizontal (normale y) : u = x croît vers la droite vu du sud
			v.right = vert ? v.dimension : -v.dimension;
			if (NkPlanAppElevationMiroir())
				v.right = -v.right; // la contre-épreuve : l'image en miroir de celle du volume
			v.x0 = zone.x + marginG + static_cast<float32>((aw - static_cast<double>(L) * v.s) * 0.5);
			v.yFloor = zone.y + marginH + static_cast<float32>((ah + static_cast<double>(v.zMax) * v.s) * 0.5);
			v.frame = true;
			auto X = [&](double u) { return v.x0 + static_cast<float32>((v.right > 0 ? u - static_cast<double>(de) : static_cast<double>(a) - u) * v.s); };
			auto Y = [&](double z) { return v.yFloor - static_cast<float32>(z * v.s); };
			auto toU = [&](float32 x) {
				const double d = static_cast<double>(x - v.x0) / v.s;
				const double u = v.right > 0 ? static_cast<double>(de) + d : static_cast<double>(a) - d;
				return plan::NkPlanRound(u / static_cast<double>(NK_PLAN_APP_WALL_STEP)) * NK_PLAN_APP_WALL_STEP;
			};
			auto toZ = [&](float32 y) { return plan::NkPlanRound(static_cast<double>(v.yFloor - y) / v.s / static_cast<double>(NK_PLAN_APP_WALL_STEP)) * NK_PLAN_APP_WALL_STEP; };

			// LA SOURIS (outils Porte et Fenêtre) : l'appui sur le dessin commence le rectangle, le glisser le tient, le relâchement le
			// pose par NkPlanAppAddTracedOpening (les règles du lot 8 : trop petit, mord, sort du niveau, mur intérieur...)
			const bool door = e.tool == NkPlanAppTool::NK_PlanAppTool_Door;
			const bool openingTool = door || e.tool == NkPlanAppTool::NK_PlanAppTool_Window;
			const bool onDrawing = inside && my > zone.y + head && !onClose;
			if (!openingTool)
				v.trace = false;
			if (openingTool && ui.input.mouseClicked[0] && onDrawing && !v.trace) {
				v.trace = true;
				v.u0 = v.u1 = toU(mx);
				v.z0 = v.z1 = toZ(my);
			}
			if (v.trace) {
				v.u1 = toU(mx);
				v.z1 = toZ(my);
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					v.trace = false;
					e.message = "Tracé abandonné.";
				} else if (!ui.input.mouseDown[0]) {
					v.trace = false;
					nk_int64 center = 0, width = 0, sill = 0, height = 0;
					NkPlanAppColumn col;
					NkPlanAppMeasureTrace(e, door, v.wall.orientation, v.wall.pos, v.u0, v.z0, v.u1, v.z1, center, width, sill, height, &col);
					NkString reason;
					if (NkPlanAppTraceTooSmall(door, width, height))
						e.message = "Tracé trop petit : rien n'est posé (appuyer sur le mur, glisser, relâcher).";
					else if (!NkPlanAppAddTracedOpening(e, door, v.wall.orientation, v.wall.pos, center, width, sill, height, &reason))
						e.message = reason.Empty() ? NkString("Refusé.") : reason;
				}
			}
			n = NkPlanAppLevel(e); // le document a pu changer : pas de pointeur de niveau gardé au-delà d'une pose
			if (!n) {
				p.dl.PopClipRect();
				return;
			}
			v.aimed = openingTool && !v.trace && onDrawing;
			if (v.aimed) {
				v.aimedU = toU(mx);
				v.aimedZ = toZ(my);
			}
			// le rectangle tenu, mesuré comme il serait posé (le centre calé en colonne pour une fenêtre), et jugé
			nk_int64 tCenter = 0, tWidth = 0, tSill = 0, tHeight = 0;
			bool tSmall = true;
			v.allowed = false;
			v.refusal = NkString();
			v.column = NkPlanAppColumn();
			if (v.trace) {
				NkPlanAppMeasureTrace(e, door, v.wall.orientation, v.wall.pos, v.u0, v.z0, v.u1, v.z1, tCenter, tWidth, tSill, tHeight, &v.column);
				tSmall = NkPlanAppTraceTooSmall(door, tWidth, tHeight);
				v.allowed = !tSmall && NkPlanAppTracedOpeningAllowed(e, door, v.wall.orientation, v.wall.pos, tCenter, tWidth, tSill, tHeight, &v.refusal);
			}

			// LES BOÎTES DE CE MUR, celles de la maquette (le volume dessine les mêmes) : les murs, puis les menuiseries, puis les vitrages
			const NkColor wallTint{222, 216, 204, 255}, wallEdge{150, 140, 125, 255}, joineryTint{105, 92, 80, 255}, glassTint{176, 206, 228, 255};
			for (nk_int32 pass = 0; pass < 3; ++pass)
				for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.model.boxes[i];
					if (!onThisWall(b))
						continue;
					const nk_int32 kind = b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing ? 2 : (b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery ? 1 : 0);
					if (kind != pass)
						continue;
					const double l0 = static_cast<double>(vert ? b.y0 : b.x0) * 0.5, l1 = static_cast<double>(vert ? b.y1 : b.x1) * 0.5;
					const double z0 = static_cast<double>(b.z0) * 0.5 - static_cast<double>(n->z), z1 = static_cast<double>(b.z1) * 0.5 - static_cast<double>(n->z);
					float32 xa = X(l0), xb = X(l1);
					if (xa > xb) {
						const float32 w = xa;
						xa = xb;
						xb = w;
					}
					p.Rect(NkRect{xa, Y(z1), xb - xa, Y(z0) - Y(z1)}, pass == 0 ? wallTint : (pass == 1 ? joineryTint : glassTint));
					if (pass == 0) {
						const NkVec2 q4[4] = {NkVec2{xa, Y(z0)}, NkVec2{xb, Y(z0)}, NkVec2{xb, Y(z1)}, NkVec2{xa, Y(z1)}};
						p.Contour(q4, 4, wallEdge, 1.f);
					}
				}

			// LE SOL (trait épais, hachures dessous, son altitude) et LE PLAFOND du niveau (tirets, sa hauteur)
			const float32 xDe = X(static_cast<double>(de)), xA = X(static_cast<double>(a));
			const float32 xG = xDe < xA ? xDe : xA, xD = xDe < xA ? xA : xDe;
			const float32 overflows = static_cast<float32>(5000.0 * v.s);
			p.Stroke(NkVec2{xG - overflows, v.yFloor}, NkVec2{xD + overflows, v.yFloor}, ink, 2.5f);
			for (float32 x = xG - overflows + 8.f; x <= xD + overflows; x += 12.f)
				p.Stroke(NkVec2{x, v.yFloor + 1.f}, NkVec2{x - 7.f, v.yFloor + 8.f}, soft, 1.f);
			// les étiquettes que le texte du tracé ne doit pas couvrir (essai 10a, elevation_trace.png : il couvrait « axe : Rez »
			// et « hauteur du niveau »)
			NkRect avoided[12];
			nk_int32 nAvoided = 0;
			const float32 yCeiling = Y(static_cast<double>(n->h));
			for (float32 x = xG; x < xD; x += 14.f)
				p.Stroke(NkVec2{x, yCeiling}, NkVec2{(x + 8.f < xD ? x + 8.f : xD), yCeiling}, soft, 1.f);
			// « hauteur du niveau » s'écrit après les axes des étages voisins, à une place qu'ils laissent libre (essai 10a,
			// elevation_volume.png : « axe : Étage » le couvrait) ; « sol » dans la marge gauche, avant le bout du mur : les noms des
			// pièces ne le touchent plus (essai 10a : « sol 0,00 mRangement », à zone.x + 6)
			const NkString sCeiling = NkString("hauteur du niveau ") + NkPlanAppMeters(n->h) + " m";
			p.Text(xG - 4.f, v.yFloor + 10.f, NkString("sol ") + NkPlanAppMeters(n->z) + " m", soft, 2);
			// la hauteur du niveau, cotée à gauche ; la longueur du mur, cotée sous les noms des pièces
			{
				const float32 xh = xG - 26.f, y0 = v.yFloor, y1 = yCeiling;
				p.Stroke(NkVec2{xh, y0}, NkVec2{xh, y1}, dimensionTint, 1.2f);
				p.Stroke(NkVec2{xh - 4.f, y0}, NkVec2{xh + 4.f, y0}, dimensionTint, 1.2f);
				p.Stroke(NkVec2{xh - 4.f, y1}, NkVec2{xh + 4.f, y1}, dimensionTint, 1.2f);
				label(xh, (y0 + y1) * 0.5f, NkPlanAppMeters(n->h), dimensionTint);
				const float32 yl = v.yFloor + lh + 24.f;
				p.Stroke(NkVec2{xG, yl}, NkVec2{xD, yl}, dimensionTint, 1.2f);
				p.Stroke(NkVec2{xG, yl - 4.f}, NkVec2{xG, yl + 4.f}, dimensionTint, 1.2f);
				p.Stroke(NkVec2{xD, yl - 4.f}, NkVec2{xD, yl + 4.f}, dimensionTint, 1.2f);
				label((xG + xD) * 0.5f, yl, NkPlanAppMeters(L), dimensionTint);
			}
			// les pièces DERRIÈRE le mur (celles qu'il borde du côté opposé au regard), leurs noms sous le sol, un trait à leurs bouts
			{
				const bool topEdge = v.dimension > 0; // regardé depuis les grandes coordonnées : la pièce est du côté des petites (son bord haut)
				for (nk_size i = 0; i < n->rooms.Size(); ++i)
					for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
						const plan::NkPlanRect &r = n->rooms[i].rects[k];
						const nk_int64 lp = vert ? (topEdge ? r.x1 : r.x0) : (topEdge ? r.y1 : r.y0);
						if (lp != v.wall.pos)
							continue;
						const nk_int64 r0 = (vert ? r.y0 : r.x0) > de ? (vert ? r.y0 : r.x0) : de, r1 = (vert ? r.y1 : r.x1) < a ? (vert ? r.y1 : r.x1) : a;
						if (r1 <= r0)
							continue;
						const float32 x0 = X(static_cast<double>(r0)), x1 = X(static_cast<double>(r1));
						p.Stroke(NkVec2{x0, v.yFloor}, NkVec2{x0, v.yFloor + 7.f}, soft, 1.f);
						p.Stroke(NkVec2{x1, v.yFloor}, NkVec2{x1, v.yFloor + 7.f}, soft, 1.f);
						const plan::NkPlanRoom &q = n->rooms[i];
						const NkString name = q.name.Empty() ? q.id : q.name;
						const float32 place = x1 > x0 ? x1 - x0 : x0 - x1;
						if (p.Width(name.CStr()) + 6.f < place)
							p.Text((x0 + x1) * 0.5f, v.yFloor + 10.f, name, soft, 1);
					}
			}

			// LES PORTES ET FENÊTRES DU DOCUMENT sur ce mur (posées au plan, tracées sur le volume ou ici) : leur contour et leurs mesures
			auto opening = [&](bool isDoor, nk_int64 center, nk_int64 width, nk_int64 z0, nk_int64 z1) {
				const nk_int64 u0 = center - width / 2, u1 = center + width / 2;
				float32 xa = X(static_cast<double>(u0)), xb = X(static_cast<double>(u1));
				if (xa > xb) {
					const float32 w = xa;
					xa = xb;
					xb = w;
				}
				const NkVec2 q4[4] = {NkVec2{xa, Y(static_cast<double>(z0))}, NkVec2{xb, Y(static_cast<double>(z0))}, NkVec2{xb, Y(static_cast<double>(z1))},
									  NkVec2{xa, Y(static_cast<double>(z1))}};
				p.Contour(q4, 4, ink, 1.5f);
				const NkString s = NkPlanAppMeters(width) + " × " + NkPlanAppMeters(z1 - z0);
				if (p.Width(s.CStr()) + 6.f < xb - xa)
					p.Text((xa + xb) * 0.5f, Y(static_cast<double>(z1)) + 3.f, s, ink, 1);
				if (v.openings < NK_PLAN_APP_ELEV_OPENINGS_MAX) {
					NkPlanAppOpeningElev &d = v.drawn[static_cast<nk_size>(v.openings)];
					d.door = isDoor;
					d.u0 = u0, d.u1 = u1, d.z0 = z0, d.z1 = z1;
				}
				++v.openings;
			};
			for (nk_size i = 0; i < n->doors.Size(); ++i) {
				const plan::NkPlanDoor &q = n->doors[i];
				if (q.orientation == v.wall.orientation && q.pos == v.wall.pos && q.center >= de && q.center <= a)
					opening(true, q.center, q.width, 0, plan::NK_PLAN_DOOR_HEIGHT);
			}
			for (nk_size i = 0; i < n->windows.Size(); ++i) {
				const plan::NkPlanWindow &q = n->windows[i];
				if (q.orientation == v.wall.orientation && q.pos == v.wall.pos && q.center >= de && q.center <= a)
					opening(false, q.center, q.width, q.sill, q.sill + q.height);
			}

			// LE REPÈRE DE LA COLONNE (lot 9) : l'axe de chaque fenêtre des niveaux voisins sur cette ligne, en pointillé violet sur
			// toute la hauteur dessinée, « axe : <niveau> » en haut ; celui sur lequel le tracé se cale, plus épais (ses tirets comptés)
			{
				nk_int32 below = -1, above = -1;
				NkPlanAppNeighborLevels(e, below, above);
				const plan::NkPlanBuilding &bldg = e.doc.buildings[static_cast<nk_size>(e.building)];
				const nk_int32 neighbors[2] = {below, above};
				// le bas des étiquettes des axes : au-dessus du dessin ET de « hauteur du niveau » (avant l'essai 10a :
				// Y(zMax) + lh + 2, dans le dessin, sur la hauteur du niveau)
				const float32 yDrawing = Y(static_cast<double>(v.zMax)), yCeilingText = yCeiling - lh - 6.f;
				const float32 yTop = (yCeilingText < yDrawing ? yCeilingText : yDrawing) - 1.f;
				for (nk_int32 w = 0; w < 2; ++w) {
					if (neighbors[w] < 0)
						continue;
					const plan::NkPlanLevel &nv = bldg.levels[static_cast<nk_size>(neighbors[w])];
					for (nk_size i = 0; i < nv.windows.Size(); ++i) {
						const plan::NkPlanWindow &f = nv.windows[i];
						const nk_int64 dl = f.pos > v.wall.pos ? f.pos - v.wall.pos : v.wall.pos - f.pos;
						if (f.orientation != v.wall.orientation || dl > NK_PLAN_APP_COLUMN_LINE || f.center < de || f.center > a)
							continue;
						const bool snapped = v.trace && v.column.found && v.column.level == neighbors[w] && v.column.window == i;
						const float32 x = X(static_cast<double>(f.center));
						nk_int32 dashes = 0;
						for (float32 y = yTop; y < v.yFloor; y += 12.f) {
							p.Stroke(NkVec2{x, y}, NkVec2{x, (y + 6.f < v.yFloor ? y + 6.f : v.yFloor)}, violet, snapped ? 2.5f : 1.2f);
							++dashes;
						}
						if (snapped)
							v.dashes += dashes;
						const NkString ea = NkString(snapped ? "calée sur l'axe : " : "axe : ") + nv.shortName;
						const float32 ya = yTop - lh * 0.5f - 1.f;
						label(x, ya, ea, violet);
						if (nAvoided < 12) {
							const float32 la = p.Width(ea.CStr());
							avoided[nAvoided++] = NkRect{x - la * 0.5f - 3.f, ya - lh * 0.5f - 1.f, la + 6.f, lh + 2.f};
						}
						++v.marks;
					}
				}
			}

			// la hauteur du niveau, écrite au plafond : au bout droit, sinon au bout gauche, sinon sous le plafond ; jamais sous
			// l'étiquette d'un axe
			{
				const float32 ls = p.Width(sCeiling.CStr());
				const NkRect tries[3] = {NkRect{xD - ls - 2.f, yCeiling - lh - 3.f, ls + 4.f, lh + 2.f}, NkRect{xG - 2.f, yCeiling - lh - 3.f, ls + 4.f, lh + 2.f},
										  NkRect{xD - ls - 2.f, yCeiling + 2.f, ls + 4.f, lh + 2.f}};
				nk_int32 choice = 0;
				for (nk_int32 ci = 0; ci < 3; ++ci) {
					bool free = true;
					for (nk_int32 k = 0; k < nAvoided && free; ++k) {
						const NkRect &re = avoided[k];
						free = !(tries[ci].x < re.x + re.w && tries[ci].x + tries[ci].w > re.x && tries[ci].y < re.y + re.h && tries[ci].y + tries[ci].h > re.y);
					}
					if (free) {
						choice = ci;
						break;
					}
				}
				// sur le fond du papier : les pointillés des axes passent dessous (banc 10, elevation_volume.bmp : « ha|uteur »)
				p.Rect(tries[choice], paper);
				p.Text(tries[choice].x + 2.f, tries[choice].y + 1.f, sCeiling, soft);
				if (nAvoided < 12)
					avoided[nAvoided++] = tries[choice];
			}

			// LE RECTANGLE TENU : vert s'il serait posé, rouge sinon (le refus écrit), et ses cotes en direct : jusqu'aux deux bouts du
			// mur et la largeur (une chaîne 0,30 m au-dessus), l'allège et la hauteur (0,30 m à droite à l'écran)
			if (v.trace) {
				const nk_int64 u0 = tCenter - tWidth / 2, u1 = tCenter + tWidth / 2, z0 = tSill, z1 = tSill + tHeight;
				const NkColor cr = v.allowed ? NkColor{34, 139, 84, 255} : NkColor{196, 64, 52, 255};
				const NkVec2 q4[4] = {NkVec2{X(static_cast<double>(u0)), Y(static_cast<double>(z0))}, NkVec2{X(static_cast<double>(u1)), Y(static_cast<double>(z0))},
									  NkVec2{X(static_cast<double>(u1)), Y(static_cast<double>(z1))}, NkVec2{X(static_cast<double>(u0)), Y(static_cast<double>(z1))}};
				p.Poly(q4, 4, NkColor{cr.r, cr.g, cr.b, 70});
				p.Contour(q4, 4, cr, 2.5f);
				if (!NkPlanAppElevationDimensionsMissing()) {
					auto dimension = [&](float32 ax, float32 ay, float32 bx, float32 by, nk_int64 value, nk_int32 sideRank) {
						if (value <= 0)
							return;
						const float32 lx = bx - ax, ly = by - ay, ll = math::NkSqrt(lx * lx + ly * ly);
						if (ll < 1.f)
							return;
						const float32 nx = -ly / ll * 4.f, ny = lx / ll * 4.f;
						p.Stroke(NkVec2{ax, ay}, NkVec2{bx, by}, dimensionTint, 1.5f);
						p.Stroke(NkVec2{ax - nx, ay - ny}, NkVec2{ax + nx, ay + ny}, dimensionTint, 1.5f);
						p.Stroke(NkVec2{bx - nx, by - ny}, NkVec2{bx + nx, by + ny}, dimensionTint, 1.5f);
						label((ax + bx) * 0.5f, (ay + by) * 0.5f, NkPlanAppMeters(value), dimensionTint);
						v.dimensions[sideRank] = value;
						++v.dimensionCount;
					};
					const float32 yc = Y(static_cast<double>(z1 + 3000));
					dimension(xDe, yc, X(static_cast<double>(u0)), yc, u0 - de, 0);
					dimension(X(static_cast<double>(u1)), yc, xA, yc, a - u1, 1);
					const float32 xc = X(static_cast<double>(v.right > 0 ? u1 + 3000 : u0 - 3000)); // à droite du rectangle, à l'écran
					if (!door)
						dimension(xc, v.yFloor, xc, Y(static_cast<double>(z0)), z0, 2);
					dimension(X(static_cast<double>(u0)), yc, X(static_cast<double>(u1)), yc, tWidth, 3);
					dimension(xc, Y(static_cast<double>(z0)), xc, Y(static_cast<double>(z1)), tHeight, 4);
				}
				NkString s;
				if (tSmall)
					s = "Tracé trop petit : glisser sur le mur";
				else if (!v.allowed)
					s = v.refusal;
				else if (door)
					s = NkString("Porte ") + NkPlanAppMeters(tWidth) + " m × " + NkPlanAppMeters(tHeight) + " m : relâcher pour la poser";
				else
					s = NkString("Fenêtre ") + NkPlanAppMeters(tWidth) + " m × " + NkPlanAppMeters(tHeight) + " m, allège " + NkPlanAppMeters(tSill) +
						" m : relâcher pour la poser";
				const float32 lt = p.Width(s.CStr());
				const float32 gx = q4[0].x < q4[1].x ? q4[0].x : q4[1].x;
				const float32 tx = gx + lt + 14.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : (gx < zone.x + 4.f ? zone.x + 4.f : gx);
				const float32 ty0 = Y(static_cast<double>(z1 + 3000)) - lh - 16.f;
				float32 ty = ty0 < zone.y + head + 2.f ? zone.y + head + 2.f : ty0;
				// sur une étiquette (l'axe d'un étage voisin, la hauteur du niveau) : dans la bande sous l'en-tête, au-dessus de tout
				// le dessin (marginH y garde sa bande)
				for (nk_int32 k = 0; k < nAvoided; ++k) {
					const NkRect &re = avoided[k];
					if (tx < re.x + re.w && tx + lt + 10.f > re.x && ty < re.y + re.h && ty + lh + 6.f > re.y) {
						ty = zone.y + head + 2.f;
						break;
					}
				}
				const NkRect textBackground{tx, ty, lt + 10.f, lh + 6.f};
				p.Rect(textBackground, NkColor{255, 255, 255, 235});
				p.Text(textBackground.x + 5.f, textBackground.y + 3.f, s, v.allowed ? NkColor{30, 30, 30, 255} : cr);
			} else if (v.aimed) {
				// sous la souris : une croix, et où elle est (depuis le bout gauche du mur à l'écran, au-dessus du sol)
				const float32 cx = X(static_cast<double>(v.aimedU)), cy = Y(static_cast<double>(v.aimedZ));
				p.Stroke(NkVec2{cx - 7.f, cy}, NkVec2{cx + 7.f, cy}, t.accent, 2.f);
				p.Stroke(NkVec2{cx, cy - 7.f}, NkVec2{cx, cy + 7.f}, t.accent, 2.f);
				const nk_int64 fromLeft = v.right > 0 ? v.aimedU - de : a - v.aimedU;
				const NkString s = NkString(door ? "Porte" : "Fenêtre") + " : appuyer puis glisser (à " + NkPlanAppMeters(fromLeft) + " m du bout gauche, " +
								   NkPlanAppMeters(v.aimedZ) + " m du sol)";
				const float32 lt = p.Width(s.CStr());
				const float32 tx = cx + 12.f + lt + 10.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : cx + 12.f;
				const NkRect textBackground{tx, cy - lh - 16.f, lt + 10.f, lh + 6.f};
				p.Rect(textBackground, NkColor{255, 255, 255, 235});
				p.Text(textBackground.x + 5.f, textBackground.y + 3.f, s, NkColor{30, 30, 30, 255});
			}

			// LE PIED : ce que font les outils ici, et un mètre à l'échelle
			{
				// (essai 10a, elevation_trace.png : l'aide longue passait sous le mètre) la forme courte quand la longue n'a pas la place
				const float32 m1 = static_cast<float32>(10000.0 * v.s), xb = zone.x + zone.w - 16.f, yb = zone.y + zone.h - 10.f;
				const float32 helpSpace = xb - m1 - 14.f - (zone.x + 10.f);
				NkString help = openingTool ? NkString("Glisser trace l'ouverture (pas de 5 cm) · Échap abandonne · Ctrl+Z annule")
											 : NkString("Outils Porte ou Fenêtre : appuyer et glisser sur le mur pour tracer");
				if (p.Width(help.CStr()) > helpSpace)
					help = openingTool ? NkString("Glisser : tracer (5 cm) · Échap · Ctrl+Z") : NkString("Porte ou Fenêtre : glisser sur le mur");
				if (p.Width(help.CStr()) <= helpSpace)
					p.Text(zone.x + 10.f, zone.y + zone.h - lh - 6.f, help, soft);
				p.Stroke(NkVec2{xb - m1, yb}, NkVec2{xb, yb}, ink, 2.f);
				p.Stroke(NkVec2{xb - m1, yb - 4.f}, NkVec2{xb - m1, yb + 1.f}, ink, 1.5f);
				p.Stroke(NkVec2{xb, yb - 4.f}, NkVec2{xb, yb + 1.f}, ink, 1.5f);
				p.Text(xb - m1 * 0.5f, yb - lh - 4.f, NkString("1 m"), ink, 1);
			}
			p.dl.PopClipRect();
		}

	} // namespace planapp
} // namespace nkentseu
