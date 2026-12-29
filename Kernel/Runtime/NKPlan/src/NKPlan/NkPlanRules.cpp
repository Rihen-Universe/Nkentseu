// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlan/NkPlanRules.cpp — le contrôle « pieces » (voir l'en-tête).
// =============================================================================
#include "NKPlan/NkPlanRules.h"
#include "NKPlan/NkPlanSurfaces.h"

namespace nkentseu {
	namespace plan {

		namespace {
			nk_int64 Inter(const NkPlanRect &a, const NkPlanRect &b) {
				const nk_int64 x0 = a.x0 > b.x0 ? a.x0 : b.x0, x1 = a.x1 < b.x1 ? a.x1 : b.x1;
				const nk_int64 y0 = a.y0 > b.y0 ? a.y0 : b.y0, y1 = a.y1 < b.y1 ? a.y1 : b.y1;
				return (x1 > x0 && y1 > y0) ? (x1 - x0) * (y1 - y0) : 0;
			}

			/// L'épaisseur du plus épais mur d'orientation s sur la ligne pos qui touche le segment a..b (0 sinon).
			nk_int64 HalfWall2(const NkVector<NkPlanDerivedWall> &M, NkPlanOrientation s, nk_int64 pos, nk_int64 a,
							   nk_int64 b) {
				nk_int64 t = 0;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (M[i].orientation == s && M[i].pos == pos && M[i].a < b && a < M[i].b && M[i].thickness > t)
						t = M[i].thickness;
				return t; // en coordonnées doublées, c'est la demi-épaisseur
			}

			/// La largeur nette d'un rectangle (la plus petite des deux), en coordonnées doublées.
			nk_int64 NetWidth2(const NkVector<NkPlanDerivedWall> &M, const NkPlanRect &r) {
				const nk_int64 lx = 2 * (r.x1 - r.x0) -
									HalfWall2(M, NkPlanOrientation::NK_PlanOrientation_V, r.x0, r.y0, r.y1) -
									HalfWall2(M, NkPlanOrientation::NK_PlanOrientation_V, r.x1, r.y0, r.y1);
				const nk_int64 ly = 2 * (r.y1 - r.y0) -
									HalfWall2(M, NkPlanOrientation::NK_PlanOrientation_H, r.y0, r.x0, r.x1) -
									HalfWall2(M, NkPlanOrientation::NK_PlanOrientation_H, r.y1, r.x0, r.x1);
				return lx < ly ? lx : ly;
			}

			void Gap(NkVector<NkPlanDeviation> &E, const char *rule, const NkString &sentence) {
				NkPlanDeviation e;
				e.rule = rule;
				e.sentence = sentence;
				E.PushBack(e);
			}

			/// Une longueur en coordonnées doublées, en mètres à deux décimales (« 1,18 »).
			NkString Meters2(nk_int64 v2) {
				// 1 cm = 100 unités = 200 en coordonnées doublées ; arrondi au centimètre le plus proche, deux
				// décimales toujours écrites (« 2,00 » et non « 2 », comme le prototype Python)
				const bool neg = v2 < 0;
				const nk_int64 cm = ((neg ? -v2 : v2) + 100) / 200;
				NkString o = NkPlanNumberText((cm / 100) * NK_PLAN_UNITS_PER_METER);
				if (neg)
					o = NkString("-") + o;
				o.Append(',');
				o.Append(static_cast<char>('0' + static_cast<int>((cm % 100) / 10)));
				o.Append(static_cast<char>('0' + static_cast<int>(cm % 10)));
				return o;
			}
		} // namespace

