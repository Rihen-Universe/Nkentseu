// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkGuiSondeBulles.cpp
// @Brief   La sonde des bulles : le critere et ses limites sont dans
//          NkGuiSondeBulles.h, ecrits avant la mesure.
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

#include "NKGui/Core/NkGuiSondeBulles.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKPlatform/NkEnv.h"
#include "NKContainers/Sequential/NkVector.h"
#include <cstdio> // fopen, fwrite, printf : comme NkGuiIntrospect, pas de formateur a marqueurs

namespace nkentseu {
	namespace nkgui {

		namespace {

			enum class NkPhase : uint8 {
				NK_Phase_Off,
				NK_Phase_Wait,
				NK_Phase_Reference,
				NK_Phase_Point,
				NK_Phase_End
			};

			struct NkBox {
					float32 x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;

					bool Empty() const noexcept {
						return x1 < x0;
					}

					void Merge(const NkBox &o) noexcept {
						if (o.Empty())
							return;
						if (o.x0 < x0)
							x0 = o.x0;
						if (o.y0 < y0)
							y0 = o.y0;
						if (o.x1 > x1)
							x1 = o.x1;
						if (o.y1 > y1)
							y1 = o.y1;
					}
			};

			// Un element = une boite de changement. Les points qui changent la MEME
			// boite sont le meme element.
			struct NkProbeElement {
					int32 x = 0, y = 0, w = 0, h = 0;
					int32 points = 0;
					int32 withBubble = 0;
					bool noHover = false; ///< bulle vue sans aucun changement a l'image
					bool ok = false;	  ///< verdict (fixe a l'ecriture, ou lu)
					char bubble[96] = {};
			};

			struct NkProbeState {
					bool lu = false;
					bool active = false; ///< la sonde promene la souris
					bool draw = false;	 ///< seulement les boites d'un releve
					char snapshot[512] = {};
					NkPhase phase = NkPhase::NK_Phase_Off;
					int32 image = 0;
					int32 pending = 120;
					int32 step = 8;
					bool zone = false;
					int32 zx = 0, zy = 0, zw = 0, zh = 0;
					int32 ix = 0, iy = 0, nx = 0, ny = 0;
					int32 x0 = 0, y0 = 0;
					bool bubbleSeen = false;
					char bubbleText[96] = {};
					NkVector<NkGuiVertex> refDl, refOv;
					bool refTaken = false;
					int32 references = 0, noise = 0;
					NkBox noiseZone; ///< union des morceaux qui bougent entre deux references
					int32 points = 0, reactive = 0, aDistance = 0, followsMouse = 0, bubblesOnly = 0;
					NkVector<NkProbeElement> elements;
					int32 viewW = 0, viewH = 0;
			};

			NkProbeState &E() noexcept {
				static NkProbeState e;
				return e;
			}

			int32 ReadInteger(const char *&s, bool &lu) noexcept {
				while (*s == ' ')
					++s;
				const bool neg = *s == '-';
				if (neg)
					++s;
				int32 v = 0;
				lu = false;

				for (; *s >= '0' && *s <= '9'; ++s) {
					v = v * 10 + (*s - '0');
					lu = true;
				}

				return neg ? -v : v;
			}

			int32 ReadIntegerVar(const char *name, int32 fallback) noexcept {
				const char *s = env::GetEnvVar(name);
				if (!s || !*s)
					return fallback;
				bool lu = false;
				const int32 v = ReadInteger(s, lu);
				return lu ? v : fallback;
			}

			// « x,y,w,h » : quatre entiers separes par des virgules.
			bool ReadZone(const char *s, int32 *q) noexcept {
				if (!s || !*s)
					return false;
				for (int32 i = 0; i < 4; ++i) {
					bool lu = false;
					q[i] = ReadInteger(s, lu);
					if (!lu)
						return false;
					if (i < 3) {
						if (*s != ',')
							return false;
						++s;
					}
				}

				return true;
			}

			void Copy(char *dst, int32 cap, const char *src) noexcept {
				int32 n = 0;
				for (; src && src[n] && n + 1 < cap; ++n)
					dst[n] = src[n];
				dst[n] = 0;
			}

			bool SameText(const char *a, const char *b) noexcept {
				int32 i = 0;
				for (; a[i] && a[i] == b[i]; ++i) {
				}

				return a[i] == b[i];
			}

