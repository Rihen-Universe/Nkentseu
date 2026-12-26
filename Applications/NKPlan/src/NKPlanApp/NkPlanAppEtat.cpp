// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppEtat.cpp — l'état de la fenêtre NKPlan (voir l'en-tête).
// =============================================================================
#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRegles.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace planapp {

		namespace {
			/// Une boîte de la maquette, en m³ (ses côtés sont en demi-unités de 0,05 mm).
			double VolumeBoite(const plan::NkPlanBoite &b) {
				const double k = 1.0 / 20000.0;
				return static_cast<double>(b.x1 - b.x0) * k * static_cast<double>(b.y1 - b.y0) * k * static_cast<double>(b.z1 - b.z0) * k;
			}
			bool Contient(const NkString &s, const char *mot) {
				const char *p = s.CStr();
				nk_size n = 0;
				while (mot[n])
					++n;
				for (nk_size i = 0; i + n <= s.Length(); ++i) {
					nk_size k = 0;
					while (k < n && p[i + k] == mot[k])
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
			void Memoriser(NkPlanAppEtat &e) {
				if (e.annulations.Size() >= NK_PLAN_APP_ANNULATIONS_MAX)
					e.annulations.Erase(e.annulations.Begin());
				e.annulations.PushBack(e.doc);
			}
			/// (24/12) La contre-épreuve de l'application nommée (NK_PLAN_APP_MUTATION), lue une fois.
			bool MutationApp(const char *nom) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					return v != nullptr ? NkString(v) : NkString();
				}();
				return m == nom;
			}
			/// (24/12) Vrai sous la contre-épreuve « annuler_debranche » : Ctrl+Z ne fait rien.
			bool AnnulerDebranche() {
				static const bool debranche = []() {
					const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					return v != nullptr && NkString(v) == "annuler_debranche";
				}();
				return debranche;
			}
		} // namespace

		bool NkPlanAppAnnuler(NkPlanAppEtat &e) {
			if (AnnulerDebranche() || e.annulations.Empty())
				return false;
			e.doc = e.annulations[e.annulations.Size() - 1];
			e.annulations.PopBack();
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString::Format("Dernier changement annulé (%d encore possibles).", static_cast<int>(e.annulations.Size()));
			return true;
		}

		bool NkPlanAppReglageDebranche() {
			static const bool debranche = []() {
				const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
				return v != nullptr && NkString(v) == "reglage_debranche";
			}();
			return debranche;
		}

		bool NkPlanAppSourisDebranchee() {
			static const bool debranche = []() {
				const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
				return v != nullptr && NkString(v) == "souris_debranchee";
			}();
			return debranche;
		}

		bool NkPlanAppFantomeDebranche() {
			return MutationApp("fantome_debranche");
		}

		bool NkPlanAppFantomeSansPause() {
			return MutationApp("fantome_sans_pause");
		}

		bool NkPlanAppEtiquetteSurEscalier() {
			return MutationApp("etiquette_sur_escalier");
		}

		bool NkPlanAppPoigneeDebranchee() {
			return MutationApp("poignee_debranchee");
		}

		bool NkPlanAppPoigneeSansPas() {
			return MutationApp("poignee_sans_pas");
		}

		bool NkPlanAppEnregistrerDebranche() {
			static const bool debranche = []() {
				const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
				return v != nullptr && NkString(v) == "enregistrer_debranche";
			}();
			return debranche;
		}

		// ── LE MUR GLISSÉ À LA SOURIS (24/12) ─────────────────────────────────────────────────────────────
		namespace {
			/// Le bord d'un rectangle sur la ligne (sens, pos) : son étendue [r0, r1] le long de la ligne ; faux s'il n'y est pas.
			/// « cote » : 0 pour le petit bord (x0 ou y0), 1 pour le grand (x1 ou y1).
			bool BordSurLigne(const plan::NkPlanRect &r, plan::NkPlanSens sens, nk_int64 pos, int cote, nk_int64 &r0, nk_int64 &r1) {
				if (sens == plan::NkPlanSens::NK_V) {
					r0 = r.y0;
					r1 = r.y1;
					return (cote == 0 ? r.x0 : r.x1) == pos;
				}
				r0 = r.x0;
				r1 = r.x1;
				return (cote == 0 ? r.y0 : r.y1) == pos;
			}
			/// Deux étendues qui se chevauchent ou se touchent par un bout.
			bool Touche(nk_int64 r0, nk_int64 r1, nk_int64 de, nk_int64 a) {
				return r0 <= a && r1 >= de;
			}
			/// L'aire commune (non nulle) de deux rectangles.
			bool Chevauchent(const plan::NkPlanRect &p, const plan::NkPlanRect &q) {
				return p.x0 < q.x1 && q.x0 < p.x1 && p.y0 < q.y1 && q.y0 < p.y1;
			}
		} // namespace

		bool NkPlanAppEtendreMur(const plan::NkPlanNiveau &n, plan::NkPlanSens sens, nk_int64 pos, nk_int64 de, nk_int64 a, NkPlanAppMur &m) {
			m = NkPlanAppMur();
			m.sens = sens;
			m.pos = pos;
			m.de = de;
			m.a = a;
			bool grandi = true;
			while (grandi) {
				grandi = false;
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k)
						for (int cote = 0; cote < 2; ++cote) {
							nk_int64 r0 = 0, r1 = 0;
							if (!BordSurLigne(n.pieces[i].rects[k], sens, pos, cote, r0, r1) || !Touche(r0, r1, m.de, m.a))
								continue;
							m.trouve = true;
							if (r0 < m.de || r1 > m.a) {
								m.de = r0 < m.de ? r0 : m.de;
								m.a = r1 > m.a ? r1 : m.a;
								grandi = true;
							}
						}
			}
			return m.trouve;
		}

		bool NkPlanAppDeplacerMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 delta) {
			if (NkPlanAppSourisDebranchee() || !m.trouve || delta == 0 || !NkPlanAppNiveau(e))
				return false;
			const bool v = m.sens == plan::NkPlanSens::NK_V;
			plan::NkPlanNiveau n = *NkPlanAppNiveau(e); // une copie : le document ne change que si tout est accepté
			nk_int32 bords = 0, ouvertures = 0;
			struct Bouge {
					nk_size piece = 0, rect = 0;
			};
			NkVector<Bouge> bouges; // les rectangles dont un bord a bougé
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
					plan::NkPlanRect &r = n.pieces[i].rects[k];
					bool bouge = false;
					for (int cote = 0; cote < 2; ++cote) {
						nk_int64 r0 = 0, r1 = 0;
						if (!BordSurLigne(r, m.sens, m.pos, cote, r0, r1) || !Touche(r0, r1, m.de, m.a))
							continue;
						nk_int64 &c = v ? (cote == 0 ? r.x0 : r.x1) : (cote == 0 ? r.y0 : r.y1);
						c += delta;
						bouge = true;
						++bords;
					}
					if (!bouge)
						continue;
					if (r.x1 - r.x0 < NK_PLAN_APP_COTE_MIN || r.y1 - r.y0 < NK_PLAN_APP_COTE_MIN) {
						e.message = NkString("Refusé : « ") + n.pieces[i].nom + " » ferait moins de 0,50 m de côté.";
						return false;
					}
					Bouge bg;
					bg.piece = i;
					bg.rect = k;
					bouges.PushBack(bg);
				}
			if (bords == 0)
				return false;
			// aucun rectangle déplacé ne doit mordre sur une autre pièce du niveau
			for (nk_size b = 0; b < bouges.Size(); ++b) {
				const nk_size i = bouges[b].piece, k = bouges[b].rect;
				for (nk_size j = 0; j < n.pieces.Size(); ++j) {
					if (j == i)
						continue;
					for (nk_size l = 0; l < n.pieces[j].rects.Size(); ++l)
						if (Chevauchent(n.pieces[i].rects[k], n.pieces[j].rects[l])) {
							e.message = NkString("Refusé : « ") + n.pieces[i].nom + " » chevaucherait « " + n.pieces[j].nom + " ».";
							return false;
						}
				}
			}
			// les portes, fenêtres, pleins et cotes posés sur ce mur le suivent
			for (nk_size i = 0; i < n.portes.Size(); ++i) {
				plan::NkPlanPorte &p = n.portes[i];
				if (p.sens == m.sens && p.pos == m.pos && p.centre >= m.de && p.centre <= m.a) {
					p.pos += delta;
					++ouvertures;
				}
			}
			for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
				plan::NkPlanFenetre &f = n.fenetres[i];
				if (f.sens == m.sens && f.pos == m.pos && f.centre >= m.de && f.centre <= m.a) {
					f.pos += delta;
					++ouvertures;
				}
			}
			for (nk_size i = 0; i < n.pleins.Size(); ++i) {
				plan::NkPlanPlein &p = n.pleins[i];
				if (p.sens != m.sens || p.pos != m.pos)
					continue;
				for (nk_size b = 0; b < bouges.Size(); ++b)
					if (n.pieces[bouges[b].piece].id == p.piece) {
						p.pos += delta;
						break;
					}
			}
			for (nk_size i = 0; i < n.cotes.Size(); ++i) {
				plan::NkPlanPoint *bouts[2] = {&n.cotes[i].a, &n.cotes[i].b};
				for (plan::NkPlanPoint *q : bouts) {
					nk_int64 &c = v ? q->x : q->y;
					const nk_int64 le = v ? q->y : q->x;
					if (c == m.pos && le >= m.de && le <= m.a)
						c += delta;
				}
			}
			Memoriser(e);
			e.doc.batiments[static_cast<nk_size>(e.batiment)].niveaux[static_cast<nk_size>(e.niveau)] = n;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			const nk_int64 cm = ((delta < 0 ? -delta : delta) + 50) / 100; // au centimètre, virgule française
			e.message = NkString::Format("Mur déplacé de %s%lld,%02lld m (%d bords de pièces, %d ouvertures).", delta < 0 ? "-" : "+",
										 static_cast<long long>(cm / 100), static_cast<long long>(cm % 100), static_cast<int>(bords),
										 static_cast<int>(ouvertures));
			return true;
		}

		// ── LA PIÈCE GLISSÉE, LES PORTES ET FENÊTRES POSÉES OU RETIRÉES (24/12) ─────────────────────────────
		namespace {
			/// « +1,25 » ou « -0,50 » : des unités en mètres, au centimètre, virgule française, signe toujours écrit.
			NkString MetresSignes(nk_int64 u) {
				const nk_int64 cm = ((u < 0 ? -u : u) + 50) / 100;
				return NkString::Format("%s%lld,%02lld", u < 0 ? "-" : "+", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			}
			/// La pièce du niveau dont un bord, sur la ligne (sens, pos), couvre [de, a]. « avant » : la pièce est du côté
			/// des petites coordonnées (son grand bord x1 ou y1 est sur la ligne) ; sinon de l'autre côté. -1 : aucune.
			nk_int32 PieceDuCote(const plan::NkPlanNiveau &n, plan::NkPlanSens sens, nk_int64 pos, nk_int64 de, nk_int64 a, bool avant) {
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
						nk_int64 r0 = 0, r1 = 0;
						if (BordSurLigne(n.pieces[i].rects[k], sens, pos, avant ? 1 : 0, r0, r1) && r0 <= de && a <= r1)
							return static_cast<nk_int32>(i);
					}
				return -1;
			}
			/// Une ouverture déjà posée sur la ligne (sens, pos) mord-elle sur ]de, a[ ?
			bool OuvertureMord(const plan::NkPlanNiveau &n, plan::NkPlanSens sens, nk_int64 pos, nk_int64 de, nk_int64 a) {
				for (nk_size i = 0; i < n.portes.Size(); ++i) {
					const plan::NkPlanPorte &p = n.portes[i];
					if (p.sens == sens && p.pos == pos && p.centre - p.largeur / 2 < a && p.centre + p.largeur / 2 > de)
						return true;
				}
				for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
					const plan::NkPlanFenetre &f = n.fenetres[i];
					if (f.sens == sens && f.pos == pos && f.centre - f.largeur / 2 < a && f.centre + f.largeur / 2 > de)
						return true;
				}
				return false;
			}
			/// Le nom d'une pièce pour les messages (« Escalier »), son identifiant à défaut, « le dehors » pour dehors.
			NkString NomPiece(const plan::NkPlanNiveau &n, const NkString &id) {
				if (id == "dehors")
					return NkString("le dehors");
				for (nk_size i = 0; i < n.pieces.Size(); ++i)
					if (n.pieces[i].id == id)
						return NkString("« ") + (n.pieces[i].nom.Empty() ? id : n.pieces[i].nom) + " »";
				return NkString("« ") + id + " »";
			}
			/// Le niveau montré, modifiable (nul sans niveau).
			plan::NkPlanNiveau *NiveauMontre(NkPlanAppEtat &e) {
				if (!NkPlanAppNiveau(e))
					return nullptr;
				return &e.doc.batiments[static_cast<nk_size>(e.batiment)].niveaux[static_cast<nk_size>(e.niveau)];
			}
		} // namespace

		bool NkPlanAppDeplacerPiece(NkPlanAppEtat &e, nk_size indice, nk_int64 dx, nk_int64 dy) {
			if (MutationApp("piece_debranchee") || (dx == 0 && dy == 0) || !NkPlanAppNiveau(e))
				return false;
			plan::NkPlanNiveau n = *NkPlanAppNiveau(e); // une copie : le document ne change que si tout est accepté
			if (indice >= n.pieces.Size())
				return false;
			plan::NkPlanPiece &q = n.pieces[indice];
			for (nk_size k = 0; k < q.rects.Size(); ++k) {
				q.rects[k].x0 += dx;
				q.rects[k].x1 += dx;
				q.rects[k].y0 += dy;
				q.rects[k].y1 += dy;
			}
			if (q.aEtiquette) {
				q.etiquette.x += dx;
				q.etiquette.y += dy;
			}
			// aucune autre pièce du niveau ne doit être recouverte
			for (nk_size j = 0; j < n.pieces.Size(); ++j) {
				if (j == indice)
					continue;
				for (nk_size k = 0; k < q.rects.Size(); ++k)
					for (nk_size l = 0; l < n.pieces[j].rects.Size(); ++l)
						// (25/12, lot 3) contre-épreuve « chevauchement_admis » : le refus sauté, le banc du refus doit rougir
						if (Chevauchent(q.rects[k], n.pieces[j].rects[l]) && !MutationApp("chevauchement_admis")) {
							e.message = NkString("Refusé : « ") + q.nom + " » chevaucherait « " + n.pieces[j].nom + " ».";
							return false;
						}
			}
			// ses fenêtres, ses pleins et ses portes vers le dehors la suivent (le long du mur et à travers lui)
			nk_int32 suivent = 0;
			for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
				plan::NkPlanFenetre &f = n.fenetres[i];
				if (!(f.piece == q.id))
					continue;
				f.pos += f.sens == plan::NkPlanSens::NK_V ? dx : dy;
				f.centre += f.sens == plan::NkPlanSens::NK_V ? dy : dx;
				++suivent;
			}
			for (nk_size i = 0; i < n.portes.Size(); ++i) {
				plan::NkPlanPorte &p = n.portes[i];
				const bool dehors = (p.a == q.id && p.b == "dehors") || (p.b == q.id && p.a == "dehors");
				if (!dehors)
					continue;
				p.pos += p.sens == plan::NkPlanSens::NK_V ? dx : dy;
				p.centre += p.sens == plan::NkPlanSens::NK_V ? dy : dx;
				++suivent;
			}
			for (nk_size i = 0; i < n.pleins.Size(); ++i)
				if (n.pleins[i].piece == q.id)
					n.pleins[i].pos += n.pleins[i].sens == plan::NkPlanSens::NK_V ? dx : dy;
			const NkString nom = q.nom;
			Memoriser(e);
			*NiveauMontre(e) = n;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + nom + " » déplacée de " + MetresSignes(dx) + " m en x et " + MetresSignes(dy) + " m en y (" +
						(suivent == 0 ? NkString("aucune ouverture ne suit).")
						 : suivent == 1 ? NkString("1 ouverture suit).")
										: NkString::Format("%d ouvertures suivent).", static_cast<int>(suivent)));
			return true;
		}

		bool NkPlanAppOuvertureAdmise(const NkPlanAppEtat &e, bool porte, plan::NkPlanSens sens, nk_int64 pos, nk_int64 le, NkString *raison) {
			if (raison)
				*raison = NkString();
			const plan::NkPlanNiveau *nv = NkPlanAppNiveau(e);
			if (!nv)
				return false;
			const plan::NkPlanNiveau &n = *nv;
			const nk_int64 w = porte ? NK_PLAN_APP_PORTE_LARGEUR : NK_PLAN_APP_FENETRE_LARGEUR, de = le - w / 2, a = le + w / 2;
			const nk_int32 ia = PieceDuCote(n, sens, pos, de, a, true), ib = PieceDuCote(n, sens, pos, de, a, false);
			NkString r;
			if (porte && ia < 0 && ib < 0)
				r = NkString("Refusé : aucun bord de pièce ici ne porte une porte de 0,90 m entière.");
			else if (!porte && (ia >= 0) == (ib >= 0))
				r = ia >= 0 ? NkString("Refusé : une fenêtre se pose sur un mur extérieur (une pièce de chaque côté ici).")
							: NkString("Refusé : aucun bord de pièce ici ne porte une fenêtre de 1,20 m entière.");
			else if (OuvertureMord(n, sens, pos, de, a))
				r = porte ? NkString("Refusé : la porte mordrait sur une autre porte ou fenêtre de ce mur.")
						  : NkString("Refusé : la fenêtre mordrait sur une autre porte ou fenêtre de ce mur.");
			if (raison)
				*raison = r;
			return r.Empty();
		}

		bool NkPlanAppAjouterPorte(NkPlanAppEtat &e, plan::NkPlanSens sens, nk_int64 pos, nk_int64 le) {
			if (MutationApp("outil_debranche") || !NkPlanAppNiveau(e))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			const nk_int64 w = NK_PLAN_APP_PORTE_LARGEUR, de = le - w / 2, a = le + w / 2;
			const nk_int32 ia = PieceDuCote(n, sens, pos, de, a, true), ib = PieceDuCote(n, sens, pos, de, a, false);
			// (25/12, lot 3) les refus sont dans NkPlanAppOuvertureAdmise, que le fantôme sous la souris lit aussi (un seul
			// site pour la règle). Avant, ici :
			//   if (ia < 0 && ib < 0) { e.message = "Refusé : aucun bord de pièce ici ne porte une porte de 0,90 m entière."; return false; }
			//   if (OuvertureMord(n, sens, pos, de, a)) { e.message = "Refusé : la porte mordrait sur ..."; return false; }
			NkString refus;
			if (!NkPlanAppOuvertureAdmise(e, true, sens, pos, le, &refus)) {
				e.message = refus;
				return false;
			}
			plan::NkPlanPorte p;
			p.type = "battant";
			p.a = n.pieces[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
			p.b = (ia >= 0 && ib >= 0) ? n.pieces[static_cast<nk_size>(ib)].id : NkString("dehors");
			p.sens = sens;
			p.pos = pos;
			p.centre = le;
			p.largeur = w;
			p.vers = p.b == "dehors" ? p.a : p.b; // vers l'intérieur, ou vers la seconde pièce
			p.charniere = "min";
			Memoriser(e);
			NiveauMontre(e)->portes.PushBack(p);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("Porte posée entre ") + NomPiece(n, p.a) + " et " + NomPiece(n, p.b) + ".";
			return true;
		}

		bool NkPlanAppAjouterFenetre(NkPlanAppEtat &e, plan::NkPlanSens sens, nk_int64 pos, nk_int64 le) {
			if (MutationApp("outil_debranche") || !NkPlanAppNiveau(e))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			const nk_int64 w = NK_PLAN_APP_FENETRE_LARGEUR, de = le - w / 2, a = le + w / 2;
			const nk_int32 ia = PieceDuCote(n, sens, pos, de, a, true), ib = PieceDuCote(n, sens, pos, de, a, false);
			// (25/12, lot 3) les refus sont dans NkPlanAppOuvertureAdmise (lue aussi par le fantôme). Avant, ici :
			//   if ((ia >= 0) == (ib >= 0)) { e.message = ia >= 0 ? "Refusé : une fenêtre se pose sur un mur extérieur ..."
			//                                                     : "Refusé : aucun bord de pièce ici ne porte une fenêtre ..."; return false; }
			//   if (OuvertureMord(n, sens, pos, de, a)) { e.message = "Refusé : la fenêtre mordrait sur ..."; return false; }
			NkString refus;
			if (!NkPlanAppOuvertureAdmise(e, false, sens, pos, le, &refus)) {
				e.message = refus;
				return false;
			}
			plan::NkPlanFenetre f;
			f.piece = n.pieces[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
			f.sens = sens;
			f.pos = pos;
			f.centre = le;
			f.largeur = w;
			f.allege = NK_PLAN_APP_FENETRE_ALLEGE;
			f.hauteur = NK_PLAN_APP_FENETRE_HAUTEUR;
			f.vers = "dehors";
			Memoriser(e);
			NiveauMontre(e)->fenetres.PushBack(f);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("Fenêtre posée sur ") + NomPiece(n, f.piece) + ".";
			return true;
		}

		bool NkPlanAppRetirerOuverture(NkPlanAppEtat &e, const NkPlanAppOuverture &o) {
			if (MutationApp("outil_debranche") || !o.trouve || !NkPlanAppNiveau(e))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			if ((o.porte && o.indice >= n.portes.Size()) || (!o.porte && o.indice >= n.fenetres.Size()))
				return false;
			Memoriser(e);
			plan::NkPlanNiveau &m = *NiveauMontre(e);
			if (o.porte)
				m.portes.Erase(m.portes.Begin() + o.indice);
			else
				m.fenetres.Erase(m.fenetres.Begin() + o.indice);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = o.porte ? NkString("Porte retirée.") : NkString("Fenêtre retirée.");
			return true;
		}

		// ── LA PIÈCE AJOUTÉE OU RETIRÉE À LA SOURIS (25/12, lot 3) ─────────────────────────────────────────────────────
		namespace {
			/// « 3,00 » : des unités positives en mètres, au centimètre, virgule française.
			NkString Metres(nk_int64 u) {
				const nk_int64 cm = (u + 50) / 100;
				return NkString::Format("%lld,%02lld", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			}
		} // namespace

		bool NkPlanAppAjouterPiece(NkPlanAppEtat &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
			if (MutationApp("pieces_debranchees") || !NkPlanAppNiveau(e))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			plan::NkPlanRect r;
			r.x0 = x0 < x1 ? x0 : x1;
			r.x1 = x0 < x1 ? x1 : x0;
			r.y0 = y0 < y1 ? y0 : y1;
			r.y1 = y0 < y1 ? y1 : y0;
			if (r.x1 - r.x0 < NK_PLAN_APP_COTE_MIN || r.y1 - r.y0 < NK_PLAN_APP_COTE_MIN) {
				e.message = NkString("Refusé : une pièce fait au moins 0,50 m de côté.");
				return false;
			}
			for (nk_size j = 0; j < n.pieces.Size(); ++j)
				for (nk_size l = 0; l < n.pieces[j].rects.Size(); ++l)
					if (Chevauchent(r, n.pieces[j].rects[l])) {
						e.message = NkString("Refusé : la nouvelle pièce chevaucherait « ") + n.pieces[j].nom + " ».";
						return false;
					}
			// le premier « p<N> » que le niveau n'emploie pas
			nk_int32 numero = 1;
			for (;; ++numero) {
				const NkString id = NkString::Format("p%d", static_cast<int>(numero));
				bool pris = false;
				for (nk_size j = 0; j < n.pieces.Size() && !pris; ++j)
					pris = n.pieces[j].id == id;
				if (!pris)
					break;
			}
			plan::NkPlanPiece q;
			q.id = NkString::Format("p%d", static_cast<int>(numero));
			q.type = "autre";
			q.nom = NkString::Format("Pièce %d", static_cast<int>(numero));
			q.rects.PushBack(r);
			Memoriser(e);
			NiveauMontre(e)->pieces.PushBack(q);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + q.nom + " » ajoutée (" + Metres(r.x1 - r.x0) + " m × " + Metres(r.y1 - r.y0) + " m).";
			return true;
		}

		bool NkPlanAppRetirerPiece(NkPlanAppEtat &e, nk_size indice) {
			if (MutationApp("pieces_debranchees") || !NkPlanAppNiveau(e))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			if (indice >= n.pieces.Size())
				return false;
			const NkString id = n.pieces[indice].id, nom = n.pieces[indice].nom;
			for (nk_size j = 0; j < n.pieces.Size(); ++j)
				if (j != indice && n.pieces[j].chambre == id) {
					e.message = NkString("Refusé : « ") + n.pieces[j].nom + " » dépend de « " + nom + " » (à retirer d'abord).";
					return false;
				}
			plan::NkPlanNiveau m = n; // une copie : le document ne change que si tout est fait
			nk_int32 portes = 0, fenetres = 0;
			for (nk_size i = m.portes.Size(); i-- > 0;)
				if (m.portes[i].a == id || m.portes[i].b == id) {
					m.portes.Erase(m.portes.Begin() + i);
					++portes;
				}
			for (nk_size i = m.fenetres.Size(); i-- > 0;)
				if (m.fenetres[i].piece == id) {
					m.fenetres.Erase(m.fenetres.Begin() + i);
					++fenetres;
				}
			for (nk_size i = m.pleins.Size(); i-- > 0;)
				if (m.pleins[i].piece == id)
					m.pleins.Erase(m.pleins.Begin() + i);
			for (nk_size i = m.sansMur.Size(); i-- > 0;)
				if (m.sansMur[i].a == id || m.sansMur[i].b == id)
					m.sansMur.Erase(m.sansMur.Begin() + i);
			for (nk_size i = m.murets.Size(); i-- > 0;)
				if (m.murets[i].a == id || m.murets[i].b == id)
					m.murets.Erase(m.murets.Begin() + i);
			m.pieces.Erase(m.pieces.Begin() + indice);
			Memoriser(e);
			*NiveauMontre(e) = m;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + nom + " » retirée (" + NkString::Format("%d porte%s, %d fenêtre%s", static_cast<int>(portes), portes > 1 ? "s" : "",
																				 static_cast<int>(fenetres), fenetres > 1 ? "s" : "") +
						" avec elle).";
			return true;
		}

		void NkPlanAppReconstruire(NkPlanAppEtat &e) {
			e.maquette = plan::NkPlanMaquette();
			plan::NkPlanMaquetteConstruire(e.doc, e.maquette);
			plan::NkPlanEmprises(e.doc, e.emprises, e.empriseTotale, e.ces);
			NkVector<plan::NkPlanEcart> ecarts;
			e.regles = NkString();
			plan::NkPlanVerifierPieces(e.doc, ecarts, e.regles);
			e.reglesOk = ecarts.Empty();
			e.volumeBoites = 0.0;
			e.volumeAcrotere = 0.0;
			for (nk_size i = 0; i < e.maquette.boites.Size(); ++i) {
				const plan::NkPlanBoite &b = e.maquette.boites[i];
				const double v = VolumeBoite(b);
				e.volumeBoites += v;
				const nk_size o = static_cast<nk_size>(b.objet);
				if (o < e.maquette.objets.Size() && Contient(e.maquette.objets[o], "acrotere"))
					e.volumeAcrotere += v;
			}
			e.solides = static_cast<nk_int32>(e.maquette.solides.Size());
			// le niveau montré reste dans le document
			if (e.batiment < 0 || static_cast<nk_size>(e.batiment) >= e.doc.batiments.Size())
				e.batiment = 0, e.niveau = 0;
			if (static_cast<nk_size>(e.batiment) < e.doc.batiments.Size() &&
				(e.niveau < 0 || static_cast<nk_size>(e.niveau) >= e.doc.batiments[static_cast<nk_size>(e.batiment)].niveaux.Size()))
				e.niveau = 0;
			if (!e.doc.aTerrain)
				e.masse = false;
			++e.revision;
		}

		bool NkPlanAppOuvrir(NkPlanAppEtat &e, const char *chemin) {
			plan::NkPlanDocument d;
			plan::NkPlanErreur err;
			if (!chemin || !*chemin || !plan::NkPlanLireFichier(chemin, d, err)) {
				e.message = NkString("Refusé : ") + (chemin ? chemin : "") + (err.ligne > 0 ? NkString::Format(" (ligne %d) ", err.ligne) : NkString(" ")) + err.message;
				return false;
			}
			e.doc = d;
			e.chemin = chemin;
			e.ouvert = true;
			e.modifie = false;
			e.annulations.Clear(); // (24/12) on n'annule pas vers un autre fichier
			e.glisseMur = false;
			e.survol = NkPlanAppMur();
			e.saisi = NkPlanAppMur();
			e.glissePiece = false; // (24/12, lot 2) plus rien n'est tenu dans un autre fichier
			e.glisseHauteur = false; // (26/12) ni la poignée du volume
			e.deltaHauteur = 0;
			e.deltaPX = e.deltaPY = 0;
			e.ouvertureSurvol = NkPlanAppOuverture();
			e.batiment = 0;
			e.niveau = 0;
			e.masse = false;
			e.distance = 0.f; // la caméra se recadre sur le nouveau volume
			e.zoom2D = 1.f;
			e.panX = e.panY = 0.f;
			NkPlanAppReconstruire(e);
			e.message = NkString("Ouvert : ") + chemin;
			return true;
		}

		bool NkPlanAppEnregistrer(NkPlanAppEtat &e, const char *chemin) {
			if (!e.ouvert || !chemin || !*chemin || NkPlanAppEnregistrerDebranche())
				return false;
			if (!plan::NkPlanEcrireFichier(chemin, e.doc)) {
				e.message = NkString("Écriture impossible : ") + chemin;
				return false;
			}
			e.chemin = chemin;
			e.modifie = false;
			e.message = NkString("Enregistré : ") + chemin;
			return true;
		}

		bool NkPlanAppReglerHauteurNiveau(NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_int64 h) {
			if (NkPlanAppReglageDebranche() || bat >= e.doc.batiments.Size() || niv >= e.doc.batiments[bat].niveaux.Size())
				return false;
			if (h < 20000 || h > 80000)
				return false;
			plan::NkPlanBatiment &b = e.doc.batiments[bat];
			const nk_int64 ancien = b.niveaux[niv].h, z = b.niveaux[niv].z, delta = h - ancien;
			if (delta == 0)
				return true;
			Memoriser(e);
			b.niveaux[niv].h = h;
			for (nk_size i = 0; i < b.niveaux.Size(); ++i)
				if (i != niv && b.niveaux[i].z > z)
					b.niveaux[i].z += delta;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppReglerAcrotere(NkPlanAppEtat &e, bool regle, nk_int64 h) {
			if (NkPlanAppReglageDebranche() || h < 0 || h > 30000)
				return false;
			if (e.doc.aAcrotere == regle && (!regle || e.doc.acrotere == h))
				return true;
			Memoriser(e);
			e.doc.aAcrotere = regle;
			e.doc.acrotere = regle ? h : 0;
			if (regle)
				Version3(e.doc);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppReglerCoteRue(NkPlanAppEtat &e, const char *cote) {
			if (NkPlanAppReglageDebranche() || !e.doc.aTerrain || !cote)
				return false;
			const NkString c(cote);
			if (!(c == "sud" || c == "nord" || c == "est" || c == "ouest"))
				return false;
			plan::NkPlanTerrain &t = e.doc.terrain;
			const NkString avant = t.coteRue.Empty() ? NkString("sud") : t.coteRue;
			if (avant == c)
				return true;
			Memoriser(e);
			// « sud » par défaut s'écrit sans rien ; un autre côté passe le document en version 3. Un segment de rue qui
			// ne tiendrait plus sur la nouvelle limite est retiré (la rue longe alors toute la limite).
			t.coteRue = c == "sud" ? NkString() : c;
			const nk_int64 longueur = (c == "sud" || c == "nord") ? t.largeur : t.profondeur;
			if (t.aSegmentRue && t.rueA > longueur)
				t.aSegmentRue = false, t.rueDe = 0, t.rueA = 0;
			if (!t.coteRue.Empty() || t.aSegmentRue)
				Version3(e.doc);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		const plan::NkPlanNiveau *NkPlanAppNiveau(const NkPlanAppEtat &e) {
			if (e.batiment < 0 || static_cast<nk_size>(e.batiment) >= e.doc.batiments.Size())
				return nullptr;
			const plan::NkPlanBatiment &b = e.doc.batiments[static_cast<nk_size>(e.batiment)];
			if (e.niveau < 0 || static_cast<nk_size>(e.niveau) >= b.niveaux.Size())
				return nullptr;
			return &b.niveaux[static_cast<nk_size>(e.niveau)];
		}

		nk_int32 NkPlanAppRangNiveau(const NkPlanAppEtat &e) {
			if (!NkPlanAppNiveau(e))
				return -1;
			nk_int32 rang = 0;
			for (nk_int32 ib = 0; ib < e.batiment; ++ib)
				rang += static_cast<nk_int32>(e.doc.batiments[static_cast<nk_size>(ib)].niveaux.Size());
			return rang + e.niveau;
		}

	} // namespace planapp
} // namespace nkentseu
