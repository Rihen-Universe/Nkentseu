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
			bool MutationIlyana(const char *name) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
					return v != nullptr ? NkString(v) : NkString();
				}();
				return m == name;
			}

			/// Les façons d'écrire un verbe en tête de ligne, ramenées à l'orthographe de NkPlanAppParseVerb.
			struct Shape {
					const char *written;
					const char *verb;
			};
			const Shape kShapes[] = {{"porte", "porte"},	   {"Porte", "porte"},		 {"PORTE", "porte"},	   {"fenetre", "fenetre"},
									 {"Fenetre", "fenetre"}, {"fenêtre", "fenetre"},	 {"Fenêtre", "fenetre"}, {"FENETRE", "fenetre"},
									 {"piece", "piece"},	   {"Piece", "piece"},		 {"pièce", "piece"},	   {"Pièce", "piece"},
									 {"PIECE", "piece"},	   {"cote", "cote"},		 {"Cote", "cote"},		   {"côte", "cote"},
									 {"COTE", "cote"}};

			bool LetterOrDigit(char c) {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
			}
			/// « debut » est-il écrit en s ? n : sa longueur.
			bool StartsWith(const char *s, const char *start, nk_size &n) {
				n = 0;
				while (start[n]) {
					if (s[n] != start[n])
						return false;
					++n;
				}
				return true;
			}
			/// Ce qui suit le verbe, jusqu'à la fin de la ligne ou à un guillemet, un accent grave, une parenthèse : les mots
			/// séparés d'une seule espace, sans la ponctuation de fin (« porte ch esc. » donne « ch esc »).
			NkString Tail(const char *s, const char *end) {
				NkString r;
				bool space = false;
				for (const char *c = s; c < end; ++c) {
					const unsigned char u = static_cast<unsigned char>(*c);
					if (*c == '`' || *c == '"' || *c == '(' || *c == ')' || *c == '[' || *c == ']')
						break;
					if (u == 0xC2 && c + 1 < end && (static_cast<unsigned char>(c[1]) == 0xBB || static_cast<unsigned char>(c[1]) == 0xAB))
						break; // « ou »
					if (u == 0xC2 && c + 1 < end && static_cast<unsigned char>(c[1]) == 0xA0) { // espace insécable
						space = !r.Empty();
						++c;
						continue;
					}
					if (*c == ' ' || *c == '\t') {
						space = !r.Empty();
						continue;
					}
					if (space)
						r += ' ';
					space = false;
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
			NkString Start(const NkString &t) {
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

		NkString NkPlanAppIlyanaInstruction(const NkPlanAppState &e, nk_int32 *rooms, nk_int32 *verbs) {
			NkString c = "Tu es Ilyana, l'assistante de NKPlan, un logiciel de plans de maisons. On te demande, en mots, un "
						 "changement du plan. Réponds par UNE SEULE ligne, sans aucun autre texte, dans l'une de ces formes "
						 "(les longueurs en unités : 1 m = 10000) :\n";
			static const char *const kLines[] = {
				"porte <id> <id> : une porte de 0,90 m entre deux pièces qui se touchent",
				"porte <id> <nord|sud|est|ouest> : une porte vers le dehors, sur ce côté de la pièce",
				"fenetre <id> <nord|sud|est|ouest> : une fenêtre de 1,20 m sur ce côté de la pièce",
				"piece <type> <largeur> <profondeur> <nord|sud|est|ouest> <id> : une nouvelle pièce collée à ce côté de la pièce <id>",
				"cote <id> <largeur|profondeur> <valeur> : change une mesure de la pièce"};
			for (nk_size k = 0; k < sizeof(kLines) / sizeof(kLines[0]); ++k)
				c += NkString(kLines[k]) + "\n";
			if (verbs)
				*verbs = 4; // porte, fenetre, piece, cote
			nk_int32 count = 0;
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (n) {
				c += NkString("Le niveau montré : « ") + n->name + " ». Ses pièces (identifiant : nom, type, mesures du premier rectangle) :\n";
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					if (q.rects.Empty())
						continue;
					const plan::NkPlanRect &r = q.rects[0];
					c += NkString("- ") + q.id + " : « " + q.name + " », " + q.type + ", " + NkPlanAppMeters(r.x1 - r.x0) + " m × " +
						 NkPlanAppMeters(r.y1 - r.y0) + " m\n";
					++count;
				}
			}
			c += "Les identifiants s'écrivent tels quels. Si le changement est impossible, réponds quand même par la ligne la plus proche.";
			if (rooms)
				*rooms = count;
			return c;
		}

		bool NkPlanAppIlyanaAsk(NkPlanAppIlyana &ia, const NkPlanAppState &e, const char *phrase) {
			if (ia.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Waiting)
				return false;
			ia.phrase = phrase ? NkString(phrase) : NkString();
			ia.reply = NkString();
			ia.reason = NkString();
			ia.instruction = NkPlanAppIlyanaInstruction(e, &ia.roomsInstruction, &ia.verbsInstruction);
			// le banc : une réponse écrite d'avance, aucun réseau
			const char *written = env::GetEnvVar("NK_PLAN_IA_REPONSE");
			if (written && *written) {
				ia.reply = NkString(written);
				++ia.scriptedReplies;
				ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Delivered;
				ia.toDeliver = true;
				return true;
			}
			if (!ia.read) {
				ia.folder = converse::NkAIFolder();
				NkString activeId;
				converse::NkAIReadSettings(ia.folder, ia.providers, activeId);
				ia.active = 0;
				for (nk_size i = 0; i < ia.providers.Size(); ++i)
					if (ia.providers[i].id == activeId)
						ia.active = static_cast<nk_int32>(i);
				ia.read = true;
			}
			if (ia.providers.Empty()) {
				ia.reason = "Aucun modèle déclaré : les réglages des fournisseurs sont ceux de la famille (panneau IA de NkAnimaEditor, "
							"d'UnkenyEditor ou de NKCraft, « Réglages des fournisseurs »).";
				ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Failure;
				ia.toDeliver = true;
				return true;
			}
			const converse::NkProviderSettings &r = ia.providers[static_cast<nk_size>(ia.active)];
			converse::NkAIRequest q;
			q.nativeTools = false;
			converse::NkAIMessage s;
			s.role = converse::NkAIRole::NK_AIRole_System;
			s.text = ia.instruction;
			q.messages.PushBack(s);
			converse::NkAIMessage u;
			u.role = converse::NkAIRole::NK_AIRole_User;
			u.text = ia.phrase;
			q.messages.PushBack(u);
			NkString key, pourquoi;
			(void)converse::NkAIReadKey(ia.folder, r, key);
			if (!ia.chatSend.Launch(r, key, q, pourquoi)) {
				ia.reason = pourquoi;
				ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Failure;
				ia.toDeliver = true;
				return true;
			}
			++ia.requests;
			ia.diag = NkString();
			ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Waiting;
			return true;
		}

		bool NkPlanAppIlyanaFrame(NkPlanAppIlyana &ia) {
			if (ia.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Waiting) {
				converse::NkAIResponse rep;
				if (ia.chatSend.Harvest(rep)) {
					ia.diag = NkString(converse::NkAIDiagnosisName(rep.diag));
					if (rep.ok) {
						ia.reply = rep.text;
						ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Delivered;
					} else {
						ia.reason = rep.error.Empty() ? NkString(converse::NkAIDiagnosisName(rep.diag)) : rep.error;
						ia.phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Failure;
					}
					ia.toDeliver = true;
				}
			}
			if (!ia.toDeliver)
				return false;
			ia.toDeliver = false;
			return true;
		}

		bool NkPlanAppIlyanaParse(const NkPlanAppState &e, const NkString &reply, NkPlanAppProposition &p) {
			NkString first; // le premier refus d'une ligne qui commençait bien par un verbe
			const bool ignored = MutationIlyana("ilyana_reponse_ignoree");
			const bool stricte = MutationIlyana("ilyana_lecture_stricte");
			const char *t = reply.CStr();
			const nk_size total = reply.Length();
			for (nk_size start = 0; !ignored && start < total;) {
				nk_size end = start;
				while (end < total && t[end] != '\n' && t[end] != '\r')
					++end;
				const char *l = t + start;
				const nk_size length = end - start;
				for (nk_size i = 0; i < length; ++i) {
					if (stricte && i > 0)
						break; // contre-épreuve : seule une ligne qui COMMENCE par le verbe, telle quelle
					if (i > 0 && LetterOrDigit(l[i - 1]))
						continue;
					for (nk_size f = 0; f < sizeof(kShapes) / sizeof(kShapes[0]); ++f) {
						nk_size n = 0;
						if (!StartsWith(l + i, kShapes[f].written, n) || i + n >= length || (l[i + n] != ' ' && l[i + n] != '\t'))
							continue;
						NkString line;
						if (stricte) {
							line = NkString(l).SubStr(0, length);
						} else {
							line = NkString(kShapes[f].verb) + " " + Tail(l + i + n, l + length);
						}
						NkPlanAppProposition trial;
						trial.phrase = p.phrase;
						if (NkPlanAppParseVerb(e, line.CStr(), trial)) {
							p = trial;
							p.comprise = true;
							p.compris = NkString("Ilyana : ") + p.compris;
							return true;
						}
						if (first.Empty())
							first = trial.reason;
					}
				}
				start = end + 1;
			}
			p.comprise = false;
			p.verb = NkPlanAppVerb::NK_PlanAppVerb_None;
			p.reason = NkString("Ilyana n'a pas rendu de verbe lisible") + (first.Empty() ? NkString() : NkString(" (") + first + ")") +
					   " : « " + Start(reply) + " »";
			return false;
		}

		bool NkPlanAppIlyanaAppliesImmediately() {
			return MutationIlyana("ilyana_applique_aussitot");
		}

	} // namespace planapp
} // namespace nkentseu
