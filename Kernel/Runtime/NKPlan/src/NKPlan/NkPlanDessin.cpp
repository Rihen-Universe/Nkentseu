// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanDessin.cpp — le dessin 2D (voir l'en-tête). Tout est en entiers : les longueurs réelles en
// dix-millièmes de mètre, la feuille en centièmes de millimètre ; le SVG écrit des millimètres à deux décimales.
// La feuille reprend la charte du prototype Python des maisons (feuille.py, 22/12/2026) : A3 paysage, cadre,
// titre bleu pétrole, cartouche « RIHEN », nord, échelle graphique.
// =============================================================================
#include "NKPlan/NkPlanDessin.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanFeuille.h"
#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanFormes.h"

namespace nkentseu {
	namespace plan {
		// (23/12/2026) La feuille, ses unités, les usages, le repère et le cartouche vivaient ici dans un espace anonyme :
		// déplacés tels quels dans NkPlanFeuille.h, pour que les façades et les coupes dessinent sur la même feuille.
		using namespace feuille;

		namespace {
			// ---------------- (23/12, soir, version 3) LES FORMES sur le plan d'un niveau
			const char *NomGenre(NkPlanGenreForme g) {
				switch (g) {
					case NkPlanGenreForme::NK_SALLE_CERCLE:
						return "salle_ronde";
					case NkPlanGenreForme::NK_SALLE_POLY:
						return "salle_polygonale";
					case NkPlanGenreForme::NK_MUR_ARC:
						return "mur_arc";
					case NkPlanGenreForme::NK_COLONNE:
						return "colonne";
					case NkPlanGenreForme::NK_COUPOLE:
						return "coupole";
					case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
						return "toit_deux_pans";
					case NkPlanGenreForme::NK_TOIT_QUATRE_PANS:
						return "toit_quatre_pans";
					case NkPlanGenreForme::NK_ESCALIER_TOURNANT:
						return "escalier_tournant";
					case NkPlanGenreForme::NK_TOIT_VOUTE:
						return "toit_voute";
				}
				return "forme";
			}
			NkPlanPoint PolaireD(double cx2, double cy2, double r, double t) {
				return NkPlanPoint{NkPlanArrondi(cx2 + r * NkPlanCos(t)), NkPlanArrondi(cy2 + r * NkPlanSin(t))};
			}
			/// Les points d'un arc (demi-unités) de t0 à t1 (dans ce sens), au prorata d'un tour.
			void ArcD(NkVector<NkPlanPoint> &p, double cx2, double cy2, double r, double t0, double t1) {
				const nk_int32 ns = NkPlanSegments(t1 - t0);
				for (nk_int32 k = 0; k <= ns; ++k)
					p.PushBack(PolaireD(cx2, cy2, r, t0 + (t1 - t0) * static_cast<double>(k) / static_cast<double>(ns)));
			}
			/// Un secteur de couronne (demi-unités) : l'arc extérieur de t0 à t1, puis l'intérieur en revenant.
			void SecteurD(NkVector<NkPlanPoint> &p, double cx2, double cy2, double r0, double r1, double t0, double t1) {
				p.Clear();
				ArcD(p, cx2, cy2, r1, t0, t1);
				NkVector<NkPlanPoint> q;
				if (r0 > 0.0)
					ArcD(q, cx2, cy2, r0, t0, t1);
				else
					q.PushBack(NkPlanPoint{NkPlanArrondi(cx2), NkPlanArrondi(cy2)});
				for (nk_size i = q.Size(); i-- > 0;)
					p.PushBack(q[i]);
			}
			/// Une polyligne réelle (demi-unités).
			void PolyligneD(Feuille &f, const NkVector<NkPlanPoint> &p, const char *trait, const char *epaisseur, const NkString &extra) {
				NkString &o = f.o;
				o += "<polyline points=\"";
				for (nk_size i = 0; i < p.Size(); ++i) {
					if (i)
						o += " ";
					o += C(f.ox + DivArr(p[i].x * 10, 2 * f.ech)) + "," + C(f.oy - DivArr(p[i].y * 10, 2 * f.ech));
				}
				o += NkString("\" fill=\"none\" stroke=\"") + trait + "\" stroke-width=\"" + epaisseur + "\"" + extra + "/>\n";
			}

			/// Les ouvertures d'un mur courbe : le mur blanchi sur leur largeur, puis le verre (une fenêtre) ou le seuil (une
			/// porte) sur l'axe. `data-ouverture-courbe` : « forme/rang » ; le banc relit leurs angles sur la feuille.
			void OuverturesCourbes(Feuille &f, const NkPlanNiveau &n, const NkPlanForme &fo, double rAxe, double e) {
				const double cx2 = static_cast<double>(2 * fo.cx), cy2 = static_cast<double>(2 * fo.cy);
				nk_int32 rangO = 0;
				for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
					const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[i];
					if (!(q.forme == fo.id))
						continue;
					++rangO;
					if (q.cote > 0) {
						// (FORMES-2) un côté de salle polygonale : un trapèze blanc sur l'épaisseur, puis le segment d'axe
						// (contre-épreuve « forme_poly_sans_ouverture » : rien n'est dessiné, comme rien n'est percé)
						NkPlanCotePoly c;
						if (NkPlanMutationActive() == NkPlanMutation::NK_FORME_POLY_SANS_OUVERTURE || !NkPlanPolyCote(fo, q.cote, static_cast<nk_int64>(e), c))
							continue;
						const double s0 = 2.0 * static_cast<double>(q.centre) - static_cast<double>(q.largeur);
						const double s1 = 2.0 * static_cast<double>(q.centre) + static_cast<double>(q.largeur);
						NkVector<NkPlanPoint> p, axe;
						p.PushBack(NkPlanCotePoint(c, s0, e + 20.0));
						p.PushBack(NkPlanCotePoint(c, s1, e + 20.0));
						p.PushBack(NkPlanCotePoint(c, s1, -e - 20.0));
						p.PushBack(NkPlanCotePoint(c, s0, -e - 20.0));
						f.PolyDemi(p, "#FFFFFF");
						axe.PushBack(NkPlanCotePoint(c, s0, 0.0));
						axe.PushBack(NkPlanCotePoint(c, s1, 0.0));
						PolyligneD(f, axe, q.porte ? "#8A6A4A" : "#3B6E99", "0.3",
								   NkString(" data-ouverture-courbe=\"") + fo.id + "/" + Ent(rangO) + "\" data-porte=\"" + (q.porte ? "1" : "0") + "\"");
						continue;
					}
					double t0, t1;
					NkPlanOuvertureBornes(fo, q, t0, t1);
					NkVector<NkPlanPoint> p;
					SecteurD(p, cx2, cy2, rAxe - e - 20.0, rAxe + e + 20.0, t0, t1);
					f.PolyDemi(p, "#FFFFFF");
					NkVector<NkPlanPoint> axe;
					ArcD(axe, cx2, cy2, rAxe, t0, t1);
					PolyligneD(f, axe, q.porte ? "#8A6A4A" : "#3B6E99", "0.3",
							   NkString(" data-ouverture-courbe=\"") + fo.id + "/" + Ent(rangO) + "\" data-porte=\"" + (q.porte ? "1" : "0") + "\"");
				}
			}

