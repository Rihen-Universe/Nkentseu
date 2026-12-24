// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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

			enum class NkPhase : uint8 { Eteinte, Attente, Reference, Point, Fin };

			struct NkBoite {
					float32 x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
					bool Vide() const noexcept {
						return x1 < x0;
					}

					void Unir(const NkBoite &o) noexcept {
						if (o.Vide())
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
			struct NkElementSonde {
					int32 x = 0, y = 0, w = 0, h = 0;
					int32 points = 0;
					int32 avecBulle = 0;
					bool sansSurvol = false; ///< bulle vue sans aucun changement a l'image
					bool ok = false;		 ///< verdict (fixe a l'ecriture, ou lu)
					char bulle[96] = {};
			};

			struct NkEtatSonde {
					bool lu = false;
					bool actif = false;   ///< la sonde promene la souris
					bool dessiner = false; ///< seulement les boites d'un releve
					char releve[512] = {};
					NkPhase phase = NkPhase::Eteinte;
					int32 image = 0;
					int32 attente = 120;
					int32 pas = 8;
					bool zone = false;
					int32 zx = 0, zy = 0, zw = 0, zh = 0;
					int32 ix = 0, iy = 0, nx = 0, ny = 0;
					int32 x0 = 0, y0 = 0;
					bool bulleVue = false;
					char bulleTexte[96] = {};
					NkVector<NkGuiVertex> refDl, refOv;
					bool refPrise = false;
					int32 references = 0, bruit = 0;
					NkBoite zoneBruit; ///< union des morceaux qui bougent entre deux references
					int32 points = 0, reactifs = 0, aDistance = 0, suitSouris = 0, bullesSeules = 0;
					NkVector<NkElementSonde> elements;
					int32 viewW = 0, viewH = 0;
			};

			NkEtatSonde &E() noexcept {
				static NkEtatSonde e;
				return e;
			}

			int32 LireEntier(const char *&s, bool &lu) noexcept {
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

			int32 LireEntierVar(const char *nom, int32 defaut) noexcept {
				const char *s = env::GetEnvVar(nom);
				if (!s || !*s)
					return defaut;
				bool lu = false;
				const int32 v = LireEntier(s, lu);
				return lu ? v : defaut;
			}

			// « x,y,w,h » : quatre entiers separes par des virgules.
			bool LireZone(const char *s, int32 *q) noexcept {
				if (!s || !*s)
					return false;
				for (int32 i = 0; i < 4; ++i) {
					bool lu = false;
					q[i] = LireEntier(s, lu);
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

			void Copier(char *dst, int32 cap, const char *src) noexcept {
				int32 n = 0;
				for (; src && src[n] && n + 1 < cap; ++n)
					dst[n] = src[n];
				dst[n] = 0;
			}

			bool MemeTexte(const char *a, const char *b) noexcept {
				int32 i = 0;
				for (; a[i] && a[i] == b[i]; ++i) {
				}

				return a[i] == b[i];
			}

			// Ecriture par fwrite, morceau par morceau.
			struct NkEcrivain {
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

			void NumeroTexte(int32 v, char *b) noexcept { // v >= 0, b de 12 octets au moins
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

			bool SommetEgal(const NkGuiVertex &a, const NkGuiVertex &b) noexcept {
				return a.pos.x == b.pos.x && a.pos.y == b.pos.y && a.uv.x == b.uv.x && a.uv.y == b.uv.y &&
					   a.col == b.col;
			}

			void CopierListe(NkVector<NkGuiVertex> &dst, const NkGuiDrawList &dl) noexcept {
				const usize n = dl.vtx.Size();
				dst.Resize(n);
				for (usize i = 0; i < n; ++i)
					dst[i] = dl.vtx[i];
			}

			void Etendre(const NkVec2 &q, float32 &x0, float32 &y0, float32 &x1, float32 &y1) noexcept {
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
			/// plus proche (kSuite sommets egaux de suite, au plus kFenetre sommets plus loin).
			/// Les morceaux qui CONTIENNENT le point font l'element (leur union) ; les autres sont
			/// « ailleurs » : du bruit, ou une reaction a distance.
			void Morceaux(const NkVector<NkGuiVertex> &a, const NkGuiDrawList &dl, float32 px, float32 py,
						  NkBoite &element, NkBoite &ailleurs) noexcept {
				const NkVector<NkGuiVertex> &b = dl.vtx;
				const usize na = a.Size(), nb = b.Size();
				constexpr usize kSuite = 6, kFenetre = 256;
				usize i = 0, j = 0;

				while (i < na || j < nb) {
					if (i < na && j < nb && SommetEgal(a[i], b[j])) {
						++i;
						++j;
						continue;
					}

					usize da = na - i, db = nb - j; // sans resynchronisation : tout le reste
					bool trouve = false;
					for (usize d = 1; d <= kFenetre && !trouve; ++d) {
						for (usize x = 0; x <= d; ++x) {
							const usize y = d - x;
							if (i + x + kSuite > na || j + y + kSuite > nb)
								continue;
							bool egal = true;
							for (usize r = 0; r < kSuite && egal; ++r)
								egal = SommetEgal(a[i + x + r], b[j + y + r]);
							if (egal) {
								da = x;
								db = y;
								trouve = true;
								break;
							}
						}
					}

					NkBoite m;
					for (usize k = i; k < i + da; ++k)
						Etendre(a[k].pos, m.x0, m.y0, m.x1, m.y1);
					for (usize k = j; k < j + db; ++k)
						Etendre(b[k].pos, m.x0, m.y0, m.x1, m.y1);
					if (!m.Vide()) {
						const bool contient = px >= m.x0 - 2.f && px <= m.x1 + 2.f && py >= m.y0 - 2.f && py <= m.y1 + 2.f;
						(contient ? element : ailleurs).Unir(m);
					}

					i += da;
					j += db;
				}
			}

			int32 Arrondi(float32 v) noexcept {
				return (int32)(v < 0.f ? v - 0.5f : v + 0.5f);
			}

			// NK_SONDE_BULLES_DESSINER : relit les boites d'un releve (lignes « n x y w h p a VERDICT ... »).
			void LireReleve(NkEtatSonde &e, const char *chemin) noexcept {
				FILE *f = fopen(chemin, "rb");
				if (!f)
					return;
				char ligne[512];
				while (fgets(ligne, (int)sizeof(ligne), f)) {
					if (ligne[0] < '0' || ligne[0] > '9')
						continue;
					const char *s = ligne;
					int32 v[7];
					bool tout = true;
					for (int32 i = 0; i < 7 && tout; ++i)
						v[i] = LireEntier(s, tout);
					if (!tout)
						continue;
					while (*s == ' ')
						++s;
					if (s[0] == 'B')
						continue; // (03/12/2026, infobulles-2) BRUIT-PLEIN-ECRAN : pas dessine
					NkElementSonde el;
					el.x = v[1];
					el.y = v[2];
					el.w = v[3];
					el.h = v[4];
					el.points = v[5];
					el.avecBulle = v[6];
					el.ok = s[0] == 'A';
					e.elements.PushBack(el);
				}

				fclose(f);
			}

			void Lire() noexcept {
				NkEtatSonde &e = E();
				if (e.lu)
					return;
				e.lu = true;
				const char *d = env::GetEnvVar("NK_SONDE_BULLES_DESSINER");
				if (d && *d) {
					e.dessiner = true;
					LireReleve(e, d);
					e.phase = NkPhase::Fin;
					return;
				}

				const char *r = env::GetEnvVar("NK_SONDE_BULLES");
				if (!r || !*r)
					return;
				e.actif = true;
				Copier(e.releve, (int32)sizeof(e.releve), r);
				e.attente = LireEntierVar("NK_SONDE_BULLES_ATTENTE", 120);
				e.pas = LireEntierVar("NK_SONDE_BULLES_PAS", 8);
				if (e.pas < 2)
					e.pas = 2;
				int32 q[4] = {0, 0, 0, 0};
				if (LireZone(env::GetEnvVar("NK_SONDE_BULLES_ZONE"), q) && q[2] > 0 && q[3] > 0) {
					e.zone = true;
					e.zx = q[0];
					e.zy = q[1];
					e.zw = q[2];
					e.zh = q[3];
				}

				e.phase = NkPhase::Attente;
			}

			void EcrireReleve() noexcept {
				NkEtatSonde &e = E();
				int32 avec = 0, sans = 0, pleinEcran = 0;
				// (03/12/2026, infobulles-2) LE BRUIT PLEIN ÉCRAN, écrit AVANT la mesure : une « boîte » qui couvre au
				// moins 90 % de la fenêtre dans les DEUX sens n'est pas un élément cliquable, c'est un morceau de la liste
				// de dessin qui n'a pas retrouvé sa resynchronisation (le compteur d'images de la barre d'état de
				// l'éditeur Unkeny : 576 points en une boîte 0 0 1280 760, relevé d'infobulles-1). Elle est écrite avec le
				// verdict BRUIT-PLEIN-ECRAN, hors des deux comptes ; la photo ne la dessine pas. Les éléments vrais qui
				// tombent dans ses points gardent leurs autres points (un élément se juge sur la moitié de ses points).
				auto PleinEcran = [&](const NkElementSonde &el) {
					return e.viewW > 0 && e.viewH > 0 && el.w * 10 >= e.viewW * 9 && el.h * 10 >= e.viewH * 9;
				};

				for (usize i = 0; i < e.elements.Size(); ++i) {
					NkElementSonde &el = e.elements[i];
					el.ok = el.avecBulle * 2 >= el.points;
					if (PleinEcran(el))
						++pleinEcran;
					else if (el.ok)
						++avec;
					else
						++sans;
				}

				NkEcrivain w;
				w.f = fopen(e.releve, "wb");

				if (!w.f) {
					printf("[sonde-bulles] releve NON ECRIT : %s\n", e.releve);
					return;
				}

				w.Txt("# Sonde des bulles (NK_SONDE_BULLES) : un element = une boite que le survol change.\nfenetre ");
				w.Ent(e.viewW);
				w.Txt("x");
				w.Ent(e.viewH);
				w.Txt(" ; pas ");
				w.Ent(e.pas);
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
				w.Ent(e.reactifs);
				w.Txt(" ; a distance ");
				w.Ent(e.aDistance);
				w.Txt(" ; suit la souris ");
				w.Ent(e.suitSouris);
				w.Txt(" ; references ");
				w.Ent(e.references);
				w.Txt(" ; bruit ");
				w.Ent(e.bruit);

				if (!e.zoneBruit.Vide()) {
					const int32 bx = Arrondi(e.zoneBruit.x0), by = Arrondi(e.zoneBruit.y0);
					w.Txt(" (zone ");
					w.Ent(bx);
					w.Car(' ');
					w.Ent(by);
					w.Car(' ');
					w.Ent(Arrondi(e.zoneBruit.x1) - bx);
					w.Car(' ');
					w.Ent(Arrondi(e.zoneBruit.y1) - by);
					w.Car(')');
				}

				w.Txt("\nelements ");
				w.Ent((int32)e.elements.Size() - pleinEcran);
				w.Txt(" ; avec bulle ");
				w.Ent(avec);
				w.Txt(" ; SANS BULLE ");
				w.Ent(sans);
				w.Txt(" ; bruit plein ecran ");
				w.Ent(pleinEcran);
				w.Txt(" ; bulles sans survol visible ");
				w.Ent(e.bullesSeules);
				w.Txt("\n# n x y w h points points_avec_bulle verdict bulle (n = numero sur la photo, 0 si avec bulle)\n");
				int32 n = 0;

				for (usize i = 0; i < e.elements.Size(); ++i) {
					const NkElementSonde &el = e.elements[i];
					const bool bruit = PleinEcran(el);
					w.Ent(el.ok || bruit ? 0 : ++n);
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
					w.Ent(el.avecBulle);
					w.Txt(bruit ? " BRUIT-PLEIN-ECRAN " : (el.ok ? (el.sansSurvol ? " AVEC-SANS-SURVOL " : " AVEC ") : " SANS-BULLE "));
					// La bulle sur une ligne : retours et tabulations deviennent « | ».
					for (int32 k = 0; el.bulle[k]; ++k) {
						const char c = el.bulle[k];
						w.Car((c == '\n' || c == '\t' || c == '\r') ? '|' : c);
					}

					w.Car('\n');
				}

				w.Txt("FIN\n");
				fclose(w.f);
			}

			void Retenir(NkEtatSonde &e, int32 x, int32 y, int32 w, int32 h, bool bulle, bool sansSurvol) noexcept {
				for (usize i = 0; i < e.elements.Size(); ++i) {
					NkElementSonde &el = e.elements[i];
					const bool meme = sansSurvol ? (el.sansSurvol && bulle && MemeTexte(el.bulle, e.bulleTexte))
												 : (!el.sansSurvol && el.x == x && el.y == y && el.w == w && el.h == h);
					if (!meme)
						continue;
					++el.points;
					if (bulle) {
						++el.avecBulle;
						if (!el.bulle[0])
							Copier(el.bulle, (int32)sizeof(el.bulle), e.bulleTexte);
					}

					if (sansSurvol) { // la boite d'un element sans survol = l'union de ses points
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

				NkElementSonde el;
				el.x = x;
				el.y = y;
				el.w = w;
				el.h = h;
				el.points = 1;
				el.avecBulle = bulle ? 1 : 0;
				el.sansSurvol = sansSurvol;
				if (bulle)
					Copier(el.bulle, (int32)sizeof(el.bulle), e.bulleTexte);
				e.elements.PushBack(el);
			}

			void PointCourant(const NkEtatSonde &e, float32 &x, float32 &y) noexcept {
				x = (float32)(e.x0 + e.ix * e.pas) + 0.5f;
				y = (float32)(e.y0 + e.iy * e.pas) + 0.5f;
			}

			// « Suit la souris » : une boite d'un seul point, centree sur un point de la grille.
			void RetirerSuitSouris(NkEtatSonde &e) noexcept {
				for (usize i = 0; i < e.elements.Size();) {
					const NkElementSonde &el = e.elements[i];
					bool centre = false;

					if (el.points == 1 && !el.sansSurvol) {
						const float32 cx = (float32)el.x + (float32)el.w * 0.5f - (float32)e.x0 - 0.5f;
						const float32 cy = (float32)el.y + (float32)el.h * 0.5f - (float32)e.y0 - 0.5f;
						const float32 fx = cx / (float32)e.pas, fy = cy / (float32)e.pas;
						const float32 rx = (fx - (float32)Arrondi(fx)) * (float32)e.pas;
						const float32 ry = (fy - (float32)Arrondi(fy)) * (float32)e.pas;
						centre = rx <= 1.5f && rx >= -1.5f && ry <= 1.5f && ry >= -1.5f;
					}

					if (centre) {
						++e.suitSouris;
						e.elements.RemoveAt(i);
					} else
						++i;
				}
			}

		} // namespace

		int32 NkGuiSondeBullesEtat() noexcept {
			Lire();
			const NkEtatSonde &e = E();
			if (!e.actif && !e.dessiner)
				return 0;
			return e.phase == NkPhase::Fin ? 2 : 1;
		}

		void NkGuiSondeBullesDebutImage(NkGuiContext &ctx, float32 &dt) noexcept {
			Lire();
			const NkEtatSonde &e = E();
			if (!e.actif && !e.dessiner)
				return;
			for (int32 i = 0; i < 3; ++i)
				ctx.input.mouseDown[i] = false; // jamais de clic : la sonde ne fait que survoler
			if (e.actif)
				dt = 0.5f; // une bulle du kit attend 0,45 s ; deux images par point lui suffisent
		}

		void NkGuiSondeBullesSouris(NkGuiContext &ctx) noexcept {
			const NkEtatSonde &e = E();
			if (!e.actif && !e.dessiner)
				return;
			float32 x = -40.f, y = -40.f; // dehors, sans etre une sentinelle
			if (e.phase == NkPhase::Point)
				PointCourant(e, x, y);
			ctx.input.mousePos = NkVec2{x, y};
		}

		void NkGuiSondeBullesAvantFin(NkGuiContext &ctx) noexcept {
			NkEtatSonde &e = E();
			if (!e.actif && !e.dessiner)
				return;
			if (ctx.tooltipPose && e.actif) {
				if (e.phase == NkPhase::Point) {
					e.bulleVue = true;
					Copier(e.bulleTexte, (int32)sizeof(e.bulleTexte), ctx.tooltipTexte);
				}

				ctx.tooltipPose = false; // jamais peinte : elle changerait l'image comparee
			}

			if (e.phase != NkPhase::Fin || !ctx.font || !ctx.font->Valid())
				return;
			int32 n = 0;
			for (usize i = 0; i < e.elements.Size(); ++i) {
				const NkElementSonde &el = e.elements[i];
				const NkRect r = {(float32)el.x, (float32)el.y, (float32)el.w, (float32)el.h};
				ctx.dlOverlay.AddRect(r, el.ok ? NkColor{40, 200, 90, 255} : NkColor{235, 40, 40, 255},
									  el.ok ? 1.f : 2.f);
				if (!el.ok) {
					char num[12];
					NumeroTexte(++n, num);
					ctx.dlOverlay.AddText(ctx.font->Face(), ctx.font->TexId(), {r.x + 1.f, r.y + ctx.font->Ascent()},
										  num, NkColor{255, 230, 0, 255});
				}
			}
		}

		void NkGuiSondeBullesApresFin(NkGuiContext &ctx) noexcept {
			NkEtatSonde &e = E();
			if (!e.actif)
				return;
			e.viewW = ctx.viewW;
			e.viewH = ctx.viewH;

			switch (e.phase) {
				case NkPhase::Attente:
					if (e.image == 0)
						printf("[sonde-bulles] attente %d images ; pas %d px\n", e.attente, e.pas);
					if (++e.image >= e.attente) {
						e.phase = NkPhase::Reference;
						e.image = 0;
					}
					break;
				case NkPhase::Reference: {
					// Deux images souris dehors ; la reference est la seconde.
					if (++e.image < 2)
						break;
					if (e.refPrise) { // une reference qui bouge est du bruit : il se compte, et sa zone se dit
						NkBoite el, b;
						Morceaux(e.refDl, ctx.dl, -1e8f, -1e8f, el, b);
						Morceaux(e.refOv, ctx.dlOverlay, -1e8f, -1e8f, el, b);

						if (!b.Vide()) {
							++e.bruit;
							e.zoneBruit.Unir(b);
						}
					} else {
						// La grille : la zone demandee, ou toute la fenetre.
						e.x0 = e.zone ? e.zx : e.pas / 2;
						e.y0 = e.zone ? e.zy : e.pas / 2;
						const int32 w = e.zone ? e.zw : ctx.viewW - e.pas / 2;
						const int32 h = e.zone ? e.zh : ctx.viewH - e.pas / 2;
						e.nx = w > 0 ? (w + e.pas - 1) / e.pas : 0;
						e.ny = h > 0 ? (h + e.pas - 1) / e.pas : 0;
						printf("[sonde-bulles] fenetre %dx%d ; grille %dx%d\n", ctx.viewW, ctx.viewH, e.nx, e.ny);
					}

					CopierListe(e.refDl, ctx.dl);
					CopierListe(e.refOv, ctx.dlOverlay);
					e.refPrise = true;
					++e.references;
					e.image = 0;
					e.bulleVue = false;

					if (e.iy < e.ny) {
						e.phase = NkPhase::Point;
					} else {
						RetirerSuitSouris(e);
						EcrireReleve();
						printf("[sonde-bulles] releve ecrit : %s\n", e.releve);
						e.phase = NkPhase::Fin;
					}
					break;
				}
				case NkPhase::Point: {
					// Deux images par point : le survol de NKGui suit d'une image (hotIdPrev).
					if (++e.image < 2)
						break;
					e.image = 0;
					++e.points;
					float32 px = 0.f, py = 0.f;
					PointCourant(e, px, py);
					NkBoite el, ailleurs;
					Morceaux(e.refDl, ctx.dl, px, py, el, ailleurs);
					Morceaux(e.refOv, ctx.dlOverlay, px, py, el, ailleurs);

					if (!el.Vide()) {
						++e.reactifs;
						const int32 x = Arrondi(el.x0), y = Arrondi(el.y0);
						Retenir(e, x, y, Arrondi(el.x1) - x, Arrondi(el.y1) - y, e.bulleVue, false);
					} else if (!ailleurs.Vide() && !e.bulleVue) {
						++e.aDistance;
					} else if (e.bulleVue) {
						++e.bullesSeules;
						Retenir(e, (int32)px - e.pas / 2, (int32)py - e.pas / 2, e.pas, e.pas, true, true);
					}

					e.bulleVue = false;
					// Point suivant ; une nouvelle reference a chaque rangee (le bruit se mesure).
					if (++e.ix >= e.nx) {
						e.ix = 0;
						++e.iy;
						// Une sonde muette pendant des minutes ne se distingue pas d'une sonde bloquee.
						printf("[sonde-bulles] rangee %d/%d ; elements %d ; reactifs %d ; bruit %d\n", e.iy, e.ny,
							   (int)e.elements.Size(), e.reactifs, e.bruit);
						fflush(stdout);
						e.phase = NkPhase::Reference;
					}
					break;
				}
				default:
					break;
			}
		}

	} // namespace nkgui
} // namespace nkentseu
