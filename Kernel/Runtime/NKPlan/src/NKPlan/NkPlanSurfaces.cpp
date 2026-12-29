// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlan/NkPlanSurfaces.cpp — les murs déduits et les surfaces nettes (voir l'en-tête pour la loi).
// =============================================================================
#include "NKPlan/NkPlanSurfaces.h"

namespace nkentseu {
	namespace plan {

		namespace {
			/// Tri par insertion puis dédoublonnage (quelques centaines de valeurs au plus par niveau).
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
				nk_size k = 0;
				for (nk_size i = 0; i < v.Size(); ++i)
					if (k == 0 || v[k - 1] != v[i])
						v[k++] = v[i];
				v.Resize(k);
			}

			/// La pièce qui contient le point (coordonnées QUADRUPLÉES : sonde au milieu d'un segment), ou -1.
			nk_int32 In4(const NkPlanLevel &n, nk_int64 x4, nk_int64 y4) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					const NkPlanRoom &q = n.rooms[i];
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &r = q.rects[k];
						if (4 * r.x0 < x4 && x4 < 4 * r.x1 && 4 * r.y0 < y4 && y4 < 4 * r.y1)
							return static_cast<nk_int32>(i);
					}
				}
				return -1;
			}

			bool Pair(const NkVector<NkPlanPair> &L, const NkPlanLevel &n, nk_int32 a, nk_int32 b) {
				// (23/12, vu sur un plan réel) une paire peut citer « dehors » (index -1) ; première version : faux dès
				// qu'un côté était dehors (« if (a < 0 || b < 0) return false; »), ce qui perdait les murets de façade
				const NkString outside("dehors");
				const NkString &A = a < 0 ? outside : n.rooms[static_cast<nk_size>(a)].id;
				const NkString &B = b < 0 ? outside : n.rooms[static_cast<nk_size>(b)].id;
				for (nk_size i = 0; i < L.Size(); ++i)
					if ((L[i].a == A && L[i].b == B) || (L[i].a == B && L[i].b == A))
						return true;
				return false;
			}

			/// Le genre du mur entre a et b ; faux s'il n'y a pas de mur.
			bool Kind(const NkPlanDocument &doc, const NkPlanLevel &n, nk_int32 a, nk_int32 b, NkPlanWallKind &g) {
				if (a == b)
					return false;
				if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_No_Wall_Ignored &&
					Pair(n.noWallPairs, n, a, b))
					return false;
				if (Pair(n.lowWalls, n, a, b)) {
					g = NkPlanWallKind::NK_PlanWallKind_Low_Wall;
					return true;
				}
				const bool oa = a < 0 || NkPlanIsOpenType(doc, n.rooms[static_cast<nk_size>(a)].type);
				const bool ob = b < 0 || NkPlanIsOpenType(doc, n.rooms[static_cast<nk_size>(b)].type);
				const bool empty = (a >= 0 && n.rooms[static_cast<nk_size>(a)].type == "vide") ||
								   (b >= 0 && n.rooms[static_cast<nk_size>(b)].type == "vide");
				// (23/12, vu sur un plan réel) entre deux logements : un mur épais, qui arrête le bruit et le feu ;
				// sauf entre deux pièces ouvertes dont l'une est commune (une galerie devant une loggia), hors « vide »
				if (a >= 0 && b >= 0 && NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Dwellings_Ignored) {
					const NkString &la = n.rooms[static_cast<nk_size>(a)].dwelling;
					const NkString &lb = n.rooms[static_cast<nk_size>(b)].dwelling;
					if (!(la == lb) && !(oa && ob && !empty && (la == "commun" || lb == "commun"))) {
						g = NkPlanWallKind::NK_PlanWallKind_Exterior;
						return true;
					}
				}
				if (oa && ob) {
					if (!empty)
						return false;
					g = NkPlanWallKind::NK_PlanWallKind_Exterior;
					return true;
				}
				g = (oa || ob) ? NkPlanWallKind::NK_PlanWallKind_Exterior : NkPlanWallKind::NK_PlanWallKind_Interior;
				return true;
			}

			/// Un « plein » force-t-il un mur ext sur cette ligne entre a et b ?
			bool SolidWall(const NkPlanLevel &n, NkPlanOrientation s, nk_int64 pos, nk_int32 a, nk_int32 b) {
				if (!(a < 0 || b < 0) || a == b)
					return false;
				const nk_int32 p = a < 0 ? b : a;
				for (nk_size i = 0; i < n.solidWalls.Size(); ++i) {
					const NkPlanSolidWall &q = n.solidWalls[i];
					if (q.orientation == s && q.pos == pos && q.room == n.rooms[static_cast<nk_size>(p)].id)
						return true;
				}
				return false;
			}

			void Digits(NkString &s, nk_uint64 v, int width) {
				char tmp[24];
				int k = 0;
				do {
					tmp[k++] = static_cast<char>('0' + static_cast<int>(v % 10u));
					v /= 10u;
				} while (v || k < width);
				while (k)
					s.Append(tmp[--k]);
			}
		} // namespace

		bool NkPlanIsOpenType(const NkPlanDocument &doc, const NkString &type) {
			if (doc.hasOpenTypes && NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Open_Types_Ignored) {
				for (nk_size i = 0; i < doc.openTypes.Size(); ++i)
					if (doc.openTypes[i] == type)
						return true;
				return false;
			}
			return type == "porche" || type == "loggia" || type == "terrasse" || type == "vide" ||
				   type == "escalier_ext" || type == "cuisine_ext";
		}

		void NkPlanWalls(const NkPlanDocument &doc, const NkPlanLevel &n, NkVector<NkPlanDerivedWall> &output) {
			output.Clear();
			NkVector<nk_int64> X, Y;
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
					const NkPlanRect &r = n.rooms[i].rects[k];
					X.PushBack(r.x0);
					X.PushBack(r.x1);
					Y.PushBack(r.y0);
					Y.PushBack(r.y1);
				}
			SortUnique(X);
			SortUnique(Y);
			const nk_int64 probe4 = 4 * (NK_PLAN_UNITS_PER_METER / 100); // 0,01 m, en coordonnées quadruplées
			NkVector<NkPlanDerivedWall> raw;
			for (int pass = 0; pass < 2; ++pass) {
				const NkPlanOrientation s =
					pass == 0 ? NkPlanOrientation::NK_PlanOrientation_V : NkPlanOrientation::NK_PlanOrientation_H;
				const NkVector<nk_int64> &L = pass == 0 ? X : Y; // les lignes
				const NkVector<nk_int64> &T = pass == 0 ? Y : X; // les segments le long de chaque ligne
				for (nk_size i = 0; i < L.Size(); ++i)
					for (nk_size k = 0; k + 1 < T.Size(); ++k) {
						const nk_int64 m4 = 2 * (T[k] + T[k + 1]);
						const nk_int64 l4 = 4 * L[i];
						const nk_int32 a = s == NkPlanOrientation::NK_PlanOrientation_V ? In4(n, l4 - probe4, m4)
																						: In4(n, m4, l4 - probe4);
						const nk_int32 b = s == NkPlanOrientation::NK_PlanOrientation_V ? In4(n, l4 + probe4, m4)
																						: In4(n, m4, l4 + probe4);
						NkPlanWallKind g = NkPlanWallKind::NK_PlanWallKind_Interior;
						bool wall = false;
						if (SolidWall(n, s, L[i], a, b)) {
							g = NkPlanWallKind::NK_PlanWallKind_Exterior;
							wall = true;
						} else
							wall = Kind(doc, n, a, b, g);
						if (!wall)
							continue;
						NkPlanDerivedWall m;
						m.orientation = s;
						m.pos = L[i];
						m.a = T[k];
						m.b = T[k + 1];
						m.kind = g;
						m.roomA = a;
						m.roomB = b;
						raw.PushBack(m);
					}
			}
			// la fusion des segments voisins (dans l'ordre où ils sont venus, comme le prototype)
			for (nk_size i = 0; i < raw.Size(); ++i) {
				const NkPlanDerivedWall &s = raw[i];
				if (!output.Empty()) {
					NkPlanDerivedWall &d = output[output.Size() - 1];
					if (d.orientation == s.orientation && d.pos == s.pos && d.b == s.a && d.kind == s.kind &&
						d.roomA == s.roomA && d.roomB == s.roomB) {
						d.b = s.b;
						continue;
					}
				}
				output.PushBack(s);
			}
			const bool thickPartitions = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Partition_As_Wall;
			for (nk_size i = 0; i < output.Size(); ++i) {
				NkPlanDerivedWall &m = output[i];
				const nk_int64 t = (m.kind == NkPlanWallKind::NK_PlanWallKind_Interior && !thickPartitions)
									   ? doc.interiorWall
									   : doc.exteriorWall;
				m.thickness = t;
				// en coordonnées doublées, la demi-épaisseur vaut l'épaisseur en unités
				if (m.orientation == NkPlanOrientation::NK_PlanOrientation_V)
					m.r2 = NkPlanRect{2 * m.pos - t, 2 * m.a - t, 2 * m.pos + t, 2 * m.b + t};
				else
					m.r2 = NkPlanRect{2 * m.a - t, 2 * m.pos - t, 2 * m.b + t, 2 * m.pos + t};
			}
		}

		nk_int64 NkPlanAreaMinus(const NkVector<NkPlanRect> &rects, const NkVector<NkPlanRect> &obst) {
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
			SortUnique(X);
			SortUnique(Y);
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
					bool inside = false;
					for (nk_size k = 0; k < rr.Size() && !inside; ++k)
						inside = 2 * rects[rr[k]].y0 < my && my < 2 * rects[rr[k]].y1;
					if (!inside)
						continue;
					bool covered = false;
					for (nk_size k = 0; k < oo.Size() && !covered; ++k)
						covered = 2 * obst[oo[k]].y0 < my && my < 2 * obst[oo[k]].y1;
					if (!covered)
						s += (X[i + 1] - X[i]) * (Y[j + 1] - Y[j]);
				}
			}
			return s;
		}

		void NkPlanSurfaces(const NkPlanDocument &doc, const NkPlanLevel &n, NkVector<nk_int64> &quarters) {
			quarters.Clear();
			NkVector<NkPlanDerivedWall> M;
			NkPlanWalls(doc, n, M);
			NkVector<NkPlanRect> obst;
			if (NkPlanActiveMutation() != NkPlanMutation::NK_PlanMutation_Walls_Not_Subtracted)
				for (nk_size i = 0; i < M.Size(); ++i)
					obst.PushBack(M[i].r2);
			NkVector<NkPlanRect> r2;
			for (nk_size i = 0; i < n.rooms.Size(); ++i) {
				r2.Clear();
				for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
					const NkPlanRect &r = n.rooms[i].rects[k];
					r2.PushBack(NkPlanRect{2 * r.x0, 2 * r.y0, 2 * r.x1, 2 * r.y1});
				}
				quarters.PushBack(NkPlanAreaMinus(r2, obst));
			}
		}

		NkString NkPlanQuartersText(nk_int64 quarters) {
			// 1 millionième de m² = 400 quarts ; arrondi au plus proche
			const bool neg = quarters < 0;
			const nk_uint64 a = static_cast<nk_uint64>(neg ? -quarters : quarters);
			const nk_uint64 micro = (a + 200u) / 400u;
			NkString s;
			if (neg)
				s.Append('-');
			Digits(s, micro / 1000000u, 1);
			s.Append('.');
			Digits(s, micro % 1000000u, 6);
			return s;
		}

		NkString NkPlanQuartersFr(nk_int64 quarters) {
			const bool neg = quarters < 0;
			const nk_uint64 a = static_cast<nk_uint64>(neg ? -quarters : quarters);
			const nk_uint64 hundred = (a + 2000000u) / 4000000u; // 1 centième de m² = 4 000 000 quarts
			NkString s;
			if (neg)
				s.Append('-');
			Digits(s, hundred / 100u, 1);
			s.Append(',');
			Digits(s, hundred % 100u, 2);
			return s;
		}

	} // namespace plan
} // namespace nkentseu
