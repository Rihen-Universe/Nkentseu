// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanRegles.cpp — le contrôle « pieces » (voir l'en-tête).
// =============================================================================
#include "NKPlan/NkPlanRegles.h"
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
			nk_int64 DemiMur2(const NkVector<NkPlanMurDeduit> &M, NkPlanSens s, nk_int64 pos, nk_int64 a, nk_int64 b) {
				nk_int64 t = 0;
				for (nk_size i = 0; i < M.Size(); ++i)
					if (M[i].sens == s && M[i].pos == pos && M[i].a < b && a < M[i].b && M[i].epaisseur > t)
						t = M[i].epaisseur;
				return t; // en coordonnées doublées, c'est la demi-épaisseur
			}

			/// La largeur nette d'un rectangle (la plus petite des deux), en coordonnées doublées.
			nk_int64 LargeurNette2(const NkVector<NkPlanMurDeduit> &M, const NkPlanRect &r) {
				const nk_int64 lx = 2 * (r.x1 - r.x0) - DemiMur2(M, NkPlanSens::NK_V, r.x0, r.y0, r.y1) -
									DemiMur2(M, NkPlanSens::NK_V, r.x1, r.y0, r.y1);
				const nk_int64 ly = 2 * (r.y1 - r.y0) - DemiMur2(M, NkPlanSens::NK_H, r.y0, r.x0, r.x1) -
									DemiMur2(M, NkPlanSens::NK_H, r.y1, r.x0, r.x1);
				return lx < ly ? lx : ly;
			}

			void Ecart(NkVector<NkPlanEcart> &E, const char *regle, const NkString &phrase) {
				NkPlanEcart e;
				e.regle = regle;
				e.phrase = phrase;
				E.PushBack(e);
			}

			/// Une longueur en coordonnées doublées, en mètres à deux décimales (« 1,18 »).
			NkString Metres2(nk_int64 v2) {
				// 1 cm = 100 unités = 200 en coordonnées doublées ; arrondi au centimètre le plus proche, deux décimales
				// toujours écrites (« 2,00 » et non « 2 », comme le prototype Python)
				const bool neg = v2 < 0;
				const nk_int64 cm = ((neg ? -v2 : v2) + 100) / 200;
				NkString o = NkPlanNombreTexte((cm / 100) * NK_PLAN_PAR_METRE);
				if (neg)
					o = NkString("-") + o;
				o.Append(',');
				o.Append(static_cast<char>('0' + static_cast<int>((cm % 100) / 10)));
				o.Append(static_cast<char>('0' + static_cast<int>(cm % 10)));
				return o;
			}
		} // namespace

		nk_int32 NkPlanVerifierPieces(const NkPlanDocument &doc, NkVector<NkPlanEcart> &ecarts, NkString &resume) {
			const bool muettes = NkPlanMutationActive() == NkPlanMutation::NK_REGLES_MUETTES;
			nk_int64 chambreMin = 0, doucheMin = 0, wcMin = 0, couloir = 0;
			const bool aChambre = NkPlanRegle(doc, "chambre_min", chambreMin);
			const bool aDouche = NkPlanRegle(doc, "douche_min", doucheMin);
			const bool aWc = NkPlanRegle(doc, "wc_min", wcMin);
			const bool aCouloir = NkPlanRegle(doc, "couloir", couloir);
			nk_int32 vues = 0;
			NkVector<NkPlanMurDeduit> M;
			NkVector<nk_int64> S;
			NkVector<NkPlanRect> rr;
			const NkVector<NkPlanRect> aucun;
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib)
				for (nk_size in = 0; in < doc.batiments[ib].niveaux.Size(); ++in) {
					const NkPlanNiveau &n = doc.batiments[ib].niveaux[in];
					const NkString lieu = NkString("niveau ") + n.id + " : ";
					// 1. aucun recouvrement (deux rectangles, de deux pièces ou de la même)
					for (nk_size i = 0; i < n.pieces.Size(); ++i)
						for (nk_size ki = 0; ki < n.pieces[i].rects.Size(); ++ki)
							for (nk_size j = i; j < n.pieces.Size(); ++j)
								for (nk_size kj = (j == i ? ki + 1 : 0); kj < n.pieces[j].rects.Size(); ++kj)
									if (!muettes && Inter(n.pieces[i].rects[ki], n.pieces[j].rects[kj]) > 0)
										Ecart(ecarts, "pieces", lieu + n.pieces[i].id + " et " + n.pieces[j].id + " se recouvrent");
					// 2. aucun trou (les loggias exceptées)
					rr.Clear();
					NkPlanRect bb;
					bool premier = true;
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						if (n.pieces[i].type == "loggia")
							continue;
						for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
							const NkPlanRect &r = n.pieces[i].rects[k];
							rr.PushBack(NkPlanRect{2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1});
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
					}
					// (24/12, nkplan-2) PAR BLOC. La boîte englobante d'un niveau qui porte DEUX bâtisses séparées (le
					// garage et le local du jardin, à 1 m l'un de l'autre) comptait l'allée entre elles comme un trou :
					// l'exemple livré de la fenêtre NKPlan disait « règles à revoir » dès l'ouverture (46 m² au jardin).
					// Les rectangles qui se touchent (bord ou coin) forment un bloc ; chaque bloc doit remplir SA boîte.
					// Un seul bloc : rien ne change. Contre-épreuve NK_PLAN_MUTATION=trou_boite_unique : la boîte
					// unique d'avant, gardée ci-dessous.
					if (!premier && NkPlanMutationActive() == NkPlanMutation::NK_TROU_BOITE_UNIQUE) {
						const nk_int64 trou = 4 * (bb.x1 - bb.x0) * (bb.y1 - bb.y0) - NkPlanAireMoins(rr, aucun);
						if (!muettes && trou > 0)
							Ecart(ecarts, "pieces", lieu + "un trou de " + NkPlanQuartsFr(trou) + " m² entre les pièces");
					} else if (!premier) {
						// le bloc de chaque rectangle (étiquettes propagées jusqu'à stabilité : quelques dizaines de pièces)
						NkVector<nk_size> bloc;
						for (nk_size i = 0; i < rr.Size(); ++i)
							bloc.PushBack(i);
						bool change = true;
						while (change) {
							change = false;
							for (nk_size i = 0; i < rr.Size(); ++i)
								for (nk_size j = i + 1; j < rr.Size(); ++j) {
									const NkPlanRect &p = rr[i], &q = rr[j];
									const bool touche = p.x0 <= q.x1 && q.x0 <= p.x1 && p.y0 <= q.y1 && q.y0 <= p.y1;
									if (touche && bloc[i] != bloc[j]) {
										const nk_size b = bloc[i] < bloc[j] ? bloc[i] : bloc[j];
										bloc[i] = b;
										bloc[j] = b;
										change = true;
									}
								}
						}
						NkVector<NkPlanRect> rb;
						for (nk_size b = 0; b < rr.Size(); ++b) {
							rb.Clear();
							NkPlanRect bx;
							for (nk_size i = 0; i < rr.Size(); ++i) {
								if (bloc[i] != b)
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
							const nk_int64 trou = (bx.x1 - bx.x0) * (bx.y1 - bx.y0) - NkPlanAireMoins(rb, aucun);
							if (!muettes && trou > 0)
								Ecart(ecarts, "pieces", lieu + "un trou de " + NkPlanQuartsFr(trou) + " m² entre les pièces");
						}
					}
					// 3. surfaces et largeurs minimales
					NkPlanSurfaces(doc, n, S);
					NkPlanMurs(doc, n, M);
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						++vues;
						if (muettes)
							continue;
						const nk_int64 s = S[i];
						// une règle en m² (dix-millièmes) vaut r * 4e4 quarts : 1 m² = 4e8 quarts = 1e4 dix-millièmes * 4e4
						const nk_int64 parUnite = NK_PLAN_QUARTS_PAR_M2 / NK_PLAN_PAR_METRE;
						if (aChambre && q.type == "chambre" && s < chambreMin * parUnite)
							Ecart(ecarts, "pieces", lieu + q.id + " : " + NkPlanQuartsFr(s) + " m² < " +
														NkPlanQuartsFr(chambreMin * parUnite) + " m² (chambre_min)");
						if (q.type == "eau") {
							const bool a = q.wc ? aWc : aDouche;
							const nk_int64 mini = q.wc ? wcMin : doucheMin;
							if (a && s < mini * parUnite)
								Ecart(ecarts, "pieces", lieu + q.id + " : " + NkPlanQuartsFr(s) + " m² < " +
															NkPlanQuartsFr(mini * parUnite) + (q.wc ? " m² (wc_min)" : " m² (douche_min)"));
						}
						if (aCouloir && q.type == "circ") {
							nk_int64 w = -1;
							for (nk_size k = 0; k < q.rects.Size(); ++k) {
								const nk_int64 l = LargeurNette2(M, q.rects[k]);
								if (w < 0 || l < w)
									w = l;
							}
							if (w >= 0 && w < 2 * couloir)
								Ecart(ecarts, "pieces", lieu + q.id + " : " + Metres2(w) + " m nets < " + Metres2(2 * couloir) +
															" m (couloir)");
						}
					}
				}
			resume = NkString("pieces : ") + NkPlanNombreTexte(static_cast<nk_int64>(vues) * NK_PLAN_PAR_METRE) +
					 " pièces sans recouvrement ni trou ; chambres, pièces d'eau et circulations à leurs minimums";
			if (!aChambre || !aDouche || !aWc || !aCouloir)
				resume += NkString(" (valeurs absentes, non vérifiées :") + (aChambre ? "" : " chambre_min") +
						  (aDouche ? "" : " douche_min") + (aWc ? "" : " wc_min") + (aCouloir ? "" : " couloir") + ")";
			return vues;
		}

	} // namespace plan
} // namespace nkentseu
