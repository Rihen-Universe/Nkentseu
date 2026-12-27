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

		namespace {
			/// (26/12, lot 6) Cette hauteur de mur est-elle posée sur un bord de la pièce ?
			bool SurUnBord(const plan::NkPlanPiece &q, const plan::NkPlanHauteurMur &p) {
				const bool vert = p.sens == plan::NkPlanSens::NK_V;
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					const plan::NkPlanRect &r = q.rects[k];
					const nk_int64 l0 = vert ? r.x0 : r.y0, l1 = vert ? r.x1 : r.y1, d = vert ? r.y0 : r.x0, a = vert ? r.y1 : r.x1;
					if ((p.pos == l0 || p.pos == l1) && p.de < a && d < p.a)
						return true;
				}
				return false;
			}
		} // namespace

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
			// (26/12, lot 6) ses hauteurs particulières le suivent ; les murs qui s'y appuient s'allongent ou raccourcissent
			for (nk_size i = 0; i < n.hauteursMurs.Size(); ++i) {
				plan::NkPlanHauteurMur &p = n.hauteursMurs[i];
				if (p.sens == m.sens) {
					if (p.pos == m.pos && p.de < m.a && m.de < p.a)
						p.pos += delta;
				} else if (p.pos >= m.de && p.pos <= m.a) {
					p.de += p.de == m.pos ? delta : 0;
					p.a += p.a == m.pos ? delta : 0;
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
			// (26/12, lot 6) les hauteurs posées sur ses seuls bords la suivent
			{
				const plan::NkPlanNiveau &origine = *NkPlanAppNiveau(e);
				for (nk_size i = 0; i < n.hauteursMurs.Size(); ++i) {
					plan::NkPlanHauteurMur &p = n.hauteursMurs[i];
					if (!SurUnBord(origine.pieces[indice], p))
						continue;
					bool partage = false;
					for (nk_size j = 0; j < origine.pieces.Size() && !partage; ++j)
						partage = j != indice && SurUnBord(origine.pieces[j], p);
					if (partage)
						continue;
					const bool vert = p.sens == plan::NkPlanSens::NK_V;
					p.pos += vert ? dx : dy;
					p.de += vert ? dy : dx;
					p.a += vert ? dy : dx;
				}
			}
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
			// (26/12, lot 8) la règle prend une largeur (l'ouverture tracée sur un mur) ; la pose au clic garde ses largeurs
			return NkPlanAppOuvertureAdmiseLargeur(e, porte, sens, pos, le, porte ? NK_PLAN_APP_PORTE_LARGEUR : NK_PLAN_APP_FENETRE_LARGEUR, raison);
		}

		bool NkPlanAppOuvertureAdmiseLargeur(const NkPlanAppEtat &e, bool porte, plan::NkPlanSens sens, nk_int64 pos, nk_int64 le, nk_int64 largeur,
											 NkString *raison) {
			// (26/12, lot 8) le corps d'avant de NkPlanAppOuvertureAdmise, la largeur en paramètre. Avant, la première ligne était
			//   const nk_int64 w = porte ? NK_PLAN_APP_PORTE_LARGEUR : NK_PLAN_APP_FENETRE_LARGEUR, de = le - w / 2, a = le + w / 2;
			// et les refus disaient « une porte de 0,90 m », « une fenêtre de 1,20 m » (les mêmes mots pour ces largeurs)
			if (raison)
				*raison = NkString();
			const plan::NkPlanNiveau *nv = NkPlanAppNiveau(e);
			if (!nv)
				return false;
			const plan::NkPlanNiveau &n = *nv;
			const nk_int64 w = largeur, de = le - w / 2, a = le + w / 2;
			const nk_int64 cm = (w + 50) / 100;
			const NkString lw = NkString::Format("%lld,%02lld", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			const nk_int32 ia = PieceDuCote(n, sens, pos, de, a, true), ib = PieceDuCote(n, sens, pos, de, a, false);
			NkString r;
			if (porte && ia < 0 && ib < 0)
				r = NkString("Refusé : aucun bord de pièce ici ne porte une porte de ") + lw + " m entière.";
			else if (!porte && (ia >= 0) == (ib >= 0))
				r = ia >= 0 ? NkString("Refusé : une fenêtre se pose sur un mur extérieur (une pièce de chaque côté ici).")
							: NkString("Refusé : aucun bord de pièce ici ne porte une fenêtre de ") + lw + " m entière.";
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

		// ── L'OUVERTURE TRACÉE SUR LA FACE D'UN MUR (26/12, lot 8) ─────────────────────────────────────────────────────
		namespace {
			/// « 1,40 » : des unités positives en mètres, au centimètre (le Metres de la pièce ajoutée vient plus bas).
			NkString MetresTrace(nk_int64 u) {
				const nk_int64 cm = (u + 50) / 100;
				return NkString::Format("%lld,%02lld", static_cast<long long>(cm / 100), static_cast<long long>(cm % 100));
			}
		} // namespace

		bool NkPlanAppCotesTraceAbsentes() {
			return MutationApp("cotes_trace_absentes");
		}

		bool NkPlanAppOuvertureTraceeAdmise(const NkPlanAppEtat &e, bool porte, plan::NkPlanSens sens, nk_int64 pos, nk_int64 centre, nk_int64 largeur,
											nk_int64 allege, nk_int64 hauteur, NkString *raison) {
			if (raison)
				*raison = NkString();
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			if (!n)
				return false;
			auto refus = [&](const char *t) {
				if (raison)
					*raison = t;
				return false;
			};
			// les mesures de NkPlanAppRedimensionnerOuverture (la même borne pour une ouverture tracée ou tirée)
			if (largeur < 4000 || largeur > 40000)
				return refus("Refusé : une ouverture fait de 0,40 m à 4 m de large.");
			if (!porte && (allege < 0 || hauteur < 3000 || allege + hauteur > n->h - 1000))
				return refus("Refusé : la fenêtre sortirait du niveau (allège, hauteur).");
			return NkPlanAppOuvertureAdmiseLargeur(e, porte, sens, pos, centre, largeur, raison);
		}

		bool NkPlanAppAjouterOuvertureTracee(NkPlanAppEtat &e, bool porte, plan::NkPlanSens sens, nk_int64 pos, nk_int64 centre, nk_int64 largeur,
											 nk_int64 allege, nk_int64 hauteur, NkString *raison) {
			if (MutationApp("trace_mur_debranche") || !NkPlanAppNiveau(e))
				return false;
			if (!NkPlanAppOuvertureTraceeAdmise(e, porte, sens, pos, centre, largeur, allege, hauteur, raison))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			const nk_int64 de = centre - largeur / 2, a = centre + largeur / 2;
			const nk_int32 ia = PieceDuCote(n, sens, pos, de, a, true), ib = PieceDuCote(n, sens, pos, de, a, false);
			// les mêmes lignes que la pose au clic (NkPlanAppAjouterPorte, NkPlanAppAjouterFenetre), aux mesures tracées
			if (porte) {
				plan::NkPlanPorte p;
				p.type = "battant";
				p.a = n.pieces[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
				p.b = (ia >= 0 && ib >= 0) ? n.pieces[static_cast<nk_size>(ib)].id : NkString("dehors");
				p.sens = sens;
				p.pos = pos;
				p.centre = centre;
				p.largeur = largeur;
				p.vers = p.b == "dehors" ? p.a : p.b;
				p.charniere = "min";
				const NkString message = NkString("Porte de ") + MetresTrace(largeur) + " m posée entre " + NomPiece(n, p.a) + " et " + NomPiece(n, p.b) +
										 " (hauteur " + MetresTrace(plan::NK_PLAN_PORTE_HAUTEUR) + " m).";
				Memoriser(e);
				NiveauMontre(e)->portes.PushBack(p);
				e.modifie = true;
				NkPlanAppReconstruire(e);
				e.message = message;
				return true;
			}
			plan::NkPlanFenetre f;
			f.piece = n.pieces[static_cast<nk_size>(ia >= 0 ? ia : ib)].id;
			f.sens = sens;
			f.pos = pos;
			f.centre = centre;
			f.largeur = largeur;
			f.allege = allege;
			f.hauteur = hauteur;
			f.vers = "dehors";
			const NkString message = NkString("Fenêtre de ") + MetresTrace(largeur) + " m × " + MetresTrace(hauteur) + " m posée sur " + NomPiece(n, f.piece) +
									 " (allège " + MetresTrace(allege) + " m).";
			Memoriser(e);
			NiveauMontre(e)->fenetres.PushBack(f);
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = message;
			return true;
		}

		// ── LA FENÊTRE EN COLONNE (27/12, lot 9) ───────────────────────────────────────────────────────────────────────
		// Une fenêtre tracée sur le volume ou posée au clic sur le plan se cale sur l'axe d'une fenêtre de l'étage du dessous
		// ou du dessus : les façades gardent leurs travées alignées. Le calage ne déplace que le centre ; la pose passe ensuite
		// par les règles de toujours (NkPlanAppOuvertureAdmise, NkPlanAppOuvertureTraceeAdmise), qui peuvent encore refuser.
		bool NkPlanAppColonneDebranchee() {
			return MutationApp("colonne_debranchee");
		}

		void NkPlanAppNiveauxVoisins(const NkPlanAppEtat &e, nk_int32 &dessous, nk_int32 &dessus) {
			dessous = dessus = -1;
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			if (!n)
				return;
			const plan::NkPlanBatiment &b = e.doc.batiments[static_cast<nk_size>(e.batiment)];
			for (nk_size k = 0; k < b.niveaux.Size(); ++k) {
				const nk_int64 z = b.niveaux[k].z;
				if (z < n->z && (dessous < 0 || z > b.niveaux[static_cast<nk_size>(dessous)].z))
					dessous = static_cast<nk_int32>(k);
				if (z > n->z && (dessus < 0 || z < b.niveaux[static_cast<nk_size>(dessus)].z))
					dessus = static_cast<nk_int32>(k);
			}
		}

		bool NkPlanAppCalerColonne(const NkPlanAppEtat &e, plan::NkPlanSens sens, nk_int64 pos, nk_int64 &le, NkPlanAppColonne *ref) {
			if (ref)
				*ref = NkPlanAppColonne();
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			if (!n || NkPlanAppColonneDebranchee())
				return false;
			const plan::NkPlanBatiment &b = e.doc.batiments[static_cast<nk_size>(e.batiment)];
			// les niveaux voisins : le plus haut sol sous celui du niveau montré, le plus bas au-dessus (-1 : aucun)
			// (27/12, lot 10) par NkPlanAppNiveauxVoisins, que l'élévation lit aussi pour ses repères. Avant, la boucle était ici :
			//   for (k) { z = b.niveaux[k].z; if (z < n->z && (dessous < 0 || z > z(dessous))) dessous = k;
			//             if (z > n->z && (dessus < 0 || z < z(dessus))) dessus = k; }
			nk_int32 dessous = -1, dessus = -1;
			NkPlanAppNiveauxVoisins(e, dessous, dessus);
			NkPlanAppColonne r;
			nk_int64 meilleur = 0;
			const nk_int32 voisins[2] = {dessous, dessus};
			for (nk_int32 v = 0; v < 2; ++v) {
				if (voisins[v] < 0)
					continue;
				const plan::NkPlanNiveau &m = b.niveaux[static_cast<nk_size>(voisins[v])];
				// les fenêtres droites seules : une porte n'aligne pas une façade, une ouverture de forme n'a pas de ligne
				for (nk_size i = 0; i < m.fenetres.Size(); ++i) {
					const plan::NkPlanFenetre &f = m.fenetres[i];
					const nk_int64 dl = f.pos > pos ? f.pos - pos : pos - f.pos;
					const nk_int64 dc = f.centre > le ? f.centre - le : le - f.centre;
					if (f.sens != sens || dl > NK_PLAN_APP_COLONNE_LIGNE || dc >= NK_PLAN_APP_COLONNE_ECART)
						continue;
					if (!r.trouve || dc < meilleur) { // le plus petit écart l'emporte ; à égalité, le premier vu (dessous d'abord)
						meilleur = dc;
						r.trouve = true;
						r.niveau = voisins[v];
						r.fenetre = i;
						r.centre = f.centre;
					}
				}
			}
			if (!r.trouve)
				return false;
			le = r.centre;
			if (ref)
				*ref = r;
			return true;
		}

		// ── L'ÉLÉVATION D'UN MUR (27/12, lot 10) ───────────────────────────────────────────────────────────────────────
		// La vue de face d'un mur, à plat et à l'échelle, où l'on trace portes et fenêtres comme sur le volume (lot 8) : les
		// mesures du rectangle, les règles et la pose sont les mêmes fonctions. Elle ne touche pas au format : c'est une vue.
		void NkPlanAppMesurerTrace(const NkPlanAppEtat &e, bool porte, plan::NkPlanSens sens, nk_int64 pos, nk_int64 u0, nk_int64 z0, nk_int64 u1, nk_int64 z1,
								   nk_int64 &centre, nk_int64 &largeur, nk_int64 &allege, nk_int64 &hauteur, NkPlanAppColonne *colonne) {
			// le corps de la lambda mesuresTrace du volume (lot 8, calage du lot 9), les coins en paramètres
			const nk_int64 ua = u0 < u1 ? u0 : u1, ub = u0 < u1 ? u1 : u0;
			const nk_int64 za = z0 < z1 ? z0 : z1, zb = z0 < z1 ? z1 : z0;
			centre = (ua + ub) / 2;
			if (colonne)
				*colonne = NkPlanAppColonne();
			if (!porte)
				(void)NkPlanAppCalerColonne(e, sens, pos, centre, colonne);
			largeur = ub - ua;
			allege = porte ? 0 : za;
			hauteur = porte ? plan::NK_PLAN_PORTE_HAUTEUR : zb - za;
		}

		bool NkPlanAppTracePetit(bool porte, nk_int64 largeur, nk_int64 hauteur) {
			return largeur < 2000 || (!porte && hauteur < 2000);
		}

		nk_int32 NkPlanAppCoteDehors(const plan::NkPlanNiveau &n, const NkPlanAppMur &m) {
			// la longueur du mur bordée de chaque côté : un bord HAUT de rectangle (x1 ou y1) sur la ligne met la pièce du côté des
			// petites coordonnées, un bord BAS du côté des grandes
			nk_int64 petit = 0, grand = 0;
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k)
					for (int cote = 0; cote < 2; ++cote) {
						nk_int64 r0 = 0, r1 = 0;
						if (!BordSurLigne(n.pieces[i].rects[k], m.sens, m.pos, cote, r0, r1))
							continue;
						const nk_int64 d = r0 > m.de ? r0 : m.de, f = r1 < m.a ? r1 : m.a;
						if (f <= d)
							continue;
						if (cote == 1)
							petit += f - d;
						else
							grand += f - d;
					}
			if (petit > 0 && grand == 0)
				return 1;
			if (grand > 0 && petit == 0)
				return -1;
			return 0;
		}

		bool NkPlanAppElevationDebranchee() {
			return MutationApp("elevation_debranchee");
		}

		bool NkPlanAppCotesElevationAbsentes() {
			return MutationApp("cotes_elevation_absentes");
		}

		bool NkPlanAppElevationMiroir() {
			return MutationApp("elevation_miroir");
		}

		namespace {
			/// « est », « ouest », « nord », « sud » : la face d'un mur regardée depuis ce côté.
			const char *NomFace(plan::NkPlanSens sens, nk_int32 cote) {
				if (sens == plan::NkPlanSens::NK_V)
					return cote > 0 ? "est" : "ouest";
				return cote > 0 ? "nord" : "sud";
			}
		} // namespace

		bool NkPlanAppOuvrirElevation(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int32 cotePrefere, const char *par) {
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			if (NkPlanAppElevationDebranchee() || !n || e.masse || !m.trouve)
				return false;
			NkPlanAppMur mur;
			if (!NkPlanAppEtendreMur(*n, m.sens, m.pos, m.de, m.a, mur))
				return false;
			NkPlanAppElevation v;
			v.ouverte = true;
			v.mur = mur;
			// un mur extérieur se regarde du dehors ; un mur intérieur, du côté demandé (celui du clic, ou de la face visée)
			const nk_int32 dehors = NkPlanAppCoteDehors(*n, mur);
			v.cote = dehors != 0 ? dehors : (cotePrefere < 0 ? -1 : 1);
			v.graine = (mur.de + mur.a) / 2;
			v.batiment = e.batiment;
			v.niveau = e.niveau;
			v.par = par ? NkString(par) : NkString();
			e.elev = v;
			e.message = NkString("Vue de face : face ") + NomFace(mur.sens, v.cote) + " (" + MetresTrace(mur.a - mur.de) + " m × " + MetresTrace(n->h) + " m, " +
						(n->court.Empty() ? n->nom : n->court) + ").";
			return true;
		}

		void NkPlanAppFermerElevation(NkPlanAppEtat &e) {
			e.elev = NkPlanAppElevation();
		}

		bool NkPlanAppSuivreElevation(NkPlanAppEtat &e) {
			NkPlanAppElevation &v = e.elev;
			if (!v.ouverte)
				return false;
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			NkPlanAppMur m;
			// d'abord depuis la graine ; sinon depuis l'étendue d'avant (un mur raccourci, ou la ligne sur un autre niveau)
			const bool trouve = n && !e.masse &&
								(NkPlanAppEtendreMur(*n, v.mur.sens, v.mur.pos, v.graine, v.graine, m) || NkPlanAppEtendreMur(*n, v.mur.sens, v.mur.pos, v.mur.de, v.mur.a, m));
			if (!trouve) {
				e.message = e.masse ? NkString("Vue de face fermée : le plan de masse est montré.") : NkString("Vue de face fermée : ce mur n'existe pas sur ce niveau.");
				NkPlanAppFermerElevation(e);
				return false;
			}
			if (v.batiment != e.batiment || v.niveau != e.niveau) {
				v.trace = false; // un rectangle tenu sur un autre niveau ne vaut plus rien
				e.message = NkString("Vue de face : la même ligne sur ") + (n->court.Empty() ? n->nom : n->court) + " (" + MetresTrace(m.a - m.de) + " m × " +
							MetresTrace(n->h) + " m).";
			}
			if (m.de > v.graine || m.a < v.graine)
				v.graine = (m.de + m.a) / 2;
			v.mur = m;
			v.batiment = e.batiment;
			v.niveau = e.niveau;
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

		nk_int64 NkPlanAppHauteurMur(const NkPlanAppEtat &e, const NkPlanAppMur &m) {
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			const nk_int64 milieu = (m.de + m.a) / 2;
			for (nk_size i = 0; n && i < n->hauteursMurs.Size(); ++i) {
				const plan::NkPlanHauteurMur &p = n->hauteursMurs[i];
				if (p.sens == m.sens && p.pos == m.pos && p.de <= milieu && milieu <= p.a)
					return p.h;
			}
			return 0;
		}

		bool NkPlanAppReglerHauteurMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 h) {
			if (MutationApp("hauteur_mur_debranchee") || !NkPlanAppNiveau(e) || !m.trouve)
				return false;
			if (h != 0 && (h < 2000 || h > 80000)) {
				e.message = NkString("Refusé : un mur fait de 0,20 m à 8 m de haut.");
				return false;
			}
			plan::NkPlanNiveau n = *NkPlanAppNiveau(e);
			// ce qui était écrit sur ce tronçon laisse la place (un tronçon plus long garde ses bouts)
			NkVector<plan::NkPlanHauteurMur> garde;
			for (nk_size i = 0; i < n.hauteursMurs.Size(); ++i) {
				const plan::NkPlanHauteurMur &p = n.hauteursMurs[i];
				if (p.sens != m.sens || p.pos != m.pos || p.a <= m.de || p.de >= m.a) {
					garde.PushBack(p);
					continue;
				}
				plan::NkPlanHauteurMur bout = p;
				if (p.de < m.de) {
					bout.a = m.de;
					garde.PushBack(bout);
				}
				if (p.a > m.a) {
					bout = p;
					bout.de = m.a;
					garde.PushBack(bout);
				}
			}
			const bool usage = h == 0 || h == n.h;
			if (!usage) {
				plan::NkPlanHauteurMur p;
				p.sens = m.sens;
				p.pos = m.pos;
				p.de = m.de;
				p.a = m.a;
				p.h = h;
				garde.PushBack(p);
			}
			n.hauteursMurs = garde;
			Memoriser(e);
			*NiveauMontre(e) = n;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = usage ? NkString("Le mur reprend la hauteur du niveau.") : NkString("Mur à ") + Metres(h) + " m de haut.";
			return true;
		}

		bool NkPlanAppDoublerMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 distance) {
			if (MutationApp("doubler_debranche") || !NkPlanAppNiveau(e) || !m.trouve)
				return false;
			if (distance < NK_PLAN_APP_COTE_MIN) {
				e.message = NkString("Refusé : le mur se double à 0,50 m au moins.");
				return false;
			}
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			const bool vert = m.sens == plan::NkPlanSens::NK_V;
			for (nk_int32 cote = 0; cote < 2; ++cote) { // l'est ou le nord d'abord, puis l'autre côté
				const nk_int64 p0 = cote == 0 ? m.pos : m.pos - distance, p1 = p0 + distance;
				plan::NkPlanRect r;
				r.x0 = vert ? p0 : m.de;
				r.x1 = vert ? p1 : m.a;
				r.y0 = vert ? m.de : p0;
				r.y1 = vert ? m.a : p1;
				bool libre = true;
				for (nk_size j = 0; j < n.pieces.Size() && libre; ++j)
					for (nk_size l = 0; l < n.pieces[j].rects.Size() && libre; ++l)
						libre = !Chevauchent(r, n.pieces[j].rects[l]);
				if (!libre)
					continue;
				if (!NkPlanAppAjouterPiece(e, r.x0, r.y0, r.x1, r.y1))
					return false; // la porte a dit pourquoi (un côté de moins de 0,50 m)
				e.message = NkString("Mur doublé à ") + Metres(distance) + " m. " + e.message;
				return true;
			}
			e.message = NkString("Refusé : pas de place à ") + Metres(distance) + " m, d'aucun côté de ce mur.";
			return false;
		}

		bool NkPlanAppRemplirVide(NkPlanAppEtat &e, nk_int64 x, nk_int64 y) {
			if (MutationApp("double_clic_debranche") || !NkPlanAppNiveau(e))
				return false;
			const plan::NkPlanNiveau &n = *NkPlanAppNiveau(e);
			// le mur le plus proche dans chaque direction : ouest, est, sud, nord
			nk_int64 borne[4] = {0, 0, 0, 0};
			bool trouve[4] = {false, false, false, false};
			auto Retenir = [&](nk_int32 q, nk_int64 v, bool plusGrand) {
				if (!trouve[q] || (plusGrand ? v > borne[q] : v < borne[q]))
					borne[q] = v;
				trouve[q] = true;
			};
			for (nk_size j = 0; j < n.pieces.Size(); ++j)
				for (nk_size l = 0; l < n.pieces[j].rects.Size(); ++l) {
					const plan::NkPlanRect &r = n.pieces[j].rects[l];
					if (r.y0 < y && y < r.y1) {
						if (r.x1 <= x)
							Retenir(0, r.x1, true);
						if (r.x0 >= x)
							Retenir(1, r.x0, false);
					}
					if (r.x0 < x && x < r.x1) {
						if (r.y1 <= y)
							Retenir(2, r.y1, true);
						if (r.y0 >= y)
							Retenir(3, r.y0, false);
					}
				}
			bool ferme = trouve[0] && trouve[1] && trouve[2] && trouve[3];
			// chaque côté doit être un mur sur toute sa longueur (pas seulement face au point)
			for (nk_int32 q = 0; q < 4 && ferme; ++q) {
				const bool vert = q < 2;
				const nk_int64 de = vert ? borne[2] : borne[0], a = vert ? borne[3] : borne[1];
				NkPlanAppMur m;
				ferme = NkPlanAppEtendreMur(n, vert ? plan::NkPlanSens::NK_V : plan::NkPlanSens::NK_H, borne[q], de, a, m) && m.de <= de && m.a >= a;
			}
			if (!ferme) {
				e.message = NkString("Aucune zone fermée par des murs à cet endroit.");
				return false;
			}
			return NkPlanAppAjouterPiece(e, borne[0], borne[2], borne[1], borne[3]);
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
			// (26/12, lot 6) une hauteur dont plus aucune pièce ne porte le mur s'en va
			for (nk_size i = m.hauteursMurs.Size(); i-- > 0;) {
				bool porte = false;
				for (nk_size j = 0; j < m.pieces.Size() && !porte; ++j)
					porte = m.pieces[j].id != id && SurUnBord(m.pieces[j], m.hauteursMurs[i]);
				if (!porte)
					m.hauteursMurs.Erase(m.hauteursMurs.Begin() + i);
			}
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

		// ── (26/12, lot 7) LA COPIE D'UN NIVEAU ─────────────────────────────────────────────────────────────────────────
		namespace {
			/// Les genres de forme posés par leur centre (cx, cy), et ceux posés par un rectangle (les toits).
			bool ParCentre(plan::NkPlanGenreForme g) {
				return g == plan::NkPlanGenreForme::NK_SALLE_CERCLE || g == plan::NkPlanGenreForme::NK_MUR_ARC || g == plan::NkPlanGenreForme::NK_COLONNE ||
					   g == plan::NkPlanGenreForme::NK_COUPOLE || g == plan::NkPlanGenreForme::NK_ESCALIER_TOURNANT;
			}
			bool ParRectangle(plan::NkPlanGenreForme g) {
				return g == plan::NkPlanGenreForme::NK_TOIT_DEUX_PANS || g == plan::NkPlanGenreForme::NK_TOIT_QUATRE_PANS ||
					   g == plan::NkPlanGenreForme::NK_TOIT_VOUTE;
			}
			/// Décale tout ce qui se place sur le plan d'un niveau de (dx, dy) unités. Les ouvertures des murs courbes se
			/// placent par l'angle ou par le côté de leur forme : elles suivent leur forme sans rien changer.
			void TranslaterNiveau(plan::NkPlanNiveau &n, nk_int64 dx, nk_int64 dy) {
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					plan::NkPlanPiece &q = n.pieces[i];
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						q.rects[k].x0 += dx, q.rects[k].x1 += dx;
						q.rects[k].y0 += dy, q.rects[k].y1 += dy;
					}
					if (q.aEtiquette)
						q.etiquette.x += dx, q.etiquette.y += dy;
				}
				for (nk_size i = 0; i < n.pleins.Size(); ++i)
					n.pleins[i].pos += n.pleins[i].sens == plan::NkPlanSens::NK_V ? dx : dy;
				for (nk_size i = 0; i < n.portes.Size(); ++i) {
					const bool v = n.portes[i].sens == plan::NkPlanSens::NK_V;
					n.portes[i].pos += v ? dx : dy;
					n.portes[i].centre += v ? dy : dx;
				}
				for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
					const bool v = n.fenetres[i].sens == plan::NkPlanSens::NK_V;
					n.fenetres[i].pos += v ? dx : dy;
					n.fenetres[i].centre += v ? dy : dx;
				}
				for (nk_size i = 0; i < n.cotes.Size(); ++i) {
					n.cotes[i].a.x += dx, n.cotes[i].a.y += dy;
					n.cotes[i].b.x += dx, n.cotes[i].b.y += dy;
				}
				for (nk_size i = 0; i < n.hauteursMurs.Size(); ++i) {
					plan::NkPlanHauteurMur &m = n.hauteursMurs[i];
					const bool v = m.sens == plan::NkPlanSens::NK_V;
					m.pos += v ? dx : dy;
					m.de += v ? dy : dx;
					m.a += v ? dy : dx;
				}
				// contre-épreuve « translation_incomplete » : les formes restent où elles étaient (le banc doit rougir)
				if (MutationApp("translation_incomplete"))
					return;
				for (nk_size i = 0; i < n.formes.Size(); ++i) {
					plan::NkPlanForme &f = n.formes[i];
					for (nk_size k = 0; k < f.points.Size(); ++k)
						f.points[k].x += dx, f.points[k].y += dy;
					if (ParCentre(f.genre))
						f.cx += dx, f.cy += dy;
					if (ParRectangle(f.genre)) {
						f.rect.x0 += dx, f.rect.x1 += dx;
						f.rect.y0 += dy, f.rect.y1 += dy;
					}
				}
			}
			/// Un identifiant de niveau libre dans TOUT le document : « <base>_2 », « <base>_3 »...
			NkString NiveauLibre(const plan::NkPlanDocument &d, const NkString &base) {
				for (nk_int32 k = 2;; ++k) {
					const NkString id = base + NkString::Format("_%d", static_cast<int>(k));
					bool pris = false;
					for (nk_size b = 0; b < d.batiments.Size() && !pris; ++b)
						for (nk_size n = 0; n < d.batiments[b].niveaux.Size() && !pris; ++n)
							pris = d.batiments[b].niveaux[n].id == id;
					if (!pris)
						return id;
				}
			}
			NkString BatimentLibre(const plan::NkPlanDocument &d, const NkString &base) {
				for (nk_int32 k = 2;; ++k) {
					const NkString id = base + NkString::Format("_%d", static_cast<int>(k));
					bool pris = false;
					for (nk_size b = 0; b < d.batiments.Size() && !pris; ++b)
						pris = d.batiments[b].id == id;
					if (!pris)
						return id;
				}
			}
			void Etendre(plan::NkPlanRect &r, bool &un, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1) {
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
			nk_int32 NiveauLePlusHaut(const plan::NkPlanBatiment &b) {
				nk_int32 rang = -1;
				for (nk_size i = 0; i < b.niveaux.Size(); ++i)
					if (rang < 0 || b.niveaux[i].z + b.niveaux[i].h > b.niveaux[static_cast<nk_size>(rang)].z + b.niveaux[static_cast<nk_size>(rang)].h)
						rang = static_cast<nk_int32>(i);
				return rang;
			}
		} // namespace

		bool NkPlanAppBoiteNiveau(const plan::NkPlanNiveau &n, plan::NkPlanRect &r) {
			bool un = false;
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				for (nk_size k = 0; k < n.pieces[i].rects.Size(); ++k) {
					const plan::NkPlanRect &q = n.pieces[i].rects[k];
					Etendre(r, un, q.x0, q.y0, q.x1, q.y1);
				}
			for (nk_size i = 0; i < n.formes.Size(); ++i) {
				const plan::NkPlanForme &f = n.formes[i];
				for (nk_size k = 0; k < f.points.Size(); ++k)
					Etendre(r, un, f.points[k].x, f.points[k].y, f.points[k].x, f.points[k].y);
				if (ParCentre(f.genre)) {
					const nk_int64 rayon = f.genre == plan::NkPlanGenreForme::NK_ESCALIER_TOURNANT ? f.r2 : f.r;
					Etendre(r, un, f.cx - rayon, f.cy - rayon, f.cx + rayon, f.cy + rayon);
				}
				if (ParRectangle(f.genre))
					Etendre(r, un, f.rect.x0 - f.debord, f.rect.y0 - f.debord, f.rect.x1 + f.debord, f.rect.y1 + f.debord);
			}
			return un;
		}

		void NkPlanAppDecalageNeuf(const NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_int64 &dx, nk_int64 &dy) {
			dx = dy = 0;
			if (bat >= e.doc.batiments.Size() || niv >= e.doc.batiments[bat].niveaux.Size())
				return;
			plan::NkPlanRect source, tout, r;
			if (!NkPlanAppBoiteNiveau(e.doc.batiments[bat].niveaux[niv], source))
				return;
			bool un = false;
			for (nk_size b = 0; b < e.doc.batiments.Size(); ++b)
				for (nk_size n = 0; n < e.doc.batiments[b].niveaux.Size(); ++n)
					if (NkPlanAppBoiteNiveau(e.doc.batiments[b].niveaux[n], r))
						Etendre(tout, un, r.x0, r.y0, r.x1, r.y1);
			dx = tout.x1 + 30000 - source.x0; // 3 m après le bord est de tout ce qui est bâti
		}

		bool NkPlanAppDecalageSur(const NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_size dest, nk_int64 &dx, nk_int64 &dy) {
			dx = dy = 0;
			if (bat >= e.doc.batiments.Size() || niv >= e.doc.batiments[bat].niveaux.Size() || dest >= e.doc.batiments.Size())
				return false;
			const nk_int32 haut = NiveauLePlusHaut(e.doc.batiments[dest]);
			plan::NkPlanRect source, cible;
			if (haut < 0 || !NkPlanAppBoiteNiveau(e.doc.batiments[bat].niveaux[niv], source) ||
				!NkPlanAppBoiteNiveau(e.doc.batiments[dest].niveaux[static_cast<nk_size>(haut)], cible))
				return false;
			dx = cible.x0 - source.x0;
			dy = cible.y0 - source.y0;
			return true;
		}

		bool NkPlanAppDupliquerNiveau(NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_size dest, nk_int64 dx, nk_int64 dy) {
			if (MutationApp("duplication_debranchee"))
				return false;
			const nk_size nb = e.doc.batiments.Size();
			if (bat >= nb || niv >= e.doc.batiments[bat].niveaux.Size() || dest > nb || (dest == bat && (dx != 0 || dy != 0)))
				return false;
			const plan::NkPlanBatiment &src = e.doc.batiments[bat];
			plan::NkPlanNiveau copie = src.niveaux[niv]; // tout le niveau, par valeur : les deux vivront à part
			const NkString nomSource = copie.nom;
			copie.id = NiveauLibre(e.doc, copie.id);
			copie.nom = copie.nom + " (copie)";
			copie.court = copie.court + " (c)";
			// contre-épreuve « copie_sans_hauteurs » : les hauteurs des murs restent sur la source (le banc doit rougir)
			if (MutationApp("copie_sans_hauteurs"))
				copie.hauteursMurs.Clear();
			if (dx != 0 || dy != 0)
				TranslaterNiveau(copie, dx, dy);
			// tout ce qui se lit dans le bâtiment copié, AVANT que le document ne change (ses vecteurs peuvent bouger)
			const nk_int64 z = src.niveaux[niv].z, h = src.niveaux[niv].h;
			nk_int64 sol = z;
			for (nk_size i = 0; i < src.niveaux.Size(); ++i)
				sol = src.niveaux[i].z < sol ? src.niveaux[i].z : sol;
			plan::NkPlanBatiment neuf;
			if (dest == nb) {
				neuf.id = BatimentLibre(e.doc, src.id);
				neuf.nom = src.nom + " (copie)";
				neuf.aEmprise = src.aEmprise;
				neuf.emprise = src.emprise;
				if (neuf.aEmprise) {
					neuf.emprise.x0 += dx, neuf.emprise.x1 += dx;
					neuf.emprise.y0 += dy, neuf.emprise.y1 += dy;
				}
			}
			Memoriser(e);
			if (dest == bat) {
				plan::NkPlanBatiment &b = e.doc.batiments[bat];
				// les niveaux du dessus montent d'une hauteur d'étage (contre-épreuve « niveaux_non_decales » : ils restent,
				// et la copie les recouvre)
				if (!MutationApp("niveaux_non_decales"))
					for (nk_size i = 0; i < b.niveaux.Size(); ++i)
						if (b.niveaux[i].z > z)
							b.niveaux[i].z += h;
				copie.z = z + h;
				b.niveaux.Insert(b.niveaux.Begin() + (niv + 1), copie);
				e.batiment = static_cast<nk_int32>(bat);
				e.niveau = static_cast<nk_int32>(niv + 1);
				e.message = NkString("« ") + nomSource + " » copié au-dessus (sol à " + Metres(copie.z) + " m) : « " + copie.nom + " ».";
			} else if (dest < nb) {
				plan::NkPlanBatiment &b = e.doc.batiments[dest];
				const nk_int32 haut = NiveauLePlusHaut(b);
				copie.z = haut < 0 ? z : b.niveaux[static_cast<nk_size>(haut)].z + b.niveaux[static_cast<nk_size>(haut)].h;
				b.niveaux.Insert(b.niveaux.Begin() + (haut < 0 ? 0 : static_cast<nk_size>(haut) + 1), copie);
				e.batiment = static_cast<nk_int32>(dest);
				e.niveau = haut < 0 ? 0 : haut + 1;
				e.message = NkString("« ") + nomSource + " » copié sur « " + b.nom + " » (sol à " + Metres(copie.z) + " m, décalé de " + MetresSignes(dx) +
							" m en x et " + MetresSignes(dy) + " m en y).";
			} else {
				copie.z = sol;
				neuf.niveaux.PushBack(copie);
				e.doc.batiments.PushBack(neuf);
				e.batiment = static_cast<nk_int32>(nb);
				e.niveau = 0;
				e.message = NkString("« ") + nomSource + " » copié dans un bâtiment neuf, « " + neuf.nom + " » (décalé de " + MetresSignes(dx) +
							" m en x et " + MetresSignes(dy) + " m en y).";
				// le décalage par défaut va au-delà de tout ce qui est bâti : il peut sortir du terrain, on le dit
				plan::NkPlanRect r;
				if (e.doc.aTerrain && NkPlanAppBoiteNiveau(copie, r) && (r.x0 < 0 || r.y0 < 0 || r.x1 > e.doc.terrain.largeur || r.y1 > e.doc.terrain.profondeur))
					e.message += " Il sort du terrain : taper un autre décalage au panneau, puis recopier.";
			}
			e.masse = false;
			e.modifie = true;
			NkPlanAppReconstruire(e);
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
			e.pousse = false; // (26/12) ni une face poussée
			e.pousseDelta = 0;
			e.pousseSaisie = NkString();
			e.faceSurvol = NkPlanAppFace();
			e.faceTenue = NkPlanAppFace();
			e.deltaPX = e.deltaPY = 0;
			e.ouvertureSurvol = NkPlanAppOuverture();
			e.decalageTape = false; // (26/12, lot 7) le décalage d'une copie reprend sa valeur par défaut
			e.traceMur = false;		// (26/12, lot 8) ni un rectangle tracé sur un mur
			e.murVise = false;
			e.elev = NkPlanAppElevation(); // (27/12, lot 10) ni la vue de face d'un mur de l'autre fichier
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

		// ── (26/12) LE POUSSER-TIRER ──────────────────────────────────────────────────────────────────────────────────
		bool NkPlanAppPousserDebranche() {
			return MutationApp("pousser_debranche");
		}

		bool NkPlanAppAccrochageDebranche() {
			return MutationApp("accrochage_debranche");
		}

		bool NkPlanAppGuidesDebranches() {
			return MutationApp("guides_debranches");
		}

		bool NkPlanAppSaisieIgnoree() {
			return MutationApp("saisie_ignoree");
		}

		bool NkPlanAppSaisieTraceIgnoree() {
			return MutationApp("saisie_trace_ignoree");
		}

		bool NkPlanAppMajIgnoree() {
			return MutationApp("maj_ignoree");
		}

		bool NkPlanAppEtiquetteSurCote() {
			return MutationApp("etiquette_sur_cote");
		}

		namespace {
			/// Le premier contact d'un rayon avec une boîte (mètres) : t, l'axe et le signe de la face touchée. Faux sinon.
			bool RayonBoite(const float32 o[3], const float32 d[3], const float32 b0[3], const float32 b1[3], float32 &t, nk_int32 &axe, nk_int32 &signe) {
				float32 tmin = -1e30f, tmax = 1e30f;
				nk_int32 axeMin = -1, signeMin = 1;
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
						axeMin = k;
						signeMin = s;
					}
					tmax = t1 < tmax ? t1 : tmax;
					if (tmin > tmax)
						return false;
				}
				if (axeMin < 0 || tmin <= 0.f)
					return false;
				t = tmin;
				axe = axeMin;
				signe = signeMin;
				return true;
			}

			/// Les quatre coins de la face (axe, signe) d'une boîte (mètres).
			void CoinsFace(const float32 b0[3], const float32 b1[3], nk_int32 axe, nk_int32 signe, float32 c[12]) {
				const nk_int32 u = (axe + 1) % 3, v = (axe + 2) % 3;
				const float32 fixe = signe > 0 ? b1[axe] : b0[axe];
				const float32 us[4] = {b0[u], b1[u], b1[u], b0[u]}, vs[4] = {b0[v], b0[v], b1[v], b1[v]};
				for (nk_int32 q = 0; q < 4; ++q) {
					c[q * 3 + axe] = fixe;
					c[q * 3 + u] = us[q];
					c[q * 3 + v] = vs[q];
				}
			}
		} // namespace

		NkPlanAppFace NkPlanAppFaceSousRayon(const NkPlanAppEtat &e, const float32 o[3], const float32 d[3]) {
			NkPlanAppFace f;
			const float32 k = 1.f / 20000.f; // demi-unités -> mètres
			float32 meilleur = 1e30f;
			nk_size choisie = 0;
			bool touche = false;
			nk_int32 axe = 0, signe = 1;
			for (nk_size i = 0; i < e.maquette.boites.Size(); ++i) {
				const plan::NkPlanBoite &b = e.maquette.boites[i];
				const float32 b0[3] = {static_cast<float32>(b.x0) * k, static_cast<float32>(b.y0) * k, static_cast<float32>(b.z0) * k};
				const float32 b1[3] = {static_cast<float32>(b.x1) * k, static_cast<float32>(b.y1) * k, static_cast<float32>(b.z1) * k};
				float32 t = 0.f;
				nk_int32 a = 0, s = 1;
				if (RayonBoite(o, d, b0, b1, t, a, s) && t < meilleur) {
					meilleur = t;
					choisie = i;
					axe = a;
					signe = s;
					touche = true;
				}
			}
			if (!touche)
				return f;
			const plan::NkPlanBoite &b = e.maquette.boites[choisie];
			const float32 b0[3] = {static_cast<float32>(b.x0) * k, static_cast<float32>(b.y0) * k, static_cast<float32>(b.z0) * k};
			const float32 b1[3] = {static_cast<float32>(b.x1) * k, static_cast<float32>(b.y1) * k, static_cast<float32>(b.z1) * k};
			f.axe = axe;
			f.signe = signe;
			CoinsFace(b0, b1, axe, signe, f.coins);
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			if (!n || b.niveau != NkPlanAppRangNiveau(e)) {
				f.raison = "Cette face est d'un autre niveau : choisis-le d'abord.";
				return f;
			}
			// en unités du plan (0,1 mm) : les boîtes sont en demi-unités
			const nk_int64 bx0 = b.x0 / 2, bx1 = b.x1 / 2, by0 = b.y0 / 2, by1 = b.y1 / 2, bz0 = b.z0 / 2, bz1 = b.z1 / 2;
			using G = plan::NkPlanGenreBoite;
			// (26/12, lot 6) le haut d'un mur à hauteur particulière se tire (sinon le haut d'un mur reste le plafond)
			if (axe == 2 && signe > 0 && (b.genre == G::NK_MUR || b.genre == G::NK_MURET || b.genre == G::NK_AUTOUR_OUVERTURE)) {
				for (nk_size i = 0; i < n->hauteursMurs.Size(); ++i) {
					const plan::NkPlanHauteurMur &p = n->hauteursMurs[i];
					const bool vert = p.sens == plan::NkPlanSens::NK_V;
					const nk_int64 travers = vert ? (bx0 + bx1) / 2 : (by0 + by1) / 2, long_ = vert ? (by0 + by1) / 2 : (bx0 + bx1) / 2;
					if (bz1 - n->z == p.h && travers > p.pos - 3000 && travers < p.pos + 3000 && long_ >= p.de && long_ <= p.a) {
						f.genre = NkPlanAppGenreFace::NK_PlanAppFace_MurHaut;
						f.mur.trouve = true;
						f.mur.sens = p.sens;
						f.mur.pos = p.pos;
						f.mur.de = p.de;
						f.mur.a = p.a;
						return f;
					}
				}
			}
			if (b.genre == G::NK_MENUISERIE || b.genre == G::NK_VITRAGE) {
				// une ouverture : son mur suit le grand côté de la boîte
				const bool v = (bx1 - bx0) < (by1 - by0); // un mur vertical (le long de y) : la boîte est mince en x
				const plan::NkPlanSens sens = v ? plan::NkPlanSens::NK_V : plan::NkPlanSens::NK_H;
				const nk_int64 travers = v ? (bx0 + bx1) / 2 : (by0 + by1) / 2, long_ = v ? (by0 + by1) / 2 : (bx0 + bx1) / 2;
				const nk_int64 tolerance = 6000; // l'épaisseur d'un mur, largement
				for (nk_int32 type = 0; type < 2 && !f.ouverture.trouve; ++type)
					for (nk_size j = 0; j < (type == 0 ? n->portes.Size() : n->fenetres.Size()); ++j) {
						const plan::NkPlanSens s = type == 0 ? n->portes[j].sens : n->fenetres[j].sens;
						const nk_int64 pos = type == 0 ? n->portes[j].pos : n->fenetres[j].pos, ce = type == 0 ? n->portes[j].centre : n->fenetres[j].centre;
						const nk_int64 la = type == 0 ? n->portes[j].largeur : n->fenetres[j].largeur;
						if (s != sens || travers < pos - tolerance || travers > pos + tolerance || long_ < ce - la / 2 - 1000 || long_ > ce + la / 2 + 1000)
							continue;
						f.ouverture.trouve = true;
						f.ouverture.porte = type == 0;
						f.ouverture.indice = j;
						f.cote = long_ >= ce ? 1 : -1;
						const nk_int64 ecart = long_ - ce;
						if ((ecart < 0 ? -ecart : ecart) < la / 4) // une boîte au milieu (vitrage, traverse) : le côté de la face
							f.cote = signe;
					}
				if (!f.ouverture.trouve) {
					f.raison = "Cette ouverture n'a pas été retrouvée dans le plan.";
					return f;
				}
				const nk_int32 axeLong = v ? 1 : 0;
				if (axe == axeLong)
					f.genre = NkPlanAppGenreFace::NK_PlanAppFace_OuvertureCote;
				else if (axe == 2) {
					const bool haut = (bz0 + bz1) / 2 > n->z + (f.ouverture.porte ? plan::NK_PLAN_PORTE_HAUTEUR / 2 : n->fenetres[f.ouverture.indice].allege + n->fenetres[f.ouverture.indice].hauteur / 2);
					f.genre = haut ? NkPlanAppGenreFace::NK_PlanAppFace_OuvertureHaut : NkPlanAppGenreFace::NK_PlanAppFace_OuvertureBas;
				} else {
					// (26/12) la FACE de l'ouverture (celle qu'on voit) : le bord le plus proche du point visé, gauche ou droite (la
					// largeur), haut ou bas (la hauteur, l'allège) ; la face se pousse alors comme ce bord, dans le plan du mur.
					// Avant (banc 22) : « La face d'une ouverture se règle par ses bords », et les bords (minces) n'étaient
					// presque jamais visés.
					const float32 pu = v ? o[1] + d[1] * meilleur : o[0] + d[0] * meilleur, pz = o[2] + d[2] * meilleur;
					const plan::NkPlanFenetre *fe = f.ouverture.porte ? nullptr : &n->fenetres[f.ouverture.indice];
					const nk_int64 ce = f.ouverture.porte ? n->portes[f.ouverture.indice].centre : fe->centre;
					const nk_int64 la = f.ouverture.porte ? n->portes[f.ouverture.indice].largeur : fe->largeur;
					const float32 u0 = static_cast<float32>(ce - la / 2) / 10000.f, u1 = static_cast<float32>(ce + la / 2) / 10000.f;
					const float32 z0 = static_cast<float32>(n->z + (fe ? fe->allege : 0)) / 10000.f;
					const float32 z1 = static_cast<float32>(n->z + (fe ? fe->allege + fe->hauteur : plan::NK_PLAN_PORTE_HAUTEUR)) / 10000.f;
					const float32 dg = pu - u0, dd = u1 - pu, dbas = pz - z0, dhaut = z1 - pz;
					float32 mini = dg;
					nk_int32 bord = 0; // 0 gauche, 1 droite, 2 bas, 3 haut
					if (dd < mini) {
						mini = dd;
						bord = 1;
					}
					if (dbas < mini) {
						mini = dbas;
						bord = 2;
					}
					if (dhaut < mini)
						bord = 3;
					const float32 plan0 = signe > 0 ? b1[axe] : b0[axe], e2 = 0.03f;
					const nk_int32 au = v ? 1 : 0, an = v ? 0 : 1;
					float32 cu0 = u0, cu1 = u1, cz0 = z0, cz1 = z1;
					if (bord < 2) {
						f.genre = NkPlanAppGenreFace::NK_PlanAppFace_OuvertureCote;
						f.axe = au;
						f.signe = bord == 1 ? 1 : -1;
						f.cote = f.signe;
						cu0 = (bord == 1 ? u1 : u0) - e2;
						cu1 = (bord == 1 ? u1 : u0) + e2;
					} else {
						f.genre = bord == 3 ? NkPlanAppGenreFace::NK_PlanAppFace_OuvertureHaut : NkPlanAppGenreFace::NK_PlanAppFace_OuvertureBas;
						f.axe = 2;
						f.signe = bord == 3 ? 1 : -1;
						cz0 = (bord == 3 ? z1 : z0) - e2;
						cz1 = (bord == 3 ? z1 : z0) + e2;
					}
					const float32 us[4] = {cu0, cu1, cu1, cu0}, zs[4] = {cz0, cz0, cz1, cz1};
					for (nk_int32 q = 0; q < 4; ++q) {
						f.coins[q * 3 + an] = plan0;
						f.coins[q * 3 + au] = us[q];
						f.coins[q * 3 + 2] = zs[q];
					}
				}
				return f;
			}
			if (axe == 2) {
				// le haut d'un mur ou un plafond : le plafond ; le bas d'un mur ou un sol : le sol. Le dessus ou le dessous
				// d'un linteau ou d'une allège (autour d'une ouverture) n'est ni l'un ni l'autre : on pousse la menuiserie.
				if (b.genre == G::NK_AUTOUR_OUVERTURE) {
					f.raison = "Pour changer une ouverture, pousse le bord de sa menuiserie.";
				} else if (b.genre == G::NK_MUR || b.genre == G::NK_PLAFOND || b.genre == G::NK_SOL) {
					const bool plafond = b.genre == G::NK_PLAFOND || (b.genre != G::NK_SOL && signe > 0);
					f.genre = plafond ? NkPlanAppGenreFace::NK_PlanAppFace_Plafond : NkPlanAppGenreFace::NK_PlanAppFace_Sol;
				} else
					f.raison = "Cette face ne se pousse pas (toiture, marche, mobilier).";
				return f;
			}
			if (b.genre == G::NK_MUR || b.genre == G::NK_AUTOUR_OUVERTURE) {
				// le côté d'un mur : le bord de pièce qui court dans l'épaisseur de la boîte
				const bool v = axe == 0;
				const plan::NkPlanSens sens = v ? plan::NkPlanSens::NK_V : plan::NkPlanSens::NK_H;
				const nk_int64 lo = v ? bx0 : by0, hi = v ? bx1 : by1, de = v ? by0 : bx0, a = v ? by1 : bx1;
				nk_int64 pos = 0;
				bool trouve = false;
				for (nk_size i = 0; i < n->pieces.Size() && !trouve; ++i)
					for (nk_size r = 0; r < n->pieces[i].rects.Size() && !trouve; ++r) {
						const plan::NkPlanRect &q = n->pieces[i].rects[r];
						const nk_int64 bords[2] = {v ? q.x0 : q.y0, v ? q.x1 : q.y1};
						const nk_int64 r0 = v ? q.y0 : q.x0, r1 = v ? q.y1 : q.x1;
						for (nk_int32 c = 0; c < 2 && !trouve; ++c)
							if (bords[c] >= lo - 10 && bords[c] <= hi + 10 && r0 < a && r1 > de) {
								pos = bords[c];
								trouve = true;
							}
					}
				if (trouve && NkPlanAppEtendreMur(*n, sens, pos, de, a, f.mur))
					f.genre = NkPlanAppGenreFace::NK_PlanAppFace_Mur;
				else
					f.raison = "Ce mur n'est le bord d'aucune pièce du niveau.";
				return f;
			}
			f.raison = "Cette face ne se pousse pas (toiture, marche, mobilier).";
			return f;
		}

		bool NkPlanAppDeplacerSol(NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_int64 dz, NkString *raison) {
			if (NkPlanAppPousserDebranche() || bat >= e.doc.batiments.Size() || niv >= e.doc.batiments[bat].niveaux.Size() || dz == 0)
				return false;
			plan::NkPlanBatiment &b = e.doc.batiments[bat];
			plan::NkPlanNiveau &n = b.niveaux[niv];
			const nk_int64 h = n.h - dz;
			if (h < 20000 || h > 80000) {
				if (raison)
					*raison = "Refusé : un niveau fait de 2 m à 8 m de haut.";
				return false;
			}
			// le niveau du dessous : celui dont le plafond porte ce sol
			nk_size dessous = b.niveaux.Size();
			for (nk_size i = 0; i < b.niveaux.Size(); ++i)
				if (i != niv && b.niveaux[i].z + b.niveaux[i].h == n.z)
					dessous = i;
			if (dessous == b.niveaux.Size() && n.z + dz < 0) {
				if (raison)
					*raison = "Refusé : le sol ne descend pas sous le terrain.";
				return false;
			}
			if (dessous < b.niveaux.Size() && (b.niveaux[dessous].h + dz < 20000 || b.niveaux[dessous].h + dz > 80000)) {
				if (raison)
					*raison = "Refusé : le niveau du dessous ferait moins de 2 m ou plus de 8 m.";
				return false;
			}
			Memoriser(e);
			n.z += dz;
			n.h = h;
			if (dessous < b.niveaux.Size())
				b.niveaux[dessous].h += dz;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppRedimensionnerOuverture(NkPlanAppEtat &e, const NkPlanAppOuverture &o, nk_int64 centre, nk_int64 largeur, nk_int64 allege,
											  nk_int64 hauteur, NkString *raison) {
			const plan::NkPlanNiveau *nc = NkPlanAppNiveau(e);
			if (NkPlanAppPousserDebranche() || !nc || !o.trouve || o.indice >= (o.porte ? nc->portes.Size() : nc->fenetres.Size()))
				return false;
			auto refus = [&](const char *t) {
				if (raison)
					*raison = t;
				return false;
			};
			if (largeur < 4000 || largeur > 40000)
				return refus("Refusé : une ouverture fait de 0,40 m à 4 m de large.");
			const plan::NkPlanSens sens = o.porte ? nc->portes[o.indice].sens : nc->fenetres[o.indice].sens;
			const nk_int64 pos = o.porte ? nc->portes[o.indice].pos : nc->fenetres[o.indice].pos;
			if (!o.porte && (allege < 0 || hauteur < 3000 || allege + hauteur > nc->h - 1000))
				return refus("Refusé : la fenêtre sortirait du niveau (allège, hauteur).");
			// elle reste dans son mur, à 0,10 m de ses bouts, sans toucher une autre ouverture de la même ligne
			NkPlanAppMur m;
			if (!NkPlanAppEtendreMur(*nc, sens, pos, centre - largeur / 2, centre + largeur / 2, m) || centre - largeur / 2 < m.de + 1000 ||
				centre + largeur / 2 > m.a - 1000)
				return refus("Refusé : l'ouverture sortirait de son mur.");
			for (nk_int32 type = 0; type < 2; ++type)
				for (nk_size j = 0; j < (type == 0 ? nc->portes.Size() : nc->fenetres.Size()); ++j) {
					if ((type == 0) == o.porte && j == o.indice)
						continue;
					const plan::NkPlanSens s = type == 0 ? nc->portes[j].sens : nc->fenetres[j].sens;
					const nk_int64 p = type == 0 ? nc->portes[j].pos : nc->fenetres[j].pos, ce = type == 0 ? nc->portes[j].centre : nc->fenetres[j].centre;
					const nk_int64 la = type == 0 ? nc->portes[j].largeur : nc->fenetres[j].largeur;
					if (s == sens && p == pos && ce - la / 2 < centre + largeur / 2 && ce + la / 2 > centre - largeur / 2)
						return refus("Refusé : elle toucherait une autre ouverture.");
				}
			Memoriser(e);
			plan::NkPlanNiveau &n = e.doc.batiments[static_cast<nk_size>(e.batiment)].niveaux[static_cast<nk_size>(e.niveau)];
			if (o.porte) {
				n.portes[o.indice].centre = centre;
				n.portes[o.indice].largeur = largeur;
			} else {
				n.fenetres[o.indice].centre = centre;
				n.fenetres[o.indice].largeur = largeur;
				n.fenetres[o.indice].allege = allege;
				n.fenetres[o.indice].hauteur = hauteur;
			}
			e.modifie = true;
			NkPlanAppReconstruire(e);
			return true;
		}

		bool NkPlanAppPousser(NkPlanAppEtat &e, const NkPlanAppFace &f, nk_int64 delta, NkString *raison) {
			const plan::NkPlanNiveau *n = NkPlanAppNiveau(e);
			if (!n || delta == 0)
				return false;
			const nk_int64 m = delta * f.signe; // le déplacement le long de l'axe de la face
			switch (f.genre) {
				case NkPlanAppGenreFace::NK_PlanAppFace_Mur:
					if (NkPlanAppPousserDebranche())
						return false;
					if (!NkPlanAppDeplacerMur(e, f.mur, m)) {
						if (raison)
							*raison = e.message.Empty() ? NkString("Refusé : le mur ne peut pas aller là.") : e.message;
						return false;
					}
					return true;
				case NkPlanAppGenreFace::NK_PlanAppFace_MurHaut: {
					if (NkPlanAppPousserDebranche())
						return false;
					const nk_int64 h = NkPlanAppHauteurMur(e, f.mur) + m;
					if (h < 2000 || h > 80000 || !NkPlanAppReglerHauteurMur(e, f.mur, h)) {
						if (raison)
							*raison = "Refusé : un mur fait de 0,20 m à 8 m de haut.";
						return false;
					}
					return true;
				}
				case NkPlanAppGenreFace::NK_PlanAppFace_Plafond:
					if (NkPlanAppPousserDebranche())
						return false;
					if (!NkPlanAppReglerHauteurNiveau(e, static_cast<nk_size>(e.batiment), static_cast<nk_size>(e.niveau), n->h + m)) {
						if (raison)
							*raison = "Refusé : un niveau fait de 2 m à 8 m de haut.";
						return false;
					}
					return true;
				case NkPlanAppGenreFace::NK_PlanAppFace_Sol:
					return NkPlanAppDeplacerSol(e, static_cast<nk_size>(e.batiment), static_cast<nk_size>(e.niveau), m, raison);
				case NkPlanAppGenreFace::NK_PlanAppFace_OuvertureCote:
				case NkPlanAppGenreFace::NK_PlanAppFace_OuvertureHaut:
				case NkPlanAppGenreFace::NK_PlanAppFace_OuvertureBas: {
					if (!f.ouverture.trouve || f.ouverture.indice >= (f.ouverture.porte ? n->portes.Size() : n->fenetres.Size()))
						return false;
					nk_int64 centre = f.ouverture.porte ? n->portes[f.ouverture.indice].centre : n->fenetres[f.ouverture.indice].centre;
					nk_int64 largeur = f.ouverture.porte ? n->portes[f.ouverture.indice].largeur : n->fenetres[f.ouverture.indice].largeur;
					nk_int64 allege = f.ouverture.porte ? 0 : n->fenetres[f.ouverture.indice].allege;
					nk_int64 hauteur = f.ouverture.porte ? plan::NK_PLAN_PORTE_HAUTEUR : n->fenetres[f.ouverture.indice].hauteur;
					if (f.genre == NkPlanAppGenreFace::NK_PlanAppFace_OuvertureCote) {
						// le bord bouge de m le long du mur ; le bord opposé reste
						largeur += f.cote * m;
						centre += m / 2;
					} else if (f.ouverture.porte) {
						if (raison)
							*raison = "Refusé : la hauteur d'une porte est fixe (2,10 m).";
						return false;
					} else if (f.genre == NkPlanAppGenreFace::NK_PlanAppFace_OuvertureHaut) {
						hauteur += m;
					} else {
						allege += m;
						hauteur -= m;
					}
					return NkPlanAppRedimensionnerOuverture(e, f.ouverture, centre, largeur, allege, hauteur, raison);
				}
				default:
					if (raison)
						*raison = f.raison;
					return false;
			}
		}

	} // namespace planapp
} // namespace nkentseu