			// Ecriture par fwrite, morceau par morceau.
			struct NkWriter {
					FILE *f = nullptr;

					void Txt(const char *s) noexcept {
						int32 n = 0;
						while (s[n])
							++n;
						if (f && n)
							fwrite(s, 1, (size_t)n, f);
					}

					void Car(char c) noexcept {
						if (f)
							fputc(c, f);
					}

					void Ent(int32 v) noexcept {
						char b[16];
						int32 n = 0;
						const bool neg = v < 0;
						uint32 u = neg ? (uint32)(-(v + 1)) + 1u : (uint32)v;

						do {
							b[n++] = (char)('0' + (u % 10u));
							u /= 10u;
						} while (u && n < 15);
						if (neg)
							Car('-');
						while (n > 0)
							Car(b[--n]);
					}
			};

			void TextNumber(int32 v, char *b) noexcept { // v >= 0, b de 12 octets au moins
				char t[12];
				int32 n = 0;

				do {
					t[n++] = (char)('0' + v % 10);
					v /= 10;
				} while (v && n < 11);
				int32 k = 0;
				while (n > 0)
					b[k++] = t[--n];
				b[k] = 0;
			}

			bool VertexEqual(const NkGuiVertex &a, const NkGuiVertex &b) noexcept {
				return a.pos.x == b.pos.x && a.pos.y == b.pos.y && a.uv.x == b.uv.x && a.uv.y == b.uv.y &&
					   a.col == b.col;
			}

			void CopyList(NkVector<NkGuiVertex> &dst, const NkGuiDrawList &dl) noexcept {
				const usize n = dl.vtx.Size();
				dst.Resize(n);
				for (usize i = 0; i < n; ++i)
					dst[i] = dl.vtx[i];
			}

			void Extend(const NkVec2 &q, float32 &x0, float32 &y0, float32 &x1, float32 &y1) noexcept {
				if (q.x < x0)
					x0 = q.x;
				if (q.y < y0)
					y0 = q.y;
				if (q.x > x1)
					x1 = q.x;
				if (q.y > y1)
					y1 = q.y;
			}

			// (03/12) La premiere comparaison (« Difference » : prefixe commun, suffixe commun, une seule
			// boite au milieu) est REMPLACEE par `Morceaux` : sur l'editeur Unkeny, qui bouge tout seul,
			// sa boite unique couvrait la fenetre (premier essai : 615 points sur 960 « a distance »).

			/// LES MORCEAUX QUI DIFFERENT, chacun avec sa boite (03/12, apres la premiere mesure :
			/// l'editeur Unkeny change TOUT SEUL entre deux references -- 23 sur 24 -- et la boite
			/// unique « premier sommet different -> dernier » couvrait alors la fenetre entiere).
			/// On marche dans les deux listes ; a chaque ecart, on cherche la resynchronisation la
			/// plus proche (kNext sommets egaux de suite, au plus kWindow sommets plus loin).
			/// Les morceaux qui CONTIENNENT le point font l'element (leur union) ; les autres sont
			/// « ailleurs » : du bruit, ou une reaction a distance.
			void Pieces(const NkVector<NkGuiVertex> &a, const NkGuiDrawList &dl, float32 px, float32 py, NkBox &element,
						NkBox &elsewhere) noexcept {
				const NkVector<NkGuiVertex> &b = dl.vtx;
				const usize na = a.Size(), nb = b.Size();
				constexpr usize kNext = 6, kWindow = 256;
				usize i = 0, j = 0;

				while (i < na || j < nb) {
					if (i < na && j < nb && VertexEqual(a[i], b[j])) {
						++i;
						++j;
						continue;
					}

					usize da = na - i, db = nb - j; // sans resynchronisation : tout le reste
					bool found = false;
					for (usize d = 1; d <= kWindow && !found; ++d) {
						for (usize x = 0; x <= d; ++x) {
							const usize y = d - x;
							if (i + x + kNext > na || j + y + kNext > nb)
								continue;
							bool equal = true;
							for (usize r = 0; r < kNext && equal; ++r)
								equal = VertexEqual(a[i + x + r], b[j + y + r]);
							if (equal) {
								da = x;
								db = y;
								found = true;
								break;
							}
						}
					}

					NkBox m;
					for (usize k = i; k < i + da; ++k)
						Extend(a[k].pos, m.x0, m.y0, m.x1, m.y1);
					for (usize k = j; k < j + db; ++k)
						Extend(b[k].pos, m.x0, m.y0, m.x1, m.y1);
					if (!m.Empty()) {
						const bool contains =
							px >= m.x0 - 2.f && px <= m.x1 + 2.f && py >= m.y0 - 2.f && py <= m.y1 + 2.f;
						(contains ? element : elsewhere).Merge(m);
					}

					i += da;
					j += db;
				}
			}

