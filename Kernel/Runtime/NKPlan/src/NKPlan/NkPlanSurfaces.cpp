// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanSurfaces.cpp — les murs déduits et les surfaces nettes (voir l'en-tête pour la loi).
// =============================================================================
#include "NKPlan/NkPlanSurfaces.h"

namespace nkentseu {
	namespace plan {

		namespace {
			/// Tri par insertion puis dédoublonnage (quelques centaines de valeurs au plus par niveau).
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
				nk_size k = 0;
				for (nk_size i = 0; i < v.Size(); ++i)
					if (k == 0 || v[k - 1] != v[i])
						v[k++] = v[i];
				v.Resize(k);
			}

			/// La pièce qui contient le point (coordonnées QUADRUPLÉES : sonde au milieu d'un segment), ou -1.
			nk_int32 Dans4(const NkPlanNiveau &n, nk_int64 x4, nk_int64 y4) {
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					const NkPlanPiece &q = n.pieces[i];
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &r = q.rects[k];
						if (4 * r.x0 < x4 && x4 < 4 * r.x1 && 4 * r.y0 < y4 && y4 < 4 * r.y1)
							return static_cast<nk_int32>(i);
					}
				}
				return -1;
			}

			bool Paire(const NkVector<NkPlanPaire> &L, const NkPlanNiveau &n, nk_int32 a, nk_int32 b) {
				// (23/12, vu sur un plan réel) une paire peut citer « dehors » (index -1) ; première version : faux dès
				// qu'un côté était dehors (« if (a < 0 || b < 0) return false; »), ce qui perdait les murets de façade
				const NkString dehors("dehors");
				const NkString &A = a < 0 ? dehors : n.pieces[static_cast<nk_size>(a)].id;
				const NkString &B = b < 0 ? dehors : n.pieces[static_cast<nk_size>(b)].id;
				for (nk_size i = 0; i < L.Size(); ++i)
					if ((L[i].a == A && L[i].b == B) || (L[i].a == B && L[i].b == A))
						return true;
				return false;
			}

			/// Le genre du mur entre a et b ; faux s'il n'y a pas de mur.
			bool Genre(const NkPlanDocument &doc, const NkPlanNiveau &n, nk_int32 a, nk_int32 b, NkPlanGenreMur &g) {
				if (a == b)
					return false;
				if (NkPlanMutationActive() != NkPlanMutation::NK_SANS_MUR_IGNORE && Paire(n.sansMur, n, a, b))
					return false;
				if (Paire(n.murets, n, a, b)) {
					g = NkPlanGenreMur::NK_MURET;
					return true;
				}
				const bool oa = a < 0 || NkPlanTypeOuvert(doc, n.pieces[static_cast<nk_size>(a)].type);
				const bool ob = b < 0 || NkPlanTypeOuvert(doc, n.pieces[static_cast<nk_size>(b)].type);
				const bool vide = (a >= 0 && n.pieces[static_cast<nk_size>(a)].type == "vide") ||
								  (b >= 0 && n.pieces[static_cast<nk_size>(b)].type == "vide");
				// (23/12, vu sur un plan réel) entre deux logements : un mur épais, qui arrête le bruit et le feu ; sauf entre deux
				// pièces ouvertes dont l'une est commune (une galerie devant une loggia), hors « vide »
				if (a >= 0 && b >= 0 && NkPlanMutationActive() != NkPlanMutation::NK_LOGEMENTS_IGNORES) {
					const NkString &la = n.pieces[static_cast<nk_size>(a)].logement;
					const NkString &lb = n.pieces[static_cast<nk_size>(b)].logement;
					if (!(la == lb) && !(oa && ob && !vide && (la == "commun" || lb == "commun"))) {
						g = NkPlanGenreMur::NK_EXT;
						return true;
					}
				}
				if (oa && ob) {
					if (!vide)
						return false;
					g = NkPlanGenreMur::NK_EXT;
					return true;
				}
				g = (oa || ob) ? NkPlanGenreMur::NK_EXT : NkPlanGenreMur::NK_INT;
				return true;
			}

			/// Un « plein » force-t-il un mur ext sur cette ligne entre a et b ?
			bool Plein(const NkPlanNiveau &n, NkPlanSens s, nk_int64 pos, nk_int32 a, nk_int32 b) {
				if (!(a < 0 || b < 0) || a == b)
					return false;
				const nk_int32 p = a < 0 ? b : a;
				for (nk_size i = 0; i < n.pleins.Size(); ++i) {
					const NkPlanPlein &q = n.pleins[i];
					if (q.sens == s && q.pos == pos && q.piece == n.pieces[static_cast<nk_size>(p)].id)
						return true;
				}
				return false;
			}

			void Chiffres(NkString &s, nk_uint64 v, int largeur) {
				char tmp[24];
				int k = 0;
				do {
					tmp[k++] = static_cast<char>('0' + static_cast<int>(v % 10u));
					v /= 10u;
				} while (v || k < largeur);
				while (k)
					s.Append(tmp[--k]);
			}
		} // namespace

		bool NkPlanTypeOuvert(const NkPlanDocument &doc, const NkString &type) {
			if (doc.aOuverts && NkPlanMutationActive() != NkPlanMutation::NK_OUVERTS_IGNORES) {
				for (nk_size i = 0; i < doc.ouverts.Size(); ++i)
					if (doc.ouverts[i] == type)
						return true;
				return false;
			}
			return type == "porche" || type == "loggia" || type == "terrasse" || type == "vide" || type == "escalier_ext" ||
				   type == "cuisine_ext";
		}

		void NkPlanMurs(const NkPlanDocument &doc, const NkPlanNiveau &n, NkVector<NkPlanMurDeduit> &sortie) {
			sortie.Clear();
			NkVector<nk_int64> X, Y;
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
					const NkPlanRect &r = n.pieces[i].rects[k];
					X.PushBack(r.x0);
					X.PushBack(r.x1);
					Y.PushBack(r.y0);
					Y.PushBack(r.y1);
				}
			TrierUniques(X);
			TrierUniques(Y);
			const nk_int64 sonde4 = 4 * (NK_PLAN_PAR_METRE / 100); // 0,01 m, en coordonnées quadruplées
			NkVector<NkPlanMurDeduit> brut;
			for (int passe = 0; passe < 2; ++passe) {
				const NkPlanSens s = passe == 0 ? NkPlanSens::NK_V : NkPlanSens::NK_H;
				const NkVector<nk_int64> &L = passe == 0 ? X : Y; // les lignes
				const NkVector<nk_int64> &T = passe == 0 ? Y : X; // les segments le long de chaque ligne
				for (nk_size i = 0; i < L.Size(); ++i)
					for (nk_size k = 0; k + 1 < T.Size(); ++k) {
						const nk_int64 m4 = 2 * (T[k] + T[k + 1]);
						const nk_int64 l4 = 4 * L[i];
						const nk_int32 a = s == NkPlanSens::NK_V ? Dans4(n, l4 - sonde4, m4) : Dans4(n, m4, l4 - sonde4);
						const nk_int32 b = s == NkPlanSens::NK_V ? Dans4(n, l4 + sonde4, m4) : Dans4(n, m4, l4 + sonde4);
						NkPlanGenreMur g = NkPlanGenreMur::NK_INT;
						bool mur = false;
						if (Plein(n, s, L[i], a, b)) {
							g = NkPlanGenreMur::NK_EXT;
							mur = true;
						} else
							mur = Genre(doc, n, a, b, g);
						if (!mur)
							continue;
						NkPlanMurDeduit m;
						m.sens = s;
						m.pos = L[i];
						m.a = T[k];
						m.b = T[k + 1];
						m.genre = g;
						m.pieceA = a;
						m.pieceB = b;
						brut.PushBack(m);
					}
			}
			// la fusion des segments voisins (dans l'ordre où ils sont venus, comme le prototype)
			for (nk_size i = 0; i < brut.Size(); ++i) {
				const NkPlanMurDeduit &s = brut[i];
				if (!sortie.Empty()) {
					NkPlanMurDeduit &d = sortie[sortie.Size() - 1];
					if (d.sens == s.sens && d.pos == s.pos && d.b == s.a && d.genre == s.genre && d.pieceA == s.pieceA &&
						d.pieceB == s.pieceB) {
						d.b = s.b;
						continue;
					}
				}
				sortie.PushBack(s);
			}
			const bool cloisonsEpaisses = NkPlanMutationActive() == NkPlanMutation::NK_CLOISON_COMME_MUR;
			for (nk_size i = 0; i < sortie.Size(); ++i) {
				NkPlanMurDeduit &m = sortie[i];
				const nk_int64 t = (m.genre == NkPlanGenreMur::NK_INT && !cloisonsEpaisses) ? doc.murInt : doc.murExt;
				m.epaisseur = t;
				// en coordonnées doublées, la demi-épaisseur vaut l'épaisseur en unités
				if (m.sens == NkPlanSens::NK_V)
					m.r2 = NkPlanRect{2 * m.pos - t, 2 * m.a - t, 2 * m.pos + t, 2 * m.b + t};
				else
					m.r2 = NkPlanRect{2 * m.a - t, 2 * m.pos - t, 2 * m.b + t, 2 * m.pos + t};
			}
		}

		nk_int64 NkPlanAireMoins(const NkVector<NkPlanRect> &rects, const NkVector<NkPlanRect> &obst) {
			NkVector<nk_int64> X, Y;
			for (int l = 0; l < 2; ++l) {
				const NkVector<NkPlanRect> &L = l == 0 ? rects : obst;
				for (nk_size i = 0; i < L.Size(); ++i) {
					X.PushBack(L[i].x0);
					X.PushBack(L[i].x1);
					Y.PushBack(L[i].y0);
					Y.PushBack(L[i].y1);
				}
			}
			TrierUniques(X);
			TrierUniques(Y);
			nk_int64 s = 0;
			NkVector<nk_size> rr, oo;
			for (nk_size i = 0; i + 1 < X.Size(); ++i) {
				const nk_int64 mx = X[i] + X[i + 1]; // milieu, doublé
				rr.Clear();
				oo.Clear();
				for (nk_size k = 0; k < rects.Size(); ++k)
					if (2 * rects[k].x0 < mx && mx < 2 * rects[k].x1)
						rr.PushBack(k);
				if (rr.Empty())
					continue;
				for (nk_size k = 0; k < obst.Size(); ++k)
					if (2 * obst[k].x0 < mx && mx < 2 * obst[k].x1)
						oo.PushBack(k);
				for (nk_size j = 0; j + 1 < Y.Size(); ++j) {
					const nk_int64 my = Y[j] + Y[j + 1];
					bool dedans = false;
					for (nk_size k = 0; k < rr.Size() && !dedans; ++k)
						dedans = 2 * rects[rr[k]].y0 < my && my < 2 * rects[rr[k]].y1;
					if (!dedans)
						continue;
					bool couvert = false;
					for (nk_size k = 0; k < oo.Size() && !couvert; ++k)
						couvert = 2 * obst[oo[k]].y0 < my && my < 2 * obst[oo[k]].y1;
					if (!couvert)
						s += (X[i + 1] - X[i]) * (Y[j + 1] - Y[j]);
				}
			}
			return s;
		}

		void NkPlanSurfaces(const NkPlanDocument &doc, const NkPlanNiveau &n, NkVector<nk_int64> &quarts) {
			quarts.Clear();
			NkVector<NkPlanMurDeduit> M;
			NkPlanMurs(doc, n, M);
			NkVector<NkPlanRect> obst;
			if (NkPlanMutationActive() != NkPlanMutation::NK_MURS_NON_DEDUITS)
				for (nk_size i = 0; i < M.Size(); ++i)
					obst.PushBack(M[i].r2);
			NkVector<NkPlanRect> r2;
			for (nk_size i = 0; i < n.pieces.Size(); ++i) {
				r2.Clear();
				for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
					const NkPlanRect &r = n.pieces[i].rects[k];
					r2.PushBack(NkPlanRect{2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1});
				}
				quarts.PushBack(NkPlanAireMoins(r2, obst));
			}
		}

		NkString NkPlanQuartsTexte(nk_int64 quarts) {
			// 1 millionième de m² = 400 quarts ; arrondi au plus proche
			const bool neg = quarts < 0;
			const nk_uint64 a = static_cast<nk_uint64>(neg ? -quarts : quarts);
			const nk_uint64 micro = (a + 200u) / 400u;
			NkString s;
			if (neg)
				s.Append('-');
			Chiffres(s, micro / 1000000u, 1);
			s.Append('.');
			Chiffres(s, micro % 1000000u, 6);
			return s;
		}

		NkString NkPlanQuartsFr(nk_int64 quarts) {
			const bool neg = quarts < 0;
			const nk_uint64 a = static_cast<nk_uint64>(neg ? -quarts : quarts);
			const nk_uint64 cent = (a + 2000000u) / 4000000u; // 1 centième de m² = 4 000 000 quarts
			NkString s;
			if (neg)
				s.Append('-');
			Chiffres(s, cent / 100u, 1);
			s.Append(',');
			Chiffres(s, cent % 100u, 2);
			return s;
		}

	} // namespace plan
} // namespace nkentseu
