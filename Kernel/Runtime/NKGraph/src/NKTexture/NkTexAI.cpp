// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAI.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La consigne, la lecture d'une reponse, et la session (voir NkTexAI.h). Les mots de la
// consigne sont REGLES SUR LE MODELE LE PLUS FAIBLE (llama3.2:3b) : des verbes qui font une
// chose entiere, des exemples plutot que des explications.

#include "NKTexture/NkTexAI.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sWithoutResult = false;

			bool Equals(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool StartsWith(const char *s, const char *d) {
				while (*d && *s == *d) {
					++s;
					++d;
				}
				return !*d;
			}

			const char *Search(const char *s, const char *m) {
				for (; *s; ++s)
					if (StartsWith(s, m))
						return s;
				return nullptr;
			}

			bool White(char c) {
				return c == ' ' || c == '\t' || c == '\r';
			}

			/// Le premier mot, sans le deux-points qu'un modele y colle (« variante: lumiere=2 »).
			NkString FirstWord(const char *s, const char **rest = nullptr) {
				NkString m;
				while (White(*s))
					++s;
				while (*s && !White(*s) && *s != ':')
					m.Append(*s++);
				while (*s == ':' || White(*s))
					++s;
				if (rest)
					*rest = s;
				return m;
			}

			void Line(NkString &o, const char *a, const char *b = "", const char *c = "", const char *d = "",
					  const char *e = "") {
				const char *const t[] = {a, b, c, d, e};
				for (const char *x : t)
					o.Append(x);
				o.Append('\n');
			}

			bool Blank(const NkTexDocument &d) {
				return d.Graph().NodeCount() <= 1;
			}

			/// Les types, en peu de mots : « bruit() echelle_x echelle_y octaves graine ».
			void TypesShort(NkString &o) {
				for (uint32 i = 0; i < NkTexKindCount(); ++i) {
					const NkTexKind &n = NkTexKindAt(i);
					if (Equals(n.key, "sortie"))
						continue;
					o.Append(n.key);
					if (n.nInputs) {
						o.Append(" (entrees");
						for (uint32 k = 0; k < n.nInputs; ++k) {
							o.Append(" ");
							o.Append(n.inputs[k].name);
						}
						o.Append(")");
					}
					for (uint32 k = 0; k < n.nSettings; ++k) {
						o.Append(k ? " " : " : ");
						o.Append(n.settings[k].name);
						if (n.settings[k].category == NkTexCategory::NK_TexCategory_Choice) {
							o.Append("=");
							o.Append(n.settings[k].text);
						}
					}
					o.Append("\n");
				}
			}

			/// Les verbes qui ne changent pas l'image : les seuls dont on n'attend rien a voir.
			bool WithoutImage(const char *v) {
				static const char *const k[] = {"grouper",	"degrouper", "renommer", "placer",	"ranger",
												"titre",	"taille",	 "tuile",	 "annuler", "retablir",
												"exporter", "appliquer", "apercu"};
				for (const char *x : k)
					if (Equals(v, x))
						return true;
				return false;
			}

			bool Question(const char *v) {
				static const char *const k[] = {"lire", "noeuds", "decrire", "erreurs", "mesurer", "modeles"};
				for (const char *x : k)
					if (Equals(v, x))
						return true;
				return false;
			}

			/// L'ordre d'une matiere : defaire, le modele, ses couleurs, ses reglages, puis le reste (les couches).
			uint32 Rank(const NkString &l) {
				const char *s = nullptr;
				const NkString v = FirstWord(l.CStr(), &s);
				if (Equals(v.CStr(), "annuler") || Equals(v.CStr(), "retablir"))
					return 0;
				if (Equals(v.CStr(), "modele") || Equals(v.CStr(), "nouveau"))
					return 1;
				if (Equals(v.CStr(), "palette"))
					return s && *s == '#' ? 2u : 4u;
				return Equals(v.CStr(), "variante") ? 3u : 4u;
			}

			void Sort(NkVector<NkString> &l) {
				for (usize i = 1; i < l.Size(); ++i)
					for (usize j = i; j > 0 && Rank(l[j - 1]) > Rank(l[j]); --j) {
						const NkString t = l[j];
						l[j] = l[j - 1];
						l[j - 1] = t;
					}
			}

			/// Le neutre d'une cle de « variante », ou -1 si ce n'en est pas une.
			float32 Neutral(const NkString &key) {
				static const struct {
						const char *key;
						float32 neutre;
				} k[] = {{"lumiere", 1.f}, {"relief", 1.f},	  {"taille", 1.f},	{"nombre", 1.f}, {"saturation", 1.f},
						 {"mat", 0.f},	   {"brillant", 0.f}, {"chaleur", 0.f}, {"teinte", 0.f}};

				for (auto &e : k)
					if (Equals(key.CStr(), e.key))
						return e.neutre;
				return -1.f;
			}

			struct Key {
					NkString key, value;
			};

			/// Les « cle=valeur » d'une ligne, apres `s`.
			NkVector<Key> Keys(const char *s) {
				NkVector<Key> o;
				while (s && *s) {
					Key c;
					bool equal = false, inside = false;
					for (; *s == ' '; ++s) {
					}
					for (; *s && (inside || *s != ' '); ++s) {
						inside = *s == '"' ? !inside : inside;
						if (*s == '=' && !equal)
							equal = true;
						else
							(equal ? c.value : c.key).Append(*s);
					}
					if (equal)
						o.PushBack(c);
				}
				return o;
			}

			float32 Diff(const NkTexImage &a, const NkTexImage &b) {
				if (a.px.Size() != b.px.Size())
					return 1.f;
				float32 m = 0.f;
				for (usize i = 0; i < a.px.Size(); ++i) {
					const float32 d = a.px[i] - b.px[i];
					m = d > m ? d : (-d > m ? -d : m);
				}
				return m;
			}
		} // namespace

		void NkTexMutationAINoFeedback(bool active) {
			sWithoutResult = active;
		}

		bool NkTexMutationAI() {
			return sWithoutResult;
		}

		const NkTexPreset *NkTexNearestPreset(const char *sentence) {
			NkString p = NkTexNormalize(sentence);
			if (const char *on = Search(p.CStr(), " sur ")) // « de la peinture sur un beton » : la matiere est dessous
				if (const NkTexPreset *below = NkTexNearestPreset(on + 5))
					return below;
			const NkTexPreset *better = nullptr;
			uint32 points = 0;
			usize place = 0;
			for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
				const NkTexPreset &m = NkTexPresetAt(i);
				uint32 n = 0;
				usize orElse =
					0; // a points egaux, la matiere nommee la premiere : « un beton avec des morceaux de pierre »
				NkString word;
				for (const char *s = p.CStr();; ++s) {
					if ((*s >= 'a' && *s <= 'z') || *s == '_') {
						word.Append(*s);
						continue;
					}
					for (int32 turn = 0; turn < 2 && word.Length() > 2; ++turn) { // le mot, puis sans son pluriel
						if (turn) {
							const char f = word[word.Length() - 1];
							if (f != 's' && f != 'x')
								break;
							word = NkString(word.CStr(), word.Length() - 1);
						}
						NkString list(m.key);
						list.Append("|");
						list.Append(m.wordsKeys);
						NkString one;
						bool seen = word == NkString(m.key);
						n += seen ? 1u : 0u; // son nom meme : deux points
						for (const char *q = list.CStr();; ++q) {
							if (*q && *q != '|') {
								one.Append(*q);
								continue;
							}
							seen = seen || one == word;
							one = NkString();
							if (!*q)
								break;
						}
						if (seen) {
							orElse = n > 1 || orElse ? orElse : (usize)(s - p.CStr());
							++n;
							break;
						}
					}
					word = NkString();
					if (!*s)
						break;
				}
				if (n > points || (n && n == points && orElse < place)) {
					points = n;
					place = orElse;
					better = &m;
				}
			}
			return better ? better : NkTexAICompose(p.CStr());
		}

		const NkTexPreset *NkTexAICompose(const char *sentence, const char *word) {
			const NkString p = NkString(" ") + NkTexNormalize(sentence) + NkString(" ");
			auto Letter = [](char c) {
				// Une lettre minuscule ou un chiffre.
				return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
			};
			for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
				NkString one; // « ciel_etoile » se cherche « ciel etoile », « ciel etoilee », « ciels etoiles »
				bool composed = false, named = !word;
				NkString part;
				for (const char *q = NkTexPresetAt(i).wordsKeys;; ++q) {
					if (Letter(*q)) {
						one.Append(*q);
						part.Append(*q);
						continue;
					}
					named = named || (part.Length() > 2 && StartsWith(word, part.CStr()));
					part = NkString();
					if (*q == '_') {
						one.Append(' ');
						composed = true;
						continue;
					}
					for (const char *s = p.CStr(); composed && named && *s; ++s) {
						if (*s != ' ')
							continue;
						const char *a = s + 1, *b = one.CStr();
						for (; *b && *a == *b; ++a, ++b)
							if (b[1] == ' ' && (a[1] == 's' || a[1] == 'x'))
								++a;
						for (int32 k = 0; !*b && k < 2 && (*a == 'e' || *a == 's'); ++k)
							++a;
						if (!*b && !Letter(*a))
							return &NkTexPresetAt(i);
					}
					one = NkString();
					composed = false;
					named = !word;
					if (!*q)
						break;
				}
			}
			return nullptr;
		}

		uint32 NkTexAIParseAnswer(const NkTexDocument &doc, const char *answer, NkVector<NkString> &lines,
								  NkString &prose) {
			lines.Clear();
			for (const char *p = answer ? answer : ""; *p;) {
				// ── la ligne, sans l'habillage d'un modele ──
				NkString l;
				bool cited = false;
				while (White(*p))
					++p;
				for (; *p && *p != '\n'; ++p) {
					if (*p == '`' || (*p == '*' && !cited)) // du gras, une puce : jamais une commande
						continue;
					if (StartsWith(p, "\xE2\x80\x9C") || StartsWith(p, "\xE2\x80\x9D")) { // guillemets courbes
						l.Append('"');
						cited = !cited;
						p += 2;
						continue;
					}
					if (*p == '"')
						cited = !cited;
					if (!cited) {
						if (StartsWith(p, " (") || StartsWith(p, " # ") || StartsWith(p, " // ") ||
							StartsWith(p, " - ") || StartsWith(p, " \xE2\x80\x94") || StartsWith(p, " \xE2\x80\x93")) {
							while (*p && *p != '\n') // un commentaire jusqu'au bout de la ligne
								++p;
							break;
						}
						if (*p == ';' && NkTexVerb(FirstWord(p + 1).CStr())) // deux commandes sur une ligne
							break;
					}
					l.Append(*p);
				}
				if (*p)
					++p;
				const char *s = l.CStr();
				for (;;) { // puces, numeros, invite
					while (White(*s) || *s == '>' || *s == '\xE2' || ((*s == '-' || *s == '+') && White(s[1])))
						s += *s == '\xE2' ? 3 : 1;
					const char *c = s;
					while (*c >= '0' && *c <= '9')
						++c;
					if (c == s || (*c != '.' && *c != ')') || !White(c[1]))
						break;
					s = c + 1;
				}
				NkString t(s);
				while (t.Length()) {
					const char f = t[t.Length() - 1];
					if (!White(f) && f != '.' && f != ',' && f != ';' && f != ':')
						break;
					t = NkString(t.CStr(), t.Length() - 1);
				}
				if (t.Empty())
					continue;

				// ── est-ce une commande ? ──
				const char *rest = nullptr;
				const NkString word = FirstWord(t.CStr(), &rest);
				const char *verb = NkTexVerb(word.CStr());
				const bool equal = Search(t.CStr(), "=") != nullptr,
						   arrow = Search(t.CStr(), "->") || Search(t.CStr(), "\xE2\x86\x92");
				NkString cmd;
				if (verb) {
					uint32 words = 0;
					bool digit = false;
					for (const char *q = rest; *q; ++q) {
						words += (White(*q) && !White(q[1])) ? 1u : 0u;
						digit = digit || (*q >= '0' && *q <= '9') || *q == '#';
					}
					if (!equal && !arrow && !digit && words >= 5) { // « Ajouter de la mousse dans les creux du mur »
						Line(prose, t.CStr());
						continue;
					}
					cmd = NkString(verb);
					cmd.Append(" ");
					cmd.Append(rest);
				} else if (arrow) {
					cmd = NkString("relier ");
					cmd.Append(t);
				} else if (equal) {
					NkString head;
					for (const char *q = word.CStr(); *q && *q != '.' && *q != '='; ++q)
						head.Append(*q);
					const bool key = word.CStr()[head.Length()] == '='; // « echelle=2 », et non « bruit1.echelle=2 »
					if (key && lines.Size()) { // la suite de la commande d'avant, coupee en lignes
						lines[lines.Size() - 1].Append(" ");
						lines[lines.Size() - 1].Append(t);
						continue;
					}
					if (key)
						cmd = NkString("variante ");
					else if (doc.FindNode(head.CStr()) != graph::NK_NODE_INVALID)
						cmd = NkString("regler ");
					else if (NkTexFindKind(word.CStr()))
						cmd = NkString("ajouter ");
					cmd.Append(t);
				} else {
					Line(prose, t.CStr());
					continue;
				}
				bool repeat = false; // un petit modele tourne parfois en boucle
				for (usize k = 0; k < lines.Size(); ++k)
					repeat = repeat || lines[k] == cmd;
				if (!repeat)
					lines.PushBack(cmd);
			}
			return (uint32)lines.Size();
		}

		void NkTexAIDescribe(const NkTexDocument &doc, NkString &o, const char *request, bool count) {
			const graph::NkNodeGraph &g = doc.Graph();
			const NkString spoken = NkTexNormalize(request ? request : "");
			uint32 alive = 0;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i)
				alive += g.RawNodeAt(i) && g.RawNodeAt(i)->alive ? 1u : 0u;
			const bool brief = request && alive > 8;
			NkString others;
			uint32 tus = 0;
			auto Group = [&](const graph::NkNode *n) {
				const graph::NkGraphValue *v = g.FindProp(n->id, NK_TP_GROUP);
				return v ? NkTexNormalize(v->text.CStr()) : NkString();
			};
			/// Une couche : un groupe qui a son noeud « <groupe>_motif ».
			auto Overlay = [&](const NkString &gr) {
				NkString m = gr;
				m.Append("_motif");
				return !gr.Empty() && doc.FindNode(m.CStr()) != graph::NK_NODE_INVALID;
			};
			NkVector<NkString> spokenGroups;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const graph::NkNode *n = g.RawNodeAt(i);
				const NkTexKind *nat = n && n->alive ? NkTexFindKind(n->type.CStr()) : nullptr;
				if (!nat)
					continue;
				const NkString gr = Group(n);
				if (Overlay(gr)) {
					bool already = false;
					for (usize k = 0; k < spokenGroups.Size(); ++k)
						already = already || spokenGroups[k] == gr;
					if (!already) {
						spokenGroups.PushBack(gr);
						Line(o, gr.CStr(), " : une couche posée par-dessus (« retirer ", gr.CStr(), " » l'enlève)");
					}
					continue;
				}
				NkString labelName = NkTexNormalize(n->label.CStr()); // « lames » repond a « la lame »
				if (labelName.Length() > 3 && labelName[labelName.Length() - 1] == 's')
					labelName = NkString(labelName.CStr(), labelName.Length() - 1);
				if (brief && !Equals(nat->key, "sortie") && !Search(spoken.CStr(), labelName.CStr())) {
					// resume : son nom et son type, rien a recopier
					++tus;
					others.Append(others.Empty() ? "" : ", ");
					others.Append(n->label);
					others.Append(" (");
					others.Append(nat->key);
					others.Append(")");
					continue;
				}
				o.Append(n->label);
				o.Append(" : ");
				o.Append(nat->key);
				for (uint32 k = 0; k < nat->nSettings; ++k)
					if (const graph::NkGraphValue *v = g.FindProp(n->id, nat->settings[k].name)) {
						o.Append(" ");
						o.Append(nat->settings[k].name);
						o.Append("=");
						o.Append(v->numbers.Size() ? NkTexWriteNumber(v->numbers[0]) : v->text);
					}
				for (uint32 k = 0; k < nat->nInputs; ++k) {
					const char *e = nat->inputs[k].name;
					if (const graph::NkLink *l =
							g.IncomingOf(n->id, n->FindSocket(e, graph::NkSocketDir::NK_SocketDir_Input))) {
						const graph::NkNode *s = g.Find(l->fromNode);
						const NkString gs = Group(s);
						o.Append(", ");
						o.Append(e);
						o.Append(" vient de ");
						o.Append(Overlay(gs) ? gs : s->label);
					} else if (const graph::NkGraphValue *v =
								   g.SocketDefault(n->id, e, graph::NkSocketDir::NK_SocketDir_Input);
							   v && v->IsSet()) {
						o.Append(" ");
						o.Append(e);
						o.Append("=");
						o.Append(v->numbers.Size() >= 3 ? NkTexWriteColor(v->numbers.Data())
														: NkTexWriteNumber(v->numbers[0]));
					}
				}
				o.Append("\n");
			}
			char b[80];
			NkSnprintf(b, sizeof(b), "et %u autres nœuds (« noeuds » les nomme)", tus);
			if (tus)
				Line(o, count ? "" : "ses autres nœuds : ", count ? b : others.CStr());
		}

		void NkTexAIInstruction(NkString &o) {
			Line(o, "Tu modifies une matière (une texture) dans un éditeur. Tu réponds SEULEMENT par des commandes, "
					"une par ligne.");
			Line(o, "Jamais de phrase, jamais d'explication. Fais tout ce qui est demandé, et rien d'autre.");
			Line(o, "");
			Line(o, "LES SIX COMMANDES QUI SUFFISENT PRESQUE TOUJOURS : variante, palette, couche, retirer, annuler, "
					"dire.");
			Line(o, "variante lumiere=0.5        toute la matière plus sombre (1.5 : plus claire)");
			Line(o, "variante brillant=0.3       plus brillant, huilé, verni, mouillé");
			Line(o, "variante mat=0.3            plus mat, plus sec (1 : complètement mat)");
			Line(o, "variante relief=2           deux fois plus de relief (0.5 : moitié moins)");
			Line(o,
				 "variante taille=2           un motif deux fois plus gros, plus grossier (0.5 : deux fois plus fin)");
			Line(o, "variante nombre=2           deux fois plus d'éléments : lames, carreaux, pierres, fils (0.5 : "
					"moitié moins)");
			Line(o, "variante saturation=0.5     des couleurs plus ternes (1.5 : plus vives)");
			Line(o, "variante teinte=30          tourne les couleurs, de -180 à 180 degrés");
			Line(o, "variante chaleur=0.4        plus chaud, plus chaleureux (-0.4 : plus froid)");
			Line(o, "variante graine=5           le même motif, tiré autrement");
			Line(o, "palette #2a1a10 #6b4428 #a57a52     de nouvelles couleurs pour la matière, de la plus sombre à la "
					"plus claire");
			Line(o, "couche nom motif=taches couleur=#8a4520 quantite=0.3 rugosite=0.9     pose une autre matière "
					"par-dessus : rouille, mousse, saleté, peinture, rayures");
			Line(o, "      motif : taches, rayures, coulures, veines, craquelures (fissures), creux (dans les fentes), "
					"aretes (sur les bords usés), grain, points, briques, carreaux, lames, damier, bandes, cellules, "
					"tissage");
			Line(o, "      quantite : la part couverte, de 0.01 à 1. echelle : combien de motifs sur la largeur. "
					"relief : de -1 à 1.");
			Line(o,
				 "      Une couche recouvre ce qui est dessous : écris d'abord le fond, puis ce qui est posé dessus.");
			Line(o, "couche lierre matiere=feuillage motif=taches quantite=0.4     pose un modèle de la liste "
					"par-dessus, entier");
			Line(o, "retirer nom                 enlève un nœud ou une couche");
			Line(o, "annuler                     défait la dernière modification");
			Line(o, "dire Une phrase.            seulement si une part de la demande n'est pas une image fixe (un son, "
					"une odeur) : dis-le à l'utilisateur");
			Line(o, "demander Une question ?     seulement si la demande est trop vague pour choisir");
			Line(o, "");
			Line(o, "LES AUTRES, quand la demande vise un nœud précis");
			Line(o, "regler nom reglage=valeur   change un réglage d'un nœud du graphe");
			Line(o, "relier nom -> autre.entree  branche un nœud sur un autre, ou sur sortie.couleur, sortie.rugosite, "
					"sortie.metal, sortie.hauteur");
			Line(o, "ajouter type nom reglage=valeur ; delier nom.entree ; remplacer nom type");
			NkString m("modele nom                  seulement si le graphe est vide. Les modèles :");
			for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
				m.Append(i ? ", " : " ");
				m.Append(NkTexPresetAt(i).key);
			}
			Line(o, m.CStr());
			Line(o, "");
			Line(o, "TYPES DE NŒUDS, pour ajouter et regler");
			TypesShort(o);
		}

		namespace {
			const char *const kExGraph =
				"LA MATIÈRE :\n"
				"sortie : sortie relief=0.4, couleur vient de couleur_fil rugosite=0.8, hauteur vient de fils\n"
				"fils : tissage fils_x=96 fils_y=96\n"
				"creux : niveaux sortie_bas=0.6, entree vient de fils\n"
				"couleur_fil : rampe arrets=0 #6f6350; 1 #dccfb2, entree vient de creux\n";
			/// Des exemples, donnes comme une conversation deja eue. Aucun n'est une demande du banc.
			const char *const kExamples[][2] = {
				{"plus grossier, et un peu plus foncé", "variante taille=2 lumiere=0.7"},
				{"mets de la neige dans les creux, et retourne les fils en serge",
				 "couche neige motif=creux couleur=#eef3f7 quantite=0.35 rugosite=0.8\nregler fils armure=serge"},
				{"passe-le en vert sauge", "palette #3f4a38 #7d8c6c #b4c0a0"},
			};
			const char *const kExCreate[][3] = {
				{"Le graphe est vide. Commence par « modele carrelage », puis adapte-le avec palette, variante et "
				 "couche.",
				 "des carreaux vert d'eau, très brillants, avec un peu de poussière",
				 "modele carrelage\npalette #4f8f82 #8fc4b4\nvariante brillant=0.3\ncouche poussiere motif=taches "
				 "couleur=#b8ad98 quantite=0.15 rugosite=0.9"},
				{"Le graphe est vide. Aucun modèle de ce nom. Commence par le modèle de la liste dont le dessin "
				 "ressemble le plus, ou par « modele uni », puis donne ses couleurs avec palette, et pose les couches.",
				 "une nappe crème avec des confettis rouges",
				 "modele lin\npalette #b9ad93 #e9dfc6 #f6f0e0\ncouche confettis motif=points couleur=#b02a22 "
				 "echelle=14 quantite=0.12 rugosite=0.7"},
			};

			/// « couche lames colonnes=10 » alors que « lames » est un noeud du graphe : c'est un reglage
			/// de ce noeud. Rend la commande « regler », ou rien si la ligne est bien une couche.
			NkString OverlayInSetting(const NkTexDocument &doc, const char *line) {
				const char *s = nullptr;
				FirstWord(line, &s);
				const NkString name = FirstWord(s ? s : "", &s);
				const graph::NkNode *n = doc.Graph().Find(doc.FindNode(name.CStr()));
				const NkTexKind *nat = n ? NkTexFindKind(n->type.CStr()) : nullptr;
				NkString o;
				if (!nat || doc.FindNode((name + NkString("_motif")).CStr()) != graph::NK_NODE_INVALID)
					return o;
				while (s && *s) {
					NkString one;
					for (; *s == ' '; ++s) {
					}
					for (bool inside = false; *s && (inside || *s != ' '); ++s) {
						inside = *s == '"' ? !inside : inside;
						one.Append(*s);
					}
					for (uint32 k = 0; k < nat->nSettings; ++k) {
						const NkString key = NkString(nat->settings[k].name) + NkString("=");
						if (StartsWith(one.CStr(), key.CStr()) &&
							(o.Empty() || !Search(o.CStr(), (NkString(" ") + key).CStr()))) {
							o.Append(o.Empty() ? "regler " : " ");
							if (o.Length() == 7u) {
								o.Append(name);
								o.Append(" ");
							}
							o.Append(one);
						}
					}
				}
				return o;
			}

			/// La valeur de `key=` dans une ligne, ou rien.
			NkString ValueOf(const char *line, const char *key) {
				NkString v;
				if (const char *s = Search(line, key))
					for (s += NkString(key).Length(); *s && *s != ' '; ++s)
						v.Append(*s);
				return v;
			}

			/// La demande parle-t-elle de ce noeud ? (au singulier comme au pluriel)
			bool Named(const NkString &request, const NkString &node) {
				NkString n = NkTexNormalize(node.CStr());
				if (n.Length() > 3 && n[n.Length() - 1] == 's')
					n = NkString(n.CStr(), n.Length() - 1);
				return n.Length() > 2 && Search(request.CStr(), n.CStr()) != nullptr;
			}

			/// Une couleur, son ombre et sa lumiere : les trois teintes d'une matiere.
			NkString PaletteOf(const float32 c[3]) {
				float32 s[3], h[3];
				NkTexTint(c, 0.f, 1.f, 0.55f, s);
				NkTexTint(c, 0.f, 1.f, 1.5f, h);
				for (float32 &x : h)
					x = x > 1.f ? 1.f : x;
				return NkString("palette ") + NkTexWriteColor(s) + NkString(" ") + NkTexWriteColor(c) + NkString(" ") +
					   NkTexWriteColor(h);
			}

			/// Une couche proposee garde la couleur proposee : la demande l'a nommee, ou notre lexique la sait.
			NkString ColorProposed(const NkString &line, const NkVector<NkString> &props) {
				const char *s = nullptr;
				FirstWord(line.CStr(), &s);
				const NkString name = FirstWord(s ? s : ""), c = ValueOf(line.CStr(), "couleur=");
				for (usize i = 0; i < props.Size() && !c.Empty(); ++i) {
					const char *q = nullptr;
					const NkString good = ValueOf(props[i].CStr(), "couleur=");
					if (!StartsWith(props[i].CStr(), "couche ") || good.Empty())
						continue;
					FirstWord(props[i].CStr(), &q);
					if (!(FirstWord(q) == name))
						continue;
					const char *orElse = Search(line.CStr(), "couleur=");
					return NkString(line.CStr(), (usize)(orElse - line.CStr())) + NkString("couleur=") + good +
						   NkString(orElse + 8 + c.Length());
				}
				return line;
			}

			/// « sortie couleur=#abc » -> « couleur » : la premiere cle apres le nom.
			NkString Rest(const char *s) {
				NkString c;
				while (*s && (*s == ' ' || StartsWith(s, "sortie ")))
					s += *s == ' ' ? 1 : 7;
				for (; *s && *s != '=' && *s != ' '; ++s)
					c.Append(*s);
				return c;
			}

			/// Une commande que la demande appelle : un verbe qui porte sur toute la matiere, une
			/// proposition (meme cible), un noeud que la demande nomme, ou un noeud que l'IA vient d'ajouter.
			bool Requested(const NkTexDocument &doc, const NkString &line, const NkString &request,
						   const NkVector<NkString> &props, const NkVector<NkString> &before) {
				const char *s = nullptr;
				const NkString v = FirstWord(line.CStr(), &s);
				static const char *const kFree[] = {"variante", "palette", "annuler", "retablir",  "modele",
													"nouveau",	"ajouter", "grouper", "degrouper", "renommer",
													"placer",	"ranger",  "titre",	  "tuile"};
				for (const char *k : kFree)
					if (Equals(v.CStr(), k))
						return true;
				if (Question(v.CStr()) || !s)
					return true;
				NkVector<NkString> aimed;
				aimed.PushBack(FirstWord(s, &s)); // « regler nom », « couche nom », « relier a.s -> b.e »
				if (Equals(v.CStr(), "relier"))
					if (const char *f = Search(line.CStr(), "->"))
						aimed.PushBack(FirstWord(f + 2));
				for (usize i = 0; i < aimed.Size(); ++i) {
					NkString n;
					for (const char *p = aimed[i].CStr(); *p && *p != '.'; ++p)
						n.Append(*p);
					if (Equals(n.CStr(), "sortie"))
						continue; // nommee par toutes les propositions : elle ne dit rien
					bool fresh = doc.FindNode(n.CStr()) != graph::NK_NODE_INVALID;
					for (usize k = 0; k < before.Size(); ++k)
						fresh = fresh && !(before[k] == n);
					if (fresh || Named(request, n))
						return true;
				}
				const NkString pattern = ValueOf(line.CStr(), "motif=");
				for (usize i = 0; i < props.Size(); ++i) {
					const char *q = nullptr;
					const NkString vp = FirstWord(props[i].CStr(), &q);
					if (!(vp == v) || !q)
						continue;
					if (FirstWord(q) == aimed[0]) // « regler sortie » : la meme cle aussi
						return !Equals(aimed[0].CStr(), "sortie") || StartsWith(Rest(s).CStr(), Rest(q).CStr());
					if (!pattern.Empty() && pattern == ValueOf(props[i].CStr(), "motif="))
						return true;
				}
				return false;
			}

			/// Ce que nos verbes savent faire des mots de la demande, moins ce qui est deja fait.
			void WriteProposals(const NkVector<NkString> &l, NkString &o, const NkVector<NkString> *done = nullptr) {
				bool title = false;
				for (usize i = 0; i < l.Size(); ++i) {
					bool already = false;
					for (usize k = 0; done && k < done->Size(); ++k)
						already = already || (*done)[k] == l[i];
					if (already)
						continue;
					if (!title)
						Line(o, "PROPOSITIONS (garde celles qui servent, ajoute ce qui manque) :");
					title = true;
					Line(o, l[i].CStr());
				}
			}

			void WriteProposals(const NkTexDocument &doc, const char *request, NkString &o) {
				NkVector<NkString> l;
				NkTexAISuggestions(doc, request, l, Blank(doc));
				WriteProposals(l, o);
			}

			/// La proposition `p` est-elle deja servie par une commande faite ?
			bool Served(const NkString &p, const NkVector<NkString> &done) {
				const char *sp = nullptr;
				const NkString v = FirstWord(p.CStr(), &sp), name = FirstWord(sp ? sp : "");
				const NkVector<Key> cp = Keys(sp);
				for (usize i = 0; i < done.Size(); ++i) {
					const char *sf = nullptr;
					const NkString vf = FirstWord(done[i].CStr(), &sf);
					if (Equals(v.CStr(), "variante") && Equals(vf.CStr(), "regler") && cp.Size() &&
						(Equals(cp[0].key.CStr(), "nombre") || Equals(cp[0].key.CStr(), "taille"))) {
						const NkVector<Key> cr =
							Keys(sf); // « deux fois plus de lames » par « regler lames colonnes=10 »
						for (usize k = 0; k < cr.Size(); ++k)
							for (const char *e : {"colonnes", "rangees", "echelle_x", "echelle_y", "fils_x", "fils_y",
												  "repeter_x", "repeter_y"})
								if (Equals(cr[k].key.CStr(), e))
									return true;
					}
					if (!(v == vf))
						continue;
					if (Equals(v.CStr(), "palette") || Equals(v.CStr(), "annuler"))
						return true;
					const NkVector<Key> cf = Keys(sf);
					if (Equals(v.CStr(), "variante")) {
						for (usize k = 0; k < cf.Size(); ++k)
							if (cp.Size() &&
								(cf[k].key == cp[0].key ||
								 (Equals(cf[k].key.CStr(), "taille") && Equals(cp[0].key.CStr(), "nombre")) ||
								 (Equals(cf[k].key.CStr(), "nombre") && Equals(cp[0].key.CStr(), "taille"))))
								return true;
						continue;
					}
					if (Equals(v.CStr(), "couche")) {
						if (FirstWord(sf ? sf : "") == name ||
							ValueOf(done[i].CStr(), "motif=") == ValueOf(p.CStr(), "motif="))
							return true;
						continue;
					}
					if (FirstWord(sf ? sf : "") == name &&
						(!Equals(v.CStr(), "regler") || (cf.Size() && cp.Size() && cf[0].key == cp[0].key)))
						return true;
				}
				return false;
			}

			NkVector<NkString> Single(const NkString &l) {
				NkVector<NkString> v;
				v.PushBack(l);
				return v;
			}

			/// Une variante du modele contredit-elle la demande ? (« plus clair » rendu « lumiere=0.5 »)
			/// `sure` : tous les mots sont connus, un reglage que rien ne demande est un geste de trop.
			NkString InDirection(const NkString &line, const NkVector<NkString> &props, bool sure) {
				const char *s = nullptr;
				FirstWord(line.CStr(), &s);
				NkVector<Key> l = Keys(s);
				NkString o;
				bool named = false; // une couleur nommee : « cuir vert fonce » ne se retourne pas en bleu
				for (usize k = 0; k < props.Size(); ++k)
					named = named || StartsWith(props[k].CStr(), "palette ");
				for (usize i = 0; i < l.Size(); ++i) {
					bool keep =
						!sure && !(named && (Equals(l[i].key.CStr(), "teinte") || Equals(l[i].key.CStr(), "chaleur")));
					for (usize k = 0; k < props.Size(); ++k)
						keep = keep || (StartsWith(props[k].CStr(), "variante ") &&
										Served(props[k], Single(NkString("variante ") + l[i].key + NkString("=1"))));
					for (usize k = 0; k < props.Size(); ++k) {
						if (!StartsWith(props[k].CStr(), "variante "))
							continue;
						const NkVector<Key> p = Keys(props[k].CStr() + 9);
						if (!p.Size())
							continue;
						const bool mat = Equals(l[i].key.CStr(), "mat"), shiny = Equals(l[i].key.CStr(), "brillant");
						if ((mat && Equals(p[0].key.CStr(), "brillant")) || (shiny && Equals(p[0].key.CStr(), "mat")))
							keep = false;
						float32 a = 0.f, b = 0.f;
						const float32 n = Neutral(p[0].key);
						if (l[i].key == p[0].key && n >= 0.f && NkTexReadNumber(l[i].value.CStr(), a) &&
							NkTexReadNumber(p[0].value.CStr(), b) && (a - n) * (b - n) <= 0.f)
							l[i].value = p[0].value;
					}
					if (keep)
						o = o + NkString(o.Empty() ? "variante " : " ") + l[i].key + NkString("=") + l[i].value;
				}
				return o.Empty() && l.Size() ? o : (l.Size() ? o : line);
			}

			/// « regler metal brillant=0.7 » : brillant n'est pas un reglage de ce noeud, c'est une variante.
			NkString SettingInVariant(const NkTexDocument &doc, const NkString &line) {
				const char *s = nullptr;
				FirstWord(line.CStr(), &s);
				const graph::NkNode *n = doc.Graph().Find(doc.FindNode(FirstWord(s ? s : "").CStr()));
				const NkTexKind *nat = n ? NkTexFindKind(n->type.CStr()) : nullptr;
				const NkVector<Key> l = Keys(s);
				NkString o;
				for (usize i = 0; i < l.Size(); ++i) {
					if (Neutral(l[i].key) < 0.f ||
						(nat && (nat->FindSetting(l[i].key.CStr()) >= 0 || nat->FindInput(l[i].key.CStr()) >= 0)))
						return NkString();
					o = o + NkString(o.Empty() ? "variante " : " ") + l[i].key + NkString("=") + l[i].value;
				}
				return o;
			}

			/// La couleur du milieu d'une ligne « palette #.. #.. #.. ».
			bool Middle(const NkString &line, float32 c[3]) {
				NkVector<NkString> l;
				const char *s = nullptr;
				FirstWord(line.CStr(), &s);
				while (s && *s) {
					const NkString m = FirstWord(s, &s);
					if (m.Length() && m[0] == '#')
						l.PushBack(m);
				}
				return l.Size() && NkTexReadColor(l[l.Size() / 2].CStr(), c);
			}

			/// Deux couleurs de la meme famille (l'angle de teinte a 50 degres pres) ?
			bool SameFamily(const float32 a[3], const float32 b[3]) {
				auto Angle = [](const float32 c[3], float32 &x, float32 &y) {
					x = c[0] - 0.5f * (c[1] + c[2]);
					y = 0.866f * (c[1] - c[2]);
				};
				float32 ax, ay, bx, by;
				Angle(a, ax, ay);
				Angle(b, bx, by);
				const float32 na = math::NkSqrt(ax * ax + ay * ay), count = math::NkSqrt(bx * bx + by * by);
				return na > 1e-3f && count > 1e-3f && (ax * bx + ay * by) > 0.64f * na * count;
			}
		} // namespace

		void NkTexAISession::Say(NkTexAIRole role, const NkString &text) {
			NkTexAIMessage m;
			m.role = role;
			m.text = text;
			mMessages.PushBack(m);
		}

		void NkTexAISession::Begin(const NkTexDocument &doc, const char *request, NkTexAIMode mode) {
			mTrial = doc; // l'historique compris : l'IA aussi peut « annuler »
			mTrial.host = NkTexHost();
			mTrial.evaluator.Forget();
			mMessages.Clear();
			mDone.Clear();
			mHeld.Clear();
			mProposals.Clear();
			mIssues = mProse = mMessage = mSaid = NkString();
			mBase = nullptr;
			mQuery = mApproach = mFallback = false;
			mAdded = 0;
			mRequest = NkString(request ? request : "");
			mSentence = NkTexAIReadSentence(request);
			mImpossible = NkTexAIImpossible(mSentence.CStr(), mSaid);
			mAnswers = 0;
			mErase = false;
			mMode = mode;
			if (mode == NkTexAIMode::NK_TexAIMode_Auto) {
				mMode = NkTexAIMode::NK_TexAIMode_Modify;
				static const char *const kCreate[] = {
					"cree ",	   "creer ",		   "genere",		   "invente",
					"fabrique",	   "nouvelle texture", "nouvelle matiere", "fais_moi un",
					"fais moi un", "je veux un ",	   "je voudrais un "};
				for (const char *k : kCreate)
					if (Search(mSentence.CStr(), k))
						mMode = NkTexAIMode::NK_TexAIMode_Create;
				if (Blank(mTrial))
					mMode = NkTexAIMode::NK_TexAIMode_Create;
			}
			if (mMode == NkTexAIMode::NK_TexAIMode_Create && !Blank(mTrial)) {
				mErase = true; // l'ancien document revient par « annuler »
				NkString r;
				mTrial.Execute("nouveau", r);
			}
			mStart = mTrial;
			mTrial.Compute(64, mBefore);
			if (mMode == NkTexAIMode::NK_TexAIMode_Create) {
				mBase = NkTexNearestPreset(mSentence.CStr());
				NkTexDocument start; // les conseils voient les noeuds du modele : son joint, ses veines
				NkString r;
				if (mBase)
					start.Execute((NkString("modele ") + NkString(mBase->key)).CStr(), r);
				NkTexAISuggestions(start, request, mProposals, true, &mApproach);
			} else
				NkTexAISuggestions(mTrial, request, mProposals, false, &mApproach);

			NkString o;
			NkTexAIInstruction(o);
			Say(NkTexAIRole::NK_TexAIRole_System, o);
			NkTexDocument empty;
			for (auto &e : kExamples) {
				o = NkString(kExGraph);
				WriteProposals(empty, e[0], o);
				Line(o, "DEMANDE : ", e[0]);
				Say(NkTexAIRole::NK_TexAIRole_User, o);
				Say(NkTexAIRole::NK_TexAIRole_Assistant, NkString(e[1]));
			}
			for (auto &e : kExCreate) {
				o = NkString();
				Line(o, e[0]);
				WriteProposals(empty, e[1], o);
				Line(o, "DEMANDE : ", e[1]);
				Say(NkTexAIRole::NK_TexAIRole_User, o);
				Say(NkTexAIRole::NK_TexAIRole_Assistant, NkString(e[2]));
			}

			o = NkString();
			if (mMode == NkTexAIMode::NK_TexAIMode_Create) {
				if (const NkTexPreset *m = mBase) {
					// Ses noeuds ne sont PAS montres : le petit modele les recopiait au lieu d'adapter.
					Line(o, "Le graphe est vide. Commence par « modele ", m->key,
						 " », puis adapte-le avec palette, variante et couche.");
				} else
					Line(o, "Le graphe est vide. Aucun modèle de ce nom. Commence par le modèle de la liste dont le "
							"dessin ressemble le plus, ou par « modele uni », puis donne ses couleurs avec palette, et "
							"pose les couches.");
			} else {
				NkString t, e;
				NkTexAIDescribe(mTrial, t, request, careful && mProposals.Size());
				Line(o, "LA MATIÈRE :");
				o.Append(t);
				mTrial.Execute("erreurs", e);
				if (!Equals(e.CStr(), "aucune erreur"))
					Line(o, "DÉFAUTS VUS :\n", e.CStr());
			}
			WriteProposals(mProposals, o);
			Line(o, "DEMANDE : ", mRequest.CStr());
			Say(NkTexAIRole::NK_TexAIRole_User, o);
		}

		NkString NkTexAISession::Speech(const char *answer) {
			NkString o;
			for (const char *p = answer ? answer : ""; *p;) {
				NkString l;
				for (; *p && *p != '\n'; ++p)
					l.Append(*p);
				p += *p ? 1 : 0;
				const char *s = l.CStr();
				while (White(*s) || *s == '-' || *s == '*' || *s == '`')
					++s;
				const char *rest = nullptr;
				const NkString v = NkTexNormalize(FirstWord(s, &rest).CStr());
				const bool question = Equals(v.CStr(), "demander"), said = Equals(v.CStr(), "dire");
				if ((!question && !said) || !rest || !*rest) {
					o.Append(l);
					o.Append('\n');
					continue;
				}
				if (mImpossible && !mQuery)
					continue; // c'est deja dit, dans nos mots
				NkString t;
				for (; *rest; ++rest)
					if (*rest != '"' && *rest != '`' && *rest != '\r')
						t.Append(*rest);
				NkVector<NkString> unknown;
				NkTexAIUnknownWords(mRequest.CStr(), unknown);
				// un petit modele se defile volontiers : on ne le croit que si la phrase porte un mot que personne ne
				// connait
				if (unknown.Size() || !mProposals.Size()) {
					mSaid = t;
					(question ? mQuery : mImpossible) = true;
				}
			}
			return o;
		}

		void NkTexAISession::Replay() {
			Sort(mDone);
			mTrial = mStart;
			NkVector<NkString> kept;
			for (usize i = 0; i < mDone.Size(); ++i) {
				NkString r;
				const NkString v = FirstWord(mDone[i].CStr());
				if (Equals(v.CStr(), "exporter") || Equals(v.CStr(), "apercu") || Equals(v.CStr(), "appliquer") ||
					mTrial.Execute(mDone[i].CStr(), r))
					kept.PushBack(mDone[i]);
			}
			mDone = kept;
		}

		void NkTexAISession::Complete() {
			if (!careful || sWithoutResult)
				return;
			const usize before = mDone.Size();
			bool model = mMode != NkTexAIMode::NK_TexAIMode_Create;
			for (usize i = 0; i < mDone.Size(); ++i)
				model = model || Equals(FirstWord(mDone[i].CStr()).CStr(), "modele");
			bool missing = false;
			for (usize i = 0; i < mProposals.Size(); ++i)
				missing = missing || !Served(mProposals[i], mDone);
			if (!model && (mBase || missing || mDone.Size()))
				mDone.PushBack(NkString("modele ") + NkString(mBase ? mBase->key : "uni"));
			for (usize i = 0; i < mProposals.Size(); ++i)
				if (!Served(mProposals[i], mDone))
					mDone.PushBack(mProposals[i]);
			bool range = true;
			for (usize i = 1; i < mDone.Size(); ++i)
				range = range && Rank(mDone[i - 1]) <= Rank(mDone[i]);
			if (mDone.Size() != before || !range)
				Replay();
			mAdded += mDone.Size() > before ? (uint32)(mDone.Size() - before) : 0u;
			mFallback = before == 0 && mDone.Size() != 0;
		}

		void NkTexAISession::Conclude() {
			NkString o;
			if (mImpossible || mQuery) {
				o = mSaid;
				o.Append(" ");
			}
			if (mDone.Size()) {
				o.Append(mImpossible ? "J'ai fait le reste : " : "Fait : ");
				NkTexAINarrate(mDone, o);
				o.Append(".");
				if (Search(mIssues.CStr(), "l'image n'a pas chang"))
					o.Append(" Mais l'image n'a pas changé.");
				// dire ce qu'on n'a pas : une matiere unie coloree n'est pas la matiere demandee
				if (mMode == NkTexAIMode::NK_TexAIMode_Create && !mBase && Equals(mDone[0].CStr(), "modele uni"))
					o.Append(" Je n'ai pas de modèle pour cette matière : je suis parti d'une matière unie, le "
							 "résultat peut en être loin.");
			} else if (!mImpossible && !mQuery) {
				o.Append("Rien n'a changé : je n'ai pas su faire « ");
				o.Append(mRequest);
				o.Append(" ». Nomme une matière (bois, pierre, cuir...), une couleur, ou un réglage (plus clair, plus "
						 "fin, plus brillant).");
			} else if (mImpossible)
				o.Append("Rien n'a changé.");
			NkVector<NkString> unknown;
			NkTexAIUnknownWords(mRequest.CStr(), unknown);
			// le modele n'a rien ajoute a nos mots : ceux qu'on ne connait pas n'ont servi a personne
			if (unknown.Size() && !mImpossible && !mQuery && mDone.Size() &&
				(mFallback || mDone.Size() <= (usize)mAdded)) {
				o.Append(" Pas compris : ");
				for (usize i = 0; i < unknown.Size(); ++i) {
					o.Append(i ? ", " : "");
					o.Append(unknown[i]);
				}
				o.Append(".");
			}
			mMessage = o;
		}

		void NkTexAISession::Proposals(NkString &out) const {
			out = NkString();
			if (mBase || (mMode == NkTexAIMode::NK_TexAIMode_Create && mProposals.Size()))
				Line(out, "modele ", mBase ? mBase->key : "uni");
			for (usize i = 0; i < mProposals.Size(); ++i)
				Line(out, mProposals[i].CStr());
		}

		void NkTexAISession::Check(const NkVector<NkString> &names, NkString &out) {
			// Un noeud neuf que la sortie ne lit pas : le geste a ete fait, et il ne se voit pas.
			const graph::NkNodeGraph &g = mTrial.Graph();
			NkVector<graph::NkNodeId> readNodes;
			readNodes.PushBack(mTrial.FindNode("sortie"));
			for (usize i = 0; i < readNodes.Size(); ++i) {
				const graph::NkNode *n = g.Find(readNodes[i]);
				for (usize k = 0; n && k < n->sockets.Size(); ++k)
					if (const graph::NkLink *l = g.IncomingOf(n->id, (int32)k)) {
						bool already = false;
						for (usize j = 0; j < readNodes.Size(); ++j)
							already = already || readNodes[j] == l->fromNode;
						if (!already)
							readNodes.PushBack(l->fromNode);
					}
			}
			for (usize i = 0; i < names.Size(); ++i) {
				const graph::NkNodeId n = mTrial.FindNode(names[i].CStr());
				bool read = n == graph::NK_NODE_INVALID;
				for (usize j = 0; j < readNodes.Size(); ++j)
					read = read || readNodes[j] == n;
				if (!read)
					Line(out, "« ", names[i].CStr(), " » n'est relié à rien, il ne se voit pas : « relier ",
						 names[i].CStr(), " -> autre.entree », ou « retirer ».");
			}
			bool visible = false;
			for (usize i = 0; i < mDone.Size(); ++i)
				visible = visible || !WithoutImage(FirstWord(mDone[i].CStr()).CStr());
			NkTexMaps c;
			NkString e;
			if (!mTrial.Compute(64, c, &e)) {
				Line(out, "l'image ne se calcule pas : ", e.CStr());
				return;
			}
			if (visible && Diff(c.color, mBefore.color) < 0.002f && Diff(c.orm, mBefore.orm) < 0.002f &&
				Diff(c.normal, mBefore.normal) < 0.002f)
				Line(out, "l'image n'a pas changé : la demande n'est pas faite.");
			const graph::NkNodeId so = mTrial.FindNode("sortie");
			const graph::NkGraphValue *v = g.SocketDefault(so, "couleur", graph::NkSocketDir::NK_SocketDir_Input);
			if (!g.IncomingOf(so, g.Find(so)->FindSocket("couleur", graph::NkSocketDir::NK_SocketDir_Input)) &&
				!(v && v->IsSet()))
				Line(out, "sortie.couleur n'est reliée à rien : la matière est grise.");
		}

		NkTexAIState NkTexAISession::Receive(const char *answer) {
			++mAnswers;
			Say(NkTexAIRole::NK_TexAIRole_Assistant, NkString(answer ? answer : ""));
			NkVector<NkString> l;
			const NkString bare = Speech(answer);
			NkTexAIParseAnswer(mTrial, bare.CStr(), l, mProse);
			NkString defaults, info;
			const bool create = mMode == NkTexAIMode::NK_TexAIMode_Create;
			if (careful && create && mAnswers == 1 &&
				l.Size()) { // la matiere nommee est le depart, meme si le modele l'oublie
				bool model = false;
				uint32 additions = 0;
				for (usize i = 0; i < l.Size(); ++i) {
					additions += Equals(FirstWord(l[i].CStr()).CStr(), "ajouter") ? 1u : 0u;
					if (!Equals(FirstWord(l[i].CStr()).CStr(), "modele"))
						continue;
					model = true;
					if (mBase)
						l[i] = NkString("modele ") + NkString(mBase->key);
				}
				if (!model && additions < 3)
					l.PushBack(NkString("modele ") + NkString(mBase ? mBase->key : "uni"));
			}
			if (careful)
				Sort(l);
			NkVector<NkString> unknown;
			NkTexAIUnknownWords(mRequest.CStr(), unknown);
			// tous les mots de la demande sont connus : les propositions la couvrent, le reste est un geste de trop
			const bool sure = careful && !unknown.Size() && (mBase || mProposals.Size());
			const bool nothing = mAnswers > 1 && mDone.Size() &&
								 StartsWith(NkTexNormalize(FirstWord(answer ? answer : "").CStr()).CStr(), "rien");
			if (!l.Size() && !nothing)
				Line(defaults, "aucune commande lue. Réponds par des lignes comme : variante lumiere=1.2");

			// les noms presents avant : le reste est a l'IA
			auto Names = [&](NkVector<NkString> &o) {
				for (uint32 i = 0; i < mTrial.Graph().RawNodeCount(); ++i)
					if (const graph::NkNode *n = mTrial.Graph().RawNodeAt(i))
						if (n->alive)
							o.PushBack(n->label);
			};
			NkVector<NkString> before, after, fresh;
			Names(before);
			const NkString named0 = NkTexNormalize(mRequest.CStr());
			const NkString named = named0 + NkString(" ") + mSentence; // telle quelle, et corrigee ou traduite
			const bool filter = careful && mMode == NkTexAIMode::NK_TexAIMode_Modify && mProposals.Size() != 0;
			const usize doneBefore = mDone.Size();
			NkString spread;
			for (usize i = 0; i < l.Size(); ++i) {
				NkString v = FirstWord(l[i].CStr());
				NkString r;
				const bool erase = Equals(v.CStr(), "modele") || Equals(v.CStr(), "nouveau");
				const bool file = Equals(v.CStr(), "exporter") || Equals(v.CStr(), "apercu");
				if (erase && mMode == NkTexAIMode::NK_TexAIMode_Modify) {
					Line(defaults, "« ", l[i].CStr(),
						 " » : le graphe n'est pas vide, ce serait tout effacer. Modifie-le : variante, palette, "
						 "couche, regler, retirer.");
					continue;
				}
				if (file && !allowedFiles) {
					Line(defaults, "« ", l[i].CStr(), " » : écrire un fichier est un geste de l'utilisateur.");
					continue;
				}
				if (file || Equals(v.CStr(), "appliquer")) { // joue a la fin, sur le vrai document
					mDone.PushBack(l[i]);
					continue;
				}
				if (Equals(v.CStr(), "couche") ||
					(Equals(v.CStr(), "ajouter") &&
					 Search(l[i].CStr(), " type="))) { // « ajouter lames type=briques colonnes=10 »
					const NkString better = OverlayInSetting(mTrial, l[i].CStr());
					if (!better.Empty()) {
						l[i] = better;
						v = NkString("regler");
					}
				}
				bool subject = false; // la couleur d'une matiere que la bibliotheque n'a pas
				if (careful && Equals(v.CStr(), "couche")) {
					const char *s = nullptr;
					FirstWord(l[i].CStr(), &s);
					const NkString name = NkTexNormalize(FirstWord(s ? s : "").CStr());
					bool removed = false, color = false;
					for (usize k = 0; k < mProposals.Size(); ++k) {
						removed = removed || mProposals[k] == NkString("retirer ") + name;
						color = color || StartsWith(mProposals[k].CStr(), "palette ");
					}
					if (removed) { // « vire l'usure » : la reponse en remettait une
						Line(spread, l[i].CStr());
						continue;
					}
					float32 c[3];
					for (usize k = 0; k < unknown.Size(); ++k)
						subject = subject || (create && !mBase && !color && unknown[k] == name &&
											  NkTexReadColor(ValueOf(l[i].CStr(), "couleur=").CStr(), c));
					if (StartsWith(name.CStr(), "verni") || StartsWith(name.CStr(), "laqu") ||
						StartsWith(name.CStr(), "glacis")) {
						l[i] = NkString("variante brillant=0.3");
						v = NkString("variante");
						subject = false;
					} else if (subject) { // sa couleur est celle de toute la matiere, pas d'une tache posee dessus
						l[i] = PaletteOf(c);
						v = NkString("palette");
					}
				}
				if (careful && Equals(v.CStr(), "regler")) {
					const NkString better = SettingInVariant(mTrial, l[i]);
					if (!better.Empty()) {
						l[i] = better;
						v = NkString("variante");
					}
				}
				if (careful && Equals(v.CStr(), "variante")) {
					l[i] = InDirection(l[i], mProposals, sure);
					bool repeat = false; // « taille=0.5 » dit trois fois ferait huit fois plus fin
					for (usize k = 0; k < mDone.Size(); ++k)
						repeat = repeat || Served(l[i], Single(mDone[k]));
					if (l[i].Empty() || repeat)
						continue;
				}
				if (careful && Equals(v.CStr(), "couche")) {
					l[i] = ColorProposed(l[i], mProposals);
					// une couche par matiere nommee, deux de plus au plus : un petit modele en enfile quinze
					const char *s = nullptr;
					FirstWord(l[i].CStr(), &s);
					const NkString name = FirstWord(s ? s : "");
					uint32 placedCount = 0, proposed = 0;
					bool named = !mProposals.Size() && !mBase, same = false;
					for (usize k = 0; k < mProposals.Size(); ++k)
						if (StartsWith(mProposals[k].CStr(), "couche ")) {
							++proposed;
							named = named || FirstWord(mProposals[k].CStr() + 7) == name ||
									ValueOf(mProposals[k].CStr(), "motif=") == ValueOf(l[i].CStr(), "motif=");
						}
					for (usize k = 0; k < mDone.Size(); ++k)
						if (StartsWith(mDone[k].CStr(), "couche ")) {
							++placedCount;
							same = same || FirstWord(mDone[k].CStr() + 7) == name;
						}
					named = named ||
							(!sure &&
							 !NkTexAIEmptyWord(name.CStr())); // « couche sol » sur un sol : le sol, c'est la matiere
					if (same || placedCount >= proposed + 2u || !named) {
						Line(spread, l[i].CStr());
						continue;
					}
				}
				// Une palette que personne n'a demandee (« un bois sombre » rendu bleu canard) : la
				// matiere garde ses couleurs, « variante » les assombrit.
				bool palette = false;
				for (usize k = 0; k < mProposals.Size(); ++k)
					palette = palette || StartsWith(mProposals[k].CStr(), "palette ");
				const bool hue =
					careful && !subject && (mProposals.Size() || sure) && !palette && Equals(v.CStr(), "palette");
				if (careful && palette &&
					Equals(v.CStr(),
						   "palette")) // la demande nomme une couleur : c'est elle, pas celle d'un exemple recopie
					for (usize k = 0; k < mProposals.Size(); ++k) {
						float32 a[3], b[3];
						if (StartsWith(mProposals[k].CStr(), "palette ") &&
							!(mApproach && Middle(l[i], a) && Middle(mProposals[k], b) && SameFamily(a, b)))
							l[i] = mProposals[k];
					}
				bool self = false; // « couche bois » sur un bois : la matiere ne se recouvre pas elle-meme
				if (filter && Equals(v.CStr(), "couche")) {
					const char *s = nullptr;
					FirstWord(l[i].CStr(), &s);
					const NkString name = FirstWord(s ? s : "");
					const NkTexPreset *a = NkTexNearestPreset(name.CStr()),
									  *b = NkTexNearestPreset(mTrial.Title().CStr());
					self = a && a == b;
					for (usize k = 0; k < mProposals.Size(); ++k)
						self = self && !StartsWith(mProposals[k].CStr(), (NkString("couche ") + name).CStr());
				}
				// creer avec un modele connu : ni reglage, ni noeud, ni fil que la demande ne nomme pas
				const bool detail = sure && create && !erase && !Equals(v.CStr(), "palette") &&
									!Equals(v.CStr(), "variante") && !Equals(v.CStr(), "couche") &&
									!Question(v.CStr()) && !Requested(mTrial, l[i], named, mProposals, before);
				if (hue || self || detail || (filter && !Requested(mTrial, l[i], named, mProposals, before))) {
					Line(spread, l[i].CStr());
					continue;
				}
				const char *aim = nullptr;
				FirstWord(l[i].CStr(), &aim);
				if (mMode == NkTexAIMode::NK_TexAIMode_Create && Equals(v.CStr(), "couche") && aim) {
					// « modele lin » puis « couche tissu motif=tissage » : la matiere est deja la, une couche la
					// cacherait
					const NkString name = FirstWord(aim);
					const NkTexPreset *m = NkTexNearestPreset(name.CStr());
					bool placed = false;
					for (usize k = 0; m && k < mDone.Size(); ++k)
						placed = placed || mDone[k] == NkString("modele ") + NkString(m->key);
					if (placed) {
						Line(mProse, "écartée, la matière est déjà posée : ", l[i].CStr());
						continue;
					}
				}
				bool already = false; // un petit modele redit ce qui est deja fait : on ne le fait pas deux fois
				for (usize k = 0; mAnswers > 1 && k < mDone.Size(); ++k)
					already = already || mDone[k] == l[i];
				const bool undone = mAnswers > 1 && (Equals(v.CStr(), "annuler") || Equals(v.CStr(), "retirer"));
				if (mAnswers > 1 && Equals(v.CStr(), "delier") && aim) // ni un fil qu'elle vient de poser
					for (usize k = 0; k < mDone.Size(); ++k)
						if (const char *f =
								StartsWith(mDone[k].CStr(), "relier ") ? Search(mDone[k].CStr(), "->") : nullptr)
							already = already || FirstWord(f + 2) == FirstWord(aim);
				for (usize k = 0; undone && k < mHeld.Size();
					 ++k) // ni defaire ce qui vient d'etre fait, et qui se voit
					already = already || Equals(v.CStr(), "annuler") || mHeld[k] == NkTexNormalize(aim);
				if (already)
					continue;
				const uint32 version = mTrial.Version();
				if (!mTrial.Execute(l[i].CStr(), r)) {
					Line(defaults, "« ", l[i].CStr(), " » : ", r.CStr());
					continue;
				}
				if (Question(v.CStr()))
					Line(info, l[i].CStr(), " :\n", r.CStr());
				else if (Equals(v.CStr(), "annuler") && mDone.Size())
					mDone.PopBack(); // elle revient sur sa propre ligne
				else if (mTrial.Version() != version)
					mDone.PushBack(l[i]);
			}
			if (!spread.Empty()) {
				Line(mProse, "écartées, la demande n'en parle pas :\n", spread.CStr());
				if (mDone.Size() == doneBefore && !mDone.Size())
					Line(defaults, "la demande ne parle pas de ces nœuds :\n", spread.CStr(),
						 "Recopie celles des PROPOSITIONS qui servent.");
			}
			const usize own = mDone.Size();
			const bool withoutNothing =
				!l.Size() && mAnswers < answersMax && !mProposals.Size() && !mImpossible && !mQuery;
			if (!withoutNothing)
				Complete();
			if (mAdded && own == doneBefore)
				defaults = NkString(); // ce que le modele a rate, nos mots l'ont fait
			Names(after);
			for (usize i = 0; i < after.Size(); ++i) {
				bool seen = false;
				for (usize j = 0; j < before.Size(); ++j)
					seen = seen || before[j] == after[i];
				if (!seen)
					fresh.PushBack(after[i]);
			}
			const usize beforeCheck = defaults.Length();
			Check(fresh, defaults);
			for (usize i = 0; i < fresh.Size(); ++i) {
				NkString cited("« ");
				cited.Append(fresh[i]);
				cited.Append(" » n'est relié");
				if (!Search(defaults.CStr() + beforeCheck, cited.CStr()))
					mHeld.PushBack(fresh[i]);
			}
			mIssues = defaults;
			// tous les mots de la demande sont servis, et cela se voit : un second tour ne ferait qu'ajouter un geste
			// de trop
			const bool served =
				careful && mProposals.Size() && mDone.Size() && !unknown.Size() && defaults.Length() == beforeCheck;
			if ((defaults.Empty() && info.Empty()) || served || mAnswers >= answersMax || sWithoutResult ||
				((mImpossible || mQuery) && !l.Size())) {
				Conclude();
				return mDone.Size() ? NkTexAIState::NK_TexAIState_Finished : NkTexAIState::NK_TexAIState_Failure;
			}

			NkString o, t;
			if (mDone.Size()) {
				Line(o, "DÉJÀ FAIT, ne le redis pas :");
				for (usize i = 0; i < mDone.Size(); ++i)
					Line(o, mDone[i].CStr());
			}
			if (!defaults.Empty())
				Line(o, "REFUSÉ :\n", defaults.CStr());
			if (!info.Empty())
				Line(o, "RÉPONSES :\n", info.CStr());
			NkTexAIDescribe(mTrial, t, mRequest.CStr(), filter);
			Line(o, "LA MATIÈRE MAINTENANT :\n", t.CStr());
			WriteProposals(mProposals, o, &mDone);
			Line(o, "DEMANDE : ", mRequest.CStr());
			Line(o, "Écris seulement les commandes qui manquent encore. Si la demande est déjà faite, réponds : rien");
			Say(NkTexAIRole::NK_TexAIRole_User, o);
			return NkTexAIState::NK_TexAIState_Still;
		}

		bool NkTexAISession::Apply(NkTexDocument &doc, NkString &render) const {
			render = NkString();
			if (!mDone.Size()) {
				Line(render, "rien n'a ete pose. ", mIssues.CStr());
				return false;
			}
			usize i = 0;
			uint32 refusal = 0;
			auto ApplyLine = [&](const char *l) {
				NkString r;
				const bool ok = doc.Execute(l, r);
				refusal += ok ? 0u : 1u;
				Line(render, ok ? "" : "REFUSE ", l, " : ", r.CStr());
			};
			// « annuler » porte sur l'historique de l'utilisateur : hors du lot
			for (; i < mDone.Size(); ++i) {
				const NkString v = FirstWord(mDone[i].CStr());
				if (!Equals(v.CStr(), "annuler") && !Equals(v.CStr(), "retablir"))
					break;
				ApplyLine(mDone[i].CStr());
			}
			if (i < mDone.Size()) {
				doc.OpenBatch();
				if (mErase)
					ApplyLine("nouveau");
				const uint32 before = doc.Graph().NodeCount();
				for (; i < mDone.Size(); ++i)
					ApplyLine(mDone[i].CStr());
				if (doc.Graph().NodeCount() != before) {
					NkString r;
					doc.Execute("ranger neufs", r);
				}
				doc.CloseBatch();
			}
			if (!mIssues.Empty())
				Line(render, "reste : ", mIssues.CStr());
			return refusal < (uint32)mDone.Size();
		}

	} // namespace textures
} // namespace nkentseu
