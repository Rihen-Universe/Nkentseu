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

		NkString NkPlanAppMetres(nk_int64 unites) {
			// au centimètre le plus proche (une unité = 0,1 mm : 100 unités par centimètre)
			const bool neg = unites < 0;
			const nk_int64 a = neg ? -unites : unites;
			const nk_int64 cm = (a + 50) / 100;
			return NkString::Format("%s%lld,%02lld", neg ? "-" : "", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
		}

		namespace {

			// ── le pinceau : la liste de dessin, et l'empreinte de tout ce qui y passe ──────────────────────────────
			struct Pinceau {
					nkgui::NkGuiDrawList &dl;
					NkPlanAppEmpreinte &emp;
					const nkgui::NkGuiFont *police;

					void Teinte(const NkColor &c) {
						emp.Octet(c.r);
						emp.Octet(c.g);
						emp.Octet(c.b);
						emp.Octet(c.a);
					}
					void Rect(const NkRect &r, const NkColor &c) {
						dl.AddRectFilled(r, c);
						++emp.primitives;
						emp.Reel(r.x);
						emp.Reel(r.y);
						emp.Reel(r.w);
						emp.Reel(r.h);
						Teinte(c);
					}
					void Poly(const NkVec2 *p, nk_int32 n, const NkColor &c) {
						if (n < 3)
							return;
						dl.AddConvexPolyFilled(p, n, c);
						++emp.primitives;
						for (nk_int32 i = 0; i < n; ++i) {
							emp.Reel(p[i].x);
							emp.Reel(p[i].y);
						}
						Teinte(c);
					}
					void Contour(const NkVec2 *p, nk_int32 n, const NkColor &c, float32 ep) {
						if (n < 2)
							return;
						dl.AddPolyline(p, n, c, ep, true);
						++emp.primitives;
						for (nk_int32 i = 0; i < n; ++i) {
							emp.Reel(p[i].x);
							emp.Reel(p[i].y);
						}
						Teinte(c);
					}
					void Trait(const NkVec2 &a, const NkVec2 &b, const NkColor &c, float32 ep) {
						dl.AddLine(a, b, c, ep);
						++emp.primitives;
						emp.Reel(a.x);
						emp.Reel(a.y);
						emp.Reel(b.x);
						emp.Reel(b.y);
						Teinte(c);
					}
					float32 Largeur(const char *s) const {
						return (police && police->Valid()) ? police->MeasureWidth(s) : 0.f;
					}
					float32 Hauteur() const {
						return (police && police->Valid()) ? police->LineHeight() : 14.f;
					}
					/// Un texte ; (x, y) : le haut, à gauche (alignement 0), au milieu (1) ou à droite (2).
					void Texte(float32 x, float32 y, const NkString &s, const NkColor &c, int alignement = 0) {
						if (!police || !police->Valid() || s.Empty())
							return;
						const float32 w = police->MeasureWidth(s.CStr());
						const float32 x0 = alignement == 1 ? x - w * 0.5f : (alignement == 2 ? x - w : x);
						dl.AddText(police->Face(), police->TexId(), NkVec2{x0, y + police->Ascent()}, s.CStr(), c);
						++emp.primitives;
						emp.Reel(x0);
						emp.Reel(y);
						emp.Texte(s.CStr());
						Teinte(c);
					}
					/// Un texte qui monte (lu de bas en haut), centré sur (x, y), sa ligne de pied à x.
					void TexteMontant(float32 x, float32 y, const NkString &s, const NkColor &c) {
						if (!police || !police->Valid() || s.Empty())
							return;
						const float32 w = police->MeasureWidth(s.CStr());
						const NkVec2 pied{x, y + w * 0.5f};
						dl.AddTextRotated(police->Face(), police->TexId(), pied, s.CStr(), c, -90.f, pied);
						++emp.primitives;
						emp.Reel(pied.x);
						emp.Reel(pied.y);
						emp.Texte(s.CStr());
						Teinte(c);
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
			NkColor TeintePiece(const NkString &type, bool ouverte) {
				if (ouverte)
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
			NkColor TeinteGenre(plan::NkPlanBoxKind g) {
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

			bool EstMur(plan::NkPlanBoxKind g) {
				return g == plan::NkPlanBoxKind::NK_PlanBoxKind_Wall || g == plan::NkPlanBoxKind::NK_PlanBoxKind_Low_Wall || g == plan::NkPlanBoxKind::NK_PlanBoxKind_Around_Opening ||
					   g == plan::NkPlanBoxKind::NK_PlanBoxKind_Column;
			}

			void TrierUniques(NkVector<nk_int64> &v) {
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
			void Section(const plan::NkPlanSolid &s, nk_int64 coupe, NkVector<NkVec2> &sortie) {
				sortie.Clear();
				NkVector<double> px, py;
				for (nk_size i = 0; i < s.faces.Size();) {
					const nk_int32 n = s.faces[i];
					for (nk_int32 k = 0; k < n; ++k) {
						const plan::NkPlanVertex3 &a = s.vertices[static_cast<nk_size>(s.faces[i + 1 + static_cast<nk_size>(k)])];
						const plan::NkPlanVertex3 &b = s.vertices[static_cast<nk_size>(s.faces[i + 1 + static_cast<nk_size>((k + 1) % n)])];
						if ((a.z < coupe) != (b.z < coupe)) {
							const double t = static_cast<double>(coupe - a.z) / static_cast<double>(b.z - a.z);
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
				auto tourne = [&](nk_size o, nk_size a, nk_size b) {
					return (px[a] - px[o]) * (py[b] - py[o]) - (py[a] - py[o]) * (px[b] - px[o]);
				};
				for (nk_size i = 0; i < n; ++i) {
					while (k >= 2 && tourne(h[k - 2], h[k - 1], i) <= 0.0)
						--k;
					h[k++] = i;
				}
				for (nk_size i = n - 1, t = k + 1; i-- > 0;) {
					while (k >= t && tourne(h[k - 2], h[k - 1], i) <= 0.0)
						--k;
					h[k++] = i;
				}
				for (nk_size i = 0; i + 1 < k; ++i)
					sortie.PushBack(NkVec2{static_cast<float32>(px[h[i]]), static_cast<float32>(py[h[i]])});
			}

			/// Une chaîne de cotes horizontale (à l'ordonnée écran « y ») ou verticale (à l'abscisse « x »), entre des
			/// positions en demi-unités ; « P » mène du plan à l'écran.
			template <class Projeter>
			void Chaine(Pinceau &p, const NkVector<nk_int64> &pos, bool horizontale, float32 ligne, Projeter P, const NkColor &c,
						NkVector<NkRect> &textes) { // (26/12, lot 5) « textes » : la place de chaque cote écrite
				if (pos.Size() < 2)
					return;
				const float32 tic = 4.f;
				const NkVec2 a = horizontale ? NkVec2{P(static_cast<double>(pos[0]), 0.0).x, ligne} : NkVec2{ligne, P(0.0, static_cast<double>(pos[0])).y};
				const NkVec2 z = horizontale ? NkVec2{P(static_cast<double>(pos[pos.Size() - 1]), 0.0).x, ligne}
											 : NkVec2{ligne, P(0.0, static_cast<double>(pos[pos.Size() - 1])).y};
				p.Trait(a, z, c, 1.f);
				for (nk_size i = 0; i < pos.Size(); ++i) {
					const NkVec2 m = horizontale ? NkVec2{P(static_cast<double>(pos[i]), 0.0).x, ligne} : NkVec2{ligne, P(0.0, static_cast<double>(pos[i])).y};
					p.Trait(NkVec2{m.x - tic, m.y + tic}, NkVec2{m.x + tic, m.y - tic}, c, 1.2f); // le tic à 45°
					if (i + 1 >= pos.Size())
						continue;
					const NkVec2 n = horizontale ? NkVec2{P(static_cast<double>(pos[i + 1]), 0.0).x, ligne}
												 : NkVec2{ligne, P(0.0, static_cast<double>(pos[i + 1])).y};
					const NkString txt = NkPlanAppMetres((pos[i + 1] - pos[i]) / 2);
					const float32 place = horizontale ? (n.x - m.x) : (m.y - n.y);
					if (place < p.Largeur(txt.CStr()) + 6.f)
						continue; // trop serré à cette échelle : la cote d'ensemble la dit
					const float32 lt = p.Largeur(txt.CStr()), lh = p.Hauteur();
					if (horizontale) {
						p.Texte((m.x + n.x) * 0.5f, ligne - p.Hauteur() - 1.f, txt, c, 1);
						textes.PushBack(NkRect{(m.x + n.x) * 0.5f - lt * 0.5f, ligne - lh - 1.f, lt, lh});
					} else {
						p.TexteMontant(ligne - 3.f, (m.y + n.y) * 0.5f, txt, c);
						textes.PushBack(NkRect{ligne - 3.f - lh, (m.y + n.y) * 0.5f - lt * 0.5f, lh, lt});
					}
				}
			}

			// ── LE NIVEAU ────────────────────────────────────────────────────────────────────────────────────────
			void DessinerNiveau(Pinceau &p, const NkRect &z, NkPlanAppEtat &e, const NkPlanAppTeintes &t) {
				const NkColor papier{246, 245, 241, 255}, encre{40, 40, 40, 255}, doux{110, 110, 110, 255}, cote{60, 72, 92, 255};
				p.Rect(z, papier);
				const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
				const nk_int32 rang = NkPlanAppRangNiveau(e);
				if (!n) {
					p.Texte(z.x + z.w * 0.5f, z.y + z.h * 0.5f, NkString("Aucun niveau : ouvrez un plan (.nkplan)"), doux, 1);
					return;
				}
				// l'étendue (demi-unités) : les pièces, les salles au nu extérieur, les murs du niveau
				bool premier = true;
				nk_int64 X0 = 0, X1 = 0, Y0 = 0, Y1 = 0;
				auto etendre = [&](nk_int64 x, nk_int64 y) {
					if (premier) {
						X0 = X1 = x;
						Y0 = Y1 = y;
						premier = false;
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
						etendre(2 * r.x0, 2 * r.y0);
						etendre(2 * r.x1, 2 * r.y1);
					}
				NkVector<NkVector<plan::NkPlanPoint>> salles; // leur sol (nu intérieur), pour la teinte
				NkVector<nk_size> sallesRang;
				for (nk_size i = 0; i < n->shapes.Size(); ++i) {
					const plan::NkPlanShape &fo = n->shapes[i];
					if (fo.kind != plan::NkPlanShapeKind::NK_PlanShapeKind_Round_Hall && fo.kind != plan::NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
						continue;
					NkVector<plan::NkPlanPoint> c;
					plan::NkPlanShapeOutline(fo, -plan::NkPlanShapeThickness(e.doc, fo), c);
					for (nk_size k = 0; k < c.Size(); ++k)
						etendre(c[k].x, c[k].y);
					NkVector<plan::NkPlanPoint> sol;
					plan::NkPlanShapeFloor(e.doc, fo, sol);
					salles.PushBack(sol);
					sallesRang.PushBack(i);
				}
				for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.maquette.boxes[i];
					if (b.level == rang && EstMur(b.kind)) {
						etendre(b.x0, b.y0);
						etendre(b.x1, b.y1);
					}
				}
				if (premier || X1 <= X0 || Y1 <= Y0) {
					p.Texte(z.x + z.w * 0.5f, z.y + z.h * 0.5f, NkString("Ce niveau est vide"), doux, 1);
					return;
				}
				// la mise à l'échelle : le niveau entier dans la zone, marges pour les cotes, puis le zoom et le déplacement
				// (25/12, dispositions) sans tête ni pied (la disposition les écrit ailleurs), la feuille les rend au plan.
				// Avant : const float32 marge = 64.f, tete = 46.f, pied = 30.f;
				// Puis : tete = t.sansTete ? 0.f : 46.f, pied = t.sansPied ? 0.f : 30.f (sans les retraits des cartes) ;
				// lw = z.w - 2.f * marge et cx = z.x + z.w * 0.5f + e.panX (sans retrait à gauche)
				const float32 marge = 64.f, tete = (t.sansTete ? 0.f : 46.f) + t.retraitHaut, pied = (t.sansPied ? 0.f : 30.f) + t.retraitBas;
				const float32 lw = z.w - 2.f * marge - t.retraitGauche, lh = z.h - 2.f * marge - tete - pied;
				if (lw < 20.f || lh < 20.f)
					return;
				const double sx = static_cast<double>(lw) / static_cast<double>(X1 - X0), sy = static_cast<double>(lh) / static_cast<double>(Y1 - Y0);
				// (25/12, dispositions) Avant : s = (sx < sy ? sx : sy) * e.zoom2D (l'ampleur vaut 1 par défaut)
				const double s = (sx < sy ? sx : sy) * static_cast<double>(e.zoom2D) * static_cast<double>(t.ampleur);
				const double cx = static_cast<double>(z.x + t.retraitGauche + (z.w - t.retraitGauche) * 0.5f + e.panX), cy = static_cast<double>(z.y + tete + (z.h - tete - pied) * 0.5f + e.panY);
				const double mx = static_cast<double>(X0 + X1) * 0.5, my = static_cast<double>(Y0 + Y1) * 0.5;
				auto P = [=](double xd, double yd) {
					return NkVec2{static_cast<float32>(cx + (xd - mx) * s), static_cast<float32>(cy - (yd - my) * s)};
				};
				// (24/12) le cadrage, gardé pour la souris et la sonde de l'image suivante (la même formule que P)
				e.cadrage.valide = true;
				e.cadrage.s = s;
				e.cadrage.cx = cx;
				e.cadrage.cy = cy;
				e.cadrage.mx = mx;
				e.cadrage.my = my;
				// (25/12, dispositions) la grille d'un mètre (20 000 demi-unités), plus marquée tous les 5 m, sous les sols
				if (t.grille && s > 0.0) {
					const double m = 20000.0;
					const double xa = mx + (static_cast<double>(z.x) - cx) / s, xb = mx + (static_cast<double>(z.x + z.w) - cx) / s;
					const double yb = my + (cy - static_cast<double>(z.y)) / s, ya = my + (cy - static_cast<double>(z.y + z.h)) / s;
					const nk_int64 ka = static_cast<nk_int64>(xa / m) - 1, kb = static_cast<nk_int64>(xb / m) + 1;
					const nk_int64 la = static_cast<nk_int64>(ya / m) - 1, lb = static_cast<nk_int64>(yb / m) + 1;
					if (kb - ka < 400 && lb - la < 400) {
						const NkColor fin{240, 238, 232, 255}, fort{226, 223, 215, 255};
						for (nk_int64 k = ka; k <= kb; ++k) {
							const float32 gx = P(static_cast<double>(k) * m, 0.0).x;
							if (gx > z.x && gx < z.x + z.w)
								p.Trait(NkVec2{gx, z.y}, NkVec2{gx, z.y + z.h}, (k % 5 == 0) ? fort : fin, 1.f);
						}
						for (nk_int64 l = la; l <= lb; ++l) {
							const float32 gy = P(0.0, static_cast<double>(l) * m).y;
							if (gy > z.y && gy < z.y + z.h)
								p.Trait(NkVec2{z.x, gy}, NkVec2{z.x + z.w, gy}, (l % 5 == 0) ? fort : fin, 1.f);
						}
					}
				}
				auto R = [&](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) { // un rectangle (demi-unités) à l'écran
					const NkVec2 a = P(static_cast<double>(x0), static_cast<double>(y1)), b = P(static_cast<double>(x1), static_cast<double>(y0));
					return NkRect{a.x, a.y, b.x - a.x, b.y - a.y};
				};
				auto PolyDemi = [&](const NkVector<plan::NkPlanPoint> &c, const NkColor &col) {
					NkVector<NkVec2> v;
					for (nk_size k = 0; k < c.Size(); ++k)
						v.PushBack(P(static_cast<double>(c[k].x), static_cast<double>(c[k].y)));
					p.Poly(v.Data(), static_cast<nk_int32>(v.Size()), col);
				};
				p.dl.PushClipRect(z);
				// 1. les sols : pièces, puis salles
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					const NkColor c = TeintePiece(q.type, plan::NkPlanIsOpenType(e.doc, q.type));
					for (nk_size k = 0; k < q.rects.Size(); ++k)
						p.Rect(R(2 * q.rects[k].x0, 2 * q.rects[k].y0, 2 * q.rects[k].x1, 2 * q.rects[k].y1), c);
				}
				for (nk_size i = 0; i < salles.Size(); ++i) {
					const plan::NkPlanShape &fo = n->shapes[sallesRang[i]];
					PolyDemi(salles[i], TeintePiece(fo.type, plan::NkPlanIsOpenType(e.doc, fo.type)));
				}
				// 2. les marches du niveau sous la coupe (leurs contours), puis ce que coupe le plan à 1,20 m : murs en
				// noir, menuiseries en bois, vitrages en bleu ; les solides par leur section
				const nk_int64 coupe = 2 * (n->z + 12000);
				const NkColor teinteMarche{150, 150, 150, 255};
				for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.maquette.boxes[i];
					if (b.level != rang || b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Step || b.z1 > coupe)
						continue;
					const NkRect r = R(b.x0, b.y0, b.x1, b.y1);
					const NkVec2 c4[4] = {{r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h}};
					p.Contour(c4, 4, teinteMarche, 1.f);
				}
				for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.maquette.boxes[i];
					if (b.level != rang || b.z0 > coupe || b.z1 <= coupe)
						continue;
					NkColor c;
					if (EstMur(b.kind))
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
				NkVector<NkRect> escaliers;
				for (nk_size i = 0; i < e.maquette.solids.Size(); ++i) {
					const plan::NkPlanSolid &so = e.maquette.solids[i];
					if (so.level != rang)
						continue;
					Section(so, coupe, sec);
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
						escaliers.PushBack(NkRect{ex0, ey0, ex1 - ex0, ey1 - ey0});
					}
					const NkColor c = EstMur(so.kind) ? NkColor{44, 44, 44, 255}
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
				const float32 lh2 = p.Hauteur();
				// (26/12) L'ÉTIQUETTE (nom, surface) NE SE POSE PLUS SUR L'ESCALIER DE LA PIÈCE : la flèche de l'escalier
				// tournant couvrait « Tour » (capture du banc 15). Le bloc des deux lignes, centré en m, est comparé à
				// l'enveloppe des marches et noyaux coupés qui tombent dans la pièce (« dans », en pixels) ; s'il la touche,
				// il passe sous elle, ou au-dessus, pourvu qu'il reste dans la pièce ; sinon il reste au milieu. Une pièce
				// sans escalier tournant garde son étiquette au milieu. Contre-épreuve : « etiquette_sur_escalier ».
				e.etiquettes.Clear();
				auto Coupe = [](const NkRect &a, const NkRect &b) {
					return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
				};
				auto Contient = [](const NkRect &a, const NkRect &b) {
					return b.x >= a.x && b.y >= a.y && b.x + b.w <= a.x + a.w && b.y + b.h <= a.y + a.h;
				};
				auto Etiqueter = [&](const NkString &nom, const NkString &surface, const NkVec2 &m, const NkRect &dans) {
					const float32 l1 = p.Largeur(nom.CStr()), l2 = p.Largeur(surface.CStr());
					const float32 demi = (l1 > l2 ? l1 : l2) * 0.5f + 2.f;
					auto Bloc = [&](float32 cy) { return NkRect{m.x - demi, cy - lh2 - 2.f, 2.f * demi, 2.f * lh2 + 5.f}; };
					float32 cy = m.y;
					bool deplacee = false;
					bool aEnv = false;
					NkRect env{0.f, 0.f, 0.f, 0.f};
					for (nk_size k = 0; k < escaliers.Size(); ++k) {
						if (!Coupe(escaliers[k], dans))
							continue;
						if (!aEnv) {
							env = escaliers[k];
							aEnv = true;
							continue;
						}
						const float32 x1 = env.x + env.w > escaliers[k].x + escaliers[k].w ? env.x + env.w : escaliers[k].x + escaliers[k].w;
						const float32 y1 = env.y + env.h > escaliers[k].y + escaliers[k].h ? env.y + env.h : escaliers[k].y + escaliers[k].h;
						env.x = env.x < escaliers[k].x ? env.x : escaliers[k].x;
						env.y = env.y < escaliers[k].y ? env.y : escaliers[k].y;
						env.w = x1 - env.x;
						env.h = y1 - env.y;
					}
					if (aEnv && !NkPlanAppEtiquetteSurEscalier() && Coupe(Bloc(cy), env)) {
						const float32 dessous = env.y + env.h + lh2 + 4.f, dessus = env.y - lh2 - 5.f;
						if (Contient(dans, Bloc(dessous))) {
							cy = dessous;
							deplacee = true;
						} else if (Contient(dans, Bloc(dessus))) {
							cy = dessus;
							deplacee = true;
						}
					}
					p.Texte(m.x, cy - lh2, nom, encre, 1);
					p.Texte(m.x, cy + 1.f, surface, NkColor{10, 79, 87, 255}, 1);
					const NkRect b = Bloc(cy);
					NkPlanAppEtiquette et;
					et.nom = nom;
					et.x0 = b.x;
					et.y0 = b.y;
					et.x1 = b.x + b.w;
					et.y1 = b.y + b.h;
					et.deplacee = deplacee;
					e.etiquettes.PushBack(et);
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
					const float32 largeurPiece = static_cast<float32>(static_cast<double>(2 * (r.x1 - r.x0)) * s);
					if (largeurPiece < p.Largeur(q.name.CStr()) * 0.6f)
						continue; // illisible à cette échelle : on zoome
					// (26/12) par Etiqueter (l'escalier évité) ; avant :
					//   p.Texte(m.x, m.y - lh2, q.name, encre, 1);
					//   if (i < S.Size())
					//       p.Texte(m.x, m.y + 1.f, plan::NkPlanQuartersFr(S[i]) + " m²", NkColor{10, 79, 87, 255}, 1);
					Etiqueter(q.name, i < S.Size() ? plan::NkPlanQuartersFr(S[i]) + " m²" : NkString(), m, R(2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1));
				}
				for (nk_size i = 0; i < salles.Size(); ++i) {
					const plan::NkPlanShape &fo = n->shapes[sallesRang[i]];
					if (fo.nameHidden || fo.name.Empty())
						continue;
					double sxm = 0.0, sym = 0.0;
					for (nk_size k = 0; k < salles[i].Size(); ++k) {
						sxm += static_cast<double>(salles[i][k].x);
						sym += static_cast<double>(salles[i][k].y);
					}
					const double nb = static_cast<double>(salles[i].Size() > 0 ? salles[i].Size() : 1);
					const NkVec2 m = P(sxm / nb, sym / nb);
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
					Etiqueter(fo.name, plan::NkPlanQuartersFr(q) + " m²", m, NkRect{sx0, sy0, sx1 - sx0, sy1 - sy0});
				}
				// (24/12) 3 bis. le mur sous la souris (surligné), et le mur tenu à sa place d'arrivée, avec le
				// déplacement écrit à côté : rien ne change dans le document avant le relâchement
				// (26/12, lot 4) LES ÉTIQUETTES DU CURSEUR (mesures, accrochage, refus) : retenues ici et peintes après les
				// cotes et le pied, sur leur fond de papier ; avant, chacune était peinte sur place et les cotes passaient
				// par-dessus (l'étiquette « guide » mêlée à la cote totale)
				struct EtiquetteCurseur {
						float32 x = 0.f, y = 0.f;
						NkString texte;
						NkColor encre;
				};
				NkVector<EtiquetteCurseur> curseur;
				auto AuCurseur = [&](float32 x, float32 y, const NkString &s, const NkColor &c) {
					EtiquetteCurseur ec;
					ec.x = x;
					ec.y = y;
					ec.texte = s;
					ec.encre = c;
					curseur.PushBack(ec);
				};
				const NkPlanAppMur &mv = e.glisseMur ? e.saisi : e.survol;
				if (mv.trouve) {
					const bool vert = mv.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const nk_int64 pos = 2 * (mv.pos + (e.glisseMur ? e.deltaMur : 0));
					const NkVec2 a = vert ? P(static_cast<double>(pos), static_cast<double>(2 * mv.de)) : P(static_cast<double>(2 * mv.de), static_cast<double>(pos));
					const NkVec2 b = vert ? P(static_cast<double>(pos), static_cast<double>(2 * mv.a)) : P(static_cast<double>(2 * mv.a), static_cast<double>(pos));
					// (25/12, lot 3) sous un fantôme, le mur visé reste fin (2 px) : le fantôme se voit par-dessus (banc 12 :
					// le fantôme admis, de la même teinte et presque de la même épaisseur, se perdait dans le mur surligné).
					// Avant : p.Trait(a, b, t.accent, e.glisseMur ? 5.f : 4.f);
					p.Trait(a, b, t.accent, e.glisseMur ? 5.f : (e.fantome ? 2.f : 4.f));
					if (e.glisseMur) {
						NkString d = (e.deltaMur > 0 ? NkString("+") : NkString()) + NkPlanAppMetres(e.deltaMur) + " m";
						if (!e.murSaisie.Empty())
							d += NkString(" (tapé : ") + e.murSaisie + ")";
						// (24/12) l'étiquette du côté OÙ VA le mur (elle chevauchait le mur d'origine, capture
						// pendant_souris.png du banc 3), sur un fond de papier pour rester lisible par-dessus les traits,
						// près d'un BOUT du mur et non au milieu (au milieu, elle couvrait la surface de la pièce, banc 4)
						const float32 lt = p.Largeur(d.CStr());
						const bool versMoins = e.deltaMur < 0;
						const float32 haut = a.y < b.y ? a.y : b.y, gauche = a.x < b.x ? a.x : b.x;
						const float32 tx = vert ? (versMoins ? a.x - 10.f - lt : a.x + 10.f) : gauche + 10.f;
						const float32 ty = vert ? haut + 8.f : (versMoins ? a.y + 8.f : a.y - lh2 - 8.f);
						AuCurseur(tx, ty, d, t.accent);
					}
				}
				// (26/12, lot 6) les hauteurs particulières, écrites au milieu de leur mur
				for (nk_size i = 0; i < n->hauteursMurs.Size(); ++i) {
					const plan::NkPlanHauteurMur &h = n->hauteursMurs[i];
					const bool vh = h.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double ph = 2.0 * static_cast<double>(h.pos), mh = static_cast<double>(h.de + h.a);
					const NkVec2 c = vh ? P(ph, mh) : P(mh, ph);
					const NkString s = NkString("h ") + NkPlanAppMetres(h.h);
					const float32 lt = p.Largeur(s.CStr());
					p.Rect(NkRect{c.x - lt * 0.5f - 3.f, c.y - lh2 * 0.5f - 1.f, lt + 6.f, lh2 + 2.f}, NkColor{246, 245, 241, 235});
					p.Texte(c.x, c.y - lh2 * 0.5f, s, NkColor{200, 90, 40, 255}, 1);
				}
				// (26/12, lot 5) le mur choisi, et la distance qu'on tape pour le doubler
				if (e.murChoisi && !e.glisseMur) {
					const bool vc = e.choisi.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double pc = 2.0 * static_cast<double>(e.choisi.pos), c0 = 2.0 * static_cast<double>(e.choisi.de), c1 = 2.0 * static_cast<double>(e.choisi.a);
					const NkVec2 a = vc ? P(pc, c0) : P(c0, pc), b = vc ? P(pc, c1) : P(c1, pc);
					p.Trait(a, b, t.accent, 5.f);
					if (!e.doubleSaisie.Empty())
						AuCurseur((a.x + b.x) * 0.5f + 10.f, (a.y + b.y) * 0.5f - lh2 * 0.5f, NkString("doubler à ") + e.doubleSaisie + " m", t.accent);
				}
				// (27/12, lot 10) le mur dont la VUE DE FACE est ouverte : un trait violet sur toute sa longueur, et une flèche venue du
				// côté d'où on le regarde (de 0,90 m à 0,25 m du mur, en son milieu), « vue de face » écrit à son pied
				e.elev.traitPlan = false;
				if (e.elev.ouverte && e.elev.batiment == e.batiment && e.elev.niveau == e.niveau) {
					const NkPlanAppMur &me = e.elev.mur;
					const bool ve = me.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double pe = 2.0 * static_cast<double>(me.pos), e0 = 2.0 * static_cast<double>(me.de), e1 = 2.0 * static_cast<double>(me.a);
					const NkVec2 a = ve ? P(pe, e0) : P(e0, pe), b = ve ? P(pe, e1) : P(e1, pe);
					const NkColor violet{120, 70, 180, 255};
					p.Trait(a, b, violet, 4.f);
					const double milieu = (e0 + e1) * 0.5, c = static_cast<double>(e.elev.cote);
					const NkVec2 q0 = ve ? P(pe + c * 18000.0, milieu) : P(milieu, pe + c * 18000.0);
					const NkVec2 q1 = ve ? P(pe + c * 5000.0, milieu) : P(milieu, pe + c * 5000.0);
					const float32 fdx = q1.x - q0.x, fdy = q1.y - q0.y, fl = math::NkSqrt(fdx * fdx + fdy * fdy);
					if (fl >= 4.f) {
						const float32 ux = fdx / fl, uy = fdy / fl;
						p.Trait(q0, q1, violet, 2.5f);
						p.Trait(q1, NkVec2{q1.x - ux * 8.f - uy * 5.f, q1.y - uy * 8.f + ux * 5.f}, violet, 2.5f);
						p.Trait(q1, NkVec2{q1.x - ux * 8.f + uy * 5.f, q1.y - uy * 8.f - ux * 5.f}, violet, 2.5f);
						// à la queue de la flèche, du côté opposé au mur (essai 10a, elevation.bmp : écrit du côté du mur, sur le palier)
						// avant : AuCurseur(q0.x + (ux < 0.f ? -10.f - p.Largeur("vue de face") : 8.f), q0.y + (uy < 0.f ? 4.f : -lh2 - 4.f), ...)
						const float32 le = p.Largeur("vue de face");
						const bool flecheHorizontale = ux * ux > uy * uy;
						const float32 ex = flecheHorizontale ? (ux < 0.f ? q0.x + 6.f : q0.x - 6.f - le) : q0.x + 6.f;
						const float32 ey = flecheHorizontale ? q0.y - lh2 - 4.f : (uy < 0.f ? q0.y + 4.f : q0.y - lh2 - 4.f);
						AuCurseur(ex, ey, NkString("vue de face"), violet);
					}
					e.elev.traitPlan = true;
				}
				// (24/12, lot 2) 3 ter. la pièce tenue : son contour à sa place d'arrivée, et le déplacement écrit
				// au-dessus de son coin haut gauche (fond de papier) ; rien ne change dans le document avant le relâchement
				if (e.glissePiece && e.pieceSaisie < n->rooms.Size()) {
					const plan::NkPlanRoom &q = n->rooms[e.pieceSaisie];
					float32 haut = 1.0e9f, gauche = 1.0e9f;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const plan::NkPlanRect &r = q.rects[k];
						const NkVec2 hg = P(static_cast<double>(2 * (r.x0 + e.deltaPX)), static_cast<double>(2 * (r.y1 + e.deltaPY)));
						const NkVec2 bd = P(static_cast<double>(2 * (r.x1 + e.deltaPX)), static_cast<double>(2 * (r.y0 + e.deltaPY)));
						p.Trait(hg, NkVec2{bd.x, hg.y}, t.accent, 3.f);
						p.Trait(NkVec2{bd.x, hg.y}, bd, t.accent, 3.f);
						p.Trait(bd, NkVec2{hg.x, bd.y}, t.accent, 3.f);
						p.Trait(NkVec2{hg.x, bd.y}, hg, t.accent, 3.f);
						haut = hg.y < haut ? hg.y : haut;
						gauche = hg.x < gauche ? hg.x : gauche;
					}
					if (q.rects.Size() > 0) {
						const NkString d = NkString("x ") + (e.deltaPX > 0 ? NkString("+") : NkString()) + NkPlanAppMetres(e.deltaPX) + " m · y " +
										   (e.deltaPY > 0 ? NkString("+") : NkString()) + NkPlanAppMetres(e.deltaPY) + " m";
						const float32 lt = p.Largeur(d.CStr());
						// (24/12) gardée dans la vue : près du bord droit, elle sortait du cadre (capture pendant_piece du banc 7)
						const float32 txMax = z.x + z.w - 8.f - lt, tyMin = z.y + 6.f;
						const float32 tx = gauche < txMax ? gauche : txMax;
						const float32 ty = haut - lh2 - 8.f > tyMin ? haut - lh2 - 8.f : tyMin;
						AuCurseur(tx, ty, d, t.accent);
					}
				}
				// (24/12, lot 2) la porte ou la fenêtre que la gomme retirerait au clic, surlignée sur sa largeur
				if (e.ouvertureSurvol.trouve) {
					const NkPlanAppOuverture &o = e.ouvertureSurvol;
					const bool okPorte = o.porte && o.indice < n->doors.Size(), okFenetre = !o.porte && o.indice < n->windows.Size();
					if (okPorte || okFenetre) {
						const plan::NkPlanOrientation se = okPorte ? n->doors[o.indice].orientation : n->windows[o.indice].orientation;
						const nk_int64 po = okPorte ? n->doors[o.indice].pos : n->windows[o.indice].pos;
						const nk_int64 ce = okPorte ? n->doors[o.indice].center : n->windows[o.indice].center;
						const nk_int64 la = okPorte ? n->doors[o.indice].width : n->windows[o.indice].width;
						const bool vert = se == plan::NkPlanOrientation::NK_PlanOrientation_V;
						const double d0 = static_cast<double>(2 * ce - la), d1 = static_cast<double>(2 * ce + la), pp = static_cast<double>(2 * po);
						p.Trait(vert ? P(pp, d0) : P(d0, pp), vert ? P(pp, d1) : P(d1, pp), t.accent, 7.f);
					}
				}
				// (25/12, lot 3) la pièce que la gomme retirerait au clic : son contour surligné ; et le rectangle d'une
				// pièce en cours de tracé (outil Pièce), avec ses mesures écrites au-dessus
				auto Contour = [&](nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1, float32 ep) {
					const NkVec2 hg = P(static_cast<double>(2 * x0), static_cast<double>(2 * y1)), bd = P(static_cast<double>(2 * x1), static_cast<double>(2 * y0));
					p.Trait(hg, NkVec2{bd.x, hg.y}, t.accent, ep);
					p.Trait(NkVec2{bd.x, hg.y}, bd, t.accent, ep);
					p.Trait(bd, NkVec2{hg.x, bd.y}, t.accent, ep);
					p.Trait(NkVec2{hg.x, bd.y}, hg, t.accent, ep);
					return hg;
				};
				if (e.pieceSurvol >= 0 && static_cast<nk_size>(e.pieceSurvol) < n->rooms.Size()) {
					const plan::NkPlanRoom &q = n->rooms[static_cast<nk_size>(e.pieceSurvol)];
					for (nk_size k = 0; k < q.rects.Size(); ++k)
						(void)Contour(q.rects[k].x0, q.rects[k].y0, q.rects[k].x1, q.rects[k].y1, 5.f);
				}
				if (e.tracePiece) {
					const nk_int64 x0 = e.traceX0 < e.traceX1 ? e.traceX0 : e.traceX1, x1 = e.traceX0 < e.traceX1 ? e.traceX1 : e.traceX0;
					const nk_int64 y0 = e.traceY0 < e.traceY1 ? e.traceY0 : e.traceY1, y1 = e.traceY0 < e.traceY1 ? e.traceY1 : e.traceY0;
					const NkVec2 hg = Contour(x0, y0, x1, y1, 3.f);
					// (26/12, lot 4) la cote en direct, avec ce qui est tapé ou figé, et la dimension qu'on tape
					auto Cote = [&](nk_int32 axe, nk_int64 l) {
						NkString s = NkPlanAppMetres(l) + " m";
						if (!e.traceSaisie[axe].Empty())
							s += NkString(" (tapé : ") + e.traceSaisie[axe] + ")";
						else if (e.axeFige && e.axeBouge == axe)
							s += " (figé)";
						else if (e.traceChamp == axe && e.traceChamp == 1)
							s += " (à taper)";
						return s;
					};
					const NkString d = Cote(0, x1 - x0) + " × " + Cote(1, y1 - y0);
					const float32 lt = p.Largeur(d.CStr());
					const float32 txMax = z.x + z.w - 8.f - lt, tyMin = z.y + 6.f;
					const float32 tx = hg.x < txMax ? hg.x : txMax;
					const float32 ty = hg.y - lh2 - 8.f > tyMin ? hg.y - lh2 - 8.f : tyMin;
					AuCurseur(tx, ty, d, t.accent);
				}
				// (26/12, lot 2) LE REPÈRE DE L'ACCROCHAGE (outil Pièce) : carré vert sur une extrémité de mur, triangle sur un
				// milieu, croix sur la grille, diagonale en pointillé depuis le premier coin à 45° ; le mot à côté
				if (e.outil == NkPlanAppOutil::NK_PlanAppOutil_Piece && e.accroche != NkPlanAppAccroche::NK_PlanAppAccroche_Aucun) {
					const NkVec2 a = P(static_cast<double>(2 * e.accrocheX), static_cast<double>(2 * e.accrocheY));
					const NkColor vertA{34, 139, 84, 255}, gris{90, 90, 90, 255};
					const char *mot = "";
					switch (e.accroche) {
						case NkPlanAppAccroche::NK_PlanAppAccroche_Extremite: {
							p.Rect(NkRect{a.x - 5.f, a.y - 5.f, 10.f, 10.f}, vertA);
							mot = "extrémité";
							break;
						}
						case NkPlanAppAccroche::NK_PlanAppAccroche_Milieu: {
							const NkVec2 tri[3] = {{a.x, a.y - 7.f}, {a.x + 6.f, a.y + 5.f}, {a.x - 6.f, a.y + 5.f}};
							p.Poly(tri, 3, NkColor{0, 150, 170, 255});
							mot = "milieu";
							break;
						}
						case NkPlanAppAccroche::NK_PlanAppAccroche_Grille: {
							p.Trait(NkVec2{a.x - 6.f, a.y - 6.f}, NkVec2{a.x + 6.f, a.y + 6.f}, gris, 2.f);
							p.Trait(NkVec2{a.x - 6.f, a.y + 6.f}, NkVec2{a.x + 6.f, a.y - 6.f}, gris, 2.f);
							mot = "grille";
							break;
						}
						case NkPlanAppAccroche::NK_PlanAppAccroche_Diagonale: {
							const NkVec2 o = P(static_cast<double>(2 * e.traceX0), static_cast<double>(2 * e.traceY0));
							const float32 lx = a.x - o.x, ly = a.y - o.y;
							for (nk_int32 q = 0; q < 12; q += 2) // un pointillé de six traits
								p.Trait(NkVec2{o.x + lx * static_cast<float32>(q) / 12.f, o.y + ly * static_cast<float32>(q) / 12.f},
										NkVec2{o.x + lx * static_cast<float32>(q + 1) / 12.f, o.y + ly * static_cast<float32>(q + 1) / 12.f}, t.accent, 2.f);
							mot = "45°";
							break;
						}
						case NkPlanAppAccroche::NK_PlanAppAccroche_Guide: {
							// (26/12, lot 3) les lignes de guidage en pointillé, du point du mur au point calé, et un losange
							auto pointille = [&](const NkVec2 &u0, const NkVec2 &u1) {
								const float32 lx = u1.x - u0.x, ly = u1.y - u0.y;
								const float32 l = math::NkSqrt(lx * lx + ly * ly);
								const nk_int32 nb = l > 10.f ? static_cast<nk_int32>(l / 10.f) : 1;
								for (nk_int32 q = 0; q < nb; ++q) {
									const float32 t0 = static_cast<float32>(q) / static_cast<float32>(nb), t1 = t0 + 0.6f / static_cast<float32>(nb);
									p.Trait(NkVec2{u0.x + lx * t0, u0.y + ly * t0}, NkVec2{u0.x + lx * t1, u0.y + ly * t1}, NkColor{200, 90, 40, 255}, 1.5f);
								}
							};
							if (e.guideX)
								pointille(P(static_cast<double>(2 * e.guideXPos), static_cast<double>(2 * e.guideXDe)), a);
							if (e.guideY)
								pointille(P(static_cast<double>(2 * e.guideYDe), static_cast<double>(2 * e.guideYPos)), a);
							const NkVec2 los[4] = {{a.x, a.y - 6.f}, {a.x + 6.f, a.y}, {a.x, a.y + 6.f}, {a.x - 6.f, a.y}};
							p.Poly(los, 4, NkColor{200, 90, 40, 255});
							mot = e.guideX && e.guideY ? "guides" : "guide";
							break;
						}
						default:
							break;
					}
					AuCurseur(a.x + 13.f, a.y + 8.f, NkString(mot), NkColor{30, 30, 30, 255});
				}
				// (26/12, lot 3) le mur glissé calé sur un mur parallèle : leur ligne commune en pointillé, sur l'étendue des deux
				if (e.glisseMur && e.guideMur) {
					const bool vm = e.saisi.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double pp = 2.0 * static_cast<double>(e.guideMurPos), d0 = 2.0 * static_cast<double>(e.guideMurDe),
								 d1 = 2.0 * static_cast<double>(e.guideMurA);
					const NkVec2 u0 = vm ? P(pp, d0) : P(d0, pp), u1 = vm ? P(pp, d1) : P(d1, pp);
					const float32 lx = u1.x - u0.x, ly = u1.y - u0.y;
					const float32 l = math::NkSqrt(lx * lx + ly * ly);
					const nk_int32 nb = l > 10.f ? static_cast<nk_int32>(l / 10.f) : 1;
					for (nk_int32 q = 0; q < nb; ++q) {
						const float32 t0 = static_cast<float32>(q) / static_cast<float32>(nb), t1 = t0 + 0.6f / static_cast<float32>(nb);
						p.Trait(NkVec2{u0.x + lx * t0, u0.y + ly * t0}, NkVec2{u0.x + lx * t1, u0.y + ly * t1}, NkColor{200, 90, 40, 255}, 1.5f);
					}
				}
				// (25/12, lot 3) le fantôme de la porte ou de la fenêtre sous la souris : sur sa largeur, à sa place ; teinte
				// de l'accent si le clic la poserait, rouge sinon, avec le refus écrit au-dessus
				e.pointillesPlan = 0; // (27/12, lot 9) les tirets de l'axe de la fenêtre en colonne, comptés ci-dessous
				if (e.fantome) {
					const bool porteF = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte;
					const nk_int64 la = porteF ? NK_PLAN_APP_PORTE_LARGEUR : NK_PLAN_APP_FENETRE_LARGEUR;
					const bool vertF = e.fantomeMur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double d0 = static_cast<double>(2 * e.fantomeLe - la), d1 = static_cast<double>(2 * e.fantomeLe + la);
					const double pp = static_cast<double>(2 * e.fantomeMur.pos);
					// vert si le clic la poserait, rouge sinon (l'accent se confondait avec le mur surligné)
					const NkColor cf = e.fantomeAdmis ? NkColor{34, 139, 84, 255} : NkColor{196, 64, 52, 255};
					const NkVec2 f0 = vertF ? P(pp, d0) : P(d0, pp), f1 = vertF ? P(pp, d1) : P(d1, pp);
					p.Trait(f0, f1, cf, 7.f);
					// (27/12, lot 9) LA FENÊTRE EN COLONNE : calée sur l'axe d'une fenêtre de l'étage voisin, l'axe est montré en
					// pointillé violet, perpendiculaire au mur (1,20 m de chaque côté), avec le nom court de cet étage côté dehors
					const plan::NkPlanBuilding *bc = e.batiment >= 0 && static_cast<nk_size>(e.batiment) < e.doc.buildings.Size()
														 ? &e.doc.buildings[static_cast<nk_size>(e.batiment)]
														 : nullptr;
					if (e.colonnePlan.trouve && bc && e.colonnePlan.niveau >= 0 && static_cast<nk_size>(e.colonnePlan.niveau) < bc->levels.Size()) {
						const NkColor violet{120, 70, 180, 255};
						const double ax = static_cast<double>(2 * e.fantomeLe);
						const NkVec2 a0 = vertF ? P(pp - 24000.0, ax) : P(ax, pp - 24000.0), a1 = vertF ? P(pp + 24000.0, ax) : P(ax, pp + 24000.0);
						const float32 dxA = a1.x - a0.x, dyA = a1.y - a0.y;
						const float32 lA = math::NkSqrt(dxA * dxA + dyA * dyA);
						const nk_int32 nbA = lA > 10.f ? static_cast<nk_int32>(lA / 10.f) : 1;
						for (nk_int32 q = 0; q < nbA; ++q) {
							const float32 t0 = static_cast<float32>(q) / static_cast<float32>(nbA), t1 = t0 + 0.6f / static_cast<float32>(nbA);
							p.Trait(NkVec2{a0.x + dxA * t0, a0.y + dyA * t0}, NkVec2{a0.x + dxA * t1, a0.y + dyA * t1}, violet, 1.5f);
						}
						e.pointillesPlan += nbA;
						// l'étiquette au bout côté DEDANS (celui qui va vers le milieu du niveau) : dehors, elle tombait sur la chaîne
						// des cotes (essai 9a, colonne_2d.png : « axe : Rez » sur la cote de 18,70) ; à côté du bout d'un axe vertical,
						// au-dessus du bout d'un axe horizontal
						plan::NkPlanRect boite;
						bool versPlus = true;
						if (NkPlanAppBoiteNiveau(*n, boite)) {
							const nk_int64 milieu = vertF ? boite.x0 + boite.x1 : boite.y0 + boite.y1; // demi-unités
							versPlus = 2 * e.fantomeMur.pos < milieu;
						}
						const NkVec2 bout = versPlus ? a1 : a0;
						const NkString axe = NkString("axe : ") + bc->levels[static_cast<nk_size>(e.colonnePlan.niveau)].shortName;
						if (vertF)
							AuCurseur(bout.x - p.Largeur(axe.CStr()) * 0.5f, bout.y - lh2 - 6.f, axe, violet);
						else
							AuCurseur(bout.x + 8.f, bout.y - lh2 * 0.5f, axe, violet);
					}
					if (!e.fantomeAdmis && !e.fantomeRaison.Empty()) {
						const float32 lt = p.Largeur(e.fantomeRaison.CStr());
						const float32 txMax = z.x + z.w - 8.f - lt, tyMin = z.y + 6.f;
						const float32 gx = f0.x < f1.x ? f0.x : f1.x, gy = f0.y < f1.y ? f0.y : f1.y;
						const float32 tx = gx < txMax ? gx : txMax;
						const float32 ty = gy - lh2 - 10.f > tyMin ? gy - lh2 - 10.f : tyMin;
						AuCurseur(tx, ty, e.fantomeRaison, cf);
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
				TrierUniques(xs);
				TrierUniques(ys);
				NkVector<nk_int64> ensX, ensY;
				ensX.PushBack(X0);
				ensX.PushBack(X1);
				ensY.PushBack(Y0);
				ensY.PushBack(Y1);
				const float32 bas = P(0.0, static_cast<double>(Y0)).y, gauche = P(static_cast<double>(X0), 0.0).x;
				NkVector<NkRect> textesCotes;
				Chaine(p, xs, true, bas + 24.f, P, cote, textesCotes);
				Chaine(p, ensX, true, bas + 46.f, P, cote, textesCotes);
				Chaine(p, ys, false, gauche - 24.f, P, cote, textesCotes);
				Chaine(p, ensY, false, gauche - 46.f, P, cote, textesCotes);
				// 5. la tête et le pied de la feuille
				const plan::NkPlanBuilding &bt = e.doc.buildings[static_cast<nk_size>(e.batiment)];
				// (25/12, dispositions) la tête et le pied se taisent quand la disposition les écrit ailleurs
				if (!t.sansTete) {
					p.Texte(z.x + 14.f, z.y + 8.f, e.doc.title.Empty() ? NkString("Plan sans titre") : e.doc.title, encre);
					p.Texte(z.x + 14.f, z.y + 8.f + lh2 + 2.f,
							bt.name + " · " + n->name + " · sol à " + NkPlanAppMetres(n->z) + " m · hauteur " + NkPlanAppMetres(n->h) + " m · coupe à 1,20 m", doux);
				}
				NkString piedTexte = NkString("Emprise au sol : ") + plan::NkPlanQuartersFr(e.empriseTotale) + " m²";
				if (e.doc.hasTerrain)
					piedTexte += NkString(" · CES : ") + NkPlanAppMetres(e.ces);
				piedTexte += e.reglesOk ? NkString(" · règles des pièces : vérifiées") : NkString(" · règles des pièces : à revoir");
				if (!t.sansPied)
					p.Texte(z.x + 14.f, z.y + z.h - lh2 - 8.f, piedTexte, encre);
				// (26/12, lot 4) les étiquettes du curseur, au-dessus de tout
				// (26/12, lot 5) et à côté des cotes : une étiquette qui mordrait sur une cote écrite descend juste dessous (au
				// bas de la vue, elle monte au-dessus). Contre-épreuve « etiquette_sur_cote ».
				auto Mord = [&](const NkRect &r, NkRect &gene) {
					for (nk_size k = 0; k < textesCotes.Size(); ++k) {
						const NkRect &o = textesCotes[k];
						if (r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h) {
							gene = o;
							return true;
						}
					}
					return false;
				};
				e.curseurNombre = static_cast<nk_int32>(curseur.Size());
				e.curseurChevauche = 0;
				for (nk_size i = 0; i < curseur.Size(); ++i) {
					const EtiquetteCurseur &ec = curseur[i];
					NkRect r{ec.x - 4.f, ec.y - 2.f, p.Largeur(ec.texte.CStr()) + 8.f, lh2 + 4.f}, gene{0.f, 0.f, 0.f, 0.f};
					const float32 y0 = r.y;
					for (nk_int32 q = 0; q < 8 && !NkPlanAppEtiquetteSurCote() && Mord(r, gene); ++q)
						r.y = gene.y + gene.h + 1.f;
					if (r.y + r.h > z.y + z.h) {
						r.y = y0;
						for (nk_int32 q = 0; q < 8 && Mord(r, gene); ++q)
							r.y = gene.y - r.h - 1.f;
					}
					if (Mord(r, gene))
						++e.curseurChevauche;
					p.Rect(r, NkColor{246, 245, 241, 250});
					p.Texte(r.x + 4.f, r.y + 2.f, ec.texte, ec.encre);
				}
			}

			// ── LE PLAN DE MASSE ─────────────────────────────────────────────────────────────────────────────────
			// (25/12, dispositions) les teintes passent aussi au plan de masse (sa tête et son pied). Avant :
			//   void DessinerMasse(Pinceau &p, const NkRect &z, NkPlanAppEtat &e) {
			void DessinerMasse(Pinceau &p, const NkRect &z, NkPlanAppEtat &e, const NkPlanAppTeintes &t) {
				const NkColor papier{246, 245, 241, 255}, encre{40, 40, 40, 255}, doux{110, 110, 110, 255}, cote{60, 72, 92, 255};
				p.Rect(z, papier);
				const plan::NkPlanTerrain &tr = e.doc.terrain;
				const NkString cote4 = tr.streetSide.Empty() ? NkString("sud") : tr.streetSide;
				const bool rueX = cote4 == "sud" || cote4 == "nord";
				const nk_int64 rDe = tr.hasStreetSegment ? tr.streetFrom : 0, rA = tr.hasStreetSegment ? tr.streetTo : (rueX ? tr.width : tr.depth);
				// l'étendue (demi-unités) : le terrain et sa rue
				const nk_int64 X0 = cote4 == "ouest" ? -2 * tr.street : 0, X1 = cote4 == "est" ? 2 * (tr.width + tr.street) : 2 * tr.width;
				const nk_int64 Y0 = cote4 == "sud" ? -2 * tr.street : 0, Y1 = cote4 == "nord" ? 2 * (tr.depth + tr.street) : 2 * tr.depth;
				// (25/12, dispositions) Avant : const float32 marge = 64.f, tete = 46.f, pied = 30.f;
				// Puis : tete = t.sansTete ? 0.f : 46.f, pied = t.sansPied ? 0.f : 30.f (sans les retraits des cartes) ;
				// lw = z.w - 2.f * marge et cx = z.x + z.w * 0.5f + e.panX (sans retrait à gauche)
				const float32 marge = 64.f, tete = (t.sansTete ? 0.f : 46.f) + t.retraitHaut, pied = (t.sansPied ? 0.f : 30.f) + t.retraitBas;
				const float32 lw = z.w - 2.f * marge - t.retraitGauche, lh = z.h - 2.f * marge - tete - pied;
				if (lw < 20.f || lh < 20.f || X1 <= X0 || Y1 <= Y0)
					return;
				const double sx = static_cast<double>(lw) / static_cast<double>(X1 - X0), sy = static_cast<double>(lh) / static_cast<double>(Y1 - Y0);
				// (25/12, dispositions) Avant : s = (sx < sy ? sx : sy) * e.zoom2D (l'ampleur vaut 1 par défaut)
				const double s = (sx < sy ? sx : sy) * static_cast<double>(e.zoom2D) * static_cast<double>(t.ampleur);
				const double cx = static_cast<double>(z.x + t.retraitGauche + (z.w - t.retraitGauche) * 0.5f + e.panX), cy = static_cast<double>(z.y + tete + (z.h - tete - pied) * 0.5f + e.panY);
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
					const NkRect rr = cote4 == "sud"	? R(2 * rDe, -2 * tr.street, 2 * rA, 0)
									  : cote4 == "nord" ? R(2 * rDe, 2 * tr.depth, 2 * rA, 2 * (tr.depth + tr.street))
									  : cote4 == "ouest" ? R(-2 * tr.street, 2 * rDe, 0, 2 * rA)
														 : R(2 * tr.width, 2 * rDe, 2 * (tr.width + tr.street), 2 * rA);
					p.Rect(rr, NkColor{214, 214, 210, 255});
					const NkString txt = NkString("Rue (") + NkPlanAppMetres(tr.street) + " m)";
					if (rueX)
						p.Texte(rr.x + rr.w * 0.5f, rr.y + rr.h * 0.5f - p.Hauteur() * 0.5f, txt, doux, 1);
					else
						p.TexteMontant(rr.x + rr.w * 0.5f + p.Hauteur() * 0.3f, rr.y + rr.h * 0.5f, txt, doux);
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
					double meilleure = -1.0;
					NkVec2 centre{0.f, 0.f};
					for (nk_size i = 0; i < eb.axis.Size(); ++i) {
						v.Clear();
						for (nk_size k = 0; k < eb.axis[i].Size(); ++k)
							v.PushBack(P(static_cast<double>(eb.axis[i][k].x), static_cast<double>(eb.axis[i][k].y)));
						p.Poly(v.Data(), static_cast<nk_int32>(v.Size()), NkColor{163, 172, 182, 255});
						p.Contour(v.Data(), static_cast<nk_int32>(v.Size()), NkColor{74, 79, 85, 255}, 1.f);
						const double a = plan::NkPlanAreaHalfUnits(eb.axis[i]);
						if ((a < 0.0 ? -a : a) > meilleure) {
							meilleure = a < 0.0 ? -a : a;
							float32 gx = 0.f, gy = 0.f;
							for (nk_size k = 0; k < v.Size(); ++k)
								gx += v[k].x, gy += v[k].y;
							centre = NkVec2{gx / static_cast<float32>(v.Size()), gy / static_cast<float32>(v.Size())};
						}
					}
					p.Texte(centre.x, centre.y - p.Hauteur() * 0.5f, e.doc.buildings[eb.building].name, encre, 1);
				}
				p.dl.PopClipRect();
				// les cotes du terrain
				NkVector<nk_int64> lx, ly;
				lx.PushBack(0);
				lx.PushBack(2 * tr.width);
				ly.PushBack(0);
				ly.PushBack(2 * tr.depth);
				const float32 bas = P(0.0, static_cast<double>(Y0)).y, gauche = P(static_cast<double>(X0), 0.0).x;
				NkVector<NkRect> sansEtiquette; // le plan de masse n'a pas d'étiquette au curseur
				Chaine(p, lx, true, bas + 26.f, P, cote, sansEtiquette);
				Chaine(p, ly, false, gauche - 26.f, P, cote, sansEtiquette);
				const float32 lh2 = p.Hauteur();
				// (25/12, dispositions) la tête et le pied se taisent quand la disposition les écrit ailleurs
				if (!t.sansTete) {
					p.Texte(z.x + 14.f, z.y + 8.f, e.doc.title.Empty() ? NkString("Plan sans titre") : e.doc.title, encre);
					p.Texte(z.x + 14.f, z.y + 8.f + lh2 + 2.f, NkString("Plan de masse · rue côté ") + cote4, doux);
				}
				const nk_int64 aireTerrain = 4 * tr.width * tr.depth;
				if (!t.sansPied)
					p.Texte(z.x + 14.f, z.y + z.h - lh2 - 8.f,
							NkString("Terrain : ") + NkPlanAppMetres(tr.width) + " × " + NkPlanAppMetres(tr.depth) + " m = " + plan::NkPlanQuartersFr(aireTerrain) +
								" m² · emprise au sol (nu extérieur) : " + plan::NkPlanQuartersFr(e.empriseTotale) + " m² · CES : " + NkPlanAppMetres(e.ces),
							encre);
			}

			// ── LE VOLUME : les facettes de la maquette, gardées tant que le document ne change pas ─────────────────
			struct Facette {
					nk_int32 debut = 0, nb = 0; ///< ses sommets dans Cache3D::xyz (trois réels chacun)
					float32 nx = 0.f, ny = 0.f, nz = 1.f;
					float32 cx = 0.f, cy = 0.f, cz = 0.f;
					NkColor teinte{200, 200, 200, 255};
					bool verre = false;
			};
			struct Cache3D {
					nk_int32 revision = -1;
					NkVector<float32> xyz;
					NkVector<Facette> facettes;
					float32 bx0 = 0.f, by0 = 0.f, bz0 = 0.f, bx1 = 1.f, by1 = 1.f, bz1 = 1.f;
					bool vide = true;
			};
			Cache3D &LeCache() {
				static Cache3D c;
				return c;
			}

			void AjouterFacette(Cache3D &c, const float32 *pts, nk_int32 n, const NkColor &teinte, bool verre) {
				Facette f;
				f.debut = static_cast<nk_int32>(c.xyz.Size() / 3);
				f.nb = n;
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
					if (c.vide) {
						c.bx0 = c.bx1 = a[0];
						c.by0 = c.by1 = a[1];
						c.bz0 = c.bz1 = a[2];
						c.vide = false;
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
					c.xyz.Resize(static_cast<nk_size>(f.debut) * 3); // dégénérée : retirée
					return;
				}
				f.nx = nx / l;
				f.ny = ny / l;
				f.nz = nz / l;
				f.cx = sx / static_cast<float32>(n);
				f.cy = sy / static_cast<float32>(n);
				f.cz = sz / static_cast<float32>(n);
				f.teinte = teinte;
				f.verre = verre;
				c.facettes.PushBack(f);
			}

			void Reconstruire3D(Cache3D &c, const plan::NkPlanModel &m) {
				c.xyz.Clear();
				c.facettes.Clear();
				c.vide = true;
				const float32 k = 1.f / 20000.f; // demi-unités -> mètres
				for (nk_size i = 0; i < m.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = m.boxes[i];
					if (b.x1 <= b.x0 || b.y1 <= b.y0 || b.z1 <= b.z0)
						continue;
					const float32 x0 = static_cast<float32>(b.x0) * k, y0 = static_cast<float32>(b.y0) * k, z0 = static_cast<float32>(b.z0) * k;
					const float32 x1 = static_cast<float32>(b.x1) * k, y1 = static_cast<float32>(b.y1) * k, z1 = static_cast<float32>(b.z1) * k;
					const NkColor tg = TeinteGenre(b.kind);
					const bool verre = b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing;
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
						AjouterFacette(c, f[q], 4, tg, verre);
				}
				NkVector<float32> pts;
				for (nk_size i = 0; i < m.solids.Size(); ++i) {
					const plan::NkPlanSolid &s = m.solids[i];
					const NkColor tg = TeinteGenre(s.kind);
					const bool verre = s.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing;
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
							AjouterFacette(c, pts.Data(), n, tg, verre);
						j += 1 + static_cast<nk_size>(n);
					}
				}
			}

			/// Trie « ordre » par clé croissante (tas : des milliers de facettes à chaque image).
			void TrierParCle(NkVector<nk_int32> &ordre, const NkVector<float32> &cle) {
				const nk_size n = ordre.Size();
				auto descendre = [&](nk_size i, nk_size fin) {
					for (;;) {
						nk_size g = 2 * i + 1;
						if (g >= fin)
							return;
						if (g + 1 < fin && cle[static_cast<nk_size>(ordre[g + 1])] > cle[static_cast<nk_size>(ordre[g])])
							++g;
						if (!(cle[static_cast<nk_size>(ordre[g])] > cle[static_cast<nk_size>(ordre[i])]))
							return;
						const nk_int32 t = ordre[i];
						ordre[i] = ordre[g];
						ordre[g] = t;
						i = g;
					}
				};
				for (nk_size i = n / 2; i-- > 0;)
					descendre(i, n);
				for (nk_size fin = n; fin > 1; --fin) {
					const nk_int32 t = ordre[0];
					ordre[0] = ordre[fin - 1];
					ordre[fin - 1] = t;
					descendre(0, fin - 1);
				}
			}

			/// (24/12, lot 2) LE PAS DE LA SOURIS SUIT LE ZOOM : le plus petit des pas usuels (5 cm, 10 cm, 25 cm,
			/// 50 cm, 1 m), au moins « minimum », qui mesure 2 px à l'écran. Au pas fixe de 5 cm, un pixel valait plus d'un pas
			/// dès 20 px par mètre (la vue d'un niveau étalé) : la valeur arrondie sautait d'un pas selon le demi-pixel, la
			/// souris ne pouvait pas viser 0,50 m. À 2 px le pas, l'erreur d'un demi-pixel reste sous le demi-pas.
			nk_int64 PasSouris(const NkPlanAppCadrage &c, nk_int64 minimum) {
				static const nk_int64 kPas[] = {500, 1000, 2500, 5000, 10000};
				for (nk_size k = 0; k < sizeof(kPas) / sizeof(kPas[0]); ++k)
					if (kPas[k] >= minimum && static_cast<double>(kPas[k]) * 2.0 * c.s >= 2.0)
						return kPas[k];
				return 10000;
			}
			/// Des pixels de l'écran en unités du plan, arrondies au pas (le cadrage : s pixels par demi-unité).
			nk_int64 PixelsEnUnites(double px, const NkPlanAppCadrage &c, nk_int64 pas) {
				const double unites = px / c.s * 0.5;
				return plan::NkPlanRound(unites / static_cast<double>(pas)) * pas;
			}
			/// (25/12, lot 3) Le centre visé le long d'un mur (unités, au pas des ouvertures) : y pour un mur vertical, x
			/// sinon. Le clic et le fantôme le lisent ici tous les deux.
			nk_int64 CentreVise(const NkPlanAppCadrage &c, const NkPlanAppMur &m, float32 sx, float32 sy) {
				const double le = m.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? c.my - (static_cast<double>(sy) - c.cy) / c.s : c.mx + (static_cast<double>(sx) - c.cx) / c.s;
				const nk_int64 pas = PasSouris(c, NK_PLAN_APP_PAS_OUVERTURE);
				return plan::NkPlanRound(le * 0.5 / static_cast<double>(pas)) * pas;
			}
			/// (25/12, lot 3) Un point de l'écran en unités du plan, chaque coordonnée arrondie au pas.
			void PointEnUnites(float32 x, float32 y, const NkPlanAppCadrage &c, nk_int64 pas, nk_int64 &ux, nk_int64 &uy) {
				const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
				ux = plan::NkPlanRound(xd * 0.5 / static_cast<double>(pas)) * pas;
				uy = plan::NkPlanRound(yd * 0.5 / static_cast<double>(pas)) * pas;
			}
			/// (26/12, lot 2) L'ACCROCHAGE MAGNÉTIQUE d'un coin du tracé (outil Pièce), en unités. Dans cet ordre : à moins de
			/// 10 px, une EXTRÉMITÉ de mur (un coin de pièce du niveau montré), sinon le MILIEU d'un mur (d'un bord de pièce) ;
			/// le second coin, à 45° du premier (un carré) ; la GRILLE de 0,50 m. La diagonale et la grille n'attirent qu'à
			/// min(10 px, 0,10 m) : de loin, la grille couvrirait tout le plan et le pas de 5 cm deviendrait inatteignable.
			/// Sinon, le pas de la souris. Contre-épreuve « accrochage_debranche ».
			NkPlanAppAccroche Accrocher(NkPlanAppEtat &e, float32 sx, float32 sy, bool second, nk_int64 &ux, nk_int64 &uy) {
				const NkPlanAppCadrage &c = e.cadrage;
				e.guideX = e.guideY = false; // (lot 3) les lignes de guidage de ce point, posées plus bas
				PointEnUnites(sx, sy, c, PasSouris(c, NK_PLAN_APP_PAS_MUR), ux, uy);
				const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
				if (NkPlanAppAccrochageDebranche() || !n || !c.valide || c.s <= 0.0)
					return NkPlanAppAccroche::NK_PlanAppAccroche_Aucun;
				// la souris en unités, sans arrondi ; un écart en unités vaut 2 × s pixels
				const double rx = (c.mx + (static_cast<double>(sx) - c.cx) / c.s) * 0.5, ry = (c.my - (static_cast<double>(sy) - c.cy) / c.s) * 0.5;
				const double pxParUnite = 2.0 * c.s, rayon = 10.0;
				const double rayonFin = rayon < 1000.0 * pxParUnite ? rayon : 1000.0 * pxParUnite;
				for (nk_int32 passe = 0; passe < 2; ++passe) { // 0 : les extrémités ; 1 : les milieux
					double meilleur = rayon * rayon;
					bool trouve = false;
					nk_int64 bx = 0, by = 0;
					for (nk_size i = 0; i < n->rooms.Size(); ++i)
						for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &r = n->rooms[i].rects[k];
							const nk_int64 mxr = (r.x0 + r.x1) / 2, myr = (r.y0 + r.y1) / 2;
							const nk_int64 cx4[4] = {passe == 0 ? r.x0 : mxr, passe == 0 ? r.x1 : r.x1, passe == 0 ? r.x1 : mxr, passe == 0 ? r.x0 : r.x0};
							const nk_int64 cy4[4] = {passe == 0 ? r.y0 : r.y0, passe == 0 ? r.y0 : myr, passe == 0 ? r.y1 : r.y1, passe == 0 ? r.y1 : myr};
							for (nk_int32 q = 0; q < 4; ++q) {
								const double dx = (static_cast<double>(cx4[q]) - rx) * pxParUnite, dy = (static_cast<double>(cy4[q]) - ry) * pxParUnite;
								if (dx * dx + dy * dy < meilleur) {
									meilleur = dx * dx + dy * dy;
									bx = cx4[q];
									by = cy4[q];
									trouve = true;
								}
							}
						}
					if (trouve) {
						ux = bx;
						uy = by;
						return passe == 0 ? NkPlanAppAccroche::NK_PlanAppAccroche_Extremite : NkPlanAppAccroche::NK_PlanAppAccroche_Milieu;
					}
				}
				// (26/12, lot 3) LES LIGNES DE GUIDAGE : à moins de 10 px du prolongement d'un bord de pièce (x d'un bord
				// vertical, y d'un bord horizontal) ou de la perpendiculaire par le milieu d'un bord, la coordonnée s'y cale ; un x
				// et un y venus de deux murs se combinent (l'intersection des deux guides). Le pointillé part du point du mur le
				// plus proche. Après les extrémités, les milieux et le carré à 45° (l'intention du carré est explicite ; au banc,
				// une ligne de guidage à 0,33 m volait le carré du lot 2), avant la grille. Contre-épreuve « guides_debranches ».
				bool carre = false;
				if (second) {
					const double dx = rx - static_cast<double>(e.traceX0), dy = ry - static_cast<double>(e.traceY0);
					const double adx = dx < 0.0 ? -dx : dx, ady = dy < 0.0 ? -dy : dy;
					carre = (adx > ady ? adx - ady : ady - adx) * pxParUnite < rayonFin && adx + ady > 2.0 * static_cast<double>(NK_PLAN_APP_PAS_MUR);
				}
				if (!NkPlanAppGuidesDebranches() && !carre) {
					double bdx = rayon, bdy = rayon;
					for (nk_size i = 0; i < n->rooms.Size(); ++i)
						for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &r = n->rooms[i].rects[k];
							const nk_int64 xs[3] = {r.x0, r.x1, (r.x0 + r.x1) / 2}, ys[3] = {r.y0, r.y1, (r.y0 + r.y1) / 2};
							for (nk_int32 q = 0; q < 3; ++q) {
								const double dx = (static_cast<double>(xs[q]) - rx) * pxParUnite, dy = (static_cast<double>(ys[q]) - ry) * pxParUnite;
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
						return NkPlanAppAccroche::NK_PlanAppAccroche_Guide;
					}
				}
				if (second) { // à 45° du premier coin : |dx| = |dy|, au pas de 5 cm
					const double dx = rx - static_cast<double>(e.traceX0), dy = ry - static_cast<double>(e.traceY0);
					const double adx = dx < 0.0 ? -dx : dx, ady = dy < 0.0 ? -dy : dy;
					const double ecart = (adx > ady ? adx - ady : ady - adx) * pxParUnite;
					if (ecart < rayonFin && adx + ady > 2.0 * static_cast<double>(NK_PLAN_APP_PAS_MUR)) {
						const nk_int64 d = plan::NkPlanRound((adx + ady) * 0.5 / static_cast<double>(NK_PLAN_APP_PAS_MUR)) * NK_PLAN_APP_PAS_MUR;
						ux = e.traceX0 + (dx < 0.0 ? -d : d);
						uy = e.traceY0 + (dy < 0.0 ? -d : d);
						return NkPlanAppAccroche::NK_PlanAppAccroche_Diagonale;
					}
				}
				const nk_int64 maille = 5000; // la grille de 0,50 m
				const nk_int64 gx = plan::NkPlanRound(rx / static_cast<double>(maille)) * maille, gy = plan::NkPlanRound(ry / static_cast<double>(maille)) * maille;
				const double ex = (static_cast<double>(gx) - rx) * pxParUnite, ey = (static_cast<double>(gy) - ry) * pxParUnite;
				if ((ex < 0.0 ? -ex : ex) < rayonFin && (ey < 0.0 ? -ey : ey) < rayonFin) {
					ux = gx;
					uy = gy;
					return NkPlanAppAccroche::NK_PlanAppAccroche_Grille;
				}
				return NkPlanAppAccroche::NK_PlanAppAccroche_Aucun;
			}
			/// « -0.5 », « +1 », « 2,25 » : des mètres signés ; faux si le texte n'est pas un nombre.
			bool LireMetres(const NkString &s, double &v) {
				v = 0.0;
				nk_size i = 0;
				bool moins = false;
				if (i < s.Length() && (s[i] == '+' || s[i] == '-')) {
					moins = s[i] == '-';
					++i;
				}
				if (i >= s.Length())
					return false;
				double f = 0.0;
				bool apres = false;
				for (; i < s.Length(); ++i) {
					const char ch = s[i];
					if (ch >= '0' && ch <= '9') {
						if (apres) {
							f *= 0.1;
							v += static_cast<double>(ch - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(ch - '0');
						}
					} else if ((ch == '.' || ch == ',') && !apres) {
						apres = true;
						f = 1.0;
					} else {
						return false;
					}
				}
				if (moins)
					v = -v;
				return true;
			}
			/// (26/12, lot 4) Les touches de l'image ajoutées à la longueur tapée : chiffres, virgule (ou point), un moins en
			/// tête si « signe » ; Retour arrière efface.
			void SaisirMetres(const nkgui::NkGuiContext &ui, NkString &s, bool signe) {
				for (nk_int32 q = 0; q < ui.input.charCount; ++q) {
					const nk_uint32 cp = ui.input.chars[q];
					if ((cp >= '0' && cp <= '9') || cp == ',' || cp == '.' || (signe && cp == '-' && s.Empty()))
						s += static_cast<char>(cp == '.' ? ',' : cp);
				}
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Backspace) && !s.Empty())
					s = s.SubStr(0, s.Length() - 1);
			}
			/// (26/12, lot 4) La longueur tapée en unités ; faux si elle est vide ou n'est pas un nombre.
			bool SaisieEnUnites(const NkString &s, nk_int64 &u) {
				double m = 0.0;
				if (!LireMetres(s, m))
					return false;
				u = plan::NkPlanRound(m * 10000.0);
				return true;
			}
			/// (26/12, lot 4) LE TRACÉ PAR LA LONGUEUR, après l'accrochage du second coin : Maj fige la première dimension
			/// bougée, puis la largeur et la profondeur tapées remplacent celles de la souris, dans le sens du geste (exactes).
			void AjusterTrace(const nkgui::NkGuiContext &ui, NkPlanAppEtat &e) {
				const nk_int64 sx1 = e.traceX1, sy1 = e.traceY1; // le coin sous la souris (accroché)
				const float32 dx = ui.input.mousePos.x - e.traceAppuiX, dy = ui.input.mousePos.y - e.traceAppuiY;
				const float32 adx = dx < 0.f ? -dx : dx, ady = dy < 0.f ? -dy : dy;
				if (e.axeBouge < 0 && (adx > 3.f || ady > 3.f))
					e.axeBouge = adx >= ady ? 0 : 1;
				if (ui.input.shiftDown && e.axeBouge >= 0 && !NkPlanAppMajIgnoree()) {
					if (!e.axeFige) { // à l'appui de Maj : la valeur qu'on voyait à l'image d'avant
						e.axeFige = true;
						e.axeValeur = e.axeBouge == 0 ? e.accrocheX : e.accrocheY;
					}
					(e.axeBouge == 0 ? e.traceX1 : e.traceY1) = e.axeValeur;
				} else {
					e.axeFige = false;
				}
				nk_int64 u = 0;
				if (!NkPlanAppSaisieTraceIgnoree()) {
					if (SaisieEnUnites(e.traceSaisie[0], u))
						e.traceX1 = e.traceX0 + (ui.input.mousePos.x < e.traceAppuiX ? -u : u);
					if (SaisieEnUnites(e.traceSaisie[1], u))
						e.traceY1 = e.traceY0 + (ui.input.mousePos.y > e.traceAppuiY ? -u : u);
				}
				// le repère et les guides ne montrent pas un calage que le coin ne suit plus
				if (e.traceX1 != sx1)
					e.guideX = false;
				if (e.traceY1 != sy1)
					e.guideY = false;
				if ((e.traceX1 != sx1 || e.traceY1 != sy1) && !e.guideX && !e.guideY)
					e.accroche = NkPlanAppAccroche::NK_PlanAppAccroche_Aucun;
			}

		} // namespace

		void NkPlanAppDessinerPlan(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t, NkPlanAppEmpreinte &emp) {
			emp.Remettre();
			Pinceau p{ui.DL(), emp, ui.font};
			// la souris : molette = zoom autour du centre, glisser = déplacer (seulement si le geste commence dans la vue)
			// (24/12) SAUF SUR UN MUR : l'appui à 6 px d'un bord de pièce saisit ce mur ; le glisser le promène au
			// pas de 5 cm (surligné, le déplacement écrit) ; le relâchement l'applique par la porte NkPlanAppDeplacerMur
			// (pièces voisines, portes, fenêtres et cotes suivent ; la maquette 3D est refaite). Le cadrage lu ici est celui
			// de l'image précédente, posé par le dessin du niveau.
			// (24/12, lot 2) L'OUTIL CHOISI au panneau : Sélection (un mur glissé comme avant ; l'appui DANS une
			// pièce, loin de ses murs, la saisit tout entière : elle se promène au pas de la souris, et le relâchement
			// l'applique par NkPlanAppDeplacerPiece) ; Porte et Fenêtre (le clic sur un mur y pose une porte de 0,90 m ou
			// une fenêtre de 1,20 m, centrée au pas de 10 cm au moins) ; Gomme (le clic sur une porte ou une fenêtre la
			// retire). Ailleurs, l'appui déplace la vue, quel que soit l'outil.
			const bool dedans = ui.InputHits(zone);
			const bool niveauVu = !(e.masse && e.doc.hasTerrain);
			const float32 sx = ui.input.mousePos.x, sy = ui.input.mousePos.y;
			const NkPlanAppOutil outil = e.outil;
			// (26/12) l'outil Pousser-tirer agit sur le volume ; sur le plan, il fait comme Sélection
			const bool selection = outil == NkPlanAppOutil::NK_PlanAppOutil_Selection || outil == NkPlanAppOutil::NK_PlanAppOutil_Pousser,
					   gomme = outil == NkPlanAppOutil::NK_PlanAppOutil_Gomme;
			// (25/12, lot 3) l'outil Pièce : l'appui hors des pièces commence un rectangle, le relâchement l'ajoute
			const bool outilPiece = outil == NkPlanAppOutil::NK_PlanAppOutil_Piece;
			const bool ouvrant = outil == NkPlanAppOutil::NK_PlanAppOutil_Porte || outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre;
			e.survol = NkPlanAppMur();
			e.ouvertureSurvol = NkPlanAppOuverture();
			// (26/12, lot 5) LE MUR CHOISI : la distance se tape tant que la souris est sur le plan (un champ du panneau
			// garde ses chiffres), Entrée le double, Échap le lâche
			if (e.murChoisi && (outil != NkPlanAppOutil::NK_PlanAppOutil_Selection || !niveauVu || e.choisiRevision != e.revision ||
								e.choisiBatiment != e.batiment || e.choisiNiveau != e.niveau))
				e.murChoisi = false;
			if (e.murChoisi && dedans && !e.glisseMur) {
				SaisirMetres(ui, e.doubleSaisie, false);
				nk_int64 u = 0;
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					e.murChoisi = false;
				} else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter) && !NkPlanAppSaisieTraceIgnoree() && SaisieEnUnites(e.doubleSaisie, u)) {
					const NkPlanAppMur m = e.choisi;
					e.murChoisi = !NkPlanAppDoublerMur(e, m, u); // refusé : le mur reste choisi, la distance est à retaper
					e.doubleSaisie = NkString();
				}
			}
			e.pieceSurvol = -1;
			if (niveauVu && dedans && !e.glisseMur && !e.glissePiece && !e.glisse2D && !e.tracePiece) {
				// (25/12, lot 3) la gomme vise une ouverture, sinon la pièce sous la souris ; l'outil Pièce ne vise rien.
				// Avant : if (gomme) ouverture ; else mur (l'outil Pièce aurait surligné les murs).
				if (gomme) {
					// une pièce n'est visée que loin de ses murs : un clic de gomme sur un mur sans ouverture ne retire
					// rien (le banc « outil_debranche » a vu l'escalier retiré par un clic sur son mur est)
					NkPlanAppMur mur;
					if (!NkPlanAppOuvertureSousPoint(e, sx, sy, e.ouvertureSurvol) && !NkPlanAppMurSousPoint(e, sx, sy, mur))
						e.pieceSurvol = NkPlanAppPieceSousPoint(e, sx, sy);
				} else if (!outilPiece) {
					(void)NkPlanAppMurSousPoint(e, sx, sy, e.survol);
				}
			}
			// (25/12, lot 3) le FANTÔME : avec Porte ou Fenêtre, le mur visé montre l'ouverture que le clic poserait, à sa
			// place exacte, et dit si elle serait acceptée (les mêmes règles que la pose, NkPlanAppOuvertureAdmise)
			e.fantome = false;
			e.fantomeAdmis = false;
			e.fantomeRaison = NkString();
			e.colonnePlan = NkPlanAppColonne(); // (27/12, lot 9) la fenêtre en colonne du fantôme, recalculée ci-dessous
			// après une pose, la pause dure tant que la souris reste à 3 px du clic (défaut vu dans le banc 12 : la porte
			// à peine posée était jugée par le fantôme, « Refusé » rouge écrit dessus)
			if (e.fantomeEnPause) {
				const float32 ddx = sx - e.pauseX, ddy = sy - e.pauseY;
				if (ddx * ddx + ddy * ddy > 9.f || !ouvrant)
					e.fantomeEnPause = false;
			}
			if (ouvrant && e.survol.trouve && e.cadrage.valide && e.cadrage.s > 0.0 && !NkPlanAppFantomeDebranche() && !e.fantomeEnPause) {
				e.fantome = true;
				e.fantomeMur = e.survol;
				e.fantomeLe = CentreVise(e.cadrage, e.survol, sx, sy);
				// (27/12, lot 9) une fenêtre se cale sur l'axe d'une fenêtre de l'étage voisin, avant d'être jugée
				if (outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre)
					(void)NkPlanAppCalerColonne(e, e.survol.sens, e.survol.pos, e.fantomeLe, &e.colonnePlan);
				e.fantomeAdmis = NkPlanAppOuvertureAdmise(e, outil == NkPlanAppOutil::NK_PlanAppOutil_Porte, e.survol.sens, e.survol.pos, e.fantomeLe, &e.fantomeRaison);
			}
			if (ui.input.mouseClicked[0] && dedans) {
				e.murChoisi = false; // (26/12, lot 5) un appui sur le plan lâche le mur choisi (le relâchement peut le reprendre)
				const nk_int32 piece = (niveauVu && selection && !e.survol.trouve) ? NkPlanAppPieceSousPoint(e, sx, sy) : -1;
				if (selection && e.survol.trouve) {
					e.glisseMur = true;
					e.murSaisie = NkString();
					e.saisi = e.survol;
					e.departX = sx;
					e.departY = sy;
					e.deltaMur = 0;
				} else if (piece >= 0) {
					e.glissePiece = true;
					e.pieceSaisie = static_cast<nk_size>(piece);
					e.departX = sx;
					e.departY = sy;
					e.deltaPX = e.deltaPY = 0;
				// (25/12, lot 3) seuls Porte et Fenêtre posent une ouverture ; avant : « !selection && !gomme »
				// } else if (!selection && !gomme && e.survol.trouve && e.cadrage.valide && e.cadrage.s > 0.0) {
				} else if (ouvrant && e.survol.trouve && e.cadrage.valide && e.cadrage.s > 0.0) {
					// le long du mur, la coordonnée visée (unités), arrondie au pas : y pour un mur vertical, x sinon
					// (25/12, lot 3) par CentreVise, que le fantôme lit aussi ; avant, le calcul était écrit ici :
					//   const double le = sens V ? c.my - (sy - c.cy) / c.s : c.mx + (sx - c.cx) / c.s;
					//   const nk_int64 pas = PasSouris(c, NK_PLAN_APP_PAS_OUVERTURE);
					//   const nk_int64 l = plan::NkPlanRound(le * 0.5 / pas) * pas;
					// (27/12, lot 9) l n'est plus const : une fenêtre se cale comme son fantôme. Avant :
					//   const nk_int64 l = CentreVise(e.cadrage, e.survol, sx, sy);
					nk_int64 l = CentreVise(e.cadrage, e.survol, sx, sy);
					if (outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre)
						(void)NkPlanAppCalerColonne(e, e.survol.sens, e.survol.pos, l, nullptr);
					const NkPlanAppMur m = e.survol;
					if (!NkPlanAppFantomeSansPause()) {
						e.fantomeEnPause = true; // le fantôme se tait jusqu'au prochain mouvement de la souris
						e.pauseX = sx;
						e.pauseY = sy;
					}
					if (outil == NkPlanAppOutil::NK_PlanAppOutil_Porte)
						(void)NkPlanAppAjouterPorte(e, m.sens, m.pos, l);
					else
						(void)NkPlanAppAjouterFenetre(e, m.sens, m.pos, l);
				} else if (gomme && e.ouvertureSurvol.trouve) {
					const NkPlanAppOuverture o = e.ouvertureSurvol;
					e.ouvertureSurvol = NkPlanAppOuverture(); // l'indice ne vaut plus rien après le retrait
					(void)NkPlanAppRetirerOuverture(e, o);
				} else if (gomme && e.pieceSurvol >= 0) {
					// (25/12, lot 3) la gomme dans une pièce, loin de ses ouvertures : la pièce est retirée
					const nk_size q = static_cast<nk_size>(e.pieceSurvol);
					e.pieceSurvol = -1; // le rang ne vaut plus rien après le retrait
					(void)NkPlanAppRetirerPiece(e, q);
				} else if (outilPiece && niveauVu && e.cadrage.valide && e.cadrage.s > 0.0 && NkPlanAppPieceSousPoint(e, sx, sy) < 0) {
					// (25/12, lot 3) l'outil Pièce hors des pièces : un rectangle commence, au pas de la souris
					e.tracePiece = true;
					// (26/12, lot 2) le premier coin accroche (extrémité, milieu, grille) ; avant :
					//   PointEnUnites(sx, sy, e.cadrage, PasSouris(e.cadrage, NK_PLAN_APP_PAS_MUR), e.traceX0, e.traceY0);
					e.accroche = Accrocher(e, sx, sy, false, e.traceX0, e.traceY0);
					e.accrocheX = e.traceX0;
					e.accrocheY = e.traceY0;
					// (26/12, lot 4) un tracé neuf : rien de tapé, rien de figé
					e.traceSaisie[0] = e.traceSaisie[1] = NkString();
					e.traceChamp = 0;
					e.axeBouge = -1;
					e.axeFige = false;
					e.traceAppuiX = sx;
					e.traceAppuiY = sy;
					e.traceX1 = e.traceX0;
					e.traceY1 = e.traceY0;
				} else {
					e.glisse2D = true;
				}
			}
			// (26/12, lot 5) LE DOUBLE-CLIC de l'outil Pièce dans une zone vide fermée par des murs : une pièce la remplit
			if (outilPiece && dedans && niveauVu && ui.input.mouseDoubleClicked[0] && e.cadrage.valide && e.cadrage.s > 0.0 &&
				NkPlanAppPieceSousPoint(e, sx, sy) < 0) {
				nk_int64 ux = 0, uy = 0;
				PointEnUnites(sx, sy, e.cadrage, 1, ux, uy);
				e.tracePiece = false; // l'appui du double-clic avait commencé un rectangle vide
				(void)NkPlanAppRemplirVide(e, ux, uy);
			}
			// (27/12, lot 10) LE DOUBLE-CLIC SUR UN MUR (outil Sélection) ouvre sa VUE DE FACE : un mur extérieur se regarde du
			// dehors, un mur intérieur du côté où l'on a cliqué. L'appui du double-clic avait saisi le mur : il est lâché.
			if (outil == NkPlanAppOutil::NK_PlanAppOutil_Selection && dedans && niveauVu && ui.input.mouseDoubleClicked[0] && e.survol.trouve &&
				e.cadrage.valide && e.cadrage.s > 0.0) {
				nk_int64 ux = 0, uy = 0;
				PointEnUnites(sx, sy, e.cadrage, 1, ux, uy);
				const nk_int64 cote = e.survol.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? ux - e.survol.pos : uy - e.survol.pos;
				if (NkPlanAppOuvrirElevation(e, e.survol, cote < 0 ? -1 : 1, "plan")) {
					e.glisseMur = false;
					e.deltaMur = 0;
				}
			}
			// (26/12, lot 2) le second coin accroche aussi (et à 45° du premier) ; sans tracé, l'outil Pièce montre déjà ce
			// qu'accrocherait un appui. Avant :
			//   if (e.tracePiece && e.cadrage.valide && e.cadrage.s > 0.0)
			//       PointEnUnites(sx, sy, e.cadrage, PasSouris(e.cadrage, NK_PLAN_APP_PAS_MUR), e.traceX1, e.traceY1);
			if (e.tracePiece && e.cadrage.valide && e.cadrage.s > 0.0) {
				// (26/12, lot 4) la longueur tapée : « ; », Tab ou Entrée passent de la largeur à la profondeur ; Entrée sur la
				// profondeur ajoute la pièce ; Échap abandonne
				bool suivant = false;
				for (nk_int32 q = 0; q < ui.input.charCount; ++q)
					suivant = suivant || ui.input.chars[q] == ';';
				SaisirMetres(ui, e.traceSaisie[e.traceChamp], false);
				const bool entree = ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter);
				bool valider = false;
				if (suivant)
					e.traceChamp = 1;
				else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Tab))
					e.traceChamp = 1 - e.traceChamp;
				else if (entree && e.traceChamp == 1)
					valider = true;
				else if (entree && !e.traceSaisie[0].Empty())
					e.traceChamp = 1;
				e.accroche = Accrocher(e, sx, sy, true, e.traceX1, e.traceY1);
				AjusterTrace(ui, e);
				e.accrocheX = e.traceX1;
				e.accrocheY = e.traceY1;
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					e.tracePiece = false;
					e.message = "Tracé abandonné.";
				} else if (valider) {
					const nk_int64 x0 = e.traceX0, y0 = e.traceY0, x1 = e.traceX1, y1 = e.traceY1;
					e.tracePiece = false;
					if (x0 != x1 && y0 != y1)
						(void)NkPlanAppAjouterPiece(e, x0, y0, x1, y1);
				}
			} else if (outilPiece && dedans && niveauVu && e.cadrage.valide && e.cadrage.s > 0.0) {
				e.accroche = Accrocher(e, sx, sy, false, e.accrocheX, e.accrocheY);
			} else {
				e.accroche = NkPlanAppAccroche::NK_PlanAppAccroche_Aucun;
			}
			if (e.glisseMur && e.cadrage.valide && e.cadrage.s > 0.0) {
				// l'écran en unités : un pixel vaut 1 / s demi-unités ; l'axe y de l'écran descend, celui du plan monte
				// (24/12, lot 2) au pas de la souris (5 cm, plus gros si le zoom le demande), plus au pas fixe :
				//   const double pas = static_cast<double>(NK_PLAN_APP_PAS_MUR);
				//   e.deltaMur = plan::NkPlanRound(unites / pas) * NK_PLAN_APP_PAS_MUR;
				const double px = e.saisi.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? static_cast<double>(sx - e.departX) : -static_cast<double>(sy - e.departY);
				e.deltaMur = PixelsEnUnites(px, e.cadrage, PasSouris(e.cadrage, NK_PLAN_APP_PAS_MUR));
				// (26/12, lot 3) PARALLÈLE : le mur glissé se cale à moins de 10 px sur la ligne d'un autre mur de même orientation
				// (un bord de pièce), et la ligne en pointillé le montre ; le déplacement appliqué est alors exact.
				// Contre-épreuve « guides_debranches ».
				e.guideMur = false;
				const plan::NkPlanLevel *nv = NkPlanAppNiveau(e);
				// (26/12, lot 6) seulement une fois le mur glissé (3 px) : un clic sur un mur à moins de 10 px d'un parallèle le
				// déplaçait au lieu de le choisir
				const float32 gx = sx - e.departX, gy = sy - e.departY;
				if (!NkPlanAppGuidesDebranches() && nv && gx * gx + gy * gy >= 9.f) {
					const bool vm = e.saisi.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const double brut = static_cast<double>(e.saisi.pos) + px / (2.0 * e.cadrage.s); // la position visée, en unités
					double meilleur = 10.0;
					for (nk_size i = 0; i < nv->rooms.Size(); ++i)
						for (nk_size k = 0; k < nv->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &r = nv->rooms[i].rects[k];
							const nk_int64 lignes[2] = {vm ? r.x0 : r.y0, vm ? r.x1 : r.y1};
							for (nk_int32 q = 0; q < 2; ++q) {
								if (lignes[q] == e.saisi.pos)
									continue;
								const double d = (static_cast<double>(lignes[q]) - brut) * 2.0 * e.cadrage.s;
								if ((d < 0.0 ? -d : d) < meilleur) {
									meilleur = d < 0.0 ? -d : d;
									e.guideMur = true;
									e.guideMurPos = lignes[q];
									const nk_int64 r0 = vm ? r.y0 : r.x0, r1 = vm ? r.y1 : r.x1;
									e.guideMurDe = r0 < e.saisi.de ? r0 : e.saisi.de;
									e.guideMurA = r1 > e.saisi.a ? r1 : e.saisi.a;
								}
							}
						}
					if (e.guideMur)
						e.deltaMur = e.guideMurPos - e.saisi.pos;
				}
				// (26/12, lot 4) la longueur tapée pendant le glisser : exacte, dans le sens du geste ou signée ; Entrée
				// l'applique, Échap abandonne
				SaisirMetres(ui, e.murSaisie, true);
				nk_int64 u = 0;
				if (!NkPlanAppSaisieTraceIgnoree() && SaisieEnUnites(e.murSaisie, u)) {
					e.deltaMur = e.murSaisie.CStr()[0] == '-' ? u : (px < 0.0 ? -u : u);
					e.guideMur = false;
				}
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					e.glisseMur = false;
					e.deltaMur = 0;
					e.message = "Déplacement du mur abandonné.";
				} else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter) && !e.murSaisie.Empty() && e.deltaMur != 0) {
					const NkPlanAppMur m = e.saisi;
					const nk_int64 d = e.deltaMur;
					e.glisseMur = false;
					e.guideMur = false;
					e.deltaMur = 0;
					(void)NkPlanAppDeplacerMur(e, m, d);
				}
			} else {
				e.guideMur = false;
			}
			if (e.glissePiece && e.cadrage.valide && e.cadrage.s > 0.0) {
				const nk_int64 pas = PasSouris(e.cadrage, NK_PLAN_APP_PAS_MUR);
				e.deltaPX = PixelsEnUnites(static_cast<double>(sx - e.departX), e.cadrage, pas);
				e.deltaPY = PixelsEnUnites(-static_cast<double>(sy - e.departY), e.cadrage, pas);
			}
			if (!ui.input.mouseDown[0]) {
				// (26/12, lot 5) un mur cliqué sans être glissé est CHOISI
				const float32 bx = sx - e.departX, by = sy - e.departY;
				if (e.glisseMur && e.deltaMur == 0 && bx * bx + by * by < 9.f && outil == NkPlanAppOutil::NK_PlanAppOutil_Selection) {
					e.murChoisi = true;
					e.choisi = e.saisi;
					e.choisiRevision = e.revision;
					e.choisiBatiment = e.batiment;
					e.choisiNiveau = e.niveau;
					e.doubleSaisie = NkString();
				}
				if (e.glisseMur && e.deltaMur != 0) {
					const NkPlanAppMur m = e.saisi;
					const nk_int64 d = e.deltaMur;
					e.glisseMur = false; // avant la porte : la reconstruction recadre, plus rien n'est tenu
					(void)NkPlanAppDeplacerMur(e, m, d);
				}
				if (e.glissePiece && (e.deltaPX != 0 || e.deltaPY != 0)) {
					const nk_size q = e.pieceSaisie;
					const nk_int64 dx = e.deltaPX, dy = e.deltaPY;
					e.glissePiece = false;
					(void)NkPlanAppDeplacerPiece(e, q, dx, dy);
				}
				if (e.tracePiece) {
					// (25/12, lot 3) le rectangle tracé devient une pièce (les refus sont dits par la porte)
					const nk_int64 x0 = e.traceX0, y0 = e.traceY0, x1 = e.traceX1, y1 = e.traceY1;
					e.tracePiece = false;
					if (x0 != x1 && y0 != y1)
						(void)NkPlanAppAjouterPiece(e, x0, y0, x1, y1);
				}
				e.glisseMur = false;
				e.deltaMur = 0;
				e.glissePiece = false;
				e.deltaPX = e.deltaPY = 0;
				e.glisse2D = false;
			}
			if (e.glisse2D) {
				e.panX += ui.input.mouseDelta.x;
				e.panY += ui.input.mouseDelta.y;
			}
			if (dedans && ui.input.wheel != 0.f) {
				const float32 k = ui.input.wheel > 0.f ? 1.15f : 1.f / 1.15f;
				e.zoom2D = e.zoom2D * k < 0.2f ? 0.2f : (e.zoom2D * k > 20.f ? 20.f : e.zoom2D * k);
				e.panX *= k;
				e.panY *= k;
			}
			e.cadrage.valide = false; // le dessin du niveau le repose ; le plan de masse ne se vise pas à la souris
			if (!niveauVu)
				DessinerMasse(p, zone, e, t); // (25/12, dispositions) avant : DessinerMasse(p, zone, e);
			else
				DessinerNiveau(p, zone, e, t);
		}

		bool NkPlanAppMurSousPoint(const NkPlanAppEtat &e, float32 x, float32 y, NkPlanAppMur &m) {
			m = NkPlanAppMur();
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !c.valide || c.s <= 0.0)
				return false;
			// le point de l'écran dans le plan (demi-unités), puis le bord de pièce le plus proche à 6 px près
			const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
			const double tolerance = 6.0 / c.s;
			double meilleur = tolerance;
			bool trouve = false;
			plan::NkPlanOrientation sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
			nk_int64 pos = 0, de = 0, a = 0;
			for (nk_size i = 0; i < n->rooms.Size(); ++i)
				for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
					const plan::NkPlanRect &r = n->rooms[i].rects[k];
					const double x0 = static_cast<double>(2 * r.x0), x1 = static_cast<double>(2 * r.x1);
					const double y0 = static_cast<double>(2 * r.y0), y1 = static_cast<double>(2 * r.y1);
					// les deux bords verticaux (x constant), puis les deux horizontaux
					for (int cote = 0; cote < 2; ++cote) {
						const double bx = cote == 0 ? x0 : x1;
						const double d = bx > xd ? bx - xd : xd - bx;
						if (yd >= y0 - tolerance && yd <= y1 + tolerance && d < meilleur) {
							meilleur = d;
							trouve = true;
							sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
							pos = cote == 0 ? r.x0 : r.x1;
							de = r.y0;
							a = r.y1;
						}
						const double by = cote == 0 ? y0 : y1;
						const double dh = by > yd ? by - yd : yd - by;
						if (xd >= x0 - tolerance && xd <= x1 + tolerance && dh < meilleur) {
							meilleur = dh;
							trouve = true;
							sens = plan::NkPlanOrientation::NK_PlanOrientation_H;
							pos = cote == 0 ? r.y0 : r.y1;
							de = r.x0;
							a = r.x1;
						}
					}
				}
			return trouve && NkPlanAppEtendreMur(*n, sens, pos, de, a, m);
		}

		nk_int32 NkPlanAppPieceSousPoint(const NkPlanAppEtat &e, float32 x, float32 y) {
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !c.valide || c.s <= 0.0)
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

		bool NkPlanAppOuvertureSousPoint(const NkPlanAppEtat &e, float32 x, float32 y, NkPlanAppOuverture &o) {
			o = NkPlanAppOuverture();
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !c.valide || c.s <= 0.0)
				return false;
			const double xd = c.mx + (static_cast<double>(x) - c.cx) / c.s, yd = c.my - (static_cast<double>(y) - c.cy) / c.s;
			double meilleur = 6.0 / c.s; // 6 px, en demi-unités
			// la distance du point au segment de l'ouverture (l'axe du mur sur sa largeur), en demi-unités
			auto distance = [&](plan::NkPlanOrientation se, nk_int64 po, nk_int64 ce, nk_int64 la) {
				const bool vert = se == plan::NkPlanOrientation::NK_PlanOrientation_V;
				const double travers = vert ? xd - static_cast<double>(2 * po) : yd - static_cast<double>(2 * po);
				const double le = vert ? yd : xd, d0 = static_cast<double>(2 * ce - la), d1 = static_cast<double>(2 * ce + la);
				const double dehors = le < d0 ? d0 - le : (le > d1 ? le - d1 : 0.0);
				const double t2 = travers < 0.0 ? -travers : travers;
				return t2 > dehors ? t2 : dehors; // la plus grande des deux : une boîte autour du segment, assez pour viser
			};
			for (nk_size i = 0; i < n->doors.Size(); ++i) {
				const plan::NkPlanDoor &p = n->doors[i];
				const double d = distance(p.orientation, p.pos, p.center, p.width);
				if (d < meilleur) {
					meilleur = d;
					o.trouve = true;
					o.porte = true;
					o.indice = i;
				}
			}
			for (nk_size i = 0; i < n->windows.Size(); ++i) {
				const plan::NkPlanWindow &f = n->windows[i];
				const double d = distance(f.orientation, f.pos, f.center, f.width);
				if (d < meilleur) {
					meilleur = d;
					o.trouve = true;
					o.porte = false;
					o.indice = i;
				}
			}
			return o.trouve;
		}

		bool NkPlanAppPointNomme(const NkPlanAppEtat &e, const char *nom, float32 &x, float32 &y) {
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			const NkPlanAppCadrage &c = e.cadrage;
			if (!n || !nom || !c.valide || c.s <= 0.0)
				return false;
			// « <pièce>.<côté>[+|-<mètres>] »
			const NkString tout(nom);
			nk_size point = tout.Length(), signe = tout.Length();
			for (nk_size i = 0; i < tout.Length(); ++i) {
				if (tout[i] == '.' && point == tout.Length())
					point = i;
				else if ((tout[i] == '+' || tout[i] == '-') && point < tout.Length() && signe == tout.Length())
					signe = i;
			}
			if (point == tout.Length())
				return false;
			// (24/12, lot 2) « <pièce>.centre[/x<±m>][/y<±m>] » : le centre de son premier rectangle, décalé
			const NkString suite = tout.SubStr(point + 1);
			if (suite.Length() >= 6 && suite.SubStr(0, 6) == "centre") {
				double dxm = 0.0, dym = 0.0;
				nk_size i = 6;
				while (i < suite.Length()) {
					if (suite[i] != '/' || i + 2 >= suite.Length())
						return false;
					const char axe = suite[i + 1];
					nk_size j = i + 2;
					while (j < suite.Length() && suite[j] != '/')
						++j;
					double v = 0.0;
					if ((axe != 'x' && axe != 'y') || !LireMetres(suite.SubStr(i + 2, j - i - 2), v))
						return false;
					if (axe == 'x')
						dxm = v;
					else
						dym = v;
					i = j;
				}
				const NkString idc = tout.SubStr(0, point);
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
			const NkString id = tout.SubStr(0, point), cote = tout.SubStr(point + 1, signe - point - 1);
			double decalage = 0.0; // mètres
			if (signe < tout.Length()) {
				// le nombre écrit après le signe (chiffres, et un point ou une virgule décimale)
				double v = 0.0, f = 0.0;
				bool apres = false;
				for (nk_size i = signe + 1; i < tout.Length(); ++i) {
					const char ch = tout[i];
					if (ch >= '0' && ch <= '9') {
						if (apres) {
							f *= 0.1;
							v += static_cast<double>(ch - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(ch - '0');
						}
					} else if ((ch == '.' || ch == ',') && !apres) {
						apres = true;
						f = 1.0;
					} else {
						return false;
					}
				}
				decalage = tout[signe] == '-' ? -v : v;
			}
			for (nk_size i = 0; i < n->rooms.Size(); ++i) {
				const plan::NkPlanRoom &q = n->rooms[i];
				if (!(q.id == id) || q.rects.Size() == 0)
					continue;
				const plan::NkPlanRect &r = q.rects[0];
				double xd = 0.0, yd = 0.0;
				bool vertical = true;
				if (cote == "est" || cote == "ouest") {
					xd = static_cast<double>(2 * (cote == "est" ? r.x1 : r.x0));
					yd = static_cast<double>(r.y0 + r.y1);
				} else if (cote == "nord" || cote == "sud") {
					vertical = false;
					xd = static_cast<double>(r.x0 + r.x1);
					yd = static_cast<double>(2 * (cote == "nord" ? r.y1 : r.y0));
				} else {
					return false;
				}
				// le départ, arrondi au pixel ; le décalage, en pixels entiers ajoutés au départ arrondi
				const double ex = c.cx + (xd - c.mx) * c.s, ey = c.cy - (yd - c.my) * c.s;
				const double rx = static_cast<double>(plan::NkPlanRound(ex)), ry = static_cast<double>(plan::NkPlanRound(ey));
				const double dpx = static_cast<double>(plan::NkPlanRound(decalage * static_cast<double>(plan::NK_PLAN_UNITS_PER_METER) * 2.0 * c.s));
				x = static_cast<float32>(vertical ? rx + dpx : rx) + 0.25f; // un quart de pixel : la troncature du script garde l'entier
				y = static_cast<float32>(vertical ? ry : ry - dpx) + 0.25f;
				return true;
			}
			return false;
		}

		bool NkPlanAppProjeter(const NkPlanAppCamera3D &c, float32 x, float32 y, float32 z, float32 &sx, float32 &sy) {
			// (26/12, lot 8) le calcul de « projeter » du dessin du volume, sorti pour la sonde : un seul site
			if (!c.valide)
				return false;
			const float32 vx = x - c.ex, vy = y - c.ey, vz = z - c.ez;
			const float32 zc = vx * c.fx + vy * c.fy + vz * c.fz;
			if (zc < 0.05f)
				return false;
			sx = c.ox + (vx * c.rx + vy * c.ry + vz * c.rz) / zc * c.focale;
			sy = c.oy - (vx * c.ux + vy * c.uy + vz * c.uz) / zc * c.focale;
			return true;
		}

		bool NkPlanAppPointMurVolume(const NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, double u, double z, float32 &sx, float32 &sy) {
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			if (!e.camera.valide || !n)
				return false;
			const bool vert = sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
			const float32 k = 1.f / 20000.f; // demi-unités -> mètres
			const float32 posM = static_cast<float32>(pos) / 10000.f, uM = static_cast<float32>(u);
			const float32 oeil = vert ? e.camera.ex : e.camera.ey;
			// la face tournée vers l'œil : celle d'une boîte de mur du niveau qui coupe la ligne à cet endroit (au-dessus ou
			// au-dessous d'une ouverture, c'est l'allège ou le linteau : la même face)
			float32 face = oeil > posM ? posM + 0.1f : posM - 0.1f;
			const nk_int32 rang = NkPlanAppRangNiveau(e);
			for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i) {
				const plan::NkPlanBox &b = e.maquette.boxes[i];
				if (b.level != rang || (b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Wall && b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Around_Opening))
					continue;
				const float32 lo = static_cast<float32>(vert ? b.x0 : b.y0) * k, hi = static_cast<float32>(vert ? b.x1 : b.y1) * k;
				const float32 l0 = static_cast<float32>(vert ? b.y0 : b.x0) * k, l1 = static_cast<float32>(vert ? b.y1 : b.x1) * k;
				if (lo <= posM && posM <= hi && l0 <= uM && uM <= l1) {
					face = oeil > hi ? hi : lo;
					break;
				}
			}
			const float32 zm = static_cast<float32>(n->z) / 10000.f + static_cast<float32>(z);
			return vert ? NkPlanAppProjeter(e.camera, face, uM, zm, sx, sy) : NkPlanAppProjeter(e.camera, uM, face, zm, sx, sy);
		}

		// (27/12, lot 10) L'ÉLÉVATION D'UN MUR, dessinée à la fin de ce fichier
		static void DessinerElevation(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t);
		static void DessinerVolumeDans(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t, NkPlanAppEmpreinte &emp);

		void NkPlanAppDessinerVolume(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t, NkPlanAppEmpreinte &emp) {
			// (27/12, lot 10) une élévation ouverte prend le haut de la zone du volume (56 %), le volume garde le bas : le plan, la
			// vue de face et le volume se voient ensemble. Le mur suit d'abord le document et le niveau montré.
			if (NkPlanAppSuivreElevation(e) && zone.h > 120.f) {
				const float32 hh = static_cast<float32>(static_cast<nk_int32>(zone.h * 0.56f));
				const NkRect haut{zone.x, zone.y, zone.w, hh - 3.f}, bas{zone.x, zone.y + hh + 3.f, zone.w, zone.h - hh - 3.f};
				e.elev.vx = bas.x, e.elev.vy = bas.y, e.elev.vw = bas.w, e.elev.vh = bas.h;
				DessinerElevation(ui, haut, e, t);
				DessinerVolumeDans(ui, bas, e, t, emp);
				return;
			}
			e.elev.cadre = false;
			DessinerVolumeDans(ui, zone, e, t, emp);
		}

		// (27/12, lot 10) le corps d'avant de NkPlanAppDessinerVolume, dans la zone qu'on lui donne (toute la zone du volume, ou
		// le bas quand une élévation est ouverte)
		static void DessinerVolumeDans(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t, NkPlanAppEmpreinte &emp) {
			emp.Remettre();
			e.camera.valide = false; // (26/12, lot 8) posée plus bas, si le volume est dessiné
			Pinceau p{ui.DL(), emp, ui.font};
			p.Rect(zone, Mul(t.panneau, 0.82f));
			Cache3D &c = LeCache();
			if (c.revision != e.revision) {
				Reconstruire3D(c, e.maquette);
				c.revision = e.revision;
			}
			if (c.vide || zone.w < 20.f || zone.h < 20.f) {
				p.Texte(zone.x + zone.w * 0.5f, zone.y + zone.h * 0.5f, NkString("Aucun volume"), t.texteDoux, 1);
				return;
			}
			// la souris : glisser = tourner autour du volume, molette = rapprocher
			const bool dedans = ui.InputHits(zone);
			// (26/12) LA POIGNÉE de la hauteur du niveau montré : un appui à 9 px d'elle la saisit, et ce glisser ne tourne pas
			// la caméra ; le glisser vertical change la hauteur au pas de 5 cm (montrée à côté, rien ne change dans le
			// document) ; le relâchement l'applique par la même porte que le panneau (NkPlanAppReglerHauteurNiveau : les
			// niveaux au-dessus suivent, une entrée d'annulation). Sa place et son échelle sont celles du dessin précédent,
			// comme le cadrage du plan. Contre-épreuves : « poignee_debranchee », « poignee_sans_pas ».
			{
				const float32 mx = ui.input.mousePos.x, my = ui.input.mousePos.y;
				const float32 ddx = mx - e.poigneeX, ddy = my - e.poigneeY;
				e.poigneeSurvol = e.poigneeValide && dedans && !e.masse && ddx * ddx + ddy * ddy <= 81.f;
				if (ui.input.mouseClicked[0] && e.poigneeSurvol && !NkPlanAppPoigneeDebranchee()) {
					if (const plan::NkPlanLevel *n = NkPlanAppNiveau(e)) {
						e.glisseHauteur = true;
						e.hauteurDepartX = mx;
						e.hauteurDepartY = my;
						e.hauteurAvant = n->h;
						e.deltaHauteur = 0;
					}
				}
				if (e.glisseHauteur) {
					if (e.poigneePxParM > 0.f && e.poigneeGain > 0.f) {
						// le déplacement de la souris projeté sur la verticale de la poignée à l'écran, en mètres (au gain du geste)
						// avant (banc 20) : / (ppm × ppm), soit un mètre par ppm pixels, 6,8 px de loin
						const double metres = (static_cast<double>(mx - e.hauteurDepartX) * e.poigneeVX + static_cast<double>(my - e.hauteurDepartY) * e.poigneeVY) /
											  (static_cast<double>(e.poigneePxParM) * e.poigneeGain);
						nk_int64 d = plan::NkPlanRound(metres * 10000.0);
						if (!NkPlanAppPoigneeSansPas())
							d = plan::NkPlanRound(static_cast<double>(d) / 500.0) * 500;
						if (e.hauteurAvant + d < 20000)
							d = 20000 - e.hauteurAvant;
						if (e.hauteurAvant + d > 80000)
							d = 80000 - e.hauteurAvant;
						e.deltaHauteur = d;
					}
					if (!ui.input.mouseDown[0]) {
						if (e.deltaHauteur != 0)
							(void)NkPlanAppReglerHauteurNiveau(e, static_cast<nk_size>(e.batiment), static_cast<nk_size>(e.niveau), e.hauteurAvant + e.deltaHauteur);
						e.glisseHauteur = false;
						e.deltaHauteur = 0;
					}
				}
			}
			// (26/12) LE POUSSER-TIRER (outil Pousser-tirer) : un appui sur la face désignée à l'image précédente (hors de la
			// poignée) commence le geste, et ce glisser ne tourne pas la caméra ; un appui dans le vide tourne comme avant.
			const bool outilPousser = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Pousser;
			if (outilPousser && ui.input.mouseClicked[0] && dedans && !e.glisseHauteur && !e.pousse &&
				e.faceSurvol.genre != NkPlanAppGenreFace::NK_PlanAppFace_Aucune) {
				e.pousse = true;
				e.faceTenue = e.faceSurvol;
				e.pousseDepartX = ui.input.mousePos.x;
				e.pousseDepartY = ui.input.mousePos.y;
				e.pousseDelta = 0;
				e.pousseSaisie = NkString();
				e.pousseGain = 0.f; // la normale à l'écran et le gain : plus bas, avec la caméra de cette image
			}
			// (26/12, lot 8) L'OUVERTURE TRACÉE SUR UN MUR (outils Porte et Fenêtre) : un appui sur la face de mur désignée à
			// l'image précédente commence le rectangle (son coin est repris plus bas, avec la caméra de cette image), et ce
			// glisser ne tourne pas la caméra ; un appui ailleurs tourne comme avant. Un autre outil, ou le plan de masse, lâche
			// le tracé.
			const bool outilOuvrant = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte || e.outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre;
			if (!outilOuvrant || e.masse)
				e.traceMur = false;
			const bool appuiMur = outilOuvrant && ui.input.mouseClicked[0] && dedans && !e.glisseHauteur && !e.traceMur && e.murVise && !e.masse;
			// avant (26/12) : if (ui.input.mouseClicked[0] && dedans) e.glisse3D = true;
			// puis (26/12, poignée) : if (ui.input.mouseClicked[0] && dedans && !e.glisseHauteur) e.glisse3D = true;
			// puis (26/12, pousser-tirer) : if (ui.input.mouseClicked[0] && dedans && !e.glisseHauteur && !e.pousse) e.glisse3D = true;
			if (ui.input.mouseClicked[0] && dedans && !e.glisseHauteur && !e.pousse && !appuiMur && !e.traceMur)
				e.glisse3D = true;
			if (!ui.input.mouseDown[0])
				e.glisse3D = false;
			if (e.glisse3D) {
				e.lacet -= ui.input.mouseDelta.x * 0.01f;
				e.tangage += ui.input.mouseDelta.y * 0.01f;
			}
			e.tangage = e.tangage < 0.05f ? 0.05f : (e.tangage > 1.5f ? 1.5f : e.tangage);
			const float32 dx = c.bx1 - c.bx0, dy = c.by1 - c.by0, dz = c.bz1 - c.bz0;
			const float32 diag = math::NkSqrt(dx * dx + dy * dy + dz * dz);
			if (e.distance <= 0.f)
				e.distance = diag * 1.35f;
			if (dedans && ui.input.wheel != 0.f)
				e.distance *= ui.input.wheel > 0.f ? 1.f / 1.12f : 1.12f;
			e.distance = e.distance < diag * 0.3f ? diag * 0.3f : (e.distance > diag * 6.f ? diag * 6.f : e.distance);
			// la caméra : elle regarde le centre du volume
			const float32 cxm = (c.bx0 + c.bx1) * 0.5f, cym = (c.by0 + c.by1) * 0.5f, czm = (c.bz0 + c.bz1) * 0.35f;
			const float32 ct = math::NkCos(e.tangage), st = math::NkSin(e.tangage);
			const float32 ex = cxm + e.distance * ct * math::NkCos(e.lacet), ey = cym + e.distance * ct * math::NkSin(e.lacet), ez = czm + e.distance * st;
			float32 fx = cxm - ex, fy = cym - ey, fz = czm - ez;
			const float32 lf = math::NkSqrt(fx * fx + fy * fy + fz * fz);
			fx /= lf, fy /= lf, fz /= lf;
			float32 rx = fy, ry = -fx, rz = 0.f; // droite = avant × haut (0, 0, 1)
			const float32 lr = math::NkSqrt(rx * rx + ry * ry);
			rx /= lr, ry /= lr;
			const float32 ux = ry * fz - rz * fy, uy = rz * fx - rx * fz, uz = rx * fy - ry * fx;
			const float32 focale = 0.5f * (zone.w < zone.h ? zone.w : zone.h) / 0.4663f; // champ de 50°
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
				cam.focale = focale, cam.ox = ox, cam.oy = oy;
				cam.valide = true;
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
			auto rayon = [&](float32 sx, float32 sy, float32 o[3], float32 d[3]) {
				o[0] = ex;
				o[1] = ey;
				o[2] = ez;
				const float32 a = (sx - ox) / focale, bb = -(sy - oy) / focale;
				d[0] = fx + a * rx + bb * ux;
				d[1] = fy + a * ry + bb * uy;
				d[2] = fz + a * rz + bb * uz;
			};
			// (27/12, lot 10) LE DOUBLE-CLIC sur la face d'un mur du niveau montré (outil Sélection) ouvre sa VUE DE FACE, regardée
			// du dehors (un mur extérieur) ou du côté de cette face (un mur intérieur). Le plan de masse n'en a pas.
			if (e.outil == NkPlanAppOutil::NK_PlanAppOutil_Selection && dedans && ui.input.mouseDoubleClicked[0] && !e.masse && !e.glisseHauteur) {
				float32 o[3], d[3];
				rayon(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				const NkPlanAppFace f = NkPlanAppFaceSousRayon(e, o, d);
				if (f.genre == NkPlanAppGenreFace::NK_PlanAppFace_Mur && f.axe < 2 && NkPlanAppOuvrirElevation(e, f.mur, f.signe, "volume"))
					e.glisse3D = false; // l'appui du double-clic ne fait pas tourner la caméra
			}
			auto normaleEcran = [&](const NkPlanAppFace &f, float32 &vx, float32 &vy) -> bool { // un mètre de normale, au milieu
				float32 c[3] = {0.f, 0.f, 0.f};
				for (nk_int32 q = 0; q < 4; ++q)
					for (nk_int32 kk = 0; kk < 3; ++kk)
						c[kk] += f.coins[q * 3 + kk] * 0.25f;
				float32 c2[3] = {c[0], c[1], c[2]};
				c2[f.axe] += static_cast<float32>(f.signe);
				derriere = false;
				const NkVec2 a = projeter(c[0], c[1], c[2]), b2 = projeter(c2[0], c2[1], c2[2]);
				if (derriere)
					return false;
				vx = b2.x - a.x;
				vy = b2.y - a.y;
				return true;
			};
			if (e.pousse) {
				if (e.pousseGain <= 0.f) { // au premier tour du geste : la normale à l'écran (unitaire) et le gain
					float32 vx = 0.f, vy = 0.f;
					const float32 l = normaleEcran(e.faceTenue, vx, vy) ? math::NkSqrt(vx * vx + vy * vy) : 0.f;
					e.pousseVX = l > 0.f ? vx / l : 0.f;
					e.pousseVY = l > 0.f ? vy / l : -1.f;
					e.pousseGain = l > 37.f ? l : 37.f;
				}
				// la longueur tapée pendant le geste : chiffres, virgule (ou point), un moins en tête ; Retour arrière efface
				for (nk_int32 q = 0; q < ui.input.charCount; ++q) {
					const nk_uint32 cp = ui.input.chars[q];
					if ((cp >= '0' && cp <= '9') || cp == ',' || cp == '.' || (cp == '-' && e.pousseSaisie.Empty()))
						e.pousseSaisie += static_cast<char>(cp == '.' ? ',' : cp);
				}
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Backspace) && !e.pousseSaisie.Empty())
					e.pousseSaisie = e.pousseSaisie.SubStr(0, e.pousseSaisie.Length() - 1);
				const double metres = (static_cast<double>(ui.input.mousePos.x - e.pousseDepartX) * e.pousseVX +
									   static_cast<double>(ui.input.mousePos.y - e.pousseDepartY) * e.pousseVY) /
									  static_cast<double>(e.pousseGain);
				e.pousseDelta = plan::NkPlanRound(metres * 10000.0 / 500.0) * 500;
				bool fin = false, appliquer = false;
				nk_int64 valeur = e.pousseDelta;
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					fin = true;
					e.message = "Pousser-tirer abandonné.";
				} else if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Enter) && !e.pousseSaisie.Empty() && !NkPlanAppSaisieIgnoree()) {
					// la longueur tapée, en mètres : dans le sens du geste (vers la normale s'il n'a pas bougé), ou signée
					double v = 0.0, fr = 0.1;
					bool virgule = false;
					for (nk_size q = 0; q < e.pousseSaisie.Length(); ++q) {
						const char ch = e.pousseSaisie.CStr()[q];
						if (ch == ',')
							virgule = true;
						else if (ch >= '0' && ch <= '9') {
							if (virgule) {
								v += (ch - '0') * fr;
								fr *= 0.1;
							} else
								v = v * 10.0 + (ch - '0');
						}
					}
					const nk_int64 u = plan::NkPlanRound(v * 10000.0);
					valeur = e.pousseSaisie.CStr()[0] == '-' ? -u : (e.pousseDelta < 0 ? -u : u);
					fin = appliquer = true;
				} else if (!ui.input.mouseDown[0]) {
					fin = true;
					appliquer = e.pousseDelta != 0;
				}
				if (fin) {
					if (appliquer) {
						NkString raison;
						if (NkPlanAppPousser(e, e.faceTenue, valeur, &raison)) {
							if (e.faceTenue.genre != NkPlanAppGenreFace::NK_PlanAppFace_Mur) // le mur écrit déjà son message
								e.message = NkString("Poussé de ") + (valeur > 0 ? "+" : "") + NkPlanAppMetres(valeur) + " m.";
						} else {
							e.message = raison.Empty() ? NkString("Refusé.") : raison;
						}
					}
					e.pousse = false;
					e.pousseDelta = 0;
					e.pousseSaisie = NkString();
					e.pousseGain = 0.f;
					e.faceTenue = NkPlanAppFace();
				}
			}
			// (26/12, lot 8) L'OUVERTURE TRACÉE SUR UN MUR, avec la caméra de cette image. Le point d'un rayon sur le plan d'une
			// face de mur : u le long du mur, z au-dessus du sol du niveau, au pas de 5 cm (unités).
			const plan::NkPlanLevel *nTrace = NkPlanAppNiveau(e);
			auto pointSurPlan = [&](float32 sx, float32 sy, nk_int32 axe, float32 plan0, nk_int64 &u, nk_int64 &z) -> bool {
				if (!nTrace || axe < 0 || axe > 1)
					return false;
				float32 o[3], d[3];
				rayon(sx, sy, o, d);
				if (d[axe] > -1e-6f && d[axe] < 1e-6f)
					return false;
				const float32 tt = (plan0 - o[axe]) / d[axe];
				if (tt <= 0.f)
					return false;
				const double pu = static_cast<double>(o[1 - axe] + d[1 - axe] * tt), pz = static_cast<double>(o[2] + d[2] * tt);
				u = plan::NkPlanRound(pu * 10000.0 / static_cast<double>(NK_PLAN_APP_PAS_MUR)) * NK_PLAN_APP_PAS_MUR;
				z = plan::NkPlanRound((pz * 10000.0 - static_cast<double>(nTrace->z)) / static_cast<double>(NK_PLAN_APP_PAS_MUR)) * NK_PLAN_APP_PAS_MUR;
				return true;
			};
			// les mesures du rectangle tenu : centre et largeur le long du mur ; allège et hauteur d'une fenêtre (une porte : du
			// sol à 2,10 m, le format ne dit pas sa hauteur)
			const bool porteTrace = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte;
			// (27/12, lot 10) le calcul est passé dans NkPlanAppMesurerTrace, que l'élévation lit aussi (un seul site). Avant, ici :
			//   const nk_int64 u0 = min(e.traceMurU0, e.traceMurU1), u1 = max(...) ; z0, z1 de même ; centre = (u0 + u1) / 2;
			//   // (27/12, lot 9) une fenêtre tracée se cale sur l'axe d'une fenêtre de l'étage voisin (la largeur tracée est gardée) :
			//   // le dessin et la pose au relâchement lisent tous deux ce centre
			//   e.colonneTrace = NkPlanAppColonne();
			//   if (!porteTrace) (void)NkPlanAppCalerColonne(e, e.murOuv.sens, e.murOuv.pos, centre, &e.colonneTrace);
			//   largeur = u1 - u0; allege = porteTrace ? 0 : z0; hauteur = porteTrace ? plan::NK_PLAN_PORTE_HAUTEUR : z1 - z0;
			auto mesuresTrace = [&](nk_int64 &centre, nk_int64 &largeur, nk_int64 &allege, nk_int64 &hauteur) {
				NkPlanAppMesurerTrace(e, porteTrace, e.murOuv.sens, e.murOuv.pos, e.traceMurU0, e.traceMurZ0, e.traceMurU1, e.traceMurZ1, centre, largeur, allege,
									  hauteur, &e.colonneTrace);
			};
			// un tracé de moins de 0,20 m (un clic sans glisser) ne pose rien (27/12, lot 10 : par NkPlanAppTracePetit ; avant, ici :
			//   return largeur < 2000 || (!porteTrace && hauteur < 2000);)
			auto tracePetit = [&](nk_int64 largeur, nk_int64 hauteur) { return NkPlanAppTracePetit(porteTrace, largeur, hauteur); };
			if (appuiMur) {
				float32 o[3], d[3];
				rayon(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				const NkPlanAppFace f = NkPlanAppFaceSousRayon(e, o, d);
				nk_int64 u = 0, z = 0;
				if (f.genre == NkPlanAppGenreFace::NK_PlanAppFace_Mur && f.axe < 2 &&
					pointSurPlan(ui.input.mousePos.x, ui.input.mousePos.y, f.axe, f.coins[f.axe], u, z)) {
					e.traceMur = true;
					e.murOuv = f.mur;
					e.murOuvAxe = f.axe;
					e.murOuvPlan = f.coins[f.axe];
					e.traceMurU0 = e.traceMurU1 = u;
					e.traceMurZ0 = e.traceMurZ1 = z;
				}
			}
			if (e.traceMur) {
				nk_int64 u = 0, z = 0;
				if (!nTrace) {
					e.traceMur = false;
				} else {
					if (pointSurPlan(ui.input.mousePos.x, ui.input.mousePos.y, e.murOuvAxe, e.murOuvPlan, u, z)) {
						e.traceMurU1 = u;
						e.traceMurZ1 = z;
					}
					if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
						e.traceMur = false;
						e.message = "Tracé abandonné.";
					} else if (!ui.input.mouseDown[0]) {
						e.traceMur = false;
						nk_int64 centre = 0, largeur = 0, allege = 0, hauteur = 0;
						mesuresTrace(centre, largeur, allege, hauteur);
						NkString raison;
						if (tracePetit(largeur, hauteur))
							e.message = "Tracé trop petit : rien n'est posé (appuyer sur le mur, glisser, relâcher).";
						else if (!NkPlanAppAjouterOuvertureTracee(e, porteTrace, e.murOuv.sens, e.murOuv.pos, centre, largeur, allege, hauteur, &raison))
							e.message = raison.Empty() ? NkString("Refusé.") : raison;
						nTrace = NkPlanAppNiveau(e); // le document a pu changer : on ne garde pas un pointeur de niveau au-delà
					}
				}
			}
			// le mur sous la souris (hors tracé, hors poignée, hors rotation)
			if (outilOuvrant && !e.traceMur && dedans && !e.poigneeSurvol && !e.glisse3D && !e.glisseHauteur && !e.masse && nTrace) {
				float32 o[3], d[3];
				rayon(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				const NkPlanAppFace f = NkPlanAppFaceSousRayon(e, o, d);
				e.murVise = f.genre == NkPlanAppGenreFace::NK_PlanAppFace_Mur && f.axe < 2 &&
							pointSurPlan(ui.input.mousePos.x, ui.input.mousePos.y, f.axe, f.coins[f.axe], e.murViseU, e.murViseZ);
				if (e.murVise) {
					e.murOuv = f.mur;
					e.murOuvAxe = f.axe;
					e.murOuvPlan = f.coins[f.axe];
				}
			} else if (!e.traceMur) {
				e.murVise = false;
			}
			// la face sous la souris (hors geste, hors poignée)
			if (outilPousser && !e.pousse && dedans && !e.poigneeSurvol && !e.glisse3D && !e.glisseHauteur) {
				float32 o[3], d[3];
				rayon(ui.input.mousePos.x, ui.input.mousePos.y, o, d);
				e.faceSurvol = NkPlanAppFaceSousRayon(e, o, d);
			} else if (!e.pousse) {
				e.faceSurvol = NkPlanAppFace();
			}
			// pour la sonde (NK_PLAN_SONDE) : un point de chaque genre de face poussable, quand la caméra a changé
			{
				static const bool sonde = []() {
					const char *v = env::GetEnvVar("NK_PLAN_SONDE");
					return v != nullptr && *v != '\0';
				}();
				if (sonde && (e.pointsRevision != e.revision || e.pointsCle[0] != e.lacet || e.pointsCle[1] != e.tangage || e.pointsCle[2] != e.distance ||
							  e.pointsCle[3] != zone.x + zone.w * 1000.f)) {
					e.pointsRevision = e.revision;
					e.pointsCle[0] = e.lacet;
					e.pointsCle[1] = e.tangage;
					e.pointsCle[2] = e.distance;
					e.pointsCle[3] = zone.x + zone.w * 1000.f;
					float32 sx[8] = {}, sy[8] = {};
					nk_int32 nb[8] = {};
					NkVector<NkVec2> pts[8]; // (26/12, lot 6) 8 genres ; avant : 7
					for (float32 yy = zone.y + 6.f; yy < zone.y + zone.h - 6.f; yy += 10.f)
						for (float32 xx = zone.x + 6.f; xx < zone.x + zone.w - 6.f; xx += 10.f) {
							float32 o[3], d[3];
							rayon(xx, yy, o, d);
							const NkPlanAppFace f = NkPlanAppFaceSousRayon(e, o, d);
							const nk_int32 g = static_cast<nk_int32>(f.genre);
							if (g <= 0 || g >= 8)
								continue;
							sx[g] += xx;
							sy[g] += yy;
							++nb[g];
							pts[g].PushBack(NkVec2{xx, yy});
						}
					// (26/12, lot 6) le haut d'un mur (0,20 m de large) passe entre les points de la grille : on le vise aussi sur
					// sa ligne, au dixième près
					const plan::NkPlanLevel *nm = NkPlanAppNiveau(e);
					for (nk_size i = 0; nm && i < nm->hauteursMurs.Size(); ++i) {
						const plan::NkPlanHauteurMur &h = nm->hauteursMurs[i];
						for (nk_int32 k = 1; k < 10; ++k) {
							const float32 le = static_cast<float32>(h.de + (h.a - h.de) * k / 10) / 10000.f, tr = static_cast<float32>(h.pos) / 10000.f;
							const bool vert = h.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
							derriere = false;
							const NkVec2 q = projeter(vert ? tr : le, vert ? le : tr, static_cast<float32>(nm->z + h.h) / 10000.f);
							if (derriere || q.x < zone.x || q.x >= zone.x + zone.w || q.y < zone.y || q.y >= zone.y + zone.h)
								continue;
							float32 o[3], d[3];
							rayon(q.x, q.y, o, d);
							if (NkPlanAppFaceSousRayon(e, o, d).genre != NkPlanAppGenreFace::NK_PlanAppFace_MurHaut)
								continue;
							sx[7] += q.x;
							sy[7] += q.y;
							++nb[7];
							pts[7].PushBack(q);
						}
					}
					for (nk_int32 g = 0; g < 8; ++g) {
						e.pointsFaces[g] = NkPlanAppPointFace();
						if (nb[g] == 0)
							continue;
						const float32 mxg = sx[g] / static_cast<float32>(nb[g]), myg = sy[g] / static_cast<float32>(nb[g]);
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
						rayon(pts[g][best].x, pts[g][best].y, o, d);
						const NkPlanAppFace f = NkPlanAppFaceSousRayon(e, o, d);
						if (!normaleEcran(f, vx, vy))
							continue;
						const float32 l = math::NkSqrt(vx * vx + vy * vy);
						NkPlanAppPointFace &pf = e.pointsFaces[g];
						pf.trouve = l > 0.f;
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
				NkColor teinteSol{198, 202, 192, 255};
				if (e.doc.hasTerrain) {
					g0x = 0.f, g0y = 0.f;
					g1x = static_cast<float32>(e.doc.terrain.width) / 10000.f;
					g1y = static_cast<float32>(e.doc.terrain.depth) / 10000.f;
					teinteSol = NkColor{190, 208, 172, 255};
				}
				derriere = false;
				const NkVec2 s4[4] = {projeter(g0x, g0y, 0.f), projeter(g1x, g0y, 0.f), projeter(g1x, g1y, 0.f), projeter(g0x, g1y, 0.f)};
				if (!derriere)
					p.Poly(s4, 4, teinteSol);
			}
			// les facettes tournées vers la caméra, projetées, triées du fond vers l'avant, ombrées par un soleil fixe
			const float32 lx = 0.45f, ly = -0.6f, lz = 0.66f, ll = math::NkSqrt(lx * lx + ly * ly + lz * lz);
			NkVector<NkVec2> ecran;
			NkVector<nk_int32> ordre, debut;
			NkVector<float32> profondeur;
			for (nk_size i = 0; i < c.facettes.Size(); ++i) {
				const Facette &f = c.facettes[i];
				if ((ex - f.cx) * f.nx + (ey - f.cy) * f.ny + (ez - f.cz) * f.nz <= 0.f && !f.verre)
					continue;
				derriere = false;
				const nk_int32 d0 = static_cast<nk_int32>(ecran.Size());
				for (nk_int32 k = 0; k < f.nb; ++k) {
					const nk_size v = static_cast<nk_size>(f.debut + k) * 3;
					ecran.PushBack(projeter(c.xyz[v], c.xyz[v + 1], c.xyz[v + 2]));
				}
				if (derriere) {
					ecran.Resize(static_cast<nk_size>(d0));
					continue;
				}
				const float32 qx = f.cx - ex, qy = f.cy - ey, qz = f.cz - ez;
				ordre.PushBack(static_cast<nk_int32>(i));
				debut.PushBack(d0);
				profondeur.PushBack(qx * qx + qy * qy + qz * qz);
			}
			NkVector<nk_int32> rang;
			for (nk_size i = 0; i < ordre.Size(); ++i)
				rang.PushBack(static_cast<nk_int32>(i));
			TrierParCle(rang, profondeur);
			for (nk_size r = rang.Size(); r-- > 0;) { // du plus loin au plus proche
				const nk_size j = static_cast<nk_size>(rang[r]);
				const Facette &f = c.facettes[static_cast<nk_size>(ordre[j])];
				float32 lum = (f.nx * lx + f.ny * ly + f.nz * lz) / ll;
				lum = 0.6f + 0.4f * (lum > 0.f ? lum : 0.f);
				const NkColor teinte = Mul(f.teinte, lum);
				const NkVec2 *pts = ecran.Data() + debut[j];
				p.Poly(pts, f.nb, teinte);
				if (!f.verre)
					p.Contour(pts, f.nb, NkColor{60, 56, 50, 70}, 1.f);
			}
			// (26/12) LE POUSSER-TIRER, dessiné : la face désignée (contour), ou la face tenue à sa place d'arrivée avec la cote
			// (ou la longueur tapée) ; une face qui ne se pousse pas dit pourquoi
			if (outilPousser) {
				const NkPlanAppFace &f = e.pousse ? e.faceTenue : e.faceSurvol;
				const bool poussable = f.genre != NkPlanAppGenreFace::NK_PlanAppFace_Aucune;
				if (poussable || !f.raison.Empty()) {
					const float32 dm = e.pousse ? static_cast<float32>(e.pousseDelta) / 10000.f : 0.f;
					NkVec2 q4[4];
					derriere = false;
					float32 mx4 = 0.f, my4 = 0.f;
					for (nk_int32 q = 0; q < 4; ++q) {
						float32 v3[3] = {f.coins[q * 3], f.coins[q * 3 + 1], f.coins[q * 3 + 2]};
						v3[f.axe] += static_cast<float32>(f.signe) * dm;
						q4[q] = projeter(v3[0], v3[1], v3[2]);
						mx4 += q4[q].x * 0.25f;
						my4 += q4[q].y * 0.25f;
					}
					if (!derriere) {
						if (poussable) {
							p.Poly(q4, 4, NkColor{t.accent.r, t.accent.g, t.accent.b, 70});
							p.Contour(q4, 4, t.accent, 2.5f);
						}
						const char *nomFace = "";
						switch (f.genre) {
							case NkPlanAppGenreFace::NK_PlanAppFace_Mur: nomFace = "Mur"; break;
							case NkPlanAppGenreFace::NK_PlanAppFace_Plafond: nomFace = "Plafond"; break;
							case NkPlanAppGenreFace::NK_PlanAppFace_Sol: nomFace = "Sol"; break;
							case NkPlanAppGenreFace::NK_PlanAppFace_OuvertureCote: nomFace = "Bord de l'ouverture"; break;
							case NkPlanAppGenreFace::NK_PlanAppFace_OuvertureHaut: nomFace = "Haut de la fenêtre"; break;
							case NkPlanAppGenreFace::NK_PlanAppFace_OuvertureBas: nomFace = "Bas de la fenêtre"; break;
							case NkPlanAppGenreFace::NK_PlanAppFace_MurHaut: nomFace = "Haut du mur"; break;
							default: break;
						}
						NkString s;
						if (e.pousse)
							s = e.pousseSaisie.Empty() ? NkString(nomFace) + " : " + (e.pousseDelta > 0 ? "+" : "") + NkPlanAppMetres(e.pousseDelta) + " m"
													   : NkString("Longueur : ") + e.pousseSaisie + " m (Entrée)";
						else
							s = poussable ? NkString(nomFace) + " : glisser pour pousser ou tirer, ou taper une longueur" : f.raison;
						const float32 lt = p.Largeur(s.CStr()), lh2 = p.Hauteur();
						const NkRect fondTexte{mx4 + 12.f, my4 - lh2 - 10.f, lt + 10.f, lh2 + 6.f};
						p.Rect(fondTexte, NkColor{255, 255, 255, 230});
						p.Texte(fondTexte.x + 5.f, fondTexte.y + 3.f, s, poussable ? NkColor{30, 30, 30, 255} : NkColor{150, 60, 50, 255});
					}
				}
			}
			// (26/12, lot 8) L'OUVERTURE TRACÉE, dessinée. Sous la souris : une croix sur le mur et où elle est (depuis le bout
			// du mur, au-dessus du sol). Tenue : le rectangle dans le plan du mur (vert s'il serait posé, rouge sinon, le refus
			// écrit) et ses cotes en direct : jusqu'aux deux bouts du mur et la largeur (une chaîne au-dessus de l'ouverture),
			// l'allège et la hauteur (à droite). La sonde compte les cotes dessinées (contre-épreuve « cotes_trace_absentes »).
			e.cotesTraceNombre = 0;
			e.pointillesTrace = 0; // (27/12, lot 9) les tirets du repère de la fenêtre en colonne
			for (nk_int32 q = 0; q < 5; ++q)
				e.cotesTrace[q] = 0;
			if (outilOuvrant && nTrace && (e.traceMur || e.murVise)) {
				const float32 zSol = static_cast<float32>(nTrace->z) / 10000.f;
				auto pointMur = [&](nk_int64 u, nk_int64 z) {
					const float32 um = static_cast<float32>(u) / 10000.f, zm = zSol + static_cast<float32>(z) / 10000.f;
					return e.murOuvAxe == 0 ? projeter(e.murOuvPlan, um, zm) : projeter(um, e.murOuvPlan, zm);
				};
				auto etiquette = [&](float32 x, float32 y, const NkString &s, const NkColor &c) {
					const float32 lt = p.Largeur(s.CStr()), lh2 = p.Hauteur();
					const NkRect r{x - lt * 0.5f - 4.f, y - lh2 * 0.5f - 2.f, lt + 8.f, lh2 + 4.f};
					p.Rect(r, NkColor{255, 255, 255, 230});
					p.Texte(r.x + 4.f, r.y + 2.f, s, c);
				};
				const NkColor teinteCote{40, 70, 150, 255};
				derriere = false;
				if (e.traceMur) {
					nk_int64 centre = 0, largeur = 0, allege = 0, hauteur = 0;
					mesuresTrace(centre, largeur, allege, hauteur);
					const nk_int64 u0 = centre - largeur / 2, u1 = centre + largeur / 2, z0 = allege, z1 = allege + hauteur;
					NkString refus;
					const bool petit = tracePetit(largeur, hauteur);
					const bool admis =
						!petit && NkPlanAppOuvertureTraceeAdmise(e, porteTrace, e.murOuv.sens, e.murOuv.pos, centre, largeur, allege, hauteur, &refus);
					const NkColor cr = admis ? NkColor{34, 139, 84, 255} : NkColor{196, 64, 52, 255};
					const NkVec2 q4[4] = {pointMur(u0, z0), pointMur(u1, z0), pointMur(u1, z1), pointMur(u0, z1)};
					if (!derriere) {
						p.Poly(q4, 4, NkColor{cr.r, cr.g, cr.b, 70});
						p.Contour(q4, 4, cr, 2.5f);
						// (27/12, lot 9) LA FENÊTRE EN COLONNE : calé sur l'axe d'une fenêtre de l'étage voisin, un pointillé violet
						// vertical sur le mur, de l'axe de cette fenêtre (son milieu en hauteur) au milieu du rectangle tracé
						const plan::NkPlanBuilding *bc = e.batiment >= 0 && static_cast<nk_size>(e.batiment) < e.doc.buildings.Size()
															 ? &e.doc.buildings[static_cast<nk_size>(e.batiment)]
															 : nullptr;
						const plan::NkPlanLevel *nv = bc && e.colonneTrace.trouve && e.colonneTrace.niveau >= 0 &&
																static_cast<nk_size>(e.colonneTrace.niveau) < bc->levels.Size()
															? &bc->levels[static_cast<nk_size>(e.colonneTrace.niveau)]
															: nullptr;
						if (nv && e.colonneTrace.fenetre < nv->windows.Size()) {
							const plan::NkPlanWindow &fv = nv->windows[e.colonneTrace.fenetre];
							const nk_int64 zv = nv->z + fv.sill + fv.height / 2 - nTrace->z; // au-dessus du sol du niveau montré (négatif : dessous)
							derriere = false;
							const NkVec2 a0 = pointMur(centre, zv), a1 = pointMur(centre, (z0 + z1) / 2);
							const float32 dxT = a1.x - a0.x, dyT = a1.y - a0.y;
							const float32 lT = math::NkSqrt(dxT * dxT + dyT * dyT);
							if (!derriere && lT >= 1.f) {
								const NkColor violet{120, 70, 180, 255};
								const nk_int32 nbT = lT > 10.f ? static_cast<nk_int32>(lT / 10.f) : 1;
								for (nk_int32 q = 0; q < nbT; ++q) {
									const float32 t0 = static_cast<float32>(q) / static_cast<float32>(nbT), t1 = t0 + 0.6f / static_cast<float32>(nbT);
									p.Trait(NkVec2{a0.x + dxT * t0, a0.y + dyT * t0}, NkVec2{a0.x + dxT * t1, a0.y + dyT * t1}, violet, 2.f);
								}
								e.pointillesTrace += nbT;
								etiquette(a0.x, a0.y, NkString("axe : ") + nv->shortName, violet);
							}
						}
						if (!NkPlanAppCotesTraceAbsentes()) {
							// une cote : le trait, deux traits d'arrêt, la valeur au milieu (rien pour une longueur nulle)
							auto cote = [&](nk_int64 ua, nk_int64 za, nk_int64 ub, nk_int64 zb, nk_int64 valeur, nk_int32 rangCote) {
								if (valeur <= 0)
									return;
								derriere = false;
								const NkVec2 a = pointMur(ua, za), b = pointMur(ub, zb);
								const float32 lx = b.x - a.x, ly = b.y - a.y, ll = math::NkSqrt(lx * lx + ly * ly);
								if (derriere || ll < 1.f)
									return;
								const float32 nx = -ly / ll * 4.f, ny = lx / ll * 4.f;
								p.Trait(a, b, teinteCote, 1.5f);
								p.Trait(NkVec2{a.x - nx, a.y - ny}, NkVec2{a.x + nx, a.y + ny}, teinteCote, 1.5f);
								p.Trait(NkVec2{b.x - nx, b.y - ny}, NkVec2{b.x + nx, b.y + ny}, teinteCote, 1.5f);
								etiquette((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, NkPlanAppMetres(valeur), teinteCote);
								e.cotesTrace[rangCote] = valeur;
								++e.cotesTraceNombre;
							};
							const nk_int64 zc = z1 + 3000, uc = u1 + 3000; // la chaîne 0,30 m au-dessus, les hauteurs 0,30 m à droite
							cote(e.murOuv.de, zc, u0, zc, u0 - e.murOuv.de, 0);
							cote(u1, zc, e.murOuv.a, zc, e.murOuv.a - u1, 1);
							if (!porteTrace)
								cote(uc, 0, uc, z0, z0, 2);
							cote(u0, zc, u1, zc, largeur, 3);
							cote(uc, z0, uc, z1, hauteur, 4);
						}
						NkString s;
						if (petit)
							s = "Tracé trop petit : glisser sur le mur";
						else if (!admis)
							s = refus;
						else if (porteTrace)
							s = NkString("Porte ") + NkPlanAppMetres(largeur) + " m × " + NkPlanAppMetres(hauteur) + " m : relâcher pour la poser";
						else
							s = NkString("Fenêtre ") + NkPlanAppMetres(largeur) + " m × " + NkPlanAppMetres(hauteur) + " m, allège " + NkPlanAppMetres(allege) +
								" m : relâcher pour la poser";
						float32 gx = q4[0].x, gy = q4[0].y;
						for (nk_int32 q = 1; q < 4; ++q) {
							gx = q4[q].x < gx ? q4[q].x : gx;
							gy = q4[q].y < gy ? q4[q].y : gy;
						}
						const float32 lt = p.Largeur(s.CStr()), lh2 = p.Hauteur();
						const float32 tx = gx + lt + 14.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : gx;
						const NkRect fondTexte{tx, gy - lh2 - 44.f, lt + 10.f, lh2 + 6.f};
						p.Rect(fondTexte, NkColor{255, 255, 255, 230});
						p.Texte(fondTexte.x + 5.f, fondTexte.y + 3.f, s, admis ? NkColor{30, 30, 30, 255} : cr);
					}
				} else {
					const NkVec2 c0 = pointMur(e.murViseU, e.murViseZ);
					if (!derriere) {
						p.Trait(NkVec2{c0.x - 7.f, c0.y}, NkVec2{c0.x + 7.f, c0.y}, t.accent, 2.f);
						p.Trait(NkVec2{c0.x, c0.y - 7.f}, NkVec2{c0.x, c0.y + 7.f}, t.accent, 2.f);
						const NkString s = NkString(porteTrace ? "Porte" : "Fenêtre") + " : appuyer puis glisser sur le mur (à " +
										   NkPlanAppMetres(e.murViseU - e.murOuv.de) + " m du bout, " + NkPlanAppMetres(e.murViseZ) + " m du sol)";
						const float32 lt = p.Largeur(s.CStr()), lh2 = p.Hauteur();
						const float32 tx = c0.x + 12.f + lt + 10.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : c0.x + 12.f;
						const NkRect fondTexte{tx, c0.y - lh2 - 16.f, lt + 10.f, lh2 + 6.f};
						p.Rect(fondTexte, NkColor{255, 255, 255, 230});
						p.Texte(fondTexte.x + 5.f, fondTexte.y + 3.f, s, NkColor{30, 30, 30, 255});
					}
				}
			}
			// (26/12) la POIGNÉE de la hauteur du niveau montré : au-dessus du milieu de ses murs, en haut de leur hauteur ;
			// tenue, elle monte ou descend du changement en cours, la hauteur écrite à côté. Sa place et son échelle (pixels
			// par mètre vertical) servent au geste de l'image suivante.
			e.poigneeValide = false;
			{
				const nk_int32 rangN = NkPlanAppRangNiveau(e);
				float32 wx0 = 0.f, wy0 = 0.f, wx1 = 0.f, wy1 = 0.f, wz1 = 0.f;
				bool aMur = false;
				const float32 k = 1.f / 20000.f; // demi-unités -> mètres
				for (nk_size i = 0; !e.masse && i < e.maquette.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.maquette.boxes[i];
					if (b.level != rangN || b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Wall)
						continue;
					const float32 x0 = static_cast<float32>(b.x0) * k, y0 = static_cast<float32>(b.y0) * k, x1 = static_cast<float32>(b.x1) * k,
								  y1 = static_cast<float32>(b.y1) * k, z1 = static_cast<float32>(b.z1) * k;
					wx0 = (!aMur || x0 < wx0) ? x0 : wx0;
					wy0 = (!aMur || y0 < wy0) ? y0 : wy0;
					wx1 = (!aMur || x1 > wx1) ? x1 : wx1;
					wy1 = (!aMur || y1 > wy1) ? y1 : wy1;
					wz1 = (!aMur || z1 > wz1) ? z1 : wz1;
					aMur = true;
				}
				if (aMur) {
					derriere = false;
					const NkVec2 T = projeter((wx0 + wx1) * 0.5f, (wy0 + wy1) * 0.5f, wz1);
					const NkVec2 U = projeter((wx0 + wx1) * 0.5f, (wy0 + wy1) * 0.5f, wz1 + 1.f);
					const float32 vx = U.x - T.x, vy = U.y - T.y;
					const float32 ppm = math::NkSqrt(vx * vx + vy * vy);
					if (!derriere && ppm > 1.f && T.x >= zone.x && T.x <= zone.x + zone.w && T.y >= zone.y && T.y <= zone.y + zone.h) {
						e.poigneeValide = true;
						e.poigneeX = T.x;
						e.poigneeY = T.y;
						e.poigneePxParM = ppm;
						e.poigneeVX = vx;
						e.poigneeVY = vy;
						// le gain du geste : au moins 37 px par mètre, pour que le pas de 5 cm vaille près de 2 px même de loin
						// (37 plutôt qu'un compte rond : un pixel n'est pas une fraction exacte du pas, si bien qu'un oubli de
						// l'arrondi au pas se voit toujours au banc)
						e.poigneeGain = ppm > 37.f ? ppm : 37.f;
						// tenue, elle suit la souris le long de sa verticale (au gain du geste)
						const float32 m = e.glisseHauteur ? static_cast<float32>(e.deltaHauteur) / 10000.f * e.poigneeGain / ppm : 0.f;
						const NkVec2 P{T.x + vx * m, T.y + vy * m};
						const NkColor fond{255, 255, 255, 255};
						if (e.glisseHauteur)
							p.Trait(T, P, t.accent, 2.f);
						const float32 rayon = (e.poigneeSurvol || e.glisseHauteur) ? 8.f : 6.f;
						NkVec2 disque[16];
						for (nk_int32 q = 0; q < 16; ++q) {
							const float32 a = static_cast<float32>(q) * 6.2831853f / 16.f;
							disque[q] = NkVec2{P.x + rayon * math::NkCos(a), P.y + rayon * math::NkSin(a)};
						}
						p.Poly(disque, 16, t.accent);
						p.Contour(disque, 16, fond, 1.5f);
						// les deux flèches : la poignée monte et descend
						const NkVec2 haut[3] = {{P.x, P.y - rayon - 9.f}, {P.x - 5.f, P.y - rayon - 3.f}, {P.x + 5.f, P.y - rayon - 3.f}};
						const NkVec2 bas[3] = {{P.x, P.y + rayon + 9.f}, {P.x + 5.f, P.y + rayon + 3.f}, {P.x - 5.f, P.y + rayon + 3.f}};
						p.Poly(haut, 3, t.accent);
						p.Poly(bas, 3, t.accent);
						if (e.poigneeSurvol || e.glisseHauteur) {
							const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
							const nk_int64 h0 = e.glisseHauteur ? e.hauteurAvant : (n ? n->h : 0);
							const NkString s = e.glisseHauteur && e.deltaHauteur != 0
												   ? NkString("Hauteur : ") + NkPlanAppMetres(h0) + " m, puis " + NkPlanAppMetres(h0 + e.deltaHauteur) + " m"
												   : NkString("Hauteur du niveau : ") + NkPlanAppMetres(h0) + " m (glisser)";
							const float32 lt = p.Largeur(s.CStr()), lh2 = p.Hauteur();
							const NkRect fondTexte{P.x + rayon + 8.f, P.y - lh2 * 0.5f - 3.f, lt + 10.f, lh2 + 6.f};
							p.Rect(fondTexte, NkColor{255, 255, 255, 230});
							p.Texte(fondTexte.x + 5.f, fondTexte.y + 3.f, s, NkColor{30, 30, 30, 255});
						}
					}
				}
			}
			p.dl.PopClipRect();
			const float32 lh = p.Hauteur();
			// (25/12, dispositions) la tête et le pied se taisent quand la disposition les écrit ailleurs
			if (!t.sansTete)
				p.Texte(zone.x + 12.f, zone.y + 8.f, NkString("Volume"), t.texte);
			if (!t.sansPied)
				p.Texte(zone.x + 12.f, zone.y + zone.h - lh - 8.f,
						NkString::Format("%d boîtes · %d solides · acrotères %.2f m³ · glisser : tourner · molette : rapprocher",
										 static_cast<int>(e.maquette.boxes.Size()), static_cast<int>(e.solides), e.volumeAcrotere),
						t.texteDoux);
		}

		// ── (27/12, lot 10) L'ÉLÉVATION D'UN MUR ────────────────────────────────────────────────────────────────────────
		// La vue de face du mur e.elev.mur du niveau montré, à plat et à l'échelle (un seul facteur pour la longueur et la
		// hauteur), regardée depuis le côté e.elev.cote. L'axe horizontal suit la caméra du volume (droite = avant × haut) :
		// l'élévation n'est pas le miroir de ce que le volume montre du même côté. On y voit les boîtes de la maquette sur ce
		// mur (la même maquette que le volume : murs, menuiseries, vitrages), le sol et le plafond du niveau, les portes et
		// fenêtres du document, les pièces derrière le mur, la longueur et la hauteur cotées, et en pointillé violet les axes des
		// fenêtres des niveaux voisins (le repère de la colonne, lot 9). Outils Porte et Fenêtre : appuyer, glisser, relâcher
		// trace une ouverture au pas de 5 cm, par les mêmes fonctions que sur la face d'un mur du volume (lot 8) : les mêmes
		// mesures (NkPlanAppMesurerTrace, calage en colonne compris), les mêmes refus, la même pose ; Échap abandonne.
		namespace {
			NkPlanAppEmpreinte &EmpreinteElev() {
				static NkPlanAppEmpreinte emp;
				return emp;
			}
		} // namespace

		const NkPlanAppEmpreinte &NkPlanAppEmpreinteElevation() {
			return EmpreinteElev();
		}

		bool NkPlanAppPointElevation(const NkPlanAppEtat &e, double u, double z, float32 &sx, float32 &sy) {
			const NkPlanAppElevation &v = e.elev;
			if (!v.ouverte || !v.cadre || v.s <= 0.0)
				return false;
			const double uu = u * 10000.0, zz = z * 10000.0;
			const double d = v.droite > 0 ? uu - static_cast<double>(v.mur.de) : static_cast<double>(v.mur.a) - uu;
			sx = v.x0 + static_cast<float32>(d * v.s);
			sy = v.ySol - static_cast<float32>(zz * v.s);
			return true;
		}

		static void DessinerElevation(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppEtat &e, const NkPlanAppTeintes &t) {
			NkPlanAppEmpreinte &emp = EmpreinteElev();
			emp.Remettre();
			Pinceau p{ui.DL(), emp, ui.font};
			NkPlanAppElevation &v = e.elev;
			v.zx = zone.x, v.zy = zone.y, v.zw = zone.w, v.zh = zone.h;
			v.cadre = false;
			v.vise = false;
			v.ouvertures = v.reperes = v.pointilles = v.cotesNombre = 0;
			for (nk_int32 q = 0; q < 5; ++q)
				v.cotes[q] = 0;
			const NkColor papier{246, 245, 241, 255}, encre{40, 40, 46, 255}, doux{125, 122, 115, 255}, violet{120, 70, 180, 255};
			const NkColor teinteCote{40, 70, 150, 255};
			p.Rect(zone, papier);
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			if (!n || v.mur.a <= v.mur.de)
				return;
			p.dl.PushClipRect(zone);
			const float32 lh = p.Hauteur();
			const bool dedans = ui.InputHits(zone);
			const float32 mx = ui.input.mousePos.x, my = ui.input.mousePos.y;
			const bool vert = v.mur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
			const nk_int64 de = v.mur.de, a = v.mur.a;
			auto etiquette = [&](float32 x, float32 y, const NkString &s, const NkColor &c) { // centrée sur (x, y), fond blanc
				const float32 lt = p.Largeur(s.CStr());
				const NkRect r{x - lt * 0.5f - 3.f, y - lh * 0.5f - 1.f, lt + 6.f, lh + 2.f};
				p.Rect(r, NkColor{255, 255, 255, 230});
				p.Texte(r.x + 3.f, r.y + 1.f, s, c);
			};

			// L'EN-TÊTE : le titre, et le bouton « Fermer » (un appui dessus puis le relâchement dessus ferment la vue)
			const float32 tete = lh + 12.f;
			p.Rect(NkRect{zone.x, zone.y, zone.w, tete}, NkColor{232, 230, 224, 255});
			const char *face = vert ? (v.cote > 0 ? "est" : "ouest") : (v.cote > 0 ? "nord" : "sud");
			p.Texte(zone.x + 10.f, zone.y + 6.f,
					NkString("Vue de face · face ") + face + " · " + (n->shortName.Empty() ? n->name : n->shortName) + " · " + NkPlanAppMetres(a - de) + " m × " +
						NkPlanAppMetres(n->h) + " m",
					encre);
			const NkString libFermer("Fermer");
			const float32 bw = p.Largeur(libFermer.CStr()) + 18.f, bh = lh + 4.f;
			v.fermerX = zone.x + zone.w - bw - 6.f, v.fermerY = zone.y + 4.f, v.fermerW = bw, v.fermerH = bh;
			const bool surFermer = dedans && mx >= v.fermerX && mx <= v.fermerX + bw && my >= v.fermerY && my <= v.fermerY + bh;
			p.Rect(NkRect{v.fermerX, v.fermerY, bw, bh}, surFermer ? NkColor{210, 205, 196, 255} : papier);
			p.Texte(v.fermerX + 9.f, v.fermerY + 2.f, libFermer, encre);
			if (ui.input.mouseClicked[0] && surFermer)
				v.fermerTenu = true;
			if (!ui.input.mouseDown[0] && v.fermerTenu) {
				v.fermerTenu = false;
				if (surFermer) {
					p.dl.PopClipRect();
					NkPlanAppFermerElevation(e);
					e.message = "Vue de face fermée.";
					return;
				}
			}

			// LE CADRAGE : la longueur du mur et le haut dessiné (le niveau, ou une boîte de ce mur plus haute, plus 0,60 m pour la
			// chaîne de cotes et un tracé qui dépasse) tiennent dans la zone, au même facteur ; les marges portent les cotes et les noms
			const nk_int32 rang = NkPlanAppRangNiveau(e);
			const nk_int64 axe2 = 2 * v.mur.pos; // demi-unités, comme les boîtes
			auto surCeMur = [&](const plan::NkPlanBox &b) {
				using G = plan::NkPlanBoxKind;
				const nk_int64 n0 = vert ? b.x0 : b.y0, n1 = vert ? b.x1 : b.y1, l0 = vert ? b.y0 : b.x0, l1 = vert ? b.y1 : b.x1;
				if (b.level != rang || n0 < axe2 - 4000 || n1 > axe2 + 4000 || l1 < 2 * (de - 3000) || l0 > 2 * (a + 3000))
					return false; // pas dans l'épaisseur de ce mur (0,20 m de part et d'autre de l'axe), ou loin de ses bouts
				return b.kind == G::NK_PlanBoxKind_Wall || b.kind == G::NK_PlanBoxKind_Low_Wall || b.kind == G::NK_PlanBoxKind_Around_Opening || b.kind == G::NK_PlanBoxKind_Joinery ||
					   b.kind == G::NK_PlanBoxKind_Glazing;
			};
			nk_int64 hautDessin = n->h;
			for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i)
				if (surCeMur(e.maquette.boxes[i])) {
					const nk_int64 zt = (e.maquette.boxes[i].z1 + 1) / 2 - n->z;
					hautDessin = zt > hautDessin ? zt : hautDessin;
				}
			// avant l'essai 10a : v.zMax = hautDessin + 6000 et margeH = tete + 28 (les étiquettes des axes, de la hauteur du niveau
			// et du tracé logeaient dans ces 0,60 m, et se couvraient) ; maintenant trois bandes de texte au-dessus du dessin, en pixels :
			// le texte du tracé sous l'en-tête, les étiquettes des axes, « hauteur du niveau »
			v.zMax = hautDessin + 1500;
			const nk_int64 L = a - de;
			const float32 margeG = 76.f, margeD = 40.f, margeH = tete + 3.f * lh + 26.f, margeB = 3.f * lh + 34.f; // margeG 64 avant l'essai 10a (« sol » y loge)
			const double aw = static_cast<double>(zone.w - margeG - margeD), ah = static_cast<double>(zone.h - margeH - margeB);
			if (aw < 40.0 || ah < 40.0) {
				p.Texte(zone.x + 10.f, zone.y + tete + 8.f, NkString("Vue de face : la zone est trop petite."), doux);
				p.dl.PopClipRect();
				return;
			}
			const double sL = aw / static_cast<double>(L), sZ = ah / static_cast<double>(v.zMax);
			v.s = sL < sZ ? sL : sZ;
			// la droite de l'écran est celle de la caméra du volume qui regarderait ce mur depuis ce côté : avant = -cote le long de
			// la normale, droite = avant × haut (le calcul de la caméra du volume) ; un mur vertical du plan (normale x) : u = y croît
			// vers la droite vu de l'est ; un mur horizontal (normale y) : u = x croît vers la droite vu du sud
			v.droite = vert ? v.cote : -v.cote;
			if (NkPlanAppElevationMiroir())
				v.droite = -v.droite; // la contre-épreuve : l'image en miroir de celle du volume
			v.x0 = zone.x + margeG + static_cast<float32>((aw - static_cast<double>(L) * v.s) * 0.5);
			v.ySol = zone.y + margeH + static_cast<float32>((ah + static_cast<double>(v.zMax) * v.s) * 0.5);
			v.cadre = true;
			auto X = [&](double u) { return v.x0 + static_cast<float32>((v.droite > 0 ? u - static_cast<double>(de) : static_cast<double>(a) - u) * v.s); };
			auto Y = [&](double z) { return v.ySol - static_cast<float32>(z * v.s); };
			auto versU = [&](float32 x) {
				const double d = static_cast<double>(x - v.x0) / v.s;
				const double u = v.droite > 0 ? static_cast<double>(de) + d : static_cast<double>(a) - d;
				return plan::NkPlanRound(u / static_cast<double>(NK_PLAN_APP_PAS_MUR)) * NK_PLAN_APP_PAS_MUR;
			};
			auto versZ = [&](float32 y) { return plan::NkPlanRound(static_cast<double>(v.ySol - y) / v.s / static_cast<double>(NK_PLAN_APP_PAS_MUR)) * NK_PLAN_APP_PAS_MUR; };

			// LA SOURIS (outils Porte et Fenêtre) : l'appui sur le dessin commence le rectangle, le glisser le tient, le relâchement le
			// pose par NkPlanAppAjouterOuvertureTracee (les règles du lot 8 : trop petit, mord, sort du niveau, mur intérieur...)
			const bool porte = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte;
			const bool outilOuvrant = porte || e.outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre;
			const bool surDessin = dedans && my > zone.y + tete && !surFermer;
			if (!outilOuvrant)
				v.trace = false;
			if (outilOuvrant && ui.input.mouseClicked[0] && surDessin && !v.trace) {
				v.trace = true;
				v.u0 = v.u1 = versU(mx);
				v.z0 = v.z1 = versZ(my);
			}
			if (v.trace) {
				v.u1 = versU(mx);
				v.z1 = versZ(my);
				if (ui.input.KeyPressed(nkgui::NkGuiKey::NK_GuiKey_Escape)) {
					v.trace = false;
					e.message = "Tracé abandonné.";
				} else if (!ui.input.mouseDown[0]) {
					v.trace = false;
					nk_int64 centre = 0, largeur = 0, allege = 0, hauteur = 0;
					NkPlanAppColonne col;
					NkPlanAppMesurerTrace(e, porte, v.mur.sens, v.mur.pos, v.u0, v.z0, v.u1, v.z1, centre, largeur, allege, hauteur, &col);
					NkString raison;
					if (NkPlanAppTracePetit(porte, largeur, hauteur))
						e.message = "Tracé trop petit : rien n'est posé (appuyer sur le mur, glisser, relâcher).";
					else if (!NkPlanAppAjouterOuvertureTracee(e, porte, v.mur.sens, v.mur.pos, centre, largeur, allege, hauteur, &raison))
						e.message = raison.Empty() ? NkString("Refusé.") : raison;
				}
			}
			n = NkPlanAppNiveau(e); // le document a pu changer : pas de pointeur de niveau gardé au-delà d'une pose
			if (!n) {
				p.dl.PopClipRect();
				return;
			}
			v.vise = outilOuvrant && !v.trace && surDessin;
			if (v.vise) {
				v.viseU = versU(mx);
				v.viseZ = versZ(my);
			}
			// le rectangle tenu, mesuré comme il serait posé (le centre calé en colonne pour une fenêtre), et jugé
			nk_int64 tCentre = 0, tLargeur = 0, tAllege = 0, tHauteur = 0;
			bool tPetit = true;
			v.admis = false;
			v.refus = NkString();
			v.colonne = NkPlanAppColonne();
			if (v.trace) {
				NkPlanAppMesurerTrace(e, porte, v.mur.sens, v.mur.pos, v.u0, v.z0, v.u1, v.z1, tCentre, tLargeur, tAllege, tHauteur, &v.colonne);
				tPetit = NkPlanAppTracePetit(porte, tLargeur, tHauteur);
				v.admis = !tPetit && NkPlanAppOuvertureTraceeAdmise(e, porte, v.mur.sens, v.mur.pos, tCentre, tLargeur, tAllege, tHauteur, &v.refus);
			}

			// LES BOÎTES DE CE MUR, celles de la maquette (le volume dessine les mêmes) : les murs, puis les menuiseries, puis les vitrages
			const NkColor teinteMur{222, 216, 204, 255}, bordMur{150, 140, 125, 255}, teinteMenuiserie{105, 92, 80, 255}, teinteVerre{176, 206, 228, 255};
			for (nk_int32 passe = 0; passe < 3; ++passe)
				for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i) {
					const plan::NkPlanBox &b = e.maquette.boxes[i];
					if (!surCeMur(b))
						continue;
					const nk_int32 genre = b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing ? 2 : (b.kind == plan::NkPlanBoxKind::NK_PlanBoxKind_Joinery ? 1 : 0);
					if (genre != passe)
						continue;
					const double l0 = static_cast<double>(vert ? b.y0 : b.x0) * 0.5, l1 = static_cast<double>(vert ? b.y1 : b.x1) * 0.5;
					const double z0 = static_cast<double>(b.z0) * 0.5 - static_cast<double>(n->z), z1 = static_cast<double>(b.z1) * 0.5 - static_cast<double>(n->z);
					float32 xa = X(l0), xb = X(l1);
					if (xa > xb) {
						const float32 w = xa;
						xa = xb;
						xb = w;
					}
					p.Rect(NkRect{xa, Y(z1), xb - xa, Y(z0) - Y(z1)}, passe == 0 ? teinteMur : (passe == 1 ? teinteMenuiserie : teinteVerre));
					if (passe == 0) {
						const NkVec2 q4[4] = {NkVec2{xa, Y(z0)}, NkVec2{xb, Y(z0)}, NkVec2{xb, Y(z1)}, NkVec2{xa, Y(z1)}};
						p.Contour(q4, 4, bordMur, 1.f);
					}
				}

			// LE SOL (trait épais, hachures dessous, son altitude) et LE PLAFOND du niveau (tirets, sa hauteur)
			const float32 xDe = X(static_cast<double>(de)), xA = X(static_cast<double>(a));
			const float32 xG = xDe < xA ? xDe : xA, xD = xDe < xA ? xA : xDe;
			const float32 deborde = static_cast<float32>(5000.0 * v.s);
			p.Trait(NkVec2{xG - deborde, v.ySol}, NkVec2{xD + deborde, v.ySol}, encre, 2.5f);
			for (float32 x = xG - deborde + 8.f; x <= xD + deborde; x += 12.f)
				p.Trait(NkVec2{x, v.ySol + 1.f}, NkVec2{x - 7.f, v.ySol + 8.f}, doux, 1.f);
			// les étiquettes que le texte du tracé ne doit pas couvrir (essai 10a, elevation_trace.png : il couvrait « axe : Rez »
			// et « hauteur du niveau »)
			NkRect evites[12];
			nk_int32 nEvites = 0;
			const float32 yPlafond = Y(static_cast<double>(n->h));
			for (float32 x = xG; x < xD; x += 14.f)
				p.Trait(NkVec2{x, yPlafond}, NkVec2{(x + 8.f < xD ? x + 8.f : xD), yPlafond}, doux, 1.f);
			// « hauteur du niveau » s'écrit après les axes des étages voisins, à une place qu'ils laissent libre (essai 10a,
			// elevation_volume.png : « axe : Étage » le couvrait) ; « sol » dans la marge gauche, avant le bout du mur : les noms des
			// pièces ne le touchent plus (essai 10a : « sol 0,00 mRangement », à zone.x + 6)
			const NkString sPlafond = NkString("hauteur du niveau ") + NkPlanAppMetres(n->h) + " m";
			p.Texte(xG - 4.f, v.ySol + 10.f, NkString("sol ") + NkPlanAppMetres(n->z) + " m", doux, 2);
			// la hauteur du niveau, cotée à gauche ; la longueur du mur, cotée sous les noms des pièces
			{
				const float32 xh = xG - 26.f, y0 = v.ySol, y1 = yPlafond;
				p.Trait(NkVec2{xh, y0}, NkVec2{xh, y1}, teinteCote, 1.2f);
				p.Trait(NkVec2{xh - 4.f, y0}, NkVec2{xh + 4.f, y0}, teinteCote, 1.2f);
				p.Trait(NkVec2{xh - 4.f, y1}, NkVec2{xh + 4.f, y1}, teinteCote, 1.2f);
				etiquette(xh, (y0 + y1) * 0.5f, NkPlanAppMetres(n->h), teinteCote);
				const float32 yl = v.ySol + lh + 24.f;
				p.Trait(NkVec2{xG, yl}, NkVec2{xD, yl}, teinteCote, 1.2f);
				p.Trait(NkVec2{xG, yl - 4.f}, NkVec2{xG, yl + 4.f}, teinteCote, 1.2f);
				p.Trait(NkVec2{xD, yl - 4.f}, NkVec2{xD, yl + 4.f}, teinteCote, 1.2f);
				etiquette((xG + xD) * 0.5f, yl, NkPlanAppMetres(L), teinteCote);
			}
			// les pièces DERRIÈRE le mur (celles qu'il borde du côté opposé au regard), leurs noms sous le sol, un trait à leurs bouts
			{
				const bool bordHaut = v.cote > 0; // regardé depuis les grandes coordonnées : la pièce est du côté des petites (son bord haut)
				for (nk_size i = 0; i < n->rooms.Size(); ++i)
					for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
						const plan::NkPlanRect &r = n->rooms[i].rects[k];
						const nk_int64 lp = vert ? (bordHaut ? r.x1 : r.x0) : (bordHaut ? r.y1 : r.y0);
						if (lp != v.mur.pos)
							continue;
						const nk_int64 r0 = (vert ? r.y0 : r.x0) > de ? (vert ? r.y0 : r.x0) : de, r1 = (vert ? r.y1 : r.x1) < a ? (vert ? r.y1 : r.x1) : a;
						if (r1 <= r0)
							continue;
						const float32 x0 = X(static_cast<double>(r0)), x1 = X(static_cast<double>(r1));
						p.Trait(NkVec2{x0, v.ySol}, NkVec2{x0, v.ySol + 7.f}, doux, 1.f);
						p.Trait(NkVec2{x1, v.ySol}, NkVec2{x1, v.ySol + 7.f}, doux, 1.f);
						const plan::NkPlanRoom &q = n->rooms[i];
						const NkString nom = q.name.Empty() ? q.id : q.name;
						const float32 place = x1 > x0 ? x1 - x0 : x0 - x1;
						if (p.Largeur(nom.CStr()) + 6.f < place)
							p.Texte((x0 + x1) * 0.5f, v.ySol + 10.f, nom, doux, 1);
					}
			}

			// LES PORTES ET FENÊTRES DU DOCUMENT sur ce mur (posées au plan, tracées sur le volume ou ici) : leur contour et leurs mesures
			auto ouverture = [&](bool estPorte, nk_int64 centre, nk_int64 largeur, nk_int64 z0, nk_int64 z1) {
				const nk_int64 u0 = centre - largeur / 2, u1 = centre + largeur / 2;
				float32 xa = X(static_cast<double>(u0)), xb = X(static_cast<double>(u1));
				if (xa > xb) {
					const float32 w = xa;
					xa = xb;
					xb = w;
				}
				const NkVec2 q4[4] = {NkVec2{xa, Y(static_cast<double>(z0))}, NkVec2{xb, Y(static_cast<double>(z0))}, NkVec2{xb, Y(static_cast<double>(z1))},
									  NkVec2{xa, Y(static_cast<double>(z1))}};
				p.Contour(q4, 4, encre, 1.5f);
				const NkString s = NkPlanAppMetres(largeur) + " × " + NkPlanAppMetres(z1 - z0);
				if (p.Largeur(s.CStr()) + 6.f < xb - xa)
					p.Texte((xa + xb) * 0.5f, Y(static_cast<double>(z1)) + 3.f, s, encre, 1);
				if (v.ouvertures < NK_PLAN_APP_ELEV_OUVERTURES_MAX) {
					NkPlanAppOuvertureElev &d = v.dessinees[static_cast<nk_size>(v.ouvertures)];
					d.porte = estPorte;
					d.u0 = u0, d.u1 = u1, d.z0 = z0, d.z1 = z1;
				}
				++v.ouvertures;
			};
			for (nk_size i = 0; i < n->doors.Size(); ++i) {
				const plan::NkPlanDoor &q = n->doors[i];
				if (q.orientation == v.mur.sens && q.pos == v.mur.pos && q.center >= de && q.center <= a)
					ouverture(true, q.center, q.width, 0, plan::NK_PLAN_DOOR_HEIGHT);
			}
			for (nk_size i = 0; i < n->windows.Size(); ++i) {
				const plan::NkPlanWindow &q = n->windows[i];
				if (q.orientation == v.mur.sens && q.pos == v.mur.pos && q.center >= de && q.center <= a)
					ouverture(false, q.center, q.width, q.sill, q.sill + q.height);
			}

			// LE REPÈRE DE LA COLONNE (lot 9) : l'axe de chaque fenêtre des niveaux voisins sur cette ligne, en pointillé violet sur
			// toute la hauteur dessinée, « axe : <niveau> » en haut ; celui sur lequel le tracé se cale, plus épais (ses tirets comptés)
			{
				nk_int32 dessous = -1, dessus = -1;
				NkPlanAppNiveauxVoisins(e, dessous, dessus);
				const plan::NkPlanBuilding &bat = e.doc.buildings[static_cast<nk_size>(e.batiment)];
				const nk_int32 voisins[2] = {dessous, dessus};
				// le bas des étiquettes des axes : au-dessus du dessin ET de « hauteur du niveau » (avant l'essai 10a :
				// Y(zMax) + lh + 2, dans le dessin, sur la hauteur du niveau)
				const float32 yDessin = Y(static_cast<double>(v.zMax)), yTextePlafond = yPlafond - lh - 6.f;
				const float32 yHaut = (yTextePlafond < yDessin ? yTextePlafond : yDessin) - 1.f;
				for (nk_int32 w = 0; w < 2; ++w) {
					if (voisins[w] < 0)
						continue;
					const plan::NkPlanLevel &nv = bat.levels[static_cast<nk_size>(voisins[w])];
					for (nk_size i = 0; i < nv.windows.Size(); ++i) {
						const plan::NkPlanWindow &f = nv.windows[i];
						const nk_int64 dl = f.pos > v.mur.pos ? f.pos - v.mur.pos : v.mur.pos - f.pos;
						if (f.orientation != v.mur.sens || dl > NK_PLAN_APP_COLONNE_LIGNE || f.center < de || f.center > a)
							continue;
						const bool calee = v.trace && v.colonne.trouve && v.colonne.niveau == voisins[w] && v.colonne.fenetre == i;
						const float32 x = X(static_cast<double>(f.center));
						nk_int32 tirets = 0;
						for (float32 y = yHaut; y < v.ySol; y += 12.f) {
							p.Trait(NkVec2{x, y}, NkVec2{x, (y + 6.f < v.ySol ? y + 6.f : v.ySol)}, violet, calee ? 2.5f : 1.2f);
							++tirets;
						}
						if (calee)
							v.pointilles += tirets;
						const NkString ea = NkString(calee ? "calée sur l'axe : " : "axe : ") + nv.shortName;
						const float32 ya = yHaut - lh * 0.5f - 1.f;
						etiquette(x, ya, ea, violet);
						if (nEvites < 12) {
							const float32 la = p.Largeur(ea.CStr());
							evites[nEvites++] = NkRect{x - la * 0.5f - 3.f, ya - lh * 0.5f - 1.f, la + 6.f, lh + 2.f};
						}
						++v.reperes;
					}
				}
			}

			// la hauteur du niveau, écrite au plafond : au bout droit, sinon au bout gauche, sinon sous le plafond ; jamais sous
			// l'étiquette d'un axe
			{
				const float32 ls = p.Largeur(sPlafond.CStr());
				const NkRect essais[3] = {NkRect{xD - ls - 2.f, yPlafond - lh - 3.f, ls + 4.f, lh + 2.f}, NkRect{xG - 2.f, yPlafond - lh - 3.f, ls + 4.f, lh + 2.f},
										  NkRect{xD - ls - 2.f, yPlafond + 2.f, ls + 4.f, lh + 2.f}};
				nk_int32 choix = 0;
				for (nk_int32 ci = 0; ci < 3; ++ci) {
					bool libre = true;
					for (nk_int32 k = 0; k < nEvites && libre; ++k) {
						const NkRect &re = evites[k];
						libre = !(essais[ci].x < re.x + re.w && essais[ci].x + essais[ci].w > re.x && essais[ci].y < re.y + re.h && essais[ci].y + essais[ci].h > re.y);
					}
					if (libre) {
						choix = ci;
						break;
					}
				}
				// sur le fond du papier : les pointillés des axes passent dessous (banc 10, elevation_volume.bmp : « ha|uteur »)
				p.Rect(essais[choix], papier);
				p.Texte(essais[choix].x + 2.f, essais[choix].y + 1.f, sPlafond, doux);
				if (nEvites < 12)
					evites[nEvites++] = essais[choix];
			}

			// LE RECTANGLE TENU : vert s'il serait posé, rouge sinon (le refus écrit), et ses cotes en direct : jusqu'aux deux bouts du
			// mur et la largeur (une chaîne 0,30 m au-dessus), l'allège et la hauteur (0,30 m à droite à l'écran)
			if (v.trace) {
				const nk_int64 u0 = tCentre - tLargeur / 2, u1 = tCentre + tLargeur / 2, z0 = tAllege, z1 = tAllege + tHauteur;
				const NkColor cr = v.admis ? NkColor{34, 139, 84, 255} : NkColor{196, 64, 52, 255};
				const NkVec2 q4[4] = {NkVec2{X(static_cast<double>(u0)), Y(static_cast<double>(z0))}, NkVec2{X(static_cast<double>(u1)), Y(static_cast<double>(z0))},
									  NkVec2{X(static_cast<double>(u1)), Y(static_cast<double>(z1))}, NkVec2{X(static_cast<double>(u0)), Y(static_cast<double>(z1))}};
				p.Poly(q4, 4, NkColor{cr.r, cr.g, cr.b, 70});
				p.Contour(q4, 4, cr, 2.5f);
				if (!NkPlanAppCotesElevationAbsentes()) {
					auto cote = [&](float32 ax, float32 ay, float32 bx, float32 by, nk_int64 valeur, nk_int32 rangCote) {
						if (valeur <= 0)
							return;
						const float32 lx = bx - ax, ly = by - ay, ll = math::NkSqrt(lx * lx + ly * ly);
						if (ll < 1.f)
							return;
						const float32 nx = -ly / ll * 4.f, ny = lx / ll * 4.f;
						p.Trait(NkVec2{ax, ay}, NkVec2{bx, by}, teinteCote, 1.5f);
						p.Trait(NkVec2{ax - nx, ay - ny}, NkVec2{ax + nx, ay + ny}, teinteCote, 1.5f);
						p.Trait(NkVec2{bx - nx, by - ny}, NkVec2{bx + nx, by + ny}, teinteCote, 1.5f);
						etiquette((ax + bx) * 0.5f, (ay + by) * 0.5f, NkPlanAppMetres(valeur), teinteCote);
						v.cotes[rangCote] = valeur;
						++v.cotesNombre;
					};
					const float32 yc = Y(static_cast<double>(z1 + 3000));
					cote(xDe, yc, X(static_cast<double>(u0)), yc, u0 - de, 0);
					cote(X(static_cast<double>(u1)), yc, xA, yc, a - u1, 1);
					const float32 xc = X(static_cast<double>(v.droite > 0 ? u1 + 3000 : u0 - 3000)); // à droite du rectangle, à l'écran
					if (!porte)
						cote(xc, v.ySol, xc, Y(static_cast<double>(z0)), z0, 2);
					cote(X(static_cast<double>(u0)), yc, X(static_cast<double>(u1)), yc, tLargeur, 3);
					cote(xc, Y(static_cast<double>(z0)), xc, Y(static_cast<double>(z1)), tHauteur, 4);
				}
				NkString s;
				if (tPetit)
					s = "Tracé trop petit : glisser sur le mur";
				else if (!v.admis)
					s = v.refus;
				else if (porte)
					s = NkString("Porte ") + NkPlanAppMetres(tLargeur) + " m × " + NkPlanAppMetres(tHauteur) + " m : relâcher pour la poser";
				else
					s = NkString("Fenêtre ") + NkPlanAppMetres(tLargeur) + " m × " + NkPlanAppMetres(tHauteur) + " m, allège " + NkPlanAppMetres(tAllege) +
						" m : relâcher pour la poser";
				const float32 lt = p.Largeur(s.CStr());
				const float32 gx = q4[0].x < q4[1].x ? q4[0].x : q4[1].x;
				const float32 tx = gx + lt + 14.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : (gx < zone.x + 4.f ? zone.x + 4.f : gx);
				const float32 ty0 = Y(static_cast<double>(z1 + 3000)) - lh - 16.f;
				float32 ty = ty0 < zone.y + tete + 2.f ? zone.y + tete + 2.f : ty0;
				// sur une étiquette (l'axe d'un étage voisin, la hauteur du niveau) : dans la bande sous l'en-tête, au-dessus de tout
				// le dessin (margeH y garde sa bande)
				for (nk_int32 k = 0; k < nEvites; ++k) {
					const NkRect &re = evites[k];
					if (tx < re.x + re.w && tx + lt + 10.f > re.x && ty < re.y + re.h && ty + lh + 6.f > re.y) {
						ty = zone.y + tete + 2.f;
						break;
					}
				}
				const NkRect fondTexte{tx, ty, lt + 10.f, lh + 6.f};
				p.Rect(fondTexte, NkColor{255, 255, 255, 235});
				p.Texte(fondTexte.x + 5.f, fondTexte.y + 3.f, s, v.admis ? NkColor{30, 30, 30, 255} : cr);
			} else if (v.vise) {
				// sous la souris : une croix, et où elle est (depuis le bout gauche du mur à l'écran, au-dessus du sol)
				const float32 cx = X(static_cast<double>(v.viseU)), cy = Y(static_cast<double>(v.viseZ));
				p.Trait(NkVec2{cx - 7.f, cy}, NkVec2{cx + 7.f, cy}, t.accent, 2.f);
				p.Trait(NkVec2{cx, cy - 7.f}, NkVec2{cx, cy + 7.f}, t.accent, 2.f);
				const nk_int64 depuisGauche = v.droite > 0 ? v.viseU - de : a - v.viseU;
				const NkString s = NkString(porte ? "Porte" : "Fenêtre") + " : appuyer puis glisser (à " + NkPlanAppMetres(depuisGauche) + " m du bout gauche, " +
								   NkPlanAppMetres(v.viseZ) + " m du sol)";
				const float32 lt = p.Largeur(s.CStr());
				const float32 tx = cx + 12.f + lt + 10.f > zone.x + zone.w ? zone.x + zone.w - lt - 14.f : cx + 12.f;
				const NkRect fondTexte{tx, cy - lh - 16.f, lt + 10.f, lh + 6.f};
				p.Rect(fondTexte, NkColor{255, 255, 255, 235});
				p.Texte(fondTexte.x + 5.f, fondTexte.y + 3.f, s, NkColor{30, 30, 30, 255});
			}

			// LE PIED : ce que font les outils ici, et un mètre à l'échelle
			{
				// (essai 10a, elevation_trace.png : l'aide longue passait sous le mètre) la forme courte quand la longue n'a pas la place
				const float32 m1 = static_cast<float32>(10000.0 * v.s), xb = zone.x + zone.w - 16.f, yb = zone.y + zone.h - 10.f;
				const float32 placeAide = xb - m1 - 14.f - (zone.x + 10.f);
				NkString aide = outilOuvrant ? NkString("Glisser trace l'ouverture (pas de 5 cm) · Échap abandonne · Ctrl+Z annule")
											 : NkString("Outils Porte ou Fenêtre : appuyer et glisser sur le mur pour tracer");
				if (p.Largeur(aide.CStr()) > placeAide)
					aide = outilOuvrant ? NkString("Glisser : tracer (5 cm) · Échap · Ctrl+Z") : NkString("Porte ou Fenêtre : glisser sur le mur");
				if (p.Largeur(aide.CStr()) <= placeAide)
					p.Texte(zone.x + 10.f, zone.y + zone.h - lh - 6.f, aide, doux);
				p.Trait(NkVec2{xb - m1, yb}, NkVec2{xb, yb}, encre, 2.f);
				p.Trait(NkVec2{xb - m1, yb - 4.f}, NkVec2{xb - m1, yb + 1.f}, encre, 1.5f);
				p.Trait(NkVec2{xb, yb - 4.f}, NkVec2{xb, yb + 1.f}, encre, 1.5f);
				p.Texte(xb - m1 * 0.5f, yb - lh - 4.f, NkString("1 m"), encre, 1);
			}
			p.dl.PopClipRect();
		}

	} // namespace planapp
} // namespace nkentseu