		nk_int32 NkPlanCheckRooms(const NkPlanDocument &doc, NkVector<NkPlanDeviation> &deviations, NkString &summary) {
			const bool silent = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Silent_Rules;
			nk_int64 bedroomMin = 0, showerMin = 0, wcMin = 0, corridor = 0;
			const bool hasBedroom = NkPlanRule(doc, "chambre_min", bedroomMin);
			const bool hasShower = NkPlanRule(doc, "douche_min", showerMin);
			const bool hasWc = NkPlanRule(doc, "wc_min", wcMin);
			const bool hasCorridor = NkPlanRule(doc, "couloir", corridor);
			nk_int32 views = 0;
			NkVector<NkPlanDerivedWall> M;
			NkVector<nk_int64> S;
			NkVector<NkPlanRect> rr;
			const NkVector<NkPlanRect> none;
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib)
				for (nk_size in = 0; in < doc.buildings[ib].levels.Size(); ++in) {
					const NkPlanLevel &n = doc.buildings[ib].levels[in];
					const NkString place = NkString("niveau ") + n.id + " : ";
					// 1. aucun recouvrement (deux rectangles, de deux pièces ou de la même)
					for (nk_size i = 0; i < n.rooms.Size(); ++i)
						for (nk_size ki = 0; ki < n.rooms[i].rects.Size(); ++ki)
							for (nk_size j = i; j < n.rooms.Size(); ++j)
								for (nk_size kj = (j == i ? ki + 1 : 0); kj < n.rooms[j].rects.Size(); ++kj)
									if (!silent && Inter(n.rooms[i].rects[ki], n.rooms[j].rects[kj]) > 0)
										Gap(deviations, "pieces",
											place + n.rooms[i].id + " et " + n.rooms[j].id + " se recouvrent");
					// 2. aucun trou (les loggias exceptées)
					rr.Clear();
					NkPlanRect bb;
					bool first = true;
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						if (n.rooms[i].type == "loggia")
							continue;
						for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
							const NkPlanRect &r = n.rooms[i].rects[k];
							rr.PushBack(NkPlanRect{2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1});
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
					}
					// (24/12) PAR BLOC. La boîte englobante d'un niveau qui porte DEUX bâtisses séparées (le
					// garage et le local du jardin, à 1 m l'un de l'autre) comptait l'allée entre elles comme un trou :
					// l'exemple livré de la fenêtre NKPlan disait « règles à revoir » dès l'ouverture (46 m² au
					// jardin). Les rectangles qui se touchent (bord ou coin) forment un bloc ; chaque bloc doit remplir
					// SA boîte. Un seul bloc : rien ne change. Contre-épreuve NK_PLAN_MUTATION=trou_boite_unique : la
					// boîte unique d'avant, gardée ci-dessous.
					if (!first && NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Hole_Single_Box) {
						const nk_int64 hole = 4 * (bb.x1 - bb.x0) * (bb.y1 - bb.y0) - NkPlanAreaMinus(rr, none);
						if (!silent && hole > 0)
							Gap(deviations, "pieces",
								place + "un trou de " + NkPlanQuartersFr(hole) + " m² entre les pièces");
					} else if (!first) {
						// le bloc de chaque rectangle (étiquettes propagées jusqu'à stabilité : quelques dizaines de
						// pièces)
						NkVector<nk_size> block;
						for (nk_size i = 0; i < rr.Size(); ++i)
							block.PushBack(i);
						bool changed = true;
						while (changed) {
							changed = false;
							for (nk_size i = 0; i < rr.Size(); ++i)
								for (nk_size j = i + 1; j < rr.Size(); ++j) {
									const NkPlanRect &p = rr[i], &q = rr[j];
									const bool touching = p.x0 <= q.x1 && q.x0 <= p.x1 && p.y0 <= q.y1 && q.y0 <= p.y1;
									if (touching && block[i] != block[j]) {
										const nk_size b = block[i] < block[j] ? block[i] : block[j];
										block[i] = b;
										block[j] = b;
										changed = true;
									}
								}
						}
						NkVector<NkPlanRect> rb;
						for (nk_size b = 0; b < rr.Size(); ++b) {
							rb.Clear();
							NkPlanRect bx;
							for (nk_size i = 0; i < rr.Size(); ++i) {
								if (block[i] != b)
									continue;
								const NkPlanRect &r = rr[i];
								if (rb.Empty())
									bx = r;
								bx.x0 = r.x0 < bx.x0 ? r.x0 : bx.x0;
								bx.y0 = r.y0 < bx.y0 ? r.y0 : bx.y0;
								bx.x1 = r.x1 > bx.x1 ? r.x1 : bx.x1;
								bx.y1 = r.y1 > bx.y1 ? r.y1 : bx.y1;
								rb.PushBack(r);
							}
							if (rb.Empty())
								continue;
							// les rectangles sont en coordonnées doublées : l'aire de la boîte est déjà en quarts
							const nk_int64 hole = (bx.x1 - bx.x0) * (bx.y1 - bx.y0) - NkPlanAreaMinus(rb, none);
							if (!silent && hole > 0)
								Gap(deviations, "pieces",
									place + "un trou de " + NkPlanQuartersFr(hole) + " m² entre les pièces");
						}
					}
					// 3. surfaces et largeurs minimales
					NkPlanSurfaces(doc, n, S);
					NkPlanWalls(doc, n, M);
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						++views;
						if (silent)
							continue;
						const nk_int64 s = S[i];
						// une règle en m² (dix-millièmes) vaut r * 4e4 quarts : 1 m² = 4e8 quarts = 1e4 dix-millièmes *
						// 4e4
						const nk_int64 perUnit = NK_PLAN_QUARTERS_PER_M2 / NK_PLAN_UNITS_PER_METER;
						if (hasBedroom && q.type == "chambre" && s < bedroomMin * perUnit)
							Gap(deviations, "pieces",
								place + q.id + " : " + NkPlanQuartersFr(s) + " m² < " +
									NkPlanQuartersFr(bedroomMin * perUnit) + " m² (chambre_min)");
						if (q.type == "eau") {
							const bool a = q.wc ? hasWc : hasShower;
							const nk_int64 mini = q.wc ? wcMin : showerMin;
							if (a && s < mini * perUnit)
								Gap(deviations, "pieces",
									place + q.id + " : " + NkPlanQuartersFr(s) + " m² < " +
										NkPlanQuartersFr(mini * perUnit) +
										(q.wc ? " m² (wc_min)" : " m² (douche_min)"));
						}
						if (hasCorridor && q.type == "circ") {
							nk_int64 w = -1;
							for (nk_size k = 0; k < q.rects.Size(); ++k) {
								const nk_int64 l = NetWidth2(M, q.rects[k]);
								if (w < 0 || l < w)
									w = l;
							}
							if (w >= 0 && w < 2 * corridor)
								Gap(deviations, "pieces",
									place + q.id + " : " + Meters2(w) + " m nets < " + Meters2(2 * corridor) +
										" m (couloir)");
						}
					}
				}
			summary = NkString("pieces : ") + NkPlanNumberText(static_cast<nk_int64>(views) * NK_PLAN_UNITS_PER_METER) +
					  " pièces sans recouvrement ni trou ; chambres, pièces d'eau et circulations à leurs minimums";
			if (!hasBedroom || !hasShower || !hasWc || !hasCorridor)
				summary += NkString(" (valeurs absentes, non vérifiées :") + (hasBedroom ? "" : " chambre_min") +
						   (hasShower ? "" : " douche_min") + (hasWc ? "" : " wc_min") +
						   (hasCorridor ? "" : " couloir") + ")";
			return views;
		}

	} // namespace plan
} // namespace nkentseu