			/// Les formes d'un niveau, chacune dans un groupe `data-forme` ; la mesure de chacune (`data-mesure`) est le
			/// polygone que le banc relit contre le plan.
			void DessinerFormes(Feuille &f, const NkPlanDocument &doc, const NkPlanNiveau &n) {
				if (NkPlanMutationActive() == NkPlanMutation::NK_FORME_PLAN_IGNORE)
					return;
				NkString &o = f.o;
				const char *noir = "#2B2B2B";
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanForme &fo = n.formes[i];
					const double cx2 = static_cast<double>(2 * fo.cx), cy2 = static_cast<double>(2 * fo.cy);
					NkString attr;
					if (fo.genre == NkPlanGenreForme::NK_ESCALIER_TOURNANT)
						attr = NkString(" data-marches=\"") + Ent(fo.marches) + "\"";
					o += NkString("<g data-forme=\"") + fo.id + "\" data-genre=\"" + NomGenre(fo.genre) + "\"" + attr + ">\n";
					NkVector<NkPlanPoint> p;
					switch (fo.genre) {
						case NkPlanGenreForme::NK_SALLE_CERCLE:
						case NkPlanGenreForme::NK_SALLE_POLY: {
							const nk_int64 e = NkPlanFormeEpaisseur(doc, fo);
							NkPlanFormeContour(fo, -e, p);
							f.PolyDemi(p, noir, " data-mesure=\"nu-exterieur\"");
							NkVector<NkPlanPoint> sol;
							NkPlanFormeSol(doc, fo, sol);
							const Usage &u = UsageDe(fo.type);
							f.PolyDemi(sol, u.fond, " data-mesure=\"sol\"");
							if (u.motif)
								f.PolyDemi(sol, (NkString("url(#") + u.motif + ")").CStr());
							// (FORMES-2) une salle polygonale a aussi ses ouvertures (avant : la salle ronde seule)
							// if (fo.genre == NkPlanGenreForme::NK_SALLE_CERCLE)
							OuverturesCourbes(f, n, fo, static_cast<double>(2 * NkPlanFormeRayon(fo)), static_cast<double>(e));
							break;
						}
						case NkPlanGenreForme::NK_MUR_ARC: {
							const double rAxe = static_cast<double>(2 * fo.r), e = static_cast<double>(NkPlanFormeEpaisseur(doc, fo));
							SecteurD(p, cx2, cy2, rAxe - e, rAxe + e, NkPlanRadians(fo.a0), NkPlanRadians(fo.a1));
							f.PolyDemi(p, noir, " data-mesure=\"mur\"");
							OuverturesCourbes(f, n, fo, rAxe, e);
							break;
						}
						case NkPlanGenreForme::NK_COLONNE:
						case NkPlanGenreForme::NK_COUPOLE: {
							for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k)
								p.PushBack(PolaireD(cx2, cy2, static_cast<double>(2 * fo.r),
													2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR)));
							if (fo.genre == NkPlanGenreForme::NK_COLONNE)
								f.PolyDemi(p, "#5A5A5A", " data-mesure=\"colonne\"");
							else // au-dessus du plan de coupe : en tirets, comme tout ce qui est au-dessus
								f.PolyDemi(p, "none", " stroke=\"#6E6E6E\" stroke-width=\"0.2\" stroke-dasharray=\"1.2,0.8\" data-mesure=\"coupole\"");
							break;
						}
						case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
						case NkPlanGenreForme::NK_TOIT_QUATRE_PANS: {
							const nk_int64 X0 = 2 * (fo.rect.x0 - fo.debord), Y0 = 2 * (fo.rect.y0 - fo.debord);
							const nk_int64 X1 = 2 * (fo.rect.x1 + fo.debord), Y1 = 2 * (fo.rect.y1 + fo.debord);
							p.PushBack(NkPlanPoint{X0, Y0});
							p.PushBack(NkPlanPoint{X1, Y0});
							p.PushBack(NkPlanPoint{X1, Y1});
							p.PushBack(NkPlanPoint{X0, Y1});
							const char *tirets = " stroke=\"#8A5A44\" stroke-width=\"0.2\" stroke-dasharray=\"1.2,0.8\"";
							f.PolyDemi(p, "none", (NkString(tirets) + " data-mesure=\"toit\"").CStr());
							// le faîtage, et les arêtiers d'un toit à quatre pans
							const bool quatre = fo.genre == NkPlanGenreForme::NK_TOIT_QUATRE_PANS;
							const nk_int64 L = X1 - X0, W = Y1 - Y0;
							const bool selonX = quatre ? L >= W : fo.faitage == NkPlanSens::NK_H;
							const nk_int64 recul = quatre ? (selonX ? W : L) / 2 : 0;
							NkPlanPoint a, b;
							if (selonX)
								a = NkPlanPoint{X0 + recul, (Y0 + Y1) / 2}, b = NkPlanPoint{X1 - recul, (Y0 + Y1) / 2};
							else
								a = NkPlanPoint{(X0 + X1) / 2, Y0 + recul}, b = NkPlanPoint{(X0 + X1) / 2, Y1 - recul};
							NkVector<NkPlanPoint> l;
							l.PushBack(a);
							l.PushBack(b);
							PolyligneD(f, l, "#8A5A44", "0.3", NkString(" data-faitage=\"1\""));
							if (quatre)
								for (int c = 0; c < 4; ++c) {
									NkVector<NkPlanPoint> h;
									h.PushBack(p[static_cast<nk_size>(c)]);
									const bool cotePetit = selonX ? (c == 0 || c == 3) : (c == 0 || c == 1);
									h.PushBack(cotePetit ? a : b);
									PolyligneD(f, h, "#8A5A44", "0.2", NkString(" data-arretier=\"1\""));
								}
							break;
						}
						case NkPlanGenreForme::NK_TOIT_VOUTE: {
							// (FORMES-2) la voûte, au-dessus du plan de coupe : son emprise en tirets (sur le nu extérieur des
							// murs longs, prolongée du débord aux bouts, comme la maquette) et sa ligne de clé
							const nk_int64 eM = doc.murExt;
							const bool selonX = fo.faitage == NkPlanSens::NK_H;
							const nk_int64 prolonge = 2 * fo.debord > eM ? 2 * fo.debord : eM;
							const nk_int64 X0 = 2 * fo.rect.x0 - (selonX ? prolonge : eM), X1 = 2 * fo.rect.x1 + (selonX ? prolonge : eM);
							const nk_int64 Y0 = 2 * fo.rect.y0 - (selonX ? eM : prolonge), Y1 = 2 * fo.rect.y1 + (selonX ? eM : prolonge);
							p.PushBack(NkPlanPoint{X0, Y0});
							p.PushBack(NkPlanPoint{X1, Y0});
							p.PushBack(NkPlanPoint{X1, Y1});
							p.PushBack(NkPlanPoint{X0, Y1});
							f.PolyDemi(p, "none", " stroke=\"#6E6E6E\" stroke-width=\"0.2\" stroke-dasharray=\"1.2,0.8\" data-mesure=\"toit\"");
							NkVector<NkPlanPoint> l;
							if (selonX) {
								l.PushBack(NkPlanPoint{X0, (Y0 + Y1) / 2});
								l.PushBack(NkPlanPoint{X1, (Y0 + Y1) / 2});
							} else {
								l.PushBack(NkPlanPoint{(X0 + X1) / 2, Y0});
								l.PushBack(NkPlanPoint{(X0 + X1) / 2, Y1});
							}
							PolyligneD(f, l, "#6E6E6E", "0.3", NkString(" data-faitage=\"1\""));
							break;
						}
						case NkPlanGenreForme::NK_ESCALIER_TOURNANT: {
							const double r0 = static_cast<double>(2 * fo.r), r1 = static_cast<double>(2 * fo.r2);
							const double depart = NkPlanRadians(fo.a0);
							const double balayage = NkPlanRadians(fo.a1) *
													(NkPlanMutationActive() == NkPlanMutation::NK_FORME_ESCALIER_SENS_IGNORE && fo.a1 < 0 ? -1.0 : 1.0);
							for (nk_int32 k = 0; k < fo.marches; ++k) {
								const double u = depart + balayage * static_cast<double>(k) / static_cast<double>(fo.marches);
								const double v = depart + balayage * static_cast<double>(k + 1) / static_cast<double>(fo.marches);
								SecteurD(p, cx2, cy2, r0, r1, u < v ? u : v, u < v ? v : u);
								f.PolyDemi(p, "#E9DCC0", (NkString(" stroke=\"#4A4A4A\" stroke-width=\"0.15\" data-marche=\"") + Ent(k + 1) + "\"").CStr());
							}
							if (fo.r > 0) {
								NkVector<NkPlanPoint> c;
								for (nk_int32 k = 0; k < NK_PLAN_SEGMENTS_TOUR; ++k)
									c.PushBack(PolaireD(cx2, cy2, r0, 2.0 * NK_PLAN_PI * static_cast<double>(k) / static_cast<double>(NK_PLAN_SEGMENTS_TOUR)));
								f.PolyDemi(c, "#5A5A5A");
							}
							// la flèche de montée, sur le rayon moyen, du pied à la tête
							NkVector<NkPlanPoint> l;
							ArcD(l, cx2, cy2, (r0 + r1) / 2.0, depart, depart + balayage);
							PolyligneD(f, l, "#0A4F57", "0.3", NkString(" data-fleche=\"1\""));
							break;
						}
					}
					o += "</g>\n";
				}
			}
		} // namespace

		nk_int64 NkPlanEchelleNiveau(const NkPlanNiveau &n) {
			NkPlanRect bb;
			if (!Boite(n, bb))
				return 100;
			for (nk_int64 e : kEchelles)
				if (DivArr((bb.x1 - bb.x0) * 10, e) <= kZx1 - kZx0 && DivArr((bb.y1 - bb.y0) * 10, e) <= kZy1 - kZy0)
					return e;
			return kEchelles[sizeof(kEchelles) / sizeof(kEchelles[0]) - 1];
		}

		NkString NkPlanSvgNiveau(const NkPlanDocument &doc, nk_size ib, nk_size in, nk_int32 numero, nk_int32 total) {
			return NkPlanSvgNiveauCoupes(doc, ib, in, numero, total, false, 0, 0);
		}

		NkString NkPlanSvgNiveauCoupes(const NkPlanDocument &doc, nk_size ib, nk_size in, nk_int32 numero, nk_int32 total, bool traits, nk_int64 xA,
									   nk_int64 yB) {
			const NkPlanBatiment &b = doc.batiments[ib];
			const NkPlanNiveau &n = b.niveaux[in];
			const bool brute = NkPlanMutationActive() == NkPlanMutation::NK_DESSIN_SURFACE_BRUTE;
			Feuille f;
			f.ech = NkPlanEchelleNiveau(n);
			NkPlanRect bb;
			if (!Boite(n, bb))
				bb = NkPlanRect{0, 0, NK_PLAN_PAR_METRE, NK_PLAN_PAR_METRE};
			const nk_int64 lw = f.L(bb.x1 - bb.x0), lh = f.L(bb.y1 - bb.y0);
			f.ox = kZx0 + (kZx1 - kZx0 - lw) / 2 - DivArr(bb.x0 * 10, f.ech);
			f.oy = kZy0 + (kZy1 - kZy0 - lh) / 2 + DivArr(bb.y1 * 10, f.ech);

			NkString &o = f.o;
			o += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420mm\" height=\"297mm\" viewBox=\"0 0 420 297\" "
						  "font-family=\"Segoe UI, Arial, sans-serif\" data-niveau=\"") +
				 n.id + "\" data-echelle=\"" + Ent(f.ech) + "\">\n<defs>\n" + kMotifs + "</defs>\n";
			o += "<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/>\n";

			// 1. les sols, colorés par usage, et leur motif
			for (nk_size i = 0; i < n.pieces.Size(); ++i) {
				const NkPlanPiece &q = n.pieces[i];
				const Usage &u = UsageDe(q.type);
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					f.Rect(q.rects[k], u.fond);
					if (u.motif)
						f.Rect(q.rects[k], (NkString("url(#") + u.motif + ")").CStr());
				}
			}
			// 2. les murs déduits
			NkVector<NkPlanMurDeduit> M;
			NkPlanMurs(doc, n, M);
			for (nk_size i = 0; i < M.Size(); ++i) {
				const NkPlanMurDeduit &m = M[i];
				const char *c = m.genre == NkPlanGenreMur::NK_EXT ? "#2B2B2B" : (m.genre == NkPlanGenreMur::NK_INT ? "#4D4D4D" : "#8C8C8C");
				const nk_int64 x0 = f.ox + DivArr(m.r2.x0 * 5, f.ech), x1 = f.ox + DivArr(m.r2.x1 * 5, f.ech);
				const nk_int64 y0 = f.oy - DivArr(m.r2.y1 * 5, f.ech), y1 = f.oy - DivArr(m.r2.y0 * 5, f.ech);
				f.RectF(x0, y0, x1 - x0, y1 - y0, c,
						m.genre == NkPlanGenreMur::NK_EXT ? " data-mur=\"ext\"" : (m.genre == NkPlanGenreMur::NK_INT ? " data-mur=\"int\"" : " data-mur=\"muret\""));
			}
			// la demi-épaisseur du mur percé par une ouverture (0 s'il n'y a pas de mur là). Première version : une
			// largeur fixe (« (max(ext, int)) / 2 + 0,02 m ») : le trou débordait des cloisons sur les sols (vu sur la feuille)
			auto demiMur = [&M](NkPlanSens s, nk_int64 pos, nk_int64 a, nk_int64 z) {
				nk_int64 t = 0;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (M[i].sens == s && M[i].pos == pos && M[i].a < z && a < M[i].b && M[i].epaisseur > t)
						t = M[i].epaisseur;
				return t / 2;
			};
			const nk_int64 marge = 30; // 3 mm réels : le trou couvre le bord du mur, sans mordre le sol
			// 3. les portes et leur battant
			for (nk_size i = 0; i < n.portes.Size(); ++i) {
				const NkPlanPorte &d = n.portes[i];
				const nk_int64 a = d.centre - d.largeur / 2, z = d.centre + d.largeur / 2;
				o += NkString("<g data-porte=\"") + d.type + "\">\n";
				const nk_int64 dm = demiMur(d.sens, d.pos, a, z);
				if (dm > 0) {
					const nk_int64 g = dm + marge;
					NkPlanRect trou = d.sens == NkPlanSens::NK_V ? NkPlanRect{d.pos - g, a, d.pos + g, z} : NkPlanRect{a, d.pos - g, z, d.pos + g};
					f.Rect(trou, "#FFFFFF");
				}
				// le côté où s'ouvre le battant : la pièce « vers », sondée à 0,20 m de part et d'autre du mur
				nk_int64 cote = 0;
				if (!d.vers.Empty())
					for (nk_int64 s = 1; s >= -1; s -= 2) {
						nk_int64 px = 0, py = 0;
						Point(d.sens, d.pos + s * 2000, d.centre, px, py);
						if (Dans(n, px, py) == d.vers) {
							cote = s;
							break;
						}
					}
				const bool battant = cote != 0 && !(d.type == "coulissante") && !(d.type == "baie");
				if (battant) {
					const bool dbl = d.type == "double";
					const int feuilles = dbl ? 2 : 1;
					for (int k = 0; k < feuilles; ++k) {
						// gonds : côté « charniere » (min par défaut) ; une double a un gond à chaque bout
						const bool gondMax = dbl ? (k == 1) : (d.charniere == "max");
						const nk_int64 gond = gondMax ? z : a;
						const nk_int64 r = dbl ? d.largeur / 2 : d.largeur;
						const nk_int64 fin = gondMax ? gond - r : gond + r; // le bout fermé de la feuille
						nk_int64 gx = 0, gy = 0, bx = 0, by = 0, fx = 0, fy = 0;
						Point(d.sens, d.pos, gond, gx, gy);
						Point(d.sens, d.pos + cote * r, gond, bx, by); // le bout de la feuille ouverte (à 90°)
						Point(d.sens, d.pos, fin, fx, fy);
						const nk_int64 GX = f.X(gx), GY = f.Y(gy), BX = f.X(bx), BY = f.Y(by), FX = f.X(fx), FY = f.Y(fy);
						f.LigneF(GX, GY, BX, BY, "#1E1E1E", "0.35");
						const nk_int64 cr = (BX - GX) * (FY - GY) - (BY - GY) * (FX - GX); // sens de l'arc, à l'écran
						o += NkString("<path d=\"M") + C(BX) + " " + C(BY) + " A" + C(f.L(r)) + " " + C(f.L(r)) + " 0 0 " +
							 (cr > 0 ? "1" : "0") + " " + C(FX) + " " + C(FY) +
							 "\" fill=\"none\" stroke=\"#1E1E1E\" stroke-width=\"0.15\" stroke-dasharray=\"0.8 0.5\"/>\n";
					}
				} else if (d.type == "coulissante") {
					for (int k = 0; k < 2; ++k) {
						const nk_int64 dec = k == 0 ? -350 : 350; // deux vantaux, de part et d'autre de l'axe
						nk_int64 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
						Point(d.sens, d.pos + dec, k == 0 ? a : d.centre - d.largeur / 10, x1, y1);
						Point(d.sens, d.pos + dec, k == 0 ? d.centre + d.largeur / 10 : z, x2, y2);
						f.LigneF(f.X(x1), f.Y(y1), f.X(x2), f.Y(y2), "#1E1E1E", "0.4");
					}
				} else {
					// une baie (ou une porte sans sens) : un vitrage, deux traits fins
					for (nk_int64 dec = -200; dec <= 200; dec += 400) {
						nk_int64 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
						Point(d.sens, d.pos + dec, a, x1, y1);
						Point(d.sens, d.pos + dec, z, x2, y2);
						f.LigneF(f.X(x1), f.Y(y1), f.X(x2), f.Y(y2), "#2F74B5", "0.2");
					}
				}
				o += "</g>\n";
			}
			// 4. les fenêtres
			for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
				const NkPlanFenetre &w = n.fenetres[i];
				const nk_int64 a = w.centre - w.largeur / 2, z = w.centre + w.largeur / 2;
				o += "<g data-fenetre=\"1\">\n";
				const nk_int64 dm = demiMur(w.sens, w.pos, a, z);
				if (dm > 0) {
					const nk_int64 g = dm + marge;
					f.Rect(w.sens == NkPlanSens::NK_V ? NkPlanRect{w.pos - g, a, w.pos + g, z} : NkPlanRect{a, w.pos - g, z, w.pos + g}, "#FFFFFF");
				}
				// les traits du châssis, aux faces du mur (jamais 0 : la boucle ne finirait pas)
				const nk_int64 t = dm > 0 ? dm : (doc.murExt / 2 > 0 ? doc.murExt / 2 : 1);
				for (nk_int64 dec = -t; dec <= t; dec += t) {
					nk_int64 x1 = 0, y1 = 0, x2 = 0, y2 = 0;
					Point(w.sens, w.pos + dec, a, x1, y1);
					Point(w.sens, w.pos + dec, z, x2, y2);
					f.LigneF(f.X(x1), f.Y(y1), f.X(x2), f.Y(y2), "#2F74B5", dec == 0 ? "0.3" : "0.18");
				}
				o += "</g>\n";
			}
			// 4 bis. les escaliers (marches, flèche de montée, coupe) et les meubles en symboles, par usage. Rien ne
			// se pose sur un mur ni dans la zone d'une porte (sa largeur, de part et d'autre du mur) : chaque symbole
			// porte sa boîte réelle (`data-boite`, unités), que le banc relit contre les murs et les portes.
			{
				const bool sansGarde = NkPlanMutationActive() == NkPlanMutation::NK_DESSIN_MEUBLES_SANS_GARDE;
				const nk_int64 retrait = sansGarde ? 0 : (doc.murExt > doc.murInt ? doc.murExt : doc.murInt) / 2 + 300;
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
				auto libre = [&](const NkPlanRect &r, const NkVector<NkPlanRect> &poses) {
					if (sansGarde)
						return true;
					for (nk_size i = 0; i < portesZ.Size(); ++i)
						if (coupe(r, portesZ[i]))
							return false;
					for (nk_size i = 0; i < M.Size(); ++i)
						if (coupe(NkPlanRect{2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1}, M[i].r2))
							return false;
					for (nk_size i = 0; i < poses.Size(); ++i)
						if (coupe(r, poses[i]))
							return false;
					return true;
				};
				auto boiteAttr = [](const NkPlanRect &r) {
					return NkString(" data-boite=\"") + Ent(r.x0) + " " + Ent(r.y0) + " " + Ent(r.x1) + " " + Ent(r.y1) + "\"";
				};
				const char *trait = " stroke=\"#4A4A4A\" stroke-width=\"0.15\"";
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					const NkPlanPiece &q = n.pieces[i];
					if (q.rects.Empty())
						continue;
					const bool escalier = q.type == "escalier" || q.type == "escalier_ext";
					// le plus grand rectangle de la pièce, rentré du demi-mur et d'une marge
					nk_size g = 0;
					for (nk_size k = 1; k < q.rects.Size(); ++k)
						if ((q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0) >
							(q.rects[g].x1 - q.rects[g].x0) * (q.rects[g].y1 - q.rects[g].y0))
							g = k;
					NkPlanRect R{q.rects[g].x0 + retrait, q.rects[g].y0 + retrait, q.rects[g].x1 - retrait, q.rects[g].y1 - retrait};
					if (R.x1 <= R.x0 || R.y1 <= R.y0)
						continue;
					if (escalier) {
						// (23/12, soir) le sens de montée, le palier avant une porte et la place de la volée sont calculés par
						// NkPlanVoleeDroite (NkPlanFormes.cpp), où ce code a été DÉPLACÉ tel quel : la maquette pose ses
						// marches sur la même volée. Ici, il ne reste que le dessin.
						bool long_y = false, versPlus = true;
						if (!NkPlanVoleeDroite(doc, n, M, q, R, long_y, versPlus))
							continue;
						const nk_int64 giron = 2800; // 0,28 m
						const nk_int64 lo = long_y ? R.y0 : R.x0, hi = long_y ? R.y1 : R.x1;
						const nk_int64 cx = (R.x0 + R.x1) / 2, cy = (R.y0 + R.y1) / 2, p = giron / 2;
						const nk_int64 pied = versPlus ? lo + p : hi - p, tete = versPlus ? hi - p : lo + p, recul = versPlus ? -p : p;
						// `data-fleche` : du pied à la tête de la flèche (unités réelles), relu par le banc
						const NkString fleche = long_y ? NkString(" data-fleche=\"") + Ent(cx) + " " + Ent(pied) + " " + Ent(cx) + " " + Ent(tete) + "\""
													   : NkString(" data-fleche=\"") + Ent(pied) + " " + Ent(cy) + " " + Ent(tete) + " " + Ent(cy) + "\"";
						o += NkString("<g data-escalier=\"") + q.id + "\"" + boiteAttr(R) + fleche + ">\n";
						f.Rect(R, "#E9DCC0", trait);
						for (nk_int64 t = lo + giron; t < hi; t += giron) {
							if (long_y)
								f.LigneF(f.X(R.x0), f.Y(t), f.X(R.x1), f.Y(t), "#4A4A4A", "0.15");
							else
								f.LigneF(f.X(t), f.Y(R.y0), f.X(t), f.Y(R.y1), "#4A4A4A", "0.15");
						}
						// la flèche de montée, du pied (« M ») à la tête, et la coupe
						if (long_y) {
							f.LigneF(f.X(cx), f.Y(pied), f.X(cx), f.Y(tete), "#0A4F57", "0.3");
							f.LigneF(f.X(cx), f.Y(tete), f.X(cx - p), f.Y(tete + recul), "#0A4F57", "0.3");
							f.LigneF(f.X(cx), f.Y(tete), f.X(cx + p), f.Y(tete + recul), "#0A4F57", "0.3");
							f.LigneF(f.X(R.x0), f.Y(cy - p), f.X(R.x1), f.Y(cy + p), "#1E1E1E", "0.25", " stroke-dasharray=\"1.2 0.6\"");
							f.TexteF(f.X(cx) + 120, f.Y(pied), "M", "2", "#0A4F57", "start", true);
						} else {
							f.LigneF(f.X(pied), f.Y(cy), f.X(tete), f.Y(cy), "#0A4F57", "0.3");
							f.LigneF(f.X(tete), f.Y(cy), f.X(tete + recul), f.Y(cy - p), "#0A4F57", "0.3");
							f.LigneF(f.X(tete), f.Y(cy), f.X(tete + recul), f.Y(cy + p), "#0A4F57", "0.3");
							f.LigneF(f.X(cx - p), f.Y(R.y0), f.X(cx + p), f.Y(R.y1), "#1E1E1E", "0.25", " stroke-dasharray=\"1.2 0.6\"");
							f.TexteF(f.X(pied), f.Y(cy) - 120, "M", "2", "#0A4F57", "middle", true);
						}
						o += "</g>\n";
						continue;
					}
					// les meubles de l'usage (la table : NkPlanMeublesDe) ; posés dans le premier coin libre, dans un sens ou
					// l'autre. Première version : une table écrite ici, où toute pièce d'eau recevait douche et lavabo
					// (vu sur un plan réel : une buanderie avec douche)
					struct Meuble {
						const char *nom;
						nk_int64 w, h;
					};
					Meuble liste[4];
					NkPlanMeuble table[4];
					const int nb = NkPlanMeublesDe(q, table, 4);
					for (int k = 0; k < nb; ++k)
						liste[k] = Meuble{table[k].nom, table[k].largeur, table[k].profondeur};
					NkVector<NkPlanRect> poses;
					for (int k = 0; k < nb; ++k) {
						bool pose = false;
						for (int sens = 0; sens < 2 && !pose; ++sens)
							for (int coin = 0; coin < 4 && !pose; ++coin) {
								const nk_int64 w = sens ? liste[k].h : liste[k].w, h = sens ? liste[k].w : liste[k].h;
								const nk_int64 x0 = (coin & 1) ? R.x1 - w : R.x0, y0 = (coin & 2) ? R.y1 - h : R.y0;
								const NkPlanRect B{x0, y0, x0 + w, y0 + h};
								if (B.x0 < R.x0 || B.x1 > R.x1 || B.y0 < R.y0 || B.y1 > R.y1 || !libre(B, poses))
									continue;
								pose = true;
								poses.PushBack(B);
								o += NkString("<g data-meuble=\"") + liste[k].nom + "\" data-piece-meuble=\"" + q.id + "\"" + boiteAttr(B) + ">\n";
								f.Rect(B, "#FFFFFF", trait);
								const nk_int64 mx = (B.x0 + B.x1) / 2, my = (B.y0 + B.y1) / 2;
								const nk_int64 bw = B.x1 - B.x0, bh = B.y1 - B.y0;
								const NkString nom(liste[k].nom);
								if (nom == "lit") { // les deux oreillers, côté du coin (contre le mur)
									const bool tete_bas = !(coin & 2) || sens;
									if (!sens) {
										const nk_int64 yo = tete_bas ? B.y0 + 600 : B.y1 - 3100;
										f.Rect(NkPlanRect{B.x0 + 900, yo, mx - 400, yo + 2500}, "#EFEFEF", trait);
										f.Rect(NkPlanRect{mx + 400, yo, B.x1 - 900, yo + 2500}, "#EFEFEF", trait);
									} else {
										const nk_int64 xo = (coin & 1) ? B.x1 - 3100 : B.x0 + 600;
										f.Rect(NkPlanRect{xo, B.y0 + 900, xo + 2500, my - 400}, "#EFEFEF", trait);
										f.Rect(NkPlanRect{xo, my + 400, xo + 2500, B.y1 - 900}, "#EFEFEF", trait);
									}
								} else if (nom == "douche") {
									f.LigneF(f.X(B.x0), f.Y(B.y0), f.X(B.x1), f.Y(B.y1), "#7FA7C9", "0.15");
									f.LigneF(f.X(B.x0), f.Y(B.y1), f.X(B.x1), f.Y(B.y0), "#7FA7C9", "0.15");
								} else if (nom == "lave_linge") {
									o += NkString("<circle cx=\"") + Ent(f.X(mx)) + "\" cy=\"" + Ent(f.Y(my)) + "\" r=\"" + Ent(f.L(bw < bh ? bw : bh) * 35 / 100) +
										 "\" fill=\"none\"" + trait + "/>\n";
								} else if (nom == "penderie" || nom == "etagere") { // la tringle ou la tablette, au milieu
									if (bw >= bh)
										f.LigneF(f.X(B.x0), f.Y(my), f.X(B.x1), f.Y(my), "#4A4A4A", "0.15");
									else
										f.LigneF(f.X(mx), f.Y(B.y0), f.X(mx), f.Y(B.y1), "#4A4A4A", "0.15");
								} else if (nom == "voiture") { // le pare-brise
									if (bw >= bh)
										f.LigneF(f.X(B.x0 + bw * 3 / 10), f.Y(B.y0), f.X(B.x0 + bw * 3 / 10), f.Y(B.y1), "#4A4A4A", "0.15");
									else
										f.LigneF(f.X(B.x0), f.Y(B.y0 + bh * 3 / 10), f.X(B.x1), f.Y(B.y0 + bh * 3 / 10), "#4A4A4A", "0.15");
								} else if (nom == "wc" || nom == "lavabo" || nom == "evier" || nom == "lave_mains" || nom == "baignoire") {
									o += NkString("<ellipse cx=\"") + Ent(f.X(mx)) + "\" cy=\"" + Ent(f.Y(my)) + "\" rx=\"" + Ent(f.L(bw) * 35 / 100) +
										 "\" ry=\"" + Ent(f.L(bh) * 35 / 100) + "\" fill=\"#FFFFFF\"" + trait + " data-c=\"1\"/>\n";
								} else if (nom == "plan_de_travail") {
									const nk_int64 r = (bw < bh ? bw : bh) / 4;
									for (int z = -1; z <= 1; z += 2)
										o += NkString("<circle cx=\"") + Ent(f.X(bw >= bh ? mx + z * 2 * r : mx)) + "\" cy=\"" +
											 Ent(f.Y(bw >= bh ? my : my + z * 2 * r)) + "\" r=\"" + Ent(f.L(r)) + "\" fill=\"none\"" + trait + "/>\n";
								} else if (nom == "canape") { // le dossier, côté du mur
									if (bw >= bh)
										f.Rect((coin & 2) ? NkPlanRect{B.x0, B.y1 - 2000, B.x1, B.y1} : NkPlanRect{B.x0, B.y0, B.x1, B.y0 + 2000}, "#DDD5C8", trait);
									else
										f.Rect((coin & 1) ? NkPlanRect{B.x1 - 2000, B.y0, B.x1, B.y1} : NkPlanRect{B.x0, B.y0, B.x0 + 2000, B.y1}, "#DDD5C8", trait);
								}
								o += "</g>\n";
							}
					}
				}
			}
			// 4 ter. (23/12, soir, version 3) les formes du niveau
			DessinerFormes(f, doc, n);
			// 5. les étiquettes : le nom et la surface nette
			NkVector<nk_int64> S;
			NkPlanSurfaces(doc, n, S);
			// (version 3) les surfaces nettes des salles : l'aire de leur sol dessiné (nu intérieur), en quarts
			NkVector<nk_int64> SF;
			for (nk_size i = 0; i < n.formes.Size(); ++i) {
				nk_int64 q = 0;
				if (n.formes[i].genre == NkPlanGenreForme::NK_SALLE_CERCLE || n.formes[i].genre == NkPlanGenreForme::NK_SALLE_POLY) {
					NkVector<NkPlanPoint> sol;
					NkPlanFormeSol(doc, n.formes[i], sol);
					q = NkPlanArrondi(NkPlanAireDemi(sol) * static_cast<double>(NK_PLAN_QUARTS_PAR_M2));
				}
				SF.PushBack(q);
			}
			NkVector<NkString> lignes;
			for (nk_size i = 0; i < n.pieces.Size(); ++i) {
				const NkPlanPiece &q = n.pieces[i];
				if (q.muet || q.nom.Empty())
					continue;
				const bool avecSurface = !(q.type == "escalier");
				nk_int64 cx = 0, cy = 0;
				if (q.aEtiquette) {
					cx = q.etiquette.x;
					cy = q.etiquette.y;
				} else {
					cx = (q.rects[0].x0 + q.rects[0].x1) / 2;
					cy = (q.rects[0].y0 + q.rects[0].y1) / 2;
				}
				nk_int64 s = S[i];
				if (brute) { // contre-épreuve : la surface brute (sans les murs) est écrite
					s = 0;
					for (nk_size k = 0; k < q.rects.Size(); ++k)
						s += 4 * (q.rects[k].x1 - q.rects[k].x0) * (q.rects[k].y1 - q.rects[k].y0);
				}
				Lignes(q.nom, lignes);
				const nk_int64 N = static_cast<nk_int64>(lignes.Size()) + (avecSurface ? 1 : 0);
				const nk_int64 pas = 283, h = 240;
				const nk_int64 X = f.X(cx), Y = f.Y(cy);
				if (avecSurface)
					o += NkString("<g data-piece=\"") + q.id + "\" data-niveau=\"" + n.id + "\" data-surface=\"" + M2Attribut(s) + "\">\n";
				else
					o += NkString("<g data-piece=\"") + q.id + "\" data-niveau=\"" + n.id + "\">\n";
				for (nk_size k = 0; k < lignes.Size(); ++k) {
					const nk_int64 kk = static_cast<nk_int64>(k);
					f.TexteF(X, Y + (2 * kk - (N - 1)) * pas / 2 + h * 35 / 100, lignes[k], "2.4", "#1E1E1E", "middle", true, true);
				}
				if (avecSurface)
					f.TexteF(X, Y + (2 * (N - 1) - (N - 1)) * pas / 2 + h * 35 / 100, NkPlanQuartsFr(s) + " m²", "2.1", "#0A4F57",
							 "middle", false, true, false, " data-texte-surface=\"1\"");
				o += "</g>\n";
			}
			// (version 3) les étiquettes des salles, en leur centre (`data-salle`) ; celles des autres formes nommées
			for (nk_size i = 0; i < n.formes.Size(); ++i) {
				const NkPlanForme &fo = n.formes[i];
				const bool salle = fo.genre == NkPlanGenreForme::NK_SALLE_CERCLE || fo.genre == NkPlanGenreForme::NK_SALLE_POLY;
				if (!salle || fo.muet || fo.nom.Empty())
					continue;
				nk_int64 cx = fo.cx, cy = fo.cy;
				if (fo.genre == NkPlanGenreForme::NK_SALLE_POLY) {
					nk_int64 sx = 0, sy = 0;
					for (nk_size k = 0; k < fo.points.Size(); ++k)
						sx += fo.points[k].x, sy += fo.points[k].y;
					cx = sx / static_cast<nk_int64>(fo.points.Size());
					cy = sy / static_cast<nk_int64>(fo.points.Size());
				}
				Lignes(fo.nom, lignes);
				const nk_int64 N = static_cast<nk_int64>(lignes.Size()) + 1;
				const nk_int64 pas = 283, h = 240;
				const nk_int64 X = f.X(cx), Y = f.Y(cy);
				o += NkString("<g data-salle=\"") + fo.id + "\" data-niveau=\"" + n.id + "\" data-surface=\"" + M2Attribut(SF[i]) + "\">\n";
				for (nk_size k = 0; k < lignes.Size(); ++k) {
					const nk_int64 kk = static_cast<nk_int64>(k);
					f.TexteF(X, Y + (2 * kk - (N - 1)) * pas / 2 + h * 35 / 100, lignes[k], "2.4", "#1E1E1E", "middle", true, true);
				}
				f.TexteF(X, Y + (N - 1) * pas / 2 + h * 35 / 100, NkPlanQuartsFr(SF[i]) + " m²", "2.1", "#0A4F57", "middle", false, true, false,
						 " data-texte-surface=\"1\"");
				o += "</g>\n";
			}
			// 6. les cotes : les chaînes automatiques (bords des pièces), puis celles du plan
			NkVector<nk_int64> Xs, Ys;
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
					Xs.PushBack(n.pieces[i].rects[k].x0);
					Xs.PushBack(n.pieces[i].rects[k].x1);
					Ys.PushBack(n.pieces[i].rects[k].y0);
					Ys.PushBack(n.pieces[i].rects[k].y1);
				}
			Trier(Xs);
			Trier(Ys);
			// Première version : « mini = 3500 » (0,35 m réels) ; à 1:125 un tel segment fait 2,8 mm sur la feuille et
			// son texte (« 0,60 », environ 4,5 mm) chevauchait le voisin (vu sur un plan réel). Le seuil se juge donc SUR
			// LA FEUILLE : 5,5 mm au moins (L(55 × ech) = 550 centièmes de mm), et jamais sous 0,35 m.
			const nk_int64 mini = (55 * f.ech > 3500 && NkPlanMutationActive() != NkPlanMutation::NK_DESSIN_COTES_SERREES) ? 55 * f.ech : 3500;
			// chaque cote de la chaîne dit sa longueur SUR LA FEUILLE (centièmes de mm) : le banc la relit
			auto coteAuto = [&f, &o](nk_int64 a, nk_int64 b, nk_int64 pos, bool horizontale, const NkString &t) {
				o += NkString("<g data-cote-feuille=\"") + Ent(b > a ? b - a : a - b) + "\">\n";
				f.CoteF(a, b, pos, horizontale, t);
				o += "</g>\n";
			};
			o += "<g data-cotes=\"auto\">\n";
			nk_int64 pre = Xs.Empty() ? 0 : Xs[0];
			for (nk_size i = 1; i < Xs.Size(); ++i)
				if (Xs[i] - pre >= mini) {
					coteAuto(f.X(pre), f.X(Xs[i]), f.Y(bb.y0) + 700, true, Metres(Xs[i] - pre));
					pre = Xs[i];
				}
			coteAuto(f.X(bb.x0), f.X(bb.x1), f.Y(bb.y0) + 1300, true, Metres(bb.x1 - bb.x0));
			pre = Ys.Empty() ? 0 : Ys[0];
			for (nk_size i = 1; i < Ys.Size(); ++i)
				if (Ys[i] - pre >= mini) {
					coteAuto(f.Y(pre), f.Y(Ys[i]), f.X(bb.x0) - 700, false, Metres(Ys[i] - pre));
					pre = Ys[i];
				}
			coteAuto(f.Y(bb.y0), f.Y(bb.y1), f.X(bb.x0) - 1300, false, Metres(bb.y1 - bb.y0));
			o += "</g>\n<g data-cotes=\"plan\">\n";
			for (nk_size i = 0; i < n.cotes.Size(); ++i) {
				const NkPlanCote &k = n.cotes[i];
				if (k.a.y == k.b.y) {
					const nk_int64 y = f.Y(k.a.y + k.decalage);
					f.LigneF(f.X(k.a.x), f.Y(k.a.y), f.X(k.a.x), y, "#9A9A9A", "0.1");
					f.LigneF(f.X(k.b.x), f.Y(k.b.y), f.X(k.b.x), y, "#9A9A9A", "0.1");
					f.CoteF(f.X(k.a.x), f.X(k.b.x), y, true, k.texte.Empty() ? Metres(k.b.x - k.a.x) : k.texte);
				} else if (k.a.x == k.b.x) {
					const nk_int64 x = f.X(k.a.x + k.decalage);
					f.LigneF(f.X(k.a.x), f.Y(k.a.y), x, f.Y(k.a.y), "#9A9A9A", "0.1");
					f.LigneF(f.X(k.b.x), f.Y(k.b.y), x, f.Y(k.b.y), "#9A9A9A", "0.1");
					f.CoteF(f.Y(k.a.y), f.Y(k.b.y), x, false, k.texte.Empty() ? Metres(k.b.y - k.a.y) : k.texte);
				} else
					f.LigneF(f.X(k.a.x), f.Y(k.a.y), f.X(k.b.x), f.Y(k.b.y), "#6E6E6E", "0.13");
			}
			o += "</g>\n";

			// 7. la colonne de droite : les usages présents, puis le tableau des surfaces
			nk_int64 y = 3600;
			f.TexteF(kColonne, y, "Usages", "3", "#0A4F57", "start", true);
			y += 500;
			NkVector<NkString> vus;
			int col = 0;
			// (version 3) les types des salles s'ajoutent à ceux des pièces (avant : la boucle sur les pièces seules)
			NkVector<NkString> typesLegende;
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				typesLegende.PushBack(n.pieces[i].type);
			for (nk_size i = 0; i < n.formes.Size(); ++i)
				if (n.formes[i].genre == NkPlanGenreForme::NK_SALLE_CERCLE || n.formes[i].genre == NkPlanGenreForme::NK_SALLE_POLY)
					typesLegende.PushBack(n.formes[i].type);
			for (nk_size i = 0; i < typesLegende.Size(); ++i) {
				const NkString &ty = typesLegende[i];
				bool deja = false;
				for (nk_size k = 0; k < vus.Size() && !deja; ++k)
					deja = vus[k] == ty;
				if (deja)
					continue;
				vus.PushBack(ty);
				const Usage &u = UsageDe(ty);
				const nk_int64 x = kColonne + col * 5600;
				f.RectF(x, y - 300, 600, 380, u.fond, " stroke=\"#6E6E6E\" stroke-width=\"0.12\"");
				if (u.motif)
					f.RectF(x, y - 300, 600, 380, (NkString("url(#") + u.motif + ")").CStr());
				f.TexteF(x + 800, y, u.nom[0] ? NkString(u.nom) : ty, "2.3");
				if (++col == 2) {
					col = 0;
					y += 470;
				}
			}
			if (col)
				y += 470;
			y += 500;
			f.TexteF(kColonne, y, "Surfaces nettes (murs déduits)", "3", "#0A4F57", "start", true);
			y += 480;
			nk_int64 fermees = 0, ouvertes = 0;
			bool coupe = false;
			// plusieurs logements sur ce niveau (« commun » à part) : chaque ligne dit le sien, sinon six « Douche »
			// se suivent sans qu'on sache laquelle est où (vu sur un plan réel)
			NkVector<NkString> logements;
			for (nk_size i = 0; i < n.pieces.Size(); ++i) {
				const NkString &lg = n.pieces[i].logement;
				if (lg.Empty() || lg == "commun")
					continue;
				bool deja = false;
				for (nk_size k = 0; k < logements.Size() && !deja; ++k)
					deja = logements[k] == lg;
				if (!deja)
					logements.PushBack(lg);
			}
			const bool parLogement = logements.Size() > 1 && NkPlanMutationActive() != NkPlanMutation::NK_DESSIN_SANS_LOGEMENT;
			for (nk_size i = 0; i < n.pieces.Size(); ++i) {
				const NkPlanPiece &q = n.pieces[i];
				if (q.type == "escalier")
					continue;
				if (NkPlanTypeOuvert(doc, q.type))
					ouvertes += S[i];
				else
					fermees += S[i];
				if (q.muet || q.nom.Empty())
					continue;
				if (y > 25600) {
					coupe = true;
					continue;
				}
				NkString ligne = SurUneLigne(q.nom);
				if (parLogement && !q.logement.Empty() && !(q.logement == "commun")) {
					ligne += " · ";
					ligne += q.logement;
				}
				f.TexteF(kColonne, y, ligne, "2.1", "#333");
				f.TexteF(41100, y, NkPlanQuartsFr(S[i]) + " m²", "2.1", "#333", "end");
				y += 340;
			}
			// (version 3) les salles, à la suite des pièces
			for (nk_size i = 0; i < n.formes.Size(); ++i) {
				const NkPlanForme &fo = n.formes[i];
				if (fo.genre != NkPlanGenreForme::NK_SALLE_CERCLE && fo.genre != NkPlanGenreForme::NK_SALLE_POLY)
					continue;
				if (NkPlanTypeOuvert(doc, fo.type))
					ouvertes += SF[i];
				else
					fermees += SF[i];
				if (fo.muet || fo.nom.Empty())
					continue;
				if (y > 25600) {
					coupe = true;
					continue;
				}
				NkString ligne = SurUneLigne(fo.nom);
				if (parLogement && !fo.logement.Empty() && !(fo.logement == "commun")) {
					ligne += " · ";
					ligne += fo.logement;
				}
				f.TexteF(kColonne, y, ligne, "2.1", "#333");
				f.TexteF(41100, y, NkPlanQuartsFr(SF[i]) + " m²", "2.1", "#333", "end");
				y += 340;
			}
			if (coupe) {
				f.TexteF(kColonne, y, "(la liste continue : voir le fichier du plan)", "2", "#6E6E6E");
				y += 340;
			}
			f.LigneF(kColonne, y - 200, 41100, y - 200, "#6E6E6E", "0.15");
			f.TexteF(kColonne, y + 60, "Pièces fermées", "2.2", "#1E1E1E", "start", true);
			f.TexteF(41100, y + 60, NkPlanQuartsFr(fermees) + " m²", "2.2", "#1E1E1E", "end", true);
			f.TexteF(kColonne, y + 400, "Dehors, terrasses et galeries", "2.1", "#333");
			f.TexteF(41100, y + 400, NkPlanQuartsFr(ouvertes) + " m²", "2.1", "#333", "end");

			// 7 bis. (FORMES-2) LES TRAITS DE COUPE : les plans des coupes A (x constant) et B (y constant) de la feuille des
			// coupes, en trait mixte au travers du niveau (1 m au-delà de chaque côté), repérés A et B à chaque bout.
			// `data-trait-coupe` et `data-plan` (UNITÉS, la valeur de la feuille des coupes) : le banc les relit.
			// Contre-épreuve « forme_trait_coupe_absent ». (Avant : aucun trait sur les plans.)
			// (Premier essai : le plan lu comme des demi-unités, le trait tombait à la moitié de sa coordonnée, hors de la
			// maison ; le banc partageait l'erreur et passait. Vu sur la feuille, corrigé des deux côtés.)
			NkPlanRect bt;
			if (traits && NkPlanMutationActive() != NkPlanMutation::NK_FORME_TRAIT_COUPE_ABSENT && Boite(n, bt)) {
				// 20 mm de feuille au-delà du niveau : au-delà des chaînes de cotes, où la lettre ne chevauche rien (premier
				// essai : 1 m réel, soit 10 mm au 1:100, et la lettre B tombait sur la chaîne de cotes de gauche)
				//   const nk_int64 au_dela = NK_PLAN_PAR_METRE;
				const nk_int64 feuille = 2000; // centièmes de mm
				for (int k = 0; k < 2; ++k) {
					const bool coupeA = k == 0;
					const nk_int64 plan = coupeA ? xA : yB; // unités (NkPlanPlansDeCoupe)
					// le premier essai, gardé sous la contre-épreuve « forme_trait_coupe_demi »
					const bool demi = NkPlanMutationActive() == NkPlanMutation::NK_FORME_TRAIT_COUPE_DEMI;
					const nk_int64 s = demi ? (coupeA ? f.ox + DivArr(plan * 10, 2 * f.ech) : f.oy - DivArr(plan * 10, 2 * f.ech)) : (coupeA ? f.X(plan) : f.Y(plan));
					//   const nk_int64 u0 = coupeA ? f.Y(bt.y0 - au_dela) : f.X(bt.x0 - au_dela), u1 = coupeA ? f.Y(bt.y1 + au_dela) : f.X(bt.x1 + au_dela);
					const nk_int64 u0 = coupeA ? f.Y(bt.y0) + feuille : f.X(bt.x0) - feuille, u1 = coupeA ? f.Y(bt.y1) - feuille : f.X(bt.x1) + feuille;
					const char *nom = coupeA ? "A" : "B";
					o += NkString("<g data-trait-coupe=\"") + nom + "\" data-plan=\"" + NkPlanNombreTexte(plan) + "\">\n";
					const char *mixte = " stroke-dasharray=\"4,1,0.8,1\"";
					if (coupeA) {
						f.LigneF(s, u0, s, u1, "#B8392B", "0.35", mixte);
						f.TexteF(s, u1 - 150, nom, "4", "#B8392B", "middle", true, true);
						f.TexteF(s, u0 + 500, nom, "4", "#B8392B", "middle", true, true);
					} else {
						f.LigneF(u0, s, u1, s, "#B8392B", "0.35", mixte);
						f.TexteF(u0 - 350, s + 140, nom, "4", "#B8392B", "middle", true, true);
						f.TexteF(u1 + 350, s + 140, nom, "4", "#B8392B", "middle", true, true);
					}
					o += "</g>\n";
				}
			}

			// 8. le cadre, le titre, le nord, l'échelle, le cartouche (déplacés tels quels dans NkPlanFeuille.h, 23/12)
			CadreEtCartouche(f, doc, b.nom,
							 b.nom + " · " + SurUneLigne(n.nom) + " · sol à " + Metres(n.z) + " m · hauteur d'étage " + Metres(n.h) + " m",
							 numero, total);
			o += "</svg>\n";
			return o;
		}

		void NkPlanEmprises(const NkPlanDocument &doc, NkVector<NkPlanEmpriseBatiment> &sortie, nk_int64 &total, nk_int64 &ces) {
			// (24/12, NKPlan.exe) SORTI DU PLAN DE MASSE, tel quel : la fenêtre de NKPlan affiche les mêmes chiffres que la
			// feuille (un calcul, un seul site). Le plan de masse l'appelle ; le banc relit la feuille.
			sortie.Clear();
			total = 0;
			ces = 0;
			auto rectDemi = [](const NkPlanRect &r) { // un rectangle (unités) en polygone de demi-unités
				NkVector<NkPlanPoint> p;
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y1});
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y1});
				return p;
			};
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib) {
				const NkPlanBatiment &b = doc.batiments[ib];
				if (b.niveaux.Size() == 0)
					continue;
				nk_size bas = 0;
				for (nk_size in = 1; in < b.niveaux.Size(); ++in)
					if (b.niveaux[in].z < b.niveaux[bas].z)
						bas = in;
				const NkPlanNiveau &n = b.niveaux[bas];
				NkPlanEmpriseBatiment eb;
				eb.batiment = ib;
				NkVector<NkVector<NkPlanPoint>> &polys = eb.axe;
				nk_int64 aire = 0;
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					const NkPlanPiece &q = n.pieces[i];
					if (q.type == "vide" || NkPlanTypeOuvert(doc, q.type))
						continue;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &r = q.rects[k];
						aire += 4 * (r.x1 - r.x0) * (r.y1 - r.y0);
						polys.PushBack(rectDemi(r));
					}
				}
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanForme &fo = n.formes[i];
					if ((fo.genre != NkPlanGenreForme::NK_SALLE_CERCLE && fo.genre != NkPlanGenreForme::NK_SALLE_POLY) || NkPlanTypeOuvert(doc, fo.type))
						continue;
					NkVector<NkPlanPoint> c;
					NkPlanFormeContour(fo, 0, c);
					// NkPlanAireDemi rend des m² : 1 m² = 4e8 quarts (une demi-unité² vaut 2,5e-9 m²). Le premier essai ajoutait
					// les m² tels quels à des quarts (les salles ne comptaient pas : relevé par le banc, 96 m² au lieu de 115,6)
					const double a = NkPlanAireDemi(c);
					aire += NkPlanArrondi((a < 0.0 ? -a : a) * 4.0e8);
					polys.PushBack(c);
				}
				if (polys.Size() == 0)
					continue;
				// (FORMES-3, FORMES-4) LE CONTOUR AU NU EXTÉRIEUR : chaque pièce élargie du demi-mur extérieur (la
				// demi-épaisseur en demi-unités vaut l'épaisseur en unités), chaque salle à son nu extérieur. Il porte les
				// reculs (plan de masse) et, depuis FORMES-4, l'emprise : l'aire de l'UNION de ces contours (deux pièces
				// voisines se recouvrent sur le mur qui les sépare), la projection du bâti murs compris, comme les règlements.
				NkVector<NkVector<NkPlanPoint>> &exts = eb.nu;
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					const NkPlanPiece &q = n.pieces[i];
					if (q.type == "vide" || NkPlanTypeOuvert(doc, q.type))
						continue;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &r = q.rects[k];
						const nk_int64 e = doc.murExt;
						NkVector<NkPlanPoint> p;
						p.PushBack(NkPlanPoint{2 * r.x0 - e, 2 * r.y0 - e});
						p.PushBack(NkPlanPoint{2 * r.x1 + e, 2 * r.y0 - e});
						p.PushBack(NkPlanPoint{2 * r.x1 + e, 2 * r.y1 + e});
						p.PushBack(NkPlanPoint{2 * r.x0 - e, 2 * r.y1 + e});
						exts.PushBack(p);
					}
				}
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					const NkPlanForme &fo = n.formes[i];
					if ((fo.genre != NkPlanGenreForme::NK_SALLE_CERCLE && fo.genre != NkPlanGenreForme::NK_SALLE_POLY) || NkPlanTypeOuvert(doc, fo.type))
						continue;
					NkVector<NkPlanPoint> c;
					NkPlanFormeContour(fo, -(fo.epaisseur > 0 ? fo.epaisseur : doc.murExt), c);
					exts.PushBack(c);
				}
				// (FORMES-2, gardé sous « forme_emprise_axe ») : « aire », la somme des pièces et des salles à l'axe des murs
				if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_EMPRISE_AXE)
					aire = NkPlanArrondi(NkPlanAireUnionDemi(exts));
				eb.aire = aire;
				total += aire;
				sortie.PushBack(eb);
			}
			const nk_int64 terrain = doc.aTerrain ? 4 * doc.terrain.largeur * doc.terrain.profondeur : 0; // quarts
			ces = terrain > 0 ? DivArr(total * 10000, terrain) : 0;
		}

		NkString NkPlanSvgMasse(const NkPlanDocument &doc, nk_int32 numero, nk_int32 total) {
			// (FORMES-2) LE PLAN DE MASSE. Le repère du plan a son origine au coin sud-ouest du terrain (largeur selon x,
			// profondeur selon y) ; la rue longe la limite sud, de la largeur écrite (« rue »). L'emprise au sol d'un
			// bâtiment : les pièces et les salles de son niveau le plus bas, sauf les vides et les pièces ouvertes ;
			// (FORMES-2) à l'axe des murs ; (FORMES-4) au nu extérieur, l'union des contours élargis (`data-nu`), contre-
			// épreuve « forme_emprise_axe ». Ses reculs : (FORMES-2) de son rectangle englobant aux quatre limites ; (FORMES-3) de son contour au
			// nu extérieur, voir plus bas. Le CES : la somme des emprises sur
			// l'aire du terrain. Attributs relus par le banc : `data-masse`, `data-mesure="terrain"`, `data-batiment` et
			// `data-emprise` (m²), `data-recul` et `data-valeur` (unités), `data-ces` (dix-millièmes).
			// (FORMES-3) la rue longe le côté écrit (« cote_rue », sud par défaut), sur toute la limite ou sur le segment
			// écrit ; ses reculs se mesurent depuis le VRAI contour du bâtiment, au nu extérieur des murs (pièces élargies
			// du demi-mur extérieur, salles rondes et polygonales à leur nu extérieur), et chaque cote part du point du
			// contour le plus proche de la limite. Attributs en plus : `data-rue` (le côté), `data-recul-x`, `data-recul-y`
			// (le point de départ sur le contour, demi-unités). Contre-épreuves « forme_rue_cote_ignore »,
			// « forme_recul_englobant » (le premier essai : l'englobant à l'axe des murs).
			const NkPlanTerrain &t = doc.terrain;
			const NkString cote = t.coteRue.Empty() || NkPlanMutationActive() == NkPlanMutation::NK_FORME_RUE_COTE_IGNORE ? NkString("sud") : t.coteRue;
			const bool rueX = cote == "sud" || cote == "nord"; // la rue longe une limite parallèle à x
			const nk_int64 rDe = t.aSegmentRue && NkPlanMutationActive() != NkPlanMutation::NK_FORME_RUE_COTE_IGNORE ? t.rueDe : 0;
			const nk_int64 rA = t.aSegmentRue && NkPlanMutationActive() != NkPlanMutation::NK_FORME_RUE_COTE_IGNORE ? t.rueA : (rueX ? t.largeur : t.profondeur);
			// l'étendue dessinée (unités) : le terrain et sa rue
			const nk_int64 ex0 = cote == "ouest" ? -t.rue : 0, ex1 = cote == "est" ? t.largeur + t.rue : t.largeur;
			const nk_int64 ey0 = cote == "sud" ? -t.rue : 0, ey1 = cote == "nord" ? t.profondeur + t.rue : t.profondeur;
			Feuille f;
			f.ech = kEchelles[sizeof(kEchelles) / sizeof(kEchelles[0]) - 1];
			for (nk_int64 e : kEchelles)
				if (DivArr((ex1 - ex0) * 10, e) <= kZx1 - kZx0 - 3000 && DivArr((ey1 - ey0) * 10, e) <= kZy1 - kZy0 - 3000) {
					f.ech = e;
					break;
				}
			// (FORMES-2, la rue au sud seulement : ox = kZx0 + (kZx1 - kZx0 - L(largeur)) / 2 ;
			//  oy = kZy0 + (kZy1 - kZy0 - L(profondeur + rue)) / 2 + L(profondeur))
			f.ox = kZx0 + (kZx1 - kZx0 - f.L(ex1 - ex0)) / 2 - f.L(ex0);
			f.oy = kZy0 + (kZy1 - kZy0 - f.L(ey1 - ey0)) / 2 + f.L(ey1);
			NkString &o = f.o;
			o += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420mm\" height=\"297mm\" viewBox=\"0 0 420 297\" "
						  "font-family=\"Segoe UI, Arial, sans-serif\" data-masse=\"1\" data-echelle=\"") +
				 Ent(f.ech) + "\">\n<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/>\n";
			auto rectDemi = [](const NkPlanRect &r) { // un rectangle (unités) en polygone de demi-unités
				NkVector<NkPlanPoint> p;
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y0});
				p.PushBack(NkPlanPoint{2 * r.x1, 2 * r.y1});
				p.PushBack(NkPlanPoint{2 * r.x0, 2 * r.y1});
				return p;
			};
			// la rue, puis le terrain
			if (t.rue > 0) {
				// (FORMES-2 : NkPlanRect{0, -t.rue, t.largeur, 0}, data-rue="1", le texte au milieu)
				const NkPlanRect R = cote == "sud"	 ? NkPlanRect{rDe, -t.rue, rA, 0}
									 : cote == "nord" ? NkPlanRect{rDe, t.profondeur, rA, t.profondeur + t.rue}
									 : cote == "ouest" ? NkPlanRect{-t.rue, rDe, 0, rA}
													   : NkPlanRect{t.largeur, rDe, t.largeur + t.rue, rA};
				f.PolyDemi(rectDemi(R), "#D9D9D6", (NkString(" data-rue=\"") + cote + "\"").CStr());
				if (rueX)
					f.TexteF(f.X((R.x0 + R.x1) / 2), f.Y((R.y0 + R.y1) / 2) + 120, NkString("Rue (") + Metres(t.rue) + " m)", "3", "#555", "middle");
				else
					f.TexteF(f.X((R.x0 + R.x1) / 2) + 120, f.Y((R.y0 + R.y1) / 2), NkString("Rue (") + Metres(t.rue) + " m)", "3", "#555", "middle", false,
							 false, true);
			}
			f.PolyDemi(rectDemi(NkPlanRect{0, 0, t.largeur, t.profondeur}), "#EEF3E6",
					   " stroke=\"#1E1E1E\" stroke-width=\"0.5\" stroke-dasharray=\"3,1\" data-mesure=\"terrain\"");
			// chaque bâtiment : son emprise, son nom, ses reculs
			// (24/12) les emprises, leurs contours et le CES viennent de NkPlanEmprises (le même calcul, sorti d'ici
			// pour la fenêtre de NKPlan) ; avant : calculés dans cette boucle, bâtiment par bâtiment
			NkVector<NkPlanEmpriseBatiment> lesEmprises;
			nk_int64 emprises = 0, cesCalcule = 0; // en quarts (demi-unités²) ; dix-millièmes
			NkPlanEmprises(doc, lesEmprises, emprises, cesCalcule);
			NkString cotesRecul; // les cotes des reculs de tous les bâtiments, posées par-dessus
			for (nk_size ie = 0; ie < lesEmprises.Size(); ++ie) {
				const NkPlanEmpriseBatiment &eb = lesEmprises[ie];
				const NkPlanBatiment &b = doc.batiments[eb.batiment];
				const NkVector<NkVector<NkPlanPoint>> &polys = eb.axe;
				const NkVector<NkVector<NkPlanPoint>> &exts = eb.nu;
				const nk_int64 aire = eb.aire;
				const bool auNu = NkPlanMutationActive() != NkPlanMutation::NK_FORME_EMPRISE_AXE;
				nk_int64 x0 = polys[0][0].x, x1 = x0, y0 = polys[0][0].y, y1 = y0; // l'englobant, demi-unités
				for (nk_size i = 0; i < polys.Size(); ++i)
					for (nk_size k = 0; k < polys[i].Size(); ++k) {
						const NkPlanPoint &p = polys[i][k];
						x0 = p.x < x0 ? p.x : x0;
						x1 = p.x > x1 ? p.x : x1;
						y0 = p.y < y0 ? p.y : y0;
						y1 = p.y > y1 ? p.y : y1;
					}
				o += NkString("<g data-batiment=\"") + b.id + "\" data-emprise=\"" + M2Attribut(aire) + "\">\n";
				// (FORMES-4) dessous, les contours au nu extérieur, plus sombres et sans trait (`data-nu`, leur union est
				// l'emprise) : les murs du pourtour apparaissent en bande ; dessus, les pièces et les salles à l'axe
				if (auNu)
					for (nk_size i = 0; i < exts.Size(); ++i)
						f.PolyDemi(exts[i], "#6F7882", " data-nu=\"1\"");
				for (nk_size i = 0; i < polys.Size(); ++i)
					f.PolyDemi(polys[i], "#9AA3AD", " stroke=\"#4A4F55\" stroke-width=\"0.15\"");
				o += "</g>\n";
				// le nom, au milieu de la plus grande des parties (au milieu de l'englobant, il tombait entre les parties d'un
				// bâtiment éclaté, comme l'annexe de la maison des formes : premier essai gardé en commentaire)
				//   f.TexteF(f.X((x0 + x1) / 4), f.Y((y0 + y1) / 4) + 120, SurUneLigne(b.nom), "2.8", "#1E1E1E", "middle", true, true);
				nk_size grand = 0;
				double aireGrand = -1.0;
				for (nk_size i = 0; i < polys.Size(); ++i) {
					const double a = NkPlanAireDemi(polys[i]) < 0.0 ? -NkPlanAireDemi(polys[i]) : NkPlanAireDemi(polys[i]);
					if (a > aireGrand) {
						aireGrand = a;
						grand = i;
					}
				}
				nk_int64 gx0 = polys[grand][0].x, gx1 = gx0, gy0 = polys[grand][0].y, gy1 = gy0;
				for (nk_size k = 0; k < polys[grand].Size(); ++k) {
					const NkPlanPoint &p = polys[grand][k];
					gx0 = p.x < gx0 ? p.x : gx0;
					gx1 = p.x > gx1 ? p.x : gx1;
					gy0 = p.y < gy0 ? p.y : gy0;
					gy1 = p.y > gy1 ? p.y : gy1;
				}
				// (le nom s'écrit avec les cotes, par-dessus tous les bâtiments : plus bas)
				// les reculs (unités) : ouest, est, sud, nord, chacun en cote entre le bâtiment et la limite
				const nk_int64 X0 = x0 / 2, X1 = x1 / 2, Y0 = y0 / 2, Y1 = y1 / 2;
				// chaque cote part de la partie qui touche ce côté de l'englobant, à son milieu (premier essai : au milieu
				// de l'englobant ; sur un bâtiment éclaté, la cote finissait dans le vide)
				//   ym = (Y0 + Y1) / 2, xm = (X0 + X1) / 2
				// le milieu (unités) d'une partie dont un sommet est sur « bord » (demi-unités) : bord en x (ouest, est) -> le
				// milieu en y ; bord en y (sud, nord) -> le milieu en x
				auto milieuDe = [&polys](nk_int64 bord, bool selonX) {
					for (nk_size i = 0; i < polys.Size(); ++i) {
						bool touche = false;
						nk_int64 a = selonX ? polys[i][0].y : polys[i][0].x, z = a;
						for (nk_size k = 0; k < polys[i].Size(); ++k) {
							const NkPlanPoint &p = polys[i][k];
							touche = touche || (selonX ? p.x : p.y) == bord;
							const nk_int64 v = selonX ? p.y : p.x;
							a = v < a ? v : a;
							z = v > z ? v : z;
						}
						// au quart de la partie, pas au milieu : le nom du bâtiment, au milieu de sa plus grande partie, ne tombe
						// pas sur la cote (premier essai : (a + z) / 4, le milieu)
						if (touche)
							return (3 * a + z) / 8;
					}
					return bord / 2;
				};
				const nk_int64 mO = milieuDe(x0, true), mE = milieuDe(x1, true), mS = milieuDe(y0, false), mN = milieuDe(y1, false);
				const char *noms[4] = {"ouest", "est", "sud", "nord"};
				// (FORMES-2, gardé sous « forme_recul_englobant ») : les valeurs depuis l'englobant à l'axe des murs
				nk_int64 valeurs[4] = {X0, t.largeur - X1, Y0, t.profondeur - Y1};
				// le point de départ de chaque cote sur le bâtiment (demi-unités) : (premier essai) le bord de l'englobant, au
				// quart de la partie qui le touche
				nk_int64 departX[4] = {x0, x1, 2 * mS, 2 * mN}, departY[4] = {2 * mO, 2 * mE, y0, y1};
				if (NkPlanMutationActive() != NkPlanMutation::NK_FORME_RECUL_ENGLOBANT) {
					// (FORMES-3) LE VRAI CONTOUR, au nu extérieur : chaque pièce élargie du demi-mur extérieur (la demi-épaisseur
					// en demi-unités vaut l'épaisseur en unités), chaque salle à son nu extérieur ; le recul vers une limite
					// est l'écart au sommet le plus proche (exact : des polygones, et le 48-gone d'un cercle a ses sommets aux
					// quatre points cardinaux) ; la cote part de ce sommet, ou du quart du côté qui longe la limite. (FORMES-4 :
					// les contours « exts » se construisent plus haut, avant l'emprise qui s'en sert aussi.)
					for (int k = 0; k < 4; ++k) {
						const bool enX = k < 2, plusPetit = k == 0 || k == 2; // ouest, est : x ; sud, nord : y
						nk_int64 v = enX ? exts[0][0].x : exts[0][0].y;
						for (nk_size i = 0; i < exts.Size(); ++i)
							for (nk_size j = 0; j < exts[i].Size(); ++j) {
								const nk_int64 w = enX ? exts[i][j].x : exts[i][j].y;
								v = plusPetit ? (w < v ? w : v) : (w > v ? w : v);
							}
						// la première partie qui atteint v : l'étendue, le long de la limite, de ses sommets sur v
						bool trouve = false;
						nk_int64 lo = 0, hi = 0;
						for (nk_size i = 0; i < exts.Size() && !trouve; ++i)
							for (nk_size j = 0; j < exts[i].Size(); ++j) {
								if ((enX ? exts[i][j].x : exts[i][j].y) != v)
									continue;
								const nk_int64 u = enX ? exts[i][j].y : exts[i][j].x;
								lo = trouve ? (u < lo ? u : lo) : u;
								hi = trouve ? (u > hi ? u : hi) : u;
								trouve = true;
							}
						const nk_int64 pos = (3 * lo + hi) / 4;
						departX[k] = enX ? v : pos;
						departY[k] = enX ? pos : v;
						const nk_int64 vu = DivArr(v, 2); // unités
						valeurs[k] = k == 0 ? vu : (k == 1 ? t.largeur - vu : (k == 2 ? vu : t.profondeur - vu));
					}
				}
				auto XD = [&f](nk_int64 d) { return f.ox + DivArr(d * 10, 2 * f.ech); }; // demi-unités -> feuille
				auto YD = [&f](nk_int64 d) { return f.oy - DivArr(d * 10, 2 * f.ech); };
				// les cotes s'écrivent à part et se posent APRÈS tous les bâtiments : un bâtiment dessiné ensuite ne cache plus
				// le texte d'une cote qui le traverse (premier essai : la cote nord de la maison, sous le kiosque)
				const NkString avant = o;
				o = NkString();
				f.TexteF(f.X((gx0 + gx1) / 4), f.Y((gy0 + gy1) / 4) + 120, SurUneLigne(b.nom), "2.8", "#1E1E1E", "middle", true, true);
				for (int k = 0; k < 4; ++k) {
					o += NkString("<g data-recul=\"") + noms[k] + "\" data-batiment=\"" + b.id + "\" data-valeur=\"" + NkPlanNombreTexte(valeurs[k]) +
						 "\" data-recul-x=\"" + Ent(departX[k]) + "\" data-recul-y=\"" + Ent(departY[k]) + "\">\n";
					// (FORMES-2 : f.CoteF(f.X(0), f.X(X0), f.Y(mO), ...) et ainsi de suite, depuis l'englobant)
					if (k == 0)
						f.CoteF(f.X(0), XD(departX[k]), YD(departY[k]), true, Metres(valeurs[k]));
					else if (k == 1)
						f.CoteF(XD(departX[k]), f.X(t.largeur), YD(departY[k]), true, Metres(valeurs[k]));
					else if (k == 2)
						f.CoteF(f.Y(0), YD(departY[k]), XD(departX[k]), false, Metres(valeurs[k]));
					else
						f.CoteF(YD(departY[k]), f.Y(t.profondeur), XD(departX[k]), false, Metres(valeurs[k]));
					o += "</g>\n";
				}
				cotesRecul += o;
				o = avant;
			}
			o += cotesRecul;
			// le coefficient d'emprise au sol
			const nk_int64 terrain = 4 * t.largeur * t.profondeur; // quarts
			const nk_int64 ces = cesCalcule; // (avant : terrain > 0 ? DivArr(emprises * 10000, terrain) : 0, calculé ici)
			o += NkString("<g data-ces=\"") + NkPlanNombreTexte(ces) + "\" data-emprise-totale=\"" + M2Attribut(emprises) + "\">\n";
			f.TexteF(kZx0, kZy1 + 900,
					 NkString("Terrain : ") + Metres(t.largeur) + " × " + Metres(t.profondeur) + " m = " + NkPlanQuartsFr(terrain) +
						 " m² · emprise au sol : " + NkPlanQuartsFr(emprises) + " m² · CES : " + Metres(ces),
					 "2.8", "#1E1E1E", "start", true);
			o += "</g>\n";
			CadreEtCartouche(f, doc, doc.titre, "Plan de masse · le terrain, l'emprise au sol, les reculs aux limites", numero, total);
			o += "</svg>\n";
			return o;
		}

		NkString NkPlanHtmlDossier(const NkPlanDocument &doc) {
			// (23/12) après les niveaux, pour chaque bâtiment : la feuille des façades et celle des coupes (lot 5)
			// (FORMES-2) en tête, le plan de masse (si le plan a un terrain) ; les niveaux portent les traits des coupes
			const bool masse = doc.aTerrain && NkPlanMutationActive() != NkPlanMutation::NK_FORME_MASSE_ABSENTE;
			nk_int32 total = masse ? 1 : 0;
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib)
				total += static_cast<nk_int32>(doc.batiments[ib].niveaux.Size()) + 2;
			NkPlanMaquette maquette;
			NkPlanMaquetteConstruire(doc, maquette);
			NkString h("<!doctype html>\n<meta charset=\"utf-8\">\n<title>");
			h += Xml(doc.titre.Empty() ? NkString("Plan") : doc.titre);
			h += "</title>\n<style>@page{size:420mm 297mm;margin:0}body{margin:0}svg{display:block}</style>\n";
			nk_int32 numero = 0;
			if (masse) {
				h += "<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
				h += NkPlanSvgMasse(doc, ++numero, total);
				h += "</div>\n";
			}
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib) {
				nk_int64 xA = 0, yB = 0;
				bool plans = false;
				for (nk_size in = 0; in < doc.batiments[ib].niveaux.Size() && !plans; ++in)
					plans = doc.batiments[ib].niveaux[in].pieces.Size() > 0 || doc.batiments[ib].niveaux[in].formes.Size() > 0;
				if (plans)
					NkPlanPlansDeCoupe(doc, maquette, ib, xA, yB);
				for (nk_size in = 0; in < doc.batiments[ib].niveaux.Size(); ++in) {
					h += "<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
					// (avant FORMES-2 : NkPlanSvgNiveau, sans les traits des coupes)
					h += NkPlanSvgNiveauCoupes(doc, ib, in, ++numero, total, plans, xA, yB);
					h += "</div>\n";
				}
			}
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib) {
				h += "<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
				h += NkPlanSvgFacades(doc, maquette, ib, ++numero, total);
				h += "</div>\n<div style=\"width:420mm;height:296.8mm;overflow:hidden;page-break-after:always\">\n";
				h += NkPlanSvgCoupes(doc, maquette, ib, ++numero, total);
				h += "</div>\n";
			}
			return h;
		}

		namespace {
			/// Vrai si `nom` contient `mot` (en minuscules, lettres ASCII sans casse).
			bool NomContient(const NkString &nom, const char *mot) {
				const char *s = nom.CStr();
				for (nk_size i = 0; i < nom.Length(); ++i) {
					nk_size k = 0;
					while (mot[k]) {
						char c = s[i + k];
						if (!c)
							break;
						if (c >= 'A' && c <= 'Z')
							c = static_cast<char>(c - 'A' + 'a');
						if (c != mot[k])
							break;
						++k;
					}
					if (!mot[k])
						return true;
				}
				return false;
			}
		} // namespace

		int NkPlanMeublesDe(const NkPlanPiece &q, NkPlanMeuble *sortie, int max) {
			NkPlanMeuble l[4];
			int n = 0;
			auto mettre = [&l, &n](const char *nom, nk_int64 largeur, nk_int64 profondeur) {
				if (n < 4)
					l[n++] = NkPlanMeuble{nom, largeur, profondeur};
			};
			if (NkPlanMutationActive() == NkPlanMutation::NK_USAGES_NAIFS) { // la table d'avant (contre-épreuve)
				if (q.type == "eau" && q.wc)
					mettre("wc", 4000, 6500);
				else if (q.type == "eau") {
					mettre("douche", 9000, 9000);
					mettre("lavabo", 6000, 4500);
				}
			} else if (q.type == "eau") {
				// une pièce d'eau se lit à son nom : buanderie, WC, douche, bain
				if (NomContient(q.nom, "buanderie") || NomContient(q.nom, "laverie") || NomContient(q.nom, "lingerie")) {
					mettre("lave_linge", 6000, 6000);
					mettre("evier", 6000, 4500);
				} else if (q.wc || (NomContient(q.nom, "wc") && !NomContient(q.nom, "douche"))) {
					mettre("wc", 4000, 6500);
					if (NomContient(q.nom, "vestiaire") || NomContient(q.nom, "accessible"))
						mettre("lave_mains", 4500, 3500);
				} else if (NomContient(q.nom, "bain")) {
					mettre("baignoire", 17000, 7000);
					mettre("lavabo", 6000, 4500);
				} else if (NomContient(q.nom, "douche") || NomContient(q.nom, "salle") || NomContient(q.nom, "eau")) {
					mettre("douche", 9000, 9000);
					mettre("lavabo", 6000, 4500);
				} else
					mettre("lavabo", 6000, 4500);
			}
			if (NkPlanMutationActive() != NkPlanMutation::NK_USAGES_NAIFS || !(q.type == "eau")) {
				if (q.type == "chambre")
					mettre("lit", 16000, 20000);
				else if (q.type == "studio") {
					mettre("lit", 14000, 19000);
					mettre("plan_de_travail", 18000, 6000);
				} else if (q.type == "cuisine" || q.type == "cuisine_ext")
					mettre("plan_de_travail", 24000, 6000);
				else if (q.type == "sejour")
					mettre("canape", 20000, 9000);
				else if (q.type == "bureau")
					mettre("table", 14000, 7000);
				else if (q.type == "dressing")
					mettre("penderie", 16000, 6000);
				else if (q.type == "magasin")
					mettre("etagere", 12000, 4000);
				else if (q.type == "garage")
					mettre("voiture", 18000, 45000);
			}
			int k = 0;
			for (; k < n && k < max; ++k)
				sortie[k] = l[k];
			return k;
		}

	} // namespace plan
} // namespace nkentseu