			int32 Rounded(float32 v) noexcept {
				return (int32)(v < 0.f ? v - 0.5f : v + 0.5f);
			}

			// NK_SONDE_BULLES_DESSINER : relit les boites d'un releve (lignes « n x y w h p a VERDICT ... »).
			void ReadSnapshot(NkProbeState &e, const char *path) noexcept {
				FILE *f = fopen(path, "rb");
				if (!f)
					return;
				char line[512];
				while (fgets(line, (int)sizeof(line), f)) {
					if (line[0] < '0' || line[0] > '9')
						continue;
					const char *s = line;
					int32 v[7];
					bool all = true;
					for (int32 i = 0; i < 7 && all; ++i)
						v[i] = ReadInteger(s, all);
					if (!all)
						continue;
					while (*s == ' ')
						++s;
					if (s[0] == 'B')
						continue; // (03/12/2026) BRUIT-PLEIN-ECRAN : pas dessine
					NkProbeElement el;
					el.x = v[1];
					el.y = v[2];
					el.w = v[3];
					el.h = v[4];
					el.points = v[5];
					el.withBubble = v[6];
					el.ok = s[0] == 'A';
					e.elements.PushBack(el);
				}

				fclose(f);
			}

			void Read() noexcept {
				NkProbeState &e = E();
				if (e.lu)
					return;
				e.lu = true;
				const char *d = env::GetEnvVar("NK_SONDE_BULLES_DESSINER");
				if (d && *d) {
					e.draw = true;
					ReadSnapshot(e, d);
					e.phase = NkPhase::NK_Phase_End;
					return;
				}

				const char *r = env::GetEnvVar("NK_SONDE_BULLES");
				if (!r || !*r)
					return;
				e.active = true;
				Copy(e.snapshot, (int32)sizeof(e.snapshot), r);
				e.pending = ReadIntegerVar("NK_SONDE_BULLES_ATTENTE", 120);
				e.step = ReadIntegerVar("NK_SONDE_BULLES_PAS", 8);
				if (e.step < 2)
					e.step = 2;
				int32 q[4] = {0, 0, 0, 0};
				if (ReadZone(env::GetEnvVar("NK_SONDE_BULLES_ZONE"), q) && q[2] > 0 && q[3] > 0) {
					e.zone = true;
					e.zx = q[0];
					e.zy = q[1];
					e.zw = q[2];
					e.zh = q[3];
				}

				e.phase = NkPhase::NK_Phase_Wait;
			}

