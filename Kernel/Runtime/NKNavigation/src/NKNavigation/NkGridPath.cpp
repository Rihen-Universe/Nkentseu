// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkGridPath.cpp : le plus court chemin sur une grille (BFS), puis le lissage par ligne de vue.
// Une case (x, y) est rangée à l'indice y * largeur + x ; 1 veut dire bloquée, 0 libre.
#include "NKNavigation/NkGridPath.h"

namespace nkentseu {
	namespace nav {

		// Une grille neuve : toutes les cases libres ; une taille négative compte pour 0.
		void NkGridPath::Init(int32 width, int32 height) {
			mW = width > 0 ? width : 0;
			mH = height > 0 ? height : 0;
			mBlocked.Resize(static_cast<usize>(mW) * static_cast<usize>(mH));
			for (usize i = 0; i < mBlocked.Size(); ++i) {
				mBlocked[i] = 0;
			}
		}

		// Bloque ou libère une case ; une case hors de la grille est ignorée.
		void NkGridPath::SetBlocked(int32 x, int32 y, bool blocked) {
			if (x < 0 || y < 0 || x >= mW || y >= mH) {
				return;
			}
			mBlocked[static_cast<usize>(y) * static_cast<usize>(mW) + static_cast<usize>(x)] = blocked ? 1 : 0;
		}

		// Hors de la grille compte comme bloqué : le parcours n'en sort jamais.
		bool NkGridPath::IsBlocked(int32 x, int32 y) const noexcept {
			if (x < 0 || y < 0 || x >= mW || y >= mH) {
				return true;
			}
			return mBlocked[static_cast<usize>(y) * static_cast<usize>(mW) + static_cast<usize>(x)] != 0;
		}

		// Ligne de vue : on marche de case en case de (ax, ay) vers (bx, by) ; la première case bloquée l'arrête.
		bool NkGridPath::LineOfSight(int32 ax, int32 ay, int32 bx, int32 by) const noexcept {
			// Bresenham : e = dx - dy est l'erreur entre la droite idéale et la case courante ;
			// 2e >= -dy autorise un pas en x, 2e <= dx un pas en y.
			const int32 dx = bx > ax ? bx - ax : ax - bx;
			const int32 dy = by > ay ? by - ay : ay - by;
			const int32 sx = ax < bx ? 1 : -1;
			const int32 sy = ay < by ? 1 : -1;
			int32 e = dx - dy;
			int32 x = ax, y = ay;
			for (;;) {
				if (IsBlocked(x, y)) {
					return false;
				}
				if (x == bx && y == by) {
					return true;
				}
				const int32 e2 = 2 * e;
				const bool stepX = e2 > -dy;
				const bool stepY = e2 < dx;
				if (stepX && stepY) {
					// Pas en diagonale : les deux cases de l'angle doivent être libres.
					if (IsBlocked(x + sx, y) || IsBlocked(x, y + sy)) {
						return false;
					}
				}
				if (stepX) {
					e -= dy;
					x += sx;
				}
				if (stepY) {
					e += dx;
					y += sy;
				}
			}
		}

		// Plus court chemin : 1. parcours en largeur du départ jusqu'au but ; 2. remontée des parents ;
		// 3. lissage par ligne de vue si on le demande.
		bool NkGridPath::FindPath(int32 startX, int32 startY, int32 goalX, int32 goalY, NkVector<NkGridCell> &outPath,
								  bool smooth) const {
			outPath.Clear();
			if (IsBlocked(startX, startY) || IsBlocked(goalX, goalY)) {
				return false;
			}

			// 1. Parcours en largeur : les cases sont visitées par distance croissante au départ.
			const usize n = static_cast<usize>(mW) * static_cast<usize>(mH);
			// parent[i] = case d'où l'on est arrivé (-1 : non visitée, -2 : le départ)
			NkVector<int32> parent;
			parent.Resize(n);
			for (usize i = 0; i < n; ++i) {
				parent[i] = -1;
			}
			// File FIFO : tableau + indice de tête (chaque case y entre au plus une fois).
			NkVector<int32> queue;
			queue.Reserve(n);
			const int32 start = startY * mW + startX;
			const int32 goal = goalY * mW + goalX;
			parent[static_cast<usize>(start)] = -2;
			queue.PushBack(start);
			static const int32 kDx[4] = {1, -1, 0, 0};
			static const int32 kDy[4] = {0, 0, 1, -1};
			usize head = 0;
			bool found = (start == goal);
			while (head < queue.Size() && !found) {
				const int32 cur = queue[head++];
				const int32 cx = cur % mW, cy = cur / mW;
				for (int32 k = 0; k < 4; ++k) {
					const int32 nx = cx + kDx[k], ny = cy + kDy[k];
					if (IsBlocked(nx, ny)) {
						continue;
					}
					const int32 ni = ny * mW + nx;
					if (parent[static_cast<usize>(ni)] != -1) {
						continue;
					}
					parent[static_cast<usize>(ni)] = cur;
					if (ni == goal) {
						found = true;
						break;
					}
					queue.PushBack(ni);
				}
			}
			if (!found) {
				return false;
			}

			// 2. Remontée du but vers le départ, puis inversion.
			NkVector<NkGridCell> rawPath;
			for (int32 i = goal; i != -2; i = parent[static_cast<usize>(i)]) {
				NkGridCell c;
				c.x = i % mW;
				c.y = i / mW;
				rawPath.PushBack(c);
			}
			for (usize a = 0, b = rawPath.Size() - 1; a < b; ++a, --b) {
				const NkGridCell t = rawPath[a];
				rawPath[a] = rawPath[b];
				rawPath[b] = t;
			}
			if (!smooth || rawPath.Size() <= 2) {
				outPath = rawPath;
				return true;
			}

			// 3. Lissage : on garde le point visible le plus lointain depuis l'ancrage.
			usize anchor = 0;
			outPath.PushBack(rawPath[0]);
			while (anchor + 1 < rawPath.Size()) {
				usize farthest = anchor + 1; // le suivant est toujours atteignable (voisin)
				for (usize j = rawPath.Size() - 1; j > anchor + 1; --j) {
					if (LineOfSight(rawPath[anchor].x, rawPath[anchor].y, rawPath[j].x, rawPath[j].y)) {
						farthest = j;
						break;
					}
				}
				outPath.PushBack(rawPath[farthest]);
				anchor = farthest;
			}
			return true;
		}

	} // namespace nav
} // namespace nkentseu
