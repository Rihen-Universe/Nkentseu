// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppEtat.cpp — l'état de la fenêtre NKPlan (voir l'en-tête).
// =============================================================================
#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRules.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace planapp {

		namespace {
			/// Une boîte de la maquette, en m³ (ses côtés sont en demi-unités de 0,05 mm).
			double VolumeBox(const plan::NkPlanBox &b) {
				const double k = 1.0 / 20000.0;
				return static_cast<double>(b.x1 - b.x0) * k * static_cast<double>(b.y1 - b.y0) * k * static_cast<double>(b.z1 - b.z0) * k;
			}
			bool Contains(const NkString &s, const char *word) {
				const char *p = s.CStr();
				nk_size n = 0;
				while (word[n])
					++n;
				for (nk_size i = 0; i + n <= s.Length(); ++i) {
					nk_size k = 0;
					while (k < n && p[i + k] == word[k])
						++k;
					if (k == n)
						return true;
				}
				return false;
			}
			/// Le passage en version 3, demandé par un réglage qui n'existe qu'en version 3 (acrotère, côté de la rue).
			void Version3(plan::NkPlanDocument &d) {
				if (d.version < 3)
					d.version = 3;
			}
			/// (24/12) Garde le document tel qu'il est, juste AVANT un changement accepté (pour Ctrl+Z).
			void Memoriser(NkPlanAppState &e) {
				if (e.annulations.Size() >= NK_PLAN_APP_ANNULATIONS_MAX)
					e.annulations.Erase(e.annulations.Begin());
				e.annulations.PushBack(e.doc);
			}
			/// (24/12) La contre-épreuve de l'application nommée (NK_PLAN_APP_MUTATION), lue une fois.
			bool MutationApp(const char *name) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					return v != nullptr ? NkString(v) : NkString();
				}();
				return m == name;
			}
			/// (24/12) Vrai sous la contre-épreuve « annuler_debranche » : Ctrl+Z ne fait rien.
			bool CancelUnplugged() {
				static const bool unplugged = []() {
					const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					return v != nullptr && NkString(v) == "annuler_debranche";
				}();
				return unplugged;
			}
		} // namespace

		bool NkPlanAppCancel(NkPlanAppState &e) {
			if (CancelUnplugged() || e.annulations.Empty())
				return false;
			e.doc = e.annulations[e.annulations.Size() - 1];
			e.annulations.PopBack();
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString::Format("Dernier changement annulé (%d encore possibles).", static_cast<int>(e.annulations.Size()));
			return true;
		}

		bool NkPlanAppSettingUnplugged() {
			static const bool unplugged = []() {
				const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
				return v != nullptr && NkString(v) == "reglage_debranche";
			}();
			return unplugged;
		}

		bool NkPlanAppMouseUnplugged() {
			static const bool unplugged = []() {
				const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
				return v != nullptr && NkString(v) == "souris_debranchee";
			}();
			return unplugged;
		}

		bool NkPlanAppGhostUnplugged() {
			return MutationApp("fantome_debranche");
		}

		bool NkPlanAppGhostWithoutPause() {
			return MutationApp("fantome_sans_pause");
		}

		bool NkPlanAppLabelOnStair() {
			return MutationApp("etiquette_sur_escalier");
		}

		bool NkPlanAppHandleUnplugged() {
			return MutationApp("poignee_debranchee");
		}

		bool NkPlanAppHandleWithoutStep() {
			return MutationApp("poignee_sans_pas");
		}

		bool NkPlanAppSaveUnplugged() {
			static const bool unplugged = []() {
				const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
				return v != nullptr && NkString(v) == "enregistrer_debranche";
			}();
			return unplugged;
		}

		// ── LE MUR GLISSÉ À LA SOURIS (24/12) ─────────────────────────────────────────────────────────────
		namespace {
			/// Le bord d'un rectangle sur la ligne (sens, pos) : son étendue [r0, r1] le long de la ligne ; faux s'il n'y est pas.
			/// « cote » : 0 pour le petit bord (x0 ou y0), 1 pour le grand (x1 ou y1).
			bool EdgeOnLine(const plan::NkPlanRect &r, plan::NkPlanOrientation orientation, nk_int64 pos, int dimension, nk_int64 &r0, nk_int64 &r1) {
				if (orientation == plan::NkPlanOrientation::NK_PlanOrientation_V) {
					r0 = r.y0;
					r1 = r.y1;
					return (dimension == 0 ? r.x0 : r.x1) == pos;
				}
				r0 = r.x0;
				r1 = r.x1;
				return (dimension == 0 ? r.y0 : r.y1) == pos;
			}
			/// Deux étendues qui se chevauchent ou se touchent par un bout.
			bool Key(nk_int64 r0, nk_int64 r1, nk_int64 de, nk_int64 a) {
				return r0 <= a && r1 >= de;
			}
			/// L'aire commune (non nulle) de deux rectangles.
			bool Chevauchent(const plan::NkPlanRect &p, const plan::NkPlanRect &q) {
				return p.x0 < q.x1 && q.x0 < p.x1 && p.y0 < q.y1 && q.y0 < p.y1;
			}
		} // namespace

		bool NkPlanAppExtendWall(const plan::NkPlanLevel &n, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 de, nk_int64 a, NkPlanAppWall &m) {
			m = NkPlanAppWall();
			m.orientation = orientation;
			m.pos = pos;
			m.de = de;
			m.a = a;
			bool grandi = true;
			while (grandi) {
				grandi = false;
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k)
						for (int dimension = 0; dimension < 2; ++dimension) {
							nk_int64 r0 = 0, r1 = 0;
							if (!EdgeOnLine(n.rooms[i].rects[k], orientation, pos, dimension, r0, r1) || !Key(r0, r1, m.de, m.a))
								continue;
							m.found = true;
							if (r0 < m.de || r1 > m.a) {
								m.de = r0 < m.de ? r0 : m.de;
								m.a = r1 > m.a ? r1 : m.a;
								grandi = true;
							}
						}
			}
			return m.found;
		}

		namespace {
			/// (26/12, lot 6) Cette hauteur de mur est-elle posée sur un bord de la pièce ?
			bool OnEdge(const plan::NkPlanRoom &q, const plan::NkPlanWallHeight &p) {
				const bool vert = p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					const plan::NkPlanRect &r = q.rects[k];
					const nk_int64 l0 = vert ? r.x0 : r.y0, l1 = vert ? r.x1 : r.y1, d = vert ? r.y0 : r.x0, a = vert ? r.y1 : r.x1;
					if ((p.pos == l0 || p.pos == l1) && p.from < a && d < p.to)
						return true;
				}
				return false;
			}
		} // namespace

		bool NkPlanAppMoveWall(NkPlanAppState &e, const NkPlanAppWall &m, nk_int64 delta) {
			if (NkPlanAppMouseUnplugged() || !m.found || delta == 0 || !NkPlanAppLevel(e))
				return false;
			const bool v = m.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			plan::NkPlanLevel n = *NkPlanAppLevel(e); // une copie : le document ne change que si tout est accepté
			nk_int32 bords = 0, openings = 0;
			struct Move {
					nk_size room = 0, rect = 0;
			};
			NkVector<Move> movedRects; // les rectangles dont un bord a bougé
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
					plan::NkPlanRect &r = n.rooms[i].rects[k];
					bool moved = false;
					for (int dimension = 0; dimension < 2; ++dimension) {
						nk_int64 r0 = 0, r1 = 0;
						if (!EdgeOnLine(r, m.orientation, m.pos, dimension, r0, r1) || !Key(r0, r1, m.de, m.a))
							continue;
						nk_int64 &c = v ? (dimension == 0 ? r.x0 : r.x1) : (dimension == 0 ? r.y0 : r.y1);
						c += delta;
						moved = true;
						++bords;
					}
					if (!moved)
						continue;
					if (r.x1 - r.x0 < NK_PLAN_APP_DIMENSION_MIN || r.y1 - r.y0 < NK_PLAN_APP_DIMENSION_MIN) {
						e.message = NkString("Refusé : « ") + n.rooms[i].name + " » ferait moins de 0,50 m de côté.";
						return false;
					}
					Move bg;
					bg.room = i;
					bg.rect = k;
					movedRects.PushBack(bg);
				}
			if (bords == 0)
				return false;
			// aucun rectangle déplacé ne doit mordre sur une autre pièce du niveau
			for (nk_size b = 0; b < movedRects.Size(); ++b) {
				const nk_size i = movedRects[b].room, k = movedRects[b].rect;
				for (nk_size j = 0; j < n.rooms.Size(); ++j) {
					if (j == i)
						continue;
					for (nk_size l = 0; l < n.rooms[j].rects.Size(); ++l)
						if (Chevauchent(n.rooms[i].rects[k], n.rooms[j].rects[l])) {
							e.message = NkString("Refusé : « ") + n.rooms[i].name + " » chevaucherait « " + n.rooms[j].name + " ».";
							return false;
						}
				}
			}
			// les portes, fenêtres, pleins et cotes posés sur ce mur le suivent
			for (nk_size i = 0; i < n.doors.Size(); ++i) {
				plan::NkPlanDoor &p = n.doors[i];
				if (p.orientation == m.orientation && p.pos == m.pos && p.center >= m.de && p.center <= m.a) {
					p.pos += delta;
					++openings;
				}
			}
			for (nk_size i = 0; i < n.windows.Size(); ++i) {
				plan::NkPlanWindow &f = n.windows[i];
				if (f.orientation == m.orientation && f.pos == m.pos && f.center >= m.de && f.center <= m.a) {
					f.pos += delta;
					++openings;
				}
			}
			for (nk_size i = 0; i < n.solidWalls.Size(); ++i) {
				plan::NkPlanSolidWall &p = n.solidWalls[i];
				if (p.orientation != m.orientation || p.pos != m.pos)
					continue;
				for (nk_size b = 0; b < movedRects.Size(); ++b)
					if (n.rooms[movedRects[b].room].id == p.room) {
						p.pos += delta;
						break;
					}
			}
			// (26/12, lot 6) ses hauteurs particulières le suivent ; les murs qui s'y appuient s'allongent ou raccourcissent
			for (nk_size i = 0; i < n.wallHeights.Size(); ++i) {
				plan::NkPlanWallHeight &p = n.wallHeights[i];
				if (p.orientation == m.orientation) {
					if (p.pos == m.pos && p.from < m.a && m.de < p.to)
						p.pos += delta;
				} else if (p.pos >= m.de && p.pos <= m.a) {
					p.from += p.from == m.pos ? delta : 0;
					p.to += p.to == m.pos ? delta : 0;
				}
			}
			for (nk_size i = 0; i < n.dimensions.Size(); ++i) {
				plan::NkPlanPoint *bouts[2] = {&n.dimensions[i].a, &n.dimensions[i].b};
				for (plan::NkPlanPoint *q : bouts) {
					nk_int64 &c = v ? q->x : q->y;
					const nk_int64 le = v ? q->y : q->x;
					if (c == m.pos && le >= m.de && le <= m.a)
						c += delta;
				}
			}
			Memoriser(e);
			e.doc.buildings[static_cast<nk_size>(e.building)].levels[static_cast<nk_size>(e.level)] = n;
			e.modified = true;
			NkPlanAppReconstruire(e);
			const nk_int64 cm = ((delta < 0 ? -delta : delta) + 50) / 100; // au centimètre, virgule française
			e.message = NkString::Format("Mur déplacé de %s%lld,%02lld m (%d bords de pièces, %d ouvertures).", delta < 0 ? "-" : "+",
										 static_cast<long long>(cm / 100), static_cast<long long>(cm % 100), static_cast<int>(bords),
										 static_cast<int>(openings));
			return true;
		}

		// ── LA PIÈCE GLISSÉE, LES PORTES ET FENÊTRES POSÉES OU RETIRÉES (24/12) ─────────────────────────────
		namespace {
			/// « +1,25 » ou « -0,50 » : des unités en mètres, au centimètre, virgule française, signe toujours écrit.
			NkString SignedMeters(nk_int64 u) {
				const nk_int64 cm = ((u < 0 ? -u : u) + 50) / 100;
				return NkString::Format("%s%lld,%02lld", u < 0 ? "-" : "+", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			}
			/// La pièce du niveau dont un bord, sur la ligne (sens, pos), couvre [de, a]. « avant » : la pièce est du côté
			/// des petites coordonnées (son grand bord x1 ou y1 est sur la ligne) ; sinon de l'autre côté. -1 : aucune.
			nk_int32 RoomOnSide(const plan::NkPlanLevel &n, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 de, nk_int64 a, bool before) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
						nk_int64 r0 = 0, r1 = 0;
						if (EdgeOnLine(n.rooms[i].rects[k], orientation, pos, before ? 1 : 0, r0, r1) && r0 <= de && a <= r1)
							return static_cast<nk_int32>(i);
					}
				return -1;
			}
			/// Une ouverture déjà posée sur la ligne (sens, pos) mord-elle sur ]de, a[ ?
			bool OpeningOverlaps(const plan::NkPlanLevel &n, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 de, nk_int64 a) {
				for (nk_size i = 0; i < n.doors.Size(); ++i) {
					const plan::NkPlanDoor &p = n.doors[i];
					if (p.orientation == orientation && p.pos == pos && p.center - p.width / 2 < a && p.center + p.width / 2 > de)
						return true;
				}
				for (nk_size i = 0; i < n.windows.Size(); ++i) {
					const plan::NkPlanWindow &f = n.windows[i];
					if (f.orientation == orientation && f.pos == pos && f.center - f.width / 2 < a && f.center + f.width / 2 > de)
						return true;
				}
				return false;
			}
			/// Le nom d'une pièce pour les messages (« Escalier »), son identifiant à défaut, « le dehors » pour dehors.
			NkString RoomName(const plan::NkPlanLevel &n, const NkString &id) {
				if (id == "dehors")
					return NkString("le dehors");
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					if (n.rooms[i].id == id)
						return NkString("« ") + (n.rooms[i].name.Empty() ? id : n.rooms[i].name) + " »";
				return NkString("« ") + id + " »";
			}
			/// Le niveau montré, modifiable (nul sans niveau).
			plan::NkPlanLevel *ShownLevel(NkPlanAppState &e) {
				if (!NkPlanAppLevel(e))
					return nullptr;
				return &e.doc.buildings[static_cast<nk_size>(e.building)].levels[static_cast<nk_size>(e.level)];
			}
		} // namespace

		bool NkPlanAppMoveRoom(NkPlanAppState &e, nk_size index, nk_int64 dx, nk_int64 dy) {
			if (MutationApp("piece_debranchee") || (dx == 0 && dy == 0) || !NkPlanAppLevel(e))
				return false;
			plan::NkPlanLevel n = *NkPlanAppLevel(e); // une copie : le document ne change que si tout est accepté
			if (index >= n.rooms.Size())
				return false;
			plan::NkPlanRoom &q = n.rooms[index];
			for (nk_size k = 0; k < q.rects.Size(); ++k) {
				q.rects[k].x0 += dx;
				q.rects[k].x1 += dx;
				q.rects[k].y0 += dy;
				q.rects[k].y1 += dy;
			}
			if (q.hasLabel) {
				q.label.x += dx;
				q.label.y += dy;
			}
			// aucune autre pièce du niveau ne doit être recouverte
			for (nk_size j = 0; j < n.rooms.Size(); ++j) {
				if (j == index)
					continue;
				for (nk_size k = 0; k < q.rects.Size(); ++k)
					for (nk_size l = 0; l < n.rooms[j].rects.Size(); ++l)
						// (25/12, lot 3) contre-épreuve « chevauchement_admis » : le refus sauté, le banc du refus doit rougir
						if (Chevauchent(q.rects[k], n.rooms[j].rects[l]) && !MutationApp("chevauchement_admis")) {
							e.message = NkString("Refusé : « ") + q.name + " » chevaucherait « " + n.rooms[j].name + " ».";
							return false;
						}
			}
			// ses fenêtres, ses pleins et ses portes vers le dehors la suivent (le long du mur et à travers lui)
			nk_int32 suivent = 0;
			for (nk_size i = 0; i < n.windows.Size(); ++i) {
				plan::NkPlanWindow &f = n.windows[i];
				if (!(f.room == q.id))
					continue;
				f.pos += f.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dx : dy;
				f.center += f.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dy : dx;
				++suivent;
			}
			for (nk_size i = 0; i < n.doors.Size(); ++i) {
				plan::NkPlanDoor &p = n.doors[i];
				const bool outside = (p.a == q.id && p.b == "dehors") || (p.b == q.id && p.a == "dehors");
				if (!outside)
					continue;
				p.pos += p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dx : dy;
				p.center += p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dy : dx;
				++suivent;
			}
			for (nk_size i = 0; i < n.solidWalls.Size(); ++i)
				if (n.solidWalls[i].room == q.id)
					n.solidWalls[i].pos += n.solidWalls[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dx : dy;
			// (26/12, lot 6) les hauteurs posées sur ses seuls bords la suivent
			{
				const plan::NkPlanLevel &origin = *NkPlanAppLevel(e);
				for (nk_size i = 0; i < n.wallHeights.Size(); ++i) {
					plan::NkPlanWallHeight &p = n.wallHeights[i];
					if (!OnEdge(origin.rooms[index], p))
						continue;
					bool partage = false;
					for (nk_size j = 0; j < origin.rooms.Size() && !partage; ++j)
						partage = j != index && OnEdge(origin.rooms[j], p);
					if (partage)
						continue;
					const bool vert = p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					p.pos += vert ? dx : dy;
					p.from += vert ? dy : dx;
					p.to += vert ? dy : dx;
				}
			}
			const NkString name = q.name;
			Memoriser(e);
			*ShownLevel(e) = n;
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + name + " » déplacée de " + SignedMeters(dx) + " m en x et " + SignedMeters(dy) + " m en y (" +
						(suivent == 0 ? NkString("aucune ouverture ne suit).")
						 : suivent == 1 ? NkString("1 ouverture suit).")
										: NkString::Format("%d ouvertures suivent).", static_cast<int>(suivent)));
			return true;
		}

		bool NkPlanAppOpeningAllowed(const NkPlanAppState &e, bool door, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 le, NkString *reason) {
			// (26/12, lot 8) la règle prend une largeur (l'ouverture tracée sur un mur) ; la pose au clic garde ses largeurs
			return NkPlanAppOpeningAllowedWidth(e, door, orientation, pos, le, door ? NK_PLAN_APP_DOOR_WIDTH : NK_PLAN_APP_WINDOW_WIDTH, reason);
		}

		bool NkPlanAppOpeningAllowedWidth(const NkPlanAppState &e, bool door, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 le, nk_int64 width,
											 NkString *reason) {
			// (26/12, lot 8) le corps d'avant de NkPlanAppOpeningAllowed, la largeur en paramètre. Avant, la première ligne était
			//   const nk_int64 w = porte ? NK_PLAN_APP_DOOR_WIDTH : NK_PLAN_APP_WINDOW_WIDTH, de = le - w / 2, a = le + w / 2;
			// et les refus disaient « une porte de 0,90 m », « une fenêtre de 1,20 m » (les mêmes mots pour ces largeurs)
			if (reason)
				*reason = NkString();
			const plan::NkPlanLevel *nv = NkPlanAppLevel(e);
			if (!nv)
				return false;
			const plan::NkPlanLevel &n = *nv;
			const nk_int64 w = width, de = le - w / 2, a = le + w / 2;
			const nk_int64 cm = (w + 50) / 100;
			const NkString lw = NkString::Format("%lld,%02lld", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			const nk_int32 ia = RoomOnSide(n, orientation, pos, de, a, true), ib = RoomOnSide(n, orientation, pos, de, a, false);
			NkString r;
			if (door && ia < 0 && ib < 0)
				r = NkString("Refusé : aucun bord de pièce ici ne porte une porte de ") + lw + " m entière.";
			else if (!door && (ia >= 0) == (ib >= 0))
				r = ia >= 0 ? NkString("Refusé : une fenêtre se pose sur un mur extérieur (une pièce de chaque côté ici).")
							: NkString("Refusé : aucun bord de pièce ici ne porte une fenêtre de ") + lw + " m entière.";
			else if (OpeningOverlaps(n, orientation, pos, de, a))
				r = door ? NkString("Refusé : la porte mordrait sur une autre porte ou fenêtre de ce mur.")
						  : NkString("Refusé : la fenêtre mordrait sur une autre porte ou fenêtre de ce mur.");
			if (reason)
				*reason = r;
			return r.Empty();
		}

		bool NkPlanAppAddDoor(NkPlanAppState &e, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 le) {
			if (MutationApp("outil_debranche") || !NkPlanAppLevel(e))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			const nk_int64 w = NK_PLAN_APP_DOOR_WIDTH, de = le - w / 2, a = le + w / 2;
			const nk_int32 ia = RoomOnSide(n, orientation, pos, de, a, true), ib = RoomOnSide(n, orientation, pos, de, a, false);
			// (25/12, lot 3) les refus sont dans NkPlanAppOpeningAllowed, que le fantôme sous la souris lit aussi (un seul
			// site pour la règle). Avant, ici :
			//   if (ia < 0 && ib < 0) { e.message = "Refusé : aucun bord de pièce ici ne porte une porte de 0,90 m entière."; return false; }
			//   if (OpeningOverlaps(n, sens, pos, de, a)) { e.message = "Refusé : la porte mordrait sur ..."; return false; }
			NkString refusal;
			if (!NkPlanAppOpeningAllowed(e, true, orientation, pos, le, &refusal)) {
				e.message = refusal;
				return false;
			}
			plan::NkPlanDoor p;
			p.type = "battant";
			p.a = n.rooms[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
			p.b = (ia >= 0 && ib >= 0) ? n.rooms[static_cast<nk_size>(ib)].id : NkString("dehors");
			p.orientation = orientation;
			p.pos = pos;
			p.center = le;
			p.width = w;
			p.toward = p.b == "dehors" ? p.a : p.b; // vers l'intérieur, ou vers la seconde pièce
			p.hinge = "min";
			Memoriser(e);
			ShownLevel(e)->doors.PushBack(p);
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("Porte posée entre ") + RoomName(n, p.a) + " et " + RoomName(n, p.b) + ".";
			return true;
		}

		bool NkPlanAppAddWindow(NkPlanAppState &e, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 le) {
			if (MutationApp("outil_debranche") || !NkPlanAppLevel(e))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			const nk_int64 w = NK_PLAN_APP_WINDOW_WIDTH, de = le - w / 2, a = le + w / 2;
			const nk_int32 ia = RoomOnSide(n, orientation, pos, de, a, true), ib = RoomOnSide(n, orientation, pos, de, a, false);
			// (25/12, lot 3) les refus sont dans NkPlanAppOpeningAllowed (lue aussi par le fantôme). Avant, ici :
			//   if ((ia >= 0) == (ib >= 0)) { e.message = ia >= 0 ? "Refusé : une fenêtre se pose sur un mur extérieur ..."
			//                                                     : "Refusé : aucun bord de pièce ici ne porte une fenêtre ..."; return false; }
			//   if (OpeningOverlaps(n, sens, pos, de, a)) { e.message = "Refusé : la fenêtre mordrait sur ..."; return false; }
			NkString refusal;
			if (!NkPlanAppOpeningAllowed(e, false, orientation, pos, le, &refusal)) {
				e.message = refusal;
				return false;
			}
			plan::NkPlanWindow f;
			f.room = n.rooms[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
			f.orientation = orientation;
			f.pos = pos;
			f.center = le;
			f.width = w;
			f.sill = NK_PLAN_APP_WINDOW_SILL;
			f.height = NK_PLAN_APP_WINDOW_HEIGHT;
			f.toward = "dehors";
			Memoriser(e);
			ShownLevel(e)->windows.PushBack(f);
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("Fenêtre posée sur ") + RoomName(n, f.room) + ".";
			return true;
		}

		// ── L'OUVERTURE TRACÉE SUR LA FACE D'UN MUR (26/12, lot 8) ─────────────────────────────────────────────────────
		namespace {
			/// « 1,40 » : des unités positives en mètres, au centimètre (le Metres de la pièce ajoutée vient plus bas).
			NkString TraceMeters(nk_int64 u) {
				const nk_int64 cm = (u + 50) / 100;
				return NkString::Format("%lld,%02lld", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			}
		} // namespace

		bool NkPlanAppTraceDimensionsMissing() {
			return MutationApp("cotes_trace_absentes");
		}

		bool NkPlanAppTracedOpeningAllowed(const NkPlanAppState &e, bool door, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 center, nk_int64 width,
											nk_int64 sill, nk_int64 height, NkString *reason) {
			if (reason)
				*reason = NkString();
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n)
				return false;
			auto refusal = [&](const char *t) {
				if (reason)
					*reason = t;
				return false;
			};
			// les mesures de NkPlanAppResizeOpening (la même borne pour une ouverture tracée ou tirée)
			if (width < 4000 || width > 40000)
				return refusal("Refusé : une ouverture fait de 0,40 m à 4 m de large.");
			if (!door && (sill < 0 || height < 3000 || sill + height > n->h - 1000))
				return refusal("Refusé : la fenêtre sortirait du niveau (allège, hauteur).");
			return NkPlanAppOpeningAllowedWidth(e, door, orientation, pos, center, width, reason);
		}

		bool NkPlanAppAddTracedOpening(NkPlanAppState &e, bool door, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 center, nk_int64 width,
											 nk_int64 sill, nk_int64 height, NkString *reason) {
			if (MutationApp("trace_mur_debranche") || !NkPlanAppLevel(e))
				return false;
			if (!NkPlanAppTracedOpeningAllowed(e, door, orientation, pos, center, width, sill, height, reason))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			const nk_int64 de = center - width / 2, a = center + width / 2;
			const nk_int32 ia = RoomOnSide(n, orientation, pos, de, a, true), ib = RoomOnSide(n, orientation, pos, de, a, false);
			// les mêmes lignes que la pose au clic (NkPlanAppAddDoor, NkPlanAppAddWindow), aux mesures tracées
			if (door) {
				plan::NkPlanDoor p;
				p.type = "battant";
				p.a = n.rooms[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
				p.b = (ia >= 0 && ib >= 0) ? n.rooms[static_cast<nk_size>(ib)].id : NkString("dehors");
				p.orientation = orientation;
				p.pos = pos;
				p.center = center;
				p.width = width;
				p.toward = p.b == "dehors" ? p.a : p.b;
				p.hinge = "min";
				const NkString message = NkString("Porte de ") + TraceMeters(width) + " m posée entre " + RoomName(n, p.a) + " et " + RoomName(n, p.b) +
										 " (hauteur " + TraceMeters(plan::NK_PLAN_DOOR_HEIGHT) + " m).";
				Memoriser(e);
				ShownLevel(e)->doors.PushBack(p);
				e.modified = true;
				NkPlanAppReconstruire(e);
				e.message = message;
				return true;
			}
			plan::NkPlanWindow f;
			f.room = n.rooms[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
			f.orientation = orientation;
			f.pos = pos;
			f.center = center;
			f.width = width;
			f.sill = sill;
			f.height = height;
			f.toward = "dehors";
			const NkString message = NkString("Fenêtre de ") + TraceMeters(width) + " m × " + TraceMeters(height) + " m posée sur " + RoomName(n, f.room) +
									 " (allège " + TraceMeters(sill) + " m).";
			Memoriser(e);
			ShownLevel(e)->windows.PushBack(f);
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = message;
			return true;
		}

		// ── LA FENÊTRE EN COLONNE (27/12, lot 9) ───────────────────────────────────────────────────────────────────────
		// Une fenêtre tracée sur le volume ou posée au clic sur le plan se cale sur l'axe d'une fenêtre de l'étage du dessous
		// ou du dessus : les façades gardent leurs travées alignées. Le calage ne déplace que le centre ; la pose passe ensuite
		// par les règles de toujours (NkPlanAppOpeningAllowed, NkPlanAppTracedOpeningAllowed), qui peuvent encore refuser.
		bool NkPlanAppColumnUnplugged() {
			return MutationApp("colonne_debranchee");
		}

		void NkPlanAppNeighborLevels(const NkPlanAppState &e, nk_int32 &below, nk_int32 &above) {
			below = above = -1;
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n)
				return;
			const plan::NkPlanBuilding &b = e.doc.buildings[static_cast<nk_size>(e.building)];
			for (nk_size k = 0; k < b.levels.Size(); ++k) {
				const nk_int64 z = b.levels[k].z;
				if (z < n->z && (below < 0 || z > b.levels[static_cast<nk_size>(below)].z))
					below = static_cast<nk_int32>(k);
				if (z > n->z && (above < 0 || z < b.levels[static_cast<nk_size>(above)].z))
					above = static_cast<nk_int32>(k);
			}
		}

		bool NkPlanAppSnapToColumn(const NkPlanAppState &e, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 &le, NkPlanAppColumn *ref) {
			if (ref)
				*ref = NkPlanAppColumn();
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n || NkPlanAppColumnUnplugged())
				return false;
			const plan::NkPlanBuilding &b = e.doc.buildings[static_cast<nk_size>(e.building)];
			// les niveaux voisins : le plus haut sol sous celui du niveau montré, le plus bas au-dessus (-1 : aucun)
			// (27/12, lot 10) par NkPlanAppNeighborLevels, que l'élévation lit aussi pour ses repères. Avant, la boucle était ici :
			//   for (k) { z = b.niveaux[k].z; if (z < n->z && (dessous < 0 || z > z(dessous))) dessous = k;
			//             if (z > n->z && (dessus < 0 || z < z(dessus))) dessus = k; }
			nk_int32 below = -1, above = -1;
			NkPlanAppNeighborLevels(e, below, above);
			NkPlanAppColumn r;
			nk_int64 best = 0;
			const nk_int32 neighbors[2] = {below, above};
			for (nk_int32 v = 0; v < 2; ++v) {
				if (neighbors[v] < 0)
					continue;
				const plan::NkPlanLevel &m = b.levels[static_cast<nk_size>(neighbors[v])];
				// les fenêtres droites seules : une porte n'aligne pas une façade, une ouverture de forme n'a pas de ligne
				for (nk_size i = 0; i < m.windows.Size(); ++i) {
					const plan::NkPlanWindow &f = m.windows[i];
					const nk_int64 dl = f.pos > pos ? f.pos - pos : pos - f.pos;
					const nk_int64 dc = f.center > le ? f.center - le : le - f.center;
					if (f.orientation != orientation || dl > NK_PLAN_APP_COLUMN_LINE || dc >= NK_PLAN_APP_COLUMN_GAP)
						continue;
					if (!r.found || dc < best) { // le plus petit écart l'emporte ; à égalité, le premier vu (dessous d'abord)
						best = dc;
						r.found = true;
						r.level = neighbors[v];
						r.window = i;
						r.center = f.center;
					}
				}
			}
			if (!r.found)
				return false;
			le = r.center;
			if (ref)
				*ref = r;
			return true;
		}

		// ── L'ÉLÉVATION D'UN MUR (27/12, lot 10) ───────────────────────────────────────────────────────────────────────
		// La vue de face d'un mur, à plat et à l'échelle, où l'on trace portes et fenêtres comme sur le volume (lot 8) : les
		// mesures du rectangle, les règles et la pose sont les mêmes fonctions. Elle ne touche pas au format : c'est une vue.
		void NkPlanAppMeasureTrace(const NkPlanAppState &e, bool door, plan::NkPlanOrientation orientation, nk_int64 pos, nk_int64 u0, nk_int64 z0, nk_int64 u1, nk_int64 z1,
								   nk_int64 &center, nk_int64 &width, nk_int64 &sill, nk_int64 &height, NkPlanAppColumn *column) {
			// le corps de la lambda mesuresTrace du volume (lot 8, calage du lot 9), les coins en paramètres
			const nk_int64 ua = u0 < u1 ? u0 : u1, ub = u0 < u1 ? u1 : u0;
			const nk_int64 za = z0 < z1 ? z0 : z1, zb = z0 < z1 ? z1 : z0;
			center = (ua + ub) / 2;
			if (column)
				*column = NkPlanAppColumn();
			if (!door)
				(void)NkPlanAppSnapToColumn(e, orientation, pos, center, column);
			width = ub - ua;
			sill = door ? 0 : za;
			height = door ? plan::NK_PLAN_DOOR_HEIGHT : zb - za;
		}

		bool NkPlanAppTraceTooSmall(bool door, nk_int64 width, nk_int64 height) {
			return width < 2000 || (!door && height < 2000);
		}

		nk_int32 NkPlanAppOutsideSide(const plan::NkPlanLevel &n, const NkPlanAppWall &m) {
			// la longueur du mur bordée de chaque côté : un bord HAUT de rectangle (x1 ou y1) sur la ligne met la pièce du côté des
			// petites coordonnées, un bord BAS du côté des grandes
			nk_int64 minSide = 0, maxSide = 0;
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k)
					for (int dimension = 0; dimension < 2; ++dimension) {
						nk_int64 r0 = 0, r1 = 0;
						if (!EdgeOnLine(n.rooms[i].rects[k], m.orientation, m.pos, dimension, r0, r1))
							continue;
						const nk_int64 d = r0 > m.de ? r0 : m.de, f = r1 < m.a ? r1 : m.a;
						if (f <= d)
							continue;
						if (dimension == 1)
							minSide += f - d;
						else
							maxSide += f - d;
					}
			if (minSide > 0 && maxSide == 0)
				return 1;
			if (maxSide > 0 && minSide == 0)
				return -1;
			return 0;
		}

		bool NkPlanAppElevationUnplugged() {
			return MutationApp("elevation_debranchee");
		}

		bool NkPlanAppElevationDimensionsMissing() {
			return MutationApp("cotes_elevation_absentes");
		}

		bool NkPlanAppElevationMiroir() {
			return MutationApp("elevation_miroir");
		}

		namespace {
			/// « est », « ouest », « nord », « sud » : la face d'un mur regardée depuis ce côté.
			const char *FaceName(plan::NkPlanOrientation orientation, nk_int32 dimension) {
				if (orientation == plan::NkPlanOrientation::NK_PlanOrientation_V)
					return dimension > 0 ? "est" : "ouest";
				return dimension > 0 ? "nord" : "sud";
			}
		} // namespace

		bool NkPlanAppOpenElevation(NkPlanAppState &e, const NkPlanAppWall &m, nk_int32 preferredDimension, const char *par) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (NkPlanAppElevationUnplugged() || !n || e.mass || !m.found)
				return false;
			NkPlanAppWall wall;
			if (!NkPlanAppExtendWall(*n, m.orientation, m.pos, m.de, m.a, wall))
				return false;
			NkPlanAppElevation v;
			v.open = true;
			v.wall = wall;
			// un mur extérieur se regarde du dehors ; un mur intérieur, du côté demandé (celui du clic, ou de la face visée)
			const nk_int32 outside = NkPlanAppOutsideSide(*n, wall);
			v.dimension = outside != 0 ? outside : (preferredDimension < 0 ? -1 : 1);
			v.seed = (wall.de + wall.a) / 2;
			v.building = e.building;
			v.level = e.level;
			v.par = par ? NkString(par) : NkString();
			e.elev = v;
			e.message = NkString("Vue de face : face ") + FaceName(wall.orientation, v.dimension) + " (" + TraceMeters(wall.a - wall.de) + " m × " + TraceMeters(n->h) + " m, " +
						(n->shortName.Empty() ? n->name : n->shortName) + ").";
			return true;
		}

		void NkPlanAppCloseElevation(NkPlanAppState &e) {
			e.elev = NkPlanAppElevation();
		}

		bool NkPlanAppFollowElevation(NkPlanAppState &e) {
			NkPlanAppElevation &v = e.elev;
			if (!v.open)
				return false;
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			NkPlanAppWall m;
			// d'abord depuis la graine ; sinon depuis l'étendue d'avant (un mur raccourci, ou la ligne sur un autre niveau)
			const bool found = n && !e.mass &&
								(NkPlanAppExtendWall(*n, v.wall.orientation, v.wall.pos, v.seed, v.seed, m) || NkPlanAppExtendWall(*n, v.wall.orientation, v.wall.pos, v.wall.de, v.wall.a, m));
			if (!found) {
				e.message = e.mass ? NkString("Vue de face fermée : le plan de masse est montré.") : NkString("Vue de face fermée : ce mur n'existe pas sur ce niveau.");
				NkPlanAppCloseElevation(e);
				return false;
			}
			if (v.building != e.building || v.level != e.level) {
				v.trace = false; // un rectangle tenu sur un autre niveau ne vaut plus rien
				e.message = NkString("Vue de face : la même ligne sur ") + (n->shortName.Empty() ? n->name : n->shortName) + " (" + TraceMeters(m.a - m.de) + " m × " +
							TraceMeters(n->h) + " m).";
			}
			if (m.de > v.seed || m.a < v.seed)
				v.seed = (m.de + m.a) / 2;
			v.wall = m;
			v.building = e.building;
			v.level = e.level;
			return true;
		}

		bool NkPlanAppRemoveOpening(NkPlanAppState &e, const NkPlanAppOpening &o) {
			if (MutationApp("outil_debranche") || !o.found || !NkPlanAppLevel(e))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			if ((o.door && o.index >= n.doors.Size()) || (!o.door && o.index >= n.windows.Size()))
				return false;
			Memoriser(e);
			plan::NkPlanLevel &m = *ShownLevel(e);
			if (o.door)
				m.doors.Erase(m.doors.Begin() + o.index);
			else
				m.windows.Erase(m.windows.Begin() + o.index);
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = o.door ? NkString("Porte retirée.") : NkString("Fenêtre retirée.");
			return true;
		}

		// ── LA PIÈCE AJOUTÉE OU RETIRÉE À LA SOURIS (25/12, lot 3) ─────────────────────────────────────────────────────
		namespace {
			/// « 3,00 » : des unités positives en mètres, au centimètre, virgule française.
			NkString Meters(nk_int64 u) {
				const nk_int64 cm = (u + 50) / 100;
				return NkString::Format("%lld,%02lld", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			}
		} // namespace

		bool NkPlanAppAddRoom(NkPlanAppState &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
			if (MutationApp("pieces_debranchees") || !NkPlanAppLevel(e))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			plan::NkPlanRect r;
			r.x0 = x0 < x1 ? x0 : x1;
			r.x1 = x0 < x1 ? x1 : x0;
			r.y0 = y0 < y1 ? y0 : y1;
			r.y1 = y0 < y1 ? y1 : y0;
			if (r.x1 - r.x0 < NK_PLAN_APP_DIMENSION_MIN || r.y1 - r.y0 < NK_PLAN_APP_DIMENSION_MIN) {
				e.message = NkString("Refusé : une pièce fait au moins 0,50 m de côté.");
				return false;
			}
			for (nk_size j = 0; j < n.rooms.Size(); ++j)
				for (nk_size l = 0; l < n.rooms[j].rects.Size(); ++l)
					if (Chevauchent(r, n.rooms[j].rects[l])) {
						e.message = NkString("Refusé : la nouvelle pièce chevaucherait « ") + n.rooms[j].name + " ».";
						return false;
					}
			// le premier « p<N> » que le niveau n'emploie pas
			nk_int32 numero = 1;
			for (;; ++numero) {
				const NkString id = NkString::Format("p%d", static_cast<int>(numero));
				bool taken = false;
				for (nk_size j = 0; j < n.rooms.Size() && !taken; ++j)
					taken = n.rooms[j].id == id;
				if (!taken)
					break;
			}
			plan::NkPlanRoom q;
			q.id = NkString::Format("p%d", static_cast<int>(numero));
			q.type = "autre";
			q.name = NkString::Format("Pièce %d", static_cast<int>(numero));
			q.rects.PushBack(r);
			Memoriser(e);
			ShownLevel(e)->rooms.PushBack(q);
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + q.name + " » ajoutée (" + Meters(r.x1 - r.x0) + " m × " + Meters(r.y1 - r.y0) + " m).";
			return true;
		}

		nk_int64 NkPlanAppWallHeight(const NkPlanAppState &e, const NkPlanAppWall &m) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			const nk_int64 middle = (m.de + m.a) / 2;
			for (nk_size i = 0; n && i < n->wallHeights.Size(); ++i) {
				const plan::NkPlanWallHeight &p = n->wallHeights[i];
				if (p.orientation == m.orientation && p.pos == m.pos && p.from <= middle && middle <= p.to)
					return p.h;
			}
			return 0;
		}

		bool NkPlanAppSetWallHeight(NkPlanAppState &e, const NkPlanAppWall &m, nk_int64 h) {
			if (MutationApp("hauteur_mur_debranchee") || !NkPlanAppLevel(e) || !m.found)
				return false;
			if (h != 0 && (h < 2000 || h > 80000)) {
				e.message = NkString("Refusé : un mur fait de 0,20 m à 8 m de haut.");
				return false;
			}
			plan::NkPlanLevel n = *NkPlanAppLevel(e);
			// ce qui était écrit sur ce tronçon laisse la place (un tronçon plus long garde ses bouts)
			NkVector<plan::NkPlanWallHeight> kept;
			for (nk_size i = 0; i < n.wallHeights.Size(); ++i) {
				const plan::NkPlanWallHeight &p = n.wallHeights[i];
				if (p.orientation != m.orientation || p.pos != m.pos || p.to <= m.de || p.from >= m.a) {
					kept.PushBack(p);
					continue;
				}
				plan::NkPlanWallHeight bout = p;
				if (p.from < m.de) {
					bout.to = m.de;
					kept.PushBack(bout);
				}
				if (p.to > m.a) {
					bout = p;
					bout.from = m.a;
					kept.PushBack(bout);
				}
			}
			const bool usage = h == 0 || h == n.h;
			if (!usage) {
				plan::NkPlanWallHeight p;
				p.orientation = m.orientation;
				p.pos = m.pos;
				p.from = m.de;
				p.to = m.a;
				p.h = h;
				kept.PushBack(p);
			}
			n.wallHeights = kept;
			Memoriser(e);
			*ShownLevel(e) = n;
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = usage ? NkString("Le mur reprend la hauteur du niveau.") : NkString("Mur à ") + Meters(h) + " m de haut.";
			return true;
		}

		bool NkPlanAppDoubleWall(NkPlanAppState &e, const NkPlanAppWall &m, nk_int64 distance) {
			if (MutationApp("doubler_debranche") || !NkPlanAppLevel(e) || !m.found)
				return false;
			if (distance < NK_PLAN_APP_DIMENSION_MIN) {
				e.message = NkString("Refusé : le mur se double à 0,50 m au moins.");
				return false;
			}
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			const bool vert = m.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			for (nk_int32 dimension = 0; dimension < 2; ++dimension) { // l'est ou le nord d'abord, puis l'autre côté
				const nk_int64 p0 = dimension == 0 ? m.pos : m.pos - distance, p1 = p0 + distance;
				plan::NkPlanRect r;
				r.x0 = vert ? p0 : m.de;
				r.x1 = vert ? p1 : m.a;
				r.y0 = vert ? m.de : p0;
				r.y1 = vert ? m.a : p1;
				bool free = true;
				for (nk_size j = 0; j < n.rooms.Size() && free; ++j)
					for (nk_size l = 0; l < n.rooms[j].rects.Size() && free; ++l)
						free = !Chevauchent(r, n.rooms[j].rects[l]);
				if (!free)
					continue;
				if (!NkPlanAppAddRoom(e, r.x0, r.y0, r.x1, r.y1))
					return false; // la porte a dit pourquoi (un côté de moins de 0,50 m)
				e.message = NkString("Mur doublé à ") + Meters(distance) + " m. " + e.message;
				return true;
			}
			e.message = NkString("Refusé : pas de place à ") + Meters(distance) + " m, d'aucun côté de ce mur.";
			return false;
		}

		bool NkPlanAppFillEmpty(NkPlanAppState &e, nk_int64 x, nk_int64 y) {
			if (MutationApp("double_clic_debranche") || !NkPlanAppLevel(e))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			// le mur le plus proche dans chaque direction : ouest, est, sud, nord
			nk_int64 bound[4] = {0, 0, 0, 0};
			bool found[4] = {false, false, false, false};
			auto Keep = [&](nk_int32 q, nk_int64 v, bool larger) {
				if (!found[q] || (larger ? v > bound[q] : v < bound[q]))
					bound[q] = v;
				found[q] = true;
			};
			for (nk_size j = 0; j < n.rooms.Size(); ++j)
				for (nk_size l = 0; l < n.rooms[j].rects.Size(); ++l) {
					const plan::NkPlanRect &r = n.rooms[j].rects[l];
					if (r.y0 < y && y < r.y1) {
						if (r.x1 <= x)
							Keep(0, r.x1, true);
						if (r.x0 >= x)
							Keep(1, r.x0, false);
					}
					if (r.x0 < x && x < r.x1) {
						if (r.y1 <= y)
							Keep(2, r.y1, true);
						if (r.y0 >= y)
							Keep(3, r.y0, false);
					}
				}
			bool closed = found[0] && found[1] && found[2] && found[3];
			// chaque côté doit être un mur sur toute sa longueur (pas seulement face au point)
			for (nk_int32 q = 0; q < 4 && closed; ++q) {
				const bool vert = q < 2;
				const nk_int64 de = vert ? bound[2] : bound[0], a = vert ? bound[3] : bound[1];
				NkPlanAppWall m;
				closed = NkPlanAppExtendWall(n, vert ? plan::NkPlanOrientation::NK_PlanOrientation_V : plan::NkPlanOrientation::NK_PlanOrientation_H, bound[q], de, a, m) && m.de <= de && m.a >= a;
			}
			if (!closed) {
				e.message = NkString("Aucune zone fermée par des murs à cet endroit.");
				return false;
			}
			return NkPlanAppAddRoom(e, bound[0], bound[2], bound[1], bound[3]);
		}

		bool NkPlanAppRemoveRoom(NkPlanAppState &e, nk_size index) {
			if (MutationApp("pieces_debranchees") || !NkPlanAppLevel(e))
				return false;
			const plan::NkPlanLevel &n = *NkPlanAppLevel(e);
			if (index >= n.rooms.Size())
				return false;
			const NkString id = n.rooms[index].id, name = n.rooms[index].name;
			for (nk_size j = 0; j < n.rooms.Size(); ++j)
				if (j != index && n.rooms[j].bedroom == id) {
					e.message = NkString("Refusé : « ") + n.rooms[j].name + " » dépend de « " + name + " » (à retirer d'abord).";
					return false;
				}
			plan::NkPlanLevel m = n; // une copie : le document ne change que si tout est fait
			nk_int32 doors = 0, windows = 0;
			for (nk_size i = m.doors.Size(); i-- > 0;)
				if (m.doors[i].a == id || m.doors[i].b == id) {
					m.doors.Erase(m.doors.Begin() + i);
					++doors;
				}
			for (nk_size i = m.windows.Size(); i-- > 0;)
				if (m.windows[i].room == id) {
					m.windows.Erase(m.windows.Begin() + i);
					++windows;
				}
			for (nk_size i = m.solidWalls.Size(); i-- > 0;)
				if (m.solidWalls[i].room == id)
					m.solidWalls.Erase(m.solidWalls.Begin() + i);
			for (nk_size i = m.noWallPairs.Size(); i-- > 0;)
				if (m.noWallPairs[i].a == id || m.noWallPairs[i].b == id)
					m.noWallPairs.Erase(m.noWallPairs.Begin() + i);
			for (nk_size i = m.lowWalls.Size(); i-- > 0;)
				if (m.lowWalls[i].a == id || m.lowWalls[i].b == id)
					m.lowWalls.Erase(m.lowWalls.Begin() + i);
			// (26/12, lot 6) une hauteur dont plus aucune pièce ne porte le mur s'en va
			for (nk_size i = m.wallHeights.Size(); i-- > 0;) {
				bool door = false;
				for (nk_size j = 0; j < m.rooms.Size() && !door; ++j)
					door = m.rooms[j].id != id && OnEdge(m.rooms[j], m.wallHeights[i]);
				if (!door)
					m.wallHeights.Erase(m.wallHeights.Begin() + i);
			}
			m.rooms.Erase(m.rooms.Begin() + index);
			Memoriser(e);
			*ShownLevel(e) = m;
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + name + " » retirée (" + NkString::Format("%d porte%s, %d fenêtre%s", static_cast<int>(doors), doors > 1 ? "s" : "",
																				 static_cast<int>(windows), windows > 1 ? "s" : "") +
						" avec elle).";
			return true;
		}

		// ── (26/12, lot 7) LA COPIE D'UN NIVEAU ─────────────────────────────────────────────────────────────────────────
		namespace {
			/// Les genres de forme posés par leur centre (cx, cy), et ceux posés par un rectangle (les toits).
			bool ByCenter(plan::NkPlanShapeKind g) {
				return g == plan::NkPlanShapeKind::NK_PlanShapeKind_Round_Hall || g == plan::NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall || g == plan::NkPlanShapeKind::NK_PlanShapeKind_Column ||
					   g == plan::NkPlanShapeKind::NK_PlanShapeKind_Dome || g == plan::NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair;
			}
			bool ParRectangle(plan::NkPlanShapeKind g) {
				return g == plan::NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof || g == plan::NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof ||
					   g == plan::NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof;
			}
			/// Décale tout ce qui se place sur le plan d'un niveau de (dx, dy) unités. Les ouvertures des murs courbes se
			/// placent par l'angle ou par le côté de leur forme : elles suivent leur forme sans rien changer.
			void TranslateLevel(plan::NkPlanLevel &n, nk_int64 dx, nk_int64 dy) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					plan::NkPlanRoom &q = n.rooms[i];
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						q.rects[k].x0 += dx, q.rects[k].x1 += dx;
						q.rects[k].y0 += dy, q.rects[k].y1 += dy;
					}
					if (q.hasLabel)
						q.label.x += dx, q.label.y += dy;
				}
				for (nk_size i = 0; i < n.solidWalls.Size(); ++i)
					n.solidWalls[i].pos += n.solidWalls[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dx : dy;
				for (nk_size i = 0; i < n.doors.Size(); ++i) {
					const bool v = n.doors[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					n.doors[i].pos += v ? dx : dy;
					n.doors[i].center += v ? dy : dx;
				}
				for (nk_size i = 0; i < n.windows.Size(); ++i) {
					const bool v = n.windows[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					n.windows[i].pos += v ? dx : dy;
					n.windows[i].center += v ? dy : dx;
				}
				for (nk_size i = 0; i < n.dimensions.Size(); ++i) {
					n.dimensions[i].a.x += dx, n.dimensions[i].a.y += dy;
					n.dimensions[i].b.x += dx, n.dimensions[i].b.y += dy;
				}
				for (nk_size i = 0; i < n.wallHeights.Size(); ++i) {
					plan::NkPlanWallHeight &m = n.wallHeights[i];
					const bool v = m.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					m.pos += v ? dx : dy;
					m.from += v ? dy : dx;
					m.to += v ? dy : dx;
				}
				// contre-épreuve « translation_incomplete » : les formes restent où elles étaient (le banc doit rougir)
				if (MutationApp("translation_incomplete"))
					return;
				for (nk_size i = 0; i < n.shapes.Size(); ++i) {
					plan::NkPlanShape &f = n.shapes[i];
					for (nk_size k = 0; k < f.points.Size(); ++k)
						f.points[k].x += dx, f.points[k].y += dy;
					if (ByCenter(f.kind))
						f.cx += dx, f.cy += dy;
					if (ParRectangle(f.kind)) {
						f.rect.x0 += dx, f.rect.x1 += dx;
						f.rect.y0 += dy, f.rect.y1 += dy;
					}
				}
			}
			/// Un identifiant de niveau libre dans TOUT le document : « <base>_2 », « <base>_3 »...
			NkString FreeLevel(const plan::NkPlanDocument &d, const NkString &base) {
				for (nk_int32 k = 2;; ++k) {
					const NkString id = base + NkString::Format("_%d", static_cast<int>(k));
					bool taken = false;
					for (nk_size b = 0; b < d.buildings.Size() && !taken; ++b)
						for (nk_size n = 0; n < d.buildings[b].levels.Size() && !taken; ++n)
							taken = d.buildings[b].levels[n].id == id;
					if (!taken)
						return id;
				}
			}
			NkString FreeBuilding(const plan::NkPlanDocument &d, const NkString &base) {
				for (nk_int32 k = 2;; ++k) {
					const NkString id = base + NkString::Format("_%d", static_cast<int>(k));
					bool taken = false;
					for (nk_size b = 0; b < d.buildings.Size() && !taken; ++b)
						taken = d.buildings[b].id == id;
					if (!taken)
						return id;
				}
			}
			void Extend(plan::NkPlanRect &r, bool &un, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
				if (!un) {
					r.x0 = x0, r.y0 = y0, r.x1 = x1, r.y1 = y1;
					un = true;
					return;
				}
				r.x0 = x0 < r.x0 ? x0 : r.x0;
				r.y0 = y0 < r.y0 ? y0 : r.y0;
				r.x1 = x1 > r.x1 ? x1 : r.x1;
				r.y1 = y1 > r.y1 ? y1 : r.y1;
			}
			/// Le niveau le plus haut d'un bâtiment (le plus grand z + h), -1 s'il n'en a pas.
			nk_int32 HighestLevel(const plan::NkPlanBuilding &b) {
				nk_int32 rank = -1;
				for (nk_size i = 0; i < b.levels.Size(); ++i)
					if (rank < 0 || b.levels[i].z + b.levels[i].h > b.levels[static_cast<nk_size>(rank)].z + b.levels[static_cast<nk_size>(rank)].h)
						rank = static_cast<nk_int32>(i);
				return rank;
			}
		} // namespace

		bool NkPlanAppLevelBox(const plan::NkPlanLevel &n, plan::NkPlanRect &r) {
			bool un = false;
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				for (nk_size k = 0; k < n.rooms[i].rects.Size(); ++k) {
					const plan::NkPlanRect &q = n.rooms[i].rects[k];
					Extend(r, un, q.x0, q.y0, q.x1, q.y1);
				}
			for (nk_size i = 0; i < n.shapes.Size(); ++i) {
				const plan::NkPlanShape &f = n.shapes[i];
				for (nk_size k = 0; k < f.points.Size(); ++k)
					Extend(r, un, f.points[k].x, f.points[k].y, f.points[k].x, f.points[k].y);
				if (ByCenter(f.kind)) {
					const nk_int64 radius = f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair ? f.r2 : f.r;
					Extend(r, un, f.cx - radius, f.cy - radius, f.cx + radius, f.cy + radius);
				}
				if (ParRectangle(f.kind))
					Extend(r, un, f.rect.x0 - f.overhang, f.rect.y0 - f.overhang, f.rect.x1 + f.overhang, f.rect.y1 + f.overhang);
			}
			return un;
		}

		void NkPlanAppNewOffset(const NkPlanAppState &e, nk_size bldg, nk_size lvl, nk_int64 &dx, nk_int64 &dy) {
			dx = dy = 0;
			if (bldg >= e.doc.buildings.Size() || lvl >= e.doc.buildings[bldg].levels.Size())
				return;
			plan::NkPlanRect source, all, r;
			if (!NkPlanAppLevelBox(e.doc.buildings[bldg].levels[lvl], source))
				return;
			bool un = false;
			for (nk_size b = 0; b < e.doc.buildings.Size(); ++b)
				for (nk_size n = 0; n < e.doc.buildings[b].levels.Size(); ++n)
					if (NkPlanAppLevelBox(e.doc.buildings[b].levels[n], r))
						Extend(all, un, r.x0, r.y0, r.x1, r.y1);
			dx = all.x1 + 30000 - source.x0; // 3 m après le bord est de tout ce qui est bâti
		}

		bool NkPlanAppOffsetOn(const NkPlanAppState &e, nk_size bldg, nk_size lvl, nk_size dest, nk_int64 &dx, nk_int64 &dy) {
			dx = dy = 0;
			if (bldg >= e.doc.buildings.Size() || lvl >= e.doc.buildings[bldg].levels.Size() || dest >= e.doc.buildings.Size())
				return false;
			const nk_int32 top = HighestLevel(e.doc.buildings[dest]);
			plan::NkPlanRect source, target;
			if (top < 0 || !NkPlanAppLevelBox(e.doc.buildings[bldg].levels[lvl], source) ||
				!NkPlanAppLevelBox(e.doc.buildings[dest].levels[static_cast<nk_size>(top)], target))
				return false;
			dx = target.x0 - source.x0;
			dy = target.y0 - source.y0;
			return true;
		}

		bool NkPlanAppDuplicateLevel(NkPlanAppState &e, nk_size bldg, nk_size lvl, nk_size dest, nk_int64 dx, nk_int64 dy) {
			if (MutationApp("duplication_debranchee"))
				return false;
			const nk_size count = e.doc.buildings.Size();
			if (bldg >= count || lvl >= e.doc.buildings[bldg].levels.Size() || dest > count || (dest == bldg && (dx != 0 || dy != 0)))
				return false;
			const plan::NkPlanBuilding &src = e.doc.buildings[bldg];
			plan::NkPlanLevel copy = src.levels[lvl]; // tout le niveau, par valeur : les deux vivront à part
			const NkString nameSource = copy.name;
			copy.id = FreeLevel(e.doc, copy.id);
			copy.name = copy.name + " (copie)";
			copy.shortName = copy.shortName + " (c)";
			// contre-épreuve « copie_sans_hauteurs » : les hauteurs des murs restent sur la source (le banc doit rougir)
			if (MutationApp("copie_sans_hauteurs"))
				copy.wallHeights.Clear();
			if (dx != 0 || dy != 0)
				TranslateLevel(copy, dx, dy);
			// tout ce qui se lit dans le bâtiment copié, AVANT que le document ne change (ses vecteurs peuvent bouger)
			const nk_int64 z = src.levels[lvl].z, h = src.levels[lvl].h;
			nk_int64 floor = z;
			for (nk_size i = 0; i < src.levels.Size(); ++i)
				floor = src.levels[i].z < floor ? src.levels[i].z : floor;
			plan::NkPlanBuilding newLevel;
			if (dest == count) {
				newLevel.id = FreeBuilding(e.doc, src.id);
				newLevel.name = src.name + " (copie)";
				newLevel.hasFootprint = src.hasFootprint;
				newLevel.footprint = src.footprint;
				if (newLevel.hasFootprint) {
					newLevel.footprint.x0 += dx, newLevel.footprint.x1 += dx;
					newLevel.footprint.y0 += dy, newLevel.footprint.y1 += dy;
				}
			}
			Memoriser(e);
			if (dest == bldg) {
				plan::NkPlanBuilding &b = e.doc.buildings[bldg];
				// les niveaux du dessus montent d'une hauteur d'étage (contre-épreuve « niveaux_non_decales » : ils restent,
				// et la copie les recouvre)
				if (!MutationApp("niveaux_non_decales"))
					for (nk_size i = 0; i < b.levels.Size(); ++i)
						if (b.levels[i].z > z)
							b.levels[i].z += h;
				copy.z = z + h;
				b.levels.Insert(b.levels.Begin() + (lvl + 1), copy);
				e.building = static_cast<nk_int32>(bldg);
				e.level = static_cast<nk_int32>(lvl + 1);
				e.message = NkString("« ") + nameSource + " » copié au-dessus (sol à " + Meters(copy.z) + " m) : « " + copy.name + " ».";
			} else if (dest < count) {
				plan::NkPlanBuilding &b = e.doc.buildings[dest];
				const nk_int32 top = HighestLevel(b);
				copy.z = top < 0 ? z : b.levels[static_cast<nk_size>(top)].z + b.levels[static_cast<nk_size>(top)].h;
				b.levels.Insert(b.levels.Begin() + (top < 0 ? 0 : static_cast<nk_size>(top) + 1), copy);
				e.building = static_cast<nk_int32>(dest);
				e.level = top < 0 ? 0 : top + 1;
				e.message = NkString("« ") + nameSource + " » copié sur « " + b.name + " » (sol à " + Meters(copy.z) + " m, décalé de " + SignedMeters(dx) +
							" m en x et " + SignedMeters(dy) + " m en y).";
			} else {
				copy.z = floor;
				newLevel.levels.PushBack(copy);
				e.doc.buildings.PushBack(newLevel);
				e.building = static_cast<nk_int32>(count);
				e.level = 0;
				e.message = NkString("« ") + nameSource + " » copié dans un bâtiment neuf, « " + newLevel.name + " » (décalé de " + SignedMeters(dx) +
							" m en x et " + SignedMeters(dy) + " m en y).";
				// le décalage par défaut va au-delà de tout ce qui est bâti : il peut sortir du terrain, on le dit
				plan::NkPlanRect r;
				if (e.doc.hasTerrain && NkPlanAppLevelBox(copy, r) && (r.x0 < 0 || r.y0 < 0 || r.x1 > e.doc.terrain.width || r.y1 > e.doc.terrain.depth))
					e.message += " Il sort du terrain : taper un autre décalage au panneau, puis recopier.";
			}
			e.mass = false;
			e.modified = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		void NkPlanAppReconstruire(NkPlanAppState &e) {
			e.model = plan::NkPlanModel();
			plan::NkPlanBuildModel(e.doc, e.model);
			plan::NkPlanFootprints(e.doc, e.emprises, e.totalFootprint, e.ces);
			NkVector<plan::NkPlanDeviation> gaps;
			e.rules = NkString();
			plan::NkPlanCheckRooms(e.doc, gaps, e.rules);
			e.rulesOk = gaps.Empty();
			e.volumeBoxes = 0.0;
			e.volumeAcrotere = 0.0;
			for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
				const plan::NkPlanBox &b = e.model.boxes[i];
				const double v = VolumeBox(b);
				e.volumeBoxes += v;
				const nk_size o = static_cast<nk_size>(b.object);
				if (o < e.model.objects.Size() && Contains(e.model.objects[o], "acrotere"))
					e.volumeAcrotere += v;
			}
			e.solides = static_cast<nk_int32>(e.model.solids.Size());
			// le niveau montré reste dans le document
			if (e.building < 0 || static_cast<nk_size>(e.building) >= e.doc.buildings.Size())
				e.building = 0, e.level = 0;
			if (static_cast<nk_size>(e.building) < e.doc.buildings.Size() &&
				(e.level < 0 || static_cast<nk_size>(e.level) >= e.doc.buildings[static_cast<nk_size>(e.building)].levels.Size()))
				e.level = 0;
			if (!e.doc.hasTerrain)
				e.mass = false;
			++e.revision;
		}

		bool NkPlanAppOpen(NkPlanAppState &e, const char *path) {
			plan::NkPlanDocument d;
			plan::NkPlanError err;
			if (!path || !*path || !plan::NkPlanReadFile(path, d, err)) {
				e.message = NkString("Refusé : ") + (path ? path : "") + (err.line > 0 ? NkString::Format(" (ligne %d) ", err.line) : NkString(" ")) + err.message;
				return false;
			}
			e.doc = d;
			e.path = path;
			e.open = true;
			e.modified = false;
			e.annulations.Clear(); // (24/12) on n'annule pas vers un autre fichier
			e.wallDrag = false;
			e.hover = NkPlanAppWall();
			e.saisi = NkPlanAppWall();
			e.roomDrag = false; // (24/12, lot 2) plus rien n'est tenu dans un autre fichier
			e.heightDrag = false; // (26/12) ni la poignée du volume
			e.deltaHeight = 0;
			e.push = false; // (26/12) ni une face poussée
			e.pushDelta = 0;
			e.pushInput = NkString();
			e.hoveredFace = NkPlanAppFace();
			e.heldFace = NkPlanAppFace();
			e.deltaPX = e.deltaPY = 0;
			e.hoveredOpening = NkPlanAppOpening();
			e.typedOffset = false; // (26/12, lot 7) le décalage d'une copie reprend sa valeur par défaut
			e.traceWall = false;		// (26/12, lot 8) ni un rectangle tracé sur un mur
			e.aimedWall = false;
			e.elev = NkPlanAppElevation(); // (27/12, lot 10) ni la vue de face d'un mur de l'autre fichier
			e.building = 0;
			e.level = 0;
			e.mass = false;
			e.distance = 0.f; // la caméra se recadre sur le nouveau volume
			e.zoom2D = 1.f;
			e.panX = e.panY = 0.f;
			NkPlanAppReconstruire(e);
			e.message = NkString("Ouvert : ") + path;
			return true;
		}

		bool NkPlanAppSave(NkPlanAppState &e, const char *path) {
			if (!e.open || !path || !*path || NkPlanAppSaveUnplugged())
				return false;
			if (!plan::NkPlanWriteFile(path, e.doc)) {
				e.message = NkString("Écriture impossible : ") + path;
				return false;
			}
			e.path = path;
			e.modified = false;
			e.message = NkString("Enregistré : ") + path;
			return true;
		}

		bool NkPlanAppSetLevelHeight(NkPlanAppState &e, nk_size bldg, nk_size lvl, nk_int64 h) {
			if (NkPlanAppSettingUnplugged() || bldg >= e.doc.buildings.Size() || lvl >= e.doc.buildings[bldg].levels.Size())
				return false;
			if (h < 20000 || h > 80000)
				return false;
			plan::NkPlanBuilding &b = e.doc.buildings[bldg];
			const nk_int64 old = b.levels[lvl].h, z = b.levels[lvl].z, delta = h - old;
			if (delta == 0)
				return true;
			Memoriser(e);
			b.levels[lvl].h = h;
			for (nk_size i = 0; i < b.levels.Size(); ++i)
				if (i != lvl && b.levels[i].z > z)
					b.levels[i].z += delta;
			e.modified = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppSetParapet(NkPlanAppState &e, bool rule, nk_int64 h) {
			if (NkPlanAppSettingUnplugged() || h < 0 || h > 30000)
				return false;
			if (e.doc.hasParapet == rule && (!rule || e.doc.parapetHeight == h))
				return true;
			Memoriser(e);
			e.doc.hasParapet = rule;
			e.doc.parapetHeight = rule ? h : 0;
			if (rule)
				Version3(e.doc);
			e.modified = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppSetStreetSide(NkPlanAppState &e, const char *dimension) {
			if (NkPlanAppSettingUnplugged() || !e.doc.hasTerrain || !dimension)
				return false;
			const NkString c(dimension);
			if (!(c == "sud" || c == "nord" || c == "est" || c == "ouest"))
				return false;
			plan::NkPlanTerrain &t = e.doc.terrain;
			const NkString before = t.streetSide.Empty() ? NkString("sud") : t.streetSide;
			if (before == c)
				return true;
			Memoriser(e);
			// « sud » par défaut s'écrit sans rien ; un autre côté passe le document en version 3. Un segment de rue qui
			// ne tiendrait plus sur la nouvelle limite est retiré (la rue longe alors toute la limite).
			t.streetSide = c == "sud" ? NkString() : c;
			const nk_int64 length = (c == "sud" || c == "nord") ? t.width : t.depth;
			if (t.hasStreetSegment && t.streetTo > length)
				t.hasStreetSegment = false, t.streetFrom = 0, t.streetTo = 0;
			if (!t.streetSide.Empty() || t.hasStreetSegment)
				Version3(e.doc);
			e.modified = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		const plan::NkPlanLevel *NkPlanAppLevel(const NkPlanAppState &e) {
			if (e.building < 0 || static_cast<nk_size>(e.building) >= e.doc.buildings.Size())
				return nullptr;
			const plan::NkPlanBuilding &b = e.doc.buildings[static_cast<nk_size>(e.building)];
			if (e.level < 0 || static_cast<nk_size>(e.level) >= b.levels.Size())
				return nullptr;
			return &b.levels[static_cast<nk_size>(e.level)];
		}

		nk_int32 NkPlanAppLevelRank(const NkPlanAppState &e) {
			if (!NkPlanAppLevel(e))
				return -1;
			nk_int32 rank = 0;
			for (nk_int32 ib = 0; ib < e.building; ++ib)
				rank += static_cast<nk_int32>(e.doc.buildings[static_cast<nk_size>(ib)].levels.Size());
			return rank + e.level;
		}

		// ── (26/12) LE POUSSER-TIRER ──────────────────────────────────────────────────────────────────────────────────
		bool NkPlanAppPushUnplugged() {
			return MutationApp("pousser_debranche");
		}

		bool NkPlanAppSnappingUnplugged() {
			return MutationApp("accrochage_debranche");
		}

		bool NkPlanAppGuidesUnplugged() {
			return MutationApp("guides_debranches");
		}

		bool NkPlanAppInputIgnored() {
			return MutationApp("saisie_ignoree");
		}

		bool NkPlanAppTraceInputIgnored() {
			return MutationApp("saisie_trace_ignoree");
		}

		bool NkPlanAppUpdateIgnored() {
			return MutationApp("maj_ignoree");
		}

		bool NkPlanAppLabelOnDimension() {
			return MutationApp("etiquette_sur_cote");
		}

		namespace {
			/// Le premier contact d'un rayon avec une boîte (mètres) : t, l'axe et le signe de la face touchée. Faux sinon.
			bool BoxRadius(const float32 o[3], const float32 d[3], const float32 b0[3], const float32 b1[3], float32 &t, nk_int32 &axis, nk_int32 &signe) {
				float32 tmin = -1e30f, tmax = 1e30f;
				nk_int32 minAxis = -1, signeMin = 1;
				for (nk_int32 k = 0; k < 3; ++k) {
					if (d[k] > -1e-7f && d[k] < 1e-7f) {
						if (o[k] < b0[k] || o[k] > b1[k])
							return false;
						continue;
					}
					float32 t0 = (b0[k] - o[k]) / d[k], t1 = (b1[k] - o[k]) / d[k];
					nk_int32 s = -1; // la face d'entrée : celle des petites coordonnées si le rayon va vers les grandes
					if (t0 > t1) {
						const float32 w = t0;
						t0 = t1;
						t1 = w;
						s = 1;
					}
					if (t0 > tmin) {
						tmin = t0;
						minAxis = k;
						signeMin = s;
					}
					tmax = t1 < tmax ? t1 : tmax;
					if (tmin > tmax)
						return false;
				}
				if (minAxis < 0 || tmin <= 0.f)
					return false;
				t = tmin;
				axis = minAxis;
				signe = signeMin;
				return true;
			}

			/// Les quatre coins de la face (axe, signe) d'une boîte (mètres).
			void FaceCorners(const float32 b0[3], const float32 b1[3], nk_int32 axis, nk_int32 signe, float32 c[12]) {
				const nk_int32 u = (axis + 1) % 3, v = (axis + 2) % 3;
				const float32 fixed = signe > 0 ? b1[axis] : b0[axis];
				const float32 us[4] = {b0[u], b1[u], b1[u], b0[u]}, vs[4] = {b0[v], b0[v], b1[v], b1[v]};
				for (nk_int32 q = 0; q < 4; ++q) {
					c[q * 3 + axis] = fixed;
					c[q * 3 + u] = us[q];
					c[q * 3 + v] = vs[q];
				}
			}
		} // namespace

		NkPlanAppFace NkPlanAppFaceUnderRay(const NkPlanAppState &e, const float32 o[3], const float32 d[3]) {
			NkPlanAppFace f;
			const float32 k = 1.f / 20000.f; // demi-unités -> mètres
			float32 best = 1e30f;
			nk_size chosen = 0;
			bool key = false;
			nk_int32 axis = 0, signe = 1;
			for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
				const plan::NkPlanBox &b = e.model.boxes[i];
				const float32 b0[3] = {static_cast<float32>(b.x0) * k, static_cast<float32>(b.y0) * k, static_cast<float32>(b.z0) * k};
				const float32 b1[3] = {static_cast<float32>(b.x1) * k, static_cast<float32>(b.y1) * k, static_cast<float32>(b.z1) * k};
				float32 t = 0.f;
				nk_int32 a = 0, s = 1;
				if (BoxRadius(o, d, b0, b1, t, a, s) && t < best) {
					best = t;
					chosen = i;
					axis = a;
					signe = s;
					key = true;
				}
			}
			if (!key)
				return f;
			const plan::NkPlanBox &b = e.model.boxes[chosen];
			const float32 b0[3] = {static_cast<float32>(b.x0) * k, static_cast<float32>(b.y0) * k, static_cast<float32>(b.z0) * k};
			const float32 b1[3] = {static_cast<float32>(b.x1) * k, static_cast<float32>(b.y1) * k, static_cast<float32>(b.z1) * k};
			f.axis = axis;
			f.signe = signe;
			FaceCorners(b0, b1, axis, signe, f.corners);
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n || b.level != NkPlanAppLevelRank(e)) {
				f.reason = "Cette face est d'un autre niveau : choisis-le d'abord.";
				return f;
			}
			// en unités du plan (0,1 mm) : les boîtes sont en demi-unités
			const nk_int64 bx0 = b.x0 / 2, bx1 = b.x1 / 2, by0 = b.y0 / 2, by1 = b.y1 / 2, bz0 = b.z0 / 2, bz1 = b.z1 / 2;
			using G = plan::NkPlanBoxKind;
			// (26/12, lot 6) le haut d'un mur à hauteur particulière se tire (sinon le haut d'un mur reste le plafond)
			if (axis == 2 && signe > 0 && (b.kind == G::NK_PlanBoxKind_Wall || b.kind == G::NK_PlanBoxKind_Low_Wall || b.kind == G::NK_PlanBoxKind_Around_Opening)) {
				for (nk_size i = 0; i < n->wallHeights.Size(); ++i) {
					const plan::NkPlanWallHeight &p = n->wallHeights[i];
					const bool vert = p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const nk_int64 travers = vert ? (bx0 + bx1) / 2 : (by0 + by1) / 2, long_ = vert ? (by0 + by1) / 2 : (bx0 + bx1) / 2;
					if (bz1 - n->z == p.h && travers > p.pos - 3000 && travers < p.pos + 3000 && long_ >= p.from && long_ <= p.to) {
						f.kind = NkPlanAppFaceKind::NK_PlanAppFace_WallTop;
						f.wall.found = true;
						f.wall.orientation = p.orientation;
						f.wall.pos = p.pos;
						f.wall.de = p.from;
						f.wall.a = p.to;
						return f;
					}
				}
			}
			if (b.kind == G::NK_PlanBoxKind_Joinery || b.kind == G::NK_PlanBoxKind_Glazing) {
				// une ouverture : son mur suit le grand côté de la boîte
				const bool v = (bx1 - bx0) < (by1 - by0); // un mur vertical (le long de y) : la boîte est mince en x
				const plan::NkPlanOrientation orientation = v ? plan::NkPlanOrientation::NK_PlanOrientation_V : plan::NkPlanOrientation::NK_PlanOrientation_H;
				const nk_int64 travers = v ? (bx0 + bx1) / 2 : (by0 + by1) / 2, long_ = v ? (by0 + by1) / 2 : (bx0 + bx1) / 2;
				const nk_int64 tolerance = 6000; // l'épaisseur d'un mur, largement
				for (nk_int32 type = 0; type < 2 && !f.opening.found; ++type)
					for (nk_size j = 0; j < (type == 0 ? n->doors.Size() : n->windows.Size()); ++j) {
						const plan::NkPlanOrientation s = type == 0 ? n->doors[j].orientation : n->windows[j].orientation;
						const nk_int64 pos = type == 0 ? n->doors[j].pos : n->windows[j].pos, ce = type == 0 ? n->doors[j].center : n->windows[j].center;
						const nk_int64 la = type == 0 ? n->doors[j].width : n->windows[j].width;
						if (s != orientation || travers < pos - tolerance || travers > pos + tolerance || long_ < ce - la / 2 - 1000 || long_ > ce + la / 2 + 1000)
							continue;
						f.opening.found = true;
						f.opening.door = type == 0;
						f.opening.index = j;
						f.dimension = long_ >= ce ? 1 : -1;
						const nk_int64 gap = long_ - ce;
						if ((gap < 0 ? -gap : gap) < la / 4) // une boîte au milieu (vitrage, traverse) : le côté de la face
							f.dimension = signe;
					}
				if (!f.opening.found) {
					f.reason = "Cette ouverture n'a pas été retrouvée dans le plan.";
					return f;
				}
				const nk_int32 longAxis = v ? 1 : 0;
				if (axis == longAxis)
					f.kind = NkPlanAppFaceKind::NK_PlanAppFace_OpeningSide;
				else if (axis == 2) {
					const bool top = (bz0 + bz1) / 2 > n->z + (f.opening.door ? plan::NK_PLAN_DOOR_HEIGHT / 2 : n->windows[f.opening.index].sill + n->windows[f.opening.index].height / 2);
					f.kind = top ? NkPlanAppFaceKind::NK_PlanAppFace_OpeningTop : NkPlanAppFaceKind::NK_PlanAppFace_OpeningBottom;
				} else {
					// (26/12) la FACE de l'ouverture (celle qu'on voit) : le bord le plus proche du point visé, gauche ou droite (la
					// largeur), haut ou bas (la hauteur, l'allège) ; la face se pousse alors comme ce bord, dans le plan du mur.
					// Avant (banc 22) : « La face d'une ouverture se règle par ses bords », et les bords (minces) n'étaient
					// presque jamais visés.
					const float32 pu = v ? o[1] + d[1] * best : o[0] + d[0] * best, pz = o[2] + d[2] * best;
					const plan::NkPlanWindow *fe = f.opening.door ? nullptr : &n->windows[f.opening.index];
					const nk_int64 ce = f.opening.door ? n->doors[f.opening.index].center : fe->center;
					const nk_int64 la = f.opening.door ? n->doors[f.opening.index].width : fe->width;
					const float32 u0 = static_cast<float32>(ce - la / 2) / 10000.f, u1 = static_cast<float32>(ce + la / 2) / 10000.f;
					const float32 z0 = static_cast<float32>(n->z + (fe ? fe->sill : 0)) / 10000.f;
					const float32 z1 = static_cast<float32>(n->z + (fe ? fe->sill + fe->height : plan::NK_PLAN_DOOR_HEIGHT)) / 10000.f;
					const float32 dg = pu - u0, dd = u1 - pu, dbas = pz - z0, dhaut = z1 - pz;
					float32 mini = dg;
					nk_int32 edge = 0; // 0 gauche, 1 droite, 2 bas, 3 haut
					if (dd < mini) {
						mini = dd;
						edge = 1;
					}
					if (dbas < mini) {
						mini = dbas;
						edge = 2;
					}
					if (dhaut < mini)
						edge = 3;
					const float32 plan0 = signe > 0 ? b1[axis] : b0[axis], e2 = 0.03f;
					const nk_int32 to = v ? 1 : 0, an = v ? 0 : 1;
					float32 cu0 = u0, cu1 = u1, cz0 = z0, cz1 = z1;
					if (edge < 2) {
						f.kind = NkPlanAppFaceKind::NK_PlanAppFace_OpeningSide;
						f.axis = to;
						f.signe = edge == 1 ? 1 : -1;
						f.dimension = f.signe;
						cu0 = (edge == 1 ? u1 : u0) - e2;
						cu1 = (edge == 1 ? u1 : u0) + e2;
					} else {
						f.kind = edge == 3 ? NkPlanAppFaceKind::NK_PlanAppFace_OpeningTop : NkPlanAppFaceKind::NK_PlanAppFace_OpeningBottom;
						f.axis = 2;
						f.signe = edge == 3 ? 1 : -1;
						cz0 = (edge == 3 ? z1 : z0) - e2;
						cz1 = (edge == 3 ? z1 : z0) + e2;
					}
					const float32 us[4] = {cu0, cu1, cu1, cu0}, zs[4] = {cz0, cz0, cz1, cz1};
					for (nk_int32 q = 0; q < 4; ++q) {
						f.corners[q * 3 + an] = plan0;
						f.corners[q * 3 + to] = us[q];
						f.corners[q * 3 + 2] = zs[q];
					}
				}
				return f;
			}
			if (axis == 2) {
				// le haut d'un mur ou un plafond : le plafond ; le bas d'un mur ou un sol : le sol. Le dessus ou le dessous
				// d'un linteau ou d'une allège (autour d'une ouverture) n'est ni l'un ni l'autre : on pousse la menuiserie.
				if (b.kind == G::NK_PlanBoxKind_Around_Opening) {
					f.reason = "Pour changer une ouverture, pousse le bord de sa menuiserie.";
				} else if (b.kind == G::NK_PlanBoxKind_Wall || b.kind == G::NK_PlanBoxKind_Ceiling || b.kind == G::NK_PlanBoxKind_Floor) {
					const bool ceiling = b.kind == G::NK_PlanBoxKind_Ceiling || (b.kind != G::NK_PlanBoxKind_Floor && signe > 0);
					f.kind = ceiling ? NkPlanAppFaceKind::NK_PlanAppFace_Ceiling : NkPlanAppFaceKind::NK_PlanAppFace_Floor;
				} else
					f.reason = "Cette face ne se pousse pas (toiture, marche, mobilier).";
				return f;
			}
			if (b.kind == G::NK_PlanBoxKind_Wall || b.kind == G::NK_PlanBoxKind_Around_Opening) {
				// le côté d'un mur : le bord de pièce qui court dans l'épaisseur de la boîte
				const bool v = axis == 0;
				const plan::NkPlanOrientation orientation = v ? plan::NkPlanOrientation::NK_PlanOrientation_V : plan::NkPlanOrientation::NK_PlanOrientation_H;
				const nk_int64 lo = v ? bx0 : by0, hi = v ? bx1 : by1, de = v ? by0 : bx0, a = v ? by1 : bx1;
				nk_int64 pos = 0;
				bool found = false;
				for (nk_size i = 0; i < n->rooms.Size() && !found; ++i)
					for (nk_size r = 0; r < n->rooms[i].rects.Size() && !found; ++r) {
						const plan::NkPlanRect &q = n->rooms[i].rects[r];
						const nk_int64 bords[2] = {v ? q.x0 : q.y0, v ? q.x1 : q.y1};
						const nk_int64 r0 = v ? q.y0 : q.x0, r1 = v ? q.y1 : q.x1;
						for (nk_int32 c = 0; c < 2 && !found; ++c)
							if (bords[c] >= lo - 10 && bords[c] <= hi + 10 && r0 < a && r1 > de) {
								pos = bords[c];
								found = true;
							}
					}
				if (found && NkPlanAppExtendWall(*n, orientation, pos, de, a, f.wall))
					f.kind = NkPlanAppFaceKind::NK_PlanAppFace_Wall;
				else
					f.reason = "Ce mur n'est le bord d'aucune pièce du niveau.";
				return f;
			}
			f.reason = "Cette face ne se pousse pas (toiture, marche, mobilier).";
			return f;
		}

		bool NkPlanAppMoveFloor(NkPlanAppState &e, nk_size bldg, nk_size lvl, nk_int64 dz, NkString *reason) {
			if (NkPlanAppPushUnplugged() || bldg >= e.doc.buildings.Size() || lvl >= e.doc.buildings[bldg].levels.Size() || dz == 0)
				return false;
			plan::NkPlanBuilding &b = e.doc.buildings[bldg];
			plan::NkPlanLevel &n = b.levels[lvl];
			const nk_int64 h = n.h - dz;
			if (h < 20000 || h > 80000) {
				if (reason)
					*reason = "Refusé : un niveau fait de 2 m à 8 m de haut.";
				return false;
			}
			// le niveau du dessous : celui dont le plafond porte ce sol
			nk_size below = b.levels.Size();
			for (nk_size i = 0; i < b.levels.Size(); ++i)
				if (i != lvl && b.levels[i].z + b.levels[i].h == n.z)
					below = i;
			if (below == b.levels.Size() && n.z + dz < 0) {
				if (reason)
					*reason = "Refusé : le sol ne descend pas sous le terrain.";
				return false;
			}
			if (below < b.levels.Size() && (b.levels[below].h + dz < 20000 || b.levels[below].h + dz > 80000)) {
				if (reason)
					*reason = "Refusé : le niveau du dessous ferait moins de 2 m ou plus de 8 m.";
				return false;
			}
			Memoriser(e);
			n.z += dz;
			n.h = h;
			if (below < b.levels.Size())
				b.levels[below].h += dz;
			e.modified = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppResizeOpening(NkPlanAppState &e, const NkPlanAppOpening &o, nk_int64 center, nk_int64 width, nk_int64 sill,
											  nk_int64 height, NkString *reason) {
			const plan::NkPlanLevel *nc = NkPlanAppLevel(e);
			if (NkPlanAppPushUnplugged() || !nc || !o.found || o.index >= (o.door ? nc->doors.Size() : nc->windows.Size()))
				return false;
			auto refusal = [&](const char *t) {
				if (reason)
					*reason = t;
				return false;
			};
			if (width < 4000 || width > 40000)
				return refusal("Refusé : une ouverture fait de 0,40 m à 4 m de large.");
			const plan::NkPlanOrientation orientation = o.door ? nc->doors[o.index].orientation : nc->windows[o.index].orientation;
			const nk_int64 pos = o.door ? nc->doors[o.index].pos : nc->windows[o.index].pos;
			if (!o.door && (sill < 0 || height < 3000 || sill + height > nc->h - 1000))
				return refusal("Refusé : la fenêtre sortirait du niveau (allège, hauteur).");
			// elle reste dans son mur, à 0,10 m de ses bouts, sans toucher une autre ouverture de la même ligne
			NkPlanAppWall m;
			if (!NkPlanAppExtendWall(*nc, orientation, pos, center - width / 2, center + width / 2, m) || center - width / 2 < m.de + 1000 ||
				center + width / 2 > m.a - 1000)
				return refusal("Refusé : l'ouverture sortirait de son mur.");
			for (nk_int32 type = 0; type < 2; ++type)
				for (nk_size j = 0; j < (type == 0 ? nc->doors.Size() : nc->windows.Size()); ++j) {
					if ((type == 0) == o.door && j == o.index)
						continue;
					const plan::NkPlanOrientation s = type == 0 ? nc->doors[j].orientation : nc->windows[j].orientation;
					const nk_int64 p = type == 0 ? nc->doors[j].pos : nc->windows[j].pos, ce = type == 0 ? nc->doors[j].center : nc->windows[j].center;
					const nk_int64 la = type == 0 ? nc->doors[j].width : nc->windows[j].width;
					if (s == orientation && p == pos && ce - la / 2 < center + width / 2 && ce + la / 2 > center - width / 2)
						return refusal("Refusé : elle toucherait une autre ouverture.");
				}
			Memoriser(e);
			plan::NkPlanLevel &n = e.doc.buildings[static_cast<nk_size>(e.building)].levels[static_cast<nk_size>(e.level)];
			if (o.door) {
				n.doors[o.index].center = center;
				n.doors[o.index].width = width;
			} else {
				n.windows[o.index].center = center;
				n.windows[o.index].width = width;
				n.windows[o.index].sill = sill;
				n.windows[o.index].height = height;
			}
			e.modified = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppPush(NkPlanAppState &e, const NkPlanAppFace &f, nk_int64 delta, NkString *reason) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n || delta == 0)
				return false;
			const nk_int64 m = delta * f.signe; // le déplacement le long de l'axe de la face
			switch (f.kind) {
				case NkPlanAppFaceKind::NK_PlanAppFace_Wall:
					if (NkPlanAppPushUnplugged())
						return false;
					if (!NkPlanAppMoveWall(e, f.wall, m)) {
						if (reason)
							*reason = e.message.Empty() ? NkString("Refusé : le mur ne peut pas aller là.") : e.message;
						return false;
					}
					return true;
				case NkPlanAppFaceKind::NK_PlanAppFace_WallTop: {
					if (NkPlanAppPushUnplugged())
						return false;
					const nk_int64 h = NkPlanAppWallHeight(e, f.wall) + m;
					if (h < 2000 || h > 80000 || !NkPlanAppSetWallHeight(e, f.wall, h)) {
						if (reason)
							*reason = "Refusé : un mur fait de 0,20 m à 8 m de haut.";
						return false;
					}
					return true;
				}
				case NkPlanAppFaceKind::NK_PlanAppFace_Ceiling:
					if (NkPlanAppPushUnplugged())
						return false;
					if (!NkPlanAppSetLevelHeight(e, static_cast<nk_size>(e.building), static_cast<nk_size>(e.level), n->h + m)) {
						if (reason)
							*reason = "Refusé : un niveau fait de 2 m à 8 m de haut.";
						return false;
					}
					return true;
				case NkPlanAppFaceKind::NK_PlanAppFace_Floor:
					return NkPlanAppMoveFloor(e, static_cast<nk_size>(e.building), static_cast<nk_size>(e.level), m, reason);
				case NkPlanAppFaceKind::NK_PlanAppFace_OpeningSide:
				case NkPlanAppFaceKind::NK_PlanAppFace_OpeningTop:
				case NkPlanAppFaceKind::NK_PlanAppFace_OpeningBottom: {
					if (!f.opening.found || f.opening.index >= (f.opening.door ? n->doors.Size() : n->windows.Size()))
						return false;
					nk_int64 center = f.opening.door ? n->doors[f.opening.index].center : n->windows[f.opening.index].center;
					nk_int64 width = f.opening.door ? n->doors[f.opening.index].width : n->windows[f.opening.index].width;
					nk_int64 sill = f.opening.door ? 0 : n->windows[f.opening.index].sill;
					nk_int64 height = f.opening.door ? plan::NK_PLAN_DOOR_HEIGHT : n->windows[f.opening.index].height;
					if (f.kind == NkPlanAppFaceKind::NK_PlanAppFace_OpeningSide) {
						// le bord bouge de m le long du mur ; le bord opposé reste
						width += f.dimension * m;
						center += m / 2;
					} else if (f.opening.door) {
						if (reason)
							*reason = "Refusé : la hauteur d'une porte est fixe (2,10 m).";
						return false;
					} else if (f.kind == NkPlanAppFaceKind::NK_PlanAppFace_OpeningTop) {
						height += m;
					} else {
						sill += m;
						height -= m;
					}
					return NkPlanAppResizeOpening(e, f.opening, center, width, sill, height, reason);
				}
				default:
					if (reason)
						*reason = f.reason;
					return false;
			}
		}

	} // namespace planapp
} // namespace nkentseu