			void WriteSnapshot() noexcept {
				NkProbeState &e = E();
				int32 with = 0, without = 0, fullScreen = 0;
				// (03/12/2026) LE BRUIT PLEIN ÉCRAN, écrit AVANT la mesure : une « boîte » qui couvre au
				// moins 90 % de la fenêtre dans les DEUX sens n'est pas un élément cliquable, c'est un morceau de la
				// liste de dessin qui n'a pas retrouvé sa resynchronisation (le compteur d'images de la barre d'état de
				// l'éditeur Unkeny : 576 points en une boîte 0 0 1280 760, relevé du banc des infobulles). Elle est écrite avec
				// le verdict BRUIT-PLEIN-ECRAN, hors des deux comptes ; la photo ne la dessine pas. Les éléments vrais
				// qui tombent dans ses points gardent leurs autres points (un élément se juge sur la moitié de ses
				// points).
				auto FullScreen = [&](const NkProbeElement &el) {
					return e.viewW > 0 && e.viewH > 0 && el.w * 10 >= e.viewW * 9 && el.h * 10 >= e.viewH * 9;
				};

				for (usize i = 0; i < e.elements.Size(); ++i) {
					NkProbeElement &el = e.elements[i];
					el.ok = el.withBubble * 2 >= el.points;
					if (FullScreen(el))
						++fullScreen;
					else if (el.ok)
						++with;
					else
						++without;
				}

				NkWriter w;
				w.f = fopen(e.snapshot, "wb");

				if (!w.f) {
					printf("[sonde-bulles] releve NON ECRIT : %s\n", e.snapshot);
					return;
				}

				w.Txt("# Sonde des bulles (NK_SONDE_BULLES) : un element = une boite que le survol change.\nfenetre ");
				w.Ent(e.viewW);
				w.Txt("x");
				w.Ent(e.viewH);
				w.Txt(" ; pas ");
				w.Ent(e.step);
				w.Txt(" px ; grille ");
				w.Ent(e.x0);
				w.Txt(",");
				w.Ent(e.y0);
				w.Txt(" ");
				w.Ent(e.nx);
				w.Txt("x");
				w.Ent(e.ny);
				w.Txt(" points\npoints ");
				w.Ent(e.points);
				w.Txt(" ; reactifs ");
				w.Ent(e.reactive);
				w.Txt(" ; a distance ");
				w.Ent(e.aDistance);
				w.Txt(" ; suit la souris ");
				w.Ent(e.followsMouse);
				w.Txt(" ; references ");
				w.Ent(e.references);
				w.Txt(" ; bruit ");
				w.Ent(e.noise);

				if (!e.noiseZone.Empty()) {
					const int32 bx = Rounded(e.noiseZone.x0), by = Rounded(e.noiseZone.y0);
					w.Txt(" (zone ");
					w.Ent(bx);
					w.Car(' ');
					w.Ent(by);
					w.Car(' ');
					w.Ent(Rounded(e.noiseZone.x1) - bx);
					w.Car(' ');
					w.Ent(Rounded(e.noiseZone.y1) - by);
					w.Car(')');
				}

				w.Txt("\nelements ");
				w.Ent((int32)e.elements.Size() - fullScreen);
				w.Txt(" ; avec bulle ");
				w.Ent(with);
				w.Txt(" ; SANS BULLE ");
				w.Ent(without);
				w.Txt(" ; bruit plein ecran ");
				w.Ent(fullScreen);
				w.Txt(" ; bulles sans survol visible ");
				w.Ent(e.bubblesOnly);
				w.Txt("\n# n x y w h points points_avec_bulle verdict bulle (n = numero sur la photo, 0 si avec "
					  "bulle)\n");
				int32 n = 0;

				for (usize i = 0; i < e.elements.Size(); ++i) {
					const NkProbeElement &el = e.elements[i];
					const bool noise = FullScreen(el);
					w.Ent(el.ok || noise ? 0 : ++n);
					w.Car(' ');
					w.Ent(el.x);
					w.Car(' ');
					w.Ent(el.y);
					w.Car(' ');
					w.Ent(el.w);
					w.Car(' ');
					w.Ent(el.h);
					w.Car(' ');
					w.Ent(el.points);
					w.Car(' ');
					w.Ent(el.withBubble);
					w.Txt(noise ? " BRUIT-PLEIN-ECRAN "
								: (el.ok ? (el.noHover ? " AVEC-SANS-SURVOL " : " AVEC ") : " SANS-BULLE "));
					// La bulle sur une ligne : retours et tabulations deviennent « | ».
					for (int32 k = 0; el.bubble[k]; ++k) {
						const char c = el.bubble[k];
						w.Car((c == '\n' || c == '\t' || c == '\r') ? '|' : c);
					}

					w.Car('\n');
				}

				w.Txt("FIN\n");
				fclose(w.f);
			}

			void Keep(NkProbeState &e, int32 x, int32 y, int32 w, int32 h, bool bubble, bool withoutHover) noexcept {
				for (usize i = 0; i < e.elements.Size(); ++i) {
					NkProbeElement &el = e.elements[i];
					const bool same = withoutHover ? (el.noHover && bubble && SameText(el.bubble, e.bubbleText))
												   : (!el.noHover && el.x == x && el.y == y && el.w == w && el.h == h);
					if (!same)
						continue;
					++el.points;
					if (bubble) {
						++el.withBubble;
						if (!el.bubble[0])
							Copy(el.bubble, (int32)sizeof(el.bubble), e.bubbleText);
					}

					if (withoutHover) { // la boite d'un element sans survol = l'union de ses points
						const int32 ax = el.x < x ? el.x : x, ay = el.y < y ? el.y : y;
						const int32 bx = (el.x + el.w) > (x + w) ? el.x + el.w : x + w;
						const int32 by = (el.y + el.h) > (y + h) ? el.y + el.h : y + h;
						el.x = ax;
						el.y = ay;
						el.w = bx - ax;
						el.h = by - ay;
					}

					return;
				}

				NkProbeElement el;
				el.x = x;
				el.y = y;
				el.w = w;
				el.h = h;
				el.points = 1;
				el.withBubble = bubble ? 1 : 0;
				el.noHover = withoutHover;
				if (bubble)
					Copy(el.bubble, (int32)sizeof(el.bubble), e.bubbleText);
				e.elements.PushBack(el);
			}

