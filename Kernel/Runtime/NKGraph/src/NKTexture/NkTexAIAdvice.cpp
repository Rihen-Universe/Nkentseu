// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NKTexture/NkTexAIAdvice.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES PROPOSITIONS : des mots de la demande vers des commandes toutes faites. Un petit modele
// (3 milliards de parametres) COPIE bien une commande et en INVENTE mal une : « mate » lui donne
// « rugosite=-0.6 », « bleu nuit » un bleu de ciel. On lui montre donc ce que nos verbes savent
// faire de chaque mot ; il choisit, complete et ordonne. Un grand modele peut les ignorer.
//
// Le lexique est general (des adjectifs et des matieres courantes), jamais une phrase entiere.

#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexAI.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool StartsWith(const char *s, const char *d) {
				for (; *d; ++s, ++d)
					if (*s != *d)
						return false;
				return true;
			}

			bool Equals(const NkString &a, const char *b) {
				return a == NkString(b);
			}

			/// `m` repond-il a l'un des radicaux de « a|b!|c » ? « b! » : le mot entier.
			bool Answers(const NkString &m, const char *roots) {
				NkString r;
				for (const char *p = roots;; ++p) {
					if (*p && *p != '|') {
						r.Append(*p);
						continue;
					}
					const usize n = r.Length();
					if (n && (r[n - 1] == '!' ? m == NkString(r.CStr(), n - 1) : StartsWith(m.CStr(), r.CStr())))
						return true;
					r = NkString();
					if (!*p)
						return false;
				}
			}

			struct Input {
					const char *words; ///< radicaux ; « ! » : mot entier
					const char *command;
					const char *inverse; ///< « trop brillant », « moins brillant »
					const char *strong;	 ///< « completement mat »
					bool material;		 ///< l'adjectif doit porter sur la matiere (« des joints clairs » : non)
			};

			const Input kLexicon[] = {
				{"sombre|fonc|assombri|obscur", "variante lumiere=0.5", "variante lumiere=1.6", "variante lumiere=0.3",
				 true},
				{"clair|eclairci|pale!|pales!", "variante lumiere=1.5", "variante lumiere=0.6", "variante lumiere=2",
				 true},
				{"huil|verni|brill|mouill|cire!|ciree!|lustr|poli!|polie!|polis!|polies!|satin|laqu|patin|luisant",
				 "variante brillant=0.3", "variante mat=0.3", "variante brillant=0.6", false},
				{"mat!|mate!|mats!|mates!|sec!|seche!", "variante mat=0.3", "variante brillant=0.3", "variante mat=1",
				 false},
				{"vif!|vive!|vifs!|vives!|eclatant|intense", "variante saturation=1.5", "variante saturation=0.6",
				 "variante saturation=2", false},
				{"tern|delav|fane", "variante saturation=0.5", "variante saturation=1.4", "variante saturation=0.3",
				 false},
				{"chaud|chaleur|chaleureu|cosy!|cozy!", "variante chaleur=0.45", "variante chaleur=-0.35",
				 "variante chaleur=0.8", false},
				{"froid|glacial", "variante chaleur=-0.45", "variante chaleur=0.35", "variante chaleur=-0.8", false},
				{"rugueu|rapeu|granuleu|epais|dense!", "variante relief=1.8", "variante relief=0.5",
				 "variante relief=3", false},
				{"lisse", "variante relief=0.4", "variante relief=2", "variante relief=0.15", false},
				{"grossi|gros!|grosse!|grosses!|large", "variante taille=2", "variante taille=0.5", "variante taille=3",
				 false},
				{"fin!|fine!|fins!|fines!|petit", "variante taille=0.5", "variante taille=2", "variante taille=0.33",
				 false},
				{"relief|profond", "variante relief=2", "variante relief=0.5", "variante relief=3", false},
				{"use!|usee!|uses!|usees!|usure|abim|erafl",
				 "couche usure motif=aretes couleur=#9a8c78 quantite=0.15 rugosite=0.8", "", "", false},
				{"vieux!|vieil!|vieille!|vieilles!|ancien|antique",
				 "couche patine motif=taches couleur=#6b6254 quantite=0.2 rugosite=0.9 opacite=0.5", "", "", false},
				{"fissur|fendu|fendill|craquel|lezard",
				 "couche fissures motif=craquelures couleur=#2a241d quantite=0.05 rugosite=0.95 relief=-0.5", "", "",
				 false},
				{"veine!|veines!|veinure", "couche veines motif=veines couleur=#8d8f92 quantite=0.08", "", "", false},
				{"sale!|sales!|sali!|salie!|salis!|salies!|salete|crass|crade|encrass|poussier|tache!|taches!|tachee",
				 "couche salete motif=taches couleur=#6f6650 quantite=0.35 rugosite=0.95 opacite=0.5", "", "", false},
				{"rouill", "couche rouille motif=taches couleur=#8a4520 quantite=0.25 rugosite=0.9", "", "", false},
				{"mousse", "couche mousse motif=creux couleur=#4f6630 quantite=0.35 rugosite=0.95 relief=0.2", "", "",
				 false},
				{"lichen", "couche lichen motif=taches couleur=#a9a35c quantite=0.2 rugosite=0.95", "", "", false},
				{"neige|givre", "couche neige motif=creux couleur=#eef3f7 quantite=0.35 rugosite=0.8", "", "", false},
				{"raye!|rayee!|rayes!|rayees!|rayure|griff",
				 "couche rayures motif=rayures couleur=#d8d8d4 quantite=0.1 rugosite=0.6", "", "", false},
				{"coulure|couler|ruissel|humid|suint",
				 "couche coulures motif=coulures couleur=#2a2823 quantite=0.25 rugosite=0.5", "", "", false},
				{"brique",
				 "couche briques motif=briques couleur=#9a4630 quantite=0.85 echelle=4 rugosite=0.9 relief=0.5", "", "",
				 false},
				// « trop propre » demande le contraire ; « propre » tout seul retire les saletes posees (plus bas)
				{"propre|impeccab|immacul", "",
				 "couche salete motif=taches couleur=#6f6650 quantite=0.35 rugosite=0.95 opacite=0.5", "", false},
				{"neuf!|neuve!|neufs!|neuves!", "",
				 "couche usure motif=aretes couleur=#9a8c78 quantite=0.15 rugosite=0.8", "", false},
				{"unifor|monoton|regulier", "",
				 "couche patine motif=taches couleur=#6b6254 quantite=0.2 rugosite=0.9 opacite=0.5", "", false},
				{"fade!|fades!|morne|triste", "variante saturation=1.5", "variante saturation=1.5",
				 "variante saturation=2", false}, // « trop fade » : en veut plus
				{"plat!|plate!|plats!|plates!", "variante relief=0.4", "variante relief=2", "variante relief=0.15",
				 false},
				{"annul|defais|defaire", "annuler", "", "", false},
			};
			const char *const kElements = "lame|carreau|pierre|fil!|fils!|brique|planche|cellule|perle|feuille|brin|"
										  "maille|element|motif|galet|tuile|rang!|rangs!|caillou";
			/// Des noms qui sont d'abord une matiere : une couleur seulement apres un nom de couleur.
			const char *const kMaterials = "mousse!|rouille!|rust!|terre!|sable!|sand!|brique!|cuivre!|bronze!|or!|"
										   "gold!|argent!|silver!|creme!|chocolat!";

			/// Le nom de couleur que porte `m` au feminin ou au pluriel ; rend faux si ce n'en est pas un.
			bool Color(const NkString &m, NkString &name, float32 c[3]) {
				NkString e = m;
				static const char *const kDerivatives[][2] = {
					{"rougeat", "rouge"},  {"rougeo", "rouge"},	 {"bleut", "bleu_clair"}, {"verdat", "vert"},
					{"jaunat", "jaune"},   {"jauni", "ivoire"},	 {"noirat", "noir"},	  {"noirci", "noir"},
					{"blanchat", "blanc"}, {"blanchi", "blanc"}, {"grisat", "gris"},	  {"brunat", "brun"},
					{"orange", "orange"},  {"rosat", "rose"},	 {"dore", "or"},		  {"argente", "argent"}};
				for (auto &d : kDerivatives) // « rougeoyant », « bleute », « doree »
					if (StartsWith(m.CStr(), d[0])) {
						name = NkString(d[1]);
						return NkTexReadColor(d[1], c);
					}
				for (int32 turn = 0; turn < 4 && e.Length() > 2; ++turn) {
					if (turn == 1) {
						const char f = e[e.Length() - 1];
						if (f == 's' || f == 'x')
							e = NkString(e.CStr(), e.Length() - 1);
					} else if (turn == 2) {
						if (Equals(e, "blanche"))
							e = NkString("blanc");
						else if (Equals(e, "violette"))
							e = NkString("violet");
						else if (e[e.Length() - 1] == 'e')
							e = NkString(e.CStr(), e.Length() - 1);
					} else if (turn == 3 && Equals(e, "gri")) // « grise » et « gris » : le s est du mot
						e = NkString("gris");
					if (NkTexReadColor(e.CStr(), c)) {
						name = e;
						return true;
					}
				}
				return false;
			}

			/// Ce qu'on fait, jamais ce qu'on voit : « je les veux vert », « rends le bleu » n'est pas une couche «
			/// veux ».
			const char *const kVerbs = "veux|veut|voud|aimer|souhait|prefer|fais!|fait!|faire!|rend|mets!|met!|mett|"
									   "pass|pein|repein|teins!|teind|color|chang|soit!|sois!|soient!|tourn|devien";
			/// Enlever. « ni » prolonge : « sans usure ni tache ».
			const char *const kRemove = "enlev|retir|supprim|efface|ote!|otes!|oter!|sans!|ni!|gomme|vire!|vires!|"
										"virer!|virez!|degag|elimin|nettoi|nettoy|debarrass|arrach";
			const char *const kPlace = "ajout|rajout|mets!|met!|mett|pose!|poser!|fais!|rend!|rends!";

			/// Le melange qui pose les carreaux (pierres, briques) sur leur joint : son `fond` EST le joint.
			NkString JointOf(const NkTexDocument &d) {
				const graph::NkNodeGraph &g = d.Graph();
				for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
					const graph::NkNode *n = g.RawNodeAt(i);
					if (!n || !n->alive || !Equals(n->type, "melange") ||
						g.IncomingOf(n->id, n->FindSocket("fond", graph::NkSocketDir::NK_SocketDir_Input)))
						continue;
					const graph::NkGraphValue *v =
						g.SocketDefault(n->id, "fond", graph::NkSocketDir::NK_SocketDir_Input);
					const graph::NkLink *l =
						g.IncomingOf(n->id, n->FindSocket("masque", graph::NkSocketDir::NK_SocketDir_Input));
					if (!v || v->numbers.Size() < 3)
						continue;
					for (int32 step = 0; l && step < 4; ++step) { // directement, ou a travers un seuil
						const graph::NkNode *q = g.Find(l->fromNode);
						if (Equals(q->type, "briques") || Equals(q->type, "cellules"))
							return n->label;
						l = g.IncomingOf(q->id, 0);
					}
				}
				return NkString();
			}

			/// Le premier noeud dont le nom commence par `word` (sans son pluriel), ou vide.
			bool ANode(const NkTexDocument &d, const NkString &word) {
				NkString m = word;
				if (m.Length() > 3 && (m[m.Length() - 1] == 's' || m[m.Length() - 1] == 'x'))
					m = NkString(m.CStr(), m.Length() - 1);
				for (uint32 i = 0; i < d.Graph().RawNodeCount() && m.Length() > 2; ++i)
					if (const graph::NkNode *n = d.Graph().RawNodeAt(i))
						if (n->alive && StartsWith(NkTexNormalize(n->label.CStr()).CStr(), m.CStr()))
							return true;
				return false;
			}
		} // namespace

		void NkTexAISuggestions(const NkTexDocument &doc, const char *request, NkVector<NkString> &out, bool create,
								bool *approach) {
			out.Clear();
			const graph::NkNodeGraph &g = doc.Graph();
			const NkString p = NkTexAIReadSentence(request);
			const NkTexPreset *base = create ? NkTexNearestPreset(p.CStr()) : NkTexNearestPreset(doc.Title().CStr());
			if (approach)
				*approach = false;
			NkVector<NkString> w;
			NkVector<bool> cut; // une virgule ou un point avant ce mot
			{
				NkString word;
				bool c = true;
				for (const char *s = p.CStr();; ++s) {
					if ((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9')) {
						word.Append(*s);
						continue;
					}
					if (word.Length()) {
						w.PushBack(word);
						cut.PushBack(c);
						c = false;
					}
					word = NkString();
					c = c || *s == ',' || *s == '.' || *s == ':' || *s == ';';
					if (!*s)
						break;
				}
			}
			const usize N = w.Size();
			/// Une ligne par cle : « mat=0.3 » puis « mat=1 », la seconde prend la place.
			auto Propose = [&](const NkString &l) {
				const char *e = l.CStr();
				usize n = 0;
				while (e[n] && e[n] != '=' && !(StartsWith(e, "couche ") && n > 7 && e[n] == ' '))
					++n;
				for (usize i = 0; i < out.Size(); ++i)
					if (StartsWith(out[i].CStr(), NkString(e, n).CStr())) {
						out[i] = l;
						return;
					}
				out.PushBack(l);
			};
			/// Le mot nomme-t-il la matiere elle-meme ? (un mot cle de la bibliotheque, ou « matiere »)
			auto Material = [&](const NkString &m) {
				return Answers(m, "matiere|texture|surface|tout!|toute!|le!|la!|les!|ce!|cette!") ||
					   NkTexNearestPreset(m.CStr()) != nullptr;
			};

			// ── Revenir en arriere, et rien d'autre ─────────────────────────────────
			for (usize i = 0; i < N && !create; ++i)
				if (Answers(w[i], "annul|defais|defaire|undo") ||
					(Equals(w[i], "avant") && i && Answers(w[i - 1], "comme|etait|etat|d!")) ||
					(Answers(w[i], "revien|revenir|retour|reviens") && i + 1 < N &&
					 Answers(w[i + 1], "a!|en!|au!|arriere")) ||
					(Answers(w[i], kRemove) && i + 3 < N && Equals(w[i + 1], "ce") && Equals(w[i + 2], "que") &&
					 Answers(w[i + 3], "tu!|j!|on!|l!"))) { // « enleve ce que tu viens de faire »
					out.PushBack(NkString("annuler"));
					return;
				}

			// ── Une matiere cassee : les fils que « erreurs » propose ───────────────
			for (usize i = 0; i < N; ++i)
				if (Answers(w[i], "corrig|repar|gris!|grise!|defaut|problem|remet|perdu|disparu|casse|bizarre") ||
					(Equals(w[i], "plus") && i && (Equals(w[i - 1], "a") || Equals(w[i - 1], "y")))) {
					NkString r;
					NkTexDocument d = doc;
					d.host = NkTexHost();
					d.Execute("erreurs", r);
					for (const char *s = r.CStr(); *s; ++s)
						if (StartsWith(s, "\xC2\xAB relier ")) { // « relier a -> b »
							NkString l;
							for (s += 3; *s && !StartsWith(s, " \xC2\xBB"); ++s)
								l.Append(*s);
							Propose(l);
							if (!*s)
								break;
						}
					break;
				}
			if (out.Size())
				return; // reparer, et rien d'autre : « toute grise » n'est pas une couleur voulue

			// ── Enlever : une couche, un reglage du meme nom, un noeud ──────────────
			NkVector<bool> taken;
			taken.Resize(N, false);
			for (usize i = 0; i < N; ++i) {
				if (!Answers(w[i], kRemove))
					continue;
				for (usize j = i + 1; j < N && j < i + 5 && !cut[j] && !Answers(w[j], kPlace); ++j) {
					NkString m = w[j];
					if (m.Length() > 3 && m[m.Length() - 1] == 's')
						m = NkString(m.CStr(), m.Length() - 1);
					if (m.Length() < 3 || Answers(m, "les!|des!|une!"))
						continue;
					NkString l;
					for (int32 turn = 0; turn < 3 && l.Empty(); ++turn)
						for (uint32 k = 0; k < g.RawNodeCount() && l.Empty(); ++k) {
							const graph::NkNode *n = g.RawNodeAt(k);
							const NkTexKind *nat = n && n->alive ? NkTexFindKind(n->type.CStr()) : nullptr;
							if (!nat || NkString(nat->key) == NkString("sortie"))
								continue;
							if (turn == 0) {
								const graph::NkGraphValue *v = g.FindProp(n->id, NK_TP_GROUP);
								const NkString gr = v ? NkTexNormalize(v->text.CStr()) : NkString();
								if (!gr.Empty() && StartsWith(gr.CStr(), m.CStr()))
									l = NkString("retirer ") + gr;
							} else if (turn == 1) {
								for (uint32 q = 0; q < nat->nSettings; ++q)
									if (m == NkString(nat->settings[q].name))
										l = NkString("regler ") + n->label + NkString(" ") + m + NkString("=0");
							} else if (StartsWith(NkTexNormalize(n->label.CStr()).CStr(), m.CStr()))
								l = NkString("retirer ") + n->label;
						}
					if (!l.Empty()) {
						Propose(l);
						taken[j] = true;
						continue;
					}
					// rien de ce nom : surtout ne pas l'AJOUTER. « sans brillance » : le contraire ; « sans tache » :
					// rien
					for (const Input &e : kLexicon)
						if (!taken[j] && e.command[0] && Answers(w[j], e.words)) {
							taken[j] = true;
							if (e.inverse[0] && !Answers(w[i], "nettoi|nettoy"))
								Propose(NkString(e.inverse));
						}
				}
			}
			// ── « blanc comme neige », « lisse comme du verre » : une comparaison, pas une couche de neige ─
			for (usize i = 1; i + 1 < N; ++i) {
				float32 c[3];
				NkString name;
				bool said = Equals(w[i], "comme") && Color(w[i - 1], name, c);
				for (const Input &e : kLexicon)
					said = said || (Equals(w[i], "comme") && Answers(w[i - 1], e.words));
				for (usize j = i + 1; said && j < N && j < i + 4 && !cut[j]; ++j) {
					taken[j] = true;
					if (!Answers(w[j], "le!|la!|l!|un!|une!|du!|de!|des!|d!"))
						break;
				}
			}
			// ── « des dalles de marbre » : la matiere, et les joints du dallage ────
			for (usize i = 0; i + 2 < N && create; ++i) {
				const NkTexPreset *m =
					Answers(w[i], "dalle|dallage|carreau|carrelage|pave") && Answers(w[i + 1], "de!|en!|d!")
						? NkTexNearestPreset(w[i + 2].CStr())
						: nullptr;
				if (m && m == base && !Answers(w[i], m->key) &&
					!Answers(NkString(m->key), "carrelage|briques|tuiles|perles|indigo|vannerie|pierre|gravier"))
					Propose(
						NkString("couche joints motif=quadrillage couleur=#8f8a82 echelle=3 rugosite=0.9 relief=-0.2"));
			}
			// ── « propre », « comme neuf » : les saletes posees s'en vont ───────────
			for (usize i = 0; i < N && !create; ++i) {
				if (!Answers(w[i], "propre|impeccab|immacul|neuf!|neuve!|nettoi|nettoy") ||
					(i && Answers(w[i - 1], "trop!|pas!|moins!")))
					continue;
				for (uint32 k = 0; k < g.RawNodeCount(); ++k) {
					const graph::NkNode *n = g.RawNodeAt(k);
					const graph::NkGraphValue *v = n && n->alive ? g.FindProp(n->id, NK_TP_GROUP) : nullptr;
					const NkString gr = v ? NkTexNormalize(v->text.CStr()) : NkString();
					if (!gr.Empty() && Answers(gr, "sale|salis|usure|patine|rouille|tache|poussiere|rayure|coulure|"
												   "lichen|fissure|crasse|boue"))
						Propose(NkString("retirer ") + gr);
				}
			}

			// ── Les couleurs nommees ────────────────────────────────────────────────
			NkVector<NkTexRampStop> hues; // celles qui vont a toute la matiere : « rouge et noir »
			for (usize i = 0; i < N; ++i) {
				float32 c[3], q[3];
				NkString name, rest;
				if (taken[i] || !Color(w[i], name, c) || Answers(name, kMaterials))
					continue;
				usize end = i;
				if (i + 1 < N && !cut[i + 1]) {
					NkString two = name + NkString("_") + w[i + 1];
					if (NkTexReadColor(two.CStr(), q) || Color(w[i + 1], rest, q)) { // bleu nuit ; rouge bordeaux
						for (int32 k = 0; k < 3; ++k)
							c[k] = q[k];
						end = i + 1;
					} else if (Answers(w[i + 1], "fonc|sombre|clair|pale")) {
						NkTexTint(c, 0.f, 1.f, Answers(w[i + 1], "fonc|sombre") ? 0.35f : 2.f, q);
						for (int32 k = 0; k < 3; ++k)
							c[k] = q[k] > 1.f ? 1.f : q[k];
						end = i + 1;
					}
				}
				for (usize k = i; k <= end; ++k)
					taken[k] = true;
				// A quoi va-t-elle ? « des joints gris » : aux joints ; « du lin gris », « en gris » : a tout.
				usize a = i;
				while (a > 0 && !cut[a] &&
					   Answers(w[a - 1],
							   "bien!|tres!|plus!|peu!|un!|tout!|toute!|assez!|bien!|vieux!|vieille!|couleur!|de!"))
					--a;
				const NkString joint = a > 0 && Answers(w[a - 1], "joint") ? JointOf(doc) : NkString();
				// un nom qu'on ne connait pas, dans une creation : c'est la matiere elle-meme (« une nappe rouge »)
				const bool unknown =
					create && a > 0 && !Answers(w[a - 1], "joint") && !NkTexOverlayPattern(w[a - 1].CStr()) &&
					!(a > 1 && Answers(w[a - 2], "avec|et!")) && !(a > 2 && Answers(w[a - 3], "avec|et!"));
				bool lexicon = false;
				for (const Input &e : kLexicon)
					lexicon = lexicon || (a > 0 && StartsWith(e.command, "couche ") && Answers(w[a - 1], e.words));
				const bool all = a == 0 || cut[a] || Answers(w[a - 1], kVerbs) || Equals(w[a - 1], "en") ||
								 Equals(w[a - 1], "et") || Material(w[a - 1]) ||
								 (a > 0 && joint.Empty() && ANode(doc, w[a - 1])) || (unknown && !lexicon);
				if (approach && end + 1 < N && !cut[end + 1] && !NkTexAIEmptyWord(w[end + 1].CStr()) &&
					!Material(w[end + 1]) && !Color(w[end + 1], rest, q))
					*approach = true; // « vert amande » : on ne connait que « vert », un modele saura peut-etre mieux
				NkString l;
				if (all) {
					NkTexRampStop t;
					for (int32 k = 0; k < 3; ++k)
						t.c[k] = c[k];
					hues.PushBack(t);
				} else if (!joint.Empty()) {
					Propose(NkString("regler ") + joint + NkString(" fond=") + NkTexWriteColor(c));
				} else {
					// la couleur va a la couche que le meme mot propose (« briques rouges ») ou s'annonce seule
					const char *pattern = NkTexOverlayPattern(w[a - 1].CStr());
					const bool end2 = pattern && (StartsWith(pattern, "veines") || StartsWith(pattern, "craquelures"));
					l = NkString("couche ") + w[a - 1] + NkString(" motif=") + NkString(pattern ? pattern : "taches") +
						NkString(" couleur=") + NkTexWriteColor(c) +
						NkString(end2 ? " quantite=0.08" : " quantite=0.25");
					for (const Input &e : kLexicon)
						if (StartsWith(e.command, "couche ") && Answers(w[a - 1], e.words)) {
							const char *s = e.command;
							l = NkString();
							while (*s && !StartsWith(s, "couleur="))
								l.Append(*s++);
							l.Append("couleur=");
							l.Append(NkTexWriteColor(c));
							while (*s && *s != ' ')
								++s;
							l.Append(s);
							taken[a - 1] = true;
						}
					if (Answers(w[a - 1], "joint")) // le joint est DESSOUS : la couleur du fond
						l = NkString("regler sortie couleur=") + NkTexWriteColor(c);
					Propose(l);
				}
			}

			if (hues.Size() == 1) { // une couleur : elle-meme, son ombre et sa lumiere
				const float32 *c = hues[0].c;
				float32 s[3], h[3];
				NkTexTint(c, 0.f, 1.f, 0.55f, s);
				NkTexTint(c, 0.f, 1.f, 1.5f, h);
				for (float32 &x : h)
					x = x > 1.f ? 1.f : x;
				Propose(NkString("palette ") + NkTexWriteColor(s) + NkString(" ") + NkTexWriteColor(c) + NkString(" ") +
						NkTexWriteColor(h));
			} else if (hues.Size() >= 2) { // deux couleurs : l'une, leur milieu, l'autre
				const float32 *c = hues[0].c, *q = hues[1].c;
				const float32 m[3] = {0.5f * (c[0] + q[0]), 0.5f * (c[1] + q[1]), 0.5f * (c[2] + q[2])};
				NkString l = NkString("palette ") + NkTexWriteColor(c) + NkString(" ") + NkTexWriteColor(m);
				for (usize k = 1; k < hues.Size() && k < 6; ++k)
					l = l + NkString(" ") + NkTexWriteColor(hues[k].c);
				Propose(l);
			}

			// ── Une autre matiere, par-dessus (« avec du lierre », « ajoute du gravier ») ─
			for (usize i = 1; i < N; ++i) {
				const NkTexPreset *m = taken[i] || cut[i] ? nullptr : NkTexNearestPreset(w[i].CStr());
				if (!m || m == base ||
					Answers(w[i], "verni|laqu|glacis")) // une finition : l'eclat, deja dit par le lexique
					continue;
				bool lexicon = false, link = false;
				for (const Input &e : kLexicon)
					lexicon = lexicon || (StartsWith(e.command, "couche ") && Answers(w[i], e.words));
				for (usize j = i; j > 0 && j + 4 > i && !lexicon; --j) {
					link = link ||
						   Answers(w[j - 1], "avec|couvert|recouv|parsem|envahi|plein|ajout|rajout|mets!|met!|pose");
					if (link || cut[j - 1] || (j < i && NkTexNearestPreset(w[j - 1].CStr())))
						break;
				}
				if (lexicon || !link)
					continue;
				const char *pattern = "taches";
				for (usize j = i + 1; j < N && j < i + 6; ++j)
					pattern = Answers(w[j], "creux|fente|joint|fissure|interstice")
								  ? "creux"
								  : (Answers(w[j], "bord!|bords!|coin|arete") ? "aretes" : pattern);
				Propose(NkString("couche ") + w[i] + NkString(" matiere=") + NkString(m->key) + NkString(" motif=") +
						NkString(pattern) + NkString(" quantite=0.4"));
				taken[i] = true;
			}

			// ── Plus ou moins d'elements ────────────────────────────────────────────
			for (usize i = 0; i + 2 < N; ++i)
				if ((Equals(w[i], "plus") || Equals(w[i], "moins") || Equals(w[i], "trop")) &&
					(Equals(w[i + 1], "de") || Equals(w[i + 1], "d")) && Answers(w[i + 2], kElements)) {
					Propose(NkString(Equals(w[i], "plus") ? "variante nombre=2" : "variante nombre=0.5"));
					taken[i] = taken[i + 2] = true;
				}

			// ── Les adjectifs et les matieres ───────────────────────────────────────
			for (usize i = 0; i < N; ++i) {
				if (taken[i])
					continue;
				if (i + 1 < N && Answers(w[i], "tache!|taches!|trace!|traces!") && Answers(w[i + 1], "de!|d!"))
					continue; // « des taches de rouille » : la rouille est la matiere, les taches sont son dessin
				for (const Input &e : kLexicon) {
					if (!Answers(w[i], e.words))
						continue;
					if (StartsWith(e.command, "couche ") && create) { // « une terre craquelee » : la matiere l'est deja
						NkString c2(w[i].CStr(), w[i].Length() > 6 ? 6 : w[i].Length());
						if ((base && StartsWith(base->key, c2.CStr())) || ANode(doc, c2))
							break;
					}
					bool too = false, strong = false, step = false, enough = false, few = false;
					usize a = i;
					for (; a > 0 && !cut[a] &&
						   Answers(w[a - 1], "plus!|trop!|tres!|un!|peu!|moins!|assez!|pas!|tout!|toute!|tous!|toutes!|"
											 "completement|totalement|entierement|bien!|et!|le!|la!|son!|sa!");
						 --a) {
						too = too || Equals(w[a - 1], "trop") || Equals(w[a - 1], "moins");
						strong =
							strong ||
							Answers(w[a - 1], "completement|totalement|entierement|tres!|tout!|toute!|tous!|toutes!");
						step = step || Equals(w[a - 1], "pas");
						enough = enough || Equals(w[a - 1], "assez");
						few = few || Equals(w[a - 1], "peu");
					}
					too = (too || step) && !(step && enough); // « pas assez brillant » en veut plus
					if (i + 1 < N && !cut[i + 1] && (Equals(w[i + 1], "trop") || Equals(w[i + 1], "moins")))
						too = true;
					if (e.material && a == i && !cut[i] &&
						!(i && Material(w[i - 1]))) { // « des joints clairs » : la clarte est celle des joints, et un
													  // joint est le FOND
						if (Answers(w[i - 1], "joint")) {
							const NkString j = JointOf(doc);
							Propose((j.Empty() ? NkString("regler sortie couleur=")
											   : NkString("regler ") + j + NkString(" fond=")) +
									NkString(Answers(w[i], "clair|pale") ? "#d8d2c4" : "#2b2825"));
						}
						break;
					}
					NkString l(too && e.inverse[0] ? e.inverse : (strong && e.strong[0] ? e.strong : e.command));
					if (l.Empty())
						break;
					const NkString::SizeType orElse = l.Find(" quantite=", 0);
					if ((few || (strong && !too)) &&
						orElse != NkString::npos) { // « un peu sale » : moitie moins de taches ; « toute rouillee » :
													// bien plus
						float32 x = 0.f;
						NkString v;
						const char *s = l.CStr() + orElse + 10;
						for (; *s && *s != ' '; ++s)
							v.Append(*s);
						if (NkTexReadNumber(v.CStr(), x))
							l = NkString(l.CStr(), (usize)orElse + 10u) +
								NkTexWriteNumber(
									few ? (x * 0.6f > 0.04f ? math::NkFloor(x * 60.f + 0.5f) / 100.f : x)
										: (x < 0.1f ? 2.f * x
													: (x * 2.5f > 0.75f ? 0.75f
																		: math::NkFloor(x * 250.f + 0.5f) / 100.f))) +
								NkString(s);
					}
					Propose(l);
					break;
				}
			}
		}

		bool NkTexAIKnownWord(const char *m, const char *sentence) {
			const NkString word(m), p(sentence ? sentence : "");
			NkString name, what;
			float32 c[3];
			bool su = NkTexAIEmptyWord(word.CStr()) || Color(word, name, c) || NkTexNearestPreset(word.CStr()) ||
					  NkTexOverlayPattern(word.CStr()) || NkTexAIImpossible(word.CStr(), what) ||
					  Answers(word, kElements) || Answers(word, kVerbs) || Answers(word, kRemove) ||
					  (p.Length() && NkTexAICompose(p.CStr(), word.CStr())) ||
					  Answers(word, "enlev|retir|supprim|efface|joint|corrig|repar|fonc|completement|totalement|"
									"entierement|creux|bord!|bords!|couvert|recouv");
			for (const Input &e : kLexicon)
				su = su || Answers(word, e.words);
			return su;
		}

		void NkTexAIUnknownWords(const char *sentence, NkVector<NkString> &out) {
			out.Clear();
			const NkString p = NkTexAIReadSentence(sentence);
			NkString word;
			bool usage = false; // « pour la chambre d'amis » : a quoi elle sert, pas ce qu'on voit
			for (const char *s = p.CStr();; ++s) {
				if ((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9')) {
					word.Append(*s);
					continue;
				}
				const bool su = NkTexAIKnownWord(word.CStr(), p.CStr());
				usage = usage || Equals(word, "pour");
				if (!su && !usage)
					out.PushBack(word);
				usage = usage && *s != ',' && *s != '.' && *s != ';';
				word = NkString();
				if (!*s)
					return;
			}
		}

	} // namespace textures
} // namespace nkentseu
