// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppIlyana.cpp — « Demander à Ilyana » (voir l'en-tête).
// =============================================================================
#include "NKPlanApp/NkPlanAppIlyana.h"
#include "NKPlanApp/NkPlanAppDispositions.h"
#include "NKPlanApp/NkPlanAppIA.h"
#include "NKPlanApp/NkPlanAppVues.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace planapp {

		namespace {
			/// La contre-épreuve nommée des dispositions (NK_PLAN_DISPO_MUTATION), lue une fois.
			bool MutationIlyana(const char *nom) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
					return v != nullptr ? NkString(v) : NkString();
				}();
				return m == nom;
			}

			/// Les façons d'écrire un verbe en tête de ligne, ramenées à l'orthographe de NkPlanAppLireVerbe.
			struct Forme {
					const char *ecrit;
					const char *verbe;
			};
			const Forme kFormes[] = {{"porte", "porte"},	   {"Porte", "porte"},		 {"PORTE", "porte"},	   {"fenetre", "fenetre"},
									 {"Fenetre", "fenetre"}, {"fenêtre", "fenetre"},	 {"Fenêtre", "fenetre"}, {"FENETRE", "fenetre"},
									 {"piece", "piece"},	   {"Piece", "piece"},		 {"pièce", "piece"},	   {"Pièce", "piece"},
									 {"PIECE", "piece"},	   {"cote", "cote"},		 {"Cote", "cote"},		   {"côte", "cote"},
									 {"COTE", "cote"}};

			bool LettreOuChiffre(char c) {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
			}
			/// « debut » est-il écrit en s ? n : sa longueur.
			bool CommencePar(const char *s, const char *debut, nk_size &n) {
				n = 0;
				while (debut[n]) {
					if (s[n] != debut[n])
						return false;
					++n;
				}
				return true;
			}
			/// Ce qui suit le verbe, jusqu'à la fin de la ligne ou à un guillemet, un accent grave, une parenthèse : les mots
			/// séparés d'une seule espace, sans la ponctuation de fin (« porte ch esc. » donne « ch esc »).
			NkString Suite(const char *s, const char *fin) {
				NkString r;
				bool espace = false;
				for (const char *c = s; c < fin; ++c) {
					const unsigned char u = static_cast<unsigned char>(*c);
					if (*c == '`' || *c == '"' || *c == '(' || *c == ')' || *c == '[' || *c == ']')
						break;
					if (u == 0xC2 && c + 1 < fin && (static_cast<unsigned char>(c[1]) == 0xBB || static_cast<unsigned char>(c[1]) == 0xAB))
						break; // « ou »
					if (u == 0xC2 && c + 1 < fin && static_cast<unsigned char>(c[1]) == 0xA0) { // espace insécable
						espace = !r.Empty();
						++c;
						continue;
					}
					if (*c == ' ' || *c == '\t') {
						espace = !r.Empty();
						continue;
					}
					if (espace)
						r += ' ';
					espace = false;
					r += *c;
				}
				while (!r.Empty()) {
					const char z = r.CStr()[r.Length() - 1];
					if (z != '.' && z != ',' && z != ';' && z != '!' && z != '?' && z != ':' && z != '\'')
						break;
					r = r.SubStr(0, r.Length() - 1);
				}
				return r;
			}
			/// La première ligne de la réponse, raccourcie, pour le refus.
			NkString Debut(const NkString &t) {
				NkString r;
				for (nk_size i = 0; i < t.Length() && r.Length() < 80; ++i) {
					const char c = t.CStr()[i];
					if (c == '\n' || c == '\r') {
						if (r.Empty())
							continue;
						break;
					}
					r += c;
				}
				return r;
			}
		} // namespace

		NkString NkPlanAppIlyanaConsigne(const NkPlanAppEtat &e, nk_int32 *pieces, nk_int32 *verbes) {
			NkString c = "Tu es Ilyana, l'assistante de NKPlan, un logiciel de plans de maisons. On te demande, en mots, un "
						 "changement du plan. Réponds par UNE SEULE ligne, sans aucun autre texte, dans l'une de ces formes "
						 "(les longueurs en unités : 1 m = 10000) :\n";
			static const char *const kLignes[] = {
				"porte <id> <id> : une porte de 0,90 m entre deux pièces qui se touchent",
				"porte <id> <nord|sud|est|ouest> : une porte vers le dehors, sur ce côté de la pièce",
				"fenetre <id> <nord|sud|est|ouest> : une fenêtre de 1,20 m sur ce côté de la pièce",
				"piece <type> <largeur> <profondeur> <nord|sud|est|ouest> <id> : une nouvelle pièce collée à ce côté de la pièce <id>",
				"cote <id> <largeur|profondeur> <valeur> : change une mesure de la pièce"};
			for (nk_size k = 0; k < sizeof(kLignes) / sizeof(kLignes[0]); ++k)
				c += NkString(kLignes[k]) + "\n";
			if (verbes)
				*verbes = 4; // porte, fenetre, piece, cote
			nk_int32 nb = 0;
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			if (n) {
				c += NkString("Le niveau montré : « ") + n->name + " ». Ses pièces (identifiant : nom, type, mesures du premier rectangle) :\n";
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					if (q.rects.Empty())
						continue;
					const plan::NkPlanRect &r = q.rects[0];
					c += NkString("- ") + q.id + " : « " + q.name + " », " + q.type + ", " + NkPlanAppMetres(r.x1 - r.x0) + " m × " +
						 NkPlanAppMetres(r.y1 - r.y0) + " m\n";
					++nb;
				}
			}
			c += "Les identifiants s'écrivent tels quels. Si le changement est impossible, réponds quand même par la ligne la plus proche.";
			if (pieces)
				*pieces = nb;
			return c;
		}

		bool NkPlanAppIlyanaDemander(NkPlanAppIlyana &ia, const NkPlanAppEtat &e, const char *phrase) {
			if (ia.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Attente)
				return false;
			ia.phrase = phrase ? NkString(phrase) : NkString();
			ia.reponse = NkString();
			ia.raison = NkString();
			ia.consigne = NkPlanAppIlyanaConsigne(e, &ia.consignePieces, &ia.consigneVerbes);
			// le banc : une réponse écrite d'avance, aucun réseau
			const char *ecrite = env::GetEnvVar("NK_PLAN_IA_REPONSE");
			if (ecrite && *ecrite) {
				ia.reponse = NkString(ecrite);
				++ia.envoisEcrits;
				ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Rendue;
				ia.aRendre = true;
				return true;
			}
			if (!ia.lus) {
				ia.dossier = converse::NkAIFolder();
				NkString actifId;
				converse::NkAIReadSettings(ia.dossier, ia.fournisseurs, actifId);
				ia.actif = 0;
				for (nk_size i = 0; i < ia.fournisseurs.Size(); ++i)
					if (ia.fournisseurs[i].id == actifId)
						ia.actif = static_cast<nk_int32>(i);
				ia.lus = true;
			}
			if (ia.fournisseurs.Empty()) {
				ia.raison = "Aucun modèle déclaré : les réglages des fournisseurs sont ceux de la famille (panneau IA de NkAnimaEditor, "
							"d'UnkenyEditor ou de NKCraft, « Réglages des fournisseurs »).";
				ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Echec;
				ia.aRendre = true;
				return true;
			}
			const converse::NkProviderSettings &r = ia.fournisseurs[static_cast<nk_size>(ia.actif)];
			converse::NkAIRequest q;
			q.nativeTools = false;
			converse::NkAIMessage s;
			s.role = converse::NkAIRole::NK_AIRole_System;
			s.text = ia.consigne;
			q.messages.PushBack(s);
			converse::NkAIMessage u;
			u.role = converse::NkAIRole::NK_AIRole_User;
			u.text = ia.phrase;
			q.messages.PushBack(u);
			NkString cle, pourquoi;
			(void)converse::NkAIReadKey(ia.dossier, r, cle);
			if (!ia.envoi.Launch(r, cle, q, pourquoi)) {
				ia.raison = pourquoi;
				ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Echec;
				ia.aRendre = true;
				return true;
			}
			++ia.demandes;
			ia.diag = NkString();
			ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Attente;
			return true;
		}

		bool NkPlanAppIlyanaTrame(NkPlanAppIlyana &ia) {
			if (ia.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Attente) {
				converse::NkAIResponse rep;
				if (ia.envoi.Harvest(rep)) {
					ia.diag = NkString(converse::NkAIDiagnosisName(rep.diag));
					if (rep.ok) {
						ia.reponse = rep.text;
						ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Rendue;
					} else {
						ia.raison = rep.error.Empty() ? NkString(converse::NkAIDiagnosisName(rep.diag)) : rep.error;
						ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Echec;
					}
					ia.aRendre = true;
				}
			}
			if (!ia.aRendre)
				return false;
			ia.aRendre = false;
			return true;
		}

		bool NkPlanAppIlyanaLire(const NkPlanAppEtat &e, const NkString &reponse, NkPlanAppProposition &p) {
			NkString premiere; // le premier refus d'une ligne qui commençait bien par un verbe
			const bool ignoree = MutationIlyana("ilyana_reponse_ignoree");
			const bool stricte = MutationIlyana("ilyana_lecture_stricte");
			const char *t = reponse.CStr();
			const nk_size total = reponse.Length();
			for (nk_size debut = 0; !ignoree && debut < total;) {
				nk_size fin = debut;
				while (fin < total && t[fin] != '\n' && t[fin] != '\r')
					++fin;
				const char *l = t + debut;
				const nk_size longueur = fin - debut;
				for (nk_size i = 0; i < longueur; ++i) {
					if (stricte && i > 0)
						break; // contre-épreuve : seule une ligne qui COMMENCE par le verbe, telle quelle
					if (i > 0 && LettreOuChiffre(l[i - 1]))
						continue;
					for (nk_size f = 0; f < sizeof(kFormes) / sizeof(kFormes[0]); ++f) {
						nk_size n = 0;
						if (!CommencePar(l + i, kFormes[f].ecrit, n) || i + n >= longueur || (l[i + n] != ' ' && l[i + n] != '\t'))
							continue;
						NkString ligne;
						if (stricte) {
							ligne = NkString(l).SubStr(0, longueur);
						} else {
							ligne = NkString(kFormes[f].verbe) + " " + Suite(l + i + n, l + longueur);
						}
						NkPlanAppProposition essai;
						essai.phrase = p.phrase;
						if (NkPlanAppLireVerbe(e, ligne.CStr(), essai)) {
							p = essai;
							p.comprise = true;
							p.compris = NkString("Ilyana : ") + p.compris;
							return true;
						}
						if (premiere.Empty())
							premiere = essai.raison;
					}
				}
				debut = fin + 1;
			}
			p.comprise = false;
			p.verbe = NkPlanAppVerbe::NK_PlanAppVerbe_Aucun;
			p.raison = NkString("Ilyana n'a pas rendu de verbe lisible") + (premiere.Empty() ? NkString() : NkString(" (") + premiere + ")") +
					   " : « " + Debut(reponse) + " »";
			return false;
		}

		bool NkPlanAppIlyanaAppliqueAussitot() {
			return MutationIlyana("ilyana_applique_aussitot");
		}

	} // namespace planapp
} // namespace nkentseu