			void CurrentPoint(const NkProbeState &e, float32 &x, float32 &y) noexcept {
				x = (float32)(e.x0 + e.ix * e.step) + 0.5f;
				y = (float32)(e.y0 + e.iy * e.step) + 0.5f;
			}

			// « Suit la souris » : une boite d'un seul point, centree sur un point de la grille.
			void RemoveFollowMouse(NkProbeState &e) noexcept {
				for (usize i = 0; i < e.elements.Size();) {
					const NkProbeElement &el = e.elements[i];
					bool center = false;

					if (el.points == 1 && !el.noHover) {
						const float32 cx = (float32)el.x + (float32)el.w * 0.5f - (float32)e.x0 - 0.5f;
						const float32 cy = (float32)el.y + (float32)el.h * 0.5f - (float32)e.y0 - 0.5f;
						const float32 fx = cx / (float32)e.step, fy = cy / (float32)e.step;
						const float32 rx = (fx - (float32)Rounded(fx)) * (float32)e.step;
						const float32 ry = (fy - (float32)Rounded(fy)) * (float32)e.step;
						center = rx <= 1.5f && rx >= -1.5f && ry <= 1.5f && ry >= -1.5f;
					}

					if (center) {
						++e.followsMouse;
						e.elements.RemoveAt(i);
					} else
						++i;
				}
			}

		} // namespace

		int32 NkGuiBubbleProbeState() noexcept {
			Read();
			const NkProbeState &e = E();
			if (!e.active && !e.draw)
				return 0;
			return e.phase == NkPhase::NK_Phase_End ? 2 : 1;
		}

		void NkGuiBubbleProbeFrameStart(NkGuiContext &ctx, float32 &dt) noexcept {
			Read();
			const NkProbeState &e = E();
			if (!e.active && !e.draw)
				return;
			for (int32 i = 0; i < 3; ++i)
				ctx.input.mouseDown[i] = false; // jamais de clic : la sonde ne fait que survoler
			if (e.active)
				dt = 0.5f; // une bulle du kit attend 0,45 s ; deux images par point lui suffisent
		}

		void NkGuiBubbleProbeMouse(NkGuiContext &ctx) noexcept {
			const NkProbeState &e = E();
			if (!e.active && !e.draw)
				return;
			float32 x = -40.f, y = -40.f; // dehors, sans etre une sentinelle
			if (e.phase == NkPhase::NK_Phase_Point)
				CurrentPoint(e, x, y);
			ctx.input.mousePos = NkVec2{x, y};
		}

