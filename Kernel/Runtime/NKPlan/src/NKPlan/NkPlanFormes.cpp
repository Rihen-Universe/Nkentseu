// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanFormes.cpp — la géométrie des formes (version 3) et la volée des escaliers droits (voir l'en-tête).
// =============================================================================
#include "NKPlan/NkPlanFormes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace plan {

		double NkPlanSin(double a) {
			return math::NkSin(a);
		}
		double NkPlanCos(double a) {
			return math::NkCos(a);
		}
		double NkPlanRacine(double v) {
			return v <= 0.0 ? 0.0 : math::NkSqrt(v);
		}
		double NkPlanAsin(double v) {
			return math::NkAsin(v < -1.0 ? -1.0 : (v > 1.0 ? 1.0 : v));
		}

		nk_int32 NkPlanSegments(double balayage) {
			const double pas = 2.0 * NK_PLAN_PI / static_cast<double>(NK_PLAN_SEGMENTS_TOUR);
			const double b = balayage < 0.0 ? -balayage : balayage;
			nk_int32 n = static_cast<nk_int32>(b / pas - 1e-9) + 1;
			return n < 2 ? 2 : n;
		}

		nk_int64 NkPlanFormeEpaisseur(const NkPlanDocument &doc, const NkPlanForme &f) {
			return f.epaisseur > 0 ? f.epaisseur : doc.murExt;
		}

		nk_int64 NkPlanFormeRayon(const NkPlanForme &f) {
			return NkPlanMutationActive() == NkPlanMutation::NK_FORME_CERCLE_DIAMETRE ? f.r / 2 : f.r;
		}

		double NkPlanAireDemi(const NkVector<NkPlanPoint> &p) {
			double s = 0.0;
			for (nk_size i = 0; i < p.Size(); ++i) {
				const NkPlanPoint &a = p[i], &b = p[(i + 1) % p.Size()];
				s += static_cast<double>(a.x) * static_cast<double>(b.y) - static_cast<double>(b.x) * static_cast<double>(a.y);
			}
			return s / 2.0 * 0.25e-8; // une demi-unité² = (0,5e-4 m)²
		}

		void NkPlanFormeContour(const NkPlanForme &f, nk_int64 retraitDemi, NkVector<NkPlanPoint> &sortie) {
			sortie.Clear();
			if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE) {
				const double rho = static_cast<double>(2 * NkPlanFormeRayon(f) - retraitDemi);
				for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k) {
					const double t = 2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR);
					sortie.PushBack(NkPlanPoint{NkPlanArrondi(static_cast<double>(2 * f.cx) + rho * NkPlanCos(t)),
												NkPlanArrondi(static_cast<double>(2 * f.cy) + rho * NkPlanSin(t))});
				}
				return;
			}
			if (f.genre != NkPlanGenreForme::NK_SALLE_POLY)
				return;
			// les sommets en demi-unités, remis dans le sens trigonométrique
			NkVector<NkPlanPoint> p;
			for (nk_size i = 0; i < f.points.Size(); ++i)
				p.PushBack(NkPlanPoint{2 * f.points[i].x, 2 * f.points[i].y});
			if (NkPlanAireDemi(p) < 0.0)
				for (nk_size i = 0, j = p.Size() - 1; i < j; ++i, --j) {
					const NkPlanPoint t = p[i];
					p[i] = p[j];
					p[j] = t;
				}
			const nk_size n = p.Size();
			const double d = static_cast<double>(retraitDemi);
			for (nk_size i = 0; i < n; ++i) {
				const NkPlanPoint &a = p[(i + n - 1) % n], &b = p[i], &c = p[(i + 1) % n];
				// les normales intérieures (à gauche, sens trigonométrique) des deux côtés qui se rencontrent en b
				double ux = static_cast<double>(b.x - a.x), uy = static_cast<double>(b.y - a.y);
				double vx = static_cast<double>(c.x - b.x), vy = static_cast<double>(c.y - b.y);
				const double lu = NkPlanRacine(ux * ux + uy * uy), lv = NkPlanRacine(vx * vx + vy * vy);
				const double n1x = -uy / lu, n1y = ux / lu, n2x = -vy / lv, n2y = vx / lv;
				const double k = d / (1.0 + n1x * n2x + n1y * n2y); // l'onglet : les deux côtés décalés se coupent là
				sortie.PushBack(NkPlanPoint{NkPlanArrondi(static_cast<double>(b.x) + k * (n1x + n2x)),
											NkPlanArrondi(static_cast<double>(b.y) + k * (n1y + n2y))});
			}
		}

		double NkPlanAireUnionDemi(const NkVector<NkVector<NkPlanPoint>> &polys) {
			// (FORMES-4) les côtés en réels (des entiers exacts : les produits restent sous 2^53), polygone par polygone
			struct Cote {
				double ax, ay, bx, by;
			};
			NkVector<Cote> cotes;
			NkVector<nk_size> debut; // le premier côté de chaque polygone ; debut[i + 1] : la fin du polygone i
			NkVector<double> xs;	 // les bornes des tranches
			for (nk_size i = 0; i < polys.Size(); ++i) {
				debut.PushBack(cotes.Size());
				const NkVector<NkPlanPoint> &p = polys[i];
				if (p.Size() < 3)
					continue;
				for (nk_size k = 0; k < p.Size(); ++k) {
					const NkPlanPoint &a = p[k], &b = p[(k + 1) % p.Size()];
					cotes.PushBack(Cote{static_cast<double>(a.x), static_cast<double>(a.y), static_cast<double>(b.x), static_cast<double>(b.y)});
					xs.PushBack(static_cast<double>(a.x));
				}
			}
			debut.PushBack(cotes.Size());
			// les croisements de deux côtés, strictement à l'intérieur des deux (aux bouts : déjà des sommets)
			for (nk_size i = 0; i < cotes.Size(); ++i)
				for (nk_size j = i + 1; j < cotes.Size(); ++j) {
					const Cote &u = cotes[i], &v = cotes[j];
					const double rx = u.bx - u.ax, ry = u.by - u.ay, sx = v.bx - v.ax, sy = v.by - v.ay;
					const double den = rx * sy - ry * sx;
					if (den > -0.5 && den < 0.5) // parallèles (entiers : le déterminant est entier)
						continue;
					const double qx = v.ax - u.ax, qy = v.ay - u.ay;
					const double tu = (qx * sy - qy * sx) / den, tv = (qx * ry - qy * rx) / den;
					if (tu > 0.0 && tu < 1.0 && tv > 0.0 && tv < 1.0)
						xs.PushBack(u.ax + tu * rx);
				}
			auto trier = [](NkVector<double> &t) { // par insertion : quelques centaines de valeurs
				for (nk_size i = 1; i < t.Size(); ++i) {
					const double x = t[i];
					nk_size j = i;
					while (j > 0 && t[j - 1] > x) {
						t[j] = t[j - 1];
						--j;
					}
					t[j] = x;
				}
			};
			trier(xs);
			double aire = 0.0;
			NkVector<double> ys, deb, fin;
			for (nk_size k = 0; k + 1 < xs.Size(); ++k) {
				const double x0 = xs[k], x1 = xs[k + 1];
				if (x1 - x0 < 1e-9)
					continue;
				// au milieu de la tranche : aucun sommet, aucun croisement ; chaque polygone y coupe des segments (pair-impair)
				const double xm = (x0 + x1) / 2.0;
				deb.Clear();
				fin.Clear();
				for (nk_size i = 0; i + 1 < debut.Size(); ++i) {
					ys.Clear();
					for (nk_size c = debut[i]; c < debut[i + 1]; ++c) {
						const Cote &s = cotes[c];
						if ((s.ax < xm) != (s.bx < xm))
							ys.PushBack(s.ay + (xm - s.ax) * (s.by - s.ay) / (s.bx - s.ax));
					}
					trier(ys);
					for (nk_size m = 0; m + 1 < ys.Size(); m += 2) {
						deb.PushBack(ys[m]);
						fin.PushBack(ys[m + 1]);
					}
				}
				// l'union des segments : triés par leur début, fusionnés
				for (nk_size i = 1; i < deb.Size(); ++i) {
					const double a = deb[i], z = fin[i];
					nk_size j = i;
					while (j > 0 && deb[j - 1] > a) {
						deb[j] = deb[j - 1];
						fin[j] = fin[j - 1];
						--j;
					}
					deb[j] = a;
					fin[j] = z;
				}
				double longueur = 0.0;
				for (nk_size i = 0; i < deb.Size();) {
					const double a = deb[i];
					double z = fin[i];
					nk_size j = i + 1;
					while (j < deb.Size() && deb[j] <= z) {
						z = fin[j] > z ? fin[j] : z;
						++j;
					}
					longueur += z - a;
					i = j;
				}
				aire += longueur * (x1 - x0);
			}
			return aire;
		}

		void NkPlanFormeSol(const NkPlanDocument &doc, const NkPlanForme &f, NkVector<NkPlanPoint> &sortie) {
			const bool brut = f.genre == NkPlanGenreForme::NK_SALLE_POLY &&
							  NkPlanMutationActive() == NkPlanMutation::NK_FORME_POLY_SANS_RETRAIT;
			// la demi-épaisseur du mur, en coordonnées doublées, vaut l'épaisseur en unités
			NkPlanFormeContour(f, brut ? 0 : NkPlanFormeEpaisseur(doc, f), sortie);
		}

		nk_int64 NkPlanMarchesDroites(const NkPlanNiveau &n) {
			return (n.h + 1799) / 1800 > 8 ? (n.h + 1799) / 1800 : 8; // 18 cm au plus, 8 au moins
		}

		bool NkPlanVoleeDroite(const NkPlanDocument &doc, const NkPlanNiveau &n, const NkVector<NkPlanMurDeduit> &M,
							   const NkPlanPiece &q, NkPlanRect &R, bool &longY, bool &versPlus) {
			// (23/12, soir) déplacé tel quel du dessin (NkPlanDessin.cpp, « 4 bis »), pour que la maquette pose ses
			// marches sur la même volée que le dessin
			const bool sansGarde = NkPlanMutationActive() == NkPlanMutation::NK_DESSIN_MEUBLES_SANS_GARDE;
			const nk_int64 retrait = sansGarde ? 0 : (doc.murExt > doc.murInt ? doc.murExt : doc.murInt) / 2 + 300;
			if (q.rects.Empty())
				return false;
			NkVector<NkPlanRect> portesZ; // la zone de chaque porte
			for (nk_size i = 0; i < n.portes.Size(); ++i) {
				const NkPlanPorte &d = n.portes[i];
				const nk_int64 a = d.centre - d.largeur / 2, z = d.centre + d.largeur / 2;
				portesZ.PushBack(d.sens == NkPlanSens::NK_V ? NkPlanRect{d.pos - d.largeur, a, d.pos + d.largeur, z}
														   : NkPlanRect{a, d.pos - d.largeur, z, d.pos + d.largeur});
			}
			auto coupe = [](const NkPlanRect &a, const NkPlanRect &b) {
				return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1;
			};
			// le plus grand rectangle de la pièce, rentré du demi-mur et d'une marge
			nk_size g = 0;
			for (nk_size k = 1; k < q.rects.Size(); ++k)
				if ((q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0) >
					(q.rects[g].x1 - q.rects[g].x0) * (q.rects[g].y1 - q.rects[g].y0))
					g = k;
			R = NkPlanRect{q.rects[g].x0 + retrait, q.rects[g].y0 + retrait, q.rects[g].x1 - retrait, q.rects[g].y1 - retrait};
			if (R.x1 <= R.x0 || R.y1 <= R.y0)
				return false;
			// le sens de montée : écrit dans le plan (version 2, « monte ») ou, sans lui, le long du grand côté
			// vers +x ou +y (première version : toujours ainsi, le format ne le disait pas)
			const NkString sensM = NkPlanMutationActive() == NkPlanMutation::NK_ESCALIER_MONTE_IGNORE ? NkString() : q.monte;
			longY = sensM.Empty() ? R.y1 - R.y0 >= R.x1 - R.x0 : (sensM == "+y" || sensM == "-y");
			versPlus = !(sensM == "-x" || sensM == "-y");
			// le palier : la volée s'arrête avant la zone d'une porte, par le bout le plus proche
			for (nk_size k = 0; k < portesZ.Size() && !sansGarde; ++k) {
				if (!coupe(R, portesZ[k]))
					continue;
				if (longY) {
					if (portesZ[k].y0 + portesZ[k].y1 < R.y0 + R.y1)
						R.y0 = portesZ[k].y1 > R.y0 ? portesZ[k].y1 : R.y0;
					else
						R.y1 = portesZ[k].y0 < R.y1 ? portesZ[k].y0 : R.y1;
				} else {
					if (portesZ[k].x0 + portesZ[k].x1 < R.x0 + R.x1)
						R.x0 = portesZ[k].x1 > R.x0 ? portesZ[k].x1 : R.x0;
					else
						R.x1 = portesZ[k].x0 < R.x1 ? portesZ[k].x0 : R.x1;
				}
			}
			const nk_int64 giron = 2800; // 0,28 m
			if ((longY ? R.y1 - R.y0 : R.x1 - R.x0) < 2 * giron)
				return false;
			if (!sansGarde) { // la volée ne touche ni une porte ni un mur
				for (nk_size i = 0; i < portesZ.Size(); ++i)
					if (coupe(R, portesZ[i]))
						return false;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (coupe(NkPlanRect{2 * R.x0, 2 * R.y0, 2 * R.x1, 2 * R.y1}, M[i].r2))
						return false;
			}
			return true;
		}

		void NkPlanOuvertureBornes(const NkPlanForme &f, const NkPlanOuvertureCourbe &o, double &t0, double &t1) {
			const nk_int64 r = f.genre == NkPlanGenreForme::NK_SALLE_CERCLE ? NkPlanFormeRayon(f) : f.r;
			const double demi = static_cast<double>(o.largeur) / (2.0 * static_cast<double>(r));
			const double tc = NkPlanRadians(o.angle);
			t0 = tc - demi;
			t1 = tc + demi;
		}

		bool NkPlanPolyCote(const NkPlanForme &f, nk_int32 cote, nk_int64 e, NkPlanCotePoly &c) {
			const nk_size n = f.points.Size();
			if (f.genre != NkPlanGenreForme::NK_SALLE_POLY || cote < 1 || static_cast<nk_size>(cote) > n || n < 3)
				return false;
			const nk_size ia = static_cast<nk_size>(cote - 1), ib = static_cast<nk_size>(cote) % n;
			c.ax = static_cast<double>(2 * f.points[ia].x), c.ay = static_cast<double>(2 * f.points[ia].y);
			c.bx = static_cast<double>(2 * f.points[ib].x), c.by = static_cast<double>(2 * f.points[ib].y);
			c.longueur = NkPlanRacine((c.bx - c.ax) * (c.bx - c.ax) + (c.by - c.ay) * (c.by - c.ay));
			c.ux = (c.bx - c.ax) / c.longueur, c.uy = (c.by - c.ay) / c.longueur;
			// la normale vers le dehors : à l'opposé du centre des sommets
			double gx = 0.0, gy = 0.0;
			for (nk_size i = 0; i < n; ++i)
				gx += static_cast<double>(2 * f.points[i].x), gy += static_cast<double>(2 * f.points[i].y);
			gx /= static_cast<double>(n), gy /= static_cast<double>(n);
			c.nx = c.uy, c.ny = -c.ux;
			if (c.nx * (gx - c.ax) + c.ny * (gy - c.ay) > 0.0)
				c.nx = -c.nx, c.ny = -c.ny;
			// les coins : les contours décalés sont dans le sens trigonométrique ; le sommet écrit j y est le j-ième, ou
			// le (n - 1 - j)-ième si les sommets sont écrits dans le sens horaire
			NkVector<NkPlanPoint> dehors, dedans, p;
			NkPlanFormeContour(f, -e, dehors);
			NkPlanFormeContour(f, e, dedans);
			for (nk_size i = 0; i < n; ++i)
				p.PushBack(NkPlanPoint{2 * f.points[i].x, 2 * f.points[i].y});
			const bool inverse = NkPlanAireDemi(p) < 0.0;
			const nk_size ja = inverse ? n - 1 - ia : ia, jb = inverse ? n - 1 - ib : ib;
			c.coins[0] = dehors[ja], c.coins[1] = dehors[jb], c.coins[2] = dedans[jb], c.coins[3] = dedans[ja];
			auto s = [&](const NkPlanPoint &q) { return (static_cast<double>(q.x) - c.ax) * c.ux + (static_cast<double>(q.y) - c.ay) * c.uy; };
			const double a0 = s(c.coins[0]), a1 = s(c.coins[3]), b0 = s(c.coins[1]), b1 = s(c.coins[2]);
			c.sMin = a0 > a1 ? a0 : a1;
			c.sMax = b0 < b1 ? b0 : b1;
			return true;
		}

		NkPlanPoint NkPlanCotePoint(const NkPlanCotePoly &c, double s, double d) {
			return NkPlanPoint{NkPlanArrondi(c.ax + c.ux * s + c.nx * d), NkPlanArrondi(c.ay + c.uy * s + c.ny * d)};
		}

	} // namespace plan
} // namespace nkentseu