		void NkGuiBubbleProbeBeforeEnd(NkGuiContext &ctx) noexcept {
			NkProbeState &e = E();
			if (!e.active && !e.draw)
				return;
			if (ctx.tooltipPose && e.active) {
				if (e.phase == NkPhase::NK_Phase_Point) {
					e.bubbleSeen = true;
					Copy(e.bubbleText, (int32)sizeof(e.bubbleText), ctx.tooltipText);
				}

				ctx.tooltipPose = false; // jamais peinte : elle changerait l'image comparee
			}

			if (e.phase != NkPhase::NK_Phase_End || !ctx.font || !ctx.font->Valid())
				return;
			int32 n = 0;
			for (usize i = 0; i < e.elements.Size(); ++i) {
				const NkProbeElement &el = e.elements[i];
				const NkRect r = {(float32)el.x, (float32)el.y, (float32)el.w, (float32)el.h};
				ctx.dlOverlay.AddRect(r, el.ok ? NkColor{40, 200, 90, 255} : NkColor{235, 40, 40, 255},
									  el.ok ? 1.f : 2.f);
				if (!el.ok) {
					char num[12];
					TextNumber(++n, num);
					ctx.dlOverlay.AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 1.f, r.y + ctx.font->Ascent()},
										  num, NkColor{255, 230, 0, 255});
				}
			}
		}

		void NkGuiBubbleProbeAfterEnd(NkGuiContext &ctx) noexcept {
			NkProbeState &e = E();
			if (!e.active)
				return;
			e.viewW = ctx.viewW;
			e.viewH = ctx.viewH;

			switch (e.phase) {
				case NkPhase::NK_Phase_Wait:
					if (e.image == 0)
						printf("[sonde-bulles] attente %d images ; pas %d px\n", e.pending, e.step);
					if (++e.image >= e.pending) {
						e.phase = NkPhase::NK_Phase_Reference;
						e.image = 0;
					}
					break;
				case NkPhase::NK_Phase_Reference: {
					// Deux images souris dehors ; la reference est la seconde.
					if (++e.image < 2)
						break;
					if (e.refTaken) { // une reference qui bouge est du bruit : il se compte, et sa zone se dit
						NkBox el, b;
						Pieces(e.refDl, ctx.dl, -1e8f, -1e8f, el, b);
						Pieces(e.refOv, ctx.dlOverlay, -1e8f, -1e8f, el, b);

						if (!b.Empty()) {
							++e.noise;
							e.noiseZone.Merge(b);
						}
					} else {
						// La grille : la zone demandee, ou toute la fenetre.
						e.x0 = e.zone ? e.zx : e.step / 2;
						e.y0 = e.zone ? e.zy : e.step / 2;
						const int32 w = e.zone ? e.zw : ctx.viewW - e.step / 2;
						const int32 h = e.zone ? e.zh : ctx.viewH - e.step / 2;
						e.nx = w > 0 ? (w + e.step - 1) / e.step : 0;
						e.ny = h > 0 ? (h + e.step - 1) / e.step : 0;
						printf("[sonde-bulles] fenetre %dx%d ; grille %dx%d\n", ctx.viewW, ctx.viewH, e.nx, e.ny);
					}

					CopyList(e.refDl, ctx.dl);
					CopyList(e.refOv, ctx.dlOverlay);
					e.refTaken = true;
					++e.references;
					e.image = 0;
					e.bubbleSeen = false;

					if (e.iy < e.ny) {
						e.phase = NkPhase::NK_Phase_Point;
					} else {
						RemoveFollowMouse(e);
						WriteSnapshot();
						printf("[sonde-bulles] releve ecrit : %s\n", e.snapshot);
						e.phase = NkPhase::NK_Phase_End;
					}
					break;
				}
				case NkPhase::NK_Phase_Point: {
					// Deux images par point : le survol de NKGui suit d'une image (hotIdPrev).
					if (++e.image < 2)
						break;
					e.image = 0;
					++e.points;
					float32 px = 0.f, py = 0.f;
					CurrentPoint(e, px, py);
					NkBox el, elsewhere;
					Pieces(e.refDl, ctx.dl, px, py, el, elsewhere);
					Pieces(e.refOv, ctx.dlOverlay, px, py, el, elsewhere);

					if (!el.Empty()) {
						++e.reactive;
						const int32 x = Rounded(el.x0), y = Rounded(el.y0);
						Keep(e, x, y, Rounded(el.x1) - x, Rounded(el.y1) - y, e.bubbleSeen, false);
					} else if (!elsewhere.Empty() && !e.bubbleSeen) {
						++e.aDistance;
					} else if (e.bubbleSeen) {
						++e.bubblesOnly;
						Keep(e, (int32)px - e.step / 2, (int32)py - e.step / 2, e.step, e.step, true, true);
					}

					e.bubbleSeen = false;
					// Point suivant ; une nouvelle reference a chaque rangee (le bruit se mesure).
					if (++e.ix >= e.nx) {
						e.ix = 0;
						++e.iy;
						// Une sonde muette pendant des minutes ne se distingue pas d'une sonde bloquee.
						printf("[sonde-bulles] rangee %d/%d ; elements %d ; reactifs %d ; bruit %d\n", e.iy, e.ny,
							   (int)e.elements.Size(), e.reactive, e.noise);
						fflush(stdout);
						e.phase = NkPhase::NK_Phase_Reference;
					}
					break;
				}
				default:
					break;
			}
		}

	} // namespace nkgui
} // namespace nkentseu
